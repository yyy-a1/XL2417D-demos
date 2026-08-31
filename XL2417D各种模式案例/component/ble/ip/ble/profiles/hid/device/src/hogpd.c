/**
 ****************************************************************************************
 *
 * @file hogpd.c
 *
 * @brief HID Over GATT Profile HID Device Role Implementation.
 *
 * Copyright (C) RivieraWaves 2009-2015
 *
 *
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 * @addtogroup HOGPD
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "rwip_config.h"
#include "rwip.h"
//#if (BLE_HID_DEVICE)
#include "gatt.h"
#include "gap.h"
//#include "gattc_task.h"
//#include "attm.h"
#include "hogpd.h"
#include "hogpd_task.h"
#include "prf_utils.h"
#include "dbg.h"

#include "ke_mem.h"
#include "prf_types.h"
#include "co_endian.h"
#include "gatt_db.h"
#include "xc_gatt_server_api.h"
/*
 * DEFINES
 ****************************************************************************************
 */
#define HIDS_CFG_FLAG_MANDATORY_MASK    ((uint32_t)0x000FD)
#define HIDS_MANDATORY_ATT_NB           (7)
#define HIDS_CFG_FLAG_MAP_EXT_MASK      ((uint32_t)0x00102)
#define HIDS_MAP_EXT_ATT_NB             (2)
#define HIDS_CFG_FLAG_PROTO_MODE_MASK   ((uint32_t)0x00600)
#define HIDS_PROTO_MODE_ATT_NB          (2)
#define HIDS_CFG_FLAG_KEYBOARD_MASK     ((uint32_t)0x0F800)
#define HIDS_KEYBOARD_ATT_NB            (5)
#define HIDS_CFG_FLAG_MOUSE_MASK        ((uint32_t)0x70000)
#define HIDS_MOUSE_ATT_NB               (3)

#define HIDS_CFG_REPORT_MANDATORY_MASK  ((uint32_t)0x7)
#define HIDS_REPORT_MANDATORY_ATT_NB    (3)
#define HIDS_CFG_REPORT_IN_MASK         ((uint32_t)0x8)
#define HIDS_REPORT_IN_ATT_NB           (1)
// number of attribute index for a report
#define HIDS_REPORT_NB_IDX              (4)

/*
 * HIDS ATTRIBUTES DEFINITION
 ****************************************************************************************
 */

/// Full HIDS Database Description - Used to add attributes into the database
const struct gatt_att16_desc hids_att_db[HOGPD_IDX_NB] =
{
    // HID Service Declaration
    [HOGPD_IDX_SVC]                             = {GATT_DECL_PRIMARY_SERVICE, PROP(RD), 0 },

    // HID Service Declaration
    [HOGPD_IDX_INCL_SVC]                        = {GATT_DECL_INCLUDE, PROP(RD), 0 },

    // HID Information Characteristic Declaration
    [HOGPD_IDX_HID_INFO_CHAR]                   = {GATT_DECL_CHARACTERISTIC, PROP(RD),0},
    // HID Information Characteristic Value
    [HOGPD_IDX_HID_INFO_VAL]                    = {GATT_CHAR_HID_INFO,PROP(RD),0},

    // HID Control Point Characteristic Declaration
    [HOGPD_IDX_HID_CTNL_PT_CHAR]                = {GATT_DECL_CHARACTERISTIC,PROP(RD), 0},
    // HID Control Point Characteristic Value
    [HOGPD_IDX_HID_CTNL_PT_VAL]                 = {GATT_CHAR_HID_CTNL_PT, PROP(WC), PROP(I)},

    // Report Map Characteristic Declaration
    [HOGPD_IDX_REPORT_MAP_CHAR]                 = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    // Report Map Characteristic Value
    [HOGPD_IDX_REPORT_MAP_VAL]                  = {GATT_CHAR_REPORT_MAP,PROP(RD)|1<<GATT_ATT_RP_LSB, PROP(I)},
    // Report Map Characteristic - External Report Reference Descriptor
    [HOGPD_IDX_REPORT_MAP_EXT_REP_REF]          = {GATT_DESC_EXT_REPORT_REF,PROP(RD), 0},

    // Protocol Mode Characteristic Declaration
    [HOGPD_IDX_PROTO_MODE_CHAR]                 = {GATT_DECL_CHARACTERISTIC, PROP(RD),0},
    // Protocol Mode Characteristic Value
    [HOGPD_IDX_PROTO_MODE_VAL]                  = {GATT_CHAR_PROTOCOL_MODE, PROP(RD) | PROP(WC), PROP(I)},

    // Boot Keyboard Input Report Characteristic Declaration
    [HOGPD_IDX_BOOT_KB_IN_REPORT_CHAR]          = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0 },
    // Boot Keyboard Input Report Characteristic Value
    [HOGPD_IDX_BOOT_KB_IN_REPORT_VAL]           = {GATT_CHAR_BOOT_KB_IN_REPORT, (PROP(RD)| PROP(N)), PROP(I) },
    // Boot Keyboard Input Report Characteristic - Client Characteristic Configuration Descriptor
    [HOGPD_IDX_BOOT_KB_IN_REPORT_NTF_CFG]       = {GATT_DESC_CLIENT_CHAR_CFG,  PROP(RD)|PROP(WR), 0 },

    // Boot Keyboard Output Report Characteristic Declaration
    [HOGPD_IDX_BOOT_KB_OUT_REPORT_CHAR]         = {GATT_DECL_CHARACTERISTIC,PROP(RD), 0},
    // Boot Keyboard Output Report Characteristic Value
    [HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL]          = {GATT_CHAR_BOOT_KB_OUT_REPORT, (PROP(RD) | PROP(WR) | PROP(WC)), PROP(I) },

    // Boot Mouse Input Report Characteristic Declaration
    [HOGPD_IDX_BOOT_MOUSE_IN_REPORT_CHAR]       = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    // Boot Mouse Input Report Characteristic Value
    [HOGPD_IDX_BOOT_MOUSE_IN_REPORT_VAL]        = {GATT_CHAR_BOOT_MOUSE_IN_REPORT, (PROP(RD) | PROP(N)), PROP(I)},
    // Boot Mouse Input Report Characteristic - Client Characteristic Configuration Descriptor
    [HOGPD_IDX_BOOT_MOUSE_IN_REPORT_NTF_CFG]    = {GATT_DESC_CLIENT_CHAR_CFG,  PROP(RD)|PROP(WR) | PROP(WC), 0},

    // Report Characteristic Declaration
    [HOGPD_IDX_REPORT_CHAR]                     = {GATT_DECL_CHARACTERISTIC, PROP(RD), 0},
    // Report Characteristic Value
    [HOGPD_IDX_REPORT_VAL]                      = {GATT_CHAR_REPORT, (PROP(RD) | PROP(N)), PROP(I) },
    // Report Characteristic - Report Reference Descriptor
    [HOGPD_IDX_REPORT_REP_REF]                  = {GATT_DESC_REPORT_REF, PROP(RD), 0 },
    // Report Characteristic - Client Characteristic Configuration Descriptor
    [HOGPD_IDX_REPORT_NTF_CFG]                  = {GATT_DESC_CLIENT_CHAR_CFG,  PROP(RD)|PROP(WR) | PROP(WC), 0},
};



