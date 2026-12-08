#pragma once
#include <Arduino.h>

struct WifiNetInfo {
    char ssid[33];
    char bssid[18];
    int32_t rssi;
    int32_t channel;
    const char* auth;
};

struct BleDevInfo {
    char name[28];
    char mac[18];
    int rssi;
    const char* vendor;
    const char* trackerTag; // "" o "Apple FindMy" / "Tile" / "SmartTag"
};

class WirelessScanners {
public:
    void tick();

    // Wi-Fi scanner (asíncrono) + Packet Monitor / Deauth Detector (IDS pasivo)
    bool startWifiScan();
    bool isWifiScanning() const { return _wifiScanning; }
    size_t writeWifiJson(char* buf, size_t len) const;

    void setPacketMonitor(bool enabled);
    bool isPacketMonitorActive() const { return _pktMonActive; }
    void resetPacketMonitor();
    size_t writePacketMonitorJson(char* buf, size_t len) const;

    // BLE scanner pasivo (bajo demanda) + buscador de señal por MAC
    bool runBleScan(uint32_t durationSec = 3);
    bool trackBleMac(const char* targetMac, int& rssiOut);
    size_t writeBleJson(char* buf, size_t len) const;

private:
    static const char* authModeToStr(uint8_t mode);
    void ensureBleInit();

    static constexpr uint8_t MAX_WIFI_NETS = 20;
    static constexpr uint8_t MAX_BLE_DEVS  = 24;

    WifiNetInfo _wifiNets[MAX_WIFI_NETS]{};
    uint8_t _wifiCount = 0;
    bool _wifiScanning = false;
    uint32_t _wifiLastScanMs = 0;

    bool _pktMonActive = false;
    uint32_t _lastPpsMs = 0;
    uint32_t _pps = 0;
    uint32_t _lastTotalPkts = 0;

    BleDevInfo _bleDevs[MAX_BLE_DEVS]{};
    uint8_t _bleCount = 0;
    bool _bleInited = false;
    uint32_t _bleLastScanMs = 0;
};
