#include "ofMain.h"
#include "ofApp.h"
#include "harness.h"

// Identical in every example. The window is created here; everything else is ofApp.
// With no arguments this is a normal run; see igme/harness.h for the --frames/--keys/--mouse/--capture test flags.
int main(int argc, char** argv) {
    ofGLWindowSettings settings;
    settings.setSize(1024, 768);
    settings.windowMode = OF_WINDOW;
    auto window = ofCreateWindow(settings);
    ofRunApp(window, igme::wrapForTests<ofApp>(argc, argv));
    ofRunMainLoop();
    return 0;
}
