// Example 20 -- springs | Day 30 | Hooke's law, damping, a chain, and the force-directed graph A4 is built on.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("20 springs");
    igme::background(30);
    buildChain();
}

void ofApp::buildChain() {
    ps.clear(); ss.clear(); exploded = false;
    for (int i = 0; i < 14; i++) {
        Particle q; q.p = igme::center() + glm::vec2(0, -250 + i * 30); q.v = glm::vec2(0);
        q.pinned = (i == 0);
        ps.push_back(q);
        if (i > 0) ss.push_back({ i - 1, i, 30 });
    }
    graph = false;
}

void ofApp::buildGraph() {
    ps.clear(); ss.clear(); exploded = false;
    for (int i = 0; i < 14; i++) {
        Particle q; q.p = igme::center() + glm::vec2(ofRandom(-200, 200), ofRandom(-200, 200)); q.v = glm::vec2(0);
        ps.push_back(q);
    }
    for (int i = 0; i < 14; i++) ss.push_back({ i, (i + 1) % 14, 110 });   // a ring ...
    for (int i = 0; i < 6; i++)  ss.push_back({ i, (i + 7) % 14, 180 });   // ... with chords
    graph = true;
}

void ofApp::step(float h) {
    for (auto& q : ps) q.f = glm::vec2(0, graph ? 0 : 600);                 // gravity for the chain only
    for (auto& s : ss) {                                                     // Hooke: F = -k (len - rest) along the spring
        glm::vec2 d = ps[s.b].p - ps[s.a].p;
        float len = glm::length(d);
        if (len < 1e-4f) continue;
        glm::vec2 dir = d / len;
        glm::vec2 f = dir * (k * (len - s.rest));
        ps[s.a].f += f;                                                      // equal and opposite: the spring pushes BOTH ends
        ps[s.b].f -= f;
    }
    if (graph)                                                               // nodes repel each other, so the graph spreads out
        for (size_t i = 0; i < ps.size(); i++)
            for (size_t j = i + 1; j < ps.size(); j++) {
                glm::vec2 d = ps[j].p - ps[i].p;
                float r2 = std::max(glm::dot(d, d), 100.f);
                glm::vec2 f = glm::normalize(d) * (400000.f / r2);
                ps[i].f -= f; ps[j].f += f;
            }
    for (auto& q : ps) {
        if (q.pinned) { q.v = glm::vec2(0); continue; }
        q.f -= damping * q.v;                                                // damping: a force against velocity
        q.v += q.f * h;                                                      // semi-implicit Euler (example 19, method 2)
        q.p += q.v * h;
        if (!std::isfinite(q.p.x) || fabs(q.p.x) > 1e6f) exploded = true;
    }
}

void ofApp::update() {
    float h = igme::dt() / substeps;                                         // smaller steps: stiffer springs survive
    for (int i = 0; i < substeps; i++) {
        if (dragged >= 0) { ps[dragged].p = igme::mouse(); ps[dragged].v = glm::vec2(0); }
        step(h);
    }
}

void ofApp::draw() {
    igme::lineWidth(2);
    for (auto& s : ss) {
        float stretch = glm::distance(ps[s.a].p, ps[s.b].p) / s.rest;        // 1 = at rest
        igme::color(igme::hsb(ofClamp(ofMap(stretch, 0.5f, 1.5f, 160, 0), 0, 255)));
        igme::line(ps[s.a].p, ps[s.b].p);
    }
    for (size_t i = 0; i < ps.size(); i++) {
        igme::color(ps[i].pinned ? ofColor(255, 80, 80) : ofColor(255));
        igme::circle(ps[i].p, (int)i == dragged ? 9 : 6);
    }
    igme::hud(std::string("g: ") + (graph ? "chain" : "force-directed graph") + "   drag a particle   +/-: k " + igme::fmt(k, 0)
              + "   [ ]: damping " + igme::fmt(damping, 1) + "   , .: substeps " + ofToString(substeps) + "   r: reset"
              + (exploded ? "\nEXPLODED: k too high for this step size. Lower k, or raise substeps (smaller h)." : ""));
}

void ofApp::keyPressed(int key) {
    if (key == 'g') { if (graph) buildChain(); else buildGraph(); }
    if (key == '+' || key == '=') k *= 1.5f;
    if (key == '-') k /= 1.5f;
    if (key == '[') damping = std::max(damping - 1, 0.f);
    if (key == ']') damping += 1;
    if (key == ',') substeps = std::max(substeps - 1, 1);
    if (key == '.') substeps = std::min(substeps + 1, 16);
    if (key == 'r') { if (graph) buildGraph(); else buildChain(); }
}

void ofApp::mousePressed(int x, int y, int button) {
    dragged = -1; float best = 16;
    for (size_t i = 0; i < ps.size(); i++) {
        float d = glm::distance(ps[i].p, glm::vec2(x, y));
        if (d < best) { best = d; dragged = (int)i; }
    }
}
void ofApp::mouseDragged(int x, int y, int button) {}
void ofApp::mouseReleased(int x, int y, int button) { dragged = -1; }
