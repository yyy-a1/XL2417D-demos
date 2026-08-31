/**
 ****************************************************************************************
 * @file gapc_cli.c
 *
 * @brief  GAP (and GATT) client features for robust caching, name read and other
 *         GAP info discovery, startup of EATT channel creation
 *
 * Copyright (C) RivieraWaves 2017-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"            // IP configuration
#if BLE_HOST_PRESENT
#if (BLE_CENTRAL || BLE_PERIPHERAL)
#if (BLE_GATT_CLI)
#include "gatt.h"                   // Native API
#include "gap.h"                    // HL defines
#include "gapc_int.h"               // GAPC internals
#include "gapc_msg.h"              // GAPC Message API
#include "gapc.h"                   // GAPC API

#include "gapm_msg.h"              // GAPM message API
#include "gapm.h"                   // GAPM utils

#include "../../inc/gatt_hl_api.h"  // to notify about service changed
#include "../../inc/l2cap_hl_api.h" // To enable usage of L2CAP COC


#include "co_endian.h"              // Endianess
#include "co_utils.h"               // Read/Write macros

#include <string.h>                 // For memset


/*
 * MACROS
 ****************************************************************************************
 */

/*
 * DEFINES
 ****************************************************************************************
 */

/// Client features enabling operation state
enum gapc_cli_feat_en_op_state
{
    /// Start client features enable operation
    GAPC_CLI_OP_START,
    /// Service discovery procedure of peer GATT
    GAPC_CLI_OP_SVC_DISC,
    /// Enable Supported client features
    GAPC_CLI_OP_EN_FEATURE,
    /// Enable Service changed indication
    GAPC_CLI_OP_EN_SVC_CHG_IND,
    /// Read Server supported features
    GAPC_CLI_OP_SRV_FEAT_READ,
    /// Read peer database hash value
    GAPC_CLI_OP_DB_HASH_READ,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Command used to:
///  - Read Database Hash
///  - Enable Robust database caching
///  - Register to service changed notification
///  - Enable usage of Enhanced Attribute
///  - Enable usage of Multiple Attribute Notification
typedef struct gapc_cli_feat_en_cmd_int
{
    /// GATT Request Type
    /// - GAPC_CLI_FEAT_EN Enable usage of supported client features
    uint8_t  operation;
    /// Command operation state
    uint8_t  state;
    /// Service change Client Char Configuration handle
    uint16_t svc_chg_ccc_hdl;
    /// Client Feature value handle
    uint16_t cli_feat_hdl;
    /// Database Hash value handle
    uint16_t db_hash_hdl;
    /// Server Supported Features value handle
    uint16_t srv_feat_hdl;
    /// Current  characteristic is service changed
    bool     svc_chg_char;
} gapc_cli_feat_en_cmd_int_t;


/*
 * LOCAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */
__STATIC void gapc_cli_discover_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status);
__STATIC void gapc_cli_read_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status);
__STATIC void gapc_cli_write_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status);
__STATIC void gapc_cli_svc_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint8_t disc_info, uint8_t nb_att, const gatt_svc_att_t* p_atts);
__STATIC void gapc_cli_att_val_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint16_t offset, co_buf_t* p_data);
__STATIC void gapc_cli_att_val_evt_cb(uint8_t conidx, uint8_t user_lid, uint16_t token, uint8_t evt_type, bool complete, uint16_t hdl, co_buf_t* p_data);
__STATIC void gapc_cli_svc_changed_cb(uint8_t conidx, uint8_t user_lid, bool out_of_sync, uint16_t start_hdl, uint16_t end_hdl);


__STATIC void gapc_cli_feat_en_op_continue(uint8_t conidx, uint8_t status);
/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

