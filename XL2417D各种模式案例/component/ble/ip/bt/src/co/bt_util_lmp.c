/**
 ****************************************************************************************
 *
 * @file bt_util_lmp.c
 *
 * @brief Link manager Protocol
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup BT_UTIL_LMP
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include <string.h>
#include "co_bt.h"
#include "co_math.h"         // common math definition
#include "co_utils.h"        // common utility definition
#include "bt_util_lmp.h"
#include "arch.h"


/*
 * DEFINES
 ****************************************************************************************
 */



/**
 * LMP information bit field
 *
 *   15   14   13   12   11   10    9    8    7   6     5    4    3    2    1    0
 * +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+-----+
 * |    |    |    |    |    |    |    |    |    |    |    |    |    |    |    |ESTAB|
 * +----+----+----+----+----+----+----+----+----+----+----+----+----+----+----+-----+
 */
enum lmp_info_fields
{
    /// LMP allowed at connection establishment
    LMP_ESTAB_POS             = 0,
    LMP_ESTAB_BIT             = 0x0001,
};


/*
 * STRUCTURE DEFINITION
 ****************************************************************************************
 */

/// LMP descriptor structure
struct lmp_desc_tag
{
    /// LMP opcode or extended opcode
    uint8_t code;

    /// LMP parameters length
    uint8_t length;

    /// Information bit field (@see enum lmp_info_fields)
    uint16_t info;

