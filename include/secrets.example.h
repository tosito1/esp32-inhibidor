#pragma once

// Copia este archivo como include/secrets.h para conectar el ESP32 a tu Wi-Fi de casa (2.4 GHz)
// y personalizar el AP. include/secrets.h está ignorado en .gitignore.

#define AP_SSID "ESP32-RF-LAB"
#define AP_PASSWORD "cambia_esta_clave"

// Opcional: red Wi-Fi doméstica (solo 2.4 GHz) para acceder sin cambiar de red
#define STA_SSID "TU_WIFI_2.4GHZ"
#define STA_PASSWORD "TU_CLAVE_WIFI"
