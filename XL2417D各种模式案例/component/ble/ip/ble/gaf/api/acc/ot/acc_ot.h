/**
 ****************************************************************************************
 *
 * @file acc_ot.h
 *
 * @brief Audio Content Control - Object Transfer - Definitions
 *
 * Copyright (C) RivieraWaves 2019-2020
 *
 ****************************************************************************************
 */

#ifndef ACC_OT_H_
#define ACC_OT_H_

/**
 ****************************************************************************************
 * @addtogroup ACC_OT Audio Content Control - Object Transfer
 * @{
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */

#include "acc.h"            // Audio Content Control Definitions

#if (GAF_ACC_OTS || GAF_ACC_OTC)
#include "otp.h"            // Object Transfer Profile Definitions
#endif //(GAF_ACC_OTS || GAF_ACC_OTC)

/// @}

#endif // ACC_OT_H_