    /// Parameters format string
    void* fmt;
};

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// LMP packets descriptors
const struct lmp_desc_tag lmp_desc_tab[] =
{
    {LMP_NAME_REQ_OPCODE             , LMP_NAME_REQ_LEN             , 0x0001, "BB"       },
    {LMP_NAME_RES_OPCODE             , LMP_NAME_RES_LEN             , 0x0001, "BBB14B"   },
    {LMP_ACCEPTED_OPCODE             , LMP_ACCEPTED_LEN             , 0x0001, "BB"       },
    {LMP_NOT_ACCEPTED_OPCODE         , LMP_NOT_ACCEPTED_LEN         , 0x0001, "BBB"      },
    {LMP_CLK_OFF_REQ_OPCODE          , LMP_CLK_OFF_REQ_LEN          , 0x0001, "B"        },
    {LMP_CLK_OFF_RES_OPCODE          , LMP_CLK_OFF_RES_LEN          , 0x0001, "BH"       },
    {LMP_DETACH_OPCODE               , LMP_DETACH_LEN               , 0x0001, "BB"       },
    {LMP_INRAND_OPCODE               , LMP_INRAND_LEN               , 0x0001, "B16B"     },
    {LMP_COMBKEY_OPCODE              , LMP_COMBKEY_LEN              , 0x0001, "B16B"     },
    {LMP_UNITKEY_OPCODE              , LMP_UNITKEY_LEN              , 0x0001, "B16B"     },
    {LMP_AURAND_OPCODE               , LMP_AURAND_LEN               , 0x0001, "B16B"     },
    {LMP_SRES_OPCODE                 , LMP_SRES_LEN                 , 0x0001, "B4B"      },
    {LMP_TEMPRAND_OPCODE             , LMP_TEMPRAND_LEN             , 0x0001, "B16B"     },
    {LMP_TEMPKEY_OPCODE              , LMP_TEMPKEY_LEN              , 0x0001, "B16B"     },
    {LMP_ENC_MODE_REQ_OPCODE         , LMP_ENC_MODE_REQ_LEN         , 0x0001, "BB"       },
    {LMP_ENC_KEY_SIZE_REQ_OPCODE     , LMP_ENC_KEY_SIZE_REQ_LEN     , 0x0001, "BB"       },
    {LMP_START_ENC_REQ_OPCODE        , LMP_START_ENC_REQ_LEN        , 0x0001, "B16B"     },
    {LMP_STOP_ENC_REQ_OPCODE         , LMP_STOP_ENC_REQ_LEN         , 0x0001, "B"        },
    {LMP_SWITCH_REQ_OPCODE           , LMP_SWITCH_REQ_LEN           , 0x0001, "BL"       },
    {LMP_SNIFF_REQ_OPCODE            , LMP_SNIFF_REQ_LEN            , 0x0000, "BBHHHH"   },
    {LMP_UNSNIFF_REQ_OPCODE          , LMP_UNSNIFF_REQ_LEN          , 0x0000, "B"        },
    {LMP_INCR_PWR_REQ_OPCODE         , LMP_INCR_PWR_REQ_LEN         , 0x0001, "BB"       },
    {LMP_DECR_PWR_REQ_OPCODE         , LMP_DECR_PWR_REQ_LEN         , 0x0001, "BB"       },
    {LMP_MAX_PWR_OPCODE              , LMP_MAX_PWR_LEN              , 0x0001, "B"        },
    {LMP_MIN_PWR_OPCODE              , LMP_MIN_PWR_LEN              , 0x0001, "B"        },
    {LMP_AUTO_RATE_OPCODE            , LMP_AUTO_RATE_LEN            , 0x0000, "B"        },
    {LMP_PREF_RATE_OPCODE            , LMP_PREF_RATE_LEN            , 0x0000, "BB"       },
    {LMP_VER_REQ_OPCODE              , LMP_VER_REQ_LEN              , 0x0001, "BBHH"     },
    {LMP_VER_RES_OPCODE              , LMP_VER_RES_LEN              , 0x0001, "BBHH"     },
    {LMP_FEATS_REQ_OPCODE            , LMP_FEATS_REQ_LEN            , 0x0001, "B8B"      },
    {LMP_FEATS_RES_OPCODE            , LMP_FEATS_RES_LEN            , 0x0001, "B8B"      },
    {LMP_QOS_OPCODE                  , LMP_QOS_LEN                  , 0x0000, "BHB"      },
    {LMP_QOS_REQ_OPCODE              , LMP_QOS_REQ_LEN              , 0x0000, "BHB"      },
    {LMP_SCO_LINK_REQ_OPCODE         , LMP_SCO_LINK_REQ_LEN         , 0x0000, "BBBBBBB"  },
    {LMP_RMV_SCO_LINK_REQ_OPCODE     , LMP_RMV_SCO_LINK_REQ_LEN     , 0x0000, "BBB"      },
    {LMP_MAX_SLOT_OPCODE             , LMP_MAX_SLOT_LEN             , 0x0000, "BB"       },
    {LMP_MAX_SLOT_REQ_OPCODE         , LMP_MAX_SLOT_REQ_LEN         , 0x0000, "BB"       },
    {LMP_TIMING_ACCU_REQ_OPCODE      , LMP_TIMING_ACCU_REQ_LEN      , 0x0001, "B"        },
    {LMP_TIMING_ACCU_RES_OPCODE      , LMP_TIMING_ACCU_RES_LEN      , 0x0001, "BBB"      },
    {LMP_SETUP_CMP_OPCODE            , LMP_SETUP_CMP_LEN            , 0x0001, "B"        },
    {LMP_USE_SEMI_PERM_KEY_OPCODE    , LMP_USE_SEMI_PERM_KEY_LEN    , 0x0001, "B"        },
    {LMP_HOST_CON_REQ_OPCODE         , LMP_HOST_CON_REQ_LEN         , 0x0001, "B"        },
    {LMP_SLOT_OFF_OPCODE             , LMP_SLOT_OFF_LEN             , 0x0001, "BH6B"     },
    {LMP_PAGE_MODE_REQ_OPCODE        , LMP_PAGE_MODE_REQ_LEN        , 0x0001, "BBB"      },
    {LMP_PAGE_SCAN_MODE_REQ_OPCODE   , LMP_PAGE_SCAN_MODE_REQ_LEN   , 0x0001, "BBB"      },
    {LMP_SUPV_TO_OPCODE              , LMP_SUPV_TO_LEN              , 0x0001, "BH"       },
    {LMP_TEST_ACTIVATE_OPCODE        , LMP_TEST_ACTIVATE_LEN        , 0x0000, "B"        },
    {LMP_TEST_CTRL_OPCODE            , LMP_TEST_CTRL_LEN            , 0x0000, "BBBBBBBBH"},
    {LMP_ENC_KEY_SIZE_MASK_REQ_OPCODE, LMP_ENC_KEY_SIZE_MASK_REQ_LEN, 0x0001, "B"        },
    {LMP_ENC_KEY_SIZE_MASK_RES_OPCODE, LMP_ENC_KEY_SIZE_MASK_RES_LEN, 0x0001, "BH"       },
    {LMP_SET_AFH_OPCODE              , LMP_SET_AFH_LEN              , 0x0001, "BLB10B"   },
    {LMP_ENCAPS_HDR_OPCODE           , LMP_ENCAPS_HDR_LEN           , 0x0001, "BBBB"     },
    {LMP_ENCAPS_PAYL_OPCODE          , LMP_ENCAPS_PAYL_LEN          , 0x0001, "B16B"     },
    {LMP_SP_CFM_OPCODE               , LMP_SP_CFM_LEN               , 0x0001, "B16B"     },
    {LMP_SP_NB_OPCODE                , LMP_SP_NB_LEN                , 0x0001, "B16B"     },
    {LMP_DHKEY_CHK_OPCODE            , LMP_DHKEY_CHK_LEN            , 0x0001, "B16B"     },
    {LMP_PAUSE_ENC_AES_REQ_OPCODE    , LMP_PAUSE_ENC_AES_REQ_LEN    , 0x0001, "B16B"     },
};

