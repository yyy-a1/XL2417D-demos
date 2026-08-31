/**
 ****************************************************************************************
 *
 * @file iap_sm.c
 *
 * @brief Isochronous Access Profile - Stream Manager
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup IAP_SM Isochronous Access Profile - Stream Manager
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "iap_sm.h"             // IAP Stream Manager Definitions

#include "ke_mem.h"             // Kernel Memory Definitions
#include "gap.h"                // GAP Definitions
#include "iap_intf.h"           // IAP Interface Definitions

/*
 * DEFINES
 ****************************************************************************************
 */

/// Default size of information structure for an unicast group
#define IAP_SM_INFO_STRUCT_SIZE_UG         (sizeof(iap_ug_t))
/// Default size of information structure for a broadcast group
#define IAP_SM_INFO_STRUCT_SIZE_BG         (sizeof(iap_bg_t))
/// Size of parameters structure for an unicast group (normal parameters)
#define IAP_SM_PARAM_STRUCT_SIZE_UG        (sizeof(iap_ug_param_t))
/// Size of parameters structure for an unicast group (test parameters)
#define IAP_SM_PARAM_STRUCT_SIZE_UG_TEST   (sizeof(iap_ug_test_param_t))
/// Size of parameters structure for a broadcast group (normal parameters)
#define IAP_SM_PARAM_STRUCT_SIZE_BG        (sizeof(iap_bg_param_t))
/// Size of parameters structure for a broadcast group (test parameters)
#define IAP_SM_PARAM_STRUCT_SIZE_BG_TEST   (sizeof(iap_bg_test_param_t))
/// Default size of information structure for an unicast stream
#define IAP_SM_INFO_STRUCT_SIZE_US         (sizeof(iap_us_t))
/// Default size of information structure for a broadcast stream
#define IAP_SM_INFO_STRUCT_SIZE_BS         (sizeof(iap_bs_t))

/*
 * ENUMERATIONS
 ****************************************************************************************
 */

/// Bit field meaning for state_bf value for a stream
enum iap_sm_stream_state_bf
{
    /// Indicate if stream is enabled
    IAP_SM_STREAM_STATE_ENABLED_POS = 0,
    IAP_SM_STREAM_STATE_ENABLED_BIT = CO_BIT(IAP_SM_STREAM_STATE_ENABLED_POS),

    /// Indicate if test mode is used for the stream
    IAP_SM_STREAM_STATE_TM_POS = 1,
    IAP_SM_STREAM_STATE_TM_BIT = CO_BIT(IAP_SM_STREAM_STATE_TM_POS),
};

/// Bit field meaning for state_bf value for a procedure
/// +------------+
/// | 7 1 |   0  |
/// +-----+------+
/// | RFU | BUSY |
/// +-----+------+
enum iap_sm_proc_state_bf
{
    /// Indicate if a procedure is currently is progress
    IAP_PROC_STATE_BUSY_POS = 0,
    IAP_PROC_STATE_BUSY_BIT = CO_BIT(IAP_PROC_STATE_BUSY_POS),
};

/// Bit field meaning for group_cfg_bf value for a group
/// +------+------+------------+
/// |   7  |   6  | 5        0 |
/// +------+------+------------+
/// | TEST | ROLE | GROUP TYPE |
/// +------+------+------------+
enum iap_sm_group_cfg_bf
{
    /// Group type (@see enum iap_group_types)
    IAP_SM_GROUP_CFG_TYPE_LSB = 0,
    IAP_SM_GROUP_CFG_TYPE_MASK = 0x3F,

    /// Role (@see enum iap_roles)
    IAP_SM_GROUP_CFG_ROLE_LSB = 6,
    IAP_SM_GROUP_CFG_ROLE_MASK = 0x40,

    /// Indicate if normal or test parameters are used
    IAP_SM_GROUP_CFG_TEST_POS = 7,
    IAP_SM_GROUP_CFG_TEST_BIT = CO_BIT(IAP_SM_GROUP_CFG_TEST_POS),
};

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/// IAP Stream Manager environment structure
typedef struct iap_sm_env
{
    /// Pointers to group information
    iap_group_info_t* p_group[IAP_NB_STREAMS];
    /// Pointers to stream information
    iap_stream_info_t* p_stream[IAP_NB_STREAMS];
    /// Number of streams
    uint8_t nb_streams;
} iap_sm_env_t;