// == gattc_read_req_ind_handler
__STATIC void hogpd_cb_att_read_get(uint8_t conidx, uint8_t user_lid, uint16_t token, uint16_t hdl, uint16_t offset, uint16_t max_length)
{
        LOGI("hogpd_cb_att_read_get  hdl :%d ,user_lid:%d ,token:%d \r\n",hdl,user_lid,token);
    
        struct hids_hid_info hid_info = {0};
        hid_info.bcdHID       = 0x100; // HID Version 1.11
        hid_info.bCountryCode = 0x00;
        hid_info.flags =
        HIDS_REMOTE_WAKE_CAPABLE | HIDS_NORM_CONNECTABLE;
        struct hogpd_env_tag *p_hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);
        uint8_t svc_idx = 0, att_idx = 0,report_idx;
        co_buf_t*   p_buf      = NULL;
        uint16_t    status     = PRF_APP_ERROR;
        uint8_t report_type = 0;
        bool finished = true;
        uint16_t value = 0;

        uint8_t state = ke_state_get(TASK_GAPC + 2 + 1);
               
	
	if((hdl == 56) || (hdl == 59)|| (hdl == 62)|| (hdl == 65))
    {
        uint8_t value[8] = {0};
        value[1] = rand()%255; 
        value[2] = rand()%255;
        value[3] = rand()%255;
        xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      8, 8, &value[0]);
        return ;
    }
   if((hdl == 61) || (hdl == 57))
    {
        uint8_t value[2] = {01,00};
       
        xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      2, 2, &value[0]);
        return ;
    }
    
    if(hdl == 60 )
    {
        uint8_t value[2] = {01,01};
       
        xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      2, 2, &value[0]);
        return ;
    }
     if(hdl == 63 )
    {
        uint8_t value[2] = {02,01};
       
        xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      2, 2, &value[0]);
        return ;
    }
     if(hdl == 66 )
    {
        uint8_t value[2] = {03,01};
       
        xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      2, 2, &value[0]);
        return ;
    }
    if(hdl == 54)
    {
        uint8_t value[1] = {01};
       
        xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      2, 2, &value[0]);
        return ;
    }
	  if(co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 0, PRF_CHAR_PRES_FMT_SIZE + GATT_BUFFER_TAIL_LEN) != GAP_ERR_NO_ERROR)
    {
        status = ATT_ERR_INSUFF_RESOURCE;
    }
		  else
    {
        if(p_hogpd_env != NULL)
        {
					 status = hogpd_get_att_idx(p_hogpd_env,hdl, &svc_idx, &att_idx, &report_idx);
          
            att_idx = hdl - 46 +1;
              LOGI("hogpd_cb_att_read_get   att_idx:%d \r\n",att_idx); 
					  switch(att_idx)
            {
							       //  ------------ READ report value requested
                case HOGPD_IDX_BOOT_KB_IN_REPORT_VAL:
                {
                    report_type = HOGPD_BOOT_KEYBOARD_INPUT_REPORT;
                    finished = false;
                }break;
                case HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL:
                {
                    report_type = HOGPD_BOOT_KEYBOARD_OUTPUT_REPORT;
                    finished = false;
                }break;
                case HOGPD_IDX_BOOT_MOUSE_IN_REPORT_VAL:
                {
                    report_type = HOGPD_BOOT_MOUSE_INPUT_REPORT;
                    finished = false;
                }break;
                case HOGPD_IDX_REPORT_VAL:
                {
                    report_type = HOGPD_REPORT;
                    finished = false;
                }break;
                case HOGPD_IDX_REPORT_MAP_VAL:
                {
                    report_type = HOGPD_REPORT_MAP;
                    finished = false;
                }break;
								  //  ------------ READ active protocol mode
                case HOGPD_IDX_PROTO_MODE_VAL:
                {
                    value =  p_hogpd_env->svcs[svc_idx].proto_mode;
                   
                }break;
								
								     //  ------------ READ Notification configuration
                case HOGPD_IDX_BOOT_KB_IN_REPORT_NTF_CFG:
                {
//                    value = ((p_hogpd_env->svcs[svc_idx].ntf_cfg[conidx] & HOGPD_CFG_KEYBOARD) != 0)
//                            ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
                    LOGI("======\r\n");
                    report_type = HOGPD_BOOT_MOUSE_INPUT_REPORT;
                    finished = true;

                    
                }break;
                case HOGPD_IDX_BOOT_MOUSE_IN_REPORT_NTF_CFG:
                {
                    value = ((p_hogpd_env->svcs[svc_idx].ntf_cfg[conidx] & HOGPD_CFG_MOUSE) != 0)
                            ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
                   
                }break;
                case HOGPD_IDX_REPORT_NTF_CFG:
                {
                    value = ((p_hogpd_env->svcs[svc_idx].ntf_cfg[conidx] & (HOGPD_CFG_REPORT_NTF_EN << report_idx)) != 0)
                            ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
                    
                }break;
//				case HOGPD_IDX_HID_INFO_VAL:
//                {
//                    value = ((p_hogpd_env->svcs[svc_idx].ntf_cfg[conidx] & (HOGPD_CFG_REPORT_NTF_EN << report_idx)) != 0)
//                            ? PRF_CLI_START_NTF : PRF_CLI_STOP_NTFIND;
//                    
//                }break;			
				default: 
                { 
                    status = PRF_APP_ERROR; 
                } break;
		}
					    // check if peer operation is over
        if(finished)
        {
					co_write16p(co_buf_data(p_buf), co_htobs(value));
					// Send result to peer device
            if(att_idx == HOGPD_IDX_HID_INFO_VAL)
            {
                xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      sizeof(hid_info), sizeof(hid_info), &hid_info);
            }
            if(att_idx == HOGPD_IDX_BOOT_KB_IN_REPORT_NTF_CFG)
            {
                uint8_t data_t[2] ={01,01};
                xc_ble_gatt_srv_read_cfm(conidx, user_lid, token, GAP_ERR_NO_ERROR,
                                      sizeof(data_t), sizeof(data_t), &data_t[0]);
            }
            else
           gatt_srv_att_read_get_cfm(conidx, user_lid, token, status, co_buf_data_len(p_buf), p_buf);
            
            
	   }
				
				 else
        {
            // send report indication
            struct hogpd_report_req_ind *report_ind = KE_MSG_ALLOC(HOGPD_REPORT_REQ_IND,
                    PRF_DST_TASK(HOGPD), PRF_SRC_TASK(HOGPD),
                    hogpd_report_req_ind);
            LOGI("===== dest:%d ,src:%d \r\n", PRF_DST_TASK(HOGPD),PRF_SRC_TASK(HOGPD));
            report_ind->conidx         = conidx;
            report_ind->operation      = HOGPD_OP_REPORT_READ;
            report_ind->user_lid = user_lid;
            report_ind->token = token;
            report_ind->report.length  = 0;
            report_ind->report.hid_idx = svc_idx;
            report_ind->report.type    = report_type;
            report_ind->report.idx     = report_idx;

            ke_msg_send(report_ind);

            p_hogpd_env->op.conidx    = conidx;
            p_hogpd_env->op.operation = HOGPD_OP_REPORT_READ;
            p_hogpd_env->op.handle    = hdl;

            // go into operation busy state
            ke_state_set(TASK_GAPC + 2 + 1, state | HOGPD_OP_BUSY);
        }
			}							
		}
	
	  if(p_buf != NULL)
    {
        co_buf_release(p_buf);
    }	
}





