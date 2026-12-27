// Stars: gravity between many bodies. Every one pulls on every other one.
// sky.h holds the scenes, and Stars in the physics library does the rest. This file only draws and reads the mouse and keys.
#include "../../shared/view3d.h"
#include "sky.h"
#include <chrono>
#include <deque>

class StarsApp : public atlas::App {
    const float STEP = 1.0f / 120;
    Sky sky;
    View view;
    atlas::Panel panel{ "stars", { 12, 128 } };
    float left = 0, speed = 1, milliseconds = 0;
    int frame = 0;
    bool paused = false, trails = true, onPanel = false;
    Sky::Cost cost{ 0, 0 };
    std::vector<std::deque<glm::vec3>> paths;           // where each planet has been
    glm::vec2 last{ 0, 0 };

    void setup() override {
        panel.slider("stars at the start", sky.count, 100, 5000);
        panel.slider("wide", sky.stars.gravity.wide, 0.0f, 1.0f);
        panel.slider("time", speed, 0.1f, 1.0f);
        panel.toggle("trails", trails);
        start(Sky::Galaxies);
    }
    void start(Sky::Scene scene) {
        sky.start(scene);
        paths.assign(scene == Sky::Planets ? sky.stars.x.size() : 0, {});
        view.distance = scene == Sky::Planets ? 16.0f : 30.0f;
        view.up = 0.6f;
        frame = 0;
    }

    void update() override {
        view.place();
        if (!paused) {
            auto begin = std::chrono::steady_clock::now();
            int steps = 0;
            for (left += std::min(atlas::dt(), 2 * STEP) * speed; left >= STEP; left -= STEP, ++steps) {
                sky.step(STEP);
                for (std::size_t i = 0; i < paths.size(); ++i) {
                    paths[i].push_back(sky.stars.x[i]);
                    if (paths[i].size() > 400) paths[i].pop_front();
                }
            }
            float took = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - begin).count();
            if (steps > 0) milliseconds += (took / float(steps) - milliseconds) * 0.1f;
        }
        if (frame++ % 30 == 0) cost = sky.cost();
    }

    void draw() override {
        static const atlas::Color planets[] = { { 255, 210, 90 }, { 180, 170, 160 }, { 235, 160, 90 }, { 90, 160, 235 }, { 210, 170, 130 }, { 230, 230, 235 } };
        static const float sizes[] = { 0.45f, 0.08f, 0.12f, 0.13f, 0.2f, 0.05f };
        atlas::background(8, 9, 14);
        atlas::fill(true);
        view.camera.begin();
        if (sky.scene == Sky::Planets) {
            for (std::size_t i = 0; i < sky.stars.x.size(); ++i) {
                atlas::Color c = planets[i];
                atlas::color(c);
                atlas::sphere(sky.stars.x[i], sizes[i]);
                atlas::color(darker(c, 0.5f));
                if (trails) for (std::size_t k = 1; k < paths[i].size(); ++k) atlas::line(paths[i][k - 1], paths[i][k]);
            }
        } else if (sky.scene == Sky::Galaxies) {        // the two heavy middles
            for (std::size_t i = 0; i < sky.stars.x.size(); ++i)
                if (sky.stars.mass[i] > 50) { atlas::color(255, 240, 200); atlas::sphere(sky.stars.x[i], 0.25f); }
        }
        view.camera.end();
        if (sky.scene != Sky::Planets) drawDots();

        atlas::color(255, 255, 255);
        atlas::hud("stars " + std::to_string(sky.stars.x.size()) + "   one step takes " + atlas::fmt(milliseconds, 1) + " ms" + (paused ? "   PAUSED" : "") + "\n"
                   "pulls added up for each star: " + atlas::fmt(cost.pulls, 0) + " of " + std::to_string(sky.stars.x.size() - 1) + ", off by " + atlas::fmt(100 * cost.off, 2) + "%\n"
                   "keys: 1 two galaxies, 2 sun and planets, 3 cloud, p pauses\n"
                   "drag goes around, scroll zooms");
        panel.draw();
    }
    // Each star is a dot in the window, larger when it is closer.
    void drawDots() {
        glm::vec3 eye = view.camera.position(), ahead = glm::normalize(view.target - eye);
        for (std::size_t i = 0; i < sky.stars.x.size(); ++i) {
            if (sky.stars.mass[i] > 50) continue;
            float far = glm::dot(sky.stars.x[i] - eye, ahead);
            if (far < 0.1f) continue;                   // behind the camera
            glm::vec3 p = view.camera.worldToScreen(sky.stars.x[i]);
            if (sky.group[i]) atlas::color(255, 170, 110, 200); else atlas::color(140, 190, 255, 200);
            atlas::circle(glm::vec2(p), std::clamp(34.0f / far, 1.0f, 5.0f));
        }
    }

    void keyPressed(int key) override {
        if (key >= '1' && key <= '3') start(Sky::Scene(key - '1'));
        if (key == 'p') paused = !paused;
    }
    void mousePressed(glm::vec2 pos, int) override { last = pos; onPanel = pos.x < 230 && pos.y > 122 && pos.y < 235; }
    void mouseDragged(glm::vec2 pos, int) override { if (!onPanel) view.drag(pos - last); last = pos; }
    void mouseScrolled(glm::vec2, float amount) override { view.scroll(amount); }
};

int main(int argc, char** argv) { return atlas::run<StarsApp>({ 1100, 760, "Stars" }, argc, argv); }
