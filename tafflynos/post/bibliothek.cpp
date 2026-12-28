// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Die Stücke der C++-Bibliothek, die sonst in libstdc++ lägen. Sie nimmt Circle nicht dazu
#define _GLIBCXX_EXTERN_TEMPLATE 0
#include <string>
#include <vector>

#include "../mesh/plattform.h"

template class std::basic_string<char>;

void delay(unsigned long ms);

static void ende(const char* w) {
  plattform::protokoll(w);
  plattform::neustart();
  for (;;) delay(1000);  // gibt an die anderen Aufgaben ab
}
namespace std {
void __throw_length_error(const char* w) { ende(w); for (;;); }
void __throw_logic_error(const char* w) { ende(w); for (;;); }
void __throw_out_of_range(const char* w) { ende(w); for (;;); }
void __throw_out_of_range_fmt(const char* w, ...) { ende(w); for (;;); }
void __throw_bad_alloc() { ende("Speicher voll"); for (;;); }
void __throw_bad_array_new_length() { ende("Speicher voll"); for (;;); }
void __throw_bad_function_call() { ende("leere Funktion"); for (;;); }
}
// minic.cpp hat sie nicht, weil MeshCore sie nicht braucht
extern "C" void* memchr(const void* p, int c, size_t n) {
  for (const unsigned char* q = static_cast<const unsigned char*>(p); n; ++q, --n) if (*q == static_cast<unsigned char>(c)) return const_cast<unsigned char*>(q);
  return nullptr;
}
extern "C" int tolower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
