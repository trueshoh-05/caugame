// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Draws one frame of the arena as coloured text: the HUD on top, the room in a box,
// ammo and messages below. It only reads the simulation; it never changes it.
#pragma once
#include <string>

#include "data/game_data.hpp"
#include "ui/text.hpp"
#include "units/arena.hpp"

namespace skin {

// A message shown under the arena until a given time.
struct Toast { std::string text; int tone = 0; double until = 0; };

// The whole frame as one string, ready for term::write().
std::string drawArena(const cau::ArenaSim& sim, const cau::Course& c, const Text& text, const Toast& toast, const std::string& bark);

}  // namespace skin
