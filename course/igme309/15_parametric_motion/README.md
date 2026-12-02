# 15 parametric_motion — Day 19 (the midterm's wheel)

## Before you start
Day 10 and 16: `cos` and `sin` on the unit circle; radians. Day 2: `ofGetElapsedTimef()` is `t`.

## What's new
- Nothing is accumulated: `position(t)` is a pure function, so the motion is identical at any frame rate and you can scrub `t` backward.
- Circle `(r cos t, r sin t)`; Lissajous `(A sin 3t, B sin 2t)`; spiral is a circle whose radius grows with `t`.
- The wheel of doom is eight copies of one function with a phase shift of `2π/8`.

## Try
1. Make the Lissajous 5:4 and then 1:1. What shape is 1:1 with a phase shift of π/2?
2. Give the wheel 12 dots and make the pulse chase the other way.
3. Draw the circle mode with `igme::now() * 0.25` instead of `t` and explain why `trail` gets denser.
