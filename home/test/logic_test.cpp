// Host test of home/logic.h. Run from the repo root:
//   c++ -std=c++17 home/test/logic_test.cpp -o /tmp/logic_test && /tmp/logic_test
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>

namespace ui {
// Copy of ui::split (ui.h), which needs ESPHome to compile.
inline std::vector<std::string> split(const std::string &s, char sep) {
  std::vector<std::string> out;
  size_t start = 0;
  while (start <= s.size()) {
    size_t pos = s.find(sep, start);
    if (pos == std::string::npos) pos = s.size();
    std::string part = s.substr(start, pos - start);
    if (sep != '\n' || !part.empty()) out.push_back(part);
    start = pos + 1;
  }
  return out;
}
}  // namespace ui
#include "../logic.h"

using namespace ui;
using V = std::vector<std::string>;

int main() {
  // lines / field
  auto l = lines("a|b\nc\n");
  assert(l.size() == 2 && field(l[0], 1) == "b" && field(l[1], 0) == "c" && field(l[1], 5).empty());

  // hour12
  assert(hour12(0) == "12 AM" && hour12(11) == "11 AM" && hour12(12) == "12 PM" && hour12(23) == "11 PM");

  // pop_char
  std::string u = "a\xC3\xA9";
  pop_char(u);
  assert(u == "a");
  pop_char(u);
  assert(u.empty());
  pop_char(u);

  // wrap: 10 px per byte
  auto px = [](const std::string &s) { return (int) s.size() * 10; };
  assert((wrap("one two three", px, 70, 2) == V{"one two", "three"}));
  assert((wrap("one two three four", px, 70, 2) == V{"one two", "thre..."}));
  assert((wrap("", px, 70, 2) == V{""}));
  assert((wrap("\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9 y", px, 60, 1) == V{"\xC3\xA9..."}));  // cuts whole UTF-8 chars

  // energy_rows: label|used|solar, negatives clamped
  std::vector<int> lab;
  std::vector<std::pair<float, float>> v;
  float max = 0;
  energy_rows("13|500|-20\nbad\n14|300|900\n", lab, v, max);
  assert(lab == (std::vector<int>{13, 14}) && v[0].second == 0 && max == 900);

  // circuit_rows
  auto c = circuit_rows("Fridge|249\nOther|-5\nbad\n");
  assert(c.size() == 2 && c[0].first == "Fridge" && c[0].second == 249 && c[1].second == 0);

  // temp_hours: index|hour|mean|min|max, only the rows of the index asked
  auto th = temp_hours("0|13|38.5|37|40\n1|13|60|59|61\nbad\n|1|2|3|4\n0|14|39|38|40.5\n", 0);
  assert(th.size() == 2 && th[0].hour == 13 && th[0].mean == 38.5f && th[1].max == 40.5f);
  assert(temp_hours("1|13|60|59|61\n", 1).size() == 1 && temp_hours("", 0).empty());

  // wear_items: condition|temperature|probability|precipitation|hour|feels like
  assert(wear_items("").empty());
  assert((wear_items("sunny|70|0|0|13|70\n") == V{"No jacket"}));
  assert((wear_items("sunny|47|0|0|13|41\nsunny|55|0|0|14|52\n") == V{"Warm coat"}));
  assert((wear_items("rainy|45|80|0.1|13|38\n") == V{"Warm coat", "Umbrella 80 %", "Gloves"}));
  assert((wear_items("snowy|28|60|0.2|13|20\n") == V{"Winter coat", "Hat & gloves", "Boots"}));
  assert((wear_items("cloudy|50|0|0|13|\n") == V{"Jacket"}));  // no feels like: temperature

  puts("ok");
}
