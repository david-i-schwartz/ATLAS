// Example 00b -- glm_drills | Days 7-9 | Vectors as arrows, dot and cross with the mouse, and a frame before matrices.
#include "ofApp.h"

void ofApp::setup() { ofSetWindowTitle("00b glm_drills"); igme::background(30); chaser = igme::center(); }

void ofApp::update() {
    if (mode != 1) return;
    glm::vec2 toMouse = igme::mouse() - chaser;                                  // a VECTOR: mouse minus position
    if (glm::length(toMouse) > 5)                                                // stop within 5 px: length is Pythagoras
        chaser += glm::normalize(toMouse) * 220.f * igme::dt();                  // direction * speed * dt: the whole lesson
}

void ofApp::draw() {
    glm::vec2 c = igme::center(), m = igme::mouse();
    igme::lineWidth(2);
    if (mode == 1) {
        igme::color(90); igme::arrow(glm::vec2(60, 60), glm::vec2(260, 60)); igme::text("+x", 265, 65);
        igme::arrow(glm::vec2(60, 60), glm::vec2(60, 260)); igme::text("+y is DOWN on screen", 65, 275);
        glm::vec2 v = m - c;
        igme::color(255, 220, 60); igme::arrow(c, m); igme::color(120, 200, 255); igme::circle(chaser, 12);
        igme::hud("1/2/3: mode   mode 1: v = mouse - center = " + igme::fmt(v) + "   |v| = " + igme::fmt(glm::length(v), 0)
                  + "   normalize(v) = " + igme::fmt(glm::normalize(v)) + "\nthe blue dot chases the mouse with pos += normalize(v) * speed * dt");
    } else if (mode == 2) {
        float ang = igme::now() * 0.4f;
        glm::vec2 a = 180.f * glm::vec2(cos(ang), sin(ang)), b = m - c;
        float d = glm::dot(glm::normalize(a), glm::normalize(b));                // cos of the angle between them
        float cr = a.x * b.y - a.y * b.x;                                        // 2D cross: a signed area
        bool inCone = d > cos(glm::radians(30.f));
        igme::color(90); igme::line(c, c + 400.f * glm::normalize(a)); igme::line(c, c - 400.f * glm::normalize(a));   // first, so the arrow is on top
        igme::color(255, 220, 60); igme::arrow(c, c + a); igme::text("a (rotating)", c.x + a.x, c.y + a.y);
        igme::color(inCone ? ofColor(255, 80, 80) : ofColor(120, 200, 255)); igme::arrow(c, m); igme::text("b (mouse)", m.x, m.y);
        igme::hud("mode 2: dot(a^, b^) = " + igme::fmt(d, 3) + " = cos(angle)   angle " + igme::fmt(glm::degrees(acos(ofClamp(d, -1, 1))), 0) + " deg"
                  + "   " + (d > 0 ? "b is in FRONT of a" : "b is BEHIND a") + "\n2D cross = " + igme::fmt(cr, 0) + "   " + (cr > 0 ? "b is to the RIGHT of a (screen y is down)" : "b is to the LEFT of a")
                  + "\nred when b is inside a's 30-degree cone: dot > cos(30)");
    } else {
        float h = glm::radians(headingDeg);
        glm::vec2 f(cos(h), sin(h)), r(-sin(h), cos(h));                         // the turtle's basis: forward and right
        glm::vec2 d = m - c;
        glm::vec2 local(glm::dot(d, f), glm::dot(d, r));                         // the mouse in the TURTLE's coordinates: two dots
        glm::vec2 back = c + local.x * f + local.y * r;                          // and back to the world: a linear combination
        igme::color(90); igme::arrow(c, c + 300.f * glm::vec2(1, 0)); igme::arrow(c, c + 300.f * glm::vec2(0, 1)); igme::text("world axes", c.x + 300, c.y - 10);
        igme::color(255, 220, 60); igme::arrow(c, c + 120.f * f); igme::text("forward", c.x + 125 * f.x, c.y + 125 * f.y);
        igme::color(120, 220, 120); igme::arrow(c, c + 120.f * r); igme::text("right", c.x + 125 * r.x, c.y + 125 * r.y);
        igme::color(255, 80, 80); igme::circle(m, 6); igme::fill(false); igme::circle(back, 10); igme::fill(true);
        igme::hud("mode 3: left/right rotate the turtle (heading " + igme::fmt(headingDeg, 0) + ")\nmouse in world " + igme::fmt(d)
                  + "   in the turtle's frame " + igme::fmt(local) + "   (the inverse transform, done with two dot products)"
                  + "\nrebuilt in world: " + igme::fmt(back - c) + "   next week this becomes a matrix");
    }
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '3') mode = key - '0';
    if (key == OF_KEY_LEFT)  headingDeg -= 5;
    if (key == OF_KEY_RIGHT) headingDeg += 5;
}
