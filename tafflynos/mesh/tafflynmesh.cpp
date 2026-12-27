// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "tafflynmesh.h"

#include <MyMesh.h>
#include <LittleFS.h>
#include <target.h>

// ---------------------------------------------------------------- Arduino-Ersatz
Protokoll Serial;
Speicher LittleFS;
size_t Protokoll::write(uint8_t b) {
  static char z[160];
  static size_t n = 0;
  if (b != '\n' && b != '\r') z[n++] = static_cast<char>(b);
  if (n && (b == '\n' || n == sizeof z - 1)) z[n] = 0, n = 0, plattform::protokoll(z);
  return 1;
}
long random(long bis) { uint32_t v; plattform::zufall(reinterpret_cast<uint8_t*>(&v), 4); return bis > 0 ? static_cast<long>(v % static_cast<uint32_t>(bis)) : 0; }
long random(long von, long bis) { return bis > von ? von + random(bis - von) : von; }
void randomSeed(unsigned long) {}
char* ltoa(long v, char* z, int b) { snprintf(z, 24, b == 16 ? "%lx" : "%ld", v); return z; }
char* itoa(int v, char* z, int b) { return ltoa(v, z, b); }

void LocationProvider::sendSentence(const char*) {}  // kein GPS

namespace fs {
File::File(const char* p, char art) {
  const bool schreibt = art != 'r';
  if (strlen(p) >= sizeof(Inhalt::pfad) || (!schreibt && !ablage::da(p))) return;
  i_ = new Inhalt{};
  strcpy(i_->pfad, p);
  i_->nutzer = 1;
  i_->schreibt = schreibt;
  if (art != 'w') {
    static uint8_t* puffer = new uint8_t[kMax];
    i_->n = ablage::lies(p, puffer, kMax);
    i_->d = new uint8_t[i_->max = i_->n + 1];
    memcpy(i_->d, puffer, i_->n);
  } else {
    i_->d = new uint8_t[i_->max = 512];
  }
}
size_t File::write(const uint8_t* d, size_t n) {
  if (!i_ || !i_->schreibt) return 0;
  if (i_->n + n > kMax) { i_->kaputt = true; return 0; }  // lieber die alte Datei behalten als eine halbe schreiben
  if (i_->n + n > i_->max) {
    uint8_t* neu = new uint8_t[i_->max = (i_->n + n) * 2];
    memcpy(neu, i_->d, i_->n);
    delete[] i_->d;
    i_->d = neu;
  }
  memcpy(i_->d + i_->n, d, n);
  i_->n += n;
  return n;
}
size_t File::read(uint8_t* z, size_t n) {
  if (!i_) return 0;
  const size_t r = i_->n - i_->stelle;
  if (n > r) n = r;
  memcpy(z, i_->d + i_->stelle, n);
  i_->stelle += n;
  return n;
}
}  // namespace fs

// ---------------------------------------------------------------- „Board“
class Uhr : public mesh::RTCClock {
  uint32_t versatz_ = 0;  // nur bis zur ersten echten Zeit
 public:
  uint32_t getCurrentTime() override { const uint32_t t = plattform::uhrzeit(); return t ? t : 1766700000u + versatz_ + static_cast<uint32_t>(millis() / 1000); }
  void setCurrentTime(uint32_t t) override { versatz_ = t - 1766700000u - static_cast<uint32_t>(millis() / 1000); }
};
class Zufall : public mesh::RNG {
 public:
  void random(uint8_t* z, size_t n) override { plattform::zufall(z, n); }
};
static Uhr s_uhr;
static Zufall s_zufall;
static ArduinoMillis s_ms;
TafflynBoard board;
ModemFunk radio_driver;
SensorManager sensors;
mesh::RTCClock& rtc_clock = s_uhr;
float TafflynBoard::getMCUTemperature() { return plattform::grad(); }
void TafflynBoard::reboot() { plattform::neustart(); }

