/**
 ****************************************************************************************
 *
 * @file gapc.c
 *
 * @brief Generic Access Profile Controller Implementation.
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @addtogroup GAPC Generic Access Profile Controller
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"

#if BLE_HOST_PRESENT
#if (BLE_CENTRAL || BLE_PERIPHERAL)
#include "rwip.h"
#include "gapc_int.h"
#include "l2cap.h"
#include "gapm.h"
#include "ke_mem.h"
#include "ke_timer.h"
#include "co_math.h"
#include "co_utils.h"
#include <string.h>
#include "gatt.h"

#include "l2cap.h"
#include "../../inc/l2cap_hl_api.h"
#include "../../inc/gatt_hl_api.h"

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */



/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * MACROS
 ****************************************************************************************
 */


/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

gapc_env_t KE_HEAP1 gapc_env;


/// GAP Controller task descriptor
extern const struct ke_task_desc TASK_DESC_GAPC;


/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Cleanup GAP controller resources for connection
 *
 * @param[in] conidx connection record index
 *
 ****************************************************************************************
 */
 __STATIC void gapc_cleanup(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // clean-up task?
    if(p_con != NULL)
    {
        ke_state_t state = ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx));
        uint8_t i;

        for(i = 0 ; i < GAPC_OP_MAX ; i++)
        {
            if(state != GAPC_DISC_BUSY)
            {
                // free operation if exist
                gapc_operation_cleanup(conidx, i);
            }
            else if(p_con->operation[i] != NULL)
            {
                // send connection lost error
                gapc_send_complete_evt(conidx, i, GAP_ERR_DISCONNECTED);
            }
        }

        ke_free(p_con);
        gapc_env.p_con[conidx] = NULL;
    }

    // set Free state
    ke_state_set(KE_BUILD_ID(TASK_GAPC, conidx), GAPC_FREE);
}


