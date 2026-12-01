/**
 * @file HeartbeatProducer.ino
 * @brief CAN MREx example: heartbeat producer that simulates dropping out.
 *
 * @details
 * Every node sends a heartbeat automatically from the CAN task. While in the
 * stopped state, this example pauses the CAN task every 10 seconds for longer
 * than the heartbeat timeout, so a heartbeat consumer (HeartbeatConsumer.ino)
 * sees this node drop out and raises a major EMCY.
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
 * @see HeartbeatConsumer.ino
 */

#include <CAN_MREx.h>  // Includes all CAN MREx files

// User code begin: ------------------------------------------------------
// --- CAN MREx initialisation ---
uint8_t nodeID = 1;  // Change this to set your device's node ID

// --- Pin Definitions ---
#define TX_GPIO_NUM GPIO_NUM_5  // Set GPIO pin for CAN Transmit
#define RX_GPIO_NUM GPIO_NUM_4  // Set GPIO pin for CAN Receive

// --- OD definitions ---

// Handle to the CAN task so the example can pause it
TaskHandle_t can_task_handle = NULL;

// User code end ---------------------------------------------------------

void setup() {
    Serial.begin(115200);
    delay(1000);  // Give the serial monitor time to connect
    Serial.println("Serial Coms started at 115200 baud");

    // Initialise CAN MREx and run it on its own core
    InitCANMREx(TX_GPIO_NUM, RX_GPIO_NUM, nodeID);
    xTaskCreatePinnedToCore(CanTask, "CAN Task", 4096, &nodeID, 3, &can_task_handle, 0);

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
    static uint32_t dropoutTimePrev = 0;
    static bool droppedOut = false;
    uint32_t currentMs = millis();

    // Heartbeats are sent by the CAN task, so pausing it is what makes this
    // node go silent. Blocking loop() would not stop them.
    if (!droppedOut && currentMs - dropoutTimePrev >= 10000) {
        Serial.println("Simulating node dropout");
        vTaskSuspend(can_task_handle);
        droppedOut = true;
        dropoutTimePrev = currentMs;
    } else if (droppedOut && currentMs - dropoutTimePrev >= 2000) {  // longer than the 1.5 s heartbeat timeout
        vTaskResume(can_task_handle);
        Serial.println("Node back online");
        droppedOut = false;
        dropoutTimePrev = currentMs;
    }
}

// --- Pre operational state (This is where you can do checks and make sure that everything is okay) ---
void PreOpMode() {
}

// --- Operational state (Normal operating mode) ---
void OperationalMode() {
}

// User code end operating modes --------------------------------------------