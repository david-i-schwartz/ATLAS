#pragma once
#include "ofMain.h"
#include "ofxGui.h"
#include "draw.h"

// Screens are a finite state machine: one enum, one switch in draw(), one in keyPressed().
enum class Screen { Menu, Playing, Paused, Credits };

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
    void mouseMoved(int x, int y) override;
    void activate(int item);
    void onReset();
    void drawText(const std::string& s, float x, float y, bool big = false);
    void drawMenu();
    void drawGame();
    void drawCredits();

    Screen screen = Screen::Menu;
    std::vector<std::string> items = { "Start", "Credits", "Quit" };
    std::vector<ofRectangle> itemRects;      // filled while drawing, used for click hit tests
    int cursor = 0;
    ofTrueTypeFont titleFont, bodyFont;
    bool fontsOk = false;

    // the "game": one ball
    glm::vec2 ball, vel;
    std::vector<glm::vec2> trail;
    ofxPanel gui;
    ofParameter<float> speed;
    ofParameter<bool>  showTrail;
    ofxButton resetBtn;
};
