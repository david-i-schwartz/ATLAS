# Skill tree

One small data file per lesson. Together they are the skill tree: what each lesson needs, what it teaches and where it came from.

**Status: the physics and collision part of the tree is filled in (124 lessons, 2026-12-01), built from the Physics and Spatial Partitioning sections of the two index docs plus the physics repositories they do not link.** The data format below is the one proposed on Nov 24, used as-is; it is still open for Dave to change (see `CLAUDE.md`), and `tools/tree_render.py` is the only thing that would need to follow.

Generated from the files, never edited by hand:

- [`INDEX.md`](INDEX.md): every lesson by area, with what it requires, teaches and came from, and a "ready to build" list (lessons whose requirements are all done).
- [`graph.md`](graph.md): the picture, one Mermaid graph per area (GitHub renders it).

Regenerate with `python3 tools/tree_render.py`. CI runs `python3 tools/tree_render.py --check`, which fails on a duplicate id, a requirement that does not exist, a cycle, a bad status, a requirement that another requirement already implies, or code or a test that isn't where a lesson says it is.

## Format

```yaml
id: collision.sphere-sphere-3d      # also the file name; the part before the first dot is the folder
title: Sphere vs sphere
track: concepts                     # concepts, graphics or cpp
requires:                           # ids of lessons to do first
  - collision.point-sphere
teaches:
  - sum of radii in 3D
sources:                            # original repositories this lesson came from
  - IGME-RIT/physics-sphereCollision-3D-VisualStudio
code:                               # only when the library has it: the file, then text that is in it
  - physics/include/atlas/physics/overlap3d.h: overlap(const Sphere& a, const Sphere& b)
tests:                              # a test that uses that code
  - physics/tests/test_overlap3d.cpp: overlap3d_known_answers
status: has code                    # todo, has code, in progress, in review or done
note: optional, one line            # a quirk of the originals, a gap, or where course/igme309 covers it
```

## Rules

- `requires` lists only direct needs. If A needs B and B needs C, A does not list C. The checker enforces this.
- A lesson with no `requires` is a starting point.
- A topic the original material never covered still gets a file, with empty `sources` and `status: todo`, so gaps show up in the tree (drawn dashed in `graph.md`).
- Several originals that teach one idea become one lesson, listed under `sources`; the `note` says so.
- `has code` means that the physics library has tested code for the lesson's main idea, by the method that the lesson teaches. It does not mean that the lesson is finished: it may have no README or example yet. The checker makes sure that the code, the test, and the link between them exist. Whether the code teaches the idea is a person's judgment.
- A lesson stays `todo` when the library answers its question in another way. For example, `firstTouch` finds when a moving circle and a box touch, but not with the Minkowski sum that `collision.ccd.aabb-circle-2d` teaches.
- A lesson's `status` moves to `done` only when it meets the five conditions in `CLAUDE.md`.

## How the physics part was built

- Lessons and their order come from the index docs' Physics and Spatial Partitioning sections and the Physics Extras doc, read on 2026-12-01. Where the index says one example "builds upon" another, that is the `requires`. Otherwise `requires` follows the listing order within a group and the obvious prerequisite (a 3D test requires its 2D version; a resolution lesson requires the detection lesson it resolves).
- Repositories the index docs do not link (`physics-kinematics-*`, `physics-kinematic-projectile-motion`, `physics-AccelerationAndVelocity`, `physics-trussPhysics`, `physics-spring-spiderweb`, `Physics-SPH-WIP`, `physics-collisions-SAT-2D-polygons`) were folded into the nearest lesson and marked in `note`.
- Gaps the Nov 24 survey named (EPA, BVH, sweep and prune, joints, position-based dynamics, capsules) have files with no sources.
- `math.vectors` and `math.frames` are roots with no ATLAS original; `course/igme309` teaches them.
- Not done here: the code of the originals was not read. Each lesson's `teaches` is from the index's one-line description, and the first session on a lesson should correct it.
