#include "switches.h"

void Switches::begin() {
    // Front buttons
    _btnA = { PIN_BTN_A, false, false, false, 0, false, false, false, false };
    _btnB = { PIN_BTN_B, false, false, false, 0, false, false, false, false };
    pinMode(PIN_BTN_A, INPUT_PULLUP);
    pinMode(PIN_BTN_B, INPUT_PULLUP);

    // Top toggle switches
    for (uint8_t i = 0; i < NUM_SWITCHES; i++) {
        pinMode(_swPins[i], INPUT_PULLUP);
        sw[i] = false;
        _swLastRaw[i] = false;
    }
}

void Switches::scanButton(ButtonState &btn) {
    btn.shortResult = false;
    btn.longResult = false;

    bool raw = !digitalRead(btn.pin);  // active low

    // Button just pressed
    if (raw && !btn.lastRaw) {
        btn.pressStart = millis();
        btn.longFired = false;
        btn.shortFired = false;
    }

    // Button held — check for long press
    if (raw && !btn.longFired) {
        if ((millis() - btn.pressStart) >= LONG_PRESS_MS) {
            btn.longResult = true;
            btn.longFired = true;
        }
    }

    // Button released — check for short press
    if (!raw && btn.lastRaw) {
        if (!btn.longFired && (millis() - btn.pressStart) >= INPUT_DEBOUNCE_MS) {
            btn.shortResult = true;
        }
    }

    btn.lastRaw = raw;
}

void Switches::scan() {
    uint32_t now = millis();

    // Scan front buttons
    scanButton(_btnA);
    scanButton(_btnB);

    // Scan top toggle switches (software latching)
    for (uint8_t i = 0; i < NUM_SWITCHES; i++) {
        bool raw = !digitalRead(_swPins[i]);

        // Detect rising edge (press) with debounce
        if (raw && !_swLastRaw[i] && (now - _swLastChange[i]) > INPUT_DEBOUNCE_MS) {
            sw[i] = !sw[i];    // toggle state
            _swLastChange[i] = now;
        }
        _swLastRaw[i] = raw;
    }
}

// Front button results
bool Switches::btnA_shortPress() { return _btnA.shortResult; }
bool Switches::btnA_longPress()  { return _btnA.longResult;  }
bool Switches::btnB_shortPress() { return _btnB.shortResult; }
bool Switches::btnB_longPress()  { return _btnB.longResult;  }

int16_t Switches::getSwitchCRSF(uint8_t idx) {
    if (idx >= NUM_SWITCHES) return CRSF_CHANNEL_MID;
    return sw[idx] ? CRSF_CHANNEL_MAX : CRSF_CHANNEL_MIN;
}

void Switches::adjustTrim(uint8_t trimIdx, int8_t direction) {
    if (trimIdx >= NUM_TRIMS) return;
    trimVal[trimIdx] = constrain(trimVal[trimIdx] + direction * TRIM_STEP, TRIM_MIN, TRIM_MAX);
}

int8_t Switches::getTrim(uint8_t trimIdx) {
    return (trimIdx < NUM_TRIMS) ? trimVal[trimIdx] : 0;
}

void Switches::resetTrims() {
    for (uint8_t i = 0; i < NUM_TRIMS; i++) trimVal[i] = 0;
}
