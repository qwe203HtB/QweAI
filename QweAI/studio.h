#pragma once
#include "plot.h"
plot::Program curve;
String expression = "x^2-4";
const char *examples[] = {"x^2-4",   "sin(x)",   "1/x",    "abs(x)-2",
                          "sqrt(x)", "cos(x)*x", "x^3-3*x"};
int sampleIndex = 0, zoomIndex = 1;
float centerX = 0, centerY = 0;
const int scales[] = {5, 9, 18, 36};
void resetView() {
  centerX = centerY = 0;
  zoomIndex = 1;
}
bool setCurve(String s) {
  s.trim();
  s.toLowerCase();
  s.replace(" ", "");
  s.replace("х", "x");
  s.replace("−", "-");
  s.replace("×", "*");
  s.replace("²", "^2");
  s.replace("³", "^3");
  s.replace("π", "pi");
  s.replace(",", ".");
  if (s.startsWith("y="))
    s.remove(0, 2);
  plot::Program temp;
  if (!temp.compile(s.c_str()))
    return false;
  curve = temp;
  expression = s;
  resetView();
  return true;
}
String decimal(float n) {
  if (!std::isfinite(n) || fabsf(n) > 99999)
    return "--";
  if (fabsf(n) < .005f)
    n = 0;
  String s(n, 2);
  while (s.endsWith("0"))
    s.remove(s.length() - 1);
  if (s.endsWith("."))
    s.remove(s.length() - 1);
  return s;
}
void drawGraph() {
  frame("y=" + expression, "A вид  B зум  A1с сохранить");
  int scale = scales[zoomIndex];
  int ox = 120 - lroundf(centerX * scale), oy = 58 + lroundf(centerY * scale);
  d.setClipRect(0, 17, 240, 82);
  int spacing = scale == 5 ? 25 : scale == 9 ? 18 : scale;
  for (int x = (ox % spacing + spacing) % spacing; x < 240; x += spacing)
    d.drawFastVLine(x, 17, 82, panel);
  for (int y = (oy % spacing + spacing) % spacing; y < 99; y += spacing)
    d.drawFastHLine(0, y, 240, panel);
  if (ox >= 0 && ox < 240)
    d.drawFastVLine(ox, 17, 82, gray);
  if (oy >= 17 && oy < 99)
    d.drawFastHLine(0, oy, 240, gray);
  float last = NAN, lastX = 0, rootsX[8];
  int nr = 0;
  for (int x = 0; x < 240; x++) {
    float u = centerX + (x - 120.f) / scale, v = curve.eval(u),
          y = 58 - (v - centerY) * scale;
    if (std::isfinite(y) && std::isfinite(last) && fabsf(y - last) < 82 &&
        y > -70 && y < 185) {
      int a = lroundf(last), b = lroundf(y);
      d.drawLine(x - 1, a, x, b, cyan);
      d.drawLine(x - 1, a + 1, x, b + 1, cyan);
      float root = 0;
      if (nr < 8 && oy >= 17 && oy < 99 && (last != y) &&
          (last - (58 + centerY * scale)) * (y - (58 + centerY * scale)) <= 0 &&
          curve.root(lastX, u, root) &&
          (!nr || fabsf(root - rootsX[nr - 1]) * scale > 4))
        rootsX[nr++] = root;
    }
    last = y;
    lastX = u;
  }
  int edge = -1;
  for (int i = 0; i < nr; i++) {
    int px = 120 + lroundf((rootsX[i] - centerX) * scale);
    d.fillCircle(px, oy, 3, yellow);
    String label = decimal(rootsX[i]);
    int lx = std::max(
        1, std::min(239 - int(label.length()) * 7,
                    px < 120 ? px - int(label.length()) * 7 - 5 : px + 5));
    if (lx > edge) {
      txt(lx, oy > 81 ? oy - 16 : oy + 4, label, yellow);
      edge = lx + label.length() * 7;
    }
  }
  d.drawCircle(120, 58, 3, white);
  float val = curve.eval(centerX);
  if (std::isfinite(val) && fabsf(val - centerY) * scale < 40)
    d.fillCircle(120, 58 - lroundf((val - centerY) * scale), 3, white);
  d.clearClipRect();
  txt(5, 102, "x " + decimal(centerX) + "   y " + decimal(val), white, 25);
  txt(188, 102, String(scale) + "px/u", cyan);
}
uint32_t imuAt, shakeAt;
float neutralX, neutralY, smoothX, smoothY;
void movement() {
  if (!gestures || !M5.Imu.isEnabled() || page == Home || page == Keys ||
      page == Phone || page == Upgrade || millis() - imuAt < 40)
    return;
  imuAt = millis();
  float ax, ay, az;
  if (!M5.Imu.getAccel(&ax, &ay, &az))
    return;
  if (ax * ax + ay * ay + az * az > 3.6f) {
    if (shakeAt && imuAt - shakeAt >= 100 && imuAt - shakeAt < 500) {
      shakeAt = 0;
      go(Home);
      lastActivity = imuAt;
      return;
    }
    if (!shakeAt || imuAt - shakeAt >= 500)
      shakeAt = imuAt;
    return;
  }
  if (page != Graph && page != Read)
    return;
  if (!calibrated) {
    neutralX = ax;
    neutralY = ay;
    smoothX = smoothY = 0;
    calibrated = true;
    return;
  }
  smoothX = .65f * smoothX + .35f * (ax - neutralX);
  smoothY = .65f * smoothY + .35f * (ay - neutralY);
  auto speed = [](float v) {
    return fabsf(v) < .14f ? 0
                           : (v < 0 ? -1 : 1) *
                                 std::min(6, 1 + int((fabsf(v) - .14f) * 10));
  };
  int dx = speed(smoothY), dy = speed(smoothX);
  if (page == Read) {
    int target = std::max(0, std::min(total, scroll + dy));
    if (scroll == target)
      return;
    scroll = target;
  } else {
    if (!dx && !dy)
      return;
    centerX = constrain(centerX + float(dx) / scales[zoomIndex], -999.f, 999.f);
    centerY = constrain(centerY - float(dy) / scales[zoomIndex], -999.f, 999.f);
  }
  lastActivity = imuAt;
  dirty = true;
}
String favoritePath(int i) { return "/fav" + String(i); }
int slots[10], stars = 0;
void starList() {
  stars = 0;
  for (int i = 0; i < 10; i++)
    if (LittleFS.exists(favoritePath(i)))
      slots[stars++] = i;
}
void toggleStar(const String &question, const String &answer) {
  if (!fsReady)
    return;
  starList();
  int slot = -1;
  for (int i = 0; i < 10; i++) {
    String name = favoritePath(i);
    if (!LittleFS.exists(name)) {
      if (slot < 0)
        slot = i;
      continue;
    }
    File f = LittleFS.open(name);
    if (!f)
      continue;
    String q = f.readStringUntil('\n');
    if (q == question && f.readString() == answer) {
      f.close();
      if (LittleFS.remove(name)) {
        favoriteSlot = -1;
        status("Убрано из избранного");
      } else
        status("Ошибка памяти");
      delay(500);
      dirty = true;
      return;
    }
  }
  if (slot < 0)
    status("Избранное заполнено", "Уберите запись: B 1с");
  else {
    File f = LittleFS.open("/fav.tmp", "w");
    bool ok = f && f.print(question) == question.length() &&
              f.print("\n") == 1 && f.print(answer) == answer.length();
    f.close();
    if (ok && LittleFS.rename("/fav.tmp", favoritePath(slot))) {
      favoriteSlot = slot;
      status("В избранном", String(stars + 1) + " / 10");
    } else
      status("Ошибка записи");
  }
  delay(550);
  dirty = true;
}
