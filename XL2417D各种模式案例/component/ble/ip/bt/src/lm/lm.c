/**
 ****************************************************************************************
 *
 * @file lm.c
 *
 * @brief Definition of the functions used by the link manager
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup LM
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "rwip_config.h"    // stack configuration

#include <string.h>
#include "co_bt.h"          // BT standard definitions
#include "co_utils.h"
#include "co_math.h"

#include "ke_mem.h"             // kernel memory
#include "ke_timer.h"
#include "ke_event.h"
#include "ecc_p256.h"       // Elliptic curve calculation P256

#include "lm.h"          // link manager definitions
#include "lm_int.h"      // link manager internal definitions

#include "lc.h"          // link driver definitions
#include "ld.h"          // link driver definitions

#include "bt_util_sp.h"       // link manager simple pairing definitions

#if HCI_PRESENT
#include "hci.h"            // host controller interface
#endif //HCI_PRESENT


/*
 * DEFINES
 ****************************************************************************************
 */



/*
 * CONSTANTS DEFINITION
 *****************************************************************************************
 */

/// P-192 elliptic curve base point
__STATIC const lm_sp_p192_point lm_p192_base_point =
{
    { 0x00000000,
      {0x82FF1012,0xF4FF0AFD,0x43A18800,0x7CBF20EB,0xB03090F6,0x188DA80E} },
    { 0x00000000,
      {0x1e794811,0x73f977a1,0x6b24cdd5,0x631011ed,0xffc8da78,0x07192b95} },
    { 0x00000000,
      {0x00000001,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000} }
};

/// Debug Private key - from BT standard HCI (E.7.6.4 Write Simple Pairing Debug Mode Command)
__STATIC const uint32_t lm_debug_priv_key_192[PRIV_KEY_192_LEN/4]=
{
    0xf4a518ff,
    0x625ed2ef,
    0xcf0c142b,
    0x005df1d6,
    0x918ddc27,
    0x07915f86
};

/// Debug Public Key - from BT standard HCI (E.7.6.4 Write Simple Pairing Debug Mode Command)
__STATIC const uint32_t lm_debug_pub_key_192[PUB_KEY_192_LEN/4]=
{
    0x1125f8ed,
    0xd2809ea5,
    0xfe7e4329,
    0x586f9fc3,
    0x984421a6,
    0x15207009,

    0xb9f7ea25,
    0x7fca856f,
    0x9dbbaa85,
    0x9f79e4b5,
    0x1bc5bd00,
    0xb09d42b8,
};

/// Debug Private key - from BT standard HCI (E.7.6.4 Write Simple Pairing Debug Mode Command)
__STATIC const uint8_t lm_debug_priv_key_256[PRIV_KEY_256_LEN]=
{
    0xbd, 0x1a, 0x3c, 0xcd,
    0xa6, 0xb8, 0x99, 0x58,
    0x99, 0xb7, 0x40, 0xeb,
    0x7b, 0x60, 0xff, 0x4a,
    0x50, 0x3f, 0x10, 0xd2,
    0xe3, 0xb3, 0xc9, 0x74,
    0x38, 0x5f, 0xc5, 0xa3,
    0xd4, 0xf6, 0x49, 0x3f,
};

/// Debug Public Key - from BT standard HCI (E.7.6.4 Write Simple Pairing Debug Mode Command)
__STATIC const uint8_t lm_debug_pub_key_256[PUB_KEY_256_LEN]=
{
    0xe6, 0x9d, 0x35, 0x0e,
    0x48, 0x01, 0x03, 0xcc,
    0xdb, 0xfd, 0xf4, 0xac,
    0x11, 0x91, 0xf4, 0xef,
    0xb9, 0xa5, 0xf9, 0xe9,
    0xa7, 0x83, 0x2c, 0x5e,
    0x2c, 0xbe, 0x97, 0xf2,
    0xd2, 0x03, 0xb0, 0x20,

    0x8b, 0xd2, 0x89, 0x15,
    0xd0, 0x8e, 0x1c, 0x74,
    0x24, 0x30, 0xed, 0x8f,
    0xc2, 0x45, 0x63, 0x76,
    0x5c, 0x15, 0x52, 0x5a,
    0xbf, 0x9a, 0x32, 0x63,
    0x6d, 0xeb, 0x2a, 0x65,
    0x49, 0x9c, 0x80, 0xdc,

};


