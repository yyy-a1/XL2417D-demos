/**
 ****************************************************************************************
 *
 * @file cgmc.c
 *
 * @brief Continuous Glucose Monitoring Profile Collector implementation.
 *
 * Copyright (C) RivieraWaves 2009-2020
 *
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @addtogroup CGMC
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"

#if (BLE_CGM_CLIENT)
#include "cgmc.h"
#include "gap.h"
#include "gatt.h"
#include "prf_utils.h"
#include "prf.h"

#include "co_utils.h"
#include "co_endian.h"
#include "co_time.h"

#include <string.h>
#include "ke_mem.h"


/*
 * DEFINES
 ****************************************************************************************
 */

/// Maximum number of Client task instances

/// 30 seconds control point timeout timer (in milliseconds)
#define CGMC_CP_TIMEOUT         (30000)

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// Environment variable for each Connections
typedef struct cgmc_cnx_env
{
    /// RACP timer
    co_time_timer_t     racp_timer;
    /// Special OPS Control point timer
    co_time_timer_t     opscp_timer;
    /// CGM sensor supported features
    uint32_t            features;
    /// Glucose Service Characteristics
    cgmc_cgms_content_t cgms;
    /// counter used to check service uniqueness
    uint8_t             nb_svc;
    /// Client is in discovering state
    bool                discover;
    /// Control point operation on-going (@see enum cgmp_racp_opcodes_id)
    uint8_t             racp_op_code;
    /// Special OPS Control point operation on-going (@see enum cgmp_spec_ops_opcodes_id)
    uint8_t             opscp_op_code;
} cgmc_cnx_env_t;

/// Client environment variable
typedef struct cgmc_env
{
    /// profile environment
    prf_hdr_t            prf_env;
    /// Environment variable pointer for each connections
    cgmc_cnx_env_t*      p_env[BLE_CONNECTION_MAX];
    /// GATT User local identifier
    uint8_t              user_lid;
} cgmc_env_t;


/*
 * GLOBAL VARIABLES
 ****************************************************************************************
 */

/// State machine used to retrieve Continuous Glucose Monitoring Service characteristics information
const prf_char_def_t cgmc_cgms_char[CGMC_CHAR_MAX] =
{
    [CGMC_CHAR_MEAS]              = { GATT_CHAR_CGM_MEASUREMENT,          ATT_REQ(PRES, MAND),     (PROP(N))             },

    [CGMC_CHAR_FEAT]              = { GATT_CHAR_CGM_FEATURES,             ATT_REQ(PRES, MAND),     (PROP(RD))            },

    [CGMC_CHAR_STATUS]            = { GATT_CHAR_CGM_STATUS,               ATT_REQ(PRES, MAND),     (PROP(RD))            },

    [CGMC_CHAR_SESS_ST_TIME]      = { GATT_CHAR_CGM_SESSION_START,        ATT_REQ(PRES, MAND),     (PROP(WR) | PROP(RD)) },

    [CGMC_CHAR_SESS_RUN_TIME]     = { GATT_CHAR_CGM_SESSION_RUN,          ATT_REQ(PRES, MAND),     (PROP(RD))            },

    [CGMC_CHAR_RACP]              = { GATT_CHAR_REC_ACCESS_CTRL_PT,       ATT_REQ(PRES, MAND),     (PROP(WR) | PROP(I))  },

    [CGMC_CHAR_SPEC_OPS_CTRL_PT]  = { GATT_CHAR_CGM_SPECIFIC_OPS_CTRL_PT, ATT_REQ(PRES, MAND),     (PROP(WR) | PROP(I))  },
};

/// State machine used to retrieve Continuous Glucose Monitoring Service characteristic Description information
const prf_desc_def_t cgmc_cgms_char_desc[CGMC_DESC_MAX] =
{
    /// Client config
    [CGMC_DESC_MEAS_CCC]                 = { GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), CGMC_CHAR_MEAS             },
    /// Client config
    [CGMC_DESC_RACP_CCC]                 = { GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), CGMC_CHAR_RACP             },
    /// Client config
    [CGMC_DESC_SPEC_OPS_CTRL_PT_CCC]     = { GATT_DESC_CLIENT_CHAR_CFG, ATT_REQ(PRES, MAND), CGMC_CHAR_SPEC_OPS_CTRL_PT },
};

/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send discovery results to application.
 *
 * @param[in] p_buf         Buffer that contains CRC value
 * @param[in] features      Feature bit field
 *
 * @return Status of E2E-CRC check
 *****************************************************************************************
 */
__STATIC uint16_t cgmc_e2e_crc_check(co_buf_t* p_buf, uint32_t features)
{
    uint16_t status = GAP_ERR_NO_ERROR;

    if (GETB(features, CGM_FEAT_E2E_CRC_SUP))
    {
        if(co_buf_data_len(p_buf) >= 2)
        {
            uint16_t rx_crc;
            uint16_t exp_crc;
            // remove crc
            co_buf_tail_release(p_buf, 2);
            rx_crc = co_read16p(co_buf_tail(p_buf));
            exp_crc = prf_e2e_crc(p_buf);

            // only take reading if crc match
            if (rx_crc != exp_crc)
            {
                status = CGM_ERROR_INVALID_CRC;
            }
        }
        else
        {
            status = CGM_ERROR_INVALID_CRC;
        }
    }

    return status;
}


/**
 ****************************************************************************************
 * @brief Append E2E-CRC if supported by CGM sensor
 *
 * @param[in] p_buf         Buffer where CRC value can be append
 * @param[in] features      Feature bit field
 *****************************************************************************************
 */
__STATIC void cgmc_e2e_crc_append(co_buf_t* p_buf, uint32_t features)
{
    if (GETB(features, CGM_FEAT_E2E_CRC_SUP))
    {
        uint16_t crc;

        crc = prf_e2e_crc(p_buf);

        co_write16p(co_buf_tail(p_buf), crc);
        co_buf_tail_reserve(p_buf, 2);
    }
}



/**
 ****************************************************************************************
 * @brief Send discovery results to application.
 *
 * @param p_cgmc_env    Client Role task environment
 * @param conidx        Connection index
 * @param status        Response status code
 *****************************************************************************************
 */
