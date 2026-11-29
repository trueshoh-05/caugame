// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "skin/renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "skin/colors.hpp"
#include "skin/glyphs.hpp"

using namespace cau;

namespace skin {

std::string drawArena(const ArenaSim& sim, const Course& c, const Text& text, const Toast& toast, const std::string& bark) {
  constexpr int W = 76, H = 19;
  const Rect& b = sim.bounds();
  const double cw = b.w / W, ch = b.h / H;
  struct Cell { std::string glyph = " "; const char* fg = col::gray; const char* bg = ""; };
  std::vector<Cell> grid(static_cast<size_t>(W * H));
  auto put = [&](double x, double y, const std::string& g, const char* fg, const char* bg = "") {
    const int cx = static_cast<int>((x - b.x) / cw), cy = static_cast<int>((y - b.y) / ch);
    if (cx < 0 || cy < 0 || cx >= W || cy >= H) return;
    grid[static_cast<size_t>(cy * W + cx)] = {g, fg, bg};
  };
  // Floor dots and desks.
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if ((x * 7 + y * 13) % 17 == 0) grid[static_cast<size_t>(y * W + x)] = {kFloorDot, col::gray, ""};
  for (const Rect& d : sim.desks())
    for (double y = d.y + ch / 2; y < d.y + d.h; y += ch)
      for (double x = d.x + cw / 2; x < d.x + d.w; x += cw) put(x, y, kDesk, col::yellow);
  // Pickups, attendance, exit.
  for (const Pickup& p : sim.pickups()) {
    if (!p.active) continue;
    const Glyph g = pickupGlyph(p.type);
    if (!g.ch.empty()) put(p.x, p.y, g.ch, g.fg);
  }
  if (sim.attendanceActive()) put(sim.attendanceX(), sim.attendanceY(), "&", col::magenta);
  if (sim.hasExit()) {
    const std::string label = sim.exitLocked() ? "[503]" : "[SUBMIT]";
    for (size_t i = 0; i < label.size(); i++) put(sim.exitX() + (static_cast<double>(i) - label.size() / 2.0) * cw, sim.exitY() + ch, std::string(1, label[i]), sim.exitLocked() ? col::red : col::cyan);
  }
  // Papers.
  for (const Paper& p : sim.papers()) {
    if (!p.active) continue;
    const Glyph g = paperGlyph(sim.kindName(p.kind), p);
    put(p.x, p.y, g.ch, g.fg);
  }
  // Boss: a block of letters with its name.
  const Boss& boss = sim.boss();
  if (boss.alive) {
    const bool fin = boss.kind == "final_exam";
    const int rw = fin ? 3 : 2, rh = fin ? 2 : 1;
    const Glyph g = bossGlyph(boss);
    for (int dy = -rh; dy <= rh; dy++) for (int dx = -rw; dx <= rw; dx++) put(boss.x + dx * cw, boss.y + dy * ch, g.ch, g.fg, g.bg);
    if (boss.state == "warn") put(boss.tx, boss.ty + 8, "X", col::red);  // where the paper plane will land
  }
  // Shots and coffee.
  for (const Shot& s : sim.shots()) if (s.active) put(s.x, s.y, ";", col::cyan);
  for (const Shot& s : sim.enemyShots()) {
    if (!s.active) continue;
    const Glyph g = enemyShotGlyph(s.tex);
    put(s.x, s.y, g.ch, g.fg);
  }
  for (const Cup& cp : sim.cups()) {
    const double k = std::min(1.0, cp.t / 0.45);
    put(cp.sx + (cp.tx - cp.sx) * k, cp.sy + (cp.ty - cp.sy) * k, "o", col::yellow);
  }
  // Player.
  const PlayerState& pl = sim.player();
  const Glyph me = playerGlyph(pl);
  put(pl.x, pl.y - 6, me.ch, me.fg);
  // Deadline wall.
  const int wallCols = static_cast<int>((sim.wallX() - b.x) / cw);
  for (int y = 0; y < H; y++)
    for (int x = 0; x < std::min(W, wallCols); x++) {
      Cell& cell = grid[static_cast<size_t>(y * W + x)];
      cell.bg = sim.frozen() ? col::bgBlue : col::bgRed;
      if (x == wallCols - 1 && y == H / 2) { cell.glyph = "|"; cell.fg = col::white; }
    }

  // HUD.
  std::string out = "\x1b[H";
  const double sf = sim.sanity() / sim.sanityMax();
  const int bars = static_cast<int>(std::round(sf * 20));
  const double dl = std::max(0.0, sim.deadline());
  char clock[16];
  std::snprintf(clock, sizeof clock, "%d:%02d", static_cast<int>(dl) / 60, static_cast<int>(dl) % 60);
  out += std::string(col::gray) + c.id + ".cpp  " + col::reset;
  out += text.t("ui.sanity") + " [" + (sf > 0.5 ? col::green : sf > 0.25 ? col::yellow : col::red) + std::string(static_cast<size_t>(bars), '#') + col::gray + std::string(static_cast<size_t>(20 - bars), '-') + col::reset + "] " + fmtNum(sim.sanity());
  out += "   " + std::string(sim.late() ? col::red : sim.frozen() ? col::cyan : dl < 10 ? col::red : col::white) + col::bold;
  out += sim.late() ? text.t("ui.deadlinePassed") : (sim.frozen() ? text.t("ui.frozen") + " " : text.t("ui.deadline") + " ") + clock;
  out += std::string(col::reset) + "   " + col::yellow + text.t("questCard.components." + sim.stage().type) + " " + std::to_string(sim.stage().weight) + "%" + col::reset + "\x1b[K\n";
  if (boss.alive) {
    const int hb = static_cast<int>(std::round(boss.hp / boss.maxHp * 40));
    out += std::string(col::red) + text.t("enemies." + boss.kind) + " [" + std::string(static_cast<size_t>(hb), '=') + std::string(static_cast<size_t>(40 - hb), ' ') + "]" + col::reset;
  }
  out += "\x1b[K\n";
  out += std::string(col::gray) + "+" + std::string(W, '-') + "+" + col::reset + "\x1b[K\n";
  for (int y = 0; y < H; y++) {
    out += std::string(col::gray) + "|" + col::reset;
    for (int x = 0; x < W; x++) {
      const Cell& cell = grid[static_cast<size_t>(y * W + x)];
      out += cell.bg;
      out += cell.fg;
      out += cell.glyph;
      out += col::reset;
    }
    out += std::string(col::gray) + "|" + col::reset + "\x1b[K\n";
  }
  out += std::string(col::gray) + "+" + std::string(W, '-') + "+" + col::reset + "\x1b[K\n";
  out += sim.reloading() ? std::string(col::yellow) + text.t("ui.compiling") + col::reset : "; " + std::to_string(sim.clip()) + "/" + std::to_string(sim.clipMax());
  out += "   MacCoffee " + std::to_string(sim.maccoffee()) + "  Nescafe " + std::to_string(sim.nescafe());
  out += "   " + std::string(sim.assistUsed() ? col::gray : col::green) + "[H] " + text.t("ui.callProfessor") + col::reset;
  if (sim.shield() > 0) out += std::string("   ") + col::red + "Feynman" + col::reset;
  out += std::string("   ") + col::gray + "[X] " + text.t("ui.backToCampus") + col::reset + "\x1b[K\n";
  out += toast.text.empty() ? std::string() : std::string(col::tone(toast.tone)) + col::bold + toast.text + col::reset;
  out += "\x1b[K\n";
  out += bark + "\x1b[K";
  return out;
}

}  // namespace skin