/*
 * GLOBAL VARIABLE DEFINITION
 *****************************************************************************************
 */

/// LM environment variable
struct lm_env_tag lm_env;

/// Environment to perform public key generation
__STATIC lm_sp_p192_comp_global_data* lm_sp_p192_pub_key_gen_data;


/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Handler for kernel event P192 Public Key Generation
 ****************************************************************************************
 */
__STATIC void ke_event_p192_pub_key_gen_handler(void)
{
    // Check that public key generation is still ongoing
    if(lm_sp_p192_pub_key_gen_data != NULL)
    {
        if(!(lm_dhkey_compare(lm_sp_p192_pub_key_gen_data) == LM_OPER_PENDING))
        {
            // Stop public key generation
            ke_event_clear(KE_EVENT_P192_PUB_KEY_GEN);

            // Get result
            memcpy((uint8_t *)&lm_env.pub_key_192[0], (uint8_t *)&lm_sp_p192_pub_key_gen_data->DH_Key.X.Number[0], PUB_KEY_192_LEN/2);
            memcpy((uint8_t *)&lm_env.pub_key_192[PUB_KEY_192_LEN/8], (uint8_t *)&lm_sp_p192_pub_key_gen_data->DH_Key.Y.Number[0], PUB_KEY_192_LEN/2);

            // Write public key to NVDS
            rwip_param.set(PARAM_ID_SP_PUBLIC_KEY_P192, PARAM_LEN_SP_PUBLIC_KEY_P192, (uint8_t *)&lm_env.pub_key_192[0]);

            // Release computation buffer
            ke_free(lm_sp_p192_pub_key_gen_data);
            lm_sp_p192_pub_key_gen_data = NULL;
        }
    }
}



/*
 * EXPORTED FUNCTION DEFINITIONS
 ****************************************************************************************
 */

