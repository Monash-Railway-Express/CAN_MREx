/**
 * @file CM_Handler.cpp
 * @brief CAN MREx message handler.
 *
 * @details
 * Services periodic transmissions (TPDOs, heartbeat), checks heartbeat
 * timeouts and routes received frames to the NMT, EMCY, PDO, SDO and
 * heartbeat modules based on COB-ID and the node's NMT state.
 *
 * @author Chiara Gillam
 *
 * @date_created     06/08/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see CM_Handler.h
 * @see CM_EMCY.h
 * @see CM_Heartbeat.h
 * @see CM_NMT.h
 * @see CM_PDO.h
 * @see CM_SDO.h
 */

#include "CM_Handler.h"

#include <driver/twai.h>

#include "CM_EMCY.h"
#include "CM_Heartbeat.h"
#include "CM_NMT.h"
#include "CM_ObjectDictionary.h"
#include "CM_PDO.h"
#include "CM_SDO.h"

// --- Receive timeout ---
#define CAN_RX_TIMEOUT_MS 5

// --- COB-ID ranges ---
#define COB_ID_NMT              0x000
#define COB_ID_EMCY_MIN         0x081
#define COB_ID_EMCY_MAX         0x0FF
#define COB_ID_PDO_MIN          0x180
#define COB_ID_PDO_MAX          0x57F
#define COB_ID_SDO_RESPONSE_MIN 0x580
#define COB_ID_SDO_RESPONSE_MAX 0x5FF
#define COB_ID_SDO_REQUEST_BASE 0x600
#define COB_ID_HEARTBEAT_MIN    0x700
#define COB_ID_HEARTBEAT_MAX    0x77F

void HandleCAN(uint8_t nodeID, twai_message_t* pdoMsg) {
    if (od_node_operating_mode == NMT_OPERATIONAL) {
        ServiceTPDOs(nodeID);  // Handles all TPDOs to be sent if in operational mode
    }
    SendHeartbeat(nodeID);     // sends Heartbeat periodically
    CheckHeartbeatTimeouts();  // Checks heartbeats to make sure they're not overdue (Heartbeat
                               // consumer only)

    // Receive the message
    twai_message_t rxMsg;
    if (pdoMsg == nullptr) {
        if (twai_receive(&rxMsg, pdMS_TO_TICKS(CAN_RX_TIMEOUT_MS)) != ESP_OK) {
            return;  // Timeout or error
        }
    } else {
        rxMsg = *pdoMsg;
    }

    // Handle the message
    uint32_t canID = rxMsg.identifier;

    if (canID == COB_ID_NMT) {  // NMT commands (always processed)
        HandleNMT(rxMsg, nodeID);
        return;
    } else if (canID >= COB_ID_EMCY_MIN && canID <= COB_ID_EMCY_MAX) {  // Emergency messages (always processed)
        HandleEMCY(rxMsg, nodeID);
        return;
    } else if ((canID >= COB_ID_PDO_MIN && canID <= COB_ID_PDO_MAX) &&
               od_node_operating_mode == NMT_OPERATIONAL) {  // RPDOs (only in operational state)
        ProcessRPDO(rxMsg, nodeID);
        return;
    } else if (canID >= COB_ID_SDO_RESPONSE_MIN && canID <= COB_ID_SDO_RESPONSE_MAX) {  // SDO responses
        StoreSDOResponse(rxMsg);
        return;
    } else if (canID == COB_ID_SDO_REQUEST_BASE + nodeID &&
               (od_node_operating_mode == NMT_OPERATIONAL ||
                od_node_operating_mode == NMT_PRE_OPERATIONAL)) {  // SDO transmits
        HandleSDO(rxMsg, nodeID);
        return;
    } else if (canID >= COB_ID_HEARTBEAT_MIN && canID <= COB_ID_HEARTBEAT_MAX) {  // Heartbeats (for heartbeat consumer only)
        ReceiveHeartbeat(rxMsg);
        return;
    } else {
        return;
    }
}