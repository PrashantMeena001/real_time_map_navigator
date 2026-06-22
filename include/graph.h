#pragma once
#include "vec2.h"
#include <vector>
#include <cmath>
#include <algorithm>

enum class RoadType {
    HIGHWAY = 0,
    MAIN    = 1,
    SIDE    = 2
};

struct Edge {
    int to;
    double length;
    double speedLimit;
    int lanes;
    RoadType roadType;
    

    mutable int vehicleCount = 0;
    mutable bool blocked = false;
    
    double getBaseWeight() const { return length / speedLimit; }
    
    int getCapacity() const {
        return std::max(1, lanes * std::max(1, (int)(length / 25.0)));
    }
    
    double getWeight() const {
        if (blocked) return 1e9;
        double base = getBaseWeight();
        double load = (double)vehicleCount / getCapacity();
        // Quadratic penalty to heavily discourage congested routes
        return base * (1.0 + 15.0 * load * load);
    }
};

struct Node {
    Vec2 position;
    

    bool hasTrafficLight = false;
    mutable bool lightIsGreen = true;
    mutable double lightTimer = 0.0;
    double greenDuration = 4.0;
    double redDuration = 3.0;
};

class Graph {
public:
    int addNode(Vec2 position);
    void addEdge(int from, int to, RoadType type);
    void addBidirectionalEdge(int from, int to, RoadType type);
    
    const Node& getNode(int id) const;
    const std::vector<Edge>& getEdges(int nodeId) const;
    int getNodeCount() const;
    int getEdgeCount() const;
    
    double distanceBetween(int a, int b) const;
    int findNearestNode(Vec2 position) const;
    int findNearestEdge(Vec2 position, int& fromNode, int& toNode) const;
    void toggleBlockEdge(int from, int to);
    
    std::vector<Node> nodes;
    std::vector<std::vector<Edge>> adjList;
    
private:
    int edgeCount_ = 0;
    
    static double speedForType(RoadType type);
    static int lanesForType(RoadType type);
};
