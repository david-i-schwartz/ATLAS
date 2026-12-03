# Graphics core: API draft, from the IGME 309 examples

Scope decided by Dave on 2026-12-01 (recorded in `CLAUDE.md`): the smallest core, which is the first table below plus cameras, scene nodes, depth, a few GUI widgets and events from the third table; meshes, lights, images and fonts stay openFrameworks-only for now. The core exposes glm types directly. The proposed signatures are now in [`include/atlas/core.h`](include/atlas/core.h) (2026-12-03), implemented over openFrameworks in `core/of/`; see [`README.md`](README.md). This page stays as the record of how the scope was chosen.

The 29 IGME 309 examples in `course/igme309/` all draw through one header, `course/igme309/igme/draw.h` (namespace `igme`, about 120 lines over openFrameworks). This page records what that header offers, which examples get by on it alone, and what the rest still reach into openFrameworks for. The second list is the real question: what the core must add before concept lessons can be written against it with no `ofMain.h` in sight.

## What `draw.h` already provides

| Group | Calls |
|---|---|
| Time | `dt()` (seconds since last frame, clamped to 0.1), `now()` |
| Window and input | `width()`, `height()`, `center()`, `mouse()` |
| Colour and style | `background(gray)`, `color(r,g,b,a)`, `color(ofColor)`, `hsb(h,s,b,a)`, `fill(bool)`, `lineWidth(w)` |
| 2D shapes | `circle`, `rect`, `line`, `triangle`, `arrow` (vec2 and float overloads) |
| 3D shapes | `box`, `sphere`, `line`, `arrow` (vec3), `axes(size)`, `grid(step, steps)` |
| Transform stack | `Push` (RAII push/pop), `translate`, `rotateDeg`, `rotateDeg(deg, axis)`, `scale`, `mult(mat4)` |
| Text | `text(s, x, y)`, `hud(extra)` (fps, dt and a message, top-left) |
| Formatting | `fmt(float)`, `fmt(vec2)`, `fmt(vec3)`, `fmt(mat4)` |

Keyboard and mouse events arrive through the app's own `keyPressed` / `mousePressed` callbacks (openFrameworks' `ofBaseApp`), not through `draw.h`. A core would need its own equivalent: an app base class or an event queue.

## Examples that use nothing beyond `draw.h`

These are the concept examples, and they are the proof that the small API is enough for physics, math and collision: 00b (vectors, dot, cross, frames), a1 (A*), 14 (fixed timestep), 15 (parametric motion), 19 (integrators), 20 (springs), 21 (collision response), 22 (SAT), 25 (input and selection). Examples 13, 23 and 28 add only a frame-rate query, a rectangle type and bitmap text.

## What the other examples still call openFrameworks for

Ordered by how many examples need it. Each row is a candidate addition to the core.

| Need | OF calls used | Examples | Suggested core call |
|---|---|---|---|
| Depth test on and off around 3D drawing | `ofEnableDepthTest`, `ofDisableDepthTest` | 04, 05, 06, 08, 09, 10, 12, 17, 24, 27 | fold into `camera.begin()` / `camera.end()` |
| An orbit camera | `ofEasyCam` (orbit, zoom, pan, `setDistance`) | 04, 05, 06, 08, 10, 12, 17, 24, 27 | `igme::OrbitCamera` |
| A plain camera with explicit frame and projection | `ofCamera` (`setPosition`, `lookAt`, `setFov`, near/far, `getModelViewMatrix`, `getProjectionMatrix`, `worldToScreen`, `screenToWorld`) | 09, 11, 12 | `igme::Camera` |
| A scene node with a parent | `ofNode` (`setParent`, `setPosition`, `setOrientation`, `getGlobalPosition`, `transformGL`) | 08, 17 | `igme::Node` |
| Sliders, toggles, buttons | `ofxGui`, `ofParameter`, `ofxPanel`, `ofxButton` | 16, 18, 24, 26 | `igme::gui` (a handful of widgets) or keep ofxGui on the OF engine only |
| Meshes from vertex and index arrays | `ofMesh`, `ofVboMesh` | 05, 06 | `igme::Mesh` (these two examples are graphics-path material; they may not need the core at all) |
| Lights and 3D primitives beyond box and sphere | `ofLight`, `ofConePrimitive`, `ofCylinderPrimitive`, `ofPlanePrimitive`, `ofIcoSpherePrimitive` | 04 | `cone`, `cylinder`, `plane`, `light(pos)` |
| Pixel arrays and textures | `ofPixels`, `ofTexture`, `ofImage` | 03, 18 | `igme::Image` (set pixels, draw, draw a sub-rectangle) |
| Vector paths | `ofPolyline`, `ofPath` | 02 | `igme::Polyline`; `ofPath` could stay OF-only |
| Real text | `ofTrueTypeFont` | 26 | `font(size)`, `text(s, x, y, size)` |
| Odds and ends | `ofSetVerticalSync`, `ofGetFrameRate`, `ofSetEscapeQuitsApp`, `ofExit`, clipboard and file output, `ofGetCurrentMatrix`, `ofRectangle` | 00, 06, 13, 26, 27 | `targetFps`, `vsync`, `quit()`, `clipboard()`, `saveText()`, `currentMatrix()`, a `Rect` type |

## The two questions, answered (Dave, 2026-12-01)

1. How much is the core? The smallest: the first table plus the first five rows of the third (cameras, nodes, depth, GUI, events). Meshes, lights, images and fonts stay OF-only until the Vulkan core needs them.
2. glm types are exposed directly, as `draw.h` does.

## How this was produced

Source: `course/igme309/*/src/ofApp.cpp` and `ofApp.h`, scanned for `of*` and `ofx*` identifiers, with `ofApp`, `ofBaseApp`, `ofColor`, `ofToString`, `ofRandom`, `ofClamp`, `ofMap`, `ofLerp`, `ofSetWindowTitle`, `ofSetFrameRate` and `ofGetElapsedTimef` excluded as trivial. Date: 2026-12-01.
