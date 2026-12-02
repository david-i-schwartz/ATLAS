# webgpu_triangle — Day 27 (the under-the-hood day)

This one is deliberately **not** an OF project and has no code in this repo: the point of the lecture is to put a modern graphics API's triangle (device, queue, pipeline, buffers, a shader in WGSL) next to `ofDrawTriangle` and count the lines.

Build it from the "Learn WebGPU for C++" tutorial (Élie Michel; search for `eliemichel LearnWebGPU`), chapter "Hello Triangle", with the `webgpu-distribution` CMake package it provides (wgpu-native or Dawn). Keep the tutorial's project as-is in a sibling folder; do not merge it into the OF solution.

What to show in class, in order: the window and device (what OF's `ofCreateWindow` hides), the pipeline and WGSL shader (what the fixed-function and default shaders hide), the vertex buffer (example 06's VBO, seen from below), and finally the draw call. No assignment depends on it.
