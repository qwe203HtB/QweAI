#pragma once
#include "digits.h"
const char *apps[] = {"Wi-Fi",     "Настройки", "Графики",
                      "Избранное", "Телефон",   "Обновить"};
void icon(int i, int x, int y, int c) {
  auto line = [&](int a, int b, int e, int f) {
    d.drawLine(x + a, y + b, x + e, y + f, c);
  };
  switch (i) {
  case 0:
    for (int k = 1; k <= 3; k++) {
      line(-k * 3, 5 - 3 * k, 0, 4 - 4 * k);
      line(0, 4 - 4 * k, k * 3, 5 - 3 * k);
    }
    d.fillCircle(x, y + 6, 2, c);
    break;
  case 1:
    for (int j = -1; j < 2; j++) {
      line(-9, 6 * j, 9, 6 * j);
      d.fillCircle(x + (j ? 4 : -4), y + 6 * j, 2, c);
    }
    break;
  case 2:
    line(-10, 5, 10, 5);
    line(0, -8, 0, 8);
    for (int j = -9; j <= 9; j++)
      d.fillCircle(x + j, y + 7 - j * j / 6, 1, c);
    break;
  case 3: {
    int px = x, py = y - 9;
    for (int j = 1; j <= 10; j++) {
      float a = j * .62831853f;
      int r = j % 2 ? 4 : 9;
      int nx = x + lroundf(sinf(a) * r), ny = y - lroundf(cosf(a) * r);
      d.drawLine(px, py, nx, ny, c);
      px = nx;
      py = ny;
    }
    break;
  }
  case 4:
    d.drawRoundRect(x - 6, y - 9, 13, 19, 3, c);
    line(-2, 6, 2, 6);
    break;
  case 5:
    line(0, -8, 0, 4);
    line(-5, -1, 0, 4);
    line(5, -1, 0, 4);
    line(-8, 8, 8, 8);
    line(-8, 5, -8, 8);
    line(8, 5, 8, 8);
    break;
  }
}
void drawApps() {
  frame("QweAI   /   Меню", "A открыть B далее PWR дом");
  for (int i = 0; i < 6; i++) {
    int x = 3 + (i % 3) * 79, y = 18 + i / 3 * 50;
    int surface = i == sel ? cyan : panel;
    d.fillRoundRect(x, y, 75, 46, 8, surface);
    icon(i, x + 37, y + 14, i == sel ? bg : i % 2 ? yellow : cyan);
    txt(x + (75 - int(decode(apps[i]).size()) * 7) / 2, y + 27, apps[i],
        i == sel ? bg : white, 10, surface);
  }
}
void dashboard() {
  frame(online() ? "QweAI  /  GigaChat" : "QweAI  /  Нет сети",
        "A речь  B меню  PWR журнал", online() ? green : yellow);
  d.fillRoundRect(3, 19, 234, 67, 11, panel);
  String tm = clockText("%H:%M");
  for (int i = 0; i < 5; i++) {
    int x = 12 + i * 28 - (i > 2 ? 12 : 0);
    if (i == 2) {
      d.fillCircle(x + 6, 44, 3, cyan);
      d.fillCircle(x + 6, 62, 3, cyan);
    } else {
      const auto *pixels = digits[tm[i] == '-' ? 10 : tm[i] - '0'];
      for (int j = 0; j < 28 * 40; j++) {
        int a = pixels[j];
        if (!a)
          continue;
        int rgb = 0;
        for (int mask : {0xf800, 0x07e0, 31})
          rgb |=
              (((white & mask) * a + (panel & mask) * (255 - a)) / 255) & mask;
        d.drawPixel(x + j % 28, 33 + j / 28, rgb);
      }
    }
  }
  d.drawFastVLine(148, 29, 46, gray);
  txt(158, 31, clockText("%d.%m"), yellow, 5, panel, 2);
  txt(162, 62, "QweAI 2.0", cyan, 9, panel);
  d.fillRoundRect(4, 92, 232, 22, 6, panel);
  d.fillRoundRect(10, 97, 4, 12, 2, cyan);
  txt(21, 96, modeName(), white, 28, panel);
  if (!language && useContext)
    txt(175, 96, "Диалог", cyan, 7, panel);
}
