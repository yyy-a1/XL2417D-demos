/**
 ****************************************************************************************
 *
 * @file cgms.c
 *
 * @brief Continuous Glucose Monitoring Profile Service implementation.
 *
 * Copyright (C) RivieraWaves 2009-2019
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup CGMS
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"

#if (BLE_CGM_SERVER)

#include "cgms.h"
#include "gap.h"
#include "gatt.h"
#include "prf_utils.h"
#include "prf.h"

#include "co_utils.h"
#include "co_endian.h"

#include <string.h>
#include "ke_mem.h"

/*
 * DEFINES
 ****************************************************************************************
 */

/// Internal state of CCC enabled set to 0
#define CGMS_PRFL_STATE_CLEAR                   (0)

/// CGM Service - Attribute List
enum cgms_att_list
{
    /// CGM Service
    CGMS_IDX_SVC,
    /// CGM Measurement Characteristic
    CGMS_IDX_MEAS_CHAR,
    CGMS_IDX_MEAS_VAL,
    /// CCC Descriptor
    CGMS_IDX_MEAS_CCC,
    /// CGM Features Characteristic
    CGMS_IDX_FEAT_CHAR,
    CGMS_IDX_FEAT_VAL,
    /// CGM Status Characteristic
    CGMS_IDX_STATUS_CHAR,
    CGMS_IDX_STATUS_VAL,
    /// CGM Session Start Time Characteristic
    CGMS_IDX_SESS_ST_TIME_CHAR,
    CGMS_IDX_SESS_ST_TIME_VAL,
    /// CGM Session Run Time Characteristic
    CGMS_IDX_SESS_RUN_TIME_CHAR,
    CGMS_IDX_SESS_RUN_TIME_VAL,
    /// CGM Record Access Control Point Characteristic
    CGMS_IDX_RACP_CHAR,
    CGMS_IDX_RACP_VAL,
    /// CCC Descriptor
    CGMS_IDX_RACP_CCC,
    /// CGM Specific Ops Control Point Characteristic
    CGMS_IDX_SPEC_OPS_CTRL_PT_CHAR,
    CGMS_IDX_SPEC_OPS_CTRL_PT_VAL,
    /// CCC Descriptor
    CGMS_IDX_SPEC_OPS_CTRL_PT_CCC,

    /// Number of attributes
    CGMS_IDX_NB,
};

/// Internal state of CCC enabled per Characteristic and RACP process @see cgms_env_t
enum cgms_prfl_state_bf
{
    /// CCC for Measurement
    CGMS_NTF_MEAS_ENABLED_POS  = 0,
    CGMS_NTF_MEAS_ENABLED_BIT  = CO_BIT(CGMS_NTF_MEAS_ENABLED_POS),

    /// CCC for RACP
    CGMS_IND_RACP_ENABLED_POS  = 1,
    CGMS_IND_RACP_ENABLED_BIT  = CO_BIT(CGMS_IND_RACP_ENABLED_POS),

    /// CCC for Specific OPS Control Point
    CGMS_IND_SOPS_ENABLED_POS  = 2,
    CGMS_IND_SOPS_ENABLED_BIT  = CO_BIT(CGMS_IND_SOPS_ENABLED_POS),

    /// Measurement transmission in progress
    CGMS_MEAS_SEND_IN_PROG_POS = 3,
    CGMS_MEAS_SEND_IN_PROG_BIT = CO_BIT(CGMS_MEAS_SEND_IN_PROG_POS),

    /// Bond data provided by upper layer application
    CGMS_BOND_DATA_PRESENT_POS = 4,
    CGMS_BOND_DATA_PRESENT_BIT = CO_BIT(CGMS_BOND_DATA_PRESENT_POS),
};


/// Content of CGMS token
enum cgms_token_bf
{
    /// GATT procedure token
    CGMS_TOKEN_GATT_TOKEN_MASK = 0x0000FFFF,
    CGMS_TOKEN_GATT_TOKEN_LSB  = 0,
    /// Connection index
    CGMS_TOKEN_CONIDX_MASK     = 0x00FF0000,
    CGMS_TOKEN_CONIDX_LSB      = 16,
    /// Value identifier
    CGMS_TOKEN_VAL_ID_MASK     = 0xFF000000,
    CGMS_TOKEN_VAL_ID_LSB      = 24,
};


/*
 * TYPES DEFINITION
 ****************************************************************************************
 */

/// ongoing operation information
typedef struct cgms_buf_meta
{
    /// Attribute handle
    uint16_t  hdl;
    /// Event type
    uint16_t  evt_type;
    /// Operation
    uint8_t   operation;
    /// Connection index targeted
    uint8_t   conidx;
} cgms_buf_meta_t;



/// Continuous glucose server environment variable
typedef struct cgms_env
{
    /// profile environment
    prf_hdr_t prf_env;
    /// Operation Event TX wait queue
    co_list_t wait_queue;
    /// Sensor Feature
    uint32_t  features;
    /// Service Attribute Start Handle
    uint16_t  start_hdl;
    /// Define the Type of Sample @see enum cgmp_type_sample_id
    uint8_t   type_sample;
    /// Define the Location of Sample @see enum cgmp_sample_location_id
    uint8_t   sample_location;
    /// GATT user local identifier
    uint8_t   user_lid;
    /// Record Access Control point operation on-going (@see enum cgmp_racp_opcodes_id)
    uint8_t   racp_op_code;
    /// Special OPS Control point operation on-going (@see enum cgmp_spec_ops_opcodes_id)
    uint8_t   opscp_op_code;
    /// Operation On-going
    bool      op_ongoing;
    /// Prevent recursion in execute_operation function
    bool      in_exe_op;
    /// Internal state of CCC enabled @see enum cgms_prfl_state_bf:
    uint8_t   prfl_state[BLE_CONNECTION_MAX];

} cgms_env_t;


/*
 * ATTRIBUTES DATABASE
 ****************************************************************************************
 */

// default read perm
#define RD_P   (PROP(RD))
// default write perm
#define WR_P   (PROP(WR))
// default notify perm
#define NTF_P  (PROP(N))
// ind perm
#define IND_P  (PROP(I) | SEC_LVL(NIP, NO_AUTH))

/// Full Database Description - Used to add attributes into the database
__STATIC const gatt_att16_desc_t cgms_att_db[CGMS_IDX_NB] =
{
    // ATT Index                       | ATT UUID                          | Permission  | MAX ATT SIZE
    // service attribute
    [CGMS_IDX_SVC]                   = { GATT_DECL_PRIMARY_SERVICE,          PROP(RD),     0                                           },
    // CGM Measurement Characteristic
    [CGMS_IDX_MEAS_CHAR]             = { GATT_DECL_CHARACTERISTIC,           PROP(RD),     0                                           },
    [CGMS_IDX_MEAS_VAL]              = { GATT_CHAR_CGM_MEASUREMENT,          NTF_P,        OPT(NO_OFFSET)                              },
    [CGMS_IDX_MEAS_CCC]              = { GATT_DESC_CLIENT_CHAR_CFG,          RD_P | WR_P,  OPT(NO_OFFSET)                              },
    // CGM Features Characteristic
    [CGMS_IDX_FEAT_CHAR]             = { GATT_DECL_CHARACTERISTIC,           PROP(RD),     0                                           },
    [CGMS_IDX_FEAT_VAL]              = { GATT_CHAR_CGM_FEATURES,             RD_P,         OPT(NO_OFFSET)                              },
    // CGM Status Characteristic
    [CGMS_IDX_STATUS_CHAR]           = { GATT_DECL_CHARACTERISTIC,           PROP(RD),     0                                           },
    [CGMS_IDX_STATUS_VAL]            = { GATT_CHAR_CGM_STATUS,               RD_P,         OPT(NO_OFFSET)                              },
    // CGM Session Start Time Characteristic
    [CGMS_IDX_SESS_ST_TIME_CHAR]     = { GATT_DECL_CHARACTERISTIC,           PROP(RD),     0                                           },
    [CGMS_IDX_SESS_ST_TIME_VAL]      = { GATT_CHAR_CGM_SESSION_START,        RD_P | WR_P,  OPT(NO_OFFSET) | CGMP_SESS_ST_TIME_SIZE_MAX },
    // CGM Session Run Time Characteristic
    [CGMS_IDX_SESS_RUN_TIME_CHAR]    = { GATT_DECL_CHARACTERISTIC,           PROP(RD),     0                                           },
    [CGMS_IDX_SESS_RUN_TIME_VAL]     = { GATT_CHAR_CGM_SESSION_RUN,          RD_P,         OPT(NO_OFFSET)                              },
    // CGM Record Access Control Point Characteristic
    [CGMS_IDX_RACP_CHAR]             = { GATT_DECL_CHARACTERISTIC,           PROP(RD),     0                                           },
    [CGMS_IDX_RACP_VAL]              = { GATT_CHAR_REC_ACCESS_CTRL_PT,       WR_P | IND_P, OPT(NO_OFFSET) | CGM_RACP_SIZE_MAX         },
    [CGMS_IDX_RACP_CCC]              = { GATT_DESC_CLIENT_CHAR_CFG,          RD_P | WR_P,  OPT(NO_OFFSET)                              },
    // CGM Specific Ops Control Point Characteristic
    [CGMS_IDX_SPEC_OPS_CTRL_PT_CHAR] = { GATT_DECL_CHARACTERISTIC,           PROP(RD),     0                                           },
    [CGMS_IDX_SPEC_OPS_CTRL_PT_VAL]  = { GATT_CHAR_CGM_SPECIFIC_OPS_CTRL_PT, WR_P | IND_P, OPT(NO_OFFSET) | CGM_OPS_CTRL_PT_SIZE_MAX  },
    [CGMS_IDX_SPEC_OPS_CTRL_PT_CCC]  = { GATT_DESC_CLIENT_CHAR_CFG,          RD_P | WR_P,  OPT(NO_OFFSET)                              },
};

/*
 * LOCAL FUNCTION DEFINITIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief  This function fully manages GATT event transmission
 ****************************************************************************************
 */
__STATIC void cgms_exe_operation(cgms_env_t* p_cgms_env)
{
    if(!p_cgms_env->in_exe_op)
    {
        p_cgms_env->in_exe_op = true;

        while(!co_list_is_empty(&(p_cgms_env->wait_queue)) && !(p_cgms_env->op_ongoing))
        {
            uint16_t status = GAP_ERR_NO_ERROR;
            co_buf_t* p_buf = (co_buf_t*) co_list_pop_front(&(p_cgms_env->wait_queue));
            cgms_buf_meta_t* p_meta = (cgms_buf_meta_t*) co_buf_metadata(p_buf);
            uint8_t  operation = p_meta->operation;
            uint8_t  conidx    = p_meta->conidx;

            // send GATT event
            status = gatt_srv_event_send(conidx, p_cgms_env->user_lid, operation, p_meta->evt_type, p_meta->hdl, p_buf);

            if(status == GAP_ERR_NO_ERROR)
            {
                p_cgms_env->op_ongoing = true;
            }

            co_buf_release(p_buf);

            if(!p_cgms_env->op_ongoing)
            {
                const cgms_cb_t* p_cb = (const cgms_cb_t*) p_cgms_env->prf_env.p_cb;
                switch(operation)
                {
                    case CGMS_MEAS_CMD_OP_CODE:
                    {
                        SETB(p_cgms_env->prfl_state[conidx], CGMS_MEAS_SEND_IN_PROG, false);
                        p_cb->cb_meas_send_cmp(conidx, status);
                    } break;
                    case CGMS_RACP_CMD_OP_CODE:
                    {
                        // Inform application that control point response has been sent
                        if (p_cgms_env->racp_op_code != CGMP_OPCODE_RSP_CODE)
                        {
                            p_cb->cb_racp_rsp_send_cmp(conidx, status);
                        }

                        p_cgms_env->racp_op_code = CGMP_OPCODE_RESERVED;
                    } break;
                    case CGMS_OPS_CTRL_PT_OP_CODE:
                    {
                        // Inform application that control point response has been sent
                        if (p_cgms_env->opscp_op_code != CGMP_OPS_CODE_RSP_CODE)
                        {
                            p_cb->cb_ops_ctrl_pt_rsp_send_cmp(conidx, status);
                        }

                        p_cgms_env->opscp_op_code = CGMP_OPS_CODE_RESERVED;
                    } break;
                    default: { /* Nothing to do */ } break;
                }
            }
        }

        p_cgms_env->in_exe_op = false;
    }
}

