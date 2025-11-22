/**
  ******************************************************************************
  * @file    LwIP/LwIP_HTTP_Server_Socket_RTOS/Src/ethernetif.c
  * @author  MCD Application Team
  * @brief   This file implements Ethernet network interface drivers for lwIP
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2017 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* Includes ------------------------------------------------------------------*/
#include <string.h>

#include "config.h"

#include "stm32f4xx_hal.h"
#include "lwip/timeouts.h"
#include "lwip/tcpip.h"
#include "netif/etharp.h"
#include "ethernetif.h"
#include "dp83848.h"
#include "lwip/netifapi.h"

#include "log.h"
#include "stm32f4xx_hal_conf.h"
#include "cmsis_os2.h"

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* The time to block waiting for input. */
#define TIME_WAITING_FOR_INPUT                 ( osWaitForever )
/* Time to block waiting for transmissions to finish */
#define ETHIF_TX_TIMEOUT                       ( 2000U )
/* Stack size of the interface thread */
#define INTERFACE_THREAD_STACK_SIZE            ( 1024 )

/* Define those to better describe your network interface. */
#define IFNAME0 's'
#define IFNAME1 't'

/* number of descriptors (tune as needed) */
//#define ETH_RX_DESC_CNT               8U   /* >= 4 recommended */
//#define ETH_TX_DESC_CNT               8U   /* increase from default 4 to avoid exhaustion */

#define ETH_DMA_TRANSMIT_TIMEOUT      ( 20U )

#define ETH_RX_BUFFER_CNT             ( 12U )
#define ETH_TX_BUFFER_MAX             ((ETH_TX_DESC_CNT) * 2U)

#define ETHERNETIF_CHECKS             0



/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/*
@Note: This interface is implemented to operate in zero-copy mode only:
        - Rx Buffers will be allocated from LwIP stack Rx memory pool,
          then passed to ETH HAL driver.
        - Tx Buffers will be allocated from LwIP stack memory heap,
          then passed to ETH HAL driver.

@Notes:
  1.a. ETH DMA Rx descriptors must be contiguous, the default count is 4,
       to customize it please redefine ETH_RX_DESC_CNT in ETH GUI (Rx Descriptor Length)
       so that updated value will be generated in stm32xxxx_hal_conf.h
  1.b. ETH DMA Tx descriptors must be contiguous, the default count is 4,
       to customize it please redefine ETH_TX_DESC_CNT in ETH GUI (Tx Descriptor Length)
       so that updated value will be generated in stm32xxxx_hal_conf.h

  2.a. Rx Buffers number: ETH_RX_BUFFER_CNT must be greater than ETH_RX_DESC_CNT.
  2.b. Rx Buffers must have the same size: ETH_RX_BUF_SIZE, this value must
       passed to ETH DMA in the init field (heth.Init.RxBuffLen)
*/
typedef enum
{
  RX_ALLOC_OK       = 0x00,
  RX_ALLOC_ERROR    = 0x01
} RxAllocStatusTypeDef;

typedef struct
{
  struct pbuf_custom pbuf_custom;
  uint8_t buff[(ETH_RX_BUF_SIZE + 31) & ~31] __ALIGNED(32);
} RxBuff_t;

ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

uint8_t Tx_Buff[ETH_TX_DESC_CNT][ETH_MAX_PACKET_SIZE] __attribute__((aligned(4)));
uint8_t Rx_Buff[ETH_RX_DESC_CNT][ETH_MAX_PACKET_SIZE] __attribute__((aligned(4)));

/* Memory Pool Declaration */
LWIP_MEMPOOL_DECLARE(RX_POOL, ETH_RX_BUFFER_CNT, sizeof(RxBuff_t), "Zero-copy RX PBUF pool");

static uint8_t RxAllocStatus;

osSemaphoreId RxPktSemaphore = NULL;  /* Semaphore to signal incoming packets */
osSemaphoreId TxPktSemaphore = NULL;  /* Semaphore to signal transmit packet complete */

TaskHandle_t EthIfThread;             /* Handle of the interface thread */

/* Global Ethernet handle */
ETH_HandleTypeDef heth;
ETH_TxPacketConfig TxConfig;
dp83848_Object_t DP83848;

/* Private function prototypes -----------------------------------------------*/
void ethernetif_input(void *argument);
int32_t ETH_PHY_IO_Init(void);
int32_t ETH_PHY_IO_DeInit (void);
int32_t ETH_PHY_IO_ReadReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t *pRegVal);
int32_t ETH_PHY_IO_WriteReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t RegVal);
int32_t ETH_PHY_IO_GetTick(void);
void pbuf_free_custom(struct pbuf *p);
void print_phy_chip(void);
void check_eth_interrupts(void);
void check_eth_memory_placement(void);
static void dump_tx_descs(void);
static int count_free_tx_desc(void);
static void diagnose_tx_issue(void);
static void diagnose_hal_state(void);

dp83848_IOCtx_t  DP83848_IOCtx = {ETH_PHY_IO_Init,
                                  ETH_PHY_IO_DeInit,
                                  ETH_PHY_IO_WriteReg,
                                  ETH_PHY_IO_ReadReg,
                                  ETH_PHY_IO_GetTick};

/* Private functions ---------------------------------------------------------*/
/*******************************************************************************
                       LL Driver Interface ( LwIP stack --> ETH)
*******************************************************************************/
/**
  * @brief In this function, the hardware should be initialized.
  * Called from ethernetif_init().
  *
  * @param netif the already initialized lwip network interface structure
  *        for this ethernetif
  */
