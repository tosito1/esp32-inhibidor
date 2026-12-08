#pragma once
#include <Arduino.h>
#include "config.h"

struct NrfStatus {
    bool connected;
    bool isPlusVariant;
    int8_t cePin;
    int8_t csnPin;
    const char* label;
};

struct Cc1101Status {
    bool connected;
    float freqMhz;
    int rssiDbm;
    int peakRssiDbm;
    int minRssiDbm;
    int lqi;
    bool rxEnabled;
};

class RfManager {
public:
    void begin();
    void rescanHardware();
    void tick();

    // Control de modos (siempre solo RX / pasivo)
    void setSpectrumRunning(bool running);
    bool isSpectrumRunning() const { return _spectrumRunning; }
    void resetSpectrumPeak();

    void setCc1101RxEnabled(bool enabled);
    bool setCc1101Freq(float mhz);
    void resetCc1101Peak();
    float runCc1101AutoScan(int& bestRssiOut);

    // Monitor de canal fijo 2.4 GHz (alta velocidad sobre 1 canal)
    void setChannelMonitor(bool enabled, uint8_t channel);
    bool isChannelMonitorActive() const { return _chMonActive; }
    size_t writeChannelMonitorJson(char* buf, size_t len) const;

    // Consultas de estado
    const NrfStatus& getNrfStatus(uint8_t index) const { return _nrfStatus[index]; }
    const Cc1101Status& getCc1101Status() const { return _ccStatus; }
    uint8_t getActiveNrfCount() const { return _activeNrfCount; }

    // Datos de espectro 2.4 GHz (0..100 intensidad suavizada y pico)
    const uint8_t* getSpectrumCurrent() const { return _specCurrent; }
    const uint8_t* getSpectrumPeak() const { return _specPeak; }
    uint32_t getSweepCount() const { return _sweepCount; }

    // Serialización JSON sin fragmentar heap (buffer fijo)
    size_t writeStatusJson(char* buf, size_t len) const;
    size_t writeSpectrumJson(char* buf, size_t len) const;
    size_t writeCc1101Json(char* buf, size_t len) const;

private:
    void deselectAllSpi();
    void initNrfModules();
    void initCc1101Module();
    void stepSpectrumScan();
    void stepChannelMonitor();
    void stepCc1101Sample();

    NrfStatus _nrfStatus[3]{};
    Cc1101Status _ccStatus{};

    uint8_t _activeNrfIndices[3]{};
    uint8_t _activeNrfCount = 0;

    bool _spectrumRunning = true;
    uint8_t _scanStep = 0;
    uint8_t _specCurrent[NRF_NUM_CHANNELS]{};
    uint8_t _specPeak[NRF_NUM_CHANNELS]{};
    uint32_t _sweepCount = 0;

    bool _chMonActive = false;
    uint8_t _chMonChannel = 37; // 2437 MHz (Wi-Fi Ch 6)
    uint8_t _chMonDutyPct = 0;
    uint8_t _chMonPeakPct = 0;
    uint32_t _chMonHits = 0;
    uint32_t _chMonSamples = 0;

    uint32_t _lastCcSampleMs = 0;
    uint32_t _lastSpecStepMs = 0;
};
