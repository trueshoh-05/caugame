// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// Small maths helpers shared by the rules and the arena.
#pragma once
#include <algorithm>
#include <cmath>

namespace cau {

constexpr double kTile = 16;  // one map / room tile, in pixels
constexpr double kPi = 3.14159265358979323846;

inline double clamp(double v, double lo, double hi) { return std::max(lo, std::min(hi, v)); }
inline double lerp(double a, double b, double t) { return a + (b - a) * t; }

// JavaScript's Math.round (halves round up), so C++ and the web game agree to the point.
inline double jsRound(double x) { return std::floor(x + 0.5); }

}  // namespace cau
