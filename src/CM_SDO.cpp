/**
 * @file CM_SDO.cpp
 * @brief CAN MREx Service Data Objects (SDOs).
 *
 * @details
 * SDO server: answers expedited (1, 2 or 4 byte) read/write requests against
 * this node's Object Dictionary.
 * SDO client: sends read/write requests to other nodes and waits for the
 * response delivered by the CAN task via StoreSDOResponse().
 * Failures are reported via EMCY.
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
 * @see CM_SDO.h
 * @see CM_ObjectDictionary.h
 * @see CM_EMCY.h
 */

#include "CM_SDO.h"

#include <Arduino.h>
#include <driver/twai.h>

#include "CM_EMCY.h"
#include "CM_Handler.h"
#include "CM_ObjectDictionary.h"

// --- COB-IDs ---
#define SDO_RESPONSE_COB_ID_BASE  0x580
#define SDO_REQUEST_COB_ID_BASE   0x600

// --- Frame layout ---
#define SDO_DLC               8
#define SDO_BYTE_CMD          0
#define SDO_BYTE_INDEX_LO     1
#define SDO_BYTE_INDEX_HI     2
#define SDO_BYTE_SUBINDEX     3
#define SDO_BYTE_DATA         4
#define SDO_DATA_LEN          4

// --- Command specifiers ---
#define SDO_CMD_READ_REQUEST     0x40
#define SDO_CMD_READ_RESP_1B     0x4F
#define SDO_CMD_READ_RESP_2B     0x4B
#define SDO_CMD_READ_RESP_4B     0x43
#define SDO_CMD_WRITE_1B         0x2F
#define SDO_CMD_WRITE_2B         0x2B
#define SDO_CMD_WRITE_4B         0x23
#define SDO_CMD_WRITE_CONFIRM    0x60
#define SDO_CMD_ABORT            0x80

// --- Timing ---
#define SDO_TX_TIMEOUT_MS         10
#define SDO_RESPONSE_TIMEOUT_MS   200
#define SDO_WAIT_YIELD_TICKS      1

// --- SDO EMCY error codes ---
#define EMCY_CODE_SDO_OD_NOT_FOUND        0x00000001
#define EMCY_CODE_SDO_SIZE_UNSUPPORTED    0x00000002
#define EMCY_CODE_SDO_BAD_WRITE_CMD       0x00000003
#define EMCY_CODE_SDO_SIZE_MISMATCH       0x00000004
#define EMCY_CODE_SDO_RESPONSE_TX_FAILED  0x00000005
#define EMCY_CODE_SDO_INVALID_WRITE_SIZE  0x00000006
#define EMCY_CODE_SDO_REQUEST_TX_FAILED   0x00000007
#define EMCY_CODE_SDO_TIMEOUT             0x00000008  // target node in bits 8-15, this node in 16-23
#define EMCY_CODE_SDO_ABORT               0x00000009
#define EMCY_CODE_SDO_UNEXPECTED_RESPONSE 0x0000000A

// SDO Response inbox
volatile bool e_sdo_response_ready = false;
twai_message_t e_sdo_response;

void StoreSDOResponse(const twai_message_t& msg) {
    e_sdo_response = msg;
    e_sdo_response_ready = true;
}

