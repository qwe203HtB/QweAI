#pragma once
#include <stdint.h>
namespace idle {
enum State { Bright, Dim, Sleeping };
constexpr uint16_t choices[] = {0, 5, 10, 15, 30, 45, 60, 120, 180, 300, 600};
constexpr unsigned count = sizeof(choices) / sizeof(choices[0]);
inline bool valid(unsigned seconds) {
  for (auto s : choices)
    if (seconds == s)
      return true;
  return false;
}
inline uint16_t next(unsigned current, unsigned other, bool dim) {
  unsigned i = 0;
  while (i < count && choices[i] != current)
    ++i;
  do {
    i = (i + 1) % count;
  } while (choices[i] && other &&
           (dim ? choices[i] >= other : choices[i] <= other));
  return choices[i];
}
inline State target(uint32_t elapsed, unsigned dim, unsigned off) {
  if (off && elapsed >= off * 1000u)
    return Sleeping;
  if (dim && elapsed >= dim * 1000u)
    return Dim;
  return Bright;
}
} // namespace idle
