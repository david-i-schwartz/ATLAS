# 27 matrix_inspector — Days 10–11 (and 15)

## Before you start
Day 10: a matrix's columns are where the basis lands. Day 11: `T * R * S` applies S first. Day 5 and 14: memory is one flat array, and glm stores it column by column.

## What's new
- Nine numbers (translate, rotate, scale) build T, R, S and `M = T*R*S`; every entry is on screen to three decimals, as a person reads it (rows), and in memory order (columns).
- The same M is read back out of OF's own matrix stack with `ofGetCurrentMatrix` after `ofTranslate / ofRotateXDeg / ofRotateYDeg / ofRotateZDeg / ofScale`. A red row means the stack and glm disagree, which is how you catch a wrong rotation order.
- `M * p` is computed three ways: glm, the stack, and by hand (row of M dotted with p).
- Press `c` to copy an Octave script to the clipboard (or `x` to write `bin/data/matrix_check.m`). It rebuilds T, Rx, Ry, Rz, S from the same nine numbers, prints `M` and `M*p`, and ends with `max(abs(M(:) - M_app(:)))`, which should be ~1e-4.

## Try
1. In Octave, change the script to `M = T*Rz*Ry*Rx*S`. Which entries change, and what does that say about rotation order?
2. Set `sx = 0` and read the determinant in Octave (`det(M)`): the transform just collapsed a dimension.
3. Make `tx = 100` and compare the fourth column of M before and after rotating by `rz = 90`. Why doesn't the rotation move the translation?
