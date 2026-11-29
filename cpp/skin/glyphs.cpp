// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "skin/glyphs.hpp"

#include <algorithm>

#include "skin/colors.hpp"

namespace skin {

Glyph pickupGlyph(const std::string& type) {
  if (type == "maccoffee") return {"c", col::yellow};
  if (type == "nescafe") return {"N", col::yellow};
  if (type == "canteen_food") return {"%", col::green};
  if (type == "deadline_extension") return {"+", col::cyan};
  if (type == "feynman_lectures") return {"B", col::red};
  return {};
}

Glyph paperGlyph(const std::string& kind, const cau::Paper& p) {
  std::string g = kind == "quiz" ? "q" : kind == "homework" ? "h" : kind == "lab_report" ? "L" : kind == "loose_page" ? "~" : kind == "project" ? "P" : kind == "group_project" ? "G" : "?";
  // Grey while appearing, red when just hit, yellow while soggy with coffee.
  const char* fg = p.spawnT > 0 ? col::gray : p.flash > 0 ? col::red : p.soggy > 0 ? col::yellow : col::white;
  return {g, fg};
}

Glyph bossGlyph(const cau::Boss& b) {
  const bool fin = b.kind == "final_exam";
  const std::string g = fin ? "F" : b.state == "warn" || b.state == "dive" ? "V" : "M";
  const char* fg = b.flash > 0 ? col::red : b.phase == 3 ? col::magenta : col::white;
  return {g, fg, col::bgGray};
}

Glyph enemyShotGlyph(int tex) {
  static const char* eglyph[] = {"-", "*", "A", "B", "C", "D"};  // staple, red pen, answer bubbles A-D
  return {eglyph[std::min(5, std::max(0, tex))], col::red};
}

Glyph playerGlyph(const cau::PlayerState& pl) {
  const bool blink = pl.invuln > 0 && static_cast<int>(pl.invuln * 20) % 2;
  return {blink ? "o" : "@", col::cyan};
}

}  // namespace skin
