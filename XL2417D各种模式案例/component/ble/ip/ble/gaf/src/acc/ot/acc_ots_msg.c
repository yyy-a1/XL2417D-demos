/**
 ****************************************************************************************
 *
 * @file acc_ots_msg.c
 *
 * @brief Audio Content Control - API Messages Handling (Object Transfer Server)
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup ACC_OTS_MSG Audio Content Control - API Messages Handling (Object
 * Transfer Server)
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG && GAF_ACC_OTS)

#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
// Audio Content Control Definitions (Object Transfer Server)
#include "acc_ots.h"
// Audio Content Control Message Definitions (Object Transfer Server)
#include "acc_ots_msg.h"

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
__STATIC ke_task_id_t acc_ots_msg_task_id;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP message
 *
 * @param[in] req_code          Request Code (@see enum ots_msg_req_codes)
 * @param[in] status            Status
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer local index
 * @param[in] object_lid        Object local index
 * @param[in] dst_id            Response destination Task ID
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_send_rsp(uint16_t req_code, uint16_t status, uint8_t con_lid,
                                   uint8_t transfer_lid, uint8_t object_lid, ke_task_id_t dst_id)
{
    // Allocate the response message
    acc_ots_rsp_t *p_rsp = (acc_ots_rsp_t*)ke_msg_alloc(GAF_RSP, dst_id, TASK_GAF, sizeof(acc_ots_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;
        p_rsp->con_lid = con_lid;
        p_rsp->transfer_lid = transfer_lid;
        p_rsp->object_lid = object_lid;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_RSP(ACC_OTS_ADD) message
 *
 * @param[in] status            Status
 * @param[in] transfer_lid      Transfer local index
 * @param[in] start_handle      Start handle
 * @param[in] end_handle        End handle
 * @param[in] dst_id            Response destination Task ID
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_send_add_rsp(uint16_t status, uint8_t transfer_lid,
                                       uint16_t start_handle, uint16_t end_handle, ke_task_id_t dst_id)
{
    // Allocate the response message
    acc_ots_add_rsp_t *p_rsp
        = (acc_ots_add_rsp_t*)ke_msg_alloc(GAF_RSP, dst_id, TASK_GAF, sizeof(acc_ots_add_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = ACC_OTS_ADD;
        p_rsp->status = status;
        p_rsp->transfer_lid = transfer_lid;
        p_rsp->start_handle = start_handle;
        p_rsp->end_handle = end_handle;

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
 * @param[in] cmd_code       Command code (@see enum otc_cmd_codes)
 * @param[in] status         Command complete status
 * @param[in] con_lid        Connection local index
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid)
{
    // Allocate the command complete event message
    acc_ots_cmp_evt_t* p_cmp_evt
                = (acc_ots_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, acc_ots_msg_task_id,
                                                   TASK_GAF, sizeof(acc_ots_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        if (cmd_code == OTS_COC_DISCONNECT)
        {
            cmd_code = ACC_OTS_COC_DISCONNECT;
        }
        else if (cmd_code == OTS_COC_SEND)
        {
            cmd_code = ACC_OTS_COC_SEND;
        }
        else if (cmd_code == OTS_COC_RELEASE)
        {
            cmd_code = ACC_OTS_COC_RELEASE;
        }

        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_CMP_EVT message (for not configured case)
 *
 * @param[in] cmd_code       Command code (@see enum otc_cmd_codes)
 * @param[in] status         Command complete status
 * @param[in] con_lid        Connection local index
 * @param[in] dst_id         Response destination Task ID
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_not_config_cb_cmp_evt(uint16_t cmd_code, uint16_t status, uint8_t con_lid,
                                                ke_task_id_t dst_id)
{
    // Allocate the command complete event message
    acc_ots_cmp_evt_t* p_cmp_evt
                = (acc_ots_cmp_evt_t*)ke_msg_alloc(GAF_CMP_EVT, dst_id,
                                                   TASK_GAF, sizeof(acc_ots_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        // Fill the message
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;
        p_cmp_evt->con_lid = con_lid;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTS_BOND_DATA) message
 *
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] con_lid           Connection local index
 * @param[in] cli_cfg_bf        Client configuration bit field meaning
 * (@see enum ots_cli_cfg_bf)
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_bond_data(uint8_t transfer_lid, uint8_t con_lid, uint8_t cli_cfg_bf)
{
    // Allocate the indication message
    acc_ots_bond_data_ind_t* p_ind
                    = (acc_ots_bond_data_ind_t*)ke_msg_alloc(GAF_IND, acc_ots_msg_task_id,
                                                             TASK_GAF, sizeof(acc_ots_bond_data_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTS_BOND_DATA;
        p_ind->transfer_lid = transfer_lid;
        p_ind->con_lid = con_lid;
        p_ind->cli_cfg_bf = cli_cfg_bf;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTS_COC_CONNECTED) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] peer_max_sdu   Maximum SDU size that the peer on the link can receive
 * @param[in] local_max_sdu  Maximum SDU size that the local device can receive
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_coc_connected(uint8_t con_lid, uint16_t peer_max_sdu, uint16_t local_max_sdu)
{
    // Allocate the indication message
    acc_ots_coc_connected_ind_t* p_ind
                    = (acc_ots_coc_connected_ind_t*)ke_msg_alloc(GAF_IND, acc_ots_msg_task_id,
                                                                 TASK_GAF, sizeof(acc_ots_coc_connected_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTS_COC_CONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->peer_max_sdu = peer_max_sdu;
        p_ind->local_max_sdu = local_max_sdu;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTS_COC_DISCONNECTED) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] reason         Disconnection reason
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_coc_disconnected(uint8_t con_lid, uint16_t reason)
{
    // Allocate the indication message
    acc_ots_coc_disconnected_ind_t* p_ind
                    = (acc_ots_coc_disconnected_ind_t*)ke_msg_alloc(GAF_IND, acc_ots_msg_task_id,
                                                                    TASK_GAF, sizeof(acc_ots_coc_disconnected_ind_t));

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTS_COC_DISCONNECTED;
        p_ind->con_lid = con_lid;
        p_ind->reason = reason;

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_IND(ACC_OTS_COC_DATA) message
 *
 * @param[in] con_lid        Connection local index
 * @param[in] length         SDU data length
 * @param[in] p_sdu          Pointer to SDU data
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_coc_data(uint8_t con_lid, uint16_t length, const uint8_t* p_sdu)
{
    // Allocate the indication message
    acc_ots_coc_data_ind_t* p_ind
                    = (acc_ots_coc_data_ind_t*)ke_msg_alloc(GAF_IND, acc_ots_msg_task_id,
                                                            TASK_GAF, sizeof(acc_ots_coc_data_ind_t) + length);

    if (p_ind != NULL)
    {
        // Fill the message
        p_ind->ind_code = ACC_OTS_COC_DATA;
        p_ind->con_lid = con_lid;
        p_ind->length = length;
        memcpy(p_ind->sdu, p_sdu, length);

        // Send the message
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_GET_NAME) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] offset            Offset
 * @param[in] max_len           Maximum length
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_get_name_req(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                          uint16_t token, uint16_t offset, uint16_t max_len)
{
    // Allocate the indication message
    acc_ots_get_name_req_ind_t* p_req_ind
        = (acc_ots_get_name_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                    TASK_GAF, sizeof(acc_ots_get_name_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_GET_NAME;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->object_lid = object_lid;
        p_req_ind->token = token;
        p_req_ind->offset = offset;
        p_req_ind->max_len = max_len;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_SET_NAME) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] name_len          Name length
 * @param[in] name              Pointer to name
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_set_name_req(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                          uint16_t token, uint8_t name_len, const uint8_t* p_name)
{
    // Allocate the indication message
    acc_ots_set_name_req_ind_t* p_req_ind
        = (acc_ots_set_name_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                    TASK_GAF, sizeof(acc_ots_set_name_req_ind_t) + name_len);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_SET_NAME;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->object_lid = object_lid;
        p_req_ind->token = token;
        p_req_ind->name_len = name_len;
        memcpy(p_req_ind->name, p_name, name_len);

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_OBJECT_CREATE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] size              Minimum size of memory allocated for the object
 * @param[in] uuid_type         Indicate if UUID of the newly created object is
 * 128-bit (!=0) or 16-bit
 * @param[in] p_uuid            Pointer to UUID
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_object_create_req(uint8_t con_lid, uint8_t transfer_lid, uint16_t token,
                                               uint32_t size, uint8_t uuid_type, const void* p_uuid)
{
    // Allocate the indication message
    acc_ots_object_create_req_ind_t* p_req_ind
        = (acc_ots_object_create_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                         TASK_GAF, sizeof(acc_ots_object_create_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_OBJECT_CREATE;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->token = token;
        p_req_ind->size = size;
        p_req_ind->uuid_type = uuid_type;

        if (uuid_type)
        {
            memcpy(p_req_ind->uuid.long_uuid, (uint8_t*)p_uuid, GATT_UUID_128_LEN);
        }
        else
        {
            p_req_ind->uuid.uuid = *((uint16_t*) p_uuid);
        }

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_OBJECT_EXECUTE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] param_len         Parameter length
 * @param[in] p_param           Pointer to parameter
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_object_execute_req(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                                uint16_t token, uint16_t param_len, const uint8_t* p_param)
{
    // Allocate the indication message
    acc_ots_object_execute_req_ind_t* p_req_ind
        = (acc_ots_object_execute_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                          TASK_GAF,
                                                          sizeof(acc_ots_object_execute_req_ind_t) + param_len);

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_OBJECT_EXECUTE;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->token = token;
        p_req_ind->object_lid = object_lid;
        p_req_ind->param_len = param_len;
        memcpy(p_req_ind->param, p_param, param_len);

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_OBJECT_MANIPULATE) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] opcode            Operation code (@see enum otp_oacp_opcode)
 * @param[in] offset            Position of the first octet to calculate checksum/read/write/
 * on the Current Object
 * @param[in] length            Total number of octets to calculate checksum/read/write
 * on the Current Object
 * @param[in] mode              Mode bit field, only for write operation (@see enum otp_oacp_mode_bf)
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_object_manipulate_req(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                                   uint16_t token, uint8_t opcode, uint32_t offset,
                                                   uint32_t length, uint8_t mode)
{
    // Allocate the indication message
    acc_ots_object_manipulate_req_ind_t* p_req_ind
        = (acc_ots_object_manipulate_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                          TASK_GAF, sizeof(acc_ots_object_manipulate_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_OBJECT_MANIPULATE;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->token = token;
        p_req_ind->opcode = opcode;
        p_req_ind->offset = offset;
        p_req_ind->object_lid = object_lid;
        p_req_ind->length = length;
        p_req_ind->mode = mode;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_OBJECT_CONTROL) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] object_lid        Object Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] opcode            Operation code (@see enum otp_oacp_opcode)
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_object_control_req(uint8_t con_lid, uint8_t transfer_lid, uint8_t object_lid,
                                                uint16_t token, uint8_t opcode)
{
    // Allocate the indication message
    acc_ots_object_control_req_ind_t* p_req_ind
        = (acc_ots_object_control_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                          TASK_GAF, sizeof(acc_ots_object_control_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_OBJECT_CONTROL;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->object_lid = object_lid;
        p_req_ind->token = token;
        p_req_ind->opcode = opcode;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_FILTER_GET) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] filter_lid        Filter Local index
 * @param[in] ots_token         Token value to return in the confirmation
 * @param[in] offset            Offset
 * @param[in] max_len           Maximum length
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_filter_get_req(uint8_t con_lid, uint8_t transfer_lid, uint8_t filter_lid,
                                            uint32_t ots_token, uint16_t offset, uint16_t max_len)
{
    // Allocate the indication message
    acc_ots_filter_get_req_ind_t* p_req_ind
        = (acc_ots_filter_get_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                      TASK_GAF, sizeof(acc_ots_filter_get_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_FILTER_GET;
        p_req_ind->con_lid = con_lid;
        p_req_ind->transfer_lid = transfer_lid;
        p_req_ind->filter_lid = filter_lid;
        p_req_ind->ots_token = ots_token;
        p_req_ind->offset = offset;
        p_req_ind->max_len = max_len;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_LIST_CONTROL/LIST_GOTO) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] opcode            Operation code (@see enum otp_olcp_opcode)
 * @param[in] order             List Sort Order (@see enum otp_olcp_order)
 * @param[in] p_value           Pointer to Order/Object ID
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_list_req(uint16_t req_ind_code, uint8_t con_lid, uint8_t transfer_lid,
                                      uint16_t token, uint8_t opcode, const void* p_value)
{
    if (req_ind_code == OTS_LIST_CONTROL)
    {
        // Allocate the request indication message
        acc_ots_list_control_req_ind_t* p_req_ind
            = (acc_ots_list_control_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                            TASK_GAF, sizeof(acc_ots_list_control_req_ind_t));

        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = ACC_OTS_LIST_CONTROL;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->token = token;
            p_req_ind->opcode = opcode;
            p_req_ind->order = *((uint8_t*)p_value);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_LIST_GOTO)
    {
        // Allocate the request indication message
        acc_ots_list_goto_req_ind_t* p_req_ind
            = (acc_ots_list_goto_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                         TASK_GAF, sizeof(acc_ots_list_goto_req_ind_t));

        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = ACC_OTS_LIST_GOTO;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->token = token;
            p_req_ind->opcode = opcode;
            memcpy(p_req_ind->object_id.object_id, (uint8_t*)p_value, OTP_ID_LEN);

            ke_msg_send(p_req_ind);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send a ACC_OTS_REQ_IND(ACC_OTS_FILTER_SET/SET_TIME/SET_SIZE/SET_NAME/SET_TYPE) message
 *
 * @param[in] req_ind_code      Request indication code (@see enum ots_msg_req_ind_codes)
 * @param[in] con_lid           Connection local index
 * @param[in] transfer_lid      Transfer Local index
 * @param[in] filter_lid        Filter Local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] filter_val        Filter value (@see enum otp_filter_type)
 * @param[in] p_value1          Pointer to start time/minimum size/name length/UUID type
 * @param[in] p_value2          Pointer to end time/maximum size/name/UUID
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_filter_set_req(uint16_t req_ind_code, uint8_t con_lid, uint8_t transfer_lid,
                                            uint8_t filter_lid, uint16_t token, uint8_t filter_val,
                                            const void* p_value1, const void* p_value2)
{
    if (req_ind_code == OTS_FILTER_SET)
    {
        // Allocate the request indication message
        acc_ots_filter_set_req_ind_t* p_req_ind
            = (acc_ots_filter_set_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                          TASK_GAF, sizeof(acc_ots_filter_set_req_ind_t));
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = ACC_OTS_FILTER_SET;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_TIME)
    {
        // Allocate the request indication message
        acc_ots_filter_set_time_req_ind_t* p_req_ind
            = (acc_ots_filter_set_time_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                               TASK_GAF, sizeof(acc_ots_filter_set_time_req_ind_t));

        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = ACC_OTS_FILTER_SET_TIME;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;
            memcpy(&p_req_ind->time_start, (prf_date_time_t*)p_value1, OTP_TIME_LEN);
            memcpy(&p_req_ind->time_end, (prf_date_time_t*)p_value2, OTP_TIME_LEN);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_SIZE)
    {
        // Allocate the request indication message
        acc_ots_filter_set_size_req_ind_t* p_req_ind
            = (acc_ots_filter_set_size_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                               TASK_GAF, sizeof(acc_ots_filter_set_size_req_ind_t));
        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = ACC_OTS_FILTER_SET_SIZE;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;
            p_req_ind->size_min = *((uint32_t*)p_value1);
            p_req_ind->size_max = *((uint32_t*)p_value2);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_NAME)
    {
        // Name length
        uint8_t name_len = *((uint8_t*)p_value1);
        // Allocate the request indication message
        acc_ots_filter_set_name_req_ind_t* p_req_ind
            = (acc_ots_filter_set_name_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                               TASK_GAF,
                                                               sizeof(acc_ots_filter_set_name_req_ind_t) + name_len);

        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = ACC_OTS_FILTER_SET_NAME;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->filter_val = filter_val;
            p_req_ind->name_len = name_len;
            memcpy(p_req_ind->name, (uint8_t*)p_value2, p_req_ind->name_len);

            ke_msg_send(p_req_ind);
        }
    }
    else if (req_ind_code == OTS_FILTER_SET_TYPE)
    {
        // Allocate the request indication message
        acc_ots_filter_set_type_req_ind_t* p_req_ind
            = (acc_ots_filter_set_type_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                               TASK_GAF, sizeof(acc_ots_filter_set_type_req_ind_t));

        if (p_req_ind != NULL)
        {
            // Fill the message
            p_req_ind->req_ind_code = ACC_OTS_FILTER_SET_TYPE;
            p_req_ind->con_lid = con_lid;
            p_req_ind->transfer_lid = transfer_lid;
            p_req_ind->filter_lid = filter_lid;
            p_req_ind->token = token;
            p_req_ind->uuid_type = *((uint8_t*)p_value1);

            if (p_req_ind->uuid_type)
            {
                memcpy(p_req_ind->uuid.long_uuid, (uint8_t*)p_value2, GATT_UUID_128_LEN);

            }
            else
            {
                p_req_ind->uuid.uuid = *((uint16_t*) p_value2);
            }

            ke_msg_send(p_req_ind);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send a GAF_REQ_IND(ACC_OTS_COC_CONNECT) message
 *
 * @param[in] con_lid           Connection local index
 * @param[in] token             Token value to return in the confirmation
 * @param[in] peer_max_sdu      Maximum SDU size that the peer on the link can receive
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_cb_coc_connect_req(uint8_t con_lid, uint16_t token,
                                             uint16_t peer_max_sdu)
{
    // Allocate the indication message
    acc_ots_coc_connect_req_ind_t* p_req_ind
        = (acc_ots_coc_connect_req_ind_t*)ke_msg_alloc(GAF_REQ_IND, acc_ots_msg_task_id,
                                                       TASK_GAF, sizeof(acc_ots_coc_connect_req_ind_t));

    if (p_req_ind != NULL)
    {
        // Fill the message
        p_req_ind->req_ind_code = ACC_OTS_COC_CONNECT;
        p_req_ind->con_lid = con_lid;
        p_req_ind->token = token;
        p_req_ind->peer_max_sdu = peer_max_sdu;

        // Send the message
        ke_msg_send(p_req_ind);
    }
}

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */
/// Set of callback functions for Object Transfer Server
__STATIC const acc_ots_cb_t acc_ots_msg_cb = {
    .cb_bond_data = acc_ots_msg_cb_bond_data,
    .cb_coc_connected = acc_ots_msg_cb_coc_connected,
    .cb_coc_disconnected = acc_ots_msg_cb_coc_disconnected,
    .cb_coc_data = acc_ots_msg_cb_coc_data,
    .cb_get_name = acc_ots_msg_cb_get_name_req,
    .cb_set_name = acc_ots_msg_cb_set_name_req,
    .cb_object_create = acc_ots_msg_cb_object_create_req,
    .cb_object_execute = acc_ots_msg_cb_object_execute_req,
    .cb_object_manipulate = acc_ots_msg_cb_object_manipulate_req,
    .cb_object_control = acc_ots_msg_cb_object_control_req,
    .cb_filter_get = acc_ots_msg_cb_filter_get_req,
    .cb_list = acc_ots_msg_cb_list_req,
    .cb_filter_set = acc_ots_msg_cb_filter_set_req,
    .cb_coc_connect = acc_ots_msg_cb_coc_connect_req,
    .cb_cmp_evt = acc_ots_msg_cb_cmp_evt,
};

