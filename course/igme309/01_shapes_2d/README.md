# 01 shapes_2d — Days 2–3

## Before you start
Day 2: `filled`, `hue` and `strokeWidth` are members, so a key press on one frame still shows on the next. Patch kit: *Classes and the OF app*.

## What's new
- `ofDrawCircle`, `ofDrawRectangle`, `ofDrawTriangle`, `ofDrawEllipse`, `ofDrawLine` through the `igme::` wrapper.
- `ofFill()` / `ofNoFill()` and `ofSetLineWidth` are *state*: they apply to everything drawn after them until changed.
- Two ways to say a color: RGB (`255, 80, 80`) and HSB (`igme::hsb(hue)`), where OF's hue runs 0–255, not 0–360.

## Try
1. Make the ring of circles rotate: add `igme::now()` to the angle `a`.
2. Draw the rectangle from its center instead of its corner (`ofSetRectMode(OF_RECTMODE_CENTER)`).
3. Day 3: write `void moveCircle(float& x)` and `void moveCircle(float x)`, call each from `update()`. Which one moves the circle, and why?
