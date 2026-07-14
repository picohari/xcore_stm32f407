/**
  ******************************************************************************
  * @file    fsmc.c
  * @brief   Initialization of Flashdrive K9F1G08U0B on XCore board
  *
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

/* Includes ------------------------------------------------------------------*/
#include "fsmc.h"


NAND_HandleTypeDef hnand1; 	/* NAND handle */

void MX_FSMC_Init(void) 
{

	GPIO_InitTypeDef GPIO_Init_Structure; 

	/* Enable FSMC clock */
	__FSMC_CLK_ENABLE();

	/* Enable GPIOs clock */
	__GPIOD_CLK_ENABLE();
	__GPIOE_CLK_ENABLE();

	/*-- GPIO Configuration ------------------------------------------------------*/
	GPIO_Init_Structure.Mode       = GPIO_MODE_AF_PP;
	GPIO_Init_Structure.Pull 	   = GPIO_NOPULL;
	GPIO_Init_Structure.Speed      = GPIO_SPEED_FREQ_LOW;
  	GPIO_Init_Structure.Alternate  = GPIO_AF12_FSMC;

	/* D0->D3 NAND pin configuration  */
  	GPIO_Init_Structure.Pin   = GPIO_PIN_0  | GPIO_PIN_1  | GPIO_PIN_14 | GPIO_PIN_15;
	HAL_GPIO_Init(GPIOD, &GPIO_Init_Structure);

	/* D4->D7 NAND pin configuration  */
  	GPIO_Init_Structure.Pin   = GPIO_PIN_7  | GPIO_PIN_8  | GPIO_PIN_9  | GPIO_PIN_10;
	HAL_GPIO_Init(GPIOE, &GPIO_Init_Structure);

	/* RE/WE/CE/CLE/ALE NAND pin configuration  */
  	GPIO_Init_Structure.Pin   = GPIO_PIN_4  | GPIO_PIN_5  | GPIO_PIN_7 | GPIO_PIN_11 | GPIO_PIN_12;
	HAL_GPIO_Init(GPIOD, &GPIO_Init_Structure);

	/* R/B NAND pin configuration */
	GPIO_Init_Structure.Pin 	= GPIO_PIN_6;
	GPIO_Init_Structure.Speed   = GPIO_SPEED_FREQ_LOW;
	GPIO_Init_Structure.Pull 	= GPIO_PULLDOWN;
	GPIO_Init_Structure.Mode 	= GPIO_MODE_INPUT;
	HAL_GPIO_Init(GPIOD, &GPIO_Init_Structure);


	FMC_NAND_PCC_TimingTypeDef 		NAND_ComTiming; 		/* Common memory space timing */
	FMC_NAND_PCC_TimingTypeDef 		NAND_AttTiming; 		/* Attribute memory space timing */

	hnand1.Instance = FSMC_NAND_DEVICE;

	/* NAND device configuration */
	NAND_ComTiming.SetupTime 		= 0xf5;
	NAND_ComTiming.WaitSetupTime 	= 0xf3;
	NAND_ComTiming.HoldSetupTime 	= 0xf2;
	NAND_ComTiming.HiZSetupTime 	= 0xf5;

	NAND_AttTiming.SetupTime 		= 1;
	NAND_AttTiming.WaitSetupTime 	= 3;
	NAND_AttTiming.HoldSetupTime 	= 1;
	NAND_AttTiming.HiZSetupTime 	= 2;

	hnand1.Init.NandBank 			= FSMC_NAND_BANK2;
	hnand1.Init.Waitfeature 		= FSMC_NAND_PCC_WAIT_FEATURE_DISABLE;
	hnand1.Init.MemoryDataWidth 	= FSMC_NAND_PCC_MEM_BUS_WIDTH_8;
	hnand1.Init.EccComputation 		= FSMC_NAND_ECC_DISABLE;
	hnand1.Init.ECCPageSize 		= FSMC_NAND_ECC_PAGE_SIZE_512BYTE;

	hnand1.Init.TCLRSetupTime 	= 0xa1;
	hnand1.Init.TARSetupTime 	= 0x15;
/*
	hnand1.Info.BlockNbr 		= 0x04;
	hnand1.Info.BlockSize 		= 0x20;
	hnand1.Info.ZoneSize 		= 0x400;
	hnand1.Info.PageSize 		= 0x200;
	hnand1.Info.SpareAreaSize 	= 0x10;
*/
	/* NAND controller initialization */
	HAL_NAND_Init(&hnand1, &NAND_ComTiming, &NAND_AttTiming);

}

