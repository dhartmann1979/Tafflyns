// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "sprache.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool Dienst::space() const { const size_t l = strlen(url); return l > 9 && !strcmp(url + l - 9, ".hf.space"); }

size_t wavKopf(uint8_t* z, size_t n, unsigned hz) {
  auto l = [&](int ab, uint32_t v, int k) { while (k--) z[ab++] = static_cast<uint8_t>(v), v >>= 8; };
  memcpy(z, "RIFF", 4), l(4, static_cast<uint32_t>(n + 36), 4), memcpy(z + 8, "WAVEfmt ", 8);
  l(16, 16, 4), l(20, 1, 2), l(22, 1, 2), l(24, hz, 4), l(28, hz * 2, 4), l(32, 2, 2), l(34, 16, 2);
  memcpy(z + 36, "data", 4), l(40, static_cast<uint32_t>(n), 4);
  return 44;
}

static bool trenner(char c) { return c == ' ' || c == ',' || c == '.' || c == '!' || c == '?' || c == ':' || c == ';' || c == '-'; }
static char klein(char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c; }
static int abstand(const char* a, int n, const char* b, int m) {  // Levenshtein
  int z[32];
  if (n > 30 || m > 30) return 99;
  for (int j = 0; j <= m; ++j) z[j] = j;
  for (int i = 1; i <= n; ++i) {
    int schraeg = z[0];
    z[0] = i;
    for (int j = 1; j <= m; ++j) {
      const int alt = z[j], w = schraeg + (klein(a[i - 1]) != klein(b[j - 1]));
      z[j] = z[j] + 1 < z[j - 1] + 1 ? z[j] + 1 : z[j - 1] + 1;
      if (w < z[j]) z[j] = w;
      schraeg = alt;
    }
  }
  return z[m];
}
void ohneNamen(char* satz, const char* name) {
  const int m = static_cast<int>(strlen(name));
  if (!m) return;
  // Klingt oder schreibt sich ähnlich, ist aber gemeint, wie es dasteht
  static const char* const kNie[] = {"nein", "ja", "nicht", "noch", "nur", "licht", "mach", "bitte", "danke", "wann", "wo", "wie", "was", "wer", "radio", "timer"};
  const char* p = satz;
  for (int wort = 0; wort < 2; ++wort) {
    while (trenner(*p)) ++p;
    const char* e = p;
    while (*e && !trenner(*e)) ++e;
    const int n = static_cast<int>(e - p);
    // Ohne Komma dahinter muss er fast stimmen, sonst ginge „Nimm“ für „Nimo“ durch
    const bool abgesetzt = *e == ',' || *e == '.' || *e == '!' || *e == '?' || !*e;
    for (const char* k : kNie) if (abstand(p, n, k, static_cast<int>(strlen(k))) == 0 && abstand(p, n, name, m)) return;
    if (n && abstand(p, n, name, m) <= (m < 4 ? abgesetzt : abgesetzt ? 2 : 1)) {
      while (trenner(*e)) ++e;
      memmove(satz, e, strlen(e) + 1);
      return;
    }
    if (abstand(p, n, "hallo", 5) > 1 && abstand(p, n, "hey", 3) > 1 && abstand(p, n, "ok", 2) > 0) return;
    p = e;
  }
}

bool Sprache::scheitere(const char* wer, int s) {
  const char* w = s == 0 ? "ist nicht erreichbar" : s == 401 || s == 403 ? "lehnt den Schlüssel ab" : s == 402 ? "verlangt Guthaben" : s == 404 ? "kennt diese Adresse oder dieses Modell nicht" : s == 429 ? "hat das kostenlose Kontingent für heute aufgebraucht" : s >= 500 ? "hat gerade eine Störung" : "antwortet anders als erwartet";
  snprintf(fehler_, sizeof fehler_, "%s %s.", wer, w);
  lage = Lage::Fehler;
  status_ = s;
  return false;
}
bool Dienst::gemini() const { return strstr(url, "/v1beta") && !strstr(url, "/openai"); }

