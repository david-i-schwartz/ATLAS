# 08 node_hierarchy — Day 12

## Before you start
Day 9: local vs world, the structural-engineer slide. Day 2: the matrix stack is state, and `igme::Push` is how you protect it.

## What's new
- `ofNode` is a frame with a parent. `setParent` means "my position is measured in your frame".
- `getPosition()` is local and never changes; `getGlobalPosition()` is the product of every parent matrix and does.
- `transformGL()` / `restoreTransformGL()` is the push/pop of example 07 done by the node itself.

## Try
1. Add a second moon with a different radius and speed.
2. Print `moon.getGlobalTransformMatrix()` next to `planet.getGlobalTransformMatrix() * moon.getLocalTransformMatrix()`.
3. Re-parent the moon to the sun at runtime (`moon.setParent(sun, true)`) and explain what the `true` keeps.