void lm_init(bool reset)
{
    uint8_t local_name[BD_NAME_SIZE + 1];
    uint8_t length;

    if(reset)
    {
        // Check if a name is present
        if(lm_env.local_name != NULL)
        {
            // Free current name buffer
            ke_free(lm_env.local_name);
            lm_env.local_name = NULL;
        }

        // Check if a HCI Create Connection command is stored
        if(lm_env.create_con_cmd != NULL)
        {
            ke_msg_free(ke_param2msg(lm_env.create_con_cmd));
        }

        #if CSB_SUPPORT
        // Check if a HCI Truncated Page command is stored
        if(lm_env.trunc_page_cmd != NULL)
        {
            ke_msg_free(ke_param2msg(lm_env.trunc_page_cmd));
        }
        #endif //CSB_SUPPORT

        // Check if a HCI Remote Name Request command is stored
        if(lm_env.rem_name_req_cmd != NULL)
        {
            ke_msg_free(ke_param2msg(lm_env.rem_name_req_cmd));
        }

        // Check if public key generation is ongoing
        if(lm_sp_p192_pub_key_gen_data != NULL)
        {
            ke_free(lm_sp_p192_pub_key_gen_data);
        }

        // Clear AFH timer
        ke_timer_clear(LM_AFH_TO, TASK_LM);
    }

    memset(&lm_env, 0, sizeof(lm_env));

    // Initialize non-zero HCI configuration parameters
    lm_env.hci.con_accept_to = CON_ACCEPT_TO_DFT;
    lm_env.hci.page_to = PAGE_TO_DFT;
    lm_env.hci.inq_scan_intv = INQ_SCAN_INTV_DFT;
    lm_env.hci.inq_scan_win = INQ_SCAN_WIN_DFT;
    lm_env.hci.page_scan_intv = PAGE_SCAN_INTV_DFT;
    lm_env.hci.page_scan_win = PAGE_SCAN_WIN_DFT;
    lm_env.hci.page_scan_rep_mode = R1;
    lm_env.hci.inq_tx_pwr_lvl = INQ_TX_PWR_DBM_DFT;
    lm_env.hci.iac_lap.A[0] = GIAC_LAP_0;
    lm_env.hci.iac_lap.A[1] = GIAC_LAP_1;
    lm_env.hci.iac_lap.A[2] = GIAC_LAP_2;
    lm_env.sam_info.active_index = SAM_DISABLED;

    // Initialize Host channel classification
    memset(&lm_env.afh.host_ch_class.map[0], 0xFF, CHNL_MAP_LEN);
    memset(&lm_env.afh.master_ch_map.map[0], 0xFF, CHNL_MAP_LEN);
    lm_env.afh.master_ch_map.map[CHNL_MAP_LEN-1] &= ~(0x80);
    #if PCA_SUPPORT
    // For all devices that may use coarse clock adjustment recovery mode, the RF channel indices used for
    //  the synchronization train shall be marked as unused in the AFH_channel_map for logical links LM 4.1.14.1
    lm_env.afh.master_ch_map.map[SYNC_TRAIN_CHANNEL_0 >> 3] &= ~(1 << (SYNC_TRAIN_CHANNEL_0 & 0x7));
    lm_env.afh.master_ch_map.map[SYNC_TRAIN_CHANNEL_1 >> 3] &= ~(1 << (SYNC_TRAIN_CHANNEL_1 & 0x7));
    lm_env.afh.master_ch_map.map[SYNC_TRAIN_CHANNEL_2 >> 3] &= ~(1 << (SYNC_TRAIN_CHANNEL_2 & 0x7));
    #endif // PCA_SUPPORT

    // Local name)
    length = BD_NAME_SIZE;
    if(rwip_param.get(PARAM_ID_DEVICE_NAME, &length, &local_name[0]) == PARAM_OK)
    {
        // Allocate a buffer from Heap
        lm_env.local_name = ke_malloc(CO_ALIGN4_HI(length+1), KE_MEM_ENV);

        if(lm_env.local_name != NULL)
        {
            // Copy name to buffer
            memcpy(&lm_env.local_name[0], &local_name[0], length);
            lm_env.local_name[length] = '\0';

            // Lib functions strlen() has been found to use 32-bit memory accesses, so can perform read-access a few bytes beyond end of string
            DBG_MEM_INIT(&lm_env.local_name[length], CO_ALIGN4_HI(length+1) - length);
        }
    }
#ifdef BT_SIMULATION
    memcpy(lm_env.priv_key_192,(uint8_t*)&lm_debug_priv_key_192[0],PARAM_LEN_SP_PRIVATE_KEY_P192);

    memcpy(lm_env.pub_key_192,(uint8_t*)&lm_debug_pub_key_192[0],PARAM_LEN_SP_PUBLIC_KEY_P192);

    memcpy(lm_env.priv_key_256,(uint8_t*)&lm_debug_priv_key_256[0],PARAM_LEN_PRIVATE_KEY_P256);

    memcpy(lm_env.pub_key_256,(uint8_t*)&lm_debug_pub_key_256[0],PARAM_LEN_PUBLIC_KEY_P256);
#else
    // Private key 192
    length = PARAM_LEN_SP_PRIVATE_KEY_P192;
    if(rwip_param.get(PARAM_ID_SP_PRIVATE_KEY_P192, &length, (uint8_t *)&lm_env.priv_key_192[0]) != PARAM_OK)
    {
        // Generate new private key
        co_write32p(&lm_env.priv_key_192[0], co_rand_word());
        co_write32p(&lm_env.priv_key_192[1], co_rand_word());
        co_write32p(&lm_env.priv_key_192[2], co_rand_word());
        co_write32p(&lm_env.priv_key_192[3], co_rand_word());
        co_write32p(&lm_env.priv_key_192[4], co_rand_word());
        co_write32p(&lm_env.priv_key_192[5], co_rand_word());

        // Write private key to NVDS
        rwip_param.set(PARAM_ID_SP_PRIVATE_KEY_P192, PARAM_LEN_SP_PRIVATE_KEY_P192, (uint8_t *)&lm_env.priv_key_192[0]);
    }

    // Public key 192
    length = PARAM_LEN_SP_PUBLIC_KEY_P192;
    if(rwip_param.get(PARAM_ID_SP_PUBLIC_KEY_P192, &length, (uint8_t *)&lm_env.pub_key_192[0]) != PARAM_OK)
    {
        // Allocate a buffer from Heap
        lm_sp_p192_pub_key_gen_data = ke_malloc(sizeof(lm_sp_p192_comp_global_data), KE_MEM_KE_MSG);

        // Fill base point
        memcpy(&lm_sp_p192_pub_key_gen_data->RemotePublicKey, &lm_p192_base_point, sizeof(lm_p192_base_point));

        // Start generation of new public key
        if (lm_dhkey_calc_init(lm_sp_p192_pub_key_gen_data, true) == LM_OPER_PENDING)
        {
            // Start the event
            ke_event_set(KE_EVENT_P192_PUB_KEY_GEN);
        }
    }

    // Private key 256
    length = PARAM_LEN_PRIVATE_KEY_P256;
    if((rwip_param.get(PARAM_ID_SP_PRIVATE_KEY_P256, &length, (uint8_t *)&lm_env.priv_key_256[0]) != PARAM_OK) && reset)
    {
        // Generate new private key
        ecc_gen_new_secret_key((uint8_t *)&lm_env.priv_key_256[0], false);

        // Write private key to NVDS
        rwip_param.set(PARAM_ID_SP_PRIVATE_KEY_P256, PARAM_LEN_PRIVATE_KEY_P256, (uint8_t *)&lm_env.priv_key_256[0]);
    }

    // Public key 256
    length = PARAM_LEN_PUBLIC_KEY_P256;
    if((rwip_param.get(PARAM_ID_SP_PUBLIC_KEY_P256, &length, (uint8_t *)&lm_env.pub_key_256[0]) != PARAM_OK) && reset)
    {
        // Start generation of new public key
        ecc_gen_new_public_key((uint8_t *)&lm_env.priv_key_256[0], LM_ECC_RESULT_IND, TASK_LM);
    }

#endif
    #if (MAX_NB_SYNC > 0)
    // Activity move configuration
    uint8_t act_move_cfg;
    length = PARAM_LEN_ACTIVITY_MOVE_CONFIG;
    if (rwip_param.get(PARAM_ID_ACTIVITY_MOVE_CONFIG, &length, &act_move_cfg) != PARAM_OK)
    {
        // If no value is set in persistent storage enable the feature by default
        lm_env.sco_move_en = true;
    }
    else
    {
        // Bit 1 denotes support for (e)SCO links
        lm_env.sco_move_en = (act_move_cfg & 0x02);
    }
    #endif //(MAX_NB_SYNC > 0)

    // Channel assessment
    {
        uint8_t ch_ass_en;
        length = PARAM_LEN_CH_ASS_EN;
        if (rwip_param.get(PARAM_ID_CH_ASS_EN, &length, &ch_ass_en) != PARAM_OK)
        {
            // If no value is set in persistent storage enable the feature by default
            lm_env.ch_ass_en = true;
        }
        else
        {
            // Bit 1 denotes support for BT
            lm_env.ch_ass_en = GETB(ch_ass_en, CH_ASS_EN_BT);
        }

        // Initialize default HCI channel assessment as supported by device
        lm_env.hci.ch_ass_en = lm_env.ch_ass_en;
    }
#ifndef BT_SIMULATION
    // Create the local OOB Data every time at restart
    lm_generate_rand_16bytes((struct byte16*)&lm_env.oob_r);
    lm_oob_f1((struct byte16*)&lm_env.oob_r, (struct byte16*)&lm_env.oob_c, 0, 1, 0);
#endif
    // Create LM task
    ke_task_create(TASK_LM, &TASK_DESC_LM);

    ke_state_set(TASK_LM, LM_IDLE);

    // Register event to handle multiplication steps
    ke_event_callback_set(KE_EVENT_P192_PUB_KEY_GEN, &ke_event_p192_pub_key_gen_handler);
}

