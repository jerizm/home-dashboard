#pragma once
// Thermostat page with a round dial (widgets/room.yaml `<id>_dial` opens it): target in the middle, ticks from the
// room temperature to the target, -/+ on the sides, hvac modes below. Uses widgets/rooms.h (Room).

namespace ui {

// Radial tick at angle a (degrees, 0 = right, counter-clockwise) from radius r1 to r2, w px wide.
inline void dial_tick(Display &it, int cx, int cy, float a, int r1, int r2, float w, Color c) {
  const float rad = a * M_PI / 180, dx = cosf(rad), dy = -sinf(rad), nx = -dy * w / 2, ny = dx * w / 2;
  auto px = [&](int r, int s) { return (int) lroundf(cx + dx * r + s * nx); };
  auto py = [&](int r, int s) { return (int) lroundf(cy + dy * r + s * ny); };
  it.filled_triangle(px(r1, 1), py(r1, 1), px(r1, -1), py(r1, -1), px(r2, 1), py(r2, 1), c);
  it.filled_triangle(px(r1, -1), py(r1, -1), px(r2, 1), py(r2, 1), px(r2, -1), py(r2, -1), c);
}

inline void thermostat_page(Display &it, const Room &room) {
  page_header(it, room.name);
  const int cx = 936, cy = 660, R = 440;
  // shortcut: 45-90 °F when HA sends no min_temp/max_temp, change for °C.
  const float lo = std::isnan(room.min->state) ? 45 : room.min->state;
  const float hi = std::isnan(room.max->state) || room.max->state <= lo ? lo + 45 : room.max->state;
  auto angle = [&](float v) { return 225 - 270 * std::clamp((v - lo) / (hi - lo), 0.f, 1.f); };  // 270° with a gap at the bottom
  const float cur = room.cur->state, target = room_target(room);
  const bool off = room.mode->state == "off", pending = !std::isnan(room.set);

  it.filled_circle(cx, cy, R, BLACK);
  // Ticks: white between the room temperature and the target, gray elsewhere.
  const bool span = !off && !std::isnan(cur) && !std::isnan(target);
  for (int i = 0; i <= 90; i++) {
    const float v = lo + (hi - lo) * i / 90;
    const bool on = span && v >= std::min(cur, target) && v <= std::max(cur, target);
    dial_tick(it, cx, cy, angle(v), R - 70, R - 30, 4, on ? WHITE : GRAY);
  }
  if (!std::isnan(cur)) {
    dial_tick(it, cx, cy, angle(cur), R - 85, R - 25, 8, LIGHT);
    const float a = angle(cur) * M_PI / 180;
    it.print(cx + (int) (cosf(a) * (R - 135)), cy - (int) (sinf(a) * (R - 135)), f_small, LIGHT, TextAlign::CENTER,
             (fmt(cur, 0) + "°").c_str(), BLACK);
  }
  if (!off && !std::isnan(target)) dial_tick(it, cx, cy, angle(target), R - 110, R - 15, 10, WHITE);

  // Middle: status, target, humidity, feedback.
  auto print = [&](int y, font::Font *f, Color c, const std::string &s) {
    it.print(cx, y, f, c, TextAlign::CENTER, s.c_str(), BLACK);
  };
  if (off) {
    print(cy, f_h1, WHITE, tr().mode_off);
  } else {
    print(cy - 170, f_txt_b, LIGHT, room.action->state == "heating" ? "HEATING" : "SET TO");
    print(cy, f_xl, pending ? LIGHT : WHITE, fmt(target, room.step < 1 ? 1 : 0) + "°");
  }
  if (!std::isnan(room.hum->state)) print(cy + 140, f_txt, LIGHT, fmt(room.hum->state, 0) + " % humidity");
  if (pending || !room.msg.empty()) print(cy + 200, f_small, LIGHT, room.msg.empty() ? tr().sending : room.msg);

  // -/+ on both sides of the dial.
  button(it, {48, 500, 340, 320}, "", false, target_change(room, -room.step));
  txt(it, 218, 660, i_s, BLACK, TextAlign::CENTER, "\U000F1639");  // minus-thick
  button(it, {1484, 500, 340, 320}, "", false, target_change(room, room.step));
  txt(it, 1654, 660, i_s, BLACK, TextAlign::CENTER, "\U000F11EC");  // plus-thick

  mode_buttons(it, room, 1150, 200);
}

}  // namespace ui