/// Client callback hander
__STATIC const gatt_cli_cb_t gapc_cli_cb =
{
    .cb_discover_cmp    = gapc_cli_discover_cmp_cb,
    .cb_read_cmp        = gapc_cli_read_cmp_cb,
    .cb_write_cmp       = gapc_cli_write_cmp_cb,
    .cb_att_val_get     = NULL,
    .cb_svc             = gapc_cli_svc_cb,
    .cb_svc_info        = NULL,
    .cb_inc_svc         = NULL,
    .cb_char            = NULL,
    .cb_desc            = NULL,
    .cb_att_val         = gapc_cli_att_val_cb,
    .cb_att_val_evt     = gapc_cli_att_val_evt_cb,
    
#if(MIN_STACK_MASTER)
    .cb_svc_changed     = gapc_cli_svc_changed_cb,
#endif    
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Ask GATT client to start a write request procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] dummy         dummy parameter returned when operation complete
 * @param[in] hdl           Attribute handle to modify
 * @param[in] length        Length of attribute value
 * @param[in] p_value       Pointer to attribute value
 *
 * @return Execution status (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC uint16_t gapc_cli_write(uint8_t conidx, uint16_t dummy, uint16_t hdl, uint16_t length, uint8_t* p_value)
{
    co_buf_t* p_data = NULL;
    uint16_t status;

    // allocate buffer that contains write value
    if(co_buf_alloc(&p_data, GATT_BUFFER_HEADER_LEN, length, GATT_BUFFER_TAIL_LEN) != CO_BUF_ERR_NO_ERROR)
    {
        status = ATT_ERR_INSUFF_RESOURCE;
    }
    else
    {
        // copy data into buffer
        co_buf_copy_data_from_mem(p_data, p_value, length);

        // ask for write execution
        status = gatt_cli_write(conidx, gapc_env.cli_user_lid, dummy, GATT_WRITE,  hdl, 0, p_data);
        co_buf_release(p_data);
    }
    return (status);
}

/**
 ****************************************************************************************
 * @brief This function is called when GATT client user discovery procedure is over.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] dummy         Dummy parameter provided by upper layer for command execution
 * @param[in] status        Status of the procedure (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void gapc_cli_discover_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // continue operation
    gapc_cli_feat_en_op_continue(conidx, status);
}

/**
 ****************************************************************************************
 * @brief This function is called when GATT client user read procedure is over.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] dummy         Dummy parameter provided by upper layer for command execution
 * @param[in] status        Status of the procedure (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void gapc_cli_read_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    if(dummy == GAPC_CLI_FEAT_EN)
    {
        // continue operation
        gapc_cli_feat_en_op_continue(conidx, status);
    }
    else if(dummy != GAPC_NO_OP)
    {
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);
    }
}

/**
 ****************************************************************************************
 * @brief This function is called when GATT client user write procedure is over.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] dummy         Dummy parameter provided by upper layer for command execution
 * @param[in] status        Status of the procedure (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void gapc_cli_write_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
     if(dummy == GAPC_CLI_FEAT_EN)
    {
        // continue operation
        gapc_cli_feat_en_op_continue(conidx, status);
    }
}

/**
 ****************************************************************************************
 * @brief This function is called when a full service has been found during a discovery procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] dummy         Dummy parameter provided by upper layer for command execution
 * @param[in] hdl           First handle value of following list
 * @param[in] disc_info     Discovery information (@see enum gatt_svc_disc_info)
 * @param[in] nb_att        Number of attributes
 * @param[in] p_atts        Pointer to attribute information present in a service
 ****************************************************************************************
 */
__STATIC void gapc_cli_svc_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint8_t disc_info,
                             uint8_t nb_att, const gatt_svc_att_t* p_atts)
{
    gapc_bond_t* p_bond = &(gapc_env.p_con[conidx]->bond);
    gapc_cli_feat_en_cmd_int_t* p_cmd =
            (gapc_cli_feat_en_cmd_int_t*) gapc_get_operation_ptr(conidx, GAPC_OP_LINK_INFO);

    // check if message should be ignored
    if((p_cmd != NULL) && (p_cmd->operation == GAPC_CLI_FEAT_EN))
    {
        uint8_t  cursor;
        uint16_t att_handle  = GATT_INVALID_HDL;

        // check all attributes
        for(cursor = 0 ; cursor < nb_att ; cursor++)
        {
            const gatt_svc_att_t* p_att = &(p_atts[cursor]);

            switch(p_att->att_type)
            {
                case GATT_ATT_PRIMARY_SVC:
                {
                    if(((disc_info == GATT_SVC_START) || (disc_info == GATT_SVC_CMPLT)) && (cursor == 0))
                    {
                        ASSERT_WARN(gatt_uuid16_comp(p_att->uuid, p_att->uuid_type, GATT_SVC_GENERIC_ATTRIBUTE),
                        conidx, co_read16p(p_att->uuid));

                        p_bond->gatt_start_hdl = p_att->info.svc.start_hdl;
                        p_bond->gatt_nb_att    = p_att->info.svc.end_hdl - p_att->info.svc.start_hdl;
                    }
                }
                break;
                case GATT_ATT_CHAR:
                {
                    p_cmd->svc_chg_char = false;
                    att_handle = p_att->info.charac.val_hdl;
                } break;
                case GATT_ATT_VAL:
                {

                    // service changed value
                    if(gatt_uuid16_comp(p_att->uuid, p_att->uuid_type, GATT_CHAR_SERVICE_CHANGED))
                    {
                        p_cmd->svc_chg_char = true;
                        p_bond->svc_chg_offset = att_handle - p_bond->gatt_start_hdl;
                    }
                    // Database Hash value
                    else if(gatt_uuid16_comp(p_att->uuid, p_att->uuid_type, GATT_CHAR_DB_HASH))
                    {
                        p_cmd->db_hash_hdl = att_handle;
                    }
                    // Client supported features
                    else if(gatt_uuid16_comp(p_att->uuid, p_att->uuid_type, GATT_CHAR_CLI_SUP_FEAT))
                    {
                        p_cmd->cli_feat_hdl = att_handle;
                    }
                    // Server supported features
                    else if(gatt_uuid16_comp(p_att->uuid, p_att->uuid_type, GATT_CHAR_SRV_SUP_FEAT))
                    {
                        p_cmd->srv_feat_hdl = att_handle;
                    }
                } break;
                case GATT_ATT_DESC:
                {
                    // Client Char Configuration of service changed value
                    if(p_cmd->svc_chg_char && gatt_uuid16_comp(p_att->uuid, p_att->uuid_type, GATT_DESC_CLIENT_CHAR_CFG))
                    {
                        p_cmd->svc_chg_ccc_hdl = hdl + cursor;
                    }
                } break;
                default: { /* Nothing to do */ } break;
            }
        }
    }
}