uint8_t lm_lt_addr_alloc(void)
{
    uint8_t i = 0;

    for (i = LT_ADDR_MIN ; i <= LT_ADDR_MAX ; i++)
    {
        if (!(lm_env.lt_addr_bitmap & (1 << i)))
        {
            break;
        }
    }

    if (i > LT_ADDR_MAX)
    {
        i = 0;
    }
    else
    {
        lm_env.lt_addr_bitmap |= (1 << i);
    }

    return(i);
}

#if CSB_SUPPORT
bool lm_lt_addr_reserve(uint8_t lt_addr)
{
    bool reserved = false;

    if ((lt_addr >= LT_ADDR_MIN) && (lt_addr <= LT_ADDR_MAX) && !(lm_env.lt_addr_bitmap & (1 << lt_addr)))
    {
        lm_env.lt_addr_bitmap |= (1 << lt_addr);
        reserved = true;
    }

    return reserved;
}
#endif

void lm_lt_addr_free(uint8_t lt_addr)
{
    if ((lt_addr >= LT_ADDR_MIN) && (lt_addr <= LT_ADDR_MAX))
    {
        lm_env.lt_addr_bitmap &= (~(1 << lt_addr));
    }
    else
    {
        ASSERT_INFO(0, lt_addr, lm_env.lt_addr_bitmap);
    }
}

