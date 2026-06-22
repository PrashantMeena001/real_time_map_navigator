#include "renderer.h"
#include "font.h"
#include <cmath>
#include <sstream>
#include <iomanip>
#include <algorithm>



Renderer::Renderer(int width, int height)
    : width_(width), height_(height), window_(nullptr), sdlRenderer_(nullptr) {}

Renderer::~Renderer() {
    destroy();
}

bool Renderer::init() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return false;
    }

    window_ = SDL_CreateWindow(
        "Real-Time Map Navigator",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width_, height_,
        SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE
    );
    if (!window_) {
        SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
        return false;
    }

    sdlRenderer_ = SDL_CreateRenderer(window_, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!sdlRenderer_) {
        SDL_Log("SDL_CreateRenderer failed: %s", SDL_GetError());
        return false;
    }

    // Force logical resolution mapping so mouse coordinates and rendering always
    // match our intended 1920x1080 coordinate space, even on Retina displays or
    // when the user resizes the window.
    SDL_RenderSetLogicalSize(sdlRenderer_, width_, height_);

    SDL_SetRenderDrawBlendMode(sdlRenderer_, SDL_BLENDMODE_BLEND);
    return true;
}

void Renderer::destroy() {
    if (sdlRenderer_) { SDL_DestroyRenderer(sdlRenderer_); sdlRenderer_ = nullptr; }
    if (window_) { SDL_DestroyWindow(window_); window_ = nullptr; }
    SDL_Quit();
}

Vec2 Renderer::windowToLogical(int windowX, int windowY) const {
    float logicalX, logicalY;
    SDL_RenderWindowToLogical(sdlRenderer_, windowX, windowY, &logicalX, &logicalY);
    return Vec2(logicalX, logicalY);
}



void Renderer::render(const Graph& graph, const Camera& camera,
                      int sourceNode, int destNode,
                      const std::vector<int>& completedPath,
                      const std::vector<int>& remainingPath,
                      double userCarProgress,
                      const std::vector<bool>& explored,
                      const PathResult& pathResult,
                      const std::vector<PathResult>& comparison,
                      bool showComparison,
                      const TrafficSimulator* traffic,
                      double fps, bool paused) {
    animTime_ += 1.0 / 60.0;

    bool showCongestion = (traffic != nullptr && traffic->getVehicleCount() > 0);


    SDL_SetRenderDrawColor(sdlRenderer_, 13, 17, 23, 255);
    SDL_RenderClear(sdlRenderer_);


    if (!explored.empty()) {
        drawExploredNodes(graph, camera, explored);
    }


    drawRoads(graph, camera, showCongestion);


    drawUserJourney(graph, camera, completedPath, remainingPath, userCarProgress);


    drawIntersections(graph, camera);


    if (traffic != nullptr) {
        drawVehicles(graph, camera, traffic->getVehicles());
    }


    if (sourceNode >= 0 && sourceNode < graph.getNodeCount()) {
        drawPulsingMarker(camera, graph.getNode(sourceNode).position,
                          {0, 230, 118, 255}, 10, animTime_);
    }
    if (destNode >= 0 && destNode < graph.getNodeCount()) {
        drawPulsingMarker(camera, graph.getNode(destNode).position,
                          {244, 67, 54, 255}, 10, animTime_);
    }


    drawHUD(graph, camera, sourceNode, destNode, pathResult, comparison,
            showComparison, traffic, fps, paused);


    if (paused) {
        SDL_SetRenderDrawColor(sdlRenderer_, 0, 0, 0, 80);
        SDL_Rect overlay = {0, 0, width_, height_};
        SDL_RenderFillRect(sdlRenderer_, &overlay);

        int scale = 4;
        std::string text = "PAUSED";
        int textW = static_cast<int>(text.length()) * 6 * scale;
        drawString((width_ - textW) / 2, (height_ - 7 * scale) / 2,
                   text, {255, 200, 0, 200}, scale);
    }

    SDL_RenderPresent(sdlRenderer_);
}

// Congestion color: green (free) → yellow → orange → red → dark red (gridlock)

SDL_Color Renderer::getCongestionColor(double load) const {

    if (load < 0.2) {

        return {0, static_cast<uint8_t>(200 + 55 * (1.0 - load / 0.2)), 100, 255};
    } else if (load < 0.5) {

        double t = (load - 0.2) / 0.3;
        return {static_cast<uint8_t>(255 * t), 220, 0, 255};
    } else if (load < 0.8) {

        double t = (load - 0.5) / 0.3;
        return {255, static_cast<uint8_t>(180 * (1.0 - t)), 0, 255};
    } else if (load < 1.5) {

        double t = std::min((load - 0.8) / 0.7, 1.0);
        return {static_cast<uint8_t>(220 - 40 * t), static_cast<uint8_t>(60 * (1.0 - t)), 20, 255};
    } else {

        return {140, 0, 15, 255};
    }
}