__STATIC void cgmc_enable_cmp(cgmc_env_t* p_cgmc_env, uint8_t conidx, uint16_t status)
{
    const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;

    if(p_cgmc_env != NULL)
    {
        cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
        p_cb->cb_enable_cmp(conidx, status, p_con_env->features, &(p_con_env->cgms));

        if (status != GAP_ERR_NO_ERROR)
        {
            // clean-up environment variable allocated for task instance
            ke_free(p_con_env);
            p_cgmc_env->p_env[conidx] = NULL;
        }
        else
        {
             p_con_env->discover = false;

             // Register profile handle to catch gatt indications
             gatt_cli_event_register(conidx, p_cgmc_env->user_lid, p_con_env->cgms.svc.shdl,
                                     p_con_env->cgms.svc.ehdl);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Send read result to application,.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the request
 * @param[in] val_id        Value Identifier (@see enum cgmc_val_id)
 * @param[in] p_data        Pointer to buffer that contains data value
 ****************************************************************************************
 */
__STATIC void cgmc_read_val_cmp(uint8_t conidx, uint16_t status, uint8_t val_id, co_buf_t* p_data)
{
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;
        cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
        switch (val_id)
        {
            // Read CGM Feature Characteristic value
            case (CGMC_VAL_FEATURES):
            {
                // If enabled in CGM Features @see common cgm_features
                cgm_feat_value_t features;
                memset(&features, 0, sizeof(cgm_feat_value_t));

                if(status == GAP_ERR_NO_ERROR)
                {
                    features.cgm_feat = co_read24p(co_buf_data(p_data));

                    // check E2E-CRC
                    status = cgmc_e2e_crc_check(p_data, features.cgm_feat);

                    if(status == GAP_ERR_NO_ERROR)
                    {
                        p_con_env->features = features.cgm_feat;

                        // remove feature field
                        co_buf_head_release(p_data, 3);

                        features.type_samp = ((co_buf_data(p_data)[0] >> 0) & 0x0F);
                        features.samp_loc  = ((co_buf_data(p_data)[0] >> 4) & 0x0F);
                    }
                }

                // Send response to host
                if(!p_con_env->discover)
                {
                    p_cb->cb_read_features_cmp(conidx, status, &features);
                }
                else
                {
                    cgmc_enable_cmp(p_cgmc_env, conidx, status);
                }
            } break;

            // Read CGM Status Characteristic
            case CGMC_VAL_STATUS:
            {
                cgm_status_t status_val;
                memset(&status_val, 0, sizeof(cgm_status_t));

                if(status == GAP_ERR_NO_ERROR)
                {
                    // check E2E-CRC
                    status = cgmc_e2e_crc_check(p_data, p_con_env->features);
                }

                if(status == GAP_ERR_NO_ERROR)
                {
                    status_val.time_offset   = co_btohs(co_read16p(co_buf_data(p_data)));
                    co_buf_head_release(p_data, 2);
                    status_val.warning       = co_buf_data(p_data)[0];
                    co_buf_head_release(p_data, 1);
                    status_val.cal_temp      = co_buf_data(p_data)[0];
                    co_buf_head_release(p_data, 1);
                    status_val.annunc_status = co_buf_data(p_data)[0];
                    co_buf_head_release(p_data, 1);
                }

                p_cb->cb_read_status_cmp(conidx, status, &status_val);

            } break;
            // Session Start Time Characteristic
            case CGMC_VAL_SESSION_START_TIME:
            {
                cgm_sess_start_time_t start_time;
                memset(&start_time, 0, sizeof(cgm_feat_value_t));

                if(status == GAP_ERR_NO_ERROR)
                {
                    // check E2E-CRC
                    status = cgmc_e2e_crc_check(p_data, p_con_env->features);
                }

                if(status == GAP_ERR_NO_ERROR)
                {
                    prf_unpack_date_time(p_data, &(start_time.date_time));
                    start_time.time_zone         = co_buf_data(p_data)[0];
                    co_buf_head_release(p_data, 1);
                    start_time.dst_offset        = co_buf_data(p_data)[0];
                }

                p_cb->cb_read_sess_start_time_cmp(conidx, status, &start_time);

            } break;
            // Session Run Time Characteristic
            case CGMC_VAL_SESSION_RUN_TIME:
            {
                uint16_t sess_run_time = 0;

                if(status == GAP_ERR_NO_ERROR)
                {
                    // check E2E-CRC
                    status = cgmc_e2e_crc_check(p_data, p_con_env->features);
                }

                if(status == GAP_ERR_NO_ERROR)
                {
                    sess_run_time  = co_btohs(co_read16p(co_buf_data(p_data)));
                    co_buf_head_release(p_data, 2);
                }

                p_cb->cb_read_sess_run_time_cmp(conidx, status, sess_run_time);

            } break;

            // Read Client Characteristic Configuration Descriptor value
            case (CGMC_VAL_CCC_MEASUREMENT):
            case (CGMC_VAL_CCC_RACP):
            case (CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT):
            {
                uint16_t cfg_val = 0;

                if(status == GAP_ERR_NO_ERROR)
                {
                    cfg_val = co_btohs(co_read16p(co_buf_data(p_data)));
                }

                p_cb->cb_read_cfg_cmp(conidx, status, val_id, cfg_val);
            } break;

            default:
            {
                ASSERT_ERR(0);
            } break;
        }
    }
}

/**
 ****************************************************************************************
 * @brief Perform Value read procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] val_id        Value Identifier (@see enum cgmc_val_id)
 ****************************************************************************************
 */
__STATIC uint16_t cgmc_read_val(uint8_t conidx, uint16_t val_id)
{
    uint16_t status = PRF_ERR_REQ_DISALLOWED;
    // Client environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        if ((conidx < BLE_CONNECTION_MAX) && (p_cgmc_env->p_env[conidx] != NULL) && (!p_cgmc_env->p_env[conidx]->discover))
        {
            cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
            uint16_t hdl;
            cgmc_cgms_content_t* p_cgms = &(p_con_env->cgms);

            switch(val_id)
            {
                case CGMC_VAL_FEATURES:                 { hdl = p_cgms->chars[CGMC_CHAR_FEAT].val_hdl;                  } break;
                case CGMC_VAL_STATUS:                   { hdl = p_cgms->chars[CGMC_CHAR_STATUS].val_hdl;                } break;
                case CGMC_VAL_SESSION_START_TIME:       { hdl = p_cgms->chars[CGMC_CHAR_SESS_ST_TIME].val_hdl;          } break;
                case CGMC_VAL_SESSION_RUN_TIME:         { hdl = p_cgms->chars[CGMC_CHAR_SESS_RUN_TIME].val_hdl;         } break;
                case CGMC_VAL_CCC_MEASUREMENT:          { hdl = p_cgms->descs[CGMC_DESC_MEAS_CCC].desc_hdl;             } break;
                case CGMC_VAL_CCC_RACP:                 { hdl = p_cgms->descs[CGMC_DESC_RACP_CCC].desc_hdl;             } break;
                case CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT: { hdl = p_cgms->descs[CGMC_DESC_SPEC_OPS_CTRL_PT_CCC].desc_hdl; } break;
                default:                                { hdl = GATT_INVALID_HDL;                                       } break;
            }

            if(hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_INEXISTENT_HDL;
            }
            else
            {
                // perform read request
                status = gatt_cli_read(conidx, p_cgmc_env->user_lid, val_id, hdl, 0, 0);
            }
        }
    }

    return (status);
}


/**
 ****************************************************************************************
 * @brief Packs Record access Control Point data
 *
 * @param[in] p_buf            Pointer to output buffer
 * @param[in] req_op_code      Requested Operation Code (@see cgmp_racp_opcodes_id)
 * @param[in] func_operator    Function operator (see enum glp_racp_operator)
 * @param[in] filter_type      Filter type (@see enum glp_racp_filter)
 * @param[in] min_time_offset  Pointer to minimum filter range parameter
 * @param[in] max_time_offset  Pointer to maximum filter range parameter
 *
 * @return Function execution status
 ****************************************************************************************
 */
__STATIC uint16_t cgmc_pack_racp_req(co_buf_t* p_buf, uint8_t op_code, uint8_t func_operator,
                                     uint8_t filter_type, uint16_t min_time_offset, uint16_t max_time_offset)
{
    uint16_t status = GAP_ERR_NO_ERROR;

    // command op code
    co_buf_tail(p_buf)[0] = op_code;
    co_buf_tail_reserve(p_buf, 1);


    // Abort operation don't require any other parameter
    if (op_code != CGMP_OPCODE_ABORT_OP)
    {
        // operator of the function
        co_buf_tail(p_buf)[0] = func_operator;
        co_buf_tail_reserve(p_buf, 1);

        // check if request requires operand (filter)
        if ((func_operator >= CGMP_OP_LT_OR_EQ) || (func_operator <= CGMP_OP_WITHIN_RANGE_OF))
        {
            // command filter type
            co_buf_tail(p_buf)[0] = filter_type;
            co_buf_tail_reserve(p_buf, 1);

            // minimum value
            if ((func_operator == CGMP_OP_GT_OR_EQ) || (func_operator == CGMP_OP_WITHIN_RANGE_OF))
            {
                // minimum value
                co_write16p(co_buf_tail(p_buf), co_htobs(min_time_offset));
                co_buf_tail_reserve(p_buf, 2);
            }

            // maximum value
            if ((func_operator == CGMP_OP_LT_OR_EQ) || (func_operator == CGMP_OP_WITHIN_RANGE_OF))
            {
                // maximum value
                co_write16p(co_buf_tail(p_buf), co_htobs(max_time_offset));
                co_buf_tail_reserve(p_buf, 2);
            }
        }
    }
    else
    {
        // operator of the function
        co_buf_tail(p_buf)[0] = CGMP_OP_NULL;
        co_buf_tail_reserve(p_buf, 1);
    }

    return (status);
}


/**
 ****************************************************************************************
 * @brief Packs Record access Control Point data
 *
 * @param[in] p_buf           Pointer to output buffer
 * @param[in] opcode          Control Point OpCode @see enum cgmp_spec_ops_opcodes_id
 * @param[in] features            Feature bit field
 * @param[in] p_operand       Pointer to operand enum specific to opcode
 *
 * @return Function execution status
 ****************************************************************************************
 */
__STATIC uint16_t cgmc_pack_opscp_req(co_buf_t* p_buf, uint8_t op_code, uint32_t features,
                                      const union cgm_ops_operand* p_operand)
{
    uint16_t status = GAP_ERR_NO_ERROR;

    // command op code
    co_buf_tail(p_buf)[0] = op_code;
    co_buf_tail_reserve(p_buf, 1);

    // TODO response - check with PTS if this field is always present - and how to handle it.
    co_buf_tail(p_buf)[0] = 0;
    co_buf_tail_reserve(p_buf, 1);

    switch(op_code)
    {
        case CGMP_OPS_CODE_SET_CGM_COM_INTVL:
        {
            co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->intvl));
            co_buf_tail_reserve(p_buf, 2);
        } break;
        case CGMP_OPS_CODE_SET_GLUC_CALIB_VALUE:
        {
            if (GETB(features, CGM_FEAT_CALIB_SUP))
            {
                // Glucose Concentration at Calibration
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.cal_gluc_concent));
                co_buf_tail_reserve(p_buf, 2);
                // Calibration Time in minutes
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.cal_time));
                co_buf_tail_reserve(p_buf, 2);
                // Calibration Type of Sample @see common enum cgmp_type_sample_id
                co_buf_tail(p_buf)[0] = p_operand->calib.cal_type_spl;
                co_buf_tail_reserve(p_buf, 1);
                // Calibration Location of Sample @see common enum cgmp_sample_location_id
                co_buf_tail(p_buf)[0] = p_operand->calib.cal_spl_loc;
                co_buf_tail_reserve(p_buf, 1);
                // Next Calibration Time in minutes
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.next_cal_time));
                co_buf_tail_reserve(p_buf, 2);
                // Calibration Record Number
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.cal_record_num));
                co_buf_tail_reserve(p_buf, 2);
                // Calibration Status - bitfield @see common enum cgmp_calib_status_bf
                co_buf_tail(p_buf)[0] = p_operand->calib.cal_status;
                co_buf_tail_reserve(p_buf, 1);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_GET_GLUC_CALIB_VALUE:
        {
            if (GETB(features, CGM_FEAT_CALIB_SUP))
            {
                // Calibration Record Number
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->cal_data_record_num));
                co_buf_tail_reserve(p_buf, 2);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_SET_PAT_HIGH_ALERT_LEVEL:
        {
            if (GETB(features, CGM_FEAT_PAT_HIGH_LOW_ALERT_SUP))
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->pat_high_bg));
                co_buf_tail_reserve(p_buf, 2);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_SET_PAT_LOW_ALERT_LEVEL:
        {
            if (GETB(features, CGM_FEAT_PAT_HIGH_LOW_ALERT_SUP))
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->pat_low_bg));
                co_buf_tail_reserve(p_buf, 2);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_SET_HYPO_ALERT_LEVEL:
        {
            if (GETB(features, CGM_FEAT_HYPO_ALERT_SUP))
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->hypo_alert_level));
                co_buf_tail_reserve(p_buf, 2);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_SET_HYPER_ALERT_LEVEL:
        {
            if (GETB(features, CGM_FEAT_HYPER_ALERT_SUP))
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->hyper_alert_level));
                co_buf_tail_reserve(p_buf, 2);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_SET_RATE_OF_DECR_ALERT_LEVEL:
        {
            if (GETB(features, CGM_FEAT_RATE_OF_INCR_DECR_ALERT_SUP))
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->rate_decr_alert_level));
                co_buf_tail_reserve(p_buf, 2);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_SET_RATE_OF_INCR_ALERT_LEVEL:
        {
            if (GETB(features, CGM_FEAT_RATE_OF_INCR_DECR_ALERT_SUP))
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->rate_incr_alert_level));
                co_buf_tail_reserve(p_buf, 2);
            }
            else
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        // valid codes with no parameters
        case CGMP_OPS_CODE_GET_CGM_COM_INTVL:
        case CGMP_OPS_CODE_START_SESS:
        case CGMP_OPS_CODE_STOP_SESS:
        {

        } break;

        case CGMP_OPS_CODE_GET_PAT_HIGH_ALERT_LEVEL:
        case CGMP_OPS_CODE_GET_PAT_LOW_ALERT_LEVEL:
        {
            if (!GETB(features, CGM_FEAT_PAT_HIGH_LOW_ALERT_SUP))
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_GET_HYPO_ALERT_LEVEL:
        {
            if (!GETB(features, CGM_FEAT_HYPO_ALERT_SUP))
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_GET_HYPER_ALERT_LEVEL:
        {
            if (!GETB(features, CGM_FEAT_HYPER_ALERT_SUP))
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_GET_RATE_OF_DECR_ALERT_LEVEL:
        case CGMP_OPS_CODE_GET_RATE_OF_INCR_ALERT_LEVEL:
        {
            if (!GETB(features, CGM_FEAT_RATE_OF_INCR_DECR_ALERT_SUP))
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        case CGMP_OPS_CODE_RESET_DEV_SPEC_ALERT:
        {
            if (!GETB(features, CGM_FEAT_DEV_SPEC_ALERT_SUP))
            {
                status = PRF_ERR_FEATURE_NOT_SUPPORTED;
            }
        } break;

        // Invalid codes for request
        default :
        {
            status = PRF_ERR_INVALID_PARAM;
        } break;
    }

    // add E2E-CRC if applicable
    cgmc_e2e_crc_append(p_buf, features);

    return (status);
}


/**
 ****************************************************************************************
 * @brief Unpacks measurement data and sends the indication
 * @param[in] p_cgmc_env    Environment variable
 * @param[in] conidx        Connection index
 * @param[in] p_buf         Pointer of input buffer received
 ****************************************************************************************
 */
__STATIC void cgmc_unpack_meas(cgmc_env_t* p_cgmc_env, uint8_t conidx, co_buf_t* p_buf)
{
    cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];

    // measurement contains value size
    uint8_t meas_length = co_buf_data(p_buf)[0];

    // check E2C CRC
    if((meas_length == co_buf_data_len(p_buf)) && (cgmc_e2e_crc_check(p_buf, p_con_env->features) == GAP_ERR_NO_ERROR))
    {
        const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;
        cgm_meas_value_t meas;
        memset(&meas, 0, sizeof(cgm_meas_value_t));

        // remove value size
        co_buf_head_release(p_buf, 1);

        // Flags
        meas.flags = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, 1);

        // CGM Glucose Concentration (SFLOAT/16bit)
        meas.gluc_concent = co_btohs(co_read16p(co_buf_data(p_buf)));
        co_buf_head_release(p_buf, 2);

        // Time Offset
        meas.time_offset = co_btohs(co_read16p(co_buf_data(p_buf)));
        co_buf_head_release(p_buf, 2);

        // verify flags vs supported_features
        // annunciation data
        if (GETB(meas.flags, CGM_MEAS_FLAGS_SENSOR_STATUS_ANNUNC_WARN))
        {
            meas.warn = co_buf_data(p_buf)[0];
            co_buf_head_release(p_buf, 1);
        }
        if (GETB(meas.flags, CGM_MEAS_FLAGS_SENSOR_STATUS_ANNUNC_CAL_TEMP))
        {
            meas.cal_temp = co_buf_data(p_buf)[0];
            co_buf_head_release(p_buf, 1);
        }
        if (GETB(meas.flags, CGM_MEAS_FLAGS_SENSOR_STATUS_ANNUNC_STATUS))
        {
            meas.sensor_status = co_buf_data(p_buf)[0];
            co_buf_head_release(p_buf, 1);
        }

        // Trend data
        if (GETB(meas.flags, CGM_MEAS_FLAGS_CGM_TREND_INFO))
        {
            meas.trend_info = co_btohs(co_read16p(co_buf_data(p_buf)));
            co_buf_head_release(p_buf, 2);
        }

        // Quality data
        if (GETB(meas.flags, CGM_MEAS_FLAGS_CGM_QUALITY))
        {
            meas.quality = co_btohs(co_read16p(co_buf_data(p_buf)));
            co_buf_head_release(p_buf, 2);
        }

        // Inform application about received vector
        p_cb->cb_meas(conidx, &meas);
    }
}

