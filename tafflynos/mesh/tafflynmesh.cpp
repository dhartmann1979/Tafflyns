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
#ifndef __NEWLIB__
char* itoa(int v, char* z, int b) { return ltoa(v, z, b); }
#endif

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
Funktreiber radio_driver;
SensorManager sensors;
mesh::RTCClock& rtc_clock = s_uhr;
float TafflynBoard::getMCUTemperature() { return plattform::grad(); }
void TafflynBoard::reboot() { plattform::neustart(); }

// ---------------------------------------------------------------- Buchführung
namespace {

struct Nachbar { uint8_t id[6]; char name[32]; uint8_t art, stationen; bool mqtt; int16_t rssi; int8_t snr; int32_t lat, lon; bool ort; uint32_t gehoert;
  // Direkt gehört, ohne Station dazwischen: wann zuletzt, wie gut, und wie gut die andere Seite mich hört (127 = weiß ich nicht)
  bool nah; uint32_t nahAb; int16_t nahRssi; int8_t nahSnr, hinSnr; uint32_t mal; };
struct Zeile { uint32_t wann; uint8_t art, stationen; bool raus, mqtt; int16_t rssi; char von[24]; };  // art: Pakettyp von MeshCore
// Für die Observer: das Paket, wie es aus der Luft kam
struct Gehoert { uint32_t wann; uint8_t d[255], n, art, inhalt, hash[MAX_HASH_SIZE]; bool direkt; float snr; int16_t rssi, guete; uint16_t dauer; };
// Wer hört wen: b hat gehört, was a gesendet hat. Kennungen so lang, wie sie im Weg eines Pakets stehen (g), g = 0 heißt „ich“
// fehl: so viele Pings gingen darauf zuletzt verloren, jede Stunde einer weniger. Liegt, wo vorher ein Füllbyte war, die gemerkte Datei bleibt also lesbar
struct Strecke { uint8_t a[4], b[4], ga, gb; uint32_t wann; uint16_t mal; bool mqtt; int16_t rssi; int8_t snr; uint8_t fehl; };
static_assert(sizeof(Strecke) == 24, "sonst vergisst ein Update alle Stationen");
constexpr uint8_t kFehl = 6;
#ifdef ESP_PLATFORM
constexpr uint32_t kSichern = 3600;  // Sekunden. Der eingebaute Flash verschleißt, eine Speicherkarte weniger
#else
constexpr uint32_t kSichern = 300;
#endif
struct Stunde { uint16_t rein, raus, hin, her, promille; int8_t rauschen; };
struct Verlauf { uint16_t stunde[24]; int16_t rssi[24]; int8_t snr[24]; uint8_t n; };  // n: so oft gemessen, höchstens 24
constexpr int kStrecken = 500;
constexpr int kNachbarn = 400, kZeilen = 24, kGehoert = 64, kPings = 120, kSprung = 15;
// So kam das letzte Hallo einer Station her: die Stationen dazwischen ab ihr, je ein Byte ihrer Kennung
struct Weg { uint8_t id[6], n, h[kSprung]; uint32_t wann; };
// snr: was jede Station auf dem Weg hin und zurück gehört hat, in Vierteln, zuletzt ich. ms 0 = keine Antwort
struct Pingzeile { uint8_t id[6], g, nWeg, weg[2 * kSprung + 1]; int8_t snr[2 * kSprung + 2]; uint8_t ueber;  // 0 direkt, 1 gelernt, 2 berechnet
  uint32_t wann, ms; int16_t rssi; };

void (*s_mithoerer)(const uint8_t* d, int n) = nullptr;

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
  Weg wg[kNachbarn] = {};
  // Berechnete Routen zu allen Stationen, siehe rechneRouten()
  struct Knoten { uint8_t k[4], g; int16_t nb, vor; uint8_t sprung; float kosten; };
  struct Kante { int16_t a, b; uint8_t richtung, fehl; uint32_t alt; uint16_t mal; int8_t snr; };  // snr 127 = unbekannt
  Weg rt[kNachbarn] = {};
  Knoten kn[2 * kNachbarn + 1] = {};
  Kante ka[kStrecken + kNachbarn] = {};
  int rtN = 0, knN = 0, kaN = 0;
  uint32_t rtAb = 0;
  bool rtDa = false;
  int wgN = 0;
  Pingzeile pz[kPings] = {};
  uint32_t pzNr = 0;
  Pingzeile pg = {};           // der laufende Ping
  uint32_t pgMarke = 0, pgAb = 0, pgFrist = 0, pgNaechster = 0;
  int pgNoch = 0;
  bool anders = false;         // seit dem letzten Sichern
  uint32_t geraeumt = 0, gesichert = 0, gesucht = 0, sucheAb = 0, sucheMarke = 0, bereitAb = 0;
  uint16_t behalten = 30;      // Tage, danach fällt eine stille Station von selbst weg. 0 = nie
  uint16_t antworten = 0;      // auf die letzte Suche

