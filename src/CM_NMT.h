/**
 * @file CM_NMT.h
 * @brief CAN MREx Network Management (NMT) interface.
 *
 * @details
 * Declares the NMT state values, NMT command specifiers and the functions
 * used to handle received NMT commands and send NMT commands to other nodes
 * over TWAI.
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
 * @see CM_NMT.cpp
 */

#ifndef CM_NMT_H
#define CM_NMT_H

#include <driver/twai.h>
#include <stdint.h>

// NMT state values
#define NMT_STOPPED 0x04
#define NMT_PRE_OPERATIONAL 0x7F
#define NMT_OPERATIONAL 0x05

// NMT command specifiers (what goes on the wire)
#define NMT_CMD_START 0x01
#define NMT_CMD_STOP 0x02
#define NMT_CMD_ENTER_PREOP 0x80

// NMT frame
#define NMT_COB_ID            0x000
#define NMT_BROADCAST_NODE_ID 0x00  // Target node ID that addresses all nodes

enum class NMTCommand { Start, EnterPreOp, Stop };

/**
 * @brief Handle a received NMT command.
 *
 * Ignores commands addressed to other nodes. Applies the command if the
 * transition is valid from the current state, otherwise sends a minor EMCY.
 * Side effect: updates the global od_node_operating_mode.
 *
 * @param rxMsg   Received NMT frame.
 * @param nodeID  This node's ID, used to check the frame's target.
 */
void HandleNMT(const twai_message_t& rxMsg, uint8_t nodeID);

/**
 * @brief Send an NMT command to a node.
 *
 * Sends a major EMCY if transmission fails.
 *
 * @param command       NMT command to send.
 * @param targetNodeID  Node ID to command (NMT_BROADCAST_NODE_ID = all nodes).
 */
void SendNMT(NMTCommand command, uint8_t targetNodeID);

#endif  // CM_NMT_H