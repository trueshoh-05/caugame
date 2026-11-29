# CAU: Semester Survivor - Design

A top-down shooter for computer science students at Central Asian University (CAU), Tashkent.
You are a student, and your assignments come alive as angry paper, and you shoot them with your laptop on a map of the real campus. One semester is three courses, takes 15–25 minutes to complete, and ends with a
transcript with GPA in it.

Design goals:
1. **Recognisably CAU** Every screen has something only CAU students will understand/get: the portal's
   "No data" course pages, the professors' unique catchphrases, the guide paths, MacCoffee(all-nighter).
2. **Pure shooter game ** Move, shoot, dodge the papers. The humour is in
   names, dialog, and the interface.
3. **Short stages** A stage takes one to two minutes, so the game can be played on a phone while waiting in a queue for food in the canteen.

## Core loop

```
Campus → talk to a professor → quest card for course → enter the course's room
       → one stage per grade component → course grade → back to campus
After three courses → registrar (north-west building) → transcript + GPA
```

| Course | Professor | Room | Stages (grade weights) |
|---|---|---|---|
| Computer Programming | Prof. Admin Manzur | Computer lab (AE building) | CA 20 → Mid-term 10 → Projects 20 → Final 50 |
| Calculus for Engineers | Prof. Bezout Argminov | Lecture hall (main building, east wing) | CA 20 → Mid-term 30 → Final 50 |
| Engineering Physics | Metroman | Physics lab (east building) | Mid-term 40 → Final 60 |

The weights are those published on the CAU course portal(except Calculus).

## Rules

All numbers live in `src/data/enemies.json`.

- **Weight = size of the fight.** Each course has 4,000 points of paper health in total; a stage
  gets its weight's share. Continuous Assessment and Projects stages are waves of paper; midterms
  and finals are a single boss holding the whole share.
- **Deadline:** 20 s + 1.5 s per weight point. As it runs out, a red wall marked 23:59 sweeps in
  from the left and drains Sanity on contact.
- **Stage score (out of 100):** 70 for clearing it + up to 20 for Sanity left + 10 for finishing
  before the deadline − 5 for a missed attendance sheet.
- **Failing** (Sanity reaches 0) scores 40 × the share of paper destroyed and means a retake —
  except in Prof. Admin's course, where he passes you with 70.
- **Course grade** = stage scores weighted by the components → letter → grade points. Each course
  percent point earns one credit for laptop upgrades.

## Enemies

| Paper | Stage | Behaviour |
|---|---|---|
| Pop Quiz | CA | Small, fast, swarms |
| Homework | CA | Walks straight at you |
| Lab Report | CA | Slow, thick, shoots staples |
| Project | Projects | Bursts into 4 loose pages |
| Group Project | Projects | Bursts into 8 pages; three idle "teammates" stand next to you |
| Mid-term | Mid-term | Folds into a paper plane and dives at a marked spot, then fires a ring of A/B/C/D bubbles |
| Final | Final | Exam booklet in three phases: red-pen spirals, then extra answer sheets, then faster and chasing |

Each course draws the same enemies differently: compiler output for Programming, integral signs
for Calculus, free-body arrows for Physics.

## Professors

Professors are helpers. They give the quest, give tips, can be called once per stage, and can
never be damaged. They appear only under the nicknames shown in `src/data/professors.json`.

| Professor | Voice | Help (H) | Achievement |
|---|---|---|---|
| Prof. Admin Manzur | Warm, reassuring | *Stress detected*: +40 Sanity | *Curved*: pass his course without winning a stage |
| Prof. Bezout Argminov | Few words; formulas on a whiteboard and Uzbek asides | *Isometry*: for 5 s no paper can come closer | *Q.E.D.*: finish his final with full Sanity |
| Metroman | Adds "and whatnot" to about half his lines | *Time dilation*: freezes the deadline for 8 s | *Etc. and Whatnot*: hear it 50 times |

## Weapon, pickups, hazards

- **C++'s Semicolon:** 30-shot clip, 6 shots/s; reloading shows "compiling...", firing on empty
  shows `error: expected ';'`.
- **Coffee:** MacCoffee (splash, soggy paper moves at half speed) and Nescafe (bigger, saved
  automatically for bosses). Coffee points on campus refill it.
- **Pickups:** canteen food (+35 Sanity), deadline extension (freezes the wall 10 s), the Feynman
  Lectures (Physics only, blocks one hit).
- **Hazards:** the 23:59 wall; *Portal down* (the Submit portal shows 503 for 5 s if you clear the
  stage in the last seconds); *8 a.m. class* (slow until your first coffee); *Attendance sheet*
  (catch it before it floats away or lose 5); *Wi-Fi dead zone* (no minimap).
- **Upgrades** (bought with credits): SSD (faster reload), More RAM (45-shot clip), Bigger mug
  (wider splash), Dark Mode (cosmetic).

## Campus map

`src/data/campus.json` is a 130 × 144 tile grid traced from the official 2D campus plan
(`reference/campus_plan.png`), turned 41.8° so the main walkway runs up the screen, at 8 plan
pixels per tile. Building outlines are kept true to the plan. Corrections from students who know
the campus override the plan; they are listed in the file's `notes`:

- The long building north of the main complex is **Event Hall**, a separate, non-academic building.
- The red ribbon path on the plan is not on the map.
- There is no passage through the south side of the main building; the guide path ends at its door.

Walking from the south gate to the north-west building takes about 25 seconds.

## Art, sound and text

- Sprites are small pixel grids written in code (`src/art/`), coloured with the Endesga 32
  palette. The game ships no image or audio files apart from its app icons, which are drawn from
  the same sprite by `scripts/make-icons.mjs`.
- Sound effects are synthesised at runtime; music is a small chiptune sequencer that speeds up as
  the deadline approaches.
- All text is in `src/data/text/en.json`, `ru.json` and `uz.json`. Prof. Bezout's Uzbek asides
  stay in Uzbek in every language.

## Content code we followed

- **Harmless tone.** The weapon is a laptop, the projectiles are semicolons and coffee, the
  enemies are paper. No guns, no blood, no human targets.
- **No real names.** Professors appear only under their nicknames.
- **No accent or appearance jokes.** Dialog is never written with imitated pronunciation to avoid offending.
- **No logos.** MacCoffee, Nescafe and CAU appear as text only; all drawings are original.
- **Data, not code.** Adding a course, professor, enemy or room means editing `src/data/`, not
  the code.

## Not yet confirmed

These are placeholders in the data:

- Names of most buildings (only Architecture and Engineering and Event Hall are confirmed), and
  which building each course is really taught in.
- Calculus for Engineers grade weights (`confirmed: false` in `courses.json`).
- CAU's grading scale (letter boundaries in `courses.json`).
- Coffee and food spots and Wi-Fi dead zones.
