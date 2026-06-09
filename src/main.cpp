#include <Arduino.h>
#include "config.h"
#include "input/adc.h"
#include "input/switches.h"
#include "mixer/mixer.h"
#include "crsf/crsf.h"
#include "ui/display.h"
#include "audio/buzzer.h"
#include "power/power.h"

// ---- Global Objects ----
ADCInput   adc;
Switches   switches;
Mixer      mixer;
CRSF       crsf;
Display    display;
Buzzer     buzzer;
Power      power;

HardwareSerial CRSFSerial(PIN_CRSF_RX, PIN_CRSF_TX);

// ---- Timing ----
uint32_t lastCRSF    = 0;
uint32_t lastDisplay = 0;
uint32_t lastTelem   = 0;
uint32_t lastLoop    = 0;

bool lowBattWarned = false;

// ---- Forward declarations ----
void drawPageMain();
void drawPageChannels();
void drawPageTelemetry();
void drawPageSystem();
void handleNavigation();

// ========================================
void setup() {
    power.begin();

    pinMode(PIN_MODULE_EN, OUTPUT);
    digitalWrite(PIN_MODULE_EN, LOW);

    display.begin();
    adc.begin();
    switches.begin();
    mixer.begin();
    buzzer.begin();

    // Splash
    display.clear();
    display.drawTextLarge(20, 50, "RC TX v1.0");
    display.drawText(22, 75, "STM32F412RET6");
    display.drawText(28, 95, "ELRS / CRSF");
    display.flush();
    buzzer.startup();
    delay(1500);

    // Power on ELRS module
    digitalWrite(PIN_MODULE_EN, HIGH);
    delay(100);
    crsf.begin(CRSFSerial);
}

// ========================================
void loop() {
    uint32_t now = millis();

    // 1ms: Read all inputs
    adc.read();
    switches.scan();

    // Feed sticks to mixer
    mixer.setInput(SRC_AIL, adc.getChannel(0));
    mixer.setInput(SRC_ELE, adc.getChannel(1));
    mixer.setInput(SRC_THR, adc.getChannel(2));
    mixer.setInput(SRC_RUD, adc.getChannel(3));

    // Feed wheel
    mixer.setInput(SRC_WHEEL, adc.getWheel());

    // Feed toggle switches
    mixer.setInput(SRC_SW_1, switches.sw[0] ? 1024 : -1024);
    mixer.setInput(SRC_SW_2, switches.sw[1] ? 1024 : -1024);
    mixer.setInput(SRC_SW_3, switches.sw[2] ? 1024 : -1024);

    // Feed trims
    for (uint8_t i = 0; i < NUM_TRIMS; i++) {
        int16_t trimScaled = (int16_t)switches.getTrim(i) * 1024 / TRIM_MAX;
        mixer.setInput(SRC_TRIM1 + i, trimScaled);
    }

    mixer.run();

    // 4ms: Send CRSF
    if (now - lastCRSF >= CRSF_INTERVAL_MS) {
        lastCRSF = now;
        uint16_t crsfCh[CRSF_NUM_CHANNELS];
        for (uint8_t i = 0; i < CRSF_NUM_CHANNELS; i++) {
            crsfCh[i] = mixer.getOutputCRSF(i);
        }
        crsf.sendChannels(crsfCh);
    }

    // 100ms: Telemetry
    if (now - lastTelem >= TELEM_INTERVAL_MS) {
        lastTelem = now;
        crsf.parseTelemetry();
    }

    // 20ms: Display
    if (now - lastDisplay >= DISPLAY_INTERVAL_MS) {
        lastDisplay = now;
        handleNavigation();

        display.clear();

        switch (display.currentPage) {
            case PAGE_MAIN:      drawPageMain();      break;
            case PAGE_CHANNELS:  drawPageChannels();  break;
            case PAGE_TELEMETRY: drawPageTelemetry(); break;
            case PAGE_SYSTEM:    drawPageSystem();    break;
            case PAGE_MENU:
                if (display.inSubMenu && display.menuCursor == MENU_TRIMS) {
                    display.drawTrimPage(switches.trimVal);
                } else {
                    display.drawMenu();
                }
                break;
            default: break;
        }

        display.flush();
    }

    // Power
    power.update();
    if (power.isShuttingDown()) {
        display.clear();
        display.drawTextLarge(20, 60, "Power Off...");
        display.flush();
        buzzer.beep(1000, 200);
        delay(300);
        buzzer.beep(500, 300);
        delay(500);
        digitalWrite(PIN_MODULE_EN, LOW);
        digitalWrite(PIN_POWER_HOLD, LOW);
        while (1) { delay(1000); }
    }

    // Battery warning
    float vbat = adc.getBatteryVoltage();
    if (vbat < VBAT_LOW && !lowBattWarned) {
        buzzer.warning();
        lowBattWarned = true;
    }
    if (vbat >= VBAT_LOW + 0.2f) lowBattWarned = false;

    buzzer.update();

    while (micros() - lastLoop < LOOP_INTERVAL_US) {}
    lastLoop = micros();
}