/**
 ****************************************************************************************
 * @brief Packs measurement data
 *
 * @param[in]     p_cgms_env   Environment data
 * @param[in]     p_buf        Pointer to output buffer
 * @param[in]     seq_num      Glucose measurement sequence number
 * @param[in]     p_meas       pointer to measurement information
 ****************************************************************************************
 */
__STATIC void cgms_pack_meas(cgms_env_t *p_cgms_env, co_buf_t* p_buf, const cgm_meas_value_t *p_meas)
{
    uint8_t meas_flags = p_meas->flags;

    // Length field - Update it at the end
    co_buf_tail_reserve(p_buf, 1);

    // Flags
    co_buf_tail(p_buf)[0] = (p_meas->flags & CGMS_MEAS_FLAGS_VALID);
    co_buf_tail_reserve(p_buf, 1);

    // CGM Glucose Concentration (SFLOAT/16bit)
    co_write16p(co_buf_tail(p_buf), co_htobs(p_meas->gluc_concent));
    co_buf_tail_reserve(p_buf, 2);

    // Time Offset
    co_write16p(co_buf_tail(p_buf), co_htobs(p_meas->time_offset));
    co_buf_tail_reserve(p_buf, 2);

    // annunciation data
    if (GETB(meas_flags, CGM_MEAS_FLAGS_SENSOR_STATUS_ANNUNC_WARN))
    {
        uint8_t warn_flag = p_meas->warn;

        // If Patient High/Low Alert is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_PAT_HIGH_LOW_ALERT_SUP))
        {
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RES_LOWER_PAT, 0);
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RES_HIGHER_PAT, 0);
        }

        // If Hypo Alert is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_HYPO_ALERT_SUP))
        {
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RES_LOWER_HYPO, 0);
        }

        // If Hyper Alert is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_HYPER_ALERT_SUP))
        {
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RES_HIGHER_HYPER, 0);
        }

        // If Rate of Increase/Decrease Alert is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_RATE_OF_INCR_DECR_ALERT_SUP))
        {
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RATE_INCR, 0);
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RATE_DECR, 0);
        }

        // If Sensor Result High-Low Detection is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_SENSOR_RESULT_HIGH_LOW_DETECT_SUP))
        {
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RES_LOWER_DEV, 0);
            SETB(warn_flag, CGM_MEAS_ANNUNC_WARN_SENSOR_RES_HIGHER_DEV, 0);
        }

        co_buf_tail(p_buf)[0] = warn_flag;
        co_buf_tail_reserve(p_buf, 1);
    }


    if (GETB(meas_flags, CGM_MEAS_FLAGS_SENSOR_STATUS_ANNUNC_CAL_TEMP))
    {
        uint8_t cal_temp = p_meas->cal_temp;

        // If Calibration is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_CALIB_SUP))
        {
            SETB(cal_temp, CGM_MEAS_ANNUNC_CAL_TEMP_CALIB_NOT_ALLOWED, 0);
            SETB(cal_temp, CGM_MEAS_ANNUNC_CAL_TEMP_CALIB_RECMD, 0);
            SETB(cal_temp, CGM_MEAS_ANNUNC_CAL_TEMP_CALIB_REQ, 0);
        }

        // If Sensor Temperature High-Low Detection is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_SENSOR_TEMP_HIGH_LOW_DETECT_SUP))
        {
            SETB(cal_temp, CGM_MEAS_ANNUNC_CAL_TEMP_SENSOR_TEMP_HIGH, 0);
            SETB(cal_temp, CGM_MEAS_ANNUNC_CAL_TEMP_SENSOR_TEMP_LOW, 0);
        }

        co_buf_tail(p_buf)[0] = cal_temp;
        co_buf_tail_reserve(p_buf, 1);
    }

    if (GETB(meas_flags, CGM_MEAS_FLAGS_SENSOR_STATUS_ANNUNC_STATUS))
    {
        uint8_t sensor_status = p_meas->sensor_status;

        // If Device Specific Alert is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_DEV_SPEC_ALERT_SUP))
        {
            SETB(sensor_status, CGM_MEAS_ANNUNC_STATUS_DEV_SPEC_ALERT, 0);
        }

        // If Sensor Malfunction Detection is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_SENSOR_MALFUNC_DETEC_SUP))
        {
            SETB(sensor_status, CGM_MEAS_ANNUNC_STATUS_SENSOR_MALFUNC, 0);
        }

        // If Low Battery Detection is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_LOW_BATT_DETECT_SUP))
        {
            SETB(sensor_status, CGM_MEAS_ANNUNC_STATUS_DEV_BATT_LOW, 0);
        }

        // If Sensor Type Error Detection is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_SENSOR_TYPE_ERR_DETECT_SUP))
        {
            SETB(sensor_status, CGM_MEAS_ANNUNC_STATUS_SENSOR_TYPE_INCOR, 0);
        }

        // If General Device Fault is not supported,
        // corresponding bit in Sensor Status Annunciation shall be set to 0
        if (!GETB(p_cgms_env->features, CGM_FEAT_GENERAL_DEV_FAULT_SUP))
        {
            SETB(sensor_status, CGM_MEAS_ANNUNC_STATUS_GEN_DEV_FAULT, 0);
        }

        co_buf_tail(p_buf)[0] = sensor_status;
        co_buf_tail_reserve(p_buf, 1);
    }

    // Trend data
    if (GETB(meas_flags, CGM_MEAS_FLAGS_CGM_TREND_INFO))
    {
        co_write16p(co_buf_tail(p_buf), co_htobs(p_meas->trend_info));
        co_buf_tail_reserve(p_buf, 2);
    }

    // Quality data
    if (GETB(meas_flags, CGM_MEAS_FLAGS_CGM_QUALITY))
    {
        co_write16p(co_buf_tail(p_buf), co_htobs(p_meas->quality));
        co_buf_tail_reserve(p_buf, 2);
    }

    // set length field value
    co_buf_data(p_buf)[0] = (uint8_t) (co_buf_data_len(p_buf)
                          + (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP) ? CGMP_CRC_LEN : 0));

    // E2E-CRC
    if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
    {
        uint16_t crc = prf_e2e_crc(p_buf);

        co_write16p(co_buf_tail(p_buf), crc);
        co_buf_tail_reserve(p_buf, 2);
    }
}

/**
 ****************************************************************************************
 * @brief Unpack control point data and process it
 *
 * @param[in] p_cgms_env Environment
 * @param[in] conidx     connection index
 * @param[in] p_buf      pointer to input data
 ****************************************************************************************
 */
