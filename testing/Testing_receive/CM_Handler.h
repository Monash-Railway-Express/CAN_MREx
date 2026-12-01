/**
 * @file CM_Handler.h
 * @brief CAN MREx message handler interface.
 *
 * @details
 * Declares the main CAN MREx handler that services periodic transmissions
 * (TPDOs, heartbeat) and routes received frames to the NMT, EMCY, PDO, SDO
 * and heartbeat modules by COB-ID.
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
 * @see CM_Handler.cpp
 */

#ifndef CM_HANDLER_H
#define CM_HANDLER_H

#include <Arduino.h>
#include <driver/twai.h>

/**
 * @brief Service periodic CAN MREx tasks and handle one received frame.
 *
 * Sends due TPDOs (operational only) and heartbeats, checks heartbeat
 * timeouts, then receives one frame and dispatches it by COB-ID.
 *
 * @param nodeID  This node's CAN MREx node ID.
 * @param pdoMsg  Optional frame to process instead of reading from the bus.
 *                If nullptr, a frame is read from the TWAI receive queue.
 */
void HandleCAN(uint8_t nodeID, twai_message_t* pdoMsg = nullptr);

#endif  // CM_HANDLER_H