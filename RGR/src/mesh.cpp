#include "mesh.h"
#include <algorithm>
#include <cmath>
#include <utility>

void Mesh3D::AddQuad(int a, int b, int c, int d) {
    faces.push_back({ a, b, c });
    faces.push_back({ a, c, d });
}

void Mesh3D::NormalizeToUnitBounds() {
    if (vertices.empty()) return;

    Vec3 minV = vertices[0];
    Vec3 maxV = vertices[0];
    for (const auto& v : vertices) {
        minV.x = std::min(minV.x, v.x);
        minV.y = std::min(minV.y, v.y);
        minV.z = std::min(minV.z, v.z);
        maxV.x = std::max(maxV.x, v.x);
        maxV.y = std::max(maxV.y, v.y);
        maxV.z = std::max(maxV.z, v.z);
    }

    Vec3 center = (minV + maxV) * 0.5;
    double spanX = maxV.x - minV.x;
    double spanY = maxV.y - minV.y;
    double spanZ = maxV.z - minV.z;
    double maxSpan = std::max({ spanX, spanY, spanZ });
    double scale = (maxSpan > 1e-6) ? (2.6 / maxSpan) : 1.0;

    for (auto& v : vertices) {
        v = (v - center) * scale;
    }
}

// --- CubeMesh ---
CubeMesh::CubeMesh(double size_) : size(size_) {
    name = L"Куб";
    Build();
}

void CubeMesh::Build() {
    vertices.clear();
    faces.clear();

    double h = size * 0.5;
    vertices = {
        { -h, -h,  h }, // 0: передня нижня ліва
        {  h, -h,  h }, // 1: передня нижня права
        {  h,  h,  h }, // 2: передня верхня права
        { -h,  h,  h }, // 3: передня верхня ліва
        { -h, -h, -h }, // 4: задня нижня ліва
        {  h, -h, -h }, // 5: задня нижня права
        {  h,  h, -h }, // 6: задня верхня права
        { -h,  h, -h }  // 7: задня верхня ліва
    };

    // Обхід вершин проти годинникової стрілки при погляді ззовні
    AddQuad(0, 1, 2, 3); // +Z (передня)
    AddQuad(5, 4, 7, 6); // -Z (задня)
    AddQuad(1, 5, 6, 2); // +X (права)
    AddQuad(4, 0, 3, 7); // -X (ліва)
    AddQuad(3, 2, 6, 7); // +Y (верхня)
    AddQuad(4, 5, 1, 0); // -Y (нижня)
}

// --- PyramidMesh ---
PyramidMesh::PyramidMesh(double baseSize_, double height_)
    : baseSize(baseSize_), height(height_) {
    name = L"Піраміда";
    Build();
}

void PyramidMesh::Build() {
    vertices.clear();
    faces.clear();

    double s = baseSize * 0.5;
    double h = height * 0.5;
    vertices = {
        { -s, -h,  s }, // 0
        {  s, -h,  s }, // 1
        {  s, -h, -s }, // 2
        { -s, -h, -s }, // 3
        {  0,  h,  0 }  // 4: вершина
    };

    faces.push_back({ 0, 1, 4 }); // передня грань
    faces.push_back({ 1, 2, 4 }); // права грань
    faces.push_back({ 2, 3, 4 }); // задня грань
    faces.push_back({ 3, 0, 4 }); // ліва грань
    AddQuad(3, 2, 1, 0);          // основа (-Y)
}

// --- OctahedronMesh ---
OctahedronMesh::OctahedronMesh(double radius_) : radius(radius_) {
    name = L"Октаедр";
    Build();
}

void OctahedronMesh::Build() {
    vertices.clear();
    faces.clear();

    double r = radius;
    vertices = {
        {  0.0,  r,   0.0 }, // 0: верх
        {  0.0, -r,   0.0 }, // 1: низ
        {  0.0,  0.0,  r  }, // 2: +Z
        {  r,    0.0, 0.0 }, // 3: +X
        {  0.0,  0.0, -r  }, // 4: -Z
        { -r,    0.0, 0.0 }  // 5: -X
    };

    // Верхня половина
    faces.push_back({ 2, 3, 0 });
    faces.push_back({ 3, 4, 0 });
    faces.push_back({ 4, 5, 0 });
    faces.push_back({ 5, 2, 0 });

    // Нижня половина
    faces.push_back({ 3, 2, 1 });
    faces.push_back({ 4, 3, 1 });
    faces.push_back({ 5, 4, 1 });
    faces.push_back({ 2, 5, 1 });
}

// --- SphereMesh ---
SphereMesh::SphereMesh(double radius_, int stacks_, int slices_)
    : radius(radius_), stacks(std::max(4, stacks_)), slices(std::max(6, slices_)) {
    name = L"Сфера";
    Build();
}

void SphereMesh::Build() {
    vertices.clear();
    faces.clear();

    int cols = slices + 1;
    for (int i = 0; i <= stacks; ++i) {
        double phi = kPi * static_cast<double>(i) / stacks;
        double sinPhi = std::sin(phi);
        double cosPhi = std::cos(phi);

        for (int j = 0; j <= slices; ++j) {
            double theta = 2.0 * kPi * static_cast<double>(j) / slices;
            double x = radius * sinPhi * std::cos(theta);
            double y = radius * cosPhi;
            double z = radius * sinPhi * std::sin(theta);
            vertices.emplace_back(x, y, z);
        }
    }

    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            int a = i * cols + j;
            int b = a + 1;
            int c = (i + 1) * cols + j + 1;
            int d = (i + 1) * cols + j;

            if (i != 0) {
                faces.push_back({ a, b, c });
            }
            if (i != stacks - 1) {
                faces.push_back({ a, c, d });
            }
        }
    }
}

// --- TorusMesh ---
TorusMesh::TorusMesh(double majorRadius_, double minorRadius_,
                     int majorSegments_, int minorSegments_)
    : majorRadius(majorRadius_),
      minorRadius(minorRadius_),
      majorSegments(std::max(8, majorSegments_)),
      minorSegments(std::max(6, minorSegments_)) {
    name = L"Тор";
    Build();
}

void TorusMesh::Build() {
    vertices.clear();
    faces.clear();

    for (int i = 0; i < majorSegments; ++i) {
        double u = 2.0 * kPi * static_cast<double>(i) / majorSegments;
        double cosU = std::cos(u);
        double sinU = std::sin(u);

        for (int j = 0; j < minorSegments; ++j) {
            double v = 2.0 * kPi * static_cast<double>(j) / minorSegments;
            double cosV = std::cos(v);
            double sinV = std::sin(v);

            double ring = majorRadius + minorRadius * cosV;
            double x = ring * cosU;
            double y = minorRadius * sinV;
            double z = ring * sinU;
            vertices.emplace_back(x, y, z);
        }
    }

    for (int i = 0; i < majorSegments; ++i) {
        int nextI = (i + 1) % majorSegments;
        for (int j = 0; j < minorSegments; ++j) {
            int nextJ = (j + 1) % minorSegments;

            int p00 = i * minorSegments + j;
            int p01 = i * minorSegments + nextJ;
            int p11 = nextI * minorSegments + nextJ;
            int p10 = nextI * minorSegments + j;

            AddQuad(p00, p01, p11, p10);
        }
    }
}

// --- ObjMesh ---
ObjMesh::ObjMesh(std::wstring modelName, std::vector<Vec3> verts, std::vector<Face> tris) {
    name = std::move(modelName);
    vertices = std::move(verts);
    faces = std::move(tris);
    Build();
}

void ObjMesh::Build() {
    NormalizeToUnitBounds();
}