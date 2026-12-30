// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Der Funkchip SX1262 am selben Prozessor als Funk für MeshCore (TafflynOS Mini auf dem Heltec T190, docs/70). Nach außen wie ModemFunk
#pragma once
#include <Mesh.h>

#include <vector>

#include "plattform.h"
#include "tafflyn/sx1262.hpp"

class LoraFunk : public mesh::Radio {
 public:
  void chip(tafflyn::Sx1262* c) { chip_ = c; neu_ = true; }
  void akku(uint16_t mv) { akku_ = mv; }
  void zweites(Zweitmodem* z) { zweites_ = z; }
  bool ueberZweites() const { return zweit_; }
  bool bereit() const { return da_ && !chip_->tot(); }
  uint16_t akkuMv() const { return akku_; }
  const char* version() const { return bereit() ? "SX1262" : ""; }

  // Ein Modem mit eigener Leitung und Anzeige gibt es hier nicht
  struct Schirm { uint16_t w = 0, h = 0; uint8_t art = 0; uint32_t mal = 0, n = 0; uint8_t d[1] = {}; };
  void anschliessen(Leitung*, const char*) {}
  void name(const char*) {}
  void anzeige(const uint8_t*, int) {}
  void drehe(uint8_t) {}
  void holeSchirm() {}
  Schirm schirm() const { return {}; }
  bool gelehnt() const { return false; }
  bool kannAnzeige() const { return false; }

  // mesh::Radio
  int recvRaw(uint8_t* bytes, int sz) override;
  uint32_t getEstAirtimeFor(int len) override { return tafflyn::loraLuftzeitMs(e_, static_cast<size_t>(len)); }
  float packetScore(float snr, int len) override;
  bool startSendRaw(const uint8_t* bytes, int len) override;
  bool isSendComplete() override;
  void onSendFinished() override { sende_ = Sende::Nichts; }
  void loop() override;
  int getNoiseFloor() const override { return rauschen_; }
  void setCADEnabled(bool an) override { horcht_ = an; }
  bool isInRecvMode() const override { return (bereit() || (zweites_ && zweites_->da())) && sende_ == Sende::Nichts; }
  bool isReceiving() override;  // fragt MeshCore vor jedem Senden: ist der Kanal belegt?
  float getLastRSSI() const override { return rssi_; }
  float getLastSNR() const override { return snr_; }

  void setParams(float mhz, float khz, uint8_t sf, uint8_t cr);
  void setTxPower(int8_t dbm) { if (e_.dbm != dbm) e_.dbm = dbm, neu_ = true; }
  bool supportsRxBoostedGain() const { return false; }  // der Treiber empfängt immer so
  bool setRxBoostedGainMode(bool) { return true; }
  bool getRxBoostedGainMode() const { return true; }
  bool configSideDetectors(const uint8_t*, uint8_t, float) { return false; }
  uint32_t getPacketsRecv() const { return rx_; }
  uint32_t getPacketsSent() const { return tx_; }
  uint32_t getPacketsRecvErrors() const { return chip_ ? chip_->verdorben() - fehlerAb_ : 0; }
  void resetStats() { rx_ = tx_ = 0; if (chip_) fehlerAb_ = chip_->verdorben(); }

 private:
  enum class Sende : uint8_t { Nichts, Laeuft, Fertig, Kaputt } sende_ = Sende::Nichts;
  void horche(uint32_t ms);
  tafflyn::Sx1262* chip_ = nullptr;
  tafflyn::LoraEinstellung e_;
  Zweitmodem* zweites_ = nullptr;
  std::vector<uint8_t> rein_, raus_;
  bool da_ = false, neu_ = false, zweit_ = false, horcht_ = true;
  uint32_t versuch_ = 0, neustarts_ = 0, probe_ = 0;
  uint32_t rx_ = 0, tx_ = 0, fehlerAb_ = 0;
  float summe_ = 0, rssi_ = 0, snr_ = 0;
  uint8_t proben_ = 0, laut_ = 0;
  int rauschen_ = 0;
  uint16_t akku_ = 0;
};
