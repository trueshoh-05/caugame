// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Professors' verbal tics: the "{tic}" markers in dialogue lines.
#pragma once
#include <string>

#include "core/rng.hpp"
#include "data/game_data.hpp"

namespace cau {

struct TicResult { std::string text; int count = 0; };
// Replace each "{tic}" (and the whitespace before it) with " <phrase>" with the professor's
// chance, at most maxPerBox times per box; otherwise remove it.
TicResult insertTic(const GameData& d, const std::string& text, const std::string& profId, Rng& rng);

}  // namespace cau
