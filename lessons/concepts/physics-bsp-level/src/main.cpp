// BSP level: walk around a level that is drawn from back to front, with no depth test, as the first 3-D shooters did it.
// level.h holds the level, and Bsp in the physics library does the rest. This file only draws and reads the mouse and keys.
#include "atlas/core.h"
#include "level.h"
#include <algorithm>
#include <cmath>
#include <vector>

class LevelApp : public atlas::App {
    const float Eye = 1.5f, Tall = 2.6f;                // meters: the height of the eyes, and of the walls
    Level level;
    atlas::Panel panel{ "level", { 12, 116 } };
    float share = 1;
    bool wrong = false, map = true, still = false, onPanel = false;
    glm::vec2 last{ 0, 0 };

    void setup() override {
        panel.slider("part that is drawn", share, 0.0f, 1.0f);
        panel.toggle("draw front to back", wrong);
        panel.toggle("map", map);
        panel.toggle("guards wait", still);
    }

    void update() override {
        float dt = std::min(atlas::dt(), 1.0f / 30);
        float go = float(atlas::keyDown(atlas::KeyUp) || atlas::keyDown('w')) - float(atlas::keyDown(atlas::KeyDown) || atlas::keyDown('s'));
        float turn = float(atlas::keyDown(atlas::KeyLeft) || atlas::keyDown('a')) - float(atlas::keyDown(atlas::KeyRight) || atlas::keyDown('d'));
        level.heading += 2.2f * turn * dt;
        level.walk(3 * go, dt);
        if (!still) level.moveGuards(dt);
    }

    // ---- the view from the player's eyes ----
    float zoom() const { return atlas::width() * 0.65f; }                       // about 75 degrees from side to side
    glm::vec2 seenFrom(glm::vec2 p) const {                                     // x: how far to the right, y: how far ahead
        glm::vec2 d = p - level.me, a = level.ahead();
        return { d.x * a.y - d.y * a.x, glm::dot(d, a) };
    }
    glm::vec2 toWindow(glm::vec2 seen, float height) const {
        return { atlas::width() / 2 + zoom() * seen.x / seen.y, atlas::height() / 2 - zoom() * (height - Eye) / seen.y };
    }
    void upright(glm::vec2 p, glm::vec2 q, float low, float high) const {       // a flat, upright thing from p to q
        const float close = 0.05f;
        p = seenFrom(p);
        q = seenFrom(q);
        if (p.y < close && q.y < close) return;                                 // behind the player
        if (p.y < close) p = q + (p - q) * ((q.y - close) / (q.y - p.y));
        if (q.y < close) q = p + (q - p) * ((p.y - close) / (p.y - q.y));
        glm::vec2 a = toWindow(p, low), b = toWindow(q, low), c = toWindow(q, high), d = toWindow(p, high);
        atlas::triangle(a, b, c);
        atlas::triangle(a, c, d);
    }

