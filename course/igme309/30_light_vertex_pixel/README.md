# 30 light_vertex_pixel — Day 26

## Before you start
Day 8: the dot product tells you how much two directions agree. Day 25: a vertex shader runs once for each corner, and a fragment shader runs once for each pixel.

## What's new
- One `light` function, pasted into both shaders. The keys choose where it runs: once per triangle, per vertex, or per pixel.
- Body light and a shine, from Bui Tuong Phong's recipe of 1975. `reflect` gives the direction in which a mirror would send the light.
- Normals: `igme/shapes.h` stores one at every vertex, and the card blends them across each triangle.

## Try
1. Press `2` and orbit slowly. Watch the shine. Then press `3`.
2. Stay with `2`, and press `+` until it looks as good as `3`. How many vertices did that take?
3. In the fragment shader, delete the `normalize` in `vec3 n = normalize(N);` and the one inside `light`. Where does it get dimmer?
4. Press `n`, and say which way is red, which is green, and which is blue.