/// LMP packets descriptors
const struct lmp_desc_tag lmp_ext_desc_tab[] =
{
    {LMP_ACCEPTED_EXT_EXTOPCODE       , LMP_ACCEPTED_EXT_LEN       , 0x0001, "BBBB"          },
    {LMP_NOT_ACCEPTED_EXT_EXTOPCODE   , LMP_NOT_ACCEPTED_EXT_LEN   , 0x0001, "BBBBB"         },
    {LMP_FEATS_REQ_EXT_EXTOPCODE      , LMP_FEATS_REQ_EXT_LEN      , 0x0001, "BBBB8B"        },
    {LMP_FEATS_RES_EXT_EXTOPCODE      , LMP_FEATS_RES_EXT_LEN      , 0x0001, "BBBB8B"        },
    #if PCA_SUPPORT
    {LMP_CLK_ADJ_EXTOPCODE            , LMP_CLK_ADJ_LEN            , 0x0000, "BBBLHBBL"      },
    {LMP_CLK_ADJ_ACK_EXTOPCODE        , LMP_CLK_ADJ_ACK_LEN        , 0x0000, "BBB"           },
    {LMP_CLK_ADJ_REQ_EXTOPCODE        , LMP_CLK_ADJ_REQ_LEN        , 0x0000, "BBHBB"         },
    #endif // PCA_SUPPORT
    {LMP_PKT_TYPE_TBL_REQ_EXTOPCODE   , LMP_PKT_TYPE_TBL_REQ_LEN   , 0x0001, "BBB"           },
    {LMP_ESCO_LINK_REQ_EXTOPCODE      , LMP_ESCO_LINK_REQ_LEN      , 0x0000, "BBBBBBBBBBHHBB"},
    {LMP_RMV_ESCO_LINK_REQ_EXTOPCODE  , LMP_RMV_ESCO_LINK_REQ_LEN  , 0x0000, "BBBB"          },
    {LMP_CH_CLASS_REQ_EXTOPCODE       , LMP_CH_CLASS_REQ_LEN       , 0x0001, "BBBHH"         },
    {LMP_CH_CLASS_EXTOPCODE           , LMP_CH_CLASS_LEN           , 0x0001, "BB10B"         },
    {LMP_SSR_REQ_EXTOPCODE            , LMP_SSR_REQ_LEN            , 0x0000, "BBBHL"         },
    {LMP_SSR_RES_EXTOPCODE            , LMP_SSR_RES_LEN            , 0x0000, "BBBHL"         },
    {LMP_PAUSE_ENC_REQ_EXTOPCODE      , LMP_PAUSE_ENC_REQ_LEN      , 0x0001, "BB"            },
    {LMP_RESUME_ENC_REQ_EXTOPCODE     , LMP_RESUME_ENC_REQ_LEN     , 0x0001, "BB"            },
    {LMP_IO_CAP_REQ_EXTOPCODE         , LMP_IO_CAP_REQ_LEN         , 0x0001, "BBBBB"         },
    {LMP_IO_CAP_RES_EXTOPCODE         , LMP_IO_CAP_RES_LEN         , 0x0001, "BBBBB"         },
    {LMP_NUM_COMPARISON_FAIL_EXTOPCODE, LMP_NUM_COMPARISON_FAIL_LEN, 0x0001, "BB"            },
    {LMP_PASSKEY_FAIL_EXTOPCODE       , LMP_PASSKEY_FAIL_LEN       , 0x0001, "BB"            },
    {LMP_OOB_FAIL_EXTOPCODE           , LMP_OOB_FAIL_LEN           , 0x0001, "BB"            },
    {LMP_KEYPRESS_NOTIF_EXTOPCODE     , LMP_KEYPRESS_NOTIF_LEN     , 0x0001, "BBB"           },
    {LMP_PWR_CTRL_REQ_EXTOPCODE       , LMP_PWR_CTRL_REQ_LEN       , 0x0001, "BBB"           },
    {LMP_PWR_CTRL_RES_EXTOPCODE       , LMP_PWR_CTRL_RES_LEN       , 0x0001, "BBB"           },
    {LMP_PING_REQ_EXTOPCODE           , LMP_PING_REQ_LEN           , 0x0000, "BB"            },
    {LMP_PING_RES_EXTOPCODE           , LMP_PING_RES_LEN           , 0x0000, "BB"            },
    {LMP_SAM_SET_TYPE0_EXTOPCODE      , LMP_SAM_SET_TYPE0_LEN      , 0x0000, "BBB14B"        },
    {LMP_SAM_DEFINE_MAP_EXTOPCODE     , LMP_SAM_DEFINE_MAP_LEN     , 0x0000, "BBBBB12B"      },
    {LMP_SAM_SWITCH_EXTOPCODE         , LMP_SAN_SWITCH_LEN         , 0x0000, "BBBBBL"        },
};


