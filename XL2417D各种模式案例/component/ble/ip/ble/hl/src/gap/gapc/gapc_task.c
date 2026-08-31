/**
 ****************************************************************************************
 *
 * @file gapc_task.c
 *
 * @brief Generic Access Profile Controller Task implementation.
 *
 * Copyright (C) RivieraWaves 2009-2016
 *
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @addtogroup GAPC_TASK Generic Access Profile Controller Task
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

#include "co_math.h"
#include "co_utils.h"        // core utility functions

#include "gap.h"
#include "gapc_int.h"

#include "gapm.h"
#include "gapm_msg.h"


#include "hci.h"
#include "ke_timer.h"

#include <string.h>  // for memset and memcopy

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

/*
 * LOCAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */


/*
 * EXPORTED FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

// function handlers present in gapc.c module
extern int gapc_connection_cfm_handler(ke_msg_id_t const msgid, struct gapc_connection_cfm *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_disconnect.c module
extern int gapc_disconnect_cmd_handler(ke_msg_id_t const msgid, struct gapc_disconnect_cmd *param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_disconnect_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_con_disc_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_disc_cmp_evt const *cmp_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_con_up.c module
extern int gapc_param_update_cmd_handler(ke_msg_id_t const msgid, struct  gapc_param_update_cmd *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_param_update_cfm_handler(ke_msg_id_t const msgid, struct gapc_param_update_cfm const *cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_set_pref_slave_evt_dur_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_pref_slave_evt_dur_cmd *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_set_pref_slave_latency_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_pref_slave_latency_cmd *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_set_max_rx_size_and_time_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_max_rx_size_and_time_cmd *p_param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#if (BLE_PERIPHERAL)
extern int hci_vs_set_pref_slave_latency_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_vs_set_pref_slave_evt_dur_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif // (BLE_PERIPHERAL)
extern int hci_vs_set_max_rx_size_and_time_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_con_update_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_con_update_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_con_update_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_rem_con_param_req_evt_handler(ke_msg_id_t const msgid, struct hci_le_rem_con_param_req_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_smp.c module
extern int gapc_bond_cmd_handler(ke_msg_id_t const msgid, struct  gapc_bond_cmd *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_bond_cfm_handler(ke_msg_id_t const msgid, struct gapc_bond_cfm *cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_encrypt_cmd_handler(ke_msg_id_t const msgid, struct  gapc_encrypt_cmd *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);

#if (BLE_PERIPHERAL)
extern int gapc_encrypt_cfm_handler(ke_msg_id_t const msgid, struct gapc_encrypt_cfm *cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_security_cmd_handler(ke_msg_id_t const msgid, struct  gapc_security_cmd *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif // (BLE_PERIPHERAL)

extern int gapm_smpc_pub_key_ind_handler(ke_msg_id_t const msgid, struct gapm_pub_key_ind *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_gen_dh_key_ind_handler(ke_msg_id_t const msgid, struct gapm_gen_dh_key_ind *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_key_press_notification_cmd_handler(ke_msg_id_t const msgid, struct gapc_key_press_notif_cmd *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_smp_gapm_cmp_evt_handler(ke_msg_id_t const msgid, struct gapm_cmp_evt *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#if (BLE_CENTRAL)
extern int hci_le_en_enc_stat_evt_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif // (BLE_CENTRAL)
#if (BLE_PERIPHERAL)
extern int hci_le_ltk_request_evt_handler(ke_msg_id_t const msgid, struct hci_le_ltk_request_evt const *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif //(BLE_PERIPHERAL)
extern int hci_enc_chg_evt_handler(ke_msg_id_t const msgid, struct hci_enc_change_evt const *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_enc_key_refr_evt_handler(ke_msg_id_t const msgid, struct hci_enc_key_ref_cmp_evt const *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_past.c module
extern int gapc_cte_tx_cfg_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_tx_cfg_cmd *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_past_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *p_cmp_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_cte.c module
extern int gapc_per_adv_sync_trans_cmd_handler(ke_msg_id_t const msgid, struct gapc_per_adv_sync_trans_cmd *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_cte_rx_cfg_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_rx_cfg_cmd *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_cte_req_ctrl_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_req_ctrl_cmd *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_cte_rsp_ctrl_cmd_handler(ke_msg_id_t const msgid, struct gapc_cte_rsp_ctrl_cmd *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_cte_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *p_cmp_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_con_iq_report_evt_handler(ke_msg_id_t const msgid, struct hci_le_con_iq_report_evt const *p_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_info.c module.
extern int gapc_get_info_cmd_handler(ke_msg_id_t const msgid, struct gapc_get_info_cmd *param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_rd_rem_ver_info_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_rd_rem_ver_info_cmp_evt const *cmp_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_rd_rem_feats_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_rd_rem_feats_cmd_cmp_evt const *cmp_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_rd_rssi_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_rd_rssi_cmd_cmp_evt const *cmp_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_rd_chnl_map_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_rd_chnl_map_cmd_cmp_evt const *cmp_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_rd_phy_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_rd_phy_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_rd_auth_payl_to_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_rd_auth_payl_to_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_rem_info_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_ch_sel_algo_evt_handler(uint16_t opcode, struct hci_le_ch_sel_algo_evt const *p_evt);

// function handlers present in gapc_phy_up.c module.
extern int gapc_set_phy_cmd_handler(ke_msg_id_t const msgid, struct gapc_set_phy_cmd *param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_phy_upd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_phy_upd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_set_phy_cmd_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_dle.c module.
extern int hci_le_set_data_len_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_basic_conhdl_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_set_le_pkt_size_handler(ke_msg_id_t const msgid, struct gapc_set_le_pkt_size_cmd *param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_data_len_chg_evt_handler(ke_msg_id_t const msgid, struct hci_le_data_len_chg_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_le_ping.c module.
extern int gapc_set_le_ping_to_handler(ke_msg_id_t const msgid, struct gapc_set_le_ping_to_cmd *param, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_auth_payl_to_exp_evt_handler(ke_msg_id_t const msgid, struct hci_auth_payl_to_exp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_wr_auth_payl_to_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_wr_auth_payl_to_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);

// function handlers present in gapc_svc.c module.
extern int gapc_svc_gapc_get_dev_info_cfm_handler(ke_msg_id_t const msgid, struct gapc_get_dev_info_cfm const *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_svc_gapc_set_dev_info_cfm_handler(ke_msg_id_t const msgid, struct gapc_set_dev_info_cfm const *p_cfm, ke_task_id_t const dest_id, ke_task_id_t const src_id);

#if (BLE_GATT_CLI)
// function handlers present in gapc_cli.c module.
extern int gapc_cli_feat_en_cmd_handler(ke_msg_id_t const msgid, struct gapc_operation_cmd *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif // (BLE_GATT_CLI)

#if (BLE_PWR_CTRL)
// function handlers present in gapc_pwr_ctrl.c module.
extern int gapc_tx_pwr_report_ctrl_cmd_handler(ke_msg_id_t const msgid, gapc_tx_pwr_report_ctrl_cmd_t *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gapc_path_loss_ctrl_cmd_handler(ke_msg_id_t const msgid, gapc_path_loss_ctrl_cmd_t *p_cmd, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_enh_rd_tx_pwr_lvl_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_enh_rd_tx_pwr_lvl_cmd_cmp_evt const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_rd_remote_tx_pwr_lvl_stat_event_handler(ke_msg_id_t const msgid, struct hci_cmd_stat_event const *event, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_tx_power_rep_evt_handler(ke_msg_id_t const msgid, struct hci_le_tx_power_rep_evt const *p_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_set_path_loss_param_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_set_path_loss_rep_param_cmd_cmp_evt const *p_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_set_path_loss_en_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_set_path_loss_rep_en_cmd_cmp_evt const *p_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_set_tx_pwr_rep_en_cmd_cmp_evt_handler(ke_msg_id_t const msgid, struct hci_le_set_tx_power_rep_en_cmd_cmp_evt const *p_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int hci_le_path_loss_threshold_evt_handler(ke_msg_id_t const msgid, struct hci_le_path_loss_threshold_evt const *p_evt, ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif // (BLE_PWR_CTRL)

/*
 * HCI HANDLER DEFINITIONS
 ****************************************************************************************
 */

