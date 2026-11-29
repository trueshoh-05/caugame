// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "rules/stages.hpp"

#include <algorithm>
#include <cmath>

namespace cau {

std::vector<std::vector<Spawn>> buildWaves(const GameData& d, const std::string& kind, double budget) {
  const Json& cfg = d.balance()["stageSizing"]["waves"][kind];
  std::vector<std::pair<std::string, double>> mix;
  for (const auto& kv : cfg["mix"].items()) mix.emplace_back(kv.first, kv.second.num());
  // Biggest papers first, so they get their share before the budget runs out.
  std::stable_sort(mix.begin(), mix.end(), [&](const auto& a, const auto& b) { return d.enemy(a.first).hp > d.enemy(b.first).hp; });

  double remaining = budget;
  std::vector<Spawn> spawns;
  for (const auto& [type, share] : mix) {
    const double hp = d.enemy(type).hp;
    int n = static_cast<int>(jsRound(budget * share / hp));
    if (n == 0 && share > 0 && remaining >= hp) n = 1;
    n = std::min(n, static_cast<int>(std::floor(remaining / hp)));
    for (int i = 0; i < n; i++) spawns.push_back({type, hp});
    remaining -= n * hp;
  }
  const std::string smallest = mix.back().first;
  const double sHp = d.enemy(smallest).hp;
  while (remaining >= sHp) { spawns.push_back({smallest, sHp}); remaining -= sHp; }
  if (remaining > 0) {
    // Leftover health goes onto one extra-tough paper so the totals match exactly.
    if (spawns.empty()) spawns.push_back({smallest, sHp});
    spawns.back().hp += remaining;
  }
  // Deal the papers into waves, biggest first, always onto the lightest wave so far.
  const int waveCount = cfg["waveCount"].integer(1);
  std::vector<std::vector<Spawn>> waves(static_cast<size_t>(waveCount));
  std::vector<double> totals(static_cast<size_t>(waveCount), 0);
  std::vector<Spawn> sorted = spawns;
  std::stable_sort(sorted.begin(), sorted.end(), [](const Spawn& a, const Spawn& b) { return a.hp > b.hp; });
  for (const Spawn& s : sorted) {
    size_t i = static_cast<size_t>(std::min_element(totals.begin(), totals.end()) - totals.begin());
    waves[i].push_back(s);
    totals[i] += s.hp;
  }
  waves.erase(std::remove_if(waves.begin(), waves.end(), [](const auto& w) { return w.empty(); }), waves.end());
  return waves;
}

Stage buildStage(const GameData& d, const std::string& courseId, int index) {
  const Course& c = d.course(courseId);
  const Component& comp = c.components.at(static_cast<size_t>(index));
  const Json& sz = d.balance()["stageSizing"];
  Stage s;
  s.courseId = courseId;
  s.index = index;
  s.type = comp.type;
  s.weight = comp.weight;
  s.hpBudget = jsRound(sz["courseHpBudget"].num() * comp.weight / 100.0);
  s.deadline = sz["deadlineSeconds"]["base"].num() + sz["deadlineSeconds"]["perWeightPoint"].num() * comp.weight;
  if (comp.type == "midterm") s.boss = "midterm_paper";
  else if (comp.type == "final") s.boss = "final_exam";
  else s.waves = buildWaves(d, comp.type, s.hpBudget);
  return s;
}

double stageTotalHp(const Stage& s) {
  if (!s.boss.empty()) return s.hpBudget;
  double t = 0;
  for (const auto& w : s.waves) for (const auto& sp : w) t += sp.hp;
  return t;
}

}  // namespace cau
