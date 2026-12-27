// Example 17 -- quat_slerp | Days 18 and 22 | Quaternions: axis-angle in disguise; slerp; gimbal lock, live.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("17 quat_slerp");
    igme::background(30);
    cam.setDistance(700);
    cam.orbitDeg(0, -15, 700);          // start 15 degrees above the ground, so the grid is not seen edge-on
    qA = glm::angleAxis(glm::radians( 20.f), glm::normalize(glm::vec3(1, 0, 0)));   // axis must be a UNIT vector
    qB = glm::angleAxis(glm::radians(200.f), glm::normalize(glm::vec3(0, 1, 1)));
    if (glm::dot(qA, qB) < 0) qB = -qB;    // q and -q are the same rotation; pick the shorter arc
}

void ofApp::drawOriented(glm::vec3 at, glm::quat q, ofColor c) {
    ofNode n;
    n.setPosition(at);
    n.setOrientation(q);                   // an ofNode stores its orientation as a quaternion
    n.transformGL();
    igme::color(c); igme::fill(false); igme::box(glm::vec3(0), 90); igme::fill(true);
    igme::axes(90);
    n.restoreTransformGL();
}
void ofApp::drawLabel(glm::vec3 at, const std::string& label) {      // after cam.end(): text is drawn in pixels
    glm::vec3 s = cam.worldToScreen(at + glm::vec3(0, -90, 0));
    igme::text(label, s.x - 60, s.y + 20);
}

void ofApp::draw() {
    float t = 0.5f + 0.5f * sin(igme::now() * 0.8f);                 // ping-pong 0..1
    glm::quat lerped = glm::normalize(qA * (1 - t) + qB * t);         // straight line between the two, then renormalized
    glm::quat slerped = glm::slerp(qA, qB, t);                        // constant angular speed along the arc
    glm::quat euler = glm::angleAxis(glm::radians(yawDeg),   glm::vec3(0, 1, 0))
                    * glm::angleAxis(glm::radians(gimbal ? 90.f : pitchDeg), glm::vec3(1, 0, 0))
                    * glm::angleAxis(glm::radians(rollDeg),  glm::vec3(0, 0, 1));    // Y, then X, then Z

    ofEnableDepthTest();
    cam.begin();
    { igme::Push p; igme::translate(glm::vec3(0, -160, 0)); igme::grid(50, 8); }      // the ground, below the boxes
    igme::lineWidth(2);
    glm::vec3 left(-260, 0, 0), middle(0, 0, 0), right(260, 0, 0);
    drawOriented(left,   lerped,  ofColor(255, 120, 80));
    drawOriented(middle, slerped, ofColor(120, 220, 120));
    drawOriented(right,  euler,   ofColor(120, 180, 255));
    cam.end();
    ofDisableDepthTest();
    drawLabel(left,   "lerp + normalize, t=" + igme::fmt(t));
    drawLabel(middle, "slerp, t=" + igme::fmt(t));
    drawLabel(right,  gimbal ? "EULER, pitch pinned at 90" : "Euler Y*X*Z");
    igme::hud("y/Y: yaw " + igme::fmt(yawDeg, 0) + "   p/P: pitch " + igme::fmt(gimbal ? 90.f : pitchDeg, 0) + "   r/R: roll " + igme::fmt(rollDeg, 0)
              + "   g: gimbal lock " + std::string(gimbal ? "ON" : "off")
              + "\nwith pitch at 90, yaw and roll turn the box about the SAME axis: one degree of freedom is gone");
}

void ofApp::keyPressed(int key) {
    if (key == 'y') yawDeg   += 10;  if (key == 'Y') yawDeg   -= 10;
    if (key == 'p') pitchDeg += 10;  if (key == 'P') pitchDeg -= 10;
    if (key == 'r') rollDeg  += 10;  if (key == 'R') rollDeg  -= 10;
    if (key == 'g') gimbal = !gimbal;
}
