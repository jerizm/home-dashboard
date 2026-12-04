#pragma once
#include "logic.h"
// "What to wear" tile: coat, gloves, umbrella, boots for the next 12 hours of the hourly forecast (°F).

namespace ui {

// MDI glyph for a wear_items() line; MDI has no jacket, glove or boot icons, so these are the closest.
inline const char *wear_glyph(const std::string &s) {
  if (s == "No jacket") return "\U000F0A7B";             // tshirt-crew
  if (s.rfind("Umbrella", 0) == 0) return "\U000F054A";  // umbrella
  if (s == "Hat & gloves") return "\U000F0BA4";          // hat-fedora
  if (s == "Gloves") return "\U000F0E46";                // hand-back-left
  if (s == "Boots") return "\U000F0B47";                 // shoe-formal
  return "\U000F109E";                                   // coat-rack: the coats and jackets
}

// Suggested area: 370 x 220.
inline void wear(Display &it, Rect r, font::Font *icon, font::Font *item_icon, const std::string &hourly) {
  txt(it, r.x, r.y, icon, BLACK, TextAlign::TOP_LEFT, "\U000F02C8");  // hanger
  txt(it, r.x + 70, r.y + 12, f_small, GRAY, TextAlign::TOP_LEFT, "What to wear");
  auto v = wear_items(hourly);
  if (v.empty()) {
    txt(it, r.x, r.y + 72, f_txt_b, BLACK, TextAlign::TOP_LEFT, "--");
    return;
  }
  for (size_t i = 0; i < v.size(); i++) {
    int y = r.y + 72 + i * 46;
    txt(it, r.x, y, item_icon, BLACK, TextAlign::TOP_LEFT, wear_glyph(v[i]));
    txt(it, r.x + 54, y, f_txt_b, BLACK, TextAlign::TOP_LEFT, v[i]);
  }
}

}  // namespace ui
