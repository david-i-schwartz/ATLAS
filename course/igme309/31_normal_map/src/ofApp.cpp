// Example 31 -- normal_map | Day 27 | UVs put a picture on a shape, and a second picture tilts its normals.
#include "ofApp.h"

static const std::string FRAG = R"(
uniform sampler2D paintMap, normalMap;
uniform vec3 toLight; uniform float tiles, bump; uniform int view;
in vec3 at, N; in vec2 uv;
out vec4 outputColor;

// The ways that u and v grow along the surface, from how the position and the UV change to the next pixel.
// The matrix takes a normal from the map's directions to the world's, as in example 08's local to global.
mat3 frame(vec3 n, vec3 p, vec2 t) {
    vec3 px = dFdx(p), py = dFdy(p); vec2 tx = dFdx(t), ty = dFdy(t);
    vec3 T = px * ty.y - py * tx.y;
    if (tx.x * ty.y - ty.x * tx.y < 0.0) T = -T;
    T = normalize(T - n * dot(n, T));
    return mat3(T, cross(n, T), n);
}

void main() {
    vec2 t = uv * tiles;
    vec3 n = normalize(N);
    vec3 m = texture(normalMap, t).xyz * 2.0 - 1.0;          // stored from 0 to 1, and used from -1 to 1
    m.xy *= bump;
    vec3 tilted = normalize(frame(n, at, t) * m);
    vec3 paint = toLinear(texture(paintMap, t).rgb);
    float body = max(dot(tilted, toLight), 0.0);
    vec3 c = toSRGB(paint * (0.1 + 0.9 * body));
    if (view == 2) c = vec3(fract(t), 0.0);                  // u is red, and v is green
    if (view == 3) c = n * 0.5 + 0.5;
    if (view == 4) c = tilted * 0.5 + 0.5;
    outputColor = vec4(c, 1.0);
}
)";

void ofApp::setup() {
    ofSetWindowTitle("31 normal_map");
    igme::background(30);
    ofDisableArbTex();                      // first, so that UVs run from 0 to 1 and pictures can repeat
    cam.setNearClip(0.1f);
    cam.setFarClip(50);
    cam.setDistance(3.2f);
    igme::makeShader(shader, igme::surfaceVert(), FRAG);
    shapes[0] = igme::tile(1.9f);
    shapes[1] = igme::ball(1);
    shapes[2] = igme::ring(0.75f, 0.35f);
    shapes[3] = igme::box(glm::vec3(1.3f));
    makePictures();
}

// Bricks. First how high each texel is, then its color, and then a normal from how the height changes.
void ofApp::makePictures() {
    const int n = 256;
    std::vector<float> high(n * n);
    ofPixels color, normal;
    color.allocate(n, n, OF_PIXELS_RGB);
    normal.allocate(n, n, OF_PIXELS_RGB);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            int row = y / 32, sx = (x + (row % 2) * 32) % n, column = sx / 64;       // every other row is pushed over
            float edge = std::min({ sx % 64 + 0.5f, 63.5f - sx % 64, y % 32 + 0.5f, 31.5f - y % 32 });  // to the nearest side
            high[y * n + x] = ofClamp((edge - 2) / 4, 0, 1);                       // a groove, a ramp, and a flat top
            float shade = 0.85f + 0.15f * ((row * 7 + column * 5) % 4) / 3;
            color.setColor(x, y, edge < 3 ? ofColor(150, 145, 135) : ofColor(176 * shade, 82 * shade, 60 * shade));
        }
    auto h = [&](int x, int y) { return high[((y + n) % n) * n + (x + n) % n]; };   // wraps, as the picture does
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            glm::vec3 k = glm::normalize(glm::vec3(h(x - 1, y) - h(x + 1, y), h(x, y - 1) - h(x, y + 1), 0.5f));
            k = (k * 0.5f + 0.5f) * 255.f;
            normal.setColor(x, y, ofColor(k.x + 0.5f, k.y + 0.5f, k.z + 0.5f));
        }
    paintImage.setFromPixels(color);
    normalImage.setFromPixels(normal);
    for (ofImage* i : { &paintImage, &normalImage }) {
        ofTexture& t = i->getTexture();
        t.setTextureWrap(GL_REPEAT, GL_REPEAT);
        t.generateMipmap();                                                        // example 32 shows why
        t.setTextureMinMagFilter(GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR);
    }
}

void ofApp::draw() {
    ofEnableDepthTest();
    cam.begin();
    shader.begin();
    shader.setUniformTexture("paintMap", paintImage.getTexture(), 1);
    shader.setUniformTexture("normalMap", normalImage.getTexture(), 2);
    shader.setUniform3f("toLight", igme::lightDir(around, up));
    shader.setUniform1f("tiles", (float)tiles);
    shader.setUniform1f("bump", bump);
    shader.setUniform1i("view", view);
    { igme::Push p; igme::rotateDeg(shape == 2 ? 50.f : 0.f, { 1, 0, 0 }); shapes[shape].draw(); }
    shader.end();
    cam.end();
    ofDisableDepthTest();
    igme::color(255, 255, 255);
    paintImage.draw(12, igme::height() - 12, 128, -128);              // upside down, because v grows upward and y grows down
    normalImage.draw(152, igme::height() - 12, 128, -128);
    const char* names[] = { "", "the picture", "UVs as color", "normals of the shape", "normals after the map" };
    igme::hud("drag: orbit   1 to 4: show " + std::string(names[view]) + "\ns: shape   t: tiles, now " + ofToString(tiles)
              + "   [ and ]: bump, now " + igme::fmt(bump, 1) + "   arrows: move the light");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '4') view = key - '0';
    if (key == 's') shape = (shape + 1) % 4;
    if (key == 't') tiles = tiles % 6 + 1;
    if (key == ']') bump = std::min(bump + 0.2f, 3.f);
    if (key == '[') bump = std::max(bump - 0.2f, 0.f);
    if (key == OF_KEY_LEFT) around -= 10;
    if (key == OF_KEY_RIGHT) around += 10;
    if (key == OF_KEY_UP) up = std::min(up + 10, 85.f);
    if (key == OF_KEY_DOWN) up = std::max(up - 10, -85.f);
}
