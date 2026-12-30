#pragma once
#include <algorithm>
#include <string>
namespace formula {
using Text = std::u32string;
struct Box {
  int width, up, down;
};
struct Layout {
  const Text &s;
  static bool group(const Text &s, size_t &i, size_t end, size_t &a,
                    size_t &b) {
    while (i < end && s[i] == ' ')
      ++i;
    if (i == end || s[i] != '{')
      return false;
    a = ++i;
    int depth = 1;
    while (i < end) {
      char32_t c = s[i++];
      if (c == '{')
        ++depth;
      if (c == '}' && --depth == 0) {
        b = i - 1;
        return true;
      }
    }
    return false;
  }
  // Coordinates use the centre of the text line. Measure first, then paint.
  template <class Canvas>
  Box run(size_t first, size_t end, int x, int y, Canvas *out,
          int depth = 0) const {
    Box box{0, 7, 7};
    for (size_t i = first; i < end;) {
      int left = x + box.width;
      char32_t c = s[i];
      bool frac = c == '\\' && s.compare(i, 5, U"\\frac") == 0;
      bool root = c == '\\' && s.compare(i, 5, U"\\sqrt") == 0;
      bool script = c == '^' || c == '_';
      size_t j = i + (script ? 1 : 5), a = 0, b = 0, m = 0, n = 0;
      bool valid = false;
      if (depth < 3 && (frac || root || script)) {
        valid = group(s, j, end, a, b) && b > a;
        if (!valid && script && i + 1 < end && s[i + 1] != '{' &&
            s[i + 1] != ' ') {
          a = i + 1;
          b = j = i + 2;
          valid = true;
        }
        if (valid && frac)
          valid = group(s, j, end, m, n) && n > m;
      }
      if (!valid) {
        if (out)
          out->letter(left, y - 6, c);
        ++i;
        box.width += 7;
        continue;
      }
      i = j;
      auto top = run<Canvas>(a, b, 0, 0, nullptr, depth + 1);
      if (frac) {
        auto bot = run<Canvas>(m, n, 0, 0, nullptr, depth + 1);
        int width = std::max(top.width, bot.width) + 4;
        if (out) {
          run(a, b, left + (width - top.width) / 2, y - 2 - top.down, out,
              depth + 1);
          out->line(left, y, left + width - 1, y);
          run(m, n, left + (width - bot.width) / 2, y + 2 + bot.up, out,
              depth + 1);
        }
        box.up = std::max(box.up, top.up + top.down + 2);
        box.down = std::max(box.down, bot.up + bot.down + 2);
        box.width += width;
      } else {
        int dy = root ? 0 : c == '^' ? -5 : 5;
        if (out) {
          if (root) {
            out->line(left, y, left + 3, y + 5);
            out->line(left + 3, y + 5, left + 8, y - top.up - 1);
            out->line(left + 8, y - top.up - 1, left + 9 + top.width,
                      y - top.up - 1);
          }
          run(a, b, left + (root ? 10 : 0), y + dy, out, depth + 1);
        }
        box.up = std::max(box.up, top.up - dy + (root ? 2 : 0));
        box.down = std::max(box.down, top.down + dy);
        box.width += top.width + (root ? 10 : 0);
      }
    }
    return box;
  }
  template <class Canvas> int draw(Canvas &out, int scroll) const {
    int x = 4, y = 49 - scroll, height = 15;
    for (size_t i = 0; i < s.size();) {
      if (s[i] == '\n') {
        x = 4;
        y += height;
        height = 15;
        ++i;
        continue;
      }
      if (s[i] == ' ') {
        if (x > 4)
          x += 7;
        ++i;
        continue;
      }
      size_t j = i;
      int braces = 0;
      while (j < s.size() && s[j] != '\n' && (braces || s[j] != ' ') &&
             j - i < 192) {
        if (s[j] == '{')
          ++braces;
        if (s[j] == '}' && braces)
          --braces;
        ++j;
      }
      Box b = run<Canvas>(i, j, 0, 0, nullptr);
      // Oversize expressions fall back to wrapped literal notation.
      bool literal = b.width > 228;
      if (literal) {
        j = std::min(j, i + 32);
        b = {int(j - i) * 7, 7, 7};
      }
      bool tall = b.up + b.down > 14;
      if (x > 4 && (x + b.width > 232 || tall || height > 15)) {
        x = 4;
        y += height;
        height = 15;
      }
      height = std::max(height, b.up + b.down + 1);
      if (y < 119 && y + height > 49) {
        if (literal) {
          for (size_t k = i; k < j; k++)
            out.letter(x + 7 * (k - i), y + 1, s[k]);
        } else
          run(i, j, x, y + b.up, &out);
      }
      x += b.width;
      i = j;
    }
    return std::max(0, y + scroll + height - 118);
  }
};
} // namespace formula
