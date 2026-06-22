#include "map_generator.h"
#include <random>
#include <set>

double MapGenerator::getWorldWidth(const MapConfig& config) {
    return 2.0 * config.margin + (config.cols - 1) * config.spacing;
}

double MapGenerator::getWorldHeight(const MapConfig& config) {
    return 2.0 * config.margin + (config.rows - 1) * config.spacing;
}

Graph MapGenerator::generate(const MapConfig& config) {
    Graph graph;
    std::mt19937 rng(config.seed);
    

    for (int r = 0; r < config.rows; r++) {
        for (int c = 0; c < config.cols; c++) {
            double x = config.margin + c * config.spacing;
            double y = config.margin + r * config.spacing;
            graph.addNode(Vec2(x, y));
        }
    }
    

    addHorizontalEdges(graph, config, rng);
    

    addVerticalEdges(graph, config, rng);
    

    addDiagonals(graph, config, rng);

    // Assign traffic lights where highways intersect
    for (int i = 0; i < graph.getNodeCount(); i++) {
        int highwayEdges = 0;
        for (const auto& edge : graph.getEdges(i)) {
            if (edge.roadType == RoadType::HIGHWAY) highwayEdges++;
        }
        if (highwayEdges >= 2) {
            graph.nodes[i].hasTrafficLight = true;
            // Stagger timers so they don't all flip in unison
            graph.nodes[i].lightTimer = (i % 7) * 1.0;
            graph.nodes[i].lightIsGreen = (i % 2 == 0);
        }
    }
    
    return graph;
}

void MapGenerator::addHorizontalEdges(Graph& graph, const MapConfig& config, std::mt19937& rng) {
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    
    for (int r = 0; r < config.rows; r++) {
        for (int c = 0; c < config.cols - 1; c++) {
            int nodeA = r * config.cols + c;
            int nodeB = r * config.cols + (c + 1);
            
            RoadType type;
            if (r == 0 || r == config.rows - 1 || r == config.rows / 2) {
                type = RoadType::HIGHWAY;
            } else if (r % 3 == 0) {
                type = RoadType::MAIN;
            } else {
                type = RoadType::SIDE;
            }
            

            if (type == RoadType::SIDE && prob(rng) < config.sideStreetRemovalRate) {
                continue;
            }
            
            graph.addBidirectionalEdge(nodeA, nodeB, type);
        }
    }
}

void MapGenerator::addVerticalEdges(Graph& graph, const MapConfig& config, std::mt19937& rng) {
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    
    for (int r = 0; r < config.rows - 1; r++) {
        for (int c = 0; c < config.cols; c++) {
            int nodeA = r * config.cols + c;
            int nodeB = (r + 1) * config.cols + c;
            
            RoadType type;
            if (c == 0 || c == config.cols - 1 || c == config.cols / 2) {
                type = RoadType::HIGHWAY;
            } else if (c % 4 == 0) {
                type = RoadType::MAIN;
            } else {
                type = RoadType::SIDE;
            }
            

            if (type == RoadType::SIDE && prob(rng) < config.sideStreetRemovalRate) {
                continue;
            }
            
            graph.addBidirectionalEdge(nodeA, nodeB, type);
        }
    }
}

void MapGenerator::addDiagonals(Graph& graph, const MapConfig& config, std::mt19937& rng) {
    std::uniform_int_distribution<int> rowDist(0, config.rows - 2);
    std::uniform_int_distribution<int> colDist(0, config.cols - 2);
    

    std::set<std::pair<int, int>> existingDiagonals;
    
    int added = 0;
    int attempts = 0;
    int maxAttempts = config.diagonalCount * 4;
    
    while (added < config.diagonalCount && attempts < maxAttempts) {
        attempts++;
        
        int r = rowDist(rng);
        int c = colDist(rng);
        
        int nodeA, nodeB;
        
        if (added % 2 == 0) {

            nodeA = r * config.cols + c;
            nodeB = (r + 1) * config.cols + (c + 1);
        } else {

            nodeA = r * config.cols + (c + 1);
            nodeB = (r + 1) * config.cols + c;
        }
        

        auto key = std::make_pair(std::min(nodeA, nodeB), std::max(nodeA, nodeB));
        if (existingDiagonals.count(key)) {
            continue;
        }
        
        existingDiagonals.insert(key);
        graph.addBidirectionalEdge(nodeA, nodeB, RoadType::MAIN);
        added++;
    }
}