// gattc_write_req_ind_handler
__STATIC void hogpd_cb_att_val_set(uint8_t conidx, uint8_t user_lid, uint16_t token, uint16_t hdl, uint16_t offset,
                                  co_buf_t* p_data)
{
    LOGI("hogpd_cb_att_val_set :hdl:%d \r\n",hdl);
    gatt_srv_att_val_set_cfm(conidx, user_lid, token, 0); 
    return ;
	 uint8_t state = ke_state_get(TASK_GAPC + 2 + 1);
	  // check that task is in idle state
    if((state & HOGPD_OP_BUSY) == HOGPD_IDLE)
    {
			        uint8_t hid_idx, att_idx, report_idx;

        // used to know if gatt_write confirmation should be sent immediately
        uint8_t conidx = KE_IDX_GET(PRF_DST_TASK(HOGPD));
       struct hogpd_env_tag *p_hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);
			  uint8_t status = hogpd_get_att_idx(p_hogpd_env, hdl, &hid_idx, &att_idx, &report_idx);
        LOGI("hogpd_cb_att_val_set   att_idx:%d \r\n",att_idx);
			    // prepare operation info
        p_hogpd_env->op.conidx    = conidx;
        p_hogpd_env->op.operation = HOGPD_OP_NO;
        p_hogpd_env->op.handle    = hdl;
			
			   if(status == GAP_ERR_NO_ERROR)
        {	
            // check which attribute is requested by peer device
            switch(att_idx)
						{
					                // Control point value updated
                case HOGPD_IDX_HID_CTNL_PT_VAL:
                {
                    // send control point indication
                    struct hogpd_ctnl_pt_ind *cp_ind = KE_MSG_ALLOC(HOGPD_CTNL_PT_IND,
                                                                TASK_APP, PRF_DST_TASK(HOGPD),
                                                                hogpd_ctnl_pt_ind);
                    cp_ind->conidx      = conidx;
                    cp_ind->hid_idx     = hid_idx;
                    cp_ind->hid_ctnl_pt =  co_buf_data(p_data)[0];
                    ke_msg_send(cp_ind);
                }
								break;
								
								    // Modification of protocol mode requested
                case HOGPD_IDX_PROTO_MODE_VAL:
                {
                    // send control point indication
                    struct hogpd_proto_mode_req_ind *prot_ind = KE_MSG_ALLOC(HOGPD_PROTO_MODE_REQ_IND,
                                                                 TASK_APP, PRF_DST_TASK(HOGPD),
                                                                hogpd_proto_mode_req_ind);
                    prot_ind->conidx      = conidx;
                    prot_ind->operation   = HOGPD_OP_PROT_UPDATE;
                    prot_ind->hid_idx     = hid_idx;
                    prot_ind->proto_mode  = co_buf_data(p_data)[0];
                    ke_msg_send(prot_ind);

                    p_hogpd_env->op.operation = HOGPD_OP_PROT_UPDATE;
                }break;
				
								 // Modification of report value requested
                case HOGPD_IDX_BOOT_KB_IN_REPORT_VAL:
                case HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL:
                case HOGPD_IDX_BOOT_MOUSE_IN_REPORT_VAL:
                case HOGPD_IDX_REPORT_VAL:
                {
                    // send report indication
                    struct hogpd_report_req_ind *report_ind = KE_MSG_ALLOC_DYN(HOGPD_REPORT_REQ_IND,
                             TASK_APP, PRF_DST_TASK(HOGPD),
                            hogpd_report_req_ind, co_buf_data_len(p_data));

                    report_ind->conidx         = conidx;
                    report_ind->operation      = HOGPD_OP_REPORT_WRITE;
                    report_ind->report.length  =  co_buf_data_len(p_data);
                    report_ind->report.hid_idx = hid_idx;
                    report_ind->report.idx     = report_idx;

                    memcpy(report_ind->report.value, co_buf_data(p_data), co_buf_data_len(p_data));

                    // retrieve report type
                    switch(att_idx)
                    {
                        // An Input Report
                        case HOGPD_IDX_BOOT_KB_IN_REPORT_VAL:
                        {
                            report_ind->report.type = HOGPD_BOOT_KEYBOARD_INPUT_REPORT;
                        }break;
                        // Boot Keyboard input report
                        case HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL:
                        {
                            report_ind->report.type = HOGPD_BOOT_KEYBOARD_OUTPUT_REPORT;
                        }break;
                        // Boot Mouse input report
                        case HOGPD_IDX_BOOT_MOUSE_IN_REPORT_VAL:
                        {
                            report_ind->report.type = HOGPD_BOOT_MOUSE_INPUT_REPORT;
                        }break;
                        // Normal report
                        case HOGPD_IDX_REPORT_VAL:
                        {
                            report_ind->report.type = HOGPD_REPORT;
                        }break;

                        default:
                        {
                            ASSERT_ERR(0);
                        }break;
                    }

                    ke_msg_send(report_ind);

                    p_hogpd_env->op.operation = HOGPD_OP_REPORT_WRITE;
                }break;

                // Notification configuration update
                case HOGPD_IDX_BOOT_KB_IN_REPORT_NTF_CFG:
                case HOGPD_IDX_BOOT_MOUSE_IN_REPORT_NTF_CFG:
                case HOGPD_IDX_REPORT_NTF_CFG:
                {
                    uint16_t ntf_cfg = co_read16p(co_buf_data(p_data));
                    status = hogpd_ntf_cfg_ind_send(conidx, hid_idx, att_idx, report_idx, ntf_cfg);
                }break;

                default:
                {
                    status = 0;
                } break;
								
							}					
				}
				
				  // check if peer operation is over
        if(p_hogpd_env->op.operation == HOGPD_OP_NO)
        {
            //Send write response
					  gatt_srv_att_val_set_cfm(conidx, user_lid, token, status); // write cfm  modify
			
        }
        else
        {
            // go into operation busy state
             ke_state_set(TASK_GAPC + 2 + 1, state | HOGPD_OP_BUSY);
        }
    }
}

 //gattc_cmp_evt_handler
