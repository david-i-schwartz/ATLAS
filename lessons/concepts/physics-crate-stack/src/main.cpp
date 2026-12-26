// Crate stack: crates that rest on each other, and a ball to throw at them.
// crates.h holds the scene, and World3 in the physics library does the rest. This file only draws and reads the mouse and keys.
#include "../../shared/view3d.h"
#include "crates.h"

class CrateStack : public atlas::App {
    const float STEP = 1.0f / 120;
    Crates crates;
    View view;
    atlas::Panel panel{ "world", { 12, 116 } };
    float left = 0, throwSpeed = 25;
    bool paused = false, forces = false;
    glm::vec2 last{ 0, 0 };

    void setup() override {
        panel.slider("friction", crates.world.friction, 0.0f, 1.0f);
        panel.slider("bounce", crates.world.restitution, 0.0f, 0.9f);
        panel.slider("passes", crates.world.passes, 1, 40);
        panel.slider("throw (m/s)", throwSpeed, 2.0f, 100.0f);
        panel.toggle("show forces", forces);
        panel.toggle("look ahead", crates.world.lookAhead);
        view.target = { 0, 1.5f, 0 };
        crates.pyramid(6);
    }

    void update() override {
        view.place();
        if (paused) return;
        left += std::min(atlas::dt(), 4 * STEP);        // on a slow computer it runs in slow motion, and does not freeze
        for (; left >= STEP; left -= STEP) crates.world.step(STEP);
    }

    void draw() override {
        atlas::background(28, 30, 36);
        view.camera.begin();
        atlas::fill(!forces);                           // see-through crates, to show the arrows inside
        drawGround(10);
        const auto& solids = crates.world.solids;
        for (std::size_t i = 1; i < solids.size(); ++i)
            drawSolid(solids[i], solids[i].radius > 0.0f ? atlas::Color{ 230, 90, 70 } : atlas::hsb(float(24 + i * 5 % 20), 150, float(170 + i * 37 % 70)));
        if (forces) {
            atlas::color(120, 220, 255);
            for (const auto& t : crates.world.touches) atlas::arrow(t.p, t.p + t.n * (t.jn / STEP * 0.002f), 0.03f);    // 500 N is 1 m
        }
        view.camera.end();

        atlas::color(255, 255, 255);
        atlas::hud("solids " + std::to_string(solids.size() - 1) + "   points that touch " + std::to_string(crates.world.touches.size()) +
                   "   on the ground " + atlas::fmt(crates.weightOnGround(STEP), 0) + " N" + (paused ? "   PAUSED" : "") + "\n"
                   "keys: 1 tower, 2 wall, 3 pyramid, space throws a ball at the mouse\n"
                   "      p pauses, n moves one step\n"
                   "drag goes around, scroll zooms");
        panel.draw();
    }

    void keyPressed(int key) override {
        if (key == '1') crates.tower(8);
        if (key == '2') crates.wall(7, 6);
        if (key == '3') crates.pyramid(6);
        if (key == ' ') crates.throwBall(view.camera.position(), view.through(atlas::mouse()) * throwSpeed);
        if (key == 'p') paused = !paused;
        if (key == 'n') { paused = true; crates.world.step(STEP); }
    }
    void mousePressed(glm::vec2 pos, int) override { last = pos; onPanel = pos.x < 230 && pos.y > 110 && pos.y < 260; }
    void mouseDragged(glm::vec2 pos, int) override { if (!onPanel) view.drag(pos - last); last = pos; }
    void mouseScrolled(glm::vec2, float amount) override { view.scroll(amount); }
    bool onPanel = false;                               // dragging a slider must not also turn the camera
};

int main(int argc, char** argv) { return atlas::run<CrateStack>({ 1100, 760, "Crate stack" }, argc, argv); }
