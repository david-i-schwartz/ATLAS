# Billiards

Balls on a table, seen from above. They slow down, bounce off the cushions, and hit each other. The balls do not spin.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) explains the ideas in two scenes: Billiard Balls, and Fewer Pairs to Test.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\billiards.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R billiards --output-on-failure
```

## What to try

1. Pull back from the white ball with the mouse, and let go. The empty circle shows where the white ball will be when it hits, and the arrow shows which way the other ball will go.
2. Press 2 for two balls. Hit the second one off center. With "bounce, ball" at 1, the two balls leave at a right angle.
3. Press 3 for the rack, and break it.
4. Press 4 for 300 balls, and read "pairs tested". Then press g to use a grid. The balls move the same way, with far fewer tests.

## The code

- `src/table.h` has the table, with no drawing.
- `src/main.cpp` draws it and reads the mouse and the keys.
- `tests/test_table.cpp` checks the aim, the angle after a hit, the energy, and that the grid finds the same hits as testing every pair.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
