# 38 path_tracer — after Day 26

## Before you start
Example 37: what does a ray hit? Day 26: a tilted surface collects less light.

## What's new
- `igme/paths.h`: follow light backward, from the eye, bouncing in random directions until it finds the lamp. Average many paths for each pixel.
- Soft shadows, dark corners, and color that spills from wall to wall, with no code for any of them.
- Asking the lamp directly at each bounce: the same answer, with far less noise. The unit tests check both.
- One `std::thread` for each core. Each one has its own rows, so they never write to the same place.

## Try
1. Press `a`, and wait for 100 paths. Press `a` again, and compare.
2. Press `[` until there is 1 bounce. What is missing? Look at the ceiling and the side of the ball.
3. Look for red and blue on the ball. Where do they come from?
4. Make the lamp smaller in `ofApp::setup` (`room.lamp = 0.1f`), with `a` on and then off.
