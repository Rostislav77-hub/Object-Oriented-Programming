#pragma once
#include "math3d.h"
#include <string>
#include <vector>

struct Face {
    int i0 = 0;
    int i1 = 0;
    int i2 = 0;
};

// Абстрактний базовий клас тривимірної полігональної моделі
class Mesh3D {
protected:
    std::vector<Vec3> vertices;
    std::vector<Face> faces;
    std::wstring name;

    void AddQuad(int a, int b, int c, int d);

public:
    virtual ~Mesh3D() = default;

    virtual void Build() = 0;

    const std::vector<Vec3>& GetVertices() const { return vertices; }
    const std::vector<Face>& GetFaces() const { return faces; }
    const std::wstring& GetName() const { return name; }

    void NormalizeToUnitBounds();
};

class CubeMesh : public Mesh3D {
private:
    double size;

public:
    explicit CubeMesh(double size_ = 2.0);
    void Build() override;
};

class PyramidMesh : public Mesh3D {
private:
    double baseSize;
    double height;

public:
    PyramidMesh(double baseSize_ = 2.2, double height_ = 2.0);
    void Build() override;
};

class OctahedronMesh : public Mesh3D {
private:
    double radius;

public:
    explicit OctahedronMesh(double radius_ = 1.6);
    void Build() override;
};

class SphereMesh : public Mesh3D {
private:
    double radius;
    int stacks;
    int slices;

public:
    SphereMesh(double radius_ = 1.4, int stacks_ = 16, int slices_ = 24);
    void Build() override;
};

class TorusMesh : public Mesh3D {
private:
    double majorRadius;
    double minorRadius;
    int majorSegments;
    int minorSegments;

public:
    TorusMesh(double majorRadius_ = 1.25, double minorRadius_ = 0.45,
              int majorSegments_ = 28, int minorSegments_ = 16);
    void Build() override;
};

// Модель, завантажена із зовнішнього файлу Wavefront (.obj)
class ObjMesh : public Mesh3D {
public:
    ObjMesh(std::wstring modelName, std::vector<Vec3> verts, std::vector<Face> tris);
    void Build() override;
};