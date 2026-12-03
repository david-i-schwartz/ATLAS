#pragma once
// atlas/core.h -- the ATLAS graphics core: the one header a concept lesson draws through.
//
// A lesson includes this file and nothing from a graphics library. Two engines provide these calls:
// openFrameworks (core/of/) and, later, the Vulkan core (core/vulkan/). The declarations here contain
// no engine types, so a lesson builds against either one unchanged.
//
// Conventions, the same as openFrameworks' defaults so the IGME 309 examples port directly:
//   - 2D: the origin is the top-left of the window, x runs right, y runs down, units are pixels.
//   - Angles passed to the transform stack are in degrees. glm functions take radians.
//   - Colour channels run 0 to 255.
//   - Matrices are glm's: column-major, m[column][row].
#include "atlas/glm.h"
#include <functional>
#include <memory>
#include <string>

namespace atlas {

// ---- the app ----------------------------------------------------------------
// A lesson derives from App and overrides what it needs. setup() runs once after the window exists,
// then update() and draw() run once per frame, in that order.
class App {
public:
    virtual ~App() = default;
    virtual void setup() {}
    virtual void update() {}
    virtual void draw() {}
    // Keyboard: `key` is the character ('a', ' ', '1') or one of the Key values below.
    virtual void keyPressed(int key) {}
    virtual void keyReleased(int key) {}
    // Mouse: positions are in window pixels; `button` is a MouseButton.
    virtual void mouseMoved(glm::vec2 pos) {}
    virtual void mousePressed(glm::vec2 pos, int button) {}
    virtual void mouseDragged(glm::vec2 pos, int button) {}
    virtual void mouseReleased(glm::vec2 pos, int button) {}
    virtual void mouseScrolled(glm::vec2 pos, float amount) {}     // amount > 0 scrolls up
};

// Keys that are not characters. The values sit above every character code.
enum Key : int {
    KeyBackspace = 0x10000, KeyTab, KeyEnter, KeyEscape, KeyLeft, KeyUp, KeyRight, KeyDown, KeyShift
};
enum MouseButton : int { MouseLeft = 0, MouseMiddle = 1, MouseRight = 2 };

struct WindowSettings {
    int width = 1024, height = 768;
    std::string title = "ATLAS";
};

// Opens the window, creates the app, and runs it until the window closes. Returns the exit code.
// Command line: `--frames N` closes the app after N frames, which is how a lesson is smoke-tested.
int run(const std::function<std::unique_ptr<App>()>& makeApp, const WindowSettings& settings, int argc, char** argv);

// The usual main():   int main(int argc, char** argv) { return atlas::run<MyLesson>({}, argc, argv); }
// The app is created after the window, so its members may be cameras and panels.
template <typename AppType>
int run(const WindowSettings& settings = {}, int argc = 0, char** argv = nullptr) {
    return run([] { return std::unique_ptr<App>(new AppType()); }, settings, argc, argv);
}

void quit();                                   // close the app at the end of this frame

// ---- time -------------------------------------------------------------------
float dt();                                    // seconds since the last frame, never more than 0.1
float now();                                   // seconds since the app started
float fps();                                   // measured frames per second

// ---- window and input -------------------------------------------------------
float width();
float height();
glm::vec2 center();
glm::vec2 mouse();                             // current mouse position
bool mouseDown(int button = MouseLeft);        // is this button held right now?
bool keyDown(int key);                         // is this key held right now?
void title(const std::string& text);           // set the window title

// ---- colour and style -------------------------------------------------------
struct Color { int r = 255, g = 255, b = 255, a = 255; };
Color hsb(float hue, float saturation = 255, float brightness = 255, float alpha = 255);   // all 0 to 255
void background(int gray);
void background(int r, int g, int b);
void color(int r, int g, int b, int a = 255);  // colour for everything drawn after this call
void color(Color c);
void fill(bool on);                            // true: filled shapes; false: outlines
void lineWidth(float pixels);

// ---- 2D shapes --------------------------------------------------------------
void circle(glm::vec2 center, float radius);
void rect(glm::vec2 topLeft, float w, float h);
void line(glm::vec2 a, glm::vec2 b);
void triangle(glm::vec2 a, glm::vec2 b, glm::vec2 c);
void arrow(glm::vec2 from, glm::vec2 to, float headSize = 8);

// ---- 3D shapes --------------------------------------------------------------
void box(glm::vec3 center, float size);
void sphere(glm::vec3 center, float radius);
void line(glm::vec3 a, glm::vec3 b);
void arrow(glm::vec3 from, glm::vec3 to, float headSize = 8);
void axes(float size);                         // x red, y green, z blue
void grid(float step, int steps);              // a ground grid in the xz plane

// ---- transform stack --------------------------------------------------------
// Push saves the current transform and restores it when the Push goes out of scope:
//     { atlas::Push p; atlas::translate(pos); atlas::circle({0, 0}, 10); }   // transform is back here
struct Push {
    Push();
    ~Push();
    Push(const Push&) = delete;
    Push& operator=(const Push&) = delete;
};
void translate(glm::vec2 offset);
void translate(glm::vec3 offset);
void rotateDeg(float degrees);                 // about z: the 2D rotation
void rotateDeg(float degrees, glm::vec3 axis);
void scale(float s);
void scale(glm::vec2 s);
void mult(const glm::mat4& m);                 // multiply the current transform by m

// ---- depth ------------------------------------------------------------------
// Depth testing makes near things hide far things. Cameras turn it on in begin() and off in end(),
// so a lesson calls this only to draw 3D without a camera or to overlay 2D inside one.
void depthTest(bool on);

// ---- cameras ----------------------------------------------------------------
// Between begin() and end(), drawing is in 3D world space as seen by the camera, with depth testing on.

// A camera you place yourself.
class Camera {
public:
    Camera();
    ~Camera();
    Camera(const Camera&) = delete;
    Camera& operator=(const Camera&) = delete;

