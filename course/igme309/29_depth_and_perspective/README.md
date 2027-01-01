# 29 depth_and_perspective — Day 25

## Before you start
Day 15: dividing by distance makes far things small, and it squeezes depth too. Example 05: a mesh is a list of corners and a list of triangles. Example 11: the same numbers, worked out by hand.

## What's new
- Two small shaders. The vertex shader says where a corner lands, and the fragment shader says what color a pixel gets. `igme/shaders.h` builds them.
- `out` in one shader and `in` in the other: the card blends the corners' values for each pixel, and takes distance into account. `noperspective` turns that off, so you can see what it does.
- The depth buffer: one number for each pixel. It follows 1/z, so most of its steps are used up close to the eye.

## Try
1. Press `p`. The floor is two triangles. Where do you see the line between them, and why there?
2. Look at the two sheets, and press `1`, `2`, and `3`. Compare one step of depth with the gap between the sheets.
3. Press `d`. Why is nearly everything white?
4. Draw the orange sheet before the blue one. Who wins a tie now?
