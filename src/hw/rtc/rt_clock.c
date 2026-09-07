/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    rtc.c
  * @brief   This file provides code for the configuration
  *          of the RTC instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "rt_clock.h"

#include "lwcell_ll_stm32_hal.h"
#include "lwcell/lwcell_gnss.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

RTC_HandleTypeDef hrtc;

/* RTC init function */
void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */

  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat      = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv    = 127;
  hrtc.Init.SynchPrediv     = 255;
  hrtc.Init.OutPut          = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity  = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType      = RTC_OUTPUT_TYPE_OPENDRAIN;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN RTC_Init 2 */

  /* USER CODE END RTC_Init 2 */

}

void HAL_RTC_MspInit(RTC_HandleTypeDef* rtcHandle)
{

  RCC_PeriphCLKInitTypeDef PeriphClkInitStruct = {0};
  if(rtcHandle->Instance == RTC)
  {
  /* USER CODE BEGIN RTC_MspInit 0 */

  /* USER CODE END RTC_MspInit 0 */

  /** Initializes the peripherals clock
  */
    PeriphClkInitStruct.PeriphClockSelection    = RCC_PERIPHCLK_RTC;
    PeriphClkInitStruct.RTCClockSelection       = RCC_RTCCLKSOURCE_LSE;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct) != HAL_OK)
    {
      Error_Handler();
    }

    /* RTC clock enable */
    __HAL_RCC_RTC_ENABLE();
  /* USER CODE BEGIN RTC_MspInit 1 */

  /* USER CODE END RTC_MspInit 1 */
  }
}

void HAL_RTC_MspDeInit(RTC_HandleTypeDef* rtcHandle)
{

  if(rtcHandle->Instance == RTC)
  {
  /* USER CODE BEGIN RTC_MspDeInit 0 */

  /* USER CODE END RTC_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_RTC_DISABLE();
  /* USER CODE BEGIN RTC_MspDeInit 1 */

  /* USER CODE END RTC_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

struct tm dt_gnss;
struct tm dt_rtc;

/** @brief  Get RTC clock into given date/time structure
  * @param  dt: Pointer to struct tm to be filled with current date/time
  * @param  ms: Pointer to uint16_t to be filled with milliseconds fraction (not used, for future extension)
  * @retval 1 on success, 0 on failure
  */
uint8_t rt_clock_get(struct tm *dt, uint16_t *ms)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;

    if (dt == NULL) {
        return 0;
    }

    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);

    dt->tm_sec  = time.Seconds;
    dt->tm_min  = time.Minutes;
    dt->tm_hour = time.Hours;

    dt->tm_mday = date.Date;
    dt->tm_mon  = date.Month - 1;
    dt->tm_year = date.Year + 100;

    dt->tm_wday = date.WeekDay - 1;
    dt->tm_isdst = 0;

    // noch zu berechnen:
    dt->tm_yday = 0;

    if (ms != NULL) {
        *ms = 0;
    }

    return 1;
}

/** @brief  Set RTC clock from given date/time structure
  * @param  dt: Pointer to struct tm containing date/time to set
  * @param  ms: Milliseconds fraction (not used, for future extension)
  * @retval 1 on success, 0 on failure
  */
uint8_t rt_clock_set(const struct tm *dt, uint16_t ms)
{
    RTC_TimeTypeDef time = {0};
    RTC_DateTypeDef date = {0};

    if (dt == NULL) {
        return 0;
    }

    time.Hours   = dt->tm_hour;
    time.Minutes = dt->tm_min;
    time.Seconds = dt->tm_sec;

    time.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    time.StoreOperation = RTC_STOREOPERATION_RESET;

    date.WeekDay = dt->tm_wday + 1;
    date.Month   = dt->tm_mon + 1;
    date.Date    = dt->tm_mday;
    date.Year    = dt->tm_year - 100;

    if (HAL_RTC_SetTime(&hrtc, &time, RTC_FORMAT_BIN) != HAL_OK) {
        return 0;
    }

    if (HAL_RTC_SetDate(&hrtc, &date, RTC_FORMAT_BIN) != HAL_OK) {
        return 0;
    }

    return 1;
}

/** @brief  Function implementing the RTC_task thread.
  * @param  argument: Not used
  * @retval None
  */
void RTC_task(void *argument)
{
    (void) argument;

    uint16_t ms;
    uint8_t fix_status;

    /* Set RTC clock with default fallback values (in case GNSS never gets a fix) */
    rt_clock_set(&(struct tm){
        .tm_hour = 12, .tm_min = 0, .tm_sec = 0,
        .tm_mday = 1, .tm_mon = 0 /* 0-based */, .tm_year = 126, /* 2026 - 1900 */
        .tm_wday = 0 /* Sunday */
    }, 0);

    /* Block here until LWCELL_thread has finished lwcell_init() -
     * calling any lwcell_*() function before that is unsafe */
    osEventFlagsWait(lwcell_ready_evt_id, LWCELL_READY_FLAG, osFlagsWaitAny, osWaitForever);

    while(1) {

        #if 0
        /* Try to sync RTC from GNSS if a valid fix is available */
        if (lwcell_gnss_get_time(&dt_gnss, &ms, &fix_status)) {

            RTC_TimeTypeDef time = {0};
            RTC_DateTypeDef date = {0};

            time.Hours   = dt_gnss.tm_hour;
            time.Minutes = dt_gnss.tm_min;
            time.Seconds = dt_gnss.tm_sec;

            date.Year    = (uint8_t)(dt_gnss.tm_year - 100);
            date.Month   = (uint8_t)(dt_gnss.tm_mon + 1);
            date.Date    = (uint8_t) dt_gnss.tm_mday;
            date.WeekDay = (uint8_t)(dt_gnss.tm_wday == 0 ? RTC_WEEKDAY_SUNDAY : dt_gnss.tm_wday);

            HAL_RTC_SetTime(&hrtc, &time, RTC_FORMAT_BIN);
            HAL_RTC_SetDate(&hrtc, &date, RTC_FORMAT_BIN);

            /*
            LOG_DEBUG("[RTC] Synced from GNSS: %04d-%02d-%02d %02d:%02d:%02d.%03u",
                dt_gnss.tm_year + 1900, dt_gnss.tm_mon + 1, dt_gnss.tm_mday,
                dt_gnss.tm_hour, dt_gnss.tm_min, dt_gnss.tm_sec, (unsigned)ms);
            */
        } else {
            //LOG_DEBUG("[RTC] No valid GNSS fix yet, skipping sync");
        }
        #endif

        /* Read back current RTC time for use elsewhere / verification */
        //rt_clock_get(&dt_rtc, NULL);

        /*
        LOG_DEBUG("[RTC] Current RTC time: %04d-%02d-%02d %02d:%02d:%02d (wday=%d)",
            dt_rtc.tm_year + 1900, dt_rtc.tm_mon + 1, dt_rtc.tm_mday,
            dt_rtc.tm_hour, dt_rtc.tm_min, dt_rtc.tm_sec, dt_rtc.tm_wday);
        */
        
        osDelay(60000);
    }
}
/* USER CODE END 1 */
