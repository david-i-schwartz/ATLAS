# a1_grid_starter — Day 6 (A1)

## Before you start
Day 5: a grid is a 1D vector indexed `y * cols + x`, and the four neighbors are index math. Day 4: `std::vector`. Day 6 is where pointers get their reason: a node must remember where it came from.

## What's new
- Every `Node` stores `parent` as an **index**. The whole graph is one `std::vector<Node>`, so there is nothing to `new` and nothing to `delete`. Walking the path is `for (i = goal; i != -1; i = grid[i].parent)`.
- Press space repeatedly: one expansion per press, the white box is the node being expanded, the short lines point at parents.
- Press `h` to set the heuristic to zero: the same code is now Dijkstra and expands far more nodes.

## The pointer version (what the midterm's "stack vs heap" question is about)
```cpp
struct Node { Node* parent = nullptr; /* ... */ };   // a pointer: the address of another Node
std::vector<Node> grid;   // &grid[i] is stable only while the vector is not resized
n->parent = &grid[current];
```
If nodes were allocated with `new Node` instead, every one of them would need a matching `delete`, or a `std::unique_ptr`. The index version sidesteps that entirely, which is why it is the starter.

## Try
1. Replace the linear minimum scan with `std::priority_queue` and count the expansions again (same number, less time).
2. Allow diagonal moves with cost √2 and change the heuristic to match.
3. A1 proper: draw this in your own style and let the user place start and goal with keys.
