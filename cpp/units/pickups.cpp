// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Pickups lying in the room: coffee, canteen food, deadline extension, the Feynman lectures shield.
#include "units/arena.hpp"

#include <algorithm>
#include <cmath>

#include "core/math_utils.hpp"

namespace cau {

void ArenaSim::addPickup(const std::string& type, double x, double y) {
  pickups_.push_back({true, type, x, y});
  emit(Ev::PickupSpawn, type, x, y, static_cast<double>(pickups_.size() - 1));
}

void ArenaSim::updatePickups() {
  for (size_t i = 0; i < pickups_.size(); i++) {
    Pickup& p = pickups_[i];
    if (!p.active || std::hypot(p.x - pl_.x, p.y - (pl_.y - 8)) > 14) continue;
    if (p.type == "maccoffee" || p.type == "nescafe") {
      int& count = p.type == "maccoffee" ? ammoMac_ : ammoNes_;
      const int max = B_["ammo"][p.type]["maxCarry"].integer(6);
      if (count >= max) continue;
      count = std::min(max, count + 1);
      firstCoffeeTaken_ = true;
      eightAm_ = false;
      sfx("sachet");
      floatText(p.x, p.y - 8, "@ui.pickupCoffee|" + p.type, ToneAccent);
    } else if (p.type == "canteen_food") {
      if (sanity_ >= sanityMax_) continue;
      const double heal = B_["pickups"]["canteen_food"]["heals"].num(35);
      sanity_ = std::min(sanityMax_, sanity_ + heal);
      sfx("pickup");
      floatText(p.x, p.y - 8, "@ui.pickupFood", ToneGreen, 0, heal);
    } else if (p.type == "deadline_extension") {
      frozen_ = std::max(frozen_, B_["pickups"]["deadline_extension"]["freezeSeconds"].num(10));
      sfx("pickup", 1.3);
      floatText(p.x, p.y - 8, "@ui.pickupExtension", ToneCyan);
    } else if (p.type == "feynman_lectures") {
      shield_ += B_["pickups"]["feynman_lectures"]["blocksHits"].integer(1);
      sfx("pickup", 0.8);
      floatText(p.x, p.y - 8, "@ui.feynman", ToneRed);
    }
    p.active = false;
    emit(Ev::PickupTaken, p.type, p.x, p.y, static_cast<double>(i));
  }
}

}  // namespace cau