/**
 ****************************************************************************************
 * @brief Update the server supported features
 *
 * @param[in] conidx        Connection index
 * @param[in] svr_feat      read server supported features
 ****************************************************************************************
 */
__STATIC void gapc_cli_svr_feat_upd(uint8_t conidx, uint8_t svr_feat)
{
    gapc_bond_t* p_bond = &(gapc_env.p_con[conidx]->bond);
    p_bond->srv_feat    = svr_feat & GAPC_SRV_FEAT_SUPPORTED_MASK;
#if (BLE_EATT)
    if(GETB(p_bond->srv_feat, GAPC_SRV_EATT_SUPPORTED))
    {
        l2cap_coc_enhanced_nego_set(conidx, true);

        // if link already encrypted and automatic EATT establishment enable
        if(GETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_EATT) && gapc_is_sec_set(conidx, GAPC_LK_ENCRYPTED))
        {
            // Start establishment of EATT bearers
            gatt_bearer_eatt_estab(conidx);
        }
    }
#endif //(BLE_EATT)
}

/**
 ****************************************************************************************
 * @brief This function is called during a read procedure when attribute value is retrieved
 *        form peer device.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] dummy         Dummy parameter provided by upper layer for command execution
 * @param[in] hdl           Attribute handle
 * @param[in] offset        Data offset
 * @param[in] p_data        Pointer to buffer that contains attribute value starting from offset
 ****************************************************************************************
 */
