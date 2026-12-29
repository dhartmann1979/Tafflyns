// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Ein vorbereiteter SQLite-Befehl. ? der Reihe nach füllen
#pragma once
#include "../daten/sqlite.h"
#include <sqlite3.h>

struct Satz {
  sqlite3_stmt* p = nullptr;
  int n = 0;
  Satz(sqlite3* d, const char* sql) { if (d) sqlite3_prepare_v2(d, sql, -1, &p, nullptr); }
  Satz(const Satz&) = delete;
  ~Satz() { sqlite3_finalize(p); }
  Satz& t(const char* z) { sqlite3_bind_text(p, ++n, z, -1, SQLITE_STATIC); return *this; }
  Satz& i(int64_t v) { sqlite3_bind_int64(p, ++n, v); return *this; }
  Satz& b(const void* q, uint32_t l) { sqlite3_bind_blob(p, ++n, q, static_cast<int>(l), SQLITE_STATIC); return *this; }
  bool zeile() { return p && sqlite3_step(p) == SQLITE_ROW; }
  bool fertig() { return p && sqlite3_step(p) == SQLITE_DONE; }
  int64_t z(int k = 0) { return sqlite3_column_int64(p, k); }
  const char* w(int k) { const unsigned char* q = sqlite3_column_text(p, k); return q ? reinterpret_cast<const char*>(q) : ""; }
};
