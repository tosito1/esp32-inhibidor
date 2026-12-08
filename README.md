# ESP32-S3 RF Lab — Guía de Conexiones y Uso (Fase 1)

Plataforma modular de **análisis, diagnóstico y monitorización RF** sobre protoboard para **YD-ESP32-S3-DevKitC-1 (N16R8)** con 3× NRF24L01+ PA+LNA (2.4 GHz) y 1× CC1101 (Sub-GHz 433 MHz), controlada vía web sin pantalla (*headless*).

---

## 1. Reglas Eléctricas y Notas de tu Placa (`YD-ESP32-S3 N16R8`)

- **Puente `IN-OUT` (soldado ✅):** al haber puenteado los dos pads `IN-OUT` (debajo de los pines `11` y `12`), el pin **`5Vin`** entrega 5 V directos desde el USB-C.
  - ⚠️ **Nunca** alimentes la placa por una fuente externa en `5Vin` y por USB-C **al mismo tiempo**.
- **Puerto USB-C:** usa el puerto **`COM` (UART / CH343)** para programar y depurar. No conectes ambos puertos USB-C a la vez.
- **Voltajes estrictos:**
  - **Adaptadores `YL-105` (NRF24):** alimentar a **`5Vin` (5 V)** en su conector `J1` (`VCC` = pin del borde exterior, `GND` = pin interior).
  - **CC1101 (plaquita azul 2×4):** alimentar **estrictamente a `3V3` (3.3 V)**. Nunca usar adaptador `YL-105` ni 5 V con el CC1101.
- **Protoboard:** recuerda que las dos mitades separadas por la **ranura central** NO están conectadas entre sí. Pincha siempre los cables en la misma mitad que los pines del ESP32-S3.
- **Pines reservados:** `GPIO 35, 36, 37` están reservados por la PSRAM Octal (8 MB OPI) → no usar.

---

## 2. Bus Compartido (Alimentación + SPI)

| Línea común | Pin en ESP32-S3 | Quién se conecta aquí |
| :--- | :---: | :--- |
| **GND** | `GND` | Todos los módulos (3× adaptadores NRF24 + CC1101) |
| **5 V** | `5Vin` | **Solo** `VCC` de los 3 adaptadores `YL-105` (NRF24) |
| **3.3 V** | `3V3` | **Solo** `VCC` del CC1101 |
| **SCK** | `GPIO 12` | `SCK` de los 3 NRF24 + `SCLK` del CC1101 |
| **MOSI** | `GPIO 11` | `MO` (MOSI) de los 3 NRF24 + `SI` (MOSI) del CC1101 |
| **MISO** | `GPIO 13` | `MI` (MISO) de los 3 NRF24 + `SO` (MISO) del CC1101 |

---

## 3. Conexiones Exclusivas por Módulo

### A. Módulos 2.4 GHz — 3× NRF24L01+ PA+LNA (en adaptador `YL-105`)
En todos los adaptadores: `VCC → 5Vin`, `GND → GND`, `SCK → 12`, `MO → 11`, `MI → 13`, y **`IRQ` sin conectar**.

| Módulo | Antena | `CE` (ESP32-S3) | `CSN` (ESP32-S3) | Estado / Notas |
| :--- | :--- | :---: | :---: | :--- |
| **NRF24 #1** | Larga 2.4 GHz | `GPIO 17` | `GPIO 18` | Verificado a 5 V (`nRF24L01+`) |
| **NRF24 #2** | Larga 2.4 GHz | `GPIO 8` | `GPIO 3` | Listo para añadir |
| **NRF24 #3** | Corta provisional | `GPIO 46`* | `GPIO 9` | *`GPIO 46` es strapping pin; si da problemas al arrancar, usar `GPIO 14` o `GPIO 21` |

> **Orientación en el adaptador `YL-105`:** el módulo NRF24 se pincha con la antena sobresaliendo hacia el lado opuesto al regulador AMS1117 y al conector `J1`.

### B. Módulo Sub-GHz — CC1101 (433 MHz, placa azul 2×4)
> **Importante:** no pinches el CC1101 directamente en la protoboard (cortocircuitarías sus dos filas). Usa cables **DuPont hembra** leyendo la serigrafía de la cara trasera del módulo.

| Pin en CC1101 | Pin en ESP32-S3 | Notas |
| :--- | :---: | :--- |
| **`VCC`** | **`3V3`** | **Estrictamente 3.3 V** |
| **`GND`** | **`GND`** | Masa común |
| **`SCK` / `SCLK`** | **`GPIO 12`** | Bus SPI compartido |
| **`MOSI` / `SI`** | **`GPIO 11`** | Bus SPI compartido |
| **`MISO` / `SO`** | **`GPIO 13`** | Bus SPI compartido |
| **`CSN`** | **`GPIO 10`** | Selección SPI exclusiva |
| **`GDO0`** | **`GPIO 2`** | Datos/interrupción RF *(opcional para lectura RSSI)* |
| **`GDO2`** | **`GPIO 1`** | Datos/estado RF *(opcional para lectura RSSI)* |

---

## 4. Acceso Web y Módulos Incluidos

- **Red local (STA):** `http://192.168.1.154` (configurada en `include/secrets.h`, ignorado por Git).
- **Punto de Acceso de respaldo (AP):** SSID `ESP32-RF-LAB` (clave `12345678`) → `http://192.168.4.1`.

### Pestañas disponibles
1. **1. SPI:** diagnóstico en vivo de los 3 NRF24 y el CC1101 + botón de re-escaneo.
2. **2. 2.4G:** analizador de espectro 2400–2525 MHz (paralelo hasta 3× NRF24), cascada (*Waterfall*), canal Wi-Fi más libre, monitor de canal fijo tipo osciloscopio y exportación CSV.
3. **3. Sub-GHz:** medidor RSSI en vivo (solo RX), auto-escáner de frecuencias ISM (`315 / 433 / 868 / 915 MHz`) y comparador para identificar cuál de las 4 antenas cortas es la de 433 MHz.
4. **4. Wi-Fi:** *Packet Monitor* + *Deauth Detector (IDS)* en el canal actual, escáner de redes 2.4 GHz, gráfico por canal (1–13), alertas `OPEN`/`WEP` y SSIDs duplicados + CSV.
5. **5. BLE:** escáner Bluetooth Low Energy pasivo (NimBLE), decodificador de fabricantes, detección de trackers (*Apple FindMy*, *Tile*, *SmartTag*), buscador *"frío/caliente"* por MAC + CSV.

---

## 5. Compilación y Flasheo (PlatformIO)

```powershell
# Compilar
python -m platformio run

# Subir al ESP32-S3 (puerto COM6)
python -m platformio run -t upload --upload-port COM6

# Monitor serie (115200 baudios)
python -m platformio device monitor -b 115200 -p COM6
```
