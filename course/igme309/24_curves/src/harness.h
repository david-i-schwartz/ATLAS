#pragma once
// igme/harness.h -- test hooks for any example, real OF or the stub, with no change to ofApp.
//   exe                          normal run
//   exe --frames 120             exit after 120 frames (returns 0 unless something crashed)
//   exe --keys "1,2,w,UP,ENTER"  send one key per frame from frame 10 (tokens: a char, or UP DOWN LEFT RIGHT ENTER TAB ESC BACKSPACE SPACE)
//   exe --mouse                  move, press, drag and release the mouse across the middle of the window
//   exe --capture name.png       ofSaveScreen() on the last frame (lands in bin/data/)
// The harness wraps the app: it forwards every callback, counts frames, injects events after the
// app's own update, and captures after the app's own draw, so it also serves as the golden-image runner.
#include "ofMain.h"
#include <memory>
#include <string>
#include <vector>

namespace igme {

struct HarnessOptions {
    int frames = 0;                 // 0 = run forever (normal use)
    std::vector<int> keys;
    bool mouse = false;
    std::string capture;
    bool active() const { return frames > 0 || !keys.empty() || mouse || !capture.empty(); }
};

inline int keyToken(const std::string& t) {
    if (t == "UP") return OF_KEY_UP;   if (t == "DOWN") return OF_KEY_DOWN;   if (t == "LEFT") return OF_KEY_LEFT;   if (t == "RIGHT") return OF_KEY_RIGHT;
    if (t == "ENTER") return OF_KEY_RETURN; if (t == "TAB") return OF_KEY_TAB;  if (t == "ESC") return OF_KEY_ESC;     if (t == "BACKSPACE") return OF_KEY_BACKSPACE;
    if (t == "SPACE") return ' ';
    return t.empty() ? 0 : (unsigned char)t[0];
}

inline HarnessOptions parseArgs(int argc, char** argv) {
    HarnessOptions o;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "--frames") o.frames = std::atoi(next().c_str());
        else if (a == "--keys") { std::string s = next(), tok; for (char c : s) { if (c == ',') { if (!tok.empty()) o.keys.push_back(keyToken(tok)); tok.clear(); } else tok += c; } if (!tok.empty()) o.keys.push_back(keyToken(tok)); }
        else if (a == "--mouse") o.mouse = true;
        else if (a == "--capture") o.capture = next();
    }
    if (!o.keys.empty() && o.frames == 0) o.frames = 20 + (int)o.keys.size() * 2;
    if (o.mouse && o.frames < 60) o.frames = 60;
    if (!o.capture.empty() && o.frames == 0) o.frames = 60;
    return o;
}

class Harness : public ofBaseApp {
public:
    Harness(std::shared_ptr<ofBaseApp> inner, HarnessOptions opt) : app(inner), opt(opt) {}
    void setup() override { ofSeedRandom(42); app->setup(); }      // same random layout every run, so captures can be compared
    void update() override {
        app->update();
        frame++;
        if (!opt.keys.empty() && frame >= 10 && frame % 2 == 0) {             // one key every other frame: press, then release next frame
            size_t k = (frame - 10) / 2;
            if (k < opt.keys.size()) { app->keyPressed(opt.keys[k]); pendingRelease = opt.keys[k]; }
        } else if (pendingRelease) { app->keyReleased(pendingRelease); pendingRelease = 0; }
        if (opt.mouse) {                                                            // a scripted gesture across the middle of the window
            int cx = ofGetWidth() / 2, cy = ofGetHeight() / 2;
            if (frame == 5)  { app->mouseX = cx; app->mouseY = cy; app->mouseMoved(cx, cy); }
            if (frame == 8)  app->mousePressed(cx, cy, 0);
            if (frame > 8 && frame <= 30) { int x = cx + (frame - 8) * 6, y = cy + (frame - 8) * 3; app->mouseX = x; app->mouseY = y; app->mouseDragged(x, y, 0); }
            if (frame == 31) app->mouseReleased(cx + 132, cy + 66, 0);
            if (frame == 40) app->mousePressed(cx, cy, 2);
            if (frame == 42) app->mouseReleased(cx, cy, 2);
        }
    }
    void draw() override {
        app->draw();
        if (opt.frames > 0 && frame >= opt.frames) {
            if (!opt.capture.empty()) ofSaveScreen(opt.capture);
            ofExit();
        }
    }
    void exit() override { app->exit(); }
    void keyPressed(int k) override { app->keyPressed(k); }
    void keyReleased(int k) override { app->keyReleased(k); }
    void mouseMoved(int x, int y) override { app->mouseX = x; app->mouseY = y; app->mouseMoved(x, y); }
    void mouseDragged(int x, int y, int b) override { app->mouseX = x; app->mouseY = y; app->mouseDragged(x, y, b); }
    void mousePressed(int x, int y, int b) override { app->mouseX = x; app->mouseY = y; app->mousePressed(x, y, b); }
    void mouseReleased(int x, int y, int b) override { app->mouseReleased(x, y, b); }
    void mouseScrolled(int x, int y, float sx, float sy) override { app->mouseScrolled(x, y, sx, sy); }
    void windowResized(int w, int h) override { app->windowResized(w, h); }
private:
    std::shared_ptr<ofBaseApp> app; HarnessOptions opt; int frame = 0, pendingRelease = 0;
};

// Returns the app itself for a normal run, or the app wrapped in the harness when test flags are present.
template <class App>
std::shared_ptr<ofBaseApp> wrapForTests(int argc, char** argv) {
    HarnessOptions opt = parseArgs(argc, argv);
    std::shared_ptr<ofBaseApp> app = std::make_shared<App>();
    if (!opt.active()) return app;
    return std::make_shared<Harness>(app, opt);
}

} // namespace igme
