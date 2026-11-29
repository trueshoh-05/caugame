# CAU: Semester Survivor

*Unofficial student game, not affiliated with Central Asian University.*

**Play: [causurvivor.uz](https://causurvivor.uz)** — in the browser, on a computer or a phone.

A top-down shooter set on the campus of Central Asian University (CAU), Tashkent. You are a
computer science student; your assignments come alive as angry paper, and you shoot them with
your laptop. Professors hand out the quests and help you; they can never be hit. One semester is
three courses — Computer Programming, Calculus for Engineers and Engineering Physics — each built
from its real grade components, and ends with a transcript and a GPA.

The game design is in [`DESIGN.md`](DESIGN.md).

## How to play

| | Computer | Phone (landscape) |
|---|---|---|
| Move | WASD or arrow keys | Left thumb: joystick |
| Fire semicolons | Aim with the mouse, hold left click | Automatic, at the nearest paper |
| Throw coffee | Right click or Q | Coffee button |
| Dash | Space | Dash button |
| Talk / enter / submit | E | Button on the right |
| Call the professor (once per stage) | H | Help button |
| Reload | R | — |

Talk to the professor with the **!** above their head, accept the quest, and walk into the
course's room. Each grade component is one stage: clear it before the 23:59 wall reaches you, then
submit. After all three courses, collect your transcript in the north-west building.

On an iPhone, *Share → Add to Home Screen* runs the game full screen without the browser bars.

## How it is built

- **Game core — C++17** ([`cpp/`](cpp/README.md)). The rules (stages, scores, grades), the campus
  maths and the whole arena fight are written in C++ and compiled to WebAssembly with Emscripten,
  so the browser runs the same code that the native tests check. The same core also runs as a
  complete text-mode game in the terminal.
- **Shell — TypeScript + [Phaser 3](https://phaser.io)**, built with [Vite](https://vitejs.dev).
  It draws what the C++ simulation reports, plays sound, reads keyboard, mouse and touch input,
  and runs the menus, the campus walk and saving (in the browser's local storage).
- **Content is data.** The map, courses, professors, every balance number, the arena rooms and
  all text (English, Russian, Uzbek) are JSON files in `src/data/`. Adding a course or an enemy
  does not need new code.
- **No asset files.** Sprites are pixel grids written in code, sound is synthesised at runtime,
  and music is a small step sequencer.

## Project structure

```
src/
  main.ts            starts the game: loads the C++ core, then Phaser
  scenes/            one file per screen: Menu, Campus, Arena, Results, Transcript, HUD, Dialog, ...
  systems/           input, audio, saving, languages, map building, grades, stages, analytics
  core/              loads the WebAssembly core; generated/ holds the compiled C++ (committed)
  art/               pixel-art sprites, paper enemies, room drawing, the colour palette
  data/              campus map, courses, professors, balance, rooms, text in three languages
cpp/                 the C++ game, one folder per part (details in cpp/README.md)
  skin/              terminal look: colours, characters, drawing a frame
  units/             the fight: student, papers, bosses, weapons, pickups, hazards
  map/               the campus map: blocked tiles, buildings, paths
  rules/             stages, scoring and grades, professors' verbal tics
  data/              loading the JSON data; the data built into the terminal game
  game/              the terminal game: menus, dialogue, stages, results, main()
  ui/                terminal input and output, languages, the save file
  core/              shared: JSON reader, random numbers, maths helpers
  web/, tests/, tools/   WebAssembly bindings, native tests, build scripts
tests/               browser tests (Playwright)
public/              app manifest and icons (lets phones install the game full screen)
reference/           the official campus plan the map was traced from
scripts/             build helpers: one-file HTML build, app icons, core check for CI
.github/workflows/   deploy to GitHub Pages; build and test the C++ core
```

Why some of these exist:

- **`tests/` and `cpp/tests/`** — the game has many moving parts (map, doors, three courses,
  scoring, phone controls). The tests play the game automatically, so a change that breaks
  something is caught before it reaches the site. The browser tests drive the real game through
  a debug handle (`window.__game`, only active in development or with `?debug`).
- **`.github/workflows/`** — every push to `main` builds the game and publishes it to
  causurvivor.uz; the C++ workflow runs the native tests and checks that the committed
  WebAssembly was rebuilt after the last C++ change.
- **`src/core/generated/`** — the compiled C++ is committed, so the game builds with only
  Node.js installed; Emscripten is needed only when the C++ changes.
- **`reference/`** — the source of the map. In development, the **M** key lays the rotated plan
  over the map to check the tracing.
- **`src/scenes/ArenaTs.ts`** — the original TypeScript version of the arena, used if the
  WebAssembly fails to load (or with `?core=ts`).

## Running it locally

Needs [Node.js](https://nodejs.org) 20 or newer.

```bash
npm install
npm run dev            # http://localhost:5173, with the debug handle and the M overlay
npm run build          # type-check and build into dist/
npm run preview        # serve the build
npm test               # browser tests
npm run test:core      # native C++ tests (needs CMake and a C++17 compiler)
npm run build:core     # recompile the C++ core to WebAssembly (needs Emscripten)
npm run build:single   # the whole game as one HTML file: dist-single/cau-semester-survivor.html
```

The terminal edition needs only a C++17 compiler: `cd cpp && make && ./cau` (see
[`cpp/README.md`](cpp/README.md) for CMake, Visual Studio and the one-file version).

## Analytics

The public site counts visits and a few anonymous game milestones (game started, course accepted,
stage cleared or failed, course and semester completed) with
[GoatCounter](https://www.goatcounter.com). No cookies, no names. Counting is off in development,
in tests and in the one-file build; settings are in `src/data/analytics.json`.

## AI assistance

This project was built with the help of **Claude** (Anthropic's AI assistant, used through Claude
Code). In line with the course's academic-integrity rules, this is what it did and what we did.

**Written with Claude:**
- the source code: the C++ game (`cpp/`: the core and the terminal edition), the TypeScript/Phaser
  browser version (`src/`), and the tests (`tests/`, `cpp/tests/`);
- the campus map grid (`src/data/campus.json`), traced from the official campus plan;
- making the game run on the web: the WebAssembly build, the one-file build, the installable phone
  app, and the GitHub Pages deployment;
- part of the in-game text, and the Russian and Uzbek translations.

**By our team:**
- the game idea, the design decisions and what to build next;
- knowledge of the campus and its corrections (Avicenna Hall, Event Hall, the canteen, the
  dormitory, coffee spots, Wi-Fi dead zones, no passage through the main building);
- playing and testing the game, finding and reporting bugs, and checking every fix;
- the domain (causurvivor.uz), the hosting setup and analytics;
- studying the code so that each of us can explain it.

Every source file starts with a comment pointing to this section.

## Credits and licences

| What | Source | Licence |
|---|---|---|
| Game engine | [Phaser 3](https://phaser.io) | MIT |
| Build tool | [Vite](https://vitejs.dev) | MIT |
| C++ to WebAssembly compiler (build time) | [Emscripten](https://emscripten.org) | MIT / NCSA |
| Font | [Noto Sans Mono](https://fonts.google.com/noto/specimen/Noto+Sans+Mono), loaded from Google Fonts | SIL Open Font License |
| Colour palette | [Endesga 32](https://lospec.com/palette-list/endesga-32) | Free to use |
| Visit counting | [GoatCounter](https://www.goatcounter.com) | Hosted service |
| Campus layout | Traced from the official CAU campus plan | — |
| Sprites, sound, music, text | Original, part of this project | — |

Professors appear only under in-game nicknames. MacCoffee, Nescafe and CAU appear as text only;
there are no logos in the game.
