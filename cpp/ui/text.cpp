// Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
#include "ui/text.hpp"

#include <cstdio>

#include "data/embedded_data.hpp"

using namespace cau;

void Text::load(const std::string& lang) {
  en_ = Json::parse(embedded::text("en"));
  const std::string other = embedded::text(lang);
  cur_ = other.empty() ? en_ : Json::parse(other);
  lang_ = other.empty() ? "en" : lang;
}

const Json& Text::raw(const std::string& path) const {
  const Json& v = lookup(cur_, path);
  return v.isNull() ? lookup(en_, path) : v;
}

std::string Text::t(const std::string& path, const std::map<std::string, std::string>& vars) const {
  const Json& v = raw(path);
  std::string s = v.isString() ? v.str() : path;
  for (const auto& [k, val] : vars) {
    const std::string key = "{" + k + "}";
    for (size_t p = s.find(key); p != std::string::npos; p = s.find(key, p + val.size())) s.replace(p, key.size(), val);
  }
  return s;
}

const Json& Text::lookup(const Json& root, const std::string& path) {
  const Json* node = &root;
  size_t start = 0;
  while (start <= path.size()) {
    size_t dot = path.find('.', start);
    node = &(*node)[path.substr(start, dot == std::string::npos ? std::string::npos : dot - start)];
    if (dot == std::string::npos) break;
    start = dot + 1;
  }
  return *node;
}

std::string fmtNum(double v, int decimals) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%.*f", decimals, v);
  return buf;
}
