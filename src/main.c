/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    main.c
  * @author  Harald W. Leschner (DK6YF) - H9 Laboratory Ltd.
  * @version V1.0.0
  * @date    06-November-2025
  * @brief   Main program body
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
#include <string.h>

#include "config.h"
#include "cmsis_os.h"
#include "lwip.h"
#include "XCore407I.h"


/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "log.h"

#include "tim.h"
#include "usart.h"
#include "gpio.h"
#include "fsmc_mx.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define LED1_UPDATE_DELAY   250

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private threads -------------------------------------------------------------*/
/* USER CODE BEGIN PT */
void LED1_thread(void *argument);   /* Blink LED 1 */

/* USER CODE END PT */





/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
/* LED 1 */
const osThreadAttr_t led1_attr = {
  .name = "led1",
  .priority = osPriorityNormal,
  .stack_size = configMINIMAL_STACK_SIZE * 1
};
osThreadId_t led1_id;


/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_FREERTOS_Init(void);

/* USER CODE BEGIN PFP */
void Register_printout(void);    /* Some hardware register printout on serial console */


#include "stm32f4xx.h"

// FMC NAND Bank3 addresses (adjust if you're using Bank2)
#define NAND_ADDRESS_COMMAND    ((uint32_t)0x70000000)  // Command latch (A16=0, A17=1)
#define NAND_ADDRESS_ADDRESS    ((uint32_t)0x70020000)  // Address latch (A16=1, A17=0)
#define NAND_ADDRESS_DATA       ((uint32_t)0x70000000)  // Data (A16=0, A17=0)

// NAND Commands
#define NAND_CMD_READID         0x90

// Write to NAND command register
#define NAND_CMD(cmd)   (*(__IO uint8_t *)(NAND_ADDRESS_COMMAND)) = (cmd)

// Write to NAND address register
#define NAND_ADDR(addr) (*(__IO uint8_t *)(NAND_ADDRESS_ADDRESS)) = (addr)

// Read from NAND data register
#define NAND_READ()     (*(__IO uint8_t *)(NAND_ADDRESS_DATA))

uint8_t nand_id[5] = {0};

static void DirectNAND_ReadID(uint8_t *id_buffer)
{
    // 1. Enable FMC clock
    RCC->AHB3ENR |= RCC_AHB3ENR_FSMCEN;
    __DSB();
    
    // Small delay to ensure clock is stable
    for(volatile int i = 0; i < 100; i++);
    
    // 2. Send Read ID command (0x90)
    NAND_CMD(NAND_CMD_READID);
    
    // 3. Send address 0x00 (required by NAND Read ID command)
    NAND_ADDR(0x00);
    
    // 4. Small delay for NAND to prepare data
    for(volatile int i = 0; i < 100; i++);
    
    // 5. Read ID bytes (typically 5 bytes: Maker, Device, etc.)
    for(int i = 0; i < 5; i++)
    {
        id_buffer[i] = NAND_READ();
    }
}


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART3_UART_Init();
  MX_TIM3_Init();
  MX_TIM11_Init();
  MX_FSMC_Init();

  /* USER CODE BEGIN 2 */
  //DirectNAND_ReadID(nand_id);

  //static NAND_IDTypeDef flash_id;
  
  //HAL_NAND_Read_ID(&hnand1, &flash_id);
  
  //LOG_DEBUG("NAND Flash ID: 0x%02x, 0x%02x, 0x%02x, 0x%02x", flash_id.Maker_Id, flash_id.Device_Id,
  //                                                           flash_id.Third_Id, flash_id.Fourth_Id );

  /* Start Hardware */
  //flashdrive_init();
  
  /* Configure LEDs */
  BSP_LED_Init(LED1);
  BSP_LED_Init(LED2);
  BSP_LED_Init(LED3);
  BSP_LED_Init(LED4);
  BSP_JoyStick_Init();


  /* Print low-level info */
  Register_printout();

  
  /* USER CODE END 2 */
  
  /* Init scheduler */
  osKernelInitialize();  /* Call init function for freertos objects (in cmsis_os2.c) */

  MX_FREERTOS_Init();

  /* Setup Threads */
  led1_id = osThreadNew(LED1_thread, NULL, &led1_attr);

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */
  LOG_DEBUG("Upsi");

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}




























/*
 ____         _                     ____   _            __   __ 
|  _ \   ___ | |__   _   _   __ _  / ___| | |_  _   _  / _| / _|
| | | | / _ \| '_ \ | | | | / _` | \___ \ | __|| | | || |_ | |_ 
| |_| ||  __/| |_) || |_| || (_| |  ___) || |_ | |_| ||  _||  _|
|____/  \___||_.__/  \__,_| \__, | |____/  \__| \__,_||_|  |_|  
                            |___/                               
*/

/**
  * @brief  Debugging LEDs
  * @param  None
  * @retval None
  */
  void LED1_thread(void *argument)
{

  (void) argument;

  uint8_t toggle = pdTRUE;

  while(1) {
  
    if (toggle) {
      BSP_LED_On(LED1);
      BSP_LED_Off(LED2);
      toggle = pdFALSE;
    } else {
      BSP_LED_Off(LED1);
      BSP_LED_On(LED2);
      toggle = pdTRUE;
    }

    osDelay(LED1_UPDATE_DELAY);
  }
}

/**
  * @brief  Print hardware register infos to serial debug console.
  * @param  None
  * @retval None
  */
