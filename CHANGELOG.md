# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [2.0.0] - 2026-11-29
 
Brings the whole library in line with Software Standards & Guidelines v1.0.1.
This is a breaking release: public function and variable names have changed,
so every node that uses CAN MREx must be updated.
 
### Changed
- **BREAKING:** Public functions renamed to UpperCamelCase (1.1.11):
  - `sendEMCY` → `SendEMCY`
  - `sendNMT` → `SendNMT`
  - `_HandleNMT` → `HandleNMT`
  - `findODEntry` → `FindODEntry`, `registerODEntry` → `RegisterODEntry`, `initDefaultOD` → `InitDefaultOD`
  - `initDefaultPDOs` → `InitDefaultPDOs`, `packTPDO` → `PackTPDO`, `unpackRPDO` → `UnpackRPDO`
  - `markTpdoDirty` → `MarkTPDODirty`
  - `configureTPDO` / `configureRPDO` → `ConfigureTPDO` / `ConfigureRPDO`
  - `mapTPDO` / `mapRPDO` → `MapTPDO` / `MapRPDO`
  - `enableHeartbeatMonitoring` → `EnableHeartbeatMonitoring`, `isHeartbeatMonitoringEnabled` → `IsHeartbeatMonitoringEnabled`, `getHeartbeatTable` → `GetHeartbeatTable`
  - `_SetupHeartbeatConsumer` → `SetupHeartbeatConsumer`
  - `executeSDOWrite` / `executeSDORead` → `ExecuteSDOWrite` / `ExecuteSDORead`
  - `prepareSDOTransmit` → `PrepareSDOTransmit`, `transmitSDO` → `TransmitSDO`, `waitSDOResponse` → `WaitSDOResponse`
  - `CAN_Task` → `CanTask` (now matches its header declaration)
- **BREAKING:** OD variables renamed with the `od_` prefix (2.1.1):
  - `nodeOperatingMode` → `od_node_operating_mode`
  - `heartbeatInterval` → `od_heartbeat_interval`
- **BREAKING:** External variables renamed with the `e_` prefix (1.1.9):
  - `heartbeatTable` → `e_heartbeat_table`
  - `sdoResponseReady` / `sdoResponse` → `e_sdo_response_ready` / `e_sdo_response`
- `InitCANMREx` parameters renamed `txGpioNum` / `rxGpioNum`.
- File-private helpers made `static` with an underscore prefix (`_PushMinor`, `_PushMajor`, `_SetComm`, `_ReadMapped`, `_WriteMapped`, `_IsValidTransition`, `_CommandToState`).
- Global and file-scope variables renamed to snake_case; state variables use the `prev` suffix (1.1.9, 1.1.10).
- All magic numbers replaced with named constants: COB-IDs, frame layouts, DLCs, timeouts, NMT states/commands, SDO command specifiers, OD indexes and access types, and EMCY error codes (1.1.13).
- Heartbeat consumer COB-ID range now ends at `0x77F` (node IDs 1–127) instead of `0x780`.
- All file headers converted to the Doxygen format (1.1.1); all public functions documented on their header prototypes (1.1.6).
- K&R braces on all single-line `if` / `for` statements (1.1.7).
- TODOs converted to `TODO(Name):` format (1.1.13).
### Added
- Public constants in headers: `EMCY_PRIORITY_MAJOR`, `EMCY_PRIORITY_MINOR`, `EMCY_COB_ID_BASE`, `NMT_COB_ID`, `NMT_BROADCAST_NODE_ID`, `HEARTBEAT_COB_ID_BASE`, `PDO_COUNT`, `PDO_MAX_MAP_ENTRIES`, `PDO_MAX_PAYLOAD_BYTES`, `OD_ACCESS_RO` / `OD_ACCESS_WO` / `OD_ACCESS_RW`.
- Serial error messages for unknown EMCY priority, invalid NMT transitions/commands, NMT transmit failure, and PDO pack/unpack/transmit failures (1.1.12).
### Fixed
- `CAN_Task` / `CanTask` name mismatch between `CAN_MREx.cpp` and `CAN_MREx.h`.
- 4-byte SDO read response no longer shifts a signed `int` by 24 bits.
### Known Issues
- Heartbeat timeout EMCY is sent with the dead node's ID as sender, and is re-sent every check interval (TODO in `CM_Heartbeat.cpp`).
- `HandleEMCY` logs received EMCYs against this node's ID instead of the faulting node (TODO in `CM_EMCY.cpp`).
- TPDOs with an event timer are not re-sent while their payload is unchanged.
- `od_node_operating_mode` is written by multiple sources without a mutex (2.1.5).
- SDO writes do not check OD access rights, so read-only entries can be written.
- SDO client calls block for up to 200 ms.