static void low_level_init(struct netif *netif)
{
  HAL_StatusTypeDef hal_eth_init_status = HAL_OK;
  osThreadAttr_t attributes;
  uint32_t duplex, speed = 0;
  int32_t PHYLinkState = 0;
  ETH_MACConfigTypeDef MACConf = {0};
  uint8_t macaddress[6]= {MAC_ADDR0, MAC_ADDR1, MAC_ADDR2, MAC_ADDR3, MAC_ADDR4, MAC_ADDR5};

  heth.Instance            = ETH;
  heth.Init.MACAddr        = macaddress;
  heth.Init.MediaInterface = HAL_ETH_RMII_MODE;
  heth.Init.RxDesc         = DMARxDscrTab;
  heth.Init.TxDesc         = DMATxDscrTab;
  heth.Init.RxBuffLen      = ETH_RX_BUF_SIZE;

  /* configure ethernet peripheral (GPIOs, clocks, MAC, DMA) */
  hal_eth_init_status = HAL_ETH_Init(&heth);

  /* set MAC hardware address length */
  netif->hwaddr_len = ETH_HWADDR_LEN;

  /* set MAC hardware address */
  netif->hwaddr[0] = MAC_ADDR0;
  netif->hwaddr[1] = MAC_ADDR1;
  netif->hwaddr[2] = MAC_ADDR2;
  netif->hwaddr[3] = MAC_ADDR3;
  netif->hwaddr[4] = MAC_ADDR4;
  netif->hwaddr[5] = MAC_ADDR5;

  /* maximum transfer unit */
  netif->mtu = ETH_MAX_PAYLOAD;

  /* Accept broadcast address and ARP traffic */
  /* don't set NETIF_FLAG_ETHARP if this device is not an ethernet one */
  #if LWIP_ARP
    netif->flags |= NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;
  #else
    netif->flags |= NETIF_FLAG_BROADCAST;
  #endif /* LWIP_ARP */

  /* Initialize the RX POOL */
  LWIP_MEMPOOL_INIT(RX_POOL);

  /* Set Tx packet config common parameters */
  memset(&TxConfig, 0 , sizeof(ETH_TxPacketConfig));
  TxConfig.Attributes   = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
  TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
  TxConfig.CRCPadCtrl   = ETH_CRC_PAD_INSERT;

  /* create a binary semaphore used for informing ethernetif of frame reception */
  RxPktSemaphore = osSemaphoreNew(1, 0, NULL);

  /* create a binary semaphore used for informing ethernetif of frame transmission */
  TxPktSemaphore = osSemaphoreNew(1, 0, NULL);

  /* create the task that handles the ETH_MAC */
  memset(&attributes, 0x0, sizeof(osThreadAttr_t));
  attributes.name = "eth0";
  attributes.stack_size = INTERFACE_THREAD_STACK_SIZE;
  attributes.priority = osPriorityRealtime;
  osThreadNew(ethernetif_input, netif, &attributes);

  /* Set PHY IO functions */
  DP83848_RegisterBusIO(&DP83848, &DP83848_IOCtx);

  /* Read out PHY registers */
  print_phy_chip();

  /* Initialize the DP83848 ETH PHY */
  if(DP83848_Init(&DP83848) != DP83848_STATUS_OK)
  {
    netif_set_link_down(netif);
    netif_set_down(netif);
    return;
  }

  if (hal_eth_init_status == HAL_OK)
  {

    PHYLinkState = DP83848_GetLinkState(&DP83848);
    
    /* Get link state */
    if(PHYLinkState <= DP83848_STATUS_LINK_DOWN)
    {
      netif_set_link_down(netif);
      netif_set_down(netif);
    }
    else
    {
      switch (PHYLinkState)
      {
        case DP83848_STATUS_100MBITS_FULLDUPLEX:
          duplex = ETH_FULLDUPLEX_MODE;
          speed = ETH_SPEED_100M;
          break;
        case DP83848_STATUS_100MBITS_HALFDUPLEX:
          duplex = ETH_HALFDUPLEX_MODE;
          speed = ETH_SPEED_100M;
          break;
        case DP83848_STATUS_10MBITS_FULLDUPLEX:
          duplex = ETH_FULLDUPLEX_MODE;
          speed = ETH_SPEED_10M;
          break;
        case DP83848_STATUS_10MBITS_HALFDUPLEX:
          duplex = ETH_HALFDUPLEX_MODE;
          speed = ETH_SPEED_10M;
          break;
          default:
          duplex = ETH_FULLDUPLEX_MODE;
          speed = ETH_SPEED_100M;
          break;
      }
      
      /* Get MAC Config MAC */
      HAL_ETH_GetMACConfig(&heth, &MACConf);
      MACConf.DuplexMode = duplex;
      MACConf.Speed = speed;
      HAL_ETH_SetMACConfig(&heth, &MACConf);
      
      HAL_ETH_Start_IT(&heth);
      netif_set_up(netif);
      netif_set_link_up(netif);
      
      #if ETHERNETIF_CHECKS
      check_eth_interrupts();
      check_eth_memory_placement();
      diagnose_tx_issue();
      diagnose_hal_state();

      LOG_DEBUG("Tx_Buff array info:");
      LOG_DEBUG("  Tx_Buff base: 0x%08lx", (uint32_t)Tx_Buff);
      LOG_DEBUG("  Tx_Buff[0]: 0x%08lx", (uint32_t)&Tx_Buff[0][0]);
      LOG_DEBUG("  Tx_Buff[1]: 0x%08lx", (uint32_t)&Tx_Buff[1][0]);
      LOG_DEBUG("  Tx_Buff[2]: 0x%08lx", (uint32_t)&Tx_Buff[2][0]);
      LOG_DEBUG("  sizeof(Tx_Buff[0]): %lu", sizeof(Tx_Buff[0]));
      LOG_DEBUG("  ETH_MAX_PACKET_SIZE: %d", ETH_MAX_PACKET_SIZE);

      #endif
    }
  }
  else
  {
    Error_Handler();
  }
}

