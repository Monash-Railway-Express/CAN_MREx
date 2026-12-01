/**
 * @file CM_ObjectDictionary.h
 * @brief CAN MREx Object Dictionary interface.
 *
 * @details
 * Declares the OD entry structure, access types, the default OD variables
 * and the functions used to register and look up OD entries by
 * index/subindex.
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
 * @see CM_ObjectDictionary.cpp
 */

#ifndef CM_OBJECT_DICTIONARY_H
#define CM_OBJECT_DICTIONARY_H

#include <stdint.h>

// --- OD access types ---
#define OD_ACCESS_RO 0
#define OD_ACCESS_WO 1
#define OD_ACCESS_RW 2

// OD 0x1000:00 – Node NMT operating mode (NMT_* state value). RW. Not PDO mapped.
extern volatile uint8_t od_node_operating_mode;  // initialised to NMT_STOPPED

// OD 0x1017:00 – Heartbeat producer interval (ms). RO. Not PDO mapped.
extern uint32_t od_heartbeat_interval;

typedef struct {
    uint16_t index;
    uint8_t subindex;
    uint8_t access;  // OD_ACCESS_RO / OD_ACCESS_WO / OD_ACCESS_RW
    uint8_t size;    // in bytes
    void* dataPtr;
} ODEntry;

/**
 * @brief Look up an OD entry by index and subindex.
 *
 * @param index     OD index.
 * @param subindex  OD subindex.
 *
 * @return Pointer to the entry, or nullptr if not registered.
 */
ODEntry* FindODEntry(uint16_t index, uint8_t subindex);

/**
 * @brief Register a variable in the Object Dictionary.
 *
 * @param index     OD index.
 * @param subindex  OD subindex.
 * @param access    OD_ACCESS_RO, OD_ACCESS_WO or OD_ACCESS_RW.
 * @param size      Size of the variable in bytes.
 * @param dataPtr   Pointer to the variable backing this entry.
 *
 * @return True if registered, false if the OD is full.
 */
bool RegisterODEntry(uint16_t index, uint8_t subindex, uint8_t access, uint8_t size, void* dataPtr);

/**
 * @brief Register the default CAN MREx OD entries. Call once during initialisation.
 */
void InitDefaultOD();

#endif  // CM_OBJECT_DICTIONARY_H