__STATIC void hogpd_cb_event_sent(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t status)
{
    if(status != 0)
    {
        LOGI("hogpd_cb_event_sent ,status :%d \r\n",status);
    }
    if(conidx == GAP_INVALID_CONIDX)
    {
        // Consider job done
       struct hogpd_env_tag *p_hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);
        if(p_hogpd_env != NULL)
        {
      // send report update response
        struct hogpd_report_upd_rsp *rsp = KE_MSG_ALLOC(HOGPD_REPORT_UPD_RSP,
                                                        TASK_APP, PRF_DST_TASK(HOGPD),
                                                         hogpd_report_upd_rsp);
        rsp->conidx = conidx;
        rsp->status = status;
        ke_msg_send(rsp);
        }
    }
}


 

/// Service callback hander
__STATIC const gatt_srv_cb_t hogpd_cb =
{
        .cb_event_sent    = hogpd_cb_event_sent,    //gattc_cmp_evt_handler
        .cb_att_read_get  = hogpd_cb_att_read_get,  //gattc_read_req_ind_handler
        .cb_att_event_get = NULL,
        .cb_att_info_get  = NULL,
        .cb_att_val_set   = hogpd_cb_att_val_set,  //gattc_write_req_ind_handler
};

__STATIC const hogpd_cb_t hogpd_msg_cb =
{
    .cb_hogpd_repord_upd_cmp = NULL,
};


/**
 ****************************************************************************************
 * @brief Initialization of the HOGPD module.
 * This function performs all the initializations of the Profile module.
 *  - Creation of database (if it's a service)
 *  - Allocation of profile required memory
 *  - Initialization of task descriptor to register application
 *      - Task State array
 *      - Number of tasks
 *      - Default task handler
 *
 * @param[out]    env        Collector or Service allocated environment data.
 * @param[in|out] start_hdl  Service start handle (0 - dynamically allocated), only applies for services.
 * @param[in]     app_task   Application task number.
 * @param[in]     sec_lvl    Security level (AUTH, EKS and MI field of @see enum attm_value_perm_mask)
 * @param[in]     param      Configuration parameters of profile collector or service (32 bits aligned)
 *
 * @return status code to know if profile initialization succeed or not.
 ****************************************************************************************
 */
 
 __STATIC uint16_t hogpd_init(prf_data_t *p_env, uint16_t *p_start_hdl, uint8_t sec_lvl, uint8_t user_prio,
                          struct hogpd_db_cfg *p_params, const hogpd_cb_t* p_cb)
{
	   //------------------ create the attribute database for the profile -------------------

    // DB Creation Status
    uint16_t status = GAP_ERR_NO_ERROR;
    uint8_t user_lid = GATT_INVALID_USER_LID;
	
	  struct hogpd_env_tag* hogpd_env = NULL;
    // Service content flag - Without Report Characteristics
    uint32_t cfg_flag[HOGPD_NB_HIDS_INST_MAX][(HOGPD_ATT_MAX/32) +1];
    // Start handle used to allocate service.
	    uint16_t shdl;
    // Total number of attributes
    uint8_t tot_nb_att = 0;
		uint8_t  cursor;
	
	  // array of service description used to allocate the service
    struct gatt_att16_desc * hids_db[HOGPD_NB_HIDS_INST_MAX];
	
	   // Service Instance Counter, Counter
    uint8_t  report_idx;
    // Report Char. Report Ref value
    struct hids_report_ref report_ref;
	
	
	   //-------------------- allocate memory required for the profile  ---------------------
    hogpd_env = (struct hogpd_env_tag* ) ke_malloc(sizeof(struct hogpd_env_tag), KE_MEM_ATT_DB);
		
    co_list_init(&(hogpd_env->wait_queue));
    // ensure that everything is initialized
    memset(hids_db, 0, sizeof(hids_db));
    memset(cfg_flag, 0, sizeof(cfg_flag));
    memset(hogpd_env, 0, sizeof(struct hogpd_env_tag));
		
			
	      #if (BLE_HL_MSG_API)
        if(p_cb == NULL)
        {
            p_cb = &(hogpd_msg_cb);
        }
        #endif // (BLE_HL_MSG_API)
	
	 // Check number of HID instances
    if ((p_params->hids_nb == 0) || (p_params->hids_nb > HOGPD_NB_HIDS_INST_MAX))
    {
        // Invalid number of service instances
        status = GAP_ERR_INVALID_PARAM;
    }
	
		
	      // register hogpd user
        status = gatt_user_srv_register(L2CAP_LE_MTU_MIN, user_prio, &hogpd_cb, &user_lid);
        LOGI("======== hogpd usr_ild:%d \r\n",user_lid);
        if(status != GAP_ERR_NO_ERROR) 
					 {
        // Invalid number of service instances
					status = GAP_ERR_INVALID_PARAM;
    }
		
