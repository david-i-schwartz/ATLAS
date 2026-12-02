# 24 curves — Days 40–41

## Before you start
Day 22: `glm::mix` is lerp. Day 38: recursion; de Casteljau is "lerp the neighbors, then do it again on the result". Day 20: a derivative is a tangent, which is what continuity is about.

## What's new
- Mode 1: a cubic Bezier is three lerps, then two, then one; the scaffold draws every level at `t`. The curve stays inside the control polygon's convex hull.
- Mode 2: Catmull-Rom passes **through** its points; mode 3: the uniform B-spline only approximates them but is C2 everywhere. Same six points, both built from 4-point windows.
- Mode 4: a Bezier patch is de Casteljau along each row, then once more down the column of results.

## Try
1. Drag P2 in mode 1 so that P1, P2, P3 are collinear and find the `t` where the scaffold collapses to a line.
2. Join two Beziers with C1 continuity (the second's first handle mirrors the first's last) and then break it.
3. Replace the loops in `patchPoint` with a call to a recursive `deCasteljau3D`.
