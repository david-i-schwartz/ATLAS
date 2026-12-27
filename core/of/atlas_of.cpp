// The ATLAS graphics core on openFrameworks.
// This is the only file in ATLAS, outside course/igme309, that includes openFrameworks. Every call in
// atlas/core.h is forwarded to the openFrameworks call that does the same thing; openFrameworks itself
// is used as released and is not modified. Grown from course/igme309/igme/draw.h.
#include "atlas/core.h"
#include "ofMain.h"
#include "ofxGui.h"
#include <algorithm>
#include <cstdlib>
#include <set>
#include <string>
#include <vector>

namespace atlas {

// ---- the app: an ofBaseApp that forwards to the lesson's atlas::App -----------
namespace {

struct InputState {
    std::set<int> keys;        // keys held now
    bool buttons[3] = { false, false, false };
};
InputState& input() { static InputState s; return s; }

// Puts the drawing color back when it goes out of scope. openFrameworks' ofPopStyle() brings it back wrong
// (usually black), and ofDrawBitmapStringHighlight uses it.
struct KeepColor {
    ofColor before = ofGetStyle().color;
    ~KeepColor() { ofSetColor(before); }
};

int toAtlasKey(int ofKey) {
    switch (ofKey) {
        case OF_KEY_BACKSPACE: return KeyBackspace;
        case OF_KEY_TAB:       return KeyTab;
        case OF_KEY_RETURN:    return KeyEnter;
        case OF_KEY_ESC:       return KeyEscape;
        case OF_KEY_LEFT:      return KeyLeft;
        case OF_KEY_UP:        return KeyUp;
        case OF_KEY_RIGHT:     return KeyRight;
        case OF_KEY_DOWN:      return KeyDown;
        case OF_KEY_SHIFT:     return KeyShift;
        default:               return ofKey;       // characters pass through
    }
}

class Bridge : public ofBaseApp {
public:
    Bridge(std::function<std::unique_ptr<App>()> makeApp, std::string title, int maxFrames)
        : makeApp(std::move(makeApp)), title(std::move(title)), maxFrames(maxFrames) {}

    void setup() override {
        ofSetWindowTitle(title);
        app = makeApp();                 // created here, after the window exists
        app->setup();
    }
    void update() override {
        app->update();
        if (maxFrames > 0 && ++frame >= maxFrames) ofExit(0);
    }
    void draw() override { app->draw(); }

