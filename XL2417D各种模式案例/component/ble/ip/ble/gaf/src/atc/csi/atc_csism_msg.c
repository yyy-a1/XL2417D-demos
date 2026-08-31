/**
 ****************************************************************************************
 *
 * @file atc_csism_msg.c
 *
 * @brief Audio Topology Control - API Messages Handling (Coordinated Set Identification
 * Set Member)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISM_MSG Audio Topology Control - API Messages Handling (Coordinated
 * Set Identification Set Member)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ATC_CSISM)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
// Audio Topology Control Definitions (Coordinated Set Identification Set Member)
#include "atc_csism.h"
// Audio Topology Control Message Definitions (Coordinated Set Identification Set Member)
#include "atc_csism_msg.h"

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t atc_csism_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] set_lid           Coordinated Set Local index
 * @param[in] con_lid           Connection local index
 * @param[in] dst_id            Response destination Task ID
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t set_lid, uint8_t con_lid,
                                     ke_task_id_t dst_id)
{
    // Allocate the response message
    atc_csism_rsp_t *p_rsp = ke_msg_alloc(GAF_RSP, dst_id, TASK_GAF, sizeof(atc_csism_rsp_t));


    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->set_lid = set_lid;
        p_rsp->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_CMP_EVT message
 *
 * @param[in] cmd_code      Command code
 * @param[in] status        Status
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] p_psri        Pointer to generated PSRI value
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t set_lid,
                                       csis_psri_t* p_psri)
{
    // Allocate the command complete event message
    atc_csism_cmp_evt_t* p_cmp_evt
                = (atc_csism_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, atc_csism_msg_task_id,
                                                     TASK_GAF, sizeof(atc_csism_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        if (cmd_code == CSISM_ADD)
        {
            cmd_code = ATC_CSISM_ADD;
        }
        else if (cmd_code == CSISM_SET_SIRK)
        {
            cmd_code = ATC_CSISM_SET_SIRK;
        }
        else if (cmd_code == CSISM_UPDATE_PSRI)
        {
            cmd_code = ATC_CSISM_UPDATE_PSRI;
        }

        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->set_lid = set_lid;

        if (p_psri != NULL)
        {
            memcpy(&p_cmp_evt->psri.psri[0], &p_psri->psri[0], CSIS_PSRI_LEN);
        }

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ATC_CSISM_LOCK) message
 *
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] lock          New lock state
 * @param[in] con_lid       Connection local index of connection for which Coordinated Set
 * has been locked or was locked
 * @param[in] reason        Reason why Coordinated Set is not locked anymore
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_cb_lock(uint8_t set_lid, uint8_t lock, uint8_t con_lid, uint8_t reason)
{
    // Allocate the indication message
    atc_csism_lock_ind_t* p_ind
                    = (atc_csism_lock_ind_t*)ke_msg_alloc(GAF_IND, atc_csism_msg_task_id,
                                                          TASK_GAF, sizeof(atc_csism_lock_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ATC_CSISM_LOCK;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->lock = lock;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ATC_CSISM_AUTHORIZATION) message
 *
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] con_lid           Connection local index
 * @param[in] action            Action for which authorization is required
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_cb_auth_req(uint8_t set_lid, uint8_t con_lid, uint8_t action)
{
    // Allocate the indication message
    atc_csism_authorization_req_ind_t* p_req_ind
        = (atc_csism_authorization_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, atc_csism_msg_task_id,
                                                           TASK_GAF, sizeof(atc_csism_authorization_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ATC_CSISM_AUTHORIZATION;
        p_req_ind->set_lid = set_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->action = action;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ATC_CSISM_BOND_DATA) message
 *
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] lock          New lock state
 * @param[in] con_lid       Connection local index of connection for which Coordinated Set
 * has been locked or was locked
 * @param[in] reason        Reason why Coordinated Set is not locked anymore
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_cb_bond_data(uint8_t set_lid, uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    atc_csism_bond_data_ind_t* p_ind
                    = (atc_csism_bond_data_ind_t*)ke_msg_alloc(GAF_IND, atc_csism_msg_task_id,
                                                         TASK_GAF, sizeof(atc_csism_bond_data_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ATC_CSISM_BOND_DATA;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Coordinated Set Identification Set Member
__STATIC const atc_csism_cb_t atc_csism_msg_cb = {
    .cb_lock = atc_csism_msg_cb_lock,
    .cb_bond_data = atc_csism_msg_cb_bond_data,
    .cb_auth_req = atc_csism_msg_cb_auth_req,
    .cb_cmp_evt = atc_csism_msg_cb_cmp_evt,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISM_ADD) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_add_cmd_handler(atc_csism_add_cmd_t const* p_cmd)
{
    uint16_t status = atc_csism_add(p_cmd->cfg_bf, p_cmd->size, p_cmd->rank, p_cmd->lock_timeout_s,
                                    p_cmd->nb_att_rsvd, (csis_sirk_t*)&p_cmd->sirk);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csism_msg_cb_cmp_evt(p_cmd->cmd_code, status, 0, NULL);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISM_SET_SIRK) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_set_sirk_cmd_handler(atc_csism_set_sirk_cmd_t const* p_cmd)
{
    uint16_t status = atc_csism_set_sirk(p_cmd->set_lid, (csis_sirk_t*)&p_cmd->sirk);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csism_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->set_lid, NULL);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISM_UPDATE_PSRI) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_update_psri_cmd_handler(atc_csism_update_psri_cmd_t const* p_cmd)
{
    uint16_t status = atc_csism_update_psri(p_cmd->set_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csism_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->set_lid, NULL);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Coordinated Set Identification Set Member)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    atc_csism_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_CSISM_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_configure_req_handler(atc_csism_configure_req_t const* p_req,
                                                  ke_task_id_t const src_id)
{
    // Status
    uint16_t status = atc_csism_configure(p_req->nb_sets, &atc_csism_msg_cb);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        atc_csism_msg_task_id = src_id;
    }

    // Send the response message
    atc_csism_msg_send_rsp(p_req->req_code, status, 0, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_CSISM_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_restore_bond_data_req_handler(atc_csism_restore_bond_data_req_t const* p_req)
{
    uint16_t status = atc_csism_restore_bond_data(p_req->con_lid, p_req->set_lid, p_req->cli_cfg_bf,
                                         p_req->evt_cfg_bf);

    // Send the response message
    atc_csism_msg_send_rsp(p_req->req_code, status, p_req->set_lid, p_req->con_lid, atc_csism_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_CSISM_SET_SIZE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_set_size_req_handler(atc_csism_set_size_req_t const* p_req)
{
    uint16_t status = atc_csism_set_size(p_req->set_lid, p_req->size);

    // Send the response message
    atc_csism_msg_send_rsp(p_req->req_code, status, p_req->set_lid, 0, atc_csism_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Coordinated Set Identification Set Member)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    atc_csism_msg_send_rsp(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0, atc_csism_msg_task_id);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ATC_CSISM_AUTHORIZATION) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_authorization_cfm_handler(atc_csism_authorization_cfm_t const* p_cfm)
{
    atc_csism_authorization_cfm(p_cfm->status, p_cfm->set_lid, p_cfm->con_lid, p_cfm->dont_ask);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void atc_csism_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}

__STATIC void atc_csism_msg_init(uint8_t init_type)
{
    atc_csism_msg_task_id = KE_TASK_INVALID;
}

__STATIC void atc_csism_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (atc_csism_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ATC_CSISM_ADD):
            {
                atc_csism_msg_add_cmd_handler((atc_csism_add_cmd_t const*)p_cmd);
            } break;

            case (ATC_CSISM_SET_SIRK):
            {
                atc_csism_msg_set_sirk_cmd_handler((atc_csism_set_sirk_cmd_t const*)p_cmd);
            } break;

            case (ATC_CSISM_UPDATE_PSRI):
            {
                atc_csism_msg_update_psri_cmd_handler((atc_csism_update_psri_cmd_t const*)p_cmd);
            } break;

            default:
            {
                atc_csism_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void atc_csism_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ATC_CSISM_CONFIGURE)
    {
        atc_csism_msg_configure_req_handler((atc_csism_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (atc_csism_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ATC_CSISM_RESTORE_BOND_DATA):
                {
                    atc_csism_msg_restore_bond_data_req_handler((atc_csism_restore_bond_data_req_t const*)p_req);
                } break;

                case (ATC_CSISM_SET_SIZE):
                {
                    atc_csism_msg_set_size_req_handler((atc_csism_set_size_req_t const*)p_req);
                } break;

                default:
                {
                    atc_csism_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            atc_csism_msg_send_rsp(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, 0, src_id);
        }
    }
}

__STATIC void atc_csism_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (atc_csism_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            case (ATC_CSISM_AUTHORIZATION):
            {
                atc_csism_msg_authorization_cfm_handler((atc_csism_authorization_cfm_t const*)p_cfm);
            } break;

            default:
            {
                atc_csism_msg_dflt_cfm_handler(p_cfm);
            } break;
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t atc_csism_msg_cbs =
{
    .cb_init           = atc_csism_msg_init,
    .cb_req_msg_handler = atc_csism_msg_req_handler,
    .cb_cmd_msg_handler = atc_csism_msg_cmd_handler,
    .cb_cfm_msg_handler = atc_csism_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* atc_csism_msg_itf_get(void)
{
    return &(atc_csism_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ATC_CSISM)

/// @} ATC_CSISM_MSG
