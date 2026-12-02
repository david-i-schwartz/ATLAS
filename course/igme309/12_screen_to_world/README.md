# 12 screen_to_world — Day 16 (used by A4)

## Before you start
Day 15: `P * V * M` takes a point from the world to the screen. Day 11: inverses undo. Picking is that chain run backward, and a pixel has no depth, so you must supply one.

## What's new
- `cam.worldToScreen(p)` gives pixels plus a depth in 0..1. Hit-test in screen space, because that is where the mouse is.
- `cam.screenToWorld(glm::vec3(x, y, depth))` goes back. Keeping the picked point's own depth makes the drag slide in the plane facing the camera.
- `cam.disableMouseInput()` while dragging: otherwise the camera and the point would fight over the same mouse.

## Try
1. Change the pick radius to 40 and pick from the far side of the cloud; then sort candidates by depth and prefer the nearest.
2. Drag along the ground instead: intersect the mouse ray with the plane y = 0 (day 7's ray–plane).
3. A4 needs this: make the picked vertex of your force-directed graph pinned while dragged.
