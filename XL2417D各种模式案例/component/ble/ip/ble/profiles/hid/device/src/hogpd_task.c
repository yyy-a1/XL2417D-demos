/**
 ****************************************************************************************
 *
 * @file hogpd_task.c
 *
 * @brief HID Over GATT Profile Device Role Task Implementation.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup HOGPDTASK
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"

// #if (BLE_HID_DEVICE)
#include "gap.h"
// #include "gattc_task.h"
#include "gatt.h"
// HID Over GATT Profile Device Role Functions
#include "hogpd.h"
#include "hogpd_task.h"

#include "prf_utils.h"
#include "dbg.h"

#include "co_utils.h"
#include "xc_gatt_server_api.h"

/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Handles reception of the @ref HOGPD_ENABLE_REQ message.
 * The handler enables the HID Over GATT Profile Device Role.
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int hogpd_enable_req_handler(ke_msg_id_t const msgid,
                                      struct hogpd_enable_req const *param,
                                      ke_task_id_t const dest_id,
                                      ke_task_id_t const src_id)
{
    LOGI("=======hogpd_enable_req_handler\r\n");
    // Counter for HIDS instance
    uint8_t svc_idx;
    uint8_t status                  = GAP_ERR_NO_ERROR;

    struct hogpd_env_tag *hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);

    ASSERT_ERR(hogpd_env != NULL);

    // Check provided values and check if connection exists
    if ((param->conidx > BLE_CONNECTION_MAX) ||
        (gapc_get_conhdl(param->conidx) == GAP_INVALID_CONHDL)) {
        // an error occurs, trigg it.
        status = (param->conidx > BLE_CONNECTION_MAX) ? GAP_ERR_INVALID_PARAM
                                                      : PRF_ERR_REQ_DISALLOWED;
    } else {
        for (svc_idx = 0; svc_idx < hogpd_env->hids_nb; svc_idx++) {
            // Retrieve notification configuration
            hogpd_env->svcs[svc_idx].ntf_cfg[param->conidx] =
                param->ntf_cfg[svc_idx];
        }
    }

    // Send back response
    struct hogpd_enable_rsp *rsp =
        KE_MSG_ALLOC(HOGPD_ENABLE_RSP, src_id, dest_id, hogpd_enable_rsp);
    rsp->conidx = param->conidx;
    rsp->status = status;
    ke_msg_send(rsp);

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of the @ref HOGPD_REPORT_UPD_REQ message.
 *
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int hogpd_report_upd_req_handler(
    ke_msg_id_t const msgid, struct hogpd_report_upd_req const *param,
    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    int msg_status = KE_MSG_CONSUMED;
    uint8_t state  = ke_state_get(dest_id);

    // check that task is in idle state
    if ((state & HOGPD_REQ_BUSY) == HOGPD_IDLE) {
        // Status
        uint8_t status = PRF_ERR_INVALID_PARAM;
        // Check provided values and check if connection exists
        if ((param->conidx > BLE_CONNECTION_MAX) ||
            (gapc_get_conhdl(param->conidx) == GAP_INVALID_CONHDL)) {
            status = (param->conidx > BLE_CONNECTION_MAX)
                         ? GAP_ERR_INVALID_PARAM
                         : PRF_ERR_REQ_DISALLOWED;
        } else {
            status = hogpd_ntf_send(param->conidx, &(param->report));
        }

        // an error occurs inform application
        if (status != GAP_ERR_NO_ERROR) {
            // send report update response
            struct hogpd_report_upd_rsp *rsp = KE_MSG_ALLOC(
                HOGPD_REPORT_UPD_RSP, src_id, dest_id, hogpd_report_upd_rsp);
            rsp->conidx = param->conidx;
            rsp->status = status;
            ke_msg_send(rsp);
        }
        // go in a busy state
        else {
            ke_state_set(dest_id, state | HOGPD_REQ_BUSY);
        }
    }
    // else process it later
    else {
        msg_status = KE_MSG_SAVED;
    }

    return (msg_status);
}

/**
 ****************************************************************************************
 * @brief Handles reception of the @ref HOGPD_REPORT_CFM message.
 *
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int hogpd_report_cfm_handler(ke_msg_id_t const msgid,
                                      struct hogpd_report_cfm const *param,
                                      ke_task_id_t const dest_id,
                                      ke_task_id_t const src_id)
{
    LOGI("======= hogpd_report_cfm_handler  user_id:%d,token:%d  \r\n",param->user_lid,param->token);
    uint8_t state = ke_state_get(dest_id);

    // check that an operation is ongoing
    if ((state & HOGPD_OP_BUSY) == HOGPD_OP_BUSY) {
        uint16_t handle                 = 0;
        uint8_t status                  = PRF_APP_ERROR;
        struct hogpd_env_tag *hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);
        //			co_buf_t*   p_buf      = NULL;
        // check received status
        if (param->status != GAP_ERR_NO_ERROR) {
            status = param->status;
        }
        // perform operation sanity check
        else if ((param->operation == hogpd_env->op.operation) &&
                 (param->conidx == hogpd_env->op.conidx)) {
            // retrieve attribute index.
            uint8_t att_idx = 0;
            switch (param->report.type) {
            case HOGPD_REPORT: {
                att_idx = HOGPD_IDX_REPORT_VAL;
            } break;
            case HOGPD_REPORT_MAP: {
                att_idx = HOGPD_IDX_REPORT_MAP_VAL;
            } break;
            case HOGPD_BOOT_KEYBOARD_INPUT_REPORT: {
                att_idx = HOGPD_IDX_BOOT_KB_IN_REPORT_VAL;
            } break;
            case HOGPD_BOOT_KEYBOARD_OUTPUT_REPORT: {
                att_idx = HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL;
            } break;
            case HOGPD_BOOT_MOUSE_INPUT_REPORT: {
                att_idx = HOGPD_IDX_BOOT_MOUSE_IN_REPORT_VAL;
            } break;
            default: /* Nothing to do */
                break;
            }

            // retrieve handle
            handle = hogpd_get_att_handle(hogpd_env, param->report.hid_idx,
                                          att_idx, param->report.idx);
            
           if(param->report.type == HOGPD_REPORT_MAP)
           {
               handle = 52;
           }
            // check if answer correspond to expected one
            if (handle == hogpd_env->op.handle) {
                status = GAP_ERR_NO_ERROR;
            }
        }

        // read operation
        if (hogpd_env->op.operation == HOGPD_OP_REPORT_READ) {
            uint16_t length =
                (status == GAP_ERR_NO_ERROR) ? param->report.length : 0;
            // Send read response
            struct gatt_srv_att_read_get_cfm *rd_cfm =
                KE_MSG_ALLOC_DYN(GATT_SRV_ATT_READ_GET,
                                 KE_BUILD_ID(TASK_GATT, hogpd_env->op.conidx),
                                 dest_id, gatt_srv_att_read_get_cfm, length);
//          rd_cfm->handle = hogpd_env->op.handle;
            rd_cfm->status       = status;
            rd_cfm->value_length = length;

            if (status == GAP_ERR_NO_ERROR) {
                memcpy(rd_cfm->value, param->report.value, length);					
//              memcpy(co_buf_data(p_buf), param->report.value, length);
            }

           // ke_msg_send(rd_cfm);
//            xc_ble_gatt_srv_read_cfm(param->conidx, param->user_lid, param->token, GAP_ERR_NO_ERROR,
//                                      sizeof(struct gatt_srv_att_read_get_cfm )+length, sizeof(struct gatt_srv_att_read_get_cfm )+length, &rd_cfm);
            xc_ble_gatt_srv_read_cfm(param->conidx, param->user_lid, param->token, GAP_ERR_NO_ERROR,
                                      length, length, param->report.value);
            
            

//            gatt_srv_att_read_get_cfm(param->conidx, 0, 0,status, co_buf_data_len(p_buf), p_buf);  // read cfm   modify
        }
        // write operation
        else {
            // Send write response

            gatt_srv_att_val_set_cfm(0, 0, 0, status); // write cfm  modify
        }

        
        
        // cleanup environment
        hogpd_env->op.operation = HOGPD_OP_NO;
        hogpd_env->op.handle    = 0;
        hogpd_env->op.conidx    = 0xFF;

        // go back in idle state
        ke_state_set(dest_id, state & ~HOGPD_OP_BUSY);
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of the @ref HOGPD_PROTO_MODE_CFM message.
 *
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int hogpd_proto_mode_cfm_handler(
    ke_msg_id_t const msgid, struct hogpd_proto_mode_cfm const *param,
    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{

    uint8_t state = ke_state_get(dest_id);

    // check that an operation is ongoing
    if ((state & HOGPD_OP_BUSY) == HOGPD_OP_BUSY) {
        uint16_t handle                 = 0;
        uint8_t status                  = PRF_APP_ERROR;
        struct hogpd_env_tag *hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);
        co_buf_t *p_buf                 = NULL;
        // check received status
        if (param->status != GAP_ERR_NO_ERROR) {
            status = param->status;
        }
        // perform operation sanity check
        else if ((hogpd_env->op.operation == HOGPD_OP_PROT_UPDATE) &&
                 (param->conidx == hogpd_env->op.conidx)) {
            // retrieve handle
            handle = hogpd_get_att_handle(hogpd_env, param->hid_idx,
                                          HOGPD_IDX_PROTO_MODE_VAL, 0);

            // check if answer correspond to expected one
            if (handle == hogpd_env->op.handle) {
                status                                     = GAP_ERR_NO_ERROR;
                hogpd_env->svcs[param->hid_idx].proto_mode = param->proto_mode;
            }
        }

        // read operation/something failed
        if (hogpd_env->op.operation == HOGPD_OP_REPORT_READ) {

            // Send read response
            gatt_srv_att_read_get_cfm(param->conidx, 0, 0, status,
                                      co_buf_data_len(p_buf),
                                      p_buf); // read cfm   modify

        }
        // write operation
        else {
          
            gatt_srv_att_val_set_cfm(0, 0, 0, status); // modify  write cfm
        }

        // cleanup environment
        hogpd_env->op.operation = HOGPD_OP_NO;
        hogpd_env->op.handle    = 0;
        hogpd_env->op.conidx    = 0xFF;

        // go back in idle state
        ke_state_set(dest_id, state & ~HOGPD_OP_BUSY);
    }

    return (KE_MSG_CONSUMED);
}


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// Default State handlers definition
KE_MSG_HANDLER_TAB(hogpd){
    {HOGPD_ENABLE_REQ,  		(ke_msg_func_t)		hogpd_enable_req_handler},
    {HOGPD_REPORT_UPD_REQ, 	(ke_msg_func_t)		hogpd_report_upd_req_handler},
    {HOGPD_REPORT_CFM, 			(ke_msg_func_t)		hogpd_report_cfm_handler},
    {HOGPD_PROTO_MODE_CFM,	(ke_msg_func_t)		hogpd_proto_mode_cfm_handler},

};

void hogpd_task_init(struct ke_task_desc *task_desc)
{
    // Get the address of the environment
    struct hogpd_env_tag *hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);

    task_desc->msg_handler_tab      = hogpd_msg_handler_tab;
    task_desc->msg_cnt              = ARRAY_LEN(hogpd_msg_handler_tab);
    task_desc->state                = hogpd_env->state;
    task_desc->idx_max              = HOGPD_IDX_MAX;
}

// #endif /* #if (BLE_HID_DEVICE) */
/// @} HOGPDTASK