/// The message handlers for HCI command complete events
__STATIC const struct ke_msg_handler hci_cmd_cmp_event_handler_tab[] =
{
#if (MIN_STACK)
    { HCI_RD_RSSI_CMD_OPCODE,                        (ke_msg_func_t) hci_rd_rssi_cmd_cmp_evt_handler                     },
    { HCI_LE_RD_CHNL_MAP_CMD_OPCODE,                 (ke_msg_func_t) hci_rd_chnl_map_cmd_cmp_evt_handler                 },

    { HCI_RD_AUTH_PAYL_TO_CMD_OPCODE,                (ke_msg_func_t) hci_rd_auth_payl_to_cmd_cmp_evt_handler             },
#endif // (MIN_STACK)
    #if (BLE_LLC_PING_PRESENT)
    { HCI_WR_AUTH_PAYL_TO_CMD_OPCODE,                (ke_msg_func_t) hci_wr_auth_payl_to_cmd_cmp_evt_handler             },
    #endif // (BLE_LLC_PING_PRESENT)
	#if (BLE_DL_UPD_PRESENT)
    { HCI_LE_SET_DATA_LEN_CMD_OPCODE,                (ke_msg_func_t) hci_le_set_data_len_cmd_cmp_evt_handler             },
	#endif
#if (MIN_STACK)
    { HCI_LE_RD_PHY_CMD_OPCODE,                      (ke_msg_func_t) hci_le_rd_phy_cmd_cmp_evt_handler                   },
#endif // (MIN_STACK)
    #if (BLE_PERIPHERAL)
    { HCI_LE_LTK_REQ_REPLY_CMD_OPCODE,               (ke_msg_func_t) ke_msg_discard                                      },
    { HCI_LE_LTK_REQ_NEG_REPLY_CMD_OPCODE,           (ke_msg_func_t) ke_msg_discard                                      },
#if (MIN_STACK)
    { HCI_VS_SET_PREF_SLAVE_LATENCY_CMD_OPCODE,      (ke_msg_func_t) hci_vs_set_pref_slave_latency_cmd_cmp_evt_handler   },
    { HCI_VS_SET_PREF_SLAVE_EVT_DUR_CMD_OPCODE,      (ke_msg_func_t) hci_vs_set_pref_slave_evt_dur_cmd_cmp_evt_handler   },
#endif // (MIN_STACK)
    #endif //(BLE_PERIPHERAL)
	#if (BLE_DL_UPD_PRESENT)
    { HCI_VS_SET_MAX_RX_SIZE_AND_TIME_CMD_OPCODE,    (ke_msg_func_t) hci_vs_set_max_rx_size_and_time_cmd_cmp_evt_handler },
	#endif
	#if (BLE_PER_ADV_PRESENT)
    { HCI_LE_PER_ADV_SET_INFO_TRANSF_CMD_OPCODE,     (ke_msg_func_t) hci_past_cmd_cmp_evt_handler                        },
    { HCI_LE_PER_ADV_SYNC_TRANSF_CMD_OPCODE,         (ke_msg_func_t) hci_past_cmd_cmp_evt_handler                        },
	#endif
    #if(BLE_AOA | BLE_AOD)
    { HCI_LE_SET_CON_CTE_TX_PARAM_CMD_OPCODE,        (ke_msg_func_t) hci_cte_cmd_cmp_evt_handler                         },
    { HCI_LE_SET_CON_CTE_RX_PARAM_CMD_OPCODE,        (ke_msg_func_t) hci_cte_cmd_cmp_evt_handler                         },
    { HCI_LE_CON_CTE_REQ_EN_CMD_OPCODE,              (ke_msg_func_t) hci_cte_cmd_cmp_evt_handler                         },
    { HCI_LE_CON_CTE_RSP_EN_CMD_OPCODE,              (ke_msg_func_t) hci_cte_cmd_cmp_evt_handler                         },
    #endif // (BLE_AOA | BLE_AOD)

    #if (BLE_PWR_CTRL)
    { HCI_LE_ENH_RD_TX_PWR_LVL_CMD_OPCODE,           (ke_msg_func_t) hci_le_enh_rd_tx_pwr_lvl_cmd_cmp_evt_handler        },
    { HCI_LE_SET_PATH_LOSS_REP_PARAM_CMD_OPCODE,     (ke_msg_func_t) hci_le_set_path_loss_param_cmd_cmp_evt_handler      },
    { HCI_LE_SET_PATH_LOSS_REP_EN_CMD_OPCODE,        (ke_msg_func_t) hci_le_set_path_loss_en_cmd_cmp_evt_handler         },
    { HCI_LE_SET_TX_POWER_REP_EN_CMD_OPCODE,         (ke_msg_func_t) hci_le_set_tx_pwr_rep_en_cmd_cmp_evt_handler        },
    #endif // (BLE_PWR_CTRL)
};


