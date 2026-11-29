// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Hazards: the 23:59 deadline wall and the attendance sheet that drifts across the room.
#include "units/arena.hpp"

#include <algorithm>
#include <cmath>

#include "core/math_utils.hpp"

namespace cau {

void ArenaSim::updateWall(double dt) {
  const Rect& b = bounds_;
  const double frac = std::max(0.0, deadline_) / stage_.deadline;
  const double startsAt = A_["wallStartsAt"].num(0.25);
  double reach = -0.05;
  if (frac < startsAt) reach = A_["wallReachAtDeadline"].num(0.35) * (1 - frac / startsAt);
  double target = b.x + b.w * reach;
  if (deadline_ <= 0) target = std::min(b.x + b.w * A_["wallMaxReach"].num(0.55), wallX_ + A_["wallLateSpeed"].num(6) * dt);
  if (frozen_ > 0 || cleared_) target = wallX_;
  wallX_ = deadline_ <= 0 ? target : lerp(wallX_, target, 0.1);
  if (wallX_ > b.x - 10 && pl_.x < wallX_) {
    wallTick_ += dt;
    if (wallTick_ >= 0.2) {
      damagePlayer(jsRound(B_["hazards"]["deadline_wall"]["touchDamagePerSecond"].num(25) * wallTick_), true);
      wallTick_ = 0;
      emit(Ev::Shake, "", 0, 0, 50, 0.003);
    }
    pl_.x += 40 * dt;  // the wall shoves the student along
  }
}

void ArenaSim::updateAttendance(double dt) {
  const Json& h = B_["hazards"]["attendance_sheet"];
  const double onScreen = h["secondsOnScreen"].num(12);
  if (attendanceAt_ > 0 && stage_.deadline - deadline_ >= attendanceAt_ && !attActive_ && !cleared_) {
    attendanceAt_ = -1;
    attActive_ = true;
    attX_ = bounds_.x + 20;
    attY_ = bounds_.y + 30 + rng_.uniform() * (bounds_.h - 60);
    attT_ = onScreen;
    attVx_ = (bounds_.w - 40) / onScreen;
    emit(Ev::AttendanceSpawn, "", attX_, attY_);
    toast("ui.attendance", ToneAccent);
    sfx("ding", 1.2);
  }
  if (!attActive_) return;
  attT_ -= dt;
  attX_ += attVx_ * dt;
  attY_ += std::sin(elapsed_ * 2) * 12 * dt;
  if (std::hypot(attX_ - pl_.x, attY_ - (pl_.y - 10)) < 14) {
    sfx("pickup", 1.5);
    floatText(attX_, attY_ - 8, "\xE2\x9C\x93", ToneGreen, 10);
    attActive_ = false;
    emit(Ev::AttendanceTaken);
  } else if (attT_ <= 0) {
    attendanceMissed_ = true;
    toast("ui.missedAttendance", ToneRed);
    attActive_ = false;
    emit(Ev::AttendanceMissed);
  }
}

}  // namespace cau
