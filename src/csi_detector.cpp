#include "csi_detector.h"
#include <esp_wifi.h>
#include <math.h>

namespace {
constexpr uint8_t NUM_SUB = 52;

portMUX_TYPE g_csiMux = portMUX_INITIALIZER_UNLOCKED;

float g_baseline[NUM_SUB]{};
bool  g_baselineReady = false;
float g_motionScore = 0.0f;
float g_peakScore = 0.0f;
int8_t g_lastRssi = -100;
uint32_t g_pktCount = 0;
uint8_t g_subAmp[NUM_SUB]{};
uint8_t g_subDelta[NUM_SUB]{};

void csiRxCallback(void* ctx, wifi_csi_info_t* info) {
    (void)ctx;
    if (!info || !info->buf || info->len < 16) return;

    const int8_t* raw = info->buf;
    const uint8_t pairs = static_cast<uint8_t>(info->len / 2);
    const uint8_t count = (pairs > NUM_SUB) ? NUM_SUB : pairs;

    float amp[NUM_SUB];
    float sumAmp = 0.0f;
    uint8_t validCount = 0;

    for (uint8_t i = 0; i < count; ++i) {
        const float im = static_cast<float>(raw[2 * i]);
        const float re = static_cast<float>(raw[2 * i + 1]);
        const float a = sqrtf(re * re + im * im);
        amp[i] = a;
        if (a > 1.0f) {
            sumAmp += a;
            validCount++;
        }
    }
    if (validCount < 8 || sumAmp < 10.0f) return;

    // Normalizar por la media para cancelar saltos de AGC del receptor Wi-Fi
    const float invMean = static_cast<float>(validCount) / sumAmp;

    float diffSum = 0.0f;
    uint8_t localSub[NUM_SUB]{};
    uint8_t localDelta[NUM_SUB]{};

    portENTER_CRITICAL(&g_csiMux);
    if (!g_baselineReady) {
        for (uint8_t i = 0; i < count; ++i) {
            g_baseline[i] = amp[i] * invMean;
        }
        g_baselineReady = true;
    } else {
        for (uint8_t i = 0; i < count; ++i) {
            const float norm = amp[i] * invMean;
            const float d = fabsf(norm - g_baseline[i]);
            if (amp[i] > 1.0f) {
                diffSum += d;
            }
            // Seguimiento lento del fondo para adaptarse a cambios suaves
            g_baseline[i] = g_baseline[i] * 0.93f + norm * 0.07f;
            int scaled = static_cast<int>(norm * 45.0f);
            if (scaled > 100) scaled = 100;
            localSub[i] = static_cast<uint8_t>(scaled);

            int dScaled = static_cast<int>(d * 260.0f);
            if (dScaled > 100) dScaled = 100;
            localDelta[i] = static_cast<uint8_t>(dScaled);
        }

        const float meanDiff = diffSum / static_cast<float>(validCount);
        float instantScore = meanDiff * 220.0f;
        if (instantScore > 100.0f) instantScore = 100.0f;

        g_motionScore = g_motionScore * 0.65f + instantScore * 0.35f;
        if (g_motionScore > g_peakScore) g_peakScore = g_motionScore;
        memcpy(g_subAmp, localSub, NUM_SUB);
        memcpy(g_subDelta, localDelta, NUM_SUB);
    }

    g_lastRssi = info->rx_ctrl.rssi;
    g_pktCount++;
    portEXIT_CRITICAL(&g_csiMux);
}
} // namespace

void CsiDetector::begin() {
    wifi_csi_config_t cfg{};
    cfg.lltf_en = true;
    cfg.htltf_en = true;
    cfg.stbc_htltf2_en = true;
    cfg.ltf_merge_en = true;
    cfg.channel_filter_en = true;
    cfg.manu_scale = false;
    cfg.shift = 0;

    esp_wifi_set_csi_config(&cfg);
    esp_wifi_set_csi_rx_cb(&csiRxCallback, nullptr);
}

void CsiDetector::setEnabled(bool enabled) {
    if (enabled == _enabled) return;
    _enabled = enabled;
    if (enabled) {
        calibrate();
        esp_wifi_set_csi(true);
        Serial.println("[CSI] Detector de movimiento Wi-Fi CSI activado");
    } else {
        esp_wifi_set_csi(false);
        Serial.println("[CSI] Detector de movimiento Wi-Fi CSI desactivado");
    }
}

void CsiDetector::calibrate() {
    portENTER_CRITICAL(&g_csiMux);
    g_baselineReady = false;
    g_motionScore = 0.0f;
    g_peakScore = 0.0f;
    g_pktCount = 0;
    portEXIT_CRITICAL(&g_csiMux);
}

void CsiDetector::setThreshold(uint8_t thr) {
    if (thr < 5) thr = 5;
    if (thr > 90) thr = 90;
    _threshold = thr;
}

size_t CsiDetector::writeJson(char* buf, size_t len) const {
    float score, peak;
    int8_t rssi;
    uint32_t pkts;
    uint8_t sub[NUM_SUB];
    uint8_t delta[NUM_SUB];

    portENTER_CRITICAL(&g_csiMux);
    score = g_motionScore;
    peak = g_peakScore;
    rssi = g_lastRssi;
    pkts = g_pktCount;
    memcpy(sub, g_subAmp, NUM_SUB);
    memcpy(delta, g_subDelta, NUM_SUB);
    portEXIT_CRITICAL(&g_csiMux);

    const uint8_t scoreInt = static_cast<uint8_t>(score + 0.5f);
    const uint8_t peakInt = static_cast<uint8_t>(peak + 0.5f);
    const bool motion = _enabled && (scoreInt >= _threshold);

    size_t pos = snprintf(
        buf, len,
        "{\"active\":%s,\"motion\":%s,\"score\":%u,\"peak\":%u,\"thr\":%u,\"rssi\":%d,\"pkts\":%lu,\"sub\":[",
        _enabled ? "true" : "false",
        motion ? "true" : "false",
        scoreInt,
        peakInt,
        _threshold,
        static_cast<int>(rssi),
        static_cast<unsigned long>(pkts)
    );
    for (uint8_t i = 0; i < NUM_SUB && pos < len - 12; ++i) {
        pos += snprintf(buf + pos, len - pos, i == 0 ? "%u" : ",%u", sub[i]);
    }
    pos += snprintf(buf + pos, len - pos, "],\"delta\":[");
    for (uint8_t i = 0; i < NUM_SUB && pos < len - 12; ++i) {
        pos += snprintf(buf + pos, len - pos, i == 0 ? "%u" : ",%u", delta[i]);
    }
    pos += snprintf(buf + pos, len - pos, "]}");
    return pos;
}
