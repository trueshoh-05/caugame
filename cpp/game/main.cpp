// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// CAU: Semester Survivor, terminal edition: the program's entry point.
// Reads the command-line options and starts the Game (game.hpp).
//
// The same C++ game core as the browser version (rules, stages, grades, the arena fight),
// with a text-mode front end: coloured characters in your terminal and keyboard controls.
// All game data (balance, courses, professors, rooms, text in en/ru/uz) is built in.
//
// Build:    make            (or CMake; or the one-file version, see README.md)
// Options:  --lang en|ru|uz   --bot (watch a scripted student play a whole semester)
//           --reset (forget saved progress)
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>

#include "game/game.hpp"
#include "ui/terminal.hpp"

int main(int argc, char** argv) {
  bool bot = false, reset = false;
  std::string lang;
  const char* usage = "CAU: Semester Survivor (terminal edition)\n  --lang en|ru|uz   --reset   --bot\n";
  for (int i = 1; i < argc; i++) {
    const std::string a = argv[i];
    if (a == "--bot") bot = true;
    else if (a == "--reset") reset = true;
    else if (a == "--lang") {
      lang = i + 1 < argc ? argv[++i] : "";
      if (lang != "en" && lang != "ru" && lang != "uz") {
        std::fprintf(stderr, "unknown language '%s': use en, ru or uz\n", lang.c_str());
        return 2;
      }
    } else if (a == "--help" || a == "-h") {
      std::printf("%s", usage);
      return 0;
    } else {
      std::fprintf(stderr, "unknown option '%s'\n%s", a.c_str(), usage);
      return 2;
    }
  }
  int cols = 80, rows = 30;
  if (!bot && term::size(cols, rows) && (cols < 78 || rows < 26))
    std::printf("Tip: make the terminal at least 78x26 (it is %dx%d) so the arena fits.\nPress Enter to continue...\n", cols, rows), std::getchar();
  term::enableRaw();
  std::atexit([] { term::restore(); term::write("\x1b[0m\x1b[?25h\n"); });
  try {
    Game game(bot, lang, reset);
    return game.run();
  } catch (const std::exception& e) {
    term::restore();
    std::fprintf(stderr, "error: %s\n", e.what());
    return 1;
  }
}
