# 22 aabb_sat — Days 34–36

## Before you start
Day 8: the dot product projects a point onto an axis; the sign of the 2D cross says which side of a line a point is on. Day 7: length. Day 9: a rotated box's corners come from its own frame.

## What's new
- Modes 1–3 are the cheap tests: distance, two 1D overlaps, and clamp-then-distance.
- Mode 4: two segments cross when each one's endpoints fall on opposite sides of the other; "side" is the sign of a cross product.
- Mode 5: the separating axis theorem. Candidate axes are the edge normals; project both shapes with dot products; one gap means no hit; the smallest overlap is the minimum translation vector, drawn in yellow and used to push the box out.

## Try
1. In mode 2, rotate with `r` and confirm nothing changes; switch to mode 5 and rotate again.
2. Add a triangle to mode 5. The SAT code should not change.
3. Day 36: fire a small box across the big one at 2000 px/s with a 30 Hz step and watch it tunnel; fix it with substeps, then with a swept test.
