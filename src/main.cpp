#include "graph.h"
#include "map_generator.h"
#include "camera.h"
#include "renderer.h"
#include "pathfinder.h"
#include "traffic_sim.h"
#include <SDL.h>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <vector>


static constexpr int WINDOW_WIDTH  = 1920;
static constexpr int WINDOW_HEIGHT = 1080;


int main(int /*argc*/, char* /*argv*/[]) {

    MapConfig config;
    config.cols = 20;
    config.rows = 14;
    config.spacing = 80.0;
    config.margin = 60.0;
    config.seed = 42;
    config.sideStreetRemovalRate = 0.15;
    config.diagonalCount = 25;

    double worldW = MapGenerator::getWorldWidth(config);
    double worldH = MapGenerator::getWorldHeight(config);

    std::cout << "=== Real-Time Map Navigator ===" << std::endl;
    std::cout << "Generating city map..." << std::endl;

    Graph graph = MapGenerator::generate(config);

    std::cout << "Map generated: " << graph.getNodeCount() << " nodes, "
              << graph.getEdgeCount() << " edges" << std::endl;
    std::cout << "World size: " << worldW << " x " << worldH << std::endl;


    Renderer renderer(WINDOW_WIDTH, WINDOW_HEIGHT);
    if (!renderer.init()) {
        std::cerr << "Failed to initialize renderer!" << std::endl;
        return 1;
    }


    Camera camera(WINDOW_WIDTH, WINDOW_HEIGHT);
    camera.reset(worldW, worldH);


    TrafficSimulator traffic(graph, 12345);
    traffic.spawnVehicles(80);
    std::cout << "Spawned " << traffic.getVehicleCount() << " vehicles" << std::endl;


    bool running = true;
    bool paused = false;
    int sourceNode = -1;
    int destNode = -1;


    PathAlgorithm currentAlgo = PathAlgorithm::DIJKSTRA;
    PathResult currentResult;
    std::vector<PathResult> comparisonResults;
    bool showComparison = false;


    bool dragging = false;
    bool blockMode = false;  // B key toggles road blocking mode
    int lastMouseX = 0, lastMouseY = 0;


    double fps = 60.0;
    int frameCount = 0;
    double fpsTimer = 0.0;


    bool userCarActive = false;
    double userCarProgress = 0.0;
    std::vector<int> completedPath;
    int userOriginalSource = -1;


    auto runPathfinding = [&]() {
        if (sourceNode >= 0 && destNode >= 0 && sourceNode != destNode) {
            currentResult = Pathfinder::findPath(graph, sourceNode, destNode, currentAlgo);
            showComparison = false;


            userOriginalSource = sourceNode;
            userCarActive = true;
            userCarProgress = 0.0;
            completedPath.clear();
            completedPath.push_back(sourceNode);

            if (currentResult.found) {
                std::cout << "[" << currentResult.getAlgorithmName() << "] "
                          << "Path: " << static_cast<int>(currentResult.totalDistance) << "px, "
                          << "Explored: " << currentResult.nodesExplored << ", "
                          << "Time: " << std::fixed << std::setprecision(3) << currentResult.computeTimeMs << "ms"
                          << std::endl;
            } else {
                std::cout << "[" << currentResult.getAlgorithmName() << "] No path!" << std::endl;
            }
        }
    };


    std::cout << "\nControls:" << std::endl;
    std::cout << "  [S] Source  [E] Dest  [R] Reset" << std::endl;
    std::cout << "  [1] Dijkstra  [2] A*  [3] Bidirectional  [C] Compare" << std::endl;
    std::cout << "  [+/=] +20 vehicles  [-] -20 vehicles  [D] Toggle rerouting" << std::endl;
    std::cout << "  [F] Speed up (2x)  [G] Slow down (0.5x)" << std::endl;
    std::cout << "  [Scroll] Zoom  [MidDrag/Ctrl+Drag] Pan  [HOME] Fit" << std::endl;
    std::cout << "  [SPACE] Pause  [ESC] Quit" << std::endl;
    std::cout << "================================" << std::endl;


    auto lastTime = std::chrono::high_resolution_clock::now();

    while (running) {
        auto frameStart = std::chrono::high_resolution_clock::now();
        double dt = std::chrono::duration<double>(frameStart - lastTime).count();
        lastTime = frameStart;
        dt = std::min(dt, 0.05); // clamp large spikes to avoid physics blowup


        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    running = false;
                    break;

                case SDL_KEYDOWN:
                    switch (event.key.keysym.sym) {
                        case SDLK_ESCAPE:
                            running = false;
                            break;
                        case SDLK_SPACE:
                            paused = !paused;
                            std::cout << (paused ? "[Paused]" : "[Resumed]") << std::endl;
                            break;
                        case SDLK_1:
                            currentAlgo = PathAlgorithm::DIJKSTRA;
                            std::cout << "[Algo] Dijkstra" << std::endl;
                            runPathfinding();
                            break;
                        case SDLK_2:
                            currentAlgo = PathAlgorithm::A_STAR;
                            std::cout << "[Algo] A*" << std::endl;
                            runPathfinding();
                            break;
                        case SDLK_3:
                            currentAlgo = PathAlgorithm::BIDIRECTIONAL;
                            std::cout << "[Algo] Bidirectional" << std::endl;
                            runPathfinding();
                            break;
                        case SDLK_c:
                            if (sourceNode >= 0 && destNode >= 0 && sourceNode != destNode) {
                                comparisonResults = Pathfinder::compareAll(graph, sourceNode, destNode);
                                showComparison = true;
                                std::cout << "\n=== Comparison ===" << std::endl;
                                for (const auto& r : comparisonResults) {
                                    if (r.found) {
                                        std::cout << "  " << r.getAlgorithmName()
                                                  << ": E=" << r.nodesExplored
                                                  << " T=" << std::fixed << std::setprecision(3)
                                                  << r.computeTimeMs << "ms" << std::endl;
                                    }
                                }
                                std::cout << "==================\n" << std::endl;
                                for (const auto& r : comparisonResults) {
                                    if (r.algorithm == currentAlgo) {
                                        currentResult = r;
                                        break;
                                    }
                                }
                            }
                            break;
                        case SDLK_EQUALS:
                        case SDLK_PLUS:
                        case SDLK_KP_PLUS:
                            traffic.spawnVehicles(20);
                            std::cout << "[+20] Vehicles: " << traffic.getVehicleCount() << std::endl;
                            break;
                        case SDLK_MINUS:
                        case SDLK_KP_MINUS:
                            traffic.removeVehicles(20);
                            std::cout << "[-20] Vehicles: " << traffic.getVehicleCount() << std::endl;
                            break;
                        case SDLK_d:
                            traffic.setReroutingEnabled(!traffic.isReroutingEnabled());
                            std::cout << "[Rerouting] "
                                      << (traffic.isReroutingEnabled() ? "ON" : "OFF") << std::endl;
                            break;
                        case SDLK_f:
                            traffic.setSimSpeed(traffic.getSimSpeed() * 2.0);
                            std::cout << "[Speed] " << std::fixed << std::setprecision(1)
                                      << traffic.getSimSpeed() << "x" << std::endl;
                            break;
                        case SDLK_g:
                            traffic.setSimSpeed(traffic.getSimSpeed() * 0.5);
                            std::cout << "[Speed] " << std::fixed << std::setprecision(1)
                                      << traffic.getSimSpeed() << "x" << std::endl;
                            break;
                        case SDLK_r:
                            sourceNode = -1;
                            destNode = -1;
                            currentResult = PathResult{};
                            comparisonResults.clear();
                            showComparison = false;
                            traffic.reset();
                            traffic.spawnVehicles(80);
                            std::cout << "[Reset] Everything reset" << std::endl;
                            break;
                        case SDLK_b: {
                            blockMode = !blockMode;
                            std::cout << "[Block Mode] " << (blockMode ? "ON - Shift+Click to block/unblock roads" : "OFF") << std::endl;
                            break;
                        }
                        case SDLK_s: {
                            Vec2 worldPos = camera.screenToWorld(Vec2(lastMouseX, lastMouseY));
                            int nearest = graph.findNearestNode(worldPos);
                            if (nearest >= 0) {
                                double dist = worldPos.distance(graph.getNode(nearest).position);
                                if (dist < 60.0) {
                                    sourceNode = nearest;
                                    std::cout << "[Source] #" << nearest << std::endl;
                                    runPathfinding();
                                }
                            }
                            break;
                        }
                        case SDLK_e: {
                            Vec2 worldPos = camera.screenToWorld(Vec2(lastMouseX, lastMouseY));
                            int nearest = graph.findNearestNode(worldPos);
                            if (nearest >= 0) {
                                double dist = worldPos.distance(graph.getNode(nearest).position);
                                if (dist < 60.0) {
                                    destNode = nearest;
                                    std::cout << "[Dest] #" << nearest << std::endl;
                                    runPathfinding();
                                }
                            }
                            break;
                        }
                        case SDLK_HOME:
                            camera.reset(worldW, worldH);
                            break;
                        default:
                            break;
                    }
                    break;

                case SDL_MOUSEBUTTONDOWN: {
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        const Uint8* keyState = SDL_GetKeyboardState(nullptr);
                        if (keyState[SDL_SCANCODE_LCTRL] || keyState[SDL_SCANCODE_RCTRL]) {
                            dragging = true;
                            lastMouseX = event.button.x;
                            lastMouseY = event.button.y;
                        } else if (keyState[SDL_SCANCODE_LSHIFT] || keyState[SDL_SCANCODE_RSHIFT] || blockMode) {
                            Vec2 worldPos = camera.screenToWorld(Vec2(event.button.x, event.button.y));
                            int fromN, toN;
                            if (graph.findNearestEdge(worldPos, fromN, toN) == 0) {
                                Vec2 mid = (graph.getNode(fromN).position + graph.getNode(toN).position) * 0.5;
                                if (worldPos.distance(mid) < 80.0) {
                                    graph.toggleBlockEdge(fromN, toN);
                                    bool isBlocked = false;
                                    for (const auto& e : graph.getEdges(fromN)) {
                                        if (e.to == toN) { isBlocked = e.blocked; break; }
                                    }
                                    std::cout << "[Road " << fromN << "-" << toN << "] "
                                              << (isBlocked ? "BLOCKED" : "UNBLOCKED") << std::endl;
                                    runPathfinding();
                                }
                            }
                        }
                    } else if (event.button.button == SDL_BUTTON_MIDDLE) {
                        dragging = true;
                        lastMouseX = event.button.x;
                        lastMouseY = event.button.y;
                    }
                    break;
                }

                case SDL_MOUSEBUTTONUP:
                    if (event.button.button == SDL_BUTTON_LEFT ||
                        event.button.button == SDL_BUTTON_MIDDLE) {
                        dragging = false;
                    }
                    break;

                case SDL_MOUSEMOTION:
                    if (dragging) {
                        double dx = event.motion.x - lastMouseX;
                        double dy = event.motion.y - lastMouseY;
                        camera.pan(dx, dy);
                    }
                    lastMouseX = event.motion.x;
                    lastMouseY = event.motion.y;
                    break;

                case SDL_MOUSEWHEEL: {
                    double zoomFactor = (event.wheel.y > 0) ? 1.15 : 1.0 / 1.15;

                    camera.zoomAt(zoomFactor, WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);
                    break;
                }

                default:
                    break;
            }
        }


        if (!paused) {
            traffic.update(dt);
            

            if (userCarActive && currentResult.found && currentResult.path.size() >= 2) {
                int currentFrom = currentResult.path[0];
                int currentTo = currentResult.path[1];
                
                double dist = graph.distanceBetween(currentFrom, currentTo);
                if (dist > 0) {

                    double speed = 100.0;
                    for (const auto& edge : graph.getEdges(currentFrom)) {
                        if (edge.to == currentTo) {
                            speed = edge.speedLimit;
                            break;
                        }
                    }
                    

                    userCarProgress += (speed * traffic.getSimSpeed() * dt) / dist;
                    
                    if (userCarProgress >= 1.0) {

                        userCarProgress = 0.0;
                        completedPath.push_back(currentTo);
                        

                        sourceNode = currentTo;
                        
                        if (sourceNode == destNode) {
                            sourceNode = userOriginalSource; // loop back
                            userCarProgress = 0.0;
                            completedPath.clear();
                            completedPath.push_back(sourceNode);
                            currentResult = Pathfinder::findPath(graph, sourceNode, destNode, currentAlgo);
                        } else {

                            currentResult = Pathfinder::findPath(graph, sourceNode, destNode, currentAlgo);
                        }
                    }
                }
            }
            
            // Reroute at each intersection to adapt to changing traffic
            if (userCarActive && userCarProgress == 0.0 && !showComparison && sourceNode != destNode) {
                currentResult = Pathfinder::findPath(graph, sourceNode, destNode, currentAlgo);
            }
        }


        int displaySourceNode = (userCarActive && userOriginalSource >= 0) ? userOriginalSource : sourceNode;
        renderer.render(graph, camera, displaySourceNode, destNode,
                        completedPath, currentResult.path, userCarProgress,
                        currentResult.explored,
                        currentResult, comparisonResults, showComparison,
                        &traffic, fps, paused);


        auto frameEnd = std::chrono::high_resolution_clock::now();
        double frameDuration = std::chrono::duration<double>(frameEnd - frameStart).count();
        fpsTimer += frameDuration;
        frameCount++;

        if (fpsTimer >= 0.5) {
            fps = static_cast<double>(frameCount) / fpsTimer;
            frameCount = 0;
            fpsTimer = 0.0;
        }
    }

    renderer.destroy();
    return 0;
}