SDL_Color Renderer::getRoadColor(const Edge& edge, bool showCongestion) const {
    if (showCongestion && edge.vehicleCount > 0) {
        double load = static_cast<double>(edge.vehicleCount) / edge.getCapacity();
        return getCongestionColor(load);
    }


    switch (edge.roadType) {
        case RoadType::HIGHWAY: return {79, 195, 247, 255};
        case RoadType::MAIN:    return {144, 164, 174, 255};
        case RoadType::SIDE:    return {69, 90, 100, 200};
    }
    return {100, 100, 100, 255};
}

int Renderer::getRoadThickness(const Edge& edge, double zoom) const {
    int base;
    switch (edge.roadType) {
        case RoadType::HIGHWAY: base = 5; break;
        case RoadType::MAIN:    base = 3; break;
        case RoadType::SIDE:    base = 1; break;
        default: base = 1;
    }
    return std::max(1, static_cast<int>(base * zoom));
}

void Renderer::drawRoads(const Graph& graph, const Camera& camera, bool showCongestion) {
    double zoom = camera.getZoom();

    for (int i = 0; i < graph.getNodeCount(); i++) {
        const auto& edges = graph.getEdges(i);
        for (const auto& edge : edges) {
            // Draw each edge once (lower→higher node ID)
            if (edge.to < i) continue;

            Vec2 from = camera.worldToScreen(graph.getNode(i).position);
            Vec2 to = camera.worldToScreen(graph.getNode(edge.to).position);


            if ((from.x < -50 && to.x < -50) || (from.x > width_ + 50 && to.x > width_ + 50) ||
                (from.y < -50 && to.y < -50) || (from.y > height_ + 50 && to.y > height_ + 50)) {
                continue;
            }

            SDL_Color color = getRoadColor(edge, showCongestion);
            int thickness = getRoadThickness(edge, zoom);

            drawThickLine(
                static_cast<int>(from.x), static_cast<int>(from.y),
                static_cast<int>(to.x), static_cast<int>(to.y),
                thickness, color
            );
        }
    }
}

void Renderer::drawThickLine(int x1, int y1, int x2, int y2, int thickness, SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer_, color.r, color.g, color.b, color.a);

    if (thickness <= 1) {
        SDL_RenderDrawLine(sdlRenderer_, x1, y1, x2, y2);
        return;
    }

    double dx = x2 - x1;
    double dy = y2 - y1;
    double len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001) return;

    double nx = -dy / len;
    double ny = dx / len;

    int halfT = thickness / 2;
    for (int i = -halfT; i <= halfT; i++) {
        SDL_RenderDrawLine(sdlRenderer_,
            x1 + static_cast<int>(nx * i), y1 + static_cast<int>(ny * i),
            x2 + static_cast<int>(nx * i), y2 + static_cast<int>(ny * i));
    }
}



void Renderer::drawIntersections(const Graph& graph, const Camera& camera) {
    double zoom = camera.getZoom();
    int dotSize = std::max(2, static_cast<int>(3 * zoom));

    for (int i = 0; i < graph.getNodeCount(); i++) {
        const Node& node = graph.getNode(i);
        Vec2 screen = camera.worldToScreen(node.position);

        if (screen.x < -10 || screen.x > width_ + 10 ||
            screen.y < -10 || screen.y > height_ + 10) {
            continue;
        }

        int sx = static_cast<int>(screen.x);
        int sy = static_cast<int>(screen.y);

        if (node.hasTrafficLight) {

            int lightSize = std::max(4, static_cast<int>(5 * zoom));
            if (node.lightIsGreen) {
                drawFilledCircle(sx, sy, lightSize, {0, 220, 80, 250});
            } else {
                drawFilledCircle(sx, sy, lightSize, {220, 40, 40, 250});
            }

            drawFilledCircle(sx, sy, lightSize + 1, {40, 40, 40, 80});
        } else {
            bool isHighway = false;
            for (const auto& edge : graph.getEdges(i)) {
                if (edge.roadType == RoadType::HIGHWAY) {
                    isHighway = true;
                    break;
                }
            }
            SDL_Color color = isHighway ?
                SDL_Color{200, 220, 240, 220} :
                SDL_Color{120, 140, 160, 180};
            drawFilledCircle(sx, sy, dotSize, color);
        }
    }


    for (int i = 0; i < graph.getNodeCount(); i++) {
        for (const auto& edge : graph.getEdges(i)) {
            if (!edge.blocked || edge.to < i) continue;

            Vec2 midWorld = (graph.getNode(i).position + graph.getNode(edge.to).position) * 0.5;
            Vec2 midScreen = camera.worldToScreen(midWorld);
            int mx = static_cast<int>(midScreen.x);
            int my = static_cast<int>(midScreen.y);
            int sz = std::max(4, static_cast<int>(8 * zoom));


            SDL_SetRenderDrawColor(sdlRenderer_, 255, 40, 40, 240);
            SDL_RenderDrawLine(sdlRenderer_, mx - sz, my - sz, mx + sz, my + sz);
            SDL_RenderDrawLine(sdlRenderer_, mx + sz, my - sz, mx - sz, my + sz);
            SDL_RenderDrawLine(sdlRenderer_, mx - sz + 1, my - sz, mx + sz + 1, my + sz);
            SDL_RenderDrawLine(sdlRenderer_, mx + sz - 1, my - sz, mx - sz - 1, my + sz);
        }
    }
}



