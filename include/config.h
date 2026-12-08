#pragma once
#include <Arduino.h>

// ============================================================================
// Configuración general de red, SPI y escaneo RF
// ============================================================================

// Punto de acceso Wi-Fi (se recomienda cambiar la clave en secrets.h si se versiona)
#if __has_include("secrets.h")
  #include "secrets.h"
#endif

#ifndef AP_SSID
  #define AP_SSID "ESP32-RF-LAB"
#endif

#ifndef AP_PASSWORD
  #define AP_PASSWORD "12345678"
#endif

// Frecuencia conservadora del bus SPI para cables DuPont en protoboard (4 MHz)
constexpr uint32_t RF_SPI_SPEED_HZ = 4000000;

// Parámetros del analizador de espectro 2.4 GHz (canales 0..125 -> 2400..2525 MHz)
constexpr uint8_t  NRF_NUM_CHANNELS   = 126;
constexpr uint16_t NRF_DWELL_US       = 170; // Tiempo de escucha RPD por canal (µs)

// Parámetros por defecto del receptor CC1101 (solo RX)
constexpr float    CC1101_DEFAULT_MHZ = 433.92f;
constexpr float    CC1101_MIN_MHZ     = 300.0f;
constexpr float    CC1101_MAX_MHZ     = 928.0f;
constexpr uint32_t CC1101_SAMPLE_MS   = 50;  // Muestreo RSSI cada 50 ms (20 Hz)
