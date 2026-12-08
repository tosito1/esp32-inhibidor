#include "wireless_scanners.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <NimBLEDevice.h>

namespace {
// Contadores ligeros para callback promiscuo (sin asignaciones ni Serial)
volatile uint32_t g_totalPkts  = 0;
volatile uint32_t g_beaconPkts = 0;
volatile uint32_t g_probePkts  = 0;
volatile uint32_t g_dataPkts   = 0;
volatile uint32_t g_deauthPkts = 0;

void IRAM_ATTR wifiPromiscuousCb(void* buf, wifi_promiscuous_pkt_type_t type) {
    if (!buf) return;
    g_totalPkts++;
    if (type == WIFI_PKT_DATA) {
        g_dataPkts++;
        return;
    }
    if (type == WIFI_PKT_MGMT) {
        const auto* pkt = static_cast<const wifi_promiscuous_pkt_t*>(buf);
        if (pkt->rx_ctrl.sig_len >= 2) {
            const uint8_t frameCtrl = pkt->payload[0];
            const uint8_t subtype = (frameCtrl >> 4) & 0x0F;
            if (subtype == 0x08) {
                g_beaconPkts++;
            } else if (subtype == 0x04) {
                g_probePkts++;
            } else if (subtype == 0x0C || subtype == 0x0A) {
                // 0x0C = Deauthentication, 0x0A = Disassociation
                g_deauthPkts++;
            }
        }
    }
}
void sanitizeJsonStr(char* dst, size_t dstLen, const char* src) {
    size_t j = 0;
    for (size_t i = 0; src[i] != '\0' && j + 1 < dstLen; ++i) {
        char c = src[i];
        if (c == '"' || c == '\\') c = '_';
        if (static_cast<uint8_t>(c) < 32 || static_cast<uint8_t>(c) > 126) c = '?';
        dst[j++] = c;
    }
    dst[j] = '\0';
}

const char* decodeVendor(const NimBLEAdvertisedDevice* dev) {
    if (!dev || !dev->haveManufacturerData()) return "";
    std::string md = dev->getManufacturerData();
    if (md.size() < 2) return "";
    const uint16_t cid = static_cast<uint16_t>(static_cast<uint8_t>(md[0])) |
                         (static_cast<uint16_t>(static_cast<uint8_t>(md[1])) << 8);
    switch (cid) {
        case 0x004C: return "Apple";
        case 0x0006: return "Microsoft";
        case 0x0075: return "Samsung";
        case 0x00E0: return "Google";
        case 0x038F: return "Xiaomi";
        case 0x012D: return "Sony";
        case 0x009E: return "Bose";
        case 0x0087: return "Garmin";
        case 0x0171: return "Amazon";
        case 0x0059: return "Nordic";
        case 0x02E5: return "Espressif";
        case 0x027D: return "Huawei";
        case 0x067C: return "Tile";
        case 0x000F: return "Broadcom";
        case 0x0057: return "Harman/JBL";
        default:     return "";
    }
}

const char* detectTrackerTag(const NimBLEAdvertisedDevice* dev) {
    if (!dev) return "";
    if (dev->haveManufacturerData()) {
        std::string md = dev->getManufacturerData();
        if (md.size() >= 3) {
            const uint8_t b0 = static_cast<uint8_t>(md[0]);
            const uint8_t b1 = static_cast<uint8_t>(md[1]);
            const uint8_t b2 = static_cast<uint8_t>(md[2]);
            if (b0 == 0x4C && b1 == 0x00 && b2 == 0x12) {
                return "Apple FindMy";
            }
        }
    }
    if (dev->haveServiceUUID()) {
        std::string uuid = dev->getServiceUUID().toString();
        for (char& c : uuid) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        if (uuid.find("feed") != std::string::npos) return "Tile";
        if (uuid.find("fd5a") != std::string::npos) return "SmartTag";
        if (uuid.find("fd6f") != std::string::npos) return "Exposure";
    }
    return "";
}
} // namespace

