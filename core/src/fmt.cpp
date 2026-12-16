// Numbers as strings. Engine-independent: both engines compile this file.
#include "atlas/core.h"
#include <cstdio>

namespace atlas {

std::string fmt(float v, int decimals) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.*f", decimals, (double)v);
    return buf;
}
std::string fmt(glm::vec2 v) { return "(" + fmt(v.x, 1) + ", " + fmt(v.y, 1) + ")"; }
std::string fmt(glm::vec3 v) { return "(" + fmt(v.x, 1) + ", " + fmt(v.y, 1) + ", " + fmt(v.z, 1) + ")"; }
std::string fmt(const glm::mat4& m) {       // glm stores columns, so m[c][r] is row r, column c
    std::string s;
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) s += fmt(m[c][r], 2) + (c < 3 ? "  " : "");
        s += "\n";
    }
    return s;
}

} // namespace atlas
