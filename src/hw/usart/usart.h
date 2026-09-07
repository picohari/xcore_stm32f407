/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.h
  * @brief   This file contains all the function prototypes for
  *          the usart.c file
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
#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "config.h"
#include "cmsis_os2.h"
//#include "FreeRTOS.h"
//#include "queue.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart3;
extern DMA_HandleTypeDef hdma_usart1_rx;

/* USER CODE BEGIN Private defines */
#define QUEUE_LENGTH      16
#define QUEUE_ITEM_SIZE   sizeof(uint8_t)

/* USER CODE END Private defines */

void MX_DMA_Init(void);
void MX_USART1_Init(void);
void MX_USART3_Init(void);

/* USER CODE BEGIN Prototypes */
//extern xQueueHandle xRxQueue;
extern osMessageQueueId_t xRxQueue;

//void USARTx_IRQHandler(void);


/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */

