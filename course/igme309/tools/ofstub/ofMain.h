#pragma once
// ---------------------------------------------------------------------------
// ofMain.h STUB for the IGME 309 examples. NOT openFrameworks.
// It declares the slice of the OF 0.12 API the examples use, with the same
// signatures, backed by no-op drawing and a fake clock, so every example can be
// compiled with g++ -fsanitize and driven headlessly (setup, N frames, key and
// mouse events) on a machine with no OF, no GPU and no network.
// If the real OF build ever disagrees with this file, the real one wins and this
// file is corrected: it is the contract the examples are written against.
// ---------------------------------------------------------------------------
#include "glm/glm.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

// ---- constants ------------------------------------------------------------
constexpr float PI = 3.14159265358979f, TWO_PI = 2 * PI, HALF_PI = PI / 2;
enum { OF_KEY_BACKSPACE = 8, OF_KEY_TAB = 9, OF_KEY_RETURN = 13, OF_KEY_ESC = 27,
       OF_KEY_LEFT = 356, OF_KEY_UP = 357, OF_KEY_RIGHT = 358, OF_KEY_DOWN = 359, OF_KEY_SHIFT = 0x1 | 0x800 };
enum ofWindowMode { OF_WINDOW, OF_FULLSCREEN };
enum ofPixelFormat { OF_PIXELS_GRAY, OF_PIXELS_RGB, OF_PIXELS_RGBA };
enum ofPrimitiveMode { OF_PRIMITIVE_TRIANGLES, OF_PRIMITIVE_TRIANGLE_STRIP, OF_PRIMITIVE_LINES, OF_PRIMITIVE_POINTS };
enum ofRectMode { OF_RECTMODE_CORNER, OF_RECTMODE_CENTER };
enum ofMatrixMode { OF_MATRIX_MODELVIEW, OF_MATRIX_PROJECTION, OF_MATRIX_TEXTURE };
#define OF_TTF_SANS "sans-serif"
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_DEPTH_TEST 0x0B71
#define GL_CULL_FACE 0x0B44
#define GL_LINEAR_MIPMAP_NEAREST 0x2701
#define GL_LINEAR_MIPMAP_LINEAR 0x2703
#define GL_REPEAT 0x2901
#define GL_TEXTURE_2D 0x0DE1
#define GL_DEPTH_COMPONENT24 0x81A6
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
typedef unsigned int GLenum;
enum ofPolyRenderMode { OF_MESH_POINTS, OF_MESH_WIREFRAME, OF_MESH_FILL };
typedef unsigned int ofIndexType;
inline void glEnable(int) {}
inline void glDisable(int) {}

// ---- the stub's own state ---------------------------------------------------
namespace ofstub {
struct State {
    int width = 1024, height = 768, frame = 0, mouseX = 0, mouseY = 0;
    double lastFrameTime = 1.0 / 60, elapsed = 0, targetFps = 60;
    long drawCalls = 0;
    bool exitRequested = false;
    std::vector<glm::mat4> stack{ glm::mat4(1) };
    glm::mat4 view = glm::mat4(1);
    std::string clipboard, windowTitle;
    std::vector<std::string> savedScreens, savedFiles;
};
inline State& st() { static State s; return s; }
inline void draw() { st().drawCalls++; }
inline glm::mat4& top() { return st().stack.back(); }
}

