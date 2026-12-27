// Tests for core/of/ run against the openFrameworks API stub (course/igme309/tools/ofstub), headless.
// They check that the core forwards to openFrameworks correctly: draw calls happen, the transform stack
// balances, events and input state arrive, cameras map the target to the middle of the window, and
// a panel does not overwrite a variable the lesson assigns.
// They do NOT check real openFrameworks: the stub is this repo's reading of its API. This file is the
// one test that reaches into the stub; lessons never do.
#include "atlas/core.h"
#include "atlas/test.h"
#include "ofMain.h"
#include <cstdio>
#include <string>
#include <vector>

namespace {

struct Seen {
    int setups = 0, updates = 0, draws = 0;
    long drawCallsInFrame = 0;
    size_t stackDepthInsidePush = 0, stackDepthAfterPush = 0;
    glm::mat4 topInsidePush;
    std::vector<int> pressed, released;
    bool upHeldAfterPress = false, upHeldAfterRelease = true, aHeld = false;
    bool leftDownAfterPress = false, leftDownAfterRelease = true;
    glm::vec2 pressPos, movePos, dragPos; int pressButton = -1; float scroll = 0;
    glm::vec3 targetOnScreen, roundTrip, orbitTargetOnScreen; float orbitDistance = 0;
    glm::vec3 cameraPosition;
    float gravityAfterAssign = 0; bool clicked = false; int steps = 0; bool flag = false;
    float dtValue = 0, nowAtEnd = 0, widthValue = 0, heightValue = 0;
    atlas::Color red;
    bool textKeepsColor = false, hudKeepsColor = false;
};
Seen seen;

class Probe : public atlas::App {
public:
    void setup() override {
        seen.setups++;
        camera.setPosition({ 0, 0, 300 });
        camera.lookAt({ 0, 0, 0 });
        camera.setFovDeg(60);
        camera.setClip(1, 2000);
        orbit.setTarget({ 10, 20, 30 });
        orbit.setDistance(250);
        panel.slider("gravity", gravity, 0.0f, 20.0f);
        panel.slider("steps", seen.steps, 1, 8);
        panel.toggle("flag", seen.flag);
        panel.button("go", [] { seen.clicked = true; });
    }
    void update() override {
        seen.updates++;
        auto of = ofstub::app();                     // the ofBaseApp the core registered
        if (seen.updates == 2) {
            of->keyPressed(OF_KEY_UP); of->keyPressed('a');
            seen.upHeldAfterPress = atlas::keyDown(atlas::KeyUp); seen.aHeld = atlas::keyDown('a');
            of->keyReleased(OF_KEY_UP);
            seen.upHeldAfterRelease = atlas::keyDown(atlas::KeyUp);
            of->mouseMoved(5, 6);
            of->mousePressed(100, 200, 0);
            seen.leftDownAfterPress = atlas::mouseDown();
            of->mouseDragged(110, 210, 0);
            of->mouseReleased(110, 210, 0);
            seen.leftDownAfterRelease = atlas::mouseDown();
            of->mouseScrolled(1, 2, 0.0f, 3.0f);
        }
        if (seen.updates == 3) gravity = 4.5f;       // the lesson assigns: the control must follow
    }
    void draw() override {
        seen.draws++;
        long before = ofstub::st().drawCalls;
        atlas::background(0); atlas::background(1, 2, 3);
        atlas::color(255, 0, 0); atlas::color(atlas::hsb(0)); atlas::fill(true); atlas::lineWidth(2);
        atlas::circle({ 1, 1 }, 2); atlas::rect({ 0, 0 }, 3, 4); atlas::line(glm::vec2(0, 0), glm::vec2(1, 1));
        atlas::triangle({ 0, 0 }, { 1, 0 }, { 0, 1 }); atlas::arrow(glm::vec2(0, 0), glm::vec2(5, 5));
        camera.begin();
        atlas::box({ 0, 0, 0 }, 1); atlas::sphere({ 0, 0, 0 }, 1); atlas::line(glm::vec3(0), glm::vec3(1));
        atlas::arrow(glm::vec3(0), glm::vec3(1)); atlas::axes(10); atlas::grid(10, 4);
        camera.end();
        orbit.begin(); orbit.end();
        atlas::depthTest(true); atlas::depthTest(false);
        size_t depth = ofstub::st().stack.size();
        {
            atlas::Push p;
            atlas::translate(glm::vec2(10, 20)); atlas::scale(2.0f);
            seen.stackDepthInsidePush = ofstub::st().stack.size() - depth;
            seen.topInsidePush = ofstub::top();
            atlas::translate(glm::vec3(0, 0, 0)); atlas::rotateDeg(0); atlas::rotateDeg(0, { 0, 1, 0 });
            atlas::scale(glm::vec2(1, 1)); atlas::mult(glm::mat4(1.0f));
        }
        seen.stackDepthAfterPush = ofstub::st().stack.size() - depth;
        auto keepsColor = [](auto draw) {
            atlas::color(10, 200, 30, 90);
            draw();
            ofColor c = ofGetStyle().color;
            return c.r == 10 && c.g == 200 && c.b == 30 && c.a == 90;
        };
        seen.textKeepsColor = keepsColor([] { atlas::text("t", 1, 2); });
        seen.hudKeepsColor = keepsColor([] { atlas::hud("x"); });
        panel.draw();
        seen.drawCallsInFrame = ofstub::st().drawCalls - before;

        seen.targetOnScreen = camera.worldToScreen({ 0, 0, 0 });
        seen.roundTrip = camera.screenToWorld(camera.worldToScreen({ 12, -7, 40 }));
        seen.cameraPosition = camera.position();
        seen.orbitTargetOnScreen = orbit.worldToScreen({ 10, 20, 30 });
        seen.orbitDistance = orbit.distance();
        seen.dtValue = atlas::dt(); seen.nowAtEnd = atlas::now();
        seen.widthValue = atlas::width(); seen.heightValue = atlas::height();
        seen.red = atlas::hsb(0);
        if (seen.draws == 3) seen.gravityAfterAssign = gravity;
    }
    void keyPressed(int key) override { seen.pressed.push_back(key); }
    void keyReleased(int key) override { seen.released.push_back(key); }
    void mouseMoved(glm::vec2 p) override { seen.movePos = p; }
    void mousePressed(glm::vec2 p, int b) override { seen.pressPos = p; seen.pressButton = b; }
    void mouseDragged(glm::vec2 p, int) override { seen.dragPos = p; }
    void mouseScrolled(glm::vec2, float amount) override { seen.scroll = amount; }