/**
 ****************************************************************************************
 * @brief Unpacks Record Access Control Point data and sends the indication
 * @param[in] p_cgmc_env    Environment variable
 * @param[in] conidx        Connection index
 * @param[in] p_buf         Pointer of input buffer received
 ****************************************************************************************
 */
__STATIC void cgmc_unpack_racp_rsp(cgmc_env_t* p_cgmc_env, uint8_t conidx, co_buf_t* p_buf)
{
    bool valid = (co_buf_data_len(p_buf) >= 4);

    uint8_t op_code;
    uint8_t req_op_code;
    uint8_t racp_status;
    uint16_t num_of_record = 0;

    // Response Op code
    op_code = co_buf_data(p_buf)[0];
    co_buf_head_release(p_buf, 1);

    // Operator value (can be ignored)
    co_buf_head_release(p_buf, 1);

    if(op_code == CGMP_OPCODE_RSP_CODE)
    {
        // Requested operation code
        req_op_code = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, 1);

        // RACP Status value
        racp_status = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, 1);
    }
    else if(op_code == CGMP_OPCODE_NUM_OF_STRD_RECS_RSP)
    {
        req_op_code = CGMP_OPCODE_REP_NUM_OF_STRD_RECS;
        racp_status = CGMP_RSP_SUCCESS;

        num_of_record = co_btohs(co_read16p(co_buf_data(p_buf)));
        co_buf_head_release(p_buf, 2);
    }
    else
    {
        valid = false;
    }

    if(valid && ((req_op_code == p_cgmc_env->p_env[conidx]->racp_op_code) || (req_op_code == CGMP_OPCODE_ABORT_OP)))
    {
        const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;

        if(req_op_code != CGMP_OPCODE_ABORT_OP)
        {
            p_cgmc_env->p_env[conidx]->racp_op_code = CGMP_OPCODE_RESERVED;
        }

        // stop timer
        co_time_timer_stop(&(p_cgmc_env->p_env[conidx]->racp_timer));

        // provide control point response
        p_cb->cb_racp_rsp_recv(conidx, req_op_code, racp_status, num_of_record);
    }
}

/**
 ****************************************************************************************
 * @brief Unpacks Special Ops Control Point data and sends the indication
 * @param[in] p_cgmc_env    Environment variable
 * @param[in] conidx        Connection index
 * @param[in] p_buf         Pointer of input buffer received
 ****************************************************************************************
 */
__STATIC void cgmc_unpack_opscp_rsp(cgmc_env_t* p_cgmc_env, uint8_t conidx, co_buf_t* p_buf)
{
    cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];

    // check E2C CRC
    if(cgmc_e2e_crc_check(p_buf, p_con_env->features) == GAP_ERR_NO_ERROR)
    {
        uint8_t op_code;
        uint8_t req_op_code;
//        uint8_t rsp_op_code;
        uint8_t opscp_status = CGMP_OPS_RSP_SUCCESS;
        union cgm_ops_operand operand;
        bool valid = (co_buf_data_len(p_buf) >= 4);
        memset(&operand, 0, sizeof(union cgm_ops_operand));

        // Op code
        op_code = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, 1);

        // Response Op code (TODO check with PTS if handled like this)
