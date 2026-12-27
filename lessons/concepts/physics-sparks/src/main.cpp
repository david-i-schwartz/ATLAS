// Sparks, smoke, and snow: many small things that move with gravity, drag, and wind.
// air.h holds the scenes, and the physics library does the rest. This file only draws and reads the mouse and keys.
#include "atlas/core.h"
#include "air.h"
#include <algorithm>

class SparksApp : public atlas::App {
    const float STEP = 1.0f / 120;
    Air air;
    atlas::Panel panel{ "air", { 12, 104 } };
    float left = 0;
    bool paused = false, arrows = false;

    void setup() override {
        air.start(Air::Sparks);
        panel.slider("new each second", air.source.rate, 0.0f, 2000.0f);
        panel.slider("drag (1/s)", air.bits.drag, 0.0f, 10.0f);
        panel.slider("breeze (m/s)", air.breeze, -5.0f, 5.0f);
        panel.slider("gusts (m/s)", air.gusty, 0.0f, 4.0f);
        panel.toggle("swirl at the mouse", air.swirling);
        panel.toggle("show the wind", arrows);
    }

    // ---- between meters and window pixels. In the scene, y points up, and the ground is at 0 ----
    float zoom() const { return std::min(atlas::width() / (2 * air.half.x), (atlas::height() - 30) / (2 * air.half.y)); }
    glm::vec2 toWindow(glm::vec2 p) const { return { atlas::width() / 2 + p.x * zoom(), atlas::height() - 30 - p.y * zoom() }; }
    glm::vec2 toScene(glm::vec2 p) const { return { (p.x - atlas::width() / 2) / zoom(), (atlas::height() - 30 - p.y) / zoom() }; }
    static bool onPanel(glm::vec2 p) { return p.x < 230 && p.y > 98 && p.y < 235; }

    void update() override {
        glm::vec2 mouse = toScene(atlas::mouse());
        if (atlas::mouseDown() && !onPanel(atlas::mouse()) && air.scene != Air::Snow) air.source.x = mouse;
        if (air.swirling && !onPanel(atlas::mouse())) air.swirl.c = mouse;
        if (paused) return;
        for (left += std::min(atlas::dt(), 4 * STEP); left >= STEP; left -= STEP) air.step(STEP);
    }

    void draw() override {
        atlas::background(14, 15, 22);
        if (air.scene != Air::Smoke) {
            atlas::color(60, 64, 74);
            atlas::rect(toWindow({ -air.half.x, 0 }), 2 * air.half.x * zoom(), 40);
        }
        for (const auto& p : air.bits.all) {
            float done = std::min(1.0f, p.age / p.life);
            glm::vec2 at = toWindow(p.x);
            if (air.scene == Air::Sparks) {                 // white, then yellow, then dark red. The streak is 1/40 of a second long
                atlas::color(255, int(240 - 190 * done), int(200 * (1 - done) * (1 - done)), int(255 - 170 * done));
                atlas::line(at, toWindow(p.x - p.v * 0.025f));
            } else if (air.scene == Air::Smoke) {           // it spreads out and fades
                atlas::color(190, 195, 205, int(22 * (1 - done)));
                atlas::circle(at, (0.10f + 0.45f * done) * zoom());
            } else {
                atlas::color(235, 240, 255);
                atlas::circle(at, 2);
            }
        }
        if (arrows) {
            atlas::color(120, 220, 255, 150);
            for (float x = -7.5f; x < 8; x += 1)
                for (float y = 0.5f; y < 10; y += 1) {
                    glm::vec2 w = air.wind({ x, y }) * 0.25f;       // 1 m/s is a quarter of a meter long
                    if (glm::length(w) > 0.02f) atlas::arrow(toWindow({ x, y }), toWindow(glm::vec2(x, y) + w), 4);
                }
        }

        atlas::color(255, 255, 255);
        atlas::hud("bits " + std::to_string(air.bits.all.size()) + (paused ? "   PAUSED" : "") + "\n"
                   "keys: 1 sparks, 2 smoke, 3 snow, space makes 300 at once, p pauses\n"
                   + (air.scene == Air::Snow ? "" : "hold the mouse button to move the source"));
        panel.draw();
    }

    void keyPressed(int key) override {
        if (key >= '1' && key <= '3') air.start(key - '1');
        if (key == ' ') air.burst(300);
        if (key == 'p') paused = !paused;
    }
};

int main(int argc, char** argv) { return atlas::run<SparksApp>({ 1100, 760, "Sparks, smoke, and snow" }, argc, argv); }
