// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Paper enemies: spawning, waves, chasing the student, taking damage and tearing apart.
#include "units/arena.hpp"

#include <algorithm>
#include <cmath>

#include "core/math_utils.hpp"

namespace cau {

Paper* ArenaSim::spawnPaper(const std::string& kind, double x, double y, double hp, bool primary) {
  auto it = std::find_if(papers_.begin(), papers_.end(), [](const Paper& p) { return !p.active; });
  if (it == papers_.end()) return nullptr;
  const EnemyDef& d = data_.enemy(kind);
  Paper& p = *it;
  p = Paper{};
  p.active = true;
  p.primary = primary;
  p.kind = data_.enemyIndex(kind);
  p.x = x;
  p.y = y;
  p.hp = p.maxHp = hp > 0 ? hp : d.hp;
  p.shotTimer = (d.shoots ? d.shotEvery : 2) * (0.5 + rng_.uniform() * 0.5);
  p.jitter = rng_.uniform() * kPi * 2;
  p.spawnT = 0.35;
  p.r = spriteR_[static_cast<size_t>(p.kind)];
  if (d.idleTeammates > 0 && !teammatesShown_) {
    teammatesShown_ = true;
    emit(Ev::Teammates, "", pl_.x - 30, bounds_.y + bounds_.h - 12, d.idleTeammates);
    toast("ui.teammatesNote", ToneDim);
  }
  return &p;
}

Paper* ArenaSim::spawnPaperAtRandomSpawn(const std::string& kind, double hp) {
  const auto& s = room_.spawns[static_cast<size_t>(rng_.uniform() * room_.spawns.size())];
  return spawnPaper(kind, s.first * kTile + 8 + rng_.between(-10, 10), s.second * kTile + 8 + rng_.between(-6, 6), hp, true);
}

void ArenaSim::nextWave() {
  waveIdx_++;
  if (waveIdx_ >= static_cast<int>(stage_.waves.size())) { onCleared(); return; }
  queue_ = stage_.waves[static_cast<size_t>(waveIdx_)];
  for (size_t i = queue_.size(); i > 1; i--) std::swap(queue_[i - 1], queue_[static_cast<size_t>(rng_.uniform() * i)]);
  spawnCd_ = 0;
  sfx("ding");
  toast("ui.wave", ToneAccent, waveIdx_ + 1, static_cast<double>(stage_.waves.size()));
}

void ArenaSim::damagePaper(Paper& p, double dmg) {
  if (!p.active || p.spawnT > 0) return;
  const double real = std::min(dmg, p.hp);
  p.hp -= dmg;
  p.flash = 0.06;
  if (p.primary) destroyed_ += real;
  floatText(p.x, p.y - p.r * 1.3, "-" + std::to_string(static_cast<int>(dmg)), ToneText, 6);
  if (p.hp > 0) { sfx("hit"); return; }
  emit(Ev::Shred, "", p.x, p.y, p.maxHp >= 100 ? 16 : 7);
  sfx("tear", 0.8 + rng_.uniform() * 0.4);
  const EnemyDef& d = data_.enemies()[static_cast<size_t>(p.kind)];
  const double x = p.x, y = p.y;
  p.active = false;
  for (int i = 0; i < d.onDeathCount; i++) {
    const double a = static_cast<double>(i) / d.onDeathCount * kPi * 2;
    spawnPaper(d.onDeathSpawn, x + std::cos(a) * 10, y + std::sin(a) * 10, 0, false);
  }
  if (rng_.uniform() < A_["dropChance"].num()) addPickup("maccoffee", x, y);
}

void ArenaSim::updatePapers(double dt) {
  const double px = pl_.cx(), py = pl_.cy();
  const Rect& b = bounds_;
  for (Paper& p : papers_) {
    if (!p.active) continue;
    if (p.spawnT > 0) { p.spawnT -= dt; continue; }
    if (p.soggy > 0) { p.soggy -= dt; if (p.soggy <= 0) p.soggyMult = 1; }
    if (p.flash > 0) p.flash -= dt;
    const EnemyDef& d = data_.enemies()[static_cast<size_t>(p.kind)];
    const double dx = px - p.x, dy = py - p.y;
    double dist = std::hypot(dx, dy);
    if (dist == 0) dist = 1;
    const double sp = d.speed * p.soggyMult;
    double ang = std::atan2(dy, dx);
    if (d.behaviour == "swarm_chase") ang += std::sin(elapsed_ * 3 + p.jitter) * 0.7;
    double vx = std::cos(ang) * sp, vy = std::sin(ang) * sp;
    // Separation so swarms spread out.
    for (const Paper& q : papers_) {
      if (&q == &p || !q.active) continue;
      const double sx = p.x - q.x, sy = p.y - q.y, sd = sx * sx + sy * sy, mn = p.r + q.r;
      if (sd < mn * mn && sd > 0.01) {
        const double k = (mn - std::sqrt(sd)) * 6;
        vx += sx * k / mn;
        vy += sy * k / mn;
      }
    }
    if (isometry_ > 0) {
      // Prof. Bezout's Isometry: no paper may come any closer.
      const double ux = dx / dist, uy = dy / dist, toward = vx * ux + vy * uy;
      if (toward > 0) { vx -= toward * ux; vy -= toward * uy; }
    }
    p.x = clamp(p.x + vx * dt, b.x + 4, b.x + b.w - 4);
    p.y = clamp(p.y + vy * dt, b.y - 6, b.y + b.h - 4);
    p.angle = std::sin(elapsed_ * 6 + p.jitter) * 8;
    if (d.behaviour == "chase_and_shoot" && d.shoots) {
      p.shotTimer -= dt;
      if (p.shotTimer <= 0 && dist < 220) { p.shotTimer = d.shotEvery; enemyShot(p.x, p.y, std::atan2(dy, dx), d.shotSpeed, d.shotDamage, TexStaple); }
    }
    if (dist < p.r + 5) {
      damagePlayer(d.touchDamage);
      // Bounce off the student so paper never parks on top of them.
      const double push = std::min(22.0, 120 / std::max(6.0, p.r));
      p.x = clamp(p.x - dx / dist * push, b.x + 4, b.x + b.w - 4);
      p.y = clamp(p.y - dy / dist * push, b.y - 6, b.y + b.h - 4);
    }
  }
}

}  // namespace cau