/// The message handlers for HCI LE events
__STATIC const struct ke_msg_handler hci_cmd_stat_event_handler_tab[] =
{
    { HCI_DISCONNECT_CMD_OPCODE,                    (ke_msg_func_t) hci_disconnect_cmd_stat_event_handler              },
    { HCI_RD_REM_VER_INFO_CMD_OPCODE,               (ke_msg_func_t) hci_rem_info_cmd_stat_event_handler                },
    { HCI_LE_RD_REM_FEATS_CMD_OPCODE,               (ke_msg_func_t) hci_rem_info_cmd_stat_event_handler                },
    { HCI_LE_CON_UPDATE_CMD_OPCODE,                 (ke_msg_func_t) hci_le_con_update_cmd_stat_event_handler           },
	
	#if (BLE_PHY_UP_PRESENT)
    { HCI_LE_SET_PHY_CMD_OPCODE,                    (ke_msg_func_t) hci_le_set_phy_cmd_stat_event_handler              },
	#endif //(BLE_PHY_UP_PRESENT)
	
    #if (BLE_CENTRAL)
    { HCI_LE_EN_ENC_CMD_OPCODE,                     (ke_msg_func_t) hci_le_en_enc_stat_evt_handler                     },
    #endif //(BLE_CENTRAL)

    #if (BLE_PWR_CTRL)
    { HCI_LE_RD_REMOTE_TX_PWR_LVL_CMD_OPCODE,       (ke_msg_func_t) hci_le_rd_remote_tx_pwr_lvl_stat_event_handler     },
    #endif // (BLE_PWR_CTRL)
};


