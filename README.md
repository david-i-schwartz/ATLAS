# ATLAS

Game programming examples in C++ from RIT's School of Interactive Games and Media, being rebuilt into one connected library.

**Status: early.** The graphics core ([`core/`](core/)) and the physics library ([`physics/`](physics/)) have first versions, and [ten examples](lessons/) use both: billiards, a crate stack, a ragdoll, rope and cloth, chains, flocks, sparks, a robot arm, stars, and a BSP level. No full lessons have been rebuilt yet.

## What this is

ATLAS began in 2016 as a collection of small, focused examples for learning game programming in C++: the language, math, graphics, physics, collision detection, data structures and algorithms. The originals are spread across about 720 repositories in the [IGME-RIT](https://github.com/IGME-RIT) organization, with an index at [bit.ly/programgames](https://bit.ly/programgames).

This repository rebuilds that material as a single library. Every topic states what it needs and what it teaches, so the topics form a skill tree you can follow from the basics to any topic.

For physics, math, and collision, a separate browser app, [Game Physics Tutorial](https://david-i-schwartz.github.io/engineeringification/game-physics/), does the teaching, and this repository holds the matching C++ examples. Students will see and change an idea in the browser, then read and write it in C++ here.

## How it is organized

ATLAS has three tracks that work together, plus the C++ language lessons.

| Track | What it covers |
|---|---|
| Concept examples and lessons | Physics, math, collision, data structures and AI. They draw through the graphics core and contain no graphics API code, so each one can focus on its idea. |
| Graphics core | One small API for shapes, cameras, input and time. It runs on two engines: openFrameworks and a Vulkan core. |
| Graphics path | Lessons that open the core up and teach how it works, in Vulkan. |
| C++ language | Console programs that teach the language itself. |

| Folder | Contents |
|---|---|
| [`core/`](core/) | The graphics core and its two engines |
| [`physics/`](physics/) | The physics library, with no graphics: time steps, overlap tests, contact points, bounce, spin, friction, stacking, joints, cloth, and more, in 2-D and 3-D |
| [`lessons/`](lessons/) | The examples and lessons, by track |
| [`tree/`](tree/) | The skill tree: one small data file per topic |

## Where the original material is

The IGME-RIT organization stays as the archive, unchanged. Each rebuilt example or lesson links to the original repositories it came from.

## Credits and licence

The original examples were written by RIT students, supervised by David I. Schwartz. Source files name their authors, and rebuilt examples and lessons keep those credits.

ATLAS is licensed under the GNU General Public License, version 3 or later, the same licence as the original examples. See [`LICENSE`](LICENSE).
