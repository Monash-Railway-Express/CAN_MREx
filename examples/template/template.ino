/**
 * @file template.ino
 * @brief CAN MREx template: start every new node from this file.
 *
 * @details
 * Sets up CAN MREx, runs it on its own core, and calls a function for each
 * operating mode. Only write your code between the User code begin / end
 * markers.
 *
 * @author Chiara Gillam
 *
 * @date_created     10/03/2026
 * @date_modified    01/12/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// Includes

// --- CAN MREx variables ---
uint8_t nodeID = 3;             // Change this to set your device's node ID
#define TX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Receive

// --- Pin Definitions ---

// --- OD definitions ---

// User code end ---------------------------------------------------------

void setup() {
    Serial.begin(115200);
    delay(1000);  // Give the serial monitor time to connect
    Serial.println("Serial Coms started at 115200 baud");

    // Initialise CAN MREx and run it on its own core
    InitCANMREx(TX_GPIO_NUM, RX_GPIO_NUM, nodeID);
    xTaskCreatePinnedToCore(CanTask, "CAN Task", 6144, &nodeID, 3, NULL, 0);

    // User code Setup Begin: -------------------------------------------------
    // --- Register OD entries ---

    // --- Register TPDOs ---

    // --- Register RPDOs ---

    // User code Setup end ---------------------------------------------------------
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
    Serial.println("Stopped Mode");
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
    Serial.println("Preop Mode");
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
    Serial.println("Normal Mode");
}

// User code end operating modes --------------------------------------------