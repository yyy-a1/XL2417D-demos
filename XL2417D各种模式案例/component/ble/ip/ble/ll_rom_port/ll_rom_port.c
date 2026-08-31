#include "rwip_config.h"    // stack configuration

#include <string.h>
#include "co_utils.h"
#include "co_bt.h"          // BLE standard definitions

#include "lld.h"            // link layer driver definitions
#include "llc.h"            // link layer controller definitions
#include "llc_int.h"        // link layer controller internal definitions
#include "llm.h"            // link layer manager definitions

#include "hci.h"            // host controller interface
#include "rwip.h"
#include "rom_port.h"
#include "ecc_p256.h"
#include "co_buf.h"

uint32_t * ble_em;

/// Format of a HCI command handler function
typedef int (*llc_hci_cmd_hdl_func_t)(uint8_t link_id, void const *param, uint16_t opcode);

/// Element of a HCI command handler table.
struct llc_hci_cmd_handler
{
    /// Command opcode
    uint16_t opcode;
    /// Pointer to the handler function for HCI command.
    llc_hci_cmd_hdl_func_t func;
};


// Heap header size is 12 bytes
#define RWIP_HEAP_HEADER             (12 / sizeof(uint32_t))
// ceil(len/sizeof(uint32_t)) + RWIP_HEAP_HEADER
#define RWIP_CALC_HEAP_LEN(len)      ((((len) + (sizeof(uint32_t) - 1)) / sizeof(uint32_t)) + RWIP_HEAP_HEADER)
// compute size of the heap block in bytes
#define RWIP_CALC_HEAP_LEN_IN_BYTES(len)  (RWIP_CALC_HEAP_LEN(len) * sizeof(uint32_t))

/// Heap definitions - use uint32 to ensure that memory blocks are 32bits aligned.
/// Memory allocated for environment variables
// #if (BLE_CENTRAL)
// uint32_t rwip_heap_env[RWIP_CALC_HEAP_LEN(RWIP_HEAP_ENV_SIZE)];
// uint32_t  rwip_heap_db[RWIP_CALC_HEAP_LEN(RWIP_HEAP_DB_SIZE)];
// #else
// uint32_t KE_HEAP1 rwip_heap_env[RWIP_CALC_HEAP_LEN(RWIP_HEAP_ENV_SIZE)];
// uint32_t KE_HEAP1 rwip_heap_db[RWIP_CALC_HEAP_LEN(RWIP_HEAP_DB_SIZE)];
// #endif // (BLE_CENTRAL)

//    ke_mem_init(KE_MEM_ENV,           (uint8_t*)rwip_heap_env,     3*1024);


// #if (BLE_CENTRAL)
// uint32_t  rwip_heap_msg[RWIP_CALC_HEAP_LEN(RWIP_HEAP_MSG_SIZE)];
// #else
// /// Big Buffer Pool
// uint32_t   rwip_heap_msg[RWIP_CALC_HEAP_LEN(RWIP_HEAP_MSG_SIZE)];
// #endif // (BLE_CENTRAL)
/// Non Retention memory block
// uint32_t KE_HEAP1 rwip_heap_env[3*1024/4];
// uint32_t KE_HEAP1  rwip_heap_db[0];
// uint32_t KE_HEAP1  rwip_heap_msg[0];
// uint32_t KE_HEAP1  rwip_heap_non_ret[0];


#if(CO_BUF_PRESENT)

// #if (BLE_CENTRAL)
/// Big Buffer Pool
uint32_t KE_HEAP1 rwip_buf_pool_big[(CO_BUF_BIG_POOL_SIZE >> 2)];
/// Small Buffer Pool
uint32_t KE_HEAP1 rwip_buf_pool_small[(CO_BUF_SMALL_POOL_SIZE >> 2)];
// #else
// /// Big Buffer Pool
// uint32_t  KE_HEAP1 rwip_buf_pool_big[(CO_BUF_BIG_POOL_SIZE >> 2)];
// /// Small Buffer Pool
// uint32_t  KE_HEAP1 rwip_buf_pool_small[(CO_BUF_SMALL_POOL_SIZE >> 2)];
// #endif // (BLE_CENTRAL)

#endif // (CO_BUF_PRESENT)

// Handler in llc_ver_exch.c
extern int hci_rd_rem_ver_info_cmd_handler(uint8_t link_id, struct hci_rd_rem_ver_info_cmd const *param, uint16_t opcode);

// Handler in llc_feats_exch.c
extern int hci_le_rd_rem_feats_cmd_handler(uint8_t link_id, struct hci_le_rd_rem_feats_cmd const *param, uint16_t opcode);

// Handler in llc_disconnect.c
extern int hci_disconnect_cmd_handler(uint8_t link_id, struct hci_disconnect_cmd const *param, uint16_t opcode);

// Handlers in llc_encrypt.c
extern int hci_le_en_enc_cmd_handler(uint8_t link_id, struct hci_le_en_enc_cmd const *param, uint16_t opcode);
extern int hci_le_ltk_req_reply_cmd_handler(uint8_t link_id, struct hci_le_ltk_req_reply_cmd const *param, uint16_t opcode);
extern int hci_le_ltk_req_neg_reply_cmd_handler(uint8_t link_id, struct hci_le_ltk_req_neg_reply_cmd const *param, uint16_t opcode);

// Handlers in llc_le_ping.c
extern int hci_rd_auth_payl_to_cmd_handler(uint8_t link_id, struct hci_rd_auth_payl_to_cmd const *param, uint16_t opcode);
extern int hci_wr_auth_payl_to_cmd_handler(uint8_t link_id, struct hci_wr_auth_payl_to_cmd const *param, uint16_t opcode);

// Handlers in llc_con_upd.c
extern int hci_le_con_upd_cmd_handler(uint8_t link_id, struct hci_le_con_update_cmd const *param, uint16_t opcode);
extern int hci_le_rem_con_param_req_reply_cmd_handler(uint8_t link_id, struct hci_le_rem_con_param_req_reply_cmd const *param, uint16_t opcode);
extern int hci_le_rem_con_param_req_neg_reply_cmd_handler(uint8_t link_id, struct hci_le_rem_con_param_req_neg_reply_cmd const *param, uint16_t opcode);

// Handlers in llc_ch_map_upd.c
extern int hci_le_rd_chnl_map_cmd_handler(uint8_t link_id, struct hci_basic_conhdl_cmd const *param, uint16_t opcode);

// Handlers in llc_phy_upd.c
extern int hci_le_set_phy_cmd_handler(uint8_t link_id, struct hci_le_set_phy_cmd const *param, uint16_t opcode);
extern int hci_le_rd_phy_cmd_handler(uint8_t link_id, struct hci_le_rd_phy_cmd const *param, uint16_t opcode);

// Handlers in llc_dl_upd.c
extern int hci_le_set_data_len_cmd_handler(uint8_t link_id, struct hci_le_set_data_len_cmd const *param, uint16_t opcode);
extern int hci_vs_set_max_rx_size_and_time_cmd_handler(uint8_t link_id, struct hci_vs_set_max_rx_size_and_time_cmd const *param, uint16_t opcode);

// Handlers in llc_cte.c
#if BLE_CON_CTE_REQ
extern int hci_le_set_con_cte_rx_param_cmd_handler(uint8_t link_id, struct hci_le_set_con_cte_rx_param_cmd const *param, uint16_t opcode);
extern int hci_le_con_cte_req_en_cmd_handler(uint8_t link_id, struct hci_le_con_cte_req_en_cmd const *param, uint16_t opcode);
#endif // BLE_CON_CTE_REQ
#if BLE_CON_CTE_RSP
extern int hci_le_set_con_cte_tx_param_cmd_handler(uint8_t link_id, struct hci_le_set_con_cte_tx_param_cmd const *param, uint16_t opcode);
extern int hci_le_con_cte_rsp_en_cmd_handler(uint8_t link_id, struct hci_le_con_cte_rsp_en_cmd const *param, uint16_t opcode);
#endif // BLE_CON_CTE_RSP

// Handlers in llc_past.c
extern int hci_le_per_adv_sync_transf_cmd_handler(uint8_t link_id, struct hci_le_per_adv_sync_transf_cmd const *param, uint16_t opcode);
extern int hci_le_per_adv_set_info_transf_cmd_handler(uint8_t link_id, struct hci_le_per_adv_set_info_transf_cmd const *param, uint16_t opcode);
extern int hci_le_set_per_adv_sync_transf_param_cmd_handler(uint8_t link_id, struct hci_le_set_per_adv_sync_transf_param_cmd const *param, uint16_t opcode);

extern int hci_le_req_peer_sca_cmd_handler(uint8_t link_id, struct hci_le_req_peer_sca_cmd const *param, uint16_t opcode);

// Handlers in llc_pwr.c
// extern int hci_rd_tx_pwr_lvl_cmd_handler(uint8_t link_id, struct hci_rd_tx_pwr_lvl_cmd const *param, uint16_t opcode);
extern int hci_rd_rssi_cmd_handler(uint8_t link_id, struct hci_basic_conhdl_cmd const *param, uint16_t opcode);
#if BLE_PWR_CTRL
extern int hci_le_enh_rd_tx_pwr_lvl_cmd_handler(uint8_t link_id, struct hci_le_enh_rd_tx_pwr_lvl_cmd const *param, uint16_t opcode);
extern int hci_le_rd_remote_tx_pwr_lvl_cmd_handler(uint8_t link_id, struct hci_le_rd_remote_tx_pwr_lvl_cmd const *param, uint16_t opcode);
extern int hci_le_set_path_loss_rep_param_cmd_handler(uint8_t link_id, struct hci_le_set_path_loss_rep_param_cmd const *param, uint16_t opcode);
extern int hci_le_set_path_loss_rep_en_cmd_handler(uint8_t link_id, struct hci_le_set_path_loss_rep_en_cmd const *param, uint16_t opcode);
extern int hci_le_set_tx_power_rep_en_cmd_handler(uint8_t link_id, struct hci_le_set_tx_power_rep_en_cmd const *param, uint16_t opcode);
#endif // BLE_PWR_CTRL