// Erst der eigentliche Dienst, dann sein Ersatz. Ein leeres Kontingent merkt er sich eine Stunde, sonst wartete man bei jeder Frage umsonst
template <class F> bool Sprache::nacheinander(int i, const Dienst& erster, F f) {
  const Dienst& zweiter = wahl.ersatz[i];
  const uint32_t jetzt = plattform::uhrzeit();
  status_ = 0;
  if (!zweiter.da() || jetzt >= leer_[i]) {
    if (f(erster)) return true;
    if (status_ == 429 || status_ == 402) leer_[i] = jetzt + 3600;
    if (!zweiter.da()) return false;
  }
  return f(zweiter);
}

// ---------------------------------------------------------------- Gemini
static const char k64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static size_t nach64(char* z, const uint8_t* d, size_t n) {
  size_t m = 0;
  for (size_t i = 0; i < n; i += 3) {
    const uint32_t v = static_cast<uint32_t>(d[i]) << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
    z[m++] = k64[v >> 18], z[m++] = k64[v >> 12 & 63], z[m++] = i + 1 < n ? k64[v >> 6 & 63] : '=', z[m++] = i + 2 < n ? k64[v & 63] : '=';
  }
  return m;
}
// Liest eine JSON-Zeichenkette mit Base64 ab p und schreibt die Byte nach z. z darf vor p im selben Puffer liegen
static size_t von64(uint8_t* z, const char* p) {
  uint8_t wert[256];  // 1 bis 64, 0 = gehört nicht dazu. Eine Antwort hat schnell eine Million Zeichen
  memset(wert, 0, sizeof wert);
  for (uint8_t i = 0; i < 64; ++i) wert[static_cast<uint8_t>(k64[i])] = static_cast<uint8_t>(i + 1);
  uint32_t v = 0;
  int bits = 0;
  size_t m = 0;
  for (; *p && *p != '"' && *p != '='; ++p) {
    const uint8_t w = wert[static_cast<uint8_t>(*p)];
    if (!w) continue;
    v = v << 6 | (w - 1u), bits += 6;
    if (bits >= 8) bits -= 8, z[m++] = static_cast<uint8_t>(v >> bits);
  }
  return m;
}

void Sprache::kopf(char* z, size_t max, const Dienst& d) { if (d.gemini()) snprintf(z, max, "x-goog-api-key: %s\r\n", d.schluessel); else if (d.schluessel[0]) snprintf(z, max, "Authorization: Bearer %s\r\n", d.schluessel); else *z = 0; }

