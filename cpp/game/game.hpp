// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// The terminal game: menus, professors' dialogue, playing a course stage by stage,
// results, the upgrade shop and the transcript. It uses the game core (rules/, units/)
// for everything that decides what happens, and ui/ and skin/ to show it.
#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include "core/json.hpp"
#include "core/rng.hpp"
#include "data/game_data.hpp"
#include "units/arena.hpp"
#include "ui/save.hpp"
#include "ui/text.hpp"

// A professor line: plain text (with {tic}), a formula on a whiteboard, or an aside in another language.
struct Line { std::string text; bool formula = false; std::string lang; int tics = 0; };

inline bool has(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }

class Game {
 public:
  Game(bool bot, const std::string& langArg, bool reset);
  int run();

 private:
  bool bot_;              // --bot: a scripted student plays, nothing is saved
  cau::GameData data_;    // balance, courses, professors, rooms (built into the program)
  Text text_;
  SaveData save_;
  cau::Rng rng_;
  int damagedSaveLines_ = 0;  // lines of cau_save.txt that could not be read

  void persist() { if (!bot_) save_.write(); }

  // game.cpp: screens
  void title();
  int semesterMenu();  // the course index, 99 for the transcript, or -1 to quit
  void questCard(const cau::Course& c);
  void playCourse(const std::string& courseId);

  // dialogue.cpp: what professors say
  Line makeLine(const cau::Json& j, const std::string& profId);
  std::vector<Line> lines(const std::string& profId, const std::string& kind);
  Line oneLine(const std::string& profId, const std::string& kind);
  void countTics(const Line& l, const cau::Professor& p);
  std::string formatLine(const Line& l) const;
  void dialog(const cau::Professor& p, const std::vector<Line>& ls);

  // stage.cpp: one fight in real time
  cau::StageResult playStage(const cau::Course& c, int stage);

  // results.cpp: after a stage, after a course, after the semester
  bool stageResults(const cau::Course& c, int stage, const cau::StageResult& r);  // false = back to the menu
  void shop();
  void transcript();
};
