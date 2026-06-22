#pragma once
#include "graph.h"
#include <random>

struct MapConfig {
    int cols = 20;
    int rows = 14;
    double spacing = 80.0;
    double margin = 60.0;
    unsigned int seed = 42;
    double sideStreetRemovalRate = 0.15;
    int diagonalCount = 25;
};

class MapGenerator {
public:
    static Graph generate(const MapConfig& config = MapConfig{});
    
    static double getWorldWidth(const MapConfig& config);
    static double getWorldHeight(const MapConfig& config);
    
private:
    static void addHorizontalEdges(Graph& graph, const MapConfig& config, std::mt19937& rng);
    static void addVerticalEdges(Graph& graph, const MapConfig& config, std::mt19937& rng);
    static void addDiagonals(Graph& graph, const MapConfig& config, std::mt19937& rng);
};