// ---------------------------------------------------------------- Space (Gradio). Wie er aufgerufen wird, beschreibt er selbst unter /gradio_api/info
static const char* const kDeutsch[] = {"de", "German", "Deutsch", "german", "de-DE"};
bool Sprache::space(const Dienst& d, const char* text, const char* datei, char* z, size_t max, bool ton) {
  const char* wer = ton ? "Die Stimme bei Hugging Face" : "Das Gehör bei Hugging Face";
  char url[256], k[200], pfad[64] = "";
  kopf(k, sizeof k, d);
  snprintf(url, sizeof url, "%s/gradio_api/info", d.url);
  size_t n;
  int s = http_.hole(url, k, p_, max_, &n, 60000);  // ein schlafender Space wacht erst auf
  if (s != 200) return scheitere(wer, s);
  // Den Aufruf nehmen, der Ton liefert und Text nimmt, oder umgekehrt
  static char daten[6000];
  size_t dn = 0;
  for (Json e = Json(p_)["named_endpoints"].erstes(); e && !dn; e = e.weiter()) {
    bool aus = false, ein = false, passt = true;
    for (Json r = e["returns"][0]; r; r = r.weiter()) aus |= ton ? r["component"].ist("Audio") : r["component"].ist("Textbox") || r["component"].ist("Text");
    size_t m = 0;
    auto raus = [&](const char* t) { const size_t l = strlen(t); if (m + l < sizeof daten) memcpy(daten + m, t, l + 1); m += l; };
    raus("{\"data\":[");
    int i = 0;
    for (Json q = e["parameters"][0]; q && aus; q = q.weiter(), ++i) {
      if (i) raus(",");
      char name[64] = "", wert[600];
      q["parameter_name"].text(name, sizeof name);
      const bool audio = q["component"].ist("Audio");
      if (audio && datei && !ein) { raus("{\"path\":"); m = jsonText(daten, m, sizeof daten, datei); raus(",\"meta\":{\"_type\":\"gradio.FileData\"}}"); ein = true; continue; }
      if (text && !ein && (q["component"].ist("Textbox") || q["component"].ist("TextArea"))) { m = jsonText(daten, m, sizeof daten, text); ein = true; continue; }
      // Auswahl der Sprache: Deutsch nehmen, wie immer es dort heißt
      bool deutsch = false;
      for (Json v = q["type"]["enum"][0]; v && !deutsch; v = v.weiter())
        for (const char* w : kDeutsch) if (v.ist(w)) { m = jsonText(daten, m, sizeof daten, w); deutsch = true; break; }
      if (deutsch) continue;
      if (q["parameter_default"].roh(wert, sizeof wert)) raus(wert);
      else if (audio) raus("null");
      else if (q["example_input"].roh(wert, sizeof wert)) raus(wert);
      else passt = false;
    }
    raus("]}");
    if (aus && ein && passt && m < sizeof daten && e.name(pfad, sizeof pfad)) dn = m;
  }
  if (!dn) return snprintf(fehler_, sizeof fehler_, "Dieser Space passt nicht: Er hat keinen passenden Aufruf."), lage = Lage::Fehler, false;
  char ruf[400];
  snprintf(ruf, sizeof ruf, "%s/gradio_api/call%s", d.url, pfad);
  if (s = http_.sende(ruf, k, daten, p_, max_); s != 200) return scheitere(wer, s);
  char nr[80];
  if (!Json(p_)["event_id"].text(nr, sizeof nr)) return scheitere(wer, 1);
  const size_t l = strlen(ruf);
  if (snprintf(ruf + l, sizeof ruf - l, "/%s", nr) >= static_cast<int>(sizeof ruf - l)) return scheitere(wer, 1);
  s = http_.hole(ruf, k, p_, max_, &n, 90000, true);
  if (s != 200) return scheitere(wer, s);
  const char* fertig = strstr(p_, "event: complete");
  if (!fertig) return scheitere(wer, 429);  // Spaces sagen nicht, warum. Fast immer ist es das Kontingent
  const char* w = strstr(fertig, "data:");
  if (!w) return scheitere(wer, 1);
  for (Json e = Json(w + 5)[0]; e; e = e.weiter()) {
    if (!ton && e.art() == '"') return e.text(z, max) || z[0];
    if (ton && e["url"]) return e["url"].text(z, max);
  }
  return scheitere(wer, 1);
}