// ---------------------------------------------------------------- Buchführung
namespace {

struct Nachbar { uint8_t id[6]; char name[32]; uint8_t art, stationen; bool mqtt; int16_t rssi; int8_t snr; int32_t lat, lon; bool ort; uint32_t gehoert; };
struct Zeile { uint32_t wann; uint8_t art, stationen; bool raus, mqtt; int16_t rssi; char von[24]; };  // art: Pakettyp von MeshCore
// Für die Observer: das Paket, wie es aus der Luft kam
struct Gehoert { uint32_t wann; uint8_t d[255], n, art, inhalt, hash[MAX_HASH_SIZE]; bool direkt; float snr; int16_t rssi, guete; uint16_t dauer; };
// Wer hört wen: b hat gehört, was a gesendet hat. Kennungen so lang, wie sie im Weg eines Pakets stehen (g), g = 0 heißt „ich“
struct Strecke { uint8_t a[4], b[4], ga, gb; uint32_t wann; uint16_t mal; bool mqtt; };
struct Stunde { uint16_t rein, raus, hin, her, promille; int8_t rauschen; };
struct Verlauf { uint16_t stunde[24]; int16_t rssi[24]; int8_t snr[24]; uint8_t n; };  // n: so oft gemessen, höchstens 24
constexpr int kStrecken = 160;
constexpr int kNachbarn = 64, kZeilen = 24, kGehoert = 64;

class Tafflynmesh : public MyMesh {
 public:
  using MyMesh::MyMesh;
  Nachbar nb[kNachbarn];
  int nbN = 0;
  Zeile zl[kZeilen];
  uint32_t zlNr = 0, heute = 0, tag = 0, luftMs[60] = {};
  uint8_t minute = 0;
  uint32_t minuteAb = 0;
  uint8_t ereignis = 0;
  Zeile letzte = {};
  Verlauf vl[kNachbarn] = {};
  Stunde st[24] = {};
  uint32_t stNr = 0, arten[16] = {};
  Strecke sk[kStrecken] = {};
  int skN = 0;
  Gehoert gh[kGehoert];
  uint32_t ghNr = 0;

  uint32_t sekunden() const { return static_cast<uint32_t>(millis() / 1000); }
  uint32_t promille() const { uint32_t s = 0; for (uint32_t v : luftMs) s += v; return s / 3600; }
  int frisch() const { int n = 0; for (int i = 0; i < nbN; ++i) n += sekunden() - nb[i].gehoert < 86400; return n; }
  void minutenTakt() {
    while (sekunden() - minuteAb >= 60) minuteAb += 60, luftMs[minute = static_cast<uint8_t>((minute + 1) % 60)] = 0;
    const uint32_t t = rtc_clock.getCurrentTime() / 86400;
    if (t != tag) tag = t, heute = 0;
    Stunde& s = st[stNr % 24];
    s.promille = static_cast<uint16_t>(promille()), s.rauschen = static_cast<int8_t>(radio_driver.getNoiseFloor());
    if (sekunden() / 3600 != stNr) {
      stNr = sekunden() / 3600;
      st[stNr % 24] = {};
      for (Verlauf& v : vl) v.stunde[stNr % 24] = 0;
    }
  }

