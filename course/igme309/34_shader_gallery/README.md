# 34 shader_gallery — after Day 27

## Before you start
Examples 29 and 30: what a fragment shader gets, and what it gives back.

## What's new
- `floor` and `fract` cut the plane into cells, so one formula draws every dot.
- Random numbers that stay put, and noise: smooth between the corners of a grid, in layers.
- Shapes from distance: a shader that follows a ray through a scene with no triangles (John Hart's sphere tracing, 1996).
- Rounding the light to a few steps, and `discard`.

## Try
1. Make the dots larger than their cells. Why do they get cut off flat?
2. On the island, press `[` and `]`. Which one is dunes, and which one is gravel?
3. In `MELTED`, change the last line of `scene` to `return max(box, -ball);`. What is left?
4. Make the ring burn by itself: replace `knob` with a wave of `time`.