__STATIC uint16_t cgms_unpack_racp_req(cgms_env_t *p_cgms_env, uint8_t conidx, co_buf_t* p_buf)
{
    uint16_t status = GAP_ERR_NO_ERROR;
    uint8_t  racp_rsp_status = CGMP_RSP_INV_OPERATOR;
    uint8_t  op_code = 0;
    uint8_t  func_operator = 0;
    uint8_t  filter_type = 0;
    uint16_t min_time_offset = 0;
    uint16_t max_time_offset = 0;

    do
    {
        // verify that enough data present to load operation filter
        if (co_buf_data_len(p_buf) < 2)
        {
            status = ATT_ERR_UNLIKELY_ERR;
            break;
        }

        op_code = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, 1);
        func_operator = co_buf_data(p_buf)[0];
        co_buf_head_release(p_buf, 1);

        // Command to report Records and SPOT_MEAS CCC is not configured for indication
        if ((op_code == CGMP_OPCODE_REP_STRD_RECS) && !GETB(p_cgms_env->prfl_state[conidx], CGMS_NTF_MEAS_ENABLED))
        {
            // CPP improperly configured
            status = PRF_CCCD_IMPR_CONFIGURED;
            break;
        }

        // Abort operation don't require any other parameter
        if (op_code == CGMP_OPCODE_ABORT_OP)
        {
            if(p_cgms_env->racp_op_code == CGMP_OPCODE_RESERVED)
            {
                // do nothing since a procedure already in progress
                racp_rsp_status = CGMP_RSP_ABORT_UNSUCCESSFUL;
            }
            else
            {
                // Handle abort, no need to extract other info
                racp_rsp_status = CGMP_RSP_SUCCESS;
            }
            break;
        }

        if(p_cgms_env->racp_op_code != CGMP_OPCODE_RESERVED)
        {
            // do nothing since a procedure already in progress
            status = PRF_PROC_IN_PROGRESS;
            break;
        }

        // check if opcode is supported
        if ((op_code < CGMP_OPCODE_REP_STRD_RECS) || (op_code > CGMP_OPCODE_REP_NUM_OF_STRD_RECS))
        {
            racp_rsp_status = CGMP_RSP_OP_CODE_NOT_SUP;
            break;
        }

        // check if operator is valid
        if (func_operator < CGMP_OP_ALL_RECS)
        {
            racp_rsp_status = CGMP_RSP_INV_OPERATOR;
            break;
        }
        // check if operator is supported
        else if (func_operator > CGMP_OP_LAST_REC)
        {
            racp_rsp_status = CGMP_RSP_OPERATOR_NOT_SUP;
            break;
        }

        // check if request requires operand (filter)
        if ((func_operator < CGMP_OP_LT_OR_EQ) || (func_operator > CGMP_OP_WITHIN_RANGE_OF))
        {
            racp_rsp_status = CGMP_RSP_SUCCESS;
            break;
        }

        filter_type =  co_buf_data(p_buf)[0];
        if(co_buf_head_release(p_buf, 1) != CO_BUF_ERR_NO_ERROR) break;

        // Filter using Time Offset
        if (filter_type == CGMP_FILTER_TIME_OFFSET)
        {
            // retrieve minimum value
            if ((func_operator == CGMP_OP_GT_OR_EQ) || (func_operator == CGMP_OP_WITHIN_RANGE_OF))
            {
                // check sufficient data available
                if (co_buf_data_len(p_buf) < 2) break;

                // retrieve minimum value
                min_time_offset = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
            }

            // retrieve maximum value
            if ((func_operator == CGMP_OP_LT_OR_EQ) || (func_operator == CGMP_OP_WITHIN_RANGE_OF))
            {
                // check sufficient data available
                if (co_buf_data_len(p_buf) < 2) break;

                // retrieve maximum value
                max_time_offset = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
            }

            // check that range value is valid
            if ((func_operator == CGMP_OP_WITHIN_RANGE_OF) && (min_time_offset > max_time_offset)) break;
        }
        else
        {
            racp_rsp_status = CGMP_RSP_OPERAND_NOT_SUP;
            break;
        }

        // consider that data extraction is a sucess
        racp_rsp_status = CGMP_RSP_SUCCESS;
    } while(0);


    if(status == GAP_ERR_NO_ERROR)
    {
        // If no error raised, inform the application about the request
        if (racp_rsp_status == CGMP_RSP_SUCCESS)
        {
            const cgms_cb_t* p_cb  = (const cgms_cb_t*) p_cgms_env->prf_env.p_cb;

            p_cgms_env->racp_op_code  = op_code;

            // inform application about control point request
            p_cb->cb_racp_req(conidx, op_code, func_operator, filter_type, min_time_offset, max_time_offset);
        }
        else
        {
            co_buf_t* p_out_buf = NULL;

            if(co_buf_alloc(&p_out_buf, GATT_BUFFER_HEADER_LEN, 0, CGM_RACP_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
            {
                cgms_buf_meta_t* p_meta = (cgms_buf_meta_t*)co_buf_metadata(p_out_buf);

                p_cgms_env->racp_op_code  = CGMP_OPCODE_RSP_CODE;
                co_buf_tail(p_out_buf)[0] = CGMP_OPCODE_RSP_CODE; // op_code
                co_buf_tail_reserve(p_out_buf, 1);
                co_buf_tail(p_out_buf)[0] = 0;                    // operator
                co_buf_tail_reserve(p_out_buf, 1);
                co_buf_tail(p_out_buf)[0] = op_code;              // req_op_code
                co_buf_tail_reserve(p_out_buf, 1);
                co_buf_tail(p_out_buf)[0] = racp_rsp_status;      // rsp_status
                co_buf_tail_reserve(p_out_buf, 1);

                p_meta->conidx    = conidx;
                p_meta->operation = CGMS_RACP_CMD_OP_CODE;
                p_meta->evt_type  = GATT_INDICATE;
                p_meta->hdl       = p_cgms_env->start_hdl + CGMS_IDX_RACP_VAL;

                // put event on wait queue
                co_list_push_back(&(p_cgms_env->wait_queue), &(p_out_buf->hdr));
                // execute operation
                cgms_exe_operation(p_cgms_env);
            }
            else
            {
                status = ATT_ERR_INSUFF_RESOURCE;
            }
        }
    }

    return (status);
}


/**
 ****************************************************************************************
 * @brief Unpack Special ops control point data and process it
 *
 * @param[in] p_cgms_env Environment
 * @param[in] conidx     connection index
 * @param[in] p_buf      pointer to input data
 ****************************************************************************************
 */
__STATIC uint16_t cgms_unpack_opscp_req(cgms_env_t *p_cgms_env, uint8_t conidx, co_buf_t* p_buf)
{
    uint16_t status = GAP_ERR_NO_ERROR;
    uint8_t rsp_status = CGMP_OPS_RSP_OP_CODE_NOT_SUP;
    union cgm_ops_operand operand;
    uint8_t op_code = 0;
    memset(&operand, 0, sizeof(union cgm_ops_operand));

    do
    {
        uint16_t rx_crc, exp_crc;
        uint16_t pkt_exp_length = CGMP_CP_MIN_LEN;

        // reject if previous request not answered.
        // this is not present in specification but it's acceptable since application is supposed to immediately
        // accept or reject the request. this reduce complexity of SW implementation
        if(p_cgms_env->opscp_op_code != CGMP_OPS_CODE_RESERVED)
        {
            status = PRF_PROC_IN_PROGRESS;
            break;
        }

        // retrieve OP_CODE
        op_code = co_buf_data(p_buf)[0];

        // length of the message base on the OpCode
        switch (op_code)
        {
            // Communication interval in minutes
            case CGMP_OPS_CODE_SET_CGM_COM_INTVL:
                // Communication interval in minutes
            case CGMP_OPS_CODE_CGM_COM_INTVL_RSP:
                // Calibration Data Record Number
            case CGMP_OPS_CODE_GET_GLUC_CALIB_VALUE:
                // Patient High bG value in mg/dL
            case CGMP_OPS_CODE_SET_PAT_HIGH_ALERT_LEVEL:
                // Patient High bG value in mg/dL
            case CGMP_OPS_CODE_PAT_HIGH_ALERT_LEVEL_RSP:
                // Patient Low bG value in mg/dL
            case CGMP_OPS_CODE_SET_PAT_LOW_ALERT_LEVEL:
                // Patient Low bG value in mg/dL
            case CGMP_OPS_CODE_PAT_LOW_ALERT_LEVEL_RSP:
                // Hypo Alert Level value in mg/dL
            case CGMP_OPS_CODE_SET_HYPO_ALERT_LEVEL:
                // Hypo Alert Level value in mg/dL
            case CGMP_OPS_CODE_HYPO_ALERT_LEVEL_RSP:
                // Hyper Alert Level value in mg/dL
            case CGMP_OPS_CODE_SET_HYPER_ALERT_LEVEL:
                // Hyper Alert Level value in mg/dL
            case CGMP_OPS_CODE_HYPER_ALERT_LEVEL_RSP:
                // value in mg/dL/min
            case CGMP_OPS_CODE_SET_RATE_OF_DECR_ALERT_LEVEL:
                // value in mg/dL/min
            case CGMP_OPS_CODE_RATE_OF_DECR_ALERT_LEVEL_RSP:
                // value in mg/dL/min
            case CGMP_OPS_CODE_SET_RATE_OF_INCR_ALERT_LEVEL:
                // value in mg/dL/min
            case CGMP_OPS_CODE_RATE_OF_INCR_ALERT_LEVEL_RSP:
                // Request Op Code, Response Code Value
            case CGMP_OPS_CODE_RSP_CODE:
            {
                pkt_exp_length += sizeof(uint16_t);
            } break;

            // defined in the Cal Value Fields
            case CGMP_OPS_CODE_SET_GLUC_CALIB_VALUE:
                // Calibration Data
            case CGMP_OPS_CODE_GLUC_CALIB_VALUE_RSP:
            {
                pkt_exp_length += CGMP_OPS_CALIBRATION_SIZE;
            } break;

            default: { /* Nothing to do */ } break;
        }

        if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
        {
            pkt_exp_length += CGMP_CRC_LEN;
        }

        // verify that enough data present
        if (co_buf_data_len(p_buf) < pkt_exp_length)
        {
            status = CGM_ERROR_MISSING_CRC;
            break;
        }

        if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
        {
            // Check CRC value
            co_buf_tail_release(p_buf, CGMP_CRC_LEN);
            rx_crc = co_read16p(co_buf_tail(p_buf));
            exp_crc = prf_e2e_crc(p_buf);

            if(exp_crc != rx_crc)
            {
                status = CGM_ERROR_INVALID_CRC;
                break;
            }
        }


        co_buf_head_release(p_buf, 1);
        // release response -- TODO check if present with PTS
        co_buf_head_release(p_buf, 1);

        // operand based on op code
        switch (op_code)
        {
            // Communication interval in minutes
            case CGMP_OPS_CODE_SET_CGM_COM_INTVL:
            {
                operand.intvl = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // Calibration Data Record Number
            case CGMP_OPS_CODE_GET_GLUC_CALIB_VALUE:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_CALIB_SUP)) break; // Feature not supported

                operand.cal_data_record_num = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // Patient High bG value in mg/dL
            case CGMP_OPS_CODE_SET_PAT_HIGH_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_PAT_HIGH_LOW_ALERT_SUP)) break; // Feature not supported

                operand.pat_high_bg = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // Patient Low bG value in mg/dL
            case CGMP_OPS_CODE_SET_PAT_LOW_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_PAT_HIGH_LOW_ALERT_SUP)) break; // Feature not supported

                operand.pat_low_bg = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // Hypo Alert Level value in mg/dL
            case CGMP_OPS_CODE_SET_HYPO_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_HYPO_ALERT_SUP)) break; // Feature not supported

                operand.hypo_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // Hyper Alert Level value in mg/dL
            case CGMP_OPS_CODE_SET_HYPER_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_HYPER_ALERT_SUP)) break; // Feature not supported

                operand.hyper_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // value in mg/dL/min
            case CGMP_OPS_CODE_SET_RATE_OF_DECR_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_RATE_OF_INCR_DECR_ALERT_SUP)) break; // Feature not supported

                operand.rate_decr_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // value in mg/dL/min
            case CGMP_OPS_CODE_SET_RATE_OF_INCR_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_RATE_OF_INCR_DECR_ALERT_SUP)) break; // Feature not supported


                operand.rate_incr_alert_level = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            // defined in Cal Value Fields
            case CGMP_OPS_CODE_SET_GLUC_CALIB_VALUE:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_CALIB_SUP)) break; // Feature not supported

                operand.calib.cal_gluc_concent          = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_time                  = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_type_spl              = co_buf_data(p_buf)[0];
                co_buf_head_release(p_buf, 1);
                operand.calib.cal_spl_loc               = co_buf_data(p_buf)[0];
                co_buf_head_release(p_buf, 1);
                operand.calib.next_cal_time             = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_record_num            = co_btohs(co_read16p(co_buf_data(p_buf)));
                co_buf_head_release(p_buf, 2);
                operand.calib.cal_status                = co_buf_data(p_buf)[0];
                co_buf_head_release(p_buf, 1);
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            case CGMP_OPS_CODE_RESET_DEV_SPEC_ALERT:
            case CGMP_OPS_CODE_START_SESS:
            case CGMP_OPS_CODE_STOP_SESS:
            case CGMP_OPS_CODE_GET_CGM_COM_INTVL:
            {
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;

            case CGMP_OPS_CODE_GET_PAT_HIGH_ALERT_LEVEL:
            case CGMP_OPS_CODE_GET_PAT_LOW_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_PAT_HIGH_LOW_ALERT_SUP)) break; // Feature not supported
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;
            case CGMP_OPS_CODE_GET_HYPO_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_HYPO_ALERT_SUP)) break; // Feature not supported
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;
            case CGMP_OPS_CODE_GET_HYPER_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_HYPER_ALERT_SUP)) break; // Feature not supported
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;
            case CGMP_OPS_CODE_GET_RATE_OF_DECR_ALERT_LEVEL:
            case CGMP_OPS_CODE_GET_RATE_OF_INCR_ALERT_LEVEL:
            {
                if (!GETB(p_cgms_env->features, CGM_FEAT_RATE_OF_INCR_DECR_ALERT_SUP)) break; // Feature not supported
                rsp_status = CGMP_OPS_RSP_SUCCESS;
            } break;
            default: { /* Nothing to do */ }  break;
        }
    } while(0);


    if(status == GAP_ERR_NO_ERROR)
    {
        // If no error raised, inform the application about the request
        if (rsp_status == CGMP_OPS_RSP_SUCCESS)
        {
            const cgms_cb_t* p_cb  = (const cgms_cb_t*) p_cgms_env->prf_env.p_cb;

            p_cgms_env->opscp_op_code = op_code;

            // inform application about control point request
            p_cb->cb_ops_ctrl_pt_req(conidx, op_code, &operand);
        }
        else
        {
            co_buf_t* p_out_buf = NULL;

            if(co_buf_alloc(&p_out_buf, GATT_BUFFER_HEADER_LEN, 0, CGM_OPS_CTRL_PT_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
            {
                cgms_buf_meta_t* p_meta = (cgms_buf_meta_t*)co_buf_metadata(p_out_buf);

                p_cgms_env->opscp_op_code  = CGMP_OPS_CODE_RSP_CODE;
                co_buf_tail(p_out_buf)[0]  = CGMP_OPS_CODE_RSP_CODE; // OP code
                co_buf_tail_reserve(p_out_buf, 1);
                co_buf_tail(p_out_buf)[0] = op_code; // response code -- TODO check if present with PTS
                co_buf_tail_reserve(p_out_buf, 1);
                co_buf_tail(p_out_buf)[0] = op_code; // Requested OP Code
                co_buf_tail_reserve(p_out_buf, 1);
                co_buf_tail(p_out_buf)[0] = rsp_status; // Status code
                co_buf_tail_reserve(p_out_buf, 1);
                // add E2E-CRC
                if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
                {
                    uint16_t crc = prf_e2e_crc(p_buf);
                    co_write16p(co_buf_tail(p_buf), crc);
                    co_buf_tail_reserve(p_buf, 2);
                }

                p_meta->conidx    = conidx;
                p_meta->operation = CGMS_OPS_CTRL_PT_OP_CODE;
                p_meta->evt_type  = GATT_INDICATE;
                p_meta->hdl       = p_cgms_env->start_hdl + CGMS_IDX_SPEC_OPS_CTRL_PT_VAL;

                // put event on wait queue
                co_list_push_back(&(p_cgms_env->wait_queue), &(p_out_buf->hdr));
                // execute operation
                cgms_exe_operation(p_cgms_env);
            }
            else
            {
                status = ATT_ERR_INSUFF_RESOURCE;
            }
        }
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief Packs record access control point response
 * @param[in] p_cgms_env    Environment data
 * @param[in] conidx        Connection Index
 * @param[in] p_buf         Pointer to output buffer
 * @param[in] op_code       Requested Operation Code (@see enum cgmp_racp_opcodes_id)
 * @param[in] racp_status   Record access control point execution status (@see enum glp_racp_status)
 * @param[in] num_of_record Number of record (meaningful for CGMP_REQ_REP_NUM_OF_STRD_RECS operation)
 ****************************************************************************************
 */
void cgms_pack_racp_rsp(cgms_env_t *p_cgms_env, uint8_t conidx, co_buf_t* p_buf, uint8_t op_code, uint8_t racp_status,
                        uint16_t num_of_record)
{
    bool num_recs_rsp = ((op_code == CGMP_OPCODE_REP_NUM_OF_STRD_RECS) && (racp_status == CGMP_RSP_SUCCESS));

    // Set the Response Code
    co_buf_tail(p_buf)[0] = num_recs_rsp ? CGMP_OPCODE_NUM_OF_STRD_RECS_RSP : CGMP_OPCODE_RSP_CODE;
    co_buf_tail_reserve(p_buf, 1);

    // set operator (null)
    co_buf_tail(p_buf)[0] = 0;
    co_buf_tail_reserve(p_buf, 1);

    if(num_recs_rsp)
    {
        co_write16p(co_buf_tail(p_buf), co_htobs(num_of_record));
        co_buf_tail_reserve(p_buf, 2);
    }
    else
    {
        // requested opcode
        co_buf_tail(p_buf)[0] = op_code;
        co_buf_tail_reserve(p_buf, 1);
        // command status
        co_buf_tail(p_buf)[0] = racp_status;
        co_buf_tail_reserve(p_buf, 1);
    }
}


/**
 ****************************************************************************************
 * @brief Packs OPS control point response
 * @param[in] p_cgms_env    Environment data
 * @param[in] conidx        Connection Index
 * @param[in] p_buf         Pointer to output buffer
 * @param[in] op_code       Requested Operation Code (@see enum cgmp_spec_ops_opcodes_id)
 * @param[in] ops_status    Record access control point execution status (@see enum cgmp_spec_ops_cp_rsp_id)
 * @param[in] p_operand     Pointer to response operand value enum specific to opcode
 ****************************************************************************************
 */
void cgms_pack_opscp_rsp(cgms_env_t *p_cgms_env, uint8_t conidx, co_buf_t* p_buf, uint8_t op_code, uint8_t ops_status,
                        const union cgm_ops_operand* p_operand)
{
    uint8_t rsp_opcode = CGMP_OPS_CODE_RSP_CODE;

    // reserve operation code
    co_buf_tail_reserve(p_buf, 1);

     // response code -- TODO check if present with PTS
    co_buf_tail(p_buf)[0] = op_code;
    co_buf_tail_reserve(p_buf, 1);

    if(ops_status == CGMP_OPS_RSP_SUCCESS)
    {
        switch(op_code)
        {
             // Communication interval in minutes
            case CGMP_OPS_CODE_GET_CGM_COM_INTVL:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->intvl));
                co_buf_tail_reserve(p_buf, 2);
                rsp_opcode = CGMP_OPS_CODE_CGM_COM_INTVL_RSP;
            } break;

            // Calibration Data Record Number
            case CGMP_OPS_CODE_GET_GLUC_CALIB_VALUE:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.cal_gluc_concent));
                co_buf_tail_reserve(p_buf, 2);
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.cal_time));
                co_buf_tail_reserve(p_buf, 2);
                co_buf_tail(p_buf)[0] = p_operand->calib.cal_type_spl;
                co_buf_tail_reserve(p_buf, 1);
                co_buf_tail(p_buf)[0] = p_operand->calib.cal_spl_loc;
                co_buf_tail_reserve(p_buf, 1);
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.next_cal_time));
                co_buf_tail_reserve(p_buf, 2);
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->calib.cal_record_num));
                co_buf_tail_reserve(p_buf, 2);
                co_buf_tail(p_buf)[0] = p_operand->calib.cal_status;
                co_buf_tail_reserve(p_buf, 1);
                rsp_opcode = CGMP_OPS_CODE_GLUC_CALIB_VALUE_RSP;
            } break;

            // Patient High bG value in mg/dL
            case CGMP_OPS_CODE_GET_PAT_HIGH_ALERT_LEVEL:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->pat_high_bg));
                co_buf_tail_reserve(p_buf, 2);
                rsp_opcode = CGMP_OPS_CODE_PAT_HIGH_ALERT_LEVEL_RSP;
            } break;

            // Patient Low bG value in mg/dL
            case CGMP_OPS_CODE_GET_PAT_LOW_ALERT_LEVEL:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->pat_low_bg));
                co_buf_tail_reserve(p_buf, 2);
                rsp_opcode = CGMP_OPS_CODE_PAT_LOW_ALERT_LEVEL_RSP;
            } break;

            // Hypo Alert Level value in mg/dL
            case CGMP_OPS_CODE_GET_HYPO_ALERT_LEVEL:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->hypo_alert_level));
                co_buf_tail_reserve(p_buf, 2);
                rsp_opcode = CGMP_OPS_CODE_HYPO_ALERT_LEVEL_RSP;
            } break;

            // Hyper Alert Level value in mg/dL
            case CGMP_OPS_CODE_GET_HYPER_ALERT_LEVEL:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->hyper_alert_level));
                co_buf_tail_reserve(p_buf, 2);
                rsp_opcode = CGMP_OPS_CODE_HYPER_ALERT_LEVEL_RSP;
            } break;

            // value in mg/dL/min
            case CGMP_OPS_CODE_GET_RATE_OF_DECR_ALERT_LEVEL:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->rate_decr_alert_level));
                co_buf_tail_reserve(p_buf, 2);
                rsp_opcode = CGMP_OPS_CODE_RATE_OF_DECR_ALERT_LEVEL_RSP;
            } break;

            // value in mg/dL/min
            case CGMP_OPS_CODE_GET_RATE_OF_INCR_ALERT_LEVEL:
            {
                co_write16p(co_buf_tail(p_buf), co_htobs(p_operand->rate_incr_alert_level));
                co_buf_tail_reserve(p_buf, 2);
                rsp_opcode = CGMP_OPS_CODE_RATE_OF_INCR_ALERT_LEVEL_RSP;
            } break;
            default: { /* Nothing to do */ }  break;
        }
    }

    // set operation code
    co_buf_data(p_buf)[0] = rsp_opcode;

    if(rsp_opcode == CGMP_OPS_CODE_RSP_CODE)
    {
        co_buf_tail(p_buf)[0] = op_code; // Requested OP Code
        co_buf_tail_reserve(p_buf, 1);
        co_buf_tail(p_buf)[0] = ops_status; // Status code
        co_buf_tail_reserve(p_buf, 1);
    }

    // add E2E-CRC
    if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
    {
        uint16_t crc = prf_e2e_crc(p_buf);
        co_write16p(co_buf_tail(p_buf), crc);
        co_buf_tail_reserve(p_buf, 2);
    }
}

