/**
 * @file EMCY_react.ino
 * @brief CAN MREx example: reacts to a major EMCY from another node.
 *
 * @details
 * This node starts in the operational state with its LED off. When a major
 * EMCY arrives on the bus, CAN MREx puts the node into the stopped state and
 * the LED turns on. Use it with EMCY_alert.ino on another node.
 *
 * @author Chiara Gillam
 *
 * @date_created     13/09/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see EMCY_alert.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 1;  // Change this to set your device's node ID

// --- Pin Definitions ---
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive
const int led = 17;  // Turns on when the node is stopped

// --- OD definitions ---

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

    // --- ESP32 IO definitions ---
    pinMode(led, OUTPUT);

    // Start operational so there is something for the EMCY to stop
    od_node_operating_mode = NMT_OPERATIONAL;

    // User code Setup end ------------------------------------------------------
}

void loop() {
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

// --- Stopped mode (This is the default starting point) ---
void StoppedMode() {
    digitalWrite(led, HIGH);
    Serial.println("Off state");
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
    digitalWrite(led, LOW);
    Serial.println("On state");
}

// User code end operating modes --------------------------------------------