const char* WirelessScanners::authModeToStr(uint8_t mode) {
    switch (mode) {
        case WIFI_AUTH_OPEN:            return "OPEN";
        case WIFI_AUTH_WEP:             return "WEP";
        case WIFI_AUTH_WPA_PSK:         return "WPA";
        case WIFI_AUTH_WPA2_PSK:        return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK:    return "WPA/2";
        case WIFI_AUTH_WPA3_PSK:        return "WPA3";
        case WIFI_AUTH_WPA2_WPA3_PSK:   return "WPA2/3";
        default:                        return "OTHER";
    }
}

bool WirelessScanners::startWifiScan() {
    if (_wifiScanning) return true;
    WiFi.scanDelete();
    int16_t res = WiFi.scanNetworks(true, true);
    if (res == WIFI_SCAN_RUNNING) {
        _wifiScanning = true;
        return true;
    }
    return false;
}

void WirelessScanners::tick() {
    const uint32_t now = millis();
    if (_pktMonActive && (now - _lastPpsMs) >= 1000) {
        uint32_t curTotal = g_totalPkts;
        _pps = curTotal - _lastTotalPkts;
        _lastTotalPkts = curTotal;
        _lastPpsMs = now;
    }

    if (!_wifiScanning) return;

    int16_t n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) return;

    _wifiScanning = false;
    _wifiCount = 0;
    if (n > 0) {
        for (int16_t i = 0; i < n && _wifiCount < MAX_WIFI_NETS; ++i) {
            WifiNetInfo& info = _wifiNets[_wifiCount++];
            String ssid = WiFi.SSID(i);
            if (ssid.length() == 0) {
                strncpy(info.ssid, "<Oculta>", sizeof(info.ssid));
            } else {
                sanitizeJsonStr(info.ssid, sizeof(info.ssid), ssid.c_str());
            }
            strncpy(info.bssid, WiFi.BSSIDstr(i).c_str(), sizeof(info.bssid) - 1);
            info.bssid[sizeof(info.bssid) - 1] = '\0';
            info.rssi = WiFi.RSSI(i);
            info.channel = WiFi.channel(i);
            info.auth = authModeToStr(WiFi.encryptionType(i));
        }
        _wifiLastScanMs = millis();
    }
    WiFi.scanDelete();
}

size_t WirelessScanners::writeWifiJson(char* buf, size_t len) const {
    size_t pos = snprintf(buf, len, "{\"scanning\":%s,\"count\":%u,\"nets\":[",
                          _wifiScanning ? "true" : "false", _wifiCount);
    for (uint8_t i = 0; i < _wifiCount && pos < len - 120; ++i) {
        const WifiNetInfo& w = _wifiNets[i];
        pos += snprintf(buf + pos, len - pos,
                        "%s{\"ssid\":\"%s\",\"bssid\":\"%s\",\"ch\":%ld,\"rssi\":%ld,\"auth\":\"%s\"}",
                        i == 0 ? "" : ",",
                        w.ssid, w.bssid,
                        static_cast<long>(w.channel),
                        static_cast<long>(w.rssi),
                        w.auth);
    }
    pos += snprintf(buf + pos, len - pos, "]}");
    return pos;
}

void WirelessScanners::setPacketMonitor(bool enabled) {
    if (enabled == _pktMonActive) return;
    _pktMonActive = enabled;
    if (enabled) {
        resetPacketMonitor();
        wifi_promiscuous_filter_t filt{};
        filt.filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA;
        esp_wifi_set_promiscuous_filter(&filt);
        esp_wifi_set_promiscuous_rx_cb(&wifiPromiscuousCb);
        esp_wifi_set_promiscuous(true);
    } else {
        esp_wifi_set_promiscuous(false);
        esp_wifi_set_promiscuous_rx_cb(nullptr);
    }
}

void WirelessScanners::resetPacketMonitor() {
    g_totalPkts = 0;
    g_beaconPkts = 0;
    g_probePkts = 0;
    g_dataPkts = 0;
    g_deauthPkts = 0;
    _pps = 0;
    _lastTotalPkts = 0;
    _lastPpsMs = millis();
}

