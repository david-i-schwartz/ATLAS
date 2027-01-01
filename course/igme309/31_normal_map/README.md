# 31 normal_map — Day 27

## Before you start
Day 9 and example 08: a frame is three directions, and it takes a local vector to the world. Example 30: light looks only at the normal.

## What's new
- `addTexCoord`: two more numbers for each vertex, which say what part of the picture goes there.
- `ofDisableArbTex()` first. Without it, openFrameworks counts texels, and a picture can't repeat.
- A second picture that stores directions: x, y, and z from -1 to 1, kept as colors from 0 to 1.
- T, B, and N at every pixel: the way u grows, the way v grows, and straight out. Here they come from `dFdx` and `dFdy`, so the mesh needs no extra data.
- Both pictures are made in `makePictures()`. There is no file to load.

## Try
1. Press `[` until the bump is 0, and then `]`. What changes, and what never does? Look at the outline.
2. Press `2`. Find the spot where u is 1 and v is 0. Press `s`, and find it on the ball.
3. Take `* 2.0 - 1.0` out of the shader. Which way do all of the normals lean?
4. Change `makePictures()` so that it makes round studs and not bricks.
