#include "rf_manager.h"
#include "pins.h"
#include "cc1101_rx.h"
#include <SPI.h>
#include <RF24.h>

namespace {
RF24 nrfRadios[3] = {
    RF24(PIN_NRF1_CE, PIN_NRF1_CSN, RF_SPI_SPEED_HZ),
    RF24(PIN_NRF2_CE, PIN_NRF2_CSN, RF_SPI_SPEED_HZ),
    RF24(PIN_NRF3_CE, PIN_NRF3_CSN, RF_SPI_SPEED_HZ),
};
Cc1101Rx cc1101(PIN_CC1101_CSN, RF_SPI_SPEED_HZ);
} // namespace

void RfManager::deselectAllSpi() {
    // Asegurar que TODOS los CSN estén en HIGH antes de inicializar ningún chip
    // para evitar colisiones en el bus SPI compartido en la protoboard.
    const int8_t csnPins[] = {PIN_NRF1_CSN, PIN_NRF2_CSN, PIN_NRF3_CSN, PIN_CC1101_CSN};
    for (int8_t pin : csnPins) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, HIGH);
    }

    const int8_t cePins[] = {PIN_NRF1_CE, PIN_NRF2_CE, PIN_NRF3_CE};
    for (int8_t pin : cePins) {
        pinMode(pin, OUTPUT);
        digitalWrite(pin, LOW);
    }
}

void RfManager::begin() {
    _nrfStatus[0] = {false, false, PIN_NRF1_CE, PIN_NRF1_CSN, "NRF24 #1 (Antena larga)"};
    _nrfStatus[1] = {false, false, PIN_NRF2_CE, PIN_NRF2_CSN, "NRF24 #2 (Antena larga)"};
    _nrfStatus[2] = {false, false, PIN_NRF3_CE, PIN_NRF3_CSN, "NRF24 #3 (Antena corta)"};

    _ccStatus = {false, CC1101_DEFAULT_MHZ, -120, -120, 0, 0, true};

    deselectAllSpi();
    SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI);

    rescanHardware();
}

void RfManager::rescanHardware() {
    deselectAllSpi();
    delay(5);
    initNrfModules();
    initCc1101Module();
    resetSpectrumPeak();
    resetCc1101Peak();
}

void RfManager::initNrfModules() {
    _activeNrfCount = 0;

    for (uint8_t i = 0; i < 3; ++i) {
        deselectAllSpi();
        bool ok = nrfRadios[i].begin(&SPI);
        if (ok && nrfRadios[i].isChipConnected()) {
            nrfRadios[i].setAutoAck(false);
            nrfRadios[i].setPALevel(RF24_PA_MIN); // Seguro: solo recepción
            nrfRadios[i].setDataRate(RF24_1MBPS);
            nrfRadios[i].setCRCLength(RF24_CRC_DISABLED);
            nrfRadios[i].stopListening();

            _nrfStatus[i].connected = true;
            _nrfStatus[i].isPlusVariant = nrfRadios[i].isPVariant();
            _activeNrfIndices[_activeNrfCount++] = i;

            Serial.printf("[RF] %s OK (nRF24L01%s)\n",
                          _nrfStatus[i].label,
                          _nrfStatus[i].isPlusVariant ? "+" : "");
        } else {
            _nrfStatus[i].connected = false;
            _nrfStatus[i].isPlusVariant = false;
            Serial.printf("[RF] %s NO RESPONDE en SPI\n", _nrfStatus[i].label);
        }
    }
}

void RfManager::initCc1101Module() {
    deselectAllSpi();

    if (cc1101.begin(SPI, _ccStatus.freqMhz)) {
        _ccStatus.connected = true;
        _ccStatus.rxEnabled = true;
        Serial.printf("[RF] CC1101 OK (ver=0x%02X) en %.2f MHz (modo SOLO RX)\n",
                      cc1101.getVersion(), _ccStatus.freqMhz);
    } else {
        _ccStatus.connected = false;
        _ccStatus.rxEnabled = false;
        Serial.println("[RF] CC1101 NO RESPONDE en SPI (verifica 3.3 V y cableado)");
    }
}

void RfManager::tick() {
    const uint32_t now = millis();

    // 1) Monitor de canal fijo o barrido de espectro 2.4 GHz no bloqueante
    if (_activeNrfCount > 0 && (now - _lastSpecStepMs) >= 4) {
        _lastSpecStepMs = now;
        if (_chMonActive) {
            stepChannelMonitor();
        } else if (_spectrumRunning) {
            stepSpectrumScan();
        }
    }

    // 2) Muestreo RSSI en Sub-GHz (CC1101 solo RX)
    if (_ccStatus.connected && _ccStatus.rxEnabled && (now - _lastCcSampleMs) >= CC1101_SAMPLE_MS) {
        _lastCcSampleMs = now;
        stepCc1101Sample();
    }
}