// ---- utilities ------------------------------------------------------------------
template <typename T> std::string ofToString(const T& v) { std::ostringstream o; o << v; return o.str(); }
template <typename T> std::string ofToString(const T& v, int precision) { std::ostringstream o; o.precision(precision); o << std::fixed << v; return o.str(); }
template <typename T> std::string ofToString(const T& v, int precision, int width, char fill = ' ') { std::ostringstream o; o.precision(precision); o.width(width); o.fill(fill); o << std::fixed << v; return o.str(); }
inline void ofSeedRandom(int s) { std::srand(s); }
inline float ofRandom(float max) { return max * (std::rand() / (float)RAND_MAX); }
inline float ofRandom(float min, float max) { return min + (max - min) * (std::rand() / (float)RAND_MAX); }
inline float ofRandomuf() { return std::rand() / (float)RAND_MAX; }
inline float ofMap(float v, float inMin, float inMax, float outMin, float outMax, bool clamp = false) {
    float r = (inMax == inMin) ? outMin : outMin + (outMax - outMin) * ((v - inMin) / (inMax - inMin));
    if (clamp) r = std::min(std::max(r, std::min(outMin, outMax)), std::max(outMin, outMax));
    return r;
}
inline float ofLerp(float a, float b, float t) { return a + (b - a) * t; }
inline float ofClamp(float v, float lo, float hi) { return std::min(std::max(v, lo), hi); }
inline float ofWrap(float v, float lo, float hi) { float r = hi - lo; return r <= 0 ? lo : lo + std::fmod(std::fmod(v - lo, r) + r, r); }
inline void ofExit(int = 0) { ofstub::st().exitRequested = true; }
inline void ofSetEscapeQuitsApp(bool) {}
inline void ofSetClipboardString(const std::string& s) { ofstub::st().clipboard = s; }
inline std::string ofGetClipboardString() { return ofstub::st().clipboard; }
inline void ofSaveScreen(const std::string& f) { ofstub::st().savedScreens.push_back(f); }
struct ofBuffer { std::string data; ofBuffer() {} ofBuffer(const char* d, size_t n) : data(d, n) {} void set(const std::string& s) { data = s; } std::string getText() const { return data; } };
inline bool ofBufferToFile(const std::string& path, const ofBuffer& b, bool = false) { ofstub::st().savedFiles.push_back(path); FILE* f = fopen(("/tmp/" + std::string("ofstub_") + path.substr(path.find_last_of('/') + 1)).c_str(), "wb"); if (f) { fwrite(b.data.data(), 1, b.data.size(), f); fclose(f); } return true; }
inline void ofLogNotice(const std::string& m) { std::printf("[notice] %s\n", m.c_str()); }
inline void ofLogWarning(const std::string& m) { std::printf("[warning] %s\n", m.c_str()); }

// ---- time, window, input --------------------------------------------------------
inline double ofGetLastFrameTime() { return ofstub::st().lastFrameTime; }
inline float  ofGetElapsedTimef() { return (float)ofstub::st().elapsed; }
inline uint64_t ofGetElapsedTimeMillis() { return (uint64_t)(ofstub::st().elapsed * 1000); }
inline uint64_t ofGetElapsedTimeMicros() { return (uint64_t)(ofstub::st().elapsed * 1000000); }
inline uint64_t ofGetFrameNum() { return (uint64_t)ofstub::st().frame; }
inline float  ofGetFrameRate() { return (float)(1.0 / ofstub::st().lastFrameTime); }
inline double ofGetTargetFrameRate() { return ofstub::st().targetFps; }
inline void   ofSetFrameRate(int fps) { ofstub::st().targetFps = fps; }
inline void   ofSetVerticalSync(bool) {}
inline int    ofGetWidth() { return ofstub::st().width; }
inline int    ofGetHeight() { return ofstub::st().height; }
inline int    ofGetMouseX() { return ofstub::st().mouseX; }
inline int    ofGetMouseY() { return ofstub::st().mouseY; }
inline void   ofSetWindowTitle(const std::string& t) { ofstub::st().windowTitle = t; }

// ---- color --------------------------------------------------------------------------
template <typename T> struct ofColor_ {
    T r, g, b, a;
    static constexpr float limit() { return std::is_floating_point<T>::value ? 1.f : 255.f; }
    ofColor_() : r(T(limit())), g(T(limit())), b(T(limit())), a(T(limit())) {}
    ofColor_(float gray) : r(T(gray)), g(T(gray)), b(T(gray)), a(T(limit())) {}
    ofColor_(float r_, float g_, float b_, float a_ = limit()) : r(T(r_)), g(T(g_)), b(T(b_)), a(T(a_)) {}
    static ofColor_ fromHsb(float h, float s, float v, float alpha = limit()) {
        float L = limit(); h = std::fmod(std::fmod(h, L) + L, L) / L * 6; s /= L; v /= L;
        int i = (int)std::floor(h); float f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
        float R, G, B;
        switch (i % 6) { case 0: R = v; G = t; B = p; break; case 1: R = q; G = v; B = p; break; case 2: R = p; G = v; B = t; break;
                         case 3: R = p; G = q; B = v; break; case 4: R = t; G = p; B = v; break; default: R = v; G = p; B = q; }
        return ofColor_(R * L, G * L, B * L, alpha);
    }
    void setHsb(float h, float s, float v, float alpha = limit()) { *this = fromHsb(h, s, v, alpha); }
    ofColor_ getLerped(const ofColor_& o, float t) const { return ofColor_(r + (o.r - r) * t, g + (o.g - g) * t, b + (o.b - b) * t, a + (o.a - a) * t); }
    static const ofColor_ white, black, red, green, blue, yellow;
};
template <typename T> const ofColor_<T> ofColor_<T>::white(ofColor_<T>::limit());
template <typename T> const ofColor_<T> ofColor_<T>::black(0);
template <typename T> const ofColor_<T> ofColor_<T>::red(ofColor_<T>::limit(), 0, 0);
template <typename T> const ofColor_<T> ofColor_<T>::green(0, ofColor_<T>::limit(), 0);
template <typename T> const ofColor_<T> ofColor_<T>::blue(0, 0, ofColor_<T>::limit());
template <typename T> const ofColor_<T> ofColor_<T>::yellow(ofColor_<T>::limit(), ofColor_<T>::limit(), 0);
typedef ofColor_<unsigned char> ofColor;
typedef ofColor_<float> ofFloatColor;

