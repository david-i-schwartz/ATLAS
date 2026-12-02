#pragma once
#include "ofMain.h"
#include "draw.h"

// The app IS a class. This header declares it; ofApp.cpp defines what each function does.
class ofApp : public ofBaseApp {      // "inherits from ofBaseApp": OF calls our setup/update/draw
public:
    void setup() override;
    void update() override;
    void draw() override;
    void keyPressed(int key) override;

    // Members live as long as the app does. A local declared inside draw() dies every frame.
    float x = 0;          // where the circle is
    float speed = 120;    // pixels per SECOND, so motion does not depend on frame rate
    int frames = 0;
};
