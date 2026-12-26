# The physics library

Small C++ headers for game physics: C++17 and [glm](https://github.com/g-truc/glm), and no graphics. Include the one you need.

| Header | What it has |
|---|---|
| [`steps.h`](include/atlas/physics/steps.h) | Five time steps: Euler, semi-implicit Euler, midpoint, Verlet, and RK4 |
| [`shapes2d.h`](include/atlas/physics/shapes2d.h) | The shared 2-D shapes: `Circle`, `Box` (upright or turned), and convex `Polygon` |
| [`overlap2d.h`](include/atlas/physics/overlap2d.h) | `overlap(a, b)`: do two shapes overlap, and which way out is shortest? It uses the separating axis test (the gap test) for boxes and polygons |
| [`convex2d.h`](include/atlas/physics/convex2d.h) | `overlapConvex(a, b)`: the same question for any two convex shapes, curved ones too, with GJK and EPA. Your own shape needs only two short functions |
| [`bounce2d.h`](include/atlas/physics/bounce2d.h) | Moves two bodies apart and makes them bounce, without spin |
| [`contacts2d.h`](include/atlas/physics/contacts2d.h) | `contacts(a, b)`: the one or two points where two shapes touch, found by clipping |
| [`body2d.h`](include/atlas/physics/body2d.h) | `Body`: a `Mover` that can also spin, and a push at any point of it |
| [`friction2d.h`](include/atlas/physics/friction2d.h) | `collide`: one hit with bounce, spin, and friction, all solved together |
| [`world2d.h`](include/atlas/physics/world2d.h) | `World`: boxes and circles that fall, slide, rest, and stack |
| [`sweep2d.h`](include/atlas/physics/sweep2d.h) | `sweep`: when a fast upright box first touches another, so that it can't jump past a thin wall |
| [`pairs2d.h`](include/atlas/physics/pairs2d.h) | Which pairs are close enough to test: every pair, a grid, or a quadtree |
| [`body3d.h`](include/atlas/physics/body3d.h) | `Body3`: a 3-D body that turns with a quaternion, and keeps its angular momentum as it tumbles |
| [`contacts3d.h`](include/atlas/physics/contacts3d.h) | `overlap` and `contacts` for turned 3-D boxes, with all 15 directions of the gap test |
| [`world3d.h`](include/atlas/physics/world3d.h) | `World3`: the same as `World`, for 3-D boxes |

```cpp
#include "atlas/physics/bounce2d.h"
using namespace atlas::physics;

Mover ball{ {0.0f, 0.4f}, {0.0f, -3.0f}, 1.0f };    // position, velocity, and 1 / mass
Mover floorBody{ {0.0f, -0.5f}, {}, 0.0f };         // 1 / mass = 0: nothing moves it

Circle circle{ ball.x, 0.5f };
Box floorBox{ floorBody.x, {5.0f, 0.5f} };
if (auto hit = overlap(circle, floorBox)) {
    pushApart(ball, floorBody, *hit);
    bounce(ball, floorBody, hit->n, 0.8f);          // the ball now rises at 2.4
}
```

With spin and friction, use a `Body` in place of a `Mover`, and push at the point where the shapes touch:

```cpp
#include "atlas/physics/contacts2d.h"
#include "atlas/physics/friction2d.h"
using namespace atlas::physics;

Box crate{ {0.0f, 0.6f}, {0.5f, 0.5f}, 0.35f }, ground{ {0.0f, -1.0f}, {9.0f, 1.0f} };
Body a{ { crate.c, {3.0f, -4.0f}, 1.0f / 2.0f }, crate.angle, 0.0f, 1.0f / boxInertia(2.0f, crate.half) };
Body b{ { ground.c } };                             // no mass given: nothing moves or turns it
if (auto c = contacts(crate, ground)) {
    collide(a, b, meetingPoint(*c), c->hit.n, 0.5f, 0.8f);
    pushApart(a, b, c->hit);
}
```

Or let a `World` do all of it, for many boxes and circles at once:

```cpp
#include "atlas/physics/world2d.h"
using namespace atlas::physics;

World world;
world.solids.push_back(makeBox({0.0f, -1.0f}, {9.0f, 1.0f}, 0.0f));         // mass 0: a floor
for (int k = 0; k < 5; ++k) world.solids.push_back(makeBox({0.0f, k + 0.5f}, {0.5f, 0.5f}, 10.0f));
world.solids.push_back(makeCircle({3.0f, 2.0f}, 0.5f, 5.0f));
for (int i = 0; i < 240; ++i) world.step(1.0f / 60.0f);                     // 4 seconds: the stack stands still
```

A `World` gives a close answer, not an exact one. A tall stack, a leaning one, or a heavy crate on light ones needs a shorter step or more passes. It tests every pair, and it does not catch fast, small shapes that jump past each other between steps. (`pairs2d.h` and `sweep2d.h` can help with those two, but `World` does not use them yet.)

`World3` works the same way: `makeBox3({0.0f, 1.0f, 0.0f}, glm::vec3(0.5f), 10.0f)` makes a crate, and y is up unless you change `gravity`.

With friction, the simple rule for restitution can add a little energy in some hits. The tutorial's scene Friction in a Hit shows one.

[Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) teaches these ideas in the browser. This code is the C++ side.

## Build and test

It needs CMake 3.22 and glm (`apt install libglm-dev` on Ubuntu). It does not need openFrameworks.

```
cmake -S physics -B build-physics
cmake --build build-physics --config Release
ctest --test-dir build-physics -C Release --output-on-failure
```

If CMake can't find glm, add `-DATLAS_GLM_DIR=<folder that holds glm/glm.hpp>` to the first line.

## How it is checked

- **Known answers**, worked out by hand.
- **A second method.** Overlaps are compared with plain geometry (is a corner inside, or do sides cross?), GJK and EPA with the gap test, contact points with the exact shape that two boxes share, the push in a hit with a step-by-step search, and each time step with its expected order of accuracy. Every hit must also keep momentum and angular momentum, and the pushes in a pile must obey the rules of contact. Turning in 3-D is compared with Euler's equations, solved in much smaller steps.
- **The browser app's numbers.** The files in [`tests/cases/`](tests/cases/) hold answers from the app's own JavaScript. The C++ must match them.

## Not here yet

Springs, ropes and cloth, joints, rays, capsules, and 3-D shapes other than boxes. No example draws with these headers yet.
