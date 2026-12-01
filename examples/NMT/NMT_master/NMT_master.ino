/**
 * @file NMT_master.ino
 * @brief CAN MREx example: NMT controller that cycles node 2 through its states.
 *
 * @details
 * Every 4 seconds this node sends node 2 the next NMT command:
 * Stopped → Pre-operational → Operational → Stopped. Use it with
 * NMT_slave.ino on node 2, whose LED blinks faster in each state.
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
 * @see NMT_slave.ino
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
    static uint32_t nmtTimePrev = 0;
    static uint8_t node2State = NMT_STOPPED;  // What we last told node 2 to be
    uint32_t currentMs = millis();

    // Send the next command every 4 seconds without blocking
    if (currentMs - nmtTimePrev < 4000) {
        return;
    }
    nmtTimePrev = currentMs;

    if (node2State == NMT_STOPPED) {
        SendNMT(NMTCommand::EnterPreOp, 2);
        node2State = NMT_PRE_OPERATIONAL;
    } else if (node2State == NMT_PRE_OPERATIONAL) {
        SendNMT(NMTCommand::Start, 2);
        node2State = NMT_OPERATIONAL;
    } else {
        SendNMT(NMTCommand::Stop, 2);
        node2State = NMT_STOPPED;
    }

    Serial.print("Node 2 state: 0x");
    Serial.println(node2State, HEX);
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
}

// User code end operating modes --------------------------------------------