/**
 * GameCube Controller Button Mapping
 * 
 * This header file provides convenient mappings for connecting physical buttons
 * to the Raspberry Pi Pico GPIO pins. Customize these pin assignments based on
 * your hardware setup.
 */

#ifndef BUTTON_MAPPING_H
#define BUTTON_MAPPING_H

// Button GPIO pin assignments
// Customize these based on your wiring
#define PIN_BTN_A       3
#define PIN_BTN_B       4
#define PIN_BTN_X       5
#define PIN_BTN_Y       6
#define PIN_BTN_START   7
#define PIN_BTN_Z       8
#define PIN_BTN_L       9
#define PIN_BTN_R       10
#define PIN_BTN_DUP     11
#define PIN_BTN_DDOWN   12
#define PIN_BTN_DLEFT   13
#define PIN_BTN_DRIGHT  14

// Analog stick potentiometer pins (ADC)
// Pico has ADC on GPIO 26-29
#define PIN_STICK_X     26  // ADC0
#define PIN_STICK_Y     27  // ADC1
#define PIN_CSTICK_X    28  // ADC2
#define PIN_CSTICK_Y    29  // ADC3 (also used by VSYS, be careful)

// Trigger analog pins
// You can use digital pins if you only want digital triggers
#define PIN_L_ANALOG    15
#define PIN_R_ANALOG    16

// Helper function to initialize all button pins
inline void initButtonPins() {
    // Digital buttons (active low with internal pullup)
    pinMode(PIN_BTN_A, INPUT_PULLUP);
    pinMode(PIN_BTN_B, INPUT_PULLUP);
    pinMode(PIN_BTN_X, INPUT_PULLUP);
    pinMode(PIN_BTN_Y, INPUT_PULLUP);
    pinMode(PIN_BTN_START, INPUT_PULLUP);
    pinMode(PIN_BTN_Z, INPUT_PULLUP);
    pinMode(PIN_BTN_L, INPUT_PULLUP);
    pinMode(PIN_BTN_R, INPUT_PULLUP);
    pinMode(PIN_BTN_DUP, INPUT_PULLUP);
    pinMode(PIN_BTN_DDOWN, INPUT_PULLUP);
    pinMode(PIN_BTN_DLEFT, INPUT_PULLUP);
    pinMode(PIN_BTN_DRIGHT, INPUT_PULLUP);
    
    // Analog inputs for sticks
    pinMode(PIN_STICK_X, INPUT);
    pinMode(PIN_STICK_Y, INPUT);
    pinMode(PIN_CSTICK_X, INPUT);
    pinMode(PIN_CSTICK_Y, INPUT);
    
    // Analog inputs for triggers (or digital if preferred)
    pinMode(PIN_L_ANALOG, INPUT_PULLUP);
    pinMode(PIN_R_ANALOG, INPUT_PULLUP);
}

// Helper function to read button state (returns true if pressed)
inline bool readButton(int pin) {
    return digitalRead(pin) == LOW; // Active low
}

// Helper function to convert ADC reading (0-1023) to GameCube range (0-255)
inline uint8_t adcToGC(int adcValue) {
    // Map 0-1023 to 0-255
    return (adcValue * 255) / 1023;
}

// Helper function to convert ADC reading to centered joystick value
// GameCube sticks use 128 as center, 0-255 range
inline uint8_t adcToJoystick(int adcValue) {
    // Assuming potentiometer centered at 512 (middle of 0-1023)
    // Map to 0-255 with 128 as center
    return adcToGC(adcValue);
}

#endif // BUTTON_MAPPING_H
