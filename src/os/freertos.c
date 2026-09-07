/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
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
#include "FreeRTOS.h"
#include "task.h"
#include "config.h"
#include "cmsis_os2.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lwip.h"             /* Starts LwIP  */
#include "cli_task.h"         /* Starts CLI   */
#include "httpd_server.h"     /* Starts httpd */
#include "gui.h"              /* Starts GUI   */
#include "linuxcnc_ctrl.h"    /* Starts APP   */

#include "rt_clock.h"             /* Starts RTC/GNSS timekeeping */

#include "lwcell_ll_stm32_hal.h"  /* Starts Sim7000e IoT Modem */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* Definitions for startupTask */
osThreadId_t netstartTask_id;
const osThreadAttr_t netstartTask_attr = {
  .name = "netstart",
  .stack_size = configMINIMAL_STACK_SIZE * 10,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for monitorTask */
osThreadId_t monitorTask_id;
const osThreadAttr_t monitorTask_attr = {
  .name = "monitor",
  .stack_size = configMINIMAL_STACK_SIZE * 2,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for cliTask */
osThreadId_t cliTask_id;
const osThreadAttr_t cliTask_attr = {
  .name = "cli",
  .stack_size = configMINIMAL_STACK_SIZE * 8,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for httpTask */
osThreadId_t httpTask_id;
const osThreadAttr_t httpTask_attr = {
  .name = "httpd",
  .stack_size = configMINIMAL_STACK_SIZE * 18,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for guiTask */
osThreadId_t guiTask_id;
const osThreadAttr_t guiTask_attr = {
  .name = "gui",
  .stack_size = configMINIMAL_STACK_SIZE * 16,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for cncTask */
osThreadId_t cncTask_id;
const osThreadAttr_t cncTask_attr = {
  .name = "linuxcnc",
  .stack_size = configMINIMAL_STACK_SIZE * 4,
  .priority = (osPriority_t) osPriorityNormal,
};


/* Definitions for cellTask */
osThreadId_t cellTask_id;
const osThreadAttr_t cellTask_attr = {
  .name = "lwcell_init",
  .stack_size = configMINIMAL_STACK_SIZE * 8,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for cellTask */
osThreadId_t rtcTask_id;
const osThreadAttr_t rtcTask_attr = {
  .name = "rtc",
  .stack_size = configMINIMAL_STACK_SIZE * 4,
  .priority = (osPriority_t) osPriorityNormal,
};


/* USER CODE END Variables */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void NETWORK_start(void *argument);
void MONITOR_task(void *argument);

void RTC_task(void *argument);  /* RTC task to update system time from RTC or GNSS hardware */

/* USER CODE END FunctionPrototypes */


/*
Some task watermarks: max/min in words | (max/min in bytes)

startup_task:  182/116 |   (728/464)
lwip_task:    1013/967 | (4052/3868)
monitor_task:  245/124 |   (980/496)

Returns the high water mark of the stack associated with xTask.
That is, the minimum free stack space there has been (in words, so on a 32 bit machine a value of 1 means 4 bytes) since the task started.
The smaller the returned number the closer the task has come to overflowing its stack.

*/


void Tasks_Setup(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS tasks and threads initialization
  * @param  None
  * @retval None
  */
void Tasks_Setup(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  lwcell_ready_evt_id = osEventFlagsNew(NULL);
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* Creation of StartupTask */
  rtcTask_id      = osThreadNew(RTC_task,         NULL,   &rtcTask_attr);       /* has lwcell_ready_evt */
  netstartTask_id = osThreadNew(NETWORK_start,    NULL,   &netstartTask_attr);
  cliTask_id      = osThreadNew(CLI_thread,       NULL,   &cliTask_attr);
  //monitorTask_id  = osThreadNew(MONITOR_task,   NULL,   &monitorTask_attr);  
  
  
  //guiTask_id      = osThreadNew(GUI_thread,       NULL,   &guiTask_attr);
  //cncTask_id      = osThreadNew(LinuxCNC_thread,  NULL,   &cncTask_attr);
  
  cellTask_id     = osThreadNew(LWCELL_thread,    NULL,   &cellTask_attr);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}




/**
  * @brief  Function starting all defined threads.
  * @param  argument: Not used
  * @retval None
  */
void NETWORK_start(void *argument)
{
  (void) argument;  /* Unused */

  osDelay(500);     /* Wait a little bit to bring up PHY hardware */

  /* Start LWIP subsystem */
  LWIP_start();

  /* Start HTTP service */
  httpTask_id      = osThreadNew(HTTP_thread,   NULL,   &httpTask_attr);

  /* Terminate self */
  osThreadExit();   // or vTaskDelete(NULL);

  /* Infinite loop */
  //for(;;) { osDelay(1); }
}



void MONITOR_task(void *argument)
{
  
  (void) argument;
  //osThreadId_t thread_id = (osThreadId_t)argument;

  for (;;)
  {
      UBaseType_t watermark = uxTaskGetStackHighWaterMark(monitorTask_id);
      const char *name = pcTaskGetName(monitorTask_id);

      LOG_DEBUG("[Monitor]: %s | Stack min free: %lu words (%lu bytes)\r\n",
              name,
              (unsigned long)watermark,
              (unsigned long)(watermark * sizeof(StackType_t)));

      osDelay(5000);
  }
}





/* Private application code --------------------------------------------------*/


/*

Some memory usage statistics:

== HTTP Server enabled:
TCP-IP Tasksize: 4096
Stack    : 442
TCP-IP   : 82
Websocket: 310
Free heap: 4288 bytes, min free 1792 bytes

== without HTTP enabled:
TCP-IP   : 976
Free heap: 6712 bytes, min free 5320 bytes


== Only LwIP
TCP-IP Tasksize: 1024
TCP-IP   : 208
Free heap: 9784 bytes, min free 8392 bytes


## Typical Memory Layout

#define configTOTAL_HEAP_SIZE     ((size_t)15360)

Total RAM (131,072 bytes)
├─ .data (1,800 bytes) - initialized variables
├─ .bss (68,924 bytes) - uninitialized variables  
└─ Remaining (60,348 bytes)
    ├─ FreeRTOS Heap (configTOTAL_HEAP_SIZE)
    │   ├─ Task stacks (~40-50 KB typical)
    │   ├─ Queues, semaphores
    │   ├─ Currently free (9,784 bytes)
    │   └─ Min free ever seen (8,392 bytes)
    └─ Main stack (MSP) - usually small


Total RAM (131,072 bytes)
├─ .data (1,800 bytes)
├─ .bss (68,924 bytes)
├─ FreeRTOS Heap (15,360 bytes) ← Defined in FreeRTOS!
│   ├─ Used by tasks/queues (~5-7 KB)
│   └─ Currently free (9,784 bytes)
└─ Unused RAM (~45 KB) ← This is sitting there doing NOTHING!


FreeRTOS Heap  : 32 * 1024 = 32kB
TCP-IP Tasksize: 4992

== HTTP disabled ==
Free heap: 23224 bytes, min free 21832 bytes
tcp-ip   : 1200                                                                            

== HTTP enabled ==
Free heap: 20800 bytes, min free 19408 bytes                                                                                                                                                   
== running ==
Free heap: 18640 bytes, min free 18304 bytes
tcp-ip   : 996
websocket: 288                                                                           
httpd    : 442 


*/

