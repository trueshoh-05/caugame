// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "ui/save.hpp"

#include <fstream>
#include <sstream>

void SaveData::write() const {
  std::ofstream f(path());
  f << "lang " << lang << "\ncredits " << credits << "\nammo " << maccoffee << " " << nescafe << "\nfirstCoffee " << firstCoffee << "\ntics " << ticCount << "\n";
  for (const auto& a : accepted) f << "accepted " << a << "\n";
  for (const auto& u : upgrades) f << "upgrade " << u << "\n";
  for (const auto& a : achievements) f << "achievement " << a << "\n";
  for (const auto& [c, w] : wins) f << "wins " << c << " " << w << "\n";
  for (const auto& [c, p] : progress) { f << "progress " << c; for (double s : p) f << " " << s; f << "\n"; }
  for (const auto& [c, r] : results) f << "result " << c << " " << r.percent << " " << r.letter << " " << r.points << " " << r.mercy << "\n";
}

void SaveData::read() {
  std::ifstream f(path());
  std::string line;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string k;
    in >> k;
    if (k == "lang") in >> lang;
    else if (k == "credits") in >> credits;
    else if (k == "ammo") in >> maccoffee >> nescafe;
    else if (k == "firstCoffee") in >> firstCoffee;
    else if (k == "tics") in >> ticCount;
    else if (k == "accepted") { std::string v; in >> v; accepted.push_back(v); }
    else if (k == "upgrade") { std::string v; in >> v; upgrades.push_back(v); }
    else if (k == "achievement") { std::string v; in >> v; achievements.push_back(v); }
    else if (k == "wins") { std::string c; int w = 0; in >> c >> w; wins[c] = w; }
    else if (k == "progress") { std::string c; in >> c; double s; while (in >> s) progress[c].push_back(s); }
    else if (k == "result") { std::string c; Result r; in >> c >> r.percent >> r.letter >> r.points >> r.mercy; results[c] = r; }
  }
}
