# IGME 309 examples (openFrameworks 0.12.1, VS 2022)

One folder per concept, numbered in course order (25 and 26 were added later for input and UI and belong to week 8). Every example draws through one header, `igme/draw.h`, and every README has the same three headings: **Before you start** (the day and patch kit it leans on), **What's new**, **Try**.

Status: all 41 examples build with real openFrameworks 0.12.1, on Linux and on Windows (Visual Studio 2022 and 2026, projects made by the Project Generator). On Linux each one was run and looked at, with its keys and mouse. The 31 unit tests in `tests/` pass on both. In CI every example also compiles with g++ under AddressSanitizer/UBSan against `tools/ofstub` (a stand-in for the OF API) and survives a 200-frame key-and-mouse fuzz. Not done yet: a run on a Windows PC with a graphics card, and the windowed capture run below.

What the first real build found, and what changed:

- Example 27 did not compile (`ofBuffer` has no constructor from a string), and the stub allowed it. The unit tests crashed: `ofRandom` and `ofCamera` need openFrameworks to be set up first. On Windows they did not build either: `far` is a macro there, and the Project Generator expects every project to have a `src/ofApp.cpp`.
- `ofPopStyle()` in 0.12.1 brings the drawing color back wrong (usually black), and `ofDrawBitmapStringHighlight` uses it, so whatever was drawn after a label could turn black. `igme::text` puts the color back. If you call `ofPopStyle()` yourself, set the color again after it.
- In 16, 18, and 24 the settings panel was under the text. In 17 the labels never showed. In 20 the chain hung below the window. In 28 the shape left the window at `n` = 2.
- In 08, 10, 12, 17, 24, and 27 the camera started level with the ground, so the grid was one line. It now starts above it.
- In 10, fly mode jumped at the start of a drag, and the text had the mouse buttons wrong.
- In 03 and 22 the big circles had visible corners. In 21, 22, and 26 some text ran past the edge of the window.