  // Seit dem Start. millis() läuft auf 32-Bit-Kernen nach 49,7 Tagen über: Die Sekunden zählen trotzdem weiter, sonst gälte jede Station als uralt und flöge hinaus
  static uint32_t sekunden() {
    static uint32_t alt = 0, rest = 0, s = 0;
    const uint32_t ms = static_cast<uint32_t>(millis()), d = ms - alt;
    alt = ms, rest += d;
    if (rest >= 1000) s += rest / 1000, rest %= 1000;
    return s;
  }
  uint32_t alter(uint32_t wann) const { return sekunden() - wann; }
  // Wer zu einer kurzen Kennung aus einem Weg gehört. Nur Repeater und Räume geben weiter. -1: niemand oder mehrere
  int werIst(const uint8_t* k, uint8_t g) const {
    int treffer = -1, nahe = -1, n = 0, nn = 0;
    for (int i = 0; i < nbN; ++i)
      if ((nb[i].art == ADV_TYPE_REPEATER || nb[i].art == ADV_TYPE_ROOM) && !memcmp(nb[i].id, k, g)) { treffer = i, ++n; if (nb[i].nah) nahe = i, ++nn; }
    return n == 1 ? treffer : nn == 1 ? nahe : -1;
  }
  uint32_t promille() const { uint32_t s = 0; for (uint32_t v : luftMs) s += v; return s / 3600; }
  int ausstehend() const { return _mgr->getOutboundTotal(); }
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
      for (int i = 0; i < skN; ++i) if (sk[i].fehl) --sk[i].fehl;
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
  // Platz für eine Station. Voll: Es weicht, wer am längsten still ist, Nachbarn zuletzt
  int platz(const uint8_t* id, bool& frisch) {
    int i = 0;
    while (i < nbN && memcmp(nb[i].id, id, 6)) ++i;
    if ((frisch = i == nbN)) {
      if (nbN < kNachbarn) ++nbN;
      else { i = 0; for (int k = 1; k < nbN; ++k) if (nb[k].nah != nb[i].nah ? !nb[k].nah : alter(nb[k].gehoert) > alter(nb[i].gehoert)) i = k; }
      nb[i] = {}, vl[i] = {};
      nb[i].hinSnr = 127;
      memcpy(nb[i].id, id, 6);
    }
    anders = true;
    return i;
  }
  void direkt(int i, int rssi, float snr) {
    Nachbar& q = nb[i];
    q.nah = true, q.nahAb = q.gehoert = sekunden();
    q.nahRssi = static_cast<int16_t>(rssi), q.nahSnr = static_cast<int8_t>(snr);
    if (q.mal < 0xFFFFFFFF) ++q.mal;
    anders = true;
  }
  Strecke& strecke(const uint8_t* a, uint8_t ga, const uint8_t* b, uint8_t gb, bool mqtt) {
    int i = 0;
    while (i < skN && (sk[i].ga != ga || sk[i].gb != gb || memcmp(sk[i].a, a, ga) || memcmp(sk[i].b, b, gb))) ++i;
    if (i == skN) {
      if (skN < kStrecken) ++skN;
      else { i = 0; for (int k = 1; k < skN; ++k) if (alter(sk[k].wann) > alter(sk[i].wann)) i = k; }
      sk[i] = {};
      memcpy(sk[i].a, a, ga), memcpy(sk[i].b, b, gb);
      sk[i].ga = ga, sk[i].gb = gb;
    }
    sk[i].wann = sekunden(), sk[i].mqtt = mqtt;
    if (sk[i].mal < 65535) ++sk[i].mal;
    anders = true;
    return sk[i];
  }
  // Der erste Weg eines Hallos war der schnellste. Spätere Kopien desselben kommen hier auch vorbei, darum gilt innerhalb einer Minute der kürzeste
  void merkeWeg(const uint8_t* id, const uint8_t* path, uint8_t g, uint8_t n) {
    int i = 0;
    while (i < wgN && memcmp(wg[i].id, id, 6)) ++i;
    if (i == wgN) {
      if (wgN < kNachbarn) ++wgN;
      else { i = 0; for (int k = 1; k < wgN; ++k) if (alter(wg[k].wann) > alter(wg[i].wann)) i = k; }
    } else if (alter(wg[i].wann) < 60 && wg[i].n <= n) return;
    memcpy(wg[i].id, id, 6), wg[i].n = n, wg[i].wann = sekunden();
    for (int k = 0; k < n; ++k) wg[i].h[k] = path[k * g];
    anders = true;
  }
  // Der Weg eines Pakets erzählt, wer wen gehört hat
  void wege(const mesh::Packet* p) {
    if (!p->isRouteFlood()) return;
    const uint8_t g = p->getPathHashSize(), n = p->getPathHashCount();
    if (p->getPayloadType() == PAYLOAD_TYPE_ADVERT && p->payload_len >= PUB_KEY_SIZE && n && n <= kSprung && g && !radio_driver.ueberZweites()) merkeWeg(p->payload, p->path, g, n);
    const uint8_t* vor = p->getPayloadType() == PAYLOAD_TYPE_ADVERT && p->payload_len >= PUB_KEY_SIZE ? p->payload : nullptr;
    uint8_t gv = vor ? 4 : 0;
    if (g > 4) return;
    for (int i = 0; i < n; ++i) {
      const uint8_t* h = p->path + i * g;
      if (vor) strecke(vor, gv, h, g, false);
      vor = h, gv = g;
    }
    if (!vor) return;
    const bool mqtt = radio_driver.ueberZweites();
    Strecke& s = strecke(vor, gv, self_id.pub_key, 0, mqtt);
    if (mqtt) return;
    // Wer als Letzter im Weg steht, den höre ich gerade selbst: ein Nachbar, auch wenn er sich noch nie vorgestellt hat
    s.rssi = static_cast<int16_t>(radio_driver.getLastRSSI()), s.snr = static_cast<int8_t>(radio_driver.getLastSNR());
    if (n) if (const int i = werIst(vor, gv); i >= 0) direkt(i, s.rssi, s.snr);
  }
  void logRx(mesh::Packet* p, int len, float score) override {
    ++arten[p->getPayloadType() & 15];
    ++(radio_driver.ueberZweites() ? st[stNr % 24].her : st[stNr % 24].rein);
    wege(p);
    MyMesh::logRx(p, len, score);
    neu(p, false);
    if (s_mithoerer) {
      uint8_t d[MAX_TRANS_UNIT + 1];
      s_mithoerer(d, p->writeTo(d));
    }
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
    bool frisch;
    const int i = platz(id.pub_key, frisch);
    Nachbar& q = nb[i];
    if (a.hasName()) snprintf(q.name, sizeof q.name, "%s", a.getName());
    q.art = a.getType(), q.stationen = p->getPathHashCount(), q.gehoert = sekunden();
    q.rssi = static_cast<int16_t>(radio_driver.getLastRSSI()), q.snr = static_cast<int8_t>(p->getSNR());
    q.mqtt = radio_driver.ueberZweites();
    if ((q.ort = a.hasLatLon())) q.lat = a.getIntLat(), q.lon = a.getIntLon();
    Verlauf& v = vl[i];
    ++v.stunde[stNr % 24];
    if (q.stationen || q.mqtt) { if (q.mal < 0xFFFFFFFF) ++q.mal; }
    else direkt(i, q.rssi, q.snr);
    if (!q.stationen && !q.mqtt) {  // nur was ich selbst höre, sagt etwas über die Funkstrecke
      if (v.n == 24) memmove(v.rssi, v.rssi + 1, 23 * sizeof v.rssi[0]), memmove(v.snr, v.snr + 1, 23), v.n = 23;
      v.rssi[v.n] = q.rssi, v.snr[v.n++] = q.snr;
    }
    Zeile& z = zl[(zlNr - 1) % kZeilen];
    snprintf(z.von, sizeof z.von, "%s", q.name);
    if (frisch) ereignis = 3, letzte = z;
  }
  // Antwort auf suche(): Wer mich direkt hört, nennt seinen Schlüssel und wie gut ich bei ihm ankam
  void onControlDataRecv(mesh::Packet* p) override {
    MyMesh::onControlDataRecv(p);
    uint32_t marke;
    if ((p->payload[0] & 0xF0) != 0x90 || p->payload_len < 6 + PUB_KEY_SIZE || radio_driver.ueberZweites()) return;
    memcpy(&marke, p->payload + 2, 4);
    if (!sucheMarke || marke != sucheMarke || alter(sucheAb) > 60 || !memcmp(p->payload + 6, self_id.pub_key, PUB_KEY_SIZE)) return;
    bool frisch;
    const int i = platz(p->payload + 6, frisch);
    nb[i].art = p->payload[0] & 0x0F;
    nb[i].stationen = 0, nb[i].mqtt = false;
    nb[i].hinSnr = static_cast<int8_t>(static_cast<int8_t>(p->payload[1]) / 4);
    nb[i].rssi = static_cast<int16_t>(radio_driver.getLastRSSI()), nb[i].snr = static_cast<int8_t>(p->getSNR());
    direkt(i, nb[i].rssi, nb[i].snr);
    Strecke& s = strecke(nb[i].id, 4, self_id.pub_key, 0, false);  // ich höre sie
    s.rssi = nb[i].rssi, s.snr = nb[i].snr;
    strecke(self_id.pub_key, 0, nb[i].id, 4, false);               // und sie mich
    ++antworten;
  }

