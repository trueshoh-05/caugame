// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Starting the game and its screens: title, semester menu, quest card, and playing a course.
#include "game/game.hpp"

#include <chrono>

#include "data/embedded_data.hpp"
#include "skin/colors.hpp"
#include "ui/terminal.hpp"

using namespace cau;

Game::Game(bool bot, const std::string& langArg, bool reset) : bot_(bot) {
  data_.load(embedded::enemies(), embedded::courses(), embedded::professors(), embedded::campus(), embedded::rooms());
  if (!reset && !bot) damagedSaveLines_ = save_.read();
  if (!langArg.empty()) save_.lang = langArg;
  text_.load(save_.lang);
  rng_.reseed(static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count()) | 1u);
  if (bot) rng_.reseed(12345);
}

int Game::run() {
  title();
  for (;;) {
    const int choice = semesterMenu();
    if (choice < 0) break;
    if (choice == 99) { transcript(); if (bot_) break; continue; }
    playCourse(data_.semesterOrder()[static_cast<size_t>(choice)]);
    persist();
  }
  return 0;
}

void Game::title() {
  term::clear();
  term::write(std::string("\n\n  ") + col::yellow + col::bold + text_.t("ui.title") + col::reset + "\n");
  term::write(std::string("  ") + col::gray + text_.t("ui.subtitle") + col::reset + "\n\n");
  if (damagedSaveLines_ > 0)
    term::write(std::string("  ") + col::red + SaveData::path() + ": skipped " + std::to_string(damagedSaveLines_) + " damaged line(s); the rest of your progress is loaded" + col::reset + "\n\n");
  term::write(std::string("  ") + col::cyan + "@" + col::reset + "  ;  ;  ;   " + col::white + "[q]  [h]  [L]" + col::reset + "\n\n");
  const auto& tips = text_.raw("loadingTips").elements();
  if (!tips.empty()) term::write(std::string("  ") + col::gray + tips[static_cast<size_t>(rng_.uniform() * tips.size())].str() + col::reset + "\n\n");
  term::write("  WASD / arrows: move   Space: dash   Q: coffee   H: help   R: reload   X: leave\n");
  term::write("  Semicolons fire automatically at the nearest paper.\n\n");
  term::write(std::string("  ") + col::bold + "> " + text_.t("ui.tapToStart") + col::reset + "  (Enter)\n");
  term::waitKey(bot_, 300);
}

int Game::semesterMenu() {
  const auto& order = data_.semesterOrder();
  const bool allDone = std::all_of(order.begin(), order.end(), [&](const std::string& c) { return save_.results.count(c) > 0; });
  if (bot_) {
    for (size_t i = 0; i < order.size(); i++) if (!save_.results.count(order[i])) return static_cast<int>(i);
    return 99;
  }
  for (;;) {
    term::clear();
    term::write(std::string("\n  ") + col::yellow + col::bold + text_.t("ui.title") + col::reset + col::gray + "   " + text_.t("ui.credits") + ": " + std::to_string(save_.credits) + col::reset + "\n\n");
    for (size_t i = 0; i < order.size(); i++) {
      const Course& c = data_.course(order[i]);
      const Professor& p = data_.professor(c.professor);
      std::string status;
      if (save_.results.count(c.id)) status = std::string(col::green) + save_.results[c.id].letter + " (" + fmtNum(save_.results[c.id].percent, 1) + "%)" + col::reset;
      else if (save_.progress.count(c.id)) status = std::string(col::yellow) + text_.t("ui.stageOf", {{"n", std::to_string(save_.progress[c.id].size() + 1)}, {"total", std::to_string(c.components.size())}}) + col::reset;
      else status = std::string(col::gray) + "—" + col::reset;
      term::write("  " + std::string(col::bold) + std::to_string(i + 1) + ")" + col::reset + " " + c.name + col::gray + "  ·  " + p.displayName + col::reset + "   " + status + "\n");
    }
    term::write("\n");
    if (allDone) term::write(std::string("  ") + col::bold + "T)" + col::reset + " " + text_.t("ui.transcript") + "\n");
    term::write(std::string("  ") + col::bold + "L)" + col::reset + " " + text_.t("ui.language") + ": " + text_.lang() + "    " + col::bold + "X)" + col::reset + " quit\n");
    if (!save_.achievements.empty()) {
      term::write("\n  ");
      for (const auto& a : save_.achievements) term::write(std::string(col::yellow) + "★ " + text_.t("achievements." + a) + "  " + col::reset);
      term::write("\n");
    }
    const int k = term::waitKey(false);
    if (k >= '1' && k < '1' + static_cast<int>(order.size())) {
      if (save_.results.count(order[static_cast<size_t>(k - '1')])) continue;
      return k - '1';
    }
    if ((k == 't' || k == 'T') && allDone) return 99;
    if (k == 'l' || k == 'L') {
      save_.lang = save_.lang == "en" ? "ru" : save_.lang == "ru" ? "uz" : "en";
      text_.load(save_.lang);
      persist();
    }
    if (k == 'x' || k == 'X' || k == 27) return -1;
  }
}

