# 07 transform_stack — Days 10–11

## Before you start
Day 9: the turtle's frame, an origin plus two axes. Day 10: a matrix's columns are where the basis lands. Day 11: composition is multiplication, and `T * R` is not `R * T`.

## What's new
- `ofPushMatrix` / `ofPopMatrix` through `igme::Push`: the current matrix is saved and restored at the closing brace, so a transform can never leak into the next drawing.
- Rotate about a point = translate the point to the origin, rotate, translate back. Orange does it with three calls; cyan builds the same `M = T * R * T⁻¹` with glm and draws through `ofMultMatrix`. They coincide.
- Red is `R` alone: rotation always happens about the origin, which in 2D OF is the window's top-left corner.

## Try
1. Swap the two translates in A. What point does the box rotate about now?
2. Replace `T * R * Ti` with `Ti * R * T` and explain the result with the "read right to left" rule.
3. Add a scale of 1.5 about the pivot without moving it.