---

## [1.13.0] - 2026-3-18
### Changed
- CAN is now a FreeRTOS task allowing you to pin it to a core, ensuring all messages are prioritied and therefore processed.
You must now add:

        xTaskCreatePinnedToCore(
            CAN_Task,
            "CAN Task",
            6144,
            &nodeID,
            3,
            NULL,
            0
        );

    To your Setup() after initCANMREX().

    This has also created a clash where your nodeID declaration CANNOT be a const so change this line:

        const uint8_t nodeID = 3;

    to:

        uint8_t nodeID = 3;

    Also because of this feature you will now now no longer need to call handleCAN() so please get rid of any instance of this. This function will automatically be called by FreeRTOS. 

- Heart consumer now has a new API to turn it on or off. Put "enableHeartbeatMonitoring(true);" in the setup() to use it.

- Any variable in the object dictionary that is written to from both other nodes and the node itself now needs to be wrapped in a mutex as both cores will need to access it. (README updated)

### Fixed
- Examples are now up to date

### Added
- Added tests for CAN MREx. This will mainly be for pre-release testing. It has basic tests for every function of CAN MREx.
- Added API to access buffer of emergencies. To see when emergency buffer has changed do:
if(checkMajorEMCY()) {
    ... insert code
}
checkMajorEMCY() / checkMinorEMCY()  will return true if buffer has changed.
To access a message in the buffer use:
bool getMinorByIndex(uint8_t index, uint8_t *node, uint32_t *code); // index you want | node the error came from | error code 
bool getMajorByIndex(uint8_t index, uint8_t *node, uint32_t *code); // index you want | node the error came from | error code 
Major emergencies have a buffer of 32 and the Minor emergencies have a buffer of 64
The index is in order from 0 being the newest message to max buffer - 1.

---

## [1.12.3] - 2026-3-9
- 1.12.2 failed to release

---

## [1.12.2] - 2026-3-6
### Changed
- Removed minor emergency overload

---

## [1.12.1] - 2026-1-13
### Changed
- small fixes and moved files

---

## [1.12.0] - 2026-1-13
### Changed
- The libary should now be added from the library manager rather than downloading and putting into your workspace
- The #include header has changed from #include <CM.h> to #include CAN_MREx.h

---

## [1.11.0] - 2025-10-10
### Added
- File version updater that updates all files in main in version control folder
- Added EMCY buffer
- EMCYS for NMT, EMCY, PDOs


### Changed
- Ensured all emergency messages will be processed by each node
- Made executeSDOReads return the value like value = executeSDORead()
- Removed size argument from SDOs and OD

---

## [1.10.0] - 2025-10-03
### Changes
CM 1.10.1 
- added headers so main.ino is cleaner
- added nmt master and heartbeat consumer variables for selecting those options

CM_ config 1.10.1
- added serial messages
-  moved intialisations here

EMCY 1.10.1
- Handle emergency function for major  emergencies 
- send emergency fucntion for sending them


CM_handler 1.10.1
- link to other functions
- link to SDO

CM_heartbeat 1.10.1
- send heartbeat function
- receive heartbeat function

CM_NMT 1.10.1
- handle NMT messages
- sendNMT messages

CM_ObjectDIctionary 1.10.1
- added operating mode

main.ino 1.10.1
- cleaning and organising layout

Created a new system for file Versions.

CM_Transmits became CM_SDO

CM_SDO 1.10.1
Added handleSDO function to this file from handler
Added EMCY fucntions

CM_EMCY 1.10.3
made it so changes own node operating mode to stopped when sending major emergency 

---

## [1.9.0] - 2025-09-09
### Added
- CM_Config (1.1.1)
- CM_Handler 1.1.3 - Handles TPDOS

### Improved
- CM_Transmit 1.1.3
- APIs for read and write requests
- Abstract away CAN stuff
- Main.ino 1.1.3
- much cleaner





