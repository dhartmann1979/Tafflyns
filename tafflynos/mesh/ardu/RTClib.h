// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#pragma once
#include <stdint.h>
class DateTime {  // aus Unixzeit, gregorianisch
  int j_, m_, t_;
  uint32_t s_;
 public:
  explicit DateTime(uint32_t u) : s_(u % 86400) {
    const int z = static_cast<int>(u / 86400) + 719468, a = z / 146097, d = z - a * 146097;
    const int y = (d - d / 1460 + d / 36524 - d / 146096) / 365, r = d - (365 * y + y / 4 - y / 100), p = (5 * r + 2) / 153;
    t_ = r - (153 * p + 2) / 5 + 1, m_ = p < 10 ? p + 3 : p - 9, j_ = y + a * 400 + (m_ <= 2);
  }
  int year() const { return j_; }
  int month() const { return m_; }
  int day() const { return t_; }
  int hour() const { return static_cast<int>(s_ / 3600); }
  int minute() const { return static_cast<int>(s_ / 60 % 60); }
  int second() const { return static_cast<int>(s_ % 60); }
};