//        rsp_op_code = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, 1);

        switch(op_code)
        {
             // Communication interval in minutes
            case CGMP_OPS_CODE_CGM_COM_INTVL_RSP:
            {
                operand.intvl = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                req_op_code = CGMP_OPS_CODE_GET_CGM_COM_INTVL ;
            } break;

            // Calibration Data Record Number
            case CGMP_OPS_CODE_GLUC_CALIB_VALUE_RSP:
            {
                operand.calib.cal_gluc_concent = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_time         = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_type_spl     = co_buf_data(p_buf)[0];
                co_buf_head_release(p_buf, 1);
                operand.calib.cal_spl_loc      = co_buf_data(p_buf)[0];
                co_buf_head_release(p_buf, 1);
                operand.calib.next_cal_time    = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_record_num   = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_status       = co_buf_data(p_buf)[0];
                co_buf_head_release(p_buf, 1);
                req_op_code = CGMP_OPS_CODE_GET_GLUC_CALIB_VALUE;
            } break;

            // Patient High bG value in mg/dL
            case CGMP_OPS_CODE_PAT_HIGH_ALERT_LEVEL_RSP:
            {
                operand.pat_high_bg = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                req_op_code = CGMP_OPS_CODE_GET_PAT_HIGH_ALERT_LEVEL;
            } break;

            // Patient Low bG value in mg/dL
            case CGMP_OPS_CODE_PAT_LOW_ALERT_LEVEL_RSP:
            {
                operand.pat_low_bg = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                req_op_code = CGMP_OPS_CODE_GET_PAT_LOW_ALERT_LEVEL;
            } break;

            // Hypo Alert Level value in mg/dL
            case CGMP_OPS_CODE_HYPO_ALERT_LEVEL_RSP:
            {
                operand.hypo_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                req_op_code = CGMP_OPS_CODE_GET_HYPO_ALERT_LEVEL;
            } break;

            // Hyper Alert Level value in mg/dL
            case CGMP_OPS_CODE_HYPER_ALERT_LEVEL_RSP:
            {
                operand.hyper_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                req_op_code = CGMP_OPS_CODE_GET_HYPER_ALERT_LEVEL;
            } break;

            // value in mg/dL/min
            case CGMP_OPS_CODE_RATE_OF_DECR_ALERT_LEVEL_RSP:
            {
                operand.rate_decr_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                req_op_code = CGMP_OPS_CODE_GET_RATE_OF_DECR_ALERT_LEVEL;
            } break;

            // value in mg/dL/min
            case CGMP_OPS_CODE_RATE_OF_INCR_ALERT_LEVEL_RSP:
            {
                operand.rate_incr_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                req_op_code = CGMP_OPS_CODE_GET_RATE_OF_INCR_ALERT_LEVEL;
            } break;

            case CGMP_OPS_CODE_RSP_CODE:
            {
                req_op_code = co_buf_data(p_buf)[0]; // Requested OP Code
                co_buf_head_release(p_buf, 1);
                opscp_status = co_buf_data(p_buf)[0]; // Status code
                co_buf_head_release(p_buf, 1);
            } break;

            default: { valid = false; }  break;
        }

        if(valid && (req_op_code == p_cgmc_env->p_env[conidx]->opscp_op_code))
        {
            const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;
            p_cgmc_env->p_env[conidx]->opscp_op_code = CGMP_OPS_CODE_RESERVED;

            // stop timer
            co_time_timer_stop(&(p_cgmc_env->p_env[conidx]->opscp_timer));

            // provide control point response
            p_cb->cb_ops_ctrl_pt_rsp_recv(conidx, req_op_code, opscp_status, &operand);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function to called once timer expires
 *
 * @param[in] conidx Connection index
 ****************************************************************************************
 */
__STATIC void cgmc_racp_timer_handler(uint32_t conidx)
{
    // Get the address of the environment
    cgmc_env_t *p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if (p_cgmc_env != NULL)
    {
        cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
        ASSERT_ERR(p_con_env != NULL);
        if(p_con_env->racp_op_code != CGMP_OPCODE_RESERVED)
        {
            const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;
            uint8_t op_code = p_con_env->racp_op_code;
            p_con_env->racp_op_code = CGMP_OPCODE_RESERVED;

            p_cb->cb_racp_req_cmp((uint8_t)conidx, PRF_ERR_PROC_TIMEOUT, op_code);
        }
    }
}

/**
 ****************************************************************************************
 * @brief Function to called once timer expires
 *
 * @param[in] conidx Connection index
 ****************************************************************************************
 */
__STATIC void cgmc_opscp_timer_handler(uint32_t conidx)
{
    // Get the address of the environment
    cgmc_env_t *p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if (p_cgmc_env != NULL)
    {
        cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
        ASSERT_ERR(p_con_env != NULL);
        if(p_con_env->opscp_op_code != CGMP_OPS_CODE_RESERVED)
        {
            const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;
            uint8_t op_code = p_con_env->opscp_op_code;
            p_con_env->opscp_op_code = CGMP_OPS_CODE_RESERVED;

            p_cb->cb_ops_ctrl_pt_req_cmp((uint8_t)conidx, PRF_ERR_PROC_TIMEOUT, op_code);
        }
    }
}

/*
 * GATT USER CLIENT HANDLERS
 ****************************************************************************************
 */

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
__STATIC void cgmc_svc_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint8_t disc_info,
                          uint8_t nb_att, const gatt_svc_att_t* p_atts)
{
    // Get the address of the environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];

        ASSERT_INFO(p_con_env != NULL, conidx, user_lid);

        if (p_con_env->nb_svc == 0)
        {
            //Even if we get multiple responses we only store 1 range
            if((disc_info == GATT_SVC_CMPLT) || (disc_info == GATT_SVC_START))
            {
                p_con_env->cgms.svc.shdl = hdl;
            }

            if((disc_info == GATT_SVC_CMPLT) || (disc_info == GATT_SVC_END))
            {
                p_con_env->cgms.svc.ehdl = hdl + nb_att -1;
            }

            // Retrieve characteristics
            prf_extract_svc_info(hdl, nb_att, p_atts,
                                 CGMC_CHAR_MAX, &cgmc_cgms_char[0],      &(p_con_env->cgms.chars[0]),
                                 CGMC_DESC_MAX, &cgmc_cgms_char_desc[0], &(p_con_env->cgms.descs[0]));
        }

        if((disc_info == GATT_SVC_CMPLT) || (disc_info == GATT_SVC_END))
        {
            p_con_env->nb_svc++;
        }
    }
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
__STATIC void cgmc_discover_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Get the address of the environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];

        if (p_con_env->nb_svc ==  1)
        {
            status = prf_check_svc_validity(CGMC_CHAR_MAX, p_con_env->cgms.chars, cgmc_cgms_char,
                                            CGMC_DESC_MAX, p_con_env->cgms.descs, cgmc_cgms_char_desc);
        }
        // too much services
        else if (p_con_env->nb_svc > 1)
        {
            status = PRF_ERR_MULTIPLE_SVC;
        }
        // no services found
        else
        {
            status = PRF_ERR_STOP_DISC_CHAR_MISSING;
        }

        // Read features if discovery succeed
        if(status == GAP_ERR_NO_ERROR)
        {
            uint16_t hdl = p_con_env->cgms.chars[CGMC_CHAR_FEAT].val_hdl;
            // perform read request
            status = gatt_cli_read(conidx, p_cgmc_env->user_lid, CGMC_VAL_FEATURES, hdl, 0, 0);
        }

        if(status != GAP_ERR_NO_ERROR)
        {
            cgmc_enable_cmp(p_cgmc_env, conidx, status);
        }
    }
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
__STATIC void cgmc_att_val_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl, uint16_t offset,
                              co_buf_t* p_data)
{
    cgmc_read_val_cmp(conidx, GAP_ERR_NO_ERROR, (uint8_t) dummy, p_data);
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
__STATIC void cgmc_read_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    if(status != GAP_ERR_NO_ERROR)
    {
        cgmc_read_val_cmp(conidx, status, (uint8_t) dummy, NULL);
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
__STATIC void cgmc_write_cmp_cb(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        const cgmc_cb_t* p_cb = (const cgmc_cb_t*) p_cgmc_env->prf_env.p_cb;

        switch(dummy)
        {
            case CGMC_VAL_SESSION_START_TIME:       { p_cb->cb_write_sess_start_time_cmp(conidx, status);      } break;
            // Config control
            case CGMC_VAL_CCC_MEASUREMENT:
            case CGMC_VAL_CCC_RACP:
            case CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT: { p_cb->cb_write_cfg_cmp(conidx, status, (uint8_t) dummy); } break;
            case CGMC_VAL_RACP_RSP:
            {
                uint8_t opcode = p_cgmc_env->p_env[conidx]->racp_op_code;
                p_cb->cb_racp_req_cmp(conidx, status, opcode);

                if(status == GAP_ERR_NO_ERROR)
                {
                    // Start Timeout Procedure - wait for Indication reception
                    co_time_timer_set(&(p_cgmc_env->p_env[conidx]->racp_timer), CGMC_CP_TIMEOUT);
                }
                else
                {
                    p_cgmc_env->p_env[conidx]->racp_op_code = CGMP_OPCODE_RESERVED;
                }
            } break;
            case CGMC_VAL_SPECIFIC_OPS_CTRL_PT_RSP:
            {
                uint8_t opcode = p_cgmc_env->p_env[conidx]->opscp_op_code;
                p_cb->cb_ops_ctrl_pt_req_cmp(conidx, status, opcode);

                if(status == GAP_ERR_NO_ERROR)
                {
                    // Start Timeout Procedure - wait for Indication reception
                    co_time_timer_set(&(p_cgmc_env->p_env[conidx]->opscp_timer), CGMC_CP_TIMEOUT);
                }
                else
                {
                    p_cgmc_env->p_env[conidx]->opscp_op_code = CGMP_OPS_CODE_RESERVED;
                }
            } break;
            default: { /* Nothing to do */ } break;
        }
    }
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
__STATIC void cgmc_att_val_evt_cb(uint8_t conidx, uint8_t user_lid, uint16_t token, uint8_t evt_type, bool complete,
                                  uint16_t hdl, co_buf_t* p_data)
{
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
        cgmc_cgms_content_t* p_cgms = &(p_con_env->cgms);

        if (hdl == p_cgms->chars[CGMC_CHAR_MEAS].val_hdl)
        {
            //Unpack measurement
            cgmc_unpack_meas(p_cgmc_env, conidx, p_data);

            if(p_con_env->racp_op_code != CGMP_OPCODE_RESERVED)
            {
                co_time_timer_set(&(p_cgmc_env->p_env[conidx]->racp_timer), CGMC_CP_TIMEOUT);
            }
        }
        else if (hdl == p_cgms->chars[CGMC_CHAR_RACP].val_hdl)
        {
            // Unpack control point
            cgmc_unpack_racp_rsp(p_cgmc_env, conidx, p_data);
        }
        else if (hdl == p_cgms->chars[CGMC_CHAR_SPEC_OPS_CTRL_PT].val_hdl)
        {
            // Unpack control point
            cgmc_unpack_opscp_rsp(p_cgmc_env, conidx, p_data);
        }
    }

    // confirm event handling
    gatt_cli_att_event_cfm(conidx, user_lid, token);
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
__STATIC void cgmc_svc_changed_cb(uint8_t conidx, uint8_t user_lid, bool out_of_sync, uint16_t start_hdl, uint16_t end_hdl)
{
    // Do Nothing
}

/// Client callback hander
__STATIC const gatt_cli_cb_t cgmc_cb =
{
    .cb_discover_cmp    = cgmc_discover_cmp_cb,
    .cb_read_cmp        = cgmc_read_cmp_cb,
    .cb_write_cmp       = cgmc_write_cmp_cb,
    .cb_att_val_get     = NULL,
    .cb_svc             = cgmc_svc_cb,
    .cb_svc_info        = NULL,
    .cb_inc_svc         = NULL,
    .cb_char            = NULL,
    .cb_desc            = NULL,
    .cb_att_val         = cgmc_att_val_cb,
    .cb_att_val_evt     = cgmc_att_val_evt_cb,
    .cb_svc_changed     = cgmc_svc_changed_cb,
};

/*
 * PROFILE NATIVE API
 ****************************************************************************************
 */

uint16_t cgmc_enable(uint8_t conidx, uint8_t con_type, uint32_t cgm_feat, const cgmc_cgms_content_t* p_cgms)
{
    uint16_t status = PRF_ERR_REQ_DISALLOWED;
    // Client environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        if ((conidx < BLE_CONNECTION_MAX) && (p_cgmc_env->p_env[conidx] == NULL))
        {
            // allocate environment variable for task instance
            p_cgmc_env->p_env[conidx] = (struct cgmc_cnx_env *) ke_malloc(sizeof(struct cgmc_cnx_env), KE_MEM_ATT_DB);

            if(p_cgmc_env->p_env[conidx] != NULL)
            {
                memset(p_cgmc_env->p_env[conidx], 0, sizeof(struct cgmc_cnx_env));
                co_time_timer_init(&(p_cgmc_env->p_env[conidx]->racp_timer), (co_time_timer_cb)cgmc_racp_timer_handler,
                                   (uint8_t*) ((uint32_t) conidx));
                co_time_timer_init(&(p_cgmc_env->p_env[conidx]->opscp_timer), (co_time_timer_cb)cgmc_opscp_timer_handler,
                                   (uint8_t*) ((uint32_t) conidx));

                // Config connection, start discovering
                if (con_type == PRF_CON_DISCOVERY)
                {
                    uint16_t gatt_svc_uuid = GATT_SVC_CONTINUOUS_GLUCOSE_MONITORING;
                    p_cgmc_env->p_env[conidx]->features = 0;
                    // start discovery
                    status = gatt_cli_discover_svc(conidx, p_cgmc_env->user_lid, 0, GATT_DISCOVER_SVC_PRIMARY_BY_UUID, true,
                                                   GATT_MIN_HDL, GATT_MAX_HDL, GATT_UUID_16, (uint8_t*) &gatt_svc_uuid);

                    // Go to DISCOVERING state
                    p_cgmc_env->p_env[conidx]->discover     = true;
                    p_cgmc_env->p_env[conidx]->racp_op_code = CGMP_OPCODE_RESERVED;
                }
                // normal connection, get saved att details
                else
                {
                    memcpy(&(p_cgmc_env->p_env[conidx]->cgms), p_cgms, sizeof(cgmc_cgms_content_t));
                    p_cgmc_env->p_env[conidx]->features = cgm_feat;
                    status = GAP_ERR_NO_ERROR;

                    // send APP confirmation that can start normal connection to TH
                    cgmc_enable_cmp(p_cgmc_env, conidx, GAP_ERR_NO_ERROR);
                }
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }
        }
    }

    return (status);
}

uint16_t cgmc_read_features(uint8_t conidx)
{
    uint16_t status = cgmc_read_val(conidx, CGMC_VAL_FEATURES);
    return (status);
}

uint16_t cgmc_read_status(uint8_t conidx)
{
    uint16_t status = cgmc_read_val(conidx, CGMC_VAL_STATUS);
    return (status);
}

uint16_t cgmc_read_sess_start_time(uint8_t conidx)
{
    uint16_t status = cgmc_read_val(conidx, CGMC_VAL_SESSION_START_TIME);
    return (status);
}

uint16_t cgmc_read_sess_run_time(uint8_t conidx)
{
    uint16_t status = cgmc_read_val(conidx, CGMC_VAL_SESSION_RUN_TIME);
    return (status);
}

uint16_t cgmc_read_cfg(uint8_t conidx, uint8_t val_id)
{
    uint16_t status = PRF_ERR_INVALID_PARAM;
    if(   (val_id == CGMC_VAL_CCC_MEASUREMENT) || (val_id == CGMC_VAL_CCC_RACP)
       || (val_id == CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT))
    {
        status = cgmc_read_val(conidx, val_id);
    }

    return (status);
}

uint16_t cgmc_write_sess_start_time(uint8_t conidx, const cgm_sess_start_time_t* p_start_time)
{
    uint16_t status = PRF_ERR_REQ_DISALLOWED;
    // Client environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_start_time == NULL)
    {
        status = PRF_ERR_INVALID_PARAM;
    }
    else if(p_cgmc_env != NULL)
    {
        if ((conidx < BLE_CONNECTION_MAX) && (p_cgmc_env->p_env[conidx] != NULL) && (!p_cgmc_env->p_env[conidx]->discover))
        {
            cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
            cgmc_cgms_content_t* p_cgms = &(p_con_env->cgms);
            co_buf_t* p_buf = NULL;
            uint16_t hdl = p_cgms->chars[CGMC_CHAR_SESS_ST_TIME].val_hdl;

            if(hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_INEXISTENT_HDL;
            }
            else if( co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, CGMP_SESS_ST_TIME_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
            {

                // Prepare packing
                prf_pack_date_time(p_buf, &p_start_time->date_time);
                co_buf_tail(p_buf)[0] = p_start_time->time_zone;
                co_buf_tail_reserve(p_buf, 1);
                co_buf_tail(p_buf)[0] = p_start_time->dst_offset;
                co_buf_tail_reserve(p_buf, 1);

                // Add CRC if supported by peer device
                cgmc_e2e_crc_append(p_buf, p_con_env->features);

                status = gatt_cli_write(conidx, p_cgmc_env->user_lid, CGMC_VAL_SESSION_START_TIME, GATT_WRITE,
                                        hdl, 0, p_buf);
                co_buf_release(p_buf);
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }
        }
    }

    return (status);

}

uint16_t cgmc_write_cfg(uint8_t conidx, uint8_t val_id, uint16_t cfg_val)
{
    uint16_t status = PRF_ERR_REQ_DISALLOWED;
    // Client environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        if ((conidx < BLE_CONNECTION_MAX) && (p_cgmc_env->p_env[conidx] != NULL) && (!p_cgmc_env->p_env[conidx]->discover))
        {
            cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
            uint16_t hdl;
            uint16_t cfg_en_val = 0;
            cgmc_cgms_content_t* p_cgms = &(p_con_env->cgms);

            switch(val_id)
            {
                case CGMC_VAL_CCC_MEASUREMENT:          { hdl        = p_cgms->descs[CGMC_DESC_MEAS_CCC].desc_hdl;
                                                          cfg_en_val =  PRF_CLI_START_NTF;                                     } break;
                case CGMC_VAL_CCC_RACP:                 { hdl        = p_cgms->descs[CGMC_DESC_RACP_CCC].desc_hdl;
                                                          cfg_en_val =  PRF_CLI_START_IND;                                     } break;
                case CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT: { hdl        = p_cgms->descs[CGMC_DESC_SPEC_OPS_CTRL_PT_CCC].desc_hdl;
                                                          cfg_en_val =  PRF_CLI_START_IND;                                     } break;
                default:                                { hdl = GATT_INVALID_HDL;                                              } break;
            }

            if(hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_INEXISTENT_HDL;
            }
            else if((cfg_val != PRF_CLI_STOP_NTFIND) && (cfg_val != cfg_en_val))
            {
                status = PRF_ERR_INVALID_PARAM;
            }
            else
            {
                // Force endianess
                cfg_val = co_htobs(cfg_val);
                status = prf_gatt_write(conidx, p_cgmc_env->user_lid, val_id, GATT_WRITE,
                                        hdl, sizeof(uint16_t), (uint8_t *)&cfg_val);
            }
        }
    }

    return (status);
}

uint16_t cgmc_racp_req(uint8_t conidx, uint8_t req_op_code, uint8_t func_operator,
                       uint8_t filter_type, uint16_t min_time_offset, uint16_t max_time_offset)
{
    uint16_t status = PRF_ERR_REQ_DISALLOWED;
    // Client environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_cgmc_env != NULL)
    {
        if ((conidx < BLE_CONNECTION_MAX) && (p_cgmc_env->p_env[conidx] != NULL) && (!p_cgmc_env->p_env[conidx]->discover))
        {
            cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
            cgmc_cgms_content_t* p_cgms = &(p_con_env->cgms);
            uint16_t hdl = p_cgms->chars[CGMC_CHAR_RACP].val_hdl;

            if(hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_INEXISTENT_HDL;
            }
            // reject if there is an ongoing record access control point operation
            else if((p_con_env->racp_op_code != CGMP_OPCODE_RESERVED) && (req_op_code != CGMP_OPCODE_ABORT_OP))
            {
                status = PRF_PROC_IN_PROGRESS;
            }
            else
            {
                co_buf_t* p_buf = NULL;

                // allocate buffer for event transmission
                if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, CGM_RACP_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
                {
                    status = cgmc_pack_racp_req(p_buf, req_op_code, func_operator, filter_type, min_time_offset, max_time_offset);

                    if(status == GAP_ERR_NO_ERROR)
                    {
                        status = gatt_cli_write(conidx, p_cgmc_env->user_lid, CGMC_VAL_RACP_RSP, GATT_WRITE, hdl, 0, p_buf);
                        if((status == GAP_ERR_NO_ERROR) && (req_op_code != CGMP_OPCODE_ABORT_OP))
                        {
                            // save on-going operation
                            p_con_env->racp_op_code = req_op_code;
                        }
                    }
                    co_buf_release(p_buf);
                }
                else
                {
                    status = GAP_ERR_INSUFF_RESOURCES;
                }

            }
        }
    }

    return (status);
}



uint16_t cgmc_ops_ctrl_pt_req(uint8_t conidx, uint8_t op_code, const union cgm_ops_operand* p_operand)
{
    uint16_t status = PRF_ERR_REQ_DISALLOWED;
    // Client environment
    cgmc_env_t* p_cgmc_env = PRF_ENV_GET(CGMC, cgmc);

    if(p_operand == NULL)
    {
        status = PRF_ERR_INVALID_PARAM;
    }
    else if(p_cgmc_env != NULL)
    {
        if ((conidx < BLE_CONNECTION_MAX) && (p_cgmc_env->p_env[conidx] != NULL) && (!p_cgmc_env->p_env[conidx]->discover))
        {
            cgmc_cnx_env_t* p_con_env = p_cgmc_env->p_env[conidx];
            cgmc_cgms_content_t* p_cgms = &(p_con_env->cgms);
            uint16_t hdl = p_cgms->chars[CGMC_CHAR_SPEC_OPS_CTRL_PT].val_hdl;

            if(hdl == GATT_INVALID_HDL)
            {
                status = PRF_ERR_INEXISTENT_HDL;
            }
            // reject if there is an ongoing record access control point operation
            else if((p_con_env->opscp_op_code != CGMP_OPS_CODE_RESERVED))
            {
                status = PRF_PROC_IN_PROGRESS;
            }
            else
            {
                co_buf_t* p_buf = NULL;

                // allocate buffer for event transmission
                if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, CGM_OPS_CTRL_PT_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
                {
                    status = cgmc_pack_opscp_req(p_buf, op_code, p_con_env->features, p_operand);

                    if(status == GAP_ERR_NO_ERROR)
                    {
                        status = gatt_cli_write(conidx, p_cgmc_env->user_lid, CGMC_VAL_SPECIFIC_OPS_CTRL_PT_RSP, GATT_WRITE, hdl, 0, p_buf);
                        if(status == GAP_ERR_NO_ERROR)
                        {
                            // save on-going operation
                            p_con_env->opscp_op_code = op_code;
                        }
                    }
                    co_buf_release(p_buf);
                }
                else
                {
                    status = GAP_ERR_INSUFF_RESOURCES;
                }

            }
        }
    }

    return (status);}

#if (BLE_HL_MSG_API)
/*
 * PROFILE MSG HANDLERS
 ****************************************************************************************
 */


/**
 ****************************************************************************************
 * @brief Send a CGMC_CMP_EVT message to the task which enabled the profile
 * @param[in] conidx Connection index
 * @param[in] operation Operation
 * @param[in] status Satus
 ****************************************************************************************
 */
__STATIC void cgmc_send_cmp_evt(uint8_t conidx, uint8_t operation, uint16_t status)
{
    struct cgmc_cmp_evt *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMC_CMP_EVT, PRF_DST_TASK(CGMC), PRF_SRC_TASK(CGMC), cgmc_cmp_evt);
    if(p_evt)
    {
        p_evt->conidx     = conidx;
        p_evt->operation  = operation;
        p_evt->status     = status;

        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMC_ENABLE_REQ message.
 *
 * @param[in] msgid Id of the message received.
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance.
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */

__STATIC int cgmc_enable_req_handler(ke_msg_id_t const msgid, struct cgmc_enable_req *p_param,
                                     ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint16_t status = cgmc_enable(p_param->conidx, p_param->con_type, p_param->cgm_feat, &(p_param->cgms));

    // send an error if request fails
    if (status != GAP_ERR_NO_ERROR)
    {
        struct cgmc_enable_rsp *p_rsp = KE_MSG_ALLOC(CGMC_ENABLE_RSP, src_id, dest_id, cgmc_enable_rsp);
        if(p_rsp != NULL)
        {
            p_rsp->conidx = p_param->conidx;
            p_rsp->status = status;
            ke_msg_send(p_rsp);
        }
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMC_READ_CMD message from the application.
 * To read the Feature Characteristic in the peer server.
 *
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */

__STATIC int cgmc_read_cmd_handler(ke_msg_id_t const msgid, struct cgmc_read_cmd *p_param,
                                   ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint16_t status;

    switch(p_param->val_id)
    {
        case CGMC_VAL_FEATURES:           { status = cgmc_read_features(p_param->conidx);        } break;
        case CGMC_VAL_STATUS:             { status = cgmc_read_status(p_param->conidx);          } break;
        case CGMC_VAL_SESSION_START_TIME: { status = cgmc_read_sess_start_time(p_param->conidx); } break;
        case CGMC_VAL_SESSION_RUN_TIME:   { status = cgmc_read_sess_run_time(p_param->conidx);   } break;
        default:                          { status = PRF_ERR_INVALID_PARAM;                      } break;
    }

    // send error response if request fails
    if (status != GAP_ERR_NO_ERROR)
    {
        struct cgmc_cmp_evt *p_evt = KE_MSG_ALLOC(CGMC_CMP_EVT, src_id, dest_id, cgmc_cmp_evt);
        if(p_evt)
        {
            p_evt->conidx     = p_param->conidx;
            p_evt->operation  = CGMC_OP_CODE_READ_VALUE;
            p_evt->status     = status;

            ke_msg_send(p_evt);
        }
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMC_READ_CCC_CMD message.
 * Allows the application to read CCC values in the peer server
 *
 * @param[in] msgid Id of the message received.
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance.
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int cgmc_read_ccc_cmd_handler(ke_msg_id_t const msgid,
                                   struct cgmc_read_ccc_cmd *p_param,
                                   ke_task_id_t const dest_id,
                                   ke_task_id_t const src_id)
{
    uint16_t status;

    switch(p_param->val_id)
    {
        case CGMC_VAL_CCC_MEASUREMENT:
        case CGMC_VAL_CCC_RACP:
        case CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT: { status = cgmc_read_cfg(p_param->conidx, p_param->val_id); } break;
        default:                                { status = PRF_ERR_INVALID_PARAM;                           } break;
    }

    // send error response if request fails
    if (status != GAP_ERR_NO_ERROR)
    {
        struct cgmc_cmp_evt *p_evt = KE_MSG_ALLOC(CGMC_CMP_EVT, src_id, dest_id, cgmc_cmp_evt);
        if(p_evt)
        {
            p_evt->conidx     = p_param->conidx;
            p_evt->operation  = CGMC_OP_CODE_READ_CCC;
            p_evt->status     = status;

            ke_msg_send(p_evt);
        }
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMC_WRITE_SESS_START_TIME_CMD message from the application.
 * To write command to the Records Access Control Point in the peer server.
 *
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */

__STATIC int cgmc_write_sess_start_time_cmd_handler(ke_msg_id_t const msgid, struct cgmc_write_sess_start_time_cmd *p_param,
                                                    ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint16_t status = cgmc_write_sess_start_time(p_param->conidx, &(p_param->sess_start_time));

    // send error response if request fails
    if (status != GAP_ERR_NO_ERROR)
    {
        struct cgmc_cmp_evt *p_evt = KE_MSG_ALLOC(CGMC_CMP_EVT, src_id, dest_id, cgmc_cmp_evt);
        if(p_evt)
        {
            p_evt->conidx     = p_param->conidx;
            p_evt->operation  = CGMC_OP_CODE_WRITE_SESSION_START_TIME;
            p_evt->status     = status;

            ke_msg_send(p_evt);
        }
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMC_CFG_CCC_CMD message.
 * Allows the application to write new CCC values to a Alert Characteristic in the peer server
 *
 * @param[in] msgid Id of the message received.
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance.
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int cgmc_cfg_ccc_cmd_handler(ke_msg_id_t const msgid, struct cgmc_cfg_ccc_cmd *p_param,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint16_t status;

    switch(p_param->val_id)
    {
        case CGMC_VAL_CCC_MEASUREMENT:
        case CGMC_VAL_CCC_RACP:
        case CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT: { status = cgmc_write_cfg(p_param->conidx, p_param->val_id, p_param->ccc); } break;
        default:                                { status = PRF_ERR_INVALID_PARAM;                                          } break;
    }

    // send error response if request fails
    if (status != GAP_ERR_NO_ERROR)
    {
        struct cgmc_cmp_evt *p_evt = KE_MSG_ALLOC(CGMC_CMP_EVT, src_id, dest_id, cgmc_cmp_evt);
        if(p_evt)
        {
            p_evt->conidx     = p_param->conidx;
            p_evt->operation  = CGMC_OP_CODE_WRITE_CCC;
            p_evt->status     = status;

            ke_msg_send(p_evt);
        }
    }

    return (KE_MSG_CONSUMED);

}

/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMC_WRITE_RACP_CMD message from the application.
 * To write command to the Records Access Control Point in the peer server.
 *
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */

__STATIC int cgmc_write_racp_cmd_handler(ke_msg_id_t const msgid, struct cgmc_write_racp_cmd *p_param,
                                         ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint16_t status = cgmc_racp_req(p_param->conidx, p_param->cp_opcode, p_param->cp_operator, p_param->filter_type,
                                    p_param->min_time_offset, p_param->max_time_offset);

    // send error response if request fails
    if (status != GAP_ERR_NO_ERROR)
    {
        struct cgmc_cmp_evt *p_evt = KE_MSG_ALLOC(CGMC_CMP_EVT, src_id, dest_id, cgmc_cmp_evt);
        if(p_evt)
        {
            p_evt->conidx     = p_param->conidx;
            p_evt->operation  = CGMC_OP_CODE_RACP;
            p_evt->status     = status;

            ke_msg_send(p_evt);
        }
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMC_WRITE_OPS_CTRL_PT_CMD message from the application.
 * To write command to the Specific Ops Control Point in the peer server.
 *
 * @param[in] msgid Id of the message received (probably unused).
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance (probably unused).
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */

__STATIC int cgmc_write_ops_ctrl_pt_cmd_handler(ke_msg_id_t const msgid,  struct cgmc_write_ops_ctrl_pt_cmd *p_param,
                                                ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint16_t status = cgmc_ops_ctrl_pt_req(p_param->conidx, p_param->opcode, &(p_param->operand));

    // send error response if request fails
    if (status != GAP_ERR_NO_ERROR)
    {
        struct cgmc_cmp_evt *p_evt = KE_MSG_ALLOC(CGMC_CMP_EVT, src_id, dest_id, cgmc_cmp_evt);
        if(p_evt)
        {
            p_evt->conidx     = p_param->conidx;
            p_evt->operation  = CGMC_OP_CODE_SPECIFIC_OPS_CTRL_PT;
            p_evt->status     = status;

            ke_msg_send(p_evt);
        }
    }

    return (KE_MSG_CONSUMED);
}


/// Default State handlers definition
KE_MSG_HANDLER_TAB(cgmc)
{
    // Note: all messages must be sorted in ID ascending order

    {CGMC_ENABLE_REQ,                   (ke_msg_func_t)cgmc_enable_req_handler                },

    {CGMC_READ_CMD,                     (ke_msg_func_t)cgmc_read_cmd_handler                  },
    {CGMC_READ_CCC_CMD,                 (ke_msg_func_t)cgmc_read_ccc_cmd_handler              },

    {CGMC_WRITE_SESS_START_TIME_CMD,    (ke_msg_func_t)cgmc_write_sess_start_time_cmd_handler },
    {CGMC_CFG_CCC_CMD,                  (ke_msg_func_t)cgmc_cfg_ccc_cmd_handler               },
    {CGMC_WRITE_RACP_CMD,               (ke_msg_func_t)cgmc_write_racp_cmd_handler            },
    {CGMC_WRITE_OPS_CTRL_PT_CMD,        (ke_msg_func_t)cgmc_write_ops_ctrl_pt_cmd_handler     },
};

/**
 ****************************************************************************************
 * @brief Completion of enable procedure
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 * @param[in] cgm_feat      Sensor features @see common cgm_feat_bf
 * @param[in] p_cgms        Pointer to peer database description bond data
 ****************************************************************************************
 */
__STATIC void cgmc_cb_enable_cmp(uint8_t conidx, uint16_t status, uint32_t cgm_feat, const cgmc_cgms_content_t* p_cgms)
{
    // Send APP the details of the discovered attributes on CGMC
    struct cgmc_enable_rsp *p_rsp = KE_MSG_ALLOC(CGMC_ENABLE_RSP, PRF_DST_TASK(CGMC), PRF_SRC_TASK(CGMC),
                                                 cgmc_enable_rsp);
    if(p_rsp != NULL)
    {
        p_rsp->conidx   = conidx;
        p_rsp->status   = status;
        p_rsp->cgm_feat = cgm_feat;
        memcpy(&(p_rsp->cgms), p_cgms, sizeof(cgmc_cgms_content_t));
        ke_msg_send(p_rsp);
    }
}

/**
 ****************************************************************************************
 * @brief Completion of read feature procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 * @param[in] p_features    Pointer to CGM Features
 *
 ****************************************************************************************
 */
__STATIC void cgmc_cb_read_features_cmp(uint8_t conidx, uint16_t status, const cgm_feat_value_t* p_features)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    if(status == GAP_ERR_NO_ERROR)
    {
        struct cgmc_value_ind *p_ind = KE_MSG_ALLOC(CGMC_VALUE_IND, dest_id, src_id, cgmc_value_ind);
        if(p_ind != NULL)
        {
            p_ind->conidx         = conidx;
            p_ind->val_id         = CGMC_VAL_FEATURES;
            memcpy(&(p_ind->value.feat), p_features, sizeof(cgm_feat_value_t));
            ke_msg_send(p_ind);
        }
    }

    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_READ_VALUE, status);
}

/**
 ****************************************************************************************
 * @brief Completion of read sensor status procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 * @param[in] p_status_val  Pointer to CGM Status value
 *
 ****************************************************************************************
 */
__STATIC void cgmc_cb_read_status_cmp(uint8_t conidx, uint16_t status, const cgm_status_t* p_status_val)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    if(status == GAP_ERR_NO_ERROR)
    {
        struct cgmc_value_ind *p_ind = KE_MSG_ALLOC(CGMC_VALUE_IND, dest_id, src_id, cgmc_value_ind);
        if(p_ind != NULL)
        {
            p_ind->conidx         = conidx;
            p_ind->val_id         = CGMC_VAL_STATUS;
            memcpy(&(p_ind->value.status_val), p_status_val, sizeof(cgm_status_t));
            ke_msg_send(p_ind);
        }
    }

    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_READ_VALUE, status);
}

/**
 ****************************************************************************************
 * @brief Completion of read session start time information procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 * @param[in] p_start_time  Pointer to CGM Session Start Time information
 *
 ****************************************************************************************
 */
__STATIC void cgmc_cb_read_sess_start_time_cmp(uint8_t conidx, uint16_t status, const cgm_sess_start_time_t* p_start_time)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    if(status == GAP_ERR_NO_ERROR)
    {
        struct cgmc_value_ind *p_ind = KE_MSG_ALLOC(CGMC_VALUE_IND, dest_id, src_id, cgmc_value_ind);
        if(p_ind != NULL)
        {
            p_ind->conidx         = conidx;
            p_ind->val_id         = CGMC_VAL_SESSION_START_TIME;
            memcpy(&(p_ind->value.start_time), p_start_time, sizeof(cgm_sess_start_time_t));
            ke_msg_send(p_ind);
        }
    }

    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_READ_VALUE, status);
}

/**
 ****************************************************************************************
 * @brief Completion of read session run time information procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 * @param[in] sess_run_time Run time in minutes
 *
 ****************************************************************************************
 */
__STATIC void cgmc_cb_read_sess_run_time_cmp(uint8_t conidx, uint16_t status, uint16_t sess_run_time)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    if(status == GAP_ERR_NO_ERROR)
    {
        struct cgmc_value_ind *p_ind = KE_MSG_ALLOC(CGMC_VALUE_IND, dest_id, src_id, cgmc_value_ind);
        if(p_ind != NULL)
        {
            p_ind->conidx              = conidx;
            p_ind->val_id              = CGMC_VAL_SESSION_RUN_TIME;
            p_ind->value.sess_run_time = sess_run_time;
            ke_msg_send(p_ind);
        }
    }

    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_READ_VALUE, status);
}

/**
 ****************************************************************************************
 * @brief Completion of read Characteristic Configuration procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 * @param[in] val_id        Value Identifier @see enum cgmc_value_id
 *                              - CGMC_VAL_CCC_MEASUREMENT
 *                              - CGMC_VAL_CCC_RACP
 *                              - CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT
 * @param[in] cfg_val       Configuration value
 *
 ****************************************************************************************
 */
__STATIC void cgmc_cb_read_cfg_cmp(uint8_t conidx, uint16_t status, uint8_t val_id, uint16_t cfg_val)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    if(status == GAP_ERR_NO_ERROR)
    {
        struct cgmc_rd_char_ccc_ind *p_ind = KE_MSG_ALLOC(CGMC_RD_CHAR_CCC_IND, dest_id, src_id, cgmc_rd_char_ccc_ind);
        if(p_ind != NULL)
        {
            p_ind->conidx   = conidx;
            p_ind->val_id   = val_id;
            p_ind->ind_cfg  = cfg_val;
            ke_msg_send(p_ind);
        }
    }

    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_READ_CCC, status);

}

/**
 ****************************************************************************************
 * @brief Completion of Session start time update procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 *
 ****************************************************************************************
 */
__STATIC void cgmc_cb_write_sess_start_time_cmp(uint8_t conidx, uint16_t status)
{
    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_WRITE_SESSION_START_TIME, status);
}

/**
 ****************************************************************************************
 * @brief Completion of write Characteristic Configuration procedure.
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 * @param[in] val_id        Value Identifier @see enum cgmc_value_id
 *                              - CGMC_VAL_CCC_MEASUREMENT
 *                              - CGMC_VAL_CCC_RACP
 *                              - CGMC_VAL_CCC_SPECIFIC_OPS_CTRL_PT
 *
 ****************************************************************************************
 */
__STATIC void cgmc_cb_write_cfg_cmp(uint8_t conidx, uint16_t status, uint8_t val_id)
{
    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_WRITE_CCC, status);
}