// Handle SDO transmits
void HandleSDO(const twai_message_t& rxMsg, uint8_t nodeID) {
    uint16_t index = rxMsg.data[SDO_BYTE_INDEX_LO] | (rxMsg.data[SDO_BYTE_INDEX_HI] << 8);
    uint8_t subindex = rxMsg.data[SDO_BYTE_SUBINDEX];
    uint8_t cmd = rxMsg.data[SDO_BYTE_CMD];

    // Prepare response message
    twai_message_t txMsg;
    txMsg.identifier = SDO_RESPONSE_COB_ID_BASE + nodeID;
    txMsg.data_length_code = SDO_DLC;
    txMsg.flags = TWAI_MSG_FLAG_NONE;
    txMsg.data[SDO_BYTE_INDEX_LO] = rxMsg.data[SDO_BYTE_INDEX_LO];
    txMsg.data[SDO_BYTE_INDEX_HI] = rxMsg.data[SDO_BYTE_INDEX_HI];
    txMsg.data[SDO_BYTE_SUBINDEX] = rxMsg.data[SDO_BYTE_SUBINDEX];
    memset(&txMsg.data[SDO_BYTE_DATA], 0, SDO_DATA_LEN);

    // lookup OD entry
    ODEntry* entry = FindODEntry(index, subindex);
    if (entry == nullptr) {
        Serial.println("Error 0x00000001: OD entry not found");
        SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_OD_NOT_FOUND);
        return;
    }

    if (cmd == SDO_CMD_READ_REQUEST) {  // --- Read request ---
        // Set correct response command byte based on size
        switch (entry->size) {
            case sizeof(uint8_t):
                txMsg.data[SDO_BYTE_CMD] = SDO_CMD_READ_RESP_1B;
                break;
            case sizeof(uint16_t):
                txMsg.data[SDO_BYTE_CMD] = SDO_CMD_READ_RESP_2B;
                break;
            case sizeof(uint32_t):
                txMsg.data[SDO_BYTE_CMD] = SDO_CMD_READ_RESP_4B;
                break;
            default:
                Serial.println("Error 0x00000002: OD entry size unsupported");
                SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_SIZE_UNSUPPORTED);
                return;
        }

        memcpy(&txMsg.data[SDO_BYTE_DATA], entry->dataPtr, entry->size);
    } else {  // --- write request ---
        // Determine expected write size from command byte
        uint8_t expectedSize = 0;
        switch (cmd) {
            case SDO_CMD_WRITE_1B:
                expectedSize = sizeof(uint8_t);
                break;
            case SDO_CMD_WRITE_2B:
                expectedSize = sizeof(uint16_t);
                break;
            case SDO_CMD_WRITE_4B:
                expectedSize = sizeof(uint32_t);
                break;
            default:
                Serial.println("Error 0x00000003: Unexpected SDO write command");
                SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_BAD_WRITE_CMD);
                return;
        }

        // Copy into the OD
        if (expectedSize == entry->size) {
            memcpy(entry->dataPtr, &rxMsg.data[SDO_BYTE_DATA], expectedSize);
            txMsg.data[SDO_BYTE_CMD] = SDO_CMD_WRITE_CONFIRM;
        } else {
            Serial.println("Error 0x00000004: SDO size mismatch with OD entry");
            SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_SIZE_MISMATCH);
            return;
        }
    }

    // Send the response
    if (twai_transmit(&txMsg, pdMS_TO_TICKS(SDO_TX_TIMEOUT_MS)) != ESP_OK) {
        Serial.println("Error 0x00000005: Failed to transmit SDO response");
        SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_RESPONSE_TX_FAILED);
    }
}

void ExecuteSDOWrite(uint8_t nodeID, uint8_t targetNodeID, uint16_t index, uint8_t subindex,
                     size_t size, const void* value) {
    uint8_t sdoBuf[SDO_DLC];
    uint8_t cmd;

    switch (size) {
        case sizeof(uint8_t):
            cmd = SDO_CMD_WRITE_1B;
            break;
        case sizeof(uint16_t):
            cmd = SDO_CMD_WRITE_2B;
            break;
        case sizeof(uint32_t):
            cmd = SDO_CMD_WRITE_4B;
            break;
        default:
            Serial.println("Error 0x00000006: Invalid object size in ExecuteSDOWrite");
            SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_INVALID_WRITE_SIZE);
            return;
    }

    PrepareSDOTransmit(cmd, index, subindex, value, size, sdoBuf);
    TransmitSDO(nodeID, targetNodeID, sdoBuf, nullptr);
}

uint32_t ExecuteSDORead(uint8_t nodeID, uint8_t targetNodeID, uint16_t index, uint8_t subindex) {
    uint8_t sdoBuf[SDO_DLC];
    uint32_t outValue = 0;

    PrepareSDOTransmit(SDO_CMD_READ_REQUEST, index, subindex, nullptr, 0, sdoBuf);
    TransmitSDO(nodeID, targetNodeID, sdoBuf, &outValue);
    return outValue;
}

