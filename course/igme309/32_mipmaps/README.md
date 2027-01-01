# 32 mipmaps — Day 27

## Before you start
Example 03: a picture is an array. Example 31: UVs.

## What's new
- `generateMipmap()`: smaller and smaller copies of the picture, each one averaged from the last.
- `setTextureMinMagFilter`: how to read the picture when it is smaller, or larger, than the screen needs.
- The card picks the copy from how far the UV moves from one pixel to the next. `level()` in the shader does the same, for the colored view.

## Try
1. Press `1`, and watch the far edge while the floor slides. Press `2`. Did blending four texels help?
2. Press `4`. What is the color of the floor at the far edge, and where does it come from?
3. Press `c`, and go back and forth between `3` and `4`.
4. All of the small copies together take how much memory, next to the big one? Add up 1/4 + 1/16 + 1/64 and so on.
