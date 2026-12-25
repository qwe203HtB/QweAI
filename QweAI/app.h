#include "font.h"
#include "roots.h"
#include <string>
#include <vector>
using W = std::u32string;
M5Canvas d(&M5.Display);
Preferences p;
enum Page { Home, Menu, Nets, Keys, Read, History, Info, Off };
Page page = Home;
int sel, row, col, layout, scroll, total, zone, light, head, netCount;
bool fsReady, dirty = true;
String ss, pw, network, entry, question, answer, weather, notice, city;
uint32_t lastDraw, lastWeather;
const int bg = 0x0882, panel = 0x10e4, white = 0xe75f, yellow = 0xff46,
          cyan = 0x3e9b, green = 0x66af, gray = 0x8492;
W decode(String s) {
  W r;
  unsigned v = 0;
  int left = 0;
  for (unsigned char c : s) {
    if (c < 128) {
      r += c;
      left = 0;
    } else if (c >= 192) {
      left = c < 224 ? 1 : c < 240 ? 2 : 3;
      v = c & ((1 << (6 - left)) - 1);
    } else if (left) {
      v = v * 64 + (c & 63);
      if (!--left)
        r += v;
    }
  }
  return r;
}
void glyph(int x, int y, char32_t c, int color, int back, int zoom = 1) {
  if (c == U'—' || c == U'–' || c == U'−')
    c = '-';
  int i = c >= 32 && c <= 126      ? c - 32
          : c >= 1040 && c <= 1103 ? 95 + c - 1040
                                   : 31;
  if (i == 31) {
    auto n = W(U"ёЁ°±×÷πΔαβγ≤≥≠∞²³").find(c);
    if (n != W::npos)
      i = 159 + n;
  }
  for (int j = 0; j < 91; j++) {
    int a = glyphs[i][j];
    if (!a)
      continue;
    int rgb = 0;
    for (int mask : {0xf800, 0x7e0, 31})
      rgb |= (((color & mask) * a + (back & mask) * (255 - a)) / 255) & mask;
    d.fillRect(x + j % 7 * zoom, y + j / 7 * zoom, zoom, zoom, rgb);
  }
}
void txt(int x, int y, String s, int color = white, int count = 33,
         int back = bg, int z = 1) {
  for (auto c : decode(s)) {
    if (count-- <= 0)
      break;
    glyph(x, y, c, color, back, z);
    x += 7 * z;
  }
}
String clockText(const char *fmt) {
  time_t t = time(nullptr) + zone * 3600;
  if (t < 1700000000)
    return "--:--";
  char b[40];
  tm a;
  gmtime_r(&t, &a);
  strftime(b, sizeof b, fmt, &a);
  return b;
}
bool online() { return WiFi.status() == WL_CONNECTED; }
String provider() { return "GigaChat"; }
void frame(String title, String foot, int color = cyan) {
  d.fillScreen(bg);
  d.fillCircle(7, 7, 3, color);
  txt(15, 1, title, white, 24);
  int r = online() ? constrain((WiFi.RSSI() + 100) / 10, 1, 4) : 0;
  for (int i = 0; i < 4; i++)
    d.fillRect(190 + i * 4, 11 - i * 2, 3, 2 + i * 2, i < r ? white : gray);
  d.drawRect(212, 3, 21, 10, white);
  d.fillRect(233, 6, 2, 4, white);
  d.fillRect(214, 5, constrain(M5.Power.getBatteryLevel(), 0, 100) * 17 / 100,
             6, white);
  d.drawFastHLine(0, 119, 240, panel);
  txt(4, 121, foot, white, 27);
  txt(201, 121, "QweAI", gray);
}
void show() {
  d.pushSprite(0, 0);
  lastDraw = millis();
  dirty = false;
}
void status(String s, String detail = "") {
  frame("QweAI  /  " + provider(), "", yellow);
  d.fillRoundRect(9, 24, 222, 84, 10, panel);
  for (int i = 0; i < 3; i++)
    d.drawCircle(102 + 18 * i, 42, 5, i == 1 ? yellow : cyan);
  txt(17, 58, s, white, 29, panel);
  txt(17, 79, detail, cyan, 29, panel);
  show();
}
void go(Page pg) {
  page = pg;
  sel = scroll = 0;
  dirty = true;
}
void message(String s) {
  question = "QweAI";
  answer = s;
  go(Read);
}
String path(int index) { return "/q" + String((head + 9 - index) % 10); }
void save() {
  if (!fsReady)
    return;
  File f = LittleFS.open(("/q" + String(head)).c_str(), "w");
  if (!f)
    return;
  f.println(clockText("%d.%m %H:%M") + " " + question);
  f.print(answer);
  f.close();
  head = (head + 1) % 10;
  p.putInt("head", head);
}
void renderText() {
  d.fillRoundRect(3, 17, 234, 30, 4, panel);
  d.fillRect(3, 19, 2, 26, yellow);
  W q = decode(question);
  for (int i = 0; i < 64 && i < q.size(); i++)
    glyph(8 + i % 32 * 7, 19 + 13 * (i / 32), q[i], yellow, panel);
  d.setClipRect(0, 49, 234, 69);
  String a = answer;
  const char *pairs[][2] = {{"\\times", "×"}, {"\\cdot", "×"},  {"\\pm", "±"},
                            {"\\pi", "π"},    {"\\Delta", "Δ"}, {"\\le", "≤"},
                            {"\\ge", "≥"},    {"\\(", ""},      {"\\)", ""},
                            {"\\[", ""},      {"\\]", ""},      {"**", ""},
                            {"$", ""},        {"^{2}", "²"},    {"^{3}", "³"},
                            {"^2", "²"},      {"^3", "³"}};
  for (auto &t : pairs)
    a.replace(t[0], t[1]);
  W w = decode(a);
  int x = 4, y = 49 - scroll;
  auto draw = [&](W s, int xx, int yy, bool paint) {
    int start = xx;
    bool root = false;
    int rx = 0;
    bool sup = false;
    for (size_t j = 0; j < s.size(); j++) {
      if (s.compare(j, 6, U"\\sqrt{") == 0) {
        root = true;
        rx = xx;
        xx += 9;
        j += 5;
        continue;
      }
      if (s[j] == '^') {
        sup = true;
        continue;
      }
      if (s[j] == '}') {
        if (root && paint) {
          d.drawLine(rx, yy + 7, rx + 3, yy + 11, cyan);
          d.drawLine(rx + 3, yy + 11, rx + 8, yy, cyan);
          d.drawFastHLine(rx + 8, yy, xx - rx - 8, cyan);
        }
        root = sup = false;
        continue;
      }
      if (s[j] == '{')
        continue;
      if (paint)
        glyph(xx, yy - (sup ? 4 : 0), s[j], white, bg);
      xx += 7;
    }
    return xx - start;
  };
  auto group = [&](size_t &j) {
    size_t b = j;
    int level = 1;
    while (j < w.size()) {
      if (w[j] == '{')
        level++;
      if (w[j++] == '}' && !--level)
        return w.substr(b, j - b - 1);
    }
    return W();
  };
  for (size_t i = 0; i < w.size();) {
    if (w[i] == '\n') {
      x = 4;
      y += 15;
      i++;
      continue;
    }
    if (w.compare(i, 6, U"\\frac{") == 0) {
      i += 6;
      W top = group(i), bot;
      if (i < w.size() && w[i] == '{') {
        i++;
        bot = group(i);
      }
      int t = draw(top, 0, 0, false), b = draw(bot, 0, 0, false),
          width = std::max(t, b) + 4;
      if (x + width > 232) {
        y += 15;
        x = 4;
      }
      draw(top, x + (width - t) / 2, y, true);
      d.drawFastHLine(x, y + 14, width, cyan);
      draw(bot, x + (width - b) / 2, y + 16, true);
      y += 32;
      x = 4;
      continue;
    }
    size_t j = i + 1;
    while (j < w.size() && w[j] != ' ' && w[j] != '\n' && w[i] != ' ' &&
           j - i < 32 && w.compare(j, 6, U"\\frac{") != 0)
      j++;
    W part = w.substr(i, j - i);
    if (x + draw(part, 0, 0, false) > 233) {
      x = 4;
      y += 15;
    }
    if (x != 4 || part != U" ")
      x += draw(part, x, y, true);
    i = j;
  }
  total = std::max(0, y + scroll + 14 - 118);
  d.clearClipRect();
  if (total) {
    d.fillRect(236, 49, 3, 68, panel);
    d.fillRect(236, 49 + scroll * 56 / total, 3, 12, cyan);
  }
}
String err;
bool api(String url, JsonDocument &out, String auth = "", String mime = "",
         uint8_t *body = nullptr, size_t len = 0) {
  WiFiClientSecure socket;
  socket.setCACert(roots);
  HTTPClient h;
  h.useHTTP10(true);
  h.setTimeout(35000);
  h.setConnectTimeout(8000);
  err = "Нет Wi-Fi";
  if (!online())
    return false;
  err = "Проверьте время и сеть";
  if (time(nullptr) < 1700000000 || !h.begin(socket, url))
    return false;
  if (auth.length())
    h.addHeader("Authorization", auth);
  if (body)
    h.addHeader("Content-Type", mime);
  int code = body ? h.POST(body, len) : h.GET();
  if (code != 200) {
    err = code < 0 ? "Сеть / TLS " + String(code)
                   : "HTTP " + String(code) + "  Проверьте ключ и модель";
    return false;
  }
  auto result = deserializeJson(out, h.getStream());
  err = result.c_str();
  return !result;
}
void updateWeather() {
  lastWeather = millis();
  JsonDocument j;
  String loc = p.getString("coords", "55.75,37.62");
  int n = loc.indexOf(',');
  if (!api("https://api.open-meteo.com/v1/forecast?latitude=" +
               loc.substring(0, n) + "&longitude=" + loc.substring(n + 1) +
               "&current=temperature_2m,weather_code,relative_humidity_2m,wind_"
               "speed_10m",
           j)) {
    weather = "";
    return;
  }
  JsonObject c = j["current"];
  int k = c["weather_code"];
  weather = city + " " + String(c["temperature_2m"].as<float>(), 1) + "°C " +
            (k == 0                            ? "ясно"
             : k < 4                           ? "облачно"
             : k < 50                          ? "туман"
             : k >= 95                         ? "гроза"
             : (k >= 71 && k <= 77) || k >= 85 ? "снег"
                                               : "дождь");
  weather += "\nВлажность " + String(c["relative_humidity_2m"].as<int>()) +
             "%, ветер " + String(c["wind_speed_10m"].as<float>(), 1) + " км/ч";
}
String key() { return p.getString("giga", ""); }
String auth() { return "Bearer " + key(); }
String chatModel() { return "GigaChat-4-37B-A4B"; }
void ask() {
  status("Думаю...", chatModel());
  JsonDocument j;
  String prompt = "Отвечай кратко на русском, числа цифрами. Задачи решай по "
                  "шагам. Без Markdown. Короткие формулы без пробелов, "
                  "используй LaTeX \\frac{a}{b}, \\sqrt{x}, ^2, ^3. Сегодня " +
                  clockText("%d.%m.%Y") +
                  ". Последняя погода Open-Meteo: " + weather;
  j["model"] = chatModel();
  j["max_tokens"] = 900;
  auto m = j["messages"].to<JsonArray>();
  auto s = m.add<JsonObject>();
  s["role"] = "system";
  s["content"] = prompt;
  auto u = m.add<JsonObject>();
  u["role"] = "user";
  u["content"] = question;
  String body;
  serializeJson(j, body);
  j.clear();
  if (!api("https://api.aistudio.giga.chat/v1/chat/completions", j, auth(),
           "application/json", (uint8_t *)body.c_str(), body.length())) {
    answer = err;
    go(Read);
    return;
  }
  answer = j["choices"][0]["message"]["content"].as<String>();
  if (answer.length() && answer != "null")
    save();
  else
    answer = "Нет ответа";
  go(Read);
}
void voice() {
  if (!online())
    return message("B > Wi-Fi. Выберите сеть 2,4 ГГц.");
  if (!key().length())
    return message(
        "Подключите USB и запустите setup.py на ПК для настройки API.");
  if (time(nullptr) < 1700000000)
    return message(
        "Жду синхронизации часов. Повторите через несколько секунд.");
  const int block = 800, limit = 900;
  String pre =
      "--qwe55\r\nContent-Disposition: form-data; "
      "name=\"model\"\r\n\r\nSaluteSpeech-Recognition\r\n--"
      "qwe55\r\nContent-Disposition: form-data; "
      "name=\"response_format\"\r\n\r\njson\r\n--qwe55\r\nContent-Disposition: "
      "form-data; name=\"file\"; filename=\"q.wav\"\r\nContent-Type: "
      "audio/wav\r\n\r\n";
  String post = "\r\n--qwe55--\r\n";
  uint8_t *buf = (uint8_t *)ps_malloc(1441024);
  if (!buf || !M5.Mic.begin()) {
    free(buf);
    return message("Ошибка PSRAM / микрофона");
  }
  memcpy(buf, pre.c_str(), pre.length());
  uint8_t *wav = buf + ((pre.length() + 1) & ~1);
  int16_t *pcm = (int16_t *)(wav + 44);
  int blocks = 0, levels[38] = {};
  while (blocks < limit && M5.BtnA.isPressed()) {
    if (!M5.Mic.record(pcm + blocks * block, block, 16000))
      break;
    blocks++;
    if (blocks > 1) {
      while (M5.Mic.isRecording() > 1)
        delay(1);
      int v = 0;
      for (int i = 0; i < block; i++)
        v = std::max(v, abs(int(pcm[(blocks - 2) * block + i])));
      levels[blocks % 38] = std::min(32, 1 + v / 280);
      frame("Запись... говорите", "Отпустите A", 0xf986);
      for (int i = 0; i < 38; i++) {
        int h = levels[(blocks + i + 1) % 38];
        d.fillRect(7 + i * 6, 59 - h, 4, h * 2, cyan);
      }
      txt(81, 99, String(blocks * .05, 1) + " / 45 с", yellow);
      show();
    }
    M5.update();
  }
  while (M5.Mic.isRecording())
    delay(1);
  M5.Mic.end();
  dirty = true;
  if (blocks < 6) {
    free(buf);
    return message("Удерживайте A, пока говорите.");
  }
  status("Распознаю...", "SaluteSpeech");
  uint32_t size = blocks * block * 2, riff = size + 36;
  memcpy(wav,
         "RIFF....WAVEfmt "
         "\020\0\0\0\1\0\1\0\200\076\0\0\0\175\0\0\2\0\020\0data....",
         44);
  memcpy(wav + 4, &riff, 4);
  memcpy(wav + 40, &size, 4);
  memcpy(wav + 44 + size, post.c_str(), post.length());
  memcpy(wav - pre.length(), pre.c_str(), pre.length());
  JsonDocument j;
  bool ok = api("https://api.aistudio.giga.chat/v1/audio/transcriptions", j,
                auth(), "multipart/form-data; boundary=qwe55",
                wav - pre.length(), pre.length() + size + 44 + post.length());
  free(buf);
  if (!ok)
    return message(err);
  question = j["text"] | "";
  question.replace("\n", " ");
  if (question == "")
    return message("Речь не распознана");
  j.clear();
  ask();
}
const int items = 9;
String keys[] = {
    "qwertyuiopasdfghjkl;zxcvbnm,./", "QWERTYUIOPASDFGHJKL:ZXCVBNM<>?",
    "1234567890!@#$%^&*()-_=+[]{} |", "~`'\",./?\\:;<>!@#$%^&*()[]{}_-+"};