    void setPosition(glm::vec3 position);
    glm::vec3 position() const;
    void lookAt(glm::vec3 target, glm::vec3 up = glm::vec3(0, 1, 0));
    void setFovDeg(float verticalDegrees);
    void setClip(float nearDistance, float farDistance);

    void begin();
    void end();

    glm::mat4 view() const;                    // world space to camera space
    glm::mat4 projection() const;              // camera space to clip space
    // Screen points are (x pixels, y pixels, depth), depth 0 at the near plane and 1 at the far plane.
    glm::vec3 worldToScreen(glm::vec3 world) const;
    glm::vec3 screenToWorld(glm::vec3 screen) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

// A camera that orbits a target: drag to rotate, scroll to zoom.
class OrbitCamera {
public:
    OrbitCamera();
    ~OrbitCamera();
    OrbitCamera(const OrbitCamera&) = delete;
    OrbitCamera& operator=(const OrbitCamera&) = delete;

    void setTarget(glm::vec3 target);
    void setDistance(float distance);
    float distance() const;
    glm::vec3 position() const;
    void mouseInput(bool on);                  // turn off while the lesson uses the mouse for something else

    void begin();
    void end();

    glm::mat4 view() const;
    glm::mat4 projection() const;
    glm::vec3 worldToScreen(glm::vec3 world) const;
    glm::vec3 screenToWorld(glm::vec3 screen) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

// ---- scene nodes ------------------------------------------------------------
// A node is a position, an orientation and a scale, optionally relative to a parent node. Move the
// parent and every child follows. It is plain math with no engine behind it:
//     { atlas::Push p; atlas::mult(wheel.worldMatrix()); atlas::box({0, 0, 0}, 10); }
struct Node {
    glm::vec3 position = glm::vec3(0, 0, 0);
    glm::quat orientation = glm::quat(1, 0, 0, 0);     // identity (w, x, y, z)
    glm::vec3 scale = glm::vec3(1, 1, 1);
    const Node* parent = nullptr;                      // not owned; must outlive this node

    void rotateDeg(float degrees, glm::vec3 axis) {
        orientation = glm::normalize(orientation * glm::angleAxis(glm::radians(degrees), axis));
    }
    // Local: this node relative to its parent. Scale first, then rotate, then translate.
    glm::mat4 localMatrix() const {
        return glm::translate(glm::mat4(1.0f), position) * glm::mat4_cast(orientation) * glm::scale(glm::mat4(1.0f), scale);
    }
    // World: this node relative to the scene, through every ancestor.
    glm::mat4 worldMatrix() const { return parent ? parent->worldMatrix() * localMatrix() : localMatrix(); }
    glm::vec3 worldPosition() const { return glm::vec3(worldMatrix() * glm::vec4(0, 0, 0, 1)); }
};

// ---- GUI widgets ------------------------------------------------------------
// A small panel of controls bound to the lesson's own variables. Add the controls in setup(), call
// draw() last in draw(). The panel reads and writes the variables, which must outlive it.
class Panel {
public:
    explicit Panel(const std::string& title = "", glm::vec2 topLeft = glm::vec2(10, 10));
    ~Panel();
    Panel(const Panel&) = delete;
    Panel& operator=(const Panel&) = delete;

    void slider(const std::string& label, float& value, float min, float max);
    void slider(const std::string& label, int& value, int min, int max);
    void toggle(const std::string& label, bool& value);
    void button(const std::string& label, std::function<void()> onClick);
    void draw();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

// ---- text -------------------------------------------------------------------
void text(const std::string& s, float x, float y);     // small fixed-size text on a dark background
void hud(const std::string& extra = "");               // fps and frame time at the top-left, then `extra`

// Numbers as strings, for the HUD.
std::string fmt(float v, int decimals = 2);
std::string fmt(glm::vec2 v);
std::string fmt(glm::vec3 v);
std::string fmt(const glm::mat4& m);                   // four lines, printed row by row

} // namespace atlas
