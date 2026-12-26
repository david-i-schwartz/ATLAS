# Crate stack

A tower, a wall, and a pyramid of crates that stay up, and a heavy ball to knock them down.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) explains the ideas in three scenes: Resting and Stacking, Friction in a Hit, and Boxes That Hit in 3-D.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\crate_stack.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R crate_stack --output-on-failure
```

## What to try

1. Press 1, 2, or 3 for a tower, a wall, or a pyramid. Point at a crate, and press space to throw a ball at it.
2. Turn on "show forces". Each arrow is the push at one point that touches. The arrows get longer toward the ground, because each crate holds up all the ones above it.
3. Read "on the ground". When the crates rest, it is their whole weight.
4. Set friction to 0, and throw a ball at the pyramid.
5. Lower "passes" to 1. Each pass corrects every push once, so a tall tower needs several.
6. Turn "throw" up to 100, and turn off "look ahead". A fast ball can now pass through a crate, because it is on one side in one step and past it in the next.
7. Press p to pause, and n to move one step at a time.

## The code

- `src/crates.h` has the crates and the ball, with no drawing.
- `src/main.cpp` draws them.
- `tests/test_crates.cpp` checks that the stacks stay up, that the ground carries their weight, that a thrown ball knocks crates down, and that a fast ball goes through a crate only without look ahead.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