/// The message handlers for HCI LE events
__STATIC const struct ke_msg_handler hci_le_event_handler_tab[] =
{
    { HCI_LE_RD_REM_FEATS_CMP_EVT_SUBCODE,           (ke_msg_func_t) hci_le_rd_rem_feats_cmp_evt_handler               },
    { HCI_LE_CON_UPDATE_CMP_EVT_SUBCODE,             (ke_msg_func_t) hci_le_con_update_cmp_evt_handler                 },
    { HCI_LE_REM_CON_PARAM_REQ_EVT_SUBCODE,          (ke_msg_func_t) hci_le_rem_con_param_req_evt_handler              },
	#if (BLE_DL_UPD_PRESENT)
    { HCI_LE_DATA_LEN_CHG_EVT_SUBCODE,               (ke_msg_func_t) hci_le_data_len_chg_evt_handler                   },
	#endif
	
	#if (BLE_PHY_UP_PRESENT)
    { HCI_LE_PHY_UPD_CMP_EVT_SUBCODE,                (ke_msg_func_t) hci_le_phy_upd_cmp_evt_handler                    },
	#endif //(BLE_PHY_UP_PRESENT)
	
 	#if (MIN_STACK)   
    { HCI_LE_CH_SEL_ALGO_EVT_SUBCODE,                (ke_msg_func_t) hci_le_ch_sel_algo_evt_handler                    },
#endif // (MIN_STACK)
    #if (BLE_PERIPHERAL)
    #if (BLE_HOST_SUPPORT_SMP)
    { HCI_LE_LTK_REQUEST_EVT_SUBCODE,                (ke_msg_func_t) hci_le_ltk_request_evt_handler                    },
    #endif //(BLE_HOST_SUPPORT_SMP)
    #endif //(BLE_PERIPHERAL)

    #if(BLE_AOA | BLE_AOD)
    { HCI_LE_CON_IQ_REPORT_EVT_SUBCODE,              (ke_msg_func_t) hci_le_con_iq_report_evt_handler                  },
    #endif // (BLE_AOA | BLE_AOD)

    #if (BLE_PWR_CTRL)
    { HCI_LE_TX_POWER_REPORTING_EVT_SUBCODE,         (ke_msg_func_t) hci_le_tx_power_rep_evt_handler                   },
    { HCI_LE_PATH_LOSS_THRESHOLD_EVT_SUBCODE,        (ke_msg_func_t) hci_le_path_loss_threshold_evt_handler            },

    #endif // (BLE_PWR_CTRL)
};
/// The message handlers for HCI events
__STATIC const struct ke_msg_handler hci_event_handler_tab[] =
{
    { HCI_DISC_CMP_EVT_CODE,                         (ke_msg_func_t) hci_con_disc_cmp_evt_handler                      },
    { HCI_RD_REM_VER_INFO_CMP_EVT_CODE,              (ke_msg_func_t) hci_rd_rem_ver_info_cmp_evt_handler               },
    #if (BLE_LLC_PING_PRESENT)
    { HCI_AUTH_PAYL_TO_EXP_EVT_CODE,                 (ke_msg_func_t) hci_auth_payl_to_exp_evt_handler                  },
    #endif // (BLE_LLC_PING_PRESENT)
    #if (BLE_HOST_SUPPORT_SMP)
    { HCI_ENC_CHG_EVT_CODE,                          (ke_msg_func_t) hci_enc_chg_evt_handler                           },
    { HCI_ENC_KEY_REFRESH_CMP_EVT_CODE,              (ke_msg_func_t) hci_enc_key_refr_evt_handler                      },
    #endif
};



