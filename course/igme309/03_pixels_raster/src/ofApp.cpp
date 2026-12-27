// Example 03 -- pixels_raster | Day 5 | An image is an array. Raster vs vector.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("03 pixels_raster");
    igme::background(30);
    ofSetCircleResolution(100);           // openFrameworks draws a circle as a polygon; its default, 20 sides, shows at this size
    rebuild();
}

void ofApp::rebuild() {
    rgb.assign((size_t)w * h * 3, 0);
    float cx = w * 0.5f, cy = h * 0.5f, r = w * 0.35f;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            size_t i = ((size_t)y * w + x) * 3;                   // 2D -> 1D, three bytes per pixel
            bool inside = (x - cx) * (x - cx) + (y - cy) * (y - cy) < r * r;
            bool stripe = ((x * 8) / w) % 2 == 0;                 // vertical stripes behind the disc
            unsigned char R = inside ? 255 : (stripe ? 40 : 90);
            unsigned char G = inside ? (unsigned char)(255 * y / h) : (stripe ? 40 : 90);
            unsigned char B = inside ? 60 : (stripe ? 120 : 90);
            if (gray) {                                           // luminance: the eye weights green most
                unsigned char v = (unsigned char)(0.299f * R + 0.587f * G + 0.114f * B);
                R = G = B = v;
            }
            rgb[i] = R; rgb[i + 1] = G; rgb[i + 2] = B;
        }
    }
    ofPixels px;
    px.setFromPixels(rgb.data(), w, h, OF_PIXELS_RGB);
    tex.loadData(px);
    tex.setTextureMinMagFilter(GL_NEAREST, GL_NEAREST);           // show the pixels; do not blur them
}

void ofApp::draw() {
    igme::color(255);
    tex.draw(40, 60, 512, 512);                                   // the array, scaled up
    igme::color(255, 255, 60);
    igme::circle(820, 316, 180);                                  // the same disc as a vector shape: resolution-free
    igme::hud("resolution " + ofToString(w) + " x " + ofToString(h) + "   bytes " + ofToString(rgb.size())
              + "\n+/-: resolution   g: grayscale " + std::string(gray ? "on" : "off"));
}

void ofApp::keyPressed(int key) {
    if ((key == '+' || key == '=') && w < 512) { w *= 2; h *= 2; rebuild(); }
    if (key == '-' && w > 2)                   { w /= 2; h /= 2; rebuild(); }
    if (key == 'g')                            { gray = !gray; rebuild(); }
}
