// Reads keyboard/mouse binds from Tetris Effect: Connected's GAME.sav (Unreal GVAS)
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>

// out[action]: 0 left, 1 right, 2 rot cw, 3 rot ccw, 4 soft, 5 hard, 6 hold, 7 zone
static bool parseBinds(const std::string &d, std::vector<std::string> (&out)[8]) {
  size_t p = d.find("KeyConfigMaps_MouseKeyborad_"); // (sic)
  if (p == std::string::npos) return false;
  const std::string mark = "EMenuKeyConfigActionMapType::NewEnumerator", name("KeyName\0", 8), type("NameProperty\0", 13);
  int action = -1, seen = 0;
  while (p < d.size()) {
    size_t m = d.find(mark, p), k = d.find(name, p);
    if (m < k) {
      int a = atoi(d.c_str() + m + mark.size());
      if (a == 0 && seen) break; // next map (gamepad etc.) starts over
      seen = 1; action = a < 8 ? a : -1; p = m + mark.size();
      continue;
    }
    if (k == std::string::npos) break;
    p = k + name.size();
    size_t t = d.find(type, p);
    if (t == std::string::npos || t > p + 8) continue;
    size_t at = t + type.size() + 9; // int64 size + guid flag
    if (at + 4 > d.size()) break;
    int len; memcpy(&len, &d[at], 4);
    if (len < 2 || len > 64 || at + 4 + len > d.size()) continue;
    std::string key = d.substr(at + 4, len - 1);
    if (action >= 0 && key != "None") out[action].push_back(key);
  }
  return seen != 0;
}
