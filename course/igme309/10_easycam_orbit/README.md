# 10 easycam_orbit — Day 15

## Before you start
Day 11: rotating about a point is `T R T⁻¹`; an orbit camera does exactly that about its target every frame. Day 9: the camera is a frame, so "forward" is its own −z, not the world's.

## What's new
- `ofEasyCam` is `ofCamera` plus mouse handling: left-drag orbits, scroll or right-drag zooms, middle-drag pans.
- Fly mode turns the mouse handling off and moves the frame directly: `dolly` (z), `truck` (x), `boom` (y), `panDeg`, `tiltDeg`. The names are film-crew words and the axes are the camera's own.
- The `std::set<int> keys` is why holding W and D moves diagonally; day 23 makes it the main topic.

## Try
1. In orbit mode, call `cam.setTarget(glm::vec3(220, 20, 0))` and orbit a box instead of the origin.
2. In fly mode, clamp the tilt so you cannot flip upside down.
3. Replace `dolly` with `cam.move(0, 0, -s)` and explain why it no longer flies where you look.
