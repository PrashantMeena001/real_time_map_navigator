#include "pathfinder.h"
#include <queue>
#include <limits>
#include <chrono>
#include <algorithm>
#include <unordered_set>
#include <cmath>


PathResult Pathfinder::findPath(const Graph& graph, int source, int dest,
                                PathAlgorithm algorithm) {
    switch (algorithm) {
        case PathAlgorithm::DIJKSTRA:      return dijkstra(graph, source, dest);
        case PathAlgorithm::A_STAR:        return aStar(graph, source, dest);
        case PathAlgorithm::BIDIRECTIONAL: return bidirectional(graph, source, dest);
    }
    return {};
}

std::vector<PathResult> Pathfinder::compareAll(const Graph& graph, int source, int dest) {
    std::vector<PathResult> results;
    results.push_back(dijkstra(graph, source, dest));
    results.push_back(aStar(graph, source, dest));
    results.push_back(bidirectional(graph, source, dest));
    return results;
}



PathResult Pathfinder::dijkstra(const Graph& graph, int source, int dest) {
    auto startTime = std::chrono::high_resolution_clock::now();

    int n = graph.getNodeCount();
    PathResult result;
    result.algorithm = PathAlgorithm::DIJKSTRA;
    result.explored.assign(n, false);


    std::vector<double> dist(n, std::numeric_limits<double>::infinity());

    std::vector<int> parent(n, -1);


    using PQEntry = std::pair<double, int>;
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<PQEntry>> pq;

    dist[source] = 0.0;
    pq.push({0.0, source});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();


        if (d > dist[u]) continue;

        result.nodesExplored++;
        result.explored[u] = true;


        if (u == dest) {
            result.found = true;
            break;
        }


        for (const auto& edge : graph.getEdges(u)) {
            double newDist = dist[u] + edge.getWeight();

            if (newDist < dist[edge.to]) {
                dist[edge.to] = newDist;
                parent[edge.to] = u;
                pq.push({newDist, edge.to});
            }
        }
    }


    if (result.found) {
        result.path = reconstructPath(parent, source, dest);
        result.totalWeight = dist[dest];
        result.totalDistance = calculateDistance(graph, result.path);
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    result.computeTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    return result;
}