/*
 * GATT USER SERVICE HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief This function is called when peer want to read local attribute database value.
 *
 *        @see gatt_srv_att_read_get_cfm shall be called to provide attribute value
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] hdl           Attribute handle
 * @param[in] offset        Data offset
 * @param[in] max_length    Maximum data length to return
 ****************************************************************************************
 */
__STATIC void cgms_cb_att_read_get(uint8_t conidx, uint8_t user_lid, uint16_t token, uint16_t hdl, uint16_t offset,
                                   uint16_t max_length)
{
    cgms_env_t *p_cgms_env = PRF_ENV_GET(CGMS, cgms);
    // retrieve value attribute
    co_buf_t* p_buf       = NULL;
    uint16_t  status      = GAP_ERR_NO_ERROR;
    uint16_t  att_val_len = 0;
    bool send_cfm = true;

    if(p_cgms_env == NULL)
    {
        status = PRF_APP_ERROR;
    }
    else
    {
        uint32_t cgm_token = 0;
        const cgms_cb_t* p_cb  = (const cgms_cb_t*) p_cgms_env->prf_env.p_cb;
        uint8_t att_idx = hdl - p_cgms_env->start_hdl;

        /// GATT procedure token
        SETF(cgm_token, CGMS_TOKEN_GATT_TOKEN, token);
        SETF(cgm_token, CGMS_TOKEN_CONIDX,     conidx);
        SETF(cgm_token, CGMS_TOKEN_VAL_ID,     att_idx);

        if(att_idx == CGMS_IDX_STATUS_VAL)
        {
            send_cfm = false;
            p_cb->cb_rd_status_req(conidx, cgm_token);
        }
        else if(att_idx == CGMS_IDX_SESS_ST_TIME_VAL)
        {
            send_cfm = false;
            p_cb->cb_rd_sess_start_time_req(conidx, cgm_token);

        }
        else if(att_idx == CGMS_IDX_SESS_RUN_TIME_VAL)
        {
            send_cfm = false;
            p_cb->cb_rd_sess_run_time_req(conidx, cgm_token);
        }
        else if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0,  CGM_FEAT_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
        {

            switch (att_idx)
            {
                case CGMS_IDX_MEAS_CCC:
                {
                    uint16_t ntf_cfg = GETB(p_cgms_env->prfl_state[conidx], CGMS_NTF_MEAS_ENABLED)
                                     ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;

                    co_write16p(co_buf_tail(p_buf), co_htobs(ntf_cfg));
                    co_buf_tail_reserve(p_buf, 2);
                } break;


                case CGMS_IDX_SPEC_OPS_CTRL_PT_CCC:
                {
                    uint16_t ind_cfg = GETB(p_cgms_env->prfl_state[conidx], CGMS_IND_SOPS_ENABLED)
                                     ? PRF_CLI_START_IND : PRF_CLI_STOP_NTFIND;

                    co_write16p(co_buf_tail(p_buf), co_htobs(ind_cfg));
                    co_buf_tail_reserve(p_buf, 2);
                } break;

                case CGMS_IDX_RACP_CCC:
                {
                    uint16_t ind_cfg = GETB(p_cgms_env->prfl_state[conidx], CGMS_IND_RACP_ENABLED)
                                     ? PRF_CLI_START_IND : PRF_CLI_STOP_NTFIND;

                    co_write16p(co_buf_tail(p_buf), co_htobs(ind_cfg));
                    co_buf_tail_reserve(p_buf, 2);
                } break;

                case CGMS_IDX_FEAT_VAL:
                {
                    // e2e crc to protect the fields
                    // predefined value when crc is not supported
                    // this field exist in all the cases
                    uint16_t crc = 0xFFFF;;

                    co_write24p(co_buf_tail(p_buf), co_htob24(p_cgms_env->features));
                    co_buf_tail_reserve(p_buf, 3);
                    co_buf_tail(p_buf)[0] = ((p_cgms_env->sample_location) << 4) | p_cgms_env->type_sample;
                    co_buf_tail_reserve(p_buf, 1);

                    if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
                    {
                        crc = prf_e2e_crc(p_buf);
                    }

                    co_write16p(co_buf_tail(p_buf), crc);
                    co_buf_tail_reserve(p_buf, 2);
                } break;

                default:
                {
                    status = ATT_ERR_REQUEST_NOT_SUPPORTED;
                } break;
            }

            att_val_len = co_buf_data_len(p_buf);
        }
        else
        {
            status = ATT_ERR_INSUFF_RESOURCE;
        }
    }

    // Immediately send confirm
    if(send_cfm)
    {
        gatt_srv_att_read_get_cfm(conidx, user_lid, token, status, att_val_len, p_buf);
        if(p_buf != NULL)
        {
            co_buf_release(p_buf);
        }
    }
}


