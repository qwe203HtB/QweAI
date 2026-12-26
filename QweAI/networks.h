#pragma once
#include <cstring>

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