 public:
  // Ein kurzer Ruf an alle, die mich direkt hören. Er wird nicht weitergegeben und kostet kaum Sendezeit
  bool suche() {
    if (!radio_driver.bereit() || (sucheMarke && alter(sucheAb) < 30)) return false;
    uint8_t d[10] = {0x80, 1 << ADV_TYPE_REPEATER | 1 << ADV_TYPE_ROOM | 1 << ADV_TYPE_SENSOR};
    do getRNG()->random(d + 2, 4), memcpy(&sucheMarke, d + 2, 4); while (!sucheMarke);
    mesh::Packet* p = createControlData(d, sizeof d);
    if (!p) return false;
    sucheAb = sekunden(), antworten = 0;
    sendZeroHop(p);
    return true;
  }
  // ---- Ping
  const Weg* wegZu(const uint8_t* id) const { for (int i = 0; i < wgN; ++i) if (!memcmp(wg[i].id, id, 6)) return &wg[i]; return nullptr; }
  // Knoten einer Kennung: 0 bin ich. -1: kein Platz mehr
  int knoten(const uint8_t* k, uint8_t g) {
    if (!g) return 0;
    int i = werIst(k, g);
    if (g >= 4) for (i = nbN; --i >= 0 && memcmp(nb[i].id, k, 4);) {}
    for (int n = 1; n < knN; ++n) if (i >= 0 ? kn[n].nb == i : kn[n].nb < 0 && kn[n].g == g && !memcmp(kn[n].k, k, g)) return n;
    if (knN == static_cast<int>(sizeof kn / sizeof *kn)) return -1;
    Knoten& q = kn[knN];
    q = {};
    memcpy(q.k, i >= 0 ? nb[i].id : k, i >= 0 ? 4 : g), q.g = i >= 0 ? 4 : g, q.nb = static_cast<int16_t>(i);
    return knN++;
  }
  // richtung 1: b hört a, 2: a hört b
  void kante(int a, int b, uint8_t richtung, uint32_t alt, uint16_t mal, int8_t snr, uint8_t fehl) {
    if (a < 0 || b < 0 || a == b) return;
    if (a > b) { const int t = a; a = b, b = t; richtung = static_cast<uint8_t>(3 - richtung); }
    int i = 0;
    while (i < kaN && (ka[i].a != a || ka[i].b != b)) ++i;
    if (i == kaN) {
      if (kaN == static_cast<int>(sizeof ka / sizeof *ka)) return;
      ka[kaN++] = {static_cast<int16_t>(a), static_cast<int16_t>(b), richtung, fehl, alt, mal, snr};
      return;
    }
    Kante& q = ka[i];
    q.richtung |= richtung;
    if (alt < q.alt) q.alt = alt;
    if (mal > q.mal) q.mal = mal;
    if (fehl > q.fehl) q.fehl = fehl;
    if (snr != 127 && (q.snr == 127 || snr < q.snr)) q.snr = snr;  // die schwächere Richtung zählt
  }
  // Beste Route zu jeder Station aus allem, was ich über die Funkstrecken weiß. Jeder Sprung kostet 1, dazu Aufschläge für Strecken, die nur in
  // eine Richtung bestätigt, alt, selten gehört oder schwach sind oder auf denen Pings verloren gingen. So gewinnen zwei gute Sprünge gegen einen wackeligen
  void rechneRouten() {
    if (rtDa && alter(rtAb) < 10) return;
    rtDa = true, rtAb = sekunden(), rtN = 0, kaN = 0, knN = 1;
    kn[0] = {}, kn[0].nb = -1;
    for (int i = 0; i < skN; ++i) {
      const Strecke& s = sk[i];
      if (s.mqtt || alter(s.wann) > 7 * 86400) continue;
      const int a = knoten(s.a, s.ga);
      kante(a, knoten(s.b, s.gb), 1, alter(s.wann), s.mal, s.rssi || s.snr ? s.snr : 127, s.fehl);
    }
    for (int i = 0; i < nbN; ++i) if (nb[i].nah && alter(nb[i].nahAb) <= 7 * 86400) {
      const int a = knoten(nb[i].id, 4);
      kante(a, 0, 1, alter(nb[i].nahAb), 3, nb[i].nahSnr, 0);
      if (nb[i].hinSnr != 127) kante(a, 0, 2, alter(nb[i].nahAb), 3, nb[i].hinSnr, 0);
    }
    for (int i = 1; i < knN; ++i) kn[i].kosten = 1e9f, kn[i].vor = -1;
    auto weiter = [&](int n) { return !n || kn[n].nb < 0 || nb[kn[n].nb].art == ADV_TYPE_REPEATER || nb[kn[n].nb].art == ADV_TYPE_ROOM; };
    bool besser = true;
    for (int runde = 0; besser && runde <= kSprung; ++runde) {
      besser = false;
      for (int i = 0; i < kaN; ++i) {
        const Kante& q = ka[i];
        float k = 1 + (q.richtung == 3 ? 0 : 0.7f) + (q.alt > 2 * 86400 ? 1 : q.alt / 172800.0f) + (q.mal < 3 ? 0.3f : 0);
        if (q.snr != 127) k += q.snr < -10 ? 1.5f : q.snr < -5 ? 0.6f : q.snr < 0 ? 0.2f : 0;
        k += 0.8f * q.fehl;
        for (int r = 0; r < 2; ++r) {
          const int u = r ? q.b : q.a, v = r ? q.a : q.b;
          if (!v || !weiter(u) || kn[u].kosten >= 1e8f || kn[u].sprung > kSprung || kn[u].kosten + k >= kn[v].kosten - 0.001f) continue;
          kn[v].kosten = kn[u].kosten + k, kn[v].vor = static_cast<int16_t>(u), kn[v].sprung = static_cast<uint8_t>(kn[u].sprung + 1);
          besser = true;
        }
      }
    }
    for (int i = 1; i < knN; ++i) {
      if (kn[i].nb < 0 || kn[i].kosten >= 1e8f || rtN == kNachbarn) continue;
      Weg& w = rt[rtN];
      w = {};
      memcpy(w.id, nb[kn[i].nb].id, 6);
      int n = kn[i].vor;
      while (n > 0 && w.n < kSprung) w.h[w.n++] = kn[n].k[0], n = kn[n].vor;  // wie im Paket: die Station neben dem Ziel zuerst
      if (n == 0) ++rtN;
    }
  }
  const Weg* routeZu(const uint8_t* id) { rechneRouten(); for (int i = 0; i < rtN; ++i) if (!memcmp(rt[i].id, id, 6)) return &rt[i]; return nullptr; }
  const char* ping(const uint8_t* id, uint8_t g, int ueber, int mal) {
    if (!radio_driver.bereit()) return "Das Funkmodem ist nicht verbunden.";
    if (pgMarke) return "Ein Ping ist noch unterwegs.";
    pg = {};
    memcpy(pg.id, id, g), pg.g = g, pg.ueber = static_cast<uint8_t>(ueber);
    bool gibtWeiter = true;  // Teilnehmer und Sensoren reichen nichts weiter, sie können also auch nicht antworten
    for (int i = 0; i < nbN; ++i) if (g == 6 && !memcmp(nb[i].id, id, 6)) gibtWeiter = nb[i].art == ADV_TYPE_REPEATER || nb[i].art == ADV_TYPE_ROOM;
    int n = 0;
    if (ueber) {
      const Weg* w = g != 6 ? nullptr : ueber == 2 ? routeZu(id) : wegZu(id);
      if (!w && ueber == 2) return "Zu dieser Station kann ich noch keine Route berechnen. Dafür muss ich erst hören, über wen sie zu erreichen ist.";
      if (!w) return "Zu dieser Station habe ich noch keinen Weg gelernt. Das geht, sobald ihr nächstes Hallo über andere Stationen ankommt.";
      if (!w->n && !gibtWeiter) return "Nur Repeater und Räume antworten auf einen Ping.";
      for (int i = w->n; i--;) pg.weg[n++] = w->h[i];
      if (gibtWeiter) { pg.weg[n++] = id[0]; for (int i = 0; i < w->n; ++i) pg.weg[n++] = w->h[i]; }
      else for (int i = 1; i < w->n; ++i) pg.weg[n++] = w->h[i];  // bis zur letzten Station davor
    } else if (!gibtWeiter) return "Nur Repeater und Räume antworten auf einen Ping.";
    else pg.weg[n++] = id[0];
    pg.nWeg = static_cast<uint8_t>(n);
    pgNoch = mal < 1 ? 1 : mal > 20 ? 20 : mal;
    return sendePing() ? "" : "Das Modem nimmt gerade nichts an.";
  }
  bool sendePing() {
    do getRNG()->random(reinterpret_cast<uint8_t*>(&pgMarke), 4); while (!pgMarke);
    mesh::Packet* p = createTrace(pgMarke, 0, 0);
    if (!p) return pgMarke = 0, false;
    --pgNoch;
    pgAb = millis();
    // Je Sprung die Sendezeit und die Zufallspause der Station, dazu Luft für andere, die gerade senden
    pgFrist = 4000 + pg.nWeg * (3 * radio_driver.getEstAirtimeFor(12 + pg.nWeg * 2) + 1200);
    sendDirect(p, pg.weg, pg.nWeg, 0);
    return true;
  }
  void pingFertig(uint32_t dauer) {
    pg.wann = sekunden(), pg.ms = dauer;
    pz[pzNr++ % kPings] = pg;
    pgMarke = 0, pgNaechster = millis() + 1500;
  }
  void onTraceRecv(mesh::Packet* p, uint32_t marke, uint32_t, uint8_t flags, const uint8_t* snrs, const uint8_t* hashes, uint8_t len) override {
    if (!pgMarke || marke != pgMarke || (flags & 3) || len != pg.nWeg || p->path_len != len || memcmp(hashes, pg.weg, len)) return;
    memcpy(pg.snr, snrs, len);
    pg.snr[len] = static_cast<int8_t>(p->getSNR() * 4), pg.rssi = static_cast<int16_t>(radio_driver.getLastRSSI());
    const uint32_t d = static_cast<uint32_t>(millis()) - pgAb;
    if (len == 1) for (int i = 0; i < nbN; ++i) if (pg.g == 6 && !memcmp(nb[i].id, pg.id, 6)) { direkt(i, pg.rssi, p->getSNR()); nb[i].hinSnr = static_cast<int8_t>(pg.snr[0] / 4); }
    // Jeder Sprung hin und zurück ist damit bestätigt, das macht die nächste Route besser. Der letzte endet bei mir und hat auch die Feldstärke
    for (int i = 0; i <= len; ++i) {
      Strecke& s = strecke(i ? pg.weg + i - 1 : self_id.pub_key, i ? 1 : 0, i < len ? pg.weg + i : self_id.pub_key, i < len ? 1 : 0, false);
      s.snr = static_cast<int8_t>(pg.snr[i] / 4);
      if (i == len) s.rssi = pg.rssi;
    }
    striche(false);
    pingFertig(d ? d : 1);
  }
  // Welcher Sprung einen Ping verschluckt hat, weiß niemand: Alle bekommen einen Strich. Kommt einer durch, sind die Striche auf seinem Weg weg
  void striche(bool verloren) {
    rechneRouten();
    int16_t a[kStrecken], b[kStrecken];
    for (int k = 0; k < skN; ++k) a[k] = static_cast<int16_t>(knoten(sk[k].a, sk[k].ga)), b[k] = static_cast<int16_t>(knoten(sk[k].b, sk[k].gb));
    for (int i = 0; i <= pg.nWeg; ++i) {
      const int von = i ? knoten(pg.weg + i - 1, 1) : 0, nach = i < pg.nWeg ? knoten(pg.weg + i, 1) : 0;
      for (int k = 0; von >= 0 && nach >= 0 && k < skN; ++k)
        if (!sk[k].mqtt && a[k] == von && b[k] == nach) sk[k].fehl = !verloren ? 0 : sk[k].fehl < kFehl ? static_cast<uint8_t>(sk[k].fehl + 1) : kFehl;
    }
    rtDa = false, anders = true;
  }
  void pingTakt() {
    if (pgMarke && static_cast<uint32_t>(millis()) - pgAb > pgFrist) memset(pg.snr, 0, sizeof pg.snr), pg.rssi = 0, striche(true), pingFertig(0);
    if (!pgMarke && pgNoch > 0 && static_cast<int32_t>(static_cast<uint32_t>(millis()) - pgNaechster) >= 0 && !sendePing()) pgNoch = 0;
  }
  // Von selbst: kurz nachdem das Modem da ist, danach alle sechs Stunden
  void suchTakt() {
    if (!radio_driver.bereit()) { bereitAb = 0; return; }
    if (!bereitAb) bereitAb = sekunden() | 1;
    if (static_cast<int32_t>(sekunden() - bereitAb) < 20) return;
    if (!sucheMarke || alter(sucheAb) > 6 * 3600) suche();
  }

  // Entfernt, was länger als tage still ist (0 = alles), oder nur die eine Station
  int raeumeAuf(uint32_t tage, const uint8_t* id) {
    rtDa = false;
    int n = 0, s = 0;
    auto alt = [&](uint32_t wann) { return !id && alter(wann) >= tage * 86400; };
    for (int i = 0; i < nbN; ++i) {
      if (id ? !memcmp(nb[i].id, id, 6) : alt(nb[i].gehoert)) continue;
      if (n != i) nb[n] = nb[i], vl[n] = vl[i];
      ++n;
    }
    for (int i = 0; i < skN; ++i) {
      const bool ihre = id && ((sk[i].ga > 2 && !memcmp(sk[i].a, id, sk[i].ga)) || (sk[i].gb > 2 && !memcmp(sk[i].b, id, sk[i].gb)));
      if (ihre || alt(sk[i].wann)) continue;
      sk[s++] = sk[i];
    }
    const int weg = nbN - n;
    if (weg || s != skN) anders = true, gesichert = sekunden() - kSichern;  // gleich sichern
    nbN = n, skN = s;
    return weg;
  }
  void vergesseAlte() {  // einmal je Stunde
    if (!behalten || alter(geraeumt) < 3600) return;
    geraeumt = sekunden();
    raeumeAuf(behalten, nullptr);
  }