/**
 * This function should do the actual transmission of the packet. The packet is
 * contained in the pbuf that is passed to the function. This pbuf
 * might be chained.
 *
 * @param netif the lwip network interface structure for this ethernetif
 * @param p the MAC packet to send (e.g. IP packet including MAC addresses and type)
 * @return ERR_OK if the packet was sent, or ERR_IF if the packet was unable to be sent
 *
 * @note ERR_OK means the packet was sent (but not necessarily transmit complete),
 * and ERR_IF means the packet has more chained buffers than what the interface supports.
 */

#define ETH_USE_ALIGNED_TX_BUFFER    1    /* Enable if needed */


#if ETH_USE_ALIGNED_TX_BUFFER

/* Aligned TX buffer pool */
static uint8_t aligned_tx_buffer[1536] __attribute__((aligned(4)));

static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
  (void) netif;
  
  HAL_StatusTypeDef status;
  ETH_BufferTypeDef Txbuffer[1] = {0};
  uint32_t tickstart;
  
  // Check buffer size
  if(p->tot_len > sizeof(aligned_tx_buffer))
  {
    LOG_DEBUG("TX: Packet too large: %u bytes", p->tot_len);
    return ERR_BUF;
  }
  
  // Check and restart DMA if suspended
  uint32_t dmasr = heth.Instance->DMASR;
  uint32_t tx_state = (dmasr >> 20) & 0x7;
  
  if(tx_state == 6)
  {
    heth.Instance->DMASR = ETH_DMASR_TBUS | ETH_DMASR_TPSS;
    heth.Instance->DMATPDR = 0;
  }
  
  // Release completed packets
  HAL_ETH_ReleaseTxPacket(&heth);
  
  // Copy pbuf chain to aligned buffer
  pbuf_copy_partial(p, aligned_tx_buffer, p->tot_len, 0);
  
  // Setup TX descriptor
  Txbuffer[0].buffer = aligned_tx_buffer;
  Txbuffer[0].len = p->tot_len;
  Txbuffer[0].next = NULL;
  
  TxConfig.Length = p->tot_len;
  TxConfig.TxBuffer = Txbuffer;
  TxConfig.pData = NULL;  // No pbuf to free (using our buffer)
  
  tickstart = HAL_GetTick();
  
  while(1)
  {
    status = HAL_ETH_Transmit_IT(&heth, &TxConfig);
    
    if(status == HAL_OK)
    {
      // Poll DMA
      heth.Instance->DMATPDR = 0;
      //LOG_DEBUG("TX: Sent %u bytes (aligned buffer)", p->tot_len);
      return ERR_OK;
    }
    
    if((HAL_GetTick() - tickstart) > ETHIF_TX_TIMEOUT)
    {
      //LOG_DEBUG("TX: Timeout");
      return ERR_TIMEOUT;
    }
    
    HAL_ETH_ReleaseTxPacket(&heth);
    osDelay(1);
  }
}

#else

static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
  ETH_BufferTypeDef Txbuffer[ETH_TX_DESC_CNT];
  memset(Txbuffer, 0, sizeof(Txbuffer));

  uint32_t i = 0;
  struct pbuf *q = NULL;

  // Build buffer list from pbuf chain
  for (q = p; q != NULL; q = q->next) {
    if (i >= ETH_TX_DESC_CNT) {
      return ERR_IF;
    }
    Txbuffer[i].buffer = q->payload;
    Txbuffer[i].len = q->len;
    Txbuffer[i].next = (q->next ? &Txbuffer[i + 1] : NULL);
    i++;
  }

  // Force HAL to READY state (fix for HAL bug)
  heth.gState = HAL_ETH_STATE_READY;
  
  // Prepare TX config
  TxConfig.Length = p->tot_len;
  TxConfig.TxBuffer = Txbuffer;
  TxConfig.pData = p;
  pbuf_ref(p); // Important: give HAL ownership for zero-copy

  // Try to transmit
  uint32_t start = HAL_GetTick();
  err_t result = ERR_IF;
  
  do {
    HAL_StatusTypeDef st = HAL_ETH_Transmit_IT(&heth, &TxConfig);
    
    if (st == HAL_OK) {
      // HAL succeeded, but verify descriptor was actually set up
      uint32_t idx = (heth.TxDescList.CurTxDesc > 0) ? 
                     (heth.TxDescList.CurTxDesc - 1) : (ETH_TX_DESC_CNT - 1);
      ETH_DMADescTypeDef *desc = &DMATxDscrTab[idx];
      
      // Check if HAL actually set up the descriptor
      if(desc->DESC2 == 0 || (desc->DESC0 & ETH_DMATXDESC_OWN) == 0) {
        LOG_DEBUG("HAL bug: descriptor not set up! Fixing manually...");
        
        // HAL failed to set up descriptor, do it manually
        desc->DESC0 = ETH_DMATXDESC_FS | ETH_DMATXDESC_LS | 
                      ETH_DMATXDESC_IC | ETH_DMATXDESC_TCH |
                      ETH_DMATXDESC_CIC_TCPUDPICMP_FULL;
        desc->DESC1 = p->tot_len & ETH_DMATXDESC_TBS1;
        desc->DESC2 = (uint32_t)q->payload; // First buffer
        desc->DESC3 = (uint32_t)&DMATxDscrTab[(idx + 1) % ETH_TX_DESC_CNT];
        __DSB();
        
        desc->DESC0 |= ETH_DMATXDESC_OWN;
        __DSB();
        __ISB();
      }
      
      // Clear suspend state
      if (((heth.Instance->DMASR >> 20) & 0x7U) == 6U) {
        heth.Instance->DMASR = ETH_DMASR_TBUS | ETH_DMASR_TPSS;
      }
      
      // Poll DMA
      heth.Instance->DMATPDR = 1U;
      __DSB();
      __ISB();
      
      result = ERR_OK;
      break;
    }

    // Handle BUSY error
    if (HAL_ETH_GetError(&heth) & HAL_ETH_ERROR_BUSY) {
      if (osSemaphoreAcquire(TxPktSemaphore, 100) == osOK) {
        HAL_ETH_ReleaseTxPacket(&heth);
        
        if ((HAL_GetTick() - start) > ETHIF_TX_TIMEOUT) {
          LOG_DEBUG("TX: timeout");
          pbuf_free(p);
          result = ERR_TIMEOUT;
          break;
        }
      } else {
        pbuf_free(p);
        result = ERR_TIMEOUT;
        break;
      }
    } else {
      // Other error
      LOG_DEBUG("TX: HAL error %lu", (unsigned long)HAL_ETH_GetError(&heth));
      pbuf_free(p);
      result = ERR_IF;
      break;
    }
  } while (1);

  return result;
}

