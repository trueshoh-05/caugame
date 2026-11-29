// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// A course's grade components turned into fight stages: how much paper, in which waves, and the deadline.
#pragma once
#include <string>
#include <vector>

#include "core/math_utils.hpp"
#include "data/game_data.hpp"

namespace cau {

struct Spawn { std::string type; double hp = 0; };  // hp already includes any leftover-budget boost

struct Stage {
  std::string courseId;
  int index = 0;
  std::string type;
  int weight = 0;
  double hpBudget = 0;
  double deadline = 0;
  std::vector<std::vector<Spawn>> waves;  // empty for boss stages
  std::string boss;                        // "midterm_paper", "final_exam" or ""
};

std::vector<std::vector<Spawn>> buildWaves(const GameData& d, const std::string& kind, double budget);
Stage buildStage(const GameData& d, const std::string& courseId, int index);
double stageTotalHp(const Stage& s);

}  // namespace cau