/*
 * EXPORTED FUNCTION DEFINITIONS
 ****************************************************************************************
 */

bool lmp_estab_allowed(uint8_t opcode, uint8_t ext_opcode)
{
    bool result = false;
    const struct lmp_desc_tag* desc = NULL;

    // Find LMP descriptor
    if(opcode == LMP_ESC4_OPCODE)
    {
        // Search in extended LMP descriptor table
        for(int i = 0; i < ARRAY_LEN(lmp_ext_desc_tab); i++)
        {
            if(lmp_ext_desc_tab[i].code == ext_opcode)
            {
                desc = &lmp_ext_desc_tab[i];
                break;
            }
        }
    }
    else
    {
        // Search in LMP descriptor table
        for(int i = 0; i < ARRAY_LEN(lmp_desc_tab); i++)
        {
            if(lmp_desc_tab[i].code == opcode)
            {
                desc = &lmp_desc_tab[i];
                break;
            }
        }
    }

    // Check if LMP desc found
    if(desc != NULL)
    {
        result = GETB(desc->info, LMP_ESTAB);
    }
    else
    {
        ASSERT_ERR(0);
    }

    return (result);
}

uint8_t lmp_pack(uint8_t* buf, uint8_t* p_len)
{
    uint8_t status = LMP_PACK_UNKNOWN;
    const struct lmp_desc_tag* desc = NULL;
    uint8_t code = GETF(*buf, LMP_OPCODE);

    // Find LMP descriptor
    if(code == LMP_ESC4_OPCODE)
    {
        code = *(buf+1);
        // Search in extended LMP descriptor table
        for(int i = 0; i < ARRAY_LEN(lmp_ext_desc_tab); i++)
        {
            if(lmp_ext_desc_tab[i].code == code)
            {
                desc = &lmp_ext_desc_tab[i];
                break;
            }
        }
    }
    else
    {
        // Search in LMP descriptor table
        for(int i = 0; i < ARRAY_LEN(lmp_desc_tab); i++)
        {
            if(lmp_desc_tab[i].code == code)
            {
                desc = &lmp_desc_tab[i];
                break;
            }
        }
    }

    // Check if LMP desc found
    if(desc != NULL)
    {
        if(desc->fmt != NULL)
        {
            // Pack the parameters
            uint16_t length = sizeof(union lmp_pdu);
            status = co_util_pack(buf, buf, &length, length, desc->fmt);
            *p_len = (uint8_t) length;
        }
    }
    else
    {
        ASSERT_ERR(0);
    }

    return (status);
}

uint8_t lmp_unpack(uint8_t* out, uint8_t* in, uint8_t* p_len)
{
    uint8_t status = LMP_PACK_UNKNOWN;
    const struct lmp_desc_tag* desc = NULL;
    uint8_t code = GETF(*in, LMP_OPCODE);

    // Find LMP descriptor
    if(code == LMP_ESC4_OPCODE)
    {
        code = *(in+1);
        // Search in extended LMP descriptor table
        for(int i = 0; i < ARRAY_LEN(lmp_ext_desc_tab); i++)
        {
            if(lmp_ext_desc_tab[i].code == code)
            {
                desc = &lmp_ext_desc_tab[i];
                break;
            }
        }
    }
    else
    {
        // Search in LMP descriptor table
        for(int i = 0; i < ARRAY_LEN(lmp_desc_tab); i++)
        {
            if(lmp_desc_tab[i].code == code)
            {
                desc = &lmp_desc_tab[i];
                break;
            }
        }
    }

    // Check if LMP desc found
    if(desc != NULL)
    {
        /*
         * Check expected parameters length
    	 * ! Workaround interop issue at UPF whereby peer device appends extra byte(s) to the LMP PDU.
         * If all expected bytes of the LMP PDU have been received, we can simply ignore any trailing bytes !
         */
        if(*p_len >= desc->length)
        {
            if(desc->fmt != NULL)
            {
                // Unpack the parameters
                uint16_t length = sizeof(union lmp_pdu);
                status = co_util_unpack(out, in, &length, desc->length, desc->fmt);
                *p_len = (uint8_t) length;
            }
        }
        else
        {
            status = LMP_PACK_INVALID_SIZE;
        }
    }

    return (status);
}

/// @} BT_UTIL_LMP
