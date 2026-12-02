# 21 collision_response — Day 31

## Before you start
Day 28: `F = m a`; an impulse is a force applied for an instant, so it changes velocity directly. Day 7: vector addition. Day 8: the dot product picks out the part of the velocity along the normal.

## What's new
- Detection is `dist < ra + rb`. Response is one scalar impulse `j = -(1 + e) · vn / (1/ma + 1/mb)` applied along the normal with opposite signs, scaled by inverse mass.
- The HUD prints total momentum before and after the last hit: equal, for any `e`. Kinetic energy is only kept when `e = 1`.
- Walls are not part of the system, which is why `|P|` jumps when a ball hits one.

## Try
1. Set `e` to 0 and watch pairs stick together on contact.
2. Add gravity and watch momentum stop being conserved; add the floor and explain which part of the system you left out.
3. Make the impulse 1D first (two balls on a line, equal mass) and check it swaps their velocities exactly.