// ---- drawing state and primitives ------------------------------------------------
inline void ofBackground(int) {}
inline void ofClear(float, float, float, float) {}
inline void ofDisableArbTex() {}
inline void ofBackground(int, int, int, int = 255) {}
struct ofStyle { ofColor color{ 255, 255, 255 }; };
namespace ofstub {
inline ofStyle& style() { static ofStyle s; return s; }
// openFrameworks has a bug: ofPopStyle(), and what uses it, leaves the drawing color black. The stub does the same,
// so a test can tell whether our code puts the color back.
inline void loseColor() { style().color = ofColor(0, 0, 0); }
}
inline void ofSetColor(int r, int g, int b, int a = 255) { ofstub::style().color = ofColor(r, g, b, a); }
inline void ofSetColor(int gray) { ofSetColor(gray, gray, gray); }
inline void ofSetColor(const ofColor& c) { ofstub::style().color = c; }
inline ofStyle ofGetStyle() { return ofstub::style(); }
inline void ofFill() {} inline void ofNoFill() {}
inline void ofSetLineWidth(float) {}
inline void ofSetCircleResolution(int) {}
inline void ofSetRectMode(ofRectMode) {}
inline void ofPushStyle() {} inline void ofPopStyle() { ofstub::loseColor(); }
inline void ofEnableDepthTest() {} inline void ofDisableDepthTest() {}
inline void ofEnableLighting() {} inline void ofDisableLighting() {}
inline void ofEnableAlphaBlending() {} inline void ofDisableAlphaBlending() {}
inline void ofDrawCircle(float, float, float) { ofstub::draw(); }
inline void ofDrawCircle(float, float, float, float) { ofstub::draw(); }
inline void ofDrawEllipse(float, float, float, float) { ofstub::draw(); }
inline void ofDrawRectangle(float, float, float, float) { ofstub::draw(); }
struct ofRectangle; inline void ofDrawRectangle(const ofRectangle&) { ofstub::draw(); }
inline void ofDrawLine(float, float, float, float) { ofstub::draw(); }
inline void ofDrawLine(const glm::vec3&, const glm::vec3&) { ofstub::draw(); }
inline void ofDrawTriangle(float, float, float, float, float, float) { ofstub::draw(); }
inline void ofDrawArrow(const glm::vec3&, const glm::vec3&, float = 0.05f) { ofstub::draw(); }
inline void ofDrawBox(float, float, float, float) { ofstub::draw(); }
inline void ofDrawBox(const glm::vec3&, float) { ofstub::draw(); }
inline void ofDrawBox(const glm::vec3&, float, float, float) { ofstub::draw(); }
inline void ofDrawSphere(float, float, float, float) { ofstub::draw(); }
inline void ofDrawSphere(const glm::vec3&, float) { ofstub::draw(); }
inline void ofDrawAxis(float) { ofstub::draw(); }
inline void ofDrawGrid(float = 10, size_t = 8, bool = false, bool = true, bool = true, bool = true) { ofstub::draw(); }
inline void ofDrawBitmapString(const std::string&, float, float) { ofstub::draw(); }
inline void ofDrawBitmapStringHighlight(const std::string&, int, int) { ofstub::draw(); ofstub::loseColor(); }
inline void ofDrawBitmapStringHighlight(const std::string&, float, float) { ofstub::draw(); ofstub::loseColor(); }

