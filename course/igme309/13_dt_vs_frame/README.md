# 13 dt_vs_frame — Day 19 (first shown Day 4)

## Before you start
Day 2: `ofSetFrameRate` is a speed limit. Day 4: the balls that moved with `dt`. Both balls here start together.

## What's new
- `ofGetLastFrameTime()` (through `igme::dt()`) is the time the last frame took. Speed × dt = distance, whatever the frame rate.
- Press `1`, `2`, `0`: ball A changes speed with the frame rate; ball B does not. Ball A is the `rotate++` from the old TA guide.
- `ofGetElapsedTimef()` is a different number: seconds since the app started, not since the last frame.

## Try
1. Press `0` and drag the window: watch `dt` spike. Then remove the clamp in `igme::dt()` and do it again.
2. Make A frame-independent without touching its `+= 2`: change the units instead.
3. Count how many frames A needs for one lap at 30 and at 60 fps; count seconds for B.
