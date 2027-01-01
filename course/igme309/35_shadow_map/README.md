# 35 shadow_map — after Day 26

## Before you start
Day 15: a camera is a matrix. Example 29: the depth buffer keeps the nearest distance.

## What's new
- `ofFbo`: draw into a picture, and not into the window. `depthStencilAsTexture` lets a shader read its depth buffer.
- Two passes. First from the light, for the distances only. Then from your eye: is anything nearer to the light than this spot?
- Bias, and a soft edge from nine looks.

## Try
1. Press `1`. Where do the stair steps come from?
2. Press `[` until the bias is 0. What are the stripes? Why does a little bias remove them?
3. Press `1` again, and raise the bias until the stripes are gone. What does a smaller map need?
4. Press `s`. Nine looks reach farther from the spot, so the bias that was enough may not be enough now.
5. Move the light with the arrow keys, and find each shape in the picture at the bottom left.
