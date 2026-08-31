/**
 ****************************************************************************************
 *
 * @file csis.h
 *
 * @brief Coordinated Set Identification Service - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef CSIS_H_
#define CSIS_H_

/**
 ****************************************************************************************
 * @addtogroup CSIS Coordinated Set Identification Service - Definitions
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "prf_types.h"              // Profiles Types Definition

/*
 * DEFINES
 ****************************************************************************************
 */

/// Length of SIRK value
#define CSIS_SIRK_LEN                   (16)
/// Length of PSRI value
#define CSIS_PSRI_LEN                   (6)
/// Length of Size characteristic value
#define CSIS_SIZE_LEN                   (1)
/// Length of Lock characteristic value
#define CSIS_LOCK_LEN                   (1)
/// Length of Rank characteristic value
#define CSIS_RANK_LEN                   (1)
/// Length of Prand value
#define CSIS_PRAND_LEN                  (3)
/// Length of Hash value
#define CSIS_HASH_LEN                   (3)
/// Position of Hash value in PSRI value
#define CSIS_HASH_POS                   (0)
/// Position of Prand value
#define CSIS_PRAND_POS                  (3)
/// Invalid local index
#define CSIS_INVALID_LID                (0xFF)
/// Minimum Size value
#define CSIS_SIZE_MIN                   (2)

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Characteristic type values for Coordinated Set Identification Service
enum csis_char_type
{
    /// Set Identity Resolving Key characteristic
    CSIS_CHAR_TYPE_SIRK = 0,
    /// Size characteristic
    CSIS_CHAR_TYPE_SIZE,
    /// Lock characteristic
    CSIS_CHAR_TYPE_LOCK,
    /// Rank characteristic
    CSIS_CHAR_TYPE_RANK,

    CSIS_CHAR_TYPE_MAX,
};

/// Descriptor type values for Coordinated Set Identification Service
enum csis_desc_type
{
    /// Client Characteristic Configuration descriptor for Set Identity Resolving Key characteristic
    CSIS_DESC_TYPE_CCC_SIRK = 0,
    /// Client Characteristic Configuration descriptor for Size characteristic
    CSIS_DESC_TYPE_CCC_SIZE,
    /// Client Characteristic Configuration descriptor for Lock characteristic
    CSIS_DESC_TYPE_CCC_LOCK,

    CSIS_DESC_TYPE_MAX,
};

/// Characteristic type values for Coordinated Set Identification Service
enum csis_ntf_char_type
{
    /// Set Identity Resolving Key characteristic
    CSIS_NTF_CHAR_TYPE_SIRK = 0,
    /// Size characteristic
    CSIS_NTF_CHAR_TYPE_SIZE,
    /// Lock characteristic
    CSIS_NTF_CHAR_TYPE_LOCK,

    CSIS_NTF_CHAR_TYPE_MAX,
};

/// Lock state values
enum csis_lock
{
    CSIS_LOCK_MIN = 1,

    /// Unlocked
    CSIS_LOCK_UNLOCKED = CSIS_LOCK_MIN,
    /// Locked
    CSIS_LOCK_LOCKED,

    CSIS_LOCK_MAX,
};

/// Specific error codes for Coordinated Set Identification service
enum csis_err
{
    /// Lock is denied
    CSIS_ERR_LOCK_DENIED = 0x80,
    /// Lock release is not allowed
    CSIS_ERR_LOCK_RELEASE_DISALLOWED,
    /// Invalid Lock value
    CSIS_ERR_INVALID_LOCK_VALUE,

    CSIS_ERR_UNEXPECTED,
};

/*
 * TYPE DEFINTIONS
 ****************************************************************************************
 */

/// SIRK
typedef struct csis_sirk
{
    /// SIRK
    uint8_t sirk[CSIS_SIRK_LEN];
} csis_sirk_t;

/// PSRI
typedef struct csis_psri
{
    /// PSRI
    uint8_t psri[CSIS_PSRI_LEN];
} csis_psri_t;

/// @}

#endif // CSIS_H_
