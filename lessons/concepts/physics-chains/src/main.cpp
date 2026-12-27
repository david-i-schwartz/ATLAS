// Chains: solids held together by hinges and cords.
// chains.h holds the scenes, and World in the physics library does the rest. This file only draws and reads the mouse and keys.
#include "atlas/core.h"
#include "chains.h"

class ChainsApp : public atlas::App {
    Chains chains;
    atlas::Panel panel{ "chains", { 12, 116 } };
    int perFrame = 4;                                   // steps in 1/60 of a second
    float left = 0;
    bool paused = false, pulls = false;
    int grabbed = -1;
    glm::vec2 grabAt{ 0, 0 };                           // the place on the solid that was grabbed, in its own axes

    void setup() override {
        panel.slider("ball (kg)", chains.ballMass, 1.0f, 1000.0f);
        panel.slider("steps in a frame", perFrame, 1, 16);
        panel.slider("passes", chains.world.passes, 1, 60);
        panel.slider("slowing (1/s)", chains.slowing, 0.0f, 3.0f);
        panel.slider("motor (N m)", chains.motor, 0.0f, 1500.0f);
        panel.toggle("show pulls", pulls);
        chains.wrecker();
    }

    // ---- between world meters and window pixels. In the world, y points up ----
    float zoom() const { return std::min(atlas::width() / 13.0f, (atlas::height() - 60) / 8.0f); }
    glm::vec2 toWindow(glm::vec2 p) const { return { atlas::width() / 2 + p.x * zoom(), atlas::height() - 40 - p.y * zoom() }; }
    glm::vec2 toWorld(glm::vec2 p) const { return { (p.x - atlas::width() / 2) / zoom(), (atlas::height() - 40 - p.y) / zoom() }; }

    void update() override {
        if (paused) return;
        const float step = 1.0f / (60.0f * float(perFrame));
        left += std::min(atlas::dt(), 2.0f / 60);
        for (; left >= step; left -= step) {
            if (grabbed >= 0) drag(step);
            chains.step(step);
        }
    }
    // The mouse pulls like a spring with damping. The mass is in both, so that light and heavy things follow it alike.
    void drag(float dt) {
        auto& s = chains.world.solids[std::size_t(grabbed)];
        glm::vec2 p = chains.place(grabbed, grabAt), v = velocityAt(s, p);
        pushAt(s, ((toWorld(atlas::mouse()) - p) * 120.0f - v * 12.0f) * (dt / s.invMass * 0.5f), p);
    }

    void draw() override {
        atlas::background(28, 30, 36);
        const auto& solids = chains.world.solids;
        for (std::size_t i = 0; i < solids.size(); ++i) {
            const auto& s = solids[i];
            if (isPin(s)) continue;
            if (s.invMass == 0.0f) atlas::color(82, 87, 98);
            else if (int(i) == chains.ball) atlas::color(200, 80, 70);
            else if (int(i) >= chains.firstCrate) atlas::color(atlas::hsb(float(24 + i * 5 % 20), 150, float(170 + i * 37 % 70)));
            else atlas::color(130, 160, 200);
            drawSolid(s);
        }
        atlas::color(255, 210, 90);
        for (const auto& j : chains.world.joints) {
            glm::vec2 p = toWindow(chains.place(j.a, j.atA)), q = toWindow(chains.place(j.b, j.atB));
            atlas::circle(p, 3);
            if (j.kind == atlas::physics::Joint::Length) atlas::line(p, q);
        }
        if (pulls) drawPulls();
        if (grabbed >= 0) atlas::line(toWindow(chains.place(grabbed, grabAt)), atlas::mouse());

        atlas::color(255, 255, 255);
        atlas::hud("solids " + std::to_string(solids.size()) + "   joints " + std::to_string(chains.world.joints.size()) +
                   "   worst gap in a joint " + atlas::fmt(1000 * chains.gap(), 1) + " mm" + (paused ? "   PAUSED" : "") + "\n"
                   "keys: 1 heavy ball, 2 bridge, 3 windmill\n"
                   "      space drops a crate at the mouse, p pauses\n"
                   "drag anything that moves");
        panel.draw();
    }
    void drawSolid(const atlas::physics::Solid& s) {
        atlas::Push keep;
        atlas::translate(toWindow(s.x));
        atlas::rotateDeg(glm::degrees(-s.angle));       // window y points down, so a turn goes the other way
        if (s.radius > 0.0f) {
            atlas::circle({ 0, 0 }, s.radius * zoom());
            atlas::color(28, 30, 36);
            atlas::line(glm::vec2(0, 0), glm::vec2(s.radius * zoom(), 0));      // so that you can see it turn
            return;
        }
        glm::vec2 half = s.half * zoom();
        atlas::rect(-half, 2 * half.x, 2 * half.y);
    }
    // How hard each joint pulls, as a circle. 1,000 N has a radius of 10 pixels, and 4 times the pull is twice as wide.
    void drawPulls() {
        atlas::fill(false);
        atlas::color(120, 220, 255);
        for (const auto& j : chains.world.joints)
            atlas::circle(toWindow(chains.place(j.a, j.atA)), 10 * std::sqrt(chains.pull(j, 1.0f / (60.0f * float(perFrame))) / 1000));
        atlas::fill(true);
    }

    void keyPressed(int key) override {
        if (key >= '1' && key <= '3') grabbed = -1;
        if (key == '1') chains.wrecker();
        if (key == '2') chains.bridge();
        if (key == '3') chains.windmill();
        if (key == ' ') chains.crate(toWorld(atlas::mouse()));
        if (key == 'p') paused = !paused;
    }
    void mousePressed(glm::vec2 pos, int) override {
        if (pos.x < 230 && pos.y > 110 && pos.y < 262) return;          // the panel
        glm::vec2 at = toWorld(pos);
        const auto& solids = chains.world.solids;
        for (std::size_t i = 0; i < solids.size(); ++i) {
            const auto& s = solids[i];
            glm::vec2 own = ownPoint(s, at);
            bool in = s.radius > 0.0f ? glm::length(own) < s.radius : std::abs(own.x) < s.half.x + 0.05f && std::abs(own.y) < s.half.y + 0.05f;
            if (in && s.invMass > 0.0f) { grabbed = int(i); grabAt = own; }
        }
    }
    void mouseReleased(glm::vec2, int) override { grabbed = -1; }
};

int main(int argc, char** argv) { return atlas::run<ChainsApp>({ 1100, 760, "Chains" }, argc, argv); }