/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */
 void gapc_init(uint8_t init_type)
{
    // Index
    uint8_t conidx;

    switch (init_type)
    {
        case RWIP_INIT:
        {
            // Create GAP Controller task
            ke_task_create(TASK_GAPC, &TASK_DESC_GAPC);

            for (conidx = 0; conidx < GAPC_IDX_MAX; conidx++)
            {
                // set Free state
                ke_state_set(KE_BUILD_ID(TASK_GAPC, conidx), GAPC_FREE);
            }
        } break;

        case RWIP_RST:
        {
            ASSERT_WARN(BLE_GAPC_HEAP_ENV_SIZE == (sizeof(gapc_con_t) + KE_HEAP_MEM_RESERVED),
                        BLE_GAPC_HEAP_ENV_SIZE, sizeof(gapc_con_t));

            // Initialize GAP controllers
            for (conidx = 0; conidx < GAPC_IDX_MAX; conidx++)
            {
                // clean environment variables
                gapc_cleanup(conidx);
            }
        }
        // no break;

        case RWIP_1ST_RST:
        {
            // Initialize GAP controllers environment variable
            memset(&gapc_env, 0, sizeof(gapc_env));
        } break;

        default:  { /* Do nothing */ } break;
    }

    // Initialize GAPC Simple Timer and Defer
    gapc_sdt_init(init_type);
}

 uint8_t gapc_avail_conidx_find(void)
{
    uint8_t conidx;

    // Find first available connection index
    for (conidx = 0; conidx < GAPC_IDX_MAX; conidx++)
    {
        // find first task index within free state.
        if(ke_state_get(KE_BUILD_ID(TASK_GAPC, conidx)) == GAPC_FREE)
        {
            break;
        }
    }

    // No free slot found
    if(conidx == GAPC_IDX_MAX)
    {
        // error, return wrong connection index.
        conidx = GAP_INVALID_CONIDX;
    }

    return (conidx);
}


 void gapc_con_create(uint8_t conidx, struct hci_le_enh_con_cmp_evt const *con_params,
                     ke_task_id_t requester, gap_addr_t* laddr, uint8_t laddr_type)
{
    gapc_con_t* p_con;
    // Check if RPA is provided, otherwise use public identity
    uint8_t empty_addr[BD_ADDR_LEN] = {0,0,0,0,0,0};

    // allocate environment variable for current GAP controller.
    p_con = (gapc_con_t*) ke_malloc(sizeof(gapc_con_t), KE_MEM_ENV);
    // clear environment data.
    memset(p_con, 0, sizeof(gapc_con_t));
    gapc_env.p_con[conidx] = p_con;

    // Set the default value of the Repeated Attempt timer
    p_con->smp.rep_att_timer_val = GAPC_SMP_REP_ATTEMPTS_TIMER_DEF_VAL_MS;

    // Set the default value of device features
    memset(p_con->peer_features, 0, GAP_LE_FEATS_LEN);
    p_con->peer_features[0] = CO_BIT(GAP_LE_FEAT_ENC)
                            | CO_BIT(GAP_LE_FEAT_CON_PARAM_REQ_PROC)
                            | CO_BIT(GAP_LE_FEAT_EXT_REJ_IND)
                            | CO_BIT(GAP_LE_FEAT_SLAVE_INIT_FEAT_EXCHG)
                            | CO_BIT(GAP_LE_FEAT_PING);

    // set specific connection parameters
    p_con->conhdl = con_params->conhdl;

    SETB(p_con->fields, GAPC_ROLE, con_params->role);

    if (memcmp(&(con_params->peer_rslv_priv_addr), empty_addr, sizeof(gap_addr_t)))
    {
        // keep peer address information
        memcpy(&(p_con->src[GAPC_SMP_INFO_PEER].addr), &(con_params->peer_rslv_priv_addr), sizeof(gap_addr_t));
        // Save address type for peer
        p_con->src[GAPC_SMP_INFO_PEER].addr_type = ADDR_RAND;
    }
    else
    {
        // keep peer address information
        memcpy(&(p_con->src[GAPC_SMP_INFO_PEER].addr), &(con_params->peer_addr), sizeof(gap_addr_t));

        // Save address type for peer
        p_con->src[GAPC_SMP_INFO_PEER].addr_type = con_params->peer_addr_type;
    }


    if (memcmp(&(con_params->loc_rslv_priv_addr), empty_addr, sizeof(gap_addr_t)))
    {
        // keep local address information used to create the link
        memcpy(&(p_con->src[GAPC_SMP_INFO_LOCAL].addr), &(con_params->loc_rslv_priv_addr), sizeof(gap_addr_t));
        // Save address type for local
        p_con->src[GAPC_SMP_INFO_LOCAL].addr_type = ADDR_RAND;

        SETB(p_con->fields, GAPC_LOCAL_RPA, true); // local address is an RPA generated by controller
    }
    else
    {
        // keep local address information used to create the link
        memcpy(&(p_con->src[GAPC_SMP_INFO_LOCAL].addr), laddr,
                sizeof(gap_addr_t));
        // Save address type for local
        p_con->src[GAPC_SMP_INFO_LOCAL].addr_type = laddr_type;
    }

    p_con->disc_requester = TASK_NONE;
    p_con->dest_task_id = requester;

    #if (BLE_HOST_SUPPORT_SMP)
    // Prepare SMP for connection
    gapc_smp_create(conidx);
    #endif

    // set device into a ready state
    ke_state_set(KE_BUILD_ID(TASK_GAPC, conidx), GAPC_READY);

    if(requester != TASK_GAPM)
    {
        // Send connection indication message to task that requests connection.
        struct gapc_connection_req_ind * connection_ind = KE_MSG_ALLOC(GAPC_CONNECTION_REQ_IND,
                requester, KE_BUILD_ID(TASK_GAPC, conidx), gapc_connection_req_ind);

        // fill parameters
        connection_ind->conhdl         = con_params->conhdl;
        connection_ind->peer_addr_type = (con_params->peer_addr_type & ADDR_MASK);
        memcpy(&(connection_ind->peer_addr), &(con_params->peer_addr), sizeof(gap_addr_t));
        connection_ind->con_interval   = con_params->con_interval;
        connection_ind->con_latency    = con_params->con_latency;
        connection_ind->sup_to         = con_params->sup_to;
        connection_ind->clk_accuracy   = con_params->clk_accuracy;
        connection_ind->role           = con_params->role;

        // send indication
        ke_msg_send(connection_ind);
    }
    else
    {
        // Not paired because no bonding data available.
        gapc_sec_lvl_set(conidx, false, GAP_PAIRING_NO_BOND, false);
        // Enable RX Flow
        l2cap_rx_ctrl(conidx, true);
#if (OPEN_GAP_SERVER)
        // Inform GAP / GATT service that connection starts
        gapc_svc_con_create(conidx, false, 0, 0);
#endif // (OPEN_GAP_SERVER)
    }

    // provides connection information for EATT L2CAP collision mitigation
    gatt_con_info_set(conidx, con_params->con_interval, con_params->con_latency);
}