/**
 ****************************************************************************************
 * @brief Handles any HCI event
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAPC).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 __STATIC int gapc_hci_handler(ke_msg_id_t const msgid, void const* event, ke_task_id_t dest_id, ke_task_id_t src_id)
{
    int return_status = KE_MSG_CONSUMED;

    const struct ke_msg_handler* handler_tab = NULL;
    uint32_t tab_size = 0;

    switch(msgid)
    {
        case HCI_CMD_CMP_EVENT:
        {
            handler_tab = hci_cmd_cmp_event_handler_tab;
            tab_size    = sizeof(hci_cmd_cmp_event_handler_tab)/sizeof(hci_cmd_cmp_event_handler_tab[0]);
        }break;

        case HCI_CMD_STAT_EVENT:
        {
            handler_tab = hci_cmd_stat_event_handler_tab;
            tab_size    = sizeof(hci_cmd_stat_event_handler_tab)/sizeof(hci_cmd_stat_event_handler_tab[0]);
        }break;

        case HCI_LE_EVENT:
        {
            handler_tab = hci_le_event_handler_tab;
            tab_size    = sizeof(hci_le_event_handler_tab)/sizeof(hci_le_event_handler_tab[0]);
            // Get subcode at from message parameters (1st byte position)
            src_id      = *((uint8_t*)event);
        }break;
        case HCI_EVENT:
        {
            handler_tab = hci_event_handler_tab;
            tab_size    = sizeof(hci_event_handler_tab)/sizeof(hci_event_handler_tab[0]);
        }break;
        default:   /* should not occurs, nothing to do */ break;
    }

    // Check if there is a handler corresponding to the original command opcode
    for(int i = 0; i < tab_size; i++)
    {
        // Check if opcode matches
        if(handler_tab[i].id == src_id)
        {
            // Check if there is a handler function
            if(handler_tab[i].func != NULL)
            {
                // Call handler
                return_status = handler_tab[i].func(src_id, event, dest_id, src_id);
            }
            break;
        }
    }

    return return_status;
}


