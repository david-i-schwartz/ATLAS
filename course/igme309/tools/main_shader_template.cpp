#include "ofMain.h"
#include "ofApp.h"
#include "harness.h"

// Identical in every shader example (29 to 36). Same as the other main.cpp files, plus one line: the window asks for
// OpenGL 3.2, because "#version 150" shaders need it. Everything else is ofApp.
// With no arguments this is a normal run; see igme/harness.h for the --frames/--keys/--mouse/--capture test flags.
int main(int argc, char** argv) {
    ofGLWindowSettings settings;
    settings.setSize(1024, 768);
    settings.setGLVersion(3, 2);
    settings.windowMode = OF_WINDOW;
    auto window = ofCreateWindow(settings);
    ofRunApp(window, igme::wrapForTests<ofApp>(argc, argv));
    ofRunMainLoop();
    return 0;
}