#endif

#if 0
static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
  ETH_BufferTypeDef Txbuffer[ETH_TX_DESC_CNT];
  memset(Txbuffer, 0, sizeof(Txbuffer));

  uint32_t i = 0;
  struct pbuf *q = NULL;

  for (q = p; q != NULL; q = q->next) {
    if (i >= ETH_TX_DESC_CNT) {
      /* shouldn't happen because we checked free_desc earlier */
      pbuf_free(p);
      return ERR_IF;
    }
    Txbuffer[i].buffer = q->payload;
    Txbuffer[i].len = q->len;
    Txbuffer[i].next = (q->next ? &Txbuffer[i + 1] : NULL);
    i++;
  }

  /* Provide pbuf to HAL so it can free it later (zero-copy) */
  TxConfig.Length = p->tot_len;
  TxConfig.TxBuffer = Txbuffer;
  TxConfig.pData = p;
  pbuf_ref(p); /* hand ownership to HAL; HAL should call pbuf_free in TxFree callback */

  uint32_t start = HAL_GetTick();
  err_t result = ERR_IF;
  do {
    HAL_StatusTypeDef st = HAL_ETH_Transmit_IT(&heth, &TxConfig);
    if (st == HAL_OK) {
      /* Ensure DMA is polled so transmit actually starts */
      // WORKAROUND: Manually verify and set OWN bit
      uint32_t desc_idx = heth.TxDescList.CurTxDesc;
      ETH_DMADescTypeDef *desc = &DMATxDscrTab[desc_idx];
      
      // If HAL didn't set OWN bit, do it manually
      if ((desc->DESC0 & ETH_DMATXDESC_OWN) == 0) {
        LOG_DEBUG("HAL BUG: OWN bit not set, forcing it");
        desc->DESC0 |= ETH_DMATXDESC_OWN;
        __DSB();
      }
      
      // Clear suspend state
      heth.Instance->DMASR = ETH_DMASR_TBUS | ETH_DMASR_TPSS;
      __DSB();
      
      // Poll DMA multiple times
      for(int i = 0; i < 5; i++) {
        heth.Instance->DMATPDR = 0x00000001;
        __DSB();
        __ISB();
      }

      /* read back for debug */
      LOG_DEBUG("After poll: DMASR=0x%08lx DMATPDR=0x%08lx",
                (unsigned long)heth.Instance->DMASR,
                (unsigned long)heth.Instance->DMATPDR);

      result = ERR_OK;
      break;
    }

    /* Busy: wait for descriptors to be freed */
    if (HAL_ETH_GetError(&heth) & HAL_ETH_ERROR_BUSY) {
      /* Wait for a TX completion release */
      if (osSemaphoreAcquire(TxPktSemaphore, ETHIF_TX_TIMEOUT) == osOK) {
        HAL_ETH_ReleaseTxPacket(&heth);
        /* try again */
        if ((HAL_GetTick() - start) > ETHIF_TX_TIMEOUT) {
          LOG_DEBUG("TX: timeout on zero-copy retry");
          pbuf_free(p);
          result = ERR_TIMEOUT;
          break;
        }
        /* continue loop */
      } else {
        /* timeout waiting for free descriptors */
        pbuf_free(p);
        result = ERR_TIMEOUT;
        break;
      }
    } else {
      /* other error */
      LOG_DEBUG("TX: HAL_ETH_Transmit_IT error %lu", (unsigned long)HAL_ETH_GetError(&heth));
      pbuf_free(p);
      result = ERR_IF;
      break;
    }
  } while (1);

  return result;
}
#endif

/**
  * @brief Should allocate a pbuf and transfer the bytes of the incoming
  * packet from the interface into the pbuf.
  *
  * @param netif the lwip network interface structure for this ethernetif
  * @return a pbuf filled with the received packet (including MAC header)
  *         NULL on memory error
  */
static struct pbuf * low_level_input(struct netif *netif)
{
  (void) netif;

  struct pbuf *p = NULL;

  if(RxAllocStatus == RX_ALLOC_OK)
  {
    HAL_ETH_ReadData(&heth, (void **)&p);
  }

  return p;
}

/**
 * This task should be signaled when a receive packet is ready to be read
 * from the interface.
 *
 * @param argument the lwip network interface structure for this ethernetif
 */
