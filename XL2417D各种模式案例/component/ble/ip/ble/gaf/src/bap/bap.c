/**
 ****************************************************************************************
 *
 * @file bap.c
 *
 * @brief Basic Audio Profile
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP Basic Audio Profile
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap.h"                // Basic Audio Profile Definitions

#if (GAF_BAP)

#include "gaf_int.h"            // GAF Internal Definitions
#if (GAF_BAP_BC_SRC)
#include "bap_bc_src.h"         // Basic Audio Profile - Broadcast Source
#endif //(GAF_BAP_BC_SRC)
#if (GAF_BAP_BC_SINK)
#include "bap_bc_sink.h"        // Basic Audio Profile - Broadcast Sink
#endif //(GAF_BAP_BC_SINK)
#if (GAF_BAP_BC_SCAN)
#include "bap_bc_scan.h"        // Basic Audio Profile - Broadcast Scan
#endif //(GAF_BAP_BC_SCAN)
#if (GAF_BAP_BC_ASSIST)
#include "bap_bc_assist.h"      // Basic Audio Profile - Broadcast Assistant
#endif //(GAF_BAP_BC_ASSIST)
#if (GAF_BAP_BC_DELEG)
#include "bap_bc_deleg.h"       // Basic Audio Profile - Broadcast Delegator
#endif //(GAF_BAP_BC_DELEG)
#if (GAF_BAP_UC_SRV)
#include "bap_uc_srv.h"         // Basic Audio Profile - Unicast Server
#endif //(GAF_BAP_UC_SRV)
#if (GAF_BAP_UC_CLI)
#include "bap_uc_cli.h"         // Basic Audio Profile - Unicast Client
#endif //(GAF_BAP_UC_CLI)
#if (GAF_BAP_CAPA_SRV)
#include "bap_capa_srv.h"       // Basic Audio Profile - Capabilities Server
#endif //(GAF_BAP_CAPA_SRV)
#if (GAF_BAP_CAPA_CLI)
#include "bap_capa_cli.h"       // Basic Audio Profile - Capabilities Client
#endif //(GAF_BAP_CAPA_CLI)

/*
 * EXTERNAL FUNCTIONS DECLARATION
 ****************************************************************************************
 */

#if (GAF_BAP_BC_SRC)
/// Functions present in bap_bc_src.c
extern void bap_bc_src_init(uint8_t init_type);
extern uint16_t bap_bc_src_configure(const bap_bc_src_cb_t* p_cb);
#endif // (GAF_BAP_BC_SRC)

#if (GAF_BAP_BC_SINK)
/// Functions present in bap_bc_sink.c
extern void bap_bc_sink_init(uint8_t init_type);
extern uint16_t bap_bc_sink_configure(uint32_t role_bf, const bap_bc_sink_cb_t* p_cb);
#endif // (GAF_BAP_BC_SINK)

#if (GAF_BAP_BC_SCAN)
/// Functions present in bap_bc_scan.c
extern void bap_bc_scan_init(uint8_t init_type);
extern uint16_t bap_bc_scan_configure(uint32_t role_bf, const bap_bc_scan_cfg_t* p_bc_scan_cfg, const bap_bc_scan_cb_t* p_cb);
#endif // (GAF_BAP_BC_SCAN)

#if (GAF_BAP_BC_ASSIST)
/// Functions present in bap_bc_assist.c
extern void bap_bc_assist_init(uint8_t init_type);
extern void bap_bc_assist_disconnect(uint8_t con_lid);
extern uint16_t bap_bc_assist_configure(const bap_bc_assist_cb_t* p_cb, bap_bc_assist_cfg_t* p_cfg);
#endif // (GAF_BAP_BC_ASSIST)

#if (GAF_BAP_BC_DELEG)
/// Functions present in bap_bc_deleg.c
extern void bap_bc_deleg_init(uint8_t init_type);
extern void bap_bc_deleg_disconnect(uint8_t con_lid);
extern uint16_t bap_bc_deleg_configure(const bap_bc_deleg_cb_t* p_cb, const bap_bc_deleg_cfg_t* p_cfg);
#endif // (GAF_BAP_BC_DELEG)

#if (GAF_BAP_UC_SRV)
/// Functions present in bap_uc_srv.c
extern void bap_uc_srv_init(uint8_t init_type);
extern void bap_uc_srv_disconnect(uint8_t con_lid);
extern uint16_t bap_uc_srv_configure(const bap_uc_srv_cb_t* p_cb, bap_uc_srv_cfg_t* p_cfg);
#endif // (GAF_BAP_UC_SRV)

#if (GAF_BAP_UC_CLI)
/// Functions present in bap_uc_cli.c
extern void bap_uc_cli_init(uint8_t init_type);
extern void bap_uc_cli_disconnect(uint8_t con_lid);
extern uint16_t bap_uc_cli_configure(const bap_uc_cli_cb_t* p_cb, bap_uc_cli_cfg_t* p_cfg);
#endif // (GAF_BAP_UC_CLI)

#if (GAF_BAP_CAPA_SRV)
/// Functions present in bap_capa_srv.c
extern void bap_capa_srv_init(uint8_t init_type);
extern void bap_capa_srv_disconnect(uint8_t con_lid);
extern uint16_t bap_capa_srv_configure(const bap_capa_srv_cb_t* p_cb, bap_capa_srv_cfg_t* p_cfg);
#endif // (GAF_BAP_CAPA_SRV)

#if (GAF_BAP_CAPA_CLI)
/// Functions present in bap_capa_cli.c
extern void bap_capa_cli_init(uint8_t init_type);
extern void bap_capa_cli_disconnect(uint8_t con_lid);
extern uint16_t bap_capa_cli_configure(const bap_capa_cli_cb_t* p_cb, bap_capa_cli_cfg_t* p_cfg);
#endif // (GAF_BAP_CAPA_CLI)

#if (GAF_AL)
extern uint16_t gaf_al_configure(void);
#endif // (GAF_AL)

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void bap_init(uint8_t init_type)
{
    if (init_type != RWIP_INIT)
    {
        #if (GAF_BAP_BC_SRC)
        // Initialize Basic Audio Profile - Broadcast Source block
        bap_bc_src_init(init_type);
        #endif //(GAF_BAP_BC_SRC)
        #if (GAF_BAP_BC_SINK)
        // Initialize Basic Audio Profile - Broadcast Sink block
        bap_bc_sink_init(init_type);
        #endif //(GAF_BAP_BC_SINK)
        #if (GAF_BAP_BC_SCAN)
        // Initialize Basic Audio Profile - Broadcast Scan block
        bap_bc_scan_init(init_type);
        #endif //(GAF_BAP_BC_SCAN)
        #if (GAF_BAP_BC_ASSIST)
        // Initialize Basic Audio Profile - Broadcast Assistant block
        bap_bc_assist_init(init_type);
        #endif //(GAF_BAP_BC_ASSIST)
        #if (GAF_BAP_BC_DELEG)
        // Initialize Basic Audio Profile - Broadcast Delegator block
        bap_bc_deleg_init(init_type);
        #endif //(GAF_BAP_BC_DELEG)
        #if (GAF_BAP_UC_SRV)
        // Initialize Basic Audio Profile - Unicast Server block
        bap_uc_srv_init(init_type);
        #endif //(GAF_BAP_UC_SRV)
        #if (GAF_BAP_UC_CLI)
        // Initialize Basic Audio Profile - Unicast Client block
        bap_uc_cli_init(init_type);
        #endif //(GAF_BAP_UC_CLI)
        #if (GAF_BAP_CAPA_SRV)
        // Initialize Basic Audio Profile - Capabilities Server block
        bap_capa_srv_init(init_type);
        #endif //(GAF_BAP_CAPA_SRV)
        #if (GAF_BAP_CAPA_CLI)
        // Initialize Basic Audio Profile - Capabilities Client block
        bap_capa_cli_init(init_type);
        #endif //(GAF_BAP_CAPA_CLI)
    }
}

void bap_disconnect(uint8_t con_lid)
{
    #if (GAF_BAP_BC_ASSIST)
    // Forward the information to Basic Audio Profile - Broadcast Assistant block
    bap_bc_assist_disconnect(con_lid);
    #endif //(GAF_BAP_BC_ASSIST)
    #if (GAF_BAP_BC_DELEG)
    // Forward the information to Basic Audio Profile - Broadcast Delegator block
    bap_bc_deleg_disconnect(con_lid);
    #endif //(GAF_BAP_BC_DELEG)
    #if (GAF_BAP_UC_SRV)
    // Forward the information to Basic Audio Profile - Unicast Server block
    bap_uc_srv_disconnect(con_lid);
    #endif //(GAF_BAP_UC_SRV)
    #if (GAF_BAP_UC_CLI)
    // Forward the information to Basic Audio Profile - Unicast Client block
    bap_uc_cli_disconnect(con_lid);
    #endif //(GAF_BAP_UC_CLI)
    #if (GAF_BAP_CAPA_SRV)
    // Forward the information to Basic Audio Profile - Capabilities Server block
    bap_capa_srv_disconnect(con_lid);
    #endif //(GAF_BAP_CAPA_SRV)
    #if (GAF_BAP_CAPA_CLI)
    // Forward the information to Basic Audio Profile - Capabilities Client block
    bap_capa_cli_disconnect(con_lid);
    #endif //(GAF_BAP_CAPA_CLI)
}


uint16_t bap_configure(uint32_t role_bf, bap_capa_srv_cfg_t* p_capa_srv_cfg, bap_capa_cli_cfg_t* p_capa_cli_cfg,
                       bap_uc_srv_cfg_t* p_uc_srv_cfg, bap_uc_cli_cfg_t* p_uc_cli_cfg,
                       bap_bc_scan_cfg_t* p_bc_scan_cfg, bap_bc_deleg_cfg_t* p_bc_deleg_cfg,
                       bap_bc_assist_cfg_t* p_bc_assist_cfg, const bap_cb_t* p_cb)
{
    // Status
    uint16_t status = GAF_ERR_NO_ERROR;
    // Update fields according to compilation flags
    uint32_t supp_role_bf = (GAF_BAP_CAPA_SRV  << BAP_ROLE_SUPP_CAPA_SRV_POS)
                          | (GAF_BAP_CAPA_CLI  << BAP_ROLE_SUPP_CAPA_CLI_POS)
                          | (GAF_BAP_UC_SRV    << BAP_ROLE_SUPP_UC_SRV_POS)
                          | (GAF_BAP_UC_CLI    << BAP_ROLE_SUPP_UC_CLI_POS)
                          | (GAF_BAP_BC_SRC    << BAP_ROLE_SUPP_BC_SRC_POS)
                          | (GAF_BAP_BC_SINK   << BAP_ROLE_SUPP_BC_SINK_POS)
                          | (GAF_BAP_BC_SCAN   << BAP_ROLE_SUPP_BC_SCAN_POS)
                          | (GAF_BAP_BC_ASSIST << BAP_ROLE_SUPP_BC_ASSIST_POS)
                          | (GAF_BAP_BC_DELEG  << BAP_ROLE_SUPP_BC_DELEG_POS);

    role_bf &= supp_role_bf;

    if(GETB(role_bf, BAP_ROLE_SUPP_BC_SINK) || GETB(role_bf, BAP_ROLE_SUPP_BC_ASSIST))
    {
        SETB(role_bf, BAP_ROLE_SUPP_BC_SCAN, true);
    }

    do
    {
        if (p_cb == NULL)
        {
           status = GAF_ERR_INVALID_PARAM;
           break;
        }

        if (role_bf == 0)
        {
           status = GAF_ERR_LOCAL_NOT_SUPPORT;
           break;
        }

        #if (GAF_BAP_BC_SRC)
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_SRC)
               && (p_cb->p_bc_src_cb == NULL))
        {
           status = GAF_ERR_INVALID_PARAM;
           break;
        }
        #endif //(GAF_BAP_BC_SRC)

        #if (GAF_BAP_BC_DELEG)
        if(GETB(role_bf, BAP_ROLE_SUPP_BC_DELEG))
        {
            // Broadcast Sink and scan role required
            SETB(role_bf, BAP_ROLE_SUPP_BC_SINK, true);
            SETB(role_bf, BAP_ROLE_SUPP_BC_SCAN, true);
        }
        #endif // (GAF_BAP_BC_DELEG)


        #if (GAF_BAP_BC_ASSIST)
        if(GETB(role_bf, BAP_ROLE_SUPP_BC_ASSIST))
        {
            // Broadcast Scan role required
            SETB(role_bf, BAP_ROLE_SUPP_BC_SCAN, true);
        }
        #endif // (GAF_BAP_BC_ASSIST)

        #if (GAF_BAP_BC_SINK)
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_SINK))
        {
           if (p_cb->p_bc_sink_cb == NULL)
           {
               status = GAF_ERR_INVALID_PARAM;
               break;
           }
           else
           {
               // Broadcast Scan role required
               SETB(role_bf, BAP_ROLE_SUPP_BC_SCAN, true);
           }
        }
        #endif //(GAF_BAP_BC_SCAN)

        #if (GAF_BAP_BC_SCAN)
        if (   GETB(role_bf, BAP_ROLE_SUPP_BC_SCAN)
            && (p_cb->p_bc_scan_cb == NULL))
        {
           status = GAF_ERR_INVALID_PARAM;
           break;
        }
        #endif //(GAF_BAP_BC_SCAN)

        #if (GAF_BAP_UC_SRV)
        if (GETB(role_bf, BAP_ROLE_SUPP_UC_SRV)
                && (p_cb->p_uc_srv_cb == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }
        #endif //(GAF_BAP_UC_SRV)

        #if (GAF_BAP_UC_CLI)
        if (GETB(role_bf, BAP_ROLE_SUPP_UC_CLI)
                && (p_cb->p_uc_cli_cb == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }
        #endif //(GAF_BAP_UC_CLI)

        #if (GAF_BAP_CAPA_SRV)
        if (GETB(role_bf, BAP_ROLE_SUPP_CAPA_SRV)
                && (p_cb->p_capa_srv_cb == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }
        #endif //(GAF_BAP_CAPA_SRV)

        #if (GAF_BAP_CAPA_CLI)
        if (GETB(role_bf, BAP_ROLE_SUPP_CAPA_CLI)
                && (p_cb->p_capa_cli_cb == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }
        #endif //(GAF_BAP_CAPA_CLI)

        #if (GAF_AL)
        if (   GETB(role_bf, BAP_ROLE_SUPP_BC_SRC)
            || GETB(role_bf, BAP_ROLE_SUPP_BC_SCAN)
            || GETB(role_bf, BAP_ROLE_SUPP_BC_SINK)
            || GETB(role_bf, BAP_ROLE_SUPP_BC_DELEG)
            || GETB(role_bf, BAP_ROLE_SUPP_BC_ASSIST))
        {
           status = gaf_al_configure();

           if (status != GAF_ERR_NO_ERROR)
           {
               break;
           }
        }
        #endif //(GAF_AL)

        #if (GAF_BAP_BC_SRC)
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_SRC))
        {
            // Configure Basic Audio Profile - Broadcast Source block
            status = bap_bc_src_configure(p_cb->p_bc_src_cb);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_BC_SRC)

        #if (GAF_BAP_BC_SCAN)
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_SCAN))
        {
            // Configure Basic Audio Profile - Broadcast Scan block
            status = bap_bc_scan_configure(role_bf, p_bc_scan_cfg, p_cb->p_bc_scan_cb);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_BC_SCAN)

        #if (GAF_BAP_BC_SINK)
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_SINK))
        {
            // Configure Basic Audio Profile - Broadcast Sink block
            status = bap_bc_sink_configure(role_bf, p_cb->p_bc_sink_cb);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_BC_SINK)

        #if (GAF_BAP_BC_DELEG)
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_DELEG))
        {
            // Configure Basic Audio Profile - Broadcast Delegator block
            status = bap_bc_deleg_configure(p_cb->p_bc_deleg_cb, p_bc_deleg_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_BC_DELEG)

        #if (GAF_BAP_BC_ASSIST)
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_ASSIST))
        {
            // Configure Basic Audio Profile - Broadcast Assistant block
            status = bap_bc_assist_configure(p_cb->p_bc_assist_cb, p_bc_assist_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_BC_ASSIST)

        #if (GAF_BAP_UC_SRV)
        if (GETB(role_bf, BAP_ROLE_SUPP_UC_SRV))
        {
            // Configure Basic Audio Profile - Unicast Server block
            status = bap_uc_srv_configure(p_cb->p_uc_srv_cb, p_uc_srv_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_UC_SRV)

        #if (GAF_BAP_UC_CLI)
        if (GETB(role_bf, BAP_ROLE_SUPP_UC_CLI))
        {
            // Configure Basic Audio Profile - Unicast Client block
            status = bap_uc_cli_configure(p_cb->p_uc_cli_cb, p_uc_cli_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_UC_CLI)

        #if (GAF_BAP_CAPA_SRV)
        if (GETB(role_bf, BAP_ROLE_SUPP_CAPA_SRV))
        {
            // Configure Basic Audio Profile - Capabilities Server block
            status = bap_capa_srv_configure(p_cb->p_capa_srv_cb, p_capa_srv_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_CAPA_SRV)

        #if (GAF_BAP_CAPA_CLI)
        if (GETB(role_bf, BAP_ROLE_SUPP_CAPA_CLI))
        {
            // Configure Basic Audio Profile - Capabilities Client block
            status = bap_capa_cli_configure(p_cb->p_capa_cli_cb, p_capa_cli_cfg);

            if (status != GAF_ERR_NO_ERROR)
            {
               break;
            }
        }
        #endif //(GAF_BAP_CAPA_CLI)
    } while(0);

    return (status);
}

#endif //(GAF_BAP)

/// @} BAP