void Game::questCard(const Course& c) {
  const Professor& p = data_.professor(c.professor);
  const Room& room = data_.room(c.arena);
  term::write(std::string("\n  ") + col::bgBlue + col::white + " " + text_.t("questCard.portalHeader") + " " + col::reset + "\n");
  term::write(std::string("  ") + col::bold + c.name + col::reset + "\n");
  term::write(std::string("  ") + col::gray + text_.t("questCard.professor") + ": " + p.displayName + "  ·  " + text_.t("questCard.room") + ": " + room.name + col::reset + "\n\n");
  const Json coursesJson = Json::parse(embedded::courses());
  const Json* cj = nullptr;
  for (const Json& e : coursesJson["courses"].elements()) if (e["id"].str() == c.id) cj = &e;
  auto field = [&](const std::string& label, const std::string& key) {
    const std::string v = cj ? (*cj)["portalPage"][key].str() : "";
    const bool none = v.empty() || v == "No data";
    term::write(std::string("  ") + col::blue + col::bold + text_.t("questCard." + label) + col::reset + "\n  " + (none ? col::gray : col::white) + (none ? text_.t("questCard.noData") : v) + col::reset + "\n");
  };
  field("courseDescription", "description");
  field("objectives", "objectives");
  field("learningOutcomes", "learningOutcomes");
  term::write(std::string("  ") + col::blue + col::bold + text_.t("questCard.gradeComponents") + col::reset + "\n");
  for (const Component& comp : c.components) {
    std::string name = text_.t("questCard.components." + comp.type);
    name.resize(std::max<size_t>(name.size(), 26), ' ');
    term::write("    " + name + col::red + std::to_string(comp.weight) + "%" + col::reset + "\n");
  }
  field("coreReading", "coreReading");
  field("guidedIndependentStudy", "guidedIndependentStudy");
  term::write(std::string("\n  ") + col::bold + "> " + text_.t("ui.accept") + col::reset + " (Enter)\n");
  term::waitKey(bot_, 200);
}

void Game::playCourse(const std::string& courseId) {
  const Course& c = data_.course(courseId);
  const Professor& prof = data_.professor(c.professor);
  term::clear();
  if (!has(save_.accepted, courseId)) {
    dialog(prof, lines(prof.id, "quest"));
    questCard(c);
    save_.accepted.push_back(courseId);
  } else {
    dialog(prof, {oneLine(prof.id, "tip")});
  }
  persist();
  while (!save_.results.count(courseId)) {
    const auto it = save_.progress.find(courseId);
    const int stage = it == save_.progress.end() ? 0 : static_cast<int>(it->second.size());
    const StageResult r = playStage(c, stage);
    if (r.score < 0) return;  // left the room
    if (!stageResults(c, stage, r)) return;
    persist();
  }
}
