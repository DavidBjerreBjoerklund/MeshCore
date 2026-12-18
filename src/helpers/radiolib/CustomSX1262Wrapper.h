#pragma once

#include "CustomSX1262.h"
#include "RadioLibWrappers.h"
#include "SX126xReset.h"

#ifndef USE_SX1262
#define USE_SX1262
#endif

class CustomSX1262Wrapper : public RadioLibWrapper {
#if defined(WIO_TRACKER_L1)
protected:
  int16_t applyTxPower(int8_t dbm) override {
    auto* radio = static_cast<CustomSX1262*>(_radio);
    int16_t status = radio->setDio2AsRfSwitch(SX126X_DIO2_AS_RF_SWITCH);
    if (status != RADIOLIB_ERR_NONE) return status;
    status = radio->setCurrentLimit(SX126X_CURRENT_LIMIT);
    if (status != RADIOLIB_ERR_NONE) return status;
    status = radio->setOutputPower(dbm);
    if (status != RADIOLIB_ERR_NONE) return status;
    // RadioLib restores the previous OCP register after setting the PA.
    // Reassert the board-specific value and verify the actual register.
    status = radio->setCurrentLimit(SX126X_CURRENT_LIMIT);
    if (status != RADIOLIB_ERR_NONE) return status;
    uint8_t ocp = 0;
    status = radio->readRegister(RADIOLIB_SX126X_REG_OCP_CONFIGURATION, &ocp, 1);
    if (status != RADIOLIB_ERR_NONE) return status;
    return ocp == static_cast<uint8_t>(SX126X_CURRENT_LIMIT / 2.5f)
        ? RADIOLIB_ERR_NONE : RADIOLIB_ERR_SPI_CMD_FAILED;
  }
#endif
public:
  CustomSX1262Wrapper(CustomSX1262& radio, mesh::MainBoard& board) : RadioLibWrapper(radio, board) { }

  void setParams(float freq, float bw, uint8_t sf, uint8_t cr) override {
    ((CustomSX1262 *)_radio)->setFrequency(freq);
    ((CustomSX1262 *)_radio)->setSpreadingFactor(sf);
    ((CustomSX1262 *)_radio)->setBandwidth(bw);
    ((CustomSX1262 *)_radio)->setCodingRate(cr);
    updatePreamble(sf);
    PacketMillis pm = calcMaxPacketMillis(sf, bw, cr, preambleLengthForSF(sf));
    ((CustomSX1262 *)_radio)->setPreambleMillis(pm.preambleMillis);
    ((CustomSX1262 *)_radio)->setMaxPayloadMillis(pm.payloadMillis);
  }

  bool lastRxHadCRC() override {
    bool crc = true;
    ((CustomSX1262 *)_radio)->getLoRaRxHeaderInfo(NULL, &crc);
    return crc;
  }
  bool isReceivingPacket() override { 
    return ((CustomSX1262 *)_radio)->isReceiving();
  }
  float getCurrentRSSI() override {
    return ((CustomSX1262 *)_radio)->getRSSI(false);
  }
  float getLastRSSI() const override { return ((CustomSX1262 *)_radio)->getRSSI(); }
  float getLastSNR() const override { return ((CustomSX1262 *)_radio)->getSNR(); }

  float packetScore(float snr, int packet_len) override {
    int sf = ((CustomSX1262 *)_radio)->spreadingFactor;
    return packetScoreInt(snr, sf, packet_len);
  }
  uint8_t getSpreadingFactor() const override { return ((CustomSX1262 *)_radio)->spreadingFactor; }
  virtual void powerOff() override {
    ((CustomSX1262 *)_radio)->sleep(false);
  }

  bool supportsRxBoostedGain() const override { return true; }
  bool setRxBoostedGainMode(bool en) override {
    return ((CustomSX1262 *)_radio)->setRxBoostedGainMode(en) == RADIOLIB_ERR_NONE;
  }
  bool getRxBoostedGainMode() const override {
    return ((CustomSX1262 *)_radio)->getRxBoostedGainMode();
  }

  void doResetAGC() override { sx126xResetAGC((SX126x *)_radio, getRxBoostedGainMode()); }
};
