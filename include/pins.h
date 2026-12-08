#pragma once
#include <Arduino.h>

// ============================================================================
// Mapa de pines ESP32-S3-DevKitC-1 (N16R8) - Fase 1 (Protoboard)
// ============================================================================
// IMPORTANTE (Seguridad eléctrica):
//   - CC1101 VCC -> ESTRICTAMENTE 3.3 V (3V3). 5 V quema el módulo.
//   - Adaptadores NRF24L01+ VCC -> 5 V (su regulador AMS1117 entrega 3.3 V).
//   - Pines 35, 36, 37 reservados por Octal PSRAM (OPI) -> NO USAR.
// ============================================================================

// Bus FSPI (SPI2) compartido por los 3 NRF24L01+ y el CC1101
constexpr int8_t PIN_SPI_SCK  = 12;
constexpr int8_t PIN_SPI_MOSI = 11;
constexpr int8_t PIN_SPI_MISO = 13;

// NRF24L01+ #1 (Antena larga 2.4 GHz)
constexpr int8_t PIN_NRF1_CE  = 17;
constexpr int8_t PIN_NRF1_CSN = 18;

// NRF24L01+ #2 (Antena larga 2.4 GHz)
constexpr int8_t PIN_NRF2_CE  = 8;
constexpr int8_t PIN_NRF2_CSN = 3;

// NRF24L01+ #3 (Antena corta provisional - no transmitir a máxima potencia)
// Nota: GPIO 46 es strapping pin en ESP32-S3 (debe estar en LOW al arrancar).
// Si experimentas problemas al reiniciar, cámbialo a GPIO 14 o GPIO 21.
constexpr int8_t PIN_NRF3_CE  = 46;
constexpr int8_t PIN_NRF3_CSN = 9;

// CC1101 (Sub-GHz 433 MHz - Solo RX hasta identificar la antena correcta)
constexpr int8_t PIN_CC1101_CSN  = 10;
constexpr int8_t PIN_CC1101_GDO0 = 2;
constexpr int8_t PIN_CC1101_GDO2 = 1;