size_t WirelessScanners::writePacketMonitorJson(char* buf, size_t len) const {
    uint8_t primaryCh = 0;
    wifi_second_chan_t secondCh = WIFI_SECOND_CHAN_NONE;
    esp_wifi_get_channel(&primaryCh, &secondCh);

    return snprintf(
        buf, len,
        "{\"active\":%s,\"ch\":%u,\"pps\":%lu,\"total\":%lu,\"beacons\":%lu,\"probes\":%lu,\"data\":%lu,\"deauth\":%lu}",
        _pktMonActive ? "true" : "false",
        primaryCh,
        static_cast<unsigned long>(_pps),
        static_cast<unsigned long>(g_totalPkts),
        static_cast<unsigned long>(g_beaconPkts),
        static_cast<unsigned long>(g_probePkts),
        static_cast<unsigned long>(g_dataPkts),
        static_cast<unsigned long>(g_deauthPkts)
    );
}

void WirelessScanners::ensureBleInit() {
    if (!_bleInited) {
        NimBLEDevice::init("");
        _bleInited = true;
    }
}

bool WirelessScanners::runBleScan(uint32_t durationSec) {
    ensureBleInit();
    NimBLEScan* scan = NimBLEDevice::getScan();
    scan->setActiveScan(false);
    scan->setInterval(100);
    scan->setWindow(80);

    NimBLEScanResults results = scan->getResults(durationSec * 1000, false);
    _bleCount = 0;
    const int total = results.getCount();
    for (int i = 0; i < total && _bleCount < MAX_BLE_DEVS; ++i) {
        const NimBLEAdvertisedDevice* dev = results.getDevice(i);
        if (!dev) continue;
        BleDevInfo& info = _bleDevs[_bleCount++];

        if (dev->haveName() && !dev->getName().empty()) {
            sanitizeJsonStr(info.name, sizeof(info.name), dev->getName().c_str());
        } else {
            strncpy(info.name, "(Sin nombre)", sizeof(info.name));
        }
        std::string macStr = dev->getAddress().toString();
        strncpy(info.mac, macStr.c_str(), sizeof(info.mac) - 1);
        info.mac[sizeof(info.mac) - 1] = '\0';
        info.rssi = dev->getRSSI();
        info.vendor = decodeVendor(dev);
        info.trackerTag = detectTrackerTag(dev);
    }
    scan->clearResults();
    _bleLastScanMs = millis();
    return true;
}

bool WirelessScanners::trackBleMac(const char* targetMac, int& rssiOut) {
    rssiOut = -120;
    if (!targetMac || targetMac[0] == '\0') return false;
    ensureBleInit();

    NimBLEScan* scan = NimBLEDevice::getScan();
    scan->setActiveScan(false);
    scan->setInterval(80);
    scan->setWindow(80);

    NimBLEScanResults results = scan->getResults(1100, false);
    bool found = false;
    const int total = results.getCount();
    for (int i = 0; i < total; ++i) {
        const NimBLEAdvertisedDevice* dev = results.getDevice(i);
        if (!dev) continue;
        if (strcasecmp(dev->getAddress().toString().c_str(), targetMac) == 0) {
            rssiOut = dev->getRSSI();
            found = true;
            break;
        }
    }
    scan->clearResults();
    return found;
}

size_t WirelessScanners::writeBleJson(char* buf, size_t len) const {
    size_t pos = snprintf(buf, len, "{\"count\":%u,\"devs\":[", _bleCount);
    for (uint8_t i = 0; i < _bleCount && pos < len - 150; ++i) {
        const BleDevInfo& d = _bleDevs[i];
        pos += snprintf(buf + pos, len - pos,
                        "%s{\"name\":\"%s\",\"mac\":\"%s\",\"rssi\":%d,\"vendor\":\"%s\",\"tag\":\"%s\"}",
                        i == 0 ? "" : ",",
                        d.name, d.mac, d.rssi, d.vendor, d.trackerTag);
    }
    pos += snprintf(buf + pos, len - pos, "]}");
    return pos;
}
