// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Saved progress, kept in a plain text file (cau_save.txt) next to the game, one fact per line:
//   credits 120
//   progress computer_programming 85 92
//   result calculus_for_engineers 91.2 A 4 0
#pragma once
#include <map>
#include <string>
#include <vector>

struct SaveData {
  std::map<std::string, std::vector<double>> progress;
  struct Result { double percent = 0; std::string letter; double points = 0; bool mercy = false; };
  std::map<std::string, Result> results;
  std::map<std::string, int> wins;
  std::vector<std::string> accepted, upgrades, achievements;
  int credits = 0, maccoffee = 3, nescafe = 0, ticCount = 0;
  bool firstCoffee = false;
  std::string lang = "en";

  static std::string path() { return "cau_save.txt"; }

  void write() const;  // writes the whole file
  int read();          // reads it back and returns how many damaged lines it skipped;
                       // a missing file leaves the defaults
};
