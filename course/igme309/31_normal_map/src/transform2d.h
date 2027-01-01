#pragma once
// igme/transform2d.h -- 2D homogeneous transforms as 3x3 matrices, the same transforms in vector form,
// composition, decomposition, and Octave export. Used by examples 27 and 28 and by the unit tests.
#include "ofMain.h"
#include <string>

namespace igme {

// --- the matrix form -------------------------------------------------------
inline glm::mat3 T2(glm::vec2 t) { glm::mat3 m(1); m[2][0] = t.x; m[2][1] = t.y; return m; }           // translation lives in the last COLUMN
inline glm::mat3 R2(float deg) { float a = glm::radians(deg), c = cos(a), s = sin(a); glm::mat3 m(1); m[0][0] = c; m[0][1] = s; m[1][0] = -s; m[1][1] = c; return m; }
inline glm::mat3 S2(glm::vec2 s) { glm::mat3 m(1); m[0][0] = s.x; m[1][1] = s.y; return m; }
inline glm::vec2 applyPoint(const glm::mat3& m, glm::vec2 p)  { glm::vec3 r = m * glm::vec3(p, 1); return { r.x, r.y }; }   // w = 1: translation applies
inline glm::vec2 applyVector(const glm::mat3& m, glm::vec2 v) { glm::vec3 r = m * glm::vec3(v, 0); return { r.x, r.y }; }   // w = 0: translation ignored
inline glm::mat3 trsMatrix(glm::vec2 t, float deg, glm::vec2 s) { return T2(t) * R2(deg) * S2(s); }                          // scale, then rotate, then translate

// --- the vector form: the same thing with +, * and trig, no matrix ----------
inline glm::vec2 rotate2(glm::vec2 p, float deg) { float a = glm::radians(deg), c = std::cos(a), s = std::sin(a); return { p.x * c - p.y * s, p.x * s + p.y * c }; }   // std::cos keeps a float a float; plain cos is C's double version
inline glm::vec2 trsVector(glm::vec2 p, glm::vec2 t, float deg, glm::vec2 s) { return rotate2(p * s, deg) + t; }         // multiply by s, rotate, ADD t

// --- back from the matrix to the three numbers ------------------------------
struct TRS { glm::vec2 t; float deg; glm::vec2 s; };
inline TRS decompose(const glm::mat3& m) {
    TRS d;
    d.t = { m[2][0], m[2][1] };                                         // the last column is where the origin landed
    glm::vec2 c0(m[0][0], m[0][1]), c1(m[1][0], m[1][1]);               // the first two columns are where the axes landed
    d.s = { glm::length(c0), glm::length(c1) };
    d.deg = glm::degrees(atan2(c0.y, c0.x));
    return d;
}

// --- Octave / MATLAB text: row-major, as a person reads it -------------------
inline std::string octave(const glm::mat3& m, const std::string& name) {
    std::string s = name + " = [";
    for (int r = 0; r < 3; r++) { for (int c = 0; c < 3; c++) s += ofToString(m[c][r], 4) + (c < 2 ? " " : ""); s += r < 2 ? "; " : "];"; }
    return s;
}
inline std::string octave(const glm::mat4& m, const std::string& name) {
    std::string s = name + " = [";
    for (int r = 0; r < 4; r++) { for (int c = 0; c < 4; c++) s += ofToString(m[c][r], 4) + (c < 3 ? " " : ""); s += r < 3 ? "; " : "];"; }
    return s;
}
inline std::string octave(glm::vec4 v, const std::string& name) { return name + " = [" + ofToString(v.x, 4) + "; " + ofToString(v.y, 4) + "; " + ofToString(v.z, 4) + "; " + ofToString(v.w, 4) + "];"; }
inline bool nearly(const glm::mat3& a, const glm::mat3& b, float eps = 1e-3f) { for (int c = 0; c < 3; c++) for (int r = 0; r < 3; r++) if (fabs(a[c][r] - b[c][r]) > eps) return false; return true; }
inline bool nearly(const glm::mat4& a, const glm::mat4& b, float eps = 1e-3f) { for (int c = 0; c < 4; c++) for (int r = 0; r < 4; r++) if (fabs(a[c][r] - b[c][r]) > eps) return false; return true; }
inline bool nearly(glm::vec2 a, glm::vec2 b, float eps = 1e-3f) { return glm::distance(a, b) <= eps; }

} // namespace igme
