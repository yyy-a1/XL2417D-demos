/**
 ****************************************************************************************
 *
 * @file bap_msg.c
 *
 * @brief Basic Audio Profile - API Messages Handling
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_MSG Basic Audio Profile - API Messages Handling
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "gaf_int.h"            // Generic Audio Framework Internal Definitions

#if (GAF_API_MSG)

#include "bap_msg.h"            // Basic Audio Profile Messages Definitions
#include "gaf_msg_int.h"        // Generic Audio Framework API Message Definitions

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// Task ID used as destination for communication with upper layers
ke_task_id_t bap_msg_task_id;

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

#if (GAF_BAP_BC_SRC)
extern const gaf_msg_cbs_t* bap_bc_src_msg_itf_get(void);
extern const bap_bc_src_cb_t* bap_bc_src_msg_cb_get(void);
#endif //(GAF_BAP_BC_SRC)

#if (GAF_BAP_BC_SCAN)
extern const gaf_msg_cbs_t* bap_bc_scan_msg_itf_get(void);
extern const bap_bc_scan_cb_t* bap_bc_scan_msg_cb_get(void);
#endif //(GAF_BAP_BC_SCAN)

#if (GAF_BAP_BC_SINK)
extern const gaf_msg_cbs_t* bap_bc_sink_msg_itf_get(void);
extern const bap_bc_sink_cb_t* bap_bc_sink_msg_cb_get(void);
#endif //(GAF_BAP_BC_SINK)

#if (GAF_BAP_BC_DELEG)
extern const gaf_msg_cbs_t* bap_bc_deleg_msg_get_itf(void);
extern const bap_bc_deleg_cb_t* bap_bc_deleg_msg_get_cb(void);
#endif //(GAF_BAP_BC_DELEG)

#if (GAF_BAP_BC_ASSIST)
extern const gaf_msg_cbs_t* bap_bc_assist_msg_get_itf(void);
extern const bap_bc_assist_cb_t* bap_bc_assist_msg_get_cb(void);
#endif //(GAF_BAP_BC_ASSIST)

#if (GAF_BAP_UC_SRV)
extern const gaf_msg_cbs_t* bap_uc_srv_msg_get_itf(void);
extern const bap_uc_srv_cb_t* bap_uc_srv_msg_get_cb(void);
#endif //(GAF_BAP_UC_SRV)

#if (GAF_BAP_UC_CLI)
extern const gaf_msg_cbs_t* bap_uc_cli_msg_get_itf(void);
extern const bap_uc_cli_cb_t* bap_uc_cli_msg_get_cb(void);
#endif //(GAF_BAP_UC_CLI)

#if (GAF_BAP_CAPA_SRV)
extern const gaf_msg_cbs_t* bap_capa_srv_msg_get_itf(void);
extern const bap_capa_srv_cb_t* bap_capa_srv_msg_get_cb(void);
#endif //(GAF_BAP_CAPA_SRV)

#if (GAF_BAP_CAPA_CLI)
extern const gaf_msg_cbs_t* bap_capa_cli_msg_get_itf(void);
extern const bap_capa_cli_cb_t* bap_capa_cli_msg_get_cb(void);
#endif //(GAF_BAP_CAPA_CLI)

/*
 * REQUEST HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Default handler for GAF_REQ message
 *
 * @param[in] p_req         Pointer to request parameters
 *
 * @return An error status
 ****************************************************************************************
 */
__STATIC uint16_t bap_msg_common_dflt_req_handler(gaf_req_t const* p_req)
{
    return (GAF_ERR_UNKNOWN_REQUEST);
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_GET_ROLES) message
 *
 * @param[in] p_req             Pointer to request parameters
 * @param[in] src_id            Message source task identifier
 ****************************************************************************************
 */
