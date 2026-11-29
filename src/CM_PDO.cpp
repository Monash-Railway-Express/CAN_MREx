/**
 * @file CM_PDO.cpp
 * @brief CAN MREx Process Data Objects (PDOs).
 *
 * @details
 * Stores communication parameters, mappings and runtime state for
 * PDO_COUNT TPDOs and RPDOs. TPDOs are packed from the Object Dictionary
 * and sent on event timer or when marked dirty (respecting inhibit time).
 * RPDOs are matched by COB-ID and unpacked into the Object Dictionary.
 * Failures are reported via minor EMCY.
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
 * @see CM_PDO.h
 * @see CM_ObjectDictionary.h
 * @see CM_EMCY.h
 */

#include "CM_PDO.h"

#include <string.h>

#include "CM_EMCY.h"
#include "CM_ObjectDictionary.h"  // for FindODEntry

// --- COB-ID constants ---
#define PDO_COB_ID_DISABLED_BIT  0x80000000u
#define TPDO_COB_ID_BASE         0x180
#define RPDO_COB_ID_BASE         0x200
#define PDO_COB_ID_STEP          0x100  // gap between PDO1, PDO2, ...
#define CAN_STD_ID_MASK          0x7FF

// --- PDO constants ---
#define PDO_TRANS_TYPE_ASYNC     255
#define BITS_PER_BYTE            8
#define TPDO_TX_TIMEOUT_MS       10

// --- PDO EMCY error codes ---
#define EMCY_CODE_TPDO_READ_MAP_FAILED   0x00000401
#define EMCY_CODE_RPDO_WRITE_MAP_FAILED  0x00000402
#define EMCY_CODE_TPDO_TX_FAILED         0x00000403
#define EMCY_CODE_RPDO_UNPACK_FAILED     0x00000404

// Initialise all structs and variables
static PdoComm rpdo_comm[PDO_COUNT];
static PdoMap rpdo_map[PDO_COUNT];

static PdoComm tpdo_comm[PDO_COUNT];
static PdoMap tpdo_map[PDO_COUNT];

static TpdoState tpdo_state[PDO_COUNT];
static bool tpdo_dirty[PDO_COUNT];

// Sets communication parameters for a PDO (COB-ID, transmission type, timers, enable flag)
static void _SetComm(PdoComm& c, uint32_t cob, uint8_t ttype, uint16_t inhibitMs, uint16_t eventMs) {
    c.cob_id = cob;
    c.trans_type = ttype;
    c.inhibit_time = inhibitMs;  // stored in ms for runtime simplicity
    c.event_timer = eventMs;
    c.enabled = ((cob & PDO_COB_ID_DISABLED_BIT) == 0);
}

void InitDefaultPDOs(uint8_t nodeID) {
    for (int i = 0; i < PDO_COUNT; i++) {
        // disabled by bit31
        _SetComm(tpdo_comm[i],
                 PDO_COB_ID_DISABLED_BIT | (TPDO_COB_ID_BASE + (i * PDO_COB_ID_STEP) + nodeID),
                 PDO_TRANS_TYPE_ASYNC, 0, 0);
        _SetComm(rpdo_comm[i],
                 PDO_COB_ID_DISABLED_BIT | (RPDO_COB_ID_BASE + (i * PDO_COB_ID_STEP) + nodeID),
                 PDO_TRANS_TYPE_ASYNC, 0, 0);
    }

    memset(tpdo_state, 0, sizeof(tpdo_state));
    memset(tpdo_dirty, 0, sizeof(tpdo_dirty));
}

// Reads a mapped variable from the object dictionary and packs it into a TPDO payload
static bool _ReadMapped(const PdoMapEntry& me, uint8_t* out, uint8_t& offsetBytes) {
    ODEntry* od = FindODEntry(me.index, me.subindex);
    if (!od || (me.len_bits % BITS_PER_BYTE) != 0) {
        return false;
    }
    uint8_t n = me.len_bits / BITS_PER_BYTE;
    if (offsetBytes + n > PDO_MAX_PAYLOAD_BYTES) {
        return false;  // classic CAN
    }
    // CANopen uses little-endian for basic types in mapping
    memcpy(out + offsetBytes, od->dataPtr, n);
    offsetBytes += n;
    return true;
}

// Writes a received RPDO value into the corresponding object dictionary entry
static bool _WriteMapped(const PdoMapEntry& me, const uint8_t* in, uint8_t& offsetBytes) {
    ODEntry* od = FindODEntry(me.index, me.subindex);
    if (!od || (me.len_bits % BITS_PER_BYTE) != 0) {
        return false;
    }
    uint8_t n = me.len_bits / BITS_PER_BYTE;
    if (offsetBytes + n > PDO_MAX_PAYLOAD_BYTES) {
        return false;
    }
    // Basic safety: size must match
    if (od->size != n) {
        return false;
    }
    memcpy(od->dataPtr, in + offsetBytes, n);
    offsetBytes += n;
    return true;
}

bool PackTPDO(uint8_t nodeID, uint8_t pdoNum, uint8_t* outBytes, uint8_t* outLen) {
    if (pdoNum >= PDO_COUNT) {
        return false;
    }
    if (!tpdo_comm[pdoNum].enabled) {
        return false;
    }
    uint8_t off = 0;
    for (uint8_t i = 0; i < tpdo_map[pdoNum].count; i++) {
        if (!_ReadMapped(tpdo_map[pdoNum].e[i], outBytes, off)) {
            Serial.print("TPDO read mapping failed on TPDO ");
            Serial.println(pdoNum);
            SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_TPDO_READ_MAP_FAILED);
            return false;
        }
    }
    *outLen = off;
    return true;
}