void Register_printout(void)
{

  /* Clear and put some information on the starting screen */
  LOG_PRINTF("\033[2J");  // Clear screen
  LOG_PRINTF("\r\n");

  /* We run our code as ... */
  LOG_DEBUG("Firmware %s", VERSION_STRING_LONG);

  /* Welcome to our guests ;) */
  LOG_DEBUG("STM32F407i - CMSIS - FreeRTOS - LwIP - BSP - µGFX");

  /* Read STM32F4 hardware registers for information and fun ;) */
  char rev_id[42];
  sprintf((char*)rev_id, "XCore: 0x%04lx, Rev. 0x%04lx", (DBGMCU->IDCODE & 0x00000FFF), ((DBGMCU->IDCODE >> 16) & 0x0000FFFF));
  LOG_DEBUG("%s", rev_id);

  /*
      * Prettify those outputs one day...
      *
      * \par Revisions possible:
      *  - 0x1000: Revision A
      *  - 0x1001: Revision Z
      *  - 0x1003: Revision Y
      *  - 0x1007: Revision 1
      *  - 0x2001: Revision 3
      *
      * \par Device signatures:
      *  - 0x0413: STM32F405xx/07xx and STM32F415xx/17xx)
      *  - 0x0419: STM32F42xxx and STM32F43xxx
      *  - 0x0423: STM32F401xB/C
      *  - 0x0433: STM32F401xD/E
      *  - 0x0431: STM32F411xC/E
      *  - 0x0421: STM32F446xx
      *  - 0x0449: STM32F7x6xx
      *  - 0x0444: STM32F03xxx
      *  - 0x0445: STM32F04xxx
      *  - 0x0440: STM32F05xxx
      *  - 0x0448: STM32F07xxx
      *  - 0x0442: STM32F09xxx
  */

  /* Read UUID */
  uint32_t idPart1 = STM32_UUID[0];
  uint32_t idPart2 = STM32_UUID[1];
  uint32_t idPart3 = STM32_UUID[2];
  
  char uuid0_tmp[38];
  sprintf((char*)uuid0_tmp,  "UUID:  %08lx-%08lx-%08lx", idPart1, idPart2, idPart3);
  LOG_DEBUG("%s", uuid0_tmp);

  /* Print flash size */
  uint32_t flashSize = STM32_UUID_FLASH[0];
  char flash_tmp[32];
  sprintf((char*)flash_tmp, "%lx", flashSize);

  char flash[6];
  sprintf((char*)flash, &(flash_tmp[strlen(flash_tmp) - 4]));

  uint16_t size = strtol((char*)flash, NULL, 16);
  sprintf((char*)flash_tmp, "Flash: %d kB", size);
  LOG_DEBUG("%s", flash_tmp);

  /* Print package code (hardware chip case form) */
  uint32_t flashPack = (((*(__IO uint16_t *) (STM32_UUID_PACK)) & 0x0700) >> 8);

  /*
    * This also needs some makeup for better looking output
    *
    *  - 0b01xx: LQFP208 and TFBGA216 package
    *  - 0b0011: LQFP176 and UFBGA176 package
    *  - 0b0010: WLCSP143 and LQFP144 package
    *  - 0b0001: LQFP100 package
    */

  char pack_tmp[10];
  sprintf((char*)pack_tmp, "Pack:  %lx", flashPack);
  LOG_DEBUG("%s", pack_tmp);

  /* System clock runnning at ... */
  LOG_DEBUG("CLK:   %d MHz", SystemCoreClock / 1000000UL);

  /* NAND flash drive */
  //flashdrive_init();
  
  static NAND_IDTypeDef flash_id;
  
  HAL_NAND_Read_ID(&hnand1, &flash_id);
  
  LOG_DEBUG("NAND Flash ID: 0x%02x, 0x%02x, 0x%02x, 0x%02x", flash_id.Maker_Id, flash_id.Device_Id,
                                                             flash_id.Third_Id, flash_id.Fourth_Id );
  
  #if 0
  LOG_PRINTF("NAND Flash: ");
  if ((flash_id.Maker_Id == 0xEC) && (flash_id.Device_Id == 0xF1)
    && (flash_id.Third_Id == 0x80) && (flash_id.Fourth_Id == 0x15))
  {
    LOG_DEBUG("K9F1G08U0A");
  }
  else if ((flash_id.Maker_Id == 0xEC) && (flash_id.Device_Id == 0xF1)
    && (flash_id.Third_Id == 0x00) && (flash_id.Fourth_Id == 0x95))
  {
    LOG_DEBUG("K9F1G08U0B");   
  }
  else if ((flash_id.Maker_Id == 0xAD) && (flash_id.Device_Id == 0xF1)
    && (flash_id.Third_Id == 0x80) && (flash_id.Fourth_Id == 0x1D))
  {
    LOG_DEBUG("HY27UF081G2A");   
  }
  else
  {
    LOG_DEBUG("Unknow type");
  }
  #endif
}






/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType  = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState        = RCC_HSE_ON;
  RCC_OscInitStruct.HSIState        = RCC_HSI_OFF;
  RCC_OscInitStruct.PLL.PLLState    = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource   = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM        = 8;
  RCC_OscInitStruct.PLL.PLLN        = 336;
  RCC_OscInitStruct.PLL.PLLP        = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ        = 7;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                             | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM1)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}




/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  BSP_LED_On(LED4);
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