/**
 ****************************************************************************************
 * @brief This function is called during a write procedure to modify attribute handle.
 *
 *        @see gatt_srv_att_val_set_cfm shall be called to accept or reject attribute
 *        update.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] token         Procedure token that must be returned in confirmation function
 * @param[in] hdl           Attribute handle
 * @param[in] offset        Value offset
 * @param[in] p_data        Pointer to buffer that contains data to write starting from offset
 ****************************************************************************************
 */
__STATIC void cgms_cb_att_val_set(uint8_t conidx, uint8_t user_lid, uint16_t token, uint16_t hdl, uint16_t offset,
                        co_buf_t* p_data)
{
    cgms_env_t *p_cgms_env = PRF_ENV_GET(CGMS, cgms);
    uint16_t  status      = PRF_APP_ERROR;

    if(p_cgms_env != NULL)
    {
        const cgms_cb_t* p_cb  = (const cgms_cb_t*) p_cgms_env->prf_env.p_cb;
        uint8_t  cfg_upd_flag  = 0;
        uint16_t cfg_en_val = 0;
        uint16_t cfg_id = 0;

        switch (hdl - p_cgms_env->start_hdl)
        {
            case CGMS_IDX_MEAS_CCC:
            {
                cfg_upd_flag = CGMS_NTF_MEAS_ENABLED_BIT;
                cfg_en_val   = PRF_CLI_START_NTF;
                cfg_id       = CGMS_CHAR_ID_MEAS_CCC;
            } break;

            case CGMS_IDX_SPEC_OPS_CTRL_PT_CCC:
            {
                cfg_upd_flag = CGMS_IND_SOPS_ENABLED_BIT;
                cfg_en_val   = PRF_CLI_START_IND;
                cfg_id       = CGMS_CHAR_ID_OPS_CTRL_PT_CCC;
            } break;

            case CGMS_IDX_RACP_CCC:
            {
                cfg_upd_flag = CGMS_IND_RACP_ENABLED_BIT;
                cfg_en_val   = PRF_CLI_START_IND;
                cfg_id       = CGMS_CHAR_ID_RACP_CCC;
            } break;

             case CGMS_IDX_SESS_ST_TIME_VAL:
            {
                    cgm_sess_start_time_t sess_start_time;

                    // Check CRC if enabled
                    if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
                    {
                        if (co_buf_data_len(p_data) < CGMP_SESS_ST_TIME_SIZE_MAX)
                        {
                            status = CGM_ERROR_MISSING_CRC;
                            break;
                        }
                        else
                        {
                            uint16_t comp_crc;
                            uint16_t rx_crc;
                            co_buf_tail_release(p_data, CGMP_CRC_LEN);

                            // retrieve received CRC
                            rx_crc = co_read16p(co_buf_tail(p_data));
                            // compute CRC
                            comp_crc = prf_e2e_crc(p_data);

                            // check crc
                            if (rx_crc != comp_crc)
                            {
                                status = CGM_ERROR_INVALID_CRC;
                                break;
                            }
                        }
                    }

                    prf_unpack_date_time(p_data, &(sess_start_time.date_time));
                    sess_start_time.time_zone = (int8_t)co_buf_data(p_data)[0];
                    co_buf_head_release(p_data, 1);
                    sess_start_time.dst_offset = co_btohs(co_read16p(co_buf_data(p_data)));
                    co_buf_head_release(p_data, 2);

                    // check time zone value range
                    if (!(   (sess_start_time.time_zone == CGM_TIME_ZONE_UNKNOWN)
                          || (   (sess_start_time.time_zone >= CGM_TIME_ZONE_MIN)
                              && (sess_start_time.time_zone <= CGM_TIME_ZONE_MAX))))
                    {
                        // incorrect request
                        status = PRF_OUT_OF_RANGE;
                        break;
                    }

                    // check validity of DST offset
                    if (!(   (sess_start_time.dst_offset == CGM_DST_OFFSET_STANDARD_TIME)
                          || (sess_start_time.dst_offset == CGM_DST_OFFSET_HALF_AN_HOUR_DAYLIGHT_TIME)
                          || (sess_start_time.dst_offset == CGM_DST_OFFSET_DAYLIGHT_TIME)
                          || (sess_start_time.dst_offset == CGM_DST_OFFSET_DOUBLE_DAYLIGHT_TIME)
                          || (sess_start_time.dst_offset == CGM_DST_OFFSET_UNKNOWN_DAYLIGHT_TIME)))
                    {
                        // incorrect request
                        status = PRF_OUT_OF_RANGE;
                        break;
                    }

                    p_cb->cb_sess_start_time_upd(conidx, &sess_start_time);
                    status = GAP_ERR_NO_ERROR;
                } break;

            case CGMS_IDX_RACP_VAL:
            {
                // Check if sending of indications has been enabled
                if (!GETB(p_cgms_env->prfl_state[conidx], CGMS_IND_RACP_ENABLED))
                {
                    // CPP improperly configured
                    status = PRF_CCCD_IMPR_CONFIGURED;
                }
                else
                {
                    // Unpack Control Point parameters
                    status = cgms_unpack_racp_req(p_cgms_env, conidx, p_data);
                }
            } break;

            case CGMS_IDX_SPEC_OPS_CTRL_PT_VAL:
            {
                // Check if sending of indications has been enabled
                if (!GETB(p_cgms_env->prfl_state[conidx], CGMS_IND_SOPS_ENABLED))
                {
                    // CPP improperly configured
                    status = PRF_CCCD_IMPR_CONFIGURED;
                }
                else
                {
                    // Unpack Ops Control Point parameters
                    status = cgms_unpack_opscp_req(p_cgms_env, conidx, p_data);
                }
            } break;

            default: { status = ATT_ERR_REQUEST_NOT_SUPPORTED; } break;
        }

        if(cfg_upd_flag != 0)
        {
            uint16_t cfg = co_btohs(co_read16p(co_buf_data(p_data)));

            // parameter check
            if(   (co_buf_data_len(p_data) == sizeof(uint16_t))
               && ((cfg == PRF_CLI_STOP_NTFIND) || (cfg == cfg_en_val)))
            {
                if(cfg == PRF_CLI_STOP_NTFIND)
                {
                    p_cgms_env->prfl_state[conidx] &= ~cfg_upd_flag;
                }
                else
                {
                    p_cgms_env->prfl_state[conidx] |= cfg_upd_flag;
                }

                // inform application about update
                p_cb->cb_bond_data_upd(conidx, cfg_id, cfg);
                status = GAP_ERR_NO_ERROR;
            }
            else
            {
                status = PRF_CCCD_IMPR_CONFIGURED;
            }
        }
    }

    gatt_srv_att_val_set_cfm(conidx, user_lid, token, status);
}

/**
 ****************************************************************************************
 * @brief This function is called when GATT server user has initiated event send to peer
 *        device or if an error occurs.
 *
 * @param[in] conidx        Connection index
 * @param[in] user_lid      GATT user local identifier
 * @param[in] dummy         Dummy parameter provided by upper layer for command execution
 * @param[in] status        Status of the procedure (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void cgms_cb_event_sent(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    // Consider job done
    cgms_env_t *p_cgms_env = PRF_ENV_GET(CGMS, cgms);
    if(p_cgms_env != NULL)
    {
        const cgms_cb_t* p_cb  = (const cgms_cb_t*) p_cgms_env->prf_env.p_cb;
        p_cgms_env->op_ongoing = false;

        switch(dummy)
        {
            case CGMS_MEAS_CMD_OP_CODE:
            {
                SETB(p_cgms_env->prfl_state[conidx], CGMS_MEAS_SEND_IN_PROG, false);
                p_cb->cb_meas_send_cmp(conidx, status);
            } break;
            case CGMS_RACP_CMD_OP_CODE:
            {
                // Inform application that control point response has been sent
                if (p_cgms_env->racp_op_code != CGMP_OPCODE_RSP_CODE)
                {
                    p_cb->cb_racp_rsp_send_cmp(conidx, status);
                }

                p_cgms_env->racp_op_code = CGMP_OPCODE_RESERVED;
            } break;
            case CGMS_OPS_CTRL_PT_OP_CODE:
            {
                // Inform application that control point response has been sent
                if (p_cgms_env->opscp_op_code != CGMP_OPS_CODE_RSP_CODE)
                {
                    p_cb->cb_ops_ctrl_pt_rsp_send_cmp(conidx, status);
                }

                p_cgms_env->opscp_op_code = CGMP_OPS_CODE_RESERVED;
            } break;
            default: { /* Nothing to do */ } break;
        }

        // continue operation execution
        cgms_exe_operation(p_cgms_env);
    }
}

/// Service callback hander
__STATIC const gatt_srv_cb_t cgms_cb =
{
        .cb_event_sent    = cgms_cb_event_sent,
        .cb_att_read_get  = cgms_cb_att_read_get,
        .cb_att_event_get = NULL,
        .cb_att_info_get  = NULL,
        .cb_att_val_set   = cgms_cb_att_val_set,
};

/*
 * PROFILE NATIVE HANDLERS
 ****************************************************************************************
 */

uint16_t cgms_enable(uint8_t conidx, uint16_t ntf_ind_cfg)
{
    cgms_env_t* p_cgms_env = PRF_ENV_GET(CGMS, cgms);
    uint16_t status = PRF_ERR_REQ_DISALLOWED;

    if(p_cgms_env != NULL)
    {
        // check state of the task
        if (gapc_get_conhdl(conidx) != GAP_INVALID_CONHDL)
        {
            if(!GETB(p_cgms_env->prfl_state[conidx], CGMS_BOND_DATA_PRESENT))
            {
                p_cgms_env->prfl_state[conidx] = ntf_ind_cfg;
                SETB(p_cgms_env->prfl_state[conidx], CGMS_BOND_DATA_PRESENT, true);
            }

            status = GAP_ERR_NO_ERROR;
        }
    }

    return (status);
}

