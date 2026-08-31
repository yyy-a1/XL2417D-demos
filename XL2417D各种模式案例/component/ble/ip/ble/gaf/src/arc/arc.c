/**
 ****************************************************************************************
 *
 * @file arc.c
 *
 * @brief Audio Rendering Control
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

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

#include "arc.h"             // Audio Rendering Control Definitions

#if (GAF_ARC)

#include "gaf_int.h"         // Generic Audio Internal Definitions

/*
 * EXTERNAL GLOBAL VARIABLES
 ****************************************************************************************
 */

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_ARC_VCS)
/// Functions present in arc_vcs.c
extern void arc_vcs_init(uint8_t init_type);
extern void arc_vcs_disconnect(uint8_t con_lid);
#endif //(GAF_ARC_VCS)

#if (GAF_ARC_VOCS)
/// Functions present in arc_vocs.c
extern void arc_vocs_init(uint8_t init_type);
extern void arc_vocs_disconnect(uint8_t con_lid);
extern void arc_vocs_vocs_get(uint8_t* p_nb_vocs, uint16_t** pp_shdls);
#endif //(GAF_ARC_VOCS)

#if (GAF_ARC_AICS)
/// Functions present in arc_aics.c
extern void arc_aics_init(uint8_t init_type);
extern void arc_aics_disconnect(uint8_t con_lid);
extern void arc_aics_aics_get(uint8_t* p_nb_aics, uint16_t** pp_shdls);
#endif //(GAF_ARC_AICS)

#if (GAF_ARC_MICS)
/// Functions present in arc_mics.c
extern void arc_mics_init(uint8_t init_type);
extern void arc_mics_disconnect(uint8_t con_lid);
#endif //(GAF_ARC_MICS)

#if (GAF_ARC_VCC)
/// Functions present in arc_vcc.c
extern void arc_vcc_init(uint8_t init_type);
extern void arc_vcc_disconnect(uint8_t con_lid);
#endif //(GAF_ARC_VCC)

#if (GAF_ARC_VOCC)
/// Functions present in arc_vocc.c
extern void arc_vocc_init(uint8_t init_type);
extern void arc_vocc_disconnect(uint8_t con_lid);
#endif //(GAF_ARC_VOCC)

#if (GAF_ARC_AICC)
/// Functions present in arc_aicc.c
extern void arc_aicc_init(uint8_t init_type);
extern void arc_aicc_disconnect(uint8_t con_lid);
#endif //(GAF_ARC_AICC)

#if (GAF_ARC_MICC)
/// Functions present in arc_micc.c
extern void arc_micc_init(uint8_t init_type);
extern void arc_micc_disconnect(uint8_t con_lid);
#endif //(GAF_ARC_MICC)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void arc_init(uint8_t init_type)
{
    if (init_type != RWIP_INIT)
    {
        // Initialize each module
        #if (GAF_ARC_VCS)
        arc_vcs_init(init_type);
        #endif //(GAF_ARC_VCS)
        #if (GAF_ARC_VOCS)
        arc_vocs_init(init_type);
        #endif //(GAF_ARC_VOCS)
        #if (GAF_ARC_AICS)
        arc_aics_init(init_type);
        #endif //(GAF_ARC_VOCS)
        #if (GAF_ARC_MICS)
        arc_mics_init(init_type);
        #endif //(GAF_ARC_MICS)
        // Initialize each module
        #if (GAF_ARC_VCC)
        arc_vcc_init(init_type);
        #endif //(GAF_ARC_VCC)
        #if (GAF_ARC_VOCC)
        arc_vocc_init(init_type);
        #endif //(GAF_ARC_VOCC)
        #if (GAF_ARC_AICC)
        arc_aicc_init(init_type);
        #endif //(GAF_ARC_VOCC)
        #if (GAF_ARC_MICC)
        arc_micc_init(init_type);
        #endif //(GAF_ARC_MICC)
    }
}

void arc_disconnect(uint8_t con_lid)
{
    // Initialize each module
    #if (GAF_ARC_VCS)
    arc_vcs_disconnect(con_lid);
    #endif //(GAF_ARC_VCS)
    #if (GAF_ARC_VOCS)
    arc_vocs_disconnect(con_lid);
    #endif //(GAF_ARC_VOCS)
    #if (GAF_ARC_AICS)
    arc_aics_disconnect(con_lid);
    #endif //(GAF_ARC_VOCS)
    #if (GAF_ARC_MICS)
    arc_mics_disconnect(con_lid);
    #endif //(GAF_ARC_MICS)
    // Inform all modules about the disconnection
    #if (GAF_ARC_VCC)
    arc_vcc_disconnect(con_lid);
    #endif //(GAF_ARC_VCC)
    #if (GAF_ARC_AICC)
    arc_aicc_disconnect(con_lid);
    #endif //(GAF_ARC_AICC)
    #if (GAF_ARC_VOCC)
    arc_vocc_disconnect(con_lid);
    #endif //(GAF_ARC_VOCC)
    #if (GAF_ARC_MICC)
    arc_micc_disconnect(con_lid);
    #endif //(GAF_ARC_MICC)
}

/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_ARC_VOCS)
void arc_srv_vocs_get(uint8_t* p_nb_vocs, uint16_t** pp_vocs_shdl)
{
    // Get information about Volume Offset Control Service instances
    arc_vocs_vocs_get(p_nb_vocs, pp_vocs_shdl);
}
#endif //(GAF_ARC_VOCS)

#if (GAF_ARC_AICS)
void arc_srv_aics_get(uint8_t* p_nb_aics, uint16_t** pp_aics_shdl)
{
    // Get information about Audio Input Control Service instances
    arc_aics_aics_get(p_nb_aics, pp_aics_shdl);
}
#endif //(GAF_ARC_AICS)

#endif //(GAF_ARC)

/// @} ARC
