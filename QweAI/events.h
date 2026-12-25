#pragma once
#include <ArduinoJson.h>
#include <string>

struct ReplyEvents {
  bool done = false, finished = false, failed = false;
  std::string line;
  template <class Append> void push(char byte, Append append) {
    if (done || failed || byte == '\r')
      return;
    if (byte != '\n') {
      if (line.size() >= 8192)
        failed = true;
      else
        line += byte;
      return;
    }
    const char *data = line.c_str();
    if (line.compare(0, 5, "data:") == 0)
      data += 5;
    while (*data == ' ')
      ++data;
    if (strcmp(data, "[DONE]") == 0)
      done = true;
    else if (*data == '{') {
      JsonDocument event;
      if (deserializeJson(event, data) || !event["error"].isNull())
        failed = true;
      else {
        JsonObject choice = event["choices"][0];
        const char *text = choice["delta"]["content"];
        // Some compatible gateways return a single JSON completion.
        if (!text && choice["message"]["content"].is<const char *>()) {
          text = choice["message"]["content"];
          done = true;
        }
        if (text && *text)
          append(text);
        if (!choice["finish_reason"].isNull())
          finished = true;
      }
    }
    line.clear();
  }
};
