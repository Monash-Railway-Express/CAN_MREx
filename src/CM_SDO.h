/**
 * @file CM_SDO.h
 * @brief CAN MREx Service Data Object (SDO) interface.
 *
 * @details
 * Declares the SDO server (answers expedited read/write requests against this
 * node's Object Dictionary) and the SDO client (reads/writes another node's
 * Object Dictionary and waits for its response).
 *
 * @author Chiara Gillam
 *
 * @date_created     30/09/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see CM_SDO.cpp
 * @see CM_ObjectDictionary.h
 */

#ifndef CM_SDO_H
#define CM_SDO_H

#include <Arduino.h>
#include <driver/twai.h>

// SDO response inbox, filled by StoreSDOResponse() on the CAN task
extern volatile bool e_sdo_response_ready;
extern twai_message_t e_sdo_response;

/**
 * @brief Store a received SDO response for the waiting SDO client.
 *
 * Called from the CAN task when a frame arrives in the SDO response range.
 *
 * @param msg  Received SDO response frame.
 */
void StoreSDOResponse(const twai_message_t& msg);

/**
 * @brief Answer an SDO read or write request addressed to this node.
 *
 * Reads from or writes to the matching OD entry and transmits the response.
 * Sends a minor EMCY if the entry is missing, the size is unsupported or
 * mismatched, the command is unknown, or the response fails to send.
 *
 * @param rxMsg   Received SDO request frame.
 * @param nodeID  This node's CAN MREx node ID.
 */
void HandleSDO(const twai_message_t& rxMsg, uint8_t nodeID);

/**
 * @brief Send a prepared SDO request and wait for the response.
 *
 * Blocks for up to SDO_RESPONSE_TIMEOUT_MS.
 *
 * @param nodeID        This node's CAN MREx node ID (for EMCY reporting).
 * @param targetNodeID  Node ID the request is sent to.
 * @param data          8-byte SDO payload.
 * @param outValue      Output: value read (read requests), or nullptr.
 */
void TransmitSDO(uint8_t nodeID, uint8_t targetNodeID, uint8_t* data, uint32_t* outValue);

/**
 * @brief Build an 8-byte expedited SDO payload.
 *
 * @param cmd       SDO command specifier.
 * @param index     OD index.
 * @param subindex  OD subindex.
 * @param value     Value to write, or nullptr for a read.
 * @param size      Size of value in bytes (0 for a read).
 * @param outBuf    Output buffer of at least 8 bytes.
 */
void PrepareSDOTransmit(uint8_t cmd, uint16_t index, uint8_t subindex, const void* value,
                        size_t size, uint8_t* outBuf);

/**
 * @brief Write a value to another node's Object Dictionary.
 *
 * Blocks until the write is confirmed or times out.
 *
 * @param nodeID        This node's CAN MREx node ID.
 * @param targetNodeID  Node ID to write to.
 * @param index         OD index.
 * @param subindex      OD subindex.
 * @param size          Size of value in bytes (1, 2 or 4).
 * @param value         Pointer to the value to write.
 */
void ExecuteSDOWrite(uint8_t nodeID, uint8_t targetNodeID, uint16_t index, uint8_t subindex,
                     size_t size, const void* value);

/**
 * @brief Read a value from another node's Object Dictionary.
 *
 * Blocks until the response arrives or times out. Save the result into a
 * variable with the _32 postfix and typecast it if a smaller size is needed (2.2.1).
 *
 * @param nodeID        This node's CAN MREx node ID.
 * @param targetNodeID  Node ID to read from.
 * @param index         OD index.
 * @param subindex      OD subindex.
 *
 * @return The value read, or 0 on failure.
 */
uint32_t ExecuteSDORead(uint8_t nodeID, uint8_t targetNodeID, uint16_t index, uint8_t subindex);

/**
 * @brief Wait for the SDO response from targetNodeID.
 *
 * Blocks for up to SDO_RESPONSE_TIMEOUT_MS, yielding to the CAN task.
 * Sends a minor EMCY on abort or unexpected response, and a major EMCY on timeout.
 *
 * @param outValue      Output: value read (read responses), or nullptr.
 * @param targetNodeID  Node ID the response is expected from.
 * @param nodeID        This node's CAN MREx node ID.
 */
void WaitSDOResponse(uint32_t* outValue, uint8_t targetNodeID, uint8_t nodeID);

#endif  // CM_SDO_H