uint8_t lm_get_nb_acl(uint8_t acl_flag)
{
    uint8_t slave_nb = 0, master_nb = 0, link_nb = 0;
    register uint8_t link_id = 0;

    while (link_id < MAX_NB_ACTIVE_ACL)
    {
        if (lm_env.con_info[link_id].state >= LM_CONNECTED)
        {
            if (lm_env.con_info[link_id].role == SLAVE_ROLE)
            {
                slave_nb++;
            }
            else
            {
                master_nb++;
            }
        }
        link_id++;
    }

    if (acl_flag & MASTER_FLAG)
    {
        link_nb = master_nb;
    }

    if (acl_flag & SLAVE_FLAG)
    {
        link_nb += slave_nb;
    }

    return(link_nb);
}

bool lm_role_switch_start(uint8_t link_id, uint8_t* lt_addr)
{
    bool switch_allowed = true;

    // Slave->Master: allocate LT address
    if (lm_env.con_info[link_id].role == SLAVE_ROLE)
    {
        // Allocate LT address
        lm_env.con_info[link_id].lt_addr = lm_lt_addr_alloc();

        // Check if free LT address found
        if(lm_env.con_info[link_id].lt_addr == 0x00)
        {
            switch_allowed = false;
        }
        else
        {
            *lt_addr = lm_env.con_info[link_id].lt_addr;
        }
    }

    if(switch_allowed)
    {
        // Indicate the connection is under Role Switch
        lm_env.con_info[link_id].state = LM_SWITCH;
    }

    return(switch_allowed);
}

void lm_role_switch_finished(uint8_t link_id, bool success)
{
    if(success)
    {
        if(lm_env.con_info[link_id].role == MASTER_ROLE)
        {
            // Free LT Address
            lm_lt_addr_free(lm_env.con_info[link_id].lt_addr);
            lm_env.con_info[link_id].lt_addr = 0x00;
        }
        else
        {
            if(!lm_env.afh.active)
            {
                lm_env.afh.active = true;

                // Restart AFH timer
                ke_timer_set(LM_AFH_TO, TASK_LM, BT_AFH_UPDATE_PERIOD*1000);
            }
        }

        // Invert connection role
        lm_env.con_info[link_id].role = !lm_env.con_info[link_id].role;
    }
    else if(lm_env.con_info[link_id].role == SLAVE_ROLE)
    {
        // Free LT Address
        lm_lt_addr_free(lm_env.con_info[link_id].lt_addr);
        lm_env.con_info[link_id].lt_addr = 0x00;
    }

    // Clear the connection state to connected
    lm_env.con_info[link_id].state = LM_CONNECTED;

    #if PCA_SUPPORT
    // Reconfigure target offset for MWS uplink/downlink based on new role
    ld_pca_update_target_offset(link_id);
    #endif //PCA_SUPPORT

}