// ---- matrix stack (real math, so ofGetCurrentMatrix can be checked) ---------------
inline void ofPushMatrix() { ofstub::st().stack.push_back(ofstub::top()); }
inline void ofPopMatrix() { if (ofstub::st().stack.size() > 1) ofstub::st().stack.pop_back(); }
inline void ofTranslate(float x, float y, float z = 0) { ofstub::top() = glm::translate(ofstub::top(), glm::vec3(x, y, z)); }
inline void ofTranslate(const glm::vec3& p) { ofTranslate(p.x, p.y, p.z); }
inline void ofRotateDeg(float deg) { ofstub::top() = glm::rotate(ofstub::top(), glm::radians(deg), glm::vec3(0, 0, 1)); }
inline void ofRotateDeg(float deg, float x, float y, float z) { ofstub::top() = glm::rotate(ofstub::top(), glm::radians(deg), glm::vec3(x, y, z)); }
inline void ofRotateXDeg(float deg) { ofRotateDeg(deg, 1, 0, 0); }
inline void ofRotateYDeg(float deg) { ofRotateDeg(deg, 0, 1, 0); }
inline void ofRotateZDeg(float deg) { ofRotateDeg(deg, 0, 0, 1); }
inline void ofRotateRad(float rad) { ofstub::top() = glm::rotate(ofstub::top(), rad, glm::vec3(0, 0, 1)); }
inline void ofScale(float x, float y, float z = 1) { ofstub::top() = glm::scale(ofstub::top(), glm::vec3(x, y, z)); }
inline void ofMultMatrix(const glm::mat4& m) { ofstub::top() = ofstub::top() * m; }
inline void ofLoadMatrix(const glm::mat4& m) { ofstub::top() = m; }
inline void ofLoadIdentityMatrix() { ofstub::top() = glm::mat4(1); }
inline glm::mat4 ofGetCurrentMatrix(ofMatrixMode m) { return m == OF_MATRIX_MODELVIEW ? ofstub::st().view * ofstub::top() : glm::mat4(1); }

// ---- geometry types --------------------------------------------------------------------
struct ofRectangle {
    float x = 0, y = 0, width = 0, height = 0;
    ofRectangle() {}
    ofRectangle(float x_, float y_, float w, float h) : x(x_), y(y_), width(w), height(h) {}
    bool inside(float px, float py) const { return px >= x && px <= x + width && py >= y && py <= y + height; }
    bool intersects(const ofRectangle& o) const { return x < o.x + o.width && o.x < x + width && y < o.y + o.height && o.y < y + height; }
    float getLeft() const { return x; } float getRight() const { return x + width; } float getTop() const { return y; } float getBottom() const { return y + height; }
};

struct ofPolyline {
    std::vector<glm::vec3> pts; bool closed = false;
    void addVertex(float x, float y, float z = 0) { pts.push_back({ x, y, z }); }
    void addVertex(const glm::vec3& p) { pts.push_back(p); }
    void curveTo(const glm::vec3& p) { pts.push_back(p); }
    void bezierTo(const glm::vec3&, const glm::vec3&, const glm::vec3& p) { pts.push_back(p); }
    void close() { closed = true; }
    void clear() { pts.clear(); }
    size_t size() const { return pts.size(); }
    glm::vec3& operator[](int i) { return pts[i]; }
    const glm::vec3& operator[](int i) const { return pts[i]; }
    std::vector<glm::vec3>& getVertices() { return pts; }
    float getPerimeter() const { float s = 0; for (size_t i = 1; i < pts.size(); i++) s += glm::distance(pts[i - 1], pts[i]); return s; }
    glm::vec3 getPointAtPercent(float t) const {
        if (pts.empty()) return {}; if (pts.size() == 1) return pts[0];
        float target = t * getPerimeter(), acc = 0;
        for (size_t i = 1; i < pts.size(); i++) { float d = glm::distance(pts[i - 1], pts[i]); if (acc + d >= target) return glm::mix(pts[i - 1], pts[i], d > 0 ? (target - acc) / d : 0); acc += d; }
        return pts.back();
    }
    ofPolyline getSmoothed(int, float = 0) const { return *this; }
    void draw() const { ofstub::draw(); }
};
struct ofPath {
    void moveTo(float, float) {} void lineTo(float, float) {}
    void bezierTo(float, float, float, float, float, float) {} void curveTo(float, float) {}
    void close() {} void setFilled(bool) {} void setFillColor(const ofColor&) {} void setStrokeColor(const ofColor&) {} void setStrokeWidth(float) {}
    void draw() const { ofstub::draw(); }
};