void Renderer::drawUserJourney(const Graph& graph, const Camera& camera,
                               const std::vector<int>& completedPath,
                               const std::vector<int>& remainingPath,
                               double userCarProgress) {
    
    double zoom = camera.getZoom();
    int thickness = std::max(3, static_cast<int>(6 * zoom));


    SDL_Color completedColor = {0, 120, 160, 200};
    if (completedPath.size() >= 2) {
        for (size_t i = 0; i + 1 < completedPath.size(); i++) {
            Vec2 from = camera.worldToScreen(graph.getNode(completedPath[i]).position);
            Vec2 to = camera.worldToScreen(graph.getNode(completedPath[i + 1]).position);
            drawThickLine(
                static_cast<int>(from.x), static_cast<int>(from.y),
                static_cast<int>(to.x), static_cast<int>(to.y),
                thickness, completedColor
            );
        }
    }


    SDL_Color remainingColor = {0, 188, 212, 240};
    if (remainingPath.size() >= 2) {
        for (size_t i = 0; i + 1 < remainingPath.size(); i++) {
            Vec2 from = camera.worldToScreen(graph.getNode(remainingPath[i]).position);
            Vec2 to = camera.worldToScreen(graph.getNode(remainingPath[i + 1]).position);
            drawThickLine(
                static_cast<int>(from.x), static_cast<int>(from.y),
                static_cast<int>(to.x), static_cast<int>(to.y),
                thickness, remainingColor
            );
        }
    }


    if (!remainingPath.empty()) {
        int currentFrom = -1;
        int currentTo = -1;
        
        if (remainingPath.size() >= 2) {
            currentFrom = remainingPath[0];
            currentTo = remainingPath[1];
        } else if (remainingPath.size() == 1) {
            currentFrom = remainingPath[0];
            currentTo = remainingPath[0];
        }
        
        if (currentFrom >= 0 && currentTo >= 0) {
            Vec2 worldPos = graph.getNode(currentFrom).position * (1.0 - userCarProgress)
                          + graph.getNode(currentTo).position * userCarProgress;
            Vec2 screenPos = camera.worldToScreen(worldPos);

            drawFilledCircle(static_cast<int>(screenPos.x),
                             static_cast<int>(screenPos.y),
                             std::max(4, static_cast<int>(7 * zoom)),
                             {255, 255, 255, 255});
            drawFilledCircle(static_cast<int>(screenPos.x),
                             static_cast<int>(screenPos.y),
                             std::max(6, static_cast<int>(12 * zoom)),
                             {0, 188, 212, 60});
        }
    }
}

void Renderer::drawExploredNodes(const Graph& graph, const Camera& camera,
                                 const std::vector<bool>& explored) {
    double zoom = camera.getZoom();
    int glowSize = std::max(4, static_cast<int>(8 * zoom));

    for (int i = 0; i < graph.getNodeCount() && i < static_cast<int>(explored.size()); i++) {
        if (!explored[i]) continue;

        Vec2 screen = camera.worldToScreen(graph.getNode(i).position);

        if (screen.x < -20 || screen.x > width_ + 20 ||
            screen.y < -20 || screen.y > height_ + 20) {
            continue;
        }

        drawFilledCircle(static_cast<int>(screen.x),
                         static_cast<int>(screen.y),
                         glowSize, {156, 39, 176, 50});
    }
}



