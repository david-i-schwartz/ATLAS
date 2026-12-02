# 28 mult_vs_add — Days 10–11

## Before you start
Day 7: vectors add, and a scalar multiplies them. Day 9: a frame is an origin plus a basis. Day 10: a matrix is columns.

## What's new
- The **vector form** of one transform: multiply by `s`, rotate with `sin`/`cos`, then **add** `t`. The **matrix form**: one 3×3, `M = T * R * S`, and the point is `M * [x; y; 1]`. Yellow and cyan coincide, every frame.
- **Composing**: apply it `n` times. In vector form that is a loop; in matrix form it is `M^n`, one multiplication per step. Read the decomposition: angles added, scales multiplied, and the translation did *not* become `n·t`, because each pass rotated and scaled the previous translation.
- **Back again**: `decompose` reads `t` from the last column and the angle and scales from the first two columns, and `trsMatrix` rebuilds the same matrix. Matrix to numbers to matrix: round trip.
- The pitfall panel: `T + T` is not a transform (the diagonal is now 2). Matrices compose by multiplying; the numbers inside them add or multiply depending on what they are.
- Press `o` to swap to `R * T * S` and watch the yellow shape move somewhere else: order matters, in both forms.

## Try
1. Set the scale to 1 and the angle to 0, then press `n`: now `decompose` says the translation is exactly `n·t`. Why only now?
2. Add shear: a matrix with `m[1][0] = 0.5`. Can `decompose` recover it? What does it report instead?
3. Compute `M⁻¹` with `glm::inverse` (promote to mat4) and send the yellow shape back to where it started.
