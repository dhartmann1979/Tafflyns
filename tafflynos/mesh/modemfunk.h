// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Ein Funkmodem im Netz als Funk für MeshCore. Spricht das Protokoll von openHop Modem 0.8, geht also mit dem TafflynMesh-Modem
// und mit jedem openHop-Modem.
#pragma once
#include <Mesh.h>

#include "plattform.h"

class ModemFunk : public mesh::Radio {
 public:
  void zweites(Zweitmodem* z) { zweites_ = z; }
  bool ueberZweites() const { return zweit_; }  // das zuletzt empfangene Paket kam nicht aus der Luft
  void anschliessen(Leitung* l, const char* token) { l_ = l; token_ = token; }
  void name(const char* n);
  void anzeige(const uint8_t* d, int n);  // eigene Displaybefehle, fremde Modems lehnen sie ab
  void drehe(uint8_t viertel) { if (bereit() && anzeige_) raus(0xB2, &viertel, 1); }
  // Vorschau: holeSchirm() stößt das Abholen an, das fertige Bild steht danach in schirm()
  struct Schirm { uint16_t w = 0, h = 0; uint8_t nr = 0, art = 0; uint32_t mal = 0, n = 0; // Auf dem S3 entfällt die entfernte Bildschirmvorschau.
#ifdef ESP_PLATFORM
  uint8_t d[1];
#else
  uint8_t d[60000];
#endif
 };  // art Bit 3: in Farbe, gepackt wie in modem/quelle/vorschau.h
  void holeSchirm();
  const Schirm& schirm() const { return schirm_; }
  bool bereit() const { return stand_ == Stand::Bereit; }
  bool gelehnt() const { return stand_ == Stand::Token; }
  bool kannAnzeige() const { return anzeige_; }
  const char* version() const { return version_; }
  uint16_t akkuMv() const { return akku_; }

  // mesh::Radio
  int recvRaw(uint8_t* bytes, int sz) override;
  uint32_t getEstAirtimeFor(int len) override;
  float packetScore(float snr, int len) override;
  bool startSendRaw(const uint8_t* bytes, int len) override;
  bool isSendComplete() override;
  void onSendFinished() override { sende_ = Sende::Nichts; }
  void loop() override;
  int getNoiseFloor() const override { return rauschen10_ / 10; }
  bool isInRecvMode() const override { return (bereit() || (zweites_ && zweites_->da())) && sende_ == Sende::Nichts; }
  float getLastRSSI() const override { return rssi_; }
  float getLastSNR() const override { return snr_; }

  // was der Repeater sonst noch vom Funktreiber will
  void setParams(float freq, float bw, uint8_t sf, uint8_t cr);
  void setTxPower(int8_t dbm);
  bool supportsRxBoostedGain() const { return true; }
  bool setRxBoostedGainMode(bool an);
  bool getRxBoostedGainMode() const { return boost_; }
  bool configSideDetectors(const uint8_t*, uint8_t, float) { return false; }
  uint32_t getPacketsRecv() const { return rx_; }
  uint32_t getPacketsSent() const { return tx_; }
  uint32_t getPacketsRecvErrors() const { return fehler_ - fehlerAb_; }
  void resetStats() { rx_ = tx_ = 0; fehlerAb_ = fehler_; }

 private:
  enum class Stand : uint8_t { Aus, Anmelden, Einstellen, Bereit, Token } stand_ = Stand::Aus;
  enum class Sende : uint8_t { Nichts, Laeuft, Nochmal, Fertig, Kaputt } sende_ = Sende::Nichts;
  static constexpr int kSchlange = 16;
  struct Paket { uint8_t n; int16_t rssi, snr10; uint8_t d[255]; };
  bool raus(uint8_t c, const void* p = nullptr, int n = 0);
  void rahmen(uint8_t c, const uint8_t* p, int n);
  void einstellen();
  void los();

  Leitung* l_ = nullptr;
  Zweitmodem* zweites_ = nullptr;
  bool zweit_ = false;
  const char* token_ = "";
  Paket s_[kSchlange];
  uint8_t vorn_ = 0, hinten_ = 0;
  uint8_t p_[300], befehl_ = 0, lage_ = 0;
  uint16_t len_ = 0, da_ = 0, crc_ = 0;
  uint8_t tx_d_[255];
  int txN_ = 0;
  uint32_t txAb_ = 0, txNeu_ = 0, gehoert_ = 0, frage_ = 0;
  float mhz_ = 0, khz_ = 0;
  uint8_t sf_ = 8, cr_ = 8;
  int8_t dbm_ = 0;
  bool boost_ = false, anzeige_ = false, neu_ = false;
  char version_[33] = "", name_[25] = "";
  uint32_t rx_ = 0, tx_ = 0, fehler_ = 0, fehlerAb_ = 0;
  int16_t rauschen10_ = 0, rssi_ = 0;
  uint16_t akku_ = 0;
  float snr_ = 0;
  Schirm schirm_, holt_;
  uint16_t holtAb_ = 0;
  uint32_t holtSeit_ = 0;
  bool holt = false;
};
