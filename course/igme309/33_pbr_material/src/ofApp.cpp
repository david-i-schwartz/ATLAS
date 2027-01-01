// Example 33 -- pbr_material | after Day 26 | Color, metalness, and roughness: one shader for plastic, chalk, and gold.
// D, G, and F are the ones that Google's Filament documents: https://google.github.io/filament/main/filament.html
#include "ofApp.h"

static const std::string FRAG = R"(
uniform vec3 base, toLight, eye;                 // base is light, and not file numbers
uniform float metal, rough, sun, sky;
uniform bool tone, curve; uniform int view;
in vec3 at, N; out vec4 outputColor;
const float PI = 3.14159265;

// A rough surface acts like many tiny mirrors. D: how many of them face halfway between the light and the eye (GGX).
float mirrors(float NoH, float a) {
    float d = NoH * NoH * (a * a - 1.0) + 1.0;
    return a * a / (PI * d * d);
}
// G / (4 NoL NoV): how many of those the others don't hide (Smith).
float unhidden(float NoV, float NoL, float a) {
    float k = a * a;
    return 0.5 / (NoL * sqrt(NoV * NoV * (1.0 - k) + k) + NoV * sqrt(NoL * NoL * (1.0 - k) + k));
}
// F: how much each one reflects. Everything shines more at a slant (Schlick, 1994).
vec3 fresnel(float VoH, vec3 f0) { return f0 + (1.0 - f0) * pow(1.0 - VoH, 5.0); }

// A made-up sky: a warm floor, a blue top, and a bright window. A rougher surface sees a blurrier one.
vec3 skyColor(vec3 d, float r) {
    float soft = 0.04 + 0.96 * r, w = 0.03 + 0.6 * r;
    vec3 c = mix(vec3(0.34, 0.30, 0.26), mix(vec3(1.0), vec3(0.62, 0.74, 0.95), smoothstep(0.0, 1.0 + r, d.y)), smoothstep(-soft, soft, d.y));
    float window = smoothstep(-w, w, 0.2 - abs(d.x + 0.55)) * smoothstep(-w, w, 0.3 - abs(d.y - 0.45)) * smoothstep(-w, w, d.z);
    return c + window * mix(4.0, 0.8, r);
}

void main() {
    vec3 n = normalize(N), V = normalize(eye - at), H = normalize(toLight + V);
    float NoL = max(dot(n, toLight), 0.0), NoV = max(dot(n, V), 0.001), NoH = max(dot(n, H), 0.0), VoH = max(dot(V, H), 0.0);
    float a = max(rough * rough, 0.002);

    vec3 f0 = mix(vec3(0.04), base, metal);      // straight on, 4% comes back, unless it is metal
    vec3 F = fresnel(VoH, f0);
    vec3 shine = mirrors(NoH, a) * unhidden(NoV, max(NoL, 1e-6), a) * F;
    vec3 body = (1.0 - F) * (1.0 - metal) * base / PI;      // a metal has no body color
    vec3 lamp = (shine + body) * sun * NoL;

    // The sky, the cheap way: one look along the mirror direction, and one straight out.
    vec3 edge = f0 + (max(vec3(1.0 - rough), f0) - f0) * pow(1.0 - NoV, 5.0);
    vec3 around = sky * (skyColor(reflect(-V, n), rough) * edge + (1.0 - edge) * (1.0 - metal) * base * skyColor(n, 1.0));

    vec3 c = lamp + around;
    if (view == 1) c = body * sun * NoL;
    if (view == 2) c = shine * sun * NoL;
    if (tone) c /= 1.0 + dot(c, vec3(0.2126, 0.7152, 0.0722));         // by brightness, so gold stays gold
    outputColor = vec4(curve ? toSRGB(c) : clamp(c, 0.0, 1.0), 1.0);
}
)";

