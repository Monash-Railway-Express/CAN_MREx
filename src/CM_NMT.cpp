/**
 * @file CM_NMT.cpp
 * @brief CAN MREx Network Management (NMT).
 *
 * @details
 * Handles received NMT commands by validating the requested state transition
 * and updating od_node_operating_mode, and sends NMT commands to other nodes.
 * Invalid commands or failed transmissions are reported via EMCY.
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
 * @see CM_NMT.h
 * @see CM_EMCY.h
 * @see CM_ObjectDictionary.h
 */

// TODO(Chiara): Add an easier send NMT command and a set-self-state command

#include "CM_NMT.h"

#include <Arduino.h>
#include <driver/twai.h>

#include "CM_EMCY.h"
#include "CM_ObjectDictionary.h"

// --- NMT frame layout ---
#define NMT_DLC             2
#define NMT_BYTE_CMD        0
#define NMT_BYTE_NODE_ID    1
#define NMT_TX_TIMEOUT_MS   100

// --- NMT EMCY error codes ---
#define EMCY_CODE_NMT_TX_FAILED           0x00000201
#define EMCY_CODE_NMT_INVALID_TRANSITION  0x00000202
#define EMCY_CODE_NMT_INVALID_COMMAND     0x00000203

static bool _IsValidTransition(uint8_t currentMode, uint8_t cmd);
static uint8_t _CommandToState(uint8_t cmd);

void HandleNMT(const twai_message_t& rxMsg, uint8_t nodeID) {
    uint8_t target = rxMsg.data[NMT_BYTE_NODE_ID];
    if (target != nodeID && target != NMT_BROADCAST_NODE_ID) {
        return;
    }

    uint8_t cmd = rxMsg.data[NMT_BYTE_CMD];
    if (_IsValidTransition(od_node_operating_mode, cmd)) {
        od_node_operating_mode = _CommandToState(cmd);
    } else {
        Serial.print("Invalid NMT transition, command: 0x");
        Serial.println(cmd, HEX);
        SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_NMT_INVALID_TRANSITION);
    }
}

void SendNMT(NMTCommand command, uint8_t targetNodeID) {
    uint8_t cmd;
    switch (command) {
        case NMTCommand::Start:
            cmd = NMT_CMD_START;
            break;
        case NMTCommand::EnterPreOp:
            cmd = NMT_CMD_ENTER_PREOP;
            break;
        case NMTCommand::Stop:
            cmd = NMT_CMD_STOP;
            break;
        default:
            Serial.println("SendNMT called with invalid command");
            SendEMCY(EMCY_PRIORITY_MINOR, targetNodeID, EMCY_CODE_NMT_INVALID_COMMAND);
            return;
    }
    twai_message_t txMsg;
    txMsg.identifier = NMT_COB_ID;
    txMsg.data_length_code = NMT_DLC;
    txMsg.data[NMT_BYTE_CMD] = cmd;
    txMsg.data[NMT_BYTE_NODE_ID] = targetNodeID;
    if (twai_transmit(&txMsg, pdMS_TO_TICKS(NMT_TX_TIMEOUT_MS)) != ESP_OK) {
        Serial.println("NMT transmission failed");
        SendEMCY(EMCY_PRIORITY_MAJOR, targetNodeID, EMCY_CODE_NMT_TX_FAILED);
    }
}

// Map an NMT command specifier to the state it puts the node in.
// Unknown commands leave the state unchanged.
static uint8_t _CommandToState(uint8_t cmd) {
    switch (cmd) {
        case NMT_CMD_START:
            return NMT_OPERATIONAL;
        case NMT_CMD_STOP:
            return NMT_STOPPED;
        case NMT_CMD_ENTER_PREOP:
            return NMT_PRE_OPERATIONAL;
        default:
            return od_node_operating_mode;
    }
}

// Check whether cmd is an allowed transition from currentMode.
static bool _IsValidTransition(uint8_t currentMode, uint8_t cmd) {
    switch (currentMode) {
        case NMT_STOPPED:
            return (cmd == NMT_CMD_ENTER_PREOP);
        case NMT_PRE_OPERATIONAL:
            return (cmd == NMT_CMD_START || cmd == NMT_CMD_STOP);
        case NMT_OPERATIONAL:
            return (cmd == NMT_CMD_ENTER_PREOP || cmd == NMT_CMD_STOP);
        default:
            return false;
    }
}