// ---- pixels, textures, images --------------------------------------------------------
struct ofPixels {
    std::vector<unsigned char> data; size_t w = 0, h = 0; int ch = 3;
    void allocate(size_t w_, size_t h_, ofPixelFormat f) { w = w_; h = h_; ch = f == OF_PIXELS_RGBA ? 4 : (f == OF_PIXELS_GRAY ? 1 : 3); data.assign(w * h * ch, 0); }
    void setFromPixels(const unsigned char* p, size_t w_, size_t h_, ofPixelFormat f) { allocate(w_, h_, f); std::copy(p, p + w * h * ch, data.begin()); }
    void setColor(const ofColor& c) { for (size_t i = 0; i < w * h; i++) setColor(i % w, i / w, c); }
    void setColor(size_t x, size_t y, const ofColor& c) { size_t i = (y * w + x) * ch; data.at(i) = c.r; if (ch > 1) data.at(i + 1) = c.g; if (ch > 2) data.at(i + 2) = c.b; if (ch > 3) data.at(i + 3) = c.a; }
    ofColor getColor(size_t x, size_t y) const { size_t i = (y * w + x) * ch; return ofColor(data.at(i), ch > 1 ? data.at(i + 1) : data.at(i), ch > 2 ? data.at(i + 2) : data.at(i), ch > 3 ? data.at(i + 3) : 255); }
    size_t getWidth() const { return w; } size_t getHeight() const { return h; }
};
struct ofTexture {
    size_t w = 0, h = 0;
    void loadData(const ofPixels& p) { w = p.w; h = p.h; }
    void setTextureMinMagFilter(int, int) {} void setTextureWrap(int, int) {} void generateMipmap() {}
    void draw(float, float, float, float) const { ofstub::draw(); }
};
struct ofImage {
    ofPixels px;
    bool load(const std::string&) { return false; }
    ofTexture tex;
    void setFromPixels(const ofPixels& p) { px = p; tex.loadData(p); }
    ofTexture& getTexture() { return tex; }
    void update() {}
    void draw(float, float, float, float) const { ofstub::draw(); }
    void draw(float, float) const { ofstub::draw(); }
    void drawSubsection(float, float, float, float, float, float, float, float) const { ofstub::draw(); }
    size_t getWidth() const { return px.w; } size_t getHeight() const { return px.h; }
};

// ---- meshes --------------------------------------------------------------------------
struct ofMesh {
    std::vector<glm::vec3> v, n; std::vector<glm::vec2> t; std::vector<ofFloatColor> c; std::vector<ofIndexType> idx; ofPrimitiveMode mode = OF_PRIMITIVE_TRIANGLES;
    void clear() { v.clear(); n.clear(); t.clear(); c.clear(); idx.clear(); }
    void setMode(ofPrimitiveMode m) { mode = m; }
    void addVertex(const glm::vec3& p) { v.push_back(p); }
    void addNormal(const glm::vec3& p) { n.push_back(p); }
    void addTexCoord(const glm::vec2& p) { t.push_back(p); }
    void addColor(const ofFloatColor& col) { c.push_back(col); }
    void addIndex(ofIndexType i) { idx.push_back(i); }
    void addTriangle(ofIndexType a, ofIndexType b, ofIndexType d) { idx.push_back(a); idx.push_back(b); idx.push_back(d); }
    size_t getNumVertices() const { return v.size(); }
    size_t getNumIndices() const { return idx.size(); }
    glm::vec3 getVertex(size_t i) const { return v.at(i); }
    std::vector<glm::vec3>& getVertices() { return v; }
    glm::vec3 getNormal(size_t i) const { return n.at(i); }
    glm::vec2 getTexCoord(size_t i) const { return t.at(i); }
    ofIndexType getIndex(size_t i) const { return idx.at(i); }
    void draw() const { for (auto i : idx) (void)v.at(i); ofstub::draw(); }      // .at(): an out-of-range index is a real bug
    void drawWireframe() const { draw(); }
    void drawVertices() const { ofstub::draw(); }
};
struct ofVboMesh : ofMesh { ofVboMesh() {} ofVboMesh(const ofMesh& m) : ofMesh(m) {} void drawInstanced(ofPolyRenderMode, int) const { draw(); } };