/**
 ****************************************************************************************
 * @brief Handles reception of connection information retrieve from a precedent connection.
 * It mainly contains some bond data.
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_APP).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 *
 ****************************************************************************************
 */
 int gapc_connection_cfm_handler(ke_msg_id_t const msgid, struct gapc_connection_cfm *p_cfm,
                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Current process state
    uint8_t state = ke_state_get(dest_id);

    // Operation can be handled
    if(state != GAPC_FREE)
    {
        uint8_t conidx = KE_IDX_GET(dest_id);
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        bool bond_data_present = GETB(p_cfm->pairing_lvl, GAP_PAIRING_BOND_PRESENT);

        // check if connection contains bonding data.
        if(bond_data_present)
        {
            // ***** fill bonded data. ***** //
            // Pairing level
            gapc_sec_lvl_set(conidx, false, p_cfm->pairing_lvl, p_cfm->ltk_present);

            // Sign counters.
            p_con->bond.sign_counter[GAPC_SMP_INFO_LOCAL] = p_cfm->lsign_counter;
            p_con->bond.sign_counter[GAPC_SMP_INFO_PEER]  = p_cfm->rsign_counter;

            // CSRKs values
            memcpy(&(p_con->bond.csrk[GAPC_SMP_INFO_LOCAL]), &(p_cfm->lcsrk), sizeof(struct gap_sec_key));
            memcpy(&(p_con->bond.csrk[GAPC_SMP_INFO_PEER]),  &(p_cfm->rcsrk), sizeof(struct gap_sec_key));
        }
        // no bond data present, nothing to restore.
        else
        {
            // Not paired because no bonding data available.
            gapc_sec_lvl_set(conidx, false, GAP_PAIRING_NO_BOND, false);
        }

        // Enable RX Flow
        l2cap_rx_ctrl(conidx, true);

        #if (BLE_GATT_CLI)
        // Inform GAP / GATT client that connection starts
        gapc_cli_con_create(conidx, bond_data_present, p_cfm->gatt_start_hdl, p_cfm->gatt_end_hdl, p_cfm->svc_chg_hdl,
                            p_cfm->srv_feat);
        #endif // (BLE_GATT_CLI)
#if (OPEN_GAP_SERVER)
        // Inform GAP / GATT service that connection starts
        gapc_svc_con_create(conidx, bond_data_present, p_cfm->cli_info, p_cfm->cli_feat);
#endif // (OPEN_GAP_SERVER)
    }

    return (KE_MSG_CONSUMED);
}


 void gapc_con_cleanup(uint8_t conidx)
{
    // Check connection index before doing anything.
    if(conidx != GAP_INVALID_CONIDX)
    {
        // Remove task instance linked to connection index
        gapc_cleanup(conidx);
    }
}


 uint8_t gapc_get_conidx(uint16_t conhdl)
{
    uint8_t conidx = 0;

    // Find first available connection index
    for (conidx = 0; conidx < GAPC_IDX_MAX; conidx++)
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        // find first task index within free state.
        if((p_con != NULL)  && (p_con->conhdl == conhdl))
        {
            break;
        }
    }

    // Nothing found
    if(conidx == GAPC_IDX_MAX)
    {
        // error, return wrong connection index.
        conidx = GAP_INVALID_CONIDX;
    }

    return conidx;
}

 uint16_t gapc_get_conhdl(uint8_t conidx)
{
    uint16_t conhdl = GAP_INVALID_CONHDL;

    // check if environment variable exist
    if((conidx < GAPC_IDX_MAX) && (gapc_env.p_con[conidx] != NULL))
    {
        conhdl = gapc_env.p_con[conidx]->conhdl;
    }

    return conhdl;
}

 uint8_t gapc_get_role(uint8_t conidx)
{
    uint8_t ret =  ROLE_MASTER;

    // Index should not be invalid; this is just for protection
    if((conidx != GAP_INVALID_CONIDX) && (gapc_env.p_con[conidx] != NULL))
    {
        ret = GETB(gapc_env.p_con[conidx]->fields, GAPC_ROLE);
    }

    return ret;
}

 void gapc_set_local_addr(uint8_t conidx, uint8_t *p_addr)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    // Keep local address information used to create the link
    memcpy(&(p_con->src[GAPC_SMP_INFO_LOCAL].addr), p_addr, GAP_BD_ADDR_LEN);
    // Save address type for local
    p_con->src[GAPC_SMP_INFO_LOCAL].addr_type = ADDR_RAND;
}

 bool gapc_is_local_addr_rpa(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];

    return GETB(p_con->fields, GAPC_LOCAL_RPA);
}

 struct gap_bdaddr* gapc_get_bdaddr(uint8_t conidx, uint8_t src)
{
    struct gap_bdaddr* addr = NULL;