/**
 ****************************************************************************************
 * @brief Function called when glucose measurement information is received
 *
 * @param[in] conidx         Connection index
 * @param[in] seq_num        Measurement sequence number
 * @param[in] p_meas         Pointer to glucose measurement information
 ****************************************************************************************
 */
__STATIC void cgmc_cb_meas(uint8_t conidx, const cgm_meas_value_t* p_meas)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    struct cgmc_value_ind *p_ind = KE_MSG_ALLOC(CGMC_VALUE_IND, dest_id, src_id, cgmc_value_ind);
    if(p_ind != NULL)
    {
        p_ind->conidx   = conidx;
        p_ind->val_id   = CGMC_VAL_MEASUREMENT;
        memcpy(&(p_ind->value.meas), p_meas, sizeof(cgm_meas_value_t));
        ke_msg_send(p_ind);
    }
}

/**
 ****************************************************************************************
 * @brief Completion of record access control point request send
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the Request Send (@see enum hl_err)
 * @param[in] req_op_code   Requested Operation Code (@see enum cgmp_racp_opcodes_id)
 ****************************************************************************************
 */
__STATIC void cgmc_cb_racp_req_cmp(uint8_t conidx, uint16_t status, uint8_t req_op_code)
{
    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_RACP, status);
}


/**
 ****************************************************************************************
 * @brief Reception of record access point response.
 *
 * @param[in] conidx        Connection index
 * @param[in] req_op_code   Requested Operation Code (@see enum cgmp_racp_opcodes_id)
 * @param[in] racp_status   Record access control point execution status (@see enum cgmp_racp_rsp_id)
 * @param[in] num_of_record Number of record (meaningful for GLP_REQ_REP_NUM_OF_STRD_RECS operation)
 ****************************************************************************************
 */
