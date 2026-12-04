// Rooms (climate.*): one row per room with temperature, target, humidity and heating indicator.
// Touching a row opens the room sub-page: target -/+ and hvac mode.
// ui::heating: tile for one room with target -/+, its title opens a page with every room.
#pragma once
#include "ui.h"

namespace ui {

struct Room {
  const char *key;  // widget id (sub-page key)
  const char *name;
  sensor::Sensor *cur, *target, *hum, *min, *max;
  text_sensor::TextSensor *action, *mode;  // hvac_action, hvac mode (entity state)
  const char *modes;                       // modes offered on the sub-page, e.g. "auto,heat,off"
  float step;
  float &set;        // target being changed on the sub-page, sent after a short delay (NAN = none)
  std::string &msg;  // command feedback
  void (*send_target)();
  void (*send_mode)(const std::string &mode);
};

inline const char *hvac_label(const std::string &m) {
  const Strings &t = tr();
  return m == "off" ? t.mode_off : m == "heat" ? t.mode_heat : m == "cool" ? t.mode_cool
       : m == "heat_cool" ? t.mode_heat_cool : m == "auto" ? t.mode_auto : m.c_str();
}

// Target shown on the sub-page: the one being changed, otherwise HA's.
inline float room_target(const Room &room) { return std::isnan(room.set) ? room.target->state : room.set; }

// -/+ action: changes the target shown, sent by the widget after a short delay.
inline std::function<void()> target_change(const Room &room, float delta) {
  return [room, delta] {
    const float lo = std::isnan(room.min->state) ? 5 : room.min->state;
    const float hi = std::isnan(room.max->state) ? 30 : room.max->state;
    float v = room_target(room);
    if (std::isnan(v)) v = std::isnan(room.cur->state) ? 19 : std::round(room.cur->state);
    room.set = std::min(hi, std::max(lo, std::round((v + delta) / room.step) * room.step));
    room.msg = "";
    room.send_target();
  };
}

// One button per hvac mode across the page at y, h px high: the current one is filled.
inline void mode_buttons(Display &it, const Room &room, int y, int h) {
  auto modes = split(room.modes, ',');
  const int n = modes.size(), gap = 40, w = n > 0 ? (1776 - (n - 1) * gap) / n : 0;
  for (int i = 0; i < n; i++) {
    std::string m = modes[i];
    m.erase(0, m.find_first_not_of(' '));
    button(it, {(int16_t) (48 + i * (w + gap)), (int16_t) y, (int16_t) w, (int16_t) h}, hvac_label(m),
           m == room.mode->state, [room, m] {
             room.msg = tr().sent;
             room.send_mode(m);
           });
  }
}

inline void room_page(Display &it, const Room &room) {
  const Strings &t = tr();
  page_header(it, room.name);

  // Measured temperature, humidity, heating.
  txt(it, 48, 200, f_txt, GRAY, TextAlign::TOP_LEFT, t.temperature);
  txt(it, 48, 260, f_xl, BLACK, TextAlign::TOP_LEFT, fmt(room.cur->state) + "°");
  if (!std::isnan(room.hum->state))
    txt(it, 48, 500, f_txt, GRAY, TextAlign::TOP_LEFT, t.humidity + fmt(room.hum->state, 0) + " %");
  const std::string a = room.action->state;
  if (a == "heating") {
    txt(it, 48, 570, i_s, BLACK, TextAlign::TOP_LEFT, "\U000F0238");
    txt(it, 118, 578, f_txt_b, BLACK, TextAlign::TOP_LEFT, t.heating);
  } else if (a == "idle" || a == "off") {
    txt(it, 48, 578, f_txt, GRAY, TextAlign::TOP_LEFT, a == "idle" ? t.idle : t.mode_off);
  }

  // Target with -/+.
  txt(it, 1392, 200, f_txt, GRAY, TextAlign::TOP_CENTER, t.target);
  txt(it, 1392, 260, f_xl, std::isnan(room.set) ? BLACK : GRAY, TextAlign::TOP_CENTER, fmt(room_target(room)) + "°");
  auto change = [room](float delta) { return target_change(room, delta); };
  button(it, {980, 480, 360, 200}, "", false, change(-room.step));
  txt(it, 1160, 580, i_s, BLACK, TextAlign::CENTER, "\U000F1639");  // minus-thick
  button(it, {1444, 480, 360, 200}, "", false, change(room.step));
  txt(it, 1624, 580, i_s, BLACK, TextAlign::CENTER, "\U000F11EC");  // plus-thick
  if (!room.msg.empty()) txt(it, 1392, 710, f_txt, GRAY, TextAlign::TOP_CENTER, room.msg);

  // Hvac modes.
  it.filled_rectangle(48, 800, 1776, 3, LIGHT);
  txt(it, 48, 830, f_h2, BLACK, TextAlign::TOP_LEFT, t.mode);
  mode_buttons(it, room, 950, 220);
}

// Wide row (heating page, ~1776 x 118): name, temperature, target with -/+; touching the name opens the sub-page.
inline void room_row_wide(Display &it, Rect r, const Room &room) {
  const int cy = r.y + r.h / 2;
  txt(it, r.x, cy, f_h2, BLACK, TextAlign::CENTER_LEFT, room.name);
  if (room.action->state == "heating") txt(it, r.x + 440, cy, i_s, BLACK, TextAlign::CENTER_LEFT, "\U000F0238");
  txt(it, r.x + 860, cy, f_h1, BLACK, TextAlign::CENTER_RIGHT, fmt(room.cur->state) + "°");
  txt(it, r.x + 890, cy, f_small, GRAY, TextAlign::CENTER_LEFT, fmt(room.hum->state, 0) + " %");
  zone({r.x, r.y, 1060, r.h}, [room] {
    room.msg = "";
    open(room.key, [room](Display &it) { room_page(it, room); });
  });

  const int16_t bw = 170, bh = r.h - 16, by = r.y + 8;
  const int16_t minus_x = r.x2() - 2 * bw - 260, plus_x = r.x2() - bw;
  button(it, {minus_x, by, bw, bh}, "", false, target_change(room, -room.step));
  txt(it, minus_x + bw / 2, cy, i_s, BLACK, TextAlign::CENTER, "\U000F1639");  // minus-thick
  button(it, {plus_x, by, bw, bh}, "", false, target_change(room, room.step));
  txt(it, plus_x + bw / 2, cy, i_s, BLACK, TextAlign::CENTER, "\U000F11EC");  // plus-thick
  const bool pending = !std::isnan(room.set);
  const int cx = minus_x + bw + 130;
  txt(it, cx, cy - (pending || !room.msg.empty() ? 14 : 0), f_h1, pending ? GRAY : BLACK, TextAlign::CENTER,
      fmt(room_target(room)) + "°");
  if (pending || !room.msg.empty()) {
    const std::string sub = !room.msg.empty() ? room.msg : tr().sending;
    txt(it, cx, r.y2() - 6, f_small, GRAY, TextAlign::BOTTOM_CENTER, sub.size() > 16 ? sub.substr(0, 16) : sub);
  }
}

// One row, 86 px high (wide row with -/+ when wider than 1200); touching it opens the sub-page.
inline void room_row(Display &it, Rect r, const Room &room) {
  if (r.w > 1200) {
    room_row_wide(it, r, room);
    return;
  }
  txt(it, r.x, r.y + 14, f_txt, BLACK, TextAlign::TOP_LEFT, room.name);
  if (room.action->state == "heating")
    txt(it, r.x + 360, r.y + 8, i_s, BLACK, TextAlign::TOP_LEFT, "\U000F0238");
  txt(it, r.x2() - 134, r.y, f_h1, BLACK, TextAlign::TOP_RIGHT, fmt(room.cur->state) + "°");
  txt(it, r.x2(), r.y + 2, f_small, GRAY, TextAlign::TOP_RIGHT, fmt(room.target->state) + "°");
  txt(it, r.x2(), r.y + 38, f_small, GRAY, TextAlign::TOP_RIGHT, fmt(room.hum->state, 0) + " %");
  zone({r.x, (int16_t) (r.y - 8), r.w, r.h}, [room] {
    room.msg = "";
    open(room.key, [room](Display &it) { room_page(it, room); });
  });
}

// Title + list of rooms (each one is the global exposed by widgets/room.yaml).
// Suggested area: ~760 wide, 80 + 86 x number of rooms high.
inline void rooms(Display &it, Rect r, const char *label, std::initializer_list<Draw> list) {
  title(it, r.x, r.y, "\U000F0F54", label);
  int i = 0;
  for (auto &room : list) {
    const int y = r.y + 80 + i * 86;
    if (i > 0) it.filled_rectangle(r.x, y - 8, r.w, 1, LIGHT);
    room(it, {r.x, (int16_t) y, r.w, 86});
    i++;
  }
}

// Tile (370 x 220): name, temperature and heating indicator on top, target with -/+ below.
inline void room_tile(Display &it, Rect r, const Room &room) {
  const Strings &t = tr();
  const std::string cur = fmt(room.cur->state) + "°";
  int x1, y1, w, h;
  it.get_text_bounds(0, 0, cur.c_str(), f_h2, TextAlign::TOP_LEFT, &x1, &y1, &w, &h);
  int right = r.x2() - w - 10;  // left edge of the temperature (and flame)
  txt(it, r.x2(), r.y + 2, f_h2, BLACK, TextAlign::TOP_RIGHT, cur);
  if (room.action->state == "heating") {
    txt(it, right, r.y, i_s, BLACK, TextAlign::TOP_RIGHT, "\U000F0238");
    right -= 60;
  }
  txt(it, r.x, r.y, i_s, BLACK, TextAlign::TOP_LEFT, "\U000F0F54");
  std::string name = room.name;  // shortened ("Living ro.") to fit before the temperature
  bool cut = false;
  auto too_wide = [&](const std::string &s) {
    int tw;
    it.get_text_bounds(0, 0, s.c_str(), f_small, TextAlign::TOP_LEFT, &x1, &y1, &tw, &h);
    return tw > right - r.x - 80;
  };
  while (!name.empty() && too_wide(cut ? name + "." : name)) {
    do name.pop_back(); while (!name.empty() && (name.back() & 0xC0) == 0x80);  // whole UTF-8 characters
    while (!name.empty() && name.back() == ' ') name.pop_back();
    cut = true;
  }
  if (cut) name += ".";
  txt(it, r.x + 70, r.y + 12, f_small, GRAY, TextAlign::TOP_LEFT, name);

  const int16_t bw = 100, by = r.y + 76, bh = r.h - 76;
  button(it, {r.x, by, bw, bh}, "", false, target_change(room, -room.step));
  txt(it, r.x + bw / 2, by + bh / 2, i_s, BLACK, TextAlign::CENTER, "\U000F1639");  // minus-thick
  button(it, {(int16_t) (r.x2() - bw), by, bw, bh}, "", false, target_change(room, room.step));
  txt(it, r.x2() - bw / 2, by + bh / 2, i_s, BLACK, TextAlign::CENTER, "\U000F11EC");  // plus-thick
  const int cx = r.x + r.w / 2, mw = r.w - 2 * bw - 24;
  const bool pending = !std::isnan(room.set);
  const std::string target = fmt(room_target(room)) + "°";
  txt(it, cx, by + 10, fit(it, target, mw, {f_h1, f_h2}), pending ? GRAY : BLACK, TextAlign::TOP_CENTER, target);
  const std::string sub = !room.msg.empty() ? room.msg : pending ? t.sending : t.target;
  txt(it, cx, by + 86, f_small, GRAY, TextAlign::TOP_CENTER, sub.size() > 12 ? sub.substr(0, 12) : sub);
}

// Heating tile: a room tile (widgets/room.yaml `<id>_tile`), its top row opens a page with every room.
inline void heating_page(Display &it, const std::string &label, const std::vector<Draw> &rooms) {
  page_header(it, label.c_str());
  for (size_t i = 0; i < rooms.size(); i++) {
    const int y = 200 + i * 150;
    if (i > 0) it.filled_rectangle(48, y, 1776, 1, LIGHT);
    rooms[i](it, {48, (int16_t) (y + 16), 1776, 118});
  }
}

inline void heating(Display &it, Rect r, const char *label, const Draw &tile, std::initializer_list<Draw> list) {
  std::vector<Draw> rooms(list);
  std::string l = label;
  auto show = [rooms, l] { open("heating", [rooms, l](Display &it) { heating_page(it, l, rooms); }); };
  can_open("heating", show);
  tile(it, r);
  zone({(int16_t) (r.x - 14), (int16_t) (r.y - 15), (int16_t) (r.w + 30), 85}, show);
}

}  // namespace ui
