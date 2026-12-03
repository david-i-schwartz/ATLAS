// Graphics core demo: one screen that uses every group of calls in atlas/core.h.
// It is the first thing to build when checking the core against a new openFrameworks package, and
// CI runs it headless for 120 frames. It teaches nothing; lessons live in lessons/.
//
// What you should see: a 3D view you can orbit by dragging (a ground grid, axes, a box with a smaller
// box circling it), a panel with two sliders, a toggle and a button, a ring of 2D shapes that follows
// the mouse, and a text readout at the top-left. Arrow keys move the target; space pauses.
#include "atlas/core.h"
#include <cmath>

class Demo : public atlas::App {
public:
    void setup() override {
        camera.setDistance(400);
        panel.slider("orbit speed (deg/s)", speed, 0.0f, 360.0f);
        panel.slider("moons", moons, 1, 6);
        panel.toggle("fill", filled);
        panel.button("reset", [this] { angle = 0; planet.position = glm::vec3(0, 40, 0); });
        planet.position = glm::vec3(0, 40, 0);
        moon.parent = &planet;                       // the moon's position is relative to the planet
        moon.scale = glm::vec3(0.4f);
    }

    void update() override {
        if (paused) return;
        angle += speed * atlas::dt();
        float step = 120 * atlas::dt();
        if (atlas::keyDown(atlas::KeyLeft))  planet.position.x -= step;
        if (atlas::keyDown(atlas::KeyRight)) planet.position.x += step;
        if (atlas::keyDown(atlas::KeyUp))    planet.position.z -= step;
        if (atlas::keyDown(atlas::KeyDown))  planet.position.z += step;
    }

    void draw() override {
        atlas::background(24);
        atlas::fill(filled);

        // 3D, through the orbit camera
        camera.setTarget(planet.position);
        camera.begin();
        atlas::color(70, 70, 70);
        atlas::grid(50, 8);
        atlas::axes(100);
        atlas::color(90, 160, 255);
        { atlas::Push p; atlas::mult(planet.worldMatrix()); atlas::box({ 0, 0, 0 }, 60); }
        for (int i = 0; i < moons; i++) {
            float turn = (float)i / (float)moons;              // 0 to 1 around the ring
            float a = glm::radians(angle + 360.0f * turn);
            moon.position = glm::vec3(90 * std::cos(a), 0, 90 * std::sin(a));
            atlas::color(atlas::hsb(255.0f * turn));
            atlas::Push p;
            atlas::mult(moon.worldMatrix());
            atlas::sphere({ 0, 0, 0 }, 40);
        }
        atlas::color(255, 255, 255);
        atlas::arrow(planet.worldPosition(), planet.worldPosition() + glm::vec3(0, 80, 0), 10);
        glm::vec3 label = camera.worldToScreen(planet.worldPosition());     // where the planet is on screen
        camera.end();

        // 2D, in window pixels
        atlas::text("planet", label.x + 12, label.y);
        {
            atlas::Push p;
            atlas::translate(atlas::mouse());
            atlas::rotateDeg(angle);
            atlas::lineWidth(2);
            atlas::color(255, 200, 60);
            atlas::circle({ 0, 0 }, 6);
            atlas::line(glm::vec2(0, 0), glm::vec2(40, 0));
            atlas::rect({ 40, -5 }, 10, 10);
            atlas::triangle({ -40, -6 }, { -40, 6 }, { -28, 0 });
            atlas::arrow(glm::vec2(0, 0), glm::vec2(0, 40));
        }
        atlas::color(255, 255, 255);
        atlas::hud("planet " + atlas::fmt(planet.position) + "   camera distance " + atlas::fmt(camera.distance(), 0) +
                   (paused ? "   PAUSED" : "") + "\narrows move the planet, space pauses, drag orbits, scroll zooms");
        panel.draw();
    }

    void keyPressed(int key) override {
        if (key == ' ') paused = !paused;
    }
    void mousePressed(glm::vec2 pos, int button) override {
        // Dragging on the panel must not also orbit the camera.
        camera.mouseInput(!(pos.x < 230 && pos.y > 30 && pos.y < 140));
        (void)button;
    }
    void mouseReleased(glm::vec2, int) override { camera.mouseInput(true); }

private:
    atlas::OrbitCamera camera;
    atlas::Panel panel{ "demo", { 12, 60 } };
    atlas::Node planet, moon;
    float speed = 60, angle = 0;
    int moons = 3;
    bool filled = false, paused = false;
};

int main(int argc, char** argv) {
    return atlas::run<Demo>({ 1024, 768, "ATLAS graphics core demo" }, argc, argv);
}