__STATIC void cgmc_cb_racp_rsp_recv(uint8_t conidx, uint8_t req_op_code, uint8_t racp_status, uint16_t num_of_record)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    struct cgmc_value_ind *p_ind = KE_MSG_ALLOC(CGMC_VALUE_IND, dest_id, src_id, cgmc_value_ind);
    if(p_ind != NULL)
    {
        p_ind->conidx                       = conidx;
        p_ind->val_id                       = CGMC_VAL_RACP_RSP;
        p_ind->value.racp_rsp.cp_opcode     = (req_op_code == CGMP_OPCODE_REP_NUM_OF_STRD_RECS)
                                            ? CGMP_OPCODE_NUM_OF_STRD_RECS_RSP : CGMP_OPCODE_RSP_CODE;
        p_ind->value.racp_rsp.req_cp_opcode = req_op_code;
        p_ind->value.racp_rsp.rsp_code      = racp_status;
        p_ind->value.racp_rsp.records_num   = num_of_record;
        ke_msg_send(p_ind);
    }
}



/**
 ****************************************************************************************
 * @brief Completion of Special Ops control point request send
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the Request Send (@see enum hl_err)
 * @param[in] req_op_code   Ops Control Point OpCode @see enum cgmp_spec_ops_opcodes_id
 ****************************************************************************************
 */
