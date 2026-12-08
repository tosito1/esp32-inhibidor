#pragma once
#include <Arduino.h>

class CsiDetector {
public:
    void begin();
    void setEnabled(bool enabled);
    bool isEnabled() const { return _enabled; }
    void calibrate();
    void setThreshold(uint8_t thr);
    uint8_t getThreshold() const { return _threshold; }

    size_t writeJson(char* buf, size_t len) const;

private:
    bool _enabled = false;
    uint8_t _threshold = 22;
};
