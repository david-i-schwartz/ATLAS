# Rope and cloth

A flag in the wind, a cloth that falls on a ball, and a rope with a weight. Each one is a net of points joined by springs, and there are three ways to step it.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) explains the ideas in the scene Ropes and Cloth From Springs.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\rope_cloth.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R rope_cloth --output-on-failure
```

## What to try

1. Press 1, 2, or 3 to choose a scene. Drag a point to pull it, and press k to let go of everything that is held.
2. Press m to change the way it steps, and read "steps in a frame". Plain springs need many short steps. The other two ways take 4.
3. With plain springs, raise "stiffness". 4 times as stiff takes about twice as many steps.
4. With fixed lengths, lower "passes" to 1. The rope with a weight now stretches.
5. Turn on "show the threads". Blue is at rest, and red is stretched by 5% or more.

## The code

- `src/threads.h` has the scenes, with no drawing.
- `src/main.cpp` draws them. The core has no triangles in 3-D, so each square of cloth is a flat box.
- `tests/test_threads.cpp` checks that the flag blows out and hangs down, that no point goes into the ball, that the rope keeps its length in all three ways, and how the number of steps grows with stiffness.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
