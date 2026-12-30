#pragma once
#include <cstring>
#include <string>

// Keep a bounded prompt prefix in RAM. The pending question is separate so
// re-running it never includes its own previous answer.
struct Dialog {
  struct Turn {
    std::string q, a;
  };
  Turn prior[3];
  int count = 0;
  std::string pending;
  static std::string clip(const char *s, size_t limit) {
    size_t n = strlen(s);
    if (n <= limit)
      return s;
    while (limit && (s[limit] & 0xc0) == 0x80)
      --limit;
    return std::string(s, limit) + "...";
  }
  void clear() {
    count = 0;
    for (auto &t : prior)
      t = Turn{};
    pending.clear();
  }
  void begin(const char *q, bool follow, const char *previous) {
    if (!follow || pending.empty())
      clear();
    else {
      if (count == 3) {
        prior[0] = std::move(prior[1]);
        prior[1] = std::move(prior[2]);
        --count;
      }
      prior[count++] = {clip(pending.c_str(), 768), clip(previous, 1536)};
    }
    pending = q;
  }
};
