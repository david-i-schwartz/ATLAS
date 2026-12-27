# BSP level

A level that you can walk around in. Its walls are drawn from back to front, with no depth test, and the same tree tells what the guards can see and where your shots land.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) has no scene for this yet.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\bsp-level.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R bsp-level --output-on-failure
```

## What to try

1. Walk with the arrow keys, and drag to turn. The map shows the order of the walls: blue is drawn first, and red last.
2. Move "part that is drawn" up slowly from 0. The far walls come first, and the near ones cover them.
3. Turn on "draw front to back". Now the far walls cover the near ones.
4. A guard turns red when it can see you. Hide behind a pillar.
5. Press space to shoot. The ray stops at the first wall and leaves a mark.

## The code

- `src/level.h` has the level, the player, and the guards, with no drawing.
- `src/main.cpp` draws it.
- `tests/test_level.cpp` checks what is solid, that sight agrees with asking every wall, that the player never goes into a wall, and that shots stop at the first wall.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
