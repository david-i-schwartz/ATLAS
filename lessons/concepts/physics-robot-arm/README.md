# Robot arm

A robot arm and a crane. Motors push on the joints until the hand, or the load, is where you want it.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) has no scene for this yet. Its scene Joints and Chains explains joints that are solved one by one. These joints are stored as angles, so they can't come apart.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\robot-arm.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R robot-arm --output-on-failure
```

## What to try

1. Click on the ground to move the goal, and use "goal height" to raise it. The motors find their own way, with no table of moves.
2. Lower "strongest push" to 400, and move the goal far out. The shoulder is now too weak to hold the arm up. The top line shows how hard it pushes.
3. Raise "quickness" to 12, and then lower it to 1.
4. Press space to shove the weight.
5. Press 2 for the crane. Click to move the cart, and then turn off "calm the crane" and click again. The load now swings for a long time.

## The code

- `src/arm.h` has the scenes, with no drawing.
- `src/main.cpp` draws them.
- `tests/test_arm.cpp` checks that the hand reaches its goals, that the shoulder holds up just the weight of the arm, that a weak arm fails, and that the crane calms its load.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
