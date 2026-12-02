# 11 mvp_by_hand — Day 15

## Before you start
Day 11: composition order, read right to left. Day 15: the view matrix is the inverse of the camera frame. Day 5: pixels have y down, so the last step flips y.

## What's new
- The orange cube never touches `ofCamera`. Each corner goes `P * V * M * (x, y, z, 1)`, then is divided by `w`, then mapped from −1..1 to pixels, and drawn as 2D lines.
- The cyan cube is `ofCamera` with the same numbers. If your matrices are right, they coincide to the pixel.
- The numbers at the corners are NDC z, the pseudodepth of the camera lecture: press `[` until near is 0.01 and watch all eight collapse toward 1.000. That is why z-fighting happens.

## Try
1. Remove the divide by `w`. What does the cube become?
2. Replace `glm::perspective` with `glm::ortho(-200, 200, -150, 150, nearZ, farZ)`.
3. Compute `glm::inverse(cameraFrame)` yourself from `eye`, `lookAt` and `up` and compare it with `glm::lookAt`.
