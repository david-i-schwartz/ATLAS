# Sparks, smoke, and snow

Many small things that don't touch each other. They move with gravity, drag, and wind.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) explains the ideas in the scene Sparks, Smoke, and Wind.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\sparks.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R sparks --output-on-failure
```

## What to try

1. Hold the mouse button to move the source, and press space for 300 at once.
2. Press 2 for smoke, and turn on "swirl at the mouse". The smoke bends around the mouse.
3. Turn on "show the wind", and raise "gusts".
4. Press 3 for snow, and move "breeze". Snow has a lot of drag, so it soon moves sideways as fast as the air does.
5. Lower "drag" for the snow. It now falls much faster.

## The code

- `src/air.h` has the scenes, with no drawing.
- `src/main.cpp` draws them.
- `tests/test_sparks.cpp` checks that sparks bounce and die on time, that smoke and snow reach the speed that drag allows, and that a swirl carries smoke around in a circle.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
