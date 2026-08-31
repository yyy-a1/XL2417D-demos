/**
 ****************************************************************************************
 *
 * @file bap_bc_scan.c
 *
 * @brief Basic Audio Profile - Broadcast Scan
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BAP_BC_SCAN Basic Audio Profile - Broadcast Scan
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "bap_bc_scan.h"        // Basic Audio Profile - Broadcast Scan Definitions

#if (GAF_BAP_BC_SCAN)

#include "bap_bc_int.h"         // Basic Audio Profile - Broadcast internals

#include "gaf_al.h"             // GAF adaptation layer API
#include "gapm_msg.h"           // GAP defines

#include "co_utils.h"           // Bit field manipulation
#include "co_endian.h"          // For packing/unpacking

#include <string.h>             // memset/memcpy usage
#include "ke_mem.h"             // for memory allocation
#include "../codec/bap_codec.h" // Codec API

/*
 * DEFINES
 ****************************************************************************************
 */

/// 1M PHY default Scan interval (10ms) in slots
#define BAP_BC_SCAN_INTERVAL_1M_DEFAULT (16)
/// 1M PHY default Scan window (5ms) in slots
#define BAP_BC_SCAN_WINDOW_1M_DEFAULT   (8)

#define BAP_BC_SCAN_PATTERN_SIZE        (3)
/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Scan User type
enum bap_bc_scan_user
{
    /// Application or upper layer software user
    BAP_BC_SCAN_USER_APPLI  = 0,
    /// Broadcast Assistant
    #if(GAF_BAP_BC_ASSIST)
    BAP_BC_SCAN_USER_ASSIST,
    #endif // (GAF_BAP_BC_ASSIST)
    /// Broadcast Delegator
    #if(GAF_BAP_BC_DELEG)
    BAP_BC_SCAN_USER_DELEG,
    #endif // (GAF_BAP_BC_DELEG)
};