/*
 * LOCAL VARIABLES
 ****************************************************************************************
 */

/// IAP Stream Manager environment
__STATIC iap_sm_env_t sm_env;

/*
 * LOCAL FUNCTIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @brief Find local index for a new group
 *
 * @return Found local index, IAP_NB_STREAMS if no available position is found
 ****************************************************************************************
 */
__STATIC uint8_t iap_sm_group_find(void)
{
    // Counter
    uint8_t cnt;

    for (cnt = 0; cnt < IAP_NB_STREAMS; cnt++)
    {
        if (sm_env.p_group[cnt] == NULL)
        {
            // Return found available group local index
            break;
        }
    }

    // Return found local index
    return (cnt);
}

/**
 ****************************************************************************************
 * @brief Find local index for a new stream
 *
 * @return Found local index, IAP_NB_STREAMS if no available position is found
 ****************************************************************************************
 */
__STATIC uint8_t iap_sm_stream_find(void)
{
    // Counter
    uint8_t cnt;

    for (cnt = 0; cnt < IAP_NB_STREAMS; cnt++)
    {
        if (sm_env.p_stream[cnt] == NULL)
        {
            // Return found available stream local index
            break;
        }
    }

    // Return found local index
    return (cnt);
}

/*
 * GLOBAL FUNCTIONS
 ****************************************************************************************
 */

void iap_sm_init(uint8_t init_type)
{
    if (init_type == RWIP_RST)
    {
        // Counter
        uint8_t cnt;

        // Free all allocated structure
        for (cnt = 0; cnt < IAP_NB_STREAMS; cnt++)
        {
            /// Pointers to group information
            iap_group_info_t* p_group = sm_env.p_group[cnt];
            /// Pointers to stream information
            iap_stream_info_t* p_stream = sm_env.p_stream[cnt];

            if (p_group)
            {
                ke_free(p_group);
            }

            if (p_stream)
            {
                #if (GAF_API_MSG)
                // Direction
                uint8_t direction;
                for (direction = IAP_DP_DIRECTION_INPUT; direction < IAP_DP_DIRECTION_MAX; direction++)
                {
                    // Pointer to current configuration
                    iap_dp_config_t* p_dp_config = p_stream->dp_info.p_config[direction];

                    if (p_dp_config != NULL)
                    {
                        // Pointer to Group information structure
                        iap_group_info_t* p_group_info;

                        iap_sm_group_get(p_stream->group_lid, &p_group_info);

                        if (iap_intf_task_id_get(p_group_info->intf_lid) != KE_TASK_INVALID)
                        {
                            if (p_dp_config->p_cfg != NULL)
                            {
                                ke_free((void*)p_dp_config->p_cfg);
                            }

                            if (p_dp_config->p_add_cfg != NULL)
                            {
                                ke_free((void*)p_dp_config->p_add_cfg);
                            }

                            ke_free(p_dp_config);
                        }
                    }
                }
                #endif //(GAF_API_MSG)

                ke_free(p_stream);
            }
        }
    }

    // Initialize environment
    memset(&sm_env, 0, sizeof(iap_sm_env_t));
}

uint16_t iap_sm_group_add(iap_group_info_t** pp_group_info, uint8_t id,
                          uint8_t type, uint8_t role, bool test, uint8_t intf_lid)
{
    // Returned status
    uint16_t status;
    // Get an available group local index
    uint8_t group_lid = iap_sm_group_find();

    if (group_lid != IAP_NB_STREAMS)
    {
        // Size of structure
        uint16_t size = (type == IAP_GROUP_TYPE_UG)
                                    ? IAP_SM_INFO_STRUCT_SIZE_UG : IAP_SM_INFO_STRUCT_SIZE_BG;
        // Allocate memory for group information structure
        iap_group_info_t* p_group_info = (iap_group_info_t*)ke_malloc(size, KE_MEM_ENV);

        if (p_group_info)
        {
            // Initialize content of allocated structure
            memset(p_group_info, 0, size);

            // Fill group information
            p_group_info->group_lid = group_lid;
            p_group_info->intf_lid = intf_lid;
            p_group_info->id = id;
            SETF(p_group_info->group_cfg_bf, IAP_SM_GROUP_CFG_TYPE, type);
            SETF(p_group_info->group_cfg_bf, IAP_SM_GROUP_CFG_ROLE, role);
            SETB(p_group_info->group_cfg_bf, IAP_SM_GROUP_CFG_TEST, test);

            // Prepare procedure delayed job
            p_group_info->proc.djob.p_env = NULL;

            *pp_group_info = p_group_info;
            sm_env.p_group[group_lid] = p_group_info;
            status = IAP_ERR_NO_ERROR;
        }
        else
        {
            status = IAP_ERR_INSUFFICIENT_RESOURCES;
        }
    }
    else
    {
        status = IAP_ERR_NO_GROUP_AVAILABLE;
    }

    return (status);
}

uint16_t iap_sm_group_get(uint8_t group_lid, iap_group_info_t** pp_group_info)
{
    // Returned status
    uint16_t status = IAP_ERR_GROUP_NOT_FOUND;

    if (group_lid < IAP_NB_STREAMS)
    {
        // Return pointer to stream information structure
        *pp_group_info = sm_env.p_group[group_lid];

        // Update status
        if (*pp_group_info)
        {
            status = IAP_ERR_NO_ERROR;
        }
    }

    return (status);
}

void iap_sm_group_remove(iap_group_info_t* p_group_info)
{
    while (!co_list_is_empty(&p_group_info->list_streams))
    {
        // Pointer to Stream information structure
        iap_stream_info_t* p_stream_info = (iap_stream_info_t*)co_list_pick(&p_group_info->list_streams);

        // Remove the stream
        iap_sm_stream_remove(p_stream_info);
    }

    // Free memory allocated for the group
    sm_env.p_group[p_group_info->group_lid] = NULL;
    ke_free(p_group_info);
}

iap_group_info_t* iap_sm_group_seek_id(uint8_t type, uint8_t id)
{
    // Pointer to information structure for found group
    iap_group_info_t* p_group_info = NULL;
    // Counter
    uint8_t cnt;

    for (cnt = 0; cnt < IAP_NB_STREAMS; cnt++)
    {
        // Get group information structure
        iap_group_info_t* p_group_info_parse = sm_env.p_group[cnt];

        if (p_group_info_parse)
        {
            if ((type == GETF(p_group_info_parse->group_cfg_bf, IAP_SM_GROUP_CFG_TYPE))
                    && (p_group_info_parse->id == id))
            {
                p_group_info = p_group_info_parse;
                break;
            }
        }
    }

    return (p_group_info);
}

uint8_t iap_sm_group_role_get(iap_group_info_t* p_group_info)
{
    return (GETF(p_group_info->group_cfg_bf, IAP_SM_GROUP_CFG_ROLE));
}

uint8_t iap_sm_group_type_get(iap_group_info_t* p_group_info)
{
    return (GETF(p_group_info->group_cfg_bf, IAP_SM_GROUP_CFG_TYPE));
}

bool iap_sm_group_test_get(iap_group_info_t* p_group_info)
{
    return (GETB(p_group_info->group_cfg_bf, IAP_SM_GROUP_CFG_TEST));
}

uint16_t iap_sm_stream_add(uint8_t group_lid, iap_stream_info_t** pp_stream_info, uint8_t id_pos,
                           iap_disable_cb cb_disable)
{
    // Returned status
    uint16_t status;
    // Get an available stream local index
    uint8_t stream_lid = iap_sm_stream_find();

    if (stream_lid != IAP_NB_STREAMS)
    {
        // Group information structure
        iap_group_info_t *p_group_info;

        // Get group information structure
        status = iap_sm_group_get(group_lid, &p_group_info);

        if (status == IAP_ERR_NO_ERROR)
        {
            // Group type
            uint8_t type = GETF(p_group_info->group_cfg_bf, IAP_SM_GROUP_CFG_TYPE);
            // Size of information structure
            uint16_t size = (type == IAP_GROUP_TYPE_UG)
                                        ? IAP_SM_INFO_STRUCT_SIZE_US : IAP_SM_INFO_STRUCT_SIZE_BS;
            // Allocate stream information structure
            iap_stream_info_t* p_stream_info = (iap_stream_info_t*)ke_malloc(size, KE_MEM_ENV);

            if (p_stream_info)
            {
                // Initialize content of allocated structure
                memset(p_stream_info, 0, size);

                // Fill stream information
                p_stream_info->group_lid = group_lid;
                p_stream_info->stream_lid = stream_lid;
                p_stream_info->id_pos = id_pos;
                p_stream_info->con_hdl = IAP_INVALID_CON_HDL;
                p_stream_info->cb_disable = cb_disable;

                // Update number of streams
                sm_env.nb_streams++;
                sm_env.p_stream[stream_lid] = p_stream_info;

                // Bind the stream and the link
                co_list_push_back(&p_group_info->list_streams, &p_stream_info->hdr);
                p_group_info->nb_streams++;

                // Return pointer to allocated structure
                *pp_stream_info = p_stream_info;
            }
            else
            {
                status = IAP_ERR_INSUFFICIENT_RESOURCES;
            }
        }
    }
    else
    {
        status = IAP_ERR_NO_STREAM_AVAILABLE;
    }

    return (status);
}

uint16_t iap_sm_stream_get(uint8_t stream_lid, iap_stream_info_t** pp_stream_info)
{
    // Returned status
    uint16_t status;

    if (stream_lid < IAP_NB_STREAMS)
    {
        // Return pointer to stream information structure
        *pp_stream_info = sm_env.p_stream[stream_lid];

        // Update status
        if (!*pp_stream_info)
        {
            status = IAP_ERR_STREAM_NOT_FOUND;
        }
        else
        {
            status = IAP_ERR_NO_ERROR;
        }
    }
    else
    {
        status = IAP_ERR_INVALID_PARAM;;
    }

    return (status);
}

void iap_sm_stream_remove(iap_stream_info_t* p_stream_info)
{
    // Pointer to Group information
    iap_group_info_t* p_group = sm_env.p_group[p_stream_info->group_lid];

    #if (GAF_API_MSG)
    // Direction
    uint8_t direction;
    for (direction = IAP_DP_DIRECTION_INPUT; direction < IAP_DP_DIRECTION_MAX; direction++)
    {
        // Pointer to current configuration
        iap_dp_config_t* p_dp_config = p_stream_info->dp_info.p_config[direction];

        if (p_dp_config != NULL)
        {
            // Pointer to Group information structure
            iap_group_info_t* p_group_info;

            iap_sm_group_get(p_stream_info->group_lid, &p_group_info);

            if (iap_intf_task_id_get(p_group_info->intf_lid) != KE_TASK_INVALID)
            {
                if (p_dp_config->p_cfg != NULL)
                {
                    ke_free((void*)p_dp_config->p_cfg);
                }

                if (p_dp_config->p_add_cfg != NULL)
                {
                    ke_free((void*)p_dp_config->p_add_cfg);
                }

                ke_free(p_dp_config);
            }
        }
    }
    #endif //(GAF_API_MSG)

    // Remove the stream from the group
    co_list_extract(&p_group->list_streams, &p_stream_info->hdr);
    p_group->nb_streams--;

    // Free memory allocated for the stream
    sm_env.p_stream[p_stream_info->stream_lid] = NULL;
    ke_free(p_stream_info);
    sm_env.nb_streams--;
}

uint16_t iap_sm_stream_group_get(uint8_t stream_lid,
                                 iap_stream_info_t** pp_stream_info, iap_group_info_t** pp_group_info)
{
    // Get stream information
    uint16_t status = iap_sm_stream_get(stream_lid, pp_stream_info);

    if (status == IAP_ERR_NO_ERROR)
    {
        iap_stream_info_t* p_stream_info = *pp_stream_info;

        // Get group information
        iap_sm_group_get(p_stream_info->group_lid, pp_group_info);
    }

    return (status);
}

iap_stream_info_t* iap_sm_stream_seek_id(uint8_t cis_id, uint8_t cig_id)
{
    // Pointer to information structure for found stream
    iap_stream_info_t* p_stream_info = NULL;
    // Counter
    uint8_t cnt;

    for (cnt = 0; cnt < IAP_NB_STREAMS; cnt++)
    {
        // Get stream information structure
        iap_stream_info_t* p_stream_info_parse = sm_env.p_stream[cnt];

        if (p_stream_info_parse)
        {
            // Get group information
            iap_group_info_t* p_group_info = sm_env.p_group[p_stream_info_parse->group_lid];

            if (iap_sm_group_type_get(p_group_info) == IAP_GROUP_TYPE_UG)
            {
                if (p_stream_info_parse->id_pos == cis_id)
                {
                    // Check provided group identifier
                    if (cig_id == p_group_info->id)
                    {
                        p_stream_info = p_stream_info_parse;
                        break;
                    }
                }
            }
        }
    }

    return (p_stream_info);
}

iap_stream_info_t* iap_sm_stream_seek_conhdl(uint16_t con_hdl, iap_group_info_t** pp_group_info)
{
    // Return structure
    iap_stream_info_t* p_stream_info = NULL;
    // Counter
    uint8_t cnt;

    for (cnt = 0; cnt < IAP_NB_STREAMS; cnt++)
    {
        // Get stream information structure
        iap_stream_info_t* p_stream_info_parse = sm_env.p_stream[cnt];

        if (p_stream_info_parse)
        {
            if (p_stream_info_parse->con_hdl == con_hdl)
            {
                p_stream_info = p_stream_info_parse;
                *pp_group_info = sm_env.p_group[p_stream_info_parse->group_lid];
                break;
            }
        }
    }

    return (p_stream_info);
}

void iap_sm_stream_enable(iap_stream_info_t* p_stream_info, uint8_t enable)
{
    // Mark stream as enabled
    SETB(p_stream_info->state_bf, IAP_SM_STREAM_STATE_ENABLED, enable);
}

void iap_sm_stream_tm_used(iap_stream_info_t* p_stream_info, uint8_t used)
{
    // Mark test mode as used
    SETB(p_stream_info->state_bf, IAP_SM_STREAM_STATE_TM, used);
}

bool iap_sm_stream_is_enabled(iap_stream_info_t* p_stream_info)
{
    // Return if stream is enabled
    return (GETB(p_stream_info->state_bf, IAP_SM_STREAM_STATE_ENABLED));
}

bool iap_sm_stream_is_tm_used(iap_stream_info_t* p_stream_info)
{
    // Return if test mode is used for the stream
    return (GETB(p_stream_info->state_bf, IAP_SM_STREAM_STATE_TM));
}

void iap_sm_stream_conhdl_set(iap_stream_info_t* p_stream_info, uint16_t con_hdl)
{
    // Set connection handle for the stream
    p_stream_info->con_hdl = con_hdl;
}

uint16_t iap_sm_stream_lid_to_conhdl(uint8_t stream_lid)
{
    // Connection handle
    uint16_t conhdl = GAP_INVALID_CONHDL;

    if (stream_lid < IAP_NB_STREAMS)
    {
        // Get stream information
        iap_stream_info_t* p_stream_info = sm_env.p_stream[stream_lid];

        if (p_stream_info)
        {
            conhdl = p_stream_info->con_hdl;
        }
    }

    return (conhdl);
}

uint16_t iap_sm_stream_conhdl_to_lid(uint16_t conhdl, uint8_t* p_stream_lid, uint8_t* p_group_lid)
{
    uint16_t status = GAP_ERR_DISCONNECTED;

    if (conhdl != GAP_INVALID_CONHDL)
    {
        uint8_t stream_lid;

        for (stream_lid = 0; stream_lid < IAP_NB_STREAMS; stream_lid++)
        {
            // Get stream information
            iap_stream_info_t* p_stream_info = sm_env.p_stream[stream_lid];

            if (p_stream_info && (p_stream_info->con_hdl == conhdl))
            {
                *p_stream_lid = stream_lid;
                *p_group_lid  = p_stream_info->group_lid;

                status = GAP_ERR_NO_ERROR;
                break;
            }
        }
    }

    return (status);
}

void iap_sm_stream_tm_disable(iap_stream_info_t* p_stream_info, bool local)
{
    if (GETB(p_stream_info->state_bf, IAP_SM_STREAM_STATE_TM))
    {
        iap_tm_disable(p_stream_info, local);
    }
}

void iap_sm_stream_tm_disabled(iap_stream_info_t* p_stream_info)
{
    p_stream_info->cb_disable(p_stream_info);
}

/// @} IAP_SM
