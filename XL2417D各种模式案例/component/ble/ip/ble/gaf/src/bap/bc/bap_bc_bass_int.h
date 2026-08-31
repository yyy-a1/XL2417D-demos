/**
 ****************************************************************************************
 *
 * @file bap_bc_bass_int.h
 *
 * @brief Basic Audio Profile - Broadcast Audio Scan Service Internals
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef BAP_BC_BASS_INT_H_
#define BAP_BC_BASS_INT_H_

/**
 ****************************************************************************************
 * @addtogroup BAP_BC Basic Audio Profile - Broadcast
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap.h"            // Basic Audio Profile Definitions
#include "gaf_inc.h"        // Generic Audio Framework Included Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Failed to synchronized to BIG value for BIS Sync State
#define BAP_BC_BIG_SYNC_FAILED        (0xFFFFFFFF)
/// No preference for synchronization with BIG
#define BAP_BC_BIG_SYNC_NO_PREF       (0xFFFFFFFF)

/// Maximum length supported for Metadata
#define BAP_BC_METADATA_LEN_MAX       (0xFF)

/// Minimal length of Broadcast Audio Scan Control Point characteristic value
#define BAP_BC_CP_LEN_MIN             (1)
/// Maximum length of Broadcast Audio Scan Control Point characteristic value
#define BAP_BC_CP_LEN_MAX             (0x18 + BAP_BC_METADATA_LEN_MAX)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */
/// Position of fields in Broadcast Audio Scan Control Point characteristic
enum bap_bc_cp_pos
{
    /// Operation Code
    BAP_BC_CP_OPCODE_POS = 0,
};

/// Position of fields in Broadcast Audio Scan Control Point characteristic value for Add Source operation
enum bap_bc_cp_add_src_pos
{
    /// Operation Code
    BAP_BC_CP_ADD_SRC_OPCODE_POS = 0,
    /// Advertising Address Type
    BAP_BC_CP_ADD_SRC_ADV_ADDR_TYPE_POS,
    /// Advertiser Address
    BAP_BC_CP_ADD_SRC_ADV_ADDR_POS,
    /// Advertising SID
    BAP_BC_CP_ADD_SRC_ADV_SID_POS = BAP_BC_CP_ADD_SRC_ADV_ADDR_POS + 6,
    /// PA Sync
    BAP_BC_CP_ADD_SRC_PA_SYNC_POS,
    /// BIS Sync
    BAP_BC_CP_ADD_SRC_BIS_SYNC_POS,
    /// Metadata length
    BAP_BC_CP_ADD_SRC_METADATA_LEN_POS = BAP_BC_CP_ADD_SRC_BIS_SYNC_POS + 4,
    /// Metadata
    BAP_BC_CP_ADD_SRC_METADATA_POS,

    /// Length of Broadcast Audio Scan Control Point characteristic value for Add Source operation
    BAP_BC_CP_ADD_SRC_MIN_LEN = BAP_BC_CP_ADD_SRC_METADATA_POS,
};

/// Position of fields in Broadcast Audio Scan Control Point characteristic value for Modify Source operation
enum bap_bc_cp_modify_src_pos
{
    /// Operation Code
    BAP_BC_CP_MODIFY_SRC_OPCODE_POS = 0,
    /// Source ID
    BAP_BC_CP_MODIFY_SRC_SRC_ID_POS,
    /// PA Sync
    BAP_BC_CP_MODIFY_SRC_PA_SYNC_POS,
    /// BIS Sync
    BAP_BC_CP_MODIFY_SRC_BIS_SYNC_POS,
    /// Metadata length
    BAP_BC_CP_MODIFY_SRC_METADATA_LEN_POS = BAP_BC_CP_MODIFY_SRC_BIS_SYNC_POS + 4,
    /// Metadata
    BAP_BC_CP_MODIFY_SRC_METADATA_POS,

    /// Length of Broadcast Audio Scan Control Point characteristic value for Modify Source operation
    BAP_BC_CP_MODIFY_SRC_MIN_LEN = BAP_BC_CP_MODIFY_SRC_METADATA_POS,
};

/// Position of fields in Broadcast Audio Scan Control Point characteristic value for Set Broadcast
/// Code operation
enum bap_bc_cp_set_bcast_code
{
    /// Operation Code
    BAP_BC_CP_SET_BCAST_CODE_OPCODE_POS = 0,
    /// Source ID
    BAP_BC_CP_SET_BCAST_CODE_SRC_ID_POS = 1,
    /// Broadcast Code
    BAP_BC_CP_SET_BCAST_CODE_CODE_POS = 2,

    /// Length of Broadcast Audio Scan Control Point characteristic value for Set Broadcast
    /// Code operation
    BAP_BC_CP_SET_BCAST_CODE_LEN = 18,
};

