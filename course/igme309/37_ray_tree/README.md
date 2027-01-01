# 37 ray_tree — after Day 39

## Before you start
Example 12: from a click to a ray. Example 22: boxes along the axes. Example 23: a quadtree skips what is far away.

## What's new
- `igme/rays.h`: does a ray hit a ball? Does it cross a box? The box test asks when the ray is inside all three pairs of sides at once.
- A tree of boxes (a bounding volume hierarchy, or BVH). Each group of balls is split in half along its longest side.
- Look into the nearer box first. Then a box that starts behind the best hit so far can be skipped.

## Try
1. Click on a ball, and then drag to see the ray from the side. Press UP and DOWN to see the boxes at each level. Orange ones were looked into.
2. Press `t`, and then `+` and `t` again, up to 2,400 balls. Which time grows faster?
3. With 300 balls, the tree asks about a tenth of the questions, and saves much less than that in time. Why might that be?
4. In `Tree::look`, always look into the left box first. Does the answer change? Does the number of questions?
