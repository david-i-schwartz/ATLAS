# 33 pbr_material — after Day 26

## Before you start
Example 30: body light and shine. Day 26: everything shines more at a slant, and the math is done on light and not on file numbers.

## What's new
- Three settings for a material: base color, metalness, and roughness.
- The shine as many tiny mirrors: how many face the right way (D), how many aren't hidden (G), and how much each one reflects (F). The three formulas are the ones in [Filament's documentation](https://google.github.io/filament/main/filament.html).
- `toLinear` on the way in, tone mapping, and `toSRGB` on the way out.

## Try
1. Press `5` for gold, and then `v`. Why is the body color black?
2. Press `c`, and read the chart from left to right. Which row changes more?
3. Press `g` and `t`, one at a time. What goes wrong without each one?
4. Press `1`, and then `m`. Would you believe a red metal?

The sky here is made up, and its light is worked out the cheap way, with one look along the mirror direction. The lamp is the real formula.
