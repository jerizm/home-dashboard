#pragma once
#include "logic.h"
// "What to wear" tile: coat, gloves, umbrella, boots for the next 12 hours of the hourly forecast (°F).

namespace ui {

// Suggested area: 370 x 220.
inline void wear(Display &it, Rect r, font::Font *icon, const std::string &hourly) {
  txt(it, r.x, r.y, icon, BLACK, TextAlign::TOP_LEFT, "\U000F02C8");  // hanger
  txt(it, r.x + 70, r.y + 12, f_small, GRAY, TextAlign::TOP_LEFT, "What to wear");
  auto v = wear_items(hourly);
  if (v.empty()) v = {"--"};
  for (size_t i = 0; i < v.size(); i++) txt(it, r.x, r.y + 72 + i * 46, f_txt_b, BLACK, TextAlign::TOP_LEFT, v[i]);
}

}  // namespace ui