    void draw() override {
        atlas::background(46, 50, 62);
        atlas::color(70, 66, 60);
        atlas::rect({ 0, atlas::height() / 2 }, atlas::width(), atlas::height() / 2);

        std::vector<atlas::physics::Piece<glm::vec2>> order;
        level.bsp.backToFront(level.me, [&](const auto& piece) { order.push_back(piece); });
        if (wrong) std::reverse(order.begin(), order.end());
        std::size_t count = std::size_t(share * float(order.size()) + 0.5f);
        for (std::size_t i = 0; i < count; ++i) drawWall(order[i]);
        if (share == 1 && !wrong) { drawMarks(); drawGuards(); }

        atlas::color(255, 255, 255);
        glm::vec2 c = atlas::center();
        atlas::line(c - glm::vec2(8, 0), c + glm::vec2(8, 0));
        atlas::line(c - glm::vec2(0, 8), c + glm::vec2(0, 8));
        if (map) drawMap(order, count);
        int eyes = 0;
        for (const auto& g : level.guards) eyes += level.seen(g);
        atlas::color(255, 255, 255);
        atlas::hud("walls " + std::to_string(level.walls.size()) + ", in " + std::to_string(level.bsp.size()) + " pieces   guards that see you " + std::to_string(eyes) + "\n"
                   "keys: arrows or w, a, s, d to walk, space shoots\n"
                   "drag to turn");
        panel.draw();
    }
    // There are no lights: a wall's color depends on which way it faces, and it gets darker with the distance.
    void drawWall(const atlas::physics::Piece<glm::vec2>& piece) const {
        glm::vec2 along = glm::normalize(piece.pts[1] - piece.pts[0]), middle = (piece.pts[0] + piece.pts[1]) * 0.5f;
        float light = (0.62f + 0.38f * std::abs(along.x)) / (1 + 0.05f * glm::length(middle - level.me));
        atlas::color(int(190 * light), int(150 * light), int(120 * light));
        upright(piece.pts[0], piece.pts[1], 0, Tall);
    }
    // The walls are drawn by now, so a mark shows only if no wall is in the way.
    void drawMarks() const {
        atlas::color(20, 20, 24);
        for (const auto& m : level.marks) {
            glm::vec2 p = m.hit.p + m.hit.n * 0.02f, side = glm::vec2(-m.hit.n.y, m.hit.n.x) * 0.05f;
            if (level.bsp.sees(level.me, p)) upright(p - side, p + side, Eye - 0.05f, Eye + 0.05f);
        }
    }
    // Each guard is a row of thin strips, so that a corner can hide a part of one.
    void drawGuards() const {
        std::vector<Level::Guard> all = level.guards;
        std::sort(all.begin(), all.end(), [&](const auto& a, const auto& b) { return glm::length(a.x - level.me) > glm::length(b.x - level.me); });
        for (const auto& g : all) {
            glm::vec2 d = g.x - level.me;
            float far = glm::length(d);
            if (far < 0.1f) continue;
            glm::vec2 side = glm::vec2(-d.y, d.x) / far;
            if (level.seen(g)) atlas::color(220, 70, 60); else atlas::color(90, 170, 110);
            const int strips = 24;
            for (int k = 0; k < strips; ++k) {
                float a = -0.25f + 0.5f * float(k) / strips, b = -0.25f + 0.5f * float(k + 1) / strips, m = 0.5f * (a + b);
                if (!level.bsp.sees(level.me, g.x + side * m)) continue;
                upright(g.x + side * a, g.x + side * b, 0, 1.45f);
                float head = 0.0196f - m * m;                                   // a round head with a radius of 0.14 m
                if (head > 0) upright(g.x + side * a, g.x + side * b, 1.6f - std::sqrt(head), 1.6f + std::sqrt(head));
            }
        }
    }

    // ---- the map ----
    float mapZoom() const { return atlas::width() / 3.2f / Level::Wide; }
    glm::vec2 onMap(glm::vec2 p) const { return { atlas::width() - 14 + (p.x - Level::Wide) * mapZoom(), 14 + (Level::Deep - p.y) * mapZoom() }; }
    void drawMap(const std::vector<atlas::physics::Piece<glm::vec2>>& order, std::size_t count) const {
        atlas::color(18, 20, 26, 225);
        atlas::rect(onMap({ 0, Level::Deep }) - glm::vec2(8), Level::Wide * mapZoom() + 16, Level::Deep * mapZoom() + 16);
        atlas::color(255, 240, 170, 60);                                        // what the player sees: 150 rays
        const float half = std::atan(0.5f / 0.65f);
        glm::vec2 before{ 0, 0 };
        for (int k = 0; k <= 150; ++k) {
            float a = level.heading + half * (float(k) / 75 - 1);
            auto found = level.bsp.cast({ level.me, { std::cos(a), std::sin(a) }, 100.0f });
            glm::vec2 now = found ? onMap(found->hit.p) : onMap(level.me);
            if (k > 0) atlas::triangle(onMap(level.me), before, now);
            before = now;
        }
        atlas::lineWidth(2);                                                    // each piece: blue is drawn first, and red last
        for (std::size_t i = 0; i < count; ++i) {
            atlas::color(atlas::hsb(170 * (1 - float(i) / float(order.size())), 190, 240));
            atlas::line(onMap(order[i].pts[0]), onMap(order[i].pts[1]));
        }
        atlas::lineWidth(1);
        for (const auto& g : level.guards) {
            if (level.seen(g)) atlas::color(220, 70, 60); else atlas::color(90, 170, 110);
            atlas::circle(onMap(g.x), 0.25f * mapZoom());
        }
        atlas::color(255, 255, 255);
        atlas::circle(onMap(level.me), Level::Radius * mapZoom());
        atlas::line(onMap(level.me), onMap(level.me + level.ahead()));
    }

    void keyPressed(int key) override { if (key == ' ') level.shoot(); }
    void mousePressed(glm::vec2 pos, int) override { last = pos; onPanel = pos.x < 230 && pos.y > 110 && pos.y < 225; }
    void mouseDragged(glm::vec2 pos, int) override { if (!onPanel) level.heading += (pos.x - last.x) * 0.004f; last = pos; }
};

int main(int argc, char** argv) { return atlas::run<LevelApp>({ 1100, 760, "BSP level" }, argc, argv); }
