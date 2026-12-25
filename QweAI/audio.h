#pragma once
#include <algorithm>
#include <stdint.h>
#include <stdlib.h>

// 16 kHz mono. Estimate levels as each 50 ms block finishes, without a second
// buffer or a full scan on button release.
namespace speech {
constexpr int samples = 800, maxBlocks = 900;
struct Audio {
  int previous = 0, filtered = 0;
  uint16_t levels[maxBlocks] = {};
  int peak = 0;
  int process(int16_t *pcm, int block) {
    unsigned sum = 0;
    for (int i = 0; i < samples; ++i) {
      int input = pcm[i];
      // One-pole DC blocker, cutoff about 81 Hz. Truncate toward zero.
      filtered = input - previous + filtered * 31 / 32;
      previous = input;
      int v = std::max(-32768, std::min(32767, filtered));
      pcm[i] = v;
      sum += abs(v);
    }
    int level = sum / samples;
    levels[block] = level;
    peak = std::max(peak, level);
    return level;
  }
  struct Range {
    int first, count;
  };
  Range trim(int n) const {
    // Keep quiet speech when the distinction from background is uncertain.
    if (n < 6 || peak < 8)
      return {0, 0};
    int threshold = std::min(180, std::max(12, peak / 20));
    int first = 0, last = n;
    while (first < n && levels[first] < threshold)
      ++first;
    while (last > first && levels[last - 1] < threshold)
      --last;
    if (last - first < 2)
      return {0, n};
    first = std::max(0, first - 4);
    last = std::min(n, last + 5);
    return {first, last - first};
  }
};
} // namespace speech