// ---------------------------------------------------------------- Hören
static const char kGrenze[] = "----tafflynos7c1f0a93";
bool Sprache::hoere(const int16_t* t, size_t n, unsigned hz, char* text, size_t max) {
  return nacheinander(0, wahl.hoeren, [&](const Dienst& d) { return hoereMit(d, t, n, hz, text, max); });
}
bool Sprache::hoereMit(const Dienst& wer, const int16_t* d, size_t n, unsigned hz, char* text, size_t max) {
  lage = Lage::Versteht;
  *text = 0;
  if (!wer.da()) return snprintf(fehler_, sizeof fehler_, "Es ist kein Gehör eingetragen."), lage = Lage::Fehler, false;
  if (!n) return lage = Lage::Ruhe, true;  // nichts aufgenommen, also nichts verstanden
  uint8_t w[44];
  wavKopf(w, n * 2, hz);
  const bool space_ = wer.space();
  char k[800], a[600], e[80], url[256];
  if (wer.gemini()) {
    // Vorn im Puffer steht bald die Antwort, dahinter die Aufnahme als Base64
    static const char kVorn[] = "{\"contents\":[{\"role\":\"user\",\"parts\":[{\"text\":\"Schreib wörtlich auf, was hier auf Deutsch gesagt wird. Nur diese Worte, keine Antwort darauf und keine Erklärung. Ist nichts zu verstehen, schreib nur ein Fragezeichen.\"},{\"inline_data\":{\"mime_type\":\"audio/wav\",\"data\":\"";
    static const char kHinten[] = "\"}}]}],\"generationConfig\":{\"temperature\":0}}";
    if ((n * 2 + 46) / 3 * 4 + 8 > max_) return scheitere("Das Gehör", 1);
    char* q = p_ + 4;
    size_t l = nach64(q, w, 42);  // 42 Byte gehen glatt auf, die letzten zwei des Kopfs kommen mit dem Ton
    uint8_t dazu[3] = {w[42], w[43], n ? reinterpret_cast<const uint8_t*>(d)[0] : static_cast<uint8_t>(0)};
    l += nach64(q + l, dazu, 3);
    l += nach64(q + l, reinterpret_cast<const uint8_t*>(d) + 1, n * 2 - 1);
    kopf(a, 300, wer);
    snprintf(k, sizeof k, "%sContent-Type: application/json\r\n", a);
    snprintf(url, sizeof url, "%s/models/%s:generateContent", wer.url, wer.modell);
    const Http::Teil g[] = {{kVorn, sizeof kVorn - 1}, {q, l}, {kHinten, sizeof kHinten - 1}};
    size_t m;
    const int s = http_.ruf("POST", url, k, g, 3, p_, max_, &m, 40000);
    if (s != 200) return scheitere("Das Gehör", s);
    if (!Json(p_)["candidates"][0]) return scheitere("Das Gehör", 1);
    Json(p_)["candidates"][0]["content"]["parts"][0]["text"].text(text, max);
    size_t z = strlen(text);
    while (z && (text[z - 1] == '\n' || text[z - 1] == ' ')) text[--z] = 0;
    if (!strcmp(text, "?")) *text = 0;
    return true;
  }
  kopf(a, 200, wer);
  snprintf(k, sizeof k, "%sContent-Type: multipart/form-data; boundary=%s\r\n", a, kGrenze);
  if (space_) {
    snprintf(url, sizeof url, "%s/gradio_api/upload", wer.url);
    snprintf(a, sizeof a, "--%s\r\nContent-Disposition: form-data; name=\"files\"; filename=\"satz.wav\"\r\nContent-Type: audio/wav\r\n\r\n", kGrenze);
  } else {
    snprintf(url, sizeof url, "%s/audio/transcriptions", wer.url);
    snprintf(a, sizeof a, "--%s\r\nContent-Disposition: form-data; name=\"model\"\r\n\r\n%s\r\n--%s\r\nContent-Disposition: form-data; name=\"language\"\r\n\r\nde\r\n--%s\r\nContent-Disposition: form-data; name=\"file\"; filename=\"satz.wav\"\r\nContent-Type: audio/wav\r\n\r\n", kGrenze, wer.modell, kGrenze, kGrenze);
  }
  snprintf(e, sizeof e, "\r\n--%s--\r\n", kGrenze);
  const Http::Teil t[] = {{a, strlen(a)}, {w, 44}, {d, n * 2}, {e, strlen(e)}};
  size_t m;
  const int s = http_.ruf("POST", url, k, t, 4, p_, max_, &m, 60000);
  if (s != 200) return scheitere("Das Gehör", s);
  if (!space_) return Json(p_)["text"].text(text, max) || text[0] || scheitere("Das Gehör", 1);
  char datei[300];
  if (!Json(p_)[0].text(datei, sizeof datei)) return scheitere("Das Gehör", 1);
  return space(wer, nullptr, datei, text, max, false);
}

// ---------------------------------------------------------------- Schalten und denken
bool Sprache::haus(const char* frage, char* antwort, size_t max, bool* unverstanden) {
  char url[200], k[320], b[1200];
  snprintf(url, sizeof url, "%s/api/conversation/process", wahl.haus);
  snprintf(k, sizeof k, "Authorization: Bearer %s\r\n", wahl.hausSchluessel);
  size_t n = static_cast<size_t>(snprintf(b, sizeof b, "{\"language\":\"de\",\"text\":"));
  n = jsonText(b, n, sizeof b, frage);
  if (n + 2 > sizeof b) return scheitere("Home Assistant", 1);
  strcpy(b + n, "}");
  const int s = http_.sende(url, k, b, p_, max_, 20000);
  if (s != 200) return scheitere("Home Assistant", s);
  const Json r = Json(p_)["response"];
  r["speech"]["plain"]["speech"].text(antwort, max);
  *unverstanden = r["response_type"].ist("error") && !r["data"]["code"].ist("failed_to_handle");
  geschaltet_ = !r["response_type"].ist("error");
  return r || scheitere("Home Assistant", 1);
}

