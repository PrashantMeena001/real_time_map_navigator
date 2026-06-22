#pragma once
#include "graph.h"
#include <vector>
#include <cstdint>



struct VehicleColor {
    uint8_t r, g, b, a;
    VehicleColor() : r(255), g(255), b(255), a(255) {}
    VehicleColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255)
        : r(r), g(g), b(b), a(a) {}
};

class Vehicle {
public:
    int id;
    int source;
    int destination;
    std::vector<int> path;
    int currentEdgeIndex;
    double progress;          // 0.0→1.0 along current edge
    double speed;
    VehicleColor color;
    bool active;
    bool arrived;
    double rerouteTimer;

    Vehicle();
    Vehicle(int id, int source, int dest);

    Vec2 getWorldPosition(const Graph& graph) const;

    int getCurrentFromNode() const;
    int getCurrentToNode() const;

    /// Returns true if vehicle reached destination.
    bool update(double dt, const Graph& graph);

    void setPath(const std::vector<int>& newPath);

    double getRemainingWeight(const Graph& graph) const;
};
