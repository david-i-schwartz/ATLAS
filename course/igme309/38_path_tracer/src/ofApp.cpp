// Example 38 -- path_tracer | after Day 26 | No shadow maps and no tricks: follow the light, and average.
// The tracer is igme/paths.h, and runs on the CPU, one thread for each core. The picture clears up while you watch.
#include "ofApp.h"
#include <thread>

void ofApp::setup() {
    ofSetWindowTitle("38 path_tracer");
    igme::background(20);
    room.balls.push_back({ { { -0.45f, -0.62f, 0.3f }, 0.38f }, { 0.80f, 0.78f, 0.74f } });
    igme::Box tall;
    tall.lo = { 0.1f, -1, -0.55f };
    tall.hi = { 0.65f, 0.15f, 0 };
    room.boxes.push_back({ tall, { 0.75f, 0.60f, 0.30f } });
    threads = std::max(1, (int)std::thread::hardware_concurrency());
    pixels.allocate(SIDE, SIDE, OF_PIXELS_RGB);
    startOver();
}

void ofApp::startOver() {
    sum.assign(SIDE * SIDE, glm::vec3(0));
    paths = 0;
}

void ofApp::traceRow(int y) {
    igme::Dice dice(y + SIDE * paths);                       // its own dice, so the number of threads changes nothing
    float c = std::cos(glm::radians(turn)), s = std::sin(glm::radians(turn));
    for (int x = 0; x < SIDE; x++) {
        float px = (x + dice.roll()) / SIDE * 2 - 1, py = 1 - (y + dice.roll()) / SIDE * 2;     // anywhere in the pixel
        glm::vec3 from(0, 0, 3.6f), d = glm::normalize(glm::vec3(px * 0.42f, py * 0.42f, -1));
        igme::Ray ray{ { c * from.x + s * from.z, from.y, c * from.z - s * from.x }, { c * d.x + s * d.z, d.y, c * d.z - s * d.x } };
        sum[y * SIDE + x] += room.follow(ray, bounces, aim, dice);
    }
}

void ofApp::update() {
    std::vector<std::thread> crew;                           // rows are dealt out like cards, and no two threads share one
    for (int k = 0; k < threads; k++)
        crew.emplace_back([this, k] { for (int y = k; y < SIDE; y += threads) traceRow(y); });
    for (auto& t : crew) t.join();
    paths++;
    auto toFile = [](float v) {                              // light to file number: example 33 does this in a shader
        v = ofClamp(v, 0, 1);
        return 255 * (v <= 0.0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - 0.055f) + 0.5f;
    };
    for (int i = 0; i < SIDE * SIDE; i++) {
        glm::vec3 light = sum[i] / (float)paths;             // the average of all its paths
        pixels.setColor(i % SIDE, i / SIDE, ofColor(toFile(light.x), toFile(light.y), toFile(light.z)));
    }
    picture.loadData(pixels);
    picture.setTextureMinMagFilter(GL_NEAREST, GL_NEAREST);
}

void ofApp::draw() {
    float side = std::min(igme::width(), igme::height()) - 110;
    igme::color(255, 255, 255);
    picture.draw((igme::width() - side) / 2, 95, side, side);
    igme::hud("paths for each pixel: " + ofToString(paths) + "   threads: " + ofToString(threads) + "   SPACE: start over\n[ and ]: bounces, now "
              + ofToString(bounces) + "   a: ask the lamp at each bounce " + (aim ? "on" : "off")
              + "   LEFT and RIGHT: turn the room\n4 times the paths, half the noise");
}

void ofApp::keyPressed(int key) {
    if (key == ' ') startOver();
    if (key == ']') { bounces = std::min(bounces + 1, 12); startOver(); }
    if (key == '[') { bounces = std::max(bounces - 1, 0); startOver(); }
    if (key == 'a') { aim = !aim; startOver(); }
    if (key == OF_KEY_LEFT) { turn = std::max(turn - 5, -25.f); startOver(); }
    if (key == OF_KEY_RIGHT) { turn = std::min(turn + 5, 25.f); startOver(); }
}
