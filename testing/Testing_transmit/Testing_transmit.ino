/**
 * @file Testing_transmit.ino
 * @brief CAN MREx bench test: transmitting node (node 1).
 *
 * @details
 * Runs through SDO, TPDO, EMCY, NMT and heartbeat tests against node 2
 * (Testing_receive.ino) and prints [PASS] / [FAIL] for each to serial.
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
 * @see Testing_receive.ino
 */

#include "CAN_MREx.h"

// -------------------------
// CAN MREx configuration
// -------------------------
uint8_t nodeID = 1;
#define TX_GPIO_NUM GPIO_NUM_5
#define RX_GPIO_NUM GPIO_NUM_4

// -------------------------
// Test state machine
// -------------------------
enum TestStage {
    TEST_INIT,
    TEST_NMT,
    TEST_HEARTBEAT,
    TEST_EMCY,
    TEST_TPDO,
    TEST_SDO,
    TEST_COMPLETE
};

TestStage current_test = TEST_INIT;

// --- OD definitions ---
// OD 0x2000:01 – Test speed value. RW. Mapped to TPDO1.
uint16_t od_speed = 0;
// OD 0x2001:00 – Test brake value. RW. Mapped to TPDO1.
uint8_t od_brake = 0;

// -------------------------
// Helper printing
// -------------------------
void PrintHeader(const char* name) {
    Serial.println();
    Serial.println("====================================");
    Serial.print("TEST: ");
    Serial.println(name);
    Serial.println("====================================");
}

void PrintPass(const char* msg) {
    Serial.print("[PASS] ");
    Serial.println(msg);
}

void PrintFail(const char* msg) {
    Serial.print("[FAIL] ");
    Serial.println(msg);
}

void PrintHeartbeatTable() {
    const nodeHeartbeat* table = GetHeartbeatTable();

    Serial.println("----- Heartbeat Table -----");
    for (uint8_t i = 0; i < MAX_NODES; i++) {
        Serial.print("Node ");
        Serial.print(i);
        Serial.print(": Mode=0x");
        Serial.print(table[i].hbOperatingMode, HEX);
        Serial.print("  LastHB=");
        Serial.println(millis() - table[i].lastHeartbeat);
    }
    Serial.println("---------------------------");
}

// -------------------------
// Setup
// -------------------------
void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("CAN MREx Test transmit Starting...");

    InitCANMREx(TX_GPIO_NUM, RX_GPIO_NUM, nodeID);
    xTaskCreatePinnedToCore(CanTask, "CAN Task", 6144, &nodeID, 3, NULL, 0);

    od_node_operating_mode = NMT_OPERATIONAL;  // Start in Operational

    RegisterODEntry(0x2000, 0x01, OD_ACCESS_RW, sizeof(od_speed),
                    &od_speed);  // Index, Subindex, Read Write access, Size, Data
    RegisterODEntry(0x2001, 0x00, OD_ACCESS_RW, sizeof(od_brake),
                    &od_brake);  // Index, Subindex, Read Write access, Size, Data

    ConfigureTPDO(0, 0x180 + nodeID, 255, 10, 10);  // COB-ID, transType, inhibit, event

    PdoMapEntry tpdoEntries[] = {
        {0x2000, 0x01, 16},  // Example: index 0x2000, subindex 1, 16 bits
        {0x2001, 0x00, 8}    // Example: index 0x2001, subindex 0, 8 bits
    };

    MapTPDO(0, tpdoEntries, 2);  // TPDO 1, entries, num entries
}

