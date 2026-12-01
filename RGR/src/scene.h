#pragma once
#include "camera.h"
#include "mesh.h"
#include <memory>

struct ColorRGB {
    unsigned char r = 70;
    unsigned char g = 145;
    unsigned char b = 235;
};

enum class RenderMode {
    Wireframe,
    Solid,
    SolidWireframe
};

class Scene {
private:
    std::unique_ptr<Mesh3D> activeMesh;
    Camera camera;
    RenderMode renderMode = RenderMode::SolidWireframe;
    ColorRGB baseColor = { 70, 145, 235 };
    bool showAxes = true;
    bool showGrid = true;
    bool backfaceCulling = true;
    bool autoRotate = false;
    double modelYawDeg = 0.0;
    Vec3 lightDirView = Vec3(0.42, 0.72, 0.55).Normalized();

public:
    Scene();

    void SetMesh(std::unique_ptr<Mesh3D> mesh);
    const Mesh3D* GetMesh() const { return activeMesh.get(); }

    Camera& GetCamera() { return camera; }
    const Camera& GetCamera() const { return camera; }

    void SetRenderMode(RenderMode mode) { renderMode = mode; }
    RenderMode GetRenderMode() const { return renderMode; }

    void SetBaseColor(ColorRGB color) { baseColor = color; }
    ColorRGB GetBaseColor() const { return baseColor; }

    void SetShowAxes(bool v) { showAxes = v; }
    bool GetShowAxes() const { return showAxes; }

    void SetShowGrid(bool v) { showGrid = v; }
    bool GetShowGrid() const { return showGrid; }

    void SetBackfaceCulling(bool v) { backfaceCulling = v; }
    bool GetBackfaceCulling() const { return backfaceCulling; }

    void SetAutoRotate(bool v) { autoRotate = v; }
    bool GetAutoRotate() const { return autoRotate; }

    void ResetModelRotation() { modelYawDeg = 0.0; }
    void UpdateAutoRotate(double deltaDeg);

    Mat4 GetModelMatrix() const;
    Vec3 GetLightDirView() const { return lightDirView; }
};