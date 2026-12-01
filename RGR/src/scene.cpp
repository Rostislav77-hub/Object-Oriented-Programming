#include "scene.h"

Scene::Scene() {
    activeMesh = std::make_unique<CubeMesh>(2.0);
}

void Scene::SetMesh(std::unique_ptr<Mesh3D> mesh) {
    activeMesh = std::move(mesh);
    modelYawDeg = 0.0;
}

void Scene::UpdateAutoRotate(double deltaDeg) {
    if (!autoRotate) return;
    modelYawDeg += deltaDeg;
    while (modelYawDeg >= 360.0) modelYawDeg -= 360.0;
    while (modelYawDeg < 0.0)    modelYawDeg += 360.0;
}

Mat4 Scene::GetModelMatrix() const {
    return Mat4::RotationY(DegToRad(modelYawDeg));
}