__STATIC void gapc_cli_att_val_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint16_t offset,
                                 co_buf_t* p_data)
{
    bool send_value = true;

    // handle server feature information
    if(dummy == GAPC_CLI_FEAT_EN)
    {
        gapc_cli_feat_en_cmd_int_t* p_cmd =
                (gapc_cli_feat_en_cmd_int_t*) gapc_get_operation_ptr(conidx, GAPC_OP_LINK_INFO);

        if((p_cmd == NULL) && (p_cmd->operation != GAPC_CLI_FEAT_EN))
        {
            send_value = false;
        }
        else if (p_cmd->srv_feat_hdl == hdl)
        {
            gapc_cli_svr_feat_upd(conidx, co_buf_data(p_data)[0]);
            send_value = false;
        }
    }
    else if(dummy == GAPC_NO_OP)
    {
        gapc_cli_svr_feat_upd(conidx, co_buf_data(p_data)[0]);
        send_value = false;
    }
#if (MIN_STACK)
    if(send_value)
    {
        // Ask information procedure to handle received data
        gapc_info_send(conidx, dummy, hdl, co_buf_data_len(p_data), co_buf_data(p_data));
    }
#endif // (MIN_STACK)
}

/**
 ****************************************************************************************
 * @brief This function is called when a notification or an indication is received onto
 *        register handle range (@see gatt_cli_event_register).
 *
 *        @see gatt_cli_val_event_cfm must be called to confirm event reception.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] evt_type      Event type triggered (@see enum gatt_evt_type)
 * @param[in] complete      True if event value if complete value has been received
 *                          False if data received is equals to maximum attribute protocol value.
 *                          In such case GATT Client User should perform a read procedure.
 * @param[in] hdl           Attribute handle
 * @param[in] p_data        Pointer to buffer that contains attribute value
 ****************************************************************************************
 */
__STATIC void gapc_cli_att_val_evt_cb(uint8_t conidx, uint8_t user_lid, uint16_t token, uint8_t evt_type, bool complete,
                                     uint16_t hdl, co_buf_t* p_data)
{
    gapc_bond_t* p_bond = &(gapc_env.p_con[conidx]->bond);
    if(hdl == (p_bond->gatt_start_hdl + p_bond->svc_chg_offset))
    {
        if(co_buf_data_len(p_data) == (GATT_HANDLE_LEN * 2))
        {
            uint16_t start_hdl = co_btohs(co_read16p(&(co_buf_data(p_data)[0])));
            uint16_t end_hdl   = co_btohs(co_read16p(&(co_buf_data(p_data)[2])));
#if(MIN_STACK_MASTER)

            // inform gatt that service changed indication has been received
            gatt_cli_event_svc_chg(conidx, false, start_hdl, end_hdl);
#endif
        }
        // else ignore

        // confirm peer device about proper reception of indication
        gatt_cli_att_event_cfm(conidx, user_lid, token);
    }
}

/**
 ****************************************************************************************
 * @brief Event triggered when a service change has been received or if an attribute
 *        transaction triggers an out of sync error.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] out_of_sync   True if an out of sync error has been received
 * @param[in] start_hdl     Service start handle
 * @param[in] end_hdl       Service end handle
 ****************************************************************************************
 */
 
#if(MIN_STACK_MASTER)
__STATIC void gapc_cli_svc_changed_cb(uint8_t conidx, uint8_t user_lid, bool out_of_sync,
                                     uint16_t start_hdl, uint16_t end_hdl)
{
    // nothing to do
}
#endif
/**
 ****************************************************************************************
 * @brief Continue execution of Client features enable operation
 *
 * @param[in] conidx    Connection index
 * @param[in] state     Operation state
 * @param[in] status    Step status
 ****************************************************************************************
 */
