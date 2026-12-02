# 18 keyframes — Day 24

## Before you start
Day 4: a `std::vector` of structs, sorted by time. Day 5: a sprite sheet is a grid, and the frame you want is `frame * 64` along it. Day 22: lerp inside one segment.

## What's new
- A keyframe animation is a vector of `(time, value)` and one `while` that finds the segment; everything else is `mix`.
- Scrubbing the `time` slider is the point: the animation is a function of time, so you can go backward.
- Frame-based animation lives beside it: `frame = (int)(t * fps) % n`, independent of the app's frame rate.

## Try
1. Add a fifth keyframe out of order and watch what breaks; then sort with `std::sort` and a lambda.
2. Replace `mix` with the easeInOut from example 16 on `u`.
3. Load a real sprite sheet PNG from `bin/data` and set its frame size.