uint16_t cgms_meas_send(uint8_t conidx, const cgm_meas_value_t* p_meas)
{
    cgms_env_t* p_cgms_env = PRF_ENV_GET(CGMS, cgms);
    uint16_t status = PRF_ERR_REQ_DISALLOWED;

    if(p_meas == NULL)
    {
        status = GAP_ERR_INVALID_PARAM;
    }
    else if((p_cgms_env != NULL) && (gapc_get_conhdl(conidx) != GAP_INVALID_CONHDL))
    {
        // Cannot send another measurement in parallel
        if(!GETB(p_cgms_env->prfl_state[conidx], CGMS_MEAS_SEND_IN_PROG))
        {
            co_buf_t* p_buf_meas;
            cgms_buf_meta_t* p_buf_meta;

            // check if notifications enabled
            if (!GETB(p_cgms_env->prfl_state[conidx], CGMS_NTF_MEAS_ENABLED))
            {
                // Not allowed to send measurement if Notifications not enabled.
                status = (PRF_ERR_NTF_DISABLED);
            }
            else if(co_buf_alloc(&p_buf_meas, GATT_BUFFER_HEADER_LEN, 0, CGM_MEAS_CMD_MAX_LENGTH + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
            {
                p_buf_meta = (cgms_buf_meta_t*) co_buf_metadata(p_buf_meas);
                p_buf_meta->operation = CGMS_MEAS_CMD_OP_CODE;
                p_buf_meta->conidx    = conidx;
                p_buf_meta->evt_type  = GATT_NOTIFY;
                p_buf_meta->hdl       = p_cgms_env->start_hdl + CGMS_IDX_MEAS_VAL;

                // pack measurement
                cgms_pack_meas(p_cgms_env, p_buf_meas, p_meas);
                status = GAP_ERR_NO_ERROR;
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }

            if(status == GAP_ERR_NO_ERROR)
            {
                SETB(p_cgms_env->prfl_state[conidx], CGMS_MEAS_SEND_IN_PROG, true);

                // put event(s) on wait queue
                co_list_push_back(&(p_cgms_env->wait_queue), &(p_buf_meas->hdr));
                // execute operation
                cgms_exe_operation(p_cgms_env);
            }
        }
    }

    return (status);
}

uint16_t cgms_rd_status_cfm(uint8_t conidx, uint32_t token, uint16_t status, const cgm_status_t* p_status_val)
{
    cgms_env_t* p_cgms_env = PRF_ENV_GET(CGMS, cgms);

    if(   (conidx != GETF(token, CGMS_TOKEN_CONIDX)) || (GETF(token, CGMS_TOKEN_VAL_ID) != CGMS_IDX_STATUS_VAL)
       || (p_status_val == NULL))
    {
       status = GAP_ERR_INVALID_PARAM;
    }
    else if(p_cgms_env != NULL)
    {
        do
        {
            co_buf_t* p_buf = NULL;
            uint16_t  data_len = 0;

            if(status == GAP_ERR_NO_ERROR)
            {
                if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, L2CAP_LE_MTU_MIN + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
                {
                    co_write16p(co_buf_tail(p_buf), co_htobs(p_status_val->time_offset));
                    co_buf_tail_reserve(p_buf, 2);
                    co_buf_tail(p_buf)[0] = p_status_val->warning;
                    co_buf_tail_reserve(p_buf, 1);
                    co_buf_tail(p_buf)[0] = p_status_val->cal_temp;
                    co_buf_tail_reserve(p_buf, 1);
                    co_buf_tail(p_buf)[0] = p_status_val->annunc_status;
                    co_buf_tail_reserve(p_buf, 1);

                    // E2E-CRC
                    if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
                    {
                        uint16_t crc = prf_e2e_crc(p_buf);

                        co_write16p(co_buf_tail(p_buf), crc);
                        co_buf_tail_reserve(p_buf, 2);
                    }

                    data_len = co_buf_data_len(p_buf);
                }
                else
                {
                    status = ATT_ERR_INSUFF_RESOURCE;
                }
            }

            // Return buffer that contains report data requested by peer device
            status = gatt_srv_att_read_get_cfm(conidx, p_cgms_env->user_lid, GETF(token, CGMS_TOKEN_GATT_TOKEN),
                                               status, data_len, p_buf);
            if(p_buf != NULL)
            {
                co_buf_release(p_buf);
            }

        } while(0);
    }
    else
    {
        status = PRF_ERR_REQ_DISALLOWED;
    }

    return (status);
}
uint16_t cgms_rd_sess_start_time_cfm(uint8_t conidx, uint32_t token, uint16_t status,
                                     const cgm_sess_start_time_t* p_sess_start_time)
{
    cgms_env_t* p_cgms_env = PRF_ENV_GET(CGMS, cgms);

    if(   (conidx != GETF(token, CGMS_TOKEN_CONIDX)) || (GETF(token, CGMS_TOKEN_VAL_ID) != CGMS_IDX_SESS_ST_TIME_VAL)
       || (p_sess_start_time == NULL))
    {
       status = GAP_ERR_INVALID_PARAM;
    }
    else if(p_cgms_env != NULL)
    {
        do
        {
            co_buf_t* p_buf = NULL;
            uint16_t  data_len = 0;

            if(status == GAP_ERR_NO_ERROR)
            {
                if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, L2CAP_LE_MTU_MIN + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
                {
                    prf_pack_date_time(p_buf, &(p_sess_start_time->date_time));
                    co_buf_tail(p_buf)[0] = p_sess_start_time->time_zone;
                    co_buf_tail_reserve(p_buf, 1);
                    co_buf_tail(p_buf)[0] = p_sess_start_time->dst_offset;
                    co_buf_tail_reserve(p_buf, 1);

                    // E2E-CRC
                    if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
                    {
                        uint16_t crc = prf_e2e_crc(p_buf);

                        co_write16p(co_buf_tail(p_buf), crc);
                        co_buf_tail_reserve(p_buf, 2);
                    }

                    data_len = co_buf_data_len(p_buf);
                }
                else
                {
                    status = ATT_ERR_INSUFF_RESOURCE;
                }
            }

            // Return buffer that contains report data requested by peer device
            status = gatt_srv_att_read_get_cfm(conidx, p_cgms_env->user_lid, GETF(token, CGMS_TOKEN_GATT_TOKEN),
                                               status, data_len, p_buf);
            if(p_buf != NULL)
            {
                co_buf_release(p_buf);
            }

        } while(0);
    }
    else
    {
        status = PRF_ERR_REQ_DISALLOWED;
    }

    return (status);


}

uint16_t cgms_rd_sess_run_time_cfm(uint8_t conidx, uint32_t token, uint16_t status, uint16_t sess_run_time)
{
    cgms_env_t* p_cgms_env = PRF_ENV_GET(CGMS, cgms);

    if((conidx != GETF(token, CGMS_TOKEN_CONIDX)) || (GETF(token, CGMS_TOKEN_VAL_ID) != CGMS_IDX_SESS_RUN_TIME_VAL))
    {
       status = GAP_ERR_INVALID_PARAM;
    }
    else if(p_cgms_env != NULL)
    {
        do
        {
            co_buf_t* p_buf = NULL;
            uint16_t  data_len = 0;

            if(status == GAP_ERR_NO_ERROR)
            {
                if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, L2CAP_LE_MTU_MIN + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
                {
                    co_write16p(co_buf_tail(p_buf), co_htobs(sess_run_time));
                    co_buf_tail_reserve(p_buf, 2);

                    // E2E-CRC
                    if (GETB(p_cgms_env->features, CGM_FEAT_E2E_CRC_SUP))
                    {
                        uint16_t crc = prf_e2e_crc(p_buf);

                        co_write16p(co_buf_tail(p_buf), crc);
                        co_buf_tail_reserve(p_buf, 2);
                    }

                    data_len = co_buf_data_len(p_buf);
                }
                else
                {
                    status = ATT_ERR_INSUFF_RESOURCE;
                }
            }

            // Return buffer that contains report data requested by peer device
            status = gatt_srv_att_read_get_cfm(conidx, p_cgms_env->user_lid, GETF(token, CGMS_TOKEN_GATT_TOKEN),
                                               status, data_len, p_buf);
            if(p_buf != NULL)
            {
                co_buf_release(p_buf);
            }

        } while(0);
    }
    else
    {
        status = PRF_ERR_REQ_DISALLOWED;
    }

    return (status);
}

uint16_t cgms_racp_rsp_send(uint8_t conidx, uint8_t op_code, uint8_t racp_status, uint16_t num_of_record)
{
    cgms_env_t* p_cgms_env = PRF_ENV_GET(CGMS, cgms);
    uint16_t status = PRF_ERR_REQ_DISALLOWED;

    if(p_cgms_env != NULL)
    {
        do
        {
            co_buf_t* p_buf = NULL;

            // check if op code valid
            if ((op_code < CGMP_OPCODE_REP_STRD_RECS) || (op_code > CGMP_OPCODE_REP_NUM_OF_STRD_RECS))
            {
                // Wrong op code
                status = PRF_ERR_INVALID_PARAM;
                break;
            }
            // check if RACP on going
            else if ((op_code != CGMP_OPCODE_ABORT_OP) && (p_cgms_env->racp_op_code != op_code))
            {
                // Cannot send response since no RACP on going
                break;
            }

            // Check the current operation
            if (p_cgms_env->racp_op_code == CGMP_OPCODE_RESERVED)
            {
                // The confirmation has been sent without request indication, ignore
                break;
            }

            // Check if sending of indications has been enabled
            if (!GETB(p_cgms_env->prfl_state[conidx], CGMS_IND_RACP_ENABLED))
            {
                // mark operation done
                p_cgms_env->racp_op_code = CGMP_OPCODE_RESERVED;
                // CPP improperly configured
                status = PRF_ERR_IND_DISABLED;
                break;
            }

            if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, CGM_RACP_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
            {
                cgms_buf_meta_t* p_buf_meta = (cgms_buf_meta_t*) co_buf_metadata(p_buf);
                p_buf_meta->operation = CGMS_RACP_CMD_OP_CODE;
                p_buf_meta->conidx    = conidx;
                p_buf_meta->hdl       = p_cgms_env->start_hdl + CGMS_IDX_RACP_VAL;
                p_buf_meta->evt_type  = GATT_INDICATE;

                // Pack structure
                cgms_pack_racp_rsp(p_cgms_env, conidx, p_buf, op_code, racp_status, num_of_record);
                // put event on wait queue
                co_list_push_back(&(p_cgms_env->wait_queue), &(p_buf->hdr));
                // execute operation
                cgms_exe_operation(p_cgms_env);
                status = GAP_ERR_NO_ERROR;
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }

        } while(0);
    }

    return (status);
}


uint16_t cgms_ops_ctrl_pt_rsp_send(uint8_t conidx, uint8_t op_code, uint8_t ops_status, const union cgm_ops_operand* p_operand)
{
    cgms_env_t* p_cgms_env = PRF_ENV_GET(CGMS, cgms);
    uint16_t status = PRF_ERR_REQ_DISALLOWED;

    if(p_cgms_env != NULL)
    {
        do
        {
            co_buf_t* p_buf = NULL;

            // check if Operation on going
            if ((p_cgms_env->opscp_op_code != op_code))
            {
                // Cannot send response since no RACP on going
                break;
            }

            // Check the current operation
            if (p_cgms_env->opscp_op_code == CGMP_OPS_CODE_RESERVED)
            {
                // The confirmation has been sent without request indication, ignore
                break;
            }

            // Check if sending of indications has been enabled
            if (!GETB(p_cgms_env->prfl_state[conidx], CGMS_IND_SOPS_ENABLED))
            {
                // mark operation done
                p_cgms_env->opscp_op_code = CGMP_OPS_CODE_RESERVED;
                // CPP improperly configured
                status = PRF_ERR_IND_DISABLED;
                break;
            }

            if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, CGM_OPS_CTRL_PT_SIZE_MAX + GATT_BUFFER_TAIL_LEN) == CO_BUF_ERR_NO_ERROR)
            {
                cgms_buf_meta_t* p_buf_meta = (cgms_buf_meta_t*) co_buf_metadata(p_buf);
                p_buf_meta->operation = CGMS_OPS_CTRL_PT_OP_CODE;
                p_buf_meta->conidx    = conidx;
                p_buf_meta->hdl       = p_cgms_env->start_hdl + CGMS_IDX_SPEC_OPS_CTRL_PT_VAL;
                p_buf_meta->evt_type  = GATT_INDICATE;

                // Pack structure
                cgms_pack_opscp_rsp(p_cgms_env, conidx, p_buf, op_code, ops_status, p_operand);
                // put event on wait queue
                co_list_push_back(&(p_cgms_env->wait_queue), &(p_buf->hdr));
                // execute operation
                cgms_exe_operation(p_cgms_env);
                status = GAP_ERR_NO_ERROR;
            }
            else
            {
                status = GAP_ERR_INSUFF_RESOURCES;
            }

        } while(0);
    }

    return (status);
}

