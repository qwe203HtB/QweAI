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
  int floorLevel = 32768, gain = 256, spoken = 0, quiet = 0;
  void reset() {
    previous = filtered = peak = spoken = quiet = 0;
    floorLevel = 32768;
    gain = 256;
  }
  bool finished() const { return spoken >= 4 && quiet >= 30; }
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
    // Estimate the baseline from quiet frames, letting it rise slowly.
    floorLevel = std::min(level, floorLevel + 1);
    int threshold = std::max(16, floorLevel * 2 + 6);
    if (level > threshold) {
      ++spoken;
      quiet = 0;
    } else if (spoken) {
      ++quiet;
    }
    // A phrase may start immediately, before the baseline is known.
    // Count earlier loud frames when the first quiet interval arrives.
    if (spoken < 4 && block >= 4 && quiet == 0 && level <= threshold) {
      int n = 0;
      for (int j = block - 1; j >= std::max(0, block - 16); --j)
        if (levels[j] > threshold)
          ++n;
      if (n >= 4) {
        spoken = n;
        quiet = 1;
      }
    }
    // Soft expander with a short ramp. Leave uncertain and loud speech alone.
    int target = 256;
    if (block >= 3 && floorLevel < 240 && level < threshold)
      target =
          64 + 192 * std::max(0, level - floorLevel) / (threshold - floorLevel);
    if (target != 256 || gain != 256) {
      for (int j = 0; j < samples; ++j) {
        if (gain < target)
          gain = std::min(target, gain + 4);
        else if (gain > target)
          --gain;
        pcm[j] = int(pcm[j]) * gain / 256;
      }
    }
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
    if (spoken >= 4)
      threshold = std::max(threshold, std::min(peak / 2, floorLevel * 2 + 6));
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