__STATIC void cgmc_cb_ops_ctrl_pt_req_cmp(uint8_t conidx, uint16_t status, uint8_t req_op_code)
{
    cgmc_send_cmp_evt(conidx, CGMC_OP_CODE_SPECIFIC_OPS_CTRL_PT, status);
}


/**
 ****************************************************************************************
 * @brief Reception of Special Ops control point response.
 *
 * @param[in] conidx        Connection index
 * @param[in] req_op_code   Ops Control Point OpCode @see enum cgmp_spec_ops_opcodes_id
 * @param[in] ops_status    Response Code @see enum cgmp_spec_ops_cp_rsp_id
 * @param[in] p_operand     Pointer to response operand value enum specific to opcode
 ****************************************************************************************
 */
__STATIC void cgmc_cb_ops_ctrl_pt_rsp_recv(uint8_t conidx, uint8_t req_op_code, uint8_t ops_status,
                                           const union cgm_ops_operand* p_operand)
{
    ke_task_id_t src_id  = PRF_SRC_TASK(CGMC);
    ke_task_id_t dest_id = PRF_DST_TASK(CGMC);

    struct cgmc_value_ind *p_ind = KE_MSG_ALLOC(CGMC_VALUE_IND, dest_id, src_id, cgmc_value_ind);
    if(p_ind != NULL)
    {
        p_ind->conidx                       = conidx;
        p_ind->val_id                       = CGMC_VAL_SPECIFIC_OPS_CTRL_PT_RSP;
        p_ind->value.ops_cp_rsp.req_op_code = req_op_code;
        p_ind->value.ops_cp_rsp.rsp_code    = ops_status;
        memcpy(&(p_ind->value.ops_cp_rsp.operand), p_operand, sizeof(union cgm_ops_operand));
        ke_msg_send(p_ind);
    }
}