    // index should not be invalid; this is just for protection
    if((conidx != GAP_INVALID_CONIDX) && (src < GAPC_SMP_INFO_MAX) && (gapc_env.p_con[conidx] != NULL))
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        addr = &(p_con->src[src]);
    }

    return addr;
}

 struct gap_bdaddr* gapc_peer_bdaddr_get(uint8_t conidx)
{
    return (gapc_get_bdaddr(conidx, GAPC_SMP_INFO_PEER));
}

 ke_task_id_t gapc_get_dest_task(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    return (p_con->dest_task_id);
}

 bool gapc_is_sec_set(uint8_t conidx, uint8_t sec_req)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    bool ret = false;

    switch(sec_req)
    {
        // Link is bonded
        case GAPC_LK_BONDED:
        {
            ret = GETB(p_con->fields, GAPC_BONDED);
        }
        break;
        // Link is encrypted
        case GAPC_LK_ENCRYPTED:
        {
            ret = GETB(p_con->fields, GAPC_ENCRYPTED);
        }
        break;

        // Link LTK has been exchanged during pairing
        case GAPC_LK_LTK_PRESENT:
        {
            ret = GETB(p_con->fields, GAPC_LTK_PRESENT);
        }
        break;
        default: /* Nothing to do */ break;
    }

    return ret;
}

 uint8_t gapc_lk_sec_lvl_get(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    return (GETF(p_con->fields, GAPC_SEC_LVL));
}

 uint8_t gapc_enc_keysize_get(uint8_t conidx)
{
    uint8_t key_size = 0;

    // index should not be invalid; this is just for protection
    if((conidx != GAP_INVALID_CONIDX) && (gapc_env.p_con[conidx] != NULL))
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        key_size = p_con->smp.key_size;
    }

    return key_size;
}

 void gapc_sec_lvl_set(uint8_t conidx, bool link_encrypted, uint8_t pairing_lvl, bool ltk_present)
{
    // index should not be invalid; this is just for protection
    if((conidx < GAPC_IDX_MAX) && (gapc_env.p_con[conidx] != NULL))
    {
        gapc_con_t* p_con = gapc_env.p_con[conidx];
        uint8_t sec_lvl;
        SETB(p_con->fields, GAPC_BONDED,      GETB(pairing_lvl, GAP_PAIRING_BOND_PRESENT));
        SETB(p_con->fields, GAPC_LTK_PRESENT, ltk_present);

        // clear bond field to aunly get pairing level achieved
        SETB(pairing_lvl, GAP_PAIRING_BOND_PRESENT, false);

        switch(pairing_lvl)
        {
            // Secure connection pairing achieved
            case GAP_PAIRING_SECURE_CON: { sec_lvl = GAP_SEC_SECURE_CON; } break;
            // Authenticated pairing achieved
            case GAP_PAIRING_AUTH:       { sec_lvl = GAP_SEC_AUTH;       } break;
            default:
            {
                // unauthenticated pairing if bond data present or link encrypted
                sec_lvl = (GETB(p_con->fields, GAPC_BONDED) || ltk_present || link_encrypted)
                        ? GAP_SEC_UNAUTH
                        : GAP_SEC_NOT_ENC;
            } break;
        }


        SETF(p_con->fields, GAPC_SEC_LVL, sec_lvl);
    }
}

 uint8_t gapc_pairing_lvl_get(uint8_t conidx)
{
    uint8_t auth = GAP_PAIRING_NO_BOND;
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    bool bonded = GETB(p_con->fields, GAPC_BONDED);

    switch(GETF(p_con->fields, GAPC_SEC_LVL))
    {
        case GAP_SEC_UNAUTH:     { auth = (bonded ? GAP_PAIRING_BOND_UNAUTH     : GAP_PAIRING_UNAUTH);          } break;
        case GAP_SEC_AUTH:       { auth = (bonded ? GAP_PAIRING_BOND_AUTH       : GAP_PAIRING_BOND_AUTH);       } break;
        case GAP_SEC_SECURE_CON: { auth = (bonded ? GAP_PAIRING_BOND_SECURE_CON : GAP_PAIRING_BOND_SECURE_CON); } break;
        default:                 { /* Nothing to do */                                                          } break;
    }

    return auth;
}


 void gapc_bond_info_send(uint8_t conidx)
{
    gapc_con_t* p_con = gapc_env.p_con[conidx];
    gapc_bond_t* p_bond = &(p_con->bond);

    // used when pairing is done to automatically trigger first BOND Data update to Upper layer application
    SETB(p_con->fields, GAPC_BOND_DATA_UPDATED, true);

    // trigger bond info only if devices are bonded
    if(GETB(p_con->fields, GAPC_BONDED) || GETB(gapc_env.cfg_flags, GAPC_DBG_BOND_INFO_TRIGGER))
    {
        // Inform the HL that GAP bond data has been updated
        struct gapc_bond_data_update_ind *p_bond_ind = KE_MSG_ALLOC(GAPC_BOND_DATA_UPDATE_IND, gapc_get_dest_task(conidx),
                                                                    KE_BUILD_ID(TASK_GAPC, conidx), gapc_bond_data_update_ind);
        if(p_bond_ind != NULL)
        {
            // retrieve client information
            #if (BLE_GATT_CLI)
            p_bond_ind->gatt_start_hdl    = p_bond->gatt_start_hdl;
            p_bond_ind->gatt_end_hdl      = p_bond->gatt_start_hdl + p_bond->gatt_nb_att;
            p_bond_ind->svc_chg_hdl       = (p_bond->svc_chg_offset == 0)
                                          ? GATT_INVALID_HDL
                                          : (p_bond->gatt_start_hdl + p_bond->svc_chg_offset);
            p_bond_ind->srv_feat          = p_bond->srv_feat;
            #else // !(BLE_GATT_CLI)
            p_bond_ind->gatt_start_hdl    = GATT_INVALID_HDL;
            p_bond_ind->gatt_end_hdl      = GATT_INVALID_HDL;
            p_bond_ind->svc_chg_hdl       = GATT_INVALID_HDL;
            p_bond_ind->srv_feat          = 0;
            #endif // (BLE_GATT_CLI)

            // Update the signCounter value in the GAP
            p_bond_ind->local_sign_counter= p_bond->sign_counter[GAPC_SMP_INFO_LOCAL];
            p_bond_ind->peer_sign_counter = p_bond->sign_counter[GAPC_SMP_INFO_PEER];
#if (OPEN_GAP_SERVER)
            // retrieve service information
            p_bond_ind->cli_feat          = p_bond->cli_feat;
            gapc_svc_bond_data_get(conidx, &(p_bond_ind->cli_info));
#endif // (OPEN_GAP_SERVER)
            ke_msg_send(p_bond_ind);
        }
    }
}

 void gapc_att_bearer_error_send(uint8_t conidx)
{
    ke_msg_send_basic(GAPC_NO_MORE_ATT_BEARER_ERROR_IND, gapc_get_dest_task(conidx), KE_BUILD_ID(TASK_GAPC, conidx));
}

#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC
