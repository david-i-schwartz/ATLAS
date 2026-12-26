# The physics library

Small C++ headers for game physics: C++17 and [glm](https://github.com/g-truc/glm), and no graphics. Include the one you need.

| Header | What it has |
|---|---|
| [`steps.h`](include/atlas/physics/steps.h) | Five time steps: Euler, semi-implicit Euler, midpoint, Verlet, and RK4 |
| [`shapes2d.h`](include/atlas/physics/shapes2d.h) | The shared 2-D shapes: `Circle`, `Box` (upright or turned), and convex `Polygon` |
| [`overlap2d.h`](include/atlas/physics/overlap2d.h) | `overlap(a, b)`: do two shapes overlap, and which way out is shortest? It uses the separating axis test (the gap test) for boxes and polygons |
| [`bounce2d.h`](include/atlas/physics/bounce2d.h) | Moves two bodies apart and makes them bounce, without spin |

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
- **A second method.** Overlaps are compared with plain geometry (is a corner inside, or do sides cross?), and each time step with its expected order of accuracy.
- **The browser app's numbers.** The files in [`tests/cases/`](tests/cases/) hold answers from the app's own JavaScript. The C++ must match them.

## Not here yet

Contact points, spin, friction, stacking, GJK and EPA, and 3-D shapes. No example draws with these headers yet.