void ethernetif_input(void *argument )
{
  struct pbuf *p = NULL;
  struct netif *netif = (struct netif *) argument;

  for( ;; )
  {
    if (osSemaphoreAcquire(RxPktSemaphore, TIME_WAITING_FOR_INPUT) == osOK)
    {
      do
      {
        p = low_level_input( netif );
        if (p != NULL)
        {
          if (netif->input( p, netif) != ERR_OK )
          {
            pbuf_free(p);
          }
        }

      } while(p!=NULL);
    }
  }
}


/**
  * @brief Should be called at the beginning of the program to set up the
  * network interface. It calls the function low_level_init() to do the
  * actual setup of the hardware.
  *
  * This function should be passed as a parameter to netif_add().
  *
  * @param netif the lwip network interface structure for this ethernetif
  * @return ERR_OK if the loopif is initialized
  *         ERR_MEM if private data couldn't be allocated
  *         any other err_t on error
  */
err_t ethernetif_init(struct netif *netif)
{
  LWIP_ASSERT("netif != NULL", (netif != NULL));

#if LWIP_NETIF_HOSTNAME
  /* Initialize interface hostname */
  netif->hostname = "lwip";
#endif /* LWIP_NETIF_HOSTNAME */

  netif->name[0] = IFNAME0;
  netif->name[1] = IFNAME1;

  /* We directly use etharp_output() here to save a function call.
   * You can instead declare your own function an call etharp_output()
   * from it if you have to do some checks before sending (e.g. if link
   * is available...) */
  netif->output = etharp_output;
  netif->linkoutput = low_level_output;

  /* initialize the hardware */
  low_level_init(netif);

  return ERR_OK;
}

/**
  * @brief  Custom Rx pbuf free callback
  * @param  pbuf: pbuf to be freed
  * @retval None
  */
void pbuf_free_custom(struct pbuf *p)
{
  struct pbuf_custom* custom_pbuf = (struct pbuf_custom*)p;
  LWIP_MEMPOOL_FREE(RX_POOL, custom_pbuf);

  if (RxAllocStatus == RX_ALLOC_ERROR)
  {
    RxAllocStatus = RX_ALLOC_OK;
    osSemaphoreRelease(RxPktSemaphore);
  }
}

/**
  * @brief  Returns the current time in milliseconds
  *         when LWIP_TIMERS == 1 and NO_SYS == 1
  * @param  None
  * @retval Current Time value
  */
u32_t sys_now(void)
{
  return HAL_GetTick();
}

/*******************************************************************************
                       Ethernet MSP Routines
*******************************************************************************/
/**
  * @brief  Initializes the ETH MSP.
  * @param  heth: ETH handle
  * @retval None
*/
void HAL_ETH_MspInit(ETH_HandleTypeDef* ethHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(ethHandle->Instance==ETH)
  {
  /* USER CODE BEGIN ETH_MspInit 0 */

  /* USER CODE END ETH_MspInit 0 */
    /* Enable Peripheral clock */
    __HAL_RCC_ETH_CLK_ENABLE();

    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    /**ETH GPIO Configuration
    PC1     ------> ETH_MDC
    PA1     ------> ETH_REF_CLK
    PA2     ------> ETH_MDIO
    PA7     ------> ETH_CRS_DV
    PC4     ------> ETH_RXD0
    PC5     ------> ETH_RXD1
    PB12     ------> ETH_TXD0
    PB13     ------> ETH_TXD1
    PG11     ------> ETH_TX_EN
    */
    GPIO_InitStruct.Pin   = GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    GPIO_InitStruct.Pin   = GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin   = GPIO_PIN_12 | GPIO_PIN_13;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin   = GPIO_PIN_11;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF11_ETH;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    /* Peripheral interrupt init */
    HAL_NVIC_SetPriority(ETH_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(ETH_IRQn);
  /* USER CODE BEGIN ETH_MspInit 1 */

  /* USER CODE END ETH_MspInit 1 */
  }
}

void HAL_ETH_MspDeInit(ETH_HandleTypeDef* ethHandle)
{
  if(ethHandle->Instance==ETH)
  {
  /* USER CODE BEGIN ETH_MspDeInit 0 */

  /* USER CODE END ETH_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_ETH_CLK_DISABLE();

    /**ETH GPIO Configuration
    PC1     ------> ETH_MDC
    PA1     ------> ETH_REF_CLK
    PA2     ------> ETH_MDIO
    PA7     ------> ETH_CRS_DV
    PC4     ------> ETH_RXD0
    PC5     ------> ETH_RXD1
    PB12     ------> ETH_TXD0
    PB13     ------> ETH_TXD1
    PG11     ------> ETH_TX_EN
    */
    HAL_GPIO_DeInit(GPIOC, GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5);

    HAL_GPIO_DeInit(GPIOA, GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_7);

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_12 | GPIO_PIN_13);

    HAL_GPIO_DeInit(GPIOG, GPIO_PIN_11);

    /* Peripheral interrupt Deinit*/
    HAL_NVIC_DisableIRQ(ETH_IRQn);

  /* USER CODE BEGIN ETH_MspDeInit 1 */

  /* USER CODE END ETH_MspDeInit 1 */
  }
}


/*******************************************************************************
                       ETH Callback Functions
*******************************************************************************/
/**
  * @brief  Ethernet Rx Transfer completed callback
  * @param  heth: ETH handle
  * @retval None
  */
void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *heth)
{
  (void) heth;
  osSemaphoreRelease(RxPktSemaphore);
}

/**
  * @brief  Ethernet Tx Transfer completed callback
  * @param  heth: ETH handle
  * @retval None
  */