// ========================================
void handleNavigation() {
    bool aShort = switches.btnA_shortPress();
    bool aLong  = switches.btnA_longPress();
    bool bShort = switches.btnB_shortPress();
    bool bLong  = switches.btnB_longPress();

    // ---- Inside trim edit ----
    if (display.currentPage == PAGE_MENU && display.inSubMenu && display.menuCursor == MENU_TRIMS) {
        if (display.trimState == TRIM_ADJUST) {
            if (bShort) {
                switches.adjustTrim(display.trimCursor, -1);
                buzzer.keypress();
            }
            if (aShort) {
                // Done editing
                display.trimState = TRIM_SELECT;
                buzzer.keypress();
            }
            if (bLong) {
                // Reset trim to 0
                switches.trimVal[display.trimCursor] = 0;
                display.trimState = TRIM_SELECT;
                buzzer.keypress();
            }
        } else {
            if (bShort) {
                display.trimCursor = (display.trimCursor + 1) % NUM_TRIMS;
                buzzer.keypress();
            }
            if (aShort) {
                display.trimState = TRIM_ADJUST;
                buzzer.keypress();
            }
            if (bLong) {
                display.inSubMenu = false;
                display.trimState = TRIM_SELECT;
                display.trimCursor = 0;
                buzzer.keypress();
            }
        }
        return;
    }

    // ---- Inside menu ----
    if (display.currentPage == PAGE_MENU && !display.inSubMenu) {
        if (bShort) {
            display.menuCursor = (display.menuCursor + 1) % MENU_COUNT;
            buzzer.keypress();
        }
        if (aShort) {
            if (display.menuCursor == MENU_TRIMS) {
                display.inSubMenu = true;
                display.trimState = TRIM_SELECT;
                display.trimCursor = 0;
            }
            buzzer.keypress();
        }
        if (bLong) {
            display.currentPage = PAGE_MAIN;
            buzzer.keypress();
        }
        return;
    }

    // ---- Top-level pages ----
    // Btn A long press → open menu
    if (aLong) {
        display.currentPage = PAGE_MENU;
        display.menuCursor = 0;
        display.inSubMenu = false;
        buzzer.keypress();
        return;
    }

    // Btn A short press → cycle pages
    if (aShort) {
        display.currentPage = (Page)((display.currentPage + 1) % PAGE_MENU);
        buzzer.keypress();
    }

    // Btn B long press → back to main
    if (bLong) {
        display.currentPage = PAGE_MAIN;
        buzzer.keypress();
    }
}

