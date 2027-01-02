#pragma once
// atlas/physics/hull.h -- the smallest convex shape around some points, like a stretched skin.
//
// In 2D, hull(points) gives a Polygon. In 3D it gives a Hull, a solid made of triangles. Use one as the collision shape
// of a rock, a chair, or a character that is too odd for a box. overlapConvex, closestConvex, and firstTouch all take it.
#include "atlas/physics/shapes2d.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace atlas { namespace physics {

struct Hull {
    std::vector<glm::vec3> pts;                 // only the corners
    std::vector<std::array<int, 3>> faces;      // three corners each, counterclockwise as seen from outside
};

// The corners, counterclockwise. It walks along the lower side from left to right, and then back along the upper side.
// (A. M. Andrew, 1979.) Points along a side are left out. If they are all in one line, two are left.
inline Polygon hull(std::vector<glm::vec2> pts) {
    std::sort(pts.begin(), pts.end(), [](glm::vec2 a, glm::vec2 b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
    pts.erase(std::unique(pts.begin(), pts.end()), pts.end());
    if (pts.size() < 3) return { pts };
    auto walk = [&] {
        std::vector<glm::vec2> side;
        for (glm::vec2 p : pts) {
            auto turnsLeft = [&] {
                glm::dvec2 u = glm::dvec2(side.back()) - glm::dvec2(side[side.size() - 2]), v = glm::dvec2(p) - glm::dvec2(side.back());
                return u.x * v.y - u.y * v.x > 0.0;
            };
            while (side.size() >= 2 && !turnsLeft()) side.pop_back();
            side.push_back(p);
        }
        side.pop_back();                        // it is the first one of the other side
        return side;
    };
    Polygon all{ walk() };
    std::reverse(pts.begin(), pts.end());
    for (glm::vec2 p : walk()) all.pts.push_back(p);
    return all;
}

namespace detail {

// A closed skin of triangles that grows around new points. The hull and EPA (in convex3d.h) both use it.
// Each face knows the three faces beside it, so nobody has to search the whole skin for a neighbor.
struct Skin {
    struct Face {
        std::array<int, 3> at;                  // counterclockwise from outside
        std::array<int, 3> beside;              // the face across the edge from at[e] to at[e + 1], or -1
        glm::dvec3 n;                           // unit vector out, or 0 if the face is too thin to have one
        double d;                               // dot(n, p) for its points
        bool gone = false;
    };
    std::vector<glm::dvec3> pts;
    std::vector<Face> faces;
    std::vector<int> taken;                     // the faces that the last grow() took away

    double height(const Face& f, glm::dvec3 p) const { return glm::dot(f.n, p) - f.d; }

    int addFace(int a, int b, int c) {
        glm::dvec3 u = pts[b] - pts[a], v = pts[c] - pts[a], n = glm::cross(u, v);
        double len = glm::length(n);
        n = len > 1e-12 * glm::length(u) * glm::length(v) ? n / len : glm::dvec3(0.0);
        faces.push_back({ { a, b, c }, { -1, -1, -1 }, n, glm::dot(n, pts[a]), false });
        return int(faces.size()) - 1;
    }
    void start(int a, int b, int c, int d) {    // four corners that are not in one plane, in any order
        if (glm::dot(glm::cross(pts[b] - pts[a], pts[c] - pts[a]), pts[d] - pts[a]) > 0.0) std::swap(b, c);
        addFace(a, b, c); addFace(a, d, b); addFace(b, d, c); addFace(c, d, a);
        join(0);
    }
    // Takes away every face that point p can see, starting with face `seen`, and closes the hole with new faces that meet
    // at p. The new ones are at the end of the list.
    void grow(int p, int seen, double hair) {
        taken.assign(1, seen);
        faces[seen].gone = true;
        rim.clear();
        for (std::size_t k = 0; k < taken.size(); ++k) {
            const Face f = faces[taken[k]];
            for (int e = 0; e < 3; ++e) {
                int next = f.beside[e];
                if (next < 0 || faces[next].gone) continue;
                if (height(faces[next], pts[p]) > hair) { faces[next].gone = true; taken.push_back(next); }
                else rim.push_back({ f.at[e], f.at[(e + 1) % 3], next });
            }
        }
        const int first = int(faces.size());
        for (const std::array<int, 3>& r : rim) {
            if (faces[r[2]].gone) continue;                     // it went later, by another way around
            int f = addFace(r[0], r[1], p);
            faces[f].beside[0] = r[2];
            Face& out = faces[r[2]];
            for (int e = 0; e < 3; ++e) if (out.at[e] == r[1] && out.at[(e + 1) % 3] == r[0]) out.beside[e] = f;
        }
        join(first);
    }

private:
    std::vector<std::array<int, 3>> rim;        // the edges of the hole, and the face outside of each

    void join(int first) {                      // finds the neighbors that the faces from `first` on have among themselves
        const int count = int(faces.size());
        for (int i = first; i < count; ++i) for (int e = 0; e < 3; ++e) {
            if (faces[i].beside[e] >= 0) continue;
            int a = faces[i].at[e], b = faces[i].at[(e + 1) % 3];
            for (int j = i + 1; j < count; ++j) for (int g = 0; g < 3; ++g)
                if (faces[i].beside[e] < 0 && faces[j].beside[g] < 0 && faces[j].at[g] == b && faces[j].at[(g + 1) % 3] == a) { faces[i].beside[e] = j; faces[j].beside[g] = i; }
        }
    }
};

} // namespace detail

// Quickhull: start with four points that are far apart, and keep pulling the skin out to the farthest point outside of
// it. (Barber, Dobkin, and Huhdanpaa, "The Quickhull Algorithm for Convex Hulls", 1996.) Points that stick out by less
// than about a hundred-thousandth of the size are left out. If the points are all in one plane, there are no faces, and pts keeps them all.
inline Hull hull(const std::vector<glm::vec3>& points) {
    Hull answer{ points, {} };
    int count = int(points.size());
    if (count < 4) return answer;
    detail::Skin skin;
    glm::dvec3 lo(points[0]), hi = lo;
    for (glm::vec3 p : points) { skin.pts.push_back(glm::dvec3(p)); lo = glm::min(lo, glm::dvec3(p)); hi = glm::max(hi, glm::dvec3(p)); }
    const std::vector<glm::dvec3>& pts = skin.pts;
    // Rounding in the points themselves grows with how far they are from 0, so count that too.
    double hair = 1e-6 * glm::length(hi - lo) + 1e-7 * glm::length(glm::max(glm::abs(lo), glm::abs(hi)));

    auto most = [&](auto score) {
        int best = 0;
        for (int i = 1; i < count; ++i) if (score(pts[i]) > score(pts[best])) best = i;
        return best;
    };
    int a = most([&](glm::dvec3 p) { return glm::length(p - pts[0]); });
    int b = most([&](glm::dvec3 p) { return glm::length(p - pts[a]); });
    glm::dvec3 along = pts[b] - pts[a];
    if (glm::length(along) <= hair) return answer;
    along = glm::normalize(along);
    int c = most([&](glm::dvec3 p) { return glm::length(glm::cross(p - pts[a], along)); });
    glm::dvec3 up = glm::cross(along, pts[c] - pts[a]);
    if (glm::length(up) <= hair) return answer;
    up = glm::normalize(up);
    int d = most([&](glm::dvec3 p) { return std::abs(glm::dot(p - pts[a], up)); });
    if (std::abs(glm::dot(pts[d] - pts[a], up)) <= hair) return answer;
    skin.start(a, b, c, d);

    // Each point outside waits at one face that it is above.
    std::vector<std::vector<int>> above(skin.faces.size());
    auto wait = [&](int p, std::size_t from) {
        for (std::size_t f = from; f < skin.faces.size(); ++f)
            if (!skin.faces[f].gone && skin.height(skin.faces[f], pts[p]) > hair) { above[f].push_back(p); return; }
    };
    for (int p = 0; p < count; ++p) wait(p, 0);
    for (std::size_t f = 0; f < skin.faces.size(); ++f) {
        if (skin.faces[f].gone || above[f].empty()) continue;
        int p = *std::max_element(above[f].begin(), above[f].end(), [&](int i, int j) { return skin.height(skin.faces[f], pts[i]) < skin.height(skin.faces[f], pts[j]); });
        std::size_t before = skin.faces.size();
        skin.grow(p, int(f), hair);
        above.resize(skin.faces.size());
        for (int t : skin.taken) {
            std::vector<int> left = std::move(above[t]);
            for (int q : left) if (q != p) wait(q, before);
        }
    }

    answer.pts.clear();
    std::vector<int> number(points.size(), -1);
    for (const detail::Skin::Face& f : skin.faces) {
        if (f.gone) continue;
        std::array<int, 3> at = f.at;
        for (int& i : at) {
            if (number[i] < 0) { number[i] = int(answer.pts.size()); answer.pts.push_back(points[i]); }
            i = number[i];
        }
        answer.faces.push_back(at);
    }
    return answer;
}

// The mass, center of mass, and inertia of a solid hull of even density. In the axes that the columns of `axes` give, the
// inertia is just three moments. These are its main axes: it can spin steadily about them.
struct HullMass {
    glm::vec3 center{0.0f}, moments{0.0f};
    glm::mat3 axes{1.0f};
    float volume = 0.0f;
};
inline HullMass massOf(const Hull& h, float mass) {
    // Add up a tetrahedron from the first corner to each face.
    glm::dvec3 from(h.pts[0]), sum(0.0);
    glm::dmat3 square(0.0);                                 // the sum of p p^T over the volume
    double six = 0.0;                                       // 6 times the volume
    for (const std::array<int, 3>& f : h.faces) {
        glm::dvec3 a = glm::dvec3(h.pts[f[0]]) - from, b = glm::dvec3(h.pts[f[1]]) - from, c = glm::dvec3(h.pts[f[2]]) - from, s = a + b + c;
        double v = glm::dot(a, glm::cross(b, c));
        six += v;
        sum += s * (v / 4.0);
        square += (glm::outerProduct(s, s) + glm::outerProduct(a, a) + glm::outerProduct(b, b) + glm::outerProduct(c, c)) * (v / 20.0);
    }
    HullMass out;
    if (!(six > 0.0)) return out;
    glm::dvec3 center = sum / six;
    glm::dmat3 C = (square / six - glm::outerProduct(center, center)) * double(mass), axes(1.0);
    // Turn the axes, two at a time, until everything off the diagonal is gone (Jacobi's method).
    for (int round = 0; round < 60; ++round) {
        int i = 0, j = 1;
        if (std::abs(C[0][2]) > std::abs(C[i][j])) { i = 0; j = 2; }
        if (std::abs(C[1][2]) > std::abs(C[i][j])) { i = 1; j = 2; }
        if (std::abs(C[i][j]) <= 1e-12 * (C[0][0] + C[1][1] + C[2][2])) break;
        double angle = 0.5 * std::atan2(2.0 * C[i][j], C[i][i] - C[j][j]), co = std::cos(angle), si = std::sin(angle);
        glm::dmat3 J(1.0);
        J[i][i] = J[j][j] = co;
        J[i][j] = si;
        J[j][i] = -si;
        C = glm::transpose(J) * C * J;
        axes = axes * J;
    }
    if (glm::determinant(axes) < 0.0) axes[2] = -axes[2];
    out.center = glm::vec3(from + center);
    out.moments = glm::vec3(glm::dvec3(C[1][1] + C[2][2], C[0][0] + C[2][2], C[0][0] + C[1][1]));
    out.axes = glm::mat3(axes);
    out.volume = float(six / 6.0);
    return out;
}

}} // namespace atlas::physics
