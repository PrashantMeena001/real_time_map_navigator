#include "graph.h"
#include <limits>

double Graph::speedForType(RoadType type) {
    switch (type) {
        case RoadType::HIGHWAY: return 250.0;
        case RoadType::MAIN:    return 150.0;
        case RoadType::SIDE:    return 80.0;
    }
    return 100.0;
}

int Graph::lanesForType(RoadType type) {
    switch (type) {
        case RoadType::HIGHWAY: return 3;
        case RoadType::MAIN:    return 2;
        case RoadType::SIDE:    return 1;
    }
    return 1;
}

int Graph::addNode(Vec2 position) {
    int id = static_cast<int>(nodes.size());
    nodes.push_back({position});
    adjList.emplace_back();
    return id;
}

void Graph::addEdge(int from, int to, RoadType type) {
    double dist = nodes[from].position.distance(nodes[to].position);
    Edge e;
    e.to = to;
    e.length = dist;
    e.speedLimit = speedForType(type);
    e.lanes = lanesForType(type);
    e.roadType = type;
    e.vehicleCount = 0;
    adjList[from].push_back(e);
    edgeCount_++;
}

void Graph::addBidirectionalEdge(int from, int to, RoadType type) {
    addEdge(from, to, type);
    addEdge(to, from, type);
}

const Node& Graph::getNode(int id) const {
    return nodes[id];
}

const std::vector<Edge>& Graph::getEdges(int nodeId) const {
    return adjList[nodeId];
}

int Graph::getNodeCount() const {
    return static_cast<int>(nodes.size());
}

int Graph::getEdgeCount() const {
    return edgeCount_;
}

double Graph::distanceBetween(int a, int b) const {
    return nodes[a].position.distance(nodes[b].position);
}

int Graph::findNearestNode(Vec2 position) const {
    int nearest = -1;
    double minDist = std::numeric_limits<double>::max();
    for (int i = 0; i < static_cast<int>(nodes.size()); i++) {
        double d = position.distanceSq(nodes[i].position);
        if (d < minDist) {
            minDist = d;
            nearest = i;
        }
    }
    return nearest;
}

int Graph::findNearestEdge(Vec2 position, int& fromNode, int& toNode) const {
    double minDist = std::numeric_limits<double>::max();
    fromNode = -1;
    toNode = -1;

    for (int i = 0; i < static_cast<int>(nodes.size()); i++) {
        for (const auto& edge : adjList[i]) {
            if (edge.to < i) continue;

            Vec2 a = nodes[i].position;
            Vec2 b = nodes[edge.to].position;
            Vec2 ap = position - a;
            Vec2 ab = b - a;
            double abLenSq = ab.lengthSq();
            if (abLenSq < 0.001) continue;


            double t = ap.dot(ab) / abLenSq;
            t = std::max(0.0, std::min(1.0, t));

            Vec2 closest = a + ab * t;
            double dist = position.distanceSq(closest);

            if (dist < minDist) {
                minDist = dist;
                fromNode = i;
                toNode = edge.to;
            }
        }
    }
    return (fromNode >= 0) ? 0 : -1;
}

void Graph::toggleBlockEdge(int from, int to) {

    for (auto& edge : adjList[from]) {
        if (edge.to == to) {
            edge.blocked = !edge.blocked;
            break;
        }
    }
    for (auto& edge : adjList[to]) {
        if (edge.to == from) {
            edge.blocked = !edge.blocked;
            break;
        }
    }
}