void Renderer::drawVehicles(const Graph& graph, const Camera& camera,
                            const std::vector<Vehicle>& vehicles) {
    double zoom = camera.getZoom();
    int vehicleSize = std::max(2, static_cast<int>(4 * zoom));

    for (const auto& v : vehicles) {
        if (!v.active || v.arrived) continue;

        Vec2 worldPos = v.getWorldPosition(graph);
        Vec2 screen = camera.worldToScreen(worldPos);


        if (screen.x < -10 || screen.x > width_ + 10 ||
            screen.y < -10 || screen.y > height_ + 10) {
            continue;
        }

        SDL_Color c = {v.color.r, v.color.g, v.color.b, v.color.a};
        drawFilledCircle(static_cast<int>(screen.x), static_cast<int>(screen.y),
                         vehicleSize, c);
    }
}



void Renderer::drawPulsingMarker(const Camera& camera, Vec2 worldPos,
                                 SDL_Color color, int baseSize, double time) {
    Vec2 screen = camera.worldToScreen(worldPos);
    int sx = static_cast<int>(screen.x);
    int sy = static_cast<int>(screen.y);
    double zoom = camera.getZoom();

    int size = std::max(4, static_cast<int>(baseSize * zoom));

    double pulse = 1.0 + 0.3 * std::sin(time * 4.0);
    int outerSize = static_cast<int>(size * pulse * 1.5);
    SDL_Color outerColor = {color.r, color.g, color.b, 60};
    drawFilledCircle(sx, sy, outerSize, outerColor);

    drawFilledCircle(sx, sy, size, color);
    drawFilledCircle(sx, sy, std::max(2, size / 3), {255, 255, 255, 200});
}



