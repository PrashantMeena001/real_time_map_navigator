#pragma once
#include "vec2.h"

class Camera {
public:
    Camera(int screenW, int screenH);
    

    void pan(double screenDx, double screenDy);  // Pan by screen pixel delta
    void zoomAt(double factor, int screenX, int screenY);  // Zoom toward mouse position
    void reset(double worldW, double worldH);  // Fit entire world in view
    

    Vec2 worldToScreen(const Vec2& world) const;
    Vec2 screenToWorld(const Vec2& screen) const;
    double worldToScreenScale(double worldSize) const;
    

    double getZoom() const { return zoom_; }
    Vec2 getOffset() const { return offset_; }
    int getScreenW() const { return screenW_; }
    int getScreenH() const { return screenH_; }
    
private:
    Vec2 offset_;     // World position of top-left screen corner
    double zoom_;     // Scale: 1.0 = 1 world pixel = 1 screen pixel
    int screenW_, screenH_;
    
    static constexpr double MIN_ZOOM = 0.3;
    static constexpr double MAX_ZOOM = 3.0;
};
