/**
 * @file CM_Config.cpp
 * @brief CAN MREx configuration.
 *
 * @details
 * Installs and starts the TWAI driver at 500 kbps, then initialises the
 * default PDOs, Object Dictionary and heartbeat consumer table.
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
 * @see CM_Config.h
 * @see CM_PDO.h
 * @see CM_ObjectDictionary.h
 * @see CM_Heartbeat.h
 */

#include "CM_Config.h"

#include <driver/twai.h>

#include "CM_Heartbeat.h"
#include "CM_ObjectDictionary.h"
#include "CM_PDO.h"

// --- TWAI queue lengths ---
#define CAN_TX_QUEUE_LEN 5
#define CAN_RX_QUEUE_LEN 5

void InitCANMREx(gpio_num_t txGpioNum, gpio_num_t rxGpioNum, uint8_t nodeID) {
    Serial.println("CAN MREx initialising over (TWAI)");

    // General configuration
    twai_general_config_t generalConfig = {.mode = TWAI_MODE_NORMAL,
                                           .tx_io = txGpioNum,
                                           .rx_io = rxGpioNum,
                                           .clkout_io = TWAI_IO_UNUSED,
                                           .bus_off_io = TWAI_IO_UNUSED,
                                           .tx_queue_len = CAN_TX_QUEUE_LEN,
                                           .rx_queue_len = CAN_RX_QUEUE_LEN,
                                           .clkout_divider = 0,  // 0 = clock out disabled
                                           .intr_flags = ESP_INTR_FLAG_LEVEL1};

    // Timing configuration for 500 kbps
    twai_timing_config_t timingConfig = TWAI_TIMING_CONFIG_500KBITS();

    // Set filter for hardware filtering
    twai_filter_config_t filterConfig = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    // Install and start TWAI driver
    if (twai_driver_install(&generalConfig, &timingConfig, &filterConfig) != ESP_OK) {
        Serial.println("TWAI driver install failed");
        while (true);  // TODO(Chiara): blink an LED to show the fault
    }
    if (twai_start() != ESP_OK) {
        Serial.println("TWAI driver start failed");
        while (true);  // TODO(Chiara): blink an LED to show the fault
    }

    // OPTIONAL: Debugging can be put in when needed
    //  uint32_t alerts_to_enable = TWAI_ALERT_RX_QUEUE_FULL | TWAI_ALERT_TX_IDLE |
    //  TWAI_ALERT_BUS_ERROR; if (twai_reconfigure_alerts(alerts_to_enable, NULL) == ESP_OK) {
    //    Serial.println("TWAI alerts reconfigured");
    //  } else {
    //    Serial.println("Failed to reconfigure alerts");
    //  }

    // Initializes all TPDOs and RPDOs as disabled and clears runtime state
    Serial.println("Initialising Default PDOs");
    InitDefaultPDOs(nodeID);

    // Setup OD with default entries
    Serial.println("Initialising Default Object Dictionary");
    InitDefaultOD();

    Serial.println("Initialising Heartbeat Consumer Table");
    SetupHeartbeatConsumer();
}