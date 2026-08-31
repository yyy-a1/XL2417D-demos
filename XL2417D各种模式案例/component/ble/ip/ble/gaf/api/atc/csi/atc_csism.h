/**
 ****************************************************************************************
 *
 * @file atc_csism.h
 *
 * @brief Audio Topology Control - Coordinated Set Identification Set Member - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ATC_CSISM_H_
#define ATC_CSISM_H_

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISM Audio Topology Control - Coordinated Set Identification Set Member
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf.h"                // GAF Defines
#include "atc_csi.h"            // Audio Topology Control - Coordinated Set Identification Definitions

#if (GAF_ATC_CSISM)

#include "csism.h"              // Coordinated Set Identification Set Member Definitions

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// List of GAF_CMD command codes for Coordinated Set Identification Set Member
enum atc_csism_cmd_codes
{
    ATC_CSISM_ADD = GAF_CODE(ATC, CSISM, 0),
    ATC_CSISM_SET_SIRK = GAF_CODE(ATC, CSISM, 1),
    ATC_CSISM_UPDATE_PSRI = GAF_CODE(ATC, CSISM, 2),
};

/// List of GAF_REQ request codes for Coordinated Set Identification Set Member
enum atc_csism_msg_req_codes
{
    ATC_CSISM_CONFIGURE = GAF_CODE(ATC, CSISM, 0),
    ATC_CSISM_RESTORE_BOND_DATA = GAF_CODE(ATC, CSISM, 1),
    ATC_CSISM_SET_SIZE = GAF_CODE(ATC, CSISM, 2),
};

/// List of GAF_IND indication codes for Coordinated Set Identification Set Member
enum atc_csism_msg_ind_codes
{
    ATC_CSISM_LOCK = GAF_CODE(ATC, CSISM, 0),
    ATC_CSISM_BOND_DATA = GAF_CODE(ATC, CSISM, 1),
};

/// List of GAF_REQ_IND request indication codes for Coordinated Set Identification Set Member
enum atc_csism_msg_req_ind_codes
{
    ATC_CSISM_AUTHORIZATION = GAF_CODE(ATC, CSISM, 0),
};

/*
 * CALLBACK SET DEFINITION
 ****************************************************************************************
 */

/// Set of callback functions for Coordinated Set Identification Set Member
typedef csism_cb_t atc_csism_cb_t;

/*
 * API FUNCTIONS DECLARATION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Create and configure Coordinated Set Identification Set Member module
 *
 * @param[in] nb_sets   Number of Coordinated Set the device may belongs to
 * @param[in] p_cb      Pointer to set of callback functions for communications with
 * upper layers
 *
 * @return An error status
 ****************************************************************************************
 */
uint16_t atc_csism_configure(uint8_t nb_sets, const atc_csism_cb_t* p_cb);

/// Wrapper for functions defined in csism.h
#define atc_csism_add(cfg_bf, size, rank, lock_timeout_s, nb_att_rsvd, p_sirk) \
                                                (csism_add(cfg_bf, size, rank, lock_timeout_s, nb_att_rsvd, p_sirk))
#define atc_csism_restore_bond_data(con_lid, set_lid, cli_cfg_bf, evt_cfg_bf)           \
                                                (csism_restore_bond_data(con_lid, set_lid, cli_cfg_bf, evt_cfg_bf))
#define atc_csism_set_sirk(set_lid, p_sirk)     (csism_set_sirk(set_lid, p_sirk))
#define atc_csism_update_psri(set_lid)          (csism_update_psri(set_lid))
#define atc_csism_set_size(set_lid, size)       (csism_set_size(set_lid, size))
#define atc_csism_authorization_cfm(status, set_lid, con_lid, dont_ask) \
                                                (csism_authorization_cfm(status, set_lid, con_lid, dont_ask))

#endif //(GAF_ATC_CSISM)

/// @}

#endif // ATC_CSISM_H_
