// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// After a stage: the score breakdown. After a course: grade and credits, then the shop. At the end: the transcript.
#include "game/game.hpp"

#include <cstdio>

#include "rules/grades.hpp"
#include "skin/colors.hpp"
#include "ui/terminal.hpp"

using namespace cau;

// Returns false if the player wants to go back to the menu.
bool Game::stageResults(const Course& c, int stage, const StageResult& r) {
  const Professor& prof = data_.professor(c.professor);
  term::clear();
  term::write(std::string("\n  ") + col::gray + c.name + " — " + text_.t("questCard.components." + c.components[static_cast<size_t>(stage)].type) + " (" + std::to_string(c.components[static_cast<size_t>(stage)].weight) + "%)" + col::reset + "\n\n");
  const std::string head = r.cleared ? text_.t("ui.submitted") : r.mercy ? text_.t("ui.mercyPass") : text_.t("ui.retake");
  term::write(std::string("  ") + col::bold + (r.cleared ? col::green : r.mercy ? col::yellow : col::red) + head + col::reset + "\n\n");
  // Every part of the stage score, so the total visibly adds up.
  auto row = [&](const std::string& label, const std::string& pts, bool bold = false) {
    std::string l = label;
    l.resize(std::max<size_t>(l.size(), 30), ' ');  // pad before adding colour codes, so columns line up
    term::write(std::string("  ") + (bold ? col::bold : "") + l + col::yellow + pts + col::reset + "\n");
  };
  if (r.cleared) {
    const Json& sc = data_.balance()["scoring"];
    const int onTime = r.late ? 0 : sc["onTimeBonus"].integer(10);
    const int attendance = r.attendanceMissed ? data_.balance()["hazards"]["attendance_sheet"]["penaltyIfMissed"].integer(5) : 0;
    row(text_.t("ui.clearedPts"), std::to_string(sc["cleared"].integer(70)));
    row(text_.t("ui.sanityBonus", {{"n", std::to_string(r.sanityLeft)}}), "+" + std::to_string(r.score - sc["cleared"].integer(70) - onTime + attendance));
    row(r.late ? text_.t("ui.late") : text_.t("ui.onTime"), "+" + std::to_string(onTime));
    if (attendance) row(text_.t("ui.attendanceMissedShort"), "-" + std::to_string(attendance));
  } else {
    row(text_.t("ui.destroyedPct", {{"n", fmtNum(r.destroyedFraction * 100)}}), r.mercy || r.retake ? "" : "+" + std::to_string(r.score));
  }
  if (!r.retake) row(text_.t("ui.stageScore"), std::to_string(r.score) + "/100", true);
  const Line l = oneLine(prof.id, r.cleared ? "win" : "fail");
  countTics(l, prof);
  term::write(std::string("\n  ") + col::yellow + prof.displayName + col::reset + ": " + formatLine(l) + "\n");
  if (!r.achievement.empty() && !has(save_.achievements, r.achievement)) {
    save_.achievements.push_back(r.achievement);
    term::write(std::string("\n  ") + col::yellow + "★ " + text_.t("ui.achievement", {{"name", text_.t("achievements." + r.achievement)}}) + col::reset + "\n");
  }

  if (r.retake) {
    term::write(std::string("\n  ") + col::bold + "Enter" + col::reset + ": " + text_.t("ui.retry") + "    " + col::bold + "X" + col::reset + ": " + text_.t("ui.backToCampus") + "\n");
    const int k = term::waitKey(bot_);
    return !(k == 'x' || k == 'X' || k == 27);
  }

  auto& prog = save_.progress[c.id];
  prog.push_back(r.score);
  if (r.cleared) save_.wins[c.id]++;
  if (prog.size() < c.components.size()) {
    term::write(std::string("\n  ") + col::bold + "Enter" + col::reset + ": " + text_.t("ui.continueStage") + "    " + col::bold + "X" + col::reset + ": " + text_.t("ui.backToCampus") + "\n");
    const int k = term::waitKey(bot_);
    return !(k == 'x' || k == 'X' || k == 27);
  }

  // Course complete.
  const double percent = coursePercent(data_, c.id, prog);
  const Letter letter = letterFor(data_, percent);
  const int won = save_.wins[c.id];
  save_.results[c.id] = {percent, letter.letter, letter.points, hasMercyPass(data_, c.id) && won < static_cast<int>(prog.size())};
  const int earned = creditsFor(data_, percent);
  save_.credits += earned;
  save_.progress.erase(c.id);
  if (prof.achievementId == "curved" && won == 0 && percent >= 60 && !has(save_.achievements, "curved")) {
    save_.achievements.push_back("curved");
    term::write(std::string("\n  ") + col::yellow + "★ " + text_.t("ui.achievement", {{"name", text_.t("achievements.curved")}}) + col::reset + "\n");
  }
  term::write(std::string("\n  ") + col::bold + col::yellow + text_.t("ui.courseComplete") + ": " + fmtNum(percent, 1) + "% · " + letter.letter + col::reset + "\n");
  term::write(std::string("  ") + col::green + text_.t("ui.creditsEarned", {{"n", std::to_string(earned)}}) + col::reset + "\n");
  shop();
  return true;
}

