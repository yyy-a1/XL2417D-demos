/**
 ****************************************************************************************
 *
 * @file atc_csisc_msg.c
 *
 * @brief Audio Topology Control - API Messages Handling (Coordinated Set Identification
 * Set Coordinator)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ATC_CSISC_MSG Audio Topology Control - API Messages Handling (Coordinated
 * Set Identification Set Coordinator)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ATC_CSISC)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
// Audio Topology Control Definitions (Coordinated Set Identification Set Coordinator)
#include "atc_csisc.h"
// Audio Topology Control Message Definitions (Coordinated Set Identification Set Coordinator)
#include "atc_csisc_msg.h"

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t atc_csisc_msg_task_id;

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
 * @param[in] lid               Local index
 * @param[in] dst_id            Response destination Task ID
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t lid, ke_task_id_t dst_id)
{
    // Allocate the response message
    atc_csisc_rsp_t *p_rsp = ke_msg_alloc(GAF_RSP, dst_id, TASK_GAF, sizeof(atc_csisc_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->lid.lid = lid;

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
 * @param[in] lid           Connection local index or Key local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] char_type     Characteristic type for ATC_CSISC_GET command
 *                          Characteristic type for ATC_CSISC_GET_CFG
 *                          and ATC_CSISC_SET_CFG commands
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t lid,
                                       uint8_t set_lid, uint8_t char_type)
{
    // Allocate the command complete event message
    atc_csisc_cmp_evt_t* p_cmp_evt
                = (atc_csisc_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, atc_csisc_msg_task_id,
                                                     TASK_GAF, sizeof(atc_csisc_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        switch (cmd_code)
        {
            case (CSISC_RESOLVE):
            {
                cmd_code = ATC_CSISC_RESOLVE;
            } break;

            case (CSISC_DISCOVER):
            {
                cmd_code = ATC_CSISC_DISCOVER;
            } break;

            case (CSISC_LOCK):
            {
                cmd_code = ATC_CSISC_LOCK;
            } break;

            case (CSISC_GET):
            {
                cmd_code = ATC_CSISC_GET;
            } break;

            case (CSISC_GET_CFG):
            {
                cmd_code = ATC_CSISC_GET_CFG;
            } break;

            case (CSISC_SET_CFG):
            {
                cmd_code = ATC_CSISC_SET_CFG;
            } break;

            default:
            {
                // Keep the command code as is
            } break;
        }

        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->lid.lid = lid;
        p_cmp_evt->set_lid = set_lid;
        p_cmp_evt->type.type = char_type;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ATC_CSISC_INFO) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] char_type     Characteristic type
 * @param[in] val           Value
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_cb_info(uint8_t con_lid, uint8_t set_lid, uint8_t char_type, uint8_t val)
{
    // Allocate the indication message
    atc_csisc_info_ind_t* p_ind
                    = (atc_csisc_info_ind_t*)ke_msg_alloc(GAF_IND, atc_csisc_msg_task_id,
                                                          TASK_GAF, sizeof(atc_csisc_info_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ATC_CSISC_INFO;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->char_type = char_type;
        p_ind->val.val = val;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ATC_CSISC_CFG) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] set_lid           Coordinated Set local index
 * @param[in] char_type     Characteristic type
 * @param[in] enabled           Indicate if sending of notifications is enabled for the
 * indicated characteristic
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_cb_cfg(uint8_t con_lid, uint8_t set_lid, uint8_t char_type, uint8_t enabled)
{
    // Allocate the indication message
    atc_csisc_cfg_ind_t* p_ind
                    = (atc_csisc_cfg_ind_t*)ke_msg_alloc(GAF_IND, atc_csisc_msg_task_id,
                                                         TASK_GAF, sizeof(atc_csisc_cfg_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ATC_CSISC_CFG;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->char_type = char_type;
        p_ind->enabled = enabled;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ATC_CSISC_SIRK) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] key_lid       Key local index
 * @param[in] p_sirk        Pointer to SIRK value
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_cb_sirk(uint8_t con_lid, uint8_t set_lid, uint8_t key_lid,
                                    csis_sirk_t* p_sirk)
{
    // Allocate the indication message
    atc_csisc_sirk_ind_t* p_ind
                    = (atc_csisc_sirk_ind_t*)ke_msg_alloc(GAF_IND, atc_csisc_msg_task_id,
                                                          TASK_GAF, sizeof(atc_csisc_sirk_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ATC_CSISC_SIRK;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        p_ind->key_lid = key_lid;
        memcpy(&p_ind->sirk.sirk[0], &p_sirk->sirk[0], CSIS_SIRK_LEN);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ATC_CSISC_BOND_DATA) message
 *
 * @param[in] con_lid       Connection local index
 * @param[in] set_lid       Coordinated Set local index
 * @param[in] p_csis_info   Pointer to Content description structure for the service
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_cb_bond_data(uint8_t con_lid, uint8_t set_lid, csisc_csis_info_t* p_csis_info)
{
    // Allocate the indication message
    atc_csisc_bond_data_ind_t* p_ind
                    = (atc_csisc_bond_data_ind_t*)ke_msg_alloc(GAF_IND, atc_csisc_msg_task_id,
                                                           TASK_GAF, sizeof(atc_csisc_bond_data_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ATC_CSISC_BOND_DATA;
        p_ind->set_lid = set_lid;
        p_ind->con_lid = con_lid;
        memcpy(&p_ind->csis_info, p_csis_info, sizeof(csisc_csis_info_t));

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ATC_CSISC_SVC_CHANGED) message
 *
 * @param[in] con_lid       Connection local index
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_cb_svc_changed(uint8_t con_lid)
{
    // Allocate the indication message
    atc_csisc_svc_changed_ind_t* p_ind
                    = (atc_csisc_svc_changed_ind_t*)ke_msg_alloc(GAF_IND, atc_csisc_msg_task_id,
                                                                 TASK_GAF, sizeof(atc_csisc_svc_changed_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ATC_CSISC_SVC_CHANGED;
        p_ind->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Set of callback functions for Coordinated Set Identification Set Coordinator
__STATIC const atc_csisc_cb_t atc_csisc_msg_cb = {
    .cb_bond_data = atc_csisc_msg_cb_bond_data,
    .cb_sirk = atc_csisc_msg_cb_sirk,
    .cb_info = atc_csisc_msg_cb_info,
    .cb_cfg = atc_csisc_msg_cb_cfg,
    .cb_cmp_evt = atc_csisc_msg_cb_cmp_evt,
    .cb_svc_changed = atc_csisc_msg_cb_svc_changed,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISC_DISCOVER) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_discover_cmd_handler(atc_csisc_discover_cmd_t const* p_cmd)
{
    uint16_t status = atc_csisc_discover(p_cmd->con_lid, p_cmd->nb_sets_max,
                                         p_cmd->shdl, p_cmd->ehdl);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csisc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISC_RESOLVE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_resolve_cmd_handler(atc_csisc_resolve_cmd_t const* p_cmd)
{
    uint16_t status = atc_csisc_resolve((csis_psri_t*)&p_cmd->psri);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csisc_msg_cb_cmp_evt(p_cmd->cmd_code, status, 0, 0, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISC_LOCK) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_lock_cmd_handler(atc_csisc_lock_cmd_t const* p_cmd)
{
    uint16_t status = atc_csisc_lock(p_cmd->con_lid, p_cmd->set_lid, p_cmd->lock);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csisc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->set_lid, 0);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISC_GET) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_get_cmd_handler(atc_csisc_get_cmd_t const* p_cmd)
{
    uint16_t status = atc_csisc_get(p_cmd->con_lid, p_cmd->set_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csisc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->set_lid,
                                 p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISC_GET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_get_cfg_cmd_handler(atc_csisc_get_cfg_cmd_t const* p_cmd)
{
    uint16_t status = atc_csisc_get_cfg(p_cmd->con_lid, p_cmd->set_lid, p_cmd->char_type);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csisc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->set_lid,
                                 p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ATC_CSISC_SET_CFG) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_set_cfg_cmd_handler(atc_csisc_set_cfg_cmd_t const* p_cmd)
{
    uint16_t status = atc_csisc_set_cfg(p_cmd->con_lid, p_cmd->set_lid, p_cmd->char_type,
                                        p_cmd->enable);

    if (status != GAF_ERR_NO_ERROR)
    {
        atc_csisc_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid, p_cmd->set_lid,
                                 p_cmd->char_type);
    }
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Coordinated Set Identification Set Coordinator)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    atc_csisc_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0, 0, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_CSISC_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_configure_req_handler(atc_csisc_configure_req_t const* p_req,
                                                  ke_task_id_t const src_id)
{
    // Status
    uint16_t status = atc_csisc_configure(p_req->nb_sirk, &atc_csisc_msg_cb);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        atc_csisc_msg_task_id = src_id;
    }

    // Send the response message
    atc_csisc_msg_send_rsp(p_req->req_code, status, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_CSISC_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_restore_bond_data_req_handler(atc_csisc_restore_bond_data_req_t const* p_req)
{
    uint16_t status = atc_csisc_restore_bond_data(p_req->con_lid, p_req->nb_sets,
                                         (csisc_csis_info_t*)&p_req->csis_info[0]);

    // Send the response message
    atc_csisc_msg_send_rsp(p_req->req_code, status, p_req->con_lid, atc_csisc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_CSISC_ADD_SIRK) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_add_sirk_req_handler(atc_csisc_add_sirk_req_t const* p_req)
{
    // Key local index
    uint8_t key_lid = 0;
    // Status
    uint16_t status = atc_csisc_add_sirk((csis_sirk_t*)&p_req->sirk, &key_lid);

    // Send the response message
    atc_csisc_msg_send_rsp(p_req->req_code, status, key_lid, atc_csisc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ATC_CSISC_REMOVE_SIRK) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_remove_sirk_req_handler(atc_csisc_remove_sirk_req_t const* p_req)
{
    uint16_t status = atc_csisc_remove_sirk(p_req->key_lid);

    // Send the response message
    atc_csisc_msg_send_rsp(p_req->req_code, status, p_req->key_lid, atc_csisc_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Coordinated Set Identification Set Coordinator)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void atc_csisc_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    atc_csisc_msg_send_rsp(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, atc_csisc_msg_task_id);
}

__STATIC void atc_csisc_msg_init(uint8_t init_type)
{
    atc_csisc_msg_task_id = KE_TASK_INVALID;
}

__STATIC void atc_csisc_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (atc_csisc_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ATC_CSISC_RESOLVE):
            {
                atc_csisc_msg_resolve_cmd_handler((atc_csisc_resolve_cmd_t const*)p_cmd);
            } break;

            case (ATC_CSISC_DISCOVER):
            {
                atc_csisc_msg_discover_cmd_handler((atc_csisc_discover_cmd_t const*)p_cmd);
            } break;

            case (ATC_CSISC_LOCK):
            {
                atc_csisc_msg_lock_cmd_handler((atc_csisc_lock_cmd_t const*)p_cmd);
            } break;

            case (ATC_CSISC_GET):
            {
                atc_csisc_msg_get_cmd_handler((atc_csisc_get_cmd_t const*)p_cmd);
            } break;

            case (ATC_CSISC_GET_CFG):
            {
                atc_csisc_msg_get_cfg_cmd_handler((atc_csisc_get_cfg_cmd_t const*)p_cmd);
            } break;

            case (ATC_CSISC_SET_CFG):
            {
                atc_csisc_msg_set_cfg_cmd_handler((atc_csisc_set_cfg_cmd_t const*)p_cmd);
            } break;

            default:
            {
                atc_csisc_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, GAF_CMP_EVT, src_id);
    }
}

__STATIC void atc_csisc_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ATC_CSISC_CONFIGURE)
    {
        atc_csisc_msg_configure_req_handler((atc_csisc_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (atc_csisc_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ATC_CSISC_RESTORE_BOND_DATA):
                {
                    atc_csisc_msg_restore_bond_data_req_handler((atc_csisc_restore_bond_data_req_t const*)p_req);
                } break;

                case (ATC_CSISC_ADD_SIRK):
                {
                    atc_csisc_msg_add_sirk_req_handler((atc_csisc_add_sirk_req_t const*)p_req);
                } break;

                case (ATC_CSISC_REMOVE_SIRK):
                {
                    atc_csisc_msg_remove_sirk_req_handler((atc_csisc_remove_sirk_req_t const*)p_req);
                } break;

                default:
                {
                    atc_csisc_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            atc_csisc_msg_send_rsp(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t atc_csisc_msg_cbs =
{
    .cb_init           = atc_csisc_msg_init,
    .cb_req_msg_handler = atc_csisc_msg_req_handler,
    .cb_cmd_msg_handler = atc_csisc_msg_cmd_handler,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* atc_csisc_msg_itf_get(void)
{
    return &(atc_csisc_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ATC_CSISC)

/// @} ATC_CSISC_MSG
