#pragma once
// igme/shapes.h -- a ball, a ring, a box, and a flat tile as an ofMesh, with a normal and a UV at every vertex.
// Each one is a grid that a function bends into shape: (u, v), both from 0 to 1, gives a point and a normal.
// The ring's hole is around the y axis. Corners run counterclockwise, seen from outside.
#include "ofMain.h"
#include <cmath>

namespace igme {

struct Spot { glm::vec3 at, normal; };

template <class F>
void addGrid(ofMesh& m, int nu, int nv, F bend) {
    ofIndexType first = (ofIndexType)m.getNumVertices();
    for (int j = 0; j <= nv; j++)
        for (int i = 0; i <= nu; i++) {
            glm::vec2 uv((float)i / nu, (float)j / nv);
            Spot s = bend(uv.x, uv.y);
            m.addVertex(s.at); m.addNormal(s.normal); m.addTexCoord(uv);
        }
    for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++) {
            ofIndexType a = first + j * (nu + 1) + i, b = a + 1, c = a + nu + 1, d = c + 1;
            m.addTriangle(a, b, d);
            m.addTriangle(a, d, c);
        }
}

inline ofMesh ball(float r, int nu = 48, int nv = 24) {
    ofMesh m; m.setMode(OF_PRIMITIVE_TRIANGLES);
    addGrid(m, nu, nv, [r](float u, float v) {
        float p = u * TWO_PI, t = (v - 0.5f) * PI;
        glm::vec3 n(std::cos(t) * std::sin(p), std::sin(t), std::cos(t) * std::cos(p));
        return Spot{ n * r, n };
    });
    return m;
}

inline ofMesh ring(float big, float tube, int nu = 64, int nv = 32) {      // big: from the middle to the tube
    ofMesh m; m.setMode(OF_PRIMITIVE_TRIANGLES);
    addGrid(m, nu, nv, [big, tube](float u, float v) {
        float p = u * TWO_PI, t = v * TWO_PI;
        glm::vec3 out(std::sin(p), 0, std::cos(p)), n = out * std::cos(t) + glm::vec3(0, std::sin(t), 0);
        return Spot{ out * big + n * tube, n };
    });
    return m;
}

inline ofMesh tile(float side) {                                                // stands up, and faces +z
    ofMesh m; m.setMode(OF_PRIMITIVE_TRIANGLES);
    addGrid(m, 1, 1, [side](float u, float v) { return Spot{ { (u - 0.5f) * side, (v - 0.5f) * side, 0 }, { 0, 0, 1 } }; });
    return m;
}

inline ofMesh box(glm::vec3 size) {                                             // every side gets the whole picture
    ofMesh m; m.setMode(OF_PRIMITIVE_TRIANGLES);
    const glm::vec3 n[] = { {0,0,1}, {1,0,0}, {0,0,-1}, {-1,0,0}, {0,1,0}, {0,-1,0} };
    const glm::vec3 t[] = { {1,0,0}, {0,0,-1}, {-1,0,0}, {0,0,1}, {1,0,0}, {1,0,0} };
    for (int k = 0; k < 6; k++)
        addGrid(m, 1, 1, [&](float u, float v) {
            glm::vec3 b = glm::cross(n[k], t[k]);
            return Spot{ (n[k] + t[k] * (2 * u - 1) + b * (2 * v - 1)) * size * 0.5f, n[k] };
        });
    return m;
}

} // namespace igme