		  // For each required HIDS instance
    for (cursor = 0; ((cursor < p_params->hids_nb) && (status == GAP_ERR_NO_ERROR)); cursor++)
    {
			   // Check number of Report Char. instances
        if (p_params->cfg[cursor].report_nb > HOGPD_NB_REPORT_INST_MAX)
        {
            // Too many Report Char. Instances
            status = GAP_ERR_INVALID_PARAM;
            break;
        }
				
        // retrieve features
        hogpd_env->svcs[cursor].features  = p_params->cfg[cursor].svc_features & HOGPD_CFG_MASK;
        hogpd_env->svcs[cursor].nb_report = p_params->cfg[cursor].report_nb;

        hids_db[cursor] = (struct gatt_att16_desc *) ke_malloc(HOGPD_ATT_MAX * sizeof(struct gatt_att16_desc), KE_MEM_NON_RETENTION);

        cfg_flag[cursor][0]             = HIDS_CFG_FLAG_MANDATORY_MASK;
        hogpd_env->svcs[cursor].nb_att += HIDS_MANDATORY_ATT_NB;

        // copy default definition of the HID attribute database
        memcpy(hids_db[cursor], hids_att_db, sizeof(struct gatt_att16_desc) * HOGPD_ATT_UNIQ_NB);
	
				
		       //--------------------------------------------------------------------
        // Compute cfg_flag[i] without Report Characteristics
        //--------------------------------------------------------------------
        if ((p_params->cfg[cursor].svc_features & HOGPD_CFG_MAP_EXT_REF) == HOGPD_CFG_MAP_EXT_REF)
        {
            cfg_flag[cursor][0]            |= HIDS_CFG_FLAG_MAP_EXT_MASK;
            hogpd_env->svcs[cursor].nb_att += HIDS_MAP_EXT_ATT_NB;
        }

        if ((p_params->cfg[cursor].svc_features & HOGPD_CFG_PROTO_MODE) == HOGPD_CFG_PROTO_MODE)
        {
            cfg_flag[cursor][0]            |= HIDS_CFG_FLAG_PROTO_MODE_MASK;
            hogpd_env->svcs[cursor].nb_att += HIDS_PROTO_MODE_ATT_NB;
        }

        if ((p_params->cfg[cursor].svc_features & HOGPD_CFG_KEYBOARD) == HOGPD_CFG_KEYBOARD)
        {
            cfg_flag[cursor][0]            |= HIDS_CFG_FLAG_KEYBOARD_MASK;
            hogpd_env->svcs[cursor].nb_att += HIDS_KEYBOARD_ATT_NB;

            if ((p_params->cfg[cursor].svc_features & HOGPD_CFG_BOOT_KB_WR) == HOGPD_CFG_BOOT_KB_WR)
            {
                // Adds write permissions on report
                hids_db[cursor][HOGPD_IDX_BOOT_KB_IN_REPORT_VAL].info |= (PROP(WR));
            }
        }

        if ((p_params->cfg[cursor].svc_features & HOGPD_CFG_MOUSE) == HOGPD_CFG_MOUSE)
        {
            cfg_flag[cursor][0]            |= HIDS_CFG_FLAG_MOUSE_MASK;
            hogpd_env->svcs[cursor].nb_att += HIDS_MOUSE_ATT_NB;

            if ((p_params->cfg[cursor].svc_features & HOGPD_CFG_BOOT_MOUSE_WR) == HOGPD_CFG_BOOT_MOUSE_WR)
            {
                // Adds write permissions on report
                hids_db[cursor][HOGPD_IDX_BOOT_MOUSE_IN_REPORT_VAL].info |= (PROP(WR));
            }
        }
		
	        // set report handle offset
        hogpd_env->svcs[cursor].report_hdl_offset = hogpd_env->svcs[cursor].nb_att;		

				
				
			    //--------------------------------------------------------------------
        // Update cfg_flag_rep[i] with Report Characteristics
        //--------------------------------------------------------------------
        for (report_idx = 0; report_idx < p_params->cfg[cursor].report_nb; report_idx++)
        {
            uint16_t perm = 0;
            uint16_t report_offset = HIDS_REPORT_NB_IDX*report_idx;

            // update config for current report
            cfg_flag[cursor][(HOGPD_IDX_REPORT_CHAR + report_offset) / 32]    |= (1 << ((HOGPD_IDX_REPORT_CHAR + report_offset) % 32));
            cfg_flag[cursor][(HOGPD_IDX_REPORT_VAL + report_offset) / 32]     |= (1 << ((HOGPD_IDX_REPORT_VAL + report_offset) % 32));
            cfg_flag[cursor][(HOGPD_IDX_REPORT_REP_REF + report_offset) / 32] |= (1 << ((HOGPD_IDX_REPORT_REP_REF + report_offset) % 32));
            hogpd_env->svcs[cursor].nb_att += HIDS_REPORT_MANDATORY_ATT_NB;

            // copy default definition of the HID report database
            memcpy(&(hids_db[cursor][HOGPD_IDX_REPORT_CHAR + report_offset]), &(hids_att_db[HOGPD_IDX_REPORT_CHAR]), sizeof(struct attm_desc) * HIDS_REPORT_NB_IDX);

            // according to the report type, update value property
            switch (p_params->cfg[cursor].report_char_cfg[report_idx] & HOGPD_CFG_REPORT_FEAT)
            {
                // Input Report
                case HOGPD_CFG_REPORT_IN:
                {
                    // add notification permission on report
                    perm = (PROP(RD) | (PROP(N)));
                    // Report Char. supports NTF => Client Characteristic Configuration Descriptor
                    cfg_flag[cursor][(HOGPD_IDX_REPORT_NTF_CFG + report_offset) / 32] |= (1 << ((HOGPD_IDX_REPORT_NTF_CFG + report_offset) % 32));
                    hogpd_env->svcs[cursor].nb_att += HIDS_REPORT_IN_ATT_NB;

                    // update feature flag
                    hogpd_env->svcs[cursor].features |= (HOGPD_CFG_REPORT_NTF_EN << report_idx);

                    // check if attribute value could be written
                    if ((p_params->cfg[cursor].report_char_cfg[report_idx] & HOGPD_CFG_REPORT_WR) == HOGPD_CFG_REPORT_WR)
                    {
                        perm |= (PROP(WR));
                    }
                } break;

                // Output Report
                case HOGPD_CFG_REPORT_OUT:
                {
                    perm = (PROP(RD) | (PROP(WR)| (PROP(WC))));
                } break;

                // Feature Report
                case HOGPD_CFG_REPORT_FEAT:
                {
                    perm = (PROP(RD) | (PROP(WR)));
                } break;

                default:
                {
                    status = PRF_ERR_INVALID_PARAM;
                } break;
            }

            hids_db[cursor][HOGPD_IDX_REPORT_VAL + (HIDS_REPORT_NB_IDX*report_idx)].info  = perm;
        }

        // increment total number of attributes to allocate.
        tot_nb_att += hogpd_env->svcs[cursor].nb_att;
    }

    // Check that attribute list can be allocated.
    if(status == GAP_ERR_NO_ERROR)
    {
    
			  status = gatt_db_handle_range_reserve(user_lid, tot_nb_att, p_start_hdl);
    }	
			

 // used start handle calculated when handle range reservation has been performed		
			  shdl = *p_start_hdl;
		    hogpd_env->start_hdl = *p_start_hdl;
				hogpd_env->hids_nb   = p_params->hids_nb;
    // Initialize the Report ID
				report_ref.report_id = 0;
		
		  for (cursor = 0; ((cursor < p_params->hids_nb) && (status == GAP_ERR_NO_ERROR)); cursor++)
    {
			 uint16_t handle;
				  // Add GAP service  modify
			  status = gatt_db_svc16_add(user_lid, sec_lvl, GATT_SVC_HID, HOGPD_IDX_NB,
                                       (uint8_t *)&cfg_flag, &(hids_att_db[0]), HOGPD_IDX_NB, &(shdl));
		
				// update start handle for next service
        shdl += hogpd_env->svcs[cursor].nb_att;
		
		
		
        // Set HID Information Char. Value
        if(status == GAP_ERR_NO_ERROR)
        {
            handle = hogpd_get_att_handle(hogpd_env, cursor, HOGPD_IDX_HID_INFO_VAL, 0);
            ASSERT_ERR(handle != ATT_INVALID_HDL);
					
					
            status = attm_att_set_value(handle, sizeof(struct hids_hid_info), 0, (uint8_t *)&p_params->cfg[cursor].hid_info);//modify
					
				           
        }
				
				   // Set Report External Ref value
        for(report_idx = 0 ; (status == GAP_ERR_NO_ERROR)
                              && (report_idx < p_params->cfg[cursor].report_nb) ; report_idx++)
        {
            // Save the Report ID
            report_ref.report_id = p_params->cfg[cursor].report_id[report_idx];
            // Set Report Type
            report_ref.report_type = (p_params->cfg[cursor].report_char_cfg[report_idx] & HOGPD_CFG_REPORT_FEAT);

            handle = hogpd_get_att_handle(hogpd_env, cursor, HOGPD_IDX_REPORT_REP_REF, report_idx);
            ASSERT_ERR(handle != ATT_INVALID_HDL);
            // Set value in the database
            status = attm_att_set_value(handle, sizeof(struct hids_report_ref), 0, (uint8_t *)&report_ref);   //modify 
        }


        // by default in Report protocol mode.
        hogpd_env->svcs[cursor].proto_mode = HOGP_REPORT_PROTOCOL_MODE;
						
				
			}		 
		