void Renderer::drawFilledCircle(int cx, int cy, int radius, SDL_Color color) {
    SDL_SetRenderDrawColor(sdlRenderer_, color.r, color.g, color.b, color.a);
    for (int dy = -radius; dy <= radius; dy++) {
        int dx = static_cast<int>(std::sqrt(radius * radius - dy * dy));
        SDL_RenderDrawLine(sdlRenderer_, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}



void Renderer::drawChar(int x, int y, char c, SDL_Color color, int scale) {
    int idx = static_cast<int>(c) - 32;
    if (idx < 0 || idx >= 96) idx = 0;

    SDL_SetRenderDrawColor(sdlRenderer_, color.r, color.g, color.b, color.a);
    for (int row = 0; row < 7; row++) {
        uint8_t bits = FONT_5X7[idx][row];
        for (int col = 0; col < 5; col++) {
            if (bits & (0x10 >> col)) {
                SDL_Rect pixel = {x + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(sdlRenderer_, &pixel);
            }
        }
    }
}

void Renderer::drawString(int x, int y, const std::string& text, SDL_Color color, int scale) {
    int cursorX = x;
    for (char c : text) {
        drawChar(cursorX, y, c, color, scale);
        cursorX += 6 * scale;
    }
}



void Renderer::drawHUD(const Graph& graph, const Camera& camera,
                       int sourceNode, int destNode,
                       const PathResult& pathResult,
                       const std::vector<PathResult>& comparison,
                       bool showComparison,
                       const TrafficSimulator* traffic,
                       double fps, bool /*paused*/) {
    int y = 12;
    int lineH = 18;
    int scale = 2;

    SDL_Color white    = {255, 255, 255, 220};
    SDL_Color green    = {0,   230, 118, 220};
    SDL_Color cyan     = {0,   200, 255, 220};
    SDL_Color yellow   = {255, 200, 0,   220};
    SDL_Color dimWhite = {180, 180, 180, 160};


    int panelLines = 6;
    if (traffic) panelLines += 4;
    if (pathResult.found) panelLines += 4;
    if (showComparison && !comparison.empty()) panelLines += static_cast<int>(comparison.size()) + 1;

    SDL_SetRenderDrawColor(sdlRenderer_, 0, 0, 0, 140);
    SDL_Rect panel = {6, 6, 400, lineH * panelLines + 18};
    SDL_RenderFillRect(sdlRenderer_, &panel);


    drawString(12, y, "MAP NAVIGATOR", green, scale);
    y += lineH + 4;


    std::ostringstream oss;
    oss << "FPS: " << std::fixed << std::setprecision(0) << fps;
    drawString(12, y, oss.str(), fps >= 55 ? green : yellow, scale);


    oss.str(""); oss.clear();
    oss << "Zoom: " << std::fixed << std::setprecision(1) << camera.getZoom() << "x";
    drawString(200, y, oss.str(), cyan, scale);
    y += lineH;


    oss.str(""); oss.clear();
    oss << "Nodes: " << graph.getNodeCount() << "  Edges: " << graph.getEdgeCount();
    drawString(12, y, oss.str(), white, scale);
    y += lineH;


    oss.str(""); oss.clear();
    if (sourceNode >= 0) oss << "Src: #" << sourceNode;
    else oss << "Src: [L-Click]";
    drawString(12, y, oss.str(), {0, 230, 118, 220}, scale);

    oss.str(""); oss.clear();
    if (destNode >= 0) oss << "Dst: #" << destNode;
    else oss << "Dst: [R-Click]";
    drawString(200, y, oss.str(), {244, 67, 54, 220}, scale);
    y += lineH;


    if (traffic) {
        y += 2;
        const auto& stats = traffic->getStats();

        oss.str(""); oss.clear();
        oss << "Vehicles: " << traffic->getVehicleCount()
            << "  Speed: " << std::fixed << std::setprecision(0) << stats.avgSpeed << "px/s";
        drawString(12, y, oss.str(), cyan, scale);
        y += lineH;

        oss.str(""); oss.clear();
        oss << "MaxCongestion: " << std::fixed << std::setprecision(1)
            << stats.maxCongestion * 100 << "%";
        SDL_Color congColor = stats.maxCongestion > 0.8 ? SDL_Color{255, 60, 60, 220} :
                              stats.maxCongestion > 0.4 ? yellow : green;
        drawString(12, y, oss.str(), congColor, scale);
        y += lineH;

        oss.str(""); oss.clear();
        oss << "Reroutes: " << stats.reroutes
            << "  SimSpeed: " << std::fixed << std::setprecision(1) << traffic->getSimSpeed() << "x";
        drawString(12, y, oss.str(), white, scale);
        y += lineH;


        drawString(12, y,
            traffic->isReroutingEnabled() ? "Rerouting: ON" : "Rerouting: OFF",
            traffic->isReroutingEnabled() ? green : SDL_Color{180, 60, 60, 220}, scale);
        y += lineH;
    }


    if (pathResult.found) {
        y += 2;
        oss.str(""); oss.clear();
        oss << "Algo: " << pathResult.getAlgorithmName();
        drawString(12, y, oss.str(), cyan, scale);
        y += lineH;

        oss.str(""); oss.clear();
        oss << "Explored: " << pathResult.nodesExplored << " nodes";
        drawString(12, y, oss.str(), white, scale);
        y += lineH;

        oss.str(""); oss.clear();
        oss << "Dist: " << static_cast<int>(pathResult.totalDistance) << "px"
            << "  Time: " << std::fixed << std::setprecision(3) << pathResult.computeTimeMs << "ms";
        drawString(12, y, oss.str(), yellow, scale);
        y += lineH;
    }


    if (showComparison && !comparison.empty()) {
        y += 2;
        drawString(12, y, "--- COMPARISON ---", cyan, scale);
        y += lineH;

        for (const auto& r : comparison) {
            oss.str(""); oss.clear();
            if (r.found) {
                oss << r.getAlgorithmName()
                    << " E:" << r.nodesExplored
                    << " T:" << std::fixed << std::setprecision(2) << r.computeTimeMs << "ms";
            } else {
                oss << r.getAlgorithmName() << ": No path";
            }
            SDL_Color lineColor = (r.algorithm == pathResult.algorithm) ? cyan : dimWhite;
            drawString(12, y, oss.str(), lineColor, scale);
            y += lineH;
        }
    }


    int bottomY = height_ - lineH * 4 - 10;
    SDL_SetRenderDrawColor(sdlRenderer_, 0, 0, 0, 120);
    SDL_Rect panelBottom = {6, bottomY - 4, width_ - 12, lineH * 4 + 8};
    SDL_RenderFillRect(sdlRenderer_, &panelBottom);

    drawString(12, bottomY,
        "[1]Dijkstra [2]A* [3]Bidirectional [C]Compare",
        dimWhite, scale);
    bottomY += lineH;
    drawString(12, bottomY,
        "[LClick]Source [RClick]Dest [R]Reset [SPACE]Pause",
        dimWhite, scale);
    bottomY += lineH;
    drawString(12, bottomY,
        "[+/-]Vehicles [D]Reroute [F]FastFwd [G]SlowDown",
        dimWhite, scale);
    bottomY += lineH;
    drawString(12, bottomY,
        "[Scroll]Zoom [MidDrag]Pan [HOME]Fit [ESC]Quit",
        dimWhite, scale);
}
