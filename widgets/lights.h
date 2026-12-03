// Lights: tile with List and a timer (HA script that switches a light off after a few minutes),
// touching its title opens a sub-page with one toggle per light.
#pragma once
#include "ui.h"

namespace ui {

// One light or switch, registered by widgets/light.yaml in the panel named `panel`.
struct LightItem {
  std::string panel;
  const char *name, *entity;
  text_sensor::TextSensor *state;
  bool on() const { return state->state == "on"; }
  bool ok() const { return state->state == "on" || state->state == "off"; }
};
inline std::vector<LightItem> &light_items() {
  static std::vector<LightItem> l;
  return l;
}
inline void add_light(const std::string &panel, const char *name, const char *entity, text_sensor::TextSensor *s) {
  light_items().push_back({panel, name, entity, s});
}

struct Lights {
  const char *key;  // widget id (sub-page key, `panel` of the lights)
  const char *title;
  const char *timer_label;  // e.g. "Hall 5 min"
  text_sensor::TextSensor *timer_state, *timer_since;  // timer script: state (on = running), last_triggered
  int minutes;
  std::string &msg;  // command feedback
  void (*send)(const std::string &action, const std::string &entities);
  void (*timer)(bool start);
};

// "2026-11-14T20:42:13.123+00:00" -> time_t (0 when unreadable).
inline time_t iso_time(const std::string &s) {
  int y, mo, d, h, mi, sec;
  if (sscanf(s.c_str(), "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &sec) != 6) return 0;
  int off = 0;
  size_t p = s.find_first_of("+-", 19);
  if (p != std::string::npos && p + 5 < s.size() + 1) {
    int oh = 0, om = 0;
    sscanf(s.c_str() + p + 1, "%d:%d", &oh, &om);
    off = (s[p] == '-' ? -1 : 1) * (oh * 3600 + om * 60);
  }
  // days from civil (Howard Hinnant), UTC
  y -= mo <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned) (y - era * 400);
  const unsigned doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  const long days = (long) era * 146097 + (long) doe - 719468;
  return (time_t) (days * 86400 + h * 3600 + mi * 60 + sec - off);
}

// Minutes left (rounded up) when the timer is running, 0 otherwise.
inline int timer_left(const Lights &l) {
  if (l.timer_state->state != "on") return 0;
  const time_t start = iso_time(l.timer_since->state);
  if (start == 0) return 0;
  const long left = (long) (start + l.minutes * 60 - ::time(nullptr));
  return left <= 0 ? 1 : (int) std::min<long>((left + 59) / 60, l.minutes);
}

inline std::string fmt_left(const char *f, int n) {
  char buf[48];
  snprintf(buf, sizeof(buf), f, n);
  return buf;
}

inline std::vector<LightItem *> lights_of(const char *key) {
  std::vector<LightItem *> out;
  for (auto &l : light_items())
    if (l.panel == key) out.push_back(&l);
  return out;
}

// Comma-separated entities of the panel (available ones only: HA rejects the call otherwise).
inline std::string light_entities(const char *key) {
  std::string out;
  for (auto *l : lights_of(key))
    if (l->ok()) out += (out.empty() ? "" : ",") + std::string(l->entity);
  return out;
}

inline std::string lights_count(const char *key) {
  const Strings &t = tr();
  int n = 0;
  for (auto *l : lights_of(key)) n += l->on();
  if (n == 0) return t.lights_none;
  return std::to_string(n) + (n == 1 ? t.light_on_one : t.light_on_many);
}

// Small button: label (f_small) centered, black when primary.
inline void small_button(Display &it, Rect r, const std::string &label, bool primary, std::function<void()> fn) {
  if (primary) {
    box(it, r, true, 3, BLACK, 16);
    it.print(r.x + r.w / 2, r.y + r.h / 2, fit(it, label, r.w - 16, {f_txt_b, f_small}), WHITE, TextAlign::CENTER,
             label.c_str(), BLACK);
  } else {
    box(it, r, false, 3, BLACK, 16);
    txt(it, r.x + r.w / 2, r.y + r.h / 2, fit(it, label, r.w - 16, {f_txt_b, f_small}), BLACK, TextAlign::CENTER, label);
  }
  zone(r, std::move(fn));
}

// One light: black when on, gray when unavailable; touching it toggles the light.
inline void light_cell(Display &it, Rect b, LightItem *li, const Lights &l) {
  const Strings &t = tr();
  const bool on = li->on(), big = b.h >= 160;
  box(it, b, on, 3, li->ok() ? BLACK : LIGHT, 18);
  const Color fg = on ? WHITE : li->ok() ? BLACK : GRAY, bg = on ? BLACK : WHITE;
  const int tx = b.x + (big ? 110 : 84), cy = b.y + b.h / 2;
  it.print(b.x + (big ? 30 : 18), cy, i_s, fg, TextAlign::CENTER_LEFT, on ? "\U000F06E8" : "\U000F0336", bg);
  it.print(tx, cy + 2, fit(it, li->name, b.x2() - tx - 12, big ? std::initializer_list<font::Font *>{f_h2, f_txt_b}
                                                             : std::initializer_list<font::Font *>{f_txt_b, f_small}),
           fg, TextAlign::BOTTOM_LEFT, li->name, bg);
  it.print(tx, cy + 6, f_small, on ? LIGHT : GRAY, TextAlign::TOP_LEFT,
           on ? t.light_is_on : li->ok() ? t.light_is_off : "--", bg);
  if (li->ok()) {
    const std::string e = li->entity;
    zone(b, [l, e] { l.send("homeassistant.toggle", e); l.msg = ""; hold(); });
  }
}

inline void lights_page(Display &it, const Lights &l) {
  const Strings &t = tr();
  page_header(it, l.title);
  auto items = lights_of(l.key);

  // One toggle per light, 2 columns on the left.
  const int cols = 2, bw = 540, bh = 200, gap = 30;
  for (size_t i = 0; i < items.size(); i++)
    light_cell(it, {(int16_t) (48 + (i % cols) * (bw + gap)), (int16_t) (200 + (i / cols) * (bh + gap)), bw, bh},
               items[i], l);

  // Right column: all on / all off, timer.
  const int x = 1240, w = 584;
  it.filled_rectangle(1180, 200, 3, 1150, LIGHT);
  const char *key = l.key;
  button(it, {(int16_t) x, 200, (int16_t) w, 200}, t.lights_all_on, false,
         [l, key] { l.send("homeassistant.turn_on", light_entities(key)); hold(); });
  button(it, {(int16_t) x, 430, (int16_t) w, 200}, t.lights_all_off, true,
         [l, key] { l.send("homeassistant.turn_off", light_entities(key)); hold(); });

  if (!*l.timer_label) {  // no timer (empty timer_label)
    if (!l.msg.empty()) txt(it, 48, 1330, f_txt, GRAY, TextAlign::TOP_LEFT, l.msg);
    return;
  }
  const int left = timer_left(l);
  txt(it, x, 700, i_s, BLACK, TextAlign::TOP_LEFT, "\U000F051B");
  txt(it, x + 70, 708, f_h2, BLACK, TextAlign::TOP_LEFT, l.timer_label);
  txt(it, x, 790, f_txt, GRAY, TextAlign::TOP_LEFT, left ? fmt_left(t.timer_off_in, left) : std::string(t.timer_idle));
  button(it, {(int16_t) x, 870, (int16_t) w, 200}, left ? t.timer_restart : t.timer_start, true,
         [l] { l.timer(true); hold(); });
  if (left)
    button(it, {(int16_t) x, 1100, (int16_t) w, 200}, t.cancel, false, [l] { l.timer(false); hold(); });
  if (!l.msg.empty()) txt(it, 48, 1330, f_txt, GRAY, TextAlign::TOP_LEFT, l.msg);
}

// Dashboard panel (e.g. 764 x 600): title (opens the sub-page) and All off, one toggle per light, timer last.
inline void lights_panel(Display &it, Rect r, const Lights &l, std::function<void()> show_page) {
  const Strings &t = tr();
  const char *key = l.key;
  title(it, r.x, r.y, "\U000F1253", l.title);
  zone({(int16_t) (r.x - 14), (int16_t) (r.y - 15), (int16_t) (r.w - 300), 90}, show_page);
  small_button(it, {(int16_t) (r.x2() - 280), r.y, 280, 66}, t.lights_all_off, true,
               [l, key] { l.send("homeassistant.turn_off", light_entities(key)); hold(); });

  auto items = lights_of(key);
  const int n = items.size() + (*l.timer_label ? 1 : 0), rows = (n + 1) / 2, gap = 16, top = r.y + 90;
  const int16_t cw = (r.w - gap) / 2, ch = (r.h - 90 - (rows - 1) * gap) / rows;
  for (int i = 0; i < n; i++) {
    const Rect b{(int16_t) (r.x + (i % 2) * (cw + gap)), (int16_t) (top + (i / 2) * (ch + gap)), cw, ch};
    if (i < (int) items.size()) {
      light_cell(it, b, items[i], l);
      continue;
    }
    // Timer: black while running, with the time left.
    const int left = timer_left(l);
    box(it, b, left > 0, 3, BLACK, 18);
    const Color fg = left ? WHITE : BLACK, bg = left ? BLACK : WHITE;
    const int tx = b.x + 84, cy = b.y + b.h / 2;
    it.print(b.x + 18, cy, i_s, fg, TextAlign::CENTER_LEFT, "\U000F051B", bg);
    it.print(tx, cy + 2, fit(it, l.timer_label, b.x2() - tx - 12, {f_txt_b, f_small}), fg, TextAlign::BOTTOM_LEFT,
             l.timer_label, bg);
    it.print(tx, cy + 6, f_small, left ? LIGHT : GRAY, TextAlign::TOP_LEFT,
             left ? fmt_left(t.timer_left, left).c_str() : t.timer_start, bg);
    zone(b, [l] { l.timer(true); hold(); });
  }
  if (!l.msg.empty()) txt(it, r.x, r.y2() + 4, f_small, GRAY, TextAlign::TOP_LEFT, l.msg);
}

// Dashboard: tile (370 x 220: List, timer) or, when taller than 300, the panel above.
inline void lights_tile(Display &it, Rect r, const Lights &l) {
  const Strings &t = tr();
  const char *key = l.key;
  auto show_page = [l] {
    l.msg = "";
    open(l.key, [l](Display &it) { lights_page(it, l); });
  };
  can_open(key, show_page);
  if (r.h > 300) {
    lights_panel(it, r, l, show_page);
    return;
  }
  txt(it, r.x, r.y, i_s, BLACK, TextAlign::TOP_LEFT, "\U000F1253");
  txt(it, r.x + 70, r.y + 12, f_small, GRAY, TextAlign::TOP_LEFT, l.title);
  txt(it, r.x2(), r.y + 12, f_small, BLACK, TextAlign::TOP_RIGHT, lights_count(key));
  zone({(int16_t) (r.x - 14), (int16_t) (r.y - 15), (int16_t) (r.w + 30), 75}, show_page);

  const int16_t y1 = r.y + 66, y2 = r.y + 148, h = 70;
  small_button(it, {r.x, y1, r.w, h}, t.lights_list, false, show_page);
  const int left = timer_left(l);
  small_button(it, {r.x, y2, r.w, h}, left ? fmt_left(t.timer_left, left) : std::string(l.timer_label), left > 0,
               [l] { l.timer(true); hold(); });
}

}  // namespace ui
