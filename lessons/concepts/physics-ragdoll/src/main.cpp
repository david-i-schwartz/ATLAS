// Ragdoll: capsules held together by joints that only bend so far, falling down stairs.
// doll.h holds the scene, and World3 in the physics library does the rest. This file only draws and reads the mouse and keys.
#include "../../shared/view3d.h"
#include "doll.h"

class Ragdoll : public atlas::App {
    const float STEP = 1.0f / 240;                      // light limbs on a heavy body need short steps
    Doll doll;
    View view;
    atlas::Panel panel{ "doll", { 12, 100 } };
    float left = 0, speed = 1;
    bool paused = false, bones = false;
    glm::vec2 last{ 0, 0 };

    void setup() override {
        panel.slider("time", speed, 0.1f, 1.0f);
        panel.slider("friction", doll.world.friction, 0.0f, 1.0f);
        panel.slider("stiffness", doll.stiffness, 0.0f, 10.0f);
        panel.slider("looser (r)", doll.loose, 0.2f, 3.0f);
        panel.toggle("show joints", bones);
        view.distance = 6;
        view.around = 0.9f;
        restart();
    }
    void restart() { doll.start(); view.target = doll.part(Doll::Chest).x; }

    void update() override {
        view.target += (doll.part(Doll::Chest).x - view.target) * std::min(1.0f, 4 * atlas::dt());      // follow, but softly
        view.place();
        if (paused) return;
        left += std::min(atlas::dt(), 8 * STEP) * speed;
        for (; left >= STEP; left -= STEP) doll.step(STEP);
    }

    void draw() override {
        static const atlas::Color colors[Doll::Parts] = {
            { 70, 90, 150 }, { 200, 80, 70 }, { 235, 190, 150 }, { 220, 110, 90 }, { 235, 190, 150 }, { 180, 70, 60 }, { 215, 170, 130 },
            { 85, 110, 175 }, { 110, 140, 205 }, { 60, 80, 135 }, { 80, 105, 165 } };
        atlas::background(28, 30, 36);
        view.camera.begin();
        atlas::fill(true);
        drawGround(10);
        const auto& solids = doll.world.solids;
        for (int i = 1; i < doll.firstPart; ++i) drawBox(solids[i], i % 2 ? atlas::Color{ 112, 117, 128 } : atlas::Color{ 92, 97, 108 });
        if (!bones) for (int k = 0; k < Doll::Parts; ++k) drawSolid(doll.part(k), colors[k]);
        else for (const auto& j : doll.world.joints) {          // a line from each middle to the joint
            const auto &a = solids[j.a], &b = solids[j.b];
            glm::vec3 p = a.x + a.q * j.atA;
            atlas::color(200, 200, 210);
            atlas::line(a.x, p);
            atlas::line(p, b.x);
            if (j.kind == atlas::physics::Joint3::Ball) atlas::color(255, 200, 80); else atlas::color(120, 220, 255);
            atlas::sphere(p, 0.03f);
        }
        view.camera.end();

        atlas::color(255, 255, 255);
        atlas::hud("worst gap in a joint " + atlas::fmt(doll.gap() * 1000, 1) + " mm" + (paused ? "   PAUSED" : "") + "\n"
                   "keys: r starts again, space pushes, p pauses\n"
                   "drag goes around, scroll zooms" + (bones ? "\nyellow: ball joints, blue: hinges" : ""));
        panel.draw();
    }

    void keyPressed(int key) override {
        if (key == 'r') restart();
        if (key == ' ') doll.push({ 0, 3, 3 });
        if (key == 'p') paused = !paused;
    }
    void mousePressed(glm::vec2 pos, int) override { last = pos; onPanel = pos.x < 230 && pos.y > 95 && pos.y < 225; }
    void mouseDragged(glm::vec2 pos, int) override { if (!onPanel) view.drag(pos - last); last = pos; }
    void mouseScrolled(glm::vec2, float amount) override { view.scroll(amount); }
    bool onPanel = false;                               // dragging a slider must not also turn the camera
};

int main(int argc, char** argv) { return atlas::run<Ragdoll>({ 1100, 760, "Ragdoll" }, argc, argv); }