/*
 * COMMAND HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTS_COC_DISCONNECT) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_coc_disconnect_cmd_handler(acc_ots_coc_disconnect_cmd_t const* p_cmd)
{
    uint16_t status = acc_ots_coc_disconnect(p_cmd->con_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_ots_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTS_COC_SEND) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_coc_send_cmd_handler(acc_ots_coc_send_cmd_t const* p_cmd)
{
    uint16_t status = acc_ots_coc_send(p_cmd->con_lid, p_cmd->length, (const uint8_t*)p_cmd->sdu);

    if (status != GAF_ERR_NO_ERROR)
    {
        acc_ots_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CMD(ACC_OTS_COC_RELEASE) message
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_coc_release_cmd_handler(acc_ots_coc_release_cmd_t const* p_cmd)
{
    uint16_t status = acc_ots_coc_release(p_cmd->con_lid);

    acc_ots_msg_cb_cmp_evt(p_cmd->cmd_code, status, p_cmd->con_lid);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message (Object Transfer Server)
 *
 * @param[in] p_cmd             Pointer to command parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_dflt_cmd_handler(gaf_cmd_t const* p_cmd)
{
    acc_ots_msg_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, 0);
}

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_CONFIGURE) message
 *
 * @param[in] p_req         Pointer to request parameters
 * @param[in] src_id        Message source task identifier
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_configure_req_handler(acc_ots_configure_req_t const* p_req,
                                                ke_task_id_t const src_id)
{
    // Status
    uint16_t status = acc_ots_configure(p_req->nb_transfers, &acc_ots_msg_cb);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Keep message source address
        acc_ots_msg_task_id = src_id;
    }

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, 0, 0, 0, src_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_ADD) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_add_req_handler(acc_ots_add_req_t const* p_req)
{
    // Transfer local index
    uint8_t transfer_lid;
    // Start handle
    uint16_t start_handle;
    // End handle
    uint16_t end_handle;
    // Call the native API function
    uint16_t status = acc_ots_add(p_req->cfg_bf, p_req->nb_att_rsvd, p_req->oacp_features, p_req->olcp_features,
                                  &transfer_lid, &start_handle, &end_handle);

    // Send the response message
    acc_ots_msg_send_add_rsp(status, transfer_lid, start_handle, end_handle, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_RESTORE_BOND_DATA) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_restore_bond_data_req_handler(acc_ots_restore_bond_data_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = acc_ots_restore_bond_data(p_req->con_lid, p_req->transfer_lid, p_req->cli_cfg_bf,
                                                p_req->evt_cfg_bf, p_req->nb_changes,
                                                (const ots_changed_info_t*)&p_req->changed_info[0]);

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, p_req->con_lid, p_req->transfer_lid, 0, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_OBJECT_ADD) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_object_add_req_handler(acc_ots_object_add_req_t const* p_req)
{
    // Object local index
    uint8_t object_lid;
    // Call the native API function
    uint16_t status = acc_ots_object_add((const ot_object_id_t*)&p_req->object_id, p_req->current_size,
                                         p_req->allocated_size, (const prf_date_time_t*)&p_req->first_created_time,
                                         (const prf_date_time_t*)&p_req->last_modified_time, p_req->properties,
                                         p_req->uuid_type, (const void*)&p_req->uuid, (uint8_t*)&object_lid);

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, 0, 0, object_lid, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_OBJECT_REMOVE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_object_remove_req_handler(acc_ots_object_remove_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = acc_ots_object_remove(p_req->object_lid);

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, 0, 0, 0, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_OBJECT_CHANGE) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_object_change_req_handler(acc_ots_object_change_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = acc_ots_object_change(p_req->con_lid, p_req->transfer_lid, p_req->object_lid);

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, p_req->con_lid, p_req->transfer_lid,
                         p_req->object_lid, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_OBJECT_CHANGED) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_object_changed_req_handler(acc_ots_object_changed_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = acc_ots_object_changed(p_req->flags, (const ot_object_id_t*)&p_req->object_id);

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, 0, 0, 0, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_SET) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_set_req_handler(acc_ots_set_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = acc_ots_set(p_req->object_lid, p_req->set_type, p_req->value.current_size);

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, 0, 0, p_req->object_lid, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(ACC_OTS_SET_TIME) message
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_set_time_req_handler(acc_ots_set_time_req_t const* p_req)
{
    // Call the native API function
    uint16_t status = acc_ots_set_time(p_req->object_lid, (const prf_date_time_t*)&p_req->time);

    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, status, 0, 0, p_req->object_lid, acc_ots_msg_task_id);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message (Object Transfer Server)
 *
 * @param[in] p_req         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_dflt_req_handler(gaf_req_t const* p_req)
{
    // Send the response message
    acc_ots_msg_send_rsp(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, 0, 0, 0, acc_ots_msg_task_id);
}

/*
 * CONFIRMATION HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_GET_NAME) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_get_name_cfm_handler(acc_ots_get_name_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_get_name(p_cfm->status, p_cfm->con_lid,
                         p_cfm->token, p_cfm->name_len, (const uint8_t*)p_cfm->name);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_SET_NAME) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_set_name_cfm_handler(acc_ots_set_name_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_set_name(p_cfm->status, p_cfm->con_lid, p_cfm->token);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_OBJECT_CONTROL), GAF_CFM(ACC_OTS_OBJECT_CREATE),
 * GAF_CFM(ACC_OTS_OBJECT_MANIPULATE) messages
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_object_control_cfm_handler(acc_ots_object_control_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_object_control(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                               p_cfm->token, p_cfm->opcode, p_cfm->result_code, p_cfm->checksum);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_OBJECT_EXECUTE) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_object_execute_cfm_handler(acc_ots_object_execute_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_object_execute(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->token,
                               p_cfm->result_code, p_cfm->rsp_len, (const uint8_t*)p_cfm->rsp);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_NO_FILTER
 *     - OTP_FILTER_TYPE_MARKED_OBJECTS
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_filter_get_empty_cfm_handler(acc_ots_filter_get_empty_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_filter_get(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                           p_cfm->ots_token, p_cfm->filter_val);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_CREATED_BETW
 *     - OTP_FILTER_TYPE_MODIFIED_BETW
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_filter_get_time_cfm_handler(acc_ots_filter_get_time_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_filter_get_time(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->ots_token,
                                p_cfm->filter_val, (const prf_date_time_t*)&p_cfm->time_start,
                                (const prf_date_time_t*)&p_cfm->time_end);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_CURRENT_SIZE_BETW
 *     - OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_filter_get_size_cfm_handler(acc_ots_filter_get_size_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_filter_get_size(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->ots_token,
                                p_cfm->filter_val, p_cfm->size_min, p_cfm->size_max);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_FILTER_GET) message and following filer values:
 *     - OTP_FILTER_TYPE_NAME_STARTS_WITH
 *     - OTP_FILTER_TYPE_NAME_ENDS_WITH
 *     - OTP_FILTER_TYPE_NAME_CONTAINS
 *      -OTP_FILTER_TYPE_NAME_IS_EXACTLY
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_filter_get_name_cfm_handler(acc_ots_filter_get_name_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_filter_get_name(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->ots_token,
                                p_cfm->filter_val, p_cfm->name_len, (const uint8_t*)p_cfm->name);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_FILTER_GET) message and OTP_FILTER_TYPE_OBJECT_TYPE
 * filer value
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_filter_get_type_cfm_handler(acc_ots_filter_get_type_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_filter_get_type(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                                p_cfm->ots_token, p_cfm->uuid_type, (const void*)&p_cfm->uuid);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_LIST_CONTROL), GAF_CFM(ACC_OTS_LIST_GOTO) messages
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_list_control_cfm_handler(acc_ots_list_control_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_list_control(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid,
                             p_cfm->token, p_cfm->opcode, p_cfm->result_code, p_cfm->nb_object);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_FILTER_SET), GAF_CFM(ACC_OTS_FILET_SET_NAME),
 * GAF_CFM(ACC_OTS_FILET_SET_TIME), GAF_CFM(ACC_OTS_FILET_SET_SIZE),
 * GAF_CFM(ACC_OTS_FILET_SET_TYPE) messages
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_filter_set_cfm_handler(acc_ots_filter_set_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_filter_set(p_cfm->status, p_cfm->con_lid, p_cfm->transfer_lid, p_cfm->token);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_CFM(ACC_OTS_COC_CONNECT) message
 *
 * @param[in] p_cfm         Pointer to request parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_coc_connect_cfm_handler(acc_ots_coc_connect_cfm_t const* p_cfm)
{
    // Call the native API function
    acc_ots_cfm_coc_connect(p_cfm->status, p_cfm->con_lid,
                            p_cfm->token, p_cfm->local_max_sdu);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message
 *
 * @param[in] p_cfm         Pointer to confirmation parameters
 ****************************************************************************************
 */
