/**
 * @file SDOrx.ino
 * @brief CAN MREx example: SDO server that receives writes from another node.
 *
 * @details
 * Registers od_mode at OD 0x0001:00 so other nodes can read and write it over
 * SDO. CAN MREx answers the SDO requests automatically on the CAN task; this
 * sketch just prints the current value every 2 seconds. Use it with SDOtx.ino
 * on node 1.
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
 * @see SDOtx.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 2;  // Change this to set your device's node ID

// --- Pin Definitions ---
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive

// --- OD definitions ---
// OD 0x0001:00 – Example mode value written by node 1. RW. Not PDO mapped.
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
    RegisterODEntry(0x0001, 0x00, OD_ACCESS_RW, sizeof(od_mode), &od_mode);
    // Heartbeat interval (0x1017:00) is already registered automatically

    // --- Register TPDOs ---

    // --- Register RPDOs ---

    // Start operational so node 1 can send SDOs straight away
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
    static uint32_t printTimePrev = 0;
    uint32_t currentMs = millis();

    // Print every 2 seconds without blocking
    if (currentMs - printTimePrev >= 2000) {
        printTimePrev = currentMs;
        Serial.print("Mode in OD: ");
        Serial.println(od_mode);
    }
}

// User code end operating modes --------------------------------------------