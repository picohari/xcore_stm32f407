/**
  ******************************************************************************
  * @file    fsmc.h
  * @brief   This file contains all the function prototypes for
  *          the flashdrive.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 DK6YF.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
#ifndef __FLASH_DRIVE_H
#define __FLASH_DRIVE_H

/* Includes ------------------------------------------------------------------*/
#include "config.h"

extern NAND_HandleTypeDef hnand1; 	/* NAND handle */


/* 
TODO:

CLE and ALE are inversed on the XCORE407I board, in original HAL library they are supposed to be fixed...

The defines for the HAL library code has been modified to match CXORE board. Here they are re-defined
for internal purpose and to give a little warning in the make process ...

Changed in file: stm32f4xx_hal_nand.h

*/
#ifdef CMD_AREA
#warning CMD_AREA redefined for XCORE, warning is okay !!
#undef CMD_AREA 
#define CMD_AREA                   (uint32_t)(1<<17)  /* A17 = CLE  high */
#endif

#ifdef ADDR_AREA
#warning ADDR_AREA redefined for XCORE, warning is okay !!
#undef ADDR_AREA
#define ADDR_AREA                  (uint32_t)(1<<16)  /* A16 = ALE high */
#endif


#define FMC_Bank2_3           FSMC_Bank2_3
#define FMC_Bank2_3_R_BASE    FSMC_Bank2_3_R_BASE
#define FMC_NAND_DEVICE       FSMC_NAND_DEVICE
#define FMC_NAND_BANK2        FSMC_NAND_BANK2
#define FMC_NAND_BANK3        FSMC_NAND_BANK3


void fsmc_init(void);





#endif /* __FLASH_DRIVE_H */