bool UnpackRPDO(uint8_t nodeID, uint8_t pdoNum, const uint8_t* data, uint8_t len) {
    if (pdoNum >= PDO_COUNT) {
        return false;
    }
    if (!rpdo_comm[pdoNum].enabled) {
        return false;
    }
    // Quick length check: sum of bytes must match DLC
    uint8_t needed = 0;
    for (uint8_t i = 0; i < rpdo_map[pdoNum].count; i++) {
        needed += rpdo_map[pdoNum].e[i].len_bits / BITS_PER_BYTE;
    }
    if (needed != len) {
        return false;
    }
    uint8_t off = 0;
    for (uint8_t i = 0; i < rpdo_map[pdoNum].count; i++) {
        if (!_WriteMapped(rpdo_map[pdoNum].e[i], data, off)) {
            Serial.print("RPDO write mapping failed on RPDO ");
            Serial.println(pdoNum);
            SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_RPDO_WRITE_MAP_FAILED);
            return false;
        }
    }
    return true;
}

void ProcessRPDO(const twai_message_t& rx, uint8_t nodeID) {
    for (uint8_t i = 0; i < PDO_COUNT; i++) {
        if (rpdo_comm[i].enabled && rx.identifier == (rpdo_comm[i].cob_id & CAN_STD_ID_MASK)) {
            if (!UnpackRPDO(nodeID, i, rx.data, rx.data_length_code)) {
                Serial.print("RPDO unpack failed on RPDO ");
                Serial.println(i);
                SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_RPDO_UNPACK_FAILED);
            }
            return;
        }
    }
}

void MarkTPDODirty(uint8_t pdoNum) {
    if (pdoNum < PDO_COUNT) {
        tpdo_dirty[pdoNum] = true;
    }
}

void ServiceTPDOs(uint8_t nodeID) {
    uint32_t now = millis();

    for (uint8_t i = 0; i < PDO_COUNT; i++) {
        if (!tpdo_comm[i].enabled) {
            continue;
        }

        bool due = false;

        // Event timer
        if (tpdo_comm[i].event_timer > 0) {
            if (now - tpdo_state[i].last_tx_ms >= tpdo_comm[i].event_timer) {
                due = true;
            }
        }

        // Event-driven (dirty flag)
        if (tpdo_dirty[i]) {
            due = true;
        }

        if (!due) {
            continue;
        }

        // Inhibit time check
        if (tpdo_comm[i].inhibit_time > 0) {
            if (now - tpdo_state[i].last_tx_ms < tpdo_comm[i].inhibit_time) {
                continue;
            }
        }

        uint8_t payload[PDO_MAX_PAYLOAD_BYTES] = {0};
        uint8_t len = 0;
        if (!PackTPDO(nodeID, i, payload, &len)) {
            continue;
        }

        // Suppress unchanged payload (optional)
        if (tpdo_state[i].last_valid && tpdo_state[i].last_len == len &&
            memcmp(tpdo_state[i].last_payload, payload, len) == 0) {
            tpdo_dirty[i] = false;
            continue;
        }

        twai_message_t tx{};
        tx.identifier = tpdo_comm[i].cob_id & CAN_STD_ID_MASK;
        tx.data_length_code = len;
        tx.flags = TWAI_MSG_FLAG_NONE;
        memcpy(tx.data, payload, len);

        if (twai_transmit(&tx, pdMS_TO_TICKS(TPDO_TX_TIMEOUT_MS)) == ESP_OK) {
            tpdo_state[i].last_tx_ms = now;
            tpdo_state[i].last_len = len;
            memcpy(tpdo_state[i].last_payload, payload, len);
            tpdo_state[i].last_valid = true;
            tpdo_dirty[i] = false;
        } else {
            Serial.print("TPDO transmission failed on TPDO ");
            Serial.println(i);
            SendEMCY(EMCY_PRIORITY_MINOR, nodeID, EMCY_CODE_TPDO_TX_FAILED);
        }
    }
}

void ConfigureTPDO(uint8_t pdoNum, uint32_t cobID, uint8_t transType, uint16_t inhibitMs,
                   uint16_t eventMs) {
    if (pdoNum < PDO_COUNT) {
        _SetComm(tpdo_comm[pdoNum], cobID, transType, inhibitMs, eventMs);
    }
}

void ConfigureRPDO(uint8_t pdoNum, uint32_t cobID, uint8_t transType, uint16_t inhibitMs) {
    if (pdoNum < PDO_COUNT) {
        _SetComm(rpdo_comm[pdoNum], cobID, transType, inhibitMs, 0);  // RPDOs have no event timer
    }
}

bool MapTPDO(uint8_t pdoNum, const PdoMapEntry* entries, uint8_t count) {
    if (pdoNum >= PDO_COUNT || count > PDO_MAX_MAP_ENTRIES) {
        return false;
    }
    tpdo_map[pdoNum].count = count;
    memcpy(tpdo_map[pdoNum].e, entries, count * sizeof(PdoMapEntry));
    return true;
}

bool MapRPDO(uint8_t pdoNum, const PdoMapEntry* entries, uint8_t count) {
    if (pdoNum >= PDO_COUNT || count > PDO_MAX_MAP_ENTRIES) {
        return false;
    }
    rpdo_map[pdoNum].count = count;
    memcpy(rpdo_map[pdoNum].e, entries, count * sizeof(PdoMapEntry));
    return true;
}