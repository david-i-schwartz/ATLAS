# 23 broadphase — Days 37–39

## Before you start
DSA1: `n(n-1)/2` is O(n²), and recursion is a function that calls itself on a smaller box. Day 5: a grid cell is an index. Day 6: the quadtree's children are owned pointers (`unique_ptr`). New: `std::unordered_map` as the grid's hash. Patch kit: *Hashing and recursion*.

## What's new
- The counter is the lesson: brute force at 600 objects is 179,700 tests per frame; the grid does a few thousand; the quadtree sits between, and adapts where objects clump.
- Grid: hash `(cx, cy)` to a cell, test only this cell and its 8 neighbors, `j > i` so each pair counts once.
- Quadtree: `insert` splits a full node and pushes its ids down; `query` visits only nodes that intersect the search box. Both are five lines of recursion.

## Try
1. Change `cell` with `c`/`C`. Why does a cell smaller than the biggest object break correctness, and a huge one break speed?
2. Push objects into one corner (`o.p *= 0.3f` in `reset`) and compare grid vs quadtree test counts.
3. Replace the circle test in `testPair` with example 22's SAT and see the broad/narrow split in the profiler.
