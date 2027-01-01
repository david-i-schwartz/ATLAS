#pragma once
// igme/shaders.h -- what the shader examples (29 to 36) share: building a program, and the sRGB curve.
// A shader is a small program for the graphics card. ofShader compiles it while the example starts, so a
// mistake shows up in the console window and not in Visual Studio. These need an OpenGL 3.2 window, and
// that is why their main.cpp has one more line (see tools/main_shader_template.cpp).
#include "ofMain.h"
#include <string>

namespace igme {

// Goes at the top of every shader. Files and screens store color on the sRGB curve (IEC 61966-2-1).
// Light only adds up correctly off the curve, so: toLinear, do the math, toSRGB.
inline const std::string& glslTop() {
    static const std::string s = R"(#version 150
vec3 toLinear(vec3 c) { return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c)); }
vec3 toSRGB(vec3 c) { c = clamp(c, 0.0, 1.0); return mix(c * 12.92, 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055, step(0.0031308, c)); }
)";
    return s;
}

// The vertex shader for a shape in the world. openFrameworks fills in the two matrices and the three "in" lines.
inline const std::string& surfaceVert() {
    static const std::string s = R"(
uniform mat4 modelMatrix, modelViewProjectionMatrix;
in vec4 position; in vec3 normal; in vec2 texcoord;
out vec3 at, N; out vec2 uv;                 // blended across the triangle, one value for each pixel
void main() {
    at = (modelMatrix * position).xyz;       // where it is in the world
    N = mat3(modelMatrix) * normal;          // right for turns, moves, and the same scale in x, y, and z
    uv = texcoord;
    gl_Position = modelViewProjectionMatrix * position;
}
)";
    return s;
}

// The vertex shader for ofDrawRectangle over the whole window. pixel counts from the top left.
inline const std::string& flatVert() {
    static const std::string s = R"(
uniform mat4 modelViewProjectionMatrix; in vec4 position; out vec2 pixel;
void main() { pixel = position.xy; gl_Position = modelViewProjectionMatrix * position; }
)";
    return s;
}

inline bool makeShader(ofShader& s, const std::string& vert, const std::string& frag) {
    bool good = s.setupShaderFromSource(GL_VERTEX_SHADER, glslTop() + vert)
             && s.setupShaderFromSource(GL_FRAGMENT_SHADER, glslTop() + frag);
    return good && s.bindDefaults() && s.linkProgram();
}

// The way to a light, from two angles in degrees.
inline glm::vec3 lightDir(float around, float up) {
    float a = glm::radians(around), b = glm::radians(up);
    return { std::sin(a) * std::cos(b), std::sin(b), std::cos(a) * std::cos(b) };
}

} // namespace igme
