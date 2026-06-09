#pragma once
#include <Arduino.h>

// ============================================
//  PIN DEFINITIONS — STM32F412RET6 (LQFP-64)
//  Simplified variant: 2 buttons + 3 toggle SW
//  + analog wheel + 2 thumbsticks
// ============================================

// --- Power Latch ---
#define PIN_POWER_HOLD      PB15
#define PIN_POWER_SENSE     PA15
#define POWER_OFF_HOLD_MS   2000

// --- Display (SH1107 128x128 I2C) ---
#define PIN_I2C_SDA         PB7
#define PIN_I2C_SCL         PB6
#define DISPLAY_I2C_ADDR    0x3C
#define DISPLAY_OFFSET      96

// --- ELRS Module (CRSF over USART2) ---
#define PIN_CRSF_TX         PA2
#define PIN_CRSF_RX         PA3
#define PIN_MODULE_EN       PB14
#define CRSF_BAUDRATE       420000
#define CRSF_MAX_FRAME      64
#define CRSF_NUM_CHANNELS   16
#define CRSF_CHANNEL_MIN    172
#define CRSF_CHANNEL_MID    992
#define CRSF_CHANNEL_MAX    1811

// --- Gimbals (ADC) ---
#define PIN_STICK_AIL       PA0     // Left stick X
#define PIN_STICK_ELE       PC0     // Left stick Y
#define PIN_STICK_THR       PC1     // Right stick Y
#define PIN_STICK_RUD       PC2     // Right stick X

// --- Analog Wheel (centered, top) ---
#define PIN_WHEEL           PA1     // ADC, center-sprung

// --- Battery ---
#define PIN_VBAT            PC5

// --- ADC Config ---
#define NUM_STICKS          4
#define NUM_AUX_ANALOG      1       // wheel
#define NUM_ANALOGS         6       // 4 sticks + 1 wheel + 1 vbat
#define ADC_RESOLUTION      12
#define ADC_MAX             4095
#define ADC_OVERSAMPLE      16

#define VBAT_SCALE          3.128f
#define VBAT_LOW            6.6f
#define VBAT_CRITICAL       6.2f

// --- Front Buttons (active low, internal pullup) ---
#define PIN_BTN_A           PB3     // Short=Enter/OK  Long=Menu
#define PIN_BTN_B           PB4     // Short=Scroll    Long=Back

#define LONG_PRESS_MS       600     // ms to trigger long press

// --- Top Toggle Switches (push on/push off, active low) ---
#define PIN_SW_1            PB5
#define PIN_SW_2            PB8
#define PIN_SW_3            PB9
#define NUM_SWITCHES        3

// --- Buzzer ---
#define PIN_BUZZER          PA8

// --- USB ---
#define PIN_USB_DM          PA11
#define PIN_USB_DP          PA12
#define PIN_USB_VBUS        PA9

// --- SD Card ---
#define PIN_SD_DETECT       PC13

// --- Timing ---
#define LOOP_INTERVAL_US    1000
#define CRSF_INTERVAL_MS    4
#define DISPLAY_INTERVAL_MS 20
#define TELEM_INTERVAL_MS   100
#define INPUT_DEBOUNCE_MS   20

// --- Model ---
#define MAX_MODELS          32
#define MAX_MIXES_PER_CH    4
#define MODEL_NAME_LEN      12

// --- Trims (software only) ---
#define NUM_TRIMS           4
#define TRIM_MAX            100
#define TRIM_MIN            -100
#define TRIM_STEP           2

// --- Free Pins ---
// PA4, PA5, PA6, PA7, PA10
// PB0, PB1, PB2 (BOOT1-add pulldown), PB10, PB11, PB12, PB13
// PC1 thru PC4 partially, PC6-PC12, PC14, PC15