#if (RW_DEBUG)
// Handler in llc_llcp.c
extern int hci_dbg_send_llcp_cmd_handler(uint8_t link_id, struct hci_dbg_send_llcp_cmd const *param, uint16_t opcode);
// Handler in llc_dbg.c
extern int hci_dbg_llcp_discard_cmd_handler(uint8_t link_id, struct hci_dbg_llcp_discard_cmd const *param, uint16_t opcode);
#endif // (RW_DEBUG)
extern int hci_vs_set_pref_slave_latency_cmd_handler(uint8_t link_id, struct hci_vs_set_pref_slave_latency_cmd const *param, uint16_t opcode);
extern int hci_vs_set_pref_slave_evt_dur_cmd_handler(uint8_t link_id, struct hci_vs_set_pref_slave_evt_dur_cmd const *param, uint16_t opcode);

/// The message handlers for HCI commands
HCI_CMD_HANDLER_TAB(llc)
{
    {HCI_DISCONNECT_CMD_OPCODE                      , (llc_hci_cmd_hdl_func_t)hci_disconnect_cmd_handler},
    {HCI_RD_REM_VER_INFO_CMD_OPCODE                 , (llc_hci_cmd_hdl_func_t)hci_rd_rem_ver_info_cmd_handler},
    #if (BLE_LLC_PING_PRESENT)
    {HCI_RD_AUTH_PAYL_TO_CMD_OPCODE                 , (llc_hci_cmd_hdl_func_t)hci_rd_auth_payl_to_cmd_handler},
    {HCI_WR_AUTH_PAYL_TO_CMD_OPCODE                 , (llc_hci_cmd_hdl_func_t)hci_wr_auth_payl_to_cmd_handler},
    #endif // (BLE_LLC_PING_PRESENT)
    {HCI_LE_CON_UPDATE_CMD_OPCODE                   , (llc_hci_cmd_hdl_func_t)hci_le_con_upd_cmd_handler},
    {HCI_LE_RD_CHNL_MAP_CMD_OPCODE                  , (llc_hci_cmd_hdl_func_t)hci_le_rd_chnl_map_cmd_handler},
    {HCI_LE_RD_REM_FEATS_CMD_OPCODE                 , (llc_hci_cmd_hdl_func_t)hci_le_rd_rem_feats_cmd_handler},
    {HCI_LE_EN_ENC_CMD_OPCODE                       , (llc_hci_cmd_hdl_func_t)hci_le_en_enc_cmd_handler},
    {HCI_LE_LTK_REQ_REPLY_CMD_OPCODE                , (llc_hci_cmd_hdl_func_t)hci_le_ltk_req_reply_cmd_handler},
    {HCI_LE_LTK_REQ_NEG_REPLY_CMD_OPCODE            , (llc_hci_cmd_hdl_func_t)hci_le_ltk_req_neg_reply_cmd_handler},
    {HCI_LE_REM_CON_PARAM_REQ_REPLY_CMD_OPCODE      , (llc_hci_cmd_hdl_func_t)hci_le_rem_con_param_req_reply_cmd_handler},
    {HCI_LE_REM_CON_PARAM_REQ_NEG_REPLY_CMD_OPCODE  , (llc_hci_cmd_hdl_func_t)hci_le_rem_con_param_req_neg_reply_cmd_handler},
	#if (BLE_DL_UPD_PRESENT)
    {HCI_LE_SET_DATA_LEN_CMD_OPCODE                 , (llc_hci_cmd_hdl_func_t)hci_le_set_data_len_cmd_handler},
	#endif
	#if (BLE_PHY_UP_PRESENT)
    {HCI_LE_RD_PHY_CMD_OPCODE                       , (llc_hci_cmd_hdl_func_t)hci_le_rd_phy_cmd_handler},
	
    {HCI_LE_SET_PHY_CMD_OPCODE                      , (llc_hci_cmd_hdl_func_t)hci_le_set_phy_cmd_handler},
	#endif
    #if (BLE_OBSERVER)
    #if (BLE_LLC_PAST_PRESENT)
    {HCI_LE_PER_ADV_SYNC_TRANSF_CMD_OPCODE          , (llc_hci_cmd_hdl_func_t)hci_le_per_adv_sync_transf_cmd_handler},
    #endif //(BLE_LLC_PAST_PRESENT)
    #endif //(BLE_OBSERVER)
    #if (BLE_BROADCASTER)
	#if (BLE_PER_ADV_PRESENT)
    {HCI_LE_PER_ADV_SET_INFO_TRANSF_CMD_OPCODE      , (llc_hci_cmd_hdl_func_t)hci_le_per_adv_set_info_transf_cmd_handler},
	#endif
    #endif // (BLE_BROADCASTER)
	
	#if (BLE_PER_ADV_PRESENT)
    {HCI_LE_SET_PER_ADV_SYNC_TRANSF_PARAM_CMD_OPCODE, (llc_hci_cmd_hdl_func_t)hci_le_set_per_adv_sync_transf_param_cmd_handler},
	#endif
    #if (BLE_PERIPHERAL)
    {HCI_VS_SET_PREF_SLAVE_LATENCY_CMD_OPCODE       , (llc_hci_cmd_hdl_func_t)hci_vs_set_pref_slave_latency_cmd_handler},
    {HCI_VS_SET_PREF_SLAVE_EVT_DUR_CMD_OPCODE       , (llc_hci_cmd_hdl_func_t)hci_vs_set_pref_slave_evt_dur_cmd_handler},
    #endif // (BLE_PERIPHERAL)
	#if (BLE_DL_UPD_PRESENT)
    {HCI_VS_SET_MAX_RX_SIZE_AND_TIME_CMD_OPCODE     , (llc_hci_cmd_hdl_func_t)hci_vs_set_max_rx_size_and_time_cmd_handler},
	#endif
    #if (RW_DEBUG)
    {HCI_DBG_SEND_LLCP_CMD_OPCODE                   , (llc_hci_cmd_hdl_func_t)hci_dbg_send_llcp_cmd_handler},
    {HCI_DBG_LLCP_DISCARD_CMD_OPCODE                , (llc_hci_cmd_hdl_func_t)hci_dbg_llcp_discard_cmd_handler},
    #endif // (RW_DEBUG)

    // {HCI_RD_TX_PWR_LVL_CMD_OPCODE                   , (llc_hci_cmd_hdl_func_t)hci_rd_tx_pwr_lvl_cmd_handler},
    {HCI_RD_RSSI_CMD_OPCODE                         , (llc_hci_cmd_hdl_func_t)hci_rd_rssi_cmd_handler},
    #if BLE_CON_CTE_REQ
    {HCI_LE_SET_CON_CTE_RX_PARAM_CMD_OPCODE         , (llc_hci_cmd_hdl_func_t)hci_le_set_con_cte_rx_param_cmd_handler},
    {HCI_LE_CON_CTE_REQ_EN_CMD_OPCODE               , (llc_hci_cmd_hdl_func_t)hci_le_con_cte_req_en_cmd_handler},
    #endif // BLE_CON_CTE_REQ
    #if BLE_CON_CTE_RSP
    {HCI_LE_SET_CON_CTE_TX_PARAM_CMD_OPCODE         , (llc_hci_cmd_hdl_func_t)hci_le_set_con_cte_tx_param_cmd_handler},
    {HCI_LE_CON_CTE_RSP_EN_CMD_OPCODE               , (llc_hci_cmd_hdl_func_t)hci_le_con_cte_rsp_en_cmd_handler},
    #endif // BLE_CON_CTE_RSP

	#if (BLE_CLK_ACC_PRESENT)
    {HCI_LE_REQ_PEER_SCA_CMD_OPCODE                 , (llc_hci_cmd_hdl_func_t)hci_le_req_peer_sca_cmd_handler},
	#endif
	
    #if BLE_PWR_CTRL
    {HCI_LE_ENH_RD_TX_PWR_LVL_CMD_OPCODE            , (llc_hci_cmd_hdl_func_t)hci_le_enh_rd_tx_pwr_lvl_cmd_handler},
    {HCI_LE_RD_REMOTE_TX_PWR_LVL_CMD_OPCODE         , (llc_hci_cmd_hdl_func_t)hci_le_rd_remote_tx_pwr_lvl_cmd_handler},
    {HCI_LE_SET_PATH_LOSS_REP_PARAM_CMD_OPCODE      , (llc_hci_cmd_hdl_func_t)hci_le_set_path_loss_rep_param_cmd_handler},
    {HCI_LE_SET_PATH_LOSS_REP_EN_CMD_OPCODE         , (llc_hci_cmd_hdl_func_t)hci_le_set_path_loss_rep_en_cmd_handler},
    {HCI_LE_SET_TX_POWER_REP_EN_CMD_OPCODE          , (llc_hci_cmd_hdl_func_t)hci_le_set_tx_power_rep_en_cmd_handler},
    #endif // BLE_PWR_CTRL
};

/// Handles any HCI command
//KE_MSG_HANDLER_NO_STATIC(hci_command_llc, uint16_t)
int rom_hci_command_llc_handler(ke_msg_id_t const msgid, uint16_t const *param, ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    int return_status = KE_MSG_CONSUMED;

    // Check if there is a handler corresponding to the original command opcode
    for(int i = 0; i < ARRAY_LEN(llc_hci_command_handler_tab); i++)
    {
        // Check if opcode matches
        if(llc_hci_command_handler_tab[i].opcode == src_id)
        {
            // Check if there is a handler function
            if(llc_hci_command_handler_tab[i].func != NULL)
            {
                uint8_t link_id = BLE_CONHDL_TO_LINKID(*param);
                // Call handler
                return_status = llc_hci_command_handler_tab[i].func(link_id, param, src_id);
            }
            break;
        }
    }

    return return_status;
}

// handlers in llc_hci.c
extern KE_MSG_HANDLER_NO_STATIC(hci_command_llc, void);
extern KE_MSG_HANDLER_NO_STATIC(hci_acl_data, struct hci_acl_data);
extern KE_MSG_HANDLER_NO_STATIC(lld_acl_rx_ind, struct lld_acl_rx_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_acl_tx_cfm, void);

