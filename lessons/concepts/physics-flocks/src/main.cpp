// Flocks: characters that decide for themselves where to go.
// crowd.h holds the scenes, and the physics library's steering does the rest. This file only draws and reads the mouse and keys.
#include "atlas/core.h"
#include "crowd.h"
#include <algorithm>

class Flocks : public atlas::App {
    const float STEP = 1.0f / 60;
    Crowd crowd;
    atlas::Panel panel{ "flock", { 12, 104 } };
    float left = 0;
    bool paused = false, sight = false;

    void setup() override {
        panel.slider("apart", crowd.rules.apart, 0.0f, 3.0f);
        panel.slider("align", crowd.rules.align, 0.0f, 3.0f);
        panel.slider("gather", crowd.rules.gather, 0.0f, 3.0f);
        panel.slider("reach (m)", crowd.rules.reach, 0.5f, 8.0f);
        panel.slider("scare (m)", crowd.scare, 1.0f, 10.0f);
        panel.toggle("what one sees", sight);
        crowd.flock();
    }

    // ---- between field meters and window pixels. In the field, y points up ----
    float zoom() const { return std::min(atlas::width() / (2 * crowd.half.x + 1), (atlas::height() - 90) / (2 * crowd.half.y)); }
    glm::vec2 middle() const { return atlas::center() + glm::vec2(0, 40); }
    glm::vec2 toWindow(glm::vec2 p) const { return middle() + glm::vec2(p.x, -p.y) * zoom(); }
    glm::vec2 toField(glm::vec2 p) const { glm::vec2 d = (p - middle()) / zoom(); return { d.x, -d.y }; }

    void update() override {
        crowd.mouse = toField(atlas::mouse());
        crowd.hawk = atlas::mouseDown() && !onPanel(atlas::mouse());
        if (paused) return;
        for (left += std::min(atlas::dt(), 2 * STEP); left >= STEP; left -= STEP) crowd.step(STEP);
    }
    static bool onPanel(glm::vec2 p) { return p.x < 230 && p.y > 98 && p.y < 235; }

    void draw() override {
        atlas::background(18, 20, 26);
        glm::vec2 corner = toWindow({ -crowd.half.x, crowd.half.y }), size = crowd.half * (2 * zoom());
        atlas::color(32, 38, 48);
        atlas::rect(corner, size.x, size.y);
        atlas::color(82, 87, 98);
        for (const auto& o : crowd.posts) atlas::circle(toWindow(o.x), o.radius * zoom());
        if (crowd.scene == Crowd::Flock) drawFlock();
        if (crowd.scene == Crowd::Chase) drawChase();
        if (crowd.scene == Crowd::Gather) {
            atlas::color(255, 210, 90);
            atlas::circle(toWindow(crowd.mouse), 5);
            for (const auto& b : crowd.birds) drawBird(b, { 130, 200, 255 });
        }

        std::string says = "birds " + std::to_string(crowd.birds.size()) + "   going the same way " + atlas::fmt(100 * crowd.together(), 0) + "%";
        if (crowd.scene == Crowd::Chase) says = "caught: red " + std::to_string(crowd.caught[1]) + ", yellow " + std::to_string(crowd.caught[2]);
        const char* hint[] = { "hold the mouse button to be a hawk", "red goes to where blue is, and yellow goes to where blue will be", "they all go to the mouse" };
        atlas::color(255, 255, 255);
        atlas::hud(says + (paused ? "   PAUSED" : "") + "\nkeys: 1 flock, 2 chase, 3 crowd, p pauses\n" + hint[crowd.scene]);
        panel.draw();
    }
    void drawBird(const Crowd::Bird& b, atlas::Color c) {
        float speed = glm::length(b.v);
        glm::vec2 way = speed > 0.01f ? b.v / speed : glm::vec2(1, 0), side(-way.y, way.x);
        atlas::color(c);
        atlas::triangle(toWindow(b.x + way * (1.6f * b.radius)), toWindow(b.x - way * b.radius + side * b.radius), toWindow(b.x - way * b.radius - side * b.radius));
    }
    void drawFlock() {
        for (const auto& b : crowd.birds) drawBird(b, atlas::hsb((std::atan2(b.v.y, b.v.x) + 3.1416f) * 40.5f, 130, 240));     // the color is which way it goes
        if (crowd.hawk) {
            atlas::color(240, 80, 70);
            atlas::circle(toWindow(crowd.mouse), 6);
            ring(crowd.mouse, crowd.scare);
        }
        if (!sight) return;
        const auto& me = crowd.birds[0];
        atlas::color(255, 255, 255);
        ring(me.x, crowd.rules.reach);
        ring(me.x, crowd.rules.room);
        for (const auto& b : crowd.birds)
            if (&b != &me && glm::length(b.x - me.x) < crowd.rules.reach) atlas::line(toWindow(me.x), toWindow(b.x));
    }
    void drawChase() {
        atlas::color(70, 80, 98);
        for (std::size_t i = 0; i < crowd.path.size(); ++i) atlas::line(toWindow(crowd.path[i]), toWindow(crowd.path[(i + 1) % crowd.path.size()]));
        const auto &blue = crowd.birds[0], &yellow = crowd.birds[2];
        glm::vec2 meet = blue.x + blue.v * atlas::physics::meetingTime(yellow.x, yellow.topSpeed, blue.x, blue.v).value_or(0.0f);
        atlas::color(240, 90, 80);
        atlas::line(toWindow(crowd.birds[1].x), toWindow(blue.x));
        atlas::color(250, 210, 90);
        atlas::line(toWindow(yellow.x), toWindow(meet));
        ring(meet, 0.4f);
        drawBird(blue, { 120, 190, 255 });
        drawBird(crowd.birds[1], { 240, 90, 80 });
        drawBird(yellow, { 250, 210, 90 });
    }
    void ring(glm::vec2 at, float radius) {
        atlas::fill(false);
        atlas::circle(toWindow(at), radius * zoom());
        atlas::fill(true);
    }

    void keyPressed(int key) override {
        if (key == '1') crowd.flock();
        if (key == '2') crowd.chase();
        if (key == '3') crowd.gather();
        if (key == 'p') paused = !paused;
    }
};

int main(int argc, char** argv) { return atlas::run<Flocks>({ 1100, 760, "Flocks" }, argc, argv); }