#if (BLE_HL_MSG_API)
/*
 * PROFILE MSG HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Send a CGMS_CMP_EVT message to the application.
 * @param[in] conidx    Connection index
 * @param[in] operation Completed operation (@see enum cgms_op_codes)
 * @param[in] status    Status of the operation
 ****************************************************************************************
 */
__STATIC void cgms_send_cmp_evt(uint8_t conidx, uint8_t operation, uint16_t status)
{
    struct cgms_cmp_evt *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_CMP_EVT, PRF_DST_TASK(CGMS), PRF_SRC_TASK(CGMS), cgms_cmp_evt);

    if(p_evt != NULL)
    {
        p_evt->conidx     = conidx;
        p_evt->operation  = operation;
        p_evt->status     = status;
        ke_msg_send(p_evt);
    }
}


/**
 ****************************************************************************************
 * @brief Handles reception of the @ref CGMS_ENABLE_REQ message.
 * @param[in] msgid Id of the message received
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance
 * @param[in] src_id ID of the sending task instance.
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int cgms_enable_req_handler(ke_msg_id_t const msgid, struct cgms_enable_req *p_param,
                                     ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    struct cgms_enable_rsp *p_cmp_evt;
    uint16_t status = cgms_enable(p_param->conidx, p_param->prfl_ntf_ind_cfg);

    // send completed information to APP task that contains error status
    p_cmp_evt = KE_MSG_ALLOC(CGMS_ENABLE_RSP, src_id, dest_id, cgms_enable_rsp);

    if(p_cmp_evt)
    {
        p_cmp_evt->conidx     = p_param->conidx;
        p_cmp_evt->status     = status;
        ke_msg_send(p_cmp_evt);
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMS_MEAS_VALUE_CMD message.
 * Send MEASUREMENT INDICATION/NOTIFICATION to the connected peer case if CCC enabled
 *
 * @param[in] msgid Id of the message received.
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance.
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int cgms_meas_value_cmd_handler(ke_msg_id_t const msgid, struct cgms_meas_value_cmd *p_param,
                                         ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
     uint16_t status;

     if(p_param->operation != CGMS_MEAS_CMD_OP_CODE)
     {
         status = PRF_ERR_INVALID_PARAM;
     }
     else
     {
         status = cgms_meas_send(p_param->conidx, &(p_param->meas));
     }

    if(status != GAP_ERR_NO_ERROR)
    {
        cgms_send_cmp_evt(p_param->conidx, p_param->operation, status);
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMS_RACP_RSP_SEND_CMD message.
 * Send MEASUREMENT INDICATION to the connected peer case if CCC enabled
 *
 * @param[in] msgid Id of the message received.
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance.
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int cgms_racp_rsp_send_cmd_handler(ke_msg_id_t const msgid, struct cgms_racp_rsp_send_cmd *p_param,
                                            ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
     uint16_t status;

     if(p_param->operation != CGMS_RACP_CMD_OP_CODE)
     {
         status = PRF_ERR_INVALID_PARAM;
     }
     else
     {
         status = cgms_racp_rsp_send(p_param->conidx, p_param->req_opcode, p_param->rsp_code, p_param->records_num);
     }

    if(status != GAP_ERR_NO_ERROR)
    {
        cgms_send_cmp_evt(p_param->conidx, p_param->operation, status);
    }

    return (KE_MSG_CONSUMED);
}

/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMS_OPS_CP_RSP_SEND_CMD message.
 * Confirmation from OPS Control Point
 *
 * @param[in] msgid Id of the message received
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int cgms_ops_cp_rsp_send_cmd_handler(ke_msg_id_t const msgid,  struct cgms_ops_cp_rsp_send_cmd *p_param,
                                             ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
     uint16_t status;

     if(p_param->operation != CGMS_OPS_CTRL_PT_OP_CODE)
     {
         status = PRF_ERR_INVALID_PARAM;
     }
     else
     {
         status = cgms_ops_ctrl_pt_rsp_send(p_param->conidx, p_param->req_opcode, p_param->rsp_code, &(p_param->operand));
     }

    if(status != GAP_ERR_NO_ERROR)
    {
        cgms_send_cmp_evt(p_param->conidx, p_param->operation, status);
    }

    return (KE_MSG_CONSUMED);
}


/**
 ****************************************************************************************
 * @brief Handles reception of the @see CGMS_RD_CHAR_CFM message.
 * Read confirmation from the app with CGM Status, CGM Session Start Time, CGM Session Run Time
 *
 * @param[in] msgid Id of the message received
 * @param[in] p_param Pointer to the parameters of the message.
 * @param[in] dest_id ID of the receiving task instance
 * @param[in] src_id ID of the sending task instance.
 *
 * @return If the message was consumed or not.
 ****************************************************************************************
 */
__STATIC int cgms_rd_char_cfm_handler(ke_msg_id_t const msgid, struct cgms_rd_char_cfm *p_param,
                                      ke_task_id_t const dest_id, ke_task_id_t const src_id)
{
    uint8_t conidx = p_param->conidx;
    uint16_t status = p_param->status;
    uint32_t token = p_param->token;

    switch(p_param->char_type)
    {
        case CGMS_CHAR_ID_STATUS_VAL:             { cgms_rd_status_cfm(conidx, token, status, &(p_param->value.status_val));               } break;
        case CGMS_CHAR_ID_SESSION_START_TIME_VAL: { cgms_rd_sess_start_time_cfm(conidx, token, status, &(p_param->value.sess_start_time)); } break;
        case CGMS_CHAR_ID_SESSION_RUN_TIME_VAL:   { cgms_rd_sess_run_time_cfm(conidx, token, status, p_param->value.sess_run_time);        } break;
        default:                                  { /* Nothing to do */                                                                    } break;
    }

    return (KE_MSG_CONSUMED);
}

/// Default State handlers definition
KE_MSG_HANDLER_TAB(cgms)
{
    // Note: all messages must be sorted in ID ascending order

    { CGMS_ENABLE_REQ,            (ke_msg_func_t) cgms_enable_req_handler            },
    { CGMS_MEAS_VALUE_CMD,        (ke_msg_func_t) cgms_meas_value_cmd_handler        },
    { CGMS_RD_CHAR_CFM,           (ke_msg_func_t) cgms_rd_char_cfm_handler           },
    { CGMS_RACP_RSP_SEND_CMD,     (ke_msg_func_t) cgms_racp_rsp_send_cmd_handler     },
    { CGMS_OPS_CP_RSP_SEND_CMD,   (ke_msg_func_t) cgms_ops_cp_rsp_send_cmd_handler   },
};




/**
 ****************************************************************************************
 * @brief Completion of continuous glucose measurement transmission
 *
 * @param[in] conidx        Connection index
 * @param[in] status Status of the procedure execution (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void cgms_cb_meas_send_cmp(uint8_t conidx, uint16_t status)
{
    cgms_send_cmp_evt(conidx, CGMS_MEAS_CMD_OP_CODE, status);
}


/**
 ****************************************************************************************
 * @brief Inform that bond data updated for the connection.
 *
 * @param[in] conidx        Connection index
 * @param[in] char_type     Characteristic type @see enum cgms_char_type
 * @param[in] ntf_ind_cfg   Char. Client Characteristic Configuration
 ****************************************************************************************
 */