void lm_read_features(uint8_t page_nb, uint8_t *page_nb_max, struct features *feats)
{
    // Maximum page number
    if(page_nb_max != NULL)
    {
        *page_nb_max = FEATURE_PAGE_MAX-1;
    }

    if(page_nb < FEATURE_PAGE_MAX)
    {
        // Get features page
        memcpy(&feats->feats[0], &lm_local_supp_feats[page_nb][0], FEATS_LEN);

        // Add variable bits
        switch(page_nb)
        {
            case 0:
            {
                // No variable bit
            }
            break;
            case 1:
            {
                feats->feats[0] |= ((lm_env.hci.sp_mode              << B0_HOST_SSP_POS      )  & B0_HOST_SSP_MSK       );
                feats->feats[0] |= ((lm_env.hci.le_supported_host    << B0_HOST_LE_POS       )  & B0_HOST_LE_MSK        );
                feats->feats[0] |= ((lm_env.hci.simultaneous_le_host << B0_HOST_LE_BR_EDR_POS)  & B0_HOST_LE_BR_EDR_MSK );
                feats->feats[0] |= ((lm_env.hci.sec_con_host_supp    << B0_HOST_SECURE_CON_POS) & B0_HOST_SECURE_CON_MSK);
            }
            break;
            case 2:
            {
                // No variable bit
            }
            break;
            default:
            {
                ASSERT_INFO(0, page_nb, (FEATURE_PAGE_MAX-1));
            }
            break;
        }
    }
}

void lm_acl_disc(uint8_t link_id)
{
    // Free link identifier
    lm_env.con_info[link_id].state = LM_FREE;

    if(lm_env.con_info[link_id].role == MASTER_ROLE)
    {
        // Free LT address
        lm_lt_addr_free(lm_env.con_info[link_id].lt_addr);
    }

    // Unregister linkID at HCI level
    hci_bt_acl_bdaddr_unregister(link_id);

    // Check if page scan is enabled
    if(lm_env.hci.scan_en & PAGE_SCAN_ENABLE)
    {
        // Try to start page scan (will be rejected by driver if already active)
        struct ld_page_scan_params pscan_par;
        pscan_par.pscan_intv = lm_env.hci.page_scan_intv;
        pscan_par.pscan_win = lm_env.hci.page_scan_win;
        pscan_par.pscan_type = lm_env.hci.page_scan_type;
        pscan_par.link_id = link_id;

        if (ld_pscan_start(&pscan_par) == CO_ERROR_NO_ERROR)
        {
            // Set current connection state
            lm_env.con_info[link_id].state = LM_PAGE_SCAN;
        }
    }
}

bool lm_get_auth_en(void)
{
    return (lm_env.hci.auth_en == AUTH_ENABLED);
}

bool lm_get_sp_en(void)
{
    return (lm_env.hci.sp_mode == SP_MODE_EN);
}

bool lm_get_sec_con_host_supp(void)
{
    return (lm_env.hci.sec_con_host_supp);
}

uint8_t LM_GetPINType(void)
{
    return (lm_env.hci.pin_type);
}

uint16_t LM_GetConnectionAcceptTimeout(void)
{
    return (lm_env.hci.con_accept_to);
}

