/**
 * @file SDOtx.ino
 * @brief CAN MREx example: SDO client that writes to and reads from node 2.
 *
 * @details
 * Every 2 seconds this node writes od_mode into node 2's OD at 0x0001:00 over
 * SDO, increments it, then reads node 2's heartbeat interval (0x1017:00).
 * Use it with SDOrx.ino on node 2.
 *
 * @author Chiara Gillam
 *
 * @date_created     05/08/2025
 * @date_modified    30/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see SDOrx.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 1;  // Change this to set your device's node ID

// --- Pin Definitions ---
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive

// --- OD definitions ---
// OD 0x0001:00 (on node 2) – Example mode value to write over SDO. Not PDO mapped.
uint8_t od_mode = 0;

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

    // Start operational so SDOs are sent straight away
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
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
    static uint32_t sdoTimePrev = 0;
    uint32_t currentMs = millis();

    // Run every 2 seconds without blocking
    if (currentMs - sdoTimePrev < 2000) {
        return;
    }
    sdoTimePrev = currentMs;

    // Write mode to (index 0x0001, subindex 0x00) in node 2
    ExecuteSDOWrite(nodeID, 2, 0x0001, 0x00, sizeof(od_mode),
                    &od_mode);  // Node ID, targeted node, index, subindex, size of value, value

    Serial.print("Mode transmitted: ");
    Serial.println(od_mode);
    od_mode++;

    // Read heartbeat interval from node 2 (index 0x1017, subindex 0x00)
    // SDO reads always return 32 bits, so save into a _32 variable first (2.2.1)
    uint32_t heartbeatNode2_32 =
        ExecuteSDORead(nodeID, 2, 0x1017, 0x00);  // Node ID, targeted node, index, subindex
    uint16_t heartbeatNode2 = (uint16_t)heartbeatNode2_32;

    Serial.print("Heartbeat interval of node 2: ");
    Serial.println(heartbeatNode2);
}

// User code end operating modes --------------------------------------------