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
#include "cmsis_os2.h"


/* USER CODE BEGIN 0 */

//xQueueHandle   xRxQueue;         /* queues the received character from ISR */
osMessageQueueId_t xRxQueue;

uint8_t uRxByte;

/* USER CODE END 0 */

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart1_rx;

/* USART1 init function */

/**
  * Enable DMA controller clock
  */
void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream2_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream2_IRQn);

}

void MX_USART1_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate      = 9600;
  huart1.Init.WordLength    = UART_WORDLENGTH_8B;
  huart1.Init.StopBits      = UART_STOPBITS_1;
  huart1.Init.Parity        = UART_PARITY_NONE;
  huart1.Init.Mode          = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl     = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling  = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USART1 interrupt Init */
  HAL_NVIC_SetPriority(USART1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);

  /* USER CODE END USART1_Init 2 */

}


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
  HAL_NVIC_SetPriority(USART3_IRQn, osPriorityLow, 1);
  HAL_NVIC_EnableIRQ(USART3_IRQn);
  HAL_UART_Receive_IT(&huart3, &uRxByte, 1);      // receive 1 byte

  /* Set stdout buffer to 0 for immediate output of printf via _write() */
  setbuf(stdout, NULL);

  /* Initalize char receive queue */
  xRxQueue = osMessageQueueNew(QUEUE_LENGTH, QUEUE_ITEM_SIZE, NULL);
  //xRxQueue = xQueueCreate(QUEUE_LENGTH, QUEUE_ITEM_SIZE);

  /* USER CODE END USART3_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  
  if(uartHandle->Instance == USART1)
  {
  /* USER CODE BEGIN USART1_MspInit 0 */

  /* USER CODE END USART1_MspInit 0 */
    /* USART1 clock enable */
    __HAL_RCC_USART1_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**USART1 GPIO Configuration
    PA10    ------> USART1_RX
    PB6     ------> USART1_TX
    */
    GPIO_InitStruct.Pin       = GPIO_PIN_10;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_NOPULL;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin       = GPIO_PIN_6;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* USART1 DMA Init */
    /* USART1_RX Init */
    hdma_usart1_rx.Instance                 = DMA2_Stream2;
    hdma_usart1_rx.Init.Channel             = DMA_CHANNEL_4;
    hdma_usart1_rx.Init.Direction           = DMA_PERIPH_TO_MEMORY;
    hdma_usart1_rx.Init.PeriphInc           = DMA_PINC_DISABLE;
    hdma_usart1_rx.Init.MemInc              = DMA_MINC_ENABLE;
    hdma_usart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
    hdma_usart1_rx.Init.MemDataAlignment    = DMA_MDATAALIGN_BYTE;
    hdma_usart1_rx.Init.Mode                = DMA_CIRCULAR;
    hdma_usart1_rx.Init.Priority            = DMA_PRIORITY_LOW;
    hdma_usart1_rx.Init.FIFOMode            = DMA_FIFOMODE_DISABLE;
    if (HAL_DMA_Init(&hdma_usart1_rx) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_LINKDMA(uartHandle, hdmarx, hdma_usart1_rx);

  /* USER CODE BEGIN USART1_MspInit 1 */

  /* USER CODE END USART1_MspInit 1 */
  }
  else if(uartHandle->Instance == USART3)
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
  if(uartHandle->Instance == USART1)
  {
    #if 0
  /* USER CODE BEGIN USART1_MspDeInit 0 */

  /* USER CODE END USART1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART1_CLK_DISABLE();

    /**USART1 GPIO Configuration
    PA10     ------> USART1_RX
    PB6     ------> USART1_TX
    */
    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_10);

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_6);

    /* USART1 DMA DeInit */
    HAL_DMA_DeInit(uartHandle->hdmarx);
  /* USER CODE BEGIN USART1_MspDeInit 1 */

  /* USER CODE END USART1_MspDeInit 1 */
  #endif
  }
  else if(uartHandle->Instance == USART3)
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

void HAL_UART_RxHalfCpltCallback(UART_HandleTypeDef* huart)
{
  #if 0
  if (huart->Instance == USART1) {

    if (huart == &huart1 && usart_ll_mbox_id != NULL) {
      
      void* d = (void*)1;
      
      osMessageQueuePut(usart_ll_mbox_id, &d, 0, 0);
    }

  }
  #endif
  (void)huart;  // suppress unused warning
}

//void USARTx_IRQHandler(void)
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) {

    #if 0
    if (huart == &huart1 && usart_ll_mbox_id != NULL) {
      
      void* d = (void*)1;
      
      osMessageQueuePut(usart_ll_mbox_id, &d, 0, 0);
    }
    #endif

    #if 0
    /*##-5- Send the received Buffer ###########################################*/  
    if(HAL_UART_Transmit(&huart1, (uint8_t*)aRxBuffer, RXBUFFERSIZE, 0xffff) != HAL_OK)
    {
        /* Transfer error in transmission process */
        Error_Handler();    
    }

    LOG_DEBUG("Rec: %s (%x)", aRxBuffer, aRxBuffer);

    HAL_UART_Receive_DMA(&huart1, aRxBuffer, sizeof(aRxBuffer));
    #endif


  } else if (huart->Instance == USART3) {
    // We handle RX here, but TX is handled by HAL_UART implementation...
    //int32_t const flag = __HAL_UART_GET_FLAG(&huart3, UART_FLAG_RXNE);
    //int32_t const it_source = __HAL_UART_GET_IT_SOURCE(&huart3, UART_IT_RXNE);

    //if ((flag == SET) /* && (it_source != RESET) */ ) {
      
      // RX: Read data from data register
      //char const c = (char)(huart3.Instance->DR & (uint8_t)0x00FF);

      //static portBASE_TYPE xHigherPriorityTaskWoken = pdFALSE;

      /* Put the character in queue*/
      //xQueueSendToBackFromISR(xRxQueue, &uRxByte, &xHigherPriorityTaskWoken);

      //portEND_SWITCHING_ISR(xHigherPriorityTaskWoken);
      
      // Put the character into CMSIS-RTOS2 message queue
      // NOTE: CMSIS-RTOS2 does *not* have FromISR variants — it is ISR-safe internally
      osStatus_t status = osMessageQueuePut(xRxQueue, &uRxByte, 0, 0);
      
      // Optional: you can request a context switch manually if needed
      // but CMSIS-RTOS2 handles it automatically on return from ISR
      (void)status;  // suppress unused warning if not checked
      
      //LOG_DEBUG("RX: %c, %u %u", c, flag, it_source);
      
      HAL_UART_Receive_IT(&huart3, &uRxByte, 1);  // restart reception
        

    //} else {
      // TX as usual ...
      //HAL_UART_IRQHandler(&huart3);
    //}
  }
  

}
/* USER CODE END 1 */
