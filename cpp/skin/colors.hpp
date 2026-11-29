// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// The terminal colour palette (ANSI escape codes) and the colour for each message tone.
#pragma once
#include "units/arena.hpp"

namespace col {

constexpr const char* reset = "\x1b[0m";
constexpr const char* bold = "\x1b[1m";
constexpr const char* red = "\x1b[31m";
constexpr const char* green = "\x1b[32m";
constexpr const char* yellow = "\x1b[33m";
constexpr const char* blue = "\x1b[34m";
constexpr const char* magenta = "\x1b[35m";
constexpr const char* cyan = "\x1b[36m";
constexpr const char* white = "\x1b[97m";
constexpr const char* gray = "\x1b[90m";
constexpr const char* bgRed = "\x1b[41m";
constexpr const char* bgBlue = "\x1b[44m";
constexpr const char* bgGray = "\x1b[100m";

// Toasts and floating text carry a tone (cau::Tone); this is its colour.
inline const char* tone(int t) {
  switch (t) {
    case cau::ToneAccent: return yellow;
    case cau::ToneRed: return red;
    case cau::ToneGreen: return green;
    case cau::ToneCyan: return cyan;
    case cau::ToneDim: return gray;
    default: return white;
  }
}

}  // namespace col
