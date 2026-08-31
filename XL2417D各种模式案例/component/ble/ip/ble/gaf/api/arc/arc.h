/**
 ****************************************************************************************
 *
 * @file arc.h
 *
 * @brief Audio Rendering Control - Header file
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ARC_H_
#define ARC_H_

/**
 ****************************************************************************************
 * @addtogroup ARC Audio Rendering Control
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_cfg.h"         // GAF Configuration
#include "gaf.h"             // GAF defaut defines

/*
 * MACROS
 ****************************************************************************************
 */

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Module type values
enum arc_module_type
{
    /// Common
    ARC_MODULE_COMMON = 0,
    /// Volume Control Server
    ARC_MODULE_VCS    = 1,
    /// Volume Control Client
    ARC_MODULE_VCC    = 2,
    /// Audio Input Control Server
    ARC_MODULE_AICS   = 3,
    /// Audio Input Control Client
    ARC_MODULE_AICC   = 4,
    /// Volume Offset Control Server
    ARC_MODULE_VOCS   = 5,
    /// Volume Offset Control Client
    ARC_MODULE_VOCC   = 6,
    /// Microphone Control Server
    ARC_MODULE_MICS   = 7,
    /// Microphone Control Client
    ARC_MODULE_MICC   = 8,

    ARC_MODULE_MAX,
};

/// @}

#endif // ARC_H_
