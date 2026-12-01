/**
 * @file NMT_slave.ino
 * @brief CAN MREx example: node controlled by NMT commands from node 1.
 *
 * @details
 * The LED shows which state node 1 has put this node in: off when stopped,
 * a slow blink in pre-operational and a fast blink in operational. Use it with
 * NMT_master.ino on node 1.
 *
 * @author Chiara Gillam
 *
 * @date_created     05/08/2025
 * @date_modified    01/12/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see NMT_master.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 2;  // Change this to set your device's node ID

// --- Pin Definitions ---
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive
const int led = 17;

// --- OD definitions ---

// LED blink state, shared by pre-op and operational
uint32_t led_time_prev = 0;
bool led_state = false;

// User code end ---------------------------------------------------------

void setup() {
    Serial.begin(115200);
    delay(1000);  // Give the serial monitor time to connect
    Serial.println("Serial Coms started at 115200 baud");

    // Initialise CAN MREx and run it on its own core
    InitCANMREx(TX_GPIO_NUM, RX_GPIO_NUM, nodeID);
    xTaskCreatePinnedToCore(CanTask, "CAN Task", 4096, &nodeID, 3, NULL, 0);

    // User code Setup Begin: -------------------------------------------------
    // --- Register OD entries ---

    // --- Register TPDOs ---

    // --- Register RPDOs ---

    pinMode(led, OUTPUT);

    // User code Setup end ------------------------------------------------------
}

void loop() {
    Serial.print("Operating mode: 0x");
    Serial.println(od_node_operating_mode, HEX);

    switch (od_node_operating_mode) {
        case NMT_STOPPED:
            StoppedMode();
            break;

        case NMT_PRE_OPERATIONAL:
            PreOpMode();
            break;

        case NMT_OPERATIONAL:
            OperationalMode();
            break;

        default:
            StoppedMode();  // fail-safe
            break;
    }
}

// User Code begin operating modes ------------------------------------------

// Toggle the LED every intervalMs without blocking
void BlinkLed(uint32_t intervalMs) {
    uint32_t currentMs = millis();

    if (currentMs - led_time_prev >= intervalMs) {
        led_time_prev = currentMs;
        led_state = !led_state;
        digitalWrite(led, led_state ? HIGH : LOW);
    }
}

// --- Stopped mode (This is the default starting point) ---
void StoppedMode() {
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
    BlinkLed(700);  // Slow blink
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
    BlinkLed(250);  // Fast blink
}

// User code end operating modes --------------------------------------------