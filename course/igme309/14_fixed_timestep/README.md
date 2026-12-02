# 14 fixed_timestep — Day 20

## Before you start
Day 19: `dt` varies from frame to frame. Day 20's picture: velocity is the derivative of position, so a step of size h is an approximation, and physics gets more predictable when h never changes.

## What's new
- The accumulator pattern: add the frame's `dt`, then take as many fixed steps of `h` as fit, keep the remainder.
- `prev` and `cur` are the last two physics states; `alpha = acc / h` says how far between them the current frame falls, and `ofLerp` draws there. Press `i` at 10 Hz to see what happens without it.
- Week 10's integrators all assume this loop.

## Try
1. Set the rate to 5 Hz and watch the ball sink into the floor between steps. Why does a smaller `h` fix tunneling?
2. Cap the `while` at 5 steps per frame and explain the "spiral of death" it prevents.
3. Replace `ofLerp` on `y` with interpolation of the whole `State` (write `operator*` and `operator+`, day 11).
