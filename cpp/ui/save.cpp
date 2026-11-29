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

int SaveData::read() {
  std::ifstream f(path());
  std::string line;
  int damaged = 0;
  while (std::getline(f, line)) {
    std::istringstream in(line);
    std::string k;
    if (!(in >> k)) continue;  // blank line
    // Each line is read into temporaries and used only if it read cleanly: "credits banana"
    // makes `in >> v` fail, and "credits 5 7" leaves a word over. Either way the line is skipped.
    auto clean = [&in] { std::string extra; return !in.fail() && !(in >> extra); };
    bool ok = true;
    if (k == "lang") { std::string v; in >> v; ok = clean() && (v == "en" || v == "ru" || v == "uz"); if (ok) lang = v; }
    else if (k == "credits") { int v = 0; in >> v; ok = clean() && v >= 0; if (ok) credits = v; }
    else if (k == "ammo") { int a = 0, b = 0; in >> a >> b; ok = clean() && a >= 0 && b >= 0; if (ok) { maccoffee = a; nescafe = b; } }
    else if (k == "firstCoffee") { bool v = false; in >> v; ok = clean(); if (ok) firstCoffee = v; }
    else if (k == "tics") { int v = 0; in >> v; ok = clean() && v >= 0; if (ok) ticCount = v; }
    else if (k == "accepted" || k == "upgrade" || k == "achievement") {
      std::string v;
      in >> v;
      ok = clean();
      if (ok) (k == "accepted" ? accepted : k == "upgrade" ? upgrades : achievements).push_back(v);
    } else if (k == "wins") { std::string c; int w = 0; in >> c >> w; ok = clean() && w >= 0; if (ok) wins[c] = w; }
    else if (k == "progress") {
      std::string c;
      std::vector<double> scores;
      double v = 0;
      in >> c;
      while (in >> v) scores.push_back(v);
      ok = !c.empty() && in.eof();  // stopped at the end of the line, not at a bad word
      if (ok) progress[c] = scores;
    } else if (k == "result") {
      std::string c;
      Result r;
      in >> c >> r.percent >> r.letter >> r.points >> r.mercy;
      ok = clean();
      if (ok) results[c] = r;
    } else {
      ok = false;  // unknown key
    }
    if (!ok) damaged++;
  }
  return damaged;
}
