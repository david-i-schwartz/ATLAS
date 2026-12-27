# Lessons

**Status: ten examples, and no full lessons yet.**

## Examples that draw

They use the [physics library](../physics/) for the motion and the [graphics core](../core/) for the pictures.

| Folder | What it shows |
|---|---|
| [`physics-billiards`](concepts/physics-billiards/) | Balls that hit, from 1 to 300, and why a grid helps |
| [`physics-crate-stack`](concepts/physics-crate-stack/) | Crates that rest on each other, and a ball to knock them down |
| [`physics-ragdoll`](concepts/physics-ragdoll/) | A body made of capsules and joints, falling down stairs |
| [`physics-rope-cloth`](concepts/physics-rope-cloth/) | A flag, a cloth on a ball, and a rope, with three ways to step springs |
| [`physics-chains`](concepts/physics-chains/) | A heavy ball on a chain, a bridge, and a windmill with a motor |
| [`physics-flocks`](concepts/physics-flocks/) | A flock, a chase, and a crowd |
| [`physics-sparks`](concepts/physics-sparks/) | Sparks, smoke, and snow, and the wind that moves them |
| [`physics-robot-arm`](concepts/physics-robot-arm/) | A robot arm and a crane, moved by PID motors |
| [`physics-stars`](concepts/physics-stars/) | Two galaxies, a sun with planets, and a cloud of stars, which all pull on each other |
| [`physics-bsp-level`](concepts/physics-bsp-level/) | A level drawn from back to front, with guards that see you |

`concepts/shared/view3d.h` holds the camera and the shapes that the 3-D examples share.

## Tracks

| Folder | Track | Draws with |
|---|---|---|
| `lessons/concepts/` | Physics, math, collision, data structures, AI | The graphics core only |
| `lessons/graphics/` | The graphics path: how the core works | Vulkan |
| `lessons/cpp/` | The C++ language | Nothing; console programs |

## Proposed layout of one lesson

This layout is a proposal until the first pilot lessons settle it.

```
lessons/concepts/collision-sphere-sphere/
  README.md     the lesson page: the idea, the code walked through, what to try
  src/          the lesson's code
  tests/        tests that check the idea
```

Each lesson also has a data file in [`tree/`](../tree/) that says what it requires and what it teaches.
