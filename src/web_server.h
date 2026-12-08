#pragma once
#include <Arduino.h>
#include "rf_manager.h"
#include "wireless_scanners.h"
#include "csi_detector.h"

class RfWebServer {
public:
    RfWebServer(RfManager& rf, WirelessScanners& scanners, CsiDetector& csi)
        : _rf(rf), _scanners(scanners), _csi(csi) {}
    void begin();
    void handleClient();

private:
    RfManager& _rf;
    WirelessScanners& _scanners;
    CsiDetector& _csi;
};
