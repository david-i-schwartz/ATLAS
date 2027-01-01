// Example 34 -- shader_gallery | after Day 27 | Five small shaders, each with one knob. No picture files anywhere.
#include "ofApp.h"

// ---- random numbers that stay put: the same corner always gives the same number, from 0 to 1 ----
static const std::string NOISE = R"(
float corner(vec3 c) {
    ivec3 i = ivec3(floor(c));
    uint h = uint(i.x) * 73856093u ^ uint(i.y) * 19349663u ^ uint(i.z) * 83492791u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return float(h & 65535u) / 65535.0;
}
float noise(vec3 p) {                                // random at the corners of a grid, and smooth in between
    vec3 c = floor(p), f = p - c; f = f * f * (3.0 - 2.0 * f);
    vec2 o = vec2(0.0, 1.0);
    vec4 low  = vec4(corner(c), corner(c + o.yxx), corner(c + o.xyx), corner(c + o.yyx));
    vec4 high = vec4(corner(c + o.xxy), corner(c + o.yxy), corner(c + o.xyy), corner(c + o.yyy));
    vec4 k = mix(low, high, f.z);
    return mix(mix(k.x, k.y, f.x), mix(k.z, k.w, f.x), f.y);
}
)";

// ---- 1. Dots: cut the plane into cells, and ask the same question in each one ----
static const std::string DOTS = R"(
uniform vec2 window; uniform float knob, time; in vec2 pixel; out vec4 outputColor;
void main() {
    vec2 p = (pixel - 0.5 * window) / window.y * 8.0;
    p.y += 0.3 * sin(p.x + time);                    // bend the plane first
    vec2 inCell = fract(p) - 0.5;                    // where in the cell; 0 is the middle
    float d = length(inCell) - 0.5 * knob - 0.02;    // below 0 is inside the dot
    float w = fwidth(d);                             // how much d changes from one pixel to the next
    float ink = 1.0 - smoothstep(-w, w, d);
    outputColor = vec4(toSRGB(mix(vec3(0.90, 0.86, 0.75), vec3(0.01, 0.16, 0.19), ink)), 1.0);
}
)";
// ---- 2. An island: add layers of noise, each one twice as fine, and color the height ----
static const std::string ISLAND = R"(
uniform vec2 window; uniform float knob, time; in vec2 pixel; out vec4 outputColor;
void main() {
    vec2 p = (pixel - 0.5 * window) / window.y * 5.0 + vec2(0.1 * time, 0.0);
    float sum = 0.0, all = 0.0, strong = 1.0;
    for (int i = 0; i < 7; i++) { sum += strong * noise(vec3(p, 3.0)); all += strong; p = p * 2.0 + 17.0; strong *= knob; }
    float h = sum / all;
    vec3 c = h < 0.45 ? mix(vec3(0.05, 0.16, 0.38), vec3(0.16, 0.45, 0.66), h / 0.45)
           : h < 0.49 ? vec3(0.86, 0.79, 0.56)
           : h < 0.64 ? mix(vec3(0.36, 0.60, 0.27), vec3(0.16, 0.38, 0.19), (h - 0.49) / 0.15)
           : mix(vec3(0.45, 0.42, 0.38), vec3(1.0), smoothstep(0.64, 0.75, h));
    outputColor = vec4(c, 1.0);
}
)";
// ---- 3. Shapes from distance: no triangles. Jump along the ray as far as is safe (John Hart's sphere tracing, 1996) ----
static const std::string MELTED = R"(
uniform vec2 window; uniform float knob, time, zoom; uniform vec3 eye, camX, camY, camZ, toLight;
in vec2 pixel; out vec4 outputColor;
float scene(vec3 p) {                                // how far is the nearest surface? Below 0 is inside
    float ball = length(p - vec3(0.45 + 0.25 * sin(time), 0.1, 0.0)) - 0.55;
    vec3 q = abs(p + vec3(0.45, 0.0, 0.0)) - 0.42;
    float box = length(max(q, 0.0)) + min(max(q.x, max(q.y, q.z)), 0.0) - 0.05;
    float k = max(knob, 1e-3), h = max(k - abs(ball - box), 0.0) / k;
    return min(ball, box) - h * h * k * 0.25;        // the nearer one, with the corner between them filled in
}
void main() {
    vec2 s = (pixel - 0.5 * window) / (0.5 * window.y) * vec2(1.0, -1.0);
    vec3 d = normalize(camX * s.x + camY * s.y - camZ * zoom); float t = 0.0, r = 1.0;
    for (int i = 0; i < 128; i++) { r = scene(eye + d * t); if (r < 0.0005 || t > 20.0) break; t += r; }
    if (r > 0.01) { outputColor = vec4(0.12, 0.12, 0.12, 1.0); return; }
    vec3 p = eye + d * t; vec2 e = vec2(0.002, 0.0);
    vec3 n = normalize(vec3(scene(p + e.xyy) - scene(p - e.xyy), scene(p + e.yxy) - scene(p - e.yxy), scene(p + e.yyx) - scene(p - e.yyx)));
    outputColor = vec4(toSRGB(vec3(0.80, 0.30, 0.06) * (0.12 + 0.88 * max(dot(n, toLight), 0.0))), 1.0);
}
)";
// ---- 4. Cartoon: round the light to a few steps, and put ink where the surface turns away ----
static const std::string CARTOON = R"(
uniform float knob; uniform vec3 eye, toLight; in vec3 at, N; out vec4 outputColor;
void main() {
    vec3 n = normalize(N), V = normalize(eye - at);
    float tone = ceil(max(dot(n, toLight), 0.0) * 3.0) / 3.0;
    vec3 c = vec3(0.64, 0.07, 0.02) * (0.12 + 0.88 * tone);
    if (dot(n, V) < 0.8 * knob) c = vec3(0.01);
    outputColor = vec4(toSRGB(c), 1.0);
}
)";
// ---- 5. Burning: every spot has a number, and the spots that the knob has passed are gone ----
static const std::string BURNING = R"(
uniform float knob; uniform vec3 toLight; in vec3 at, N; out vec4 outputColor;
void main() {
    float left = (2.0 * noise(at * 4.0) + noise(at * 8.0 + 17.0)) / 3.0 - knob;     // how long it still has
    if (left < 0.0) discard;                         // draw nothing here, and leave the depth buffer alone
    vec3 n = normalize(gl_FrontFacing ? N : -N);     // through the holes you see the inside
    float glow = 1.0 - smoothstep(0.0, 0.06, left);
    vec3 c = vec3(0.07, 0.15, 0.25) * (0.15 + 0.85 * max(dot(n, toLight), 0.0));
    outputColor = vec4(toSRGB(c + 3.0 * vec3(1.0, 0.19, 0.01) * glow), 1.0);
}
)";

