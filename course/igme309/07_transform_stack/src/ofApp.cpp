// Example 07 -- transform_stack | Days 10-11 | Rotate about any point: push/pop, or one matrix T R T^-1.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("07 transform_stack");
    igme::background(30);
    ofSetRectMode(OF_RECTMODE_CORNER);
}

void ofApp::drawBox(ofColor c, bool outline) {
    igme::fill(!outline);
    igme::color(c);
    igme::rect(300, 300, 200, 120);            // ALWAYS the same rectangle; only the matrix changes
    igme::fill(true);
}

void ofApp::draw() {
    if (spin) angle = fmod(angle + 45 * igme::dt(), 360.f);
    glm::vec2 pivot = igme::mouse();           // the point we want to rotate about

    // A) the stack: move the pivot to the origin, rotate there, move it back.
    //    Read it bottom-up as "what happens to the shape": T(-p), then R, then T(+p).
    {
        igme::Push p;                          // ofPushMatrix(); popped automatically at the closing brace
        igme::translate(pivot);
        igme::rotateDeg(angle);
        igme::translate(-pivot);
        drawBox(ofColor(255, 180, 0), false);
    }

    // B) the same thing as ONE matrix: M = T(p) * R * T(-p). Same order, same result.
    glm::mat4 T  = glm::translate(glm::mat4(1), glm::vec3( pivot, 0));
    glm::mat4 R  = glm::rotate   (glm::mat4(1), glm::radians(angle), glm::vec3(0, 0, 1));
    glm::mat4 Ti = glm::translate(glm::mat4(1), glm::vec3(-pivot, 0));
    glm::mat4 M  = T * R * Ti;
    {
        igme::Push p;
        igme::mult(M);
        drawBox(ofColor(0, 255, 255), true);   // the cyan outline sits exactly on the orange box
    }

    // C) the wrong order: R alone rotates about the ORIGIN (top-left corner of the window).
    {
        igme::Push p;
        igme::rotateDeg(angle);
        drawBox(ofColor(255, 60, 60, 120), false);
    }

    igme::color(255);
    igme::circle(pivot, 5);
    igme::text("pivot", pivot.x + 8, pivot.y - 8);
    igme::hud("orange: push/translate/rotate/translate/pop   cyan: one matrix T*R*T^-1   red: R alone, about the origin"
              "\nmove the mouse to move the pivot   space: pause   angle " + igme::fmt(angle, 0) + " deg"
              "\nM (row by row):\n" + igme::fmt(M));
}

void ofApp::keyPressed(int key) {
    if (key == ' ') spin = !spin;
}
