# ATLAS: rules for Claude Code sessions

Read this before doing anything in this repository.

## What this repo is

ATLAS is the rebuild of RIT IGM's game programming tutorials into one connected library of C++ examples with a skill tree. A separate browser app, [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) (HTML and JavaScript), teaches the game physics topics; the examples here show the same ideas in C++. The owner and reviewer is Dave (David I. Schwartz). The original material is about 720 repositories in `github.com/IGME-RIT`, indexed by two Google Docs:

- Main index: https://docs.google.com/document/d/1EKs9Ygo_ZQgcp35BbByWP6Qgha-rw2FpL-B5Bq4IchM/edit
- Physics Extras: https://docs.google.com/document/d/1nEZmMIvhlc_5_-0gXTH4BelhzFEg4vB3fk_TF0OucUc/edit

## Decisions already made

Do not reopen these without Dave.

- This repository is the home of the rebuild.
- The browser teaches, and C++ shows the code (Dave, 2026-12-23). Game physics tutorials live in the browser app, and ATLAS holds matching C++ examples. So a concept lesson on physics, math or collision is now an example: code, tests and a short README, not a full lesson page. Everything else (data structures, AI, the graphics path and the C++ language lessons) was not part of this decision and stays as planned.
- The physics topics do not need the Vulkan core (Dave, 2026-12-23). Do not hold an example for it. The core's two-engine design stays.
- Nothing from the original material is dropped for now.
- Concept lessons (physics, math, collision, data structures, AI) draw only through the graphics core. They never include or call OpenGL, Vulkan or openFrameworks directly.
- The graphics core is one small API with two engines underneath: openFrameworks and a separate Vulkan core that lives in this repo.
- openFrameworks is used as released. Do not fork it, patch it or write a renderer inside it. It wraps OpenGL, and that is accepted.
- OpenGL is not taught and not called by any lesson. Graphics topics are taught on the graphics path, in Vulkan. One exception (Dave, 2027-01-01): the IGME 309 examples (`course/igme309/`) may use OpenGL shaders (GLSL) through openFrameworks, with `ofShader` and `ofFbo`, because openFrameworks is what the course uses. Other lessons still may not.
- The graphics core is the smallest one (Dave, 2026-12-01): shapes, colour and style, time, window and input, the transform stack, cameras, scene nodes, depth, a few GUI widgets, and keyboard and mouse events. Meshes, lights, images and fonts stay on the openFrameworks engine only until the Vulkan core needs them. `core/API-DRAFT.md` lists the calls.
- The core exposes glm types directly (`glm::vec2`, `glm::vec3`, `glm::mat4`, `glm::quat`); it does not wrap them (Dave, 2026-12-01).
- Lessons and the graphics core build with CMake. Visual Studio solutions are generated from CMake, not kept in the repository (Dave, 2026-12-02, taking Claude's recommendation: it is the one setup that also builds in CI on Linux). `course/igme309` is the exception: its examples keep using the openFrameworks Project Generator, as the course does.
- The openFrameworks engine is linked through openFrameworks' own CMake files (`of_add_app`), which were added on 2026-10-30 and are in the nightly packages but not in 0.12.1. ATLAS lessons use a nightly package until 0.12.2 is released, then pin to 0.12.2 (Dave, 2026-12-03). `course/igme309` stays on 0.12.1. Do not write a separate CMake build of openFrameworks.

## Not decided yet

Ask Dave. Do not assume an answer.

- The exact signatures of the core's calls (the scope is decided; see above). `core/include/atlas/core.h` is the proposal; Dave has not gone through it call by call, and no real openFrameworks build has checked it.
- Compilers and platforms (so far: Visual Studio 2022 on Windows for the course, g++ on Linux in CI).
- The lesson data file format (YAML is proposed in `tree/README.md`).
- How a browser scene and its C++ examples are linked. Proposed: through the ids in `tree/`, with one shared file of test cases that both sides pass.
- Whether other lessons also build for the browser. The physics, math and collision examples don't need to, because the browser app covers those topics.

## Sources

- The IGME-RIT organization is a read-only archive. Never push to it, and never rename, archive or delete anything there.
- When a topic has several copies, start from the copy the index links to. For physics that is usually the 2019 repo whose name ends in `-VisualStudio`.
- The originals carry their libraries and build output in the repo. Do not copy those in. Only source, shaders and assets a lesson needs belong here.

## How to work

- One lesson per session and per pull request.
- Lesson work goes on a branch and into a pull request for Dave. Do not push lesson work to `main`.
- Do not merge your own pull request, with one exception (Dave, 2026-12-26): a pull request that changes only the IGME 309 examples (`course/igme309/`) or the physics library (`physics/`), with their own test workflows and README lines, may be merged once its checks pass. Tell Dave each time. Everything else waits for Dave.
- Port the idea, not the boilerplate. An original example is one large `main.cpp` that mixes window, shader and draw code with the idea being taught. The rebuilt lesson keeps the idea in plain C++ and draws through the graphics core.
- Keep the credits. Copy the original authors' names from the source header into the lesson, keep the GPL notice, and list the original repositories the lesson came from.
- When you find a bug in an original, fix it and record it in the lesson's notes: what was wrong and what you changed.
- Check physics and math against the original code or a reference, and name the reference. Do not state formulas from memory alone.
- Say what you ran. If something could not be built or tested in the session, say so in the pull request. Never describe a lesson as working unless you ran it.

## A lesson is done when

1. It builds.
2. Its tests pass, and the tests check the idea (for example, a collision test's known hit and miss cases), not only that the program starts.
3. For a physics, math or collision example, a short README says what it shows, how to build it and what to try; the browser app explains the idea. For any other lesson, its page explains the idea in plain language, with terms defined on first use.
4. Its data file in `tree/` is filled in: what it requires, what it teaches, its sources and its status.
5. The pull request lists what was ported, what was fixed and what was not verified.
