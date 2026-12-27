// Robot arm: a robot arm and a crane, whose joints can't come apart, moved by motors.
// arm.h holds the scenes, and Linkage and Pid in the physics library do the rest. This file only draws and reads the mouse and keys.
#include "../../shared/view3d.h"
#include "arm.h"

class ArmApp : public atlas::App {
    const float STEP = 1.0f / 240;
    Arm arm;
    View view;
    atlas::Panel panel{ "arm", { 12, 116 } };
    float left = 0, height = 1.4f;
    bool paused = false, moved = false, onPanel = false;
    glm::vec2 last{ 0, 0 };

    void setup() override {
        panel.slider("weight (kg)", arm.weight, 1.0f, 1000.0f);
        panel.slider("strongest push", arm.strongest, 0.0f, 10000.0f);
        panel.slider("quickness", arm.quickness, 1.0f, 12.0f);
        panel.slider("goal height (m)", height, 0.6f, 3.4f);
        panel.toggle("calm the crane", arm.calm);
        start(Arm::Robot);
    }
    void start(Arm::Scene scene) {
        if (scene == Arm::Robot) arm.robot(); else arm.crane();
        height = scene == Arm::Robot ? arm.goal.y : height;
        view.target = scene == Arm::Robot ? glm::vec3(0, 1.2f, 0) : glm::vec3(0, 3.2f, 0);
        view.distance = scene == Arm::Robot ? 6.0f : 13.0f;
        view.around = 0.4f;
        view.up = scene == Arm::Robot ? 0.4f : 0.15f;
    }

    void update() override {
        view.place();
        if (arm.scene == Arm::Robot) arm.goal.y = height;
        if (paused) return;
        for (left += std::min(atlas::dt(), 8 * STEP); left >= STEP; left -= STEP) arm.step(STEP);
    }

    void draw() override {
        atlas::background(28, 30, 36);
        view.camera.begin();
        atlas::fill(true);
        drawGround(6);
        for (int i = 0; i < int(arm.linkage.links.size()); ++i) {
            atlas::physics::Solid3 s;
            static_cast<atlas::physics::Body3&>(s) = arm.linkage.links[i].body;
            s.half = arm.half[i];
            drawBox(s, i == arm.load ? atlas::Color{ 200, 80, 70 } : i == 0 ? atlas::Color{ 112, 117, 128 } : atlas::Color{ 235, 170, 60 });
        }
        if (arm.scene == Arm::Crane) {
            atlas::color(150, 155, 165);
            for (float z : { -0.3f, 0.3f }) atlas::line(glm::vec3(-6.4f, Arm::Rail - 0.16f, z), glm::vec3(6.4f, Arm::Rail - 0.16f, z));
        }
        atlas::color(120, 220, 255);
        atlas::sphere(arm.goal, 0.05f);
        atlas::line(arm.goal, glm::vec3(arm.goal.x, 0, arm.goal.z));
        view.camera.end();

        atlas::color(255, 255, 255);
        const auto& links = arm.linkage.links;
        std::string say = arm.scene == Arm::Robot
            ? "hand to goal " + atlas::fmt(100 * glm::length(arm.hand() - arm.goal), 1) + " cm   shoulder " + atlas::fmt(links[1].push, 0) + " N m   elbow " + atlas::fmt(links[2].push, 0) + " N m"
            : "swing " + atlas::fmt(100 * arm.swing(), 1) + " cm   push on the cart " + atlas::fmt(links[0].push, 0) + " N   steps in 1/240 s: " + std::to_string(arm.linkage.steps);
        atlas::hud(say + (paused ? "   PAUSED" : "") + "\n"
                   "keys: 1 robot arm, 2 crane, space shoves the weight, p pauses\n"
                   "click to move the goal (blue), drag goes around, scroll zooms");
        panel.draw();
    }

    // The goal goes to the place under the mouse, at the height that it has now.
    void moveGoal(glm::vec2 pos) {
        glm::vec3 eye = view.camera.position(), way = view.through(pos);
        if (arm.scene == Arm::Crane) {                      // the place on the rail that is closest to the mouse
            if (std::abs(way.z) > 1e-3f) arm.goal.x = std::clamp(eye.x - way.x * eye.z / way.z, -5.5f, 5.5f);
            return;
        }
        float t = (arm.goal.y - eye.y) / way.y;
        if (!(t > 0.0f && t < 100.0f)) return;              // the mouse is above the horizon
        glm::vec2 p(eye.x + way.x * t, eye.z + way.z * t);
        float far = glm::length(p);
        if (far > 2.1f) p *= 2.1f / far;
        arm.goal.x = p.x;
        arm.goal.z = p.y;
    }

    void keyPressed(int key) override {
        if (key == '1') start(Arm::Robot);
        if (key == '2') start(Arm::Crane);
        if (key == ' ') arm.linkage.hit(arm.load, arm.linkage.links[arm.load].body.x, glm::vec3(0.6f, 0, 1.2f) * arm.weight);
        if (key == 'p') paused = !paused;
    }
    void mousePressed(glm::vec2 pos, int) override { last = pos; moved = false; onPanel = pos.x < 230 && pos.y > 110 && pos.y < 240; }
    void mouseDragged(glm::vec2 pos, int) override {
        if (glm::length(pos - last) > 3) moved = true;
        if (onPanel || !moved) return;                      // dragging a slider must not also turn the camera
        view.drag(pos - last);
        last = pos;
    }
    void mouseReleased(glm::vec2 pos, int) override { if (!onPanel && !moved) moveGoal(pos); }
    void mouseScrolled(glm::vec2, float amount) override { view.scroll(amount); }
};

int main(int argc, char** argv) { return atlas::run<ArmApp>({ 1100, 760, "Robot arm" }, argc, argv); }
