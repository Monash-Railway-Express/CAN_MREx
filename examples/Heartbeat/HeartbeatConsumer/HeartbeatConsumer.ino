/**
 * @file HeartbeatConsumer.ino
 * @brief CAN MREx example: heartbeat consumer node.
 *
 * @details
 * This node watches the heartbeats of every other node. If a node goes quiet
 * for longer than the heartbeat timeout, CAN MREx sends a major EMCY and this
 * node drops into the stopped state. Use it with HeartbeatProducer.ino on
 * another node.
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
 * @see HeartbeatProducer.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 2;  // Change this to set your device's node ID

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
    EnableHeartbeatMonitoring(true);  // This node is a heartbeat consumer
    xTaskCreatePinnedToCore(CanTask, "CAN Task", 4096, &nodeID, 3, NULL, 0);

    // User code Setup Begin: -------------------------------------------------
    // --- Register OD entries ---

    // --- Register TPDOs ---

    // --- Register RPDOs ---

    // Start operational so a heartbeat timeout has something to stop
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
    static uint32_t printTimePrev = 0;
    uint32_t currentMs = millis();

    // Non-blocking so CAN and the rest of loop() keep running
    if (currentMs - printTimePrev >= 1000) {
        printTimePrev = currentMs;
        Serial.println("Emergency stop");
    }
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
}

// User code end operating modes --------------------------------------------