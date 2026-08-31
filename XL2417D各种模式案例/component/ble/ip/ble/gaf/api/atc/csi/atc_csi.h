/**
 ****************************************************************************************
 *
 * @file atc_csi.h
 *
 * @brief Audio Topology Control - Coordinated Set Identification - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ATC_CSI_H_
#define ATC_CSI_H_

/**
 ****************************************************************************************
 * @addtogroup ATC_CSI Audio Topology Control - Coordinated Set Identification
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "atc.h"            // Audio Topology Control Definitions

#if (GAF_ATC_CSISM || GAF_ATC_CSISC)
#include "csis.h"           // Coordinated Set Identification Service Definitions
#endif //(GAF_ATC_CSISM || GAF_ATC_CSISC)

/// @}

#endif // ATC_CSI_H_