/// Default Message handle
__STATIC const cgmc_cb_t cgmc_msg_cb =
{
   .cb_enable_cmp                = cgmc_cb_enable_cmp,
   .cb_read_features_cmp         = cgmc_cb_read_features_cmp,
   .cb_read_status_cmp           = cgmc_cb_read_status_cmp,
   .cb_read_sess_start_time_cmp  = cgmc_cb_read_sess_start_time_cmp,
   .cb_read_sess_run_time_cmp    = cgmc_cb_read_sess_run_time_cmp,
   .cb_read_cfg_cmp              = cgmc_cb_read_cfg_cmp,
   .cb_write_sess_start_time_cmp = cgmc_cb_write_sess_start_time_cmp,
   .cb_write_cfg_cmp             = cgmc_cb_write_cfg_cmp,
   .cb_meas                      = cgmc_cb_meas,
   .cb_racp_req_cmp              = cgmc_cb_racp_req_cmp,
   .cb_racp_rsp_recv             = cgmc_cb_racp_rsp_recv,
   .cb_ops_ctrl_pt_req_cmp       = cgmc_cb_ops_ctrl_pt_req_cmp,
   .cb_ops_ctrl_pt_rsp_recv      = cgmc_cb_ops_ctrl_pt_rsp_recv,
};
#endif // (BLE_HL_MSG_API)


/*
 * PROFILE DEFAULT HANDLERS
 ****************************************************************************************
 */
/**
 ****************************************************************************************
 * @brief Initialization of the Client module.
 * This function performs all the initializations of the Profile module.
 *  - Creation of database (if it's a service)
 *  - Allocation of profile required memory
 *  - Initialization of task descriptor to register application
 *      - Task State array
 *      - Number of tasks
 *      - Default task handler
 *
 * @param[out]    p_env        Collector or Service allocated environment data.
 * @param[in|out] p_start_hdl  Service start handle (0 - dynamically allocated), only applies for services.
 * @param[in]     sec_lvl      Security level (@see enum gatt_svc_info_bf)
 * @param[in]     user_prio    GATT User priority
 * @param[in]     p_param      Configuration parameters of profile collector or service (32 bits aligned)
 * @param[in]     p_cb         Callback structure that handles event from profile
 *
 * @return status code to know if profile initialization succeed or not.
 ****************************************************************************************
 */
__STATIC uint16_t cgmc_init(prf_data_t* p_env, uint16_t* p_start_hdl, uint8_t sec_lvl, uint8_t user_prio,
                          const void* p_params, const cgmc_cb_t* p_cb)
{
    uint8_t conidx;
    // DB Creation Status
    uint16_t status = GAP_ERR_NO_ERROR;
    uint8_t user_lid = GATT_INVALID_USER_LID;

    do
    {
        cgmc_env_t* p_cgmc_env;

        #if (BLE_HL_MSG_API)
        if(p_cb == NULL)
        {
            p_cb = &(cgmc_msg_cb);
        }
        #endif // (BLE_HL_MSG_API)

        // sanity check
        if(   (p_params == NULL) || (p_cb == NULL) || (p_cb->cb_enable_cmp == NULL) || (p_cb->cb_read_features_cmp == NULL)
           || (p_cb->cb_read_status_cmp == NULL) || (p_cb->cb_read_sess_start_time_cmp == NULL)
           || (p_cb->cb_read_sess_run_time_cmp == NULL) || (p_cb->cb_read_cfg_cmp == NULL)
           || (p_cb->cb_write_sess_start_time_cmp == NULL)  || (p_cb->cb_write_cfg_cmp == NULL)
           || (p_cb->cb_meas == NULL)  || (p_cb->cb_racp_req_cmp == NULL)  || (p_cb->cb_racp_rsp_recv == NULL)
           || (p_cb->cb_ops_ctrl_pt_req_cmp == NULL)  || (p_cb->cb_ops_ctrl_pt_rsp_recv == NULL))
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // register CGMC user
        status = gatt_user_cli_register(L2CAP_LE_MTU_MIN, user_prio, &cgmc_cb, &user_lid);
        if(status != GAP_ERR_NO_ERROR) break;

        //-------------------- allocate memory required for the profile  ---------------------
        p_cgmc_env = (cgmc_env_t*) ke_malloc(sizeof(cgmc_env_t), KE_MEM_ATT_DB);

        if(p_cgmc_env != NULL)
        {
            // allocate CGMC required environment variable
            p_env->p_env = (prf_hdr_t *) p_cgmc_env;

            // initialize environment variable
            p_cgmc_env->prf_env.p_cb    = p_cb;
            #if (BLE_HL_MSG_API)
            p_env->desc.msg_handler_tab = cgmc_msg_handler_tab;
            p_env->desc.msg_cnt         = ARRAY_LEN(cgmc_msg_handler_tab);
            #endif // (BLE_HL_MSG_API)

            p_cgmc_env->user_lid = user_lid;
            for (conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
            {
                p_cgmc_env->p_env[conidx] = NULL;
            }
        }
    } while(0);


    if((status != GAP_ERR_NO_ERROR) && (user_lid != GATT_INVALID_USER_LID))
    {
        gatt_user_unregister(user_lid);
    }

    return (status);
}


/**
 ****************************************************************************************
 * @brief Destruction of the profile module - due to a reset or profile remove.
 *
 * This function clean-up allocated memory.
 *
 * @param[in|out]    p_env        Collector or Service allocated environment data.
 * @param[in]        reason       Destroy reason (@see enum prf_destroy_reason)
 *
 * @return status of the destruction, if fails, profile considered not removed.
 ****************************************************************************************
 */
__STATIC uint16_t cgmc_destroy(prf_data_t *p_env, uint8_t reason)
{
    uint16_t status = GAP_ERR_NO_ERROR;
    cgmc_env_t* p_cgmc_env = (cgmc_env_t*) p_env->p_env;

    if(reason != PRF_DESTROY_RESET)
    {
        status = gatt_user_unregister(p_cgmc_env->user_lid);
    }

    if(status == GAP_ERR_NO_ERROR)
    {
        uint8_t conidx;

        // cleanup environment variable for each task instances
        for (conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
        {
            if (p_cgmc_env->p_env[conidx] != NULL)
            {
                if(reason != PRF_DESTROY_RESET)
                {
                    co_time_timer_stop(&(p_cgmc_env->p_env[conidx]->racp_timer));
                    co_time_timer_stop(&(p_cgmc_env->p_env[conidx]->opscp_timer));
                }

                ke_free(p_cgmc_env->p_env[conidx]);
            }
        }

        // free profile environment variables
        p_env->p_env = NULL;
        ke_free(p_cgmc_env);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Handles Connection creation
 *
 * @param[in|out]    env          Collector or Service allocated environment data.
 * @param[in]        conidx       Connection index
 * @param[in]        p_con_param  Pointer to connection parameters information
 ****************************************************************************************
 */
__STATIC void cgmc_con_create(prf_data_t *p_env, uint8_t conidx, const gap_con_param_t* p_con_param)
{
    // Nothing to do
}

/**
 ****************************************************************************************
 * @brief Handles Disconnection
 *
 * @param[in|out]    p_env      Collector or Service allocated environment data.
 * @param[in]        conidx     Connection index
 * @param[in]        reason     Detach reason
 ****************************************************************************************
 */
__STATIC void cgmc_con_cleanup(prf_data_t *p_env, uint8_t conidx, uint16_t reason)
{
    cgmc_env_t* p_cgmc_env = (cgmc_env_t*) p_env->p_env;

    // clean-up environment variable allocated for task instance
    if (p_cgmc_env->p_env[conidx] != NULL)
    {
        co_time_timer_stop(&(p_cgmc_env->p_env[conidx]->racp_timer));
        co_time_timer_stop(&(p_cgmc_env->p_env[conidx]->opscp_timer));
        ke_free(p_cgmc_env->p_env[conidx]);
        p_cgmc_env->p_env[conidx] = NULL;
    }
}

/// CGMC Task interface required by profile manager
const prf_task_cbs_t cgmc_itf =
{
    .cb_init          = (prf_init_cb) cgmc_init,
    .cb_destroy       = cgmc_destroy,
    .cb_con_create    = cgmc_con_create,
    .cb_con_cleanup   = cgmc_con_cleanup,
    .cb_con_upd       = NULL,
};

/**
 ****************************************************************************************
 * @brief Retrieve client profile interface
 *
 * @return Client profile interface
 ****************************************************************************************
 */
const prf_task_cbs_t* cgmc_prf_itf_get(void)
{
    return &cgmc_itf;
}


#endif //(BLE_CGM_CLIENT)

/// @} CGMC
