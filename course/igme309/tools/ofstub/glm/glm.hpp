#pragma once
// Minimal GLM-compatible subset used by the IGME 309 stub build. Column-major like GLM.
// Only for compile-checking and headless tests; the real build uses the GLM that ships with openFrameworks.
#include <cmath>
#include <algorithm>
#include <cstring>

namespace glm {

struct vec3; struct vec4;

struct vec2 {
    float x = 0, y = 0;
    vec2() {}
    vec2(float v) : x(v), y(v) {}
    vec2(float x_, float y_) : x(x_), y(y_) {}
    explicit vec2(const vec3& v);
    float& operator[](int i) { return i == 0 ? x : y; }
    const float& operator[](int i) const { return i == 0 ? x : y; }
    vec2& operator+=(const vec2& o) { x += o.x; y += o.y; return *this; }
    vec2& operator-=(const vec2& o) { x -= o.x; y -= o.y; return *this; }
    vec2& operator*=(float s) { x *= s; y *= s; return *this; }
    vec2& operator*=(const vec2& o) { x *= o.x; y *= o.y; return *this; }
    vec2& operator/=(float s) { x /= s; y /= s; return *this; }
};
struct vec3 {
    float x = 0, y = 0, z = 0;
    vec3() {}
    vec3(float v) : x(v), y(v), z(v) {}
    vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    vec3(const vec2& v, float z_) : x(v.x), y(v.y), z(z_) {}
    explicit vec3(const vec4& v);
    float& operator[](int i) { return i == 0 ? x : (i == 1 ? y : z); }
    const float& operator[](int i) const { return i == 0 ? x : (i == 1 ? y : z); }
    vec3& operator+=(const vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    vec3& operator-=(const vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
    vec3& operator*=(const vec3& o) { x *= o.x; y *= o.y; z *= o.z; return *this; }
    vec3& operator/=(float s) { x /= s; y /= s; z /= s; return *this; }
};
struct vec4 {
    float x = 0, y = 0, z = 0, w = 0;
    vec4() {}
    vec4(float v) : x(v), y(v), z(v), w(v) {}
    vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    vec4(const vec3& v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
    float& operator[](int i) { return i == 0 ? x : (i == 1 ? y : (i == 2 ? z : w)); }
    const float& operator[](int i) const { return i == 0 ? x : (i == 1 ? y : (i == 2 ? z : w)); }
    vec4& operator+=(const vec4& o) { x += o.x; y += o.y; z += o.z; w += o.w; return *this; }
    vec4& operator-=(const vec4& o) { x -= o.x; y -= o.y; z -= o.z; w -= o.w; return *this; }
    vec4& operator*=(float s) { x *= s; y *= s; z *= s; w *= s; return *this; }
    vec4& operator/=(float s) { x /= s; y /= s; z /= s; w /= s; return *this; }
};
inline vec2::vec2(const vec3& v) : x(v.x), y(v.y) {}
inline vec3::vec3(const vec4& v) : x(v.x), y(v.y), z(v.z) {}

#define IGME_VEC_OPS(V) \
    inline V operator+(V a, const V& b) { return a += b; } \
    inline V operator-(V a, const V& b) { return a -= b; } \
    inline V operator*(V a, float s) { return a *= s; } \
    inline V operator*(float s, V a) { return a *= s; } \
    inline V operator/(V a, float s) { return a /= s; } \
    inline bool operator==(const V& a, const V& b) { return !std::memcmp(&a, &b, sizeof(V)); } \
    inline bool operator!=(const V& a, const V& b) { return !(a == b); }
IGME_VEC_OPS(vec2) IGME_VEC_OPS(vec3) IGME_VEC_OPS(vec4)
#undef IGME_VEC_OPS
inline vec2 operator-(const vec2& a) { return vec2(-a.x, -a.y); }
inline vec3 operator-(const vec3& a) { return vec3(-a.x, -a.y, -a.z); }
inline vec4 operator-(const vec4& a) { return vec4(-a.x, -a.y, -a.z, -a.w); }
inline vec2 operator*(vec2 a, const vec2& b) { return a *= b; }
inline vec3 operator*(vec3 a, const vec3& b) { return a *= b; }
inline vec2 operator/(const vec2& a, const vec2& b) { return vec2(a.x / b.x, a.y / b.y); }

inline float dot(const vec2& a, const vec2& b) { return a.x * b.x + a.y * b.y; }
inline float dot(const vec3& a, const vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float dot(const vec4& a, const vec4& b) { return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w; }
inline float length(const vec2& a) { return std::sqrt(dot(a, a)); }
inline float length(const vec3& a) { return std::sqrt(dot(a, a)); }
inline float length(const vec4& a) { return std::sqrt(dot(a, a)); }
inline float distance(const vec2& a, const vec2& b) { return length(a - b); }
inline float distance(const vec3& a, const vec3& b) { return length(a - b); }
inline vec2 normalize(const vec2& a) { float l = length(a); return l > 0 ? a / l : a; }
inline vec3 normalize(const vec3& a) { float l = length(a); return l > 0 ? a / l : a; }
inline vec4 normalize(const vec4& a) { float l = length(a); return l > 0 ? a / l : a; }
inline vec3 cross(const vec3& a, const vec3& b) { return vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline vec2 mix(const vec2& a, const vec2& b, float t) { return a + (b - a) * t; }
inline vec3 mix(const vec3& a, const vec3& b, float t) { return a + (b - a) * t; }
inline vec3 min(const vec3& a, const vec3& b) { return { std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z) }; }
inline vec3 max(const vec3& a, const vec3& b) { return { std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z) }; }
inline float clamp(float v, float lo, float hi) { return std::min(std::max(v, lo), hi); }
inline vec2 clamp(const vec2& v, const vec2& lo, const vec2& hi) { return vec2(clamp(v.x, lo.x, hi.x), clamp(v.y, lo.y, hi.y)); }
inline float radians(float d) { return d * 3.14159265358979f / 180.f; }
inline float degrees(float r) { return r * 180.f / 3.14159265358979f; }
inline float abs(float v) { return std::fabs(v); }

// ---- matrices: column-major, m[col][row] ---------------------------------
struct mat3 {
    vec3 c[3];
    mat3() {}
    mat3(float d) { c[0] = vec3(d, 0, 0); c[1] = vec3(0, d, 0); c[2] = vec3(0, 0, d); }
    vec3& operator[](int i) { return c[i]; }
    const vec3& operator[](int i) const { return c[i]; }
};
struct mat4 {
    vec4 c[4];
    mat4() {}
    mat4(float d) { c[0] = vec4(d, 0, 0, 0); c[1] = vec4(0, d, 0, 0); c[2] = vec4(0, 0, d, 0); c[3] = vec4(0, 0, 0, d); }
    vec4& operator[](int i) { return c[i]; }
    const vec4& operator[](int i) const { return c[i]; }
};
inline vec3 operator*(const mat3& m, const vec3& v) { return m[0] * v.x + m[1] * v.y + m[2] * v.z; }
inline mat3 operator*(const mat3& a, const mat3& b) { mat3 r; for (int i = 0; i < 3; i++) r[i] = a * b[i]; return r; }
inline mat3 operator+(const mat3& a, const mat3& b) { mat3 r; for (int i = 0; i < 3; i++) r[i] = a[i] + b[i]; return r; }
inline vec4 operator*(const mat4& m, const vec4& v) { return m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3] * v.w; }
inline mat4 operator*(const mat4& a, const mat4& b) { mat4 r; for (int i = 0; i < 4; i++) r[i] = a * b[i]; return r; }
inline mat4 operator+(const mat4& a, const mat4& b) { mat4 r; for (int i = 0; i < 4; i++) r[i] = a[i] + b[i]; return r; }
inline mat4 operator*(const mat4& a, float s) { mat4 r; for (int i = 0; i < 4; i++) r[i] = a[i] * s; return r; }
inline mat4 transpose(const mat4& m) { mat4 r; for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) r[i][j] = m[j][i]; return r; }
inline mat4 translate(const mat4& m, const vec3& v) { mat4 t(1); t[3] = vec4(v, 1); return m * t; }
inline mat4 scale(const mat4& m, const vec3& v) { mat4 s(1); s[0][0] = v.x; s[1][1] = v.y; s[2][2] = v.z; return m * s; }
inline mat4 rotate(const mat4& m, float angle, const vec3& axisIn) {
    vec3 a = normalize(axisIn); float c = std::cos(angle), s = std::sin(angle), t = 1 - c;
    mat4 r(1);
    r[0][0] = c + a.x * a.x * t;       r[0][1] = a.y * a.x * t + a.z * s; r[0][2] = a.z * a.x * t - a.y * s;
    r[1][0] = a.x * a.y * t - a.z * s; r[1][1] = c + a.y * a.y * t;       r[1][2] = a.z * a.y * t + a.x * s;
    r[2][0] = a.x * a.z * t + a.y * s; r[2][1] = a.y * a.z * t - a.x * s; r[2][2] = c + a.z * a.z * t;
    return m * r;
}
inline mat4 inverse(const mat4& m) {        // general 4x4 inverse by cofactors (MESA-style)
    float a[16]; for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) a[i * 4 + j] = m[i][j];
    float inv[16];
    inv[0] =  a[5]*a[10]*a[15] - a[5]*a[11]*a[14] - a[9]*a[6]*a[15] + a[9]*a[7]*a[14] + a[13]*a[6]*a[11] - a[13]*a[7]*a[10];
    inv[4] = -a[4]*a[10]*a[15] + a[4]*a[11]*a[14] + a[8]*a[6]*a[15] - a[8]*a[7]*a[14] - a[12]*a[6]*a[11] + a[12]*a[7]*a[10];
    inv[8] =  a[4]*a[9]*a[15] - a[4]*a[11]*a[13] - a[8]*a[5]*a[15] + a[8]*a[7]*a[13] + a[12]*a[5]*a[11] - a[12]*a[7]*a[9];
    inv[12] = -a[4]*a[9]*a[14] + a[4]*a[10]*a[13] + a[8]*a[5]*a[14] - a[8]*a[6]*a[13] - a[12]*a[5]*a[10] + a[12]*a[6]*a[9];
    inv[1] = -a[1]*a[10]*a[15] + a[1]*a[11]*a[14] + a[9]*a[2]*a[15] - a[9]*a[3]*a[14] - a[13]*a[2]*a[11] + a[13]*a[3]*a[10];
    inv[5] =  a[0]*a[10]*a[15] - a[0]*a[11]*a[14] - a[8]*a[2]*a[15] + a[8]*a[3]*a[14] + a[12]*a[2]*a[11] - a[12]*a[3]*a[10];
    inv[9] = -a[0]*a[9]*a[15] + a[0]*a[11]*a[13] + a[8]*a[1]*a[15] - a[8]*a[3]*a[13] - a[12]*a[1]*a[11] + a[12]*a[3]*a[9];
    inv[13] = a[0]*a[9]*a[14] - a[0]*a[10]*a[13] - a[8]*a[1]*a[14] + a[8]*a[2]*a[13] + a[12]*a[1]*a[10] - a[12]*a[2]*a[9];
    inv[2] =  a[1]*a[6]*a[15] - a[1]*a[7]*a[14] - a[5]*a[2]*a[15] + a[5]*a[3]*a[14] + a[13]*a[2]*a[7] - a[13]*a[3]*a[6];
    inv[6] = -a[0]*a[6]*a[15] + a[0]*a[7]*a[14] + a[4]*a[2]*a[15] - a[4]*a[3]*a[14] - a[12]*a[2]*a[7] + a[12]*a[3]*a[6];
    inv[10] = a[0]*a[5]*a[15] - a[0]*a[7]*a[13] - a[4]*a[1]*a[15] + a[4]*a[3]*a[13] + a[12]*a[1]*a[7] - a[12]*a[3]*a[5];
    inv[14] = -a[0]*a[5]*a[14] + a[0]*a[6]*a[13] + a[4]*a[1]*a[14] - a[4]*a[2]*a[13] - a[12]*a[1]*a[6] + a[12]*a[2]*a[5];
    inv[3] = -a[1]*a[6]*a[11] + a[1]*a[7]*a[10] + a[5]*a[2]*a[11] - a[5]*a[3]*a[10] - a[9]*a[2]*a[7] + a[9]*a[3]*a[6];
    inv[7] =  a[0]*a[6]*a[11] - a[0]*a[7]*a[10] - a[4]*a[2]*a[11] + a[4]*a[3]*a[10] + a[8]*a[2]*a[7] - a[8]*a[3]*a[6];
    inv[11] = -a[0]*a[5]*a[11] + a[0]*a[7]*a[9] + a[4]*a[1]*a[11] - a[4]*a[3]*a[9] - a[8]*a[1]*a[7] + a[8]*a[3]*a[5];
    inv[15] = a[0]*a[5]*a[10] - a[0]*a[6]*a[9] - a[4]*a[1]*a[10] + a[4]*a[2]*a[9] + a[8]*a[1]*a[6] - a[8]*a[2]*a[5];
    float det = a[0] * inv[0] + a[1] * inv[4] + a[2] * inv[8] + a[3] * inv[12];
    mat4 r; if (det == 0) return r;
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) r[i][j] = inv[i * 4 + j] / det;
    return r;
}
inline mat4 lookAt(const vec3& eye, const vec3& center, const vec3& up) {   // right-handed, like GLM's default
    vec3 f = normalize(center - eye), s = normalize(cross(f, up)), u = cross(s, f);
    mat4 r(1);
    r[0][0] = s.x; r[1][0] = s.y; r[2][0] = s.z;
    r[0][1] = u.x; r[1][1] = u.y; r[2][1] = u.z;
    r[0][2] = -f.x; r[1][2] = -f.y; r[2][2] = -f.z;
    r[3][0] = -dot(s, eye); r[3][1] = -dot(u, eye); r[3][2] = dot(f, eye);
    return r;
}
inline mat4 perspective(float fovy, float aspect, float zNear, float zFar) {   // NDC z in -1..1
    float th = std::tan(fovy / 2);
    mat4 r; r[0][0] = 1 / (aspect * th); r[1][1] = 1 / th; r[2][2] = -(zFar + zNear) / (zFar - zNear); r[2][3] = -1; r[3][2] = -(2 * zFar * zNear) / (zFar - zNear);
    return r;
}
inline mat4 ortho(float l, float r_, float b, float t, float n, float f) {
    mat4 r(1); r[0][0] = 2 / (r_ - l); r[1][1] = 2 / (t - b); r[2][2] = -2 / (f - n); r[3][0] = -(r_ + l) / (r_ - l); r[3][1] = -(t + b) / (t - b); r[3][2] = -(f + n) / (f - n);
    return r;
}

