#pragma once
#include "math3d.h"

enum class ProjectionMode {
    Perspective,
    Orthographic
};

struct ScreenPoint {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;      // Глибина перед камерою (> 0 означає попереду)
    bool visible = false;
};

class Camera {
private:
    double yawDeg = 35.0;
    double pitchDeg = 22.0;
    double distance = 5.0;
    double panX = 0.0;
    double panY = 0.0;
    double fovDeg = 55.0;
    ProjectionMode projMode = ProjectionMode::Perspective;

public:
    Camera() = default;

    void Reset();
    void Orbit(double deltaYawDeg, double deltaPitchDeg);
    void Zoom(double factor);
    void Pan(double dx, double dy);

    void SetProjection(ProjectionMode mode) { projMode = mode; }
    ProjectionMode GetProjection() const { return projMode; }

    double GetYaw() const { return yawDeg; }
    double GetPitch() const { return pitchDeg; }
    double GetDistance() const { return distance; }

    Mat4 GetViewMatrix() const;
    ScreenPoint Project(const Vec3& viewPoint, int viewportW, int viewportH) const;
};