void RfManager::stepSpectrumScan() {
    // Repartimos los 126 canales equitativamente entre los NRF24 activos (1, 2 o 3)
    const uint8_t stride = (NRF_NUM_CHANNELS + _activeNrfCount - 1) / _activeNrfCount;

    // Hacemos 6 pasos por tick (~1 ms total) para no bloquear nunca el servidor HTTP
    constexpr uint8_t STEPS_PER_TICK = 6;
    for (uint8_t iter = 0; iter < STEPS_PER_TICK; ++iter) {
        if (_scanStep >= stride) {
            _scanStep = 0;
            _sweepCount++;
        }

        // Configurar canal y arrancar escucha en paralelo en todos los NRF24 activos
        for (uint8_t k = 0; k < _activeNrfCount; ++k) {
            uint8_t ch = k * stride + _scanStep;
            if (ch < NRF_NUM_CHANNELS) {
                uint8_t idx = _activeNrfIndices[k];
                nrfRadios[idx].setChannel(ch);
                nrfRadios[idx].startListening();
            }
        }

        delayMicroseconds(NRF_DWELL_US);

        // Leer RPD/Carrier en paralelo y detener escucha
        for (uint8_t k = 0; k < _activeNrfCount; ++k) {
            uint8_t ch = k * stride + _scanStep;
            if (ch < NRF_NUM_CHANNELS) {
                uint8_t idx = _activeNrfIndices[k];
                bool hit = _nrfStatus[idx].isPlusVariant
                               ? nrfRadios[idx].testRPD()
                               : nrfRadios[idx].testCarrier();
                nrfRadios[idx].stopListening();

                // Suavizado exponencial rápido para visualización fluida (0..100)
                uint8_t prev = _specCurrent[ch];
                uint8_t next = hit
                                   ? static_cast<uint8_t>((prev + 34 > 100) ? 100 : (prev + 34))
                                   : static_cast<uint8_t>((prev * 7) / 10);
                _specCurrent[ch] = next;
                if (next > _specPeak[ch]) {
                    _specPeak[ch] = next;
                }
            }
        }

        _scanStep++;
    }
}

void RfManager::stepChannelMonitor() {
    const uint8_t idx = _activeNrfIndices[0];
    nrfRadios[idx].setChannel(_chMonChannel);

    constexpr uint8_t SAMPLES = 25;
    uint8_t hits = 0;
    for (uint8_t i = 0; i < SAMPLES; ++i) {
        nrfRadios[idx].startListening();
        delayMicroseconds(135);
        bool hit = _nrfStatus[idx].isPlusVariant
                       ? nrfRadios[idx].testRPD()
                       : nrfRadios[idx].testCarrier();
        nrfRadios[idx].stopListening();
        if (hit) hits++;
    }

    _chMonDutyPct = static_cast<uint8_t>((hits * 100) / SAMPLES);
    if (_chMonDutyPct > _chMonPeakPct) _chMonPeakPct = _chMonDutyPct;
    _chMonHits += hits;
    _chMonSamples += SAMPLES;
}

void RfManager::setChannelMonitor(bool enabled, uint8_t channel) {
    if (channel >= NRF_NUM_CHANNELS) channel = NRF_NUM_CHANNELS - 1;
    _chMonActive = enabled;
    _chMonChannel = channel;
    _chMonDutyPct = 0;
    _chMonPeakPct = 0;
    _chMonHits = 0;
    _chMonSamples = 0;
}

size_t RfManager::writeChannelMonitorJson(char* buf, size_t len) const {
    return snprintf(
        buf, len,
        "{\"active\":%s,\"ch\":%u,\"mhz\":%u,\"duty\":%u,\"peak\":%u,\"hits\":%lu,\"samples\":%lu}",
        _chMonActive ? "true" : "false",
        _chMonChannel,
        2400u + _chMonChannel,
        _chMonDutyPct,
        _chMonPeakPct,
        static_cast<unsigned long>(_chMonHits),
        static_cast<unsigned long>(_chMonSamples)
    );
}

float RfManager::runCc1101AutoScan(int& bestRssiOut) {
    bestRssiOut = -120;
    if (!_ccStatus.connected) return _ccStatus.freqMhz;

    const float freqs[] = {315.00f, 433.05f, 433.42f, 433.92f, 868.35f, 915.00f};
    float bestFreq = _ccStatus.freqMhz;

    for (float f : freqs) {
        cc1101.setFrequencyMhz(f);
        cc1101.enterRx();
        delay(22);
        int rssi = cc1101.readRssiDbm();
        if (rssi > bestRssiOut) {
            bestRssiOut = rssi;
            bestFreq = f;
        }
    }

    setCc1101Freq(bestFreq);
    _ccStatus.rssiDbm = bestRssiOut;
    _ccStatus.peakRssiDbm = bestRssiOut;
    return bestFreq;
}

void RfManager::stepCc1101Sample() {
    int rssi = cc1101.readRssiDbm();
    int lqi = cc1101.readLqi();

    _ccStatus.rssiDbm = rssi;
    _ccStatus.lqi = lqi;

    if (rssi > _ccStatus.peakRssiDbm) {
        _ccStatus.peakRssiDbm = rssi;
    }
    if (_ccStatus.minRssiDbm == 0 || rssi < _ccStatus.minRssiDbm) {
        _ccStatus.minRssiDbm = rssi;
    }
}

