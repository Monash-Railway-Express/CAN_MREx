/**
 * @file CM_Heartbeat.cpp
 * @brief CAN MREx Heartbeat producer and consumer.
 *
 * @details
 * Producer: periodically transmits this node's NMT state on
 * HEARTBEAT_COB_ID_BASE + nodeID.
 * Consumer: records heartbeats from other nodes and sends a major EMCY
 * when a node's heartbeat times out.
 *
 * @author Chiara Gillam
 *
 * @date_created     12/09/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see CM_Heartbeat.h
 * @see CM_EMCY.h
 * @see CM_ObjectDictionary.h
 */

/*
 * TODO(Chiara): Heartbeat timeout bugs
 * - EMCY is sent with the dead node's ID (i) as the sender, so it goes out on
 *   COB-ID 0x080 + i and looks like the dead node raised it. Should be sent
 *   from this node's ID with the dead node's ID in data byte 1.
 *   Needs SendEMCY(priority, senderID, faultNodeID, errorCode) and
 *   CheckHeartbeatTimeouts(nodeID).
 * - Timed-out nodes are never cleared, so a major EMCY is re-sent every
 *   HEARTBEAT_CHECK_INTERVAL_MS forever. Set lastHeartbeat = 0 after reporting
 *   so it fires once and re-arms on the next heartbeat.
 */

#include "CM_Heartbeat.h"

#include "CM_EMCY.h"
#include "CM_ObjectDictionary.h"

// --- Heartbeat constants ---
#define HEARTBEAT_DLC                 1
#define HEARTBEAT_BYTE_STATE          0
#define HEARTBEAT_TX_TIMEOUT_MS       100
#define HEARTBEAT_TIMEOUT_MS          1500  // 1.5 seconds
#define HEARTBEAT_CHECK_INTERVAL_MS   1000
#define HEARTBEAT_STATE_UNKNOWN       0x00

#define EMCY_CODE_HEARTBEAT_TIMEOUT   0x00000101

nodeHeartbeat e_heartbeat_table[MAX_NODES];
bool heartbeat_monitoring_enabled = true;

static uint32_t heartbeat_send_time_prev = 0;

// --- Producer Functions ---
void SendHeartbeat(uint8_t nodeID) {
    uint32_t currentMs = millis();
    if (currentMs - heartbeat_send_time_prev >= od_heartbeat_interval) {
        twai_message_t txMsg;
        txMsg.identifier = HEARTBEAT_COB_ID_BASE + nodeID;
        txMsg.data_length_code = HEARTBEAT_DLC;
        txMsg.data[HEARTBEAT_BYTE_STATE] = od_node_operating_mode;
        txMsg.flags = TWAI_MSG_FLAG_NONE;

        if (twai_transmit(&txMsg, pdMS_TO_TICKS(HEARTBEAT_TX_TIMEOUT_MS)) == ESP_OK) {
            heartbeat_send_time_prev = currentMs;
        }
    }
}

// --- Consumer Functions ---
void ReceiveHeartbeat(const twai_message_t& rxMsg) {
    if (!heartbeat_monitoring_enabled) {
        return;
    }

    uint8_t nodeIndex = rxMsg.identifier - HEARTBEAT_COB_ID_BASE;
    if (nodeIndex < MAX_NODES && rxMsg.data_length_code >= HEARTBEAT_DLC) {
        e_heartbeat_table[nodeIndex].hbOperatingMode = rxMsg.data[HEARTBEAT_BYTE_STATE];
        e_heartbeat_table[nodeIndex].lastHeartbeat = millis();
    }
}

void CheckHeartbeatTimeouts() {
    if (!heartbeat_monitoring_enabled) {
        return;
    }

    static uint32_t checkTimePrev = 0;
    uint32_t currentMs = millis();

    if (currentMs - checkTimePrev < HEARTBEAT_CHECK_INTERVAL_MS) {
        return;
    }
    checkTimePrev = currentMs;

    for (uint8_t i = 0; i < MAX_NODES; i++) {
        if (e_heartbeat_table[i].lastHeartbeat > 0 &&
            currentMs - e_heartbeat_table[i].lastHeartbeat > HEARTBEAT_TIMEOUT_MS) {
            SendEMCY(EMCY_PRIORITY_MAJOR, i, EMCY_CODE_HEARTBEAT_TIMEOUT);
            Serial.print("Error 0x00000101: Heartbeat timeout on node ");
            Serial.println(i);
        }
    }
}

void SetupHeartbeatConsumer() {
    for (uint8_t i = 0; i < MAX_NODES; i++) {
        e_heartbeat_table[i].hbOperatingMode = HEARTBEAT_STATE_UNKNOWN;
        e_heartbeat_table[i].lastHeartbeat = 0;
    }
}

void EnableHeartbeatMonitoring(bool enable) {
    heartbeat_monitoring_enabled = enable;
}

bool IsHeartbeatMonitoringEnabled() {
    return heartbeat_monitoring_enabled;
}

const nodeHeartbeat* GetHeartbeatTable() {
    return e_heartbeat_table;
}