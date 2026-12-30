// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
#include "lorafunk.h"

#include <Arduino.h>

void LoraFunk::setParams(float mhz, float khz, uint8_t sf, uint8_t cr) {
  tafflyn::LoraEinstellung e = e_;
  e.hz = static_cast<uint32_t>(lroundf(mhz * 1000)) * 1000;
  e.bandbreite = static_cast<uint32_t>(lroundf(khz * 1000));
  e.sf = sf, e.cr = cr;
  if (e.hz != e_.hz || e.bandbreite != e_.bandbreite || e.sf != e_.sf || e.cr != e_.cr) neu_ = true, rauschen_ = 0, proben_ = 0, summe_ = 0;
  e_ = e;
}

void LoraFunk::loop() {
  if (!chip_) return;
  const uint32_t ms = static_cast<uint32_t>(millis());
  if (neu_ && !(da_ && chip_->sendet()) && (da_ || !versuch_ || ms - versuch_ > 10000)) {
    versuch_ = ms | 1;
    const bool war = da_;
    da_ = chip_->beginne(e_);
    if (da_) neu_ = false;
    neustarts_ = chip_->fehler();
    if (da_ != war || !da_) plattform::protokoll(da_ ? "LoRa bereit" : "Der LoRa-Chip antwortet nicht");
  }
  if (!da_) return;
  if (rein_.empty()) chip_->takt(ms, rein_);
  if (sende_ == Sende::Laeuft && !chip_->sendet()) {
    // Hängt der Chip beim Senden, startet der Treiber ihn neu: Dann ging das Paket nicht hinaus
    sende_ = chip_->fehler() == neustarts_ ? Sende::Fertig : Sende::Kaputt;
    if (sende_ == Sende::Fertig) { ++tx_; if (zweites_) zweites_->sende(raus_.data(), static_cast<int>(raus_.size()), getEstAirtimeFor(static_cast<int>(raus_.size()))); }
  }
  neustarts_ = chip_->fehler();
  horche(ms);
}

// Grundrauschen wie bei MeshCore: 64 Proben, Ausreißer nach oben sind Funk und kein Rauschen. Bleibt es zehn Sekunden lang
// lauter, ist die Umgebung lauter geworden, und es geht von vorn los
void LoraFunk::horche(uint32_t ms) {
  if (sende_ != Sende::Nichts || ms - probe_ < 100) return;
  probe_ = ms;
  const float r = chip_->rssiJetzt();
  if (r >= 0 || r < -150) return;
  if (rauschen_ && r > static_cast<float>(rauschen_ + 14)) { if (++laut_ < 100) return; rauschen_ = 0, proben_ = 0, summe_ = 0; }
  laut_ = 0;
  summe_ += r;
  if (++proben_ < 64) return;
  rauschen_ = static_cast<int>(lroundf(summe_ / 64)), proben_ = 0, summe_ = 0;
}

int LoraFunk::recvRaw(uint8_t* z, int max) {
  zweit_ = false;
  if (rein_.empty()) {
    uint8_t d[255];
    int n = zweites_ ? zweites_->empfange(d, bereit()) : 0;
    if (!n) return 0;
    if (n > max) n = max;
    memcpy(z, d, static_cast<size_t>(n));
    rssi_ = 0, snr_ = 10, zweit_ = true;  // bester Empfang, damit MeshCore nicht zögert
    return n;
  }
  const int n = static_cast<int>(rein_.size()) < max ? static_cast<int>(rein_.size()) : max;
  memcpy(z, rein_.data(), static_cast<size_t>(n));
  rein_.clear();
  rssi_ = chip_->rssi(), snr_ = chip_->snr();
  ++rx_;
  if (zweites_) zweites_->gehoert(z, n, getEstAirtimeFor(n));
  return n;
}

bool LoraFunk::isReceiving() {
  if (!bereit() || sende_ != Sende::Nichts) return false;
  if (!rein_.empty()) return true;
  return horcht_ ? !chip_->frei() : chip_->hoert();
}

bool LoraFunk::startSendRaw(const uint8_t* d, int n) {
  if (n < 1 || n > 255) return false;
  if (!bereit()) {
    if (!zweites_ || !zweites_->da()) return false;
    zweites_->sende(d, n, 0);
    sende_ = Sende::Fertig;
    return true;
  }
  raus_.assign(d, d + n);
  if (!chip_->sende(raus_)) return false;
  sende_ = Sende::Laeuft;
  return true;
}

// Ein gescheitertes Paket meldet MeshCore selbst als Fehlschlag, sobald seine Frist um ist
bool LoraFunk::isSendComplete() { return sende_ == Sende::Fertig; }

float LoraFunk::packetScore(float snr, int len) {  // wie RadioLibWrapper
  static const float grenze[] = {-7.5f, -10, -12.5f, -15, -17.5f, -20};
  if (e_.sf < 7 || e_.sf > 12 || snr < grenze[e_.sf - 7]) return 0;
  const float w = (snr - grenze[e_.sf - 7]) / 10.f * (1 - static_cast<float>(len) / 256.f);
  return w < 0 ? 0 : w > 1 ? 1 : w;
}