void HAL_ETH_TxCpltCallback(ETH_HandleTypeDef *heth)
{
  (void) heth;

  // Force HAL back to READY state
  heth->gState = HAL_ETH_STATE_READY;
  
  LOG_DEBUG("TX complete callback - resetting gState");
  osSemaphoreRelease(TxPktSemaphore);
}

/**
  * @brief  Ethernet DMA transfer error callback
  * @param  heth: ETH handle
  * @retval None
  */
void HAL_ETH_ErrorCallback(ETH_HandleTypeDef *heth)
{
  if((HAL_ETH_GetDMAError(heth) & ETH_DMASR_RBUS) == ETH_DMASR_RBUS)
  {
     osSemaphoreRelease(RxPktSemaphore);
  }
}

/*******************************************************************************
                       PHI IO Functions
*******************************************************************************/
/**
  * @brief  Initializes the MDIO interface GPIO and clocks.
  * @param  None
  * @retval 0 if OK, -1 if ERROR
  */
int32_t ETH_PHY_IO_Init(void)
{
  /* We assume that MDIO GPIO configuration is already done
     in the ETH_MspInit() else it should be done here
  */

  /* Configure the MDIO Clock */
  HAL_ETH_SetMDIOClockRange(&heth);

  return 0;
}

/**
  * @brief  De-Initializes the MDIO interface .
  * @param  None
  * @retval 0 if OK, -1 if ERROR
  */
int32_t ETH_PHY_IO_DeInit (void)
{
  return 0;
}

/**
  * @brief  Read a PHY register through the MDIO interface.
  * @param  DevAddr: PHY port address
  * @param  RegAddr: PHY register address
  * @param  pRegVal: pointer to hold the register value
  * @retval 0 if OK -1 if Error
  */
int32_t ETH_PHY_IO_ReadReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t *pRegVal)
{
  if(HAL_ETH_ReadPHYRegister(&heth, DevAddr, RegAddr, pRegVal) != HAL_OK)
  {
    return -1;
  }

  return 0;
}

/**
  * @brief  Write a value to a PHY register through the MDIO interface.
  * @param  DevAddr: PHY port address
  * @param  RegAddr: PHY register address
  * @param  RegVal: Value to be written
  * @retval 0 if OK -1 if Error
  */
int32_t ETH_PHY_IO_WriteReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t RegVal)
{
  if(HAL_ETH_WritePHYRegister(&heth, DevAddr, RegAddr, RegVal) != HAL_OK)
  {
    return -1;
  }

  return 0;
}

/**
  * @brief  Get the time in millisecons used for internal PHY driver process.
  * @retval Time value
  */
int32_t ETH_PHY_IO_GetTick(void)
{
  return HAL_GetTick();
}

/**
  * @brief  Check the ETH link state and update netif accordingly.
  * @param  argument: netif
  * @retval None
  */
void ethernet_link_thread(void *argument )
{
  ETH_MACConfigTypeDef MACConf = {0};
  int32_t PHYLinkState = 0U;
  uint32_t linkchanged = 0U, speed = 0U, duplex = 0U;
  struct netif *netif = (struct netif *) argument;

  for(;;)
  {

    PHYLinkState = DP83848_GetLinkState(&DP83848);

    if(netif_is_link_up(netif) && (PHYLinkState <= DP83848_STATUS_LINK_DOWN))
    {
      HAL_ETH_Stop_IT(&heth);
      netif_set_down(netif);
      netif_set_link_down(netif);
    }
    else if(!netif_is_link_up(netif) && (PHYLinkState > DP83848_STATUS_LINK_DOWN))
    {
      switch (PHYLinkState)
      {
      case DP83848_STATUS_100MBITS_FULLDUPLEX:
        duplex = ETH_FULLDUPLEX_MODE;
        speed = ETH_SPEED_100M;
        linkchanged = 1;
        break;
      case DP83848_STATUS_100MBITS_HALFDUPLEX:
        duplex = ETH_HALFDUPLEX_MODE;
        speed = ETH_SPEED_100M;
        linkchanged = 1;
        break;
      case DP83848_STATUS_10MBITS_FULLDUPLEX:
        duplex = ETH_FULLDUPLEX_MODE;
        speed = ETH_SPEED_10M;
        linkchanged = 1;
        break;
      case DP83848_STATUS_10MBITS_HALFDUPLEX:
        duplex = ETH_HALFDUPLEX_MODE;
        speed = ETH_SPEED_10M;
        linkchanged = 1;
        break;
      default:
        break;
      }

      if(linkchanged)
      {
        /* Get MAC Config MAC */
        HAL_ETH_GetMACConfig(&heth, &MACConf);
        MACConf.DuplexMode = duplex;
        MACConf.Speed = speed;
        HAL_ETH_SetMACConfig(&heth, &MACConf);
        HAL_ETH_Start_IT(&heth);
        netif_set_up(netif);
        netif_set_link_up(netif);
      }
    }

    osDelay(100);
  }
}

void HAL_ETH_RxAllocateCallback(uint8_t **buff)
{
  struct pbuf_custom *p = LWIP_MEMPOOL_ALLOC(RX_POOL);
  if (p)
  {
    /* Get the buff from the struct pbuf address. */
    *buff = (uint8_t *)p + offsetof(RxBuff_t, buff);
    p->custom_free_function = pbuf_free_custom;
    /* Initialize the struct pbuf.
    * This must be performed whenever a buffer's allocated because it may be
    * changed by lwIP or the app, e.g., pbuf_free decrements ref. */
    pbuf_alloced_custom(PBUF_RAW, 0, PBUF_REF, p, *buff, ETH_RX_BUF_SIZE);
  }
  else
  {
    RxAllocStatus = RX_ALLOC_ERROR;
    *buff = NULL;
  }
}

