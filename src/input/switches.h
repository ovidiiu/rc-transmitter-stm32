#pragma once
#include <Arduino.h>
#include "../config.h"

class Switches {
public:
    void begin();
    void scan();

    // Front buttons — processed results
    bool btnA_shortPress();     // Enter/OK
    bool btnA_longPress();      // Open Menu
    bool btnB_shortPress();     // Scroll Down
    bool btnB_longPress();      // Back/Exit

    // Top toggle switches (latching in software)
    bool sw[NUM_SWITCHES];      // true = ON, false = OFF
    int16_t getSwitchCRSF(uint8_t idx);

    // Trims (software)
    void adjustTrim(uint8_t trimIdx, int8_t direction);
    int8_t getTrim(uint8_t trimIdx);
    void resetTrims();
    int8_t trimVal[NUM_TRIMS] = {0};

private:
    // Button state machine
    struct ButtonState {
        uint8_t  pin;
        bool     raw;
        bool     lastRaw;
        bool     pressed;
        uint32_t pressStart;
        bool     longFired;
        bool     shortFired;
        bool     longResult;
        bool     shortResult;
    };

    ButtonState _btnA;
    ButtonState _btnB;

    void scanButton(ButtonState &btn);

    // Toggle switches
    const uint8_t _swPins[NUM_SWITCHES] = { PIN_SW_1, PIN_SW_2, PIN_SW_3 };
    bool _swLastRaw[NUM_SWITCHES] = {false};
    uint32_t _swLastChange[NUM_SWITCHES] = {0};
};
