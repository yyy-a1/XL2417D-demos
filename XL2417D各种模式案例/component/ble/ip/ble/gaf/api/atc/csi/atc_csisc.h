/**
 ****************************************************************************************
 *
 * @file atc_csisc.h
 *
 * @brief Audio Topology Control - Coordinated Set Identification Set Coordinator - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ATC_CSISC_H_
#define ATC_CSISC_H_

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISC Audio Topology Control - Coordinated Set Identification Set Coordinator
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "atc_csi.h"            // Audio Topology Control - Coordinated Set Identification Definitions

#if (GAF_ATC_CSISC)

#include "csisc.h"              // Coordinated Set Identification Set Coordinator Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Coordinated Set Identification Set Coordinator
enum atc_csisc_cmd_codes
{
    ATC_CSISC_RESOLVE = GAF_CODE(ATC, CSISC, 0),
    ATC_CSISC_DISCOVER = GAF_CODE(ATC, CSISC, 1),
    ATC_CSISC_LOCK = GAF_CODE(ATC, CSISC, 2),
    ATC_CSISC_GET = GAF_CODE(ATC, CSISC, 3),
    ATC_CSISC_GET_CFG = GAF_CODE(ATC, CSISC, 4),
    ATC_CSISC_SET_CFG = GAF_CODE(ATC, CSISC, 5),
};
/// List of GAF_REQ request codes for Coordinated Set Identification Set Coordinator
enum atc_csisc_msg_req_codes
{
    ATC_CSISC_CONFIGURE = GAF_CODE(ATC, CSISC, 0),
    ATC_CSISC_RESTORE_BOND_DATA = GAF_CODE(ATC, CSISC, 1),
    ATC_CSISC_ADD_SIRK = GAF_CODE(ATC, CSISC, 2),
    ATC_CSISC_REMOVE_SIRK = GAF_CODE(ATC, CSISC, 3),
};

/// List of GAF_IND indication codes for Coordinated Set Identification Set Coordinator
enum atc_csisc_msg_ind_codes
{
    ATC_CSISC_BOND_DATA = GAF_CODE(ATC, CSISC, 0),
    ATC_CSISC_SIRK = GAF_CODE(ATC, CSISC, 1),
    ATC_CSISC_INFO = GAF_CODE(ATC, CSISC, 2),
    ATC_CSISC_CFG = GAF_CODE(ATC, CSISC, 3),
    ATC_CSISC_SVC_CHANGED = GAF_CODE(ATC, CSISC, 4),
};


/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Coordinated Set Identification Set Coordinator
typedef csisc_cb_t atc_csisc_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Create and configure Coordinated Set Identification Set Coordinator module
 *
 * @param[in] nb_sirk   Number of SIRK value that can be stored
 * @param[in] p_cb      Pointer to set of callback functions for communications with
 * upper layers
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t atc_csisc_configure(uint8_t nb_sirk, const atc_csisc_cb_t* p_cb);

/// Wrapper for functions defined in csisc.h
#define atc_csisc_resolve(p_psri)                   (csisc_resolve(p_psri))
#define atc_csisc_discover(con_lid, nb_sets_max, shdl, ehdl)        \
                                                    (csisc_discover(con_lid, nb_sets_max, shdl, ehdl))
#define atc_csisc_restore_bond_data(con_lid, nb_sets, p_csis_info)           \
                                                    (csisc_restore_bond_data(con_lid, nb_sets, p_csis_info))
#define atc_csisc_lock(con_lid, set_lid, lock)      (csisc_lock(con_lid, set_lid, lock))
#define atc_csisc_get(con_lid, set_lid, char_type)  (csisc_get(con_lid, set_lid, char_type))
#define atc_csisc_get_cfg(con_lid, set_lid, char_type)          \
                                                    (csisc_get_cfg(con_lid, set_lid, char_type))
#define atc_csisc_set_cfg(con_lid, set_lid, char_type, enable)  \
                                                    (csisc_set_cfg(con_lid, set_lid, char_type, enable))
#define atc_csisc_add_sirk(p_sirk, p_key_lid)       (csisc_add_sirk(p_sirk, p_key_lid))
#define atc_csisc_remove_sirk(key_lid)              (csisc_remove_sirk(key_lid))

#endif //(GAF_ATC_CSISC)

/// @}

#endif // ATC_CSISC_H_
