#pragma once
#include <Arduino.h>
#include <SPI.h>

// ============================================================================
// Driver ligero SPI para CC1101 (estrictamente SOLO RECEPCIÓN / RX)
// Comparte el bus SPI con los 3 NRF24L01+ mediante beginTransaction/endTransaction
// sin reinicializar SPI ni provocar colisiones en la protoboard.
// ============================================================================

class Cc1101Rx {
public:
    Cc1101Rx(int8_t csnPin, uint32_t spiHz) : _csn(csnPin), _spiHz(spiHz) {}

    bool begin(SPIClass& spi, float freqMhz);
    void setFrequencyMhz(float freqMhz);
    void enterRx();
    void enterIdle();

    int readRssiDbm();
    int readLqi();
    uint8_t getVersion() const { return _version; }
    uint8_t getPartNum() const { return _partNum; }

private:
    void strobe(uint8_t cmd);
    void writeReg(uint8_t addr, uint8_t value);
    uint8_t readStatusReg(uint8_t addr);
    void resetChip();

    SPIClass* _spi = nullptr;
    int8_t _csn;
    uint32_t _spiHz;
    uint8_t _version = 0;
    uint8_t _partNum = 0;
};
