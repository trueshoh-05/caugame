// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "rules/grades.hpp"

#include <algorithm>
#include <cmath>

namespace cau {

Letter letterFor(const GameData& d, double percent) {
  const auto& bands = d.gradeBands();
  for (const auto& b : bands) if (percent >= b.min) return {b.letter, b.points};
  return bands.empty() ? Letter{"F", 0} : Letter{bands.back().letter, bands.back().points};
}

int clearedScore(const GameData& d, double sanityLeft, double sanityMax, bool onTime) {
  const Json& sc = d.balance()["scoring"];
  const double frac = std::max(0.0, std::min(1.0, sanityLeft / sanityMax));
  return static_cast<int>(sc["cleared"].num() + jsRound(sc["sanityBonusMax"].num() * frac) + (onTime ? sc["onTimeBonus"].num() : 0));
}

int failedScore(double fractionDestroyed) {
  return static_cast<int>(jsRound(40 * std::max(0.0, std::min(1.0, fractionDestroyed))));
}

double coursePercent(const GameData& d, const std::string& courseId, const std::vector<double>& stageScores) {
  const Course& c = d.course(courseId);
  double total = 0;
  for (size_t i = 0; i < c.components.size(); i++) total += (i < stageScores.size() ? stageScores[i] : 0) * c.components[i].weight / 100.0;
  return jsRound(total * 10) / 10;
}

int creditsFor(const GameData& d, double percent) {
  return static_cast<int>(jsRound(percent * d.balance()["scoring"]["creditsPerCoursePercent"].num(1)));
}

double gpa(const std::vector<double>& points) {
  if (points.empty()) return 0;
  double sum = 0;
  for (double p : points) sum += p;
  return jsRound(sum / static_cast<double>(points.size()) * 100) / 100;
}

bool hasMercyPass(const GameData& d, const std::string& courseId) {
  return d.professor(d.course(courseId).professor).personalityRule == "mercy_pass";
}

}  // namespace cau
