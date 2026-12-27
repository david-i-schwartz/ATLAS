#pragma once
// igme/draw.h -- the one header every IGME 309 example draws through.
// Examples call igme::... for drawing, time and text. If the course ever moves
// to another backend, this file changes and the examples do not.
#include "ofMain.h"
#include <algorithm>
#include <string>

namespace igme {

// ---- time -----------------------------------------------------------------
// Seconds since the last frame, clamped: if the window was dragged or paused for
// a second, objects must not teleport and physics must not explode.
inline float dt()  { return (float)std::min(ofGetLastFrameTime(), 0.1); }
inline float now() { return ofGetElapsedTimef(); }     // seconds since the app started

// ---- window ---------------------------------------------------------------
inline float width()      { return (float)ofGetWidth(); }
inline float height()     { return (float)ofGetHeight(); }
inline glm::vec2 center() { return { width() * 0.5f, height() * 0.5f }; }
inline glm::vec2 mouse()  { return { (float)ofGetMouseX(), (float)ofGetMouseY() }; }

// ---- color and style ------------------------------------------------------
inline void background(int gray)                    { ofBackground(gray); }
inline void color(int r, int g, int b, int a = 255) { ofSetColor(r, g, b, a); }
inline void color(const ofColor& c)                 { ofSetColor(c); }
inline ofColor hsb(float hue255, float sat = 255, float bri = 255, float a = 255) {
    return ofColor::fromHsb(hue255, sat, bri, a);
}
inline void fill(bool on)      { if (on) ofFill(); else ofNoFill(); }
inline void lineWidth(float w) { ofSetLineWidth(w); }

// ---- 2D shapes ------------------------------------------------------------
inline void circle(float x, float y, float r)        { ofDrawCircle(x, y, r); }
inline void circle(glm::vec2 p, float r)             { ofDrawCircle(p.x, p.y, r); }
inline void rect(float x, float y, float w, float h) { ofDrawRectangle(x, y, w, h); }
inline void rect(glm::vec2 p, float w, float h)      { ofDrawRectangle(p.x, p.y, w, h); }
inline void line(glm::vec2 a, glm::vec2 b)           { ofDrawLine(a.x, a.y, b.x, b.y); }
inline void triangle(glm::vec2 a, glm::vec2 b, glm::vec2 c) { ofDrawTriangle(a.x, a.y, b.x, b.y, c.x, c.y); }
inline void arrow(glm::vec2 a, glm::vec2 b, float head = 8) { ofDrawArrow(glm::vec3(a, 0), glm::vec3(b, 0), head); }

// ---- 3D shapes ------------------------------------------------------------
inline void box(glm::vec3 p, float size)   { ofDrawBox(p, size); }
inline void sphere(glm::vec3 p, float r)   { ofDrawSphere(p, r); }
inline void line(glm::vec3 a, glm::vec3 b) { ofDrawLine(a, b); }
inline void arrow(glm::vec3 a, glm::vec3 b, float head = 8) { ofDrawArrow(a, b, head); }
inline void axes(float size)               { ofDrawAxis(size); }
inline void grid(float step, int steps)    { ofDrawGrid(step, steps, false, false, true, false); }

// ---- transform stack ------------------------------------------------------
// RAII push/pop: the matrix is restored when the Push goes out of scope, so a
// forgotten ofPopMatrix() can never leak a transform into the next drawing.
struct Push { Push() { ofPushMatrix(); } ~Push() { ofPopMatrix(); } };
inline void translate(glm::vec2 p)               { ofTranslate(p.x, p.y); }
inline void translate(glm::vec3 p)               { ofTranslate(p); }
inline void rotateDeg(float deg)                 { ofRotateDeg(deg); }             // about z: 2D
inline void rotateDeg(float deg, glm::vec3 axis) { ofRotateDeg(deg, axis.x, axis.y, axis.z); }
inline void scale(float s)                       { ofScale(s, s, s); }
inline void scale(glm::vec2 s)                   { ofScale(s.x, s.y, 1); }
inline void mult(const glm::mat4& m)             { ofMultMatrix(m); }

// ---- text -----------------------------------------------------------------
// In openFrameworks 0.12.1, ofPopStyle() brings the drawing color back wrong (usually black), and
// ofDrawBitmapStringHighlight uses it, so save the color here and set it again.
inline void text(const std::string& s, float x, float y) {
    ofColor before = ofGetStyle().color;
    ofDrawBitmapStringHighlight(s, x, y);
    ofSetColor(before);
}
inline void hud(const std::string& extra = "", float y = 20) {     // y: where its first line goes
    std::string s = "fps " + ofToString(ofGetFrameRate(), 1) + "   dt " + ofToString(dt() * 1000, 1) + " ms";
    if (!extra.empty()) s += "\n" + extra;
    text(s, 12, y);
}

// ---- numbers as strings, for the HUD -------------------------------------
inline std::string fmt(float v, int decimals = 2) { return ofToString(v, decimals); }
inline std::string fmt(glm::vec2 v) { return "(" + fmt(v.x, 1) + ", " + fmt(v.y, 1) + ")"; }
inline std::string fmt(glm::vec3 v) { return "(" + fmt(v.x, 1) + ", " + fmt(v.y, 1) + ", " + fmt(v.z, 1) + ")"; }
inline std::string fmt(const glm::mat4& m) {       // printed row by row; glm stores columns
    std::string s;
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) s += ofToString(m[c][r], 2) + (c < 3 ? "  " : "");
        s += "\n";
    }
    return s;
}

} // namespace igme