__STATIC void cgms_cb_bond_data_upd(uint8_t conidx, uint8_t char_type, uint16_t ind_cfg)
{
    struct cgms_wr_char_ccc_ind *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_WR_CHAR_CCC_IND, PRF_DST_TASK(CGMS), PRF_SRC_TASK(CGMS), cgms_wr_char_ccc_ind);

    if(p_evt != NULL)
    {
        p_evt->conidx     = conidx;
        p_evt->char_type  = char_type;
        p_evt->ind_cfg    = ind_cfg;
        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Read CGM Status
 *
 * CGM Status must be returned by application using @see cgms_rd_status_cfm
 *
 * @param[in] conidx        Connection index
 * @param[in] token         Token information that must be returned in confirmation
 ****************************************************************************************
 */
__STATIC void cgms_cb_rd_status_req(uint8_t conidx, uint32_t token)
{
    struct cgms_rd_char_req_ind *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_RD_CHAR_REQ_IND, PRF_DST_TASK(CGMS), PRF_SRC_TASK(CGMS), cgms_rd_char_req_ind);

    if(p_evt != NULL)
    {
        p_evt->conidx     = conidx;
        p_evt->char_type  = CGMS_CHAR_ID_STATUS_VAL;
        p_evt->token      = token;
        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Read CGM Session Start Time
 *
 * CGM Status must be returned by application using @see cgms_rd_sess_start_time_cfm
 *
 * @param[in] conidx        Connection index
 * @param[in] token         Token information that must be returned in confirmation
 ****************************************************************************************
 */
__STATIC void cgms_cb_rd_sess_start_time_req(uint8_t conidx, uint32_t token)
{
    struct cgms_rd_char_req_ind *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_RD_CHAR_REQ_IND, PRF_DST_TASK(CGMS), PRF_SRC_TASK(CGMS), cgms_rd_char_req_ind);

    if(p_evt != NULL)
    {
        p_evt->conidx     = conidx;
        p_evt->char_type  = CGMS_CHAR_ID_SESSION_START_TIME_VAL;
        p_evt->token      = token;
        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Read CGM Session Run Time
 *
 * CGM Status must be returned by application using @see cgms_rd_sess_run_time_cfm
 *
 * @param[in] conidx        Connection index
 * @param[in] token         Token information that must be returned in confirmation
 ****************************************************************************************
 */
__STATIC void cgms_cb_rd_sess_run_time_req(uint8_t conidx, uint32_t token)
{
    struct cgms_rd_char_req_ind *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_RD_CHAR_REQ_IND, PRF_DST_TASK(CGMS), PRF_SRC_TASK(CGMS), cgms_rd_char_req_ind);

    if(p_evt != NULL)
    {
        p_evt->conidx     = conidx;
        p_evt->char_type  = CGMS_CHAR_ID_SESSION_RUN_TIME_VAL;
        p_evt->token      = token;
        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Receive update of CGM Session Start Time
 *
 * @param[in] conidx        Connection index
 * @param[in] token         Token information that must be returned in confirmation
 ****************************************************************************************
 */
__STATIC void cgms_cb_sess_start_time_upd(uint8_t conidx, const cgm_sess_start_time_t* p_sess_start_time)
{
    struct cgms_wr_sess_start_time_ind *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_WR_SESS_START_TIME_IND, PRF_DST_TASK(CGMS),
                         PRF_SRC_TASK(CGMS), cgms_wr_sess_start_time_ind);

    if(p_evt != NULL)
    {
        p_evt->conidx = conidx;
        memcpy(&(p_evt->sess_start_time), p_sess_start_time, sizeof(cgm_sess_start_time_t));
        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Command received on  the RACP control point
 *
 * @param[in] conidx          Connection index
 * @param[in] op_code         Control Point OpCode @see enum cgmp_racp_opcodes_id
 * @param[in] func_operator   Operator @see enum cgmp_racp_operator_id
 * @param[in] filter_type     Filter Type
 * @param[in] min_time_offset Min time filter parameter
 * @param[in] max_time_offset Max time filter parameter
 ****************************************************************************************
 */
__STATIC void cgms_cb_racp_req(uint8_t conidx, uint8_t op_code, uint8_t func_operator, uint8_t filter_type,
                               uint16_t min_time_offset, uint16_t max_time_offset)
{
    struct cgms_racp_req_recv_ind *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_RACP_REQ_RECV_IND, PRF_DST_TASK(CGMS), PRF_SRC_TASK(CGMS), cgms_racp_req_recv_ind);

    if(p_evt != NULL)
    {
        p_evt->conidx          = conidx;
        p_evt->req_opcode      = op_code;
        p_evt->operator        = func_operator;
        p_evt->filter_type     = filter_type;
        p_evt->min_time_offset = min_time_offset;
        p_evt->max_time_offset = max_time_offset;
        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Completion of RACP command response transmission
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void cgms_cb_racp_rsp_send_cmp(uint8_t conidx, uint16_t status)
{
    cgms_send_cmp_evt(conidx, CGMS_RACP_CMD_OP_CODE, status);
}

/**
 ****************************************************************************************
 * @brief Command received on  the RACP control point
 *
 * @param[in] conidx          Connection index
 * @param[in] opcode          Control Point OpCode @see enum cgmp_spec_ops_opcodes_id
 * @param[in] p_operand       Pointer to operand enum specific to opcode
 ****************************************************************************************
 */
__STATIC void cgms_cb_ops_ctrl_pt_req(uint8_t conidx, uint8_t op_code, const union cgm_ops_operand* p_operand)
{
    struct cgms_ops_cp_req_recv_ind *p_evt;

    // Send the message
    p_evt = KE_MSG_ALLOC(CGMS_OPS_CP_REQ_RECV_IND, PRF_DST_TASK(CGMS), PRF_SRC_TASK(CGMS), cgms_ops_cp_req_recv_ind);

    if(p_evt != NULL)
    {
        p_evt->conidx           = conidx;
        p_evt->req_opcode       = op_code;
        memcpy(&(p_evt->operand), p_operand, sizeof(union cgm_ops_operand));
        ke_msg_send(p_evt);
    }
}

/**
 ****************************************************************************************
 * @brief Completion of OPS Control Point command response transmission
 *
 * @param[in] conidx        Connection index
 * @param[in] status        Status of the procedure execution (@see enum hl_err)
 ****************************************************************************************
 */
__STATIC void cgms_cb_ops_ctrl_pt_rsp_send_cmp(uint8_t conidx, uint16_t status)
{
    cgms_send_cmp_evt(conidx, CGMS_OPS_CTRL_PT_OP_CODE, status);
}



/// Default Message handle
__STATIC const cgms_cb_t cgms_msg_cb =
{
    .cb_meas_send_cmp             = cgms_cb_meas_send_cmp,
    .cb_bond_data_upd             = cgms_cb_bond_data_upd,
    .cb_rd_status_req             = cgms_cb_rd_status_req,
    .cb_rd_sess_start_time_req    = cgms_cb_rd_sess_start_time_req,
    .cb_rd_sess_run_time_req      = cgms_cb_rd_sess_run_time_req,
    .cb_sess_start_time_upd       = cgms_cb_sess_start_time_upd,
    .cb_racp_req                  = cgms_cb_racp_req,
    .cb_racp_rsp_send_cmp         = cgms_cb_racp_rsp_send_cmp,
    .cb_ops_ctrl_pt_req           = cgms_cb_ops_ctrl_pt_req,
    .cb_ops_ctrl_pt_rsp_send_cmp  = cgms_cb_ops_ctrl_pt_rsp_send_cmp,
};
#endif // (BLE_HL_MSG_API)

/*
 * PROFILE DEFAULT HANDLERS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Initialization of the CGMS module.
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
__STATIC uint16_t cgms_init(prf_data_t *p_env, uint16_t *p_start_hdl, uint8_t sec_lvl, uint8_t user_prio,
                          struct cgms_db_cfg *p_params, const cgms_cb_t* p_cb)
{
    //------------------ create the attribute database for the profile -------------------

    // DB Creation Status
    uint16_t status = GAP_ERR_NO_ERROR;
    uint8_t user_lid = GATT_INVALID_USER_LID;

    do
    {
        cgms_env_t* p_cgms_env;

        #if (BLE_HL_MSG_API)
        if(p_cb == NULL)
        {
            p_cb = &(cgms_msg_cb);
        }
        #endif // (BLE_HL_MSG_API)

        if(   (p_params == NULL) || (p_start_hdl == NULL) || (p_cb == NULL) || (p_cb->cb_meas_send_cmp == NULL)
           || (p_cb->cb_bond_data_upd == NULL) || (p_cb->cb_rd_status_req == NULL)
           || (p_cb->cb_rd_sess_start_time_req == NULL) || (p_cb->cb_rd_sess_run_time_req == NULL)
           || (p_cb->cb_sess_start_time_upd == NULL) || (p_cb->cb_racp_req == NULL)
           || (p_cb->cb_racp_rsp_send_cmp == NULL) || (p_cb->cb_ops_ctrl_pt_req == NULL)
           || (p_cb->cb_ops_ctrl_pt_rsp_send_cmp == NULL))
        {
            status = GAP_ERR_INVALID_PARAM;
            break;
        }

        // register CGMS user
        status = gatt_user_srv_register(L2CAP_LE_MTU_MIN, user_prio, &cgms_cb, &user_lid);
        if(status != GAP_ERR_NO_ERROR) break;

        // Add GAP service
        status = gatt_db_svc16_add(user_lid, sec_lvl, GATT_SVC_CONTINUOUS_GLUCOSE_MONITORING, CGMS_IDX_NB,
                                  NULL, &(cgms_att_db[0]), CGMS_IDX_NB, p_start_hdl);
        if(status != GAP_ERR_NO_ERROR) break;

        //-------------------- allocate memory required for the profile  ---------------------
        p_cgms_env = (cgms_env_t *) ke_malloc(sizeof(cgms_env_t), KE_MEM_ATT_DB);

        if(p_cgms_env != NULL)
        {
            // allocate CGMS required environment variable
            p_env->p_env = (prf_hdr_t *) p_cgms_env;
            p_cgms_env->start_hdl          = *p_start_hdl;
            p_cgms_env->features           = p_params->cgm_feature;
            p_cgms_env->sample_location    = p_params->sample_location;
            p_cgms_env->type_sample        = p_params->type_sample;
            p_cgms_env->user_lid           = user_lid;
            p_cgms_env->op_ongoing         = false;
            p_cgms_env->in_exe_op          = false;
            p_cgms_env->racp_op_code       = CGMP_OPCODE_RESERVED;
            p_cgms_env->opscp_op_code      = CGMP_OPS_CODE_RESERVED;
            memset(p_cgms_env->prfl_state, 0, sizeof(p_cgms_env->prfl_state));
            co_list_init(&(p_cgms_env->wait_queue));

            // initialize profile environment variable
            p_cgms_env->prf_env.p_cb     = p_cb;
            #if (BLE_HL_MSG_API)
            p_env->desc.msg_handler_tab  = cgms_msg_handler_tab;
            p_env->desc.msg_cnt          = ARRAY_LEN(cgms_msg_handler_tab);
            #endif // (BLE_HL_MSG_API)
        }
        else
        {
            status = GAP_ERR_INSUFF_RESOURCES;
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
__STATIC uint16_t cgms_destroy(prf_data_t *p_env, uint8_t reason)
{
    uint16_t status = GAP_ERR_NO_ERROR;
    cgms_env_t *p_cgms_env = (cgms_env_t *) p_env->p_env;

    if(reason != PRF_DESTROY_RESET)
    {
        status = gatt_user_unregister(p_cgms_env->user_lid);
    }

    if(status == GAP_ERR_NO_ERROR)
    {
        if(reason != PRF_DESTROY_RESET)
        {
            // remove buffer in wait queue
            while(!co_list_is_empty(&p_cgms_env->wait_queue))
            {
                co_buf_t* p_buf = (co_buf_t*) co_list_pop_front(&p_cgms_env->wait_queue);
                co_buf_release(p_buf);
            }
        }

        // free profile environment variables
        p_env->p_env = NULL;
        ke_free(p_cgms_env);
    }

    return (status);
}

/**
 ****************************************************************************************
 * @brief @brief Handles Connection creation
 *
 * @param[in|out]    env          Collector or Service allocated environment data.
 * @param[in]        conidx       Connection index
 * @param[in]        p_con_param  Pointer to connection parameters information
 ****************************************************************************************
 */
__STATIC void cgms_con_create(prf_data_t *p_env, uint8_t conidx, const gap_con_param_t* p_con_param)
{
    cgms_env_t *p_cgms_env = (cgms_env_t *) p_env->p_env;
    p_cgms_env->prfl_state[conidx] = 0;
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
__STATIC void cgms_con_cleanup(prf_data_t *p_env, uint8_t conidx, uint16_t reason)
{
    cgms_env_t *p_cgms_env = (cgms_env_t *) p_env->p_env;
    p_cgms_env->prfl_state[conidx] = 0;
}

/// CGMS Task interface required by profile manager
const prf_task_cbs_t cgms_itf =
{
    .cb_init          = (prf_init_cb) cgms_init,
    .cb_destroy       = cgms_destroy,
    .cb_con_create    = cgms_con_create,
    .cb_con_cleanup   = cgms_con_cleanup,
    .cb_con_upd       = NULL,
};

/**
 ****************************************************************************************
 * @brief Retrieve service profile interface
 *
 * @return service profile interface
 ****************************************************************************************
 */
const prf_task_cbs_t *cgms_prf_itf_get(void)
{
    return &cgms_itf;
}

#endif //(BLE_CGM_SERVER)

/// @} CGMS
