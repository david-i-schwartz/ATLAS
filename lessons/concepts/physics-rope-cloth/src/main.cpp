// Rope and cloth: points joined by springs, and three ways to step them.
// threads.h holds the scenes, and the physics library does the rest. This file only draws and reads the mouse and keys.
#include "../../shared/view3d.h"
#include "threads.h"

class RopeCloth : public atlas::App {
    const float FRAME = 1.0f / 60;
    Threads threads;
    View view;
    atlas::Panel panel{ "threads", { 12, 116 } };
    float left = 0, wind = 6, grabDepth = 0, oldMass = 0;
    int grabbed = -1;
    bool paused = false, showThreads = false, onPanel = false;
    glm::vec2 last{ 0, 0 };

    void setup() override {
        panel.slider("wind (m/s)", wind, 0.0f, 15.0f);
        panel.slider("stiffness (N/m)", threads.stiffness, 50.0f, 3000.0f);
        panel.slider("passes", threads.passes, 1, 60);
        panel.toggle("show the threads", showThreads);
        view.distance = 6;
        view.up = 0.2f;
        start('1');
    }
    void start(int key) {
        grabbed = -1;
        if (key == '1') threads.flag();
        if (key == '2') threads.drop();
        if (key == '3') threads.rope();
        wind = key == '1' ? 6.0f : 0.0f;
        view.target = key == '1' ? glm::vec3(1, 1.9f, 0) : glm::vec3(0, 1.5f, 0);
    }

    void update() override {
        view.place();
        if (paused) return;
        threads.net.wind = glm::vec3(1, 0, 0.25f) * wind;
        left += std::min(atlas::dt(), 2 * FRAME);       // on a slow computer it runs in slow motion, and does not freeze
        for (; left >= FRAME; left -= FRAME) {
            if (grabbed >= 0) drag();
            threads.frame(FRAME);
        }
    }

    // ---- drag a point: it is held, and follows the mouse at the depth where it was ----
    void grab(glm::vec2 pos) {
        float best = 22.0f;                             // pixels
        for (std::size_t i = 0; i < threads.net.points.size(); ++i) {
            glm::vec3 s = view.camera.worldToScreen(threads.net.points[i].x);
            float away = glm::length(glm::vec2(s) - pos);
            if (away < best) { best = away; grabbed = int(i); grabDepth = s.z; }
        }
        if (grabbed < 0) return;
        oldMass = threads.net.points[std::size_t(grabbed)].im;
        threads.hold(grabbed);
    }
    void drag() {
        glm::vec2 m = atlas::mouse();
        glm::vec3& x = threads.net.points[std::size_t(grabbed)].x;
        glm::vec3 to = view.camera.screenToWorld({ m.x, m.y, grabDepth }), d = to - x;
        float away = glm::length(d), most = 5.0f * FRAME;        // at most 5 m/s, so that a quick jerk can't rip it
        x += away > most ? d * (most / away) : d;
    }
    void release() {
        if (grabbed >= 0) threads.net.points[std::size_t(grabbed)].im = oldMass;
        grabbed = -1;
    }

    void draw() override {
        atlas::background(28, 30, 36);
        view.camera.begin();
        atlas::fill(true);
        drawGround(6);
        if (threads.ball.r > 0) { atlas::color(90, 100, 120); atlas::sphere(threads.ball.c, threads.ball.r); }
        if (threads.nx > 0 && !showThreads) drawCloth(); else drawThreads();
        atlas::color(255, 210, 90);
        for (const auto& p : threads.net.points) if (p.im == 0.0f) atlas::sphere(p.x, 0.02f);
        view.camera.end();

        const char* ways[] = { "springs", "implicit springs", "fixed lengths" };
        atlas::color(255, 255, 255);
        atlas::hud("points " + std::to_string(threads.net.points.size()) + "   way: " + ways[threads.way] + "   steps in a frame " + std::to_string(threads.steps) +
                   "   most stretch " + atlas::fmt(100 * threads.stretch(), 1) + "%" + (paused ? "   PAUSED" : "") + "\n"
                   "keys: 1 flag, 2 cloth on a ball, 3 rope with a weight\n"
                   "      m changes the way, k lets go, p pauses\n"
                   "drag a point to pull it, drag elsewhere to go around, scroll zooms");
        panel.draw();
    }
    // The core has no triangles in 3-D, so each square is a box, pressed flat and sheared to fit three of its corners.
    void drawCloth() {
        glm::vec3 light = glm::normalize(glm::vec3(0.4f, 0.8f, 0.5f));
        auto x = [&](int i, int j) { return threads.net.points[std::size_t(threads.at(i, j))].x; };
        for (int j = 0; j < threads.ny; ++j)
            for (int i = 0; i < threads.nx; ++i) {
                glm::vec3 u = 0.5f * (x(i + 1, j) - x(i, j) + x(i + 1, j + 1) - x(i, j + 1));
                glm::vec3 v = 0.5f * (x(i, j + 1) - x(i, j) + x(i + 1, j + 1) - x(i + 1, j));
                glm::vec3 n = glm::cross(u, v), middle = 0.25f * (x(i, j) + x(i + 1, j) + x(i, j + 1) + x(i + 1, j + 1));
                float size = glm::length(n);
                if (size < 1e-9f) continue;
                n /= size;
                atlas::Color c = (i / 4 + j / 4) % 2 ? atlas::Color{ 235, 110, 80 } : atlas::Color{ 245, 235, 215 };
                atlas::color(darker(c, 0.45f + 0.55f * std::abs(glm::dot(n, light))));
                atlas::Push keep;
                atlas::mult(glm::mat4(glm::vec4(u * 1.02f, 0), glm::vec4(v * 1.02f, 0), glm::vec4(n * 0.004f, 0), glm::vec4(middle, 1)));
                atlas::box({ 0, 0, 0 }, 1);
            }
    }
    // Blue is slack or at rest, and red is stretched by 5% or more.
    void drawThreads() {
        atlas::lineWidth(threads.nx == 0 ? 4.0f : 1.0f);
        for (const auto& s : threads.net.springs) {
            if (s.push) continue;
            auto now = springState(threads.net, s);
            float tight = std::clamp((now.length / s.rest - 1.0f) / 0.05f, 0.0f, 1.0f);
            atlas::color(int(90 + 165 * tight), int(170 - 90 * tight), int(255 - 185 * tight));
            atlas::line(threads.net.points[std::size_t(s.a)].x, threads.net.points[std::size_t(s.b)].x);
        }
        atlas::lineWidth(1);
        if (threads.nx == 0) { atlas::color(230, 90, 70); atlas::sphere(threads.net.points.back().x, 0.12f); }
    }

    void keyPressed(int key) override {
        if (key >= '1' && key <= '3') start(key);
        if (key == 'm') threads.way = (threads.way + 1) % 3;
        if (key == 'k') { grabbed = -1; threads.letGo(); }
        if (key == 'p') paused = !paused;
    }
    void mousePressed(glm::vec2 pos, int) override {
        last = pos;
        onPanel = pos.x < 230 && pos.y > 110 && pos.y < 230;
        if (!onPanel) grab(pos);
    }
    void mouseDragged(glm::vec2 pos, int) override { if (!onPanel && grabbed < 0) view.drag(pos - last); last = pos; }
    void mouseReleased(glm::vec2, int) override { release(); }
    void mouseScrolled(glm::vec2, float amount) override { view.scroll(amount); }
};

int main(int argc, char** argv) { return atlas::run<RopeCloth>({ 1100, 760, "Rope and cloth" }, argc, argv); }
