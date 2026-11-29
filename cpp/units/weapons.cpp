// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Weapons: semicolon shots with auto-aim and reloads, coffee cups and their splash, enemy shots.
#include "units/arena.hpp"

#include <algorithm>
#include <cmath>

#include "core/math_utils.hpp"

namespace cau {

bool ArenaSim::aimPoint(const ArenaInput& in, double& ax, double& ay) const {
  if (!in.autoAim) {
    if (!in.hasAim) return false;
    ax = in.aimX;
    ay = in.aimY;
    return true;
  }
  bool found = false;
  double bd = A_["autoAimRange"].num(260);
  for (const Paper& p : papers_) {
    if (!p.active || p.spawnT > 0) continue;
    const double d = std::hypot(p.x - pl_.cx(), p.y - pl_.cy());
    if (d < bd) { bd = d; ax = p.x; ay = p.y; found = true; }
  }
  if (boss_.alive && boss_.state != "warn") {
    const double d = std::hypot(boss_.x - pl_.cx(), boss_.y - pl_.cy());
    if (d < bd + 60) { ax = boss_.x; ay = boss_.y; found = true; }
  }
  return found;
}

void ArenaSim::fire(double dt, const ArenaInput& in) {
  const Json& semi = B_["ammo"]["semicolon"];
  fireCd_ = std::max(0.0, fireCd_ - dt);
  if (reload_ > 0) {
    reload_ -= dt;
    if (reload_ <= 0) { clip_ = clipMax_; sfx("pickup", 0.7); }
    return;
  }
  double tx = 0, ty = 0;
  const bool target = aimPoint(in, tx, ty);
  const bool wants = in.autoAim ? target : in.fireHeld;
  if (!wants || !target || fireCd_ > 0) return;
  if (clip_ <= 0) {
    if (now_ - lastEmpty_ > 0.9) {
      floatText(pl_.x, pl_.y - 26, "@ui.emptyClip", ToneRed);
      lastEmpty_ = now_;
      sfx("empty");
    }
    reload_ = reloadTime_;
    sfx("reload");
    return;
  }
  auto it = std::find_if(shots_.begin(), shots_.end(), [](const Shot& s) { return !s.active; });
  if (it == shots_.end()) return;
  const double ang = std::atan2(ty - pl_.cy(), tx - pl_.cx());
  const double speed = semi["projectileSpeed"].num(260);
  *it = Shot{true, 0, pl_.cx(), pl_.cy(), std::cos(ang) * speed, std::sin(ang) * speed, 1.6, semi["damage"].num(10)};
  pl_.facing = std::cos(ang) >= 0 ? 1 : -1;
  fireCd_ = 1 / semi["shotsPerSecond"].num(6);
  clip_--;
  sfx("shoot", 0.9 + rng_.uniform() * 0.2);
  if (clip_ == 0) { reload_ = reloadTime_; sfx("reload"); }
}

void ArenaSim::throwCoffee(const ArenaInput& in) {
  const bool useNes = ammoNes_ > 0 && (boss_.alive || ammoMac_ <= 0);
  int kind = useNes ? 1 : ammoMac_ > 0 ? 0 : -1;
  if (kind < 0) { floatText(pl_.x, pl_.y - 26, "☕ 0", ToneRed); sfx("empty"); return; }
  double tx = 0, ty = 0;
  if (!aimPoint(in, tx, ty)) { tx = pl_.x + pl_.facing * 60; ty = pl_.cy(); }
  const double range = A_["coffeeThrowRange"].num(140);
  const double dx = tx - pl_.cx(), dy = ty - pl_.cy(), d = std::hypot(dx, dy);
  if (d > range) { tx = pl_.cx() + dx / d * range; ty = pl_.cy() + dy / d * range; }
  (kind == 1 ? ammoNes_ : ammoMac_)--;
  cups_.push_back({kind, pl_.cx(), pl_.cy(), tx, ty, 0});
  sfx("throw");
}

void ArenaSim::splash(const Cup& c) {
  const Json& ammo = B_["ammo"][c.kind == 1 ? "nescafe" : "maccoffee"];
  const double R = ammo["splashRadius"].num() * splashMult_;
  emit(Ev::Splash, c.kind == 1 ? "nescafe" : "maccoffee", c.tx, c.ty, R);
  sfx("splash");
  for (Paper& p : papers_) {
    if (!p.active) continue;
    if (std::hypot(p.x - c.tx, p.y - c.ty) <= R + p.r) {
      p.soggy = ammo["soggy"]["seconds"].num();
      p.soggyMult = ammo["soggy"]["speedMultiplier"].num(1);
      damagePaper(p, ammo["damage"].num());
    }
  }
  if (boss_.alive && std::hypot(boss_.x - c.tx, boss_.y - c.ty) <= R + boss_.r) {
    boss_.soggy = ammo["soggy"]["seconds"].num();
    boss_.soggyMult = ammo["soggy"]["speedMultiplier"].num(1);
    damageBoss(ammo["damage"].num());
  }
  emit(Ev::Shake, "", 0, 0, 80, 0.003);
}

void ArenaSim::enemyShot(double x, double y, double ang, double speed, double dmg, int tex) {
  auto it = std::find_if(eshots_.begin(), eshots_.end(), [](const Shot& s) { return !s.active; });
  if (it == eshots_.end()) return;
  *it = Shot{true, tex, x, y, std::cos(ang) * speed, std::sin(ang) * speed, 6, dmg};
}

bool ArenaSim::inDesk(double x, double y) const {
  for (const Rect& d : desks_) if (x >= d.x && x <= d.x + d.w && y >= d.y - 4 && y <= d.y + d.h) return true;
  return false;
}

bool ArenaSim::outside(double x, double y) const {
  const Rect& b = bounds_;
  return x < b.x - 4 || y < b.y - 12 || x > b.x + b.w + 4 || y > b.y + b.h + 4;
}

void ArenaSim::updateShots(double dt) {
  for (Shot& s : shots_) {
    if (!s.active) continue;
    s.life -= dt;
    const double ox = s.x, oy = s.y;
    const double x = ox + s.vx * dt, y = oy + s.vy * dt;
    s.x = x;
    s.y = y;
    // Bosses tower over the desks: in boss stages semicolons fly over them (desks still shield the player).
    if (s.life <= 0 || outside(x, y) || (!boss_.alive && inDesk(x, y))) { s.active = false; continue; }
    // Swept test along this frame's path, so papers right on top of the player still get hit.
    const double sx = x - ox, sy = y - oy;
    double len2 = sx * sx + sy * sy;
    if (len2 == 0) len2 = 1;
    auto segDist = [&](double cx, double cy) {
      const double k = clamp(((cx - ox) * sx + (cy - oy) * sy) / len2, 0, 1);
      return std::hypot(ox + sx * k - cx, oy + sy * k - cy);
    };
    bool hit = false;
    for (Paper& p : papers_) {
      if (!p.active || p.spawnT > 0) continue;
      if (segDist(p.x, p.y) < p.r + 3) { damagePaper(p, s.dmg); hit = true; break; }
    }
    if (!hit && boss_.alive && boss_.state != "warn" && boss_.state != "dive" && segDist(boss_.x, boss_.y) < boss_.r + 3) { damageBoss(s.dmg); hit = true; }
    if (hit) s.active = false;
  }
  for (Shot& s : eshots_) {
    if (!s.active) continue;
    s.life -= dt;
    s.x += s.vx * dt;
    s.y += s.vy * dt;
    // Shots launched from above a desk (boss) get a moment to clear it before desks count as cover.
    if (s.life <= 0 || outside(s.x, s.y) || (s.life < 5.7 && inDesk(s.x, s.y))) { s.active = false; continue; }
    if (std::fabs(pl_.cx() - s.x) < 6 && std::fabs(pl_.cy() - s.y) < 9 && (pl_.invuln <= 0 || shield_ > 0)) {
      damagePlayer(s.dmg);
      s.active = false;
    }
  }
}

void ArenaSim::updateCups(double dt) {
  const double fl = A_["coffeeFlightSeconds"].num(0.45);
  std::vector<Cup> landed;
  for (Cup& c : cups_) c.t += dt;
  auto it = std::remove_if(cups_.begin(), cups_.end(), [&](const Cup& c) {
    if (c.t < fl) return false;
    landed.push_back(c);
    return true;
  });
  cups_.erase(it, cups_.end());
  for (const Cup& c : landed) splash(c);
}

}  // namespace cau
