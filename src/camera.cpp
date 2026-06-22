#include "camera.h"
#include <algorithm>
#include <cmath>

Camera::Camera(int screenW, int screenH)
    : offset_(0, 0), zoom_(1.0), screenW_(screenW), screenH_(screenH) {}

void Camera::pan(double screenDx, double screenDy) {

    offset_.x -= screenDx / zoom_;
    offset_.y -= screenDy / zoom_;
}

void Camera::zoomAt(double factor, int screenX, int screenY) {
    // Zoom toward cursor: preserve the world point under the mouse
    Vec2 worldBefore = screenToWorld(Vec2(screenX, screenY));
    
    // Apply zoom
    zoom_ *= factor;
    zoom_ = std::max(MIN_ZOOM, std::min(MAX_ZOOM, zoom_));
    

    Vec2 worldAfter = screenToWorld(Vec2(screenX, screenY));
    

    offset_.x -= (worldAfter.x - worldBefore.x);
    offset_.y -= (worldAfter.y - worldBefore.y);
}

void Camera::reset(double worldW, double worldH) {

    double scaleX = screenW_ / worldW;
    double scaleY = screenH_ / worldH;
    zoom_ = std::min(scaleX, scaleY) * 0.92;
    zoom_ = std::max(MIN_ZOOM, std::min(MAX_ZOOM, zoom_));
    

    offset_.x = -(screenW_ / zoom_ - worldW) / 2.0;
    offset_.y = -(screenH_ / zoom_ - worldH) / 2.0;
}

Vec2 Camera::worldToScreen(const Vec2& world) const {
    return Vec2(
        (world.x - offset_.x) * zoom_,
        (world.y - offset_.y) * zoom_
    );
}

Vec2 Camera::screenToWorld(const Vec2& screen) const {
    return Vec2(
        screen.x / zoom_ + offset_.x,
        screen.y / zoom_ + offset_.y
    );
}

double Camera::worldToScreenScale(double worldSize) const {
    return worldSize * zoom_;
}
