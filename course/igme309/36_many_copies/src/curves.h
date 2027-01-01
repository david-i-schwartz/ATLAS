#pragma once
// igme/curves.h -- Bezier by de Casteljau and by Bernstein, Catmull-Rom, uniform B-spline, a Bezier patch. Used by example 24 and the tests.
#include "ofMain.h"
#include <functional>
#include <vector>

namespace igme {

// de Casteljau: lerp the neighbors, then do it again on the result, until one point is left. onLevel sees each level (for drawing the scaffold).
inline glm::vec2 deCasteljau(std::vector<glm::vec2> pts, float t, const std::function<void(const std::vector<glm::vec2>&)>& onLevel = nullptr) {
    while (pts.size() > 1) {
        if (onLevel) onLevel(pts);
        for (size_t i = 0; i + 1 < pts.size(); i++) pts[i] = glm::mix(pts[i], pts[i + 1], t);
        pts.pop_back();
    }
    return pts.empty() ? glm::vec2(0) : pts[0];
}
inline glm::vec2 bezierBernstein(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, glm::vec2 p3, float t) {   // the closed form the loop above computes
    float u = 1 - t;
    return u * u * u * p0 + 3 * u * u * t * p1 + 3 * u * t * t * p2 + t * t * t * p3;
}
inline glm::vec2 catmullRom(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, glm::vec2 p3, float t) {      // passes THROUGH p1 (t=0) and p2 (t=1)
    float t2 = t * t, t3 = t2 * t;
    return 0.5f * ((2.f * p1) + (-p0 + p2) * t + (2.f * p0 - 5.f * p1 + 4.f * p2 - p3) * t2 + (-p0 + 3.f * p1 - 3.f * p2 + p3) * t3);
}
inline glm::vec2 bspline(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2, glm::vec2 p3, float t) {         // approximates: C2, never touches the points
    float t2 = t * t, t3 = t2 * t;
    return ((1 - t) * (1 - t) * (1 - t) * p0 + (3 * t3 - 6 * t2 + 4) * p1 + (-3 * t3 + 3 * t2 + 3 * t + 1) * p2 + t3 * p3) / 6.f;
}
inline glm::vec3 bezierPatch(const glm::vec3 ctrl[4][4], float u, float v) {    // de Casteljau along each row, then down the column of results
    glm::vec3 col[4];
    for (int i = 0; i < 4; i++) {
        glm::vec3 r[4] = { ctrl[i][0], ctrl[i][1], ctrl[i][2], ctrl[i][3] };
        for (int n = 3; n > 0; n--) for (int k = 0; k < n; k++) r[k] = glm::mix(r[k], r[k + 1], u);
        col[i] = r[0];
    }
    for (int n = 3; n > 0; n--) for (int k = 0; k < n; k++) col[k] = glm::mix(col[k], col[k + 1], v);
    return col[0];
}

} // namespace igme