__STATIC void gapc_cli_feat_en_op_continue(uint8_t conidx, uint8_t status)
{
    bool finished = false;

    gapc_bond_t* p_bond = &(gapc_env.p_con[conidx]->bond);
    gapc_cli_feat_en_cmd_int_t* p_cmd =
            (gapc_cli_feat_en_cmd_int_t*) gapc_get_operation_ptr(conidx, GAPC_OP_LINK_INFO);

    do
    {
        if((p_cmd == NULL) || (p_cmd->operation != GAPC_CLI_FEAT_EN))
        {
            break;
        }

        if(status != GAP_ERR_NO_ERROR)
        {
            finished = true;
            break;
        }

        switch(p_cmd->state)
        {
            case GAPC_CLI_OP_START:
            {
                // Start GATT Service discovery
                uint16_t gatt_svc_uuid = GATT_SVC_GENERIC_ATTRIBUTE;
                status = gatt_cli_discover_svc(conidx, gapc_env.cli_user_lid, gapm_token_id_get(),
                                               GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true,
                                               GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t*) &gatt_svc_uuid);

                if(status != GAP_ERR_NO_ERROR) { finished = true; }

                // update state
                p_cmd->state = GAPC_CLI_OP_SVC_DISC;
            } break;
            case GAPC_CLI_OP_SVC_DISC:
            {
                if(p_cmd->cli_feat_hdl != GATT_INVALID_HDL)
                {
                    // Ask for write execution
                    uint8_t cli_feat = GAPC_CLI_FEAT_SUPPORTED_MASK;
                    status = gapc_cli_write(conidx, GAPC_CLI_FEAT_EN, p_cmd->cli_feat_hdl, 1, &cli_feat);
                    if(status != GAP_ERR_NO_ERROR) { finished = true; }

                    // update state
                    p_cmd->state = GAPC_CLI_OP_EN_FEATURE;
                    break;
                }
            }
            // no break
            case GAPC_CLI_OP_EN_FEATURE:
            {
                // register service change indication
                if(p_bond->svc_chg_offset != 0)
                {
                    status = gatt_cli_event_register(conidx, gapc_env.cli_user_lid, p_bond->gatt_start_hdl,
                                                             p_bond->gatt_start_hdl + p_bond->gatt_nb_att);
                    if(status != GAP_ERR_NO_ERROR) { finished = true;  break; }
                }

                if(p_cmd->svc_chg_ccc_hdl != GATT_INVALID_HDL)
                {
                    // Ask for write execution
                    uint16_t cli_cfg = GATT_CCC_START_IND;
                    gapc_cli_write(conidx, GAPC_CLI_FEAT_EN, p_cmd->svc_chg_ccc_hdl, 2, (uint8_t*) &cli_cfg);
                    if(status != GAP_ERR_NO_ERROR) { finished = true; }

                    // update state
                    p_cmd->state = GAPC_CLI_OP_EN_SVC_CHG_IND;
                    break;
                }
            }
            // no break
            case GAPC_CLI_OP_EN_SVC_CHG_IND:
            {
                if(p_cmd->srv_feat_hdl != GATT_INVALID_HDL)
                {
                    // read server supported features
                    status = gatt_cli_read(conidx, gapc_env.cli_user_lid, GAPC_CLI_FEAT_EN,
                                                   p_cmd->srv_feat_hdl, 0, 0);
                    if(status != GAP_ERR_NO_ERROR) { finished = true; }

                    // update state
                    p_cmd->state = GAPC_CLI_OP_SRV_FEAT_READ;
                    break;
                }
            }
            // no break
            case GAPC_CLI_OP_SRV_FEAT_READ:
            {
                if(p_cmd->db_hash_hdl != GATT_INVALID_HDL)
                {
                    // read database hash value
                    status = gatt_cli_read(conidx, gapc_env.cli_user_lid, GAPC_CLI_FEAT_EN,
                                                   p_cmd->db_hash_hdl, 0, 0);
                    if(status != GAP_ERR_NO_ERROR) { finished = true; }

                    // update state
                    p_cmd->state = GAPC_CLI_OP_DB_HASH_READ;
                    break;
                }
            }
            // no break
            case GAPC_CLI_OP_DB_HASH_READ:
            {
                finished = true;
            } break;

            default: { /* Nothing to do */ } break;
        }
    } while(0);

    // check if operation is finished
    if(finished)
    {
        // Inform the application about the new configuration
        gapc_bond_info_send(conidx);

        // Operation is over inform application
        gapc_send_complete_evt(conidx, GAPC_OP_LINK_INFO, status);
    }
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t gapc_cli_setup(uint16_t att_cfg)
{
    uint16_t status;

    // register client user with a minimum MTU and with maximum priority
    status = gatt_user_cli_register(L2CAP_LE_MTU_MIN, 255, &gapc_cli_cb, &gapc_env.cli_user_lid);

    // setup automatic configuration
    SETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_MTU_EXCH_EN, !GETF(att_cfg, GAPM_ATT_CLI_DIS_AUTO_MTU_EXCH));
    SETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_FEAT_EN,     !GETF(att_cfg, GAPM_ATT_CLI_DIS_AUTO_FEAT_EN));
    SETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_EATT,        !GETF(att_cfg, GAPM_ATT_CLI_DIS_AUTO_EATT));

    return (status);
}


