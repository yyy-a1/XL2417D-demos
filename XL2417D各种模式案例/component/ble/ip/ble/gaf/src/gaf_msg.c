/**
 ****************************************************************************************
 *
 * @file gaf_msg.c
 *
 * @brief Generic Audio Framework - API Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup GAF_MSG Generic Audio Framework - API Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_cfg.h"            // GAF configuration

#if (BLE_GAF)

#include "ke_msg.h"             // Kernel Message Definitions
#include "ke_task.h"            // Kernel task Definitions
#if (GAF_IAP)
#include "iap.h"
#include "hci.h"                // HCI Message handlers
#endif // (GAF_IAP)
#if (GAF_AL)
#include "gapm_msg.h"           // GAP Manager Message API
#include "gapc_msg.h"           // GAP Connection Message API
#endif // (GAF_AL)
#if (GAF_API_MSG)
#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions
#if (GAF_BAP)
#include "bap.h"                // Basic Audio Profile Definitions
#endif // (GAF_BAP)
#if (GAF_CAP)
#include "cap.h"                // Common Audio Profile Definitions
#endif // (GAF_CAP)
#if (GAF_ACC)
#include "acc.h"                // Audio Content Control Definitions
#endif // (GAF_ACC)
#if (GAF_ARC)
#include "arc.h"                // Audio Rendering Control Definitions
#endif // (GAF_ARC)
#if (GAF_ATC)
#include "atc.h"                // Audio Topology Control Definitions
#endif // (GAF_ATC)

/*
 * MACROS
 ****************************************************************************************
 */

/// Unique GAF Module Identifier
#define GAF_MODULE_ID(layer, module)           ((GAF_LAYER_ ## layer << 4)  | (layer ##_MODULE_ ## module))

/*
 * EXTERNAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

#if (GAF_IAP)
extern const gaf_msg_cbs_t* iap_msg_module_itf_get(uint8_t module);
#endif // (GAF_IAP)
#if (GAF_BAP)
extern const gaf_msg_cbs_t* bap_msg_module_itf_get(uint8_t module);
#endif // (GAF_BAP)
#if (GAF_CAP)
extern const gaf_msg_cbs_t* cap_msg_module_itf_get(uint8_t module);
#endif // (GAF_CAP)
#if (GAF_ACC)
extern const gaf_msg_cbs_t* acc_msg_module_itf_get(uint8_t module);
#endif // (GAF_ACC)
#if (GAF_ARC)
extern const gaf_msg_cbs_t* arc_msg_module_itf_get(uint8_t module);
#endif // (GAF_ARC)
#if (GAF_ATC)
extern const gaf_msg_cbs_t* atc_msg_module_itf_get(uint8_t module);
#endif // (GAF_ATC)

/*
 * GLOBAL VARIABLE DECLARATION
 ****************************************************************************************
 */

/// List of GAF Message handlers callbacks structures
__STATIC const gaf_msg_module_itf_t gaf_msg_module_itf[GAF_LAYER_MAX] =
{
    [GAF_LAYER_GAF] = NULL,
    #if (GAF_IAP)
    [GAF_LAYER_IAP] = iap_msg_module_itf_get,
    #else // !(GAF_IAP)
    [GAF_LAYER_IAP] = NULL,
    #endif // (GAF_IAP)
    #if (GAF_BAP)
    [GAF_LAYER_BAP] = bap_msg_module_itf_get,
    #else // !(GAF_BAP)
    [GAF_LAYER_BAP] = NULL,
    #endif // (GAF_BAP)
    #if (GAF_CAP)
    [GAF_LAYER_CAP] = cap_msg_module_itf_get,
    #else // !(GAF_CAP)
    [GAF_LAYER_CAP] = NULL,
    #endif // (GAF_CAP)
    #if (GAF_ACC)
    [GAF_LAYER_ACC] = acc_msg_module_itf_get,
    #else // !(GAF_ACC)
    [GAF_LAYER_ACC] = NULL,
    #endif // (GAF_ACC)
    #if (GAF_ARC)
    [GAF_LAYER_ARC] = arc_msg_module_itf_get,
    #else // !(GAF_ARC)
    [GAF_LAYER_ARC] = NULL,
    #endif // (GAF_ARC)
    #if (GAF_ATC)
    [GAF_LAYER_ATC] = atc_msg_module_itf_get,
    #else // !(GAF_ATC)
    [GAF_LAYER_ATC] = NULL,
    #endif // (GAF_ATC)
};

