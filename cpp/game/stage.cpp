// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// One stage in real time: read the keys, step the simulation 30 times a second, draw the frame.
#include "game/game.hpp"

#include <chrono>
#include <cmath>
#include <map>
#include <thread>

#include "skin/renderer.hpp"
#include "skin/colors.hpp"
#include "ui/terminal.hpp"

using namespace cau;

StageResult Game::playStage(const Course& c, int stage) {
  const Professor& prof = data_.professor(c.professor);
  ArenaConfig cfg;
  cfg.courseId = c.id;
  cfg.stageIndex = stage;
  cfg.upgrades = save_.upgrades;
  cfg.firstCoffee = save_.firstCoffee;
  cfg.maccoffee = save_.maccoffee;
  cfg.nescafe = save_.nescafe;
  cfg.seed = rng_.next() | 1u;
  ArenaSim sim(data_, cfg);
  // Sprite sizes (pixels) of the web version's paper drawings, used for hit radii.
  const std::map<std::string, std::pair<int, int>> sizes = {
      {"quiz", {10, 12}}, {"homework", {14, 16}}, {"lab_report", {17, 19}}, {"loose_page", {10, 12}}, {"project", {19, 21}}, {"group_project", {28, 28}}};
  for (const auto& [k, wh] : sizes) sim.setSpriteSize(k, wh.first, wh.second);
  sim.invulnerable = false;

  skin::Toast toast{text_.t("questCard.components." + sim.stage().type) + " · " + std::to_string(sim.stage().weight) + "%", ToneAccent, 2.5};
  if (sim.eightAm()) toast = {text_.t("ui.eightAm"), ToneCyan, 3};
  std::string bark;
  double barkUntil = 0;
  double holdX = 0, holdY = 0, holdXUntil = 0, holdYUntil = 0;
  const double frame = 1.0 / 30;
  double t = 0;
  term::clear();
  term::hideCursor(true);
  auto last = std::chrono::steady_clock::now();
  while (!sim.ended()) {
    ArenaInput in;
    in.autoAim = true;  // semicolons fire at the nearest paper, like the phone version
    if (bot_) {
      const double a = t / 1.4;
      in.moveX = (std::sin(a) >= 0 ? 1 : -1) * 0.8;
      in.moveY = std::cos(a * 3) * 0.3;
      sim.invulnerable = true;
      sim.autoSubmit = true;
    } else {
      // Terminals send key repeats rather than "held" state, so each press holds a direction briefly.
      for (int k = term::readKey(); k >= 0; k = term::readKey()) {
        switch (k) {
          case 'a': case 'A': case 1000 + 'D': holdX = -1; holdXUntil = t + 0.45; break;
          case 'd': case 'D': case 1000 + 'C': holdX = 1; holdXUntil = t + 0.45; break;
          case 'w': case 'W': case 1000 + 'A': holdY = -1; holdYUntil = t + 0.45; break;
          case 's': case 'S': case 1000 + 'B': holdY = 1; holdYUntil = t + 0.45; break;
          case ' ': in.dash = true; break;
          case 'q': case 'Q': in.coffee = true; break;
          case 'h': case 'H': in.help = true; break;
          case 'r': case 'R': in.reload = true; break;
          case 'x': case 'X': case 27: {
            term::hideCursor(false);
            StageResult left;
            left.score = -1;  // left the room: nothing recorded
            return left;
          }
          default: break;
        }
      }
      const double mx = t < holdXUntil ? holdX : 0, my = t < holdYUntil ? holdY : 0;
      const double len = std::hypot(mx, my);
      in.moveX = len > 0 ? mx / len : 0;
      in.moveY = len > 0 ? my / len : 0;
    }
    sim.step(frame / 2, in);
    ArenaInput keepMoving;
    keepMoving.autoAim = true;
    keepMoving.moveX = in.moveX;
    keepMoving.moveY = in.moveY;
    sim.step(frame / 2, keepMoving);
    t += frame;
    for (const Event& e : sim.takeEvents()) {
      if (e.type == Ev::Toast) {
        toast = {text_.t(e.key, {{"n", fmtNum(e.a)}, {"total", fmtNum(e.b)}}), e.tone, t + 2.2};
      } else if (e.type == Ev::Bark) {
        const Line l = oneLine(prof.id, e.key);
        countTics(l, prof);
        bark = std::string(col::yellow) + prof.displayName + col::reset + ": " + formatLine(l);
        barkUntil = t + 3.5;
      } else if (e.type == Ev::Cleared) {
        toast = {text_.t(e.a > 0 ? "ui.portalDown" : "ui.stageCleared") + "  ↑ " + text_.t("ui.submit"), e.a > 0 ? ToneRed : ToneGreen, t + 4};
      }
    }
    if (!bot_ || static_cast<int>(t * 30) % 15 == 0) term::write(skin::drawArena(sim, c, text_, toast.until > t ? toast : skin::Toast{}, barkUntil > t ? bark : std::string()));
    // Real-time pacing (the bot runs fast).
    if (!bot_) {
      const auto next = last + std::chrono::milliseconds(33);
      std::this_thread::sleep_until(next);
      last = std::max(next, std::chrono::steady_clock::now() - std::chrono::milliseconds(100));
    }
  }
  save_.maccoffee = sim.maccoffee();
  save_.nescafe = sim.nescafe();
  if (sim.firstCoffeeTaken()) save_.firstCoffee = true;
  term::hideCursor(false);
  term::sleepMs(bot_ ? 50 : 700);
  return sim.result();
}
