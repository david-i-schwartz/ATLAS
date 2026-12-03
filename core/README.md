# Graphics core

One small API that every concept lesson draws through, so a lesson on collision or integration contains no graphics API code.

**Status (2026-12-03): first version, not yet built with real openFrameworks.** The API and the openFrameworks engine are written. They compile and pass their tests against this repo's openFrameworks API stub, on Linux, in CI. Nobody has built them with openFrameworks itself or seen the demo on screen. The signatures are a proposal until Dave has reviewed them.

## The idea

A lesson asks for simple things: open a window, draw a sphere here in this colour, move the camera, read a key, step time. The graphics core provides those calls and nothing lower-level.

Two engines sit underneath and provide the same calls:

| Engine | Folder | Status |
|---|---|---|
| openFrameworks | `core/of/` | Written; checked against the stub only. openFrameworks is used as released, not modified. |
| Vulkan core | `core/vulkan/` | Not started. A separate small engine built in this repo, starting from the ATLAS Vulkan tutorials. |

A lesson written against the core runs on either engine without changes.

## What is here

| Path | What it is |
|---|---|
| `include/atlas/core.h` | **The API.** The one header a lesson includes. No engine types appear in it. |
| `include/atlas/glm.h` | The glm headers, included with the same settings openFrameworks uses. |
| `include/atlas/test.h` | A small unit-test framework for lessons (`TEST_CASE`, `CHECK`, `CHECK_NEAR`). |
| `src/fmt.cpp` | Numbers as strings. Shared by both engines. |
| `of/atlas_of.cpp` | The openFrameworks engine: each call forwarded to the openFrameworks call that does it. The only file that includes openFrameworks. |
| `of/stubcheck/` | Two glm shim headers used only by the check build. |
| `demo/` | One app that uses every group of calls. Build this first against a new openFrameworks package. |
| `tests/` | `test_node.cpp` (scene node math and formatting, 8 cases) and `test_engine_stub.cpp` (the engine run headless on the stub, 11 cases). |
| `API-DRAFT.md` | How the scope was chosen, from what the IGME 309 examples use. |

## The calls

All in namespace `atlas`. `core.h` has the full signatures and a comment on each.

| Group | Calls |
|---|---|
| The app | `App` (override `setup`, `update`, `draw`, `keyPressed`, `keyReleased`, `mouseMoved`, `mousePressed`, `mouseDragged`, `mouseReleased`, `mouseScrolled`), `run<MyApp>(settings, argc, argv)`, `quit()` |
| Time | `dt()`, `now()`, `fps()` |
| Window and input | `width()`, `height()`, `center()`, `mouse()`, `mouseDown(button)`, `keyDown(key)`, `title(text)`; `Key...` and `Mouse...` constants |
| Colour and style | `Color`, `hsb()`, `background()`, `color()`, `fill()`, `lineWidth()` |
| 2D shapes | `circle`, `rect`, `line`, `triangle`, `arrow` |
| 3D shapes | `box`, `sphere`, `line`, `arrow`, `axes`, `grid` |
| Transform stack | `Push`, `translate`, `rotateDeg`, `scale`, `mult` |
| Depth | `depthTest(on)`; cameras turn it on and off themselves |
| Cameras | `Camera` (placed by the lesson), `OrbitCamera` (drag to orbit); both have `begin`, `end`, `view`, `projection`, `worldToScreen`, `screenToWorld` |
| Scene nodes | `Node` (position, orientation, scale, parent; `localMatrix`, `worldMatrix`, `worldPosition`) |
| GUI widgets | `Panel` with `slider` (float or int), `toggle`, `button`, bound to the lesson's own variables |
| Text | `text`, `hud`, `fmt` |

A whole lesson program looks like this:

```cpp
#include "atlas/core.h"

class Bounce : public atlas::App {
    glm::vec2 pos{ 100, 100 }, vel{ 200, 150 };
    void update() override { pos += vel * atlas::dt(); }
    void draw() override   { atlas::background(20); atlas::circle(pos, 12); atlas::hud(); }
};

int main(int argc, char** argv) { return atlas::run<Bounce>({}, argc, argv); }
```

## Building

The build is CMake (see the root `CMakeLists.txt`). There are two ways to build.

### With openFrameworks: a real window

openFrameworks 0.12.1 has no CMake support. openFrameworks added its own CMake build on 2026-10-30; it is in the nightly packages and planned for 0.12.2. ATLAS uses a nightly package until 0.12.2 is released (Dave, 2026-12-03). The IGME 309 course is separate and stays on 0.12.1.

**This path has not been run.** It was written from openFrameworks' CMake guide and the pull request that added it, without a machine that has openFrameworks. Expect the first build to need fixes; please send the error text back.

On Windows with Visual Studio 2022 and CMake 3.22 or newer:

1. From https://openframeworks.cc/download/ get the Windows, Visual Studio 2022 **nightly** package (not 0.12.1) and unzip it, for example to `C:\of-nightly`. Use a different folder from the course's 0.12.1.
2. Open "x64 Native Tools Command Prompt for VS 2022" and `cd` to this repository.
3. Run `cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DOF_ROOT=C:/of-nightly`
4. Run `cmake --build build --config Release --target atlas_core_demo` (the first build also compiles openFrameworks, which takes several minutes).
5. Run `core\demo\bin\atlas_core_demo.exe`. The top of `core/demo/src/main.cpp` says what you should see.

`build/` and `bin/` are ignored by git. Nothing inside the openFrameworks folder is edited by ATLAS; openFrameworks' own build may save its compiled library there.

### Without openFrameworks: the check build

This compiles `core/of/` against the openFrameworks API stub from the course (`course/igme309/tools/ofstub`) and runs the tests and the demo headless. It needs only CMake and a C++17 compiler, and it is what CI runs (workflow "Graphics core"). It opens no window and proves nothing about real openFrameworks.

```
cmake -S . -B build-check -DATLAS_ENGINE=stub -DATLAS_SANITIZE=ON
cmake --build build-check
ctest --test-dir build-check --output-on-failure
```

## Using the core from a lesson's CMake file

```cmake
atlas_add_app(my_lesson SOURCES src/main.cpp src/physics.cpp)
```

## Sources checked

- openFrameworks' CMake guide: https://openframeworks.cc/setup/cmake/ (read 2026-12-03). It says the 0.12.1 packages use their existing IDE projects and makefiles, and that CMake support is being prepared for 0.12.2.
- The pull request that added it: https://github.com/openframeworks/openFrameworks/pull/8586 (merged 2026-10-30): `of_add_app(<name> [SOURCES ...] [ADDONS ...] [PROJECT_DIR ...])`, included from `libs/openFrameworksCompiled/project/CMake/openFrameworks.cmake`.
- The glm settings in `include/atlas/glm.h` are the two macros `libs/openFrameworks/math/ofVectorMath.h` defines on openFrameworks' master branch.
- Older community CMake projects for openFrameworks (ofnode/of, ofxCMake) target 0.9.8 and were not used.

## Not here

How the core works inside (buffers, shaders, pipelines, lighting) is taught on the graphics path, under `lessons/graphics/`.