void HAL_ETH_RxLinkCallback(void **pStart, void **pEnd, uint8_t *buff, uint16_t Length)
{
  struct pbuf **ppStart = (struct pbuf **)pStart;
  struct pbuf **ppEnd = (struct pbuf **)pEnd;
  struct pbuf *p = NULL;

  /* Get the struct pbuf from the buff address. */
  p = (struct pbuf *)(buff - offsetof(RxBuff_t, buff));
  p->next = NULL;
  p->tot_len = 0;
  p->len = Length;

  /* Chain the buffer. */
  if (!*ppStart)
  {
    /* The first buffer of the packet. */
    *ppStart = p;
  }
  else
  {
    /* Chain the buffer to the end of the packet. */
    (*ppEnd)->next = p;
  }
  *ppEnd  = p;

  /* Update the total length of all the buffers of the chain. Each pbuf in the chain should have its tot_len
   * set to its own length, plus the length of all the following pbufs in the chain. */
  for (p = *ppStart; p != NULL; p = p->next)
  {
    p->tot_len += Length;
  }
}

void HAL_ETH_TxFreeCallback(uint32_t * buff)
{
  //LOG_DEBUG("HAL_ETH_TxFreeCallback freeing pbuf %p", (void*)buff);
  pbuf_free((struct pbuf *)buff);
}


/* USER CODE BEGIN 8 */
void print_phy_chip(void)
{
  /* Detect PHY chip */
  uint32_t phy_id1 = 0, phy_id2 = 0;
  uint8_t revision = 0;
  char phy_name[36];

  // --- Local constants (static) ---
  static const uint16_t PHY_ID1_REG = 0x02;
  static const uint16_t PHY_ID2_REG = 0x03;

  // --- TI DP83848 ---
  static const uint16_t TI_PHY_ID1       = 0x2000;
  static const uint16_t TI_PHY_ID2       = 0x5C90;
  static const uint16_t TI_PHY_ID2_MASK  = 0xFFF0;

  // --- Microchip LAN8720 ---
  static const uint16_t MCHP_PHY_ID1     = 0x0007;
  static const uint16_t MCHP_PHY_ID2     = 0xC0F0;
  static const uint16_t MCHP_PHY_ID2_MASK= 0xFFF0;

  // --- Read PHY ID registers ---
  HAL_ETH_ReadPHYRegister(&heth, DP83848_PHY_ADDRESS, PHY_ID1_REG, &phy_id1);
  HAL_ETH_ReadPHYRegister(&heth, DP83848_PHY_ADDRESS, PHY_ID2_REG, &phy_id2);

  revision = phy_id2 & 0x000F;

  // --- Identify PHY type ---
  if (phy_id1 == TI_PHY_ID1 &&
      (phy_id2 & TI_PHY_ID2_MASK) == (TI_PHY_ID2 & TI_PHY_ID2_MASK)) {
      sprintf(phy_name, "DP83848");     // 7 chars
  }
  else if (phy_id1 == MCHP_PHY_ID1 &&
           (phy_id2 & MCHP_PHY_ID2_MASK) == (MCHP_PHY_ID2 & MCHP_PHY_ID2_MASK)) {
      sprintf(phy_name, "LAN8720");     // 7 chars
  }
  else {
      sprintf(phy_name, "Unknown PHY"); // 11 chars 
  }

  // --- Output result ---
  //LOG_DEBUG("PHY ID read: 0x%04lx%04lx", phy_id1, phy_id2);
  LOG_DEBUG("ETH PHY:    %s (Rev %u)", phy_name, revision); // 21 chars + 1 for rev
}
/* USER CODE END 8 */



#if ETHERNETIF_CHECKS
// 2. Check interrupt enable registers - add this to your init or main:
void check_eth_interrupts(void)
{
  LOG_DEBUG("=== ETH Interrupt Status ===");
  
  // Check NVIC
  if(NVIC_GetEnableIRQ(ETH_IRQn))
  {
    LOG_DEBUG("ETH IRQ is ENABLED in NVIC");
    LOG_DEBUG("ETH IRQ Priority: %lu", NVIC_GetPriority(ETH_IRQn));
  }
  else
  {
    LOG_DEBUG("ETH IRQ is DISABLED in NVIC - THIS IS THE PROBLEM!");
  }
  
  // Check ETH DMA interrupt enable register
  uint32_t dmaier = heth.Instance->DMAIER;
  LOG_DEBUG("ETH DMAIER: 0x%08lx", dmaier);
  LOG_DEBUG("  NIE (Normal Interrupt Enable): %s", (dmaier & ETH_DMAIER_NISE) ? "YES" : "NO");
  LOG_DEBUG("  TIE (Transmit Interrupt Enable): %s", (dmaier & ETH_DMAIER_TIE) ? "YES" : "NO");
  LOG_DEBUG("  RIE (Receive Interrupt Enable): %s", (dmaier & ETH_DMAIER_RIE) ? "YES" : "NO");
  
  // Check DMA status register
  uint32_t dmasr = heth.Instance->DMASR;
  LOG_DEBUG("ETH DMASR: 0x%08lx", dmasr);
  LOG_DEBUG("  TI (Transmit Interrupt): %s", (dmasr & ETH_DMASR_TS) ? "SET" : "CLEAR");
  LOG_DEBUG("  RI (Receive Interrupt): %s", (dmasr & ETH_DMASR_RS) ? "SET" : "CLEAR");
  
  // Check TX descriptor status
  ETH_DMADescTypeDef *dmatxdesc = heth.TxDescList.TxDesc[heth.TxDescList.CurTxDesc];
  LOG_DEBUG("Current TX Desc Index: %lu", heth.TxDescList.CurTxDesc);
  LOG_DEBUG("TX Desc Status: 0x%08lx", (uint32_t)dmatxdesc->DESC0);
  LOG_DEBUG("  OWN bit: %s", (dmatxdesc->DESC0 & ETH_DMATXDESC_OWN) ? "DMA" : "CPU");
}