// ---- shaders and framebuffers ----------------------------------------------------------
// Nothing is compiled here. The stub does catch a uniform that no shader of the program names (a typo that real
// OpenGL ignores without a word), a uniform set outside begin/end, and a program used before it is linked. With
// IGME_SHADERS=folder it writes every source there, and tools/check_shaders.sh compiles those with glslangValidator.
struct ofShader {
    std::string source; bool linked = false; mutable bool on = false;
    static void stop(const std::string& why) { std::printf("[stub] ofShader: %s\n", why.c_str()); std::fflush(stdout); std::abort(); }
    bool setupShaderFromSource(GLenum type, const std::string& s) {
        static int count = 0; source += s;
        if (const char* dir = std::getenv("IGME_SHADERS")) {
            std::string name = std::string(dir) + "/" + std::to_string(count++) + (type == GL_VERTEX_SHADER ? ".vert" : ".frag");
            if (FILE* f = std::fopen(name.c_str(), "w")) { std::fputs(s.c_str(), f); std::fclose(f); }
        }
        return true;
    }
    bool bindDefaults() { return true; }
    bool linkProgram() { return linked = true; }
    bool isLoaded() const { return linked; }
    void begin() const { if (!linked) stop("begin() before linkProgram()"); on = true; }
    void end() const { on = false; }
    void setUniform1i(const std::string& n, int) const { check(n); }
    void setUniform1f(const std::string& n, float) const { check(n); }
    void setUniform2f(const std::string& n, float, float) const { check(n); }
    void setUniform3f(const std::string& n, float, float, float) const { check(n); }
    void setUniform3f(const std::string& n, const glm::vec3&) const { check(n); }
    void setUniformMatrix4f(const std::string& n, const glm::mat4&, int = 1) const { check(n); }
    void setUniformTexture(const std::string& n, const ofTexture&, int) const { check(n); }
private:
    void check(const std::string& n) const {
        if (!on) stop("uniform " + n + " set outside begin() and end()");
        auto word = [](char c) { return std::isalnum((unsigned char)c) || c == '_'; };
        for (size_t i = source.find(n); i != std::string::npos; i = source.find(n, i + 1))
            if ((i == 0 || !word(source[i - 1])) && !word(source[i + n.size()])) return;
        stop("no shader of this program has the uniform " + n);
    }
};
struct ofFboSettings { int width = 0, height = 0, textureTarget = 0, minFilter = 0, maxFilter = 0, depthStencilInternalFormat = 0; bool useDepth = false, depthStencilAsTexture = false; };
struct ofFbo {
    ofTexture depth; ofFboSettings set;
    void allocate(const ofFboSettings& s) { set = s; }
    void begin() const { if (set.width <= 0) { std::printf("[stub] ofFbo: begin() before allocate()\n"); std::abort(); } }
    void end() const {}
    ofTexture& getDepthTexture() { if (!set.depthStencilAsTexture) { std::printf("[stub] ofFbo: the depth is not a texture\n"); std::abort(); } return depth; }
};

