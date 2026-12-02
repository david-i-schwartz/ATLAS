# 09 camera_basics — Day 15

## Before you start
Day 9: a frame is an origin plus a basis, and the camera has one like any other object. Day 11: the inverse of a transform undoes it.

## What's new
- `ofCamera::setPosition` + `lookAt` build the camera's frame; `setFov`, `setNearClip`, `setFarClip` build its projection.
- `cam.begin()` / `cam.end()` wrap everything drawn in world coordinates; outside them you are back in 2D pixels.
- The HUD prints OF's view matrix next to `inverse(cameraFrame)`. They match: the view matrix is nothing more than the camera's own transform, inverted.

## Try
1. Push `fov` to 150 and to 10. Which one looks like a telephoto lens, and why does the box's shape change?
2. Set the near clip to 0.01 with `[` and look for z-fighting between the grid and the box's bottom.
3. Replace `lookAt` with `cam.setOrientation(...)` and build the same view by hand.