 //-------------------- Update profile task information  ---------------------
    if (status == GAP_ERR_NO_ERROR)
    {			
			
			  // allocate BASS required environment variable
						p_env->p_env 				  = (prf_hdr_t*) hogpd_env;
						p_env->prf_id         = TASK_ID_HOGPD;
            hogpd_env->start_hdl  = *p_start_hdl;
            hogpd_env->user_lid   = user_lid;
            hogpd_env->hids_nb    = p_params->hids_nb;
            hogpd_env->op_ongoing = false;
            hogpd_env->in_exe_op  = false;
            LOGI("===== start_hdl_%d ,att_nb:%d\r\n",hogpd_env->start_hdl,hogpd_env->hids_nb);
            co_list_init(&(hogpd_env->wait_queue));
		    memset(hogpd_env->state, 0, HOGPD_IDX_MAX);
            memcpy(hogpd_env->svcs, p_params->cfg,sizeof(hogpd_sv_cfg_t) * HOGPD_NB_HIDS_INST_MAX);
						hogpd_task_init(&(p_env->desc));
			
			for (cursor = 0; cursor < HOGPD_NB_HIDS_INST_MAX; cursor++)
			{
                 if(hids_db[cursor] != NULL)
                {
                    ke_free(hids_db[cursor]);
                }
				
			}
		
		}			
            
  if((status != GAP_ERR_NO_ERROR) && (user_lid != GATT_INVALID_USER_LID))
			{
        gatt_user_unregister(user_lid);
			}
 		
    return (status);
					
}
 
 


/**
 ****************************************************************************************
 * @brief Destruction of the HOGPD module - due to a reset for instance.
 * This function clean-up allocated memory (attribute database is destroyed by another
 * procedure)
 *
 * @param[in|out]    env        Collector or Service allocated environment data.
 ****************************************************************************************
 */
static uint16_t hogpd_destroy(prf_data_t *p_env, uint8_t reason)
{
     uint16_t status = GAP_ERR_NO_ERROR;
    struct hogpd_env_tag* hogpd_env = (struct hogpd_env_tag*) p_env->p_env;
    
    if(reason != PRF_DESTROY_RESET)
    {
        status = gatt_user_unregister(hogpd_env->user_lid);
    }
    
    if(status == GAP_ERR_NO_ERROR)
    {
        if(reason != PRF_DESTROY_RESET)
        {
            // remove buffer in wait queue
            while(!co_list_is_empty(&hogpd_env->wait_queue))
            {
                co_buf_t* p_buf = (co_buf_t*) co_list_pop_front(&hogpd_env->wait_queue);
                co_buf_release(p_buf);
            }
        }

        // free profile environment variables
        p_env->p_env = NULL;
        ke_free(hogpd_env);
    }
}

/**
 ****************************************************************************************
 * @brief Handles Connection creation
 *
 * @param[in|out]    env        Collector or Service allocated environment data.
 * @param[in]        conidx     Connection index
 ****************************************************************************************
 */
static void hogpd_create(prf_data_t *p_env, uint8_t conidx, const gap_con_param_t* p_con_param)
{
    /* Nothing to do */
}

/**
 ****************************************************************************************
 * @brief Handles Disconnection
 *
 * @param[in|out]    env        Collector or Service allocated environment data.
 * @param[in]        conidx     Connection index
 * @param[in]        reason     Detach reason
 ****************************************************************************************
 */
static void hogpd_cleanup(prf_data_t* p_env, uint8_t conidx, uint16_t reason)
{
    struct hogpd_env_tag* hogpd_env = (struct hogpd_env_tag*) p_env->p_env;
    uint8_t svc_idx;
    ASSERT_ERR(conidx < BLE_CONNECTION_MAX);

    // Reset the notification configuration to ensure that no notification will be sent on
    // a disconnected link
    for (svc_idx = 0; svc_idx < hogpd_env->hids_nb; svc_idx++)
    {
        hogpd_env->svcs[svc_idx].ntf_cfg[conidx] = 0;
    }
}

/*
 * GLOBAL VARIABLE DEFINITIONS
 ****************************************************************************************
 */

/// HOGPD Task interface required by profile manager
const prf_task_cbs_t hogpd_itf =
{
	 .cb_init		  =   (prf_init_cb) hogpd_init,
     .cb_destroy 	  =   hogpd_destroy,
     .cb_con_create 	  =   hogpd_create,
     .cb_con_cleanup 	=   hogpd_cleanup,
     .cb_con_upd       = NULL,
};

/*
 * GLOBAL FUNCTIONS DEFINITIONS
 ****************************************************************************************
 */

const struct prf_task_cbs* hogpd_prf_itf_get(void)
{
   return &hogpd_itf;
}

uint16_t hogpd_get_att_handle(struct hogpd_env_tag* hogpd_env, uint8_t svc_idx, uint8_t att_idx, uint8_t report_idx)
{
    uint16_t handle  = GATT_INVALID_HDL;
    uint8_t i = 0;

    // Sanity check
    if((svc_idx < hogpd_env ->hids_nb) && (att_idx < HOGPD_IDX_NB)
           && ((att_idx < HOGPD_ATT_UNIQ_NB) || (report_idx < hogpd_env->svcs[svc_idx].nb_report)))
    {
        handle = hogpd_env->start_hdl;

        for(i = 0 ; i < svc_idx ; i++)
        {
            // update start handle for next service - only useful if multiple service, else not used.
            handle +=  hogpd_env->svcs[i].nb_att;
        }

        // increment index according to expected index
        if(att_idx < HOGPD_ATT_UNIQ_NB)
        {
            handle += att_idx;

            // check if Keyboard feature active
            if((hogpd_env->svcs[svc_idx].features & HOGPD_CFG_KEYBOARD) == 0)
            {
               if(att_idx > HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL)
               {
                   handle -= HIDS_KEYBOARD_ATT_NB;
               }
               // Error Case
               else if ((att_idx >= HOGPD_IDX_BOOT_KB_IN_REPORT_CHAR)
                       && (att_idx <= HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL))
               {
                   handle = GATT_INVALID_HDL;
               }
            }

            // check if Mouse feature active
            if((hogpd_env->svcs[svc_idx].features & HOGPD_CFG_MOUSE) == 0)
            {
               if(att_idx > HOGPD_IDX_BOOT_MOUSE_IN_REPORT_NTF_CFG)
               {
                   handle -= HIDS_MOUSE_ATT_NB;
               }
               // Error Case
               else if ((att_idx >= HOGPD_IDX_BOOT_MOUSE_IN_REPORT_CHAR)
                       && (att_idx <= HOGPD_IDX_BOOT_MOUSE_IN_REPORT_NTF_CFG))
               {
                   handle = GATT_INVALID_HDL;
               }
            }

            // check if Protocol Mode feature active
            if((hogpd_env->svcs[svc_idx].features & HOGPD_CFG_PROTO_MODE) == 0)
            {
               if(att_idx > HOGPD_IDX_PROTO_MODE_VAL)
               {
                   handle -= HIDS_PROTO_MODE_ATT_NB;
               }
               // Error Case
               else if ((att_idx >= HOGPD_IDX_PROTO_MODE_CHAR)
                       && (att_idx <= HOGPD_IDX_PROTO_MODE_VAL))
               {
                   handle = GATT_INVALID_HDL;
               }
            }

            // check if Ext Ref feature active
            if((hogpd_env->svcs[svc_idx].features & HOGPD_CFG_MAP_EXT_REF) == 0)
            {
               if(att_idx > HOGPD_IDX_REPORT_MAP_EXT_REP_REF)
               {
                   handle -= HIDS_MAP_EXT_ATT_NB;
               }
               else if(att_idx > HOGPD_IDX_INCL_SVC)
               {
                   handle -= 1;
               }
               // Error Case
               else if ((att_idx == HOGPD_IDX_INCL_SVC)
                       || (att_idx == HOGPD_IDX_REPORT_MAP_EXT_REP_REF))
               {
                   handle = GATT_INVALID_HDL;
               }
            }
        }
        else
        {
            handle += hogpd_env->svcs[svc_idx].report_hdl_offset;

            // increment attribute handle with other reports
            for(i = 0 ; i < report_idx; i++)
            {
                handle += HIDS_REPORT_MANDATORY_ATT_NB;
                // check if it's a Report input
                if((hogpd_env->svcs[svc_idx].features & (HOGPD_CFG_REPORT_NTF_EN << i)) != 0)
                {
                    handle += HIDS_REPORT_IN_ATT_NB;
                }
            }

            // Error check
            if((att_idx == HOGPD_IDX_REPORT_NTF_CFG)
                    && ((hogpd_env->svcs[svc_idx].features & (HOGPD_CFG_REPORT_NTF_EN << report_idx)) != 0))
            {
                handle = GATT_INVALID_HDL;
            }
            else
            {
                // update handle cursor
                handle += att_idx - HOGPD_ATT_UNIQ_NB;
            }
        }
    }

    return handle;
}