bool Sprache::modell(const Dienst& d, const char* frage, char* antwort, size_t max) {
  static char b[5000];
  char url[200], k[200];
  Dienst d2 = d;
  if (d.gemini()) strncat(d2.url, "/openai", sizeof d2.url - strlen(d2.url) - 1);  // zum Denken reicht die Schnittstelle von OpenAI
  size_t n = static_cast<size_t>(snprintf(b, sizeof b, "{\"model\":"));
  n = jsonText(b, n, sizeof b, d.modell);
  auto raus = [&](const char* t) { const size_t l = strlen(t); if (n + l < sizeof b) memcpy(b + n, t, l + 1); n += l; };
  auto satz = [&](const char* wer, const char* t) { raus("{\"role\":\""), raus(wer), raus("\",\"content\":"), n = jsonText(b, n, sizeof b, t), raus("}"); };
  static char w[1600];
  snprintf(w, sizeof w, "Du bist %s und wohnst in diesem Haus. %s Antworte auf Deutsch, so wie man spricht, in höchstens zwei kurzen Sätzen. Keine Emojis, keine Listen, keine Sternchen. "
    "Geräte schalten kannst du hier nicht selbst: Behaupte nie, du hättest etwas geschaltet. Weißt du etwas nicht, sag es.", wahl.name[0] ? wahl.name : "ein Hausgeist",
    wesen[0] ? wesen : "Du bist freundlich und hast einen trockenen Humor.");
  raus(",\"max_tokens\":160,\"temperature\":0.8,\"messages\":[");
  satz("system", w);
  for (int i = 0; i < vN_; ++i) raus(","), satz("user", verlauf_[i][0]), raus(","), satz("assistant", verlauf_[i][1]);
  raus(","), satz("user", frage), raus("]}");
  if (n >= sizeof b) return scheitere("Das Sprachmodell", 1);
  snprintf(url, sizeof url, "%s/chat/completions", d2.url);
  kopf(k, sizeof k, d2);
  const int s = http_.sende(url, k, b, p_, max_, 40000);
  if (s != 200) return scheitere("Das Sprachmodell", s);
  static char roh[4000];
  Json(p_)["choices"][0]["message"]["content"].text(roh, sizeof roh);
  // Manche Modelle denken laut
  const char* t = strstr(roh, "</think>");
  t = t ? t + 8 : roh;
  while (*t == ' ' || *t == '\n') ++t;
  size_t m = 0;
  for (; *t && m + 1 < max; ++t) if (*t != '*' && *t != '#') antwort[m++] = *t == '\n' ? ' ' : *t;
  antwort[m] = 0;
  return m || scheitere("Das Sprachmodell", 1);
}

const char* Sprache::googleCode(const char* code) {
  const int s = google.tausche(code, p_, max_);
  if (s == 200) return nullptr;
  scheitere("Google", s);
  lage = Lage::Ruhe;
  return s == 401 ? "Google nimmt die Anmeldung nicht an. Beginne noch einmal bei „Mit Google anmelden“." : fehler_;
}

// Google sagt die Antwort nur vor. Steht sie nicht dabei, hört er selbst hin, dann spricht am Ende doch der eigene Tafflyn
bool Sprache::googleHome(const char* frage, char* antwort, size_t max) {
  constexpr size_t kLang = 16000 * 12;
  if (!ton_) ton_ = new int16_t[kLang];
  size_t n = 0;
  const int s = google.frage(frage, antwort, max, ton_, kLang, &n, p_, max_);
  if (s != 200) return scheitere("Google Home", s);
  if (!antwort[0] && n > 3200 && wahl.hoeren.da()) hoere(ton_, n, 16000, antwort, max);
  if (!antwort[0]) snprintf(antwort, max, "Ich habe es an Google Home weitergegeben.");
  return lage = Lage::Ruhe, true;
}

