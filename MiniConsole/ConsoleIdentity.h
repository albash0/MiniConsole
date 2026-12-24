#pragma once

namespace ConsoleIdentity {
constexpr int NAME_SIZE = 11;

inline bool validName(const char *name) {
  for (int i = 0; i < NAME_SIZE; ++i) {
    const char ch = name[i];
    if (!ch) return i > 0;
    if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
          (ch >= '0' && ch <= '9') || ch == ' ' || ch == '-' || ch == '_')) return false;
  }
  return false;
}
}