void ofApp::setup() {
    ofSetWindowTitle("34 shader_gallery");
    igme::background(30);
    cam.setNearClip(0.1f);
    cam.setFarClip(50);
    cam.setDistance(3.2f);
    igme::makeShader(shaders[0], igme::flatVert(), DOTS);
    igme::makeShader(shaders[1], igme::flatVert(), NOISE + ISLAND);
    igme::makeShader(shaders[2], igme::flatVert(), MELTED);
    igme::makeShader(shaders[3], igme::surfaceVert(), CARTOON);
    igme::makeShader(shaders[4], igme::surfaceVert(), NOISE + BURNING);
    ring = igme::ring(0.75f, 0.35f);
}

void ofApp::draw() {
    ofShader& s = shaders[which];
    glm::vec3 light = igme::lightDir(-35, 45);
    igme::background(which == 3 ? 170 : 30);            // ink needs something lighter behind it
    if (which <= 2) {                                   // the first three paint the whole window
        cam.begin(); cam.end();                         // lets the mouse turn the camera
        s.begin();
        s.setUniform1f("knob", knob[which]);
        s.setUniform1f("time", igme::now());
        s.setUniform2f("window", igme::width(), igme::height());
        if (which == 2) {
            s.setUniform1f("zoom", 1 / std::tan(glm::radians(cam.getFov()) / 2));
            s.setUniform3f("eye", cam.getPosition());
            s.setUniform3f("camX", cam.getXAxis());
            s.setUniform3f("camY", cam.getYAxis());
            s.setUniform3f("camZ", cam.getZAxis());     // the camera looks down its -z
            s.setUniform3f("toLight", light);
        }
        igme::rect(0, 0, igme::width(), igme::height());
        s.end();
    } else {                                            // the last two paint a shape
        ofEnableDepthTest();
        cam.begin();
        s.begin();
        s.setUniform1f("knob", knob[which]);
        s.setUniform3f("toLight", light);
        if (which == 3) s.setUniform3f("eye", cam.getPosition());
        { igme::Push p; igme::rotateDeg(50, { 1, 0, 0 }); ring.draw(); }
        s.end();
        cam.end();
        ofDisableDepthTest();
    }
    const char* names[] = { "dots", "island", "shapes from distance", "cartoon", "burning" };
    const char* knobs[] = { "dot size", "strength of the finer layers", "melt together", "ink width", "how far it has burned" };
    igme::hud("1 to 5: " + std::string(names[which]) + "\n[ and ]: " + knobs[which] + ", now " + igme::fmt(knob[which])
              + (which >= 2 ? "\ndrag: orbit" : ""));
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '5') which = key - '1';
    if (key == ']') knob[which] = std::min(knob[which] + 0.05f, 1.f);
    if (key == '[') knob[which] = std::max(knob[which] - 0.05f, 0.f);
}
