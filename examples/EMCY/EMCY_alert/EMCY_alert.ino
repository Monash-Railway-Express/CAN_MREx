/**
 * @file EMCY_alert.ino
 * @brief CAN MREx example: sends a major EMCY on a timer.
 *
 * @details
 * While in the stopped state this node counts down 5 seconds, sends a major
 * EMCY to the bus, then waits 20 seconds and repeats. Use it with
 * EMCY_react.ino on another node to see a major EMCY stop that node.
 *
 * @author Chiara Gillam
 *
 * @date_created     05/08/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see EMCY_react.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 1;  // Change this to set your device's node ID

// --- Pin Definitions ---
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive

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
    static uint32_t cycleTimePrev = millis();
    static bool countdownStarted = false;
    static bool emcySent = false;
    uint32_t currentMs = millis();

    if (!countdownStarted) {
        Serial.println("Emergency stop in 5 seconds");
        countdownStarted = true;
    }

    if (!emcySent && currentMs - cycleTimePrev >= 5000) {
        Serial.println("Emergency stop");
        SendEMCY(EMCY_PRIORITY_MAJOR, nodeID, 0x00000000);
        emcySent = true;
    }

    // Start the next countdown 20 s after the EMCY
    if (currentMs - cycleTimePrev >= 25000) {
        cycleTimePrev = currentMs;
        countdownStarted = false;
        emcySent = false;
    }
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
}

// User code end operating modes --------------------------------------------