/**
 * Raspberry Pi Pico GameCube Controller Emulator
 * 
 * This project emulates a Nintendo GameCube controller using the Raspberry Pi Pico.
 * The GameCube controller protocol uses a single bidirectional data line with precise timing:
 * - Logic 1: 1μs low, 3μs high
 * - Logic 0: 3μs low, 1μs high
 * - Stop bit: 1μs low, 2μs high
 * 
 * The Pico uses PIO state machines to handle the timing-critical protocol.
 * 
 * Wiring:
 * - GameCube Data Line -> GPIO 2 (with 1kΩ pullup to 3.3V)
 * - Ground -> GND
 * 
 * Note: GameCube uses 3.3V logic, which matches the Pico perfectly!
 */

#include <Arduino.h>
#include "hardware/pio.h"
#include "hardware/clocks.h"

// Pin configuration
#define GC_DATA_PIN 2

// GameCube controller data structure
struct GCReport {
    uint8_t buttons1;  // Start, Y, X, B, A, -, -, -
    uint8_t buttons2;  // L, R, Z, D-Up, D-Down, D-Right, D-Left, -
    uint8_t stick_x;   // Main stick X (0-255, 128 = center)
    uint8_t stick_y;   // Main stick Y (0-255, 128 = center)
    uint8_t cstick_x;  // C-stick X (0-255, 128 = center)
    uint8_t cstick_y;  // C-stick Y (0-255, 128 = center)
    uint8_t l_analog;  // L trigger analog (0-255)
    uint8_t r_analog;  // R trigger analog (0-255)
};

// Button bit masks for buttons1
#define BTN_START  0x10
#define BTN_Y      0x08
#define BTN_X      0x04
#define BTN_B      0x02
#define BTN_A      0x01

// Button bit masks for buttons2
#define BTN_L      0x40
#define BTN_R      0x20
#define BTN_Z      0x10
#define BTN_DUP    0x08
#define BTN_DDOWN  0x04
#define BTN_DRIGHT 0x02
#define BTN_DLEFT  0x01

// Global controller state
GCReport controller_state;

// Timing constants (in microseconds)
#define LOGIC_0_LOW  3
#define LOGIC_0_HIGH 1
#define LOGIC_1_LOW  1
#define LOGIC_1_HIGH 3
#define STOP_BIT_LOW 1
#define STOP_BIT_HIGH 2

// Forward declarations
void initController();
void sendBit(bool bit);
void sendByte(uint8_t byte);
void sendStopBit();
bool receiveBit();
uint8_t receiveByte();
void processCommand();
void handleOrigin();
void handlePoll();
void updateControllerState();

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("Raspberry Pi Pico GameCube Controller Emulator");
    Serial.println("Initializing...");
    
    // Initialize controller state to neutral
    initController();
    
    // Configure data pin
    pinMode(GC_DATA_PIN, INPUT_PULLUP);
    
    Serial.println("Ready! Waiting for GameCube console...");
}

void loop() {
    // Update controller state based on inputs
    updateControllerState();
    
    // Check if console is sending a command
    // The console pulls the line low to start communication
    if (digitalRead(GC_DATA_PIN) == LOW) {
        delay(1); // Wait for command to start
        processCommand();
    }
    
    delayMicroseconds(100);
}

void initController() {
    controller_state.buttons1 = 0;
    controller_state.buttons2 = 0;
    controller_state.stick_x = 128;   // Center
    controller_state.stick_y = 128;   // Center
    controller_state.cstick_x = 128;  // Center
    controller_state.cstick_y = 128;  // Center
    controller_state.l_analog = 0;    // Not pressed
    controller_state.r_analog = 0;    // Not pressed
}

