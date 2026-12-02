# 03 pixels_raster — Day 5

## Before you start
Day 5: a 2D grid lives in a 1D array, `i = y * w + x`, and three bytes per pixel makes it `(y * w + x) * 3`. Bytes run 0–255; graphics math runs 0–1. Patch kit: *Arrays and indexing*.

## What's new
- The left image is nothing but `rgb`, a `std::vector<unsigned char>`, computed by a formula and uploaded to an `ofTexture`.
- The right disc is `ofDrawCircle`: a vector shape, rasterized fresh at any size.
- Press `-` until you can no longer recognize the disc. Then `g`: does grayscale lose recognizability at the same resolution as color?

## Try
1. Change the grayscale weights to `(R + G + B) / 3` and compare.
2. Draw a checkerboard with one loop and one `%`.
3. Make the stripes horizontal by changing one index.