Examples 29 to 38 are about how pictures are made. 29 to 36 use shaders, which are small programs for the graphics card, written in GLSL inside `ofApp.cpp`. They go through `ofShader`, `ofFbo`, and `ofVboMesh`, and make no OpenGL calls of their own. 37 and 38 follow rays on the CPU. So far the shaders have only run on Linux with no graphics card (Mesa's software OpenGL), and the next place to try them is a Windows PC with a real one.

## Setup
1. Install openFrameworks 0.12.1 for Visual Studio (`of_v0.12.1_vs_release`) and Visual Studio 2022 with the Desktop C++ workload. Visual Studio 2026 works too: the projects ask for 2022's compiler (v143), so right-click the solution, choose **Retarget solution**, and pick v145.
2. Copy this folder to `of_v0.12.1_vs_release/apps/igme309/` (the example folders must sit two levels below the OF root).
3. The `igme/*.h` headers are copied into every example's `src/` by `tools/sync_igme.sh` (run it after editing a header); each project only compiles its own `src/`.
4. Open the Project Generator, choose **Import**, pick an example folder, click **Update**, then **Open in IDE**. Examples with an `addons.make` file (16, 18, 24, 26) pick up `ofxGui` automatically.
5. Build and run. Every example prints its controls in the top-left HUD.

## Index
| # | Folder | Day | Concept |
| --- | --- | --- | --- |
| 00 | 00_app_skeleton | 1 | setup/update/draw, members vs locals, dt |
| 00b | 00b_glm_drills | 7–9 | vectors as arrows, dot and cross, a frame before matrices |
| A1 | a1_grid_starter | 6 | A* on a grid, parents as indices, Dijkstra by switching the heuristic off |
| 01 | 01_shapes_2d | 3 | 2D primitives, fill/outline, RGB and HSB |
| 02 | 02_polyline_path | 4 | ofPolyline as a vector of points, ofPath |
| 03 | 03_pixels_raster | 5 | an image is an array; raster vs vector |
| 04 | 04_primitives_3d | 13, 26 | 3D primitives, a Shape base class, unique_ptr scene, lights |
| 05 | 05_mesh_triangles | 14 | ofMesh: vertex array + index array |
| 06 | 06_vbo_mesh | 14, 25 | ofVboMesh vs ofMesh, measured |
| 07 | 07_transform_stack | 10–11 | push/pop vs one matrix T R T⁻¹ |
| 08 | 08_node_hierarchy | 12 | ofNode, local vs global |
| 09 | 09_camera_basics | 15 | ofCamera; view = inverse of the camera frame |
| 10 | 10_easycam_orbit | 15 | ofEasyCam orbit; fly mode |
| 11 | 11_mvp_by_hand | 15 | P V M and the perspective divide on the CPU; pseudodepth |
| 12 | 12_screen_to_world | 16 | picking and dragging in 3D |
| 13 | 13_dt_vs_frame | 19 | per-frame vs per-second motion |
| 14 | 14_fixed_timestep | 20 | accumulator loop, render interpolation |
| 15 | 15_parametric_motion | 19 | x(t), y(t); the wheel of doom |
| 16 | 16_easing_lerp | 22 | lerp, easing, lambdas, ofxGui |
| 17 | 17_quat_slerp | 18, 22 | quaternions, slerp, gimbal lock live |
| 18 | 18_keyframes | 24 | keyframes scrubbed by a slider; sprite sheet |
| 19 | 19_integrators | 28–29 | Euler, semi-implicit, Verlet, RK4; energy drift |
| 20 | 20_springs | 30 | Hooke, damping, chain, force-directed graph |
| 21 | 21_collision_response | 31 | impulse, restitution, momentum readout |
| 22 | 22_aabb_sat | 34–36 | circle, AABB, clamp, segments, SAT + MTV |
| 23 | 23_broadphase | 37–39 | brute force vs grid vs quadtree, with counters |
| 24 | 24_curves | 40–41 | de Casteljau, Catmull-Rom, B-spline, Bezier patch |
| 25 | 25_input_select | 23 | key-state set, events vs polling, click and Tab selection |
| 26 | 26_ui_menus | 24 | screens as a state machine, menu, fonts, ofxGui |
| 27 | 27_matrix_inspector | 10–11, 15 | T, R, S, M = T·R·S to three decimals; read back from OF's stack; M·p three ways; Octave script export |
| 28 | 28_mult_vs_add | 10–11 | the same transform as vector arithmetic and as a matrix; compose by multiplying; decompose back; the T + T pitfall |
| 29 | 29_depth_and_perspective | 25 | first shaders; perspective-correct blending; the depth buffer and z-fighting |
| 30 | 30_light_vertex_pixel | 26 | the same light per triangle, per vertex, and per pixel |
| 31 | 31_normal_map | 27 | UVs, a texture, a normal map, and T, B, N at each pixel |
| 32 | 32_mipmaps | 27 | four ways to read a texture; which mipmap, as a color |
| 33 | 33_pbr_material | after 26 | base color, metalness, roughness; D, G, F; tone mapping, sRGB |
| 34 | 34_shader_gallery | after 27 | dots, noise, shapes from distance, cartoon, burning |
| 35 | 35_shadow_map | after 26 | draw from the light into an ofFbo; bias; soft edge |
| 36 | 36_many_copies | after 25 | instancing: one box, up to 40,000 copies |
| 37 | 37_ray_tree | after 39 | rays, balls, and a tree of boxes (BVH) |
| 38 | 38_path_tracer | after 26 | a path tracer on the CPU, with threads |
| — | webgpu_triangle | 27 | README only: the under-the-hood day |

## Testing
Four layers, cheapest first.

1. **Stub build, no OF needed** (`tools/check_stub.sh`, Linux/macOS/WSL with g++): compiles every example against `tools/ofstub/` with `-fsanitize=address,undefined`, then runs it headlessly for 200 frames while sending every key and a scripted mouse gesture. Catches type errors, out-of-bounds indexing, use-after-resize, undefined shifts. Run `tools/check_stub.sh 23_broadphase` for one example. The stub is *not* OF: it is the slice of the API the examples use, with real matrix math and no-op drawing. When the real build disagrees, fix the stub.
2. **Unit tests** (`tests/`, a headless OF project, or `g++ -Itools/ofstub -Itests/src tests/src/*.cpp` with the stub): 31 cases on the shared headers `igme/transform2d.h`, `integrators.h`, `sat.h`, `quadtree.h`, `curves.h`, `astar.h`, `shapes.h`, `rays.h`, and `paths.h`, which examples 19, 22, 23, 24, 27, 28, 29 to 38, and a1 use. Vector form = matrix form, decompose round-trips, SAT = geometric reference, grid = quadtree = brute force, de Casteljau = Bernstein, Verlet and RK4 reproduce ½gt², A* = Manhattan distance, the ray tree = asking every ball, and the path tracer = two answers known by formula (a closed glowing room, and a square lamp over a floor).
3. **Shader check** (`tools/check_shaders.sh`, Linux with `glslang-tools`): compiles and links the 14 shader programs of examples 29 to 36 with the Khronos reference compiler. It can tell that a shader is legal GLSL 1.50, and not that its picture is right. The stub build also stops if the C++ sets a uniform that its shaders don't have.
4. **Capture and compare** (`tools/capture_all.ps1`, Windows, after building in VS 2022): runs each exe with `--frames 90 --keys ... --capture name.png` (see `igme/harness.h`), collects the PNGs into `tests/captures/`, and `tools/compare_frames.py` diffs them against `tests/baseline/` with the per-example tolerance from `tools/manifest.txt`. First run writes the baselines; later runs catch regressions; `-Accept` rewrites them on purpose. The harness seeds `ofRandom` so layouts repeat; time-driven examples get a looser tolerance.

## Conventions
- `igme::dt()` is clamped to 0.1 s so a dragged window cannot teleport objects.
- 3D examples enable the depth test inside `cam.begin()/end()` and disable it before drawing the HUD.
- Never redeclare `mouseX`/`mouseY`: `ofBaseApp` already has them.
- Every `main.cpp` is `tools/main_template.cpp` (or, for 29 to 36, `tools/main_shader_template.cpp`, which also asks for OpenGL 3.2): it wraps the app in `igme::Harness` only when test flags are present, so a normal double-click run is unchanged.