/// dummy bit field meaning
enum bap_bc_scan_dummy_bf
{
    /// Source local identifier
    BAP_BC_SCAN_DUMMY_SRC_LID_LSB       = 0,
    BAP_BC_SCAN_DUMMY_SRC_LID_MASK      = 0x00FF,
    /// Upper Layer user (@see enum bap_bc_scan_user)
    BAP_BC_SCAN_DUMMY_USER_LSB          = 8,
    BAP_BC_SCAN_DUMMY_USER_MASK         = 0x0300,
    /// Procedure type (@see GAF_CODE_IDX)
    BAP_BC_SCAN_DUMMY_PROC_LSB          = 10,
    BAP_BC_SCAN_DUMMY_PROC_MASK         = 0xFC00,
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Content of Broadcast scan environment
typedef struct bap_bc_scan_env
{
    /// Set of callback functions for communication with upper layer
    const bap_bc_scan_cb_t* p_cb;
    /// Default scan parameters
    bap_bc_scan_param_t     scan_param;
    /// Scan activity local identifier
    uint8_t                 scan_act_lid;
    /// Filtering rules for periodic advertising report per activities (@see enum bap_bc_scan_report_filter_bf)
    uint8_t                 report_filter_bf[GAF_AL_ACT_MAX];
} bap_bc_scan_env_t;

/*
 * LOCAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */

/// Variable that contains Broadcast scan environment
__STATIC bap_bc_scan_env_t* p_bap_bc_scan_env = NULL;


/*
 * LOCAL FUNCTIONS DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Function that check validity of Audio announcement data.
 *
 * @param[in] length          Length of Service data
 * @param[in] p_data          Pointer to service data
 * @param[out] p_nb_subgroups Number of Sub-groups present in the broadcast group
 * @param[out] p_nb_streams   Number of Streams present in the broadcast group
 *
 * @return True is service data in periodic advertising is valid, False otherwise
 ****************************************************************************************
 */
__STATIC bool bap_bc_scan_pa_announce_check(uint8_t length, const uint8_t* p_data, uint8_t* p_nb_subgroups,
                                            uint8_t* p_nb_streams)
{
    bool valid = false;
    // pointer to last valid value
    const uint8_t* p_end = p_data + length;

    *p_nb_streams = 0;

    do
    {
        uint32_t stream_pos_bf = 0;
        uint32_t stream_pos_bit;
        uint8_t subgrp_id;
        uint8_t stream_id;

        // -----------------
        // ---- Level 1 ----
        // -----------------

        // presentation delay + Codec ID
        p_data += 8;
        if(p_data >= p_end) break;

        // Codec configuration
        p_data += *p_data + 1;
        if(p_data >= p_end) break;

        // Metadata
        p_data += *p_data + 1;
        if(p_data >= p_end) break;

        // Number of subgroup
        *p_nb_subgroups = *p_data;
        p_data += 1;

        if(p_data >= p_end) break;
        // check that there is at least one subgroup
        if(*p_nb_subgroups == 0) break;

        // -----------------
        // ---- Level 2 ----
        // -----------------
        for(subgrp_id = 0 ; subgrp_id < *p_nb_subgroups ; subgrp_id++)
        {
            uint8_t nb_streams;
            // Codec ID - 1 or 5 bytes
            p_data += (*p_data == GAF_CODEC_TYPE_SAME) ? 1 :  GAF_CODEC_ID_LEN;
            if(p_data >= p_end) break;

            // Codec configuration
            p_data += *p_data + 1;
            if(p_data >= p_end) break;

            // Metadata
            p_data += *p_data + 1;
            if(p_data >= p_end) break;

            // number of streams
            nb_streams = *p_data;
            p_data += 1;
            if(p_data >= p_end) break;

            // check that at least one stream is assigned
            if(nb_streams == 0) break;

            // fill list of stream index - don't know why it's needed
            for(stream_id = 0 ; stream_id < nb_streams ; stream_id++)
            {
                // check that stream position < maximum number of supported streams
                if(*p_data > BLE_BIS_MAX_NB) break;
                stream_pos_bit = CO_BIT(*p_data);
                // check if stream position not already assigned to another subgroup
                if((stream_pos_bit & stream_pos_bf) != 0) break;
                stream_pos_bf |= stream_pos_bit;
                *p_nb_streams += 1;
                p_data += 1;
                if(p_data >= p_end) break;
            }

            if(stream_id != nb_streams) break;
        }
        if(subgrp_id != *p_nb_subgroups) break;

        // -----------------
        // ---- Level 3 ----
        // -----------------

        // check list of streams
        for(stream_id = 0 ; stream_id < *p_nb_streams ; stream_id++)
        {
            // check that stream position < maximum number of supported streams
            if(*p_data > BLE_BIS_MAX_NB) break;
            stream_pos_bit = CO_BIT(*p_data);

            // check if stream position valid
            if((stream_pos_bit & stream_pos_bf) == 0) break;
            stream_pos_bf &= ~stream_pos_bit;
            p_data += 1;
            if(p_data >= p_end) break;

            // Codec configuration
            p_data += *p_data + 1;
            if(p_data >= p_end) break;
        }

        // check that level 3 extraction succeed
        if(stream_id != *p_nb_streams) break;
        if(stream_pos_bf != 0) break;

        // mark data structure valid
        valid = true;
    } while(0);

    return (valid);
}

/**
 ****************************************************************************************
 * @brief Unpack audio announcement data and inform upper layer software according to filtering rules
 *
 * @param[in] length          Length of Service data
 * @param[in] p_data          Pointer to service data
 * @param[in] nb_subgroups Number of Sub-groups present in the broadcast group
 * @param[in] nb_streams   Number of Streams present in the broadcast group
 *
 * @return True is service data in periodic advertising is valid, False otherwise
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_announce_unpack(uint8_t pa_lid, uint8_t length, const uint8_t* p_data, uint8_t nb_subgroups,
                                             uint8_t nb_streams)
{
    uint8_t report_filter_bf = p_bap_bc_scan_env->report_filter_bf[pa_lid];
    uint32_t pres_delay_us;
    const gaf_codec_id_t* p_codec_id;
    const gaf_ltv_t* p_cfg;
    const gaf_ltv_t* p_metadata;
    uint8_t subgrp_id;
    uint8_t stream_id;

    // -----------------
    // ---- Level 1 ----
    // -----------------
    // presentation delay
    pres_delay_us = co_btoh24(co_read24p(p_data));
    p_data += 3;
    // Codec ID
    p_codec_id = (const gaf_codec_id_t*) p_data;
    p_data += 5;

    // Codec configuration
    p_cfg = (const gaf_ltv_t*) ((*p_data != 0) ? p_data : NULL);
    p_data += *p_data + 1;

    // Metadata
    p_metadata = (const gaf_ltv_t*) ((*p_data != 0) ? p_data : NULL);
    p_data += *p_data + 1;

    // Number of subgroup
    p_data += 1;

    // send Group report if not filtered by upper layer
    if(GETB(report_filter_bf, BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_1))
    {
        p_bap_bc_scan_env->p_cb->cb_group_report(pa_lid, nb_subgroups, nb_streams, pres_delay_us, p_codec_id,
                                                 p_cfg, p_metadata);
    }

    // -----------------
    // ---- Level 2 ----
    // -----------------
    if(   GETB(report_filter_bf, BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_2)
       || GETB(report_filter_bf, BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_3))
    {
        for(subgrp_id = 0 ; subgrp_id < nb_subgroups ; subgrp_id++)
        {
            uint32_t stream_pos_bf = 0;
            uint8_t nb_subgrp_streams;

            // Codec ID - 1 or 5 bytes
            p_codec_id = (const gaf_codec_id_t*) ((*p_data == GAF_CODEC_TYPE_SAME) ? NULL : p_data);
            p_data += (*p_data == GAF_CODEC_TYPE_SAME) ? 1 :  GAF_CODEC_ID_LEN;

            // Codec configuration
            p_cfg = (const gaf_ltv_t*) ((*p_data != 0) ? p_data : NULL);
            p_data += *p_data + 1;

            // Metadata
            p_metadata = (const gaf_ltv_t*) ((*p_data != 0) ? p_data : NULL);
            p_data += *p_data + 1;

            // number of streams
            nb_subgrp_streams = *p_data;
            p_data += 1;


            // fill list of stream index - don't know why it's needed
            for(stream_id = 0 ; stream_id < nb_subgrp_streams ; stream_id++)
            {
                stream_pos_bf |= CO_BIT(*p_data);
                p_data += 1;
            }

            // send Sub-Group report if not filtered by upper layer
            if(GETB(report_filter_bf, BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_2))
            {
                p_bap_bc_scan_env->p_cb->cb_subgroup_report(pa_lid, subgrp_id, stream_pos_bf, p_codec_id,
                                                            p_cfg, p_metadata);
            }
        }
    }

    // -----------------
    // ---- Level 3 ----
    // -----------------
    if(GETB(report_filter_bf, BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_3))
    {
        // check list of streams
        for(stream_id = 0 ; stream_id < nb_streams ; stream_id++)
        {
            // Stream position
            uint8_t stream_pos = *p_data;
            p_data += 1;

            // Codec configuration
            p_cfg = (const gaf_ltv_t*) ((*p_data != 0) ? p_data : NULL);
            p_data += *p_data + 1;


            // send Stream report if not filtered by upper layer
            p_bap_bc_scan_env->p_cb->cb_stream_report(pa_lid, stream_pos, p_cfg);
        }
    }
}

/*
 * CALLBACK FUNCTIONS
 ****************************************************************************************
 */

/*
 * ISO ACCESS PROFILE CALLBACK FUNCTIONS
 ****************************************************************************************
 */



/*
 * ADAPTATION LAYER CALLBACK FUNCTIONS
 ****************************************************************************************
 */
/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_scan_start function.
 *        If succeed the scan is started.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] status        Start status code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_cb_start_cmp(uint8_t act_lid, uint16_t dummy, uint16_t status)
{
    if (p_bap_bc_scan_env != NULL)
    {
        if(dummy == GAF_INVALID_LID)
        {
            p_bap_bc_scan_env->p_cb->cb_cmp_evt(BAP_BC_SCAN_START, status, GAF_INVALID_LID);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_scan_stop function or if
 *        the scan is stopped due to an external event.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_cb_stopped(uint8_t act_lid, uint16_t dummy, uint16_t reason)
{
    if (p_bap_bc_scan_env != NULL)
    {
        if(dummy == GAF_INVALID_LID)
        {
            if(reason == GAP_ERR_TIMEOUT)
            {
                p_bap_bc_scan_env->p_cb->cb_timeout();
            }
            else
            {
                p_bap_bc_scan_env->p_cb->cb_cmp_evt(BAP_BC_SCAN_STOP, reason, GAF_INVALID_LID);
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when an advertising report is received that matches pattern (if present)
 *
 * @note Advertising report can be received by several scanner, buffer that contains report
 *       is not supposed to be altered or put in a list.
 *
 * @param[in] act_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] p_adv_report  Pointer to advertising data report.
 *                          In metadata some information about advertising report can be found
 *                          (@see gaf_al_adv_report_metadata_t)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_cb_report(uint8_t act_lid, uint16_t dummy, co_buf_t* p_adv_report)
{
    if (p_bap_bc_scan_env != NULL)
    {
        if(dummy == GAF_INVALID_LID)
        {
            // Pointer to set of callback function for communication with upper layer
            const bap_bc_scan_cb_t* p_cb = p_bap_bc_scan_env->p_cb;
            // Pointer to Buffer Metadata
            gaf_al_adv_report_metadata_t* p_meta = (gaf_al_adv_report_metadata_t*) co_buf_metadata(p_adv_report);

            p_cb->cb_found(&(p_meta->trans_addr), p_meta->adv_sid, co_buf_data_len(p_adv_report),
                                              co_buf_data(p_adv_report));
        }
    }
}


/// Scan activity callback
__STATIC const gaf_al_scan_cb_t bap_bc_scan_al_cb =
{
        .cb_start_cmp   = bap_bc_scan_cb_start_cmp,
        .cb_stopped     = bap_bc_scan_cb_stopped,
        .cb_report      = bap_bc_scan_cb_report,
};

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_per_sync_scan_start or
 *        @see gaf_al_per_sync_con_start functions.
 *        If succeed the periodic sync waits for an establishment
 *
 * @param[in] pa_lid        Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] status        Start status code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_cb_start_cmp(uint8_t pa_lid, uint16_t dummy, uint16_t status)
{
    if (p_bap_bc_scan_env != NULL)
    {
        const bap_bc_scan_int_cb_t* p_cb = NULL;
        uint16_t cmd_code = GAF_CODE(BAP, BC_SCAN, GETF(dummy, BAP_BC_SCAN_DUMMY_PROC));

        if(status != GAF_ERR_NO_ERROR)
        {
            // try to remove periodic adv sync activity
            gaf_al_per_sync_remove(pa_lid);
        }

        switch(GETF(dummy, BAP_BC_SCAN_DUMMY_USER))
        {
            #if(GAF_BAP_BC_ASSIST)
            case BAP_BC_SCAN_USER_ASSIST: { p_cb =  bap_bc_assist_scan_itf_get();  } break;
            #endif // (GAF_BAP_BC_ASSIST)
            #if(GAF_BAP_BC_DELEG)
            case BAP_BC_SCAN_USER_DELEG:  { p_cb =  bap_bc_deleg_scan_itf_get();   } break;
            #endif // (GAF_BAP_BC_DELEG)
            default: {  /* Nothing to do */ } break;
        }

        if (p_cb != NULL)
        {
            if (p_cb->cb_cmp_evt != NULL)
            {
                p_cb->cb_cmp_evt(pa_lid, GETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID), cmd_code, status);
            }
        }
        else
        {
            p_bap_bc_scan_env->p_cb->cb_cmp_evt(cmd_code, status, pa_lid);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_per_sync_stop function or if
 *        the periodic sync establishment is canceled or periodic sync is lost
 *
 * @param[in] pa_lid        Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] reason        Stop reason (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_cb_stopped(uint8_t pa_lid, uint16_t dummy, uint16_t reason)
{
    if (p_bap_bc_scan_env != NULL)
    {
        const bap_bc_scan_int_cb_t* p_cb = NULL;
        // try to remove periodic adv sync activity
        gaf_al_per_sync_remove(pa_lid);

        switch(GETF(dummy, BAP_BC_SCAN_DUMMY_USER))
        {
            #if(GAF_BAP_BC_ASSIST)
            case BAP_BC_SCAN_USER_ASSIST: { p_cb =  bap_bc_assist_scan_itf_get();  } break;
            #endif // (GAF_BAP_BC_ASSIST)
            #if(GAF_BAP_BC_DELEG)
            case BAP_BC_SCAN_USER_DELEG:  { p_cb =  bap_bc_deleg_scan_itf_get();   } break;
            #endif // (GAF_BAP_BC_DELEG)
            default: {  /* Nothing to do */ } break;
        }

        if((p_cb != NULL) && (p_cb->cb_pa_terminated != NULL))
        {
            p_cb->cb_pa_terminated(pa_lid, GETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID), reason);
        }

        p_bap_bc_scan_env->p_cb->cb_pa_terminated(pa_lid, reason);
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called when periodic sync has been established
 *
 * @param[in] pa_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] p_adv_addr    Pointer to periodic advertising address information
 * @param[in] serv_data     Only valid for a Periodic Advertising Sync Transfer, else ignore
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_cb_estab(uint8_t pa_lid, uint16_t dummy, const gap_per_adv_bdaddr_t* p_adv_addr,
                                      uint16_t serv_data)
{
    if (p_bap_bc_scan_env != NULL)
    {
        const bap_bc_scan_int_cb_t* p_cb = NULL;

        switch(GETF(dummy, BAP_BC_SCAN_DUMMY_USER))
        {
            #if(GAF_BAP_BC_ASSIST)
            case BAP_BC_SCAN_USER_ASSIST: { p_cb =  bap_bc_assist_scan_itf_get();  } break;
            #endif // (GAF_BAP_BC_ASSIST)
            #if(GAF_BAP_BC_DELEG)
            case BAP_BC_SCAN_USER_DELEG:  { p_cb =  bap_bc_deleg_scan_itf_get();   } break;
            #endif // (GAF_BAP_BC_DELEG)
            default: {  /* Nothing to do */ } break;
        }

        if((p_cb != NULL) && (p_cb->cb_pa_established != NULL))
        {
            p_cb->cb_pa_established(pa_lid, GETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID), p_adv_addr, serv_data);
        }

        p_bap_bc_scan_env->p_cb->cb_pa_established(pa_lid, p_adv_addr, serv_data);
    }
}

/**
 ****************************************************************************************
 * @brief Function called when a periodic advertising report is received *
 *
 * @param[in] pa_lid        Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] p_adv_report  Pointer to advertising data report.
 *                          In metadata some information about advertising report can be found
 *                          (@see gaf_al_adv_report_metadata_t)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_cb_report(uint8_t pa_lid, uint16_t dummy, co_buf_t* p_adv_report)
{
    if (p_bap_bc_scan_env != NULL)
    {
        uint8_t report_filter_bf = p_bap_bc_scan_env->report_filter_bf[pa_lid];

        if(GETB(report_filter_bf, BAP_BC_SCAN_REPORT_PER_ADV_DATA))
        {
            p_bap_bc_scan_env->p_cb->cb_pa_report(pa_lid, co_buf_data_len(p_adv_report), co_buf_data(p_adv_report));
        }

        // check if report must be parsed
        if(report_filter_bf & (  BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_1_BIT | BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_2_BIT
                               | BAP_BC_SCAN_REPORT_ANNOUNCE_LVL_3_BIT))
        {
            uint8_t* p_data = co_buf_data(p_adv_report);
            uint16_t length = co_buf_data_len(p_adv_report);

            while(length > 0)
            {
                uint8_t ad_type_len = *p_data;
                length -= 1;
                p_data += 1;

                // ignore 0 length
                if(ad_type_len == 0) continue;
                // stop if advertising data is invalid
                if(ad_type_len > length) break;

                // AD Type check
                if((*p_data == GAP_AD_TYPE_SERVICE_16_BIT_DATA) && (length > GAF_ADV_SVC_DATA_HEAD_LENGTH))
                {
                    uint16_t svc_uuid = co_btohs(co_read16p(p_data + 1));

                    // check if expected service UUID found
                    if(svc_uuid == GATT_SVC_BASIC_AUDIO_ANNOUNCEMENT)
                    {
                        uint8_t nb_subgroups;
                        uint8_t nb_streams;

                        p_data      += GAF_ADV_SVC_DATA_HEAD_LENGTH;
                        ad_type_len -= GAF_ADV_SVC_DATA_HEAD_LENGTH;

                        // Check audio announcement data validity
                        if(bap_bc_scan_pa_announce_check(ad_type_len, p_data, &nb_subgroups, &nb_streams))
                        {
                            // extract audio announcement data and inform upper layer application
                            bap_bc_scan_pa_announce_unpack(pa_lid, ad_type_len, p_data, nb_subgroups, nb_streams);
                        }

                        // nothing more to do
                        break;
                    }
                }

                // continue search
                length -= ad_type_len;
                p_data += ad_type_len;
            }
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function called when a BIG Info report is received
 *
 * @param[in] pa_lid       Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] p_report      Pointer to structure that contains Big Info data
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_cb_big_info(uint8_t pa_lid, uint16_t dummy, const gap_big_info_t* p_report)
{
    if (p_bap_bc_scan_env != NULL)
    {
        const bap_bc_scan_int_cb_t* p_cb = NULL;

        switch(GETF(dummy, BAP_BC_SCAN_DUMMY_USER))
        {
            #if(GAF_BAP_BC_ASSIST)
            case BAP_BC_SCAN_USER_ASSIST: { p_cb =  bap_bc_assist_scan_itf_get();  } break;
            #endif // (GAF_BAP_BC_ASSIST)
            #if(GAF_BAP_BC_DELEG)
            case BAP_BC_SCAN_USER_DELEG:  { p_cb =  bap_bc_deleg_scan_itf_get();   } break;
            #endif // (GAF_BAP_BC_DELEG)
            default: {  /* Nothing to do */ } break;
        }

        if((p_cb != NULL) && (p_cb->cb_big_info_report != NULL))
        {
            p_cb->cb_big_info_report(pa_lid, GETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID), p_report);
        }

        // check if application expect a BIG Info Report
        if(GETB(p_bap_bc_scan_env->report_filter_bf[pa_lid], BAP_BC_SCAN_REPORT_BIG_INFO))
        {
            p_bap_bc_scan_env->p_cb->cb_big_info_report(pa_lid, p_report);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Callback function called as result of @see gaf_al_per_sync_transfer function
 *
 * @param[in] pa_lid        Activity local identifier
 * @param[in] dummy         Dummy parameter
 * @param[in] status        Start status code (@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC void bap_bc_scan_pa_cb_transfer_cmp(uint8_t act_lid, uint16_t dummy, uint16_t status)
{
    if (p_bap_bc_scan_env != NULL)
    {
        const bap_bc_scan_int_cb_t* p_cb = bap_bc_assist_scan_itf_get();

        if (p_cb->cb_cmp_evt != NULL)
        {
            p_cb->cb_cmp_evt(act_lid, GETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID), BAP_BC_SCAN_PA_TRANSFER, status);
        }
    }
}

/// Periodic adv sync activity callback
__STATIC const gaf_al_per_sync_cb_t bap_bc_scan_pa_al_cb =
{
    .cb_start_cmp    = bap_bc_scan_pa_cb_start_cmp,
    .cb_stopped      = bap_bc_scan_pa_cb_stopped,
    .cb_estab        = bap_bc_scan_pa_cb_estab,
    .cb_report       = bap_bc_scan_pa_cb_report,
    .cb_big_info     = bap_bc_scan_pa_cb_big_info,
    .cb_transfer_cmp = bap_bc_scan_pa_cb_transfer_cmp,
};

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Create a periodic sync activity
 *
 * @param[in]  user               Scan user (@see enum bap_bc_scan_user)
 * @param[in]  src_lid            Source local identifier (valid if user isn't the application)
 * @param[in]  cmd_code           Command code used for periodic sync start (@see enum bap_bc_scan_cmd_codes)
 * @param[in]  con_lid            Connection local index, required for past
 * @param[in]  p_adv_addr         Pointer to periodic advertising address information (can be NULL for a PAST)
 * @param[out] p_pa_lid           Pointert at which allocated Periodic Advertising local index will be returned
 *
 * @return Status of function execution(@see enum gaf_err)
 ****************************************************************************************
 */
__STATIC uint16_t bap_bc_scan_pa_add(uint8_t user, uint8_t src_lid, uint16_t cmd_code, uint8_t con_lid,
                                     const gap_per_adv_bdaddr_t* p_adv_addr, uint8_t* p_pa_lid)
{
    uint16_t status;

    do
    {
        uint16_t dummy = 0;
        gaf_al_scan_param_t param_1m;
//        gaf_al_scan_param_t param_coded; // TODO
        param_1m.interval_slot    = p_bap_bc_scan_env->scan_param.intv_1m_slot;
        param_1m.window_slot      = p_bap_bc_scan_env->scan_param.wd_1m_slot;
//        param_coded.interval_slot = p_bap_bc_scan_env->scan_param.intv_coded_slot;
//        param_coded.window_slot   = p_bap_bc_scan_env->scan_param.wd_coded_slot;

        // check if action can be performed
        if(p_bap_bc_scan_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // parameter sanity check
        if((p_pa_lid == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // Set Dummy field
        SETF(dummy, BAP_BC_SCAN_DUMMY_USER,    user);
        SETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID, src_lid);
        SETF(dummy, BAP_BC_SCAN_DUMMY_PROC,    GAF_CODE_IDX(cmd_code));

        // create periodic sync activity
        status = gaf_al_per_sync_create(dummy, (cmd_code == BAP_BC_SCAN_PA_SYNCHRONIZE_CON) ? true : false,
                                        &(param_1m), NULL, p_adv_addr, con_lid, &bap_bc_scan_pa_al_cb, p_pa_lid);

    } while(0);

    return (status);
}

/*
 * EXTERNAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Initialize the Broadcast scan module
 *
 * @param[in] init_type  Type of initialization (@see enum rwip_init_type)
 ****************************************************************************************
 */
void bap_bc_scan_init(uint8_t init_type)
{
    if (p_bap_bc_scan_env != NULL)
    {
        ke_free(p_bap_bc_scan_env);
        p_bap_bc_scan_env = NULL;
    }
}

/**
 ****************************************************************************************
 * @brief Configure broadcast scan module
 *
 * @param[in] role_bf       BAP requested role bit field (@see enum bap_role_bf)
 * @param[in] p_bc_scan_cfg Scan configuration
 * @param[in] p_cb          Pointer to callback structure
 *
 * @return status of function execution (@see gaf_err)
 ****************************************************************************************
 */
uint16_t bap_bc_scan_configure(uint32_t role_bf, const bap_bc_scan_cfg_t* p_bc_scan_cfg, const bap_bc_scan_cb_t* p_cb)
{
    // Status
    uint16_t status = GAF_ERR_COMMAND_DISALLOWED;

    do
    {
        if (p_bap_bc_scan_env != NULL) break;

        // Check provided parameters
        if (   (p_cb == NULL) || (p_cb->cb_cmp_evt == NULL) || (p_cb->cb_found == NULL) || (p_cb->cb_timeout == NULL)
            || (p_cb->cb_pa_established == NULL) || (p_cb->cb_pa_terminated == NULL) || (p_cb->cb_pa_report == NULL)
            || (p_cb->cb_big_info_report == NULL) || (p_cb->cb_group_report == NULL) || (p_cb->cb_subgroup_report == NULL)
            || (p_cb->cb_stream_report == NULL))
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // if delegator is supported, check if request callback are set
        if (GETB(role_bf, BAP_ROLE_SUPP_BC_DELEG))
        {
            if ((p_cb->cb_pa_sync_req == NULL) || (p_cb->cb_pa_terminate_req == NULL))
            {
                status = GAF_ERR_INVALID_PARAM;
                break;
            }
        }

        // Allocate environment for Basic Audio Profile Broadcast Scan
        p_bap_bc_scan_env = (bap_bc_scan_env_t*)ke_malloc(sizeof(bap_bc_scan_env_t), KE_MEM_ENV);

        if (p_bap_bc_scan_env != NULL)
        {
            uint8_t pattern[BAP_BC_SCAN_PATTERN_SIZE];
            uint8_t scan_act_lid;
            gaf_al_scan_param_t param_1m = { BAP_BC_SCAN_INTERVAL_1M_DEFAULT, BAP_BC_SCAN_WINDOW_1M_DEFAULT };

            // Initialize allocated structure
            memset(p_bap_bc_scan_env, 0, sizeof(bap_bc_scan_env_t));
            p_bap_bc_scan_env->scan_param.intv_1m_slot = param_1m.interval_slot;
            p_bap_bc_scan_env->scan_param.wd_1m_slot   = param_1m.window_slot;

            // Create a scan activity with default parameters
            pattern[0] = GAP_AD_TYPE_SERVICE_16_BIT_DATA;
            co_write16p(&(pattern[1]), co_btohs(GATT_SVC_BCAST_AUDIO_ANNOUNCEMENT));

            status = gaf_al_scan_create(GAF_INVALID_LID, GAPM_SCAN_TYPE_OBSERVER, BAP_BC_SCAN_PATTERN_SIZE, pattern,
                                        &param_1m, NULL, &bap_bc_scan_al_cb, &scan_act_lid);

            // Sanity check
            ASSERT_WARN(status == GAF_ERR_NO_ERROR, 0, 0);
            if(status != GAF_ERR_NO_ERROR)
            {
                // free environment memory
                ke_free(p_bap_bc_scan_env);
                p_bap_bc_scan_env = NULL;
            }
            else
            {
                p_bap_bc_scan_env->p_cb         = p_cb;
                p_bap_bc_scan_env->scan_act_lid = scan_act_lid;
            }
        }
        else
        {
            status = GAF_ERR_INSUFFICIENT_RESOURCES;
        }
    } while(0);

    return (status);
}


/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

uint16_t bap_bc_scan_set_params(const bap_bc_scan_param_t* p_scan_param)
{
    uint16_t status = GAF_ERR_NOT_CONFIGURED;

    if(p_scan_param == NULL)
    {
        status = GAF_ERR_INVALID_PARAM;
    }
    else if(p_bap_bc_scan_env != NULL)
    {
        gaf_al_scan_param_t param_1m;
//        gaf_al_scan_param_t param_coded;
        p_bap_bc_scan_env->scan_param = *p_scan_param;

        param_1m.interval_slot    = p_scan_param->intv_1m_slot;
        param_1m.window_slot      = p_scan_param->wd_1m_slot;
//        param_coded.interval_slot = p_scan_param->intv_coded_slot;
//        param_coded.window_slot   = p_scan_param->wd_coded_slot;

        // TODO need more information about configuration bit field
        status = gaf_al_scan_param_upd(p_bap_bc_scan_env->scan_act_lid, &param_1m, NULL /* &param_coded */ );
    }

    return (status);
}

uint16_t bap_bc_scan_start(uint16_t timeout_s)
{
    uint16_t status = GAF_ERR_NOT_CONFIGURED;

    if(p_bap_bc_scan_env != NULL)
    {
        status = gaf_al_scan_start(p_bap_bc_scan_env->scan_act_lid, timeout_s);
    }

    return (status);
}

uint16_t bap_bc_scan_stop(void)
{
    uint16_t status = GAF_ERR_NOT_CONFIGURED;

    if(p_bap_bc_scan_env != NULL)
    {
        status = gaf_al_scan_stop(p_bap_bc_scan_env->scan_act_lid);
    }

    return (status);
}


uint16_t bap_bc_scan_pa_synchronize(const gap_per_adv_bdaddr_t* p_adv_addr, uint16_t skip, uint8_t report_filter_bf,
                             uint16_t sync_to, uint16_t timeout_s, uint8_t* p_pa_lid)
{
    uint16_t status;

    do
    {
        // check if periodic advertising report is expected
        bool adv_report_en = (((report_filter_bf) & ~BAP_BC_SCAN_REPORT_BIG_INFO_BIT) != 0);

        // parameter sanity check
        if(p_adv_addr == NULL)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // create periodic sync activity
        status = bap_bc_scan_pa_add(BAP_BC_SCAN_USER_APPLI, 0, BAP_BC_SCAN_PA_SYNCHRONIZE, GAP_INVALID_CONIDX,
                                    p_adv_addr, p_pa_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // start periodic sync
        status = gaf_al_per_sync_start(*p_pa_lid, sync_to, skip, adv_report_en,
                                       GETB(report_filter_bf, BAP_BC_SCAN_REPORT_BIG_INFO), timeout_s);

        if(status != GAF_ERR_NO_ERROR)
        {
            // remove periodic adv sync created
            gaf_al_per_sync_remove(*p_pa_lid);
            *p_pa_lid = GAF_INVALID_LID;
        }
        else
        {
            // keep report filter rule
            p_bap_bc_scan_env->report_filter_bf[*p_pa_lid] = report_filter_bf;
        }
    } while(0);

    return (status);
}


uint16_t bap_bc_scan_pa_synchronize_con(uint8_t con_lid, uint16_t skip, uint8_t report_filter_bf,
                                 uint16_t sync_to, uint8_t* p_pa_lid)
{
    uint16_t status;

    do
    {
        // check if periodic advertising report is expected
        bool adv_report_en = (((report_filter_bf) & ~BAP_BC_SCAN_REPORT_BIG_INFO_BIT) != 0);

        // create periodic sync activity
        status = bap_bc_scan_pa_add(BAP_BC_SCAN_USER_APPLI, 0, BAP_BC_SCAN_PA_SYNCHRONIZE_CON, con_lid, NULL, p_pa_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // start periodic sync
        status = gaf_al_per_sync_start(*p_pa_lid, sync_to, skip, adv_report_en,
                                           GETB(report_filter_bf, BAP_BC_SCAN_REPORT_BIG_INFO), 0);
        if(status != GAF_ERR_NO_ERROR)
        {
            // try to remove periodic adv sync activity
            gaf_al_per_sync_remove(*p_pa_lid);
            *p_pa_lid = GAF_INVALID_LID;
        }
        else
        {
            // keep report filter rule
            p_bap_bc_scan_env->report_filter_bf[*p_pa_lid] = report_filter_bf;
        }
    } while(0);

    return (status);
}

#if (GAF_BAP_BC_DELEG)
uint16_t bap_bc_scan_pa_synchronize_from_deleg(uint8_t src_lid, const gap_per_adv_bdaddr_t* p_adv_addr,
                                        uint16_t skip, uint8_t report_filter_bf, uint16_t sync_to, uint16_t timeout_s,
                                        uint8_t* p_pa_lid)
{
    uint16_t status;

    do
    {
        // check if periodic advertising report is expected
        bool adv_report_en = (((report_filter_bf) & ~BAP_BC_SCAN_REPORT_BIG_INFO_BIT) != 0);

        // parameter sanity check
        if(p_adv_addr == NULL)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // create periodic sync activity
        status = bap_bc_scan_pa_add(BAP_BC_SCAN_USER_DELEG, src_lid, BAP_BC_SCAN_PA_SYNCHRONIZE, GAP_INVALID_CONIDX,
                                    p_adv_addr, p_pa_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // start periodic sync
        status = gaf_al_per_sync_start(*p_pa_lid, sync_to, skip, adv_report_en, true, timeout_s);

        if(status != GAF_ERR_NO_ERROR)
        {
            // remove periodic adv sync created
            gaf_al_per_sync_remove(*p_pa_lid);
            *p_pa_lid = GAF_INVALID_LID;
        }
        else
        {
            // keep report filter rule
            p_bap_bc_scan_env->report_filter_bf[*p_pa_lid] = report_filter_bf;
        }
    } while(0);

    return (status);
}

uint16_t bap_bc_scan_pa_synchronize_req_from_deleg(uint8_t src_lid, uint8_t con_lid, const gap_per_adv_bdaddr_t* p_adv_addr,
                                            bool past, uint8_t* p_pa_lid)
{
    uint16_t status;

    do
    {
        // parameter sanity check
        if(p_adv_addr == NULL)
        {
            status = GAF_ERR_INVALID_PARAM;
            break;
        }

        // create periodic sync activity
        status = bap_bc_scan_pa_add(BAP_BC_SCAN_USER_DELEG, src_lid,
                                    (past ? BAP_BC_SCAN_PA_SYNCHRONIZE_CON : BAP_BC_SCAN_PA_SYNCHRONIZE),
                                    con_lid, p_adv_addr, p_pa_lid);
        if(status != GAF_ERR_NO_ERROR) break;

        // Ask application to accept or reject PA Sync establishement
        p_bap_bc_scan_env->p_cb->cb_pa_sync_req(*p_pa_lid, src_lid, con_lid, p_adv_addr);
    } while(0);

    return (status);
}

uint16_t bap_bc_scan_pa_terminate_req_from_deleg(uint8_t pa_lid, uint8_t src_lid, uint8_t con_lid)
{
    uint16_t status;

    do
    {
        uint16_t dummy;

        // retrieve dummy field
        status = gaf_al_per_sync_dummy_get(pa_lid, &dummy);
        if(status != GAF_ERR_NO_ERROR) break;

        // check that user and source lid are valid
        if(   (GETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID) != src_lid)
           || (GETF(dummy, BAP_BC_SCAN_DUMMY_USER) != BAP_BC_SCAN_USER_DELEG))
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        // ask application if Periodic sync can be terminated
        p_bap_bc_scan_env->p_cb->cb_pa_terminate_req(pa_lid, src_lid, con_lid);
    } while(0);

    return (status);
}
#endif // (GAF_BAP_BC_DELEG)


#if (GAF_BAP_BC_ASSIST)
uint16_t bap_bc_scan_pa_synchronize_from_assist(const gap_per_adv_bdaddr_t* p_adv_addr, uint8_t* p_pa_lid)
{
    // Create Periodic Synchronization activity
    uint16_t status = bap_bc_scan_pa_add(BAP_BC_SCAN_USER_ASSIST, GAF_INVALID_LID, BAP_BC_SCAN_PA_SYNCHRONIZE,
                                         GAF_INVALID_LID, p_adv_addr, p_pa_lid);

    if (status == GAF_ERR_NO_ERROR)
    {
        // Initiate synchronization with a Periodic Advertising
        status = gaf_al_per_sync_start(*p_pa_lid, 6000, 0, false, false, 0);

        if (status != GAF_ERR_NO_ERROR)
        {
            // Remove the created activity
            gaf_al_per_sync_remove(*p_pa_lid);
            *p_pa_lid = GAF_INVALID_LID;
        }
        else
        {
            // keep report filter rule
            p_bap_bc_scan_env->report_filter_bf[*p_pa_lid] = 0;
        }
    }

    return (status);
}

uint16_t bap_bc_scan_pa_terminate_from_assist(uint8_t pa_lid)
{
    // Stop indicated Periodic Synchronization activity
    uint16_t status = gaf_al_per_sync_stop(pa_lid);

    if (status != GAF_ERR_NO_ERROR)
    {
        // Try to remove the indicated activity
        gaf_al_per_sync_remove(pa_lid);
    }

    return (status);
}

bool bap_bc_scan_pa_is_synced(const gap_per_adv_bdaddr_t* p_adv_addr, uint8_t* p_pa_lid)
{
    // Return if synchronization with a Periodic Advertising has been established
    return (gaf_al_per_sync_is_synced(p_adv_addr, p_pa_lid));
}
#endif //(GAF_BAP_BC_ASSIST)

uint16_t bap_bc_scan_pa_transfer(uint8_t pa_lid, uint8_t con_lid)
{
    // Status
    uint16_t status;

    if (p_bap_bc_scan_env != NULL)
    {
        // Transfer information about synchronization with a Periodic Advertising
        status = gaf_al_per_sync_transfer(pa_lid, con_lid);
    }
    else
    {
        status = GAF_ERR_NOT_CONFIGURED;
    }

    return (status);
}

uint16_t bap_bc_scan_pa_terminate(uint8_t pa_lid)
{
    uint16_t status;

    do
    {
        // check if action can be performed
        if(p_bap_bc_scan_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // create periodic sync activity
        status = gaf_al_per_sync_stop(pa_lid);
        if(status != GAF_ERR_NO_ERROR)
        {
            // try to remove periodic adv sync activity
            gaf_al_per_sync_remove(pa_lid);
        }
    } while(0);

    return (status);
}

uint16_t bap_bc_scan_pa_report_ctrl(uint8_t pa_lid, uint8_t report_filter_bf)
{
    uint16_t status;

    do
    {
        // check if periodic advertising report is expected
        bool adv_report_en = (((report_filter_bf) & ~BAP_BC_SCAN_REPORT_BIG_INFO_BIT) != 0);
        bool big_info_report = GETB(report_filter_bf, BAP_BC_SCAN_REPORT_BIG_INFO);

        // check if action can be performed
        if(p_bap_bc_scan_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        #if (GAF_BAP_BC_DELEG)
        {
            uint16_t dummy;
             // retrieve dummy field
            status = gaf_al_per_sync_dummy_get(pa_lid, &dummy);
            if(status != GAF_ERR_NO_ERROR) break;

            // Force reception of BIG Info report if user is a delegator
            if(GETF(dummy, BAP_BC_SCAN_DUMMY_USER) == BAP_BC_SCAN_USER_DELEG)
            {
                big_info_report = true;
            }
        }
        #endif // (GAF_BAP_BC_DELEG)

        // create periodic sync activity
        status = gaf_al_per_sync_report_ctrl(pa_lid, adv_report_en, big_info_report);

        // keep report filter rule
        if(status == GAF_ERR_NO_ERROR)
        {
            p_bap_bc_scan_env->report_filter_bf[pa_lid] = report_filter_bf;
        }
    } while(0);

    return (status);
}

uint16_t bap_bc_scan_pa_synchronize_cfm(uint8_t pa_lid, bool accept, uint16_t skip, uint8_t report_filter_bf,
                                 uint16_t sync_to, uint16_t timeout_s)
{
    uint16_t status = GAF_ERR_LOCAL_NOT_SUPPORT;

    #if (GAF_BAP_BC_DELEG)
    do
    {
        uint16_t dummy;
        uint16_t cmd_code;

        // check if periodic advertising report is expected
        bool adv_report_en = (((report_filter_bf) & ~BAP_BC_SCAN_REPORT_BIG_INFO_BIT) != 0);

        // check if action can be performed
        if(p_bap_bc_scan_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // retrieve dummy field
        status = gaf_al_per_sync_dummy_get(pa_lid, &dummy);
        if(status != GAF_ERR_NO_ERROR) break;

        // check that user and source lid are valid
        if(GETF(dummy, BAP_BC_SCAN_DUMMY_USER) != BAP_BC_SCAN_USER_DELEG)
        {
            status = GAF_ERR_COMMAND_DISALLOWED;
            break;
        }

        cmd_code = GETF(dummy, BAP_BC_SCAN_DUMMY_PROC) == GAF_CODE_IDX(BAP_BC_SCAN_PA_SYNCHRONIZE)
                 ? BAP_BC_SCAN_PA_SYNCHRONIZE : BAP_BC_SCAN_PA_SYNCHRONIZE_CON;

        if(accept)
        {
            // start periodic sync
            status = gaf_al_per_sync_start(pa_lid, sync_to, skip, adv_report_en, true, timeout_s);
        }

        if(!accept || (status != GAF_ERR_NO_ERROR))
        {
            const bap_bc_scan_int_cb_t* p_cb = bap_bc_deleg_scan_itf_get();
            // remove periodic adv sync created
            gaf_al_per_sync_remove(pa_lid);

            // inform that request has been rejected
            if(p_cb->cb_cmp_evt != NULL)
            {
                p_cb->cb_cmp_evt(pa_lid, GETF(dummy, BAP_BC_SCAN_DUMMY_SRC_LID), cmd_code, GAF_ERR_FAILED);
            }
        }
        else
        {
            // keep report filter rule
            p_bap_bc_scan_env->report_filter_bf[pa_lid] = report_filter_bf;
        }
    } while(0);
    #endif  // (GAF_BAP_BC_DELEG)

    return (status);


}

uint16_t bap_bc_scan_pa_terminate_cfm(uint8_t pa_lid, bool accept)
{
    uint16_t status = GAF_ERR_LOCAL_NOT_SUPPORT;

    #if (GAF_BAP_BC_DELEG)
    do
    {
        uint16_t dummy;

        // check if action can be performed
        if(p_bap_bc_scan_env == NULL)
        {
            status = GAF_ERR_NOT_CONFIGURED;
            break;
        }

        // retrieve dummy field
        status = gaf_al_per_sync_dummy_get(pa_lid, &dummy);
        if(status != GAF_ERR_NO_ERROR) break;

        if(accept)
        {
            // create periodic sync activity
            status = gaf_al_per_sync_stop(pa_lid);
            if(status != GAF_ERR_NO_ERROR)
            {
                // try to remove periodic adv sync activity
                gaf_al_per_sync_remove(pa_lid);
            }
        }
    } while(0);
    #endif  // (GAF_BAP_BC_DELEG)

    return (status);
}

#endif //(GAF_BAP_BC_SCAN)

/// @} BAP_BC_SCAN