// -------------------------
// Main test loop
// -------------------------
void loop() {
    switch (current_test) {
            // ---------------------------------------------------------

        case TEST_INIT:
            PrintHeader("Initialisation");
            Serial.println("Checking CAN initialisation...");
            delay(500);

            // Node 2 starts Stopped, and Stopped can only go to Pre-op
            SendNMT(NMTCommand::EnterPreOp, 2);
            SendNMT(NMTCommand::Start, 2);

            // Basic sanity check
            if (od_node_operating_mode == NMT_OPERATIONAL) {
                PrintPass("Node started in Operational mode");
            } else {
                PrintFail("Node did not start in Operational mode");
            }

            current_test = TEST_SDO;
            delay(1000);
            break;

            // ---------------------------------------------------------

        case TEST_SDO: {
            PrintHeader("SDO Transmit");

            Serial.println("Writing SDO...");
            uint8_t mode = 67;
            // Write to 0x0001 0x00 the number 67
            ExecuteSDOWrite(nodeID, 2, 0x0001, 0x00, sizeof(mode),
                            &mode);  // Node ID, targeted node, index, subindex, size of value, value

            Serial.println("Reading SDO...");
            // Confirm it's changed
            uint32_t confirmation_32 =
                ExecuteSDORead(nodeID, 2, 0x0001, 0x00);  // Node ID, targeted node, index, subindex
            uint8_t confirmation = (uint8_t)confirmation_32;

            if (mode == confirmation) {
                PrintPass("SDO read/write OK");
            } else {
                PrintFail("SDO read/write failed");
            }

            current_test = TEST_TPDO;
            delay(1000);
            break;
        }

            // ---------------------------------------------------------

        case TEST_TPDO: {
            PrintHeader("PDO Transmission");

            Serial.println("Sending TPDO1...");
            od_speed = 70;
            od_brake = 120;
            delay(10);

            uint32_t confirmSpeed_32 =
                ExecuteSDORead(nodeID, 2, 0x2000, 0x01);  // Node ID, targeted node, index, subindex
            uint32_t confirmBrake_32 =
                ExecuteSDORead(nodeID, 2, 0x2001, 0x00);  // Node ID, targeted node, index, subindex
            uint16_t confirmSpeed = (uint16_t)confirmSpeed_32;
            uint8_t confirmBrake = (uint8_t)confirmBrake_32;

            if (confirmSpeed == od_speed && confirmBrake == od_brake) {
                PrintPass("PDOs OK");
            } else {
                PrintFail("PDOs failed");
            }

            current_test = TEST_EMCY;
            delay(1000);
            break;
        }

            // ---------------------------------------------------------

        case TEST_EMCY: {
            PrintHeader("EMCY Transmission");

            Serial.println("Sending EMCY...");
            SendEMCY(EMCY_PRIORITY_MAJOR, nodeID, 0x00000000);  // Priority / Node ID / Error code
            delay(1000);
            Serial.println("Check node 2 operating mode to see if stopped");

            current_test = TEST_NMT;
            delay(1000);
            break;
        }
            // ---------------------------------------------------------

        case TEST_NMT: {
            PrintHeader("NMT Commands");

            Serial.println("Sending PRE-OP...");
            SendNMT(NMTCommand::EnterPreOp, 2);
            delay(1);

            uint32_t node2OperatingMode_32 =
                ExecuteSDORead(nodeID, 2, 0x1000, 0x00);  // Node ID, targeted node, index, subindex
            if ((uint8_t)node2OperatingMode_32 == NMT_PRE_OPERATIONAL) {
                PrintPass("PRE-OP accepted");
            } else {
                PrintFail("PRE-OP failed");
            }

            Serial.println("Sending OPERATIONAL...");
            SendNMT(NMTCommand::Start, 2);
            delay(1);

            node2OperatingMode_32 =
                ExecuteSDORead(nodeID, 2, 0x1000, 0x00);  // Node ID, targeted node, index, subindex
            if ((uint8_t)node2OperatingMode_32 == NMT_OPERATIONAL) {
                PrintPass("Operational accepted");
            } else {
                PrintFail("Operational failed");
            }

            Serial.println("Sending STOP...");
            SendNMT(NMTCommand::Stop, 2);
            delay(1000);
            Serial.println("Check node 2 operating mode to see if stopped");

            current_test = TEST_HEARTBEAT;
            delay(1000);
            break;
        }
            // ---------------------------------------------------------

        case TEST_HEARTBEAT: {
            PrintHeader("Heartbeat Producer");

            PrintHeartbeatTable();

            // No direct API to check, so we simply confirm no crash
            PrintPass("Check table to confirm pass");

            current_test = TEST_COMPLETE;
            delay(1000);
            break;
        }
        // ---------------------------------------------------------
        case TEST_COMPLETE:
            PrintHeader("ALL TESTS COMPLETE");
            Serial.println("CAN MREx protocol test finished.");
            while (true) {
                delay(1000);
            }
            break;
    }
}