/// Number of module per layers
__STATIC const uint8_t gaf_msg_module_nb[GAF_LAYER_MAX] =
{
    [GAF_LAYER_GAF] = GAF_MODULE_MAX,
    #if (GAF_IAP)
    [GAF_LAYER_IAP] = IAP_MODULE_MAX,
    #else //(!GAF_IAP)
    [GAF_LAYER_IAP] = 0,
    #endif //(GAF_IAP)
    #if (GAF_BAP)
    [GAF_LAYER_BAP] = BAP_MODULE_MAX,
    #else //(!GAF_BAP)
    [GAF_LAYER_BAP] = 0,
    #endif //(GAF_BAP)
    #if (GAF_CAP)
    [GAF_LAYER_CAP] = CAP_MODULE_MAX,
    #else //(!GAF_CAP)
    [GAF_LAYER_CAP] = 0,
    #endif //(GAF_CAP)
    #if (GAF_ACC)
    [GAF_LAYER_ACC] = ACC_MODULE_MAX,
    #else //(!GAF_ACC)
    [GAF_LAYER_ACC] = 0,
    #endif //(GAF_ACC)
    #if (GAF_ARC)
    [GAF_LAYER_ARC] = ARC_MODULE_MAX,
    #else //(!GAF_ARC)
    [GAF_LAYER_ARC] = 0,
    #endif //(GAF_ARC)
    #if (GAF_ATC)
    [GAF_LAYER_ATC] = ATC_MODULE_MAX,
    #else //(!GAF_ATC)
    [GAF_LAYER_ATC] = 0,
    #endif //(GAF_ATC)
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief retrieve callback structure from message code (command, request, confirm
 *
 * @param[in] code Message code
 *
 * @return Pointer to module callback list
 ****************************************************************************************
 */
__STATIC const gaf_msg_cbs_t* gaf_msg_cbs_get(uint16_t code)
{
    const gaf_msg_cbs_t* p_ret = NULL;
    uint8_t layer = GAF_LAYER(code);
    uint8_t module = GAF_MODULE(code);

    // loop on all layers and modules to find init function to execute
    if(layer < GAF_LAYER_MAX)
    {
        if((gaf_msg_module_itf[layer] != NULL) && (module < gaf_msg_module_nb[layer]))
        {
            p_ret = gaf_msg_module_itf[layer](module);
        }
    }

    return (p_ret);
}


/*
 * INTERNAL FUNCTIONS
 ****************************************************************************************
 */

void gaf_msg_rsp_send(uint16_t req_code, uint16_t status, ke_msg_id_t msg_id, ke_task_id_t dest_id)
{
    // Allocate the response message
    gaf_rsp_t* p_rsp = (gaf_rsp_t*)ke_msg_alloc(msg_id, dest_id, TASK_GAF, sizeof(gaf_rsp_t));

    if (p_rsp != NULL)
    {
        p_rsp->req_code = req_code;
        p_rsp->status = status;

        // Send the message
        ke_msg_send(p_rsp);
    }
}

void gaf_msg_cmp_evt_send(uint16_t cmd_code, uint16_t status, ke_msg_id_t msg_id, ke_task_id_t dest_id)
{
    // Allocate the command complete event message
    gaf_cmp_evt_t* p_cmp_evt = (gaf_cmp_evt_t*)ke_msg_alloc(msg_id, dest_id,
                                                            TASK_GAF, sizeof(gaf_cmp_evt_t));

    if (p_cmp_evt != NULL)
    {
        p_cmp_evt->cmd_code = cmd_code;
        p_cmp_evt->status = status;

        // Send the message
        ke_msg_send(p_cmp_evt);
    }
}

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

void gaf_msg_init(uint8_t init_type)
{
    uint8_t layer;
    // loop on all layers and modules to find init function to execute
    for(layer = 0 ; layer < GAF_LAYER_MAX ; layer++)
    {
        uint8_t module;
        uint8_t module_nb = gaf_msg_module_nb[layer];

        if(gaf_msg_module_itf[layer] == NULL) continue;

        for(module = 0 ; module < module_nb ; module++)
        {
            const gaf_msg_cbs_t* p_cbs = gaf_msg_module_itf[layer](module);

            if(p_cbs == NULL) continue;
            if(p_cbs->cb_init == NULL) continue;
            // execute init if function present
            p_cbs->cb_init(init_type);
        }
    }
}

/*
 * MESSAGE HANDLERS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Default handler for GAF_CMD message
 ****************************************************************************************
 */
int gaf_msg_cmd_handler(ke_msg_id_t const msg_id, gaf_cmd_t const* p_cmd,
                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    const gaf_msg_cbs_t* p_cbs = gaf_msg_cbs_get(p_cmd->cmd_code);

    if((p_cbs != NULL) && (p_cbs->cb_cmd_msg_handler != NULL))
    {
        p_cbs->cb_cmd_msg_handler(p_cmd, src_id);
    }
    else
    {
        gaf_msg_cmp_evt_send(p_cmd->cmd_code, GAF_ERR_UNKNOWN_COMMAND, GAF_CMP_EVT, src_id);
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 ****************************************************************************************
 */
int gaf_msg_req_handler(ke_msg_id_t const msg_id, gaf_req_t const* p_req,
                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    const gaf_msg_cbs_t* p_cbs = gaf_msg_cbs_get(p_req->req_code);

    if((p_cbs != NULL) && ( p_cbs->cb_req_msg_handler != NULL))
    {
        p_cbs->cb_req_msg_handler(p_req, src_id);
    }
    else
    {
        gaf_msg_rsp_send(p_req->req_code, GAF_ERR_UNKNOWN_REQUEST, GAF_RSP, src_id);
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Default handler for GAF_CFM message
 ****************************************************************************************
 */
int gaf_msg_cfm_handler(ke_msg_id_t const msg_id, gaf_cfm_t const* p_cfm,
                        ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    const gaf_msg_cbs_t* p_cbs = gaf_msg_cbs_get(p_cfm->req_ind_code);

    if((p_cbs != NULL) && ( p_cbs->cb_cfm_msg_handler != NULL))
    {
        p_cbs->cb_cfm_msg_handler(p_cfm, src_id);
    }
    else
    {
        // nothing to do
    }

    // Message has been handled and can be consumed
    return (KE_MSG_CONSUMED);
}
#endif //(GAF_API_MSG)


/**
 ****************************************************************************************
 * @brief Default message handler for GAF task
 *
 * @param[in] msg_id          Message identifier
 * @param[in] p_msg           Pointer to message parameters
 * @param[in] dest_id         Destination task identifier
 * @param[in] src_id          Source task identifier
 *
 * @return KE_MSG_CONSUMED
 ****************************************************************************************
 */
__STATIC int gaf_task_dflt_handler(ke_msg_id_t const msg_id, void const* p_msg, ke_task_id_t const dest_id,
                                   ke_task_id_t const src_id)
{
    int msg_status = KE_MSG_CONSUMED;

    #if (GAF_AL)
    // Device address or command complete event
    if ((msg_id == GAPM_DEV_BDADDR_IND) || (msg_id == GAPC_CMP_EVT))
    {
        // Nothing to do, Ignore
    }
    // GAPC messages - Forward to application
    else if (TASK_IDX_GET(msg_id) == TASK_ID_GAPC)
    {
        ke_msg_forward(p_msg, APP_MAIN_TASK, src_id);
        msg_status = KE_MSG_NO_FREE;
    }
    // Not expected at all
    else
    #endif // (GAF_AL)
    {
        #if (GAF_API_MSG)
        // Allocate indication message
        gaf_unknown_msg_ind_t* p_ind = (gaf_unknown_msg_ind_t*)KE_MSG_ALLOC(GAF_IND, src_id,
                                       TASK_GAF, gaf_unknown_msg_ind);
        if(p_ind != NULL)
        {
            p_ind->ind_code = GAF_UNKNOWN_MSG;
            p_ind->msg_id = msg_id;

            // Send the message
            ke_msg_send(p_ind);
        }
        #endif // (GAF_API_MSG)
    }

    // Message has been handled and can be consumed
    return (msg_status);
}

#if (GAF_AL)
// GAPM message handler present in gaf_al.c
extern int gaf_al_gapm_cmp_evt_handler(ke_msg_id_t const msg_id, struct gapm_cmp_evt *p_evt,
                                       ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gaf_al_gapm_activity_created_ind_handler(ke_msg_id_t const msg_id, struct gapm_activity_created_ind *p_evt,
                                                    ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gaf_al_gapm_activity_stopped_ind_handler(ke_msg_id_t const msg_id, struct gapm_activity_stopped_ind *p_evt,
                                                    ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gaf_al_gapm_ext_adv_report_ind_handler(ke_msg_id_t const msg_id, struct gapm_ext_adv_report_ind *p_evt,
                                                  ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gaf_al_gapm_sync_established_ind_handler(ke_msg_id_t const msg_id, struct gapm_sync_established_ind *p_evt,
                                                    ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int gaf_al_gapm_big_info_adv_report_ind_handler(ke_msg_id_t const msg_id,
                                                       struct gapm_big_info_adv_report_ind *p_evt,
                                                       ke_task_id_t const dest_id, ke_task_id_t const src_id);

#if (GAF_AL_PAST)
// GAPC message handler present in gaf_al.c
extern int gaf_al_gapc_cmp_evt_handler(ke_msg_id_t const msg_id, struct gapc_cmp_evt *p_evt,
                                       ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif //(GAF_PAST)
#endif //(GAF_AL)


#if (GAF_IAP)
// HCI message handler present in iap_hci.c
extern int iap_hci_cmd_cmp_evt_handler(ke_msg_id_t const msg_id, void const* p_evt, ke_task_id_t const dest_id,
                                       ke_task_id_t const src_id);
extern int iap_hci_cmd_status_evt_handler(ke_msg_id_t const msg_id, void const* p_evt, ke_task_id_t const dest_id,
                                          ke_task_id_t const src_id);
extern int iap_hci_le_evt_handler(ke_msg_id_t const msg_id, struct hci_le_basic_evt const* p_evt,
                                  ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int iap_hci_evt_handler(ke_msg_id_t const msg_id, struct hci_le_basic_evt const* p_evt,
                               ke_task_id_t const dest_id, ke_task_id_t const src_id);
extern int iap_hci_dbg_evt_handler(ke_msg_id_t const msg_id, struct hci_le_basic_evt const* p_evt,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id);
#endif //(GAF_IAP)

/// GAF Task Message Handlers
KE_MSG_HANDLER_TAB(gaf)
{
    // Note: all messages must be sorted in ID ascending order

    #if(GAF_AL)
    // GAPM Messages
    { GAPM_CMP_EVT,                 (ke_msg_func_t) gaf_al_gapm_cmp_evt_handler                 },
    { GAPM_ACTIVITY_CREATED_IND,    (ke_msg_func_t) gaf_al_gapm_activity_created_ind_handler    },
    { GAPM_ACTIVITY_STOPPED_IND,    (ke_msg_func_t) gaf_al_gapm_activity_stopped_ind_handler    },
    { GAPM_EXT_ADV_REPORT_IND,      (ke_msg_func_t) gaf_al_gapm_ext_adv_report_ind_handler      },
    { GAPM_SYNC_ESTABLISHED_IND,    (ke_msg_func_t) gaf_al_gapm_sync_established_ind_handler    },
    { GAPM_BIG_INFO_ADV_REPORT_IND, (ke_msg_func_t) gaf_al_gapm_big_info_adv_report_ind_handler },

    #if (GAF_AL_PAST)
    // GAPC Messages
    { GAPC_CMP_EVT,                 (ke_msg_func_t) gaf_al_gapc_cmp_evt_handler                 },
    #endif //(GAF_AL_PAST)
    #endif //(GAF_AL)

    #if (GAF_IAP)
    // HCI events
    { HCI_CMD_CMP_EVENT,         (ke_msg_func_t) iap_hci_cmd_cmp_evt_handler                    },
    { HCI_CMD_STAT_EVENT,        (ke_msg_func_t) iap_hci_cmd_status_evt_handler                 },
    { HCI_EVENT,                 (ke_msg_func_t) iap_hci_evt_handler                            },
    { HCI_LE_EVENT,              (ke_msg_func_t) iap_hci_le_evt_handler                         },
    { HCI_DBG_EVT,               (ke_msg_func_t) iap_hci_dbg_evt_handler                        },
    #endif // (GAF_IAP)

    #if (GAF_API_MSG)
    // GAF Messages coming from Upper Layer
    { GAF_CMD,                   (ke_msg_func_t) gaf_msg_cmd_handler                            },
    { GAF_REQ,                   (ke_msg_func_t) gaf_msg_req_handler                            },
    { GAF_CFM,                   (ke_msg_func_t) gaf_msg_cfm_handler                            },
    #endif //(GAF_API_MSG)

    { KE_MSG_DEFAULT_HANDLER,    (ke_msg_func_t) gaf_task_dflt_handler                          },
};

/// GAF Task State
ke_state_t gaf_state;

/// GAF Task Descriptor (only one instance exists)
const struct ke_task_desc TASK_DESC_GAF = {gaf_msg_handler_tab, &gaf_state, 1,
                                           sizeof(gaf_msg_handler_tab) / sizeof(struct ke_msg_handler)};

#endif //(BLE_GAF)

/// @} GAF_MSG
