#pragma once
#include "graph.h"
#include "vehicle.h"
#include "pathfinder.h"
#include <vector>
#include <random>



struct TrafficStats {
    int totalVehicles = 0;
    int movingVehicles = 0;
    int arrivedVehicles = 0;
    int reroutes = 0;
    double avgSpeed = 0.0;
    double maxCongestion = 0.0;
};

class TrafficSimulator {
public:
    TrafficSimulator(Graph& graph, unsigned int seed = 12345);

    // Simulation control
    void update(double dt);
    void spawnVehicles(int count);
    void removeVehicles(int count);
    void reset();
    void setReroutingEnabled(bool enabled);

    // Speed control
    void setSimSpeed(double multiplier);
    double getSimSpeed() const;

    // Accessors
    const std::vector<Vehicle>& getVehicles() const;
    int getVehicleCount() const;
    const TrafficStats& getStats() const;
    bool isReroutingEnabled() const;

    // Congestion query for a specific edge
    double getCongestionRatio(int fromNode, int toNode) const;

private:
    Graph& graph_;
    std::vector<Vehicle> vehicles_;
    std::mt19937 rng_;
    int nextVehicleId_;
    TrafficStats stats_;
    bool reroutingEnabled_;
    double simSpeed_;

    // Internal
    void spawnSingleVehicle();
    void updateCongestion();
    void checkReroutes();
    std::vector<int> findPath(int source, int dest);
    int randomNode();
};
