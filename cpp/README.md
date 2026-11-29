# C++ game core

The rules and the arena fight of **CAU: Semester Survivor**, written in C++17. Phaser (TypeScript)
stays as the shell: it draws, plays sound, reads input and runs menus, the campus walk and saving.
Everything that decides what *happens* in a fight runs here.

| File | What it does |
|---|---|
| `src/json.*` | A small JSON reader (no third-party code) for the game's data files |
| `src/data.*` | Loads `src/data/*.json`: balance, courses, professors, rooms, campus |
| `src/rules.*` | Stages from grade components and `stageSizing`, scores, letters, GPA, credits, mercy pass, the `{tic}` dialog insertion |
| `src/campus.*` | Campus collision grid, building flood-fill from each `seed`, BFS reachability, walk time |
| `src/arena.*` | The fight: player movement and dash, semicolons and reloads, coffee splash and soggy, every paper behaviour, mid-term and final bosses, Deadline wall, pickups, attendance and portal-down hazards, professor assists, scoring |
| `src/rng.hpp` | Deterministic random numbers (seeded), so fights replay exactly in tests |
| `src/bindings.cpp` | The JavaScript API (Emscripten embind) |
| `tests/tests.cpp` | Native tests, including a scripted player clearing every stage of every course |

All numbers and text still come from `src/data/`, shared with the web game; nothing is duplicated.

## How it fits together

```
 Phaser scene (src/scenes/Arena.ts)            C++ core (WebAssembly)
 ─────────────────────────────────            ──────────────────────
 keyboard / mouse / touch ── input ────────▶  ArenaSim::step(dt, input)
 draw sprites  ◀──────── positions (typed arrays) ─┤
 sounds, shake, text  ◀── events ("sfx", "float", "toast", "bossPhase", "ended", ...)
```

The scene never decides game rules; it only renders. With `?core=ts` in the URL (or if the
WebAssembly fails to load) the game runs the original TypeScript arena instead.

## Terminal edition

`standalone/` turns the same core into a complete game played in a terminal: quests, every stage
and boss drawn as coloured characters, results, shop and transcript. `make_single_file.py` merges
the core, the game data (via `embed_data.py`) and `main.cpp` into one file,
`standalone/cau_semester_survivor.cpp`, that builds with any C++17 compiler and no libraries:

```bash
clang++ -std=c++17 -O2 cau_semester_survivor.cpp -o cau && ./cau      # macOS / Linux (g++ works too)
cl /std:c++17 /O2 /EHsc /utf-8 cau_semester_survivor.cpp              # Windows
```

WASD or arrows move, semicolons fire automatically, Space dashes, Q throws coffee, H calls the
professor, X leaves the room. Options: `--lang ru|uz`, `--reset`, `--bot` (a scripted player plays
a whole semester; CI uses it). After changing the core or the data, regenerate the file with
`python3 cpp/standalone/make_single_file.py`.

## Build and test

Native tests (any C++17 compiler + CMake):

```bash
npm run test:core
# or: cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/cau_tests
```

WebAssembly (needs the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html)):

```bash
source /path/to/emsdk/emsdk_env.sh
npm run build:core        # writes src/core/generated/cau_core.mjs
```

The generated file is committed, so `npm run dev` works without Emscripten installed.
Rebuild and commit it whenever you change C++; CI (`.github/workflows/cpp.yml`) runs the native
tests and fails if the committed build no longer matches the C++ source
(`scripts/core-fingerprint.mjs` compares stage plans and seeded fights).
