# Ragdoll

A body made of 11 capsules and 10 joints falls down a flight of stairs. The shoulders, hips, neck, and waist are ball joints, which stop when they bend or twist too far. The elbows and knees are hinges, which bend one way only.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) explains the ideas in two scenes: Joints and Chains, and Turning in 3-D.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\ragdoll.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R ragdoll --output-on-failure
```

## What to try

1. Press r to start again, and space to push the doll.
2. Turn on "show joints". Yellow is a ball joint, and blue is a hinge.
3. Read "worst gap in a joint". It is how far apart the two sides of a joint have come, in millimeters.
4. Turn "time" down to watch the fall slowly.
5. Turn "looser" up, and press r. The joints now bend farther than a real body can.
6. Turn "stiffness" to 0, and then up. It is how fast the turning dies out.

## The code

- `src/doll.h` has the body and the stairs, with no drawing.
- `src/main.cpp` draws them.
- `tests/test_doll.cpp` checks that the joints stay together, that they stop at their limits, and that the doll falls and comes to rest.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
