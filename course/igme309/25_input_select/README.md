# 25 input_select — Day 23

## Before you start
Day 12: `keyPressed` and `mousePressed` are **events**, called once per press. Day 13: the scene is a vector. Day 16: picking in 3D did the same hit test in screen space. New: `std::set` and the wrap `i = (i + 1) % n`.

## What's new
- Events fill a `std::set<int>` of held keys; `update()` polls it. That is why W and D together move diagonally, and `normalize` is why the diagonal is no faster.
- Two ways to select: click (point-in-circle hit test, `dragOffset` so the item does not jump to the cursor) and keyboard (Tab cycles with modulo, Enter confirms).
- Mouse buttons arrive as `button` 0/1/2. `mouseX`/`mouseY` already exist on `ofBaseApp`: never redeclare them.

## Try
1. Make Shift+Tab cycle backward (`OF_KEY_SHIFT` is in the set while held).
2. Rubber-band selection: drag on empty space to draw a rectangle and select every item inside it (day 34's circle–AABB test).
3. Hit-test front to back so overlapping items pick the one you see.
