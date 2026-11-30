/**
 * @file CAN_MREx.cpp
 * @brief CAN MREx entry point
 *
 * @details
 * This file includes the task that gets pinned to a core that runs CAN MREx.
 *
 * @author Chiara Gillam
 *
 * @date_created     13/09/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see CAN_MREx.h
 */

#include "CAN_MREx.h"

#define CAN_TASK_YIELD_TICKS 1

void CanTask(void* pvParameters) {
    uint8_t nodeID = *(uint8_t*)pvParameters;

    while (true) {
        HandleCAN(nodeID);
        vTaskDelay(CAN_TASK_YIELD_TICKS);  // yield to scheduler
    }
}
