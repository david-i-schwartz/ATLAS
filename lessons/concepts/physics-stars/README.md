# Stars

Two galaxies that pass each other, a sun with planets, and a cloud that falls in on itself. Every body pulls on every other one.

The [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/) has no scene for this yet.

## Build and run it

Follow [the steps in `core/README.md`](../../../core/README.md#building). Then run `bin\stars.exe` from this folder.

The tests need no window and no openFrameworks:

```
cmake -S . -B build-check -DATLAS_ENGINE=stub
cmake --build build-check
ctest --test-dir build-check -R stars --output-on-failure
```

## What to try

1. Watch the two galaxies pass. Their middles pull long tails of stars out of each other.
2. Move "wide". At 0 the program adds up every pull. At 0.5 it adds up far fewer, and the top lines show how far off that is and how long a step takes.
3. Raise "stars at the start" to 3000, and press 1. Then compare "wide" at 0 and at 0.5 again.
4. Press 2 for the planets. The last one has a small moon, whose trail winds around that of its planet.
5. Press 3 for a cloud. Nothing holds it up, so it falls in, and some of its stars fly out.

## The code

- `src/sky.h` has the scenes, with no drawing.
- `src/main.cpp` draws them.
- `tests/test_sky.cpp` checks the planets against Kepler's third law, that the moon stays with its planet, that the galaxies keep their shape until they meet, that the cloud falls in, and that the tree saves most of the work.

The physics comes from the library in [`physics/`](../../../physics/). This is new code, not a port of an older example.
