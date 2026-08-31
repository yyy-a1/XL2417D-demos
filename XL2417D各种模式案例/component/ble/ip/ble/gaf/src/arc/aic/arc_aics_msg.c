/**
 ****************************************************************************************
 *
 * @file arc_aics_msg.c
 *
 * @brief Audio Rendering Control - API Messages Handling (Audio Input Control Server)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ARC_AICS_MSG Audio Rendering Control - API Messages Handling (Audio Input Control Server)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ARC_AICS)

#include "gaf_msg_int.h"        // Generic Audio Framework Message Internal Definitions
#include "arc_aics_msg.h"       // Audio Rendering Control Message Definitions (Audio Input Control Server)

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t arc_aics_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message for Audio Input Control Service - Server role
 *
 * @param[in] req_code          Request Code
 * @param[in] status            Status
 * @param[in] input_lid         Input local index
 * @param[in] param             Additional parameter
 * @param[in] src_id            Request source ID
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_rsp_send(uint16_t req_code, uint16_t status, uint8_t input_lid,
                                    uint8_t param, ke_task_id_t src_id)
{
    // Allocate the response message
    arc_aics_rsp_t* p_rsp = (arc_aics_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(arc_aics_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->input_lid = input_lid;
        p_rsp->u.value = param;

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
 * @brief Send a GAF_IND(ARC_AICS_STATE) message
 *
 * @param[in] input_lid     Input local index
 * @param[in] p_state       Pointer to Input State value
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_cb_state(uint8_t input_lid, arc_aic_state_t* p_state)
{
    // Allocate the indication message
    arc_aics_state_ind_t* p_ind = (arc_aics_state_ind_t*)ke_msg_alloc(GAF_IND, arc_aics_msg_task_id,
                                                                      TASK_GAF, sizeof(arc_aics_state_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICS_STATE;
        p_ind->input_lid = input_lid;
        p_ind->gain = p_state->gain;
        p_ind->gain_mode = p_state->gain_mode;
        p_ind->mute = p_state->mute;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ARC_AICS_SET_DESCRIPTION) message
 *
 * @param[in] input_lid     Input local index
 * @param[in] con_lid       Connection local index
 * @param[in] desc_len      Value length
 * @param[in] p_desc        Pointer to value
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_cb_description(uint8_t input_lid, uint8_t con_lid, uint8_t desc_len, uint8_t* p_desc)
{
    // Size of message to allocate
    uint16_t size = sizeof(arc_aics_set_description_req_ind_t) + desc_len;
    // Allocate the indication message
    arc_aics_set_description_req_ind_t* p_req_ind
                    = (arc_aics_set_description_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, arc_aics_msg_task_id,
                                                                        TASK_GAF, size);

    if (p_req_ind != NULL)
    {
        p_req_ind->req_ind_code = ARC_AICS_SET_DESCRIPTION_RI;
        p_req_ind->input_lid = input_lid;
        p_req_ind->con_lid = con_lid;
        p_req_ind->desc_len = desc_len;
        memcpy(&p_req_ind->desc[0], p_desc, desc_len);

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ARC_AICS_BOND_DATA) message
 *
 * @param[in] input_lid    Input local index
 * @param[in] con_lid       Connection local index
 * @param[in] cli_cfg_bf    Client configuration bit field
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_cb_bond_data(uint8_t input_lid, uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    arc_aics_cfg_ind_t* p_ind = (arc_aics_cfg_ind_t*)ke_msg_alloc(GAF_IND, arc_aics_msg_task_id,
                                                                  TASK_GAF, sizeof(arc_aics_cfg_ind_t));

    if (p_ind != NULL)
    {
        p_ind->ind_code = ARC_AICS_BOND_DATA;
        p_ind->input_lid = input_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/*
 * CALLBACK FUNCTIONS SET
 ****************************************************************************************
 */

