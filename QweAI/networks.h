#pragma once
#include <cstring>
#include <stdint.h>

// First entry is the startup network. Store the entire list in one NVS write.
struct SavedNetworks {
  struct Profile {
    char name[33], password[65];
  } profiles[4]{};

  int find(const char *name) const {
    for (int i = 0; i < 4; ++i)
      if (*name && !strcmp(profiles[i].name, name))
        return i;
    return -1;
  }

  bool remember(const char *name, const char *password) {
    if (!*name || strlen(name) > 32 || strlen(password) > 64)
      return false;
    Profile next{};
    strcpy(next.name, name);
    strcpy(next.password, password);
    int at = find(name);
    for (int i = at < 0 ? 3 : at; i > 0; --i)
      profiles[i] = profiles[i - 1];
    profiles[0] = next;
    return true;
  }
};

// A missing AP should not block the UI. Pause after a full unsuccessful round.
struct RetryPlan {
  int index = 0, tried = 0;
  bool waiting = false, linked = false;
  uint32_t since = 0;
  void start(int i, uint32_t now) {
    index = i;
    since = now;
    waiting = linked = false;
  }
  bool tick(uint32_t now, int count, bool connected, bool missing) {
    if (!count)
      return false;
    if (connected) {
      tried = 0;
      waiting = false;
      linked = true;
      return false;
    }
    if (linked) {
      start(index, now);
      return true;
    }
    uint32_t age = now - since;
    if (waiting) {
      if (age < 20000)
        return false;
      tried = 0;
      start(index, now);
      return true;
    }
    if (age < (missing ? 3200u : 8000u))
      return false;
    start((index + 1) % count, now);
    waiting = ++tried >= count;
    return !waiting;
  }
};
