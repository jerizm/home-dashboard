#pragma once
#include "logic.h"
// Transit page, opened from the transit box: LIRR both ways, subway lines, buses, service changes.
// Data: sensor.reterminal_transit_feeds / _arrivals attributes (HA package), one |-separated line per item.

namespace ui {

struct Transit {
  font::Font *icon;           // MDI: train, subway, bus
  const char *station, *subway_station;  // LIRR and subway home stations
  const std::string &west;    // time|GCT or Penn|track|note
  const std::string &east;    // departs|GCT or Penn|track|arrives at the home station
  const std::string &none;    // why there are no eastbound trains (the LIRR home sensor)
  const std::string &subway;  // line|times
  const std::string &buses;   // route|times
  const std::string &alerts;  // tag|when|header
};

inline void transit_page(Display &it, const Transit &t) {
  page_header(it, "Transit");
  auto head = [&](int x, int y, const char *icon, const char *label) {
    txt(it, x, y + 4, t.icon, BLACK, TextAlign::TOP_LEFT, icon);
    txt(it, x + 52, y, f_h2, BLACK, TextAlign::TOP_LEFT, label);
  };

  // LIRR, left column.
  head(48, 180, "\U000F052C", ("LIRR " + std::string(t.station) + " to Manhattan").c_str());
  int y = 240;
  for (auto &r : lines(t.west)) {
    if (y > 240 + 4 * 46) break;
    txt(it, 48, y, f_txt_b, BLACK, TextAlign::TOP_LEFT, field(r, 0));
    txt(it, 200, y, f_txt, BLACK, TextAlign::TOP_LEFT, field(r, 1));
    if (!field(r, 2).empty()) txt(it, 340, y + 6, f_small, GRAY, TextAlign::TOP_LEFT, "Track " + field(r, 2));
    txt(it, 560, y, f_txt_b, BLACK, TextAlign::TOP_LEFT, field(r, 3));
    y += 46;
  }
  if (y == 240) txt(it, 48, y, f_txt, GRAY, TextAlign::TOP_LEFT, "No trains");

  head(48, 480, "\U000F052C", ("Manhattan to " + std::string(t.station)).c_str());
  y = 540;
  for (auto &r : lines(t.east)) {
    if (y > 540 + 4 * 46) break;
    txt(it, 48, y, f_txt_b, BLACK, TextAlign::TOP_LEFT, field(r, 0));
    txt(it, 200, y, f_txt, BLACK, TextAlign::TOP_LEFT, field(r, 1));
    txt(it, 340, y, f_txt, BLACK, TextAlign::TOP_LEFT, "arrives " + field(r, 3));
    if (!field(r, 2).empty()) txt(it, 640, y + 6, f_small, GRAY, TextAlign::TOP_LEFT, "Track " + field(r, 2));
    y += 46;
  }
  if (y == 540) txt(it, 48, y, f_txt, GRAY, TextAlign::TOP_LEFT, t.none.empty() ? "No trains" : t.none);

  // Subway and buses, right column.
  it.filled_rectangle(960, 180, 3, 580, LIGHT);
  head(1000, 180, "\U000F06AC", ("Subway at " + std::string(t.subway_station)).c_str());
  y = 245;
  for (auto &r : lines(t.subway)) {
    if (y > 245 + 3 * 58) break;
    it.filled_circle(1026, y + 22, 26, BLACK);
    it.print(1026, y + 22, f_txt_b, WHITE, TextAlign::CENTER, field(r, 0).c_str(), BLACK);
    const std::string times = field(r, 1);
    txt(it, 1076, y, f_txt, times.empty() ? GRAY : BLACK, TextAlign::TOP_LEFT, times.empty() ? "--" : times);
    y += 58;
  }
  head(1000, 500, "\U000F00E7", "Buses");
  y = 560;
  for (auto &r : lines(t.buses)) {
    if (y > 560 + 58) break;
    txt(it, 1000, y, f_txt_b, BLACK, TextAlign::TOP_LEFT, field(r, 0));
    const std::string times = field(r, 1);
    txt(it, 1110, y, f_txt, times.empty() ? GRAY : BLACK, TextAlign::TOP_LEFT, times.empty() ? "--" : times);
    y += 58;
  }

  // Service changes, full width.
  it.filled_rectangle(48, 790, 1776, 3, LIGHT);
  txt(it, 48, 805, f_h2, BLACK, TextAlign::TOP_LEFT, "Service changes");
  y = 875;
  for (auto &r : lines(t.alerts)) {
    const bool now = field(r, 1) == "Now";
    auto width = [&](const std::string &s) {
      int x, y, w, h;
      it.get_text_bounds(0, 0, s.c_str(), f_small, TextAlign::TOP_LEFT, &x, &y, &w, &h);
      return w;
    };
    auto when = wrap(field(r, 1), width, 330, 2), head = wrap(field(r, 2), width, 1270, 2);
    const int h = (int) std::max(when.size(), head.size()) * 38;
    if (y + h > 1396) break;
    txt(it, 48, y - 4, f_txt_b, BLACK, TextAlign::TOP_LEFT, field(r, 0));
    for (size_t i = 0; i < when.size(); i++)
      txt(it, 210, y + i * 38, f_small, now ? BLACK : GRAY, TextAlign::TOP_LEFT, when[i]);
    for (size_t i = 0; i < head.size(); i++) txt(it, 554, y + i * 38, f_small, BLACK, TextAlign::TOP_LEFT, head[i]);
    y += h + 16;
  }
  if (y == 875) txt(it, 48, y, f_txt, GRAY, TextAlign::TOP_LEFT, "Good service");
}

}  // namespace ui