// ---- quaternions ------------------------------------------------------------
struct quat {
    float w = 1, x = 0, y = 0, z = 0;
    quat() {}
    quat(float w_, float x_, float y_, float z_) : w(w_), x(x_), y(y_), z(z_) {}
};
inline quat operator*(const quat& a, const quat& b) {
    return quat(a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
                a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w);
}
inline quat operator*(const quat& q, float s) { return quat(q.w * s, q.x * s, q.y * s, q.z * s); }
inline quat operator*(float s, const quat& q) { return q * s; }
inline quat operator+(const quat& a, const quat& b) { return quat(a.w + b.w, a.x + b.x, a.y + b.y, a.z + b.z); }
inline quat operator-(const quat& q) { return quat(-q.w, -q.x, -q.y, -q.z); }
inline float dot(const quat& a, const quat& b) { return a.w * b.w + a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(const quat& q) { return std::sqrt(dot(q, q)); }
inline quat normalize(const quat& q) { float l = length(q); return l > 0 ? q * (1 / l) : q; }
inline quat angleAxis(float angle, const vec3& axisIn) { vec3 a = normalize(axisIn); float s = std::sin(angle / 2); return quat(std::cos(angle / 2), a.x * s, a.y * s, a.z * s); }
inline quat slerp(const quat& x, const quat& yIn, float a) {
    quat y = yIn; float cosT = dot(x, y);
    if (cosT < 0) { y = -y; cosT = -cosT; }
    if (cosT > 1 - 1e-5f) return normalize(x * (1 - a) + y * a);
    float ang = std::acos(cosT);
    return (x * std::sin((1 - a) * ang) + y * std::sin(a * ang)) * (1 / std::sin(ang));
}
inline vec3 operator*(const quat& q, const vec3& v) {
    vec3 u(q.x, q.y, q.z); float s = q.w;
    return 2.f * dot(u, v) * u + (s * s - dot(u, u)) * v + 2.f * s * cross(u, v);
}
inline mat4 mat4_cast(const quat& q) {
    mat4 r(1); float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z, xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z, wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;
    r[0][0] = 1 - 2 * (yy + zz); r[0][1] = 2 * (xy + wz);     r[0][2] = 2 * (xz - wy);
    r[1][0] = 2 * (xy - wz);     r[1][1] = 1 - 2 * (xx + zz); r[1][2] = 2 * (yz + wx);
    r[2][0] = 2 * (xz + wy);     r[2][1] = 2 * (yz - wx);     r[2][2] = 1 - 2 * (xx + yy);
    return r;
}
inline quat quat_cast(const mat4& m) {       // rotation matrix -> quaternion
    float t = m[0][0] + m[1][1] + m[2][2]; quat q;
    if (t > 0) { float s = std::sqrt(t + 1) * 2; q.w = 0.25f * s; q.x = (m[1][2] - m[2][1]) / s; q.y = (m[2][0] - m[0][2]) / s; q.z = (m[0][1] - m[1][0]) / s; }
    else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) { float s = std::sqrt(1 + m[0][0] - m[1][1] - m[2][2]) * 2; q.w = (m[1][2] - m[2][1]) / s; q.x = 0.25f * s; q.y = (m[1][0] + m[0][1]) / s; q.z = (m[2][0] + m[0][2]) / s; }
    else if (m[1][1] > m[2][2]) { float s = std::sqrt(1 + m[1][1] - m[0][0] - m[2][2]) * 2; q.w = (m[2][0] - m[0][2]) / s; q.x = (m[1][0] + m[0][1]) / s; q.y = 0.25f * s; q.z = (m[2][1] + m[1][2]) / s; }
    else { float s = std::sqrt(1 + m[2][2] - m[0][0] - m[1][1]) * 2; q.w = (m[0][1] - m[1][0]) / s; q.x = (m[2][0] + m[0][2]) / s; q.y = (m[2][1] + m[1][2]) / s; q.z = 0.25f * s; }
    return normalize(q);
}
} // namespace glm

