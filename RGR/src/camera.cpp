#include "camera.h"
#include <algorithm>
#include <cmath>

void Camera::Reset() {
    yawDeg = 35.0;
    pitchDeg = 22.0;
    distance = 5.0;
    panX = 0.0;
    panY = 0.0;
}

void Camera::Orbit(double deltaYawDeg, double deltaPitchDeg) {
    yawDeg += deltaYawDeg;
    while (yawDeg >= 360.0) yawDeg -= 360.0;
    while (yawDeg < 0.0)    yawDeg += 360.0;
    pitchDeg = std::clamp(pitchDeg + deltaPitchDeg, -89.0, 89.0);
}

void Camera::Zoom(double factor) {
    distance = std::clamp(distance * factor, 1.8, 25.0);
}

void Camera::Pan(double dx, double dy) {
    double scale = distance * 0.0022;
    panX += dx * scale;
    panY -= dy * scale;
}

Mat4 Camera::GetViewMatrix() const {
    Mat4 rotY = Mat4::RotationY(DegToRad(-yawDeg));
    Mat4 rotX = Mat4::RotationX(DegToRad(pitchDeg));
    Mat4 trans = Mat4::Translation(panX, panY, -distance);
    return trans * rotX * rotY;
}

ScreenPoint Camera::Project(const Vec3& viewPoint, int viewportW, int viewportH) const {
    ScreenPoint sp;
    if (viewportW <= 0 || viewportH <= 0) {
        return sp;
    }

    double minDim = static_cast<double>(std::min(viewportW, viewportH));
    double cx = viewportW * 0.5;
    double cy = viewportH * 0.5;
    double depth = -viewPoint.z;

    if (projMode == ProjectionMode::Perspective) {
        if (depth < 0.15) {
            return sp;
        }
        double focal = (minDim * 0.5) / std::tan(DegToRad(fovDeg * 0.5));
        sp.x = cx + (viewPoint.x * focal) / depth;
        sp.y = cy - (viewPoint.y * focal) / depth;
        sp.z = depth;
        sp.visible = true;
    } else {
        double scale = minDim / (distance * 0.85);
        sp.x = cx + viewPoint.x * scale;
        sp.y = cy - viewPoint.y * scale;
        sp.z = depth;
        sp.visible = true;
    }

    return sp;
}