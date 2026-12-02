# 00 app_skeleton — Day 1

## Before you start
Nothing: this is day 1. Open `src/ofApp.h` and `src/ofApp.cpp` side by side. The header *declares* the class; the .cpp *defines* each function. `main.cpp` only opens the window.

## What's new
- `setup()` runs once; `update()` then `draw()` run every frame, in that order.
- `x` and `speed` are **members**: they survive from frame to frame. A variable declared inside `draw()` would be born and die every frame.
- `igme::dt()` is the time since the last frame. Multiplying speed by it is what makes motion independent of frame rate (day 19 makes this the whole lesson).

## Try
1. Change the background color and the window title; run it.
2. Press `f`: the circle crosses the screen in the same time at 30 and 60 fps. Replace `speed * igme::dt()` with `2` and press `f` again.
3. Move the line `float x = 0;` from the header into `draw()`. Why does the circle stop?