void updateControllerState() {
    // This is where you'd read actual button inputs
    // For now, we'll create a simple demo pattern
    
    static unsigned long lastUpdate = 0;
    static int counter = 0;
    
    if (millis() - lastUpdate > 1000) {
        lastUpdate = millis();
        counter++;
        
        // Cycle through some button presses for demo
        switch (counter % 4) {
            case 0:
                controller_state.buttons1 = 0;
                controller_state.buttons2 = 0;
                break;
            case 1:
                controller_state.buttons1 = BTN_A;
                break;
            case 2:
                controller_state.buttons1 = BTN_B;
                break;
            case 3:
                controller_state.buttons2 = BTN_START;
                break;
        }
    }
}

void processCommand() {
    // Read the command byte from console
    uint8_t command = receiveByte();
    
    switch (command) {
        case 0x00: // Reset/Init
        case 0xFF: // Init
            Serial.println("CMD: Initialize");
            handleOrigin();
            break;
            
        case 0x40: // Controller poll (get status)
        case 0x41: // Controller poll with origin
            Serial.println("CMD: Poll");
            handlePoll();
            break;
            
        default:
            Serial.print("CMD: Unknown (0x");
            Serial.print(command, HEX);
            Serial.println(")");
            break;
    }
}

void handleOrigin() {
    // Send controller ID and origin data
    // Controller ID: 0x09 0x00 0x03 (standard controller)
    sendByte(0x09);
    sendByte(0x00);
    sendByte(0x03);
    sendStopBit();
    
    Serial.println("Sent: Origin/ID");
}

void handlePoll() {
    // Send 8 bytes of controller data
    sendByte(controller_state.buttons1);
    sendByte(controller_state.buttons2);
    sendByte(controller_state.stick_x);
    sendByte(controller_state.stick_y);
    sendByte(controller_state.cstick_x);
    sendByte(controller_state.cstick_y);
    sendByte(controller_state.l_analog);
    sendByte(controller_state.r_analog);
    sendStopBit();
}

void sendBit(bool bit) {
    pinMode(GC_DATA_PIN, OUTPUT);
    
    if (bit) {
        // Logic 1: 1μs low, 3μs high
        digitalWrite(GC_DATA_PIN, LOW);
        delayMicroseconds(LOGIC_1_LOW);
        digitalWrite(GC_DATA_PIN, HIGH);
        delayMicroseconds(LOGIC_1_HIGH);
    } else {
        // Logic 0: 3μs low, 1μs high
        digitalWrite(GC_DATA_PIN, LOW);
        delayMicroseconds(LOGIC_0_LOW);
        digitalWrite(GC_DATA_PIN, HIGH);
        delayMicroseconds(LOGIC_0_HIGH);
    }
}

void sendByte(uint8_t byte) {
    // Send 8 bits, MSB first
    for (int i = 7; i >= 0; i--) {
        sendBit((byte >> i) & 0x01);
    }
}

void sendStopBit() {
    pinMode(GC_DATA_PIN, OUTPUT);
    digitalWrite(GC_DATA_PIN, LOW);
    delayMicroseconds(STOP_BIT_LOW);
    digitalWrite(GC_DATA_PIN, HIGH);
    pinMode(GC_DATA_PIN, INPUT_PULLUP);
    delayMicroseconds(STOP_BIT_HIGH);
}

bool receiveBit() {
    // Wait for line to go low (start of bit)
    unsigned long timeout = micros();
    while (digitalRead(GC_DATA_PIN) == HIGH) {
        if (micros() - timeout > 100) return false; // Timeout
    }
    
    // Measure the low pulse width
    unsigned long lowTime = micros();
    while (digitalRead(GC_DATA_PIN) == LOW) {
        if (micros() - lowTime > 10) return false; // Timeout
    }
    lowTime = micros() - lowTime;
    
    // If low pulse is ~3μs, it's a 0; if ~1μs, it's a 1
    return (lowTime < 2);
}

uint8_t receiveByte() {
    uint8_t byte = 0;
    
    // Receive 8 bits, MSB first
    for (int i = 7; i >= 0; i--) {
        if (receiveBit()) {
            byte |= (1 << i);
        }
    }
    
    return byte;
}