  // Was die Basis über das Netz weiß, überlebt einen Neustart. Zeiten stehen als Uhrzeit darin
  struct Kopf { char art[4]; uint32_t stand; uint16_t nachbar, verlauf, strecke, nN, nS; };
  static constexpr size_t kMaxDatei = sizeof(Kopf) + kNachbarn * (sizeof(Nachbar) + sizeof(Verlauf)) + kStrecken * sizeof(Strecke) + 4 + kNachbarn * sizeof(Weg);
  void merke() {
    const uint32_t jetzt = plattform::uhrzeit();
    if (!anders || !jetzt || alter(gesichert) < kSichern) return;
    gesichert = sekunden();
    uint8_t* const d = new uint8_t[kMaxDatei];
    if (!d) return;
    Kopf k = {{'T', 'M', 'S', '1'}, jetzt, sizeof(Nachbar), sizeof(Verlauf), sizeof(Strecke), static_cast<uint16_t>(nbN), static_cast<uint16_t>(skN)};
    uint8_t* z = d;
    auto dazu = [&](const void* p, size_t n) { memcpy(z, p, n), z += n; };
    dazu(&k, sizeof k);
    for (int i = 0; i < nbN; ++i) { Nachbar q = nb[i]; q.gehoert = jetzt - alter(q.gehoert), q.nahAb = jetzt - alter(q.nahAb), dazu(&q, sizeof q), dazu(&vl[i], sizeof vl[i]); }
    for (int i = 0; i < skN; ++i) { Strecke q = sk[i]; q.wann = jetzt - alter(q.wann), dazu(&q, sizeof q); }
    const uint32_t nW = static_cast<uint32_t>(wgN) | sizeof(Weg) << 16;  // seit 0.5.9, ältere Dateien enden vorher
    dazu(&nW, 4);
    for (int i = 0; i < wgN; ++i) { Weg q = wg[i]; q.wann = jetzt - alter(q.wann), dazu(&q, sizeof q); }
    if (ablage::schreibe("/stationen.bin", d, static_cast<size_t>(z - d))) anders = false;
    delete[] d;
  }
  void erinnere() {
    uint8_t* const d = new uint8_t[kMaxDatei];
    if (!d) return;
    const size_t n = ablage::lies("/stationen.bin", d, kMaxDatei);
    Kopf k;
    if (n >= sizeof k) memcpy(&k, d, sizeof k);
    if (n >= sizeof k && !memcmp(k.art, "TMS1", 4) && k.nachbar == sizeof(Nachbar) && k.verlauf == sizeof(Verlauf) && k.strecke == sizeof(Strecke) && k.nN <= kNachbarn && k.nS <= kStrecken &&
        n >= sizeof k + k.nN * (sizeof(Nachbar) + sizeof(Verlauf)) + k.nS * sizeof(Strecke)) {
      const uint32_t uhr = plattform::uhrzeit(), jetzt = uhr > k.stand ? uhr : k.stand;
      const uint8_t* q = d + sizeof k;
      auto hin = [&](uint32_t wann) { return sekunden() - (jetzt > wann ? jetzt - wann : 0); };
      const uint32_t kLang = behalten ? behalten * 86400u : 0xFFFFFFFFu;
      for (int i = 0; i < k.nN; ++i) {
        memcpy(&nb[nbN], q, sizeof(Nachbar)), q += sizeof(Nachbar);
        memcpy(&vl[nbN], q, sizeof(Verlauf)), q += sizeof(Verlauf);
        if (jetzt - nb[nbN].gehoert > kLang && jetzt > nb[nbN].gehoert) continue;
        nb[nbN].name[sizeof nb[nbN].name - 1] = 0;
        if (vl[nbN].n > 24) vl[nbN] = {};
        memset(vl[nbN].stunde, 0, sizeof vl[nbN].stunde);
        nb[nbN].gehoert = hin(nb[nbN].gehoert), nb[nbN].nahAb = hin(nb[nbN].nahAb);
        ++nbN;
      }
      for (int i = 0; i < k.nS; ++i) {
        memcpy(&sk[skN], q, sizeof(Strecke)), q += sizeof(Strecke);
        if ((jetzt - sk[skN].wann > kLang && jetzt > sk[skN].wann) || sk[skN].ga > 4 || sk[skN].gb > 4) continue;
        sk[skN].wann = hin(sk[skN].wann);
        if (sk[skN].fehl > kFehl) sk[skN].fehl = 0;
        ++skN;
      }
      uint32_t nW = 0;
      if (static_cast<size_t>(d + n - q) >= 4) memcpy(&nW, q, 4), q += 4;
      if (nW >> 16 == sizeof(Weg) && (nW & 0xFFFF) <= kNachbarn && static_cast<size_t>(d + n - q) == (nW & 0xFFFF) * sizeof(Weg))
        for (uint32_t i = nW & 0xFFFF; i--; q += sizeof(Weg)) {
          memcpy(&wg[wgN], q, sizeof(Weg));
          if (wg[wgN].n && wg[wgN].n <= kSprung && !(jetzt - wg[wgN].wann > kLang && jetzt > wg[wgN].wann)) wg[wgN].wann = hin(wg[wgN].wann), ++wgN;
        }
    }
    delete[] d;
  }
};

