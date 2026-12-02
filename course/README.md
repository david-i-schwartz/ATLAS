# Course material

Teaching material that uses ATLAS but is not a lesson in the skill tree.

| Folder | What | Status |
|---|---|---|
| `igme309/` | IGME 309 (DSA2): 29 openFrameworks examples, a test harness, an OF API stub and 19 unit tests. All examples draw through `igme309/igme/draw.h`, the first draft of the graphics core (see `core/API-DRAFT.md`). | Builds and passes against the stub in CI; not yet built with real openFrameworks. |

Course examples may call openFrameworks directly where the lesson rules in `CLAUDE.md` would forbid it, because they are a course, not concept lessons. The gap between what they need and what `draw.h` gives is exactly the core's to-do list.
