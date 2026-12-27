// Example 26 -- ui_menus | Day 24 | A basic UI: screens, a keyboard-and-mouse menu, text, and an ofxGui panel.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("26 ui_menus");
    igme::background(30);
    ofSetEscapeQuitsApp(false);                      // OF quits on Esc by default; we want Esc = back to menu
    fontsOk = titleFont.load(OF_TTF_SANS, 40) && bodyFont.load(OF_TTF_SANS, 20);   // system sans; falls back to bitmap text
    gui.setup("settings");
    gui.setPosition(760, 60);
    gui.add(speed.set("speed (px/s)", 250, 50, 800));
    gui.add(showTrail.set("trail", true));
    gui.add(resetBtn.setup("reset ball"));
    resetBtn.addListener(this, &ofApp::onReset);
    onReset();
}

void ofApp::onReset() { ball = igme::center(); vel = glm::vec2(1, 0.6f); trail.clear(); }

void ofApp::update() {
    if (screen != Screen::Playing) return;           // paused and menu: time stands still
    ball += glm::normalize(vel) * (float)speed * igme::dt();
    if (ball.x < 20 || ball.x > igme::width() - 20)  vel.x = -vel.x;
    if (ball.y < 20 || ball.y > igme::height() - 20) vel.y = -vel.y;
    trail.push_back(ball); if (trail.size() > 120) trail.erase(trail.begin());
}

void ofApp::drawText(const std::string& s, float x, float y, bool big) {
    if (fontsOk) (big ? titleFont : bodyFont).drawString(s, x, y);
    else ofDrawBitmapString(s, x, y);
}

void ofApp::drawMenu() {
    igme::color(255, 220, 60);
    drawText("BOUNCE", 120, 180, true);
    igme::color(200);
    drawText("Up/Down or mouse: choose    Enter or click: select", 120, 230);
    itemRects.clear();
    for (size_t i = 0; i < items.size(); i++) {
        float y = 320 + i * 60;
        ofRectangle r = fontsOk ? bodyFont.getStringBoundingBox(items[i], 160, y) : ofRectangle(160, y - 14, 120, 18);
        r.x -= 10; r.width += 20; r.y -= 8; r.height += 16;
        itemRects.push_back(r);
        igme::color((int)i == cursor ? ofColor(255, 220, 60) : ofColor(40));
        igme::rect(r.x, r.y, r.width, r.height);
        igme::color((int)i == cursor ? ofColor(30) : ofColor(200));
        drawText(items[i], 160, y);
    }
}

void ofApp::drawGame() {
    if (showTrail) { igme::color(80); for (size_t i = 1; i < trail.size(); i++) igme::line(trail[i - 1], trail[i]); }
    igme::color(120, 200, 255); igme::circle(ball, 20);
    igme::color(200);
    drawText("P: pause    Esc or M: menu    R: reset", 20, igme::height() - 24);   // instructions ON SCREEN, always
    gui.draw();
    if (screen == Screen::Paused) {
        igme::color(0, 0, 0, 160); igme::rect(0, 0, igme::width(), igme::height());
        igme::color(255, 220, 60); drawText("PAUSED", igme::center().x - 90, igme::center().y, true);
        igme::color(200); drawText("P: resume    Esc: menu", igme::center().x - 90, igme::center().y + 40);
    }
}

void ofApp::drawCredits() {
    igme::color(255, 220, 60); drawText("Credits", 120, 180, true);
    igme::color(200);
    drawText("Code: you.   Framework: openFrameworks 0.12.1 (MIT).", 120, 240);
    drawText("Font: system sans-serif.", 120, 270);
    drawText("Cite every source you used, here and in the file headers.", 120, 300);
    drawText("Any key: back", 120, 360);
}

void ofApp::draw() {
    switch (screen) {                                 // ONE switch decides what the screen shows
    case Screen::Menu:    drawMenu();    break;
    case Screen::Playing: drawGame();    break;
    case Screen::Paused:  drawGame();    break;      // the game is drawn, then the overlay
    case Screen::Credits: drawCredits(); break;
    }
    const char* names[] = { "Menu", "Playing", "Paused", "Credits" };
    igme::hud(std::string("screen: ") + names[(int)screen]);
}

void ofApp::activate(int item) {
    if (item == 0) { onReset(); screen = Screen::Playing; }
    if (item == 1) screen = Screen::Credits;
    if (item == 2) ofExit();
}

void ofApp::keyPressed(int key) {
    switch (screen) {                                 // the other switch: what a key means depends on the screen
    case Screen::Menu:
        if (key == OF_KEY_UP)   cursor = (cursor + (int)items.size() - 1) % (int)items.size();
        if (key == OF_KEY_DOWN) cursor = (cursor + 1) % (int)items.size();
        if (key == OF_KEY_RETURN) activate(cursor);
        break;
    case Screen::Playing:
        if (key == 'p') screen = Screen::Paused;
        if (key == 'r') onReset();
        if (key == OF_KEY_ESC || key == 'm') screen = Screen::Menu;
        break;
    case Screen::Paused:
        if (key == 'p') screen = Screen::Playing;
        if (key == OF_KEY_ESC || key == 'm') screen = Screen::Menu;
        break;
    case Screen::Credits:
        screen = Screen::Menu;
        break;
    }
}

void ofApp::mouseMoved(int x, int y) {
    if (screen != Screen::Menu) return;
    for (size_t i = 0; i < itemRects.size(); i++) if (itemRects[i].inside(x, y)) cursor = (int)i;
}
void ofApp::mousePressed(int x, int y, int button) {
    if (screen != Screen::Menu) return;
    for (size_t i = 0; i < itemRects.size(); i++) if (itemRects[i].inside(x, y)) activate((int)i);
}