 protected:
  Zeile& neu(const mesh::Packet* p, bool raus) {
    Zeile& z = zl[zlNr++ % kZeilen];
    z = {};
    z.wann = sekunden(), z.art = p->getPayloadType(), z.stationen = p->getPathHashCount(), z.raus = raus;
    z.rssi = static_cast<int16_t>(radio_driver.getLastRSSI());
    z.mqtt = !raus && radio_driver.ueberZweites();
    return z;
  }
  void strecke(const uint8_t* a, uint8_t ga, const uint8_t* b, uint8_t gb, bool mqtt) {
    int i = 0;
    while (i < skN && (sk[i].ga != ga || sk[i].gb != gb || memcmp(sk[i].a, a, ga) || memcmp(sk[i].b, b, gb))) ++i;
    if (i == skN) {
      if (skN < kStrecken) ++skN;
      else { i = 0; for (int k = 1; k < skN; ++k) if (sk[k].wann < sk[i].wann) i = k; }
      sk[i] = {};
      memcpy(sk[i].a, a, ga), memcpy(sk[i].b, b, gb);
      sk[i].ga = ga, sk[i].gb = gb;
    }
    sk[i].wann = sekunden(), sk[i].mqtt = mqtt;
    if (sk[i].mal < 65535) ++sk[i].mal;
  }
  // Der Weg eines Pakets erzählt, wer wen gehört hat
  void wege(const mesh::Packet* p) {
    if (!p->isRouteFlood()) return;
    const uint8_t g = p->getPathHashSize(), n = p->getPathHashCount();
    const uint8_t* vor = p->getPayloadType() == PAYLOAD_TYPE_ADVERT && p->payload_len >= PUB_KEY_SIZE ? p->payload : nullptr;
    uint8_t gv = vor ? 4 : 0;
    if (g > 4) return;
    for (int i = 0; i < n; ++i) {
      const uint8_t* h = p->path + i * g;
      if (vor) strecke(vor, gv, h, g, false);
      vor = h, gv = g;
    }
    if (vor) strecke(vor, gv, self_id.pub_key, 0, radio_driver.ueberZweites());
  }
  void logRx(mesh::Packet* p, int len, float score) override {
    ++arten[p->getPayloadType() & 15];
    ++(radio_driver.ueberZweites() ? st[stNr % 24].her : st[stNr % 24].rein);
    wege(p);
    MyMesh::logRx(p, len, score);
    neu(p, false);
    if (radio_driver.ueberZweites()) return;  // Observer melden nur, was wirklich in der Luft war
    Gehoert& g = gh[ghNr++ % kGehoert];
    g.wann = plattform::uhrzeit();
    g.n = p->writeTo(g.d);
    g.art = p->getPayloadType(), g.inhalt = static_cast<uint8_t>(p->payload_len), g.direkt = p->isRouteDirect();
    p->calculatePacketHash(g.hash);
    g.snr = radio_driver.getLastSNR(), g.rssi = static_cast<int16_t>(radio_driver.getLastRSSI()), g.guete = static_cast<int16_t>(score * 1000);
    g.dauer = static_cast<uint16_t>(radio_driver.getEstAirtimeFor(len));
  }
  void logTx(mesh::Packet* p, int len) override {
    MyMesh::logTx(p, len);
    const bool eigen = p->isRouteFlood() && !p->getPathHashCount();
    Zeile& z = neu(p, true);
    luftMs[minute] += radio_driver.getEstAirtimeFor(len);
    ++st[stNr % 24].raus;
    if (!eigen) ++heute, ereignis = 2, letzte = z;
  }
  void onAdvertRecv(mesh::Packet* p, const mesh::Identity& id, uint32_t ts, const uint8_t* app, size_t n) override {
    MyMesh::onAdvertRecv(p, id, ts, app, n);
    AdvertDataParser a(app, static_cast<uint8_t>(n));
    if (!a.isValid()) return;
    int i = 0;
    while (i < nbN && memcmp(nb[i].id, id.pub_key, 6)) ++i;
    const bool frisch = i == nbN;
    if (frisch) {
      if (nbN < kNachbarn) ++nbN;
      else { i = 0; for (int k = 1; k < nbN; ++k) if (nb[k].gehoert < nb[i].gehoert) i = k; }  // der am längsten Stille weicht
      nb[i] = {}, vl[i] = {};
      memcpy(nb[i].id, id.pub_key, 6);
    }
    Nachbar& q = nb[i];
    if (a.hasName()) snprintf(q.name, sizeof q.name, "%s", a.getName());
    q.art = a.getType(), q.stationen = p->getPathHashCount(), q.gehoert = sekunden();
    q.rssi = static_cast<int16_t>(radio_driver.getLastRSSI()), q.snr = static_cast<int8_t>(p->getSNR());
    q.mqtt = radio_driver.ueberZweites();
    if ((q.ort = a.hasLatLon())) q.lat = a.getIntLat(), q.lon = a.getIntLon();
    Verlauf& v = vl[i];
    ++v.stunde[stNr % 24];
    if (!q.stationen && !q.mqtt) {  // nur was ich selbst höre, sagt etwas über die Funkstrecke
      if (v.n == 24) memmove(v.rssi, v.rssi + 1, 23 * sizeof v.rssi[0]), memmove(v.snr, v.snr + 1, 23), v.n = 23;
      v.rssi[v.n] = q.rssi, v.snr[v.n++] = q.snr;
    }
    Zeile& z = zl[(zlNr - 1) % kZeilen];
    snprintf(z.von, sizeof z.von, "%s", q.name);
    if (frisch) ereignis = 3, letzte = z;
  }
};

SimpleMeshTables s_tabellen;
Tafflynmesh* s_m = nullptr;
char s_token[33];
uint32_t s_anzeige = 0, s_ereignisAb = 0;

struct Text {
  char* z; size_t max, n = 0; bool gut = true;
  void f(const char* fmt, ...) __attribute__((format(printf, 2, 3))) {
    va_list a; va_start(a, fmt);
    const int k = vsnprintf(z + n, max - n, fmt, a);
    va_end(a);
    if (k < 0 || static_cast<size_t>(k) >= max - n) gut = false, z[n] = 0; else n += static_cast<size_t>(k);
  }
  void zeit(uint32_t u) {  // wie in Python: 2026-12-26T14:05:09+00:00
    const DateTime d(u);
    f("%04d-%02d-%02dT%02d:%02d:%02d+00:00", d.year(), d.month(), d.day(), d.hour(), d.minute(), d.second());
  }
  void hex(const uint8_t* d, size_t l) { for (; l; --l) f("%02X", *d++); }
  void base64(const char* s) {  // Fassung für Adressen, ohne Auffüllen
    static const char z64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    uint32_t v = 0;
    int bits = 0;
    for (; *s; ++s) for (v = v << 8 | static_cast<uint8_t>(*s), bits += 8; bits >= 6; bits -= 6) f("%c", z64[v >> (bits - 6) & 63]);
    if (bits) f("%c", z64[v << (6 - bits) & 63]);
  }
  void wort(const char* s) {  // Namen kommen von Fremden über Funk
    f("\"");
    for (; *s; ++s) { const uint8_t c = static_cast<uint8_t>(*s); if (c < 32 || c == '"' || c == '\\' || c == '<' || c == 127) f("\\u%04x", c); else f("%c", c); }
    f("\"");
  }
};

}  // namespace

namespace tafflynmesh {

void starte(Leitung* l, const char* token) {
  snprintf(s_token, sizeof s_token, "%s", token);
  radio_driver.anschliessen(l, s_token);
  s_m = new Tafflynmesh(board, radio_driver, s_ms, s_zufall, rtc_clock, s_tabellen);
  IdentityStore store(LittleFS, "/mesh");
  if (!store.load("_main", s_m->self_id)) {
    do s_m->self_id = mesh::LocalIdentity(&s_zufall); while (s_m->self_id.pub_key[0] == 0x00 || s_m->self_id.pub_key[0] == 0xFF);
    store.save("_main", s_m->self_id);
  }
  const bool erster = !ablage::da("/prefs.json");
  s_m->begin(&LittleFS);
  if (erster) {
    // MeshCore bringt US-Werte und das Passwort „password“ mit. Hier gelten die Werte des europäischen MeshCore-Netzes:
    // 869,618 MHz liegt im Band 869,4 bis 869,65 MHz, dort ist höchstens 10 % Sendezeit erlaubt
    NodePrefs& p = *s_m->getNodePrefs();
    p.freq = 869.618f, p.bw = 62.5f, p.sf = 8, p.cr = 8, p.tx_power_dbm = 14;
    p.airtime_factor = 9;
    p.cad_enabled = 1;
    static const char z[] = "abcdefghkmnpqrstuvwxyz23456789";
    for (int i = 0; i < 12; ++i) p.password[i] = z[random(sizeof z - 1)];
    p.password[12] = 0;
    strcpy(p.node_name, "TafflynMesh");
    s_m->savePrefs();
    radio_driver.setParams(p.freq, p.bw, p.sf, p.cr);
    radio_driver.setTxPower(p.tx_power_dbm);
  }
  s_m->tag = rtc_clock.getCurrentTime() / 86400;
  radio_driver.name(s_m->getNodeName());
}

void takt() {
  if (!s_m) return;
  s_m->loop();  // ruft auch radio_driver.loop()
  s_m->minutenTakt();
  const uint32_t ms = static_cast<uint32_t>(millis());
  if (!radio_driver.bereit() || !radio_driver.kannAnzeige()) { s_anzeige = 0; return; }
  if (!s_anzeige || static_cast<int32_t>(ms - s_anzeige) > 15000) {
    s_anzeige = ms | 1;  // kann 1 ms voraus sein, darum mit Vorzeichen
    const uint32_t n = static_cast<uint32_t>(s_m->frisch()), h = s_m->heute, p = s_m->promille();
    uint8_t b[40] = {1, uint8_t(n), uint8_t(n >> 8), uint8_t(h), uint8_t(h >> 8), uint8_t(h >> 16), uint8_t(h >> 24), uint8_t(p), uint8_t(p >> 8)};
    const size_t l = strnlen(s_m->getNodeName(), 24);
    memcpy(b + 9, s_m->getNodeName(), l);
    radio_driver.anzeige(b, static_cast<int>(9 + l));
  }
  if (s_m->ereignis && ms - s_ereignisAb > 1000) {
    s_ereignisAb = ms;
    const Zeile& z = s_m->letzte;
    uint8_t b[40] = {2, s_m->ereignis, z.stationen, uint8_t(z.rssi), uint8_t(z.rssi >> 8)};
    const size_t l = strlen(z.von);
    memcpy(b + 5, z.von, l);
    radio_driver.anzeige(b, static_cast<int>(6 + l));
    s_m->ereignis = 0;
  }
}

void befehl(const char* zeile, char* antwort) {
  char b[180];
  snprintf(b, sizeof b, "%s", zeile);
  antwort[0] = 0;
  if (!s_m) return;
  s_m->handleCommand(0, b, antwort);
  radio_driver.name(s_m->getNodeName());
  s_anzeige = 0;
}

void neuesModem(Leitung* l, const char* token) {
  snprintf(s_token, sizeof s_token, "%s", token);
  radio_driver.anschliessen(l, s_token);
}
void zweites(Zweitmodem* z) { radio_driver.zweites(z); }
const char* name() { return s_m ? s_m->getNodeName() : ""; }
void drehe(uint8_t v) { radio_driver.drehe(v & 3); }
size_t schirm(uint8_t* z, size_t max) {
  radio_driver.holeSchirm();
  const ModemFunk::Schirm& s = radio_driver.schirm();
  const size_t n = static_cast<size_t>((s.w + 7) / 8 * s.h);
  if (!s.mal || !radio_driver.bereit() || n + 5 > max) return 0;
  z[0] = static_cast<uint8_t>(s.w), z[1] = static_cast<uint8_t>(s.w >> 8), z[2] = static_cast<uint8_t>(s.h), z[3] = static_cast<uint8_t>(s.h >> 8), z[4] = s.art;
  memcpy(z + 5, s.d, n);
  return n + 5;
}

size_t statistik(char* ziel, size_t max) {
  Text t{ziel, max};
  if (!s_m) return 0;
  const Tafflynmesh& m = *s_m;
  auto kennung = [&](const uint8_t* d, uint8_t g) { t.f("\""); t.hex(d, g); t.f("\""); };
  const uint32_t n = m.stNr < 23 ? m.stNr + 1 : 24;
  t.f("{\"minute\":%lu,\"stunden\":[", static_cast<unsigned long>(m.sekunden() / 60 % 60));  // die letzte Stunde läuft noch
  for (uint32_t i = 0; i < n; ++i) {
    const Stunde& s = m.st[(m.stNr + 1 - n + i) % 24];
    t.f("%s[%u,%u,%u,%u,%d]", i ? "," : "", s.rein, s.raus, s.her, s.promille, s.rauschen);
  }
  t.f("],\"arten\":[");
  for (int i = 0; i < 16; ++i) t.f("%s%lu", i ? "," : "", static_cast<unsigned long>(m.arten[i]));
  t.f("],\"strecken\":[");
  for (int i = 0; i < m.skN; ++i) {
    const Strecke& s = m.sk[i];
    t.f("%s[", i ? "," : "");
    kennung(s.a, s.ga), t.f(","), kennung(s.b, s.gb);
    t.f(",%u,%lu,%d]", s.mal, static_cast<unsigned long>(m.sekunden() - s.wann), s.mqtt);
  }
  t.f("],\"verlauf\":{");
  for (int i = 0; i < m.nbN; ++i) {
    const Verlauf& v = m.vl[i];
    t.f("%s", i ? "," : "");
    kennung(m.nb[i].id, 6);
    t.f(":{\"stunden\":[");
    for (uint32_t k = 0; k < n; ++k) t.f("%s%u", k ? "," : "", v.stunde[(m.stNr + 1 - n + k) % 24]);
    t.f("],\"rssi\":[");
    for (int k = 0; k < v.n; ++k) t.f("%s%d", k ? "," : "", v.rssi[k]);
    t.f("],\"snr\":[");
    for (int k = 0; k < v.n; ++k) t.f("%s%d", k ? "," : "", v.snr[k]);
    t.f("]}");
  }
  t.f("}}");
  return t.gut ? t.n : 0;
}

size_t json(char* ziel, size_t max) {
  Text t{ziel, max};
  if (!s_m) return 0;
  const NodePrefs& p = *s_m->getNodePrefs();
  char id[65];
  mesh::Utils::toHex(id, s_m->self_id.pub_key, PUB_KEY_SIZE);
  t.f("{\"modem\":\"%s\",\"modemversion\":", radio_driver.bereit() ? "bereit" : radio_driver.gelehnt() ? "token" : "weg");
  t.wort(radio_driver.version());
  t.f(",\"anzeige\":%s", radio_driver.kannAnzeige() ? "true" : "false");
  t.f(",\"meshcore\":\"%s\",\"id\":\"%s\",\"name\":", s_m->getFirmwareVer(), id);
  t.wort(s_m->getNodeName());
  t.f(",\"khz\":%ld,\"bandbreite\":%ld,\"sf\":%u,\"cr\":%u,\"dbm\":%d,\"weitergeben\":%s,\"heute\":%lu,\"promille\":%lu,\"rauschen\":%d,\"empfangen\":%lu,\"gesendet\":%lu,\"akku\":%u,\"grad\":%d,\"seit\":%lu,\"nachbarn\":[",
      lroundf(p.freq * 1000), lroundf(p.bw * 1000), p.sf, p.cr, p.tx_power_dbm, p.disable_fwd ? "false" : "true", static_cast<unsigned long>(s_m->heute), static_cast<unsigned long>(s_m->promille()),
      radio_driver.getNoiseFloor(), static_cast<unsigned long>(radio_driver.getPacketsRecv()), static_cast<unsigned long>(radio_driver.getPacketsSent()), radio_driver.akkuMv(), static_cast<int>(plattform::grad()), static_cast<unsigned long>(s_m->sekunden()));
  for (int i = 0; i < s_m->nbN; ++i) {
    const Nachbar& q = s_m->nb[i];
    mesh::Utils::toHex(id, q.id, 6);
    t.f("%s{\"id\":\"%s\",\"name\":", i ? "," : "", id);
    t.wort(q.name);
    t.f(",\"art\":%u,\"stationen\":%u,\"rssi\":%d,\"snr\":%d,\"mqtt\":%s,\"her\":%lu", q.art, q.stationen, q.rssi, q.snr, q.mqtt ? "true" : "false", static_cast<unsigned long>(s_m->sekunden() - q.gehoert));
    if (q.ort) t.f(",\"lat\":%ld,\"lon\":%ld", static_cast<long>(q.lat), static_cast<long>(q.lon));
    t.f("}");
  }
  t.f("],\"passwort\":");
  t.wort(p.password);
  t.f(",\"verkehr\":[");
  const uint32_t n = s_m->zlNr < kZeilen ? s_m->zlNr : kZeilen;
  for (uint32_t i = 0; i < n; ++i) {
    const Zeile& z = s_m->zl[(s_m->zlNr - 1 - i) % kZeilen];
    t.f("%s{\"art\":%u,\"raus\":%s,\"stationen\":%u,\"rssi\":%d,\"mqtt\":%s,\"her\":%lu,\"von\":", i ? "," : "", z.art, z.raus ? "true" : "false", z.stationen, z.rssi, z.mqtt ? "true" : "false", static_cast<unsigned long>(s_m->sekunden() - z.wann));
    t.wort(z.von);
    t.f("}");
  }
  t.f("]}");
  return t.gut ? t.n : 0;
}

// ---------------------------------------------------------------- Observer: Format von MeshCoreToMQTT, wie es openHop schickt
unsigned long ms() { return millis(); }
uint32_t sendedauer(int n) { return radio_driver.getEstAirtimeFor(n); }
uint32_t pakete() { return s_m ? s_m->ghNr : 0; }
const char* kennung() {
  static char k[65];
  if (s_m) mesh::Utils::toHex(k, s_m->self_id.pub_key, PUB_KEY_SIZE);
  return k;
}
const char* kurz() {
  static char k[9];
  snprintf(k, sizeof k, "%.8s", kennung());
  return k;
}

size_t paketMelden(uint32_t nr, char* ziel, size_t max) {
  if (!s_m || s_m->ghNr - nr > kGehoert || nr == s_m->ghNr) return 0;
  const Gehoert& g = s_m->gh[nr % kGehoert];
  if (!g.wann) return 0;  // gehört, bevor die Uhr stand
  const DateTime d(g.wann);
  Text t{ziel, max};
  t.f("{\"origin\":");
  t.wort(s_m->getNodeName());
  t.f(",\"origin_id\":\"%s\",\"timestamp\":\"", kennung());
  t.zeit(g.wann);
  t.f("\",\"type\":\"PACKET\",\"direction\":\"rx\",\"time\":\"%02d:%02d:%02d\",\"date\":\"%d/%d/%d\",\"len\":\"%u\",\"packet_type\":\"%u\",\"route\":\"%s\",\"payload_len\":\"%u\",\"raw\":\"",
      d.hour(), d.minute(), d.second(), d.day(), d.month(), d.year(), g.n, g.art, g.direkt ? "D" : "F", g.inhalt);
  t.hex(g.d, g.n);
  t.f("\",\"SNR\":\"%.2f\",\"RSSI\":\"%d\",\"score\":\"%d\",\"duration\":\"%u\",\"hash\":\"", static_cast<double>(g.snr), g.rssi, g.guete, g.dauer);
  t.hex(g.hash, sizeof g.hash);
  t.f("\"}");
  return t.gut ? t.n : 0;
}

// Den Standort nennen wir bewusst nicht
size_t zustandMelden(char* ziel, size_t max, bool da) {
  if (!s_m) return 0;
  const NodePrefs& p = *s_m->getNodePrefs();
  Text t{ziel, max};
  t.f("{\"status\":\"%s\",\"timestamp\":\"", da ? "online" : "offline");
  t.zeit(rtc_clock.getCurrentTime());
  t.f("\",\"origin\":");
  t.wort(s_m->getNodeName());
  t.f(",\"origin_id\":\"%s\",\"model\":\"TafflynMesh\",\"firmware_version\":\"%s\",\"radio\":\"%.3f,%.1f,%u,%u\",\"client_version\":\"tafflynmesh/%s\",\"repeat\":\"%s\"",
      kennung(), s_m->getFirmwareVer(), static_cast<double>(p.freq), static_cast<double>(p.bw), p.sf, p.cr, s_m->getFirmwareVer(), p.disable_fwd ? "off" : "on");
  if (da) t.f(",\"stats\":{\"uptime_secs\":%lu,\"packets_sent\":%lu,\"packets_received\":%lu,\"errors\":%lu,\"queue_len\":0,\"noise_floor\":%d}", static_cast<unsigned long>(s_m->sekunden()),
      static_cast<unsigned long>(radio_driver.getPacketsSent()), static_cast<unsigned long>(radio_driver.getPacketsRecv()), static_cast<unsigned long>(radio_driver.getPacketsRecvErrors()), radio_driver.getNoiseFloor());
  t.f("}");
  return t.gut ? t.n : 0;
}

bool unterschrift(const char* fuer, char* ziel, size_t max) {
  const uint32_t jetzt = plattform::uhrzeit();
  if (!s_m || !jetzt) return false;
  char inhalt[260];
  Text i{inhalt, sizeof inhalt};
  i.f("{\"publicKey\":\"%s\",\"aud\":", kennung());
  i.wort(fuer);
  i.f(",\"iat\":%lu,\"exp\":%lu,\"email\":\"\",\"owner\":\"\"}", static_cast<unsigned long>(jetzt), static_cast<unsigned long>(jetzt + 3600));
  Text t{ziel, max};
  t.base64("{\"alg\":\"Ed25519\",\"typ\":\"JWT\"}");
  t.f(".");
  t.base64(inhalt);
  if (!i.gut || !t.gut) return false;
  uint8_t u[SIGNATURE_SIZE];
  s_m->self_id.sign(u, reinterpret_cast<const uint8_t*>(ziel), static_cast<int>(t.n));
  t.f(".");
  for (const uint8_t b : u) t.f("%02x", b);
  return t.gut;
}

}  // namespace tafflynmesh