void PrepareSDOTransmit(uint8_t cmd, uint16_t index, uint8_t subindex, const void* value,
                        size_t size, uint8_t* outBuf) {
    outBuf[SDO_BYTE_CMD] = cmd;
    outBuf[SDO_BYTE_INDEX_LO] = index & 0xFF;
    outBuf[SDO_BYTE_INDEX_HI] = (index >> 8) & 0xFF;
    outBuf[SDO_BYTE_SUBINDEX] = subindex;

    // Clear padding so unused data bytes are always zero on the wire
    memset(&outBuf[SDO_BYTE_DATA], 0, SDO_DATA_LEN);
    if (value != nullptr && size > 0) {
        memcpy(&outBuf[SDO_BYTE_DATA], value, size);
    }
}

void TransmitSDO(uint8_t nodeID, uint8_t targetNodeID, uint8_t* data, uint32_t* outValue) {
    e_sdo_response_ready = false;  // Clear SDO response inbox

    // Prepare SDO for transmit
    twai_message_t msg;
    msg.identifier = SDO_REQUEST_COB_ID_BASE + targetNodeID;
    msg.data_length_code = SDO_DLC;
    msg.flags = TWAI_MSG_FLAG_NONE;
    memcpy(msg.data, data, SDO_DLC);

    // Transmit SDO request
    if (twai_transmit(&msg, pdMS_TO_TICKS(SDO_TX_TIMEOUT_MS)) != ESP_OK) {
        Serial.println("Error 0x00000007: Failed to transmit SDO request");
        SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_REQUEST_TX_FAILED);
        return;
    }

    WaitSDOResponse(outValue, targetNodeID, nodeID);
}

void WaitSDOResponse(uint32_t* outValue, uint8_t targetNodeID, uint8_t nodeID) {
    unsigned long start = millis();

    while (millis() - start < SDO_RESPONSE_TIMEOUT_MS) {
        // Check if CanTask delivered an SDO response
        if (e_sdo_response_ready) {
            e_sdo_response_ready = false;
            twai_message_t response = e_sdo_response;

            uint32_t canID = response.identifier;
            if (canID != (SDO_RESPONSE_COB_ID_BASE + targetNodeID)) {
                // Not the response we’re waiting for – ignore it and keep waiting
                continue;
            }

            uint8_t cmd = response.data[SDO_BYTE_CMD];

            // --- Write confirmation ---
            if (cmd == SDO_CMD_WRITE_CONFIRM) {
                return;
            }

            // --- Abort ---
            if (cmd == SDO_CMD_ABORT) {
                Serial.println("Error 0x00000009: SDO Abort received");
                SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_ABORT);
                return;
            }

            // --- Read response (1, 2, or 4 bytes) ---
            if (cmd == SDO_CMD_READ_RESP_1B || cmd == SDO_CMD_READ_RESP_2B ||
                cmd == SDO_CMD_READ_RESP_4B) {
                uint32_t value = 0;
                const uint8_t* d = &response.data[SDO_BYTE_DATA];

                // Little-endian, as per CANopen
                switch (cmd) {
                    case SDO_CMD_READ_RESP_1B:
                        value = d[0];
                        break;
                    case SDO_CMD_READ_RESP_2B:
                        value = d[0] | (d[1] << 8);
                        break;
                    case SDO_CMD_READ_RESP_4B:
                        value = d[0] | (d[1] << 8) | (d[2] << 16) | ((uint32_t)d[3] << 24);
                        break;
                }

                if (outValue != nullptr) {
                    *outValue = value;
                }
                return;
            }

            // Unexpected SDO command
            Serial.println("Error 0x0000000A: Unexpected SDO command in response");
            SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_SDO_UNEXPECTED_RESPONSE);
            return;
        }

        // Yield to CanTask on the other core
        vTaskDelay(SDO_WAIT_YIELD_TICKS);
    }

    // Timeout
    Serial.println("Error 0x00000008: SDO response timeout");
    uint32_t errorCode =
        EMCY_CODE_SDO_TIMEOUT | ((uint32_t)targetNodeID << 8) | ((uint32_t)nodeID << 16);
    SendEMCY(EMCY_PRIORITY_MAJOR, nodeID, errorCode);  // SDO response not received
}