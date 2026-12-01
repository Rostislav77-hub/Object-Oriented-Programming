#pragma once
#include <cmath>

inline constexpr double kPi = 3.14159265358979323846;

inline double DegToRad(double deg) {
    return deg * kPi / 180.0;
}

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3() = default;
    Vec3(double x_, double y_, double z_) : x(x_), y(y_), z(z_) {}

    Vec3 operator+(const Vec3& rhs) const { return { x + rhs.x, y + rhs.y, z + rhs.z }; }
    Vec3 operator-(const Vec3& rhs) const { return { x - rhs.x, y - rhs.y, z - rhs.z }; }
    Vec3 operator-() const { return { -x, -y, -z }; }
    Vec3 operator*(double s) const { return { x * s, y * s, z * s }; }
    Vec3 operator/(double s) const { return { x / s, y / s, z / s }; }

    double Length() const;
    Vec3 Normalized() const;

    static double Dot(const Vec3& a, const Vec3& b);
    static Vec3 Cross(const Vec3& a, const Vec3& b);
};

struct Mat4 {
    double m[4][4] = {};

    static Mat4 Identity();
    static Mat4 Translation(double tx, double ty, double tz);
    static Mat4 Scaling(double sx, double sy, double sz);
    static Mat4 RotationX(double radians);
    static Mat4 RotationY(double radians);
    static Mat4 RotationZ(double radians);

    Mat4 operator*(const Mat4& rhs) const;
    Vec3 TransformPoint(const Vec3& v) const;
    Vec3 TransformVector(const Vec3& v) const;
};