void Game::shop() {
  const auto& ups = data_.balance()["upgrades"].elements();
  for (;;) {
    term::write(std::string("\n  ") + col::bold + text_.t("ui.shop") + col::reset + col::gray + "  (" + text_.t("ui.credits") + ": " + std::to_string(save_.credits) + ")" + col::reset + "\n");
    for (size_t i = 0; i < ups.size(); i++) {
      const Json& u = ups[i];
      const bool owned = has(save_.upgrades, u["id"].str());
      term::write("  " + std::to_string(i + 1) + ") " + u["name"].str() + col::gray + "  " + u["effect"].str() + col::reset + "  " +
                  (owned ? std::string(col::green) + text_.t("ui.owned") + col::reset : std::to_string(u["cost"].integer())) + "\n");
    }
    term::write(std::string("  ") + col::bold + "Enter" + col::reset + ": " + text_.t("ui.backToCampus") + "\n");
    const int k = term::waitKey(bot_, 400);
    const int i = k - '1';
    if (i < 0 || i >= static_cast<int>(ups.size())) return;
    const Json& u = ups[static_cast<size_t>(i)];
    if (has(save_.upgrades, u["id"].str())) continue;
    if (save_.credits < u["cost"].integer()) { term::write(std::string("  ") + col::red + text_.t("ui.notEnough") + col::reset + "\n"); continue; }
    save_.credits -= u["cost"].integer();
    save_.upgrades.push_back(u["id"].str());
  }
}

void Game::transcript() {
  term::clear();
  term::write(std::string("\n  ") + col::bgBlue + col::white + col::bold + " " + text_.t("ui.title") + " · " + text_.t("ui.transcript") + " " + col::reset + "\n\n");
  std::vector<double> points;
  for (const auto& id : data_.semesterOrder()) {
    const Course& c = data_.course(id);
    const auto it = save_.results.find(id);
    std::string name = c.name;
    name.resize(std::max<size_t>(name.size(), 26), ' ');
    std::string prof = data_.professor(c.professor).displayName;
    prof.resize(std::max<size_t>(prof.size(), 24), ' ');
    if (it == save_.results.end()) { term::write("  " + name + prof + "—\n"); continue; }
    points.push_back(it->second.points);
    term::write("  " + name + col::gray + prof + col::reset + fmtNum(it->second.percent, 1) + "%  " + col::bold + (it->second.points >= 3 ? col::green : col::red) + it->second.letter + (it->second.mercy ? "*" : "") + col::reset + "  " + fmtNum(it->second.points, 1) + "\n");
  }
  term::write(std::string("\n  ") + col::bold + col::blue + text_.t("ui.gpa") + ": " + fmtNum(gpa(points), 2) + col::reset + "\n");
  for (const auto& a : save_.achievements) term::write(std::string("  ") + col::yellow + "★ " + text_.t("achievements." + a) + col::reset + "\n");
  term::write(std::string("\n  ") + col::gray + text_.t("ui.semesterDone") + col::reset + "\n");
  if (bot_) { std::printf("\nBOT GPA %.2f\n", gpa(points)); return; }
  term::write(std::string("  ") + col::bold + "N" + col::reset + ": " + text_.t("ui.playAgain") + "    Enter: menu\n");
  const int k = term::waitKey(false);
  if (k == 'n' || k == 'N') {
    SaveData fresh;
    fresh.lang = save_.lang; fresh.credits = save_.credits; fresh.upgrades = save_.upgrades;
    fresh.achievements = save_.achievements; fresh.ticCount = save_.ticCount;
    save_ = fresh;
    persist();
  }
}