/// Position of fields in Broadcast Audio Scan Control Point characteristic value for Remove Source
/// operation
enum bap_bc_cp_remove_src
{
    /// Operation Code
    BAP_BC_CP_REMOVE_SRC_OPCODE_POS = 0,
    /// Source ID
    BAP_BC_CP_REMOVE_SRC_SRC_ID_POS = 1,

    /// Length of Broadcast Audio Scan Control Point characteristic value for Remove Source opearation
    BAP_BC_CP_REMOVE_SRC_LEN = 2,
};

/// Values for PA Sync field in Broadcast Audio Scan Control Point characteristic value
enum bap_bc_pa_sync
{
    /// Do not synchronize to PA
    BAP_BC_PA_SYNC_NO_SYNC = 0,
    /// Synchronize to PA
    BAP_BC_PA_SYNC_SYNC,

    BAP_BC_PA_SYNC_MAX
};

/// Position of fields in Broadcast Receive State characteristic value
enum bap_bc_rx_state_pos
{
    /// Source ID
    BAP_BC_RX_STATE_SRC_ID_POS = 0,
    /// Source Address Type
    BAP_BC_RX_STATE_SRC_ADDR_TYPE_POS,
    /// Source Address
    BAP_BC_RX_STATE_SRC_ADDR_POS,
    /// Source Advertising SID
    BAP_BC_RX_STATE_SRC_ADV_SID_POS = BAP_BC_RX_STATE_SRC_ADDR_POS + 6,
    /// PA Sync State
    BAP_BC_RX_STATE_PA_SYNC_STATE_POS,
    /// BIS Sync State
    BAP_BC_RX_STATE_BIS_SYNC_STATE_POS,
    /// BIG Encryption
    BAP_BC_RX_STATE_BIG_ENCRYPTION_POS = BAP_BC_RX_STATE_BIS_SYNC_STATE_POS + 4,
    /// Metadata length
    BAP_BC_RX_STATE_METADATA_LEN_POS,
    /// Metadata
    BAP_BC_RX_STATE_METADATA_POS,

    /// Length of Broadcast Receive State characteristic value
    BAP_BC_RX_STATE_MIN_LEN = BAP_BC_RX_STATE_METADATA_POS,
};

/// Source Address Type values // TODO should use the GAP define instead
enum bap_bc_src_addr_type
{
    /// Public Device Address
    BAP_BC_SRC_ADDR_TYPE_PUBLIC = 0,
    /// Random Device Address
    BAP_BC_SRC_ADDR_TYPE_RANDOM,

    /// Maximum allowed value
    BAP_BC_SRC_ADDR_TYPE_MAX,
};

/// Values for PA Sync State subfield in Scan State field in Broadcast Receive State characteristic value
enum bap_bc_rx_state_pa
{
    /// Not synchronized to PA
    BAP_BC_RX_STATE_PA_NOT_SYNCED = 0,
    /// SyncInfo Request
    BAP_BC_RX_STATE_PA_SYNCINFO_REQ,
    /// Synchronized to PA
    BAP_BC_RX_STATE_PA_SYNCED,
    /// Failed to synchronize with PA
    BAP_BC_RX_STATE_PA_FAILED,
    /// No PAST
    BAP_BC_RX_STATE_PA_NO_PAST,

    BAP_BC_RX_STATE_PA_MAX,
};

/// Values for BIG encryption subfield in Scan State field in Broadcast Receive State characteristic value
enum bap_bc_rx_state_enc
{
    /// Not encrypted
    BAP_BC_RX_STATE_ENC_NOT_ENCRYPTED = 0,
    /// Broadcast code required
    BAP_BC_RX_STATE_ENC_CODE_REQUIRED,
    /// Decrypting
    BAP_BC_RX_STATE_ENC_DECRYPTING,

    BAP_BC_RX_STATE_ENC_MAX,
};

/// Operation codes for Broadcast Audio Scan Control Point characteristic
enum bap_bc_opcodes
{
    /// Remote Scan Stop
    BAP_BC_OPCODE_REMOTE_SCAN_STOP = 0,
    /// Remote Scan Start
    BAP_BC_OPCODE_REMOTE_SCAN_START,
    /// Add Source
    BAP_BC_OPCODE_ADD_SRC,
    /// Modify Source
    BAP_BC_OPCODE_MODIFY_SRC,
    /// Set Broadcast Code
    BAP_BC_OPCODE_SET_BCAST_CODE,
    /// Remove Source
    BAP_BC_OPCODE_REMOVE_SRC,

    BAP_BC_OPCODE_MAX,
};

/// @}

#endif // BAP_BC_BASS_INT_H_
