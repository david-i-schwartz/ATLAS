// Example 22 -- aabb_sat | Days 34-36 | Circle, AABB, clamp, segments, SAT (all in igme/sat.h).
#include "ofApp.h"

void ofApp::setup() { ofSetWindowTitle("22 aabb_sat"); igme::background(30); ofSetCircleResolution(64); }
void ofApp::drawPoly(const igme::Poly& P) { for (size_t i = 0; i < P.pts.size(); i++) igme::line(P.pts[i], P.pts[(i + 1) % P.pts.size()]); }

void ofApp::draw() {
    glm::vec2 m = igme::mouse(), c = igme::center();
    bool hit = false; std::string info;
    igme::lineWidth(2); igme::fill(false);
    auto paint = [&](bool h) { igme::color(h ? ofColor(255, 80, 80) : ofColor(120, 200, 255)); };
    if (mode == 1) {
        float ra = 50, rb = 80; hit = igme::circleCircle(m, ra, c, rb);
        paint(hit); igme::circle(m, ra); igme::circle(c, rb);
        info = "circle-circle: dist " + igme::fmt(glm::distance(m, c), 0) + " < ra + rb " + igme::fmt(ra + rb, 0);
    } else if (mode == 2) {
        glm::vec2 ha(70, 40), hb(90, 60); hit = igme::aabbAabb(m, ha, c, hb);
        paint(hit); igme::rect(m - ha, 2 * ha.x, 2 * ha.y); igme::rect(c - hb, 2 * hb.x, 2 * hb.y);
        info = "AABB: overlap on x AND on y (two 1D tests)";
    } else if (mode == 3) {
        glm::vec2 hb(110, 70), closest; float r = 40; hit = igme::circleAabb(m, r, c, hb, &closest);
        paint(hit); igme::circle(m, r); igme::rect(c - hb, 2 * hb.x, 2 * hb.y);
        igme::color(255, 220, 60); igme::line(m, closest); igme::fill(true); igme::circle(closest, 4); igme::fill(false);
        info = "circle-AABB: clamp the center into the box, then a point-circle test";
    } else if (mode == 4) {
        glm::vec2 a1(c.x - 200, c.y + 60), a2(c.x + 200, c.y - 60), b1 = m, b2 = m + 160.f * glm::vec2(cos(glm::radians(angle)), sin(glm::radians(angle)));
        hit = igme::segmentsCross(a1, a2, b1, b2);
        paint(hit); igme::line(a1, a2); igme::line(b1, b2);
        info = std::string("segments cross iff each one's endpoints are on opposite SIDES of the other (sign of the 2D cross)\nmouse is ")
             + (igme::side(a1, a2, m) < 0 ? "left" : "right") + " of the fixed line";
    } else {
        igme::Poly A = igme::makeBox(m, { 80, 40 }, angle), B = igme::makeBox(c, { 110, 60 }, 20);
        glm::vec2 mtv; hit = igme::satOverlap(A, B, mtv);
        paint(hit); drawPoly(A); drawPoly(B);
        if (hit) { igme::color(255, 220, 60); igme::arrow(m, m - mtv, 10); igme::color(255, 220, 60, 120); drawPoly(igme::makeBox(m - mtv, { 80, 40 }, angle)); }
        info = "SAT: project both boxes on each edge normal; any gap = separated.\nYellow: the minimum translation vector, and A pushed out by it";
    }
    igme::fill(true);
    igme::hud("1: circles   2: AABB   3: circle-AABB   4: segments   5: SAT   r/R: rotate " + igme::fmt(angle, 0) + "\n" + info
              + (hit ? "\nHIT" : "\nno hit") + "\nmove the mouse. In mode 2, rotating does nothing: an AABB cannot rotate, which is what SAT fixes");
}

void ofApp::keyPressed(int key) {
    if (key >= '1' && key <= '5') mode = key - '0';
    if (key == 'r') angle += 10;
    if (key == 'R') angle -= 10;
}
