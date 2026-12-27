# Flocks

Characters that decide for themselves where to go: a flock, a chase, and a crowd.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) explains the ideas in the scene Steering and Flocks.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\flocks.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R flocks --output-on-failure
```

## What to try

1. Hold the mouse button to be a hawk. The birds fly away from it.
2. Set "align" to 0. The birds stop going the same way. Then try "gather" and "apart".
3. Turn on "what one sees". One bird steers only by the others inside its larger circle.
4. Press 2. Red goes to where blue is, and yellow goes to where blue will be. Watch who catches blue more often.
5. Press 3, and move the mouse. Everybody goes there, slows down, and keeps out of each other's way.

## The code

- `src/crowd.h` has the scenes, with no drawing.
- `src/main.cpp` draws them.
- `tests/test_flocks.cpp` checks that a flock forms, that it does not without "align", that nobody ends up inside a post or a wall, that birds leave the hawk, that aiming ahead catches more, and that the crowd stops at its goal.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
