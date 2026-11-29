// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
// In-game text in three languages (en, ru, uz), looked up by key, e.g. t("ui.title").
// A key missing in Russian or Uzbek falls back to English.
#pragma once
#include <map>
#include <string>

#include "core/json.hpp"

class Text {
 public:
  void load(const std::string& lang);
  const std::string& lang() const { return lang_; }
  // The raw JSON at a dotted path (e.g. "professors.metroman.quest").
  const cau::Json& raw(const std::string& path) const;
  // The string at a path, with {name} placeholders filled in from vars.
  std::string t(const std::string& path, const std::map<std::string, std::string>& vars = {}) const;

 private:
  cau::Json en_, cur_;
  std::string lang_ = "en";
  static const cau::Json& lookup(const cau::Json& root, const std::string& path);
};

// A number as text with a fixed number of decimals.
std::string fmtNum(double v, int decimals = 0);
