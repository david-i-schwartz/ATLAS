# The physics library

Small C++ headers for game physics: C++17 and [glm](https://github.com/g-truc/glm), and no graphics. Include the one you need.

| Header | What it has |
|---|---|
| [`steps.h`](include/atlas/physics/steps.h) | Five fixed time steps: Euler, semi-implicit Euler, midpoint, Verlet, and RK4 |
| [`adaptive.h`](include/atlas/physics/adaptive.h) | `stepAdaptive`: a time step that picks its own length, short where the motion is hard, for orbits and long shots |
| [`gravity.h`](include/atlas/physics/gravity.h) | `Stars`: gravity between many bodies, with a tree that makes thousands of them quick, in 2-D or 3-D |
| [`shapes2d.h`](include/atlas/physics/shapes2d.h) | The shared 2-D shapes: `Circle`, `Box` (upright or turned), and convex `Polygon` |
| [`shapes.h`](include/atlas/physics/shapes.h) | Shapes for 2-D and 3-D alike: `Segment`, `Triangle`, `Capsule`, and `Plane`, and a 3-D `Sphere` |
| [`overlap2d.h`](include/atlas/physics/overlap2d.h) | `overlap(a, b)`: do two shapes overlap, and which way out is shortest? It uses the separating axis test (the gap test) for boxes and polygons |
| [`convex2d.h`](include/atlas/physics/convex2d.h) | `overlapConvex(a, b)`: the same question for any two convex shapes, curved ones and capsules too, with GJK and EPA. Your own shape needs only two short functions |
| [`bounce2d.h`](include/atlas/physics/bounce2d.h) | Moves two bodies apart and makes them bounce, without spin |
| [`contacts2d.h`](include/atlas/physics/contacts2d.h) | `contacts(a, b)`: the one or two points where two shapes touch, found by clipping |
| [`body2d.h`](include/atlas/physics/body2d.h) | `Body`: a `Mover` that can also spin, and a push at any point of it |
| [`friction2d.h`](include/atlas/physics/friction2d.h) | `collide`: one hit with bounce, spin, and friction, all solved together |
| [`world2d.h`](include/atlas/physics/world2d.h) | `World`: boxes and circles that fall, slide, rest, and stack, with joints between them |
| [`joints2d.h`](include/atlas/physics/joints2d.h) | `Joint`: rods, cords, and hinges with angle limits and motors |
| [`sweep2d.h`](include/atlas/physics/sweep2d.h) | `sweep`: when a fast upright box first touches another, so that it can't jump past a thin wall |
| [`bounds.h`](include/atlas/physics/bounds.h) | `bounds(shape)`: an upright box around a shape |
| [`pairs.h`](include/atlas/physics/pairs.h) | Which pairs are close enough to test: every pair, a grid, a quadtree or octree, or sort and sweep. They all give the same list |
| [`trees.h`](include/atlas/physics/trees.h) | `Tree`, a bounding volume hierarchy (BVH), finds what a ray hits first and what is in an area. `KdTree` finds the closest points |
| [`bsp.h`](include/atlas/physics/bsp.h) | `Bsp`: a level cut in two along its walls, again and again. It finds what is solid, what a ray hits first, and an order for drawing from back to front |
| [`linkage.h`](include/atlas/physics/linkage.h) | `Linkage`: arms, cranes, and chains whose joints can't come apart, with hinges, slides, ball joints, motors, and limits |
| [`closest.h`](include/atlas/physics/closest.h) | `closest(a, b)`: the closest point of a shape, or the closest pair of points on two shapes |
| [`rays.h`](include/atlas/physics/rays.h) | `cast(ray, shape)`: what a ray hits, how far away, and which way the surface faces |
| [`overlap3d.h`](include/atlas/physics/overlap3d.h) | `overlap` for spheres and capsules, against each other, triangles, and 3-D boxes |
| [`springs.h`](include/atlas/physics/springs.h) | `Net`: ropes and cloth, in 2-D or 3-D, with three ways to step them. `longestStep` says how long a step the springs can take |
| [`steering.h`](include/atlas/physics/steering.h) | `Agent`: characters that seek, flee, arrive, chase, dodge, follow a path, and move in flocks, in 2-D or 3-D |
| [`pid.h`](include/atlas/physics/pid.h) | `Pid`: how hard to push so that something goes to a target and stays there, turned the right way too |
| [`particles.h`](include/atlas/physics/particles.h) | `Particles`, `Emitter`, `Swirl`, and `Gusts`: sparks, smoke, snow, and leaves, in 2-D or 3-D |
| [`body3d.h`](include/atlas/physics/body3d.h) | `Body3`: a 3-D body that turns with a quaternion, and keeps its angular momentum as it tumbles |
| [`contacts3d.h`](include/atlas/physics/contacts3d.h) | `overlap` and `contacts` for turned 3-D boxes, with all 15 directions of the gap test |
| [`contacts_convex3d.h`](include/atlas/physics/contacts_convex3d.h) | `contacts`: where capsules, hulls, and boxes touch, in any pair |
| [`convex3d.h`](include/atlas/physics/convex3d.h) | `closestConvex(a, b)`: the closest points of any two convex shapes, in 2-D or 3-D. `overlapConvex(a, b)` in 3-D, with GJK and EPA. Balls and capsules go in without their round coats, which makes them exact and hundreds of times quicker. It adds `Cylinder` and `Ellipsoid` |
| [`hull.h`](include/atlas/physics/hull.h) | `hull(points)`: the smallest convex shape around some points, in 2-D or 3-D. `massOf(hull, mass)` finds its center of mass and inertia |
| [`moving.h`](include/atlas/physics/moving.h) | `firstTouch`: when two convex shapes that move and turn first touch |
| [`world3d.h`](include/atlas/physics/world3d.h) | `World3`: the same as `World`, for 3-D boxes, balls, capsules, and hulls |
| [`joints3d.h`](include/atlas/physics/joints3d.h) | `Joint3`: the same as `Joint`, plus balls |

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

A `World` gives a close answer, not an exact one. A tall stack, a leaning one, or a heavy crate on light ones needs a shorter step or more passes. It uses a tree to find what is close together, so thousands of solids are fine.

A solid that moves more than half of its own thickness in one step gets a second look: `World` finds what it would hit first, and stops it there for the rest of that step. So a bullet can't jump through a thin wall. It loses a part of one step each time, which is too short to see. Set `lookAhead = false` to turn this off.

`World3` works the same way: `makeBox3({0.0f, 1.0f, 0.0f}, glm::vec3(0.5f), 10.0f)` makes a crate, and y is up unless you change `gravity`. There are also `makeBall3`, `makeCapsule3`, and `makeHull3`, which wraps a solid around any points that are not all in one plane:

```cpp
World3 world;
world.solids.push_back(makeBox3({0, -1, 0}, {10, 1, 10}, 0));                              // mass 0: a floor that never moves
world.solids.push_back(makeBall3({0, 2, 0}, 0.5f, 3));
world.solids.push_back(makeCapsule3({2, 1, 0}, {2, 2, 0}, 0.4f, 70));                      // the middles of its two round ends
world.solids.push_back(makeHull3({ {-2, 1, 0}, {-1, 1, 0}, {-2, 1, 1}, {-2, 2, 0} }, 5));  // its x is its center of mass
```

A `Net` is a rope or a cloth. This one hangs from two corners:

```cpp
#include "atlas/physics/springs.h"
using namespace atlas::physics;

// 1 m by 1 m, in 8 by 8 squares, 0.5 kg, with springs of 500 N/m
Net<glm::vec3> cloth = makeCloth(glm::vec3(-0.5f, 0, 0), glm::vec3(1, 0, 0), glm::vec3(0, 0, 1), 8, 8, 0.5f, 500.0f, 0.5f);
cloth.points[0].im = cloth.points[8].im = 0.0f;     // hold two corners
cloth.wind = {0, 0, 3};                             // m/s
cloth.air = 0.01f;
for (int i = 0; i < 600; ++i) stepSpringsImplicit(cloth, 1.0f / 60.0f);
```

A net does not hit anything by itself. To drop it on a shape, treat each point as a small sphere after each step:

```cpp
#include "atlas/physics/overlap3d.h"

Capsule3 log{ {-1, -0.5f, 0.3f}, {1, -0.5f, 0.3f}, 0.2f };
for (NetPoint<glm::vec3>& p : cloth.points)
    if (auto hit = overlap(log, Sphere{ p.x, 0.01f })) {
        p.x += hit->n * hit->depth;                                         // out of the log
        p.v -= hit->n * std::min(glm::dot(p.v, hit->n), 0.0f);              // and no longer moving into it
    }
```

This has no friction, and a thin or sharp shape can still poke through between the points.

| Step | Good for | Watch for |
|---|---|---|
| `stepSprings` | Soft springs, and the least work for each step | It blows up if `dt` is well past `longestStep(net)` |
| `stepSpringsImplicit` | Stiff springs at 60 steps a second | It damps the motion, more so with a longer `dt` |
| `stepFixedLengths` | Ropes that must not stretch | Few passes or a heavy weight still let it stretch |

Joints hold solids together. This rope bridge hangs between two pins:

```cpp
World world;
world.passes = 30;
world.solids.push_back(makePin({0, 0}));                                    // solid 0
for (int i = 0; i < 10; ++i) {                                              // planks 1 to 10, end to end
    world.solids.push_back(makeBox({0.4f * i + 0.2f, 0}, {0.2f, 0.05f}, 2.0f));
    world.addHinge(i, i + 1, {0.4f * i, 0});
}
world.solids.push_back(makePin({4.2f, 0}));                                 // solid 11
world.addCord(11, 10, {4.2f, 0}, {4, 0}, 0.4f);                             // some slack: a tight, straight bridge can't hold weight
```

`addRod` keeps two points at one distance, and `World3` also has `addBall`. A ball joint can have limits, for a shoulder or a neck: `world.addBall(body, arm, p, {1, 0, 0}, 1.4f, 0.8f)` lets the arm bend up to 1.4 radians away from where it starts, and twist up to 0.8 either way. A hinge can have limits and a motor: `world.addHinge(a, b, p).motorTorque = 5.0f`. Two solids that share a joint pass through each other, unless you set `collide`. Joints are close, not exact: when a long chain whips around, its links can part by a few percent of their length, and it loses energy. Shorter steps help with both. If a long chain trembles when it should rest, raise `passes`, or lower the world's `share` to 0.05.

With friction, the simple rule for restitution can add a little energy in some hits. The tutorial's scene Friction in a Hit shows one.

[Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) teaches these ideas in the browser. This code is the C++ side.

A ray answers "what can I see?" and "what did I click on?":

```cpp
#include "atlas/physics/rays.h"
using namespace atlas::physics;

Ray<glm::vec3> ray{ {0, 1, 5}, {0, 0, -1} };                                // from, and which way
if (auto hit = cast(ray, Box3{ {0, 1, 0}, glm::vec3(0.5f) })) {
    // hit->t is 4.5, hit->p is (0, 1, 0.5), and hit->n is (0, 0, 1)
}
```

Steering gives characters somewhere to go. Each behavior is an acceleration, and `move` keeps it within what the character can do:

```cpp
#include "atlas/physics/steering.h"
using namespace atlas::physics;

std::vector<Agent<glm::vec2>> birds(50);                                    // put them where you like
std::vector<glm::vec2> push = flock(birds);
for (int i = 0; i < 50; ++i) move(birds[i], push[i] + 0.5f * seek(birds[i], goal), 1.0f / 60);
```

`avoid` steers around round obstacles, moving or still. It only nudges, so a crowd can still squeeze somebody. When touching must be impossible, use `World`.

With many shapes, a tree saves most of the work:

```cpp
#include "atlas/physics/trees.h"
using namespace atlas::physics;

std::vector<Triangle<glm::vec3>> hills = loadHills();                       // your own, maybe thousands
std::vector<Bounds3> boxes;
for (const auto& t : hills) boxes.push_back(bounds(t));
Tree<glm::vec3> tree(boxes);
Ray<glm::vec3> down{ {3, 100, 7}, {0, -1, 0} };
if (auto found = tree.cast(down, [&](int i, const Ray<glm::vec3>& ray) { return cast(ray, hills[i]); })) {
    // found->i is the triangle, and found->hit.p is the place on the ground
}
```

| To find | Use |
|---|---|
| Which pairs may touch, when most of them move | `sweepPairs`, `gridPairs` (2-D), `quadtreePairs`, or `octreePairs` |
| What a ray hits, or what is in an area | `Tree`. Call `refit` when things have moved a little |
| The closest points, such as the nearest pickup | `KdTree` |
| What is solid in a level that never moves, and what a ray hits there | `Bsp` |
| Pairs among fewer than about 50 things | `everyPair` |

Any convex shape can be tested against any other. Here a thrown, spinning rock meets a post:

```cpp
#include "atlas/physics/moving.h"
using namespace atlas::physics;

Hull rock = hull({ {0, 0, 0}, {0.3f, 0, 0.1f}, {0.1f, 0.4f, 0}, {0.2f, 0.1f, 0.3f}, {0.1f, 0.1f, 0.1f} });     // the last one is inside, so it is dropped
Cylinder post{ {4, -1, 0}, {4, 2, 0}, 0.1f };
Motion<glm::vec3> thrown{ {30, 1, 0}, {0, 0, 12} };                         // velocity, and spin
if (auto hit = firstTouch(rock, thrown, post, {}, 0.5f)) {
    rock = moved(rock, thrown, hit->time);                                  // it now almost touches the post at hit->p
}
```

To add your own shape, write `center` and `farthest` beside it, and for `firstTouch`, `moved` and `size` as well.

Particles don't touch each other, so there can be many of them. This is smoke:

```cpp
#include "atlas/physics/particles.h"
using namespace atlas::physics;

Particles<glm::vec3> smoke;
smoke.gravity = {0, 1.5f, 0};                                               // hot, so it rises
smoke.drag = 3;                                                             // and the air soon carries it along
Gusts<glm::vec3> gusts(0.8f, 0.5f, 2.0f);                                   // speed, size, and how long each one lasts
smoke.wind = [&](glm::vec3 p) { return gusts(p); };
Emitter<glm::vec3> fire;                                                    // 100 a second, and each lives 1 s

const float dt = 1.0f / 60;                                                 // then, every step:
gusts.time += dt;
smoke.step(dt);
fire.emit(smoke, dt);
```

A particle that dies gives its place to the last one in the list, so the order changes. If you draw smoke see-through, sort it from back to front first.

A `Pid` decides how hard to push. This drone flies to a point and hovers there, though its weight pulls it down:

```cpp
#include "atlas/physics/pid.h"
using namespace atlas::physics;

Pid<glm::vec3> pilot = springDamperAndSum<glm::vec3>(1.5f, 3.0f);           // for 1.5 kg, and how quick
pilot.strongest = 40;                                                       // newtons
glm::vec3 push = pilot.push(target - drone.x, drone.v, dt);                 // then, every step
drone.v += (push / 1.5f + gravity) * dt;
drone.x += drone.v * dt;
```

Every body in `Stars` pulls on every other one:

```cpp
#include "atlas/physics/gravity.h"
using namespace atlas::physics;

Stars<glm::vec3> sky;
sky.gravity.G = 1;                                                          // units that suit a game
sky.gravity.soft = 0.05f;                                                   // so that close passes don't throw anyone out
sky.add({0, 0, 0}, {0, 0, 0}, 1000);                                        // where, velocity, and mass
sky.add({10, 0, 0}, {0, 0, 10}, 1);                                         // speed sqrt(1000 / 10): a circle
for (int i = 0; i < 600; ++i) sky.step(1.0f / 60);
```

A `Bsp` cuts a level along its walls. It knows what is solid, so nothing slips through where two walls meet:

```cpp
#include "atlas/physics/bsp.h"
using namespace atlas::physics;

Polygon outline{ { {0, 0}, {8, 0}, {8, 3}, {4, 3}, {4, 6}, {0, 6} } };      // it may have dents
Bsp<glm::vec2> house(walls(outline));
bool stuck = house.inside({1, 5});                                          // true
bool seen = house.sees({5, 5}, {9, 5});                                     // true: nothing solid between them
```

A `Linkage` stores the angles of the joints instead of the places of the solids, so its joints can't come apart. Here a motor holds an arm up:

```cpp
#include "atlas/physics/linkage.h"
#include "atlas/physics/pid.h"

Body3 upper;                                                    // hangs from the origin, 1 m long
upper.x = { 0, -0.5f, 0 };
upper.invMass = 1 / 2.0f;
upper.invMoments = 1.0f / boxMoments(2, { 0.05f, 0.5f, 0.05f });
Linkage arm;
int shoulder = arm.addHinge(-1, upper, { 0, 0, 0 }, { 0, 0, 1 });  // -1 is the world
arm.links[shoulder].most = 2.0f;                                // radians
Pid<float> motor = springDamperAndSum<float>(0.7f, 6);           // the moment about the shoulder, and how fast
// every step:
Link& joint = arm.links[shoulder];
joint.push = motor.push(1.5f - joint.angle, joint.speed, dt);
arm.step(dt);                                                   // now read joint.body to draw it
```

## Build and test

It needs CMake 3.22 and glm (`apt install libglm-dev` on Ubuntu). It does not need openFrameworks.

```
cmake -S physics -B build-physics
cmake --build build-physics --config Release
ctest --test-dir build-physics -C Release --output-on-failure
```

If CMake can't find glm, add `-DATLAS_GLM_DIR=<folder that holds glm/glm.hpp>` to the first line.

On Windows, get glm first, and tell CMake where it is. The other two lines stay the same.

```
git clone --depth 1 --branch 1.0.3 https://github.com/g-truc/glm C:/glm
cmake -S physics -B build-physics -DATLAS_GLM_DIR=C:/glm
```

If your own project includes `<windows.h>`, define `NOMINMAX` before it. Otherwise its `min` and `max` macros break `std::min` and `std::max`.

## How it is checked

GitHub builds the library and runs every test after each change: on Linux with g++ and clang++, and on Windows with Visual Studio 2022 and 2026, in Debug and Release.

- **Known answers**, worked out by hand.
- **A second method.** Overlaps are compared with plain geometry (is a corner inside, or do sides cross?), GJK and EPA with the gap test, contact points with the exact shape that two boxes share, the push in a hit with a step-by-step search, and each time step with its expected order of accuracy. Every hit must also keep momentum and angular momentum, and the pushes in a pile must obey the rules of contact. Every closest point is checked against the rule that proves it is the closest. A double pendulum is compared with its own equations, solved with RK4. Rays are compared with marching along them in safe steps. A hanging chain is compared with a catenary, and the implicit step with the equation that it solves. Neighbors in a flock are compared with testing everybody. The grid and the trees must give the same answers as testing everything. The closest points of two convex shapes are proven by a plane that fits between them, and a hull by finding that it is closed and that no point sticks out. The touches in a big pile are compared with testing every pair, and thousands of bullets at up to 2,000 m/s must stay on their side of a thin wall. `firstTouch` is compared with small steps, and with the exact sweep of two upright boxes. Winds are checked to let as much air out of any place as they let in, and drag is compared with the same motion in 100,000 tiny steps. Turning in 3-D is compared with Euler's equations, solved in much smaller steps. PID control is compared with its exact answers, and adaptive steps must close a long, thin orbit. Gravity with the tree is compared with adding up every pull, and three bodies must dance a known figure eight. A BSP tree is compared with asking every wall. Linkages are compared with the double pendulum's equations, with `World3`, and with the principle of virtual work for random trees of joints.
- **The browser app's numbers.** The files in [`tests/cases/`](tests/cases/) hold answers from the app's own JavaScript. The C++ must match them.

## Not here yet

Cloth that hits itself, friction in joints, cylinders and ellipsoids in `World3`, and solids made of several shapes. A ball or a capsule rolls forever on a level floor, because nothing slows its roll. A `Linkage` can't have closed loops, such as a four-bar linkage, and it doesn't hit anything by itself; `World3` does both. No example that draws uses `adaptive.h` yet.