// handlers in llc_llcp.c
extern KE_MSG_HANDLER_NO_STATIC(lld_llcp_rx_ind, struct lld_llcp_rx_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_llcp_tx_cfm, void);
// handlers in llc_disconnect.c
extern KE_MSG_HANDLER_NO_STATIC(lld_disc_ind, struct lld_disc_ind);

// handlers in llc_ver_exch.c
struct llc_op_ver_exch_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_ver_exch_ind, struct llc_op_ver_exch_ind);

// handlers in llc_feat_exch.c
struct llc_op_feats_exch_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_feats_exch_ind, struct llc_op_feats_exch_ind);

// handlers in llc_disconnect.c
struct llc_op_disconnect_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_disconnect_ind, struct llc_op_disconnect_ind);
extern KE_MSG_HANDLER_NO_STATIC(llc_stopped_ind, void);

// handlers in llc_encypt.c
struct llc_op_encrypt_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_encrypt_ind, struct llc_op_encrypt_ind);
extern KE_MSG_HANDLER_NO_STATIC(llc_encrypt_ind, struct llc_encrypt_ind);

// handlers in llc_dl_upd.c
struct llc_op_dl_upd_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_dl_upd_ind, struct llc_op_dl_upd_ind);

// handlers in llc_con_upd.c
struct llc_op_con_upd_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_con_upd_ind, struct llc_op_con_upd_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_con_param_upd_cfm, void);
extern KE_MSG_HANDLER_NO_STATIC(lld_con_offset_upd_ind, struct lld_con_offset_upd_ind);

#if (BLE_CIS)
// handlers in llc_cis.c
struct llc_op_cis_create_ind;
struct llc_op_cis_stop_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_cis_create_ind, struct llc_op_cis_create_ind);
extern KE_MSG_HANDLER_NO_STATIC(llc_op_cis_stop_ind, struct llc_op_cis_stop_ind);
#endif // (BLE_CIS)

// handlers in llc_le_ping.c
struct llc_op_le_ping_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_le_ping_ind, struct llc_op_le_ping_ind);
extern KE_MSG_HANDLER_NO_STATIC(llc_auth_payl_nearly_to, void);
extern KE_MSG_HANDLER_NO_STATIC(llc_auth_payl_real_to, void);

// handlers in llc_ch_map_upd.c
struct llc_op_ch_map_upd_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_ch_map_upd_ind, struct llc_op_ch_map_upd_ind);
extern KE_MSG_HANDLER_NO_STATIC(llm_ch_map_update_ind, void);
extern KE_MSG_HANDLER_NO_STATIC(lld_ch_map_upd_cfm, void);

// handlers in llc_phy_upd.c
struct llc_op_phy_upd_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_phy_upd_ind, struct llc_op_phy_upd_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_phy_upd_cfm, void);

// handlers in llc_cte.c
#if BLE_CON_CTE_REQ
extern KE_MSG_HANDLER_NO_STATIC(lld_con_cte_rx_ind, struct lld_con_cte_rx_ind);
struct llc_op_cte_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_cte_ind, struct llc_op_cte_ind);
extern KE_MSG_HANDLER_NO_STATIC(llc_cte_req_to, void);
#endif // BLE_CON_CTE_REQ

// handlers in llc_clk_acc.c
struct llc_op_clk_acc_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_clk_acc_ind, struct llc_op_clk_acc_ind);

// handlers in llc_past.c
struct llc_op_past_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_past_ind, struct llc_op_past_ind);

#if BLE_PWR_CTRL
// handlers in llc_pwr.c
struct llc_op_pwr_ctrl_ind;
extern KE_MSG_HANDLER_NO_STATIC(llc_op_pwr_ctrl_ind, struct llc_op_pwr_ctrl_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_con_pwr_ctrl_ind, struct lld_con_pwr_ctrl_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_con_path_loss_change_ind, struct lld_con_path_loss_change_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_con_pwr_change_ind, struct lld_con_pwr_change_ind);
extern KE_MSG_HANDLER_NO_STATIC(lld_cis_pwr_change_ind, struct lld_cis_pwr_change_ind);
#endif // BLE_PWR_CTRL

extern KE_MSG_HANDLER_NO_STATIC(llc_loc_llcp_rsp_to, void);
extern KE_MSG_HANDLER_NO_STATIC(llc_rem_llcp_rsp_to, void);


/*
 * TASK DESCRIPTOR DEFINITIONS
 ****************************************************************************************
 */

/// Specifies the default message handlers
 KE_MSG_HANDLER_TAB(llc)
{
    // Note: all messages must be sorted in ID ascending order

    /*
     * ************** Msg LLM->LLC ****************
     */
    #if (BLE_CENTRAL)
    {LLM_CH_MAP_UPDATE_IND,             (ke_msg_func_t)llm_ch_map_update_ind_handler},
    #endif // (BLE_CENTRAL)

    // Timer handlers
    {LLC_LOC_LLCP_RSP_TO,           (ke_msg_func_t)llc_loc_llcp_rsp_to_handler},
    {LLC_REM_LLCP_RSP_TO,           (ke_msg_func_t)llc_rem_llcp_rsp_to_handler},
    #if (BLE_LLC_PING_PRESENT)
    {LLC_AUTH_PAYL_REAL_TO,         (ke_msg_func_t)llc_auth_payl_real_to_handler},
    {LLC_AUTH_PAYL_NEARLY_TO,       (ke_msg_func_t)llc_auth_payl_nearly_to_handler},
    #endif // (BLE_LLC_PING_PRESENT)
    // Link stopped, clean-up environment
    {LLC_STOPPED_IND,               (ke_msg_func_t)llc_stopped_ind_handler},
    {LLC_ENCRYPT_IND,               (ke_msg_func_t)llc_encrypt_ind_handler},

    #if (BLE_CON_CTE_REQ)
    // Connection CTE request timeout
    {LLC_CTE_REQ_TO,                (ke_msg_func_t)llc_cte_req_to_handler},
    #endif // (BLE_CON_CTE_REQ)

    /*
     * ************** Msg LLC->LLC ****************
     */
    // Version exchange operation
    {LLC_OP_VER_EXCH_IND,           (ke_msg_func_t)llc_op_ver_exch_ind_handler},
    // Features exchange operation
    {LLC_OP_FEATS_EXCH_IND,         (ke_msg_func_t)llc_op_feats_exch_ind_handler},
    // Disconnect operation
    {LLC_OP_DISCONNECT_IND,         (ke_msg_func_t)llc_op_disconnect_ind_handler},
    // Encryption operation
    {LLC_OP_ENCRYPT_IND,            (ke_msg_func_t)llc_op_encrypt_ind_handler},
    // Data length updatate operation
	#if (BLE_DL_UPD_PRESENT)
    {LLC_OP_DL_UPD_IND,             (ke_msg_func_t)llc_op_dl_upd_ind_handler},
	#endif
    // Connection and connection parameters request operation
    {LLC_OP_CON_UPD_IND,            (ke_msg_func_t)llc_op_con_upd_ind_handler},
    #if (BLE_LLC_PING_PRESENT)
    // LE Ping operation
    {LLC_OP_LE_PING_IND,            (ke_msg_func_t)llc_op_le_ping_ind_handler},
    #endif // (BLE_LLC_PING_PRESENT)
    // Channel map update operation
    {LLC_OP_CH_MAP_UPD_IND,         (ke_msg_func_t)llc_op_ch_map_upd_ind_handler},
    // PHY Update operation
	#if (BLE_PHY_UP_PRESENT)
    {LLC_OP_PHY_UPD_IND,            (ke_msg_func_t)llc_op_phy_upd_ind_handler},
	#endif
    #if BLE_CON_CTE_REQ
    // Connection CTE operation
    {LLC_OP_CTE_IND,                (ke_msg_func_t)llc_op_cte_ind_handler},
    #endif // BLE_CON_CTE_REQ
    // Clock accuracy operation
	#if (BLE_CLK_ACC_PRESENT)
    {LLC_OP_CLK_ACC_IND,            (ke_msg_func_t)llc_op_clk_acc_ind_handler},
	#endif
    #if (BLE_OBSERVER)
    #if BLE_LLC_PAST_PRESENT
    // Periodic Advertising Sync Transfer operation
    {LLC_OP_PAST_IND,               (ke_msg_func_t)llc_op_past_ind_handler},
    #endif //(BLE_LLC_PAST_PRESENT)
    #endif //(BLE_OBSERVER)
    #if (BLE_CIS)
    #if (BLE_CENTRAL)
    // CIS Channel creation operation
    {LLC_OP_CIS_CREATE_IND,         (ke_msg_func_t)llc_op_cis_create_ind_handler},
    #endif // (BLE_CENTRAL)
    // CIS Channel stop operation
    {LLC_OP_CIS_STOP_IND,           (ke_msg_func_t)llc_op_cis_stop_ind_handler},
    #endif // (BLE_CIS)
    #if BLE_PWR_CTRL
    // Power control operation
    {LLC_OP_PWR_CTRL_IND,          (ke_msg_func_t)llc_op_pwr_ctrl_ind_handler},
    #endif // BLE_PWR_CTRL

    /*
     * ************** Msg LLD->LLC ****************
     */
    // LLCP Reception from peer device
    {LLD_LLCP_RX_IND,                   (ke_msg_func_t)lld_llcp_rx_ind_handler},
    // LLCP Acknowledgment reception
    {LLD_LLCP_TX_CFM,                   (ke_msg_func_t)lld_llcp_tx_cfm_handler},
    // ACL Reception from peer device
    {LLD_ACL_RX_IND,                    (ke_msg_func_t)lld_acl_rx_ind_handler},
    // ACL Data Acknowledgment reception
    {LLD_ACL_TX_CFM,                    (ke_msg_func_t)lld_acl_tx_cfm_handler},
    {LLD_CON_PARAM_UPD_CFM,             (ke_msg_func_t)lld_con_param_upd_cfm_handler},
    {LLD_CH_MAP_UPD_CFM,                (ke_msg_func_t)lld_ch_map_upd_cfm_handler},
	#if (BLE_PHY_UP_PRESENT)
    {LLD_PHY_UPD_CFM,                   (ke_msg_func_t)lld_phy_upd_cfm_handler},
	#endif
    // Link disconnection handler
    {LLD_DISC_IND,                      (ke_msg_func_t)lld_disc_ind_handler},
    {LLD_CON_OFFSET_UPD_IND,            (ke_msg_func_t)lld_con_offset_upd_ind_handler},

    #if BLE_PWR_CTRL
    {LLD_CON_PWR_CTRL_IND,              (ke_msg_func_t)lld_con_pwr_ctrl_ind_handler},
    {LLD_CON_PATH_LOSS_CHANGE_IND,      (ke_msg_func_t)lld_con_path_loss_change_ind_handler},
    {LLD_CON_PWR_CHANGE_IND,            (ke_msg_func_t)lld_con_pwr_change_ind_handler},
    {LLD_CIS_PWR_CHANGE_IND,            (ke_msg_func_t)lld_cis_pwr_change_ind_handler},
    #endif // BLE_PWR_CTRL

    #if BLE_CON_CTE_REQ
    // Connection CTE Rx indication
    {LLD_CON_CTE_RX_IND,                   (ke_msg_func_t)lld_con_cte_rx_ind_handler},
    #endif // BLE_CON_CTE_REQ

    /*
     * ************** Msg HCI->LLC ****************
     */
    // HCI command management
    {HCI_COMMAND,                       (ke_msg_func_t)hci_command_llc_handler},
    // Data sent to the peer
    {HCI_ACL_DATA,                      (ke_msg_func_t)hci_acl_data_handler},
};

