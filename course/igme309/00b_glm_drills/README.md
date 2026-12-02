# 00b glm_drills — Days 7–9

## Before you start
Day 4: `glm::vec2` is two floats. Mode 1 is day 7, mode 2 is day 8, mode 3 is day 9; patch kits *Vectors* and *Dot, cross and frames*.

## What's new
- Mode 1: a vector is a difference of points; `length` is Pythagoras; `normalize` keeps the direction. `pos += normalize(v) * speed * dt` is the chase, and most of week 10's physics.
- Mode 2: `dot` of two unit vectors is the cosine of the angle (front/behind, the 30° cone); the 2D cross is a signed area (left/right). Note that screen y points down, so "right" flips.
- Mode 3: a frame is an origin plus a basis. Two dot products express the mouse in the turtle's frame; a linear combination brings it back. That is the inverse transform, before any matrix exists.

## Try
1. Mode 1: stop the chaser 40 px short and make it slow down as it approaches (scale speed by `length / 100`).
2. Mode 2: draw the projection of `b` onto `a` as a third arrow.
3. Mode 3: move the turtle's origin with WASD and check that `back` still lands on the mouse.
