/**
 * @file CM_Config.h
 * @brief CAN MREx configuration interface.
 *
 * @details
 * Declares the initialisation function that installs and starts the TWAI
 * driver and sets up the default PDOs, Object Dictionary and heartbeat
 * consumer table.
 *
 * @author Chiara Gillam
 *
 * @date_created     09/09/2025
 * @date_modified    29/11/2026
 *
 * @version 2.0.0
 *
 * @organisation MREX
 *
 * @see CM_Config.cpp
 */

#ifndef CM_CONFIG_H
#define CM_CONFIG_H

#include <Arduino.h>
#include <driver/twai.h>

/**
 * @brief Install and start the TWAI driver and initialise CAN MREx defaults.
 *
 * Blocks forever if the TWAI driver fails to install or start.
 *
 * @param txGpioNum  GPIO used for CAN TX.
 * @param rxGpioNum  GPIO used for CAN RX.
 * @param nodeID     This node's CAN MREx node ID.
 */
void InitCANMREx(gpio_num_t txGpioNum, gpio_num_t rxGpioNum, uint8_t nodeID);

#endif  // CM_CONFIG_H