/// Defines the place holder for the states of all the task instances.
ke_state_t rom_llc_state[LLC_IDX_MAX];

/// LLC task descriptor
struct ke_task_desc rom_TASK_DESC_LLC = {llc_msg_handler_tab, rom_llc_state, LLC_IDX_MAX, ARRAY_LEN(llc_msg_handler_tab)};


#include "llc.h"            // link layer controller definitions
#include "llc_int.h"        // link layer controller internal definitions
#include "llc_llcp.h"       // link layer controller protocol PDU definitions


/*
 * MACROS
 ****************************************************************************************
 */
/// retrieve message from pdu in handler
#define LLC_GET_BASE_MSG(pdu) \
    (struct llc_llcp_recv_ind*) (((int32_t) pdu) - (sizeof(struct llc_llcp_recv_ind) - sizeof(union llcp_pdu)))

/// Handler definition of LLCP packet
#define HANDLER(name, hdl, pack, perm) \
    [name##_OPCODE]   = { (llc_llcp_pdu_handler_func_t) hdl##_handler, pack, name##_LEN, perm }


/// llcp permission
#define PERM(val)  (LLC_LLCP_##val##_AUTHZED)
/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */



/// Status to check if a llcp can be sent or not during start en pause encryption
enum llc_llcp_authorize
{
    /// LLCP PDU authorized only in normal mode
    LLC_LLCP_IDLE_AUTHZED       = (1 << LLC_LLCP_IDLE),
    /// LLCP PDU authorized during start encryption procedure
    LLC_LLCP_START_ENC_AUTHZED  = (1 << LLC_LLCP_PAUSE_ENC),
    /// LLCP PDU authorized during Pause encryption procedure
    LLC_LLCP_PAUSE_ENC_AUTHZED  = (1 << LLC_LLCP_START_ENC),
    /// LLCP PDU authorized in link termination procedure
    LLC_LLCP_TERMINATE_AUTHZED  = (1 << LLC_LLCP_TERMINATE),
};


/// LLCP PDU list element
typedef struct
{
    /// list element header
    struct co_list_hdr hdr;
    /// LLCP TX Confirm callback
    llc_llcp_tx_cfm_cb tx_cfm_cb;
    /// PDU length
    uint8_t length;
    /// PDU data
    uint8_t  pdu[__ARRAY_EMPTY];
} llcp_pdu_t;


/// LLCP PDU handler information for packing/unpacking and function handler
struct llcp_pdu_handler_info
{
    /// Message handler
    llc_llcp_pdu_handler_func_t handler;
    /// Pack/Unpack format string
    const char*                 pack_format;
    /// Length of LLCP PDU
    uint16_t                    length;
    /// Process authorization
    uint8_t                     authz;
};

// handlers in llc_disconnect.c
extern uint8_t ll_terminate_ind_handler(uint8_t link_id, struct ll_terminate_ind *pdu, uint16_t event_cnt);

// handlers in llc_ver_exch.c
extern uint8_t ll_version_ind_handler(uint8_t link_id, struct ll_version_ind *pdu, uint16_t event_cnt);

// handlers in llc_encrypt.c
extern uint8_t ll_pause_enc_req_handler(uint8_t link_id, struct ll_pause_enc_req *pdu, uint16_t event_cnt);
extern uint8_t ll_pause_enc_rsp_handler(uint8_t link_id, struct ll_pause_enc_rsp *pdu, uint16_t event_cnt);
extern uint8_t ll_enc_req_handler(uint8_t link_id, struct ll_enc_req *pdu, uint16_t event_cnt);
extern uint8_t ll_enc_rsp_handler(uint8_t link_id, struct ll_enc_rsp *pdu, uint16_t event_cnt);
extern uint8_t ll_start_enc_req_handler(uint8_t link_id, struct ll_start_enc_req *pdu, uint16_t event_cnt);
extern uint8_t ll_start_enc_rsp_handler(uint8_t link_id, struct ll_start_enc_rsp *pdu, uint16_t event_cnt);

// handlers in llc_feat_exch.c
extern uint8_t ll_feature_req_handler(uint8_t link_id, struct ll_feature_req *pdu, uint16_t event_cnt);
extern uint8_t ll_slave_feature_req_handler(uint8_t link_id, struct ll_slave_feature_req *pdu, uint16_t event_cnt);
extern uint8_t ll_feature_rsp_handler(uint8_t link_id, struct ll_feature_rsp *pdu, uint16_t event_cnt);

// handlers in llc_con_upd.c
extern uint8_t ll_connection_param_req_handler(uint8_t link_id, struct ll_connection_param_req *pdu , uint16_t event_cnt);
extern uint8_t ll_connection_param_rsp_handler(uint8_t link_id, struct ll_connection_param_rsp *pdu, uint16_t event_cnt);
extern uint8_t ll_connection_update_ind_handler(uint8_t link_id, struct ll_connection_update_ind *pdu, uint16_t event_cnt);

// handlers in llc_le_ping.c
extern int ll_ping_req_handler(uint8_t link_id, struct ll_enc_rsp *pdu, uint16_t event_cnt);
extern int ll_ping_rsp_handler(uint8_t link_id, struct ll_enc_rsp *pdu, uint16_t event_cnt);

// handlers in llc_ch_map_upd.c
extern int ll_channel_map_ind_handler(uint8_t link_id, struct ll_channel_map_ind *pdu, uint16_t event_cnt);
extern int ll_min_used_channels_ind_handler(uint8_t link_id, struct ll_min_used_channels_ind *pdu, uint16_t event_cnt);

// handlers in llc_phy_upd.c
extern int ll_phy_req_handler(uint8_t link_id, struct ll_phy_req *pdu, uint16_t event_cnt);
extern int ll_phy_rsp_handler(uint8_t link_id, struct ll_phy_rsp *pdu, uint16_t event_cnt);
extern int ll_phy_update_ind_handler(uint8_t link_id, struct ll_phy_update_ind *pdu, uint16_t event_cnt);

// handlers in llc_dl_upd.c
extern int ll_length_req_handler(uint8_t link_id, struct ll_length_req *pdu, uint16_t event_cnt);
extern int ll_length_rsp_handler(uint8_t link_id, struct ll_length_rsp *pdu, uint16_t event_cnt);

// handlers in llc_cte.c
#if BLE_CON_CTE_REQ
extern int ll_cte_req_handler(uint8_t link_id, struct ll_cte_req *pdu, uint16_t event_cnt);
#endif // BLE_CON_CTE_REQ
#if BLE_CON_CTE_RSP
extern int ll_cte_rsp_handler(uint8_t link_id, struct ll_default *pdu, uint16_t event_cnt);
#endif // BLE_CON_CTE_RSP

// handlers in llc_past.c
extern int ll_per_sync_ind_handler(uint8_t link_id, struct ll_per_sync_ind *pdu, uint16_t event_cnt);

// handlers in llc_clk_acc.c
extern int ll_clk_acc_req_handler(uint8_t link_id, struct ll_clk_acc_req *pdu, uint16_t event_cnt);
extern int ll_clk_acc_rsp_handler(uint8_t link_id, struct ll_clk_acc_rsp *pdu, uint16_t event_cnt);


#if (BLE_CIS)
// handlers in llc_cis.c
#if (BLE_PERIPHERAL)
extern int ll_cis_req_handler(uint8_t link_id, struct ll_cis_req *pdu, uint16_t event_cnt);
extern int ll_cis_ind_handler(uint8_t link_id, struct ll_cis_ind *pdu, uint16_t event_cnt);
#endif // (BLE_PERIPHERAL)
#if (BLE_CENTRAL)
extern int ll_cis_rsp_handler(uint8_t link_id, struct ll_cis_rsp *pdu, uint16_t event_cnt);
#endif // (BLE_CENTRAL)
extern int ll_cis_terminate_ind_handler(uint8_t link_id, struct ll_cis_terminate_ind *pdu, uint16_t event_cnt);
#endif // (BLE_CIS)

#if BLE_PWR_CTRL
// handlers in llc_pwr.c
extern int ll_pwr_ctrl_req_handler(uint8_t link_id, struct ll_phy_req *pdu, uint16_t event_cnt);
extern int ll_pwr_ctrl_rsp_handler(uint8_t link_id, struct ll_phy_rsp *pdu, uint16_t event_cnt);
extern int ll_pwr_change_ind_handler(uint8_t link_id, struct ll_phy_update_ind *pdu, uint16_t event_cnt);
#endif // BLE_PWR_CTRL

 uint8_t ll_reject_ind_handler(uint8_t link_id, struct ll_reject_ind* pdu, uint16_t event_cnt);
 uint8_t ll_reject_ext_ind_handler(uint8_t link_id, struct ll_reject_ext_ind* pdu, uint16_t event_cnt);
 uint8_t ll_unknown_rsp_handler(uint8_t link_id, struct ll_unknown_rsp* pdu, uint16_t event_cnt);

 void llc_ll_unknown_rsp_pdu_send(uint8_t link_id, uint8_t op_code);
 
///Table for normal LMP PDUs handler utilities
 const struct llcp_pdu_handler_info rom_llcp_pdu_handler[LL_OPCODE_MAX_OPCODE] =
{
    HANDLER(LL_CONNECTION_UPDATE_IND, ll_connection_update_ind, "BBHHHHH",                PERM(IDLE)                                                 ),
    HANDLER(LL_CHANNEL_MAP_IND,       ll_channel_map_ind,       "B5BH",                   PERM(IDLE)                                                 ),
    HANDLER(LL_TERMINATE_IND,         ll_terminate_ind,         "BB",                     PERM(IDLE)|PERM(START_ENC)|PERM(PAUSE_ENC)|PERM(TERMINATE) ),
    HANDLER(LL_ENC_REQ,               ll_enc_req,               "B8BH8B4B",               PERM(IDLE)|PERM(PAUSE_ENC)|PERM(START_ENC)                 ),
    HANDLER(LL_ENC_RSP,               ll_enc_rsp,               "B8B4B",                  PERM(IDLE)|PERM(START_ENC)                                 ),
    HANDLER(LL_START_ENC_REQ,         ll_start_enc_req,         "B",                      PERM(IDLE)|PERM(START_ENC)                                 ),
    HANDLER(LL_START_ENC_RSP,         ll_start_enc_rsp,         "B",                      PERM(IDLE)|PERM(START_ENC)|PERM(TERMINATE)                 ),
    HANDLER(LL_UNKNOWN_RSP,           ll_unknown_rsp,           "BB",                     PERM(IDLE)                                                 ),
    HANDLER(LL_FEATURE_REQ,           ll_feature_req,           "B8B",                    PERM(IDLE)                                                 ),
    HANDLER(LL_FEATURE_RSP,           ll_feature_rsp,           "B8B",                    PERM(IDLE)                                                 ),
    HANDLER(LL_PAUSE_ENC_REQ,         ll_pause_enc_req,         "B",                      PERM(IDLE)                                                 ),
    HANDLER(LL_PAUSE_ENC_RSP,         ll_pause_enc_rsp,         "B",                      PERM(IDLE)|PERM(PAUSE_ENC)                                 ),
    HANDLER(LL_VERSION_IND,           ll_version_ind,           "BBHH",                   PERM(IDLE)                                                 ),
    HANDLER(LL_REJECT_IND,            ll_reject_ind,            "BB",                     PERM(IDLE)|PERM(START_ENC)                                 ),
    HANDLER(LL_SLAVE_FEATURE_REQ,     ll_slave_feature_req,     "B8B",                    PERM(IDLE)                                                 ),
    HANDLER(LL_CONNECTION_PARAM_REQ,  ll_connection_param_req,  "BHHHHBHHHHHHH",          PERM(IDLE)                                                 ),
    HANDLER(LL_CONNECTION_PARAM_RSP,  ll_connection_param_rsp,  "BHHHHBHHHHHHH",          PERM(IDLE)                                                 ),
    HANDLER(LL_REJECT_EXT_IND,        ll_reject_ext_ind,        "BBB",                    PERM(IDLE)|PERM(START_ENC)                                 ),
    #if (BLE_LLC_PING_PRESENT)
    HANDLER(LL_PING_REQ,              ll_ping_req,              "B",                      PERM(IDLE)                                                 ),
    HANDLER(LL_PING_RSP,              ll_ping_rsp,              "B",                      PERM(IDLE)                                                 ),
    #endif // (BLE_LLC_PING_PRESENT)
	#if (BLE_DL_UPD_PRESENT)
    HANDLER(LL_LENGTH_REQ,            ll_length_req,            "BHHHH",                  PERM(IDLE)                                                 ),
    HANDLER(LL_LENGTH_RSP,            ll_length_rsp,            "BHHHH",                  PERM(IDLE)                                                 ),
	#endif
	#if (BLE_PHY_UP_PRESENT)
    HANDLER(LL_PHY_REQ,               ll_phy_req,               "BBB",                    PERM(IDLE)                                                 ),
    HANDLER(LL_PHY_RSP,               ll_phy_rsp,               "BBB",                    PERM(IDLE)                                                 ),
    HANDLER(LL_PHY_UPDATE_IND,        ll_phy_update_ind,        "BBBH",                   PERM(IDLE)                                                 ),
	#endif
    HANDLER(LL_MIN_USED_CHANNELS_IND, ll_min_used_channels_ind, "BBB",                    PERM(IDLE)                                                 ),
    #if BLE_CON_CTE_REQ
    HANDLER(LL_CTE_REQ,               ll_cte_req,               "BB",                     PERM(IDLE)                                                 ),
    #endif // BLE_CON_CTE_REQ
    #if BLE_CON_CTE_RSP
    HANDLER(LL_CTE_RSP,               ll_cte_rsp,               "B",                      PERM(IDLE)                                                 ),
    #endif // BLE_CON_CTE_RSP
    #if (BLE_LLC_PAST_PRESENT)
    HANDLER(LL_PER_SYNC_IND,          ll_per_sync_ind,          "BH18BHHBB6BH",           PERM(IDLE)                                                 ),
    #endif //(BLE_LLC_PAST_PRESENT)
	#if (BLE_CLK_ACC_PRESENT)
    HANDLER(LL_CLK_ACC_REQ,           ll_clk_acc_req,           "BB",                     PERM(IDLE)                                                 ),
    HANDLER(LL_CLK_ACC_RSP,           ll_clk_acc_rsp,           "BB",                     PERM(IDLE)                                                 ),
	#endif
    #if (BLE_CIS)
    #if (BLE_PERIPHERAL)
    HANDLER(LL_CIS_REQ,               ll_cis_req,               "BBBBBHHDDHHBDBBBHDDH",   PERM(IDLE)                                                 ),
    HANDLER(LL_CIS_IND,               ll_cis_ind,               "BLDDDH",                 PERM(IDLE)                                                 ),
    #endif // (BLE_PERIPHERAL)
    #if (BLE_CENTRAL)
    HANDLER(LL_CIS_RSP,               ll_cis_rsp,               "BDDH",                   PERM(IDLE)                                                 ),
    #endif // (BLE_CENTRAL)
    HANDLER(LL_CIS_TERMINATE_IND,     ll_cis_terminate_ind,     "BBBB",                   PERM(IDLE)                                                 ),
    #endif // (BLE_CIS)
    #if BLE_PWR_CTRL
    HANDLER(LL_PWR_CTRL_REQ,          ll_pwr_ctrl_req,          "BBBB",                   PERM(IDLE)                                                 ),
    HANDLER(LL_PWR_CTRL_RSP,          ll_pwr_ctrl_rsp,          "BBBBB",                  PERM(IDLE)                                                 ),
    HANDLER(LL_PWR_CHANGE_IND,        ll_pwr_change_ind,        "BBBBB",                  PERM(IDLE)                                                 ),
    #endif // BLE_PWR_CTRL
};
#if defined(CFG_ALLROLES)
uint8_t KE_HEAP0 CONTROLLER_EM[12*1024];
#else
uint8_t KE_HEAP0 CONTROLLER_EM[7*1024];
#endif // defined(CFG_ALLROLES)
void stack_mem_init()
{
#if defined(CFG_ALLROLES)
    uint8_t * rwip_heap_env_ptr = (uint8_t *)(0x53004000+ EM_BLE_END +(4-(EM_BLE_END%4)));
    ke_mem_init(KE_MEM_ENV,           (uint8_t*)rwip_heap_env_ptr,     5*1024);
    if(sizeof(CONTROLLER_EM) < EM_BLE_END +(4-(EM_BLE_END%4)+5*1024 )){
        rom_env.stack_printf("error: EM_BLE_END+host_heap=%x ,%x\n",(0x53004000+ EM_BLE_END +(4-(EM_BLE_END%4)))+5*1024, sizeof(CONTROLLER_EM));
        while (1);
    }

#else
    uint8_t * rwip_heap_env_ptr = (uint8_t *)(0x53004000+ EM_BLE_END +(4-(EM_BLE_END%4)));
    ke_mem_init(KE_MEM_ENV,           (uint8_t*)rwip_heap_env_ptr,     3*1024);
    if(sizeof(CONTROLLER_EM) < EM_BLE_END +(4-(EM_BLE_END%4)+3*1024 )){
        rom_env.stack_printf("error: EM_BLE_END+host_heap=%x ,%x \n",(0x53004000+ EM_BLE_END +(4-(EM_BLE_END%4)))+3*1024, sizeof(CONTROLLER_EM));
        while (1);
    }
#endif // defined(CFG_ALLROLES)

	// Initialize memory heap used by kernel.
    // Memory allocated for environment variables
    // ke_mem_init(KE_MEM_ENV,           (uint8_t*)rwip_heap_env,     RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_ENV_SIZE));
    // #if (BLE_HOST_PRESENT)
    // // Memory allocated for Attribute database
    // ke_mem_init(KE_MEM_ATT_DB,        (uint8_t*)rwip_heap_db,      RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_DB_SIZE));
    // #endif // (BLE_HOST_PRESENT)
    // // Memory allocated for kernel messages
    // ke_mem_init(KE_MEM_KE_MSG,        (uint8_t*)rwip_heap_msg,     RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_MSG_SIZE));
    // // Non Retention memory block
    // ke_mem_init(KE_MEM_NON_RETENTION, (uint8_t*)rwip_heap_non_ret, RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_NON_RET_SIZE));

    // #if (BLE_HOST_PRESENT)
    // // Memory allocated for Attribute database
    // ke_mem_init(KE_MEM_ATT_DB,        (uint8_t*)rwip_heap_db,      0);
    // #endif // (BLE_HOST_PRESENT)
    // // Memory allocated for kernel messages
    // ke_mem_init(KE_MEM_KE_MSG,        (uint8_t*)rwip_heap_msg,     0);
    // // Non Retention memory block
    // ke_mem_init(KE_MEM_NON_RETENTION, (uint8_t*)rwip_heap_non_ret, 0);


	// rom_env.stack_printf("KE_MEM_ENV size:%d\r\n",RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_ENV_SIZE));
	// rom_env.stack_printf("KE_MEM_ATT_DB size:%d\r\n",RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_DB_SIZE));
	// rom_env.stack_printf("KE_MEM_KE_MSG size:%d\r\n",RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_MSG_SIZE));
	// rom_env.stack_printf("KE_MEM_NON_RETENTION size:%d\r\n",RWIP_CALC_HEAP_LEN_IN_BYTES(RWIP_HEAP_NON_RET_SIZE));
   struct ble_em_llcp_buf_elt *llcp_tx_pool_ram;
    struct ble_em_acl_buf_elt *rx_pool;
    struct ble_em_acl_buf_elt *acl_tx_pool;
    struct ble_em_adv_buf_elt *adv_tx_pool_ram;
    uint16_t ble_em_size = sizeof(struct ble_em_llcp_buf_elt )*EM_BLE_LLCPTXBUF_NB + \
                        sizeof(struct ble_em_acl_buf_elt )*EM_BLE_DATARXBUF_NB + \
                        sizeof(struct ble_em_acl_buf_elt )*EM_BLE_ACLTXBUF_NB + \
                        sizeof(struct ble_em_adv_buf_elt )*EM_BLE_ACLTXBUF_NB;
    ble_em = ke_malloc(ble_em_size, KE_MEM_ENV);

    llcp_tx_pool_ram = (struct ble_em_llcp_buf_elt *)ble_em;
    rx_pool          = (struct ble_em_acl_buf_elt *)(llcp_tx_pool_ram+EM_BLE_LLCPTXBUF_NB);
    acl_tx_pool      = (struct ble_em_acl_buf_elt *)(rx_pool+EM_BLE_DATARXBUF_NB);
    adv_tx_pool_ram  = (struct ble_em_adv_buf_elt *)(acl_tx_pool+EM_BLE_ACLTXBUF_NB); 
    // rom_env.stack_printf("EM_BLE_LLCPTXBUF_NB=%x, EM_BLE_DATARXBUF_NB=%x, EM_BLE_ACLTXBUF_NB=%x, EM_BLE_ADVDATATXBUF_NB=%x, EM_BLE_CS_NB=%x\n", EM_BLE_LLCPTXBUF_NB, \
    //                                                                                 EM_BLE_DATARXBUF_NB, EM_BLE_ACLTXBUF_NB, EM_BLE_ADVDATATXBUF_NB, EM_BLE_CS_NB);
    // rom_env.stack_printf("llcp_tx_pool_ram=%x, rx_pool=%x, acl_tx_pool=%x, adv_tx_pool_ram=%x\n", llcp_tx_pool_ram, \
    //                                                                                 rx_pool, acl_tx_pool, adv_tx_pool_ram);
    //This value should be less than 100.
    ble_util_buf_init_env(llcp_tx_pool_ram, rx_pool, acl_tx_pool, adv_tx_pool_ram);
}

#include "llm_int.h"
extern struct llm_env_tag  llm_env;
void stack_mem_co_buf_init(uint8_t rwip_rst_state)
{
#if (BLE_HOST_PRESENT)
    co_buf_init(rwip_rst_state, rwip_buf_pool_big, rwip_buf_pool_small);
#endif // (BLE_HOST_PRESENT)
    uint8_t map[LE_CHNL_MAP_LEN]={0xBF, 0xDF, 0xDF, 0xDF, 0xFF};

    memcpy(&llm_env.ch_map_info.host_ch_class.map[0], map, LE_CHNL_MAP_LEN);
}

extern uint8_t gapc_get_conidx(uint16_t conhdl);
extern void rwble_hl_init(uint8_t init_type);
//extern int rom_hci_command_llc_handler(ke_msg_id_t const msgid, void const *param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#if (BLE_SEC_CON)
extern void ecc_init(uint8_t init_type);
#endif // (BLE_SEC_CON)

extern void llm_init(uint8_t init_type);
extern void llm_le_features_get(struct le_features *feats);
extern struct le_chnl_map* llm_master_ch_map_get(void);
extern bool llm_le_evt_mask_check(uint8_t event_id);
extern struct sch_plan_elt_tag *llm_plan_elt_get(uint8_t act_id);
extern void llm_link_disc(uint8_t link_id);
extern int16_t llm_rx_path_comp_get(void);
extern void hci_init(uint8_t init_type);
extern void hci_send_2_host(void *param);
//extern struct llcp_pdu_handler_info rom_llcp_pdu_handler[LL_OPCODE_MAX_OPCODE];
extern void llc_disconnect(uint8_t link_id, uint8_t reason, bool immediate);
extern void llc_init_term_proc(uint8_t link_id, uint8_t reason);
extern void ble_util_buf_init_env(struct ble_em_llcp_buf_elt *llcp_tx_pool,
                                        struct ble_em_acl_buf_elt *rx_pool,
                                        struct ble_em_acl_buf_elt *acl_tx_pool,
                                        struct ble_em_adv_buf_elt *adv_tx_pool);
extern void clock_init(void);
										
#if !(BLE_SEC_CON)
void ecc_init(uint8_t init_type)
{
    
}
#endif // (BLE_SEC_CON)

void em_ble_generate_base_address_table(void)
{
    //ͨ�����ű��ķ�ʽ�ı��±�����ֵ��
    em_ble_base_address_table_0 = EM_BLE_OFFSET;
    em_ble_base_address_table_1 = CO_ALIGN4_HI(EM_BLE_CS_OFFSET + EM_BLE_CS_NB * REG_EM_BLE_CS_SIZE);  //EM_BLE_CS_END
    em_ble_base_address_table_2 = CO_ALIGN4_HI(EM_BLE_WPAL_OFFSET + EM_BLE_WL_SIZE);   //EM_BLE_WPAL_END
    em_ble_base_address_table_3 = CO_ALIGN4_HI(EM_BLE_RAL_OFFSET + EM_BLE_RAL_SIZE);   //EM_BLE_RAL_END
    em_ble_base_address_table_4 = CO_ALIGN4_HI(EM_BLE_RX_DESC_OFFSET + EM_BLE_RX_DESC_NB * REG_EM_BLE_RX_DESC_SIZE); //EM_BLE_RX_DESC_END
    
    em_ble_base_address_table_5 = CO_ALIGN4_HI(EM_BLE_TX_DESC_OFFSET + EM_BLE_TX_DESC_NB * REG_EM_BLE_TX_DESC_SIZE); //EM_BLE_TX_DESC_END
    em_ble_base_address_table_6 = CO_ALIGN4_HI(EM_BLE_LLCPTXBUF_OFFSET + EM_BLE_LLCPTXBUF_NB * EM_BLE_LLCPTXBUF_SIZE);  //EM_BLE_LLCPTXBUF_END
    em_ble_base_address_table_7 = CO_ALIGN4_HI(EM_BLE_ADVEXTHDRTXBUF_OFFSET + EM_BLE_ADVEXTHDRTXBUF_NB * EM_BLE_ADVEXTHDRTXBUF_SIZE);//EM_BLE_ADVEXTHDRTXBUF_END
    em_ble_base_address_table_8 = CO_ALIGN4_HI(EM_BLE_ADVDATATXBUF_OFFSET + EM_BLE_ADVDATATXBUF_NB * EM_BLE_ADVDATATXBUF_SIZE);//EM_BLE_ADVDATATXBUF_END
    em_ble_base_address_table_9 = CO_ALIGN4_HI(EM_BLE_AUXCONNECTREQTXBUF_OFFSET + EM_BLE_AUXCONNECTREQTXBUF_NB * EM_BLE_AUXCONNECTREQTXBUF_SIZE); //EM_BLE_AUXCONNECTREQTXBUF_END
    em_ble_base_address_table_10 = CO_ALIGN4_HI(EM_BLE_DATARXBUF_OFFSET + EM_BLE_DATARXBUF_NB * EM_BLE_DATARXBUF_SIZE);//EM_BLE_DATARXBUF_END
#if 0
    rom_env.stack_printf("em_ble_base_address_table_0=0x%x\n", em_ble_base_address_table_0);
    rom_env.stack_printf("em_ble_base_address_table_1=0x%x\n", em_ble_base_address_table_1);
    rom_env.stack_printf("em_ble_base_address_table_2=0x%x\n", em_ble_base_address_table_2);
    rom_env.stack_printf("em_ble_base_address_table_3=0x%x\n", em_ble_base_address_table_3);
    rom_env.stack_printf("em_ble_base_address_table_4=0x%x\n", em_ble_base_address_table_4);
    rom_env.stack_printf("em_ble_base_address_table_5=0x%x\n", em_ble_base_address_table_5);
    rom_env.stack_printf("em_ble_base_address_table_6=0x%x\n", em_ble_base_address_table_6);
    rom_env.stack_printf("em_ble_base_address_table_7=0x%x\n", em_ble_base_address_table_7);
    rom_env.stack_printf("em_ble_base_address_table_8=0x%x\n", em_ble_base_address_table_8);
    rom_env.stack_printf("em_ble_base_address_table_9=0x%x\n", em_ble_base_address_table_9);
    rom_env.stack_printf("em_ble_base_address_table_10=0x%x\n", em_ble_base_address_table_10);

    rom_env.stack_printf("EM_BASE_ADDR:%#x \r\n",EM_BASE_ADDR);
    rom_env.stack_printf("EM_ET_OFFSET:%#x EM_ET_END:%#x\r\n",EM_ET_OFFSET, EM_ET_END);
    /// Frequency table area definition
    rom_env.stack_printf("EM_FT_OFFSET:%#x EM_FT_END:%#x\r\n",EM_FT_OFFSET, EM_FT_END);
    rom_env.stack_printf("EM_BLE_CS_OFFSET:%#x EM_BLE_CS_END:%#x\r\n",EM_BLE_CS_OFFSET, (EM_BLE_CS_OFFSET + EM_BLE_CS_NB * REG_EM_BLE_CS_SIZE));
    /// White list area definition
    rom_env.stack_printf("EM_BLE_WPAL_OFFSET:%#x EM_BLE_WPAL_END:%#x\r\n",EM_BLE_WPAL_OFFSET, (EM_BLE_WPAL_OFFSET + EM_BLE_WL_SIZE));
    /// Resolving list area definition
    rom_env.stack_printf("EM_BLE_RAL_OFFSET:%#x EM_BLE_RAL_END:%#x\r\n",EM_BLE_RAL_OFFSET,  (EM_BLE_RAL_OFFSET + EM_BLE_RAL_SIZE));
    /// RX Descriptors area definition
    rom_env.stack_printf("EM_BLE_RX_DESC_OFFSET:%#x EM_BLE_RX_DESC_END:%#x\r\n",EM_BLE_RX_DESC_OFFSET, (EM_BLE_RX_DESC_OFFSET + EM_BLE_RX_DESC_NB * REG_EM_BLE_RX_DESC_SIZE));
    // TX Descriptors area definition
    rom_env.stack_printf("EM_BLE_TX_DESC_OFFSET:%#x EM_BLE_TX_DESC_END:%#x\r\n",EM_BLE_TX_DESC_OFFSET, (EM_BLE_TX_DESC_OFFSET + EM_BLE_TX_DESC_NB * REG_EM_BLE_TX_DESC_SIZE));
    // LLCP TX BUFFERS
    rom_env.stack_printf("EM_BLE_LLCPTXBUF_OFFSET:%#x EM_BLE_LLCPTXBUF_END:%#x\r\n",EM_BLE_LLCPTXBUF_OFFSET, (EM_BLE_LLCPTXBUF_OFFSET + EM_BLE_LLCPTXBUF_NB * EM_BLE_LLCPTXBUF_SIZE));
    //ADV EXTENDED HEADERS TX BUFFER
    rom_env.stack_printf("EM_BLE_ADVEXTHDRTXBUF_OFFSET:%#x EM_BLE_ADVEXTHDRTXBUF_END:%#x\r\n",EM_BLE_ADVEXTHDRTXBUF_OFFSET, (EM_BLE_ADVEXTHDRTXBUF_OFFSET + EM_BLE_ADVEXTHDRTXBUF_NB * EM_BLE_ADVEXTHDRTXBUF_SIZE));
    //ADVERTISING DATA TX BUFFERS
    rom_env.stack_printf("EM_BLE_ADVDATATXBUF_OFFSET:%#x EM_BLE_ADVDATATXBUF_END:%#x\r\n",EM_BLE_ADVDATATXBUF_OFFSET, (EM_BLE_ADVDATATXBUF_OFFSET + EM_BLE_ADVDATATXBUF_NB * EM_BLE_ADVDATATXBUF_SIZE));
    // Aux Connect Req TX buffer area definition
    rom_env.stack_printf("EM_BLE_AUXCONNECTREQTXBUF_OFFSET:%#x EM_BLE_AUXCONNECTREQTXBUF_END:%#x\r\n",EM_BLE_AUXCONNECTREQTXBUF_OFFSET, (EM_BLE_AUXCONNECTREQTXBUF_OFFSET + EM_BLE_AUXCONNECTREQTXBUF_NB * EM_BLE_AUXCONNECTREQTXBUF_SIZE));
    // ACL RX BUFFERS
    rom_env.stack_printf("EM_BLE_DATARXBUF_OFFSET:%#x EM_BLE_DATARXBUF_END:%#x\r\n",EM_BLE_DATARXBUF_OFFSET, (EM_BLE_DATARXBUF_OFFSET + EM_BLE_DATARXBUF_NB * EM_BLE_DATARXBUF_SIZE));
    /// ACL TX buffers area definition
    rom_env.stack_printf("EM_BLE_ACLTXBUF_OFFSET:%#x EM_BLE_ACLTXBUF_END:%#x\r\n",EM_BLE_ACLTXBUF_OFFSET, (EM_BLE_ACLTXBUF_OFFSET + EM_BLE_ACLTXBUF_NB * EM_BLE_ACLTXBUF_SIZE));
#if (BLE_CIS | BLE_BIS)
    /// Hop Sequence Exchange memory area
    rom_env.stack_printf("EM_BLE_ISO_HOP_SEQ_OFFSET:%#x EM_BLE_ISO_HOP_SEQ_END:%#x\r\n",EM_BLE_ISO_HOP_SEQ_OFFSET, EM_BLE_ISO_HOP_SEQ_END);
    /// ISO TX/RX Descriptors
    rom_env.stack_printf("EM_BLE_ISO_DESC_OFFSET:%#x EM_BLE_ISO_DESC_END:%#x\r\n",EM_BLE_ISO_DESC_OFFSET, EM_BLE_ISO_DESC_END);
    /// ISO TX/RX DATA BUFFERS
    rom_env.stack_printf("EM_BLE_ISO_BUF_OFFSET:%#x EM_BLE_ISO_BUF_END:%#x\r\n",EM_BLE_ISO_BUF_OFFSET, EM_BLE_ISO_BUF_END);
    /// RX DESCRIPTORS FOR DIRECTION FINDING
#endif
    rom_env.stack_printf("EM_BLE_RX_CTE_DESC_OFFSET:%#x EM_BLE_RX_CTE_DESC_END:%#x\r\n",EM_BLE_RX_CTE_DESC_OFFSET, EM_BLE_RX_CTE_DESC_END);
    /// Area definition for Tx antenna IDs
    rom_env.stack_printf("EM_BLE_TX_ANTENNA_ID_OFFSET:%#x EM_BLE_TX_ANTENNA_ID_END:%#x\r\n",EM_BLE_TX_ANTENNA_ID_OFFSET, EM_BLE_TX_ANTENNA_ID_END);
    /// Area definition for Rx antenna IDs
    rom_env.stack_printf("EM_BLE_RX_ANTENNA_ID_OFFSET:%#x EM_BLE_RX_ANTENNA_ID_END:%#x\r\n",EM_BLE_RX_ANTENNA_ID_OFFSET, EM_BLE_RX_ANTENNA_ID_END);
    rom_env.stack_printf("EM_BLE_END:%#x \r\n",EM_BLE_END);

	rom_env.stack_printf("EM_BLE_CS_NB=%d REG_EM_BLE_CS_SIZE=%d  BLE_ACTIVITY_MAX=%d\n", EM_BLE_CS_NB, REG_EM_BLE_CS_SIZE, BLE_ACTIVITY_MAX);
	rom_env.stack_printf("BLE_WHITELIST_MAX=%d EM_BLE_WPAL_SIZE=%d \n", BLE_WHITELIST_MAX, EM_BLE_WL_SIZE);
	rom_env.stack_printf("BLE_RESOL_ADDR_LIST_MAX=%d EM_BLE_RAL_SIZE=%d \n", BLE_RESOL_ADDR_LIST_MAX, EM_BLE_RAL_SIZE);
	rom_env.stack_printf("EM_BLE_RX_DESC_NB=%d REG_EM_BLE_RX_DESC_SIZE=%d \n", EM_BLE_RX_DESC_NB, REG_EM_BLE_RX_DESC_SIZE);
	rom_env.stack_printf("EM_BLE_TX_DESC_NB=%d REG_EM_BLE_TX_DESC_SIZE=%d \n", EM_BLE_TX_DESC_NB, REG_EM_BLE_TX_DESC_SIZE);
	rom_env.stack_printf("EM_BLE_LLCPTXBUF_NB=%d EM_BLE_LLCPTXBUF_SIZE=%d \n", EM_BLE_LLCPTXBUF_NB, EM_BLE_LLCPTXBUF_SIZE);
	rom_env.stack_printf("EM_BLE_ADVEXTHDRTXBUF_NB=%d EM_BLE_ADVEXTHDRTXBUF_SIZE=%d \n", EM_BLE_ADVEXTHDRTXBUF_NB, EM_BLE_ADVEXTHDRTXBUF_SIZE);
	rom_env.stack_printf("EM_BLE_ADVDATATXBUF_NB=%d EM_BLE_ADVDATATXBUF_SIZE=%d \n", EM_BLE_ADVDATATXBUF_NB, EM_BLE_ADVDATATXBUF_SIZE);
	rom_env.stack_printf("EM_BLE_AUXCONNECTREQTXBUF_NB=%d EM_BLE_AUXCONNECTREQTXBUF_SIZE=%d \n", EM_BLE_AUXCONNECTREQTXBUF_NB, EM_BLE_AUXCONNECTREQTXBUF_SIZE);
	rom_env.stack_printf("EM_BLE_DATARXBUF_NB=%d EM_BLE_DATARXBUF_SIZE=%d \n", EM_BLE_DATARXBUF_NB, EM_BLE_DATARXBUF_SIZE);
	rom_env.stack_printf("EM_BLE_ACLTXBUF_NB=%d EM_BLE_ACLTXBUF_SIZE=%d \n", EM_BLE_ACLTXBUF_NB, EM_BLE_ACLTXBUF_SIZE);
#endif
// rom_env.stack_printf("EM_BLE_END:%#x \r\n",EM_BLE_END);
}

void ip_err_handler(uint32_t err)
{
    rom_env.stack_printf("ble_errortypestat:%x\r\n",err);
    while (1);
}

/// Variable storing the reason of platform reset
uint32_t error = RESET_NO_ERROR;
void platform_reset(uint32_t error)
{
    rom_env.stack_printf("platform_reset error=%x\n", error);
}

#if (CONFIG_XMBOX_RC || NOT_DISCONN_WITH_LATENCY)
extern __RAM_CODE uint8_t rom_lld_con_param_update(uint8_t link_id, uint8_t win_size, uint16_t win_off,
                                uint16_t interval, uint16_t latency,uint16_t timeout, uint16_t instant);
#endif // (CONFIG_XMBOX_RC || NOT_DISCONN_WITH_LATENCY)

__RAM_CODE  bool rom_lld_rxdesc_buf_ready(uint16_t em_ptr)
{

    bool assign = false;
    #if 0
    if(lld_env.rxdesc_data_ptr_bf != 0)
    {
        uint8_t rxdesc_idx = co_ctz(lld_env.rxdesc_data_ptr_bf);
        ASSERT_ERR(em_ptr != 0);

        //rom_env.stack_printf("<<< buf_ready 0x%x,rxdesc_idx 0x%x\r\n",em_ptr,rxdesc_idx);
        // link to the descriptor
        em_ble_rxdataptr_setf(rxdesc_idx, em_ptr);
        // mark that rx_descriptor is ready for a proper data reception
        lld_env.rxdesc_data_ptr_bf &= ~CO_BIT(rxdesc_idx);

        assign = true;
    }
    #endif
    return (assign);
}

extern void rom_lld_adv_evt_start_cbk(struct sch_arb_elt_tag* evt);
#if (ADV_LOW_POWER)
extern void rom_rwip_wakeup_end(void);
#endif // (ADV_LOW_POWER)
#if !(BLE_HOST_PRESENT)
void rwble_hl_init(uint8_t init_type)
{
}
#endif // !(BLE_HOST_PRESENT)

void __host_rw_area_init(uint32_t rw_addr)
{
    //rw area address base
    uint8_t *src = (uint8_t*)rw_addr;
    extern unsigned long Region$$Table$$Base;
    extern unsigned long Region$$Table$$Limit;
    extern unsigned long HEAP;
	//uint8_t *RAMCODEsrc = (uint8_t*)0x1100e924;
	//uint8_t *RAMCODEdes = (uint8_t*)0x10000100;
	
    uint8_t *ptr = (uint8_t*)&Region$$Table$$Base;
    uint8_t *ptr_limit = (uint8_t*)&Region$$Table$$Limit;
    uint8_t *ptr_heap = (uint8_t*)&HEAP;
    uint32_t size = (ptr_heap - src);

//    rom_env.stack_printf("Heap 0x%x,size 0x%x\r\n",ptr_heap,size);
//    rom_env.stack_printf("base 0x%x,limit 0x%x\r\n",ptr,ptr_limit);
//    rom_env.stack_printf("src 0x%x,ptr_limit 0x%x,size 0x%x\r\n",src,ptr_limit,size);
    memcpy(src,ptr_limit,size);
	//memcpy(RAMCODEdes,RAMCODEsrc,0x000005f8);
}

 void co_random_init(uint32_t seed)
{
    srand(seed);
}

/**
 ****************************************************************************************
 * @brief Function to get an 8 bit random number.
 * @return Random byte value.
 ****************************************************************************************
 */
 uint8_t co_rand_byte(void)
{
    return (uint8_t)(rand() & 0xFF);
}

/**
 ****************************************************************************************
 * @brief Function to get an 16 bit random number.
 * @return Random half word value.
 ****************************************************************************************
 */
 uint16_t co_rand_hword(void)
{
    return (uint16_t)(rand() & 0xFFFF);
}

/**
 ****************************************************************************************
 * @brief Function to get an 32 bit random number.
 * @return Random word value.
 ****************************************************************************************
 */
 uint32_t co_rand_word(void)
{
    return (uint32_t)rand();
}

void rom_env_init(void)
{
    // uint32_t *ptr = (uint32_t *)(0x10000800);
    // memset(ptr, 0 ,0x10001300-0x10000800);
    __host_rw_area_init(0x10001400);
    rom_env.platform_reset = platform_reset;
#if (BLE_HOST_PRESENT)
    rom_env.gapc_get_conidx = gapc_get_conidx;

#endif // (BLE_HOST_PRESENT)
    rom_env.rwble_hl_init = rwble_hl_init;
    rom_env.rom_hci_command_llc_handler = rom_hci_command_llc_handler;
    rom_env.rom_TASK_DESC_LLC = &rom_TASK_DESC_LLC;
    rom_env.rom_llcp_pdu_handler = rom_llcp_pdu_handler;
    rom_env.ecc_init = ecc_init;
    rom_env.llm_init = llm_init;
    rom_env.llm_le_features_get = llm_le_features_get;
    rom_env.llm_master_ch_map_get = llm_master_ch_map_get;
    rom_env.llm_le_evt_mask_check = llm_le_evt_mask_check;
    rom_env.llm_plan_elt_get = llm_plan_elt_get;
    rom_env.llm_link_disc = llm_link_disc;
    rom_env.llm_rx_path_comp_get = llm_rx_path_comp_get;
    rom_env.hci_init = hci_init;
    rom_env.hci_send_2_host = hci_send_2_host;
    rom_env.stack_mem_init = stack_mem_init;
    rom_env.stack_mem_co_buf_init = stack_mem_co_buf_init;
//    rom_env.stack_printf = printf;
    rom_env.ip_err_handler = ip_err_handler;
    rom_env.llc_disconnect = llc_disconnect;
    rom_env.llc_init_term_proc = llc_init_term_proc;
    rom_env.clck_rc32k = true;
#if (BLE_CENTRAL)
    // configuration BLE_CENTRAL and BLE_PERIPHERAL.
    rom_env.enable_activity_num     = (CFG_CON+3);
    //This value needs to be configured to 2. The buf is recycled the next time the data is set.
    rom_env.enable_adv_activity_num = 0;
    rom_env.adv_buf_num             = 2;     //adv data, scan rsp
    rom_env.max_adv_buffer_size     = 40;
    rom_env.em_ble_rx_buf_num       = (CFG_CON+4);
    rom_env.max_rx_buffer_size      = 260 ;
    rom_env.em_ble_tx_buf_num       = BLE_ACL_BUF_NB_TX;
    rom_env.max_tx_buffer_size      = 256 ;
#else
    //configuration BLE_PERIPHERAL
    rom_env.enable_activity_num     = (CFG_CON+1);
    //This value needs to be configured to 2. The buf is recycled the next time the data is set.
    rom_env.enable_adv_activity_num = 0;
    rom_env.adv_buf_num             = 2;     //adv data, scan rsp
    rom_env.max_adv_buffer_size     = 40;
    rom_env.em_ble_rx_buf_num       = (CFG_CON+4); // 配置为: CFG_CON+4, 代码会挂掉!
    rom_env.max_rx_buffer_size      = 260 ;
    rom_env.em_ble_tx_buf_num       = BLE_ACL_BUF_NB_TX;
    rom_env.max_tx_buffer_size      = 256 ;
#endif

#if (BLE_HOST_PRESENT)
    rom_env.co_buf_big_nb           = CO_BUF_BIG_NB;
    rom_env.co_buf_small_nb         = CO_BUF_SMALL_NB;
#endif // (BLE_HOST_PRESENT)
    em_ble_generate_base_address_table();
 

    rom_env.rom_TASK_DESC_LLC->msg_handler_tab = llc_msg_handler_tab;
    rom_env.rom_TASK_DESC_LLC->state =  rom_llc_state;
    rom_env.rom_TASK_DESC_LLC->idx_max = LLC_IDX_MAX;

    rom_env.rom_TASK_DESC_LLC->msg_cnt = ARRAY_LEN(llc_msg_handler_tab);

    #if (CONFIG_XMBOX_RC || NOT_DISCONN_WITH_LATENCY)
    PATCH_FUN[LLD_CON_PARAM_UPDATE_ID] = rom_lld_con_param_update;
    #endif // (CONFIG_XMBOX_RC || NOT_DISCONN_WITH_LATENCY)

#if (ADV_LOW_POWER)
    PATCH_FUN[RWIP_WAKEUP_END_ID]       = rom_rwip_wakeup_end;
#endif // (ADV_LOW_POWER)
    PATCH_FUN[LLD_ADV_EVT_START_CBK_ID] = rom_lld_adv_evt_start_cbk;
    // extern void rom_lld_init(uint8_t init_type);
    // PATCH_FUN[LLD_INIT_ID]       = rom_lld_init;

#if (SCAN_PERFORMANCE)
    extern void rom_lld_scan_evt_start_cbk(struct sch_arb_elt_tag* evt);
    PATCH_FUN[LLD_SCAN_EVT_START_CBK_ID] = rom_lld_scan_evt_start_cbk;
#endif // (SCAN_PERFORMANCE)

    extern void rom_lld_con_rx(uint8_t link_id, uint32_t timestamp);
    PATCH_FUN[LLD_CON_RX_ID]       = rom_lld_con_rx;

    extern void __RAM_CODE rom_lld_con_evt_start_cbk(struct sch_arb_elt_tag* evt);
    PATCH_FUN[LLD_CON_EVT_START_CBK_ID] = rom_lld_con_evt_start_cbk;

    extern void __RAM_CODE rom_lld_con_frm_isr(uint8_t link_id, uint32_t timestamp, bool abort);
    PATCH_FUN[LLD_CON_FRM_ISR_ID] = rom_lld_con_frm_isr;

    extern void rom_lld_adv_frm_isr(uint8_t act_id, uint32_t timestamp, bool abort);
    PATCH_FUN[LLD_ADV_FRM_ISR_ID] = rom_lld_adv_frm_isr;
#if (RWIP_AES_ENCRYPT)
    extern void rom_rwip_aes_encrypt(const uint8_t *key, const uint8_t* val);
    PATCH_FUN[RWIP_AES_ENCRYPT_ID] = rom_rwip_aes_encrypt;

    extern void rom_aes_encrypt(const uint8_t* key, const uint8_t *val, bool copy, void* res_cb, uint32_t src_info);
    PATCH_FUN[AES_ENCRYPT_ID] = rom_aes_encrypt;

#endif // (RWIP_AES_ENCRYPT)
    // extern uint8_t rom_llc_start(uint8_t link_id, struct llc_init_parameters *con_params);
    // PATCH_FUN[LLC_START_ID] = rom_llc_start;

    PATCH_FUN[LLD_RXDESC_BUF_READY_ID] = rom_lld_rxdesc_buf_ready;

    extern void rom_sch_arb_event_start_isr(void);
    PATCH_FUN[SCH_ARB_EVENT_START_ISR_ID] = rom_sch_arb_event_start_isr;
}