SimpleMeshTables s_tabellen;
Tafflynmesh* s_m = nullptr;
uint16_t s_behalten = 30;
char s_token[33], s_besitzer[65], s_email[64];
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
  void c(char x) { if (n + 1 < max) z[n++] = x, z[n] = 0; else gut = false; }
  void hex(const uint8_t* d, size_t l) { static const char h[] = "0123456789ABCDEF"; for (; l; --l, ++d) c(h[*d >> 4]), c(h[*d & 15]); }
  void base64(const char* s) {  // Fassung für Adressen, ohne Auffüllen
    static const char z64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    uint32_t v = 0;
    int bits = 0;
    for (; *s; ++s) for (v = v << 8 | static_cast<uint8_t>(*s), bits += 8; bits >= 6; bits -= 6) c(z64[v >> (bits - 6) & 63]);
    if (bits) c(z64[v << (6 - bits) & 63]);
  }
  void wort(const char* s) {  // Namen kommen von Fremden über Funk
    c('"');
    for (; *s; ++s) { const uint8_t b = static_cast<uint8_t>(*s); if (b < 32 || b == '"' || b == '\\' || b == '<' || b == 127) f("\\u%04x", b); else c(*s); }
    c('"');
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
  s_m->behalten = s_behalten;
  s_m->erinnere();
  s_m->tag = rtc_clock.getCurrentTime() / 86400;
  radio_driver.name(s_m->getNodeName());
}

void takt() {
  if (!s_m) return;
  s_m->loop();  // ruft auch radio_driver.loop()
  s_m->minutenTakt();
  s_m->suchTakt();
  s_m->pingTakt();
  s_m->vergesseAlte();
  s_m->merke();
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

void mithoerer(void (*f)(const uint8_t*, int)) { s_mithoerer = f; }
bool sende(const uint8_t* d, int n) {
  // Der Repeater selbst hat Vorrang: Erst wenn seine Schlange leer ist, geht das nächste Paket der Post hinein
  if (!s_m || !radio_driver.bereit() || n < 3 || n > MAX_TRANS_UNIT || s_m->ausstehend()) return false;
  mesh::Packet* p = s_m->obtainNewPacket();
  if (!p) return false;
  if (!p->readFrom(d, static_cast<uint8_t>(n))) { s_m->releasePacket(p); return true; }
  s_tabellen.markSeen(p);  // kommt es als Echo zurück, nicht noch einmal weiterreichen
  s_m->sendPacket(p, 1);
  return true;
}
Funkwerte funkwerte() {
  if (!s_m) return {};
  const NodePrefs& p = *s_m->getNodePrefs();
  return {radio_driver.bereit(), static_cast<uint32_t>(lroundf(p.freq * 1000) * 1000), static_cast<uint32_t>(lroundf(p.bw * 1000)), p.sf, p.cr, p.tx_power_dbm, !p.disable_fwd};
}
bool suche() { return s_m && s_m->suche(); }
const char* ping(const char* kennung, int weg, int mal) {
  uint8_t id[6] = {};
  const size_t l = strlen(kennung);
  if (!s_m || l < 2 || l > 12 || l & 1 || !mesh::Utils::fromHex(id, static_cast<int>(l / 2), kennung)) return "Diese Station kenne ich nicht.";
  return s_m->ping(id, static_cast<uint8_t>(l / 2), weg, mal);
}
void pingEnde() { if (s_m) s_m->pgNoch = 0; }
size_t pingJson(char* ziel, size_t max) {
  Text t{ziel, max};
  if (!s_m) return 0;
  const Tafflynmesh& m = *s_m;
  char id[13];
  mesh::Utils::toHex(id, m.pg.id, m.pg.g);
  id[2 * m.pg.g] = 0;
  t.f("{\"laeuft\":%s,\"noch\":%d,\"id\":\"%s\",\"ueber\":%s,\"ab\":%lu,\"frist\":%lu,\"liste\":[", m.pgMarke ? "true" : "false", m.pgNoch, id, m.pg.ueber ? "true" : "false",
      m.pgMarke ? static_cast<unsigned long>(static_cast<uint32_t>(millis()) - m.pgAb) : 0ul, static_cast<unsigned long>(m.pgFrist));
  const uint32_t n = m.pzNr < kPings ? m.pzNr : kPings;
  for (uint32_t i = 0; i < n; ++i) {  // neueste zuerst: Nummer, Station, über Weg, vor s, ms, RSSI, Weg, SNR in Vierteln
    const Pingzeile& z = m.pz[(m.pzNr - 1 - i) % kPings];
    t.f("%s[%lu,\"", i ? "," : "", static_cast<unsigned long>(m.pzNr - i));
    t.hex(z.id, z.g);
    t.f("\",%d,%lu,%lu,%d,\"", z.ueber, static_cast<unsigned long>(m.alter(z.wann)), static_cast<unsigned long>(z.ms), z.rssi);
    t.hex(z.weg, z.nWeg);
    t.f("\",[");
    if (z.ms) for (int k = 0; k <= z.nWeg; ++k) t.f("%s%d", k ? "," : "", z.snr[k]);
    t.f("]]");
  }
  t.f("]}");
  return t.gut ? t.n : 0;
}
int raeumeAuf(uint32_t tage, const char* kennung) {
  uint8_t id[6];
  if (!s_m || (*kennung && (strlen(kennung) != 12 || !mesh::Utils::fromHex(id, 6, kennung)))) return -1;
  return s_m->raeumeAuf(tage, *kennung ? id : nullptr);
}
void behalte(uint16_t tage) { if (s_m) s_m->behalten = tage; s_behalten = tage; }
void besitzer(const char* schluessel, const char* email) { snprintf(s_besitzer, sizeof s_besitzer, "%s", schluessel), snprintf(s_email, sizeof s_email, "%s", email); }

void neuesModem(Leitung* l, const char* token) {
  snprintf(s_token, sizeof s_token, "%s", token);
  radio_driver.anschliessen(l, s_token);
}
const char* modemFassung() { return radio_driver.bereit() ? radio_driver.version() : ""; }
void zweites(Zweitmodem* z) { radio_driver.zweites(z); }
const char* name() { return s_m ? s_m->getNodeName() : ""; }
void drehe(uint8_t v) { radio_driver.drehe(v & 3); }
size_t schirm(uint8_t* z, size_t max) {
  radio_driver.holeSchirm();
  const Funktreiber::Schirm& s = radio_driver.schirm();
  const size_t n = s.n;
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
    t.f(",%u,%lu,%d,%d,%d,%u]", s.mal, static_cast<unsigned long>(m.alter(s.wann)), s.mqtt, s.rssi, s.snr, s.fehl);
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

size_t json(char* ziel, size_t max, int hoechstens) {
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
  t.f(",\"khz\":%ld,\"bandbreite\":%ld,\"sf\":%u,\"cr\":%u,\"dbm\":%d,\"weitergeben\":%s,\"heute\":%lu,\"promille\":%lu,\"rauschen\":%d,\"empfangen\":%lu,\"gesendet\":%lu,\"akku\":%u,\"grad\":%d,\"seit\":%lu,\"suche\":%ld,\"antworten\":%u,\"stationen\":%d,\"nachbarn\":[",
      lroundf(p.freq * 1000), lroundf(p.bw * 1000), p.sf, p.cr, p.tx_power_dbm, p.disable_fwd ? "false" : "true", static_cast<unsigned long>(s_m->heute), static_cast<unsigned long>(s_m->promille()),
      radio_driver.getNoiseFloor(), static_cast<unsigned long>(radio_driver.getPacketsRecv()), static_cast<unsigned long>(radio_driver.getPacketsSent()), radio_driver.akkuMv(), static_cast<int>(plattform::grad()), static_cast<unsigned long>(s_m->sekunden()),
      s_m->sucheMarke ? static_cast<long>(s_m->alter(s_m->sucheAb)) : -1L, s_m->antworten, s_m->nbN);
  bool komma = false;
  for (int i = 0; i < s_m->nbN; ++i) {
    const Nachbar& q = s_m->nb[i];
    if (s_m->nbN > hoechstens) {
      int juenger = 0;
      for (int k = 0; k < s_m->nbN; ++k) { const uint32_t a = s_m->alter(s_m->nb[k].gehoert), b = s_m->alter(q.gehoert); juenger += a < b || (a == b && k < i); }
      if (juenger >= hoechstens) continue;
    }
    mesh::Utils::toHex(id, q.id, 6);
    t.f("%s{\"id\":\"%s\",\"name\":", komma ? "," : "", id);
    komma = true;
    t.wort(q.name);
    t.f(",\"art\":%u,\"stationen\":%u,\"rssi\":%d,\"snr\":%d,\"mqtt\":%s,\"her\":%lu", q.art, q.stationen, q.rssi, q.snr, q.mqtt ? "true" : "false", static_cast<unsigned long>(s_m->sekunden() - q.gehoert));
    if (q.mal) t.f(",\"mal\":%lu", static_cast<unsigned long>(q.mal));
    if (q.nah) t.f(",\"nah\":%lu,\"nrssi\":%d,\"nsnr\":%d", static_cast<unsigned long>(s_m->alter(q.nahAb)), q.nahRssi, q.nahSnr);
    if (q.nah && q.hinSnr != 127) t.f(",\"hin\":%d", q.hinSnr);
    if (const Weg* w = s_m->wegZu(q.id)) t.f(",\"weg\":\""), t.hex(w->h, w->n), t.f("\",\"wegher\":%lu", static_cast<unsigned long>(s_m->alter(w->wann)));
    if (const Weg* w = s_m->routeZu(q.id)) t.f(",\"route\":\""), t.hex(w->h, w->n), t.f("\"");
    if (q.ort) t.f(",\"lat\":%ld,\"lon\":%ld", static_cast<long>(q.lat), static_cast<long>(q.lon));
    t.f("}");
  }
  // Direkt gehört, aber noch namenlos: Sie stehen als Letzte im Weg eines Pakets
  t.f("],\"fremde\":[");
  komma = false;
  for (int i = 0, noch = hoechstens; i < s_m->skN && noch > 0; ++i) {
    const Strecke& q = s_m->sk[i];
    if (q.gb || !q.ga || q.ga > 3 || q.mqtt || !q.rssi || s_m->werIst(q.a, q.ga) >= 0) continue;
    mesh::Utils::toHex(id, q.a, q.ga);
    t.f("%s{\"id\":\"%s\",\"her\":%lu,\"mal\":%u,\"rssi\":%d,\"snr\":%d}", komma ? "," : "", id, static_cast<unsigned long>(s_m->alter(q.wann)), q.mal, q.rssi, q.snr);
    komma = true, --noch;
  }
#if defined(TAFFLYN_LORAFUNK) || defined(ESP_PLATFORM)  // TafflynOS Mini zeigt es nirgends, also verlässt es das Gerät auch nicht
  t.f("],\"verkehr\":[");
#else
  t.f("],\"passwort\":");
  t.wort(p.password);
  t.f(",\"verkehr\":[");
#endif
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
int stationen() { return s_m ? s_m->nbN : 0; }
Station station(int i) {
  Station z = {};
  const Nachbar& q = s_m->nb[i];
  memcpy(z.id, q.id, 6), snprintf(z.name, sizeof z.name, "%s", q.name);
  z.art = q.art, z.stationen = q.stationen, z.nah = q.nah && s_m->alter(q.nahAb) < 86400, z.mqtt = q.mqtt, z.ort = q.ort && (q.lat || q.lon);
  if (q.lat > 90000000 || q.lat < -90000000 || q.lon > 180000000 || q.lon < -180000000) z.ort = false;
  z.rssi = q.nahRssi, z.snr = q.nahSnr, z.lat = q.lat, z.lon = q.lon, z.her = s_m->alter(q.gehoert), z.nahHer = q.nah ? s_m->alter(q.nahAb) : 0;
  return z;
}
int wege() { return s_m ? s_m->skN : 0; }
Weg2 weg(int i) {
  const Strecke& q = s_m->sk[i];
  Weg2 z = {};
  mesh::Utils::toHex(z.a, q.a, q.ga), mesh::Utils::toHex(z.b, q.b, q.gb);
  z.rssi = q.rssi, z.snr = q.snr, z.mal = q.mal, z.her = s_m->alter(q.wann), z.mqtt = q.mqtt;
  return z;
}
Ich ich() { return s_m ? Ich{s_m->frisch(), s_m->promille(), radio_driver.akkuMv() < 65535 ? radio_driver.akkuMv() : 0u, s_m->heute} : Ich{}; }
Tag tag(uint32_t unix) { const DateTime d(unix); return {static_cast<unsigned>(d.day()), static_cast<unsigned>(d.hour()), static_cast<unsigned>(d.minute())}; }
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
  char inhalt[420];
  Text i{inhalt, sizeof inhalt};
  i.f("{\"publicKey\":\"%s\",\"aud\":", kennung());
  i.wort(fuer);
  i.f(",\"iat\":%lu,\"exp\":%lu,\"email\":", static_cast<unsigned long>(jetzt), static_cast<unsigned long>(jetzt + 3600));
  i.wort(s_email);
  i.f(",\"owner\":\"%s\"}", s_besitzer);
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
