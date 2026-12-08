#include "cc1101_rx.h"

namespace {
// Registros de configuración CC1101 (cristal estándar de 26 MHz)
constexpr uint8_t REG_IOCFG2   = 0x00;
constexpr uint8_t REG_IOCFG0   = 0x02;
constexpr uint8_t REG_PKTCTRL0 = 0x08;
constexpr uint8_t REG_FSCTRL1  = 0x0B;
constexpr uint8_t REG_FREQ2    = 0x0D;
constexpr uint8_t REG_FREQ1    = 0x0E;
constexpr uint8_t REG_FREQ0    = 0x0F;
constexpr uint8_t REG_MDMCFG4  = 0x10;
constexpr uint8_t REG_MDMCFG3  = 0x11;
constexpr uint8_t REG_MDMCFG2  = 0x12;
constexpr uint8_t REG_MCSM0    = 0x18;
constexpr uint8_t REG_FOCCFG   = 0x19;
constexpr uint8_t REG_AGCCTRL2 = 0x1B;
constexpr uint8_t REG_AGCCTRL1 = 0x1C;
constexpr uint8_t REG_AGCCTRL0 = 0x1D;
constexpr uint8_t REG_FREND1   = 0x21;
constexpr uint8_t REG_FREND0   = 0x22;
constexpr uint8_t REG_FSCAL3   = 0x23;
constexpr uint8_t REG_FSCAL2   = 0x24;
constexpr uint8_t REG_FSCAL1   = 0x25;
constexpr uint8_t REG_FSCAL0   = 0x26;

// Registros de estado (lectura con bits 0xC0: READ | BURST)
constexpr uint8_t STAT_PARTNUM = 0x30;
constexpr uint8_t STAT_VERSION = 0x31;
constexpr uint8_t STAT_LQI     = 0x33;
constexpr uint8_t STAT_RSSI    = 0x34;

// Strobes (solo reset, idle, calibración y RX)
constexpr uint8_t STROBE_SRES  = 0x30;
constexpr uint8_t STROBE_SRX   = 0x34;
constexpr uint8_t STROBE_SIDLE = 0x36;
constexpr uint8_t STROBE_SFRX  = 0x3A;

constexpr double CC1101_XTAL_MHZ = 26.0;
} // namespace

bool Cc1101Rx::begin(SPIClass& spi, float freqMhz) {
    _spi = &spi;
    pinMode(_csn, OUTPUT);
    digitalWrite(_csn, HIGH);

    resetChip();

    _partNum = readStatusReg(STAT_PARTNUM);
    _version = readStatusReg(STAT_VERSION);

    // Un CC1101 genuino/compatible responde con VERSION 0x14 (o 0x04 / 0x07), nunca 0x00 ni 0xFF
    if (_version == 0x00 || _version == 0xFF) {
        return false;
    }

    // Configuración optimizada para recepción RSSI / ASK-OOK en Sub-GHz
    writeReg(REG_IOCFG2, 0x0D);   // Serial data output
    writeReg(REG_IOCFG0, 0x0D);   // Serial data output
    writeReg(REG_PKTCTRL0, 0x32); // Modo asíncrono serie (sin filtrado de paquete)
    writeReg(REG_FSCTRL1, 0x06);  // IF frequency
    writeReg(REG_MDMCFG4, 0x77);  // RX BW ~232 kHz (amplio para captar mandos 433 MHz)
    writeReg(REG_MDMCFG3, 0x83);
    writeReg(REG_MDMCFG2, 0x30);  // Modulación ASK/OOK, sin sync word
    writeReg(REG_MCSM0, 0x18);    // Autocalibrar al pasar de IDLE a RX
    writeReg(REG_FOCCFG, 0x16);
    writeReg(REG_AGCCTRL2, 0x03);
    writeReg(REG_AGCCTRL1, 0x00);
    writeReg(REG_AGCCTRL0, 0x91);
    writeReg(REG_FREND1, 0x56);
    writeReg(REG_FREND0, 0x11);
    writeReg(REG_FSCAL3, 0xE9);
    writeReg(REG_FSCAL2, 0x2A);
    writeReg(REG_FSCAL1, 0x00);
    writeReg(REG_FSCAL0, 0x1F);

    setFrequencyMhz(freqMhz);
    enterRx();
    return true;
}

void Cc1101Rx::resetChip() {
    digitalWrite(_csn, HIGH);
    delayMicroseconds(30);
    digitalWrite(_csn, LOW);
    delayMicroseconds(30);
    digitalWrite(_csn, HIGH);
    delayMicroseconds(45);
    strobe(STROBE_SRES);
    delay(2);
}

void Cc1101Rx::setFrequencyMhz(float freqMhz) {
    if (!_spi) return;
    enterIdle();
    const uint32_t freqReg = static_cast<uint32_t>((static_cast<double>(freqMhz) * 65536.0) / CC1101_XTAL_MHZ);
    writeReg(REG_FREQ2, (freqReg >> 16) & 0xFF);
    writeReg(REG_FREQ1, (freqReg >> 8) & 0xFF);
    writeReg(REG_FREQ0, freqReg & 0xFF);
}

void Cc1101Rx::enterRx() {
    if (!_spi) return;
    strobe(STROBE_SFRX);
    strobe(STROBE_SRX);
}

void Cc1101Rx::enterIdle() {
    if (!_spi) return;
    strobe(STROBE_SIDLE);
}

int Cc1101Rx::readRssiDbm() {
    if (!_spi) return -120;
    const uint8_t raw = readStatusReg(STAT_RSSI);
    const int signedVal = (raw >= 128) ? (static_cast<int>(raw) - 256) : static_cast<int>(raw);
    return (signedVal / 2) - 74;
}

int Cc1101Rx::readLqi() {
    if (!_spi) return 0;
    return static_cast<int>(readStatusReg(STAT_LQI) & 0x7F);
}

void Cc1101Rx::strobe(uint8_t cmd) {
    _spi->beginTransaction(SPISettings(_spiHz, MSBFIRST, SPI_MODE0));
    digitalWrite(_csn, LOW);
    delayMicroseconds(2);
    _spi->transfer(cmd);
    digitalWrite(_csn, HIGH);
    _spi->endTransaction();
}

void Cc1101Rx::writeReg(uint8_t addr, uint8_t value) {
    _spi->beginTransaction(SPISettings(_spiHz, MSBFIRST, SPI_MODE0));
    digitalWrite(_csn, LOW);
    delayMicroseconds(2);
    _spi->transfer(addr & 0x3F);
    _spi->transfer(value);
    digitalWrite(_csn, HIGH);
    _spi->endTransaction();
}

uint8_t Cc1101Rx::readStatusReg(uint8_t addr) {
    _spi->beginTransaction(SPISettings(_spiHz, MSBFIRST, SPI_MODE0));
    digitalWrite(_csn, LOW);
    delayMicroseconds(2);
    _spi->transfer(addr | 0xC0); // READ + BURST requerido por datasheet CC1101 para registros de estado
    uint8_t val = _spi->transfer(0x00);
    digitalWrite(_csn, HIGH);
    _spi->endTransaction();
    return val;
}
