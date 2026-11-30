/**
 * @file CM_EMCY.cpp
 * @brief CAN MREx Emergency (EMCY) handling.
 *
 * @details
 * Stores received and transmitted EMCY messages in two ring buffers
 * (minor and major), lets callers read them back newest-first, and
 * transmits EMCY frames over TWAI. A major EMCY forces the node into
 * the stopped operating mode.
 * Uses the TWAI driver and od_node_operating_mode from the Object Dictionary.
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
 * @see CM_EMCY.h
 * @see CM_ObjectDictionary.h
 * @see CM_NMT.h
 */

 /*
 * TODO(Chiara): HandleEMCY logs the wrong node
 * - nodeID passed in from HandleCAN is THIS node's ID, so every received EMCY
 *   is logged as if this node raised it. Should read the fault node from
 *   rxMsg.data[EMCY_BYTE_NODE_ID] instead.
 * - Fix together with the SendEMCY sender/fault node split (see CM_Heartbeat.cpp).
 */

// --- Includes ---
#include "CM_EMCY.h"

#include <Arduino.h>
#include <driver/twai.h>

#include "CM_ObjectDictionary.h"
#include "CM_NMT.h"

// Setup max minor emergencies
//  const uint8_t MAX_MINOR_EMCY_COUNT = 5;
//  uint8_t minorEMCYCount = 0;

// --- Minor / Major Emergency buffer sizes ---
#define MINOR_BUFFER_SIZE 64
#define MAJOR_BUFFER_SIZE 32

// --- EMCY message constants ---
#define EMCY_DLC              6 
#define EMCY_BYTE_PRIORITY    0
#define EMCY_BYTE_NODE_ID     1
#define EMCY_BYTE_ERROR_CODE  2
#define EMCY_TX_TIMEOUT_MS    100

// --- Setup structs for emergency bufffers ---
typedef struct {
    uint8_t EMCYNode;
    uint32_t errorCode;
} EMCYStruct;

EMCYStruct minor_struct[MINOR_BUFFER_SIZE];
EMCYStruct major_struct[MAJOR_BUFFER_SIZE];
 
volatile uint8_t major_head = 0;
volatile uint8_t major_tail = 0;
 
volatile uint8_t minor_head = 0;
volatile uint8_t minor_tail = 0;
 
volatile uint32_t update_counter_major = 0;
volatile uint32_t update_counter_minor = 0;
volatile uint32_t update_counter_major_prev = 0;
volatile uint32_t update_counter_minor_prev = 0;


bool CheckMinorEMCY() {
    return update_counter_minor != update_counter_minor_prev;
}

bool CheckMajorEMCY() {
    return update_counter_major != update_counter_major_prev;
}


/**
 * @brief Push a minor error into the minor ring buffer.
 *
 * If the buffer is full the oldest entry is dropped so the newest
 * errors are always kept.
 *
 * @param node  Node ID that generated the error.
 * @param code  32-bit EMCY error code.
 */

static void _PushMinor(uint8_t node, uint32_t code) {
    EMCYStruct p;
    p.EMCYNode = node;
    p.errorCode = code;
 
    minor_struct[minor_head] = p;
 
    uint8_t next = (minor_head + 1) % MINOR_BUFFER_SIZE;
 
    if (next == minor_tail) {
        // buffer full → drop oldest
        minor_tail = (minor_tail + 1) % MINOR_BUFFER_SIZE;
    }
 
    minor_head = next;
    update_counter_minor++;
}

/**
 * @brief Push a major error into the major ring buffer.
 *
 * If the buffer is full the oldest entry is dropped so the newest
 * errors are always kept.
 *
 * @param node  Node ID that generated the error.
 * @param code  32-bit EMCY error code.
 */
static void _PushMajor(uint8_t node, uint32_t code) {
    EMCYStruct p;
    p.EMCYNode = node;
    p.errorCode = code;
 
    major_struct[major_head] = p;
 
    uint8_t next = (major_head + 1) % MAJOR_BUFFER_SIZE;
 
    if (next == major_tail) {
        // buffer full → drop oldest
        major_tail = (major_tail + 1) % MAJOR_BUFFER_SIZE;
    }
 
    major_head = next;
    update_counter_major++;
}