// ---- nodes, cameras, lights, primitives -------------------------------------------------
class ofNode {
public:
    virtual ~ofNode() {}
    void setPosition(float x, float y, float z) { pos = { x, y, z }; }
    void setPosition(const glm::vec3& p) { pos = p; }
    glm::vec3 getPosition() const { return pos; }
    void move(float x, float y, float z) { pos += glm::vec3(x, y, z); }
    void move(const glm::vec3& d) { pos += d; }
    void setOrientation(const glm::quat& q) { orient = q; }
    glm::quat getOrientationQuat() const { return orient; }
    void setScale(float s) { scl = glm::vec3(s); }
    void rotateDeg(float deg, const glm::vec3& axis) { orient = glm::normalize(orient * glm::angleAxis(glm::radians(deg), axis)); }
    void rotateAroundDeg(float deg, const glm::vec3& axis, const glm::vec3& point) { pos = point + glm::angleAxis(glm::radians(deg), axis) * (pos - point); rotateDeg(deg, axis); }
    void panDeg(float d) { rotateDeg(d, glm::vec3(0, 1, 0)); }
    void tiltDeg(float d) { rotateDeg(d, glm::vec3(1, 0, 0)); }
    void rollDeg(float d) { rotateDeg(d, glm::vec3(0, 0, 1)); }
    glm::vec3 getXAxis() const { return orient * glm::vec3(1, 0, 0); }
    glm::vec3 getYAxis() const { return orient * glm::vec3(0, 1, 0); }
    glm::vec3 getZAxis() const { return orient * glm::vec3(0, 0, 1); }
    void truck(float a) { pos += getXAxis() * a; }
    void boom(float a) { pos += getYAxis() * a; }
    void dolly(float a) { pos += getZAxis() * a; }
    void lookAt(const glm::vec3& target, const glm::vec3& up = glm::vec3(0, 1, 0)) {
        glm::vec3 f = glm::normalize(target - pos), s = glm::normalize(glm::cross(f, up)), u = glm::cross(s, f);
        glm::mat4 m(1); m[0] = glm::vec4(s, 0); m[1] = glm::vec4(u, 0); m[2] = glm::vec4(-f, 0);   // camera looks down its -z
        orient = glm::quat_cast(m);
    }
    void orbitDeg(float lon, float lat, float r, const glm::vec3& c = glm::vec3(0)) { orient = glm::angleAxis(glm::radians(lon), glm::vec3(0, 1, 0)) * glm::angleAxis(glm::radians(lat), glm::vec3(1, 0, 0)); pos = c + orient * glm::vec3(0, 0, r); }
    void setParent(ofNode& p, bool = false) { parent = &p; }
    ofNode* getParent() const { return parent; }
    glm::mat4 getLocalTransformMatrix() const { return glm::translate(glm::mat4(1), pos) * glm::mat4_cast(orient) * glm::scale(glm::mat4(1), scl); }
    glm::mat4 getGlobalTransformMatrix() const { return parent ? parent->getGlobalTransformMatrix() * getLocalTransformMatrix() : getLocalTransformMatrix(); }
    glm::vec3 getGlobalPosition() const { glm::vec4 p = getGlobalTransformMatrix() * glm::vec4(0, 0, 0, 1); return glm::vec3(p); }
    void transformGL() const { ofPushMatrix(); ofMultMatrix(getGlobalTransformMatrix()); }
    void restoreTransformGL() const { ofPopMatrix(); }
    void draw() const { ofstub::draw(); }
protected:
    glm::vec3 pos{ 0, 0, 0 }, scl{ 1, 1, 1 }; glm::quat orient; ofNode* parent = nullptr;
};
class ofCamera : public ofNode {
public:
    void setFov(float f) { fov = f; } float getFov() const { return fov; }
    void setNearClip(float n) { nearClip = n; } void setFarClip(float f) { farClip = f; }
    float getNearClip() const { return nearClip; } float getFarClip() const { return farClip; }
    void setAspectRatio(float a) { aspect = a; forceAspect = true; }
    float getAspect() const { return forceAspect ? aspect : (float)ofGetWidth() / ofGetHeight(); }
    void begin() { ofPushMatrix(); ofstub::st().view = getModelViewMatrix(); ofstub::top() = glm::mat4(1); }
    void begin(const ofRectangle&) { begin(); }
    void end() { ofPopMatrix(); ofstub::st().view = glm::mat4(1); }
    glm::mat4 getModelViewMatrix() const { return glm::inverse(getGlobalTransformMatrix()); }
    glm::mat4 getProjectionMatrix() const { return glm::perspective(glm::radians(fov), getAspect(), nearClip, farClip); }
    glm::vec3 worldToScreen(const glm::vec3& p, const ofRectangle&) const { return worldToScreen(p); }     // the examples only pass the whole window
    glm::vec3 worldToScreen(const glm::vec3& w) const {
        glm::vec4 c = getProjectionMatrix() * getModelViewMatrix() * glm::vec4(w, 1); glm::vec3 n = glm::vec3(c) / c.w;
        return { (n.x + 1) / 2 * ofGetWidth(), (1 - (n.y + 1) / 2) * ofGetHeight(), (n.z + 1) / 2 };
    }
    glm::vec3 screenToWorld(const glm::vec3& p, const ofRectangle&) const { return screenToWorld(p); }     // the examples only pass the whole window
    glm::vec3 screenToWorld(const glm::vec3& s) const {
        glm::vec4 n(s.x / ofGetWidth() * 2 - 1, 1 - s.y / ofGetHeight() * 2, s.z * 2 - 1, 1);
        glm::vec4 w = glm::inverse(getProjectionMatrix() * getModelViewMatrix()) * n; return glm::vec3(w) / w.w;
    }
protected:
    float fov = 60, nearClip = 0.1f, farClip = 10000, aspect = 1.333f; bool forceAspect = false;
};
class ofEasyCam : public ofCamera {
public:
    ofEasyCam() { setDistance(100); }
    void setDistance(float d) { dist = d; setPosition(target + glm::vec3(0, 0, d)); lookAt(target); }
    float getDistance() const { return glm::distance(getPosition(), target); }
    void setTarget(const glm::vec3& t) { target = t; setDistance(dist); }
    glm::vec3 getTarget() const { return target; }
    void enableMouseInput() { mouse = true; } void disableMouseInput() { mouse = false; }
    void setAutoDistance(bool) {}
private: glm::vec3 target{ 0, 0, 0 }; float dist = 100; bool mouse = true;
};
class ofLight : public ofNode { public: void setPointLight() {} void setDirectional() {} void enable() {} void disable() {} };
class ofMaterial { public: void begin() {} void end() {} void setDiffuseColor(const ofFloatColor&) {} void setShininess(float) {} };
class of3dPrimitive : public ofNode { public: void drawWireframe() const { ofstub::draw(); } void setResolution(int) {} };
class ofBoxPrimitive : public of3dPrimitive { public: void set(float) {} void set(float, float, float) {} };
class ofSpherePrimitive : public of3dPrimitive { public: void setRadius(float) {} };
class ofIcoSpherePrimitive : public of3dPrimitive { public: void setRadius(float) {} };
class ofConePrimitive : public of3dPrimitive { public: void set(float, float) {} };
class ofCylinderPrimitive : public of3dPrimitive { public: void set(float, float) {} };
class ofPlanePrimitive : public of3dPrimitive { public: void set(float, float) {} };

