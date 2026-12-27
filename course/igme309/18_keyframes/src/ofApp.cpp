// Example 18 -- keyframes | Day 24 | Keyframes are a vector; the slider scrubs; a sprite sheet is index math.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("18 keyframes");
    igme::background(30);
    keys = { { 0.0f, {100, 600}, ofColor(255, 80, 80) },
             { 1.5f, {400, 200}, ofColor(255, 220, 60) },
             { 3.0f, {700, 500}, ofColor(80, 220, 255) },
             { 4.5f, {900, 150}, ofColor(220, 120, 255) } };
    gui.setup("keyframes");
    gui.setPosition(800, 20);              // away from the text in the top-left corner
    gui.add(clock.set("time (s)", 0, 0, keys.back().time));
    gui.add(playing.set("play", true));
    gui.add(spriteFps.set("sprite fps", 8, 1, 30));
    buildSheet();
}

void ofApp::buildSheet() {                 // 8 frames drawn into one image: frame i lives at x = i * 64
    ofPixels px;
    px.allocate(64 * 8, 64, OF_PIXELS_RGBA);
    px.setColor(ofColor(0, 0, 0, 0));
    for (int f = 0; f < 8; f++)
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                float r = 10 + 2.5f * f;                                   // the disc grows frame by frame
                if ((x - 32) * (x - 32) + (y - 32) * (y - 32) < r * r)
                    px.setColor(f * 64 + x, y, ofColor::fromHsb(f * 32, 200, 255));
            }
    sheet.setFromPixels(px);
}

void ofApp::update() {
    if (playing) {
        clock = (float)clock + igme::dt();
        if ((float)clock > keys.back().time) clock = 0;
    }
}

void ofApp::draw() {
    // find the segment [k0, k1] that contains the current time
    float tm = clock;                                                    // read the parameter once as a plain float
    size_t i = 0;
    while (i + 2 < keys.size() && tm >= keys[i + 1].time) i++;
    const Key& k0 = keys[i];
    const Key& k1 = keys[i + 1];
    float u = ofClamp((tm - k0.time) / (k1.time - k0.time), 0, 1);   // 0..1 inside this segment
    glm::vec2 p = glm::mix(k0.pos, k1.pos, u);
    ofColor c = k0.color.getLerped(k1.color, u);

    igme::color(80);
    for (size_t j = 1; j < keys.size(); j++) igme::line(keys[j - 1].pos, keys[j].pos);
    for (auto& k : keys) { igme::color(k.color); igme::circle(k.pos, 8); igme::text(igme::fmt(k.time, 1) + " s", k.pos.x + 12, k.pos.y); }
    igme::color(c); igme::circle(p, 22);

    // the sprite: which frame is pure index math, time * fps modulo the frame count
    int frame = (int)(igme::now() * (float)spriteFps) % 8;
    igme::color(255);
    sheet.draw(40, 120, 512, 64);                                        // the whole sheet
    igme::fill(false); igme::rect(40 + frame * 64, 120, 64, 64); igme::fill(true);
    sheet.drawSubsection(600, 90, 128, 128, frame * 64, 0, 64, 64);      // one cell, enlarged

    gui.draw();
    igme::hud("segment " + ofToString(i) + "   u " + igme::fmt(u) + "   sprite frame " + ofToString(frame));
}