/* 2. Verify descriptor placement - add this debug code */
void check_eth_memory_placement(void)
{
  LOG_DEBUG("=== ETH Memory Placement ===");
  LOG_DEBUG("DMARxDscrTab: 0x%08lx", (uint32_t)DMARxDscrTab);
  LOG_DEBUG("DMATxDscrTab: 0x%08lx", (uint32_t)DMATxDscrTab);
  //LOG_DEBUG("Rx_Buff:      0x%08lx", (uint32_t)Rx_Buff);
  
  // Check if in valid memory range
  uint32_t addr = (uint32_t)DMATxDscrTab;
  if(addr >= 0x20000000 && addr < 0x20020000)
  {
    LOG_DEBUG("TX Descriptors in SRAM - OK");
  }
  else if(addr >= 0x10000000 && addr < 0x10010000)
  {
    LOG_DEBUG("TX Descriptors in CCM - THIS IS A PROBLEM!");
    LOG_DEBUG("CCM RAM cannot be accessed by DMA!");
  }
  else
  {
    LOG_DEBUG("TX Descriptors in unknown memory: 0x%08lx", addr);
  }
  
  // Check TX descriptor chain
  LOG_DEBUG("TX Descriptor Chain:");
  for(int i = 0; i < ETH_TX_DESC_CNT; i++)
  {
    LOG_DEBUG("  Desc[%d]: DESC0=0x%08lx, DESC2=0x%08lx, DESC3=0x%08lx", 
              i,
              (uint32_t)DMATxDscrTab[i].DESC0,
              (uint32_t)DMATxDscrTab[i].DESC2,
              (uint32_t)DMATxDscrTab[i].DESC3);
  }
}

static int count_free_tx_desc(void)
{
  int free = 0;
  for (int i = 0; i < ETH_TX_DESC_CNT; ++i) {
    uint32_t desc0 = DMATxDscrTab[i].DESC0;
    if ((desc0 & ETH_DMATXDESC_OWN) == 0) ++free;
  }
  return free;
}

static void dump_tx_descs(void)
{
  LOG_DEBUG("TX Descriptors (ETH_TX_DESC_CNT=%d) CurTxDesc=%lu", ETH_TX_DESC_CNT, heth.TxDescList.CurTxDesc);
  for (int i = 0; i < ETH_TX_DESC_CNT; ++i) {
    LOG_DEBUG(" Desc[%d] DESC0=0x%08lx Buffer1Addr=0x%08lx", i,
              (unsigned long)DMATxDscrTab[i].DESC0,
              (unsigned long)DMATxDscrTab[i].DESC3 /* Buffer1Addr location may be DESC3 or platform specific */);
  }
  LOG_DEBUG(" Free TX descs=%d", count_free_tx_desc());
}

static void diagnose_tx_issue(void)
{
  LOG_DEBUG("=== TX Diagnosis ===");
  uint32_t dmasr = heth.Instance->DMASR;
  uint32_t dmaier = heth.Instance->DMAIER;
  uint32_t tx_state = (dmasr >> 20) & 0x7;
  
  const char* states[] = {"Stopped", "Fetching", "Waiting", "Reading", 
                          "Reserved", "Reserved", "Suspended", "Closing"};
  
  LOG_DEBUG("TX DMA State: %s (%lu)", states[tx_state], tx_state);
  LOG_DEBUG("DMASR: 0x%08lx", dmasr);
  LOG_DEBUG("DMAIER: 0x%08lx", dmaier);
  LOG_DEBUG("DMATPDR: 0x%08lx", heth.Instance->DMATPDR);
  
  // Check current descriptor
  uint32_t idx = heth.TxDescList.CurTxDesc;
  ETH_DMADescTypeDef *desc = &DMATxDscrTab[idx];
  LOG_DEBUG("Current TX Desc[%lu]:", idx);
  LOG_DEBUG("  DESC0: 0x%08lx (OWN=%d)", desc->DESC0, (desc->DESC0 >> 31) & 1);
  LOG_DEBUG("  DESC2 (Buf): 0x%08lx", desc->DESC2);
  LOG_DEBUG("  DESC3 (Next): 0x%08lx", desc->DESC3);
  
  // Check if descriptor chain is valid
  if (desc->DESC3 == 0) {
    LOG_DEBUG("ERROR: DESC3 (next descriptor) is NULL!");
  }
}

static void diagnose_hal_state(void)
{
  LOG_DEBUG("=== HAL ETH State ===");
  LOG_DEBUG("gState: %d (0=RESET,1=READY,2=BUSY,3=ERROR)", heth.gState);
  LOG_DEBUG("TxDescList.CurTxDesc: %lu", heth.TxDescList.CurTxDesc);
  LOG_DEBUG("TxDescList.TxDesc: %p", heth.TxDescList.TxDesc);
  //LOG_DEBUG("TxDescList.pTxStart: %p", heth.TxDescList.pTxStart);
  //LOG_DEBUG("TxDescList.pTxEnd: %p", heth.TxDescList.pTxEnd);
  
  // Check all TX descriptors
  for(int i = 0; i < ETH_TX_DESC_CNT; i++) {
    LOG_DEBUG("TxDesc[%d]: DESC0=0x%08lx, DESC2=0x%08lx", 
              i, DMATxDscrTab[i].DESC0, DMATxDscrTab[i].DESC2);
  }
}

#endif