bool Sprache::antworte(const char* frage, char* antwort, size_t max) {
  lage = Lage::Denkt;
  geschaltet_ = false;
  *antwort = 0;
  bool offen = true;
  // Google bekommt nur, was nach einem Befehl klingt. Ohne Sprachmodell darf er auch Fragen beantworten
  const bool befehl = istBefehl(frage), zuGoogle = mitGoogle() && (befehl || !mitDenken());
  if (mitHaus()) {
    if (!haus(frage, antwort, max, &offen) && !mitDenken() && !zuGoogle) return false;
    if (!offen) return lage = Lage::Ruhe, true;
  }
  if (zuGoogle) {
    lage = Lage::Denkt;
    *antwort = 0;
    if (googleHome(frage, antwort, max)) return geschaltet_ = befehl, true;
    if (befehl || !mitDenken()) return false;  // ein Sprachmodell kann nichts schalten
  }
  if (!mitDenken()) {
    if (!mitHaus()) return snprintf(fehler_, sizeof fehler_, "Weder Home Assistant noch Google Home oder ein Sprachmodell ist eingetragen und eingeschaltet."), lage = Lage::Fehler, false;
    if (!antwort[0]) snprintf(antwort, max, "Das habe ich nicht verstanden.");
    return lage = Lage::Ruhe, true;
  }
  lage = Lage::Denkt;
  if (!nacheinander(1, wahl.denken, [&](const Dienst& d) { return modell(d, frage, antwort, max); })) return false;
  if (vN_ == 2) memcpy(verlauf_[0], verlauf_[1], sizeof verlauf_[0]), vN_ = 1;
  snprintf(verlauf_[vN_][0], sizeof verlauf_[0][0], "%s", frage), snprintf(verlauf_[vN_][1], sizeof verlauf_[0][1], "%s", antwort);
  for (int i = 0; i < 2; ++i) { char* q = verlauf_[vN_][i]; size_t l = strlen(q); if (l == sizeof verlauf_[0][0] - 1) { while (l && (q[l - 1] & 0xC0) == 0x80) --l; if (l && (q[l - 1] & 0x80)) --l; q[l] = 0; } }  // kein halber Umlaut
  ++vN_;
  lage = Lage::Ruhe;
  return true;
}