/*
 * TASK VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Default message handler
 *
 * @param[in] msgid     Id of the message received.
 * @param[in] param     Pointer to the parameters of the message.
 * @param[in] dest_id   ID of the receiving task instance (TASK_GAPM).
 * @param[in] src_id    ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
 __STATIC int gapc_default_msg_handler(ke_msg_id_t const msgid, void *event,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    // Check if it's a GAPC message and it's not sent to itself
    if (MSG_T(msgid) == TASK_ID_GAPC && (dest_id != src_id))
    {
        // prepare unknown message indication
        struct gapc_unknown_msg_ind* p_ind = KE_MSG_ALLOC(GAPC_UNKNOWN_MSG_IND,
                src_id, dest_id, gapc_unknown_msg_ind);

        p_ind->unknown_msg_id = msgid;

        // send event
        ke_msg_send(p_ind);

    }
    return (KE_MSG_CONSUMED);
}
/// The default message handlers
KE_MSG_HANDLER_TAB(gapc)
{
    #if (BLE_HOST_SUPPORT_SMP)
    // Note: all messages must be sorted in ID ascending order
    { GAPM_CMP_EVT,                                (ke_msg_func_t) gapc_smp_gapm_cmp_evt_handler              },
#if (MIN_STACK)
    // Pairing timers handler
    { GAPM_GEN_DH_KEY_IND,                         (ke_msg_func_t) gapc_gen_dh_key_ind_handler                },
#endif // (MIN_STACK)
#if (BLE_SEC_CON)
    { GAPM_PUB_KEY_IND,                            (ke_msg_func_t) gapm_smpc_pub_key_ind_handler              },
#endif // (BLE_SEC_CON)
    #endif //(BLE_HOST_SUPPORT_SMP)
    /* Set Bonding information */
    { GAPC_CONNECTION_CFM,                         (ke_msg_func_t) gapc_connection_cfm_handler                },

    /* Link management command */
    { GAPC_DISCONNECT_CMD,                         (ke_msg_func_t) gapc_disconnect_cmd_handler                },
#if (MIN_STACK)
    /* Peer device info */
    { GAPC_GET_INFO_CMD,                           (ke_msg_func_t) gapc_get_info_cmd_handler                  },
#endif // (MIN_STACK)
#if (OPEN_GAP_SERVER)
    /* Generic Access DB Management */
    { GAPC_GET_DEV_INFO_CFM,                       (ke_msg_func_t) gapc_svc_gapc_get_dev_info_cfm_handler     },
    { GAPC_SET_DEV_INFO_CFM,                       (ke_msg_func_t) gapc_svc_gapc_set_dev_info_cfm_handler     },
#endif // (OPEN_GAP_SERVER)
    // Update connection parameters
    { GAPC_PARAM_UPDATE_CMD,                       (ke_msg_func_t) gapc_param_update_cmd_handler              },
    { GAPC_PARAM_UPDATE_CFM,                       (ke_msg_func_t) gapc_param_update_cfm_handler              },
	#if (BLE_DL_UPD_PRESENT)
    // LE Data Length Extension
    { GAPC_SET_LE_PKT_SIZE_CMD,                    (ke_msg_func_t) gapc_set_le_pkt_size_handler               },
	#endif
    #if (BLE_LLC_PING_PRESENT)
    // LE Ping
    { GAPC_SET_LE_PING_TO_CMD,                     (ke_msg_func_t) gapc_set_le_ping_to_handler                },
    #endif // (BLE_LLC_PING_PRESENT)
	#if (BLE_PHY_UP_PRESENT)
    // LE Phy configuration
    { GAPC_SET_PHY_CMD,                            (ke_msg_func_t) gapc_set_phy_cmd_handler                   },
	#endif
#if (MIN_STACK)
    #if (BLE_PERIPHERAL)
    { GAPC_SET_PREF_SLAVE_LATENCY_CMD,             (ke_msg_func_t) gapc_set_pref_slave_latency_cmd_handler    },
    { GAPC_SET_PREF_SLAVE_EVT_DUR_CMD,             (ke_msg_func_t) gapc_set_pref_slave_evt_dur_cmd_handler    },
    #endif // (BLE_PERIPHERAL)

    { GAPC_SET_MAX_RX_SIZE_AND_TIME_CMD,           (ke_msg_func_t) gapc_set_max_rx_size_and_time_cmd_handler  },
