// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// The two bosses: the mid-term paper (dives as a paper plane) and the final exam (red-pen spiral, three phases).
#include "units/arena.hpp"

#include <algorithm>
#include <cmath>

#include "core/math_utils.hpp"

namespace cau {

void ArenaSim::spawnBoss(const std::string& kind) {
  boss_ = Boss{};
  boss_.alive = true;
  boss_.kind = kind;
  boss_.hp = boss_.maxHp = stage_.hpBudget;
  boss_.x = bounds_.x + bounds_.w / 2;
  boss_.y = bounds_.y + 46;
  boss_.r = kind == "final_exam" ? 26 : 19;
  boss_.timer = 1.6;
  boss_.tx = boss_.sx = boss_.x;
  boss_.ty = boss_.sy = boss_.y;
  boss_.summonTimer = B_["bosses"]["final_exam"]["timing"]["summonEvery"].num(8);
  emit(Ev::BossSpawn, kind, boss_.x, boss_.y);
  sfx("boss");
}

void ArenaSim::damageBoss(double dmg) {
  if (!boss_.alive || boss_.hp <= 0) return;
  const double real = std::min(dmg, boss_.hp);
  boss_.hp -= dmg;
  destroyed_ += real;
  boss_.flash = 0.06;
  floatText(boss_.x + rng_.between(-10, 10), boss_.y - boss_.r, "-" + std::to_string(static_cast<int>(dmg)), ToneAccent, 7);
  sfx("hit", 0.7);
  if (boss_.kind == "final_exam") {
    const Json& tm = B_["bosses"]["final_exam"]["timing"];
    const double f = boss_.hp / boss_.maxHp;
    if (boss_.phase == 1 && f < tm["phase2"].num(0.6)) {
      boss_.phase = 2;
      toast("ui.extraSheets", ToneRed);
      emit(Ev::Shake, "", 0, 0, 200, 0.006);
      emit(Ev::BossPhase, "", 0, 0, 2);
    }
    if (boss_.phase == 2 && f < tm["phase3"].num(0.3)) {
      boss_.phase = 3;
      emit(Ev::Shake, "", 0, 0, 250, 0.008);
      sfx("boss", 1.3);
      emit(Ev::BossPhase, "", 0, 0, 3);
    }
  }
  if (boss_.hp <= 0) {
    emit(Ev::Shred, "", boss_.x, boss_.y, 60);
    emit(Ev::Shake, "", 0, 0, 400, 0.012);
    sfx("tear", 0.5);
    boss_.alive = false;
    emit(Ev::BossDead);
    onCleared();
  }
}

void ArenaSim::updateBoss(double dt) {
  Boss& b = boss_;
  if (!b.alive) return;
  if (b.soggy > 0) { b.soggy -= dt; if (b.soggy <= 0) b.soggyMult = 1; }
  if (b.flash > 0) b.flash -= dt;
  const double slow = b.soggyMult;
  b.timer -= dt * slow;
  const Rect& bd = bounds_;
  if (b.kind == "midterm_paper") {
    const Json& boss = B_["bosses"]["midterm_paper"];
    const Json& tm = boss["timing"];
    if (b.state == "idle") {
      b.x += std::cos(elapsed_ * 0.9) * 18 * dt;
      b.y += std::sin(elapsed_ * 1.3) * 10 * dt;
      if (b.timer <= 0) {
        // Fold into a plane; the shadow shows where it will land.
        b.state = "warn";
        b.timer = tm["warn"].num(1);
        b.tx = pl_.x;
        b.ty = pl_.y - 8;
        emit(Ev::BossTexture, "plane");
        emit(Ev::BossWarn, "", b.tx, b.ty + 8);
        sfx("dive");
      }
    } else if (b.state == "warn") {
      if (b.timer <= 0) { b.state = "dive"; b.timer = tm["dive"].num(0.45); b.sx = b.x; b.sy = b.y; }
    } else if (b.state == "dive") {
      const double k = 1 - std::max(0.0, b.timer) / tm["dive"].num(0.45);
      b.x = lerp(b.sx, b.tx, k);
      b.y = lerp(b.sy, b.ty, k);
      if (b.timer <= 0) {
        b.state = "idle";
        b.timer = tm["idle"].num(1.4);
        emit(Ev::BossTexture, "paper");
        emit(Ev::Shake, "", 0, 0, 160, 0.008);
        if (std::hypot(pl_.cx() - b.x, pl_.cy() - b.y) < 26) damagePlayer(boss["touchDamage"].num());
        // A ring of A / B / C / D answer bubbles.
        const int n = tm["ringBubbles"].integer(8);
        for (int i = 0; i < n; i++) {
          const double a = static_cast<double>(i) / n * kPi * 2 + rng_.uniform() * 0.3;
          enemyShot(b.x, b.y, a, boss["bubble"]["speed"].num(), boss["bubble"]["damage"].num(), TexBubbleA + i % 4);
        }
      }
    }
  } else {
    const Json& boss = B_["bosses"]["final_exam"];
    const Json& tm = boss["timing"];
    const double fast = b.phase == 3 ? tm["phase3SpeedUp"].num(1.4) : 1;
    b.fireTimer -= dt * slow;
    if (b.fireTimer <= 0) {
      // Red-pen spiral.
      b.fireTimer = tm["spiralEvery"].num(0.14) / fast;
      const int arms = tm["arms"].integer(2);
      for (int k = 0; k < arms; k++)
        enemyShot(b.x, b.y + 4, b.angle + static_cast<double>(k) / arms * kPi * 2, boss["redPenMark"]["speed"].num() * fast, boss["redPenMark"]["damage"].num(), TexRedPen);
      b.angle += tm["spiralStep"].num(0.42);
    }
    if (b.phase >= 2) {
      b.summonTimer -= dt;
      if (b.summonTimer <= 0) {
        // "Additional answer sheets".
        b.summonTimer = tm["summonEvery"].num(8);
        for (int i = 0; i < tm["summonCount"].integer(4); i++) spawnPaper("loose_page", b.x + rng_.between(-30, 30), b.y + rng_.between(10, 30), 0, false);
        toast("ui.extraSheets", ToneRed);
        sfx("ding", 0.7);
      }
    }
    if (b.phase == 3) {
      const double dx = pl_.cx() - b.x, dy = pl_.cy() - b.y;
      double d = std::hypot(dx, dy);
      if (d == 0) d = 1;
      b.x += dx / d * tm["driftSpeed"].num(14) * slow * dt;
      b.y += dy / d * tm["driftSpeed"].num(14) * slow * dt;
    } else {
      b.x += std::cos(elapsed_ * 0.6) * 12 * dt;
    }
    if (std::hypot(pl_.cx() - b.x, pl_.cy() - b.y) < b.r + 6) damagePlayer(boss["touchDamage"].num());
  }
  b.x = clamp(b.x, bd.x + 20, bd.x + bd.w - 20);
  b.y = clamp(b.y, bd.y + 10, bd.y + bd.h - 20);
}

}  // namespace cau
