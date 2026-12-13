#pragma once
#include "logic.h"
// Temperature history page, opened from the fridges / Sink / Boiler in the top bar: now, 24 h average, low and high,
// and a chart of the hourly mean (line) with each hour's low-high range (gray) and the average (dashed).

namespace ui {

// data: index|hour|mean|min|max lines (house.yaml temp_hours), index = this sensor's.
inline void temp_page(Display &it, const char *name, sensor::Sensor *now, const std::string &data, int index) {
  page_header(it, name);
  const auto v = temp_hours(data, index);
  float sum = 0, lo = NAN, hi = NAN;
  for (auto &h : v) {
    sum += h.mean;
    lo = std::isnan(lo) ? h.min : std::min(lo, h.min);
    hi = std::isnan(hi) ? h.max : std::max(hi, h.max);
  }
  const float avg = v.empty() ? NAN : sum / v.size();
  auto deg = [](float t) { return std::isnan(t) ? std::string("--") : fmt(t) + "°"; };
  const std::pair<const char *, float> stats[] = {{"Now", now->state}, {"24 h average", avg}, {"24 h low", lo}, {"24 h high", hi}};
  for (int i = 0; i < 4; i++) {
    txt(it, 48 + i * 444, 195, f_small, GRAY, TextAlign::TOP_LEFT, stats[i].first);
    txt(it, 48 + i * 444, 235, f_h1, BLACK, TextAlign::TOP_LEFT, deg(stats[i].second));
  }

  it.filled_rectangle(48, 350, 1776, 3, LIGHT);
  txt(it, 48, 380, f_h2, BLACK, TextAlign::TOP_LEFT, "Last 24 hours");
  if (v.empty()) {
    txt(it, 936, 800, f_txt, GRAY, TextAlign::CENTER, "No history");
    return;
  }
  // Chart, y axis labels on the left: whole degrees around the low and high.
  const Rect r{160, 480, 1664, 760};
  const float ymin = std::floor(lo) - 1, ymax = std::ceil(hi) + 1 + (int) (std::ceil(hi) - std::floor(lo)) % 2;  // even span: whole middle label
  auto Y = [&](float t) { return (int) (r.y + r.h - (t - ymin) / (ymax - ymin) * r.h); };
  for (float t : {ymin, (ymin + ymax) / 2, ymax}) {
    it.filled_rectangle(r.x, Y(t), r.w, 1, LIGHT);
    txt(it, r.x - 20, Y(t), f_small, GRAY, TextAlign::CENTER_RIGHT, fmt(t, 0) + "°");
  }
  const int n = v.size(), w = r.w / n;
  int px = 0, py = 0;
  for (int i = 0; i < n; i++) {
    const int x = r.x + i * w, xc = x + w / 2, y = Y(v[i].mean);
    it.filled_rectangle(x + 6, Y(v[i].max), w - 12, std::max(2, Y(v[i].min) - Y(v[i].max)), LIGHT);
    if (i > 0)
      for (int d = -2; d <= 2; d++) it.line(px, py + d, xc, y + d, BLACK);  // 5 px line
    it.filled_circle(xc, y, 7, BLACK);
    px = xc, py = y;
    if (v[i].hour % 3 == 0) txt(it, xc, r.y + r.h + 16, f_small, GRAY, TextAlign::TOP_CENTER, hour12(v[i].hour));
  }
  for (int x = r.x; x < r.x + r.w; x += 30) it.filled_rectangle(x, Y(avg) - 1, 16, 3, GRAY);
  txt(it, r.x + r.w, Y(avg) - 8, f_small, GRAY, TextAlign::BOTTOM_RIGHT, "average " + deg(avg));
}

}  // namespace ui
