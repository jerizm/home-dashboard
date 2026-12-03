#pragma once
// "What to wear" tile: coat, gloves, umbrella, boots for the next 12 hours of the hourly forecast (°F).

namespace ui {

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

// Suggested area: 370 x 220.
inline void wear(Display &it, Rect r, font::Font *icon, const std::string &hourly) {
  txt(it, r.x, r.y, icon, BLACK, TextAlign::TOP_LEFT, "\U000F02C8");  // hanger
  txt(it, r.x + 70, r.y + 12, f_small, GRAY, TextAlign::TOP_LEFT, "What to wear");
  auto v = wear_items(hourly);
  if (v.empty()) v = {"--"};
  for (size_t i = 0; i < v.size(); i++) txt(it, r.x, r.y + 72 + i * 46, f_txt_b, BLACK, TextAlign::TOP_LEFT, v[i]);
}

}  // namespace ui
