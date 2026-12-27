// Example 28 -- mult_vs_add | Days 10-11 | The same transform as vector arithmetic and as a matrix, composed, and decomposed back again.
#include "ofApp.h"

void ofApp::setup() { ofSetWindowTitle("28 mult_vs_add"); igme::background(30); }

void ofApp::drawShape(const std::vector<glm::vec2>& pts, ofColor c, bool outline) {
    igme::color(c); igme::fill(!outline); igme::lineWidth(2);
    for (size_t i = 0; i < pts.size(); i++) igme::line(pts[i], pts[(i + 1) % pts.size()]);
    if (!outline) for (size_t i = 1; i + 1 < pts.size(); i++) igme::triangle(pts[0], pts[i], pts[i + 1]);
    igme::fill(true);
}
void ofApp::drawMat3(const glm::mat3& m, const std::string& title, float x, float y) {
    igme::color(255, 220, 60); igme::text(title, x, y);
    igme::color(230);
    for (int r = 0; r < 3; r++) { std::string row; for (int c = 0; c < 3; c++) row += ofToString(m[c][r], 3, 9, ' '); ofDrawBitmapString(row, x, y + 16 + r * 14); }
}

void ofApp::draw() {
    glm::vec2 origin = igme::center() + glm::vec2(-400, -170);      // y grows downward, so leave the room below
    // VECTOR FORM: multiply by s, rotate with sin/cos, ADD t. Applied `times` times.
    std::vector<glm::vec2> byVectors = shape;
    for (int k = 0; k < times; k++) for (auto& q : byVectors) q = swapOrder ? igme::rotate2(q * s + t, deg) : igme::trsVector(q, t, deg, s);
    // MATRIX FORM: one 3x3, M = T*R*S, applied `times` times = M^times. Order swapped: R*T*S.
    glm::mat3 M = swapOrder ? igme::R2(deg) * igme::T2(t) * igme::S2(s) : igme::trsMatrix(t, deg, s);
    glm::mat3 Mn(1); for (int k = 0; k < times; k++) Mn = Mn * M;
    std::vector<glm::vec2> byMatrix = shape;
    for (auto& q : byMatrix) q = igme::applyPoint(Mn, q);
    // BACK AGAIN: read the three numbers out of the composed matrix
    igme::TRS d = igme::decompose(Mn);
    glm::mat3 rebuilt = igme::trsMatrix(d.t, d.deg, d.s);
    bool same = true; for (size_t i = 0; i < shape.size(); i++) if (glm::distance(byVectors[i], byMatrix[i]) > 0.01f) same = false;

    // pictures: everything drawn relative to `origin`
    { igme::Push push; igme::translate(origin);
      igme::color(70); igme::line(glm::vec2(-80, 0), glm::vec2(500, 0)); igme::line(glm::vec2(0, -100), glm::vec2(0, 500));
      drawShape(shape, ofColor(90), false);
      drawShape(byVectors, ofColor(255, 200, 0), false);        // vector form, filled
      drawShape(byMatrix, ofColor(0, 255, 255), true);          // matrix form, outline: sits exactly on top
      igme::color(255, 80, 80); igme::circle(d.t, 5); igme::text("where (0,0) landed = last column of M^n", d.t.x + 8, d.t.y - 8);
      igme::color(255); igme::arrow(glm::vec2(0), t, 8); igme::text("t", t.x / 2 + 6, t.y / 2); }

    drawMat3(M, swapOrder ? "M = R * T * S" : "M = T * R * S", 640, 110);
    drawMat3(Mn, "M^" + ofToString(times) + "  (multiply " + ofToString(times) + " times)", 640, 200);
    drawMat3(rebuilt, "rebuilt from decompose(M^n)", 640, 290);
    glm::mat3 wrong = igme::T2(t) + igme::T2(t);                  // the pitfall: ADDING matrices
    drawMat3(wrong, "T + T   (NOT composing: see the diagonal)", 640, 380);

    igme::hud(std::string("yellow: vector form   cyan: matrix form   ") + (same ? "they match" : "THEY DIFFER") + "   o: order " + (swapOrder ? "R*T*S" : "T*R*S") + "   n/N: times " + ofToString(times)
              + "\narrows: t " + igme::fmt(t) + "   q/a: angle " + igme::fmt(deg, 0) + "   w/s: scale " + igme::fmt(s)
              + "\ncompose by MULTIPLYING matrices:  angles ADD (" + igme::fmt(deg, 0) + " x " + ofToString(times) + " = " + igme::fmt(d.deg, 1) + " deg)   scales MULTIPLY (sx^" + ofToString(times) + " = " + igme::fmt(d.s.x) + ")"
              + "\ntranslations add ONLY when nothing rotates or scales them: t x " + ofToString(times) + " would be " + igme::fmt(t * (float)times) + ", decompose says " + igme::fmt(d.t));
}

void ofApp::keyPressed(int key) {
    if (key == OF_KEY_LEFT)  t.x -= 10;  if (key == OF_KEY_RIGHT) t.x += 10;
    if (key == OF_KEY_UP)    t.y -= 10;  if (key == OF_KEY_DOWN)  t.y += 10;
    if (key == 'q') deg += 5;            if (key == 'a') deg -= 5;
    if (key == 'w') s *= 1.1f;           if (key == 's') s /= 1.1f;
    if (key == 'n') times = std::min(times + 1, 4);  if (key == 'N') times = std::max(times - 1, 1);
    if (key == 'o') swapOrder = !swapOrder;
    if (key == 'r') { t = { 180, 80 }; deg = 30; s = { 1.5f, 1.0f }; times = 1; swapOrder = false; }
}
