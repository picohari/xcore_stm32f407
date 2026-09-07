#ifndef __LWCELL_LL_STM32_HAL_H__
#define __LWCELL_LL_STM32_HAL_H__

#include "cmsis_os2.h"

/* Message queue ID */
extern osMessageQueueId_t usart_rx_dma_queue_id;

/* Set once lwcell_init() succeeded - other tasks can wait on this
 * before calling any lwcell_*() API function */
extern osEventFlagsId_t lwcell_ready_evt_id;
#define LWCELL_READY_FLAG (1U << 0)

/* Thread function prototypes */
void LWCELL_thread(void* arg);

#endif /* __LWCELL_LL_STM32_HAL_H__ */