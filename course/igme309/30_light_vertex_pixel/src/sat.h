#pragma once
// igme/sat.h -- 2D collision tests: circles, AABBs, segments, and the separating axis theorem. Used by example 22 and the tests.
#include "ofMain.h"
#include <vector>

namespace igme {

inline float cross2(glm::vec2 a, glm::vec2 b) { return a.x * b.y - a.y * b.x; }     // 2D cross: a signed area
inline bool circleCircle(glm::vec2 a, float ra, glm::vec2 b, float rb) { return glm::distance(a, b) < ra + rb; }
inline bool aabbAabb(glm::vec2 ca, glm::vec2 ha, glm::vec2 cb, glm::vec2 hb) { return fabs(ca.x - cb.x) < ha.x + hb.x && fabs(ca.y - cb.y) < ha.y + hb.y; }
inline bool circleAabb(glm::vec2 c, float r, glm::vec2 box, glm::vec2 half, glm::vec2* closestOut = nullptr) {
    glm::vec2 closest = glm::clamp(c, box - half, box + half);        // the nearest point of the box to the circle's center
    if (closestOut) *closestOut = closest;
    return glm::distance(closest, c) < r;
}
inline float side(glm::vec2 p, glm::vec2 q, glm::vec2 x) { return cross2(q - p, x - p); }            // > 0 on one side of p->q, < 0 on the other
// True only when the segments cross cleanly. Touching at an end, or lying along the same line, counts as no.
inline bool segmentsCross(glm::vec2 a1, glm::vec2 a2, glm::vec2 b1, glm::vec2 b2) {
    return side(a1, a2, b1) * side(a1, a2, b2) < 0 && side(b1, b2, a1) * side(b1, b2, a2) < 0;
}

struct Poly { std::vector<glm::vec2> pts; };     // convex, in order
inline Poly makeBox(glm::vec2 c, glm::vec2 half, float angleDeg) {
    float a = glm::radians(angleDeg); glm::vec2 u(cos(a), sin(a)), v(-sin(a), cos(a));      // the box's own axes: a frame
    return { { c - u * half.x - v * half.y, c + u * half.x - v * half.y, c + u * half.x + v * half.y, c - u * half.x + v * half.y } };
}
inline glm::vec2 centroid(const Poly& P) { glm::vec2 c(0); for (auto& q : P.pts) c += q; return c / (float)P.pts.size(); }

// SAT: two convex shapes are apart iff some axis exists on which their projections do not overlap.
// For polygons the only axes worth trying are the edge normals. The smallest overlap gives the MTV, pointing from A toward B.
inline bool satOverlap(const Poly& A, const Poly& B, glm::vec2& mtv) {
    float best = 1e9f; glm::vec2 bestAxis(0);
    for (const Poly* P : { &A, &B })
        for (size_t i = 0; i < P->pts.size(); i++) {
            glm::vec2 e = P->pts[(i + 1) % P->pts.size()] - P->pts[i];
            if (e.x == 0 && e.y == 0) continue;                              // the same corner listed twice: this edge has no normal
            glm::vec2 axis = glm::normalize(glm::vec2(-e.y, e.x));
            float minA = 1e9f, maxA = -1e9f, minB = 1e9f, maxB = -1e9f;
            for (auto& q : A.pts) { float d = glm::dot(q, axis); minA = std::min(minA, d); maxA = std::max(maxA, d); }   // project (day 8)
            for (auto& q : B.pts) { float d = glm::dot(q, axis); minB = std::min(minB, d); maxB = std::max(maxB, d); }
            float pushDown = maxA - minB, pushUp = maxB - minA;              // the two ways to slide A off B along this axis
            if (pushDown <= 0 || pushUp <= 0) return false;                  // a gap on this axis: separated, done
            float overlap = std::min(pushDown, pushUp);                      // (not max-min: if one interval CONTAINS the other, that formula lies)
            if (overlap < best) { best = overlap; bestAxis = pushDown < pushUp ? axis : -axis; }
        }
    mtv = bestAxis * best;                                                   // points from A toward B: move A by -mtv to separate
    return true;
}
inline bool pointInConvex(const Poly& P, glm::vec2 x) {                      // every edge sees the point on the same side
    bool pos = false, neg = false;
    for (size_t i = 0; i < P.pts.size(); i++) { float s = side(P.pts[i], P.pts[(i + 1) % P.pts.size()], x); pos |= s > 0; neg |= s < 0; }
    return !(pos && neg);
}
inline bool overlapBruteForce(const Poly& A, const Poly& B) {                // reference for the tests: a vertex inside, or edges crossing
    for (auto& q : A.pts) if (pointInConvex(B, q)) return true;
    for (auto& q : B.pts) if (pointInConvex(A, q)) return true;
    for (size_t i = 0; i < A.pts.size(); i++) for (size_t j = 0; j < B.pts.size(); j++)
        if (segmentsCross(A.pts[i], A.pts[(i + 1) % A.pts.size()], B.pts[j], B.pts[(j + 1) % B.pts.size()])) return true;
    return false;
}

} // namespace igme
