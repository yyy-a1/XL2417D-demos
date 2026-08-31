#ifndef __XC_GATT_SERVER_API_H__
#define __XC_GATT_SERVER_API_H__

#include "gatt_db.h"        // GATT Database access
#include "gatt.h"
#include "co_buf.h"
#include "rwble_hl_error.h"



enum gatt_err
{
    /// No error
    GATT_NO_ERROR    = 0x00,
};

enum gatt_switch
{
    GATT_DISABLE        = 0,
    GATT_ENABLE         = 1
};
/**
 ****************************************************************************************
 * @brief Command used to register a GATT user. This must be done prior to any GATT
 *        procedure execution.
 *
 *        A GATT server can manipulate local attribute database and initiate server
 *        procedures. It shall be able to handle all server initiated events
 *
 *        Same module can register multiple GATT users.
 *
 * @param[in]  pref_mtu     Preferred MTU for attribute exchange.
 * @param[in]  prio_level   User attribute priority level
 * @param[in]  p_cb         Pointer to set of callback functions to be used for communication
 *                          with the GATT server user
 * @param[out] p_user_lid   Pointer where GATT user local identifier will be set
 *
 * @return Status of the function execution (@see enum hl_err)
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_user_srv_register(uint16_t pref_mtu, uint8_t prio_level, const gatt_srv_cb_t* p_cb, uint8_t* p_user_lid);

/**
 ****************************************************************************************
 * @brief Command used to add a service into local attribute database.
 *
 *        If start handle is set to zero (invalid attribute handle), GATT looks for a
 *        free handle block matching with number of attributes to reserve.
 *        Else, according to start handle, GATT checks if attributes to reserve are
 *        not overlapping part of existing database.
 *
 *        An added service is automatically visible for peer device.
 *
 *        @note First attribute in attribute array must be a Primary or a Secondary service
 *
 * @param[in]     user_lid     GATT User Local identifier
 * @param[in]     info         Service Information bit field (@see enum gatt_svc_info_bf)
 * @param[in]     p_uuid       Pointer to service UUID (LSB first)
 * @param[in]     nb_att       Number of attribute(s) in service
 * @param[in]     p_att_mask   Pointer to mask of attribute to insert in database:
 *                               - If NULL insert all attributes
 *                               - If bit set to 1: attribute inserted
 *                               - If bit set to 0: attribute not inserted
 * @param[in]     p_atts       Pointer to List of attribute description present in service.
 * @param[in]     nb_att_rsvd  Number of attribute(s) reserved for the service (shall be equals or greater nb_att)
 *                             Prevent any services to be inserted between start_hdl and (start_hdl + nb_att_rsvd -1)
 * @param[in|out] p_start_hdl  Pointer to Service Start Handle (0 = chosen by GATT module)
 *                             Pointer updated with service start handle associated to
 *                             created service.
 *
 * @return Status of the function execution (@see enum hl_err)
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_service_add(uint8_t user_lid, uint8_t info, const uint8_t* p_uuid, uint8_t nb_att, const uint8_t* p_att_mask,
                         const gatt_att_desc_t* p_atts, uint8_t nb_att_rsvd, uint16_t* p_start_hdl);

/**
 ****************************************************************************************
 * @brief Command used to add a service into local attribute database.
 *
 *        Service and attributes UUIDs in service must be 16-bit
 *
 *        If start handle is set to zero (invalid attribute handle), GATT looks for a
 *        free handle block matching with number of attributes to reserve.
 *        Else, according to start handle, GATT checks if attributes to reserve are
 *        not overlapping part of existing database.
 *
 *        An added service is automatically visible for peer device.
 *
 *        @note First attribute in attribute array must be a Primary or a Secondary service
 *
 * @param[in]     user_lid     GATT User Local identifier
 * @param[in]     info         Service Information bit field (@see enum gatt_svc_info_bf)
 * @param[in]     uuid16       Service UUID (16-bit UUID - LSB First)
 * @param[in]     nb_att       Number of attribute(s) in service
 * @param[in]     p_att_mask   Pointer to mask of attribute to insert in database:
 *                               - If NULL insert all attributes
 *                               - If bit set to 1: attribute inserted
 *                               - If bit set to 0: attribute not inserted
 * @param[in]     p_atts       Pointer to List of attribute (with 16-bit uuid) description present in service.
 * @param[in]     nb_att_rsvd  Number of attribute(s) reserved for the service (shall be equals or greater nb_att)
 *                             Prevent any services to be inserted between start_hdl and (start_hdl + nb_att_rsvd - 1)
 * @param[in|out] p_start_hdl  Pointer to Service Start Handle (0 = chosen by GATT module)
 *                             Pointer updated with service start handle associated to
 *                             created service.
 *
 * @return Status of the function execution (@see enum hl_err)
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_service16_add(uint8_t user_lid, uint8_t info, uint16_t uuid16, uint8_t nb_att, const uint8_t* p_att_mask,
                         const gatt_att16_desc_t* p_atts, uint8_t nb_att_rsvd, uint16_t* p_start_hdl);
                                         
/**
 ****************************************************************************************
 * @brief Command used to remove a service from local attribute database.
 *
 *        Only GATT user responsible of service can remove it.
 *
 * @param[in]  user_lid     GATT User Local identifier
 * @param[in]  start_hdl    Service Start Handle
 *
 * @return Status of the function execution (@see enum hl_err)
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_service_remove(uint8_t user_lid, uint16_t start_hdl);

/**
 ****************************************************************************************
 * @brief Command used by a GATT server user to send notifications 
 *
 *        Since user is not aware of MTU size of the bearer used for attribute
 *        transmission it cannot be considered reliable. If size of the data buffer is too
 *        big, data is truncated to max supported length.
 *
 *        Wait for @see cb_event_sent execution before starting a new procedure
 *
 * @param[in]  conidx       Connection index
 * @param[in]  user_lid     GATT User Local identifier
 * @param[in]  dummy        Dummy parameter whose meaning is upper layer dependent and
 *                          which is returned in command complete.
 * @param[in]  hdl          Attribute handle
 * @param[in]  length       Value length
 * @param[in]  p_value      Pointer to Value to transmit
 * 
 * @return Status of the function execution (@see enum hl_err)
 *         Consider status only if an error occurs; else wait for execution completion
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_srv_notify(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                uint16_t length, const uint8_t *p_value);

/**
 ****************************************************************************************
 * @brief Command used by a GATT server user to send indication 
 *
 *        Since user is not aware of MTU size of the bearer used for attribute
 *        transmission it cannot be considered reliable. If size of the data buffer is too
 *        big, data is truncated to max supported length.
 *
 *        Wait for @see cb_event_sent execution before starting a new procedure
 *
 * @param[in]  conidx       Connection index
 * @param[in]  user_lid     GATT User Local identifier
 * @param[in]  dummy        Dummy parameter whose meaning is upper layer dependent and
 *                          which is returned in command complete.
 * @param[in]  hdl          Attribute handle
 * @param[in]  length       Value length
 * @param[in]  p_value      Pointer to Value to transmit
 * 
 * @return Status of the function execution (@see enum hl_err)
 *         Consider status only if an error occurs; else wait for execution completion
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_srv_indicate(uint8_t conidx, uint8_t user_lid, uint16_t dummy, uint16_t hdl,
                                uint16_t length, const uint8_t *p_value);

/**
 ****************************************************************************************
 * @brief Upper layer provide attribute value requested by GATT Layer for a read procedure
 *        If rejected, value is not used.
 *
 * @param[in]  conidx       Connection index
 * @param[in]  user_lid     GATT User Local identifier
 * @param[in]  token        Procedure token provided in corresponding callback
 * @param[in]  status       Status of attribute value get (@see enum hl_err)
 * @param[in]  att_length   Complete Length of the attribute value
 * @param[in]  length       Value length
 * @param[in]  p_value      Pointer to buffer attribute data
 *                  
 *
 * @return Status of the function execution (@see enum hl_err)
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_srv_read_cfm(uint8_t conidx, uint8_t user_lid, uint16_t token, uint16_t status,
                                   uint16_t att_length, uint16_t length, const uint8_t *p_value);

/**
 ****************************************************************************************
 * @brief Upper layer provide status of attribute value modification by GATT server user.
 *        Confirmation server user when an attribute value has been written by a
 *        peer device.
 *
 * @param[in]  conidx       Connection index
 * @param[in]  user_lid     GATT User Local identifier
 * @param[in]  token        Procedure token provided in corresponding callback
 * @param[in]  status       Status of attribute value set (@see enum hl_err)
 *
 * @return Status of the function execution (@see enum hl_err)
 ****************************************************************************************
 */
uint16_t xc_ble_gatt_srv_write_cfm(uint8_t conidx, uint8_t user_lid, uint16_t token, uint16_t status);

#endif // __XC_GATT_SERVER_API_H__



