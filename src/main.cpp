#include <Arduino.h>
#include <WiFi.h>
#include "config.h"
#include "rf_manager.h"
#include "wireless_scanners.h"
#include "csi_detector.h"
#include "web_server.h"

RfManager rfManager;
WirelessScanners wirelessScanners;
CsiDetector csiDetector;
RfWebServer webServer(rfManager, wirelessScanners, csiDetector);

void setup() {
    Serial.begin(115200);
    delay(400);

    Serial.println();
    Serial.println("============================================");
    Serial.println("  ESP32-S3 RF Lab - Fase 1 (Modo SOLO RX)   ");
    Serial.println("============================================");

    if (psramFound()) {
        Serial.printf("[SYS] PSRAM detectada: %lu KB\n",
                      static_cast<unsigned long>(ESP.getPsramSize() / 1024));
    } else {
        Serial.println("[SYS] Aviso: PSRAM no detectada (revisa qio_opi en platformio.ini)");
    }

    // Modo AP + STA (si hay credenciales STA_SSID en include/secrets.h)
#if defined(STA_SSID) && defined(STA_PASSWORD)
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.printf("[WIFI] AP iniciado -> SSID: %s | IP: %s\n",
                  AP_SSID, WiFi.softAPIP().toString().c_str());

    Serial.printf("[WIFI] Conectando a red local '%s'...", STA_SSID);
    WiFi.begin(STA_SSID, STA_PASSWORD);
    const uint32_t t0 = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - t0) < 10000) {
        delay(250);
        Serial.print(".");
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WIFI] Conectado a red local -> http://%s\n",
                      WiFi.localIP().toString().c_str());
    } else {
        Serial.println("[WIFI] No se pudo conectar a STA (usa el AP 192.168.4.1)");
    }
#else
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASSWORD);
    Serial.printf("[WIFI] AP iniciado -> SSID: %s | IP: %s\n",
                  AP_SSID, WiFi.softAPIP().toString().c_str());
#endif

    // Inicialización segura de radios en bus SPI compartido
    rfManager.begin();

    // Preparar detector de presencia Wi-Fi CSI
    csiDetector.begin();

    // Servidor web ligero
    webServer.begin();
}

void loop() {
    webServer.handleClient();
    rfManager.tick();
    wirelessScanners.tick();
}
