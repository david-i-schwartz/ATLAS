// Example 25 -- input_select | Day 23 | Events vs polling; simultaneous keys; selecting by click and by keyboard.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("25 input_select");
    igme::background(30);
    player = igme::center();
    for (int i = 0; i < 8; i++)
        items.push_back({ { ofRandom(100, igme::width() - 100), ofRandom(100, igme::height() - 100) }, ofRandom(22, 40), igme::hsb(i * 32.f, 160, 255) });
}

void ofApp::update() {                                          // polling: read the key SET every frame
    glm::vec2 dir(0);
    if (held('a') || held(OF_KEY_LEFT))  dir.x -= 1;
    if (held('d') || held(OF_KEY_RIGHT)) dir.x += 1;
    if (held('w') || held(OF_KEY_UP))    dir.y -= 1;
    if (held('s') || held(OF_KEY_DOWN))  dir.y += 1;
    if (glm::length(dir) > 0) player += glm::normalize(dir) * 240.f * igme::dt();   // normalize: diagonal is not faster
}

void ofApp::draw() {
    for (size_t i = 0; i < items.size(); i++) {
        igme::color(items[i].c); igme::circle(items[i].p, items[i].r);
        if (items[i].confirmed) { igme::color(255); igme::text("ok", items[i].p.x - 8, items[i].p.y + 4); }
        if ((int)i == selected) { igme::color(255); igme::fill(false); igme::lineWidth(3); igme::circle(items[i].p, items[i].r + 6); igme::fill(true); }
        igme::text(ofToString(i), items[i].p.x - items[i].r, items[i].p.y - items[i].r - 6);
    }
    igme::color(255, 220, 60); igme::rect(player - glm::vec2(12), 24, 24);
    std::string down;
    for (int k : keys) down += (k < 128 ? std::string(1, (char)k) : "#" + ofToString(k)) + " ";
    igme::hud("WASD/arrows: move (hold two for a diagonal)   Tab: select next   Enter: confirm   click: select   drag: move it"
              "\nkeys down: " + down + "   selected " + (selected < 0 ? "none" : ofToString(selected)) + "   last event: " + lastEvent);
}

void ofApp::keyPressed(int key) {                               // EVENTS: one call per press, however long it is held
    keys.insert(key);
    lastEvent = "keyPressed " + ofToString(key);
    if (key == OF_KEY_TAB && !items.empty()) selected = (selected + 1) % (int)items.size();   // the modulo wrap
    if (key == OF_KEY_RETURN && selected >= 0) items[selected].confirmed = !items[selected].confirmed;
    if (key == OF_KEY_BACKSPACE) selected = -1;
}
void ofApp::keyReleased(int key) { keys.erase(key); lastEvent = "keyReleased " + ofToString(key); }

void ofApp::mousePressed(int x, int y, int button) {
    lastEvent = "mousePressed button " + ofToString(button);     // 0 left, 1 middle, 2 right
    if (button != 0) return;
    selected = -1;
    for (size_t i = 0; i < items.size(); i++)                     // hit test: point in circle, last drawn wins
        if (glm::distance(items[i].p, glm::vec2(x, y)) < items[i].r) { selected = (int)i; dragOffset = items[i].p - glm::vec2(x, y); }
    dragging = selected >= 0;
}
void ofApp::mouseDragged(int x, int y, int button) { if (dragging) items[selected].p = glm::vec2(x, y) + dragOffset; }
void ofApp::mouseReleased(int x, int y, int button) { dragging = false; lastEvent = "mouseReleased"; }