void RfManager::setSpectrumRunning(bool running) {
    _spectrumRunning = running;
}

void RfManager::resetSpectrumPeak() {
    memset(_specCurrent, 0, sizeof(_specCurrent));
    memset(_specPeak, 0, sizeof(_specPeak));
    _scanStep = 0;
    _sweepCount = 0;
}

void RfManager::setCc1101RxEnabled(bool enabled) {
    if (!_ccStatus.connected) return;
    _ccStatus.rxEnabled = enabled;
    if (enabled) {
        cc1101.enterRx();
    } else {
        cc1101.enterIdle();
    }
}

bool RfManager::setCc1101Freq(float mhz) {
    if (mhz < CC1101_MIN_MHZ || mhz > CC1101_MAX_MHZ) {
        return false;
    }
    _ccStatus.freqMhz = mhz;
    if (_ccStatus.connected) {
        cc1101.setFrequencyMhz(mhz);
        if (_ccStatus.rxEnabled) {
            cc1101.enterRx();
        }
    }
    resetCc1101Peak();
    return true;
}

void RfManager::resetCc1101Peak() {
    _ccStatus.peakRssiDbm = -120;
    _ccStatus.minRssiDbm = 0;
}

size_t RfManager::writeStatusJson(char* buf, size_t len) const {
    return snprintf(
        buf, len,
        "{"
        "\"rxOnly\":true,"
        "\"activeNrf\":%u,"
        "\"spectrumRunning\":%s,"
        "\"nrf\":["
          "{\"id\":1,\"label\":\"%s\",\"ok\":%s,\"plus\":%s,\"ce\":%d,\"csn\":%d},"
          "{\"id\":2,\"label\":\"%s\",\"ok\":%s,\"plus\":%s,\"ce\":%d,\"csn\":%d},"
          "{\"id\":3,\"label\":\"%s\",\"ok\":%s,\"plus\":%s,\"ce\":%d,\"csn\":%d}"
        "],"
        "\"cc1101\":{\"ok\":%s,\"rx\":%s,\"freq\":%.2f,\"rssi\":%d,\"peak\":%d,\"min\":%d,\"lqi\":%d}"
        "}",
        _activeNrfCount,
        _spectrumRunning ? "true" : "false",
        _nrfStatus[0].label, _nrfStatus[0].connected ? "true" : "false", _nrfStatus[0].isPlusVariant ? "true" : "false", _nrfStatus[0].cePin, _nrfStatus[0].csnPin,
        _nrfStatus[1].label, _nrfStatus[1].connected ? "true" : "false", _nrfStatus[1].isPlusVariant ? "true" : "false", _nrfStatus[1].cePin, _nrfStatus[1].csnPin,
        _nrfStatus[2].label, _nrfStatus[2].connected ? "true" : "false", _nrfStatus[2].isPlusVariant ? "true" : "false", _nrfStatus[2].cePin, _nrfStatus[2].csnPin,
        _ccStatus.connected ? "true" : "false",
        _ccStatus.rxEnabled ? "true" : "false",
        _ccStatus.freqMhz,
        _ccStatus.rssiDbm,
        _ccStatus.peakRssiDbm,
        _ccStatus.minRssiDbm,
        _ccStatus.lqi
    );
}

size_t RfManager::writeSpectrumJson(char* buf, size_t len) const {
    size_t pos = snprintf(buf, len, "{\"running\":%s,\"activeNrf\":%u,\"sweeps\":%lu,\"cur\":[",
                          _spectrumRunning ? "true" : "false",
                          _activeNrfCount,
                          static_cast<unsigned long>(_sweepCount));
    for (uint8_t i = 0; i < NRF_NUM_CHANNELS && pos < len - 16; ++i) {
        pos += snprintf(buf + pos, len - pos, i == 0 ? "%u" : ",%u", _specCurrent[i]);
    }
    pos += snprintf(buf + pos, len - pos, "],\"peak\":[");
    for (uint8_t i = 0; i < NRF_NUM_CHANNELS && pos < len - 16; ++i) {
        pos += snprintf(buf + pos, len - pos, i == 0 ? "%u" : ",%u", _specPeak[i]);
    }
    pos += snprintf(buf + pos, len - pos, "]}");
    return pos;
}

size_t RfManager::writeCc1101Json(char* buf, size_t len) const {
    return snprintf(
        buf, len,
        "{\"ok\":%s,\"rx\":%s,\"freq\":%.2f,\"rssi\":%d,\"peak\":%d,\"min\":%d,\"lqi\":%d}",
        _ccStatus.connected ? "true" : "false",
        _ccStatus.rxEnabled ? "true" : "false",
        _ccStatus.freqMhz,
        _ccStatus.rssiDbm,
        _ccStatus.peakRssiDbm,
        _ccStatus.minRssiDbm,
        _ccStatus.lqi
    );
}
