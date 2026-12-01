/**
 * @file CM_Heartbeat.h
 * @brief CAN MREx Heartbeat producer and consumer interface.
 *
 * @details
 * Declares the heartbeat producer (periodically sends this node's NMT state)
 * and consumer (tracks other nodes' heartbeats and raises an EMCY on timeout).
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
 * @see CM_Heartbeat.cpp
 */

#ifndef CM_HEARTBEAT_H
#define CM_HEARTBEAT_H

#include <Arduino.h>
#include <driver/twai.h>

#define MAX_NODES 16  // Adjust based on your network size

#define HEARTBEAT_COB_ID_BASE 0x700

typedef struct {
    uint8_t hbOperatingMode;
    uint32_t lastHeartbeat;
} nodeHeartbeat;

extern nodeHeartbeat e_heartbeat_table[MAX_NODES];

/**
 * @brief Enable or disable heartbeat consumer monitoring.
 *
 * @param enable  True to enable monitoring, false to disable.
 */
void EnableHeartbeatMonitoring(bool enable);

/**
 * @brief Check whether heartbeat consumer monitoring is enabled.
 *
 * @return True if monitoring is enabled.
 */
bool IsHeartbeatMonitoringEnabled();

/**
 * @brief Get read-only access to the heartbeat consumer table.
 *
 * @return Pointer to the table of MAX_NODES entries, indexed by node ID.
 */
const nodeHeartbeat* GetHeartbeatTable();

/**
 * @brief Send this node's heartbeat if the heartbeat interval has elapsed.
 *
 * Non-blocking apart from the TWAI transmit timeout. Sends this node's
 * current od_node_operating_mode.
 *
 * @param nodeID  This node's CAN MREx node ID.
 */
void SendHeartbeat(uint8_t nodeID);

/**
 * @brief Record a received heartbeat in the consumer table.
 *
 * Ignored if monitoring is disabled or the node ID is out of range.
 *
 * @param rxMsg  Received heartbeat frame.
 */
void ReceiveHeartbeat(const twai_message_t& rxMsg);

/**
 * @brief Check all tracked nodes for heartbeat timeouts.
 *
 * Runs at most once per HEARTBEAT_CHECK_INTERVAL_MS. Sends a major EMCY for
 * every node whose last heartbeat is older than HEARTBEAT_TIMEOUT_MS.
 * Side effect: a major EMCY sets od_node_operating_mode to NMT_STOPPED.
 */
void CheckHeartbeatTimeouts();

/**
 * @brief Clear the heartbeat consumer table. Call once during initialisation.
 */
void SetupHeartbeatConsumer();

#endif  // CM_HEARTBEAT_H

