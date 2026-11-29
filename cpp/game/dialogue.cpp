// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// What professors say: quest lines, tips, barks mid-fight, whiteboard formulas, and verbal tics.
#include "game/game.hpp"

#include "rules/tics.hpp"
#include "skin/colors.hpp"
#include "ui/terminal.hpp"

using namespace cau;

Line Game::makeLine(const Json& j, const std::string& profId) {
  Line l;
  if (j.isString()) {
    const TicResult r = insertTic(data_, j.str(), profId, rng_);
    l.text = r.text;
    l.tics = r.count;
  } else if (j.has("formula")) {
    l.text = j["formula"].str();
    l.formula = true;
  } else {
    const TicResult r = insertTic(data_, j["text"].str(), profId, rng_);
    l.text = r.text;
    l.tics = r.count;
    l.lang = j["lang"].str("");
  }
  return l;
}

std::vector<Line> Game::lines(const std::string& profId, const std::string& kind) {
  std::vector<Line> out;
  for (const Json& j : text_.raw("professors." + profId + "." + kind).elements()) out.push_back(makeLine(j, profId));
  return out;
}

Line Game::oneLine(const std::string& profId, const std::string& kind) {
  const auto& all = text_.raw("professors." + profId + "." + kind).elements();
  if (all.empty()) return {};
  return makeLine(all[static_cast<size_t>(rng_.uniform() * all.size())], profId);
}

void Game::countTics(const Line& l, const Professor& p) {
  if (!l.tics) return;
  save_.ticCount += l.tics;
  if (!p.ticPhrase.empty() && save_.ticCount >= 50 && !has(save_.achievements, p.achievementId)) {
    save_.achievements.push_back(p.achievementId);
    term::write(std::string("\n  ") + col::yellow + "★ " + text_.t("ui.achievement", {{"name", text_.t("achievements." + p.achievementId)}}) + col::reset + "\n");
  }
}

std::string Game::formatLine(const Line& l) const {
  if (l.formula) return std::string(col::bgGray) + col::white + col::bold + "  " + l.text + "  " + col::reset;
  if (!l.lang.empty()) return std::string(col::cyan) + l.text + col::gray + "  (" + l.lang + ")" + col::reset;
  return l.text;
}

void Game::dialog(const Professor& p, const std::vector<Line>& ls) {
  for (const Line& l : ls) {
    term::write(std::string("\n  ") + col::yellow + col::bold + p.displayName + col::reset + "\n  ");
    const std::string s = formatLine(l);
    if (bot_ || l.formula) term::write(s);
    else for (char ch : s) { term::write(std::string(1, ch)); term::sleepMs(12); }
    countTics(l, p);
    term::write(std::string("\n  ") + col::gray + "▼" + col::reset);
    term::waitKey(bot_, 150);
    term::write("\r   \r");
  }
}