__STATIC void bap_msg_get_roles_req_handler(const bap_get_roles_req_t* p_req, ke_task_id_t const src_id)
{
    // Allocate the response message
    bap_get_roles_rsp_t* p_rsp
                = (bap_get_roles_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(bap_get_roles_rsp_t));

    if (p_rsp != NULL)
    {
        // Fill the message
        p_rsp->req_code = BAP_GET_ROLES;
        p_rsp->status = GAF_ERR_NO_ERROR;
        p_rsp->role_bf = 0;

        #if (GAF_BAP_UC_SRV)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_UC_SRV, 1);
        #endif //(GAF_BAP_UC_SRV)
        #if (GAF_BAP_UC_CLI)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_UC_CLI, 1);
        #endif //(GAF_BAP_UC_CLI)
        #if (GAF_BAP_CAPA_SRV)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_CAPA_SRV, 1);
        #endif //(GAF_BAP_CAPA_SRV)
        #if (GAF_BAP_CAPA_CLI)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_CAPA_CLI, 1);
        #endif //(GAF_BAP_CAPA_CLI)
        #if (GAF_BAP_BC_SRC)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_BC_SRC, 1);
        #endif //(GAF_BAP_BC_SRC)
        #if (GAF_BAP_BC_SCAN)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_BC_SCAN, 1);
        #endif //(GAF_BAP_BC_SCAN)
        #if (GAF_BAP_BC_SINK)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_BC_SINK, 1);
        #endif //(GAF_BAP_BC_SINK)
        #if (GAF_BAP_BC_DELEG)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_BC_DELEG, 1);
        #endif //(GAF_BAP_BC_DELEG)
        #if (GAF_BAP_BC_ASSIST)
        SETB(p_rsp->role_bf, BAP_ROLE_SUPP_BC_ASSIST, 1);
        #endif //(GAF_BAP_BC_ASSIST)

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for GAF_REQ(BAP_CONFIGURE) message
 *
 * @param[in] p_req             Pointer to request parameters
 * @param[in] src_id            Message source task identifier
 ****************************************************************************************
 */
__STATIC void bap_msg_configure_req_handler(const bap_configure_req_t* p_req, ke_task_id_t const src_id)
{
    // Allocate the response message
    gaf_rsp_t* p_rsp = (gaf_rsp_t*)ke_msg_alloc(GAF_RSP, src_id, TASK_GAF, sizeof(gaf_rsp_t));

    if (p_rsp != NULL)
    {
        bap_cb_t cb;

        // Prepare list of "message callback" per modules
        memset(&cb, 0, sizeof(cb));

        #if (GAF_BAP_BC_SRC)
        cb.p_bc_src_cb = bap_bc_src_msg_cb_get();
        #endif //(GAF_BAP_BC_SRC)
        #if (GAF_BAP_BC_SCAN)
        cb.p_bc_scan_cb = bap_bc_scan_msg_cb_get();
        #endif //(GAF_BAP_BC_SCAN)
        #if (GAF_BAP_BC_SINK)
        cb.p_bc_sink_cb = bap_bc_sink_msg_cb_get();
        #endif //(GAF_BAP_BC_SINK)
        #if (GAF_BAP_UC_SRV)
        cb.p_uc_srv_cb = bap_uc_srv_msg_get_cb();
        #endif //(GAF_BAP_UC_SRV)
        #if (GAF_BAP_UC_CLI)
        cb.p_uc_cli_cb = bap_uc_cli_msg_get_cb();
        #endif //(GAF_BAP_UC_CLI)
        #if (GAF_BAP_CAPA_SRV)
        cb.p_capa_srv_cb = bap_capa_srv_msg_get_cb();
        #endif //(GAF_BAP_CAPA_SRV)
        #if (GAF_BAP_CAPA_CLI)
        cb.p_capa_cli_cb = bap_capa_cli_msg_get_cb();
        #endif //(GAF_BAP_CAPA_CLI)
        #if (GAF_BAP_BC_DELEG)
        cb.p_bc_deleg_cb = bap_bc_deleg_msg_get_cb();
        #endif //(GAF_BAP_BC_DELEG)
        #if (GAF_BAP_BC_ASSIST)
        cb.p_bc_assist_cb = bap_bc_assist_msg_get_cb();
        #endif //(GAF_BAP_BC_ASSIST)

        // Configure Basic Audio Profile module
        p_rsp->req_code = BAP_CONFIGURE;
        p_rsp->status = bap_configure(p_req->role_bf, (bap_capa_srv_cfg_t*)&(p_req->capa_srv_cfg),
                                      (bap_capa_cli_cfg_t*)&(p_req->capa_cli_cfg),
                                      (bap_uc_srv_cfg_t*)&(p_req->uc_srv_cfg), (bap_uc_cli_cfg_t*)&(p_req->uc_cli_cfg),
                                      (bap_bc_scan_cfg_t*)&(p_req->bc_scan_cfg),
                                      (bap_bc_deleg_cfg_t*)&(p_req->bc_deleg_cfg),
                                      (bap_bc_assist_cfg_t*)&(p_req->bc_assist_cfg), &cb);

        if (p_rsp->status == GAF_ERR_NO_ERROR)
        {
            bap_msg_task_id = src_id;
        }

        // Send the message
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Handler for common GAF_REQ message
 *
 * @param[in] p_req             Pointer to request parameters
 * @param[in] src_id            Message source task identifier
 ****************************************************************************************
 */
__STATIC void bap_msg_common_req_handler(gaf_req_t const* p_req, ke_task_id_t const src_id)
{
    switch (p_req->req_code)
    {
        case (BAP_CONFIGURE):
        {
            bap_msg_configure_req_handler((const bap_configure_req_t*)p_req, src_id);
        } break;

        case (BAP_GET_ROLES):
        {
            bap_msg_get_roles_req_handler((const bap_get_roles_req_t*)p_req, src_id);
        } break;

        default:
        {
            uint16_t status = bap_msg_common_dflt_req_handler(p_req);

            // Send the response message
            gaf_msg_rsp_send(p_req->req_code, status, GAF_RSP, src_id);
        } break;
    }
}


__STATIC void bap_msg_init(uint8_t init_type)
{
    bap_msg_task_id = KE_TASK_INVALID;
}

/*
 * MESSAGE INTERFACE
 ****************************************************************************************
 */

/// Structure that contains callback handlers
__STATIC const gaf_msg_cbs_t bap_msg_cbs =
{
    .cb_init            = bap_msg_init,
    .cb_req_msg_handler = bap_msg_common_req_handler,
    .cb_cmd_msg_handler = NULL,
    .cb_cfm_msg_handler = NULL,
};

/**
 ****************************************************************************************
 * Get message interface for module callback
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
__STATIC const gaf_msg_cbs_t* bap_msg_itf_get(void)
{
    return &(bap_msg_cbs);
}

/// Isochronous Access Profile Message handlers callbacks
__STATIC const gaf_msg_itf_t bap_msg_itf[BAP_MODULE_MAX] =
{
    [BAP_MODULE_COMMON] = bap_msg_itf_get,

    #if (GAF_BAP_BC_SRC)
    [BAP_MODULE_BC_SRC]    = bap_bc_src_msg_itf_get,
    #else // !(GAF_BAP_BC_SRC)
    [BAP_MODULE_BC_SRC]    = NULL,
    #endif // (GAF_BAP_BC_SRC)
    #if (GAF_BAP_BC_SCAN)
    [BAP_MODULE_BC_SCAN]   = bap_bc_scan_msg_itf_get,
    #else // !(GAF_BAP_BC_SCAN)
    [BAP_MODULE_BC_SCAN]   = NULL,
    #endif // (GAF_BAP_BC_SCAN)
    #if (GAF_BAP_BC_SINK)
    [BAP_MODULE_BC_SINK]   = bap_bc_sink_msg_itf_get,
    #else // !(GAF_BAP_BC_SINK)
    [BAP_MODULE_BC_SINK]   = NULL,
    #endif // (GAF_BAP_BC_SINK)
    #if (GAF_BAP_BC_DELEG)
    [BAP_MODULE_BC_DELEG]  = bap_bc_deleg_msg_get_itf,
    #else // !(GAF_BAP_BC_DELEG)
    [BAP_MODULE_BC_DELEG]  = NULL,
    #endif // (GAF_BAP_BC_DELEG)
    #if (GAF_BAP_BC_ASSIST)
    [BAP_MODULE_BC_ASSIST] = bap_bc_assist_msg_get_itf,
    #else // !(GAF_BAP_BC_ASSIST)
    [BAP_MODULE_BC_ASSIST] = NULL,
    #endif // (GAF_BAP_BC_ASSIST)
    #if (GAF_BAP_UC_SRV)
    [BAP_MODULE_UC_SRV]    = bap_uc_srv_msg_get_itf,
    #else // !(GAF_BAP_UC_SRV)
    [BAP_MODULE_UC_SRV]    = NULL,
    #endif //(GAF_BAP_UC_SRV)
    #if (GAF_BAP_UC_CLI)
    [BAP_MODULE_UC_CLI]    = bap_uc_cli_msg_get_itf,
    #else // !(GAF_BAP_UC_CLI)
    [BAP_MODULE_UC_CLI]    = NULL,
    #endif //(GAF_BAP_UC_CLI)
    #if (GAF_BAP_CAPA_SRV)
    [BAP_MODULE_CAPA_SRV]  = bap_capa_srv_msg_get_itf,
    #else // !(GAF_BAP_CAPA_SRV)
    [BAP_MODULE_CAPA_SRV]  = NULL,
    #endif //(GAF_BAP_CAPA_SRV)
    #if (GAF_BAP_CAPA_CLI)
    [BAP_MODULE_CAPA_CLI]  = bap_capa_cli_msg_get_itf,
    #else // !(GAF_BAP_CAPA_CLI)
    [BAP_MODULE_CAPA_CLI]  = NULL,
    #endif //(GAF_BAP_CAPA_CLI)
};

/*
 * EXTERNAL FUNCTION
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * Get message interface for specific module in a layer
 *
 * @return message callback structure for a given module
 ****************************************************************************************
 */
const gaf_msg_cbs_t* bap_msg_module_itf_get(uint8_t module)
{
    const gaf_msg_cbs_t* p_ret = NULL;

    if ((module < BAP_MODULE_MAX)
            && (bap_msg_itf[module] != NULL))
    {
        p_ret = bap_msg_itf[module]();
    }

    return (p_ret);
}

#endif //(GAF_API_MSG)

/// @} BAP_MSG
