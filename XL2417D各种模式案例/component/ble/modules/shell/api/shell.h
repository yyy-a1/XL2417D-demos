/*!
 * \file      shell.h
 *
 * \brief     The head file of shell.c
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 *
 *
 *
 *
 * \author     深圳市芯岭技术有限公司
 *
 * \author     ( xinlinggo.com )
 */

 /* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SHELL_H__
#define __SHELL_H__

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "xc6xxx.h"
#include "shell_handler.h"

/*------------------------------------------------------------------------------------
	                                     Macros
 -------------------------------------------------------------------------------------*/
#define XC_DATA_LEN                   64U

/*------------------------------------------------------------------------------------
	                                    TypeDef
 -------------------------------------------------------------------------------------*/
typedef enum
{
    XC_SHELL_CMD_RECV = 0,
    XC_SHELL_CMD_PROC
} eXC_Shell_Proc_state;

typedef struct
{
    char *cmd;
    eXC_Cmd_State (*fn)(eCMD_Type opt, int srgc, char *srgv[]);	
} XC_Cmd_Table_t;

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
	                                Exported Functions
 -------------------------------------------------------------------------------------*/
void xc_shell_test_case(void);

#ifdef __cplusplus
}
#endif

#endif /* __SHELL_H__ */  
