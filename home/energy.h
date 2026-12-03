#pragma once
// Energy page, opened from the Electricity and Solar tiles: power now, today's totals, each panel's
// production today (laid out like the roof), used vs. solar for the last 24 hours, and use per circuit.

namespace ui {

struct Energy {
  sensor::Sensor *used, *solar, *grid;  // W; grid < 0 = exporting
  sensor::Sensor *panels[15];           // Wh today: 5 tall (left column) then 10 short (right), as on the roof
  const std::string &hours, &days;      // one line per hour / day: label|used Wh|solar Wh
  const std::string &circuits;          // last 24 hours, largest first: name|Wh
};

inline std::string energy_w(float w) {
  if (std::isnan(w)) return "--";
  return std::fabs(w) >= 1000 ? fmt(w / 1000, 2) + " kW" : fmt(w, 0) + " W";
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

// Two bars per slot, side by side: used (black), solar (gray).
inline void energy_bars(Display &it, Rect r, const std::vector<std::pair<float, float>> &v, float max, int gap) {
  const int n = v.size(), w = (r.w - (n - 1) * gap) / n, half = (w - 4) / 2;
  for (int i = 0; i < n; i++) {
    const int x = r.x + i * (w + gap), h1 = (int) (r.h * v[i].first / max), h2 = (int) (r.h * v[i].second / max);
    if (h1 > 0) it.filled_rectangle(x, r.y + r.h - h1, half, h1, BLACK);
    if (h2 > 0) it.filled_rectangle(x + half + 4, r.y + r.h - h2, half, h2, GRAY);
  }
  it.filled_rectangle(r.x, r.y + r.h, r.w, 2, BLACK);
}

inline void energy_chart(Display &it, int y, const std::string &data, int h) {
  txt(it, 48, y, f_h2, BLACK, TextAlign::TOP_LEFT, "Last 24 hours");
  std::vector<int> label;
  std::vector<std::pair<float, float>> v;
  float max = 0;
  energy_rows(data, label, v, max);
  if (max <= 0) return;
  txt(it, 1824, y + 8, f_small, GRAY, TextAlign::TOP_RIGHT, "max " + fmt(max / 1000, 2) + " kWh");
  const int gap = 10;
  const Rect r{48, (int16_t) (y + 70), 1776, (int16_t) h};
  energy_bars(it, r, v, max, gap);
  const int n = v.size(), w = (r.w - (n - 1) * gap) / n;
  for (int i = 0; i < n; i++) {
    if (label[i] % 3) continue;
    char buf[8];
    snprintf(buf, sizeof(buf), "%d %s", (label[i] + 11) % 12 + 1, label[i] < 12 ? "AM" : "PM");
    txt(it, r.x + i * (w + gap) + w / 2, r.y + h + 12, f_small, GRAY, TextAlign::TOP_CENTER, buf);
  }
}

// Use per circuit (IoTaWatt), 2 columns of 5, bars scaled to the largest.
inline void energy_circuits(Display &it, int y, const std::string &data) {
  txt(it, 48, y, f_h2, BLACK, TextAlign::TOP_LEFT, "Last 24 hours by circuit");
  std::vector<std::pair<std::string, float>> c;
  float max = 0;
  for (auto &line : split(data, '\n')) {
    auto f = split(line, '|');
    if (f.size() < 2) continue;
    c.push_back({f[0], std::max(0.f, (float) atof(f[1].c_str()))});
    max = std::max(max, c.back().second);
  }
  if (max <= 0) return;
  for (size_t i = 0; i < c.size() && i < 10; i++) {
    const int x = 48 + (i / 5) * 908, yy = y + 64 + (i % 5) * 44, bw = (int) (370 * c[i].second / max);
    txt(it, x, yy, f_small, BLACK, TextAlign::TOP_LEFT, c[i].first);
    if (bw > 0) it.filled_rectangle(x + 320, yy + 6, bw, 28, GRAY);
    txt(it, x + 868, yy, f_small, BLACK, TextAlign::TOP_RIGHT, fmt(c[i].second / 1000, 1) + " kWh");
  }
}

inline void energy_page(Display &it, const Energy &e) {
  page_header(it, "Energy");

  // Now.
  const float g = e.grid->state;
  const std::pair<const char *, std::string> now[] = {
      {"Using", energy_w(e.used->state)},
      {"Solar", energy_w(e.solar->state)},
      {std::isnan(g) || g >= 0 ? "From grid" : "To grid", energy_w(std::fabs(g))}};
  for (int i = 0; i < 3; i++) {
    txt(it, 48 + i * 320, 195, f_small, GRAY, TextAlign::TOP_LEFT, now[i].first);
    txt(it, 48 + i * 320, 235, f_h1, BLACK, TextAlign::TOP_LEFT, now[i].second);
  }

  // Today, from the daily statistics (one row).
  std::vector<int> wd;
  std::vector<std::pair<float, float>> dv;
  float dmax = 0;
  energy_rows(e.days, wd, dv, dmax);
  // Just after midnight HA has no row for today yet: the last row is then yesterday.
  const time_t n = ::time(nullptr);
  struct tm lt;
  localtime_r(&n, &lt);
  const bool have = !dv.empty() && wd.back() == (lt.tm_wday + 6) % 7;  // weekday 0 = Monday, as in HA
  kv(it, 48, 370, 900, "Used today", have ? fmt(dv.back().first / 1000) + " kWh" : "--");
  kv(it, 48, 430, 900, "Solar today", have ? fmt(dv.back().second / 1000) + " kWh" : "--");
  if (have && dv.back().first > 0)
    kv(it, 48, 490, 900, "Solar share", fmt(std::min(100.f, 100 * dv.back().second / dv.back().first), 0) + " %");

  // Panels today: 2 columns (2:3), 10 rows; the left column's 5 panels are 2 rows tall.
  it.filled_rectangle(1018, 190, 3, 560, LIGHT);
  float pmax = 0, total = 0;
  for (auto *p : e.panels)
    if (!std::isnan(p->state)) pmax = std::max(pmax, p->state), total += p->state;
  txt(it, 1060, 185, f_h2, BLACK, TextAlign::TOP_LEFT, "Panels today");
  txt(it, 1824, 193, f_txt_b, BLACK, TextAlign::TOP_RIGHT, fmt(total / 1000, 1) + " kWh");
  const int x0 = 1060, y0 = 260, gap = 6, rh = 44, lw = 302, rw = 764 - lw - gap;
  for (int i = 0; i < 15; i++) {
    const bool tall = i < 5;
    const int x = tall ? x0 : x0 + lw + gap, w = tall ? lw : rw, h = tall ? 2 * rh + gap : rh;
    const int y = y0 + (tall ? i : i - 5) * (h + gap);
    const float wh = e.panels[i]->state, f = pmax > 0 && !std::isnan(wh) ? wh / pmax : 0;
    const Color fill = f >= 0.9f ? BLACK : f >= 0.6f ? GRAY : f > 0 ? LIGHT : WHITE;
    const Color ink = f >= 0.6f ? WHITE : BLACK;
    it.filled_rectangle(x, y, w, h, fill);
    if (fill == WHITE) it.rectangle(x, y, w, h, LIGHT);
    it.print(x + w / 2, y + h / 2, f_small, ink, TextAlign::CENTER, (fmt(wh, 0) + " Wh").c_str(), fill);
  }

  it.filled_rectangle(48, 790, 1776, 3, LIGHT);
  it.filled_rectangle(480, 822, 28, 28, BLACK);
  txt(it, 520, 816, f_small, GRAY, TextAlign::TOP_LEFT, "Used");
  it.filled_rectangle(660, 822, 28, 28, GRAY);
  txt(it, 700, 816, f_small, GRAY, TextAlign::TOP_LEFT, "Solar");
  energy_chart(it, 810, e.hours, 170);
  energy_circuits(it, 1110, e.circuits);
}

}  // namespace ui
