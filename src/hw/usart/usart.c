/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
/* Includes ------------------------------------------------------------------*/
#include "usart.h"

#include <stdio.h>
//#include "cmsis_os2.h"


#include "log.h"

/* USER CODE BEGIN 0 */
xQueueHandle   rx_char_queue;     /* queues the received character from ISR */
//osMessageQueueId_t rx_char_queue;
uint8_t rx_byte;

/* USER CODE END 0 */

UART_HandleTypeDef huart3;

/* USART3 init function */

void MX_USART3_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate      = 115200;
  huart3.Init.WordLength    = UART_WORDLENGTH_8B;
  huart3.Init.StopBits      = UART_STOPBITS_1;
  huart3.Init.Parity        = UART_PARITY_NONE;
  huart3.Init.Mode          = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl     = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling  = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* Switch interrupt on (direct feed into rx_buffer */
  //__HAL_UART_ENABLE_IT(&huart3, UART_IT_RXNE);    // enable interrupt
  HAL_NVIC_SetPriority(USART3_IRQn, configLIBRARY_LOWEST_INTERRUPT_PRIORITY, 1);
  HAL_NVIC_EnableIRQ(USART3_IRQn);
  HAL_UART_Receive_IT(&huart3, &rx_byte, 1);      // receive 1 byte

  /* Set stdout buffer to 0 for immediate output of printf via _write() */
  setbuf(stdout, NULL);

  /* Initalize char receive queue */
  //rx_char_queue = osMessageQueueNew(QUEUE_LENGTH, QUEUE_ITEM_SIZE, NULL);
  rx_char_queue = xQueueCreate(QUEUE_ITEM_SIZE, 1);

  /* USER CODE END USART3_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance == USART3)
  {
  /* USER CODE BEGIN USART3_MspInit 0 */

  /* USER CODE END USART3_MspInit 0 */
    /* USART3 clock enable */
    __HAL_RCC_USART3_CLK_ENABLE();

    __HAL_RCC_GPIOC_CLK_ENABLE();
    /**USART3 GPIO Configuration
    PC10     ------> USART3_TX
    PC11     ------> USART3_RX
    */
    GPIO_InitStruct.Pin       = GPIO_PIN_10;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART3;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = GPIO_PIN_11;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART3;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /* USER CODE BEGIN USART3_MspInit 1 */

  /* USER CODE END USART3_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance == USART3)
  {
  /* USER CODE BEGIN USART3_MspDeInit 0 */

  /* USER CODE END USART3_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART3_CLK_DISABLE();

    /**USART3 GPIO Configuration
    PC10     ------> USART3_TX
    PC11     ------> USART3_RX
    */
    HAL_GPIO_DeInit(GPIOC, GPIO_PIN_10|GPIO_PIN_11);

  /* USER CODE BEGIN USART3_MspDeInit 1 */

  /* USER CODE END USART3_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

//void USARTx_IRQHandler(void)
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART3) {
    // We handle RX here, but TX is handled by HAL_UART implementation...
    //int32_t const flag = __HAL_UART_GET_FLAG(&huart3, UART_FLAG_RXNE);
    //int32_t const it_source = __HAL_UART_GET_IT_SOURCE(&huart3, UART_IT_RXNE);

    //if ((flag == SET) /* && (it_source != RESET) */ ) {
      
      // RX: Read data from data register
      char const c = (char)(huart3.Instance->DR & (uint8_t)0x00FF);

      static portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;

      /* Put the character in queue*/
      xQueueSendToBackFromISR(rx_char_queue, &c, &xHigherPriorityTaskWoken);

      portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
      
      // Put the character into CMSIS-RTOS2 message queue
      // NOTE: CMSIS-RTOS2 does *not* have FromISR variants — it is ISR-safe internally
      //osStatus_t status = osMessageQueuePut(rx_char_queue, &rx_byte, 0, 0);
      
      // Optional: you can request a context switch manually if needed
      // but CMSIS-RTOS2 handles it automatically on return from ISR
      //(void)status;  // suppress unused warning if not checked
      
      
      //LOG_DEBUG("RX: %c, %u %u", c, flag, it_source);
      
      HAL_UART_Receive_IT(&huart3, &rx_byte, 1);  // restart reception
        

    //} else {
      // TX as usual ...
      //HAL_UART_IRQHandler(&huart3);
    //}
  }
  

}
/* USER CODE END 1 */
