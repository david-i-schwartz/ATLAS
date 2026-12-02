# 02 polyline_path — Day 4

## Before you start
Day 4: `std::vector` (push_back, size, `[]`). The word "vector" means two things in this course: `std::vector` is a list, `glm::vec2` is an arrow. An `ofPolyline` is a `std::vector<glm::vec3>` with drawing attached. Patch kit: *Arrays and indexing*.

## What's new
- `line.addVertex(x, y)` is push_back; `line[i]` and `line.size()` work exactly like a vector.
- `getPointAtPercent(t)` walks by **length**, so the dot moves at constant speed even where vertices are dense.
- `ofPath` is the filled cousin: `moveTo`, `bezierTo` (two control points), `curveTo` (through the point), `close`.

## Try
1. Press `s` after a wobbly drag: `getSmoothed(8)` averages each vertex with its neighbors. Change 8 to 2 and to 30.
2. Make the red dot leave a trail: push its position into a second `ofPolyline`, and cap that vector at 200 points.
3. The old A3 Part 6: on `d`, generate 20 random points and connect them with `curveTo`; show the percentage drawn.