void LM_GetLocalNameSeg(struct name_vect *NameSeg, uint8_t NameOffset, uint8_t* NameLen)
{
    uint8_t Index;

    *NameLen = strlen(lm_env.local_name);

    // Reset the name segment
    memset(&NameSeg->vect[0], 0x00, NAME_VECT_SIZE);

    // Fill data from stored local name
    for (Index = 0 ;
         (Index < NAME_VECT_SIZE) &&
         ((Index + NameOffset) < BD_NAME_SIZE) &&
         ((Index + NameOffset) < *NameLen);
         Index++)
    {
        NameSeg->vect[Index] = lm_env.local_name[Index + NameOffset];
    }
}

uint8_t lm_get_loopback_mode(void)
{
    return lm_env.hci.loopback_mode;
}

void lm_get_pub_key_192(uint8_t* PublicKey)
{
    if(!lm_env.hci.sp_debug_mode)
    {
        memcpy(PublicKey, (uint8_t*)&lm_env.pub_key_192[0], PUB_KEY_192_LEN);
    }
    else
    {
        memcpy(PublicKey, (uint8_t*)&lm_debug_pub_key_192[0], PUB_KEY_192_LEN);
    }
}

void lm_get_priv_key_192(uint8_t* PrivateKey)
{
    if(!lm_env.hci.sp_debug_mode)
    {
        memcpy(PrivateKey, (uint8_t*)&lm_env.priv_key_192[0], PRIV_KEY_192_LEN);
    }
    else
    {
        memcpy(PrivateKey, (uint8_t*)&lm_debug_priv_key_192[0], PRIV_KEY_192_LEN);
    }
}

void lm_get_pub_key_256(uint8_t* PublicKey)
{
    if(!lm_env.hci.sp_debug_mode)
    {
        memcpy(PublicKey, (uint8_t*)&lm_env.pub_key_256[0], PUB_KEY_256_LEN);
    }
    else
    {
        memcpy(PublicKey, (uint8_t*)&lm_debug_pub_key_256[0], PUB_KEY_256_LEN);
    }
}

void lm_get_priv_key_256(uint8_t* PrivateKey)
{
    if(!lm_env.hci.sp_debug_mode)
    {
        memcpy(PrivateKey, (uint8_t*)&lm_env.priv_key_256[0], PRIV_KEY_256_LEN);
    }
    else
    {
        memcpy(PrivateKey, (uint8_t*)&lm_debug_priv_key_256[0], PRIV_KEY_256_LEN);
    }
}

void lm_get_oob_local_data_192(struct randomizer *R, struct hash *C)
{
    // renew OOB R and C
    lm_generate_rand_16bytes((struct byte16*)&lm_env.oob_r);
    lm_oob_f1((struct byte16*)&lm_env.oob_r, (struct byte16*)&lm_env.oob_c, 0, 1, 0);

    memcpy(R,lm_env.oob_r.R,sizeof(struct randomizer));
    memcpy(C,lm_env.oob_c.C,sizeof(struct hash));
}

void lm_get_oob_local_data_256(struct randomizer *R, struct hash *C)
{
    uint8_t Z = 0x00;
    lm_sp_p256_point loc_pub_key;
    lm_get_pub_key_256((uint8_t*) &loc_pub_key);

    // renew OOB R and C
    lm_generate_rand_16bytes((struct byte16*)&lm_env.oob_r);

    F1_256( &loc_pub_key.X[0],
            &loc_pub_key.X[0],
            &lm_env.oob_r.R[0],
            &Z,
            &lm_env.oob_c.C[0] );

    memcpy(R,lm_env.oob_r.R,sizeof(struct randomizer));
    memcpy(C,lm_env.oob_c.C,sizeof(struct hash));
}

void lm_get_oob_local_commit(struct randomizer* A, struct io_capability IOCap)
{
    if (IOCap.oob_data_present)
    {
        memcpy(A,&lm_env.oob_r,sizeof(struct randomizer));
    }
    else
    {
        memset(A,0x00,sizeof(struct randomizer));
    }
}

uint8_t lm_sp_debug_mode_get(void)
{
    return (lm_env.hci.sp_debug_mode);
}

