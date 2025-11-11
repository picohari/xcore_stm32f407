/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : config.h
  * @brief          : Application configuration for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __CONFIG_H
#define __CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/

/* USER CODE BEGIN Private defines */

/* Version string provided by makefile (shows git description tag on current branch) */
#define VERSION_STRING      VERSION
#define VERSION_STRING_LONG VERSION " built on " __DATE__ " " __TIME__


/* Read out UUID codes */
#define STM32_UUID         ((uint32_t *)0x1FFF7A10)       // F4

/* Read out FLASH size */
#define STM32_UUID_FLASH   ((uint32_t *)0x1FFF7A22)       // F4

/* Read out chip case form */
#define STM32_UUID_PACK		 ((uint32_t *)0x1FFF7BF0)       // F4

/**
* The IP Adresses of the system 
*/

/* Static IP Address */
#define IP_ADDR0        (uint8_t) 192
#define IP_ADDR1        (uint8_t) 168
#define IP_ADDR2        (uint8_t) 0
#define IP_ADDR3        (uint8_t) 164

/* Gateway IP Address */
#define GW_ADDR0        (uint8_t) 192
#define GW_ADDR1        (uint8_t) 168
#define GW_ADDR2        (uint8_t) 0
#define GW_ADDR3        (uint8_t) 1
   
/* Netmask */
#define NETMASK_ADDR0   (uint8_t) 255
#define NETMASK_ADDR1   (uint8_t) 255
#define NETMASK_ADDR2   (uint8_t) 255
#define NETMASK_ADDR3   (uint8_t) 0


/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __CONFIG_H */