void gapc_cli_con_create(uint8_t conidx, bool bond_data_present, uint16_t gatt_start_hdl, uint16_t gatt_end_hdl,
                        uint16_t svc_chg_hdl, uint8_t srv_feat)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_bond_t* p_bond = &(p_con->bond);

    // start MTU exchange
    if(GETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_MTU_EXCH_EN))
    {
        gatt_cli_mtu_exch(conidx, gapc_env.cli_user_lid);
    }

    // If bond data present, prepare reception of GATT events.
    if(bond_data_present && (gatt_start_hdl != GATT_INVALID_HDL))
    {
        p_bond->gatt_start_hdl    = gatt_start_hdl;
        p_bond->gatt_nb_att       = gatt_end_hdl - gatt_start_hdl + 1;
        p_bond->svc_chg_offset    = svc_chg_hdl - gatt_start_hdl;
        p_bond->srv_feat          = srv_feat;

        // register service changed events
        gatt_cli_event_register(conidx, gapc_env.cli_user_lid, gatt_start_hdl, gatt_end_hdl);
    }
    else
    {
        p_bond->gatt_start_hdl    = 0;
        p_bond->gatt_nb_att       = 0;
        p_bond->svc_chg_offset    = 0;

        // start robust caching if supported (not needed if bond data present)
        if(GETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_FEAT_EN))
        {
            // Ask for robust cache database enable
            struct gapc_operation_cmd* p_cmd_int = KE_MSG_ALLOC(GAPC_CLI_FEAT_EN_CMD, TASK_BUILD(TASK_GAPC, conidx),
                                                                TASK_BUILD(TASK_GAPC, conidx), gapc_operation_cmd);

            if(p_cmd_int != NULL)
            {
                p_cmd_int->operation = GAPC_CLI_FEAT_EN;
                ke_msg_send(p_cmd_int);
            }
        }
        // read supported server feature
        else if (GETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_EATT))
        {
            uint16_t uuid16 = GATT_CHAR_SRV_SUP_FEAT;

            // request read server supported features
            gatt_cli_read_by_uuid(conidx, gapc_env.cli_user_lid, GAPC_NO_OP,
                                  GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t*) &uuid16);

        }
    }
}