__STATIC void acc_ots_msg_dflt_cfm_handler(gaf_cfm_t const* p_cfm)
{
}


__STATIC void acc_ots_msg_init(uint8_t init_type)
{
    acc_ots_msg_task_id = KE_TASK_INVALID;
}

__STATIC void acc_ots_msg_cmd_handler(gaf_cmd_t const* p_cmd, ke_task_id_t const src_id)
{
    if (acc_ots_msg_task_id != KE_TASK_INVALID)
    {
        // Call the appropriate handler for the received command code
        switch (p_cmd->cmd_code)
        {
            case (ACC_OTS_COC_DISCONNECT):
            {
                acc_ots_msg_coc_disconnect_cmd_handler((acc_ots_coc_disconnect_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTS_COC_SEND):
            {
                acc_ots_msg_coc_send_cmd_handler((acc_ots_coc_send_cmd_t const*)p_cmd);
            } break;

            case (ACC_OTS_COC_RELEASE):
            {
                acc_ots_msg_coc_release_cmd_handler((acc_ots_coc_release_cmd_t const*)p_cmd);
            } break;

            default:
            {
                acc_ots_msg_dflt_cmd_handler(p_cmd);
            } break;
        }
    }
    else
    {
        acc_ots_msg_not_config_cb_cmp_evt(p_cmd->cmd_code, GAF_ERR_NOT_CONFIGURED, 0, src_id);
    }
}

__STATIC void acc_ots_msg_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    if (p_req->req_code == ACC_OTS_CONFIGURE)
    {
        acc_ots_msg_configure_req_handler((acc_ots_configure_req_t const*)p_req, src_id);
    }
    else
    {
        if (acc_ots_msg_task_id != KE_TASK_INVALID)
        {
            switch (p_req->req_code)
            {
                case (ACC_OTS_ADD):
                {
                    acc_ots_msg_add_req_handler((acc_ots_add_req_t const*)p_req);
                } break;

                case (ACC_OTS_RESTORE_BOND_DATA):
                {
                    acc_ots_msg_restore_bond_data_req_handler((acc_ots_restore_bond_data_req_t const*)p_req);
                } break;

                case (ACC_OTS_OBJECT_ADD):
                {
                    acc_ots_msg_object_add_req_handler((acc_ots_object_add_req_t const*)p_req);
                } break;

                case (ACC_OTS_OBJECT_REMOVE):
                {
                    acc_ots_msg_object_remove_req_handler((acc_ots_object_remove_req_t const*)p_req);
                } break;

                case (ACC_OTS_OBJECT_CHANGE):
                {
                    acc_ots_msg_object_change_req_handler((acc_ots_object_change_req_t const*)p_req);
                } break;

                case (ACC_OTS_OBJECT_CHANGED):
                {
                    acc_ots_msg_object_changed_req_handler((acc_ots_object_changed_req_t const*)p_req);
                } break;

                case (ACC_OTS_SET):
                {
                    acc_ots_msg_set_req_handler((acc_ots_set_req_t const*)p_req);
                } break;

                case (ACC_OTS_SET_TIME):
                {
                    acc_ots_msg_set_time_req_handler((acc_ots_set_time_req_t const*)p_req);
                } break;

                default:
                {
                    acc_ots_msg_dflt_req_handler(p_req);
                } break;
            }
        }
        else
        {
            if (p_req->req_code == ACC_OTS_ADD)
            {
                acc_ots_msg_send_add_rsp(GAF_ERR_NOT_CONFIGURED, 0, 0, 0, src_id);
            }
            else
            {
                acc_ots_msg_send_rsp(p_req->req_code, GAF_ERR_NOT_CONFIGURED, 0, 0, 0, src_id);
            }
        }
    }
}

__STATIC void acc_ots_msg_cfm_handler(gaf_cfm_t const* p_cfm, ke_task_id_t const src_id)
{
    if (acc_ots_msg_task_id != KE_TASK_INVALID)
    {
        switch (p_cfm->req_ind_code)
        {
            case (ACC_OTS_GET_NAME):
            {
                acc_ots_msg_get_name_cfm_handler((acc_ots_get_name_cfm_t const*)p_cfm);
            } break;

            case (ACC_OTS_SET_NAME):
            {
                acc_ots_msg_set_name_cfm_handler((acc_ots_set_name_cfm_t const*)p_cfm);
            } break;

            case (ACC_OTS_OBJECT_CREATE):
            case (ACC_OTS_OBJECT_MANIPULATE):
            case (ACC_OTS_OBJECT_CONTROL):
            {
                acc_ots_msg_object_control_cfm_handler((acc_ots_object_control_cfm_t const*)p_cfm);
            } break;

            case (ACC_OTS_OBJECT_EXECUTE):
            {
                acc_ots_msg_object_execute_cfm_handler((acc_ots_object_execute_cfm_t const*)p_cfm);
            } break;

            case (ACC_OTS_FILTER_GET):
            {
                switch (((acc_ots_filter_get_empty_cfm_t const*)p_cfm)->filter_val)
                {
                    case (OTP_FILTER_TYPE_NO_FILTER):
                    case (OTP_FILTER_TYPE_MARKED_OBJECTS):
                    {
                        acc_ots_msg_filter_get_empty_cfm_handler((acc_ots_filter_get_empty_cfm_t const*)p_cfm);
                    } break;

                    case (OTP_FILTER_TYPE_CREATED_BETW):
                    case (OTP_FILTER_TYPE_MODIFIED_BETW):
                    {
                        acc_ots_msg_filter_get_time_cfm_handler((acc_ots_filter_get_time_cfm_t const*)p_cfm);
                    } break;

                    case (OTP_FILTER_TYPE_CURRENT_SIZE_BETW):
                    case (OTP_FILTER_TYPE_ALLOCATED_SIZE_BETW):
                    {
                        acc_ots_msg_filter_get_size_cfm_handler((acc_ots_filter_get_size_cfm_t const*)p_cfm);
                    } break;

                    case (OTP_FILTER_TYPE_NAME_STARTS_WITH):
                    case (OTP_FILTER_TYPE_NAME_ENDS_WITH):
                    case (OTP_FILTER_TYPE_NAME_CONTAINS):
                    case (OTP_FILTER_TYPE_NAME_IS_EXACTLY):
                    {
                        acc_ots_msg_filter_get_name_cfm_handler((acc_ots_filter_get_name_cfm_t const*)p_cfm);
                    } break;

                    case (OTP_FILTER_TYPE_OBJECT_TYPE):
                    {
                        acc_ots_msg_filter_get_type_cfm_handler((acc_ots_filter_get_type_cfm_t const*)p_cfm);
                    } break;

                    default:
                    {
                        // Do nothing
                    } break;
                }
            } break;

            case (ACC_OTS_LIST_CONTROL):
            case (ACC_OTS_LIST_GOTO):
            {
                acc_ots_msg_list_control_cfm_handler((acc_ots_list_control_cfm_t const*)p_cfm);
            } break;

            case (ACC_OTS_FILTER_SET):
            case (ACC_OTS_FILTER_SET_NAME):
            case (ACC_OTS_FILTER_SET_TIME):
            case (ACC_OTS_FILTER_SET_SIZE):
            case (ACC_OTS_FILTER_SET_TYPE):
            {
                acc_ots_msg_filter_set_cfm_handler((acc_ots_filter_set_cfm_t const*)p_cfm);
            } break;

            case (ACC_OTS_COC_CONNECT):
            {
                acc_ots_msg_coc_connect_cfm_handler((acc_ots_coc_connect_cfm_t const*)p_cfm);
            } break;

            default:
            {
                acc_ots_msg_dflt_cfm_handler(p_cfm);
            } break;
        }
    }
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t acc_ots_msg_cbs =
{
    .cb_init           = acc_ots_msg_init,
    .cb_req_msg_handler = acc_ots_msg_req_handler,
    .cb_cmd_msg_handler = acc_ots_msg_cmd_handler,
    .cb_cfm_msg_handler = acc_ots_msg_cfm_handler,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* acc_ots_msg_itf_get(void)
{
    return &(acc_ots_msg_cbs);
}
#endif // (GAF_API_MSG && GAF_ACC_OTS)

/// @} ACC_OTS_MSG