#endif // (MIN_STACK)
    #if (BLE_HOST_SUPPORT_SMP)
    // Bonding procedure
    { GAPC_BOND_CMD,                               (ke_msg_func_t) gapc_bond_cmd_handler                      },
    { GAPC_BOND_CFM,                               (ke_msg_func_t) gapc_bond_cfm_handler                      },
	#if (MIN_STACK)
    // Pairing timers handler
    { GAPC_KEY_PRESS_NOTIFICATION_CMD,             (ke_msg_func_t) gapc_key_press_notification_cmd_handler    },
	#endif // (MIN_STACK)
	
    #if (BLE_PERIPHERAL)
    // Security Request procedure
    { GAPC_SECURITY_CMD,                           (ke_msg_func_t) gapc_security_cmd_handler                  },
    #endif // (BLE_PERIPHERAL)

    // Encryption procedure
    { GAPC_ENCRYPT_CMD,                            (ke_msg_func_t) gapc_encrypt_cmd_handler                   },

    #if (BLE_PERIPHERAL)
    { GAPC_ENCRYPT_CFM,                            (ke_msg_func_t) gapc_encrypt_cfm_handler                   },
    #endif // (BLE_PERIPHERAL)
    #endif // (BLE_HOST_SUPPORT_SMP)
	#if (BLE_PER_ADV_PRESENT)
    // Periodic Sync Transfer
    { GAPC_PER_ADV_SYNC_TRANS_CMD,                 (ke_msg_func_t) gapc_per_adv_sync_trans_cmd_handler        },
	#endif 
	
    #if (BLE_GATT_CLI)
    { GAPC_CLI_FEAT_EN_CMD,                        (ke_msg_func_t) gapc_cli_feat_en_cmd_handler               },
    #endif // (BLE_GATT_CLI)

    // Constant Tone Extension
    #if(BLE_AOA | BLE_AOD)
    { GAPC_CTE_TX_CFG_CMD,                         (ke_msg_func_t) gapc_cte_tx_cfg_cmd_handler                },
    { GAPC_CTE_RX_CFG_CMD,                         (ke_msg_func_t) gapc_cte_rx_cfg_cmd_handler                },
    { GAPC_CTE_REQ_CTRL_CMD,                       (ke_msg_func_t) gapc_cte_req_ctrl_cmd_handler              },
    { GAPC_CTE_RSP_CTRL_CMD,                       (ke_msg_func_t) gapc_cte_rsp_ctrl_cmd_handler              },
    #endif // (BLE_AOA | BLE_AOD)

    #if (BLE_PWR_CTRL)
    { GAPC_TX_PWR_REPORT_CTRL_CMD,                 (ke_msg_func_t) gapc_tx_pwr_report_ctrl_cmd_handler        },
    { GAPC_PATH_LOSS_CTRL_CMD,                     (ke_msg_func_t) gapc_path_loss_ctrl_cmd_handler            },
    #endif // (BLE_PWR_CTRL)

    { HCI_CMD_CMP_EVENT,                           (ke_msg_func_t) gapc_hci_handler                           },
    { HCI_CMD_STAT_EVENT,                          (ke_msg_func_t) gapc_hci_handler                           },
    { HCI_EVENT,                                   (ke_msg_func_t) gapc_hci_handler                           },
    { HCI_LE_EVENT,                                (ke_msg_func_t) gapc_hci_handler                           },

    { KE_MSG_DEFAULT_HANDLER,                      (ke_msg_func_t) gapc_default_msg_handler                   },
};


/// GAPC task instance.
ke_state_t gapc_state[GAPC_IDX_MAX];

/// GAP Manager task descriptor
const struct ke_task_desc TASK_DESC_GAPC = {gapc_msg_handler_tab, gapc_state, GAPC_IDX_MAX, ARRAY_LEN(gapc_msg_handler_tab)};


#endif // (BLE_CENTRAL || BLE_PERIPHERAL)

#endif //BLE_HOST_PRESENT
/// @} GAPC_TASK
