# Chains

A heavy ball on a chain, a bridge, and a windmill with a motor. Each one is a row of solids held together by joints.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) explains the ideas in the scene Joints and Chains.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\chains.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R chains --output-on-failure
```

## What to try

1. Press 1, 2, or 3 to choose a scene. Drag anything that moves, and press space to drop a crate at the mouse.
2. Press 1, and watch "worst gap in a joint". Lower "steps in a frame" to 1 and "passes" to 10, and press 1 again. The heavy ball now pulls its light chain apart.
3. Press 2, and lower "passes" to 3. The bridge no longer comes to rest.
4. Turn on "show pulls". Each circle shows how hard a joint pulls: 4 times the pull is twice as wide.
5. Press 3, and lower "motor" to 0. Nothing drives the windmill now.

## The code

- `src/chains.h` has the scenes, with no drawing.
- `src/main.cpp` draws them.
- `tests/test_chains.cpp` checks that the ball knocks the wall down, that shorter steps hold the chain together better, that the two ends of the bridge carry all of its weight, that it comes to rest, and that the motor keeps its speed.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