uint16_t gapc_cli_info_get(uint8_t conidx, uint8_t operation)
{
    uint16_t status = GAP_ERR_NO_ERROR;
    uint16_t uuid16;

    // retrieve UUID to read
    switch(operation)
    {
        case GAPC_GET_PEER_NAME:            { uuid16 = GATT_CHAR_DEVICE_NAME;           } break;
        case GAPC_GET_PEER_APPEARANCE:      { uuid16 = GATT_CHAR_APPEARANCE;            } break;
        case GAPC_GET_PEER_SLV_PREF_PARAMS: { uuid16 = GATT_CHAR_PERIPH_PREF_CON_PARAM; } break;
        case GAPC_GET_ADDR_RESOL_SUPP:      { uuid16 = GATT_CHAR_CTL_ADDR_RESOL_SUPP;   } break;
        case GAPC_GET_RSLV_PRIV_ADDR_ONLY:  { uuid16 = GATT_CHAR_RSLV_PRIV_ADDR_ONLY;   } break;
        case GAPC_GET_PEER_DB_HASH:         { uuid16 = GATT_CHAR_DB_HASH;               } break;
        default:                            { status = GAP_ERR_INVALID_PARAM;           } break;
    }

    if(status == GAP_ERR_NO_ERROR)
    {
        // request read request
        status = gatt_cli_read_by_uuid(conidx, gapc_env.cli_user_lid, operation,
                                               GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t*) &uuid16);
    }

    return (status);
}

void gapc_cli_link_encrypted(uint8_t conidx)
{
    #if (BLE_EATT)
    gapc_con_t*  p_con  = gapc_env.p_con[conidx];
    gapc_bond_t* p_bond = &(p_con->bond);

    // if peer accepts enhanced attribute
    if(GETB(gapc_env.cfg_flags, GAPC_CLI_AUTO_EATT) && GETB(p_bond->srv_feat, GAPC_SRV_EATT_SUPPORTED))
    {
        // Start establishment of EATT bearers
        gatt_bearer_eatt_estab(conidx);
    }
    #endif //BLE_EATT
}


/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Enable robust caching onto peer device
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GATT).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
int gapc_cli_feat_en_cmd_handler(ke_msg_id_t const msgid, struct gapc_operation_cmd *p_cmd,
                                 ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // list of handler supported operations
    enum gapc_operation supp_ops[] = { GAPC_CLI_FEAT_EN, GAPC_NO_OP};
    // Current connection index
    uint8_t conidx = KE_IDX_GET(dest_id);
    // check if operation can be executed
    int msg_status = gapc_process_op(conidx, GAPC_OP_LINK_INFO, p_cmd, supp_ops);

    // Operation can be handled
    if(msg_status == KE_MSG_NO_FREE)
    {
        gapc_bond_t* p_bond = &(gapc_env.p_con[conidx]->bond);

        // Create a copy of the command with more parameters
        gapc_cli_feat_en_cmd_int_t* p_cmd_int = KE_MSG_ALLOC(GAPC_CLI_FEAT_EN_CMD, dest_id, src_id,
                                                             gapc_cli_feat_en_cmd_int);
        p_cmd_int->operation       = GAPC_CLI_FEAT_EN;
        p_cmd_int->state           = GAPC_CLI_OP_START;
        p_cmd_int->svc_chg_ccc_hdl = GATT_INVALID_HDL;
        p_cmd_int->cli_feat_hdl    = GATT_INVALID_HDL;
        p_cmd_int->db_hash_hdl     = GATT_INVALID_HDL;
        p_cmd_int->srv_feat_hdl    = GATT_INVALID_HDL;

        // remove old command and replace with internal one
        ke_msg_free(ke_param2msg(p_cmd));
        gapc_set_operation_ptr(conidx, GAPC_OP_LINK_INFO, p_cmd_int);

        // clean-up connection information
        p_bond->gatt_start_hdl     = GATT_INVALID_HDL;
        p_bond->gatt_nb_att        = 0;
        p_bond->svc_chg_offset     = 0;

        // start feature enable execution
        gapc_cli_feat_en_op_continue(conidx, GAP_ERR_NO_ERROR);
    }

    return (msg_status);
}
#endif // (BLE_GATT_CLI)
#endif // (BLE_CENTRAL || BLE_PERIPHERAL)
#endif //BLE_HOST_PRESENT

/// @} GATT