    void keyPressed(int key) override  { int k = toAtlasKey(key); input().keys.insert(k); app->keyPressed(k); }
    void keyReleased(int key) override { int k = toAtlasKey(key); input().keys.erase(k);  app->keyReleased(k); }
    void mouseMoved(int x, int y) override { app->mouseMoved({ (float)x, (float)y }); }
    void mousePressed(int x, int y, int button) override {
        if (button >= 0 && button < 3) input().buttons[button] = true;
        app->mousePressed({ (float)x, (float)y }, button);
    }
    void mouseDragged(int x, int y, int button) override { app->mouseDragged({ (float)x, (float)y }, button); }
    void mouseReleased(int x, int y, int button) override {
        if (button >= 0 && button < 3) input().buttons[button] = false;
        app->mouseReleased({ (float)x, (float)y }, button);
    }
    void mouseScrolled(int x, int y, float scrollX, float scrollY) override {
        (void)scrollX;
        app->mouseScrolled({ (float)x, (float)y }, scrollY);
    }

private:
    std::function<std::unique_ptr<App>()> makeApp;
    std::unique_ptr<App> app;
    std::string title;
    int maxFrames = 0, frame = 0;
};

} // namespace

int run(const std::function<std::unique_ptr<App>()>& makeApp, const WindowSettings& settings, int argc, char** argv) {
    int maxFrames = 0;
    for (int i = 1; i + 1 < argc; i++)
        if (std::string(argv[i]) == "--frames") maxFrames = std::atoi(argv[i + 1]);

    input() = InputState();
    ofGLWindowSettings window;
    window.setSize(settings.width, settings.height);
    window.windowMode = OF_WINDOW;
    auto mainWindow = ofCreateWindow(window);
    ofRunApp(mainWindow, std::make_shared<Bridge>(makeApp, settings.title, maxFrames));
    ofRunMainLoop();
    return 0;
}

void quit() { ofExit(0); }

// ---- time -------------------------------------------------------------------
// Clamped: if the window was dragged or paused for a second, objects must not teleport and physics
// must not explode.
float dt()  { return (float)std::min(ofGetLastFrameTime(), 0.1); }
float now() { return ofGetElapsedTimef(); }
float fps() { return ofGetFrameRate(); }

// ---- window and input -------------------------------------------------------
float width()      { return (float)ofGetWidth(); }
float height()     { return (float)ofGetHeight(); }
glm::vec2 center() { return { width() * 0.5f, height() * 0.5f }; }
glm::vec2 mouse()  { return { (float)ofGetMouseX(), (float)ofGetMouseY() }; }
bool mouseDown(int button) { return button >= 0 && button < 3 && input().buttons[button]; }
bool keyDown(int key)      { return input().keys.count(key) > 0; }
void title(const std::string& text) { ofSetWindowTitle(text); }

// ---- colour and style -------------------------------------------------------
Color hsb(float hue, float saturation, float brightness, float alpha) {
    ofColor c = ofColor::fromHsb(hue, saturation, brightness, alpha);
    return { c.r, c.g, c.b, c.a };
}
void background(int gray)                { ofBackground(gray); }
void background(int r, int g, int b)     { ofBackground(r, g, b); }
void color(int r, int g, int b, int a)   { ofSetColor(r, g, b, a); }
void color(Color c)                      { ofSetColor(c.r, c.g, c.b, c.a); }
void fill(bool on)                       { if (on) ofFill(); else ofNoFill(); }
void lineWidth(float pixels)             { ofSetLineWidth(pixels); }

// ---- 2D shapes --------------------------------------------------------------
void circle(glm::vec2 c, float radius)                  { ofDrawCircle(c.x, c.y, radius); }
void rect(glm::vec2 topLeft, float w, float h)          { ofDrawRectangle(topLeft.x, topLeft.y, w, h); }
void line(glm::vec2 a, glm::vec2 b)                     { ofDrawLine(a.x, a.y, b.x, b.y); }
void triangle(glm::vec2 a, glm::vec2 b, glm::vec2 c)    { ofDrawTriangle(a.x, a.y, b.x, b.y, c.x, c.y); }
void arrow(glm::vec2 from, glm::vec2 to, float head)    { ofDrawArrow(glm::vec3(from.x, from.y, 0), glm::vec3(to.x, to.y, 0), head); }

// ---- 3D shapes --------------------------------------------------------------
void box(glm::vec3 c, float size)                       { ofDrawBox(c, size); }
void sphere(glm::vec3 c, float radius)                  { ofDrawSphere(c, radius); }
void line(glm::vec3 a, glm::vec3 b)                     { ofDrawLine(a, b); }
void arrow(glm::vec3 from, glm::vec3 to, float head)    { ofDrawArrow(from, to, head); }
void axes(float size)                                   { ofDrawAxis(size); }
void grid(float step, int steps)                        { ofDrawGrid(step, (size_t)steps, false, false, true, false); }

// ---- transform stack --------------------------------------------------------
Push::Push()  { ofPushMatrix(); }
Push::~Push() { ofPopMatrix(); }
void translate(glm::vec2 offset)             { ofTranslate(offset.x, offset.y); }
void translate(glm::vec3 offset)             { ofTranslate(offset); }
void rotateDeg(float degrees)                { ofRotateDeg(degrees); }
void rotateDeg(float degrees, glm::vec3 axis){ ofRotateDeg(degrees, axis.x, axis.y, axis.z); }
void scale(float s)                          { ofScale(s, s, s); }
void scale(glm::vec2 s)                      { ofScale(s.x, s.y, 1); }
void mult(const glm::mat4& m)                { ofMultMatrix(m); }

// ---- depth ------------------------------------------------------------------
void depthTest(bool on) { if (on) ofEnableDepthTest(); else ofDisableDepthTest(); }

// ---- cameras ----------------------------------------------------------------
struct Camera::Impl { ofCamera cam; };
Camera::Camera() : impl(new Impl) {}
Camera::~Camera() = default;
void Camera::setPosition(glm::vec3 p)             { impl->cam.setPosition(p); }
glm::vec3 Camera::position() const                { return impl->cam.getPosition(); }
void Camera::lookAt(glm::vec3 target, glm::vec3 up) { impl->cam.lookAt(target, up); }
void Camera::setFovDeg(float degrees)             { impl->cam.setFov(degrees); }
void Camera::setClip(float nearDistance, float farDistance) { impl->cam.setNearClip(nearDistance); impl->cam.setFarClip(farDistance); }
void Camera::begin()                              { impl->cam.begin(); ofEnableDepthTest(); }
void Camera::end()                                { ofDisableDepthTest(); impl->cam.end(); }
glm::mat4 Camera::view() const                    { return impl->cam.getModelViewMatrix(); }
glm::mat4 Camera::projection() const              { return impl->cam.getProjectionMatrix(); }
glm::vec3 Camera::worldToScreen(glm::vec3 w) const { return impl->cam.worldToScreen(w); }
glm::vec3 Camera::screenToWorld(glm::vec3 s) const { return impl->cam.screenToWorld(s); }

struct OrbitCamera::Impl { ofEasyCam cam; };
OrbitCamera::OrbitCamera() : impl(new Impl) {}
OrbitCamera::~OrbitCamera() = default;
void OrbitCamera::setTarget(glm::vec3 target)     { impl->cam.setTarget(target); }
void OrbitCamera::setDistance(float d)            { impl->cam.setDistance(d); }
float OrbitCamera::distance() const               { return impl->cam.getDistance(); }
glm::vec3 OrbitCamera::position() const           { return impl->cam.getPosition(); }
void OrbitCamera::mouseInput(bool on)             { if (on) impl->cam.enableMouseInput(); else impl->cam.disableMouseInput(); }
void OrbitCamera::begin()                         { impl->cam.begin(); ofEnableDepthTest(); }
void OrbitCamera::end()                           { ofDisableDepthTest(); impl->cam.end(); }
glm::mat4 OrbitCamera::view() const               { return impl->cam.getModelViewMatrix(); }
glm::mat4 OrbitCamera::projection() const         { return impl->cam.getProjectionMatrix(); }
glm::vec3 OrbitCamera::worldToScreen(glm::vec3 w) const { return impl->cam.worldToScreen(w); }
glm::vec3 OrbitCamera::screenToWorld(glm::vec3 s) const { return impl->cam.screenToWorld(s); }

// ---- GUI widgets: ofxGui behind a panel bound to the lesson's variables ------
namespace {

struct Widget {
    virtual ~Widget() = default;
    virtual void addTo(ofxPanel& panel) = 0;
    virtual void sync() {}       // keep the lesson's variable and the on-screen control equal
};

// A slider or toggle. ofxGui keeps its own copy of the value in an ofParameter; each frame, whichever
// side changed since the last frame (the user dragging, or the lesson assigning) is copied to the other.
template <typename T>
struct Bound : Widget {
    ofParameter<T> param;
    T* value;
    T last;
    Bound(const std::string& label, T& v, T lo, T hi) : value(&v), last(v) { param.set(label, v, lo, hi); }
    Bound(const std::string& label, T& v) : value(&v), last(v) { param.set(label, v); }
    void addTo(ofxPanel& panel) override { panel.add(param); }
    void sync() override {
        if (param.get() != last) *value = param.get();
        else if (*value != last) param = *value;
        last = *value;
    }
};

struct Button : Widget {
    ofxButton button;
    std::string label;
    std::function<void()> onClick;
    Button(std::string label, std::function<void()> fn) : label(std::move(label)), onClick(std::move(fn)) {}
    void addTo(ofxPanel& panel) override {
        panel.add(button.setup(label));
        button.addListener(this, &Button::clicked);
    }
    void clicked() { if (onClick) onClick(); }
};

} // namespace

struct Panel::Impl {
    std::string title;
    glm::vec2 topLeft;
    ofxPanel panel;
    std::vector<std::unique_ptr<Widget>> widgets;
    size_t added = 0;          // how many widgets are already in the ofxPanel
    bool built = false;
};

Panel::Panel(const std::string& title, glm::vec2 topLeft) : impl(new Impl) {
    impl->title = title;
    impl->topLeft = topLeft;
}
Panel::~Panel() = default;
void Panel::slider(const std::string& label, float& value, float min, float max) { impl->widgets.emplace_back(new Bound<float>(label, value, min, max)); }
void Panel::slider(const std::string& label, int& value, int min, int max)       { impl->widgets.emplace_back(new Bound<int>(label, value, min, max)); }
void Panel::toggle(const std::string& label, bool& value)                        { impl->widgets.emplace_back(new Bound<bool>(label, value)); }
void Panel::button(const std::string& label, std::function<void()> onClick)      { impl->widgets.emplace_back(new Button(label, std::move(onClick))); }

void Panel::draw() {
    if (!impl->built) {        // built on the first draw, when the window and its fonts certainly exist
        impl->panel.setup(impl->title, "settings.xml", impl->topLeft.x, impl->topLeft.y);
        impl->built = true;
    }
    for (; impl->added < impl->widgets.size(); impl->added++) impl->widgets[impl->added]->addTo(impl->panel);
    for (auto& w : impl->widgets) w->sync();
    impl->panel.draw();
}

// ---- text -------------------------------------------------------------------
void text(const std::string& s, float x, float y) {
    KeepColor keep;
    ofDrawBitmapStringHighlight(s, (int)x, (int)y);
}
void hud(const std::string& extra) {
    std::string s = "fps " + fmt(fps(), 1) + "   dt " + fmt(dt() * 1000, 1) + " ms";
    if (!extra.empty()) s += "\n" + extra;
    text(s, 12, 20);
}

} // namespace atlas
