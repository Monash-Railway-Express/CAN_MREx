/**
 * @file CM_EMCY.h
 * @brief CAN MREx Emergency (EMCY) interface.
 *
 * @details
 * Declares EMCY priority constants, the EMCY COB-ID base and the functions
 * for logging, reading back, handling and sending EMCY messages.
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
 * @see CM_EMCY.cpp
 */

#ifndef CM_EMCY_H
#define CM_EMCY_H

#include <Arduino.h>
#include <driver/twai.h>

// --- EMCY message constants ---
#define EMCY_PRIORITY_MAJOR   0x00
#define EMCY_PRIORITY_MINOR   0x01
#define EMCY_COB_ID_BASE      0x080


/**
 * @brief Check whether a new minor EMCY has been logged since last acknowledged.
 *
 * @return True if the minor update counter differs from its previous value.
 */
bool CheckMinorEMCY();

/**
 * @brief Check whether a new major EMCY has been logged since last acknowledged.
 *
 * @return True if the major update counter differs from its previous value.
 */
bool CheckMajorEMCY();


/**
 * @brief Read a minor EMCY entry, newest first.
 *
 * @param index  0 = newest entry, 1 = second newest, etc.
 * @param node   Output: node ID that generated the error.
 * @param code   Output: 32-bit EMCY error code.
 *
 * @return True if an entry exists at index, false if out of range.
 */
bool GetMinorByIndex(uint8_t index, uint8_t* node, uint32_t* code);

/**
 * @brief Read a major EMCY entry, newest first.
 *
 * @param index  0 = newest entry, 1 = second newest, etc.
 * @param node   Output: node ID that generated the error.
 * @param code   Output: 32-bit EMCY error code.
 *
 * @return True if an entry exists at index, false if out of range.
 */
bool GetMajorByIndex(uint8_t index, uint8_t* node, uint32_t* code);


/**
 * @brief Handle a received EMCY frame.
 *
 * Logs the error into the minor or major buffer based on its priority byte.
 * Side effect: a major EMCY sets the global od_node_operating_mode to
 * NMT_STOPPED so the whole node fails safe.
 *
 * @param rxMsg   Received TWAI message containing the EMCY payload.
 * @param nodeID  Node ID that sent the EMCY.
 */
void HandleEMCY(const twai_message_t& rxMsg, uint8_t nodeID);

/**
 * @brief Log and transmit an EMCY frame.
 *
 * The error is logged locally before transmission so it is recorded even
 * if the bus is down. Transmission is retried once on failure.
 * Side effect: a major EMCY sets the global od_node_operating_mode to
 * NMT_STOPPED.
 *
 * @param priority   EMCY_PRIORITY_MAJOR or EMCY_PRIORITY_MINOR.
 * @param nodeID     Node ID reporting the error.
 * @param errorCode  32-bit EMCY error code.
 */
void SendEMCY(uint8_t priority, uint8_t nodeID, uint32_t errorCode);

#endif // CM_EMCY_H