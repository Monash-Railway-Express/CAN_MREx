/**
 * @file CM_ObjectDictionary.cpp
 * @brief CAN MREx Object Dictionary.
 *
 * @details
 * Holds a fixed-size table of OD entries, each pointing at the variable that
 * backs it, and registers the default entries (NMT state, heartbeat interval).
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
 * @see CM_ObjectDictionary.h
 * @see CM_NMT.h
 */

#include "CM_ObjectDictionary.h"

#include "CM_NMT.h"

// --- Default OD entries ---
#define OD_NMT_STATE_INDEX              0x1000
#define OD_NMT_STATE_SUBINDEX           0x00
#define OD_HEARTBEAT_INTERVAL_INDEX     0x1017
#define OD_HEARTBEAT_INTERVAL_SUBINDEX  0x00
#define DEFAULT_HEARTBEAT_INTERVAL_MS   1000

#define MAX_OD_ENTRIES 32

// OD 0x1000:00 – Node NMT operating mode (NMT_* state value). RW. Not PDO mapped.
volatile uint8_t od_node_operating_mode = NMT_STOPPED;  // start stopped until commanded

// OD 0x1017:00 – Heartbeat producer interval (ms). RO. Not PDO mapped.
uint32_t od_heartbeat_interval = DEFAULT_HEARTBEAT_INTERVAL_MS;

static ODEntry object_dictionary[MAX_OD_ENTRIES];
static int registered_entry_count = 0;

// od entry lookup
ODEntry* FindODEntry(uint16_t index, uint8_t subindex) {
    for (int i = 0; i < registered_entry_count; i++) {
        if (object_dictionary[i].index == index && object_dictionary[i].subindex == subindex) {
            return &object_dictionary[i];
        }
    }
    return nullptr;
}

bool RegisterODEntry(uint16_t index, uint8_t subindex, uint8_t access, uint8_t size,
                     void* dataPtr) {
    if (registered_entry_count >= MAX_OD_ENTRIES) {
        return false;
    }
    object_dictionary[registered_entry_count++] = {index, subindex, access, size, dataPtr};
    return true;
}

void InitDefaultOD() {
    RegisterODEntry(OD_NMT_STATE_INDEX, OD_NMT_STATE_SUBINDEX, OD_ACCESS_RW, sizeof(uint8_t),
                    (void*)&od_node_operating_mode);
    RegisterODEntry(OD_HEARTBEAT_INTERVAL_INDEX, OD_HEARTBEAT_INTERVAL_SUBINDEX, OD_ACCESS_RO,
                    sizeof(uint32_t), &od_heartbeat_interval);
}

// TODO(Chiara): Add check for RW access