PathResult Pathfinder::aStar(const Graph& graph, int source, int dest) {
    auto startTime = std::chrono::high_resolution_clock::now();

    int n = graph.getNodeCount();
    PathResult result;
    result.algorithm = PathAlgorithm::A_STAR;
    result.explored.assign(n, false);


    const double MAX_SPEED = 250.0;

    // Admissible heuristic: straight-line distance at max possible speed
    Vec2 destPos = graph.getNode(dest).position;
    auto heuristic = [&](int nodeId) -> double {
        return graph.getNode(nodeId).position.distance(destPos) / MAX_SPEED;
    };


    std::vector<double> g(n, std::numeric_limits<double>::infinity());
    std::vector<int> parent(n, -1);


    using PQEntry = std::pair<double, int>;
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<PQEntry>> pq;

    g[source] = 0.0;
    pq.push({heuristic(source), source});

    while (!pq.empty()) {
        auto [f, u] = pq.top();
        pq.pop();


        double currentF = g[u] + heuristic(u);
        if (f > currentF + 1e-9) continue;

        result.nodesExplored++;
        result.explored[u] = true;


        if (u == dest) {
            result.found = true;
            break;
        }


        for (const auto& edge : graph.getEdges(u)) {
            double newG = g[u] + edge.getWeight();

            if (newG < g[edge.to]) {
                g[edge.to] = newG;
                parent[edge.to] = u;
                double fScore = newG + heuristic(edge.to);
                pq.push({fScore, edge.to});
            }
        }
    }

    if (result.found) {
        result.path = reconstructPath(parent, source, dest);
        result.totalWeight = g[dest];
        result.totalDistance = calculateDistance(graph, result.path);
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    result.computeTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    return result;
}



PathResult Pathfinder::bidirectional(const Graph& graph, int source, int dest) {
    auto startTime = std::chrono::high_resolution_clock::now();

    int n = graph.getNodeCount();
    PathResult result;
    result.algorithm = PathAlgorithm::BIDIRECTIONAL;
    result.explored.assign(n, false);

    if (source == dest) {
        result.found = true;
        result.path = {source};
        result.totalWeight = 0;
        result.totalDistance = 0;
        auto endTime = std::chrono::high_resolution_clock::now();
        result.computeTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();
        return result;
    }


    std::vector<double> distF(n, std::numeric_limits<double>::infinity());
    std::vector<int> parentF(n, -1);
    std::vector<bool> visitedF(n, false);


    std::vector<double> distB(n, std::numeric_limits<double>::infinity());
    std::vector<int> parentB(n, -1);
    std::vector<bool> visitedB(n, false);

    using PQEntry = std::pair<double, int>;
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<PQEntry>> pqF, pqB;

    distF[source] = 0.0;
    distB[dest] = 0.0;
    pqF.push({0.0, source});
    pqB.push({0.0, dest});

    double bestDist = std::numeric_limits<double>::infinity();
    int meetNode = -1;

    // Build reverse adjacency for backward search
    std::vector<std::vector<Edge>> reverseAdj(n);
    for (int u = 0; u < n; u++) {
        for (const auto& edge : graph.getEdges(u)) {
            Edge rev;
            rev.to = u;
            rev.length = edge.length;
            rev.speedLimit = edge.speedLimit;
            rev.lanes = edge.lanes;
            rev.roadType = edge.roadType;
            rev.vehicleCount = edge.vehicleCount;
            reverseAdj[edge.to].push_back(rev);
        }
    }

    while (!pqF.empty() && !pqB.empty()) {
        // No unexplored path can beat bestDist once queue minimums exceed it
        double minF = pqF.top().first;
        double minB = pqB.top().first;
        if (minF + minB >= bestDist) break;


        if (!pqF.empty() && (pqF.top().first <= pqB.top().first || pqB.empty())) {
            auto [d, u] = pqF.top();
            pqF.pop();

            if (d > distF[u]) continue;

            result.nodesExplored++;
            result.explored[u] = true;
            visitedF[u] = true;


            if (visitedB[u]) {
                double totalDist = distF[u] + distB[u];
                if (totalDist < bestDist) {
                    bestDist = totalDist;
                    meetNode = u;
                }
            }

            for (const auto& edge : graph.getEdges(u)) {
                double newDist = distF[u] + edge.getWeight();
                if (newDist < distF[edge.to]) {
                    distF[edge.to] = newDist;
                    parentF[edge.to] = u;
                    pqF.push({newDist, edge.to});


                    if (visitedB[edge.to]) {
                        double total = newDist + distB[edge.to];
                        if (total < bestDist) {
                            bestDist = total;
                            meetNode = edge.to;
                        }
                    }
                }
            }
        }


        if (!pqB.empty()) {
            auto [d, u] = pqB.top();
            pqB.pop();

            if (d > distB[u]) continue;

            result.nodesExplored++;
            result.explored[u] = true;
            visitedB[u] = true;

            if (visitedF[u]) {
                double totalDist = distF[u] + distB[u];
                if (totalDist < bestDist) {
                    bestDist = totalDist;
                    meetNode = u;
                }
            }

            for (const auto& edge : reverseAdj[u]) {
                double newDist = distB[u] + edge.getWeight();
                if (newDist < distB[edge.to]) {
                    distB[edge.to] = newDist;
                    parentB[edge.to] = u;
                    pqB.push({newDist, edge.to});

                    if (visitedF[edge.to]) {
                        double total = distF[edge.to] + newDist;
                        if (total < bestDist) {
                            bestDist = total;
                            meetNode = edge.to;
                        }
                    }
                }
            }
        }
    }


    if (meetNode >= 0) {
        result.found = true;


        std::vector<int> forwardPath = reconstructPath(parentF, source, meetNode);


        std::vector<int> backwardPart;
        int cur = meetNode;
        while (cur != dest && cur != -1) {
            cur = parentB[cur];
            if (cur != -1) backwardPart.push_back(cur);
        }


        result.path = forwardPath;
        for (int node : backwardPart) {
            result.path.push_back(node);
        }

        result.totalWeight = bestDist;
        result.totalDistance = calculateDistance(graph, result.path);
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    result.computeTimeMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    return result;
}



std::vector<int> Pathfinder::reconstructPath(const std::vector<int>& parent,
                                              int source, int dest) {
    std::vector<int> path;
    int cur = dest;
    while (cur != -1) {
        path.push_back(cur);
        if (cur == source) break;
        cur = parent[cur];
    }
    std::reverse(path.begin(), path.end());


    if (path.empty() || path.front() != source) {
        return {};
    }
    return path;
}

double Pathfinder::calculateDistance(const Graph& graph, const std::vector<int>& path) {
    double total = 0.0;
    for (size_t i = 0; i + 1 < path.size(); i++) {
        total += graph.distanceBetween(path[i], path[i + 1]);
    }
    return total;
}
