/**
 * @file Testing_receive.ino
 * @brief CAN MREx bench test: receiving node (node 2).
 *
 * @details
 * Registers the OD entries and RPDO that Testing_transmit.ino (node 1) tests
 * against, then prints this node's operating mode every 200 ms so you can
 * watch NMT and EMCY changes.
 *
 * @author Chiara Gillam
 *
 * @date_created     10/03/2026
 * @date_modified    01/12/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see Testing_transmit.ino
 */

#include "CAN_MREx.h"  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// Includes

// --- CAN MREx variables ---
uint8_t nodeID = 2;             // Change this to set your device's node ID
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive

// --- Pin Definitions ---

// --- OD definitions ---
// OD 0x2000:01 – Test speed value from node 1. RW. Mapped to RPDO1.
uint16_t od_speed = 0;
// OD 0x2001:00 – Test brake value from node 1. RW. Mapped to RPDO1.
uint8_t od_brake = 0;
// OD 0x0001:00 – Test mode value written by node 1 over SDO. RW. Not PDO mapped.
uint8_t od_mode = 0;

// User code end ---------------------------------------------------------

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("Serial Coms started at 115200 baud");

    // Initialise CAN MREx and run it on its own core
    InitCANMREx(TX_GPIO_NUM, RX_GPIO_NUM, nodeID);
    xTaskCreatePinnedToCore(CanTask, "CAN Task", 6144, &nodeID, 3, NULL, 0);

    // User code Setup Begin: -------------------------------------------------
    // --- Register OD entries ---
    RegisterODEntry(0x2000, 0x01, OD_ACCESS_RW, sizeof(od_speed), &od_speed);
    RegisterODEntry(0x2001, 0x00, OD_ACCESS_RW, sizeof(od_brake), &od_brake);
    RegisterODEntry(0x0001, 0x00, OD_ACCESS_RW, sizeof(od_mode), &od_mode);

    // --- Register TPDOs ---

    // --- Register RPDOs ---
    ConfigureRPDO(0, 0x180 + 1, 255, 0);  // COB-ID, transType, inhibit

    PdoMapEntry rpdoEntries[] = {
        {0x2000, 0x01, 16},  // Example: index 0x2000, subindex 1, 16 bits
        {0x2001, 0x00, 8}    // Example: index 0x2001, subindex 0, 8 bits
    };
    MapRPDO(0, rpdoEntries, 2);

    // User code Setup end ---------------------------------------------------------
}

void loop() {
    // User Code begin loop() ----------------------------------------------------
    static uint32_t printTimePrev = 0;
    uint32_t currentMs = millis();

    // Print every 200 ms without blocking
    if (currentMs - printTimePrev >= 200) {
        printTimePrev = currentMs;
        Serial.print("Operating mode: 0x");
        Serial.println(od_node_operating_mode, HEX);
    }

    // User code end loop() --------------------------------------------------------
}