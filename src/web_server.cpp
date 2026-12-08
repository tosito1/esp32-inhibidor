#include "web_server.h"
#include "web_ui.h"
#include <WebServer.h>

namespace {
WebServer server(80);
char jsonBuf[4096];
} // namespace

void RfWebServer::begin() {
    server.on("/", HTTP_GET, []() {
        server.send_P(200, "text/html", WEB_UI_HTML);
    });

    server.on("/api/status", HTTP_GET, [this]() {
        _rf.writeStatusJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/rescan", HTTP_POST, [this]() {
        _rf.rescanHardware();
        _rf.writeStatusJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    // --- Sub-GHz CC1101 ---
    server.on("/api/cc1101", HTTP_GET, [this]() {
        _rf.writeCc1101Json(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/cc1101/freq", HTTP_POST, [this]() {
        if (!server.hasArg("mhz")) {
            server.send(400, "application/json", "{\"error\":\"Falta parametro mhz\"}");
            return;
        }
        float mhz = server.arg("mhz").toFloat();
        if (!_rf.setCc1101Freq(mhz)) {
            server.send(400, "application/json", "{\"error\":\"Frecuencia fuera de rango (300-928 MHz)\"}");
            return;
        }
        _rf.writeCc1101Json(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/cc1101/reset", HTTP_POST, [this]() {
        _rf.resetCc1101Peak();
        server.send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/cc1101/autoscan", HTTP_POST, [this]() {
        int bestRssi = -120;
        float bestMhz = _rf.runCc1101AutoScan(bestRssi);
        snprintf(jsonBuf, sizeof(jsonBuf), "{\"freq\":%.2f,\"rssi\":%d}", bestMhz, bestRssi);
        server.send(200, "application/json", jsonBuf);
    });

    // --- Espectro 2.4 GHz + Monitor de canal fijo ---
    server.on("/api/spectrum", HTTP_GET, [this]() {
        _rf.writeSpectrumJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/spectrum/state", HTTP_POST, [this]() {
        bool run = server.hasArg("run") && server.arg("run") == "1";
        _rf.setSpectrumRunning(run);
        server.send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/spectrum/reset", HTTP_POST, [this]() {
        _rf.resetSpectrumPeak();
        server.send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/channel", HTTP_GET, [this]() {
        _rf.writeChannelMonitorJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/channel", HTTP_POST, [this]() {
        bool active = server.hasArg("active") && server.arg("active") == "1";
        uint8_t ch = server.hasArg("ch") ? static_cast<uint8_t>(server.arg("ch").toInt()) : 37;
        _rf.setChannelMonitor(active, ch);
        _rf.writeChannelMonitorJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    // --- Escáner Wi-Fi bajo demanda ---
    server.on("/api/wifi", HTTP_GET, [this]() {
        _scanners.writeWifiJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/wifi/scan", HTTP_POST, [this]() {
        _scanners.startWifiScan();
        _scanners.writeWifiJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/wifi/pktmon", HTTP_GET, [this]() {
        _scanners.writePacketMonitorJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/wifi/pktmon", HTTP_POST, [this]() {
        if (server.hasArg("reset")) {
            _scanners.resetPacketMonitor();
        } else {
            bool active = server.hasArg("active") && server.arg("active") == "1";
            _scanners.setPacketMonitor(active);
        }
        _scanners.writePacketMonitorJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    // --- Escáner BLE pasivo + detector de trackers ---
    server.on("/api/ble", HTTP_GET, [this]() {
        _scanners.writeBleJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/ble/scan", HTTP_POST, [this]() {
        _scanners.runBleScan(3);
        _scanners.writeBleJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/ble/track", HTTP_POST, [this]() {
        if (!server.hasArg("mac")) {
            server.send(400, "application/json", "{\"error\":\"Falta parametro mac\"}");
            return;
        }
        String mac = server.arg("mac");
        int rssi = -120;
        bool found = _scanners.trackBleMac(mac.c_str(), rssi);
        snprintf(jsonBuf, sizeof(jsonBuf), "{\"found\":%s,\"mac\":\"%s\",\"rssi\":%d}",
                 found ? "true" : "false", mac.c_str(), rssi);
        server.send(200, "application/json", jsonBuf);
    });

    // --- Detector de presencia / movimiento Wi-Fi CSI ---
    server.on("/api/csi", HTTP_GET, [this]() {
        _csi.writeJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.on("/api/csi", HTTP_POST, [this]() {
        if (server.hasArg("calibrate")) {
            _csi.calibrate();
        }
        if (server.hasArg("thr")) {
            _csi.setThreshold(static_cast<uint8_t>(server.arg("thr").toInt()));
        }
        if (server.hasArg("active")) {
            _csi.setEnabled(server.arg("active") == "1");
        }
        _csi.writeJson(jsonBuf, sizeof(jsonBuf));
        server.send(200, "application/json", jsonBuf);
    });

    server.onNotFound([]() {
        server.sendHeader("Location", "/", true);
        server.send(302, "text/plain", "");
    });

    server.begin();
    Serial.println("[WEB] Servidor HTTP activo");
}

void RfWebServer::handleClient() {
    server.handleClient();
}
