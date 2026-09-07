/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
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
#include "config.h"
#include "stm32f4xx_it.h"

#include "log.h"
#include "FreeRTOS.h"
#include "task.h"

#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
void HardFault_Handler_C(uint32_t *hardfault_args);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern ETH_HandleTypeDef heth;
extern TIM_HandleTypeDef htim1;

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/

/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* Get stack pointer */
  __asm volatile
  (
    "tst lr, #4                                     \n"
    "ite eq                                         \n"
    "mrseq r0, msp                                  \n"
    "mrsne r0, psp                                  \n"
    "b hardfault_handler_c                          \n"
  );
}

void hardfault_handler_c(uint32_t *hardfault_args)
{
  volatile uint32_t stacked_r0;
  volatile uint32_t stacked_r1;
  volatile uint32_t stacked_r2;
  volatile uint32_t stacked_r3;
  volatile uint32_t stacked_r12;
  volatile uint32_t stacked_lr;
  volatile uint32_t stacked_pc;
  volatile uint32_t stacked_psr;
  volatile uint32_t cfsr;
  volatile uint32_t hfsr;
  volatile uint32_t dfsr;
  volatile uint32_t afsr;
  volatile uint32_t bfar;
  volatile uint32_t mmar;

  stacked_r0 = ((uint32_t)hardfault_args[0]);
  stacked_r1 = ((uint32_t)hardfault_args[1]);
  stacked_r2 = ((uint32_t)hardfault_args[2]);
  stacked_r3 = ((uint32_t)hardfault_args[3]);
  stacked_r12 = ((uint32_t)hardfault_args[4]);
  stacked_lr = ((uint32_t)hardfault_args[5]);
  stacked_pc = ((uint32_t)hardfault_args[6]);
  stacked_psr = ((uint32_t)hardfault_args[7]);

  /* Configurable Fault Status Register */
  cfsr = (*((volatile uint32_t *)(0xE000ED28)));
  
  /* Hard Fault Status Register */
  hfsr = (*((volatile uint32_t *)(0xE000ED2C)));
  
  /* Debug Fault Status Register */
  dfsr = (*((volatile uint32_t *)(0xE000ED30)));
  
  /* Auxiliary Fault Status Register */
  afsr = (*((volatile uint32_t *)(0xE000ED3C)));
  
  /* Bus Fault Address Register */
  bfar = (*((volatile uint32_t *)(0xE000ED38)));
  
  /* MemManage Fault Address Register */
  mmar = (*((volatile uint32_t *)(0xE000ED34)));

  LOG_DEBUG("=== HARD FAULT ===");
  LOG_DEBUG("PC:   0x%08lx", stacked_pc);
  LOG_DEBUG("LR:   0x%08lx", stacked_lr);
  LOG_DEBUG("PSR:  0x%08lx", stacked_psr);
  LOG_DEBUG("R0:   0x%08lx", stacked_r0);
  LOG_DEBUG("R1:   0x%08lx", stacked_r1);
  LOG_DEBUG("R2:   0x%08lx", stacked_r2);
  LOG_DEBUG("R3:   0x%08lx", stacked_r3);
  LOG_DEBUG("R12:  0x%08lx", stacked_r12);
  LOG_DEBUG("CFSR: 0x%08lx", cfsr);
  LOG_DEBUG("HFSR: 0x%08lx", hfsr);
  LOG_DEBUG("DFSR: 0x%08lx", dfsr);
  LOG_DEBUG("AFSR: 0x%08lx", afsr);
  LOG_DEBUG("BFAR: 0x%08lx", bfar);
  LOG_DEBUG("MMAR: 0x%08lx", mmar);
  
  /* Check for common faults */
  if(cfsr & 0x0080) LOG_DEBUG("Fault: Unaligned access");
  if(cfsr & 0x0100) LOG_DEBUG("Fault: Divide by zero");
  if(cfsr & 0x8000) LOG_DEBUG("Fault: Bus fault on vector table read");
  if(cfsr & 0x0001) LOG_DEBUG("Fault: Instruction access violation");
  if(cfsr & 0x0002) LOG_DEBUG("Fault: Data access violation");
  
  while(1);
}

/* Stack overflow hook */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void) xTask;

  LOG_DEBUG("STACK OVERFLOW in task: %s", pcTaskName);
  /* Halt for debugging */
  while(1);
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles TIM1 update interrupt and TIM10 global interrupt.
  */
void TIM1_UP_TIM10_IRQHandler(void)
{
  /* USER CODE BEGIN TIM1_UP_TIM10_IRQn 0 */

  /* USER CODE END TIM1_UP_TIM10_IRQn 0 */
  HAL_TIM_IRQHandler(&htim1);
  /* USER CODE BEGIN TIM1_UP_TIM10_IRQn 1 */

  /* USER CODE END TIM1_UP_TIM10_IRQn 1 */
}

/**
  * @brief This function handles Ethernet global interrupt.
  */
void ETH_IRQHandler(void)
{
  /* USER CODE BEGIN ETH_IRQn 0 */

  // Check flag to verify this is being called
  //static volatile uint32_t irq_count = 0;
  //irq_count++;

  /* USER CODE END ETH_IRQn 0 */
  HAL_ETH_IRQHandler(&heth);
  /* USER CODE BEGIN ETH_IRQn 1 */

  /* USER CODE END ETH_IRQn 1 */
}

/* USER CODE BEGIN 1 */

#include "usart.h"

#include "lwcell_ll_stm32_hal.h"
#include "stm32f4xx_ll_dma.h"
#include "stm32f4xx_ll_usart.h"

void USART3_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart3);
}


void DMA2_Stream2_IRQHandler(void)
{

  void* d = (void *)1;

  /* Check half-transfer complete interrupt */
  if (LL_DMA_IsEnabledIT_HT(DMA2, LL_DMA_STREAM_2) && LL_DMA_IsActiveFlag_HT1(DMA2)) {
      LL_DMA_ClearFlag_HT1(DMA2);             /* Clear half-transfer complete flag */
      osMessageQueuePut(usart_rx_dma_queue_id, &d, 0, 0); /* Write data to queue. Do not use wait function! */
  }

  /* Check transfer-complete interrupt */
  if (LL_DMA_IsEnabledIT_TC(DMA2, LL_DMA_STREAM_2) && LL_DMA_IsActiveFlag_TC1(DMA2)) {
      LL_DMA_ClearFlag_TC1(DMA2);             /* Clear transfer complete flag */
      osMessageQueuePut(usart_rx_dma_queue_id, &d, 0, 0); /* Write data to queue. Do not use wait function! */
  }

  HAL_DMA_IRQHandler(&hdma_usart1_rx);
}

void USART1_IRQHandler(void)
{
  void* d = (void *)1;

  /* Check for IDLE line interrupt */
  if (LL_USART_IsEnabledIT_IDLE(USART1) && LL_USART_IsActiveFlag_IDLE(USART1)) {
      LL_USART_ClearFlag_IDLE(USART1);        /* Clear IDLE line flag */
      osMessageQueuePut(usart_rx_dma_queue_id, &d, 0, 0); /* Write data to queue. Do not use wait function! */
  }

  HAL_UART_IRQHandler(&huart1);
}


/* USER CODE END 1 */
