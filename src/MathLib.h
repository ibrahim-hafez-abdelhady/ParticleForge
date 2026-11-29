// MathLib.h
// Our own small math library (written by hand instead of using GLM).
// Matrices are stored column-major, which is the layout OpenGL expects.
#pragma once
#include <cmath>
#include <cstdint>

namespace pm {

const float PI = 3.14159265358979f;

inline float radians(float degrees) { return degrees * PI / 180.0f; }
inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }

// ---------------------------------------------------------------- Vec3
struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
};

inline Vec3 operator+(const Vec3& a, const Vec3& b) { return Vec3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline Vec3 operator-(const Vec3& a, const Vec3& b) { return Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline Vec3 operator*(const Vec3& a, float s)       { return Vec3(a.x * s, a.y * s, a.z * s); }
inline Vec3 operator*(float s, const Vec3& a)       { return a * s; }

inline float dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(a.y * b.z - a.z * b.y,
                a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x);
}

inline float length(const Vec3& a) { return std::sqrt(dot(a, a)); }

inline Vec3 normalize(const Vec3& a) {
    float len = length(a);
    if (len < 1e-8f) return Vec3(0, 0, 0);
    return a * (1.0f / len);
}

// ---------------------------------------------------------------- Mat4
// Element (row r, column c) is stored at m[c * 4 + r].
struct Mat4 {
    float m[16];

    Mat4() { for (int i = 0; i < 16; ++i) m[i] = 0.0f; }

    static Mat4 identity() {
        Mat4 r;
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    float&       at(int row, int col)       { return m[col * 4 + row]; }
    const float& at(int row, int col) const { return m[col * 4 + row]; }
};

inline Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 r;
    for (int col = 0; col < 4; ++col)
        for (int row = 0; row < 4; ++row) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) sum += a.at(row, k) * b.at(k, col);
            r.at(row, col) = sum;
        }
    return r;
}

// Perspective projection (same formula as gluPerspective).
inline Mat4 perspective(float fovYRadians, float aspect, float zNear, float zFar) {
    float f = 1.0f / std::tan(fovYRadians * 0.5f);
    Mat4 r;
    r.at(0, 0) = f / aspect;
    r.at(1, 1) = f;
    r.at(2, 2) = (zFar + zNear) / (zNear - zFar);
    r.at(2, 3) = (2.0f * zFar * zNear) / (zNear - zFar);
    r.at(3, 2) = -1.0f;
    return r;
}

// View matrix: camera at 'eye' looking at 'center' (same formula as gluLookAt).
inline Mat4 lookAt(const Vec3& eye, const Vec3& center, const Vec3& up) {
    Vec3 f = normalize(center - eye);   // forward
    Vec3 s = normalize(cross(f, up));   // right
    Vec3 u = cross(s, f);               // true up

    Mat4 r = Mat4::identity();
    r.at(0, 0) = s.x;  r.at(0, 1) = s.y;  r.at(0, 2) = s.z;
    r.at(1, 0) = u.x;  r.at(1, 1) = u.y;  r.at(1, 2) = u.z;
    r.at(2, 0) = -f.x; r.at(2, 1) = -f.y; r.at(2, 2) = -f.z;
    r.at(0, 3) = -dot(s, eye);
    r.at(1, 3) = -dot(u, eye);
    r.at(2, 3) =  dot(f, eye);
    return r;
}

// ---------------------------------------------------------------- Random
// Small xorshift random generator for CPU-side initialisation.
struct Random {
    uint32_t state;
    explicit Random(uint32_t seed = 12345u) : state(seed ? seed : 1u) {}

    uint32_t nextUInt() {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }
    // Uniform float in [0, 1).
    float next() { return (nextUInt() >> 8) * (1.0f / 16777216.0f); }
    float range(float lo, float hi) { return lo + (hi - lo) * next(); }
};

} // namespace pm
