#pragma once
// Alarm page: Alarmo keypad. The code is typed on screen, never stored.

namespace ui {

struct House {
  text_sensor::TextSensor *state, *changed_by;
  std::string &code, &msg;
  void (*cmd)(const std::string &action);
};

inline const char *alarm_label(const std::string &s) {
  if (s == "disarmed") return "Disarmed";
  if (s == "armed_home") return "Armed home";
  if (s == "armed_away") return "Armed away";
  if (s == "armed_night") return "Armed night";
  if (s == "arming") return "Arming...";
  if (s == "pending") return "Pending...";
  if (s == "triggered") return "TRIGGERED";
  return "--";
}

inline void house_page(Display &it, const House &h) {
  page_header(it, "Alarm");

  // Centered column (840 wide): state, code, keypad, actions.
  const int x = 516, w = 264, gap = 24;
  txt(it, x, 190, f_h1, BLACK, TextAlign::TOP_LEFT, alarm_label(h.state->state));
  const std::string by = h.changed_by->state;
  if (!by.empty() && by != "None") txt(it, x, 270, f_small, GRAY, TextAlign::TOP_LEFT, "by " + by);
  txt(it, x + 3 * w + 2 * gap, 200, f_h1, h.code.empty() ? LIGHT : BLACK, TextAlign::TOP_RIGHT,
      h.code.empty() ? "code" : std::string(h.code.size(), '*'));

  const char *keys[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "C", "0", "<"};
  for (int i = 0; i < 12; i++) {
    const Rect b{(int16_t) (x + (i % 3) * (w + gap)), (int16_t) (330 + (i / 3) * (150 + gap)), (int16_t) w, 150};
    const std::string k = keys[i];
    button(it, b, keys[i], false, [h, k] {
      h.msg = "";
      if (k == "C") h.code.clear();
      else if (k == "<") { if (!h.code.empty()) h.code.pop_back(); }
      else if (h.code.size() < 10) h.code += k;
    });
  }

  const char *labels[3] = {"Home", "Away", "Disarm"};
  const char *actions[3] = {"alarm_control_panel.alarm_arm_home", "alarm_control_panel.alarm_arm_away",
                            "alarm_control_panel.alarm_disarm"};
  for (int i = 0; i < 3; i++) {
    const std::string a = actions[i];
    button(it, {(int16_t) (x + i * (w + gap)), 1050, (int16_t) w, 200}, labels[i], true, [h, a] {
      if (!api::global_api_server->is_connected()) {
        h.msg = "Not connected to Home Assistant";
        return;
      }
      if (h.code.empty()) {
        h.msg = "Enter the code first";
        return;
      }
      h.msg = "Sent";
      h.cmd(a);  // sends then clears the code
    });
  }
  if (!h.msg.empty()) txt(it, x, 1290, f_small, GRAY, TextAlign::TOP_LEFT, h.msg);
}

// Dashboard tile (370 x 220): alarm state; touching it opens the House page.
inline void house_tile(Display &it, Rect r, const House &h) {
  auto show = [h] {
    h.code.clear();
    h.msg = "";
    open("house", [h](Display &it) { house_page(it, h); });
  };
  h.code.clear();  // drawn on the dashboard: leaving the page drops any typed digits
  tile(it, r, "\U000F068A", "Alarm", alarm_label(h.state->state), "tap for keypad");
  zone(r, show);
}

}  // namespace ui
