/* USER CODE BEGIN Header */
/**
 ******************************************************************************
  * File Name          : LWIP.c
  * Description        : This file provides initialization code for LWIP
  *                      middleWare.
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
#include "lwip.h"
#include "lwip/init.h"
#include "lwip/netif.h"
#include "ethernetif.h"
#include "lwip/tcpip.h"
#include <string.h>

#include "log.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */
/* Private function prototypes -----------------------------------------------*/
static void ethernet_link_status_updated(struct netif *netif);

/* ETH Variables initialization ----------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/* Variables Initialization */
struct netif gnetif;

ip4_addr_t ipaddr;
ip4_addr_t netmask;
ip4_addr_t gw;

uint8_t IP_ADDRESS[4];
uint8_t NETMASK_ADDRESS[4];
uint8_t GATEWAY_ADDRESS[4];

/* USER CODE BEGIN OS_THREAD_ATTR_CMSIS_RTOS_V2 */
#define INTERFACE_THREAD_STACK_SIZE ( 1024 )
osThreadId_t lwipThread_id;
osThreadAttr_t lwipThread_attr;
/* USER CODE END OS_THREAD_ATTR_CMSIS_RTOS_V2 */

/* USER CODE BEGIN 2 */

/* USER CODE END 2 */

/**
  * LwIP initialization function
  */
void LWIP_start(void)
{
  /* IP addresses initialization */
  IP_ADDRESS[0] = IP_ADDR0;
  IP_ADDRESS[1] = IP_ADDR1;
  IP_ADDRESS[2] = IP_ADDR2;
  IP_ADDRESS[3] = IP_ADDR3;
  NETMASK_ADDRESS[0] = NETMASK_ADDR0;
  NETMASK_ADDRESS[1] = NETMASK_ADDR1;
  NETMASK_ADDRESS[2] = NETMASK_ADDR2;
  NETMASK_ADDRESS[3] = NETMASK_ADDR3;
  GATEWAY_ADDRESS[0] = GW_ADDR0;
  GATEWAY_ADDRESS[1] = GW_ADDR1;
  GATEWAY_ADDRESS[2] = GW_ADDR2;
  GATEWAY_ADDRESS[3] = GW_ADDR3;

  /* Initialize the LwIP stack with RTOS */
  tcpip_init( NULL, NULL );

  /* IP addresses initialization without DHCP (IPv4) */
  IP4_ADDR(&ipaddr, IP_ADDRESS[0], IP_ADDRESS[1], IP_ADDRESS[2], IP_ADDRESS[3]);
  IP4_ADDR(&netmask, NETMASK_ADDRESS[0], NETMASK_ADDRESS[1] , NETMASK_ADDRESS[2], NETMASK_ADDRESS[3]);
  IP4_ADDR(&gw, GATEWAY_ADDRESS[0], GATEWAY_ADDRESS[1], GATEWAY_ADDRESS[2], GATEWAY_ADDRESS[3]);

  /* add the network interface (IPv4/IPv6) with RTOS */
  netif_add(&gnetif, &ipaddr, &netmask, &gw, NULL, &ethernetif_init, &tcpip_input);
  netif_set_hostname(&gnetif, "stm32f4");

  /* Registers the default network interface */
  netif_set_default(&gnetif);

  /* We must always bring the network interface up connection or not... */
  netif_set_up(&gnetif);

  /* Set the link callback function, this function is called on change of link status*/
  netif_set_link_callback(&gnetif, ethernet_link_status_updated);

  /* Create the Ethernet link handler thread */
  memset(&lwipThread_attr, 0x0, sizeof(osThreadAttr_t));
  lwipThread_attr.name = "link";
  lwipThread_attr.stack_size = INTERFACE_THREAD_STACK_SIZE;
  lwipThread_attr.priority = osPriorityBelowNormal;
  
  lwipThread_id = osThreadNew(ethernet_link_thread, &gnetif, &lwipThread_attr);

  /* LOG_DEBUG("LWIP stack min free: %lu words", (unsigned long)uxTaskGetStackHighWaterMark(lwipThread_id)); */

}



/**
  * @brief  Notify the User about the network interface config status
  * @param  netif: the network interface
  * @retval None
  */
static void ethernet_link_status_updated(struct netif *netif)
{
  if (netif_is_up(netif))
  {
/* USER CODE BEGIN 5 */
/* USER CODE END 5 */
  }
  else /* netif is down */
  {
/* USER CODE BEGIN 6 */
/* USER CODE END 6 */
  }
}
