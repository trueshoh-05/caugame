// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "rules/tics.hpp"

namespace cau {

TicResult insertTic(const GameData& d, const std::string& text, const std::string& profId, Rng& rng) {
  const Professor& p = d.professor(profId);
  TicResult r;
  const std::string marker = "{tic}";
  size_t pos = 0;
  while (pos < text.size()) {
    size_t at = text.find(marker, pos);
    if (at == std::string::npos) { r.text += text.substr(pos); break; }
    std::string before = text.substr(pos, at - pos);
    while (!before.empty() && (before.back() == ' ' || before.back() == '\t' || before.back() == '\n')) before.pop_back();
    r.text += before;
    if (!p.ticPhrase.empty() && r.count < p.ticMaxPerBox && rng.uniform() < p.ticChance) { r.text += " " + p.ticPhrase; r.count++; }
    pos = at + marker.size();
  }
  return r;
}

}  // namespace cau
