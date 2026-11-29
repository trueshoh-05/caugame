// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// What each thing in the arena looks like: one character and a colour.
#pragma once
#include <string>

#include "units/arena.hpp"

namespace skin {

struct Glyph {
  std::string ch;           // empty = not drawn
  const char* fg = "";
  const char* bg = "";
};

// Fixed parts of the room.
constexpr const char* kFloorDot = "·";
constexpr const char* kDesk = "▒";

Glyph pickupGlyph(const std::string& type);                        // c N % + B
Glyph paperGlyph(const std::string& kind, const cau::Paper& p);    // q h L ~ P G
Glyph bossGlyph(const cau::Boss& b);                               // M, V while diving, F for the final
Glyph enemyShotGlyph(int tex);                                     // - * A B C D
Glyph playerGlyph(const cau::PlayerState& pl);                     // @, blinking o while invulnerable

}  // namespace skin
