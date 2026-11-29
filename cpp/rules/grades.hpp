// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Scoring: stage scores, course percent, letter grade, credits, GPA and the mercy pass.
#pragma once
#include <string>
#include <vector>

#include "core/math_utils.hpp"
#include "data/game_data.hpp"

namespace cau {

struct Letter { std::string letter; double points = 0; };
Letter letterFor(const GameData& d, double percent);
int clearedScore(const GameData& d, double sanityLeft, double sanityMax, bool onTime);
int failedScore(double fractionDestroyed);
double coursePercent(const GameData& d, const std::string& courseId, const std::vector<double>& stageScores);
int creditsFor(const GameData& d, double percent);
double gpa(const std::vector<double>& points);
bool hasMercyPass(const GameData& d, const std::string& courseId);

}  // namespace cau
