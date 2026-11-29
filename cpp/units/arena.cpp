// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// ArenaSim: setting up a stage, the per-frame step(), events, and how a stage ends (cleared, submitted, failed).
#include "units/arena.hpp"

#include <algorithm>
#include <cmath>

#include "core/math_utils.hpp"

namespace cau {

ArenaSim::ArenaSim(const GameData& data, const ArenaConfig& cfg)
    : data_(data), B_(data.balance()), A_(data.balance()["arena"]), rng_(cfg.seed) {
  course_ = data.course(cfg.courseId);
  prof_ = data.professor(course_.professor);
  room_ = data.room(course_.arena);
  stage_ = buildStage(data, cfg.courseId, cfg.stageIndex);

  const Json& semi = B_["ammo"]["semicolon"];
  auto has = [&](const std::string& id) { return std::find(cfg.upgrades.begin(), cfg.upgrades.end(), id) != cfg.upgrades.end(); };
  auto modifier = [&](const std::string& id) -> const Json& {
    for (const Json& u : B_["upgrades"].elements()) if (u["id"].str() == id) return u["modifier"];
    return B_["__none__"];
  };
  clipMax_ = has("more_ram") ? modifier("more_ram")["set"].integer(semi["clip"].integer()) : semi["clip"].integer();
  reloadTime_ = semi["reloadSeconds"].num() * (has("ssd") ? modifier("ssd")["multiply"].num(1) : 1);
  splashMult_ = has("bigger_mug") ? modifier("bigger_mug")["multiply"].num(1) : 1;
  clip_ = clipMax_;
  sanityMax_ = B_["player"]["sanity"].num(100);
  sanity_ = sanityMax_;
  deadline_ = stage_.deadline;
  total_ = std::max(1.0, stageTotalHp(stage_));
  eightAm_ = !cfg.firstCoffee;
  ammoMac_ = cfg.maccoffee;
  ammoNes_ = cfg.nescafe;

  bounds_ = {kTile, kTile * 2, room_.width * kTile - kTile * 2, room_.height * kTile - kTile * 3};
  for (const Rect& d : room_.desks) desks_.push_back({d.x * kTile, d.y * kTile, d.w * kTile, d.h * kTile});
  pl_.x = room_.startX * kTile + 8;
  pl_.y = room_.startY * kTile + 8;

  papers_.resize(140);
  shots_.resize(80);
  eshots_.resize(260);
  spriteR_.assign(data.enemies().size(), 6);
  wallX_ = bounds_.x - 20;

  for (const RoomPickup& p : room_.pickups) {
    if (p.type == "feynman_lectures" && course_.shieldPickup != "feynman_lectures") continue;
    addPickup(p.type, p.x * kTile + 8, p.y * kTile + 8);
  }
  if (cfg.lunch) addPickup("canteen_food", pl_.x + 24, pl_.y - 8);

  attendanceAt_ = A_["attendanceChance"].num() > rng_.uniform() ? stage_.deadline * (0.3 + rng_.uniform() * 0.3) : -1;
  if (!stage_.boss.empty()) spawnBoss(stage_.boss);
}

void ArenaSim::setSpriteSize(const std::string& kind, double w, double h) {
  const int k = data_.enemyIndex(kind);
  if (k >= 0) spriteR_[static_cast<size_t>(k)] = std::max(w, h) * 0.38;
}

void ArenaSim::emit(Ev t, const std::string& key, double x, double y, double a, double b, int tone) {
  events_.push_back({t, key, x, y, a, b, tone});
}

std::vector<Event> ArenaSim::takeEvents() {
  std::vector<Event> out;
  out.swap(events_);
  return out;
}

int ArenaSim::activeEnemies() const {
  int n = boss_.alive ? 1 : 0;
  for (const Paper& p : papers_) n += p.active ? 1 : 0;
  return n;
}

void ArenaSim::step(double dt, const ArenaInput& in) {
  if (ended_) return;
  elapsed_ += dt;
  now_ += dt;

  movePlayer(dt, in);
  if (in.help) callProfessor();
  if (in.coffee) throwCoffee(in);
  if (in.reload && reload_ <= 0 && clip_ < clipMax_) { reload_ = reloadTime_; sfx("reload"); }
  fire(dt, in);

  // Deadline and the 23:59 wall.
  if (frozen_ > 0) frozen_ -= dt;
  else if (!cleared_) deadline_ -= dt;
  if (deadline_ <= 0 && !late_) { late_ = true; sfx("buzz"); toast("ui.lateSubmission", ToneRed); emit(Ev::Late); }
  updateWall(dt);

  // Waves.
  if (stage_.boss.empty() && !cleared_) {
    if (!queue_.empty()) {
      spawnCd_ -= dt;
      if (spawnCd_ <= 0) {
        const Spawn s = queue_.front();
        queue_.erase(queue_.begin());
        spawnPaperAtRandomSpawn(s.type, s.hp);
        spawnCd_ = A_["spawnStaggerSeconds"].num(0.25);
      }
    } else if (std::none_of(papers_.begin(), papers_.end(), [](const Paper& p) { return p.active; })) {
      wavePause_ -= dt;
      if (wavePause_ <= 0) { wavePause_ = A_["wavePauseSeconds"].num(1.2); nextWave(); }
    }
  }

  updatePapers(dt);
  updateBoss(dt);
  updateShots(dt);
  updateCups(dt);
  updatePickups();
  updateAttendance(dt);
  if (isometry_ > 0) isometry_ -= dt;

  // Mid-fight barks.
  barkCd_ -= dt;
  if (barkCd_ <= 0) {
    emit(Ev::Bark, rng_.uniform() < 0.6 ? "bark" : "tip");
    barkCd_ = rng_.between(A_["barkEverySeconds"][0].integer(14), A_["barkEverySeconds"][1].integer(22));
  }

  if (hasExit_) {
    if (portalWasDown_ && now_ >= exitLockedUntil_) { portalWasDown_ = false; emit(Ev::PortalUp); }
    if (std::hypot(pl_.x - exitX_, pl_.y - 10 - exitY_) < 20 && now_ >= exitLockedUntil_) submit();
    if (submitAt_ >= 0 && now_ >= submitAt_) submit();
  }
}

void ArenaSim::onCleared() {
  if (cleared_ || ended_) return;
  cleared_ = true;
  sfx("win");
  toast("ui.stageCleared", ToneGreen);
  // The submission portal; at "23:58" the portal is down (503) for a few seconds.
  hasExit_ = true;
  // From the room data, so it is reachable and away from the top edge (browser bars on phones).
  exitX_ = (room_.exitX >= 0 ? room_.exitX : room_.startX) * kTile + 8;
  exitY_ = (room_.exitY >= 0 ? room_.exitY : room_.startY) * kTile + 8;
  const bool down = deadline_ > 0 && deadline_ < A_["portalDownBelowSeconds"].num(3);
  exitLockedUntil_ = down ? now_ + B_["hazards"]["portal_down"]["exitLockedSeconds"].num(5) : 0;
  portalWasDown_ = down;
  emit(Ev::Cleared, "", exitX_, exitY_, down ? 1 : 0);
  if (down) toast("ui.portalDown", ToneRed);
  for (Paper& p : papers_) p.active = false;
  for (Shot& s : eshots_) s.active = false;
  if (autoSubmit) submitAt_ = now_ + 0.3;
}

void ArenaSim::submit() {
  if (ended_ || !cleared_) return;
  const bool onTime = deadline_ > 0;
  int score = clearedScore(data_, sanity_, sanityMax_, onTime);
  if (attendanceMissed_) score -= B_["hazards"]["attendance_sheet"]["penaltyIfMissed"].integer(5);
  finish(true, std::max(0, score), !onTime, false);
}

void ArenaSim::onFailed() {
  if (ended_) return;
  const bool mercy = hasMercyPass(data_, course_.id);
  const int score = mercy ? B_["scoring"]["mercyPassScore"].integer(70) : failedScore(destroyed_ / total_);
  sfx("buzz");
  emit(Ev::Shake, "", 0, 0, 300, 0.01);
  finish(false, score, false, mercy);
}

void ArenaSim::finish(bool cleared, int score, bool late, bool mercy) {
  ended_ = true;
  result_ = StageResult{};
  result_.cleared = cleared;
  result_.score = score;
  result_.late = late;
  result_.mercy = mercy;
  result_.retake = !cleared && !mercy;
  result_.sanityLeft = static_cast<int>(jsRound(sanity_));
  result_.attendanceMissed = attendanceMissed_;
  result_.destroyedFraction = destroyed_ / total_;
  // Q.E.D.: finish Prof. Bezout's final with full Sanity.
  if (cleared && stage_.boss == "final_exam" && sanity_ >= sanityMax_ && prof_.achievementId == "qed") result_.achievement = "qed";
  emit(Ev::Ended);
}

void ArenaSim::debugSpawn(const std::string& kind, int n) {
  for (int i = 0; i < n; i++) spawnPaperAtRandomSpawn(kind, 0);
}

void ArenaSim::debugKillAll() {
  for (int pass = 0; pass < 2; pass++)
    for (Paper& p : papers_) if (p.active) { p.spawnT = 0; damagePaper(p, 99999); }
  for (const Spawn& s : queue_) destroyed_ += s.hp;
  queue_.clear();
  if (stage_.boss.empty()) {
    for (int i = waveIdx_ + 1; i < static_cast<int>(stage_.waves.size()); i++)
      for (const Spawn& s : stage_.waves[static_cast<size_t>(i)]) destroyed_ += s.hp;
    waveIdx_ = static_cast<int>(stage_.waves.size()) - 1;
    onCleared();
  }
  if (boss_.alive) damageBoss(boss_.hp);
}

void ArenaSim::debugDamagePlayer(double n) {
  const bool inv = invulnerable;
  invulnerable = false;
  pl_.invuln = 0;
  damagePlayer(n);
  invulnerable = inv;
}

}  // namespace cau