bool GetMinorByIndex(uint8_t index, uint8_t* node, uint32_t* code) {
    uint8_t count = (minor_head >= minor_tail) ? (minor_head - minor_tail)
                                               : (MINOR_BUFFER_SIZE - minor_tail + minor_head);
 
    if (index >= count) {
        return false;  // out of range
    }
 
    // newest entry is at (minor_head - 1)
    uint8_t newest = (minor_head + MINOR_BUFFER_SIZE - 1) % MINOR_BUFFER_SIZE;
 
    // walk backwards for each index
    uint8_t physical = (newest + MINOR_BUFFER_SIZE - index) % MINOR_BUFFER_SIZE;
 
    *node = minor_struct[physical].EMCYNode;
    *code = minor_struct[physical].errorCode;
 
    return true;
}



bool GetMajorByIndex(uint8_t index, uint8_t* node, uint32_t* code) {
    uint8_t count = (major_head >= major_tail) ? (major_head - major_tail)
                                               : (MAJOR_BUFFER_SIZE - major_tail + major_head);
 
    if (index >= count) {
        return false;  // out of range
    }
 
    // newest entry is at (major_head - 1)
    uint8_t newest = (major_head + MAJOR_BUFFER_SIZE - 1) % MAJOR_BUFFER_SIZE;
 
    // walk backwards for each index
    uint8_t physical = (newest + MAJOR_BUFFER_SIZE - index) % MAJOR_BUFFER_SIZE;
 
    *node = major_struct[physical].EMCYNode;
    *code = major_struct[physical].errorCode;
 
    return true;
}


void HandleEMCY(const twai_message_t& rxMsg, uint8_t nodeID) {
    // if (rxMsg.data[0] == 0x01) minorEMCYCount += 1;
 
    // Extract 32‑bit error code
    uint32_t errorCode;
    memcpy(&errorCode, &rxMsg.data[EMCY_BYTE_ERROR_CODE], sizeof(uint32_t));
 
    uint8_t priority = rxMsg.data[EMCY_BYTE_PRIORITY];
 
    if (priority == EMCY_PRIORITY_MAJOR) {
        // Major EMCY received
        _PushMajor(nodeID, errorCode);
        od_node_operating_mode = NMT_STOPPED;  // Stop system
    } else if (priority == EMCY_PRIORITY_MINOR) {
        // Minor EMCY received
        _PushMinor(nodeID, errorCode);
    } else {
        Serial.print("EMCY received with unknown priority: 0x");
        Serial.println(priority, HEX);
    }
}


void SendEMCY(uint8_t priority, uint8_t nodeID, uint32_t errorCode) {
    // Log it first
    if (priority == EMCY_PRIORITY_MAJOR) {
        _PushMajor(nodeID, errorCode);
    } else if (priority == EMCY_PRIORITY_MINOR) {
        _PushMinor(nodeID, errorCode);
    } else {
        Serial.print("SendEMCY called with unknown priority: 0x");
        Serial.println(priority, HEX);
    }
 
    twai_message_t txMsg;
    txMsg.identifier = EMCY_COB_ID_BASE + nodeID;
    txMsg.data_length_code = EMCY_DLC;
    txMsg.data[EMCY_BYTE_PRIORITY] = priority;
    txMsg.data[EMCY_BYTE_NODE_ID] = nodeID;
    memcpy(&txMsg.data[EMCY_BYTE_ERROR_CODE], &errorCode, sizeof(uint32_t));
 
    if (priority == EMCY_PRIORITY_MAJOR) {
        od_node_operating_mode = NMT_STOPPED;  // Stop system
    }
 
    if (priority == EMCY_PRIORITY_MINOR) {
        // minorEMCYCount += 1;
        // if (minorEMCYCount >= MAX_MINOR_EMCY_COUNT) {
        //   minorEMCYCount = 0;  // Reset to avoid infinite loop
        //   SendEMCY(0x00, nodeID, 0x00000301);  // Major EMCY
        //   return;
        // }
    }
 
    if (twai_transmit(&txMsg, pdMS_TO_TICKS(EMCY_TX_TIMEOUT_MS)) != ESP_OK) {
        if (twai_transmit(&txMsg, pdMS_TO_TICKS(EMCY_TX_TIMEOUT_MS)) != ESP_OK) {
            Serial.println("EMCY transmission failed twice");
        }
    }
}