#pragma once
#include "graph.h"
#include "camera.h"
#include "pathfinder.h"
#include "vehicle.h"
#include "traffic_sim.h"
#include <SDL.h>
#include <string>
#include <vector>

class Renderer {
public:
    Renderer(int width, int height);
    ~Renderer();

    bool init();
    void destroy();

    void render(const Graph& graph, const Camera& camera,
                int sourceNode, int destNode,
                const std::vector<int>& completedPath,
                const std::vector<int>& remainingPath,
                double userCarProgress,
                const std::vector<bool>& explored,
                const PathResult& pathResult,
                const std::vector<PathResult>& comparison,
                bool showComparison,
                const TrafficSimulator* traffic,
                double fps, bool paused);

    SDL_Window* getWindow() const { return window_; }
    Vec2 windowToLogical(int windowX, int windowY) const;

private:
    int width_, height_;
    SDL_Window* window_;
    SDL_Renderer* sdlRenderer_;


    void drawRoads(const Graph& graph, const Camera& camera, bool showCongestion);
    void drawThickLine(int x1, int y1, int x2, int y2, int thickness, SDL_Color color);


    void drawIntersections(const Graph& graph, const Camera& camera);


    void drawUserJourney(const Graph& graph, const Camera& camera,
                         const std::vector<int>& completedPath,
                         const std::vector<int>& remainingPath,
                         double userCarProgress);
    void drawExploredNodes(const Graph& graph, const Camera& camera,
                           const std::vector<bool>& explored);


    void drawVehicles(const Graph& graph, const Camera& camera,
                      const std::vector<Vehicle>& vehicles);


    void drawPulsingMarker(const Camera& camera, Vec2 worldPos, SDL_Color color,
                           int baseSize, double time);


    void drawHUD(const Graph& graph, const Camera& camera,
                 int sourceNode, int destNode,
                 const PathResult& pathResult,
                 const std::vector<PathResult>& comparison,
                 bool showComparison,
                 const TrafficSimulator* traffic,
                 double fps, bool paused);


    void drawChar(int x, int y, char c, SDL_Color color, int scale = 2);
    void drawString(int x, int y, const std::string& text, SDL_Color color, int scale = 2);
    void drawFilledCircle(int cx, int cy, int radius, SDL_Color color);


    SDL_Color getRoadColor(const Edge& edge, bool showCongestion) const;
    int getRoadThickness(const Edge& edge, double zoom) const;


    SDL_Color getCongestionColor(double load) const;

    double animTime_ = 0.0;
};