String actions[] = {"DEL", "ABC", "123", "ESC", "OK"};
String item(int i) {
  if (page == Nets)
    return String(ss == WiFi.SSID(i) ? "* " : "  ") + WiFi.SSID(i);
  if (page == History) {
    File f = LittleFS.open(path(i));
    return f ? f.readStringUntil('\n') : "";
  }
  String lines[] = {"Wi-Fi   /   " + ss,
                    "История ответов",
                    "Пример с формулой",
                    "Яркость   " + String(light),
                    "Часовой пояс   UTC " + String(zone),
                    "Погода   " + city,
                    "Проверка связи",
                    "Стереть историю: A 1,5с",
                    "Назад"};
  return lines[i];
}
int count() { return page == Menu ? items : page == Nets ? netCount : 10; }
void drawUI() {
  if (page == Off)
    return;
  if (page == Home) {
    frame(online() ? String("Готов  -  ") + provider() : "Нет сети  /  B Wi-Fi",
          "A речь   B настройки", online() ? green : yellow);
    txt(5, 20, "QweAI", yellow, 5, bg, 2);
    txt(84, 26, clockText("%d.%m"), yellow);
    txt(165, 20, clockText("%H:%M"), white, 5, bg, 2);
    txt(5, 49, "Держи A и говори", yellow);
    txt(5, 65, "B меню    PWR история", white);
    txt(5, 85,
        weather.length() ? weather.substring(0, weather.indexOf('\n'))
                         : city + "  /  Погода",
        green);
    txt(5, 101,
        online()      ? "Сеть: " + WiFi.SSID()
        : ss.length() ? "Подключение: " + ss
                      : "B > Wi-Fi > выбери сеть",
        cyan);
  } else if (page == Keys) {
    frame("Пароль Wi-Fi", "A ввод  B >  PWR вниз");
    txt(5, 16, network, cyan);
    String mask;
    for (int i = 0; i < entry.length(); i++)
      mask += "*";
    txt(5, 30, mask + " " + entry.length());
    for (int r = 0; r < 4; r++)
      for (int c = 0; c < (r == 3 ? 5 : 10); c++) {
        bool on = r == row && c == col;
        int width = r == 3 ? 46 : 23, x = 5 + c * width, y = 46 + r * 18;
        d.fillRoundRect(x, y, width - 2, 16, 3, on ? yellow : panel);
        txt(x + 7, y + 1,
            r == 3 ? actions[c] : String(keys[layout][10 * r + c]),
            on ? bg : white, 4, on ? yellow : panel);
      }
  } else if (page == Read) {
    frame(provider() + "   /   A речь", "B листать  B 1с сброс", green);
    renderText();
  } else if (page == Info) {
    frame("Проверка связи", "A повтор   PWR выход");
    txt(5, 20, provider() + " " + chatModel());
    txt(5, 36, WiFi.SSID() + " " + WiFi.RSSI() + " dBm", cyan);
    txt(5, 52,
        "Батарея " + String(M5.Power.getBatteryLevel()) + "%   RAM " +
            ESP.getFreeHeap() / 1024 + "K");
    txt(5, 68, "QweAI 1.2   RU   " + clockText("%H:%M"));
    txt(5, 85, notice, green);
  } else {
    frame(page == Menu   ? "Настройки"
          : page == Nets ? "Сети Wi-Fi"
                         : "История",
          "A выбор B далее PWR выход", yellow);
    int start = sel / 6 * 6;
    for (int i = start; i < count() && i < start + 6; i++) {
      int y = 18 + (i - start) * 16;
      bool on = i == sel;
      if (on)
        d.fillRoundRect(3, y, 233, 16, 4, yellow);
      txt(7, y + 1, item(i), on ? bg : white, page == Nets ? 26 : 32,
          on ? yellow : bg);
      if (page == Nets) {
        if (WiFi.encryptionType(i) != WIFI_AUTH_OPEN) {
          d.drawRoundRect(200, y + 3, 6, 8, 2, on ? bg : white);
          d.fillRect(198, y + 7, 10, 6, on ? bg : white);
        }
        for (int k = 0; k < 4; k++)
          d.fillRect(213 + k * 4, y + 11 - 2 * k, 3, 2 + k * 2,
                     WiFi.RSSI(i) > -92 + k * 10 ? (on ? bg : cyan) : gray);
      }
    }
  }
  show();
}
void connectWifi(String name, String pass) {
  status("Подключаюсь...", name);
  WiFi.disconnect();
  delay(100);
  WiFi.begin(name.c_str(), pass.c_str());
  for (int i = 0; i < 80 && !online(); i++)
    delay(200);
  if (online()) {
    ss = name;
    pw = pass;
    p.putString("ssid", ss);
    p.putString("pass", pw);
    lastWeather = 0;
    go(Home);
  } else {
    WiFi.disconnect();
    if (ss.length())
      WiFi.begin(ss.c_str(), pw.c_str());
    message("Подключение не удалось. Возвращаю прежнюю сеть.");
  }
}
void selectItem() {
  dirty = true;
  if (page == Keys) {
    if (row < 3) {
      if (entry.length() < 63)
        entry += keys[layout][10 * row + col];
    } else if (col == 0 && entry.length())
      entry.remove(entry.length() - 1);
    else if (col == 1)
      layout = layout == 0 ? 1 : 0;
    else if (col == 2)
      layout = layout == 2 ? 3 : 2;
    else if (col == 3)
      go(Nets);
    else if (col == 4)
      connectWifi(network, entry);
    return;
  }
  if (page == Nets) {
    network = WiFi.SSID(sel);
    if (WiFi.encryptionType(sel) == WIFI_AUTH_OPEN)
      connectWifi(network, "");
    else {
      row = col = layout = 0;
      entry = "";
      go(Keys);
    }
    return;
  }
  if (page == History) {
    File f = LittleFS.open(path(sel));
    if (f) {
      question = f.readStringUntil('\n');
      answer = f.readString();
      go(Read);
    }
    return;
  }
  if (page == Info)
    sel = 6;
  switch (sel) {
  case 0:
    status("Ищу сети...");
    WiFi.scanDelete();
    netCount = WiFi.scanNetworks();
    if (netCount <= 0)
      return message("Сети не найдены");
    go(Nets);
    for (int i = 0; i < netCount; i++)
      if (WiFi.SSID(i) == ss)
        sel = i;
    break;
  case 1:
    go(History);
    break;
  case 2:
    question = "Пример: корни квадратного уравнения";
    answer = "1. ax^2 + bx + c = 0, a ≠ 0\n2. Найдём D = b^2 - 4ac\n3. Если D "
             "≥ 0, то\nx = \\frac{-b±\\sqrt{b^2-4ac}}{2a}\nЕсли D < 0, "
             "действительных корней нет.";
    go(Read);
    break;
  case 3:
    light = light >= 240 ? 40 : light + 40;
    M5.Display.setBrightness(light);
    p.putInt("light", light);
    break;
  case 4:
    zone = zone >= 14 ? -12 : zone + 1;
    p.putInt("zone", zone);
    break;
  case 5:
    status("Обновляю погоду");
    updateWeather();
    message(weather.length() ? weather : err);
    break;
  case 6: {
    status("Проверяю API");
    JsonDocument j;
    uint32_t t = millis();
    if (!key().length())
      notice = "Нет ключа / setup.py";
    else
      notice = api("https://api.aistudio.giga.chat/v1/models", j, auth())
                   ? "API OK"
                   : err;
    notice += " " + String(millis() - t) + " ms";
    go(Info);
    break;
  }
  case 7:
    if (!M5.BtnA.pressedFor(1500))
      return;
    for (int i = 0; i < 10; i++)
      LittleFS.remove(path(i));
    message("История очищена");
    break;
  default:
    go(Home);
  }
}
void setup() {
  pinMode(4, OUTPUT);
  digitalWrite(4, HIGH);
  auto cfg = M5.config();
  cfg.internal_spk = false;
  M5.begin(cfg);
  Serial.begin(115200);
  M5.Display.setRotation(1);
  d.setPsram(true);
  d.createSprite(240, 135);
  p.begin("qweai", false);
  light = p.getInt("light", 160);
  M5.Display.setBrightness(light);
  zone = p.getInt("zone", 3);
  head = p.getInt("head", 0);
  ss = p.getString("ssid", "");
  pw = p.getString("pass", "");
  city = p.getString("city", "Москва");
  status("QweAI", "Запуск...");
  fsReady = LittleFS.begin(true);
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if (ss.length())
    WiFi.begin(ss.c_str(), pw.c_str());
  configTime(0, 0, "pool.ntp.org", "time.google.com");
  go(Home);
  Serial.printf("Provider %s configured=%d\n", provider().c_str(),
                key().length() > 0);
  Serial.printf("QweAI ready display=%dx%d psram=%u fsReady=%d mic=%d\n",
                M5.Display.width(), M5.Display.height(), ESP.getPsramSize(),
                fsReady, M5.Mic.isEnabled());
}
void loop() {
  M5.update();
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    JsonDocument j;
    if (!deserializeJson(j, line) && j["qwe"] == 1) {
      if (j["giga"].is<const char *>()) {
        String secret = j["giga"].as<String>();
        if (!secret.length() || !p.putString("giga", secret) ||
            p.getString("giga", "") != secret) {
          Serial.println("QWE_ERROR");
          return;
        }
      }
      for (auto k : {"coords", "city"})
        if (j[k].is<const char *>())
          p.putString(k, j[k].as<String>());
      Serial.println("QWE_SAVED");
      delay(150);
      ESP.restart();
    }
  }
  bool b = M5.BtnB.wasReleased(), a = M5.BtnA.wasReleased(),
       back = M5.BtnPWR.wasPressed();
  if (b || a || back)
    dirty = true;
  if (page == Off) {
    if (b || back) {
      M5.Display.setBrightness(light);
      go(Home);
    }
  } else if (b && M5.BtnB.wasReleaseFor(3000)) {
    M5.Display.setBrightness(0);
    go(Off);
  } else if (page == Keys && back) {
    row = (row + 1) % 4;
    col = 0;
  } else if (back) {
    if (page == Home)
      go(History);
    else
      go(Home);
  } else if (page == Home || page == Read) {
    if (M5.BtnA.wasPressed())
      voice();
    else if (b && M5.BtnB.wasReleaseFor(1000))
      go(Home);
    else if (b) {
      if (page == Home)
        go(Menu);
      else
        scroll = scroll >= total ? 0 : std::min(total, scroll + 56);
    }
  } else if (b) {
    if (page == Keys)
      col = (col + 1) % (row == 3 ? 5 : 10);
    else if (page != Info)
      sel = (sel + 1) % count();
  } else if (a || (page == Menu && sel == 7 && M5.BtnA.pressedFor(1500)))
    selectItem();
  if (dirty || (page == Home && millis() - lastDraw > 2000))
    drawUI();
  if (page == Home && online() && time(nullptr) > 1700000000 &&
      (!lastWeather || millis() - lastWeather > 1800000)) {
    updateWeather();
    dirty = true;
  }
  delay(8);
}
