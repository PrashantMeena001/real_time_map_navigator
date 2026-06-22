#pragma once
#include <cmath>

struct Vec2 {
    double x, y;

    Vec2() : x(0.0), y(0.0) {}
    Vec2(double x, double y) : x(x), y(y) {}


    inline Vec2 operator+(const Vec2& other) const { return {x + other.x, y + other.y}; }
    inline Vec2 operator-(const Vec2& other) const { return {x - other.x, y - other.y}; }
    inline Vec2 operator*(double scalar) const { return {x * scalar, y * scalar}; }
    inline Vec2 operator/(double scalar) const { return {x / scalar, y / scalar}; }


    inline Vec2& operator+=(const Vec2& other) { x += other.x; y += other.y; return *this; }
    inline Vec2& operator-=(const Vec2& other) { x -= other.x; y -= other.y; return *this; }
    inline Vec2& operator*=(double scalar) { x *= scalar; y *= scalar; return *this; }


    inline double dot(const Vec2& other) const { return x * other.x + y * other.y; }
    inline double cross(const Vec2& other) const { return x * other.y - y * other.x; }
    inline double length() const { return std::sqrt(x * x + y * y); }
    inline double lengthSq() const { return x * x + y * y; }
    inline Vec2 normalized() const {
        double len = length();
        if (len == 0.0) return {0.0, 0.0};
        return {x / len, y / len};
    }
    inline double distance(const Vec2& other) const { return (*this - other).length(); }
    inline double distanceSq(const Vec2& other) const { return (*this - other).lengthSq(); }


    static Vec2 random(double minX, double maxX, double minY, double maxY);
    static Vec2 randomUnit();
};


inline Vec2 operator*(double scalar, const Vec2& v) { return {v.x * scalar, v.y * scalar}; }
