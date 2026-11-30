/**
 * @file RPDOs.ino
 * @brief CAN MREx example: receives speed and brake from node 1 over RPDO1.
 *
 * @details
 * Maps node 1's TPDO1 (COB-ID 0x181) into this node's od_speed and od_brake,
 * then prints them every 2 seconds. Use it with TPDOs.ino on node 1.
 *
 * @author Chiara Gillam
 *
 * @date_created     01/10/2025
 * @date_modified    01/12/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see TPDOs.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 2;  // Change this to set your device's node ID

// --- Pin Definitions ---
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive

// --- OD definitions ---
// OD 0x2000:01 – Example speed from node 1. RW. Mapped to RPDO1.
uint16_t od_speed = 0;
// OD 0x2001:00 – Example brake from node 1. RW. Mapped to RPDO1.
uint8_t od_brake = 0;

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
    RegisterODEntry(0x2000, 0x01, OD_ACCESS_RW, sizeof(od_speed), &od_speed);
    RegisterODEntry(0x2001, 0x00, OD_ACCESS_RW, sizeof(od_brake), &od_brake);

    // --- Register TPDOs ---

    // --- Register RPDOs ---
    ConfigureRPDO(0, 0x180 + 1, 255, 0);  // COB-ID, transType, inhibit

    PdoMapEntry rpdoEntries[] = {
        {0x2000, 0x01, 16},  // Example: index 0x2000, subindex 1, 16 bits
        {0x2001, 0x00, 8}    // Example: index 0x2001, subindex 0, 8 bits
    };
    MapRPDO(0, rpdoEntries, 2);

    // Start operational so RPDOs are processed straight away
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
        Serial.print("Speed: ");
        Serial.println(od_speed);
        Serial.print("Brake: ");
        Serial.println(od_brake);
    }
}

// User code end operating modes --------------------------------------------