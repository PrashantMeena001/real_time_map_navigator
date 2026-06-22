#include "traffic_sim.h"
#include <algorithm>
#include <cmath>



TrafficSimulator::TrafficSimulator(Graph& graph, unsigned int seed)
    : graph_(graph), rng_(seed), nextVehicleId_(0),
      reroutingEnabled_(true), simSpeed_(1.0) {}



void TrafficSimulator::update(double dt) {
    dt *= simSpeed_;


    updateCongestion();

    // 1b. Update traffic lights
    for (int i = 0; i < graph_.getNodeCount(); i++) {
        auto& node = graph_.nodes[i];
        if (!node.hasTrafficLight) continue;

        node.lightTimer -= dt;
        if (node.lightTimer <= 0) {
            node.lightIsGreen = !node.lightIsGreen;
            node.lightTimer = node.lightIsGreen ? node.greenDuration : node.redDuration;
        }
    }


    int moving = 0;
    int arrived = 0;
    double totalSpeed = 0.0;
    double maxCong = 0.0;

    for (auto& vehicle : vehicles_) {
        if (!vehicle.active) continue;

        if (vehicle.arrived) {

            int newDest = randomNode();
            int attempts = 0;
            while (newDest == vehicle.destination && attempts < 10) {
                newDest = randomNode();
                attempts++;
            }

            vehicle.source = vehicle.destination;
            vehicle.destination = newDest;
            vehicle.arrived = false;
            vehicle.currentEdgeIndex = 0;
            vehicle.progress = 0.0;
            vehicle.rerouteTimer = 5.0;

            auto newPath = findPath(vehicle.source, vehicle.destination);
            if (newPath.empty()) {
                vehicle.active = false;
                continue;
            }
            vehicle.path = newPath;
            arrived++;
        }

        vehicle.update(dt, graph_);
        totalSpeed += vehicle.speed;
        moving++;
    }


    if (reroutingEnabled_) {
        checkReroutes();
    }


    stats_.totalVehicles = static_cast<int>(vehicles_.size());
    stats_.movingVehicles = moving;
    stats_.arrivedVehicles = arrived;
    stats_.avgSpeed = (moving > 0) ? totalSpeed / moving : 0.0;


    for (int i = 0; i < graph_.getNodeCount(); i++) {
        for (const auto& edge : graph_.getEdges(i)) {
            double load = static_cast<double>(edge.vehicleCount) / edge.getCapacity();
            if (load > maxCong) maxCong = load;
        }
    }
    stats_.maxCongestion = maxCong;
}



void TrafficSimulator::spawnVehicles(int count) {
    for (int i = 0; i < count; i++) {
        spawnSingleVehicle();
    }
}

void TrafficSimulator::spawnSingleVehicle() {
    int src = randomNode();
    int dst = randomNode();
    int attempts = 0;
    while (dst == src && attempts < 20) {
        dst = randomNode();
        attempts++;
    }

    auto path = findPath(src, dst);
    if (path.empty()) return;

    Vehicle v(nextVehicleId_++, src, dst);
    v.path = path;
    v.rerouteTimer = 3.0 + std::uniform_real_distribution<double>(0.0, 4.0)(rng_);
    vehicles_.push_back(std::move(v));
}

void TrafficSimulator::removeVehicles(int count) {
    int toRemove = std::min(count, static_cast<int>(vehicles_.size()));
    for (int i = 0; i < toRemove; i++) {
        vehicles_.pop_back();
    }
}

void TrafficSimulator::reset() {
    vehicles_.clear();
    nextVehicleId_ = 0;
    stats_ = TrafficStats{};


    for (int i = 0; i < graph_.getNodeCount(); i++) {
        for (auto& edge : graph_.adjList[i]) {
            edge.vehicleCount = 0;
        }
    }
}

// Updates per-edge vehicle counts. These counts feed into edge.getWeight(),
// creating a congestion ↔ pathfinding feedback loop.

void TrafficSimulator::updateCongestion() {

    for (int i = 0; i < graph_.getNodeCount(); i++) {
        for (auto& edge : graph_.adjList[i]) {
            edge.vehicleCount = 0;
        }
    }


    for (const auto& vehicle : vehicles_) {
        if (!vehicle.active || vehicle.arrived) continue;
        if (vehicle.path.size() < 2) continue;

        int fromNode = vehicle.getCurrentFromNode();
        int toNode = vehicle.getCurrentToNode();
        if (fromNode < 0 || toNode < 0) continue;


        for (auto& edge : graph_.adjList[fromNode]) {
            if (edge.to == toNode) {
                edge.vehicleCount++;
                break;
            }
        }

        for (auto& edge : graph_.adjList[toNode]) {
            if (edge.to == fromNode) {
                edge.vehicleCount++;
                break;
            }
        }
    }
}

// Periodically checks if vehicles can find a significantly better route.
// Reroutes only when the new path is 20%+ cheaper, preventing oscillation.

void TrafficSimulator::checkReroutes() {
    for (auto& vehicle : vehicles_) {
        if (!vehicle.active || vehicle.arrived) continue;
        if (vehicle.rerouteTimer > 0) continue;


        vehicle.rerouteTimer = 3.0 + std::uniform_real_distribution<double>(0.0, 3.0)(rng_);
        

        double currentCost = vehicle.getRemainingWeight(graph_);
        if (currentCost < 0.001) continue;


        int currentNode = vehicle.getCurrentFromNode();
        if (currentNode < 0) continue;

        auto newPath = findPath(currentNode, vehicle.destination);
        if (newPath.empty()) continue;


        double newCost = 0.0;
        for (size_t i = 0; i + 1 < newPath.size(); i++) {
            for (const auto& edge : graph_.getEdges(newPath[i])) {
                if (edge.to == newPath[i + 1]) {
                    newCost += edge.getWeight();
                    break;
                }
            }
        }


        if (newCost < currentCost * 0.8) {
            vehicle.setPath(newPath);
            stats_.reroutes++;
        }
    }
}



std::vector<int> TrafficSimulator::findPath(int source, int dest) {

    PathResult result = Pathfinder::findPath(graph_, source, dest, PathAlgorithm::A_STAR);
    return result.path;
}

int TrafficSimulator::randomNode() {
    std::uniform_int_distribution<int> dist(0, graph_.getNodeCount() - 1);
    return dist(rng_);
}

void TrafficSimulator::setReroutingEnabled(bool enabled) {
    reroutingEnabled_ = enabled;
}

bool TrafficSimulator::isReroutingEnabled() const {
    return reroutingEnabled_;
}

void TrafficSimulator::setSimSpeed(double multiplier) {
    simSpeed_ = std::max(0.25, std::min(8.0, multiplier));
}

double TrafficSimulator::getSimSpeed() const {
    return simSpeed_;
}

const std::vector<Vehicle>& TrafficSimulator::getVehicles() const {
    return vehicles_;
}

int TrafficSimulator::getVehicleCount() const {
    return static_cast<int>(vehicles_.size());
}

const TrafficStats& TrafficSimulator::getStats() const {
    return stats_;
}

double TrafficSimulator::getCongestionRatio(int fromNode, int toNode) const {
    for (const auto& edge : graph_.getEdges(fromNode)) {
        if (edge.to == toNode) {
            return static_cast<double>(edge.vehicleCount) / edge.getCapacity();
        }
    }
    return 0.0;
}