// ========================================
void drawPageMain() {
    display.drawHeader("MAIN");

    // Battery on right side of header, normal color (not in white band)
    float vbat = adc.getBatteryVoltage();
    if (vbat > 1.0f) {
        char vBuf[8];
        dtostrf(vbat, 4, 1, vBuf);
        strcat(vBuf, "V");
        display.u8g2.setFont(u8g2_font_5x7_tr);
        display.u8g2.drawStr(90, 10, vBuf);
    }

    // Model name
    display.drawTextLarge(2, 26, mixer.model.name);

    // Stick boxes
    display.drawStickBox(4,  40, adc.getChannel(0), adc.getChannel(1));
    display.drawStickBox(74, 40, adc.getChannel(3), adc.getChannel(2));

    // Wheel bar
    display.drawTextSmall(4, 90, "WHL");
    display.drawHBar(24, 83, 80, 7, adc.getWheel(), -1024, 1024);

    // Toggle switches
    char buf[32];
    snprintf(buf, sizeof(buf), "SW: %s  %s  %s",
        switches.sw[0] ? "ON " : "OFF",
        switches.sw[1] ? "ON " : "OFF",
        switches.sw[2] ? "ON " : "OFF");
    display.drawTextSmall(4, 102, buf);

    // Telemetry summary
    snprintf(buf, sizeof(buf), "LQ:%d%%  RSSI:%d",
        crsf.telemetry.link_quality, crsf.telemetry.rssi_up);
    display.drawTextSmall(4, 117, buf);

    // Trim values
    snprintf(buf, sizeof(buf), "T:%+3d %+3d %+3d %+3d",
        switches.trimVal[0], switches.trimVal[1],
        switches.trimVal[2], switches.trimVal[3]);
    display.drawTextSmall(4, 126, buf);
}

void drawPageChannels() {
    display.drawHeader("CHANNELS");
    int16_t ch[8];
    for (uint8_t i = 0; i < 8; i++) ch[i] = mixer.getOutput(i);
    display.drawChannelBars(ch, 8);
}

void drawPageTelemetry() {
    display.drawHeader("TELEMETRY");
    char buf[24];

    snprintf(buf, sizeof(buf), "RSSI Up:  %d dBm", crsf.telemetry.rssi_up);
    display.drawText(4, 28, buf);
    snprintf(buf, sizeof(buf), "RSSI Dn:  %d dBm", crsf.telemetry.rssi_down);
    display.drawText(4, 42, buf);
    snprintf(buf, sizeof(buf), "LQ:       %d %%", crsf.telemetry.link_quality);
    display.drawText(4, 56, buf);
    snprintf(buf, sizeof(buf), "SNR:      %d dB", crsf.telemetry.snr);
    display.drawText(4, 70, buf);

    float rxV = crsf.telemetry.voltage / 10.0f;
    char vStr[8];
    dtostrf(rxV, 4, 1, vStr);
    snprintf(buf, sizeof(buf), "RX Batt:  %sV", vStr);
    display.drawText(4, 84, buf);
    snprintf(buf, sizeof(buf), "Capacity: %lumAh", crsf.telemetry.capacity);
    display.drawText(4, 98, buf);
    snprintf(buf, sizeof(buf), "Remain:   %d %%", crsf.telemetry.remaining);
    display.drawText(4, 112, buf);
}

void drawPageSystem() {
    display.drawHeader("SYSTEM");
    char buf[24];

    float v = adc.getBatteryVoltage();
    char vStr[8];
    dtostrf(v, 4, 1, vStr);
    snprintf(buf, sizeof(buf), "TX Batt: %sV", vStr);
    display.drawText(4, 28, buf);
    display.drawText(4, 44, "MCU: STM32F412RE");
    display.drawText(4, 58, "FW:  v1.0.0");
    display.drawText(4, 72, "CRSF: 420000 baud");
    snprintf(buf, sizeof(buf), "Model: %s", mixer.model.name);
    display.drawText(4, 86, buf);

    uint32_t sec = millis() / 1000;
    snprintf(buf, sizeof(buf), "Up: %02lu:%02lu:%02lu",
        sec / 3600, (sec / 60) % 60, sec % 60);
    display.drawText(4, 100, buf);
}
