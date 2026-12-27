// tests: a headless openFrameworks project (no window, no GPU). Runs every TEST_CASE and exits with the failure count.
// Generate it with the Project Generator like any example; it needs nothing but the igme headers.
#include "ofMain.h"
#include "ofAppNoWindow.h"
#include "test.h"

int main() {
    // ofRandom and ofCamera need openFrameworks to be set up, so give it a window that is never shown.
    ofSetupOpenGL(std::make_shared<ofAppNoWindow>(), 1024, 768, OF_WINDOW);
    return igme::test::run();
}
