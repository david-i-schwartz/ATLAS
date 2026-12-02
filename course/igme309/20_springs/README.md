# 20 springs — Day 30 (A4's seed)

## Before you start
Day 7: the displacement between two points is `b - a`, and `normalize` gives its direction. Day 3: a spring pushes *both* ends, so each force is applied twice with opposite signs. Day 29: semi-implicit Euler.

## What's new
- Hooke's law: `F = -k (length - rest)` along the spring. Damping: `F = -c v`.
- A chain is particles plus springs; a force-directed graph is the same with repulsion between every pair (and no gravity). Press `g`.
- Stiff springs explode. Press `+` until the chain blows up, then fix it two ways: lower `k`, or raise the substeps so `h` shrinks (day 20).

## Try
1. Pin two particles and hang the chain between them: a catenary.
2. A4: give each node a label and a degree; make repulsion proportional to `degree + 1`.
3. Replace repulsion's `O(n²)` loop with the grid from example 23 once you have it.
