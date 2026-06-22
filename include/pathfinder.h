#pragma once
#include "graph.h"
#include <vector>
#include <string>

enum class PathAlgorithm {
    DIJKSTRA,
    A_STAR,
    BIDIRECTIONAL
};

struct PathResult {
    std::vector<int> path;         // Sequence of node IDs from source to dest
    std::vector<bool> explored;    // Which nodes were explored (for visualization)
    double totalWeight = 0.0;      // Total travel time
    double totalDistance = 0.0;    // Total physical distance
    int nodesExplored = 0;         // How many nodes were popped from the PQ
    double computeTimeMs = 0.0;    // Wall-clock computation time
    PathAlgorithm algorithm;
    bool found = false;

    const char* getAlgorithmName() const {
        switch (algorithm) {
            case PathAlgorithm::DIJKSTRA:      return "DIJKSTRA";
            case PathAlgorithm::A_STAR:        return "A*";
            case PathAlgorithm::BIDIRECTIONAL: return "BIDIRECTIONAL";
        }
        return "UNKNOWN";
    }
};

class Pathfinder {
public:
    static PathResult findPath(const Graph& graph, int source, int dest,
                               PathAlgorithm algorithm);

    static std::vector<PathResult> compareAll(const Graph& graph, int source, int dest);

private:

    static PathResult dijkstra(const Graph& graph, int source, int dest);
    static PathResult aStar(const Graph& graph, int source, int dest);
    static PathResult bidirectional(const Graph& graph, int source, int dest);


    static std::vector<int> reconstructPath(const std::vector<int>& parent,
                                            int source, int dest);


    static double calculateDistance(const Graph& graph, const std::vector<int>& path);
};
