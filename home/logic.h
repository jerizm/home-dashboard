#pragma once
#include <algorithm>
#include <cstdlib>
#include <functional>
#include <string>
#include <vector>
// Pure logic of the home/ pages: parsing and rules, no drawing. Needs ui::split (ui.h).
// Host test: c++ -std=c++17 home/test/logic_test.cpp -o /tmp/logic_test && /tmp/logic_test

namespace ui {

// One |-separated line per item -> fields per line; field() is "" past the end.
inline std::vector<std::vector<std::string>> lines(const std::string &s) {
  std::vector<std::vector<std::string>> out;
  for (auto &line : split(s, '\n')) out.push_back(split(line, '|'));
  return out;
}
inline std::string field(const std::vector<std::string> &r, size_t i) { return i < r.size() ? r[i] : std::string(); }

// Removes the last UTF-8 character (continuation bytes, then the lead byte).
inline void pop_char(std::string &s) {
  while (!s.empty()) {
    const char c = s.back();
    s.pop_back();
    if ((c & 0xC0) != 0x80) break;
  }
}

// 0-23 -> "12 AM", "3 PM".
inline std::string hour12(int h) { return std::to_string((h + 11) % 12 + 1) + (h < 12 ? " AM" : " PM"); }

// Greedy word wrap into at most max lines of width w; "..." ends the last line when text is left over.
// width(text) gives the drawn width in px.
inline std::vector<std::string> wrap(const std::string &s, const std::function<int(const std::string &)> &width, int w,
                                     int max) {
  std::vector<std::string> lines{""};
  for (auto &word : split(s, ' ')) {
    if (word.empty()) continue;
    std::string &cur = lines.back();
    const std::string next = cur.empty() ? word : cur + " " + word;
    if (cur.empty() || width(next) <= w) {
      cur = next;
      continue;
    }
    if ((int) lines.size() == max) {
      while (!cur.empty() && width(cur + "...") > w) pop_char(cur);
      cur += "...";
      break;
    }
    lines.push_back(word);
  }
  return lines;
}

// Parses label|used|solar lines.
inline void energy_rows(const std::string &s, std::vector<int> &label, std::vector<std::pair<float, float>> &v,
                        float &max) {
  for (auto &line : split(s, '\n')) {
    auto f = split(line, '|');
    if (f.size() < 3) continue;
    label.push_back(atoi(f[0].c_str()));
    v.push_back({std::max(0.f, (float) atof(f[1].c_str())), std::max(0.f, (float) atof(f[2].c_str()))});
    max = std::max({max, v.back().first, v.back().second});
  }
}

// name|Wh lines -> (name, Wh >= 0).
inline std::vector<std::pair<std::string, float>> circuit_rows(const std::string &s) {
  std::vector<std::pair<std::string, float>> c;
  for (auto &f : lines(s))
    if (f.size() >= 2) c.push_back({f[0], std::max(0.f, (float) atof(f[1].c_str()))});
  return c;
}

// Hourly temperature statistics, index|hour|mean|min|max lines -> the rows of sensor `index`.
struct TempHour {
  int hour;
  float mean, min, max;
};
inline std::vector<TempHour> temp_hours(const std::string &s, int index) {
  std::vector<TempHour> v;
  for (auto &f : lines(s))
    if (f.size() >= 5 && !f[0].empty() && atoi(f[0].c_str()) == index)
      v.push_back({atoi(f[1].c_str()), (float) atof(f[2].c_str()), (float) atof(f[3].c_str()), (float) atof(f[4].c_str())});
  return v;
}

// Hourly lines: condition|temperature|precipitation probability|precipitation|hour|feels like. Max 3 items.
inline std::vector<std::string> wear_items(const std::string &hourly) {
  int lo = 999, prob = 0;
  bool rain = false, snow = false;
  for (auto &line : split(hourly, '\n')) {
    auto f = split(line, '|');
    if (f.size() < 5) continue;
    lo = std::min(lo, atoi((f.size() > 5 && !f[5].empty() ? f[5] : f[1]).c_str()));  // feels like, else temperature
    prob = std::max(prob, atoi(f[2].c_str()));
    const std::string &c = f[0];
    snow |= c == "snowy" || c == "snowy-rainy";
    rain |= c == "rainy" || c == "pouring" || c == "lightning-rainy" || c == "snowy-rainy";
  }
  if (lo == 999) return {};
  std::vector<std::string> v{lo < 32 ? "Winter coat" : lo < 42 ? "Warm coat" : lo < 52 ? "Jacket" : lo < 62 ? "Light jacket" : "No jacket"};
  if (rain || (prob >= 40 && !snow)) v.push_back(prob > 0 ? "Umbrella " + std::to_string(prob) + " %" : "Umbrella");
  if (lo < 32) v.push_back("Hat & gloves");
  else if (lo < 40) v.push_back("Gloves");
  if (snow) v.push_back("Boots");
  if (v.size() > 3) v.resize(3);
  return v;
}

}  // namespace ui
