#include "vehicle.h"
#include <cmath>
#include <algorithm>



Vehicle::Vehicle()
    : id(-1), source(-1), destination(-1),
      currentEdgeIndex(0), progress(0.0), speed(0.0),
      active(false), arrived(false), rerouteTimer(0.0) {}

Vehicle::Vehicle(int id, int source, int dest)
    : id(id), source(source), destination(dest),
      currentEdgeIndex(0), progress(0.0), speed(0.0),
      active(true), arrived(false), rerouteTimer(3.0) {

    color = VehicleColor(100, 200, 255, 255);
}



Vec2 Vehicle::getWorldPosition(const Graph& graph) const {
    if (path.empty()) return Vec2(0, 0);
    if (path.size() == 1) return graph.getNode(path[0]).position;

    int fromIdx = std::min(currentEdgeIndex, static_cast<int>(path.size()) - 1);
    int toIdx = std::min(currentEdgeIndex + 1, static_cast<int>(path.size()) - 1);

    Vec2 fromPos = graph.getNode(path[fromIdx]).position;
    Vec2 toPos = graph.getNode(path[toIdx]).position;


    return fromPos * (1.0 - progress) + toPos * progress;
}

int Vehicle::getCurrentFromNode() const {
    if (path.empty()) return -1;
    return path[std::min(currentEdgeIndex, static_cast<int>(path.size()) - 1)];
}

int Vehicle::getCurrentToNode() const {
    if (path.size() < 2) return -1;
    return path[std::min(currentEdgeIndex + 1, static_cast<int>(path.size()) - 1)];
}



bool Vehicle::update(double dt, const Graph& graph) {
    if (!active || arrived || path.size() < 2) return false;
    if (currentEdgeIndex >= static_cast<int>(path.size()) - 1) {
        arrived = true;
        return true;
    }


    int fromNode = path[currentEdgeIndex];
    int toNode = path[currentEdgeIndex + 1];


    double edgeLength = graph.distanceBetween(fromNode, toNode);
    double speedLimit = 150.0; // default

    for (const auto& edge : graph.getEdges(fromNode)) {
        if (edge.to == toNode) {
            speedLimit = edge.speedLimit;
            // Slow down proportionally to congestion
            double load = static_cast<double>(edge.vehicleCount) / edge.getCapacity();
            double congestionFactor = 1.0 / (1.0 + 3.0 * load);
            speedLimit *= congestionFactor;
            break;
        }
    }
    // Almost stop at red lights when close to intersection
    const Node& targetNode = graph.getNode(toNode);
    if (targetNode.hasTrafficLight && !targetNode.lightIsGreen && progress > 0.75) {
        speedLimit *= 0.1;
    }

    speed = speedLimit;


    if (edgeLength > 0.001) {
        double distToTravel = speed * dt;
        double edgeRemaining = (1.0 - progress) * edgeLength;

        if (distToTravel >= edgeRemaining) {

            currentEdgeIndex++;
            progress = 0.0;


            if (currentEdgeIndex >= static_cast<int>(path.size()) - 1) {
                arrived = true;
                return true;
            }
        } else {
            progress += distToTravel / edgeLength;
            progress = std::min(progress, 1.0);
        }
    } else {

        currentEdgeIndex++;
        progress = 0.0;
        if (currentEdgeIndex >= static_cast<int>(path.size()) - 1) {
            arrived = true;
            return true;
        }
    }


    rerouteTimer -= dt;

    // Color: green=fast, yellow=moderate, red=stuck
    double maxSpeed = 250.0;
    double speedRatio = std::min(speed / maxSpeed, 1.0);

    if (speedRatio > 0.6) {

        color = VehicleColor(
            static_cast<uint8_t>(50),
            static_cast<uint8_t>(200 + 55 * speedRatio),
            static_cast<uint8_t>(100),
            230
        );
    } else if (speedRatio > 0.3) {

        color = VehicleColor(
            static_cast<uint8_t>(255),
            static_cast<uint8_t>(180 * speedRatio / 0.6),
            static_cast<uint8_t>(0),
            230
        );
    } else {

        color = VehicleColor(
            static_cast<uint8_t>(220),
            static_cast<uint8_t>(50 * speedRatio / 0.3),
            static_cast<uint8_t>(30),
            230
        );
    }

    return false;
}



void Vehicle::setPath(const std::vector<int>& newPath) {
    if (newPath.empty()) return;

    // Find our current position in the new path so we can splice in cleanly
    int currentNode = getCurrentFromNode();
    int foundIdx = -1;

    for (int i = 0; i < static_cast<int>(newPath.size()); i++) {
        if (newPath[i] == currentNode) {
            foundIdx = i;
            break;
        }
    }

    if (foundIdx >= 0) {

        path = std::vector<int>(newPath.begin() + foundIdx, newPath.end());
        currentEdgeIndex = 0;
        progress = 0.0;
    } else {

        path = newPath;
        currentEdgeIndex = 0;
        progress = 0.0;
    }
    arrived = false;
}

double Vehicle::getRemainingWeight(const Graph& graph) const {
    if (path.empty() || arrived) return 0.0;

    double remaining = 0.0;


    if (currentEdgeIndex < static_cast<int>(path.size()) - 1) {
        int fromNode = path[currentEdgeIndex];
        int toNode = path[currentEdgeIndex + 1];
        for (const auto& edge : graph.getEdges(fromNode)) {
            if (edge.to == toNode) {
                remaining += edge.getWeight() * (1.0 - progress);
                break;
            }
        }
    }


    for (int i = currentEdgeIndex + 1; i < static_cast<int>(path.size()) - 1; i++) {
        int from = path[i];
        int to = path[i + 1];
        for (const auto& edge : graph.getEdges(from)) {
            if (edge.to == to) {
                remaining += edge.getWeight();
                break;
            }
        }
    }

    return remaining;
}