/// Set of callback functions for Audio Input Control Server
__STATIC const arc_aics_cb_t arc_aics_msg_cb = {
    .cb_bond_data = arc_aics_msg_cb_bond_data,
    .cb_state = arc_aics_msg_cb_state,
    .cb_description = arc_aics_msg_cb_description,
};

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICS_ADD) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_add_req_handler(arc_aics_add_req_t const* p_req)
{
    // Input local index
    uint8_t input_lid;
    // Gain Setting Properties
    arc_aic_gain_prop_t gain_prop;
    // Status
    uint16_t status;

    gain_prop.gain_units = p_req->gain_units;
    gain_prop.gain_min = p_req->gain_min;
    gain_prop.gain_max = p_req->gain_max;

    status = arc_aics_add(&gain_prop, p_req->input_type,
                          p_req->desc_max_len, p_req->cfg_bf, p_req->nb_att_rsvd, &input_lid);

    // Send a response message
    arc_aics_msg_rsp_send(p_req->req_code, status, input_lid, 0, arc_aics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_restore_bond_data_req_handler(arc_aics_restore_bond_data_req_t const* p_req)
{
    uint16_t status = arc_aics_restore_bond_data(p_req->input_lid, p_req->con_lid,
                                                 p_req->cli_cfg_bf, p_req->evt_cfg_bf);

    // Send a response message
    arc_aics_msg_rsp_send(p_req->req_code, status, p_req->input_lid, p_req->con_lid,
                          arc_aics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICS_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Request source task identifier
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_configure_req_handler(arc_aics_configure_req_t const* p_req, ke_task_id_t const src_id)
{
    // Status
    uint16_t status = arc_aics_configure(&arc_aics_msg_cb, p_req->nb_inputs, p_req->pref_mtu);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        arc_aics_msg_task_id = src_id;
    }

    // Send a response message
    arc_aics_msg_rsp_send(p_req->req_code, status, 0, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICS_ENABLE) message
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_enable_req_handler(void)
{
    uint16_t status = arc_aics_enable();

    // Send a response message
    arc_aics_msg_rsp_send(ARC_AICS_ENABLE, status, 0, 0, arc_aics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICS_SET) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_set_req_handler(arc_aics_set_req_t const* p_req)
{
    uint16_t status = arc_aics_set(p_req->input_lid, p_req->set_type, p_req->val);

    // Send a response message
    arc_aics_msg_rsp_send(p_req->req_code, status, p_req->input_lid, p_req->set_type, arc_aics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ARC_AICS_SET_DESCRIPTION) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_set_description_req_handler(arc_aics_set_description_req_t const* p_req)
{
    uint16_t status = arc_aics_set_description(p_req->input_lid, p_req->desc_len, (uint8_t*)&p_req->desc[0]);

    // Send a response message
    arc_aics_msg_rsp_send(p_req->req_code, status, p_req->input_lid, 0, arc_aics_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Audio Input Control Server)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send a response message
    arc_aics_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0, arc_aics_msg_task_id);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ARC_AICS_SET_DESCRIPTION) message
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_set_description_cfm_handler(arc_aics_set_description_cfm_t const* p_cfm)
{
    arc_aics_cfm_set_description(p_cfm->status, p_cfm->input_lid, p_cfm->desc_len, (uint8_t*)&p_cfm->desc[0]);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message (Audio Input Control Server)
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void arc_aics_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}

__STATIC void arc_aics_msg_init(uint8_t init_type)
{
    arc_aics_msg_task_id = KE_TASK_INVALID;
}

__STATIC void arc_aics_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ARC_AICS_CONFIGURE)
    {
        arc_aics_msg_configure_req_handler((arc_aics_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (arc_aics_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ARC_AICS_ADD):
                {
                    arc_aics_msg_add_req_handler((arc_aics_add_req_t const*)p_req);
                } break;

                case (ARC_AICS_ENABLE):
                {
                    arc_aics_msg_enable_req_handler();
                } break;

                case (ARC_AICS_RESTORE_BOND_DATA):
                {
                    arc_aics_msg_restore_bond_data_req_handler((arc_aics_restore_bond_data_req_t const*)p_req);
                } break;

                case (ARC_AICS_SET):
                {
                    arc_aics_msg_set_req_handler((arc_aics_set_req_t const*)p_req);
                } break;

                case (ARC_AICS_SET_DESCRIPTION):
                {
                    arc_aics_msg_set_description_req_handler((arc_aics_set_description_req_t const*)p_req);
                } break;

                default:
                {
                    arc_aics_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            arc_aics_msg_rsp_send(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, 0, src_id);
        }
    }
}

__STATIC void arc_aics_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    switch (p_cfm->req_ind_code)
    {
        case (ARC_AICS_SET_DESCRIPTION_RI):
        {
            arc_aics_msg_set_description_cfm_handler((arc_aics_set_description_cfm_t const*)p_cfm);
        } break;

        default:
        {
            arc_aics_msg_dflt_cfm_handler(p_cfm);
        } break;
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t arc_aics_msg_cbs =
{
    .cb_init = arc_aics_msg_init,
    .cb_req_msg_handler = arc_aics_msg_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = arc_aics_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* arc_aics_msg_itf_get(void)
{
    return &(arc_aics_msg_cbs);
}

#endif //(GAF_API_MSG && GAF_ARC_AICS)

/// @} ARC_AICS_MSG
