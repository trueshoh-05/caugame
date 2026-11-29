// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// The units in a fight: the student, papers, bosses, shots, coffee cups and pickups.
// Plain data; ArenaSim (arena.hpp) moves them and decides what happens.
#pragma once
#include <string>

namespace cau {

struct Paper {
  bool active = false, primary = true;
  int kind = 0;
  double x = 0, y = 0, hp = 0, maxHp = 0, r = 6;
  double soggy = 0, soggyMult = 1, shotTimer = 0, jitter = 0, flash = 0, spawnT = 0, angle = 0;
};

struct Shot { bool active = false; int tex = 0; double x = 0, y = 0, vx = 0, vy = 0, life = 0, dmg = 0; };
struct Cup { int kind = 0; double sx = 0, sy = 0, tx = 0, ty = 0, t = 0; };
struct Pickup { bool active = false; std::string type; double x = 0, y = 0; };

struct Boss {
  bool alive = false;
  std::string kind;
  double hp = 0, maxHp = 0, x = 0, y = 0, r = 19;
  std::string state = "idle";
  double timer = 0, tx = 0, ty = 0, sx = 0, sy = 0, angle = 0, fireTimer = 0, summonTimer = 0;
  int phase = 1;
  double flash = 0, soggy = 0, soggyMult = 1;
};

struct PlayerState {
  double x = 0, y = 0, vx = 0, vy = 0;
  double dashTimer = 0, dashCooldown = 0, invuln = 0;
  double dashX = 0, dashY = 1;
  int facing = 1;
  double cx() const { return x; }
  double cy() const { return y - 11; }
};

// Enemy-shot textures, in the order the browser maps them.
enum ShotTex { TexStaple = 0, TexRedPen, TexBubbleA, TexBubbleB, TexBubbleC, TexBubbleD };

}  // namespace cau
