# 36 many_copies — after Day 25

## Before you start
Example 06: a mesh that lives on the graphics card. Example 05: `i % side` and `i / side` turn one number into a column and a row.

## What's new
- `drawInstanced`: one call that draws the same mesh many times.
- `gl_InstanceID`: the copy's number. The vertex shader works out the rest from it, so there is no list of positions anywhere.
- `i` switches to one call for each copy, for the same picture.

## Try
1. Press `+` to get 40,000 copies, and then `i`. Write down the fps and the time to ask, both ways, on your computer.
2. Change `i % side` and `i / side` so that the copies stand in a circle.
3. Give each copy its own spin.

On a computer with no graphics card, both ways take about as long, because the same processor does all of the drawing.