// ---------------------------------------------------------------- Sprechen
bool Sprache::sprich(const char* text, uint8_t* wav, size_t max, size_t* n) {
  return nacheinander(2, wahl.sprechen, [&](const Dienst& d) { return sprichMit(d, text, wav, max, n); });
}
bool Sprache::sprichMit(const Dienst& d, const char* text, uint8_t* wav, size_t max, size_t* n) {
  lage = Lage::Spricht;
  if (!d.da()) return snprintf(fehler_, sizeof fehler_, "Es ist keine Stimme eingetragen."), lage = Lage::Fehler, false;
  char k[200], url[600];
  kopf(k, sizeof k, d);
  int s;
  if (d.gemini()) {
    static char b[2600];
    char m[80], *stimme;
    snprintf(m, sizeof m, "%s", d.modell);
    if ((stimme = strchr(m, '|'))) *stimme++ = 0;
    size_t l = static_cast<size_t>(snprintf(b, sizeof b, "{\"contents\":[{\"parts\":[{\"text\":"));
    l = jsonText(b, l, sizeof b, text);
    const int r = l < sizeof b ? snprintf(b + l, sizeof b - l, "}]}],\"generationConfig\":{\"responseModalities\":[\"AUDIO\"],\"speechConfig\":{\"voiceConfig\":{\"voice\":\"%s\"}}}}", stimme ? stimme : "Kore") : 0;
    if (r <= 0 || l + static_cast<size_t>(r) >= sizeof b) return scheitere("Die Stimme", 1);
    snprintf(url, sizeof url, "%s/models/%s:generateContent", d.url, m);
    // Vorn bleibt Platz für einen WAV-Kopf: Manche Modelle liefern nur die nackten Werte mit 24 kHz
    char* t = reinterpret_cast<char*>(wav) + 44;
    s = http_.sende(url, k, b, t, max - 44, 60000);
    if (s != 200) return scheitere("Die Stimme", s);
    const char* q = strstr(t, "\"data\"");
    q = q ? strchr(q + 6, '"') : nullptr;
    if (!q) return scheitere("Die Stimme", 1);
    *n = von64(reinterpret_cast<uint8_t*>(t), q + 1);
    if (*n > 4 && !memcmp(t, "RIFF", 4)) memmove(wav, t, *n);
    else wavKopf(wav, *n & ~static_cast<size_t>(1), 24000), *n += 44;
  } else if (d.space()) {
    if (!space(d, text, nullptr, url, sizeof url, true)) return false;
    // Der Schlüssel geht nur an den Space selbst, nie an eine fremde Adresse
    s = http_.hole(url, strncmp(url, d.url, strlen(d.url)) || url[strlen(d.url)] != '/' ? "" : k, reinterpret_cast<char*>(wav), max, n, 60000);
  } else {
    static char b[2600];
    char m[80], *stimme;
    snprintf(m, sizeof m, "%s", d.modell);
    if ((stimme = strchr(m, '|'))) *stimme++ = 0;
    size_t l = static_cast<size_t>(snprintf(b, sizeof b, "{\"response_format\":\"wav\",\"model\":"));
    l = jsonText(b, l, sizeof b, m);
    if (stimme) memcpy(b + l, ",\"voice\":", 10), l = jsonText(b, l + 9, sizeof b, stimme);
    memcpy(b + l, ",\"input\":", 10), l = jsonText(b, l + 9, sizeof b, text);
    if (l + 2 > sizeof b) return scheitere("Die Stimme", 1);
    strcpy(b + l, "}");
    snprintf(url, sizeof url, "%s/audio/speech", d.url);
    char k2[300];
    snprintf(k2, sizeof k2, "Content-Type: application/json\r\n%s", k);
    const Http::Teil t{b, l + 1};
    s = http_.ruf("POST", url, k2, &t, 1, reinterpret_cast<char*>(wav), max, n, 60000);
  }
  if (s != 200) return scheitere("Die Stimme", s);
  if (*n < 100 || memcmp(wav, "RIFF", 4)) return snprintf(fehler_, sizeof fehler_, "Die Stimme liefert kein WAV."), lage = Lage::Fehler, false;
  lage = Lage::Ruhe;
  return true;
}