uint8_t hogpd_get_att_idx( struct hogpd_env_tag* hogpd_env, uint16_t handle, uint8_t *svc_idx, uint8_t *att_idx, uint8_t *report_idx)
{
    uint16_t hdl_cursor = hogpd_env->start_hdl;
    uint8_t status = PRF_APP_ERROR;

    // invalid index
    *att_idx = HOGPD_IDX_NB;

    // Browse list of services
    // handle must be greater than current index
    for(*svc_idx = 0 ; (*svc_idx < hogpd_env->hids_nb) && (handle >= hdl_cursor) ; (*svc_idx)++)
    {
        // check if handle is on current service
        if(handle >= (hdl_cursor + hogpd_env->svcs[*svc_idx].nb_att))
        {
            hdl_cursor += hogpd_env->svcs[*svc_idx].nb_att;
            continue;
        }

        // if we are here, we are sure that handle is valid
        status = GAP_ERR_NO_ERROR;
        *report_idx = 0;

        // check if handle is in reports or not
        if(handle < (hdl_cursor + hogpd_env->svcs[*svc_idx].report_hdl_offset))
        {
            if(handle == hdl_cursor)
            {
                *att_idx = HOGPD_IDX_SVC;
                break;
            }

            // check if Ext Ref feature active
            if((hogpd_env->svcs[*svc_idx].features & HOGPD_CFG_MAP_EXT_REF) != 0)
            {
                hdl_cursor += 1;
                if(handle == hdl_cursor)
                {
                    *att_idx = HOGPD_IDX_INCL_SVC;
                    break;
                }
            }

            // check if handle is in mandatory range
            hdl_cursor += HIDS_MANDATORY_ATT_NB;
            if(handle <= hdl_cursor)
            {
                *att_idx = HOGPD_IDX_REPORT_MAP_VAL - (hdl_cursor - handle - 1);
                break;
            }

            // check if Ext Ref feature active
            if((hogpd_env->svcs[*svc_idx].features & HOGPD_CFG_MAP_EXT_REF) != 0)
            {
                hdl_cursor += 1;
                if(handle == hdl_cursor)
                {
                    *att_idx = HOGPD_IDX_REPORT_MAP_EXT_REP_REF;
                    break;
                }
            }

            // check if Protocol Mode feature active
            if((hogpd_env->svcs[*svc_idx].features & HOGPD_CFG_PROTO_MODE) != 0)
            {
                hdl_cursor += HIDS_PROTO_MODE_ATT_NB;
                if(handle <= hdl_cursor)
                {
                    *att_idx = HOGPD_IDX_PROTO_MODE_VAL - (hdl_cursor - handle - 1);
                    break;
                }
            }

            // check if Keyboard feature active
            if((hogpd_env->svcs[*svc_idx].features & HOGPD_CFG_KEYBOARD) != 0)
            {
                hdl_cursor += HIDS_KEYBOARD_ATT_NB;
                if(handle <= hdl_cursor)
                {
                    *att_idx = HOGPD_IDX_BOOT_KB_OUT_REPORT_VAL - (hdl_cursor - handle - 1);
                    break;
                }
            }

            // check if Mouse feature active
            if((hogpd_env->svcs[*svc_idx].features & HOGPD_CFG_MOUSE) != 0)
            {
                hdl_cursor += HIDS_MOUSE_ATT_NB;
                if(handle <= hdl_cursor)
                {
                    *att_idx = HOGPD_IDX_BOOT_MOUSE_IN_REPORT_NTF_CFG - (hdl_cursor - handle - 1);
                    break;
                }
            }

            // not expected
            ASSERT_ERR(0);
        }
        else
        {
            // add handle offset
            hdl_cursor += hogpd_env->svcs[*svc_idx].report_hdl_offset;

            for(*report_idx = 0 ; (*report_idx < hogpd_env->svcs[*svc_idx].nb_report) ; (*report_idx)++)
            {
                hdl_cursor += HIDS_REPORT_MANDATORY_ATT_NB;
                if(handle <= hdl_cursor)
                {
                    *att_idx = HOGPD_IDX_REPORT_REP_REF - (hdl_cursor - handle - 1);
                    break;
                }

                if((hogpd_env->svcs[*svc_idx].features & (HOGPD_CFG_REPORT_NTF_EN << *report_idx)) != 0)
                {
                    hdl_cursor += HIDS_REPORT_IN_ATT_NB;
                    if(handle == hdl_cursor)
                    {
                        *att_idx = HOGPD_IDX_REPORT_NTF_CFG;
                        break;
                    }
                }
            }

            // not expected
            ASSERT_ERR(*att_idx != HOGPD_IDX_NB);
        }
        // loop not expected here
        break;
    }

    return (status);
}