bool lm_debug_key_compare_192(uint8_t* X, uint8_t* Y)
{
    if (!memcmp(X, lm_debug_pub_key_192, sizeof(struct pub_key_192)) )
    {
        if (!memcmp(Y, lm_debug_pub_key_192+6, sizeof(struct pub_key_192)))
        {
            return true;
        }
    }
    return false;
}

bool lm_debug_key_compare_256(uint8_t* pub_key)
{
    if ( !memcmp(pub_key, lm_debug_pub_key_256, PUB_KEY_256_LEN) )
    {
        return true;
    }
    return false;
}

bool lm_dut_mode_en_get(void)
{
    return lm_env.hci.dut_mode_en;
}

bool lm_afh_ch_ass_en_get(void)
{
    return lm_env.hci.ch_ass_en;
}

bool lm_sync_flow_ctrl_en_get(void)
{
    return lm_env.hci.sync_flow_ctrl_en;
}

struct chnl_map* lm_afh_host_ch_class_get(void)
{
    return &lm_env.afh.host_ch_class;
}

void lm_afh_peer_ch_class_set(uint8_t link_id, struct chnl_map* ch_class)
{
    memcpy(&lm_env.afh.peer_ch_class[link_id].map[0], &ch_class->map[0], CHNL_MAP_LEN);
}

struct chnl_map* lm_afh_master_ch_map_get(void)
{
    return &lm_env.afh.master_ch_map;
}

void lm_afh_activate_timer(void)
{
    if(!lm_env.afh.active)
    {
        lm_env.afh.active = true;

        // Restart AFH timer
        ke_timer_set(LM_AFH_TO, TASK_LM, BT_AFH_UPDATE_PERIOD*1000);
    }
}

bool lm_is_acl_con(uint8_t link_id)
{
    return (lm_env.con_info[link_id].state == LM_CONNECTED);
}

bool lm_is_acl_con_role(uint8_t link_id, uint8_t role)
{
    return ((lm_env.con_info[link_id].state == LM_CONNECTED) && (lm_env.con_info[link_id].role == role));
}

uint8_t lm_page_scan_rep_mode_get(void)
{
    return lm_env.hci.page_scan_rep_mode;
}

#if RW_BT_MWS_COEX
bool lm_local_ext_fr_configured(void)
{
    return lm_env.local_ext_fr_config;
}
#endif //RW_BT_MWS_COEX

uint8_t lm_sam_submap_rx_slots_get(uint8_t t_sam_sm)
{
    uint8_t byte_idx;
    uint8_t bit_pos;

    uint8_t rx_slots = 0;

    for (int i = 0; i < t_sam_sm; i++)
    {
        byte_idx = i >> 2; // 4 sam slots per byte
        bit_pos = (i & 0x3) << 1; // 2 bits fields
        
        if (lm_env.sam_info.type0submap[byte_idx] & (SAM_SLOT_RX_AVAILABLE << bit_pos))
            rx_slots++;
    }

    return rx_slots;
}

uint8_t lm_sam_submap_tx_slots_get(uint8_t t_sam_sm)
{
    uint8_t byte_idx;
    uint8_t bit_pos;

    uint8_t tx_slots = 0;

    for (int i = 0; i < t_sam_sm; i++)
    {
        byte_idx = i >> 2; // 4 sam slots per byte
        bit_pos = (i & 0x3) << 1; // 2 bits fields

        if (lm_env.sam_info.type0submap[byte_idx] & (SAM_SLOT_TX_AVAILABLE << bit_pos))
            tx_slots++;
    }

    return tx_slots;
}

uint8_t* lm_sam_submap0_get(void)
{
    return &lm_env.sam_info.type0submap[0];
}

uint8_t* lm_sam_pattern_get(uint8_t pattern_idx)
{
    return &lm_env.sam_info.pattern[pattern_idx].submaps.map[0];
}

#if (MAX_NB_SYNC > 0)
bool lm_sco_move_en(void)
{
    return lm_env.sco_move_en;
}
#endif //(MAX_NB_SYNC > 0)


/// @} LM
