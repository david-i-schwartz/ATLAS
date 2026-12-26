// Billiards: from one ball, to two, to a rack, to 300.
// table.h holds the physics. This file only draws it and reads the mouse and keys.
#include "atlas/core.h"
#include "table.h"

class Billiards : public atlas::App {
    const float STEP = 1.0f / 1000;                 // a hard shot moves 8 mm in one step, about a quarter of a radius
    Table table;
    atlas::Panel panel{ "table", { 12, 100 } };
    float left = 0;                                 // time that has passed but is not simulated yet
    bool aiming = false;

    void setup() override {
        panel.slider("bounce, ball", table.restitution, 0.0f, 1.0f);
        panel.slider("bounce, cushion", table.cushion, 0.0f, 1.0f);
        panel.slider("slowing", table.slowing, 0.0f, 1.0f);
        panel.toggle("use a grid", table.grid);
        table.rack();
    }

    // ---- between table meters and window pixels. On the table, y points up ----
    float zoom() const { return 0.9f * std::min(atlas::width() / (2 * table.half.x), (atlas::height() - 180) / (2 * table.half.y)); }
    glm::vec2 middle() const { return atlas::center() + glm::vec2(0, 90); }
    glm::vec2 toWindow(glm::vec2 p) const { return middle() + glm::vec2(p.x, -p.y) * zoom(); }
    glm::vec2 toTable(glm::vec2 p) const { glm::vec2 d = (p - middle()) / zoom(); return { d.x, -d.y }; }

    glm::vec2 shot() const { return (table.balls[0].x - toTable(atlas::mouse())) * 8.0f; }     // pull back, like a slingshot

    void update() override {
        for (left += std::min(atlas::dt(), 0.03f); left >= STEP; left -= STEP) table.step(STEP);
    }

    void draw() override {
        atlas::background(24);
        atlas::fill(true);
        glm::vec2 corner = toWindow({ -table.half.x, table.half.y }), size = table.half * (2 * zoom());
        atlas::color(96, 60, 32);
        atlas::rect(corner - glm::vec2(16, 16), size.x + 32, size.y + 32);
        atlas::color(20, 96, 64);
        atlas::rect(corner, size.x, size.y);

        for (std::size_t i = 0; i < table.balls.size(); ++i) {
            if (i == 0) atlas::color(255, 255, 255);
            else atlas::color(atlas::hsb(float(i * 47 % 256), 200, 240));
            atlas::circle(toWindow(table.balls[i].x), BALL * zoom());
        }
        if (aiming && glm::length(shot()) > 0.05f) drawAim();

        int n = int(table.balls.size());
        atlas::color(255, 255, 255);
        atlas::hud("balls " + std::to_string(n) + "   pairs tested in a step " + std::to_string(table.looked) + " of " + std::to_string(n * (n - 1) / 2) +
                   "   hits " + std::to_string(table.hits) + "   energy " + atlas::fmt(table.energy(), 3) + " J\n"
                   "keys: 1 one ball, 2 two balls, 3 rack, 4 many, g grid\n"
                   "pull back from the white ball with the mouse, and let go to shoot");
        panel.draw();
    }
    void drawAim() {
        glm::vec2 cue = toWindow(table.balls[0].x);
        Aim aim = table.aim(shot());
        atlas::lineWidth(2);
        atlas::color(255, 220, 120);
        atlas::line(cue, atlas::mouse());
        atlas::color(255, 255, 255);
        atlas::line(cue, toWindow(aim.ghost));
        atlas::fill(false);
        atlas::circle(toWindow(aim.ghost), BALL * zoom());
        atlas::fill(true);
        if (aim.ball >= 0) atlas::arrow(toWindow(table.balls[aim.ball].x), toWindow(table.balls[aim.ball].x + aim.push * 0.2f), 8);
        atlas::text(atlas::fmt(glm::length(shot()), 1) + " m/s", cue.x + 12, cue.y - 18);
    }

    void keyPressed(int key) override {
        if (key == '1') table.one();
        if (key == '2') table.two();
        if (key == '3') table.rack();
        if (key == '4') table.many(25, 12);
        if (key == 'g') table.grid = !table.grid;
    }
    void mousePressed(glm::vec2 pos, int) override { aiming = glm::length(toTable(pos) - table.balls[0].x) < 3 * BALL; }
    void mouseReleased(glm::vec2, int) override {
        if (aiming) table.balls[0].v = shot();
        aiming = false;
    }
};

int main(int argc, char** argv) { return atlas::run<Billiards>({ 1100, 760, "Billiards" }, argc, argv); }