static glm::vec3 toLinear(const ofColor& c) {
    auto f = [](float x) { x /= 255; return x <= 0.04045f ? x / 12.92f : std::pow((x + 0.055f) / 1.055f, 2.4f); };
    return { f(c.r), f(c.g), f(c.b) };
}

void ofApp::setup() {
    ofSetWindowTitle("33 pbr_material");
    igme::background(40);
    cam.setNearClip(0.1f);
    cam.setFarClip(50);
    cam.setFov(35);                                     // a narrow lens, so the chart's outer balls stay round
    cam.setDistance(5.5f);
    igme::makeShader(shader, igme::surfaceVert(), FRAG);
    ball = igme::ball(1, 96, 48);
    ring = igme::ring(0.75f, 0.35f, 96, 48);
    materials = {                                       // the metals' colors are the ones in Filament's table
        { "red plastic", ofColor(200,  37,  44), 0, 0.35f }, { "rubber", ofColor( 43,  43,  46), 0, 0.85f },
        { "chalk",       ofColor(233, 230, 220), 0, 1 },     { "glaze",  ofColor( 31, 111, 120), 0, 0.1f },
        { "gold",        ofColor(255, 216, 145), 1, 0.25f }, { "copper", ofColor(247, 188, 158), 1, 0.4f },
        { "dull aluminum", ofColor(232, 234, 234), 1, 0.6f } };
    m = materials[0];
}

void ofApp::drawOne(const glm::vec3& at, float size, float metal, float rough) {
    shader.setUniform1f("metal", metal);
    shader.setUniform1f("rough", rough);
    igme::Push p;
    igme::translate(at);
    igme::rotateDeg(isRing ? 50.f : 0.f, { 1, 0, 0 });
    igme::scale(size);
    (isRing ? ring : ball).draw();
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    shader.begin();
    shader.setUniform3f("base", toLinear(m.base));
    shader.setUniform3f("toLight", igme::lightDir(around, up));
    shader.setUniform3f("eye", cam.getPosition());
    shader.setUniform1f("sun", sun);
    shader.setUniform1f("sky", sky);
    shader.setUniform1i("tone", tone);
    shader.setUniform1i("curve", curve);
    shader.setUniform1i("view", view);
    if (chart)
        for (int row = 0; row < 2; row++)
            for (int i = 0; i < 5; i++) drawOne({ (i - 2) * 0.8f, 0.5f - row, 0 }, 0.36f, (float)row, i / 4.f);
    else drawOne(glm::vec3(0), 1, m.metal, m.rough);
    shader.end();
    cam.end();
    ofDisableDepthTest();
    const char* names[] = { "everything", "body color only", "shine only" };
    igme::hud("1 to 7: " + m.name + "   m: metalness, now " + igme::fmt(m.metal, 0) + "   [ and ]: roughness, now " + igme::fmt(m.rough)
              + "\nv: show " + names[view] + "   k: sky light " + (sky > 0 ? "on" : "off") + "   t: tone mapping " + (tone ? "on" : "off")
              + "   g: sRGB curve " + (curve ? "on" : "off") + "\nc: chart (left to right, rougher; top, not metal; bottom, metal)   s: shape   arrows: move the light   drag: orbit");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '7') m = materials[key - '1'];
    if (key == 'm') m.metal = 1 - m.metal;
    if (key == ']') m.rough = std::min(m.rough + 0.05f, 1.f);
    if (key == '[') m.rough = std::max(m.rough - 0.05f, 0.f);
    if (key == 'v') view = (view + 1) % 3;
    if (key == 'k') sky = sky > 0 ? 0.f : 0.8f;
    if (key == 't') tone = !tone;
    if (key == 'g') curve = !curve;
    if (key == 'c') chart = !chart;
    if (key == 's') isRing = !isRing;
    if (key == OF_KEY_LEFT) around -= 10;
    if (key == OF_KEY_RIGHT) around += 10;
    if (key == OF_KEY_UP) up = std::min(up + 10, 85.f);
    if (key == OF_KEY_DOWN) up = std::max(up - 10, -85.f);
}