    atlas::Camera camera;
    atlas::OrbitCamera orbit;
    atlas::Panel panel{ "probe" };
    float gravity = 9.8f;
};

} // namespace

TEST_CASE(app_runs_setup_once_and_the_requested_frames) {
    CHECK(seen.setups == 1);
    CHECK(seen.updates == 5);
    CHECK(seen.draws == 5 || seen.draws == 4);       // the last frame may close before its draw
}
TEST_CASE(every_shape_text_and_panel_call_reaches_the_engine) {
    // 5 shapes in 2D, 6 in 3D, text, hud and the panel: 14 draw calls per frame.
    CHECK(seen.drawCallsInFrame == 14);
}
TEST_CASE(text_and_hud_keep_the_drawing_color) {
    CHECK(seen.textKeepsColor);
    CHECK(seen.hudKeepsColor);
}
TEST_CASE(push_restores_the_transform) {
    CHECK(seen.stackDepthInsidePush == 1);
    CHECK(seen.stackDepthAfterPush == 0);
    // translate(10, 20) then scale(2): the point (1, 1) goes to (12, 22).
    glm::vec4 p = seen.topInsidePush * glm::vec4(1, 1, 0, 1);
    CHECK_NEAR(p.x, 12, 1e-4); CHECK_NEAR(p.y, 22, 1e-4);
}
TEST_CASE(keys_are_translated_and_tracked) {
    CHECK(seen.pressed.size() == 2 && seen.pressed[0] == atlas::KeyUp && seen.pressed[1] == 'a');
    CHECK(seen.released.size() == 1 && seen.released[0] == atlas::KeyUp);
    CHECK(seen.upHeldAfterPress); CHECK(!seen.upHeldAfterRelease); CHECK(seen.aHeld);
}
TEST_CASE(mouse_events_and_state_arrive) {
    CHECK_NEAR(seen.movePos.x, 5, 0); CHECK_NEAR(seen.movePos.y, 6, 0);
    CHECK_NEAR(seen.pressPos.x, 100, 0); CHECK_NEAR(seen.pressPos.y, 200, 0); CHECK(seen.pressButton == atlas::MouseLeft);
    CHECK_NEAR(seen.dragPos.x, 110, 0);
    CHECK(seen.leftDownAfterPress); CHECK(!seen.leftDownAfterRelease);
    CHECK_NEAR(seen.scroll, 3, 0);
}
TEST_CASE(camera_puts_its_target_at_the_middle_of_the_window) {
    CHECK_NEAR(seen.targetOnScreen.x, seen.widthValue / 2, 0.01);
    CHECK_NEAR(seen.targetOnScreen.y, seen.heightValue / 2, 0.01);
    CHECK(seen.targetOnScreen.z > 0 && seen.targetOnScreen.z < 1);
    CHECK_NEAR(seen.cameraPosition.z, 300, 1e-4);
}
TEST_CASE(camera_screen_to_world_undoes_world_to_screen) {
    CHECK_NEAR(seen.roundTrip.x, 12, 0.05); CHECK_NEAR(seen.roundTrip.y, -7, 0.05); CHECK_NEAR(seen.roundTrip.z, 40, 0.05);
}
TEST_CASE(orbit_camera_looks_at_its_target_from_its_distance) {
    CHECK_NEAR(seen.orbitTargetOnScreen.x, seen.widthValue / 2, 0.05);
    CHECK_NEAR(seen.orbitTargetOnScreen.y, seen.heightValue / 2, 0.05);
    CHECK_NEAR(seen.orbitDistance, 250, 1e-2);
}
TEST_CASE(panel_keeps_a_value_the_lesson_assigns) {
    // The other direction (the user drags the slider, the variable follows) and button clicks need
    // real ofxGui and are checked by hand in the demo.
    CHECK_NEAR(seen.gravityAfterAssign, 4.5, 1e-6);       // the control did not write its old value back
}
TEST_CASE(time_and_window) {
    CHECK(seen.dtValue > 0 && seen.dtValue <= 0.1f);
    CHECK(seen.nowAtEnd > 0);
    CHECK_NEAR(seen.widthValue, 640, 0); CHECK_NEAR(seen.heightValue, 480, 0);
}
TEST_CASE(hsb_hue_zero_is_red) {
    CHECK(seen.red.r == 255 && seen.red.g == 0 && seen.red.b == 0 && seen.red.a == 255);
}

int main() {
    const char* args[] = { "test", "--frames", "5" };
    int code = atlas::run<Probe>({ 640, 480, "probe" }, 3, const_cast<char**>(args));
    if (code != 0) { std::printf("run returned %d\n", code); return 1; }
    return atlas::test::run();
}
