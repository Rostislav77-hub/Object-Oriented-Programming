#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "scene.h"

class Renderer3D {
private:
    void DrawGrid(HDC hdc, int w, int h, const Camera& cam, const Mat4& view) const;
    void DrawAxes(HDC hdc, int w, int h, const Camera& cam, const Mat4& view) const;
    int  DrawMesh(HDC hdc, int w, int h, const Scene& scene, const Mat4& view) const;
    void DrawHud(HDC hdc, int w, int h, const Scene& scene, int drawnFaces) const;

    static void DrawSegment3D(HDC hdc, const Camera& cam, const Mat4& view,
                              const Vec3& a, const Vec3& b, int w, int h);

public:
    void Render(HDC targetHdc, int width, int height, const Scene& scene) const;
};