uint8_t hogpd_ntf_send(uint8_t conidx, const struct hogpd_report_info* report)
{
    struct hogpd_env_tag* hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);
    uint8_t  status = GAP_ERR_NO_ERROR;
    uint16_t handle = GATT_INVALID_HDL;
    uint8_t  att_idx = HOGPD_IDX_NB;
    uint16_t max_report_len= 0;
    uint16_t feature_mask = 0;
    uint8_t exp_prot_mode = 0;

    // According to the report type retrieve:
    // - Attribute index
    // - Attribute max length
    // - Feature to use
    // - Expected protocol mode
    switch(report->type)
    {
        // An Input Report
        case HOGPD_REPORT:
        {
            att_idx = HOGPD_IDX_REPORT_VAL;
            max_report_len = HOGPD_REPORT_MAX_LEN;
            feature_mask = HOGPD_CFG_REPORT_NTF_EN << report->idx;
            exp_prot_mode = HOGP_REPORT_PROTOCOL_MODE;
        }break;
        // Boot Keyboard input report
        case HOGPD_BOOT_KEYBOARD_INPUT_REPORT:
        {
            att_idx = HOGPD_IDX_BOOT_KB_IN_REPORT_VAL;
            max_report_len = HOGPD_BOOT_REPORT_MAX_LEN;
            feature_mask = HOGPD_CFG_KEYBOARD;
            exp_prot_mode = HOGP_BOOT_PROTOCOL_MODE;
        }break;
        // Boot Mouse input report
        case HOGPD_BOOT_MOUSE_INPUT_REPORT:
        {
            att_idx = HOGPD_IDX_BOOT_MOUSE_IN_REPORT_VAL;
            max_report_len = HOGPD_BOOT_REPORT_MAX_LEN;
            feature_mask = HOGPD_CFG_MOUSE;
            exp_prot_mode = HOGP_BOOT_PROTOCOL_MODE;
        }break;

        default: /* Nothing to do */ break;
    }

    handle = hogpd_get_att_handle(hogpd_env, report->hid_idx, att_idx, report->idx);

    // check if attribute is found
    if(handle == GATT_INVALID_HDL)
    {
        // check if it's an unsupported feature
        if((feature_mask != 0) && (report->hid_idx < hogpd_env->hids_nb)
                && (report->idx < hogpd_env->svcs[report->hid_idx].nb_report)
                && ((hogpd_env->svcs[report->hid_idx].features & feature_mask) == 0))
        {
            status = PRF_ERR_FEATURE_NOT_SUPPORTED;
        }
        // or an invalid param
        else
        {
            status = PRF_ERR_INVALID_PARAM;
        }
    }
    // check if length is valid
    else if(report->length > max_report_len)
    {
        status = PRF_ERR_UNEXPECTED_LEN;
    }
    // check if notification is enabled
    else if ((hogpd_env->svcs[report->hid_idx].ntf_cfg[conidx] & feature_mask) == 0)
    {
        status = PRF_ERR_NTF_DISABLED;
    }
    // check if protocol mode is valid
    else if((hogpd_env->svcs[report->hid_idx].proto_mode != exp_prot_mode)
            && ((hogpd_env->svcs[report->hid_idx].features & HOGPD_CFG_PROTO_MODE) != 0))
    {
        status = PRF_ERR_REQ_DISALLOWED;
    }

    if(status == GAP_ERR_NO_ERROR)
    {
		//	GATT SEND notification 
			 co_buf_t* p_buf = NULL;
				uint32_t conidx_bf = 0;
				uint16_t status = co_buf_alloc(&p_buf, GATT_BUFFER_HEADER_LEN, 1, GATT_BUFFER_TAIL_LEN);
			    if(status == CO_BUF_ERR_NO_ERROR)
    {
        hogpd_buf_meta_t* p_buf_meta = (hogpd_buf_meta_t*) co_buf_metadata(p_buf);
        p_buf_meta->conidx          = GAP_INVALID_CONIDX;
        p_buf_meta->svc_idx         = report->hid_idx;
        p_buf_meta->handle          = handle;
	     memcpy(co_buf_data(p_buf), report->value,  co_buf_data_len(p_buf));
        // put event on wait queue
        co_list_push_back(&(hogpd_env->wait_queue), &(p_buf->hdr));
			
			   status = gatt_srv_event_mtp_send(conidx_bf, hogpd_env->user_lid,
                                                 (p_buf_meta->conidx == GAP_INVALID_CONIDX), GATT_NOTIFY,
                                                 p_buf_meta->handle, p_buf, true);
			

    }
			   else
    {
        status = GAP_ERR_INSUFF_RESOURCES;
    }
    return (status);
			
			
			
			
    }

    return (status);
}

uint8_t hogpd_ntf_cfg_ind_send( uint8_t conidx, uint8_t svc_idx, uint8_t att_idx, uint8_t report_idx, uint16_t ntf_cfg)
{
    // Status
    uint8_t status = GAP_ERR_NO_ERROR;
    uint16_t mask = 0;

    struct hogpd_env_tag* hogpd_env = PRF_ENV_GET_TAG(HOGPD, hogpd);

    // set notification config update mask
    switch(att_idx)
    {
        // An Input Report
        case HOGPD_IDX_REPORT_NTF_CFG:
        {
            mask = HOGPD_CFG_REPORT_NTF_EN << report_idx;
        }break;
        // Boot Keyboard input report
        case HOGPD_IDX_BOOT_KB_IN_REPORT_NTF_CFG:
        {
            mask = HOGPD_CFG_KEYBOARD;
        }break;
        // Boot Mouse input report
        case HOGPD_IDX_BOOT_MOUSE_IN_REPORT_NTF_CFG:
        {
            mask = HOGPD_CFG_MOUSE;
        }break;

        default:
        {
            ASSERT_ERR(0);
        }break;
    }

    // Stop notification
    if (ntf_cfg == PRF_CLI_STOP_NTFIND)
    {
        hogpd_env->svcs[svc_idx].ntf_cfg[conidx] &= ~mask;
    }
    // Start notification
    else if(ntf_cfg == PRF_CLI_START_NTF)
    {
        hogpd_env->svcs[svc_idx].ntf_cfg[conidx] |= mask;
    }
    // Provided value is incorrect
    else
    {
        status = PRF_APP_ERROR;
    }


    // inform application about updated notification configuration
    if(status == GAP_ERR_NO_ERROR)
    {
        // Allocate the GATT notification message
        struct hogpd_ntf_cfg_ind *ntf_cfg_ind = KE_MSG_ALLOC(HOGPD_NTF_CFG_IND,
                                                   TASK_APP,
                                                    prf_src_task_get(TASK_ID_HOGPD),
                                                    hogpd_ntf_cfg_ind);

        // Fill in the parameter structure
        ntf_cfg_ind->conidx = conidx;

        for(svc_idx = 0 ; svc_idx < HOGPD_NB_HIDS_INST_MAX; svc_idx++)
        {
            ntf_cfg_ind->ntf_cfg[svc_idx] = hogpd_env->svcs[svc_idx].ntf_cfg[conidx];
        }

        // send indication to application
        ke_msg_send(ntf_cfg_ind);
    }

    return (status);
}

//#endif /* BLE_HID_DEVICE */
/// @} HOGPD
