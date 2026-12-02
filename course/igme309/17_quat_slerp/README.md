# 17 quat_slerp — Day 18 (slerp: Day 22)

## Before you start
Day 7: normalize. Day 8: cross product gives an axis. Day 11: composition order (`Rx * Ry` ≠ `Ry * Rx`). Day 22: lerp.

## What's new
- `glm::angleAxis(angle, unitAxis)` builds a rotation; multiplying quaternions composes them; `ofNode::setOrientation` takes one directly.
- Left box: lerp between two quaternions, renormalized. Middle: `glm::slerp`. Both arrive at the same place; slerp turns at constant speed, lerp speeds up in the middle.
- Right box: Euler angles `Y * X * Z`. Press `g`: with pitch at 90°, `y` and `r` both rotate about the same world axis. That is gimbal lock, and no choice of order avoids it; only the quaternion does.

## Try
1. Remove the `if (dot < 0) qB = -qB` line and watch slerp take the long way round.
2. Build `euler` in `Z * X * Y` order and find its locked pitch.
3. Convert `slerped` to a matrix with `glm::mat4_cast` and draw the box with `igme::mult` instead of an `ofNode`.
