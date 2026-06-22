#include "vec2.h"
#include <random>
#include <cmath>

Vec2 Vec2::random(double minX, double maxX, double minY, double maxY) {
    static thread_local std::mt19937 gen{std::random_device{}()};
    std::uniform_real_distribution<double> distX(minX, maxX);
    std::uniform_real_distribution<double> distY(minY, maxY);
    return {distX(gen), distY(gen)};
}

Vec2 Vec2::randomUnit() {
    static thread_local std::mt19937 gen{std::random_device{}()};
    std::uniform_real_distribution<double> dist(0.0, 2.0 * M_PI);
    double angle = dist(gen);
    return {std::cos(angle), std::sin(angle)};
}