// ---- fonts ------------------------------------------------------------------------------
class ofTrueTypeFont {
public:
    bool load(const std::string&, int size, bool = true, bool = true, bool = false, float = 0.3f, int = 0) { sz = size; return true; }
    void drawString(const std::string&, float, float) const { ofstub::draw(); }
    ofRectangle getStringBoundingBox(const std::string& s, float x, float y) const { return ofRectangle(x, y - sz, (float)s.size() * sz * 0.55f, (float)sz); }
    float stringWidth(const std::string& s) const { return s.size() * sz * 0.55f; }
private: int sz = 12;
};

// ---- the app and the (fake) run loop ----------------------------------------------------
class ofBaseApp {
public:
    virtual ~ofBaseApp() {}
    virtual void setup() {} virtual void update() {} virtual void draw() {} virtual void exit() {}
    virtual void keyPressed(int) {} virtual void keyReleased(int) {}
    virtual void mouseMoved(int, int) {} virtual void mouseDragged(int, int, int) {} virtual void mousePressed(int, int, int) {} virtual void mouseReleased(int, int, int) {}
    virtual void mouseScrolled(int, int, float, float) {} virtual void windowResized(int, int) {}
    int mouseX = 0, mouseY = 0;
};
struct ofAppBaseWindow { virtual ~ofAppBaseWindow() {} };
struct ofGLWindowSettings { int w = 1024, h = 768; ofWindowMode windowMode = OF_WINDOW; void setSize(int w_, int h_) { w = w_; h = h_; } void setGLVersion(int, int) {} };
inline std::shared_ptr<ofAppBaseWindow> ofCreateWindow(const ofGLWindowSettings& s) { ofstub::st().width = s.w; ofstub::st().height = s.h; return std::make_shared<ofAppBaseWindow>(); }
inline void ofSetupOpenGL(std::shared_ptr<ofAppBaseWindow>, int w, int h, ofWindowMode) { ofstub::st().width = w; ofstub::st().height = h; }
namespace ofstub { inline std::shared_ptr<ofBaseApp>& app() { static std::shared_ptr<ofBaseApp> a; return a; } }
inline void ofRunApp(const std::shared_ptr<ofAppBaseWindow>&, std::shared_ptr<ofBaseApp> app) { ofstub::app() = app; }
inline void ofRunApp(std::shared_ptr<ofBaseApp> app) { ofstub::app() = app; }
// The fake main loop: setup, then N frames. Frames come from IGME_MAX_FRAMES (default 300) unless the app calls ofExit().
inline void ofRunMainLoop() {
    auto app = ofstub::app(); if (!app) return;
    int maxFrames = std::getenv("IGME_MAX_FRAMES") ? std::atoi(std::getenv("IGME_MAX_FRAMES")) : 300;
    app->setup();
    for (int f = 0; f < maxFrames && !ofstub::st().exitRequested; f++) {
        ofstub::st().frame++; ofstub::st().elapsed += ofstub::st().lastFrameTime;
        ofstub::st().stack.assign(1, glm::mat4(1));
        app->update();
        app->draw();
    }
    app->exit();
}
