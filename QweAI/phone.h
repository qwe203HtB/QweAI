#pragma once
#include "studio.h"
#include <WebServer.h>
static const char mobile[] PROGMEM =
    R"WEB(<!doctype html><html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>QweAI · Стик</title><style>
*{box-sizing:border-box}body{background:#08111c;color:#eef6ff;font:16px/1.5 system-ui;max-width:560px;margin:auto;padding:20px}h1{font-size:36px;letter-spacing:-2px;margin:6px 0 20px}b,summary{color:#5ce4cf}small{float:right;color:#5ce4cf;padding-top:20px}section{border:1px solid #25394c;background:#102031;border-radius:20px;padding:18px;margin-bottom:16px}h2{font-size:19px;margin:0 0 12px}select,button,input{color:inherit;background:#091622;font:inherit;border:1px solid #365166;border-radius:11px;width:100%;padding:10px;margin:4px 0 12px}input{accent-color:#58d4c6}button{background:#6bedd5;color:#092328;font-weight:bold;border:0;margin-bottom:0}label{display:block;color:#aac0d7;font-size:14px}label input[type=checkbox]{width:auto;margin-right:8px}details{overflow-wrap:anywhere;border-top:1px solid #294052;padding:10px 0}summary{cursor:pointer}p{white-space:pre-wrap}output{display:block;color:#ffdd75;margin-top:8px}
</style><small>● USB не нужен</small><h1>Qwe<b>AI</b> 2.0</h1>
<section><h2>Настройки стика</h2><form id="form">
<label>Оформление<select id="theme"><option>Лагуна</option><option>Закат</option><option>Сирень</option></select></label>
<label>Яркость<input id="light" type="range" min="40" max="240"></label>
<label>Стиль ответа<select id="style"><option>Обычно</option><option>Кратко</option><option>Подробно</option><option>Только ответ</option></select></label>
<label>Перевод<select id="lang"><option>Выкл</option><option>Английский</option><option>Немецкий</option><option>Французский</option><option>Испанский</option><option>Русский</option></select></label>
<label><input id="gestures" type="checkbox">Управление наклоном и встряхиванием</label>
<label><input id="context" type="checkbox">Диалог</label>
<label><input id="stop" type="checkbox">Автостоп речи</label>
<button disabled id="apply">Сохранить</button><output id="result"></output></form></section>
<section><h2>График функции</h2><label>y = <input id="expr" maxlength="96" value="x^2-4" autocapitalize="off"></label>Примеры: sin(x), 2*x+1, sqrt(x), abs(x). После отправки нажмите A на стике. Сеть панели отключится.<button id="plot">Передать на стик</button><output id="sent"></output></section>
<section><h2>История</h2><div id="history"></div></section><section><h2>Избранное</h2><div id="stars"></div></section>
<script>
const el=id=>document.getElementById(id);
async function request(path,data){
 const r=await fetch(path,{headers:{'X-QweAI':'panel'},...(data?{method:'POST',body:new URLSearchParams(data)}:{})});
 if(!r.ok)throw Error(r.status===422?'Проверьте формулу':'Панель недоступна');
 return r.json();
}
const ids=['theme','style','lang'],flags=['gestures','context','stop'];
async function init(){
 const s=await request('/state');
 ids.forEach(k=>el(k).selectedIndex=s[k]);flags.forEach(k=>el(k).checked=s[k]);el('light').value=s.light;
 el('apply').disabled=false;
 for(const k of ['history','stars']){
  if(!s[k].length)el(k).textContent='Пока нет записей';
  for(const entry of s[k]){
   const box=document.createElement('details'),head=document.createElement('summary'),text=document.createElement('p');
   head.textContent=entry.title;box.append(head,text);
   box.ontoggle=async()=>{if(box.open&&!text.textContent)try{text.textContent=(await request('/read?id='+entry.id)).text}catch(e){text.textContent='Подключитесь к стику заново'}};
   el(k).append(box);
  }
 }
}
el('form').onsubmit=async e=>{e.preventDefault();const s={light:el('light').value};ids.forEach(k=>s[k]=el(k).selectedIndex);flags.forEach(k=>s[k]=Number(el(k).checked));
 try{await request('/set',s);el('result').textContent='Настройки сохранены'}catch(e){el('result').textContent=e.message}};
el('plot').onclick=async()=>{try{await request('/graph',{expr:el('expr').value});el('sent').textContent='Готово. Нажмите A на стике.'}catch(e){el('sent').textContent=e.message}};
init().catch(()=>el('result').textContent='Проверьте подключение к сети QweAI');
</script></html>)WEB";
WebServer web(80);
String apName, apPass;
bool graphSent = false;
void joinSaved();
void setupPanel() {
  const char *names[] = {"X-QweAI"};
  web.collectHeaders(names, 1);
  web.on("/", HTTP_GET, [] {
    web.sendHeader("Cache-Control", "no-store");
    web.sendHeader("X-Frame-Options", "DENY");
    web.send_P(200, "text/html; charset=utf-8", mobile);
  });
  web.onNotFound([]() {
    web.sendHeader("Cache-Control", "no-store");
    if (page != Phone || web.hostHeader() != "192.168.4.1" ||
        web.header("X-QweAI") != "panel")
      return web.send(403, "text/plain", "Denied");
    lastActivity = millis();
    JsonDocument j;
    String route = web.uri();
    if (route == "/state" && web.method() == HTTP_GET) {
      j["light"] = light;
      j["theme"] = theme;
      j["style"] = styleId;
      j["lang"] = language;
      j["gestures"] = gestures;
      j["context"] = useContext;
      j["stop"] = autoStop;
      for (int type = 0; type < 2; type++) {
        auto list = j[type ? "stars" : "history"].to<JsonArray>();
        for (int i = 0; i < 10; i++) {
          String name = type ? favoritePath(i) : path(i);
          if (!LittleFS.exists(name))
            continue;
          File f = LittleFS.open(name);
          if (!f)
            continue;
          auto obj = list.add<JsonObject>();
          obj["id"] = 10 * type + i;
          obj["title"] = f.readStringUntil('\n').substring(0, 240);
        }
      }
    } else if (route == "/read" && web.method() == HTTP_GET) {
      int id = web.arg("id").toInt();
      if (id < 0 || id >= 20)
        return web.send(404);
      File f = LittleFS.open(id >= 10 ? favoritePath(id - 10) : path(id));
      if (!f)
        return web.send(404);
      f.readStringUntil('\n');
      j["text"] = f.readString();
    } else if (route == "/set" && web.method() == HTTP_POST) {
      const char *keys[] = {"theme",    "style",   "lang", "light",
                            "gestures", "context", "stop"};
      const int limits[] = {2, 3, 5, 240, 1, 1, 1};
      int v[7];
      for (int i = 0; i < 7; i++) {
        String a = web.arg(keys[i]);
        v[i] = a.toInt();
        if (String(v[i]) != a || v[i] < (i == 3 ? 40 : 0) || v[i] > limits[i])
          return web.send(422);
      }
      if (language != v[2] || useContext != v[5])
        dialog.count = 0;
      theme = v[0];
      styleId = v[1];
      language = v[2];
      light = v[3];
      gestures = v[4];
      useContext = v[5];
      autoStop = v[6];
      p.putUChar("theme", theme);
      p.putUChar("style", styleId);
      p.putUChar("lang", language);
      p.putInt("light", light);
      p.putBool("gestures", gestures);
      p.putBool("context", useContext);
      p.putBool("autoStop", autoStop);
      applyTheme();
      M5.Display.setBrightness(light);
      dirty = true;
      j["ok"] = true;
    } else if (route == "/graph" && web.method() == HTTP_POST) {
      if (!setCurve(web.arg("expr")))
        return web.send(422);
      graphSent = true;
      dirty = true;
      j["ok"] = true;
    } else
      return web.send(404);
    String body;
    serializeJson(j, body);
    web.send(200, "application/json", body);
  });
}
void openPhone() {
  graphSent = false;
  WiFi.disconnect();
  WiFi.mode(WIFI_AP);
  apName = "QweAI-" + String(1000 + esp_random() % 9000);
  apPass = "";
  for (int i = 0; i < 12; i++)
    apPass += "abcdefghjkmnpqrstuvwxyz23456789"[esp_random() % 31];
  if (!WiFi.softAP(apName.c_str(), apPass.c_str(), 6, false, 1)) {
    WiFi.mode(WIFI_STA);
    if (ss.length())
      joinSaved();
    return message("Ошибка точки доступа");
  }
  web.begin();
  go(Phone);
}
void closePhone() {
  web.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(WIFI_PS_MIN_MODEM);
  retry.start(retry.index, millis());
  retry.tried = 0;
  if (ss.length())
    joinSaved();
  apPass = "";
}
void drawPhone() {
  d.fillScreen(bg);
  d.fillRect(1, 9, 117, 117, 0xffff);
  d.qrcode("WIFI:T:WPA;S:" + apName + ";P:" + apPass + ";;", 9, 17, 101, 3);
  txt(123, 6, apName, cyan);
  txt(123, 23, apPass, white);
  txt(123, 46, "Откройте в", gray);
  txt(123, 60, "браузере", gray);
  txt(123, 77, "192.168.4.1", yellow);
  txt(123, 98, graphSent ? "A график" : "Wi-Fi по QR", cyan);
  txt(123, 115, "PWR выход", white);
}
