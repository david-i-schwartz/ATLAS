// a1_grid_starter | Day 6 | A* on a grid (igme/astar.h), one expansion per keypress; parent links as indices.
#include "ofApp.h"

void ofApp::setup() {
    ofSetWindowTitle("A1 grid starter: A*");
    igme::background(30);
    search.init(24, 18);
    for (int y = 1; y < 17; y++) search.nodes[search.idx(12, y)].wall = true;      // a wall with gaps only at the top and bottom rows: the path must detour
    search.reset();
}

void ofApp::draw() {
    const int cols = search.cols, rows = search.rows, cs = cellSize;
    for (int y = 0; y < rows; y++)
        for (int x = 0; x < cols; x++) {
            const igme::GridNode& n = search.nodes[search.idx(x, y)];
            ofColor c(45);
            if (n.open) c = ofColor(60, 90, 140); if (n.closed) c = ofColor(90, 70, 110); if (n.wall) c = ofColor(200);
            igme::color(c); igme::rect(x * cs + 1, y * cs + 1, cs - 2, cs - 2);
            if (n.parent >= 0 && !n.wall) {                                           // a short line toward the parent
                glm::vec2 a(x * cs + cs / 2, y * cs + cs / 2);
                glm::vec2 b((n.parent % cols) * cs + cs / 2, (n.parent / cols) * cs + cs / 2);
                igme::color(140); igme::line(a, a + (b - a) * 0.35f);
            }
        }
    igme::color(255, 220, 60); for (int i : search.path) igme::rect((i % cols) * cs + 8, (i / cols) * cs + 8, cs - 16, cs - 16);
    igme::color(120, 220, 120); igme::rect((search.start % cols) * cs + 4, (search.start / cols) * cs + 4, cs - 8, cs - 8);
    igme::color(255, 80, 80);   igme::rect((search.goal % cols) * cs + 4,  (search.goal / cols) * cs + 4,  cs - 8, cs - 8);
    if (search.current >= 0) { igme::color(255); igme::fill(false); igme::rect((search.current % cols) * cs + 2, (search.current / cols) * cs + 2, cs - 4, cs - 4); igme::fill(true); }
    igme::hud(std::string("space: one expansion   a: run to the end   h: heuristic ") + (search.useHeuristic ? "ON (A*)" : "OFF (Dijkstra)") + "   r: reset   click/drag: walls"
              + "\nexpansions " + ofToString(search.expansions) + "   open " + ofToString(search.openList.size()) + "   "
              + (search.done ? (search.found ? "path length " + ofToString(search.path.size() - 1) : "no path") : "searching"), 735);      // below the grid, so it does not cover the start
}

void ofApp::keyPressed(int key) {
    if (key == ' ') search.step();
    if (key == 'a') search.run();
    if (key == 'h') { search.useHeuristic = !search.useHeuristic; search.reset(); }
    if (key == 'r') search.reset();
}
void ofApp::mousePressed(int x, int y, int button) { mouseDragged(x, y, button); }
void ofApp::mouseDragged(int x, int y, int button) {
    int cx = x / cellSize, cy = y / cellSize;
    if (cx < 0 || cy < 0 || cx >= search.cols || cy >= search.rows) return;
    int i = search.idx(cx, cy);
    if (i == search.start || i == search.goal) return;
    search.nodes[i].wall = (button == 0); search.reset();
}
