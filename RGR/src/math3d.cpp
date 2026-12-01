#include "math3d.h"

double Vec3::Length() const {
    return std::sqrt(x * x + y * y + z * z);
}

Vec3 Vec3::Normalized() const {
    double len = Length();
    if (len < 1e-9) {
        return { 0.0, 0.0, 0.0 };
    }
    return { x / len, y / len, z / len };
}

double Vec3::Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Vec3::Cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Mat4 Mat4::Identity() {
    Mat4 res;
    for (int i = 0; i < 4; ++i) {
        res.m[i][i] = 1.0;
    }
    return res;
}

Mat4 Mat4::Translation(double tx, double ty, double tz) {
    Mat4 res = Identity();
    res.m[0][3] = tx;
    res.m[1][3] = ty;
    res.m[2][3] = tz;
    return res;
}

Mat4 Mat4::Scaling(double sx, double sy, double sz) {
    Mat4 res = Identity();
    res.m[0][0] = sx;
    res.m[1][1] = sy;
    res.m[2][2] = sz;
    return res;
}

Mat4 Mat4::RotationX(double radians) {
    Mat4 res = Identity();
    double c = std::cos(radians);
    double s = std::sin(radians);
    res.m[1][1] =  c;
    res.m[1][2] = -s;
    res.m[2][1] =  s;
    res.m[2][2] =  c;
    return res;
}

Mat4 Mat4::RotationY(double radians) {
    Mat4 res = Identity();
    double c = std::cos(radians);
    double s = std::sin(radians);
    res.m[0][0] =  c;
    res.m[0][2] =  s;
    res.m[2][0] = -s;
    res.m[2][2] =  c;
    return res;
}

Mat4 Mat4::RotationZ(double radians) {
    Mat4 res = Identity();
    double c = std::cos(radians);
    double s = std::sin(radians);
    res.m[0][0] =  c;
    res.m[0][1] = -s;
    res.m[1][0] =  s;
    res.m[1][1] =  c;
    return res;
}

Mat4 Mat4::operator*(const Mat4& rhs) const {
    Mat4 res;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            double sum = 0.0;
            for (int k = 0; k < 4; ++k) {
                sum += m[r][k] * rhs.m[k][c];
            }
            res.m[r][c] = sum;
        }
    }
    return res;
}

Vec3 Mat4::TransformPoint(const Vec3& v) const {
    double x = m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3];
    double y = m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3];
    double z = m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3];
    double w = m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3];
    if (std::fabs(w) > 1e-9 && std::fabs(w - 1.0) > 1e-9) {
        return { x / w, y / w, z / w };
    }
    return { x, y, z };
}

Vec3 Mat4::TransformVector(const Vec3& v) const {
    return {
        m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z,
        m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
        m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z
    };
}