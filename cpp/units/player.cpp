// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// The student: movement, dash, desk collisions, taking damage, and calling the professor for help.
#include "units/arena.hpp"

#include <algorithm>
#include <cmath>

#include "core/math_utils.hpp"

namespace cau {

bool ArenaSim::overlapsDesk(double l, double t, double r, double b) const {
  for (const Rect& d : desks_) if (r > d.x && l < d.x + d.w && b > d.y && t < d.y + d.h) return true;
  return false;
}

void ArenaSim::movePlayer(double dt, const ArenaInput& in) {
  const Json& P = B_["player"];
  pl_.dashCooldown = std::max(0.0, pl_.dashCooldown - dt);
  pl_.invuln = std::max(0.0, pl_.invuln - dt);
  const double dashInv = P["dash"]["invulnerable"].num(0.25);
  if (in.dash && pl_.dashCooldown <= 0) {
    const double len = std::hypot(in.moveX, in.moveY);
    if (len > 0.1) { pl_.dashX = in.moveX / len; pl_.dashY = in.moveY / len; }
    else { pl_.dashX = pl_.facing; pl_.dashY = 0; }
    pl_.dashTimer = dashInv;
    pl_.dashCooldown = P["dash"]["cooldown"].num(1.5);
    pl_.invuln = std::max(pl_.invuln, dashInv);
    sfx("dash");
  }
  if (pl_.dashTimer > 0) {
    pl_.dashTimer -= dt;
    const double v = P["dash"]["distance"].num(48) / dashInv;
    pl_.vx = pl_.dashX * v;
    pl_.vy = pl_.dashY * v;
  } else {
    const double sp = P["speed"].num(90) * (eightAm_ ? B_["hazards"]["eight_am"]["speedMultiplier"].num(1) : 1);
    pl_.vx = in.moveX * sp;
    pl_.vy = in.moveY * sp;
  }
  if (std::fabs(pl_.vx) > 5) pl_.facing = pl_.vx > 0 ? 1 : -1;

  // The feet are a 10x7 box; collide it with the room walls and desks one axis at a time.
  auto box = [&](double x, double y, double& l, double& t, double& r, double& b) { l = x - 5; r = x + 5; t = y - 7; b = y; };
  double l, t, r, b;
  double nx = pl_.x + pl_.vx * dt;
  box(nx, pl_.y, l, t, r, b);
  if (overlapsDesk(l, t, r, b)) nx = pl_.x;
  nx = clamp(nx, bounds_.x + 5, bounds_.x + bounds_.w - 5);
  double ny = pl_.y + pl_.vy * dt;
  box(nx, ny, l, t, r, b);
  if (overlapsDesk(l, t, r, b)) ny = pl_.y;
  ny = clamp(ny, bounds_.y + 7, bounds_.y + bounds_.h);
  pl_.x = nx;
  pl_.y = ny;
}

void ArenaSim::damagePlayer(double n, bool ignoreInvuln) {
  if (ended_ || invulnerable) return;
  if (!ignoreInvuln && pl_.invuln > 0) return;
  const double hitInv = B_["player"]["hitInvulnerable"].num(0.6);
  if (shield_ > 0 && !ignoreInvuln) {
    shield_--;
    pl_.invuln = hitInv;
    floatText(pl_.x, pl_.y - 28, "@ui.blocked", ToneCyan);
    return;
  }
  sanity_ = std::max(0.0, sanity_ - n);
  if (!ignoreInvuln) {
    pl_.invuln = hitInv;
    emit(Ev::Shake, "", 0, 0, 120, 0.006);
    sfx("hurt");
    floatText(pl_.x, pl_.y - 26, "\xE2\x88\x92" + std::to_string(static_cast<int>(n)) + "%", ToneRed, 8);
    if (rng_.uniform() < 0.25) emit(Ev::Bark, "bark");
  }
  if (sanity_ <= 0) onFailed();
}

void ArenaSim::callProfessor() {
  if (assistUsed_ || ended_) return;
  assistUsed_ = true;
  if (prof_.assistId == "time_dilation") frozen_ = std::max(frozen_, prof_.assistSeconds > 0 ? prof_.assistSeconds : 8);
  else if (prof_.assistId == "stress_detected") {
    const double heal = prof_.assistHeals > 0 ? prof_.assistHeals : 40;
    sanity_ = std::min(sanityMax_, sanity_ + heal);
    floatText(pl_.x, pl_.y - 28, "+" + std::to_string(static_cast<int>(heal)), ToneGreen, 8);
  } else if (prof_.assistId == "isometry") isometry_ = prof_.assistSeconds > 0 ? prof_.assistSeconds : 5;
  sfx("ding", 0.8);
  emit(Ev::Bark, "assist");
  emit(Ev::CameraFlash);
}

}  // namespace cau