// ---------------------------------------------------------------- Sonos, im Heimnetz über UPnP
static bool zwischen(const char* t, const char* a, const char* b, char* z, size_t max) {
  *z = 0;
  const char* p = strstr(t, a);
  const char* e = p ? strstr(p += strlen(a), b) : nullptr;
  if (!e || static_cast<size_t>(e - p) >= max) return false;
  memcpy(z, p, static_cast<size_t>(e - p)), z[e - p] = 0;
  return true;
}
bool Sprache::sonosName(const char* ip, char* z, size_t max) {
  char url[80];
  size_t n;
  snprintf(url, sizeof url, "http://%s:1400/xml/device_description.xml", ip);
  return http_.hole(url, "", p_, max_, &n, 5000) == 200 && zwischen(p_, "<roomName>", "</roomName>", z, max);
}
int Sprache::seife(const char* dienst, const char* aktion, const char* innen) {
  static char b[7000];
  char url[100], k[240];
  snprintf(url, sizeof url, "http://%s:1400/MediaRenderer/%s/Control", wahl.sonos, dienst);
  snprintf(k, sizeof k, "Content-Type: text/xml; charset=\"utf-8\"\r\nSOAPACTION: \"urn:schemas-upnp-org:service:%s:1#%s\"\r\n", dienst, aktion);
  const int l = snprintf(b, sizeof b, "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://schemas.xmlsoap.org/soap/envelope/\" s:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><s:Body><u:%s xmlns:u=\"urn:schemas-upnp-org:service:%s:1\"><InstanceID>0</InstanceID>%s</u:%s></s:Body></s:Envelope>", aktion, dienst, innen, aktion);
  if (l < 0 || l >= static_cast<int>(sizeof b)) return 0;
  const Http::Teil t{b, static_cast<size_t>(l)};
  size_t n;
  return http_.ruf("POST", url, k, &t, 1, p_, max_, &n, 6000);
}
bool Sprache::sonosSpiele(const char* url, unsigned dauer) {
  if (!wahl.sonos[0]) return snprintf(fehler_, sizeof fehler_, "Es ist kein Lautsprecher eingetragen."), lage = Lage::Fehler, false;
  lage = Lage::Spricht;
  // Merken, was gerade läuft. Die Texte bleiben so verschlüsselt, wie sie kommen, und gehen genauso zurück
  static char alt[1200], beschreibung[4000], b[5600];
  char titel[8] = "", stelle[16] = "", lage_[24] = "", laut[8] = "";
  int s = seife("AVTransport", "GetTransportInfo", "");
  if (s != 200) return s ? (snprintf(fehler_, sizeof fehler_, "Der Sonos lehnt ab. In der Sonos-App muss UPnP erlaubt sein."), lage = Lage::Fehler, false) : scheitere("Der Sonos", 0);
  zwischen(p_, "<CurrentTransportState>", "<", lage_, sizeof lage_);
  const bool lief = !strcmp(lage_, "PLAYING") || !strcmp(lage_, "TRANSITIONING");
  if (seife("AVTransport", "GetMediaInfo", "") == 200) zwischen(p_, "<CurrentURI>", "</CurrentURI>", alt, sizeof alt), zwischen(p_, "<CurrentURIMetaData>", "</CurrentURIMetaData>", beschreibung, sizeof beschreibung);
  if (seife("AVTransport", "GetPositionInfo", "") == 200) zwischen(p_, "<Track>", "<", titel, sizeof titel), zwischen(p_, "<RelTime>", "<", stelle, sizeof stelle);
  if (wahl.laut && seife("RenderingControl", "GetVolume", "<Channel>Master</Channel>") == 200) zwischen(p_, "<CurrentVolume>", "<", laut, sizeof laut);
  auto lauter = [&](const char* v) { snprintf(b, sizeof b, "<Channel>Master</Channel><DesiredVolume>%s</DesiredVolume>", v); seife("RenderingControl", "SetVolume", b); };
  char v[8];
  snprintf(v, sizeof v, "%u", wahl.laut);
  snprintf(b, sizeof b, "<CurrentURI>%s</CurrentURI><CurrentURIMetaData></CurrentURIMetaData>", url);
  s = seife("AVTransport", "SetAVTransportURI", b);
  if (s == 200 && laut[0]) lauter(v);
  if (s == 200) s = seife("AVTransport", "Play", "<Speed>1</Speed>");
  if (s == 200) {
    const unsigned long ab = plattform::ms();
    plattform::warte(dauer < 1000 ? dauer : 1000);
    while (plattform::ms() - ab < dauer + 8000) {
      if (seife("AVTransport", "GetTransportInfo", "") == 200 && zwischen(p_, "<CurrentTransportState>", "<", lage_, sizeof lage_) && strcmp(lage_, "PLAYING") && strcmp(lage_, "TRANSITIONING")) break;
      plattform::warte(400);
    }
  }
  if (laut[0]) lauter(laut);
  if (alt[0]) {
    snprintf(b, sizeof b, "<CurrentURI>%s</CurrentURI><CurrentURIMetaData>%s</CurrentURIMetaData>", alt, beschreibung);
    seife("AVTransport", "SetAVTransportURI", b);
    if (!strncmp(alt, "x-rincon-queue:", 15) && titel[0] && strcmp(titel, "0")) {  // Warteschlange: zurück zum Titel und zur Stelle
      snprintf(b, sizeof b, "<Unit>TRACK_NR</Unit><Target>%s</Target>", titel), seife("AVTransport", "Seek", b);
      if (stelle[0] >= '0' && stelle[0] <= '9') snprintf(b, sizeof b, "<Unit>REL_TIME</Unit><Target>%s</Target>", stelle), seife("AVTransport", "Seek", b);
    }
    if (lief) seife("AVTransport", "Play", "<Speed>1</Speed>");
  }
  if (s != 200) return scheitere("Der Sonos", s);
  lage = Lage::Ruhe;
  return true;
}
