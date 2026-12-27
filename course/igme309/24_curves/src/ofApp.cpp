// Example 24 -- curves | Days 40-41 | de Casteljau is repeated lerp; Catmull-Rom; B-spline; a Bezier patch (igme/curves.h).
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("24 curves");
    igme::background(30);
    ctrl = { {150, 600}, {300, 150}, {650, 150}, {880, 600}, {700, 700}, {400, 700} };
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
        patch[i][j] = { (i - 1.5f) * 100, 60 * sin(i * 1.3f) * cos(j * 1.1f), (j - 1.5f) * 100 };
    gui.setup("curves");
    gui.setPosition(800, 20);              // away from the text in the top-left corner
    gui.add(t.set("t", 0.3f, 0, 1));
    gui.add(scaffold.set("de Casteljau scaffold", true));
    cam.setDistance(600);
    cam.orbitDeg(0, -25, 600);          // start 25 degrees above the ground, so the grid is not seen edge-on
}

// The curve math lives in igme/curves.h (so the unit tests can check it); this only draws the scaffold.
glm::vec2 ofApp::bezierAt(float t, bool drawScaffold) {
    std::vector<glm::vec2> b(ctrl.begin(), ctrl.begin() + 4);
    if (!drawScaffold) return igme::deCasteljau(b, t);
    return igme::deCasteljau(b, t, [&](const std::vector<glm::vec2>& level) {
        igme::color(90); for (size_t i = 1; i < level.size(); i++) igme::line(level[i - 1], level[i]);
        igme::color(255, 220, 60); for (auto& p : level) igme::circle(p, 3);
    });
}

void ofApp::draw() {
    igme::lineWidth(2);
    if (mode == 4) {
        ofEnableDepthTest(); cam.begin(); igme::grid(50, 6);
        igme::color(120, 200, 255);
        const int N = 20;
        for (int i = 0; i <= N; i++) for (int j = 0; j < N; j++) {
            igme::line(igme::bezierPatch(patch, i / (float)N, j / (float)N), igme::bezierPatch(patch, i / (float)N, (j + 1) / (float)N));
            igme::line(igme::bezierPatch(patch, j / (float)N, i / (float)N), igme::bezierPatch(patch, (j + 1) / (float)N, i / (float)N));
        }
        igme::color(255, 220, 60);
        for (auto& row : patch) for (auto& p : row) igme::sphere(p, 4);
        cam.end(); ofDisableDepthTest();
    } else {
        igme::color(70);
        for (size_t i = 1; i < ctrl.size(); i++) igme::line(ctrl[i - 1], ctrl[i]);   // the control polygon
        if (mode == 1) {
            igme::color(120, 200, 255);
            glm::vec2 prev = ctrl[0];
            for (int i = 1; i <= 60; i++) { glm::vec2 p = bezierAt(i / 60.f, false); igme::line(prev, p); prev = p; }
            glm::vec2 at = bezierAt(t, scaffold);
            igme::color(255, 80, 80); igme::circle(at, 7);
        } else {
            igme::color(mode == 2 ? ofColor(120, 220, 120) : ofColor(220, 120, 255));
            for (size_t s = 0; s + 3 < ctrl.size(); s++) {                            // one segment per 4 consecutive points
                glm::vec2 prev = mode == 2 ? igme::catmullRom(ctrl[s], ctrl[s + 1], ctrl[s + 2], ctrl[s + 3], 0) : igme::bspline(ctrl[s], ctrl[s + 1], ctrl[s + 2], ctrl[s + 3], 0);
                for (int i = 1; i <= 30; i++) {
                    float u = i / 30.f;
                    glm::vec2 p = mode == 2 ? igme::catmullRom(ctrl[s], ctrl[s + 1], ctrl[s + 2], ctrl[s + 3], u) : igme::bspline(ctrl[s], ctrl[s + 1], ctrl[s + 2], ctrl[s + 3], u);
                    igme::line(prev, p); prev = p;
                }
            }
        }
        for (size_t i = 0; i < ctrl.size(); i++) { igme::color((int)i == dragged ? ofColor(255, 80, 80) : ofColor(255, 220, 60)); igme::circle(ctrl[i], 6); igme::text("P" + ofToString(i), ctrl[i].x + 10, ctrl[i].y); }
        gui.draw();
    }
    const char* names[4] = { "Bezier (4 points, de Casteljau)", "Catmull-Rom (through the points)", "uniform B-spline (near the points, C2)", "Bezier patch (4x4, orbit with the mouse)" };
    igme::hud(std::string("1-4: ") + names[mode - 1] + (mode < 4 ? "   drag control points" : ""));
}

void ofApp::keyPressed(int key) { if (key >= '1' && key <= '4') mode = key - '0'; }
void ofApp::mousePressed(int x, int y, int button) {
    dragged = -1; if (mode == 4) return;
    for (size_t i = 0; i < ctrl.size(); i++) if (glm::distance(ctrl[i], glm::vec2(x, y)) < 12) dragged = (int)i;
}
void ofApp::mouseDragged(int x, int y, int button) { if (dragged >= 0) ctrl[dragged] = { (float)x, (float)y }; }
void ofApp::mouseReleased(int x, int y, int button) { dragged = -1; }
