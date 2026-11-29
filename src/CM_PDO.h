/**
 * @file CM_PDO.h
 * @brief CAN MREx Process Data Object (PDO) interface.
 *
 * @details
 * Declares the PDO communication/mapping structures and the functions used
 * to configure, map, transmit (TPDO) and receive (RPDO) process data. Mapped
 * values are read from and written to the Object Dictionary.
 *
 * @author Chiara Gillam
 *
 * @date_created     18/08/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see CM_PDO.cpp
 * @see CM_ObjectDictionary.h
 */

#ifndef CM_PDO_H
#define CM_PDO_H

#include <Arduino.h>
#include <driver/twai.h>

// --- PDO limits ---
#define PDO_COUNT              4  // TPDOs and RPDOs per node
#define PDO_MAX_MAP_ENTRIES    8
#define PDO_MAX_PAYLOAD_BYTES  8  // classic CAN

struct PdoComm {
    uint32_t cob_id;        // sub1
    uint8_t trans_type;     // sub2 (255 async; 0/1..240 sync types)
    uint16_t inhibit_time;  // sub3 in 100 µs units (CiA); we’ll store ms for simplicity
    uint16_t event_timer;   // sub5 in ms
    bool enabled;           // derived from cob_id bit31 == 0
};

struct PdoMapEntry {
    uint16_t index;
    uint8_t subindex;
    uint8_t len_bits;  // 8,16,32 for byte-aligned
};

struct PdoMap {
    uint8_t count;
    PdoMapEntry e[PDO_MAX_MAP_ENTRIES];  // capped to 8 bytes total (classic CAN)
};

struct TpdoState {
    uint32_t last_tx_ms;
    uint32_t inhibit_ms;  // derived from inhibit_time
    uint8_t last_payload[PDO_MAX_PAYLOAD_BYTES];
    uint8_t last_len;
    bool last_valid;
};

/**
 * @brief Initialise all TPDOs and RPDOs as disabled and clear runtime state.
 *
 * Default COB-IDs follow the CANopen predefined connection set for nodeID.
 *
 * @param nodeID  This node's CAN MREx node ID.
 */
void InitDefaultPDOs(uint8_t nodeID);

/**
 * @brief Handle a received RPDO frame.
 *
 * Matches the frame's COB-ID against enabled RPDOs and writes its values
 * into the mapped OD entries. Sends a minor EMCY if unpacking fails.
 *
 * @param rx      Received TWAI frame.
 * @param nodeID  This node's CAN MREx node ID.
 */
void ProcessRPDO(const twai_message_t& rx, uint8_t nodeID);

/**
 * @brief Transmit any TPDOs that are due. Call every loop.
 *
 * A TPDO is due when its event timer expires or it has been marked dirty,
 * subject to its inhibit time. Unchanged payloads are not re-sent.
 *
 * @param nodeID  This node's CAN MREx node ID.
 */
void ServiceTPDOs(uint8_t nodeID);

/**
 * @brief Pack all mapped OD entries of a TPDO into a payload buffer.
 *
 * @param nodeID    This node's CAN MREx node ID (for EMCY reporting).
 * @param pdoNum    TPDO number (0 to PDO_COUNT - 1).
 * @param outBytes  Output buffer of at least PDO_MAX_PAYLOAD_BYTES.
 * @param outLen    Output: number of bytes packed.
 *
 * @return True on success, false if disabled, out of range or mapping failed.
 */
bool PackTPDO(uint8_t nodeID, uint8_t pdoNum, uint8_t* outBytes, uint8_t* outLen);

/**
 * @brief Unpack an RPDO payload into its mapped OD entries.
 *
 * @param nodeID  This node's CAN MREx node ID (for EMCY reporting).
 * @param pdoNum  RPDO number (0 to PDO_COUNT - 1).
 * @param data    Received payload.
 * @param len     Payload length in bytes; must match the mapping.
 *
 * @return True on success, false if disabled, out of range, wrong length or mapping failed.
 */
bool UnpackRPDO(uint8_t nodeID, uint8_t pdoNum, const uint8_t* data, uint8_t len);

/**
 * @brief Mark a TPDO for event-driven transmission on the next service cycle.
 *
 * Configure an inhibit time on the TPDO so this cannot flood the bus (2.3.1).
 *
 * @param pdoNum  TPDO number (0 to PDO_COUNT - 1).
 */
void MarkTPDODirty(uint8_t pdoNum);

/**
 * @brief Configure communication parameters for a TPDO.
 *
 * @param pdoNum     TPDO number (0 to PDO_COUNT - 1).
 * @param cobID      COB-ID (set bit 31 to disable).
 * @param transType  Transmission type (255 = asynchronous).
 * @param inhibitMs  Minimum time between transmissions (ms), 0 = none.
 * @param eventMs    Periodic transmission interval (ms), 0 = none.
 */
void ConfigureTPDO(uint8_t pdoNum, uint32_t cobID, uint8_t transType, uint16_t inhibitMs,
                   uint16_t eventMs);

/**
 * @brief Configure communication parameters for an RPDO.
 *
 * @param pdoNum     RPDO number (0 to PDO_COUNT - 1).
 * @param cobID      COB-ID (set bit 31 to disable).
 * @param transType  Transmission type (255 = asynchronous).
 * @param inhibitMs  Inhibit time (ms).
 */
void ConfigureRPDO(uint8_t pdoNum, uint32_t cobID, uint8_t transType, uint16_t inhibitMs);

/**
 * @brief Map OD entries to a TPDO.
 *
 * @param pdoNum   TPDO number (0 to PDO_COUNT - 1).
 * @param entries  Array of OD entries to map, in payload order.
 * @param count    Number of entries (max PDO_MAX_MAP_ENTRIES).
 *
 * @return True if mapped, false if pdoNum or count is out of range.
 */
bool MapTPDO(uint8_t pdoNum, const PdoMapEntry* entries, uint8_t count);

/**
 * @brief Map OD entries to an RPDO.
 *
 * @param pdoNum   RPDO number (0 to PDO_COUNT - 1).
 * @param entries  Array of OD entries to map, in payload order.
 * @param count    Number of entries (max PDO_MAX_MAP_ENTRIES).
 *
 * @return True if mapped, false if pdoNum or count is out of range.
 */
bool MapRPDO(uint8_t pdoNum, const PdoMapEntry* entries, uint8_t count);

#endif  // CM_PDO_H