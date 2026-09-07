/**
  ******************************************************************************
  * File Name          : ethernetif.c
  * Description        : This file provides code for the configuration
  *                      of the ethernetif.c MiddleWare.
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

/* Includes ------------------------------------------------------------------*/
#include <string.h>

#include "config.h"

#include "lwip/opt.h"
#include "lwip/timeouts.h"
#include "netif/ethernet.h"
#include "netif/etharp.h"
#include "lwip/ethip6.h"
#include "lwip/tcpip.h"
#include "ethernetif.h"
#include "dp83848.h"

#include "log.h"
#include "stm32f4xx_hal_conf.h"
#include "cmsis_os2.h"


/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
#define ETHERNETIF_CHECKS             0
/* The time to block waiting for input. */
#define TIME_WAITING_FOR_INPUT        ( osWaitForever )
/* Time to block waiting for transmissions to finish */
#define ETHIF_TX_TIMEOUT              ( 2000U )
/* Stack size of the interface thread */
#define INTERFACE_THREAD_STACK_SIZE   ( 1024 )
/* Network interface name */
#define IFNAME0 's'
#define IFNAME1 't'

/* ETH Setting  */
#define ETH_DMA_TRANSMIT_TIMEOUT      ( 20U )
#define ETH_RX_BUFFER_CNT             ( 12U )
#define ETH_TX_BUFFER_MAX             ((ETH_TX_DESC_CNT) * 2U)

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

  2.a. Rx Buffers number must be between ETH_RX_DESC_CNT and 2*ETH_RX_DESC_CNT
  2.b. Rx Buffers must have the same size: ETH_RX_BUF_SIZE, this value must
       passed to ETH DMA in the init field (heth.Init.RxBuffLen)
  2.c  The RX Ruffers addresses and sizes must be properly defined to be aligned
       to L1-CACHE line size (32 bytes).
*/

/* Data Type Definitions */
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

/* Memory Pool Declaration */
LWIP_MEMPOOL_DECLARE(RX_POOL, ETH_RX_BUFFER_CNT, sizeof(RxBuff_t), "Zero-copy RX PBUF pool");

/* Variable Definitions */
static uint8_t RxAllocStatus;

/* DMA variables (not usable on F407)*/
ETH_TxDescListTypeDef TxDescList;
ETH_RxDescListTypeDef RxDescList;

ETH_DMADescTypeDef  DMARxDscrTab[ETH_RX_DESC_CNT]; /* Ethernet Rx DMA Descriptors */
ETH_DMADescTypeDef  DMATxDscrTab[ETH_TX_DESC_CNT]; /* Ethernet Tx DMA Descriptors */

uint8_t Tx_Buff[ETH_TX_DESC_CNT][ETH_MAX_PACKET_SIZE] __attribute__((aligned(4)));
uint8_t Rx_Buff[ETH_RX_DESC_CNT][ETH_MAX_PACKET_SIZE] __attribute__((aligned(4)));

/* Semaphores */
osSemaphoreId RxPktSemaphore = NULL;   /* Semaphore to signal incoming packets */
osSemaphoreId TxPktSemaphore = NULL;   /* Semaphore to signal transmit packet complete */

/* Global Ethernet handle */
ETH_HandleTypeDef heth;
ETH_TxPacketConfig TxConfig;

/* Private function prototypes -----------------------------------------------*/
int32_t ETH_PHY_IO_Init(void);
int32_t ETH_PHY_IO_DeInit (void);
int32_t ETH_PHY_IO_ReadReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t *pRegVal);
int32_t ETH_PHY_IO_WriteReg(uint32_t DevAddr, uint32_t RegAddr, uint32_t RegVal);
int32_t ETH_PHY_IO_GetTick(void);

/* Debug functions */
void print_phy_chip(void);
void check_eth_interrupts(void);
void check_eth_memory_placement(void);
void diagnose_tx_issue(void);
void diagnose_hal_state(void);
void diagnose_tx_buffer(void);
void dump_tx_descs(void);

dp83848_Object_t DP83848;
dp83848_IOCtx_t  DP83848_IOCtx = {ETH_PHY_IO_Init,
                                  ETH_PHY_IO_DeInit,
                                  ETH_PHY_IO_WriteReg,
                                  ETH_PHY_IO_ReadReg,
                                  ETH_PHY_IO_GetTick};

/* Private functions ---------------------------------------------------------*/
void pbuf_free_custom(struct pbuf *p);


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

  /* Start ETH HAL Init */
  uint8_t MACAddr[6] ;
  heth.Instance = ETH;
  MACAddr[0] = MAC_ADDR0;
  MACAddr[1] = MAC_ADDR1;
  MACAddr[2] = MAC_ADDR2;
  MACAddr[3] = MAC_ADDR3;
  MACAddr[4] = MAC_ADDR4;
  MACAddr[5] = MAC_ADDR5;
  heth.Init.MACAddr         = &MACAddr[0];
  heth.Init.MediaInterface  = HAL_ETH_RMII_MODE;
  heth.Init.TxDesc          = DMATxDscrTab;
  heth.Init.RxDesc          = DMARxDscrTab;
  heth.Init.RxBuffLen       = ETH_RX_BUF_SIZE;

  /* configure ethernet peripheral (GPIOs, clocks, MAC, DMA) */
  hal_eth_init_status = HAL_ETH_Init(&heth);

  memset(&TxConfig, 0 , sizeof(ETH_TxPacketConfig));
  TxConfig.Attributes   = ETH_TX_PACKETS_FEATURES_CSUM | ETH_TX_PACKETS_FEATURES_CRCPAD;
  TxConfig.ChecksumCtrl = ETH_CHECKSUM_IPHDR_PAYLOAD_INSERT_PHDR_CALC;
  TxConfig.CRCPadCtrl   = ETH_CRC_PAD_INSERT;

  #if 0
  // Initialize all TX descriptors with valid buffers to prevent DMA suspend
  for(unsigned int i = 0; i < ETH_TX_DESC_CNT; i++) {
    DMATxDscrTab[i].DESC0 = ETH_DMATXDESC_TCH;  // Chain, CPU owns
    DMATxDscrTab[i].DESC1 = 0;
    DMATxDscrTab[i].DESC2 = (uint32_t)&Tx_Buff[i][0];  // Valid buffer address
    DMATxDscrTab[i].DESC3 = (uint32_t)&DMATxDscrTab[(i + 1) % ETH_TX_DESC_CNT];
  }
  __DSB();

  LOG_DEBUG("TX descriptors initialized");
  #endif

  /* End ETH HAL Init */

  /* Initialize the RX POOL */
  LWIP_MEMPOOL_INIT(RX_POOL);

#if LWIP_ARP || LWIP_ETHERNET

  /* set MAC hardware address length */
  netif->hwaddr_len = ETH_HWADDR_LEN;

  /* set MAC hardware address */
  netif->hwaddr[0] =  heth.Init.MACAddr[0];
  netif->hwaddr[1] =  heth.Init.MACAddr[1];
  netif->hwaddr[2] =  heth.Init.MACAddr[2];
  netif->hwaddr[3] =  heth.Init.MACAddr[3];
  netif->hwaddr[4] =  heth.Init.MACAddr[4];
  netif->hwaddr[5] =  heth.Init.MACAddr[5];

  /* maximum transfer unit */
  netif->mtu = ETH_MAX_PAYLOAD;

  /* Accept broadcast address and ARP traffic */
  /* don't set NETIF_FLAG_ETHARP if this device is not an ethernet one */
  #if LWIP_ARP
    netif->flags |= NETIF_FLAG_BROADCAST | NETIF_FLAG_ETHARP;
  #else
    netif->flags |= NETIF_FLAG_BROADCAST;
  #endif /* LWIP_ARP */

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

      /*
      check_eth_interrupts();
      check_eth_memory_placement();
      diagnose_tx_issue();
      diagnose_hal_state();
      diagnose_tx_buffer();
      dump_tx_descs();
      */

    }

  } else {
    Error_Handler();
  }

#endif /* LWIP_ARP || LWIP_ETHERNET */
}

/**
 * @brief This function should do the actual transmission of the packet. The packet is
 * contained in the pbuf that is passed to the function. This pbuf
 * might be chained.
 *
 * @param netif the lwip network interface structure for this ethernetif
 * @param p the MAC packet to send (e.g. IP packet including MAC addresses and type)
 * @return ERR_OK if the packet could be sent
 *         an err_t value if the packet couldn't be sent
 *
 * @note Returning ERR_MEM here if a DMA queue of your MAC is full can lead to
 *       strange results. You might consider waiting for space in the DMA queue
 *       to become available since the stack doesn't retry to send a packet
 *       dropped because of memory failure (except for the TCP timers).
 */


/* Testing versions */

#if 0
/* Aligned buffer with diagnostics */
static uint8_t aligned_tx_buffer[1536] __attribute__((aligned(4)));

static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
  (void) netif;

  uint32_t i = 0U;
  struct pbuf *q = NULL;
  err_t errval = ERR_OK;
  ETH_BufferTypeDef Txbuffer[ETH_TX_DESC_CNT] = {0};

  memset(Txbuffer, 0 , ETH_TX_DESC_CNT*sizeof(ETH_BufferTypeDef));

  for(q = p; q != NULL; q = q->next)
  {
    if(i >= ETH_TX_DESC_CNT)
      return ERR_IF;

    Txbuffer[i].buffer = q->payload;
    Txbuffer[i].len = q->len;

    // check is it valid ram address {
    if ((q->payload) < (void*)0x20000000) { // RAM starts at => $2000 0000
      // FLASH is under => $0800 0000
      // when not, copy to sram in aligned buffer
      pbuf_copy_partial(p, aligned_tx_buffer, q->len, 0);
      // Setup TX descriptor
      Txbuffer[i].buffer = aligned_tx_buffer;
      Txbuffer[i].len = q->len;
      Txbuffer[i].next = NULL;
    }


    if(i>0)
    {
      Txbuffer[i-1].next = &Txbuffer[i];
    }

    if(q->next == NULL)
    {
      Txbuffer[i].next = NULL;
    }

    i++;
  }

  TxConfig.Length = p->tot_len;
  TxConfig.TxBuffer = Txbuffer;
  TxConfig.pData = p;

  pbuf_ref(p);

  do
  {
    if(HAL_ETH_Transmit_IT(&heth, &TxConfig) == HAL_OK)
    {
      errval = ERR_OK;
    }
    else
    {

      if(HAL_ETH_GetError(&heth) & HAL_ETH_ERROR_BUSY)
      {
        /* Wait for descriptors to become available */
        osSemaphoreAcquire(TxPktSemaphore, ETHIF_TX_TIMEOUT);
        HAL_ETH_ReleaseTxPacket(&heth);
        errval = ERR_BUF;
      }
      else
      {
        /* Other error */
        pbuf_free(p);
        errval =  ERR_IF;
      }
    }
  }while(errval == ERR_BUF);

  return errval;
}
#endif


/* Copy outgoing data to aligned buffer */

#if 1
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
       LOG_DEBUG("TX: Timeout");
       return ERR_TIMEOUT;
     }
     
     HAL_ETH_ReleaseTxPacket(&heth);
     osDelay(1);
   }
 }
#endif 


/* Old function before 1.28 new f7-style driver */

#if 0
static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
  err_t errval;
  struct pbuf *q;
  uint8_t *buffer = (uint8_t *)(heth.TxDesc->Buffer1Addr);
  __IO ETH_DMADescTypeDef *DmaTxDesc;
  uint32_t framelength = 0;
  uint32_t bufferoffset = 0;
  uint32_t byteslefttocopy = 0;
  uint32_t payloadoffset = 0;
  
  DmaTxDesc = heth.TxDesc;
  bufferoffset = 0;
  
  /* copy frame from pbufs to driver buffers */
  for(q = p; q != NULL; q = q->next)
  {
    /* Is this buffer available? If not, goto error */
    if((DmaTxDesc->Status & ETH_DMATXDESC_OWN) != (uint32_t)RESET)
    {
      errval = ERR_USE;
      goto error;
    }
    
    /* Get bytes in current lwIP buffer */
    byteslefttocopy = q->len;
    payloadoffset = 0;
    
    /* Check if the length of data to copy is bigger than Tx buffer size*/
    while( (byteslefttocopy + bufferoffset) > ETH_TX_BUF_SIZE )
    {
      /* Copy data to Tx buffer*/
      memcpy( (uint8_t*)((uint8_t*)buffer + bufferoffset), (uint8_t*)((uint8_t*)q->payload + payloadoffset), (ETH_TX_BUF_SIZE - bufferoffset) );
      
      /* Point to next descriptor */
      DmaTxDesc = (ETH_DMADescTypeDef *)(DmaTxDesc->Buffer2NextDescAddr);
      
      /* Check if the buffer is available */
      if((DmaTxDesc->Status & ETH_DMATXDESC_OWN) != (uint32_t)RESET)
      {
        errval = ERR_USE;
        goto error;
      }
      
      buffer = (uint8_t *)(DmaTxDesc->Buffer1Addr);
      
      byteslefttocopy = byteslefttocopy - (ETH_TX_BUF_SIZE - bufferoffset);
      payloadoffset = payloadoffset + (ETH_TX_BUF_SIZE - bufferoffset);
      framelength = framelength + (ETH_TX_BUF_SIZE - bufferoffset);
      bufferoffset = 0;
    }
    
    /* Copy the remaining bytes */
    memcpy( (uint8_t*)((uint8_t*)buffer + bufferoffset), (uint8_t*)((uint8_t*)q->payload + payloadoffset), byteslefttocopy );
    bufferoffset = bufferoffset + byteslefttocopy;
    framelength = framelength + byteslefttocopy;
  }
  
  /* Prepare transmit descriptors to give to DMA */ 
  HAL_ETH_TransmitFrame(&heth, framelength);
  
  errval = ERR_OK;
  
error:
  
  /* When Transmit Underflow flag is set, clear it and issue a Transmit Poll Demand to resume transmission */
  if ((heth.Instance->DMASR & ETH_DMASR_TUS) != (uint32_t)RESET)
  {
    /* Clear TUS ETHERNET DMA flag */
    heth.Instance->DMASR = ETH_DMASR_TUS;
    
    /* Resume DMA transmission*/
    heth.Instance->DMATPDR = 0;
  }
  return errval;
}
#endif

/* Original MX created output function - BUG in HAL FW > 1.26 */

#if 0
static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
  (void) netif; /* Unused */

  uint32_t i = 0U;
  struct pbuf *q = NULL;
  err_t errval = ERR_OK;
  ETH_BufferTypeDef Txbuffer[ETH_TX_DESC_CNT] = {0};

  memset(Txbuffer, 0 , ETH_TX_DESC_CNT*sizeof(ETH_BufferTypeDef));

  for(q = p; q != NULL; q = q->next)
  {
    if(i >= ETH_TX_DESC_CNT)
      return ERR_IF;

    Txbuffer[i].buffer = q->payload;
    Txbuffer[i].len = q->len;

    if(i>0)
    {
      Txbuffer[i-1].next = &Txbuffer[i];
    }

    if(q->next == NULL)
    {
      Txbuffer[i].next = NULL;
    }

    i++;
  }

  TxConfig.Length = p->tot_len;
  TxConfig.TxBuffer = Txbuffer;
  TxConfig.pData = p;

  pbuf_ref(p);

  do
  {
    if(HAL_ETH_Transmit_IT(&heth, &TxConfig) == HAL_OK)
    {
      errval = ERR_OK;
    }
    else
    {

      if(HAL_ETH_GetError(&heth) & HAL_ETH_ERROR_BUSY)
      {
        /* Wait for descriptors to become available */
        osSemaphoreAcquire(TxPktSemaphore, ETHIF_TX_TIMEOUT);
        HAL_ETH_ReleaseTxPacket(&heth);
        errval = ERR_BUF;
      }
      else
      {
        /* Other error */
        pbuf_free(p);
        errval =  ERR_IF;
      }
    }
  }while(errval == ERR_BUF);

  return errval;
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
  (void) netif; /* Unused */

  struct pbuf *p = NULL;

  if(RxAllocStatus == RX_ALLOC_OK)
  {
    HAL_ETH_ReadData(&heth, (void **)&p);
  }

  return p;
}

/**
 * @brief This function should be called when a packet is ready to be read
 * from the interface. It uses the function low_level_input() that
 * should handle the actual reception of bytes from the network
 * interface. Then the type of the received packet is determined and
 * the appropriate input function is called.
 *
 * @param netif the lwip network interface structure for this ethernetif
 */
void ethernetif_input(void* argument)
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
        #if 0
        /* Periodic stack check */
        uint32_t stack_check_counter;
        if(++stack_check_counter % 100 == 0)
        {
          osThreadId_t thread = osThreadGetId();
          uint32_t stack_space = osThreadGetStackSpace(thread);
          if(stack_space < 128)
          {
            LOG_DEBUG("WARNING: Low stack space: %lu bytes", stack_space);
          }
        }
        #endif
      } while(p!=NULL);
    }
  }
}

#if !LWIP_ARP
/**
 * This function has to be completed by user in case of ARP OFF.
 *
 * @param netif the lwip network interface structure for this ethernetif
 * @return ERR_OK if ...
 */
static err_t low_level_output_arp_off(struct netif *netif, struct pbuf *q, const ip4_addr_t *ipaddr)
{
  err_t errval;
  errval = ERR_OK;

  return errval;

}
#endif /* LWIP_ARP */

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

  /*
   * Initialize the snmp variables and counters inside the struct netif.
   * The last argument should be replaced with your link speed, in units
   * of bits per second.
   */
  // MIB2_INIT_NETIF(netif, snmp_ifType_ethernet_csmacd, LINK_SPEED_OF_YOUR_NETIF_IN_BPS);

  netif->name[0] = IFNAME0;
  netif->name[1] = IFNAME1;

  /* We directly use etharp_output() here to save a function call.
   * You can instead declare your own function an call etharp_output()
   * from it if you have to do some checks before sending (e.g. if link
   * is available...) */
#if LWIP_IPV4
#if LWIP_ARP || LWIP_ETHERNET
#if LWIP_ARP
  netif->output = etharp_output;
#else
  /* The user should write its own code in low_level_output_arp_off function */
  netif->output = low_level_output_arp_off;
#endif /* LWIP_ARP */
#endif /* LWIP_ARP || LWIP_ETHERNET */
#endif /* LWIP_IPV4 */

#if LWIP_IPV6
  netif->output_ip6 = ethip6_output;
#endif /* LWIP_IPV6 */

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

  /* If the Rx Buffer Pool was exhausted, signal the ethernetif_input task to
   * call HAL_ETH_GetRxDataBuffer to rebuild the Rx descriptors. */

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
/*
u32_t sys_now(void)
{
  return HAL_GetTick();
}
*/

/**
  * @brief  Initializes the ETH MSP.
  * @param  ethHandle: ETH handle
  * @retval None
  */

void HAL_ETH_MspInit(ETH_HandleTypeDef* ethHandle)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(ethHandle->Instance==ETH)
  {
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
  }
}

void HAL_ETH_MspDeInit(ETH_HandleTypeDef* ethHandle)
{
  if(ethHandle->Instance==ETH)
  {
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
  }
}


/*******************************************************************************
                       ETH Callback Functions
*******************************************************************************/
/**
  * @brief  Ethernet Rx Transfer completed callback
  * @param  handlerEth: ETH handler
  * @retval None
  */
void HAL_ETH_RxCpltCallback(ETH_HandleTypeDef *handlerEth)
{
  (void) handlerEth; /* Unused */

  //LOG_DEBUG("RX: RxCpltCallback called");
  osSemaphoreRelease(RxPktSemaphore);
}

/**
  * @brief  Ethernet Tx Transfer completed callback
  * @param  handlerEth: ETH handler
  * @retval None
  */
void HAL_ETH_TxCpltCallback(ETH_HandleTypeDef *handlerEth)
{
  (void) handlerEth; /* Unused */

  #if 0
  static uint32_t callback_count = 0;
  callback_count++;
  
  handlerEth->gState = HAL_ETH_STATE_READY;
  
  LOG_DEBUG("TxCallback#%lu: gState reset", callback_count);
  #endif

  osSemaphoreRelease(TxPktSemaphore);
}

/**
  * @brief  Ethernet DMA transfer error callback
  * @param  handlerEth: ETH handler
  * @retval None
  */
void HAL_ETH_ErrorCallback(ETH_HandleTypeDef *handlerEth)
{
  if((HAL_ETH_GetDMAError(handlerEth) & ETH_DMASR_RBUS) == ETH_DMASR_RBUS)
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

/*******************************************************************************
                       Link State Functions
*******************************************************************************/
/**
  * @brief  Check the ETH link state then update ETH driver and netif link accordingly.
  * @retval None
  */
void ethernet_link_thread(void* argument)
{
  ETH_MACConfigTypeDef MACConf = {0};
  int32_t PHYLinkState = 0;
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
  //LOG_DEBUG("TX: TxFreeCallback called for 0x%08lx", (uint32_t)buff);
  pbuf_free((struct pbuf *)buff);
}


/*******************************************************************************
                       Debug Functions
*******************************************************************************/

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

void dump_tx_descs(void)
{
  LOG_DEBUG("TX Descriptors (ETH_TX_DESC_CNT=%d) CurTxDesc=%lu", ETH_TX_DESC_CNT, heth.TxDescList.CurTxDesc);
  for (int i = 0; i < ETH_TX_DESC_CNT; ++i) {
    LOG_DEBUG(" Desc[%d] DESC0=0x%08lx Buffer1Addr=0x%08lx", i,
              (unsigned long)DMATxDscrTab[i].DESC0,
              (unsigned long)DMATxDscrTab[i].DESC3 /* Buffer1Addr location may be DESC3 or platform specific */);
  }
  LOG_DEBUG(" Free TX descs=%d", count_free_tx_desc());
}

void diagnose_tx_issue(void)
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

void diagnose_hal_state(void)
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

void diagnose_tx_buffer(void)
{
  LOG_DEBUG("=== Tx_Buff array ===");
  LOG_DEBUG("  Tx_Buff base: 0x%08lx", (uint32_t)Tx_Buff);
  LOG_DEBUG("  Tx_Buff[0]: 0x%08lx", (uint32_t)&Tx_Buff[0][0]);
  LOG_DEBUG("  Tx_Buff[1]: 0x%08lx", (uint32_t)&Tx_Buff[1][0]);
  LOG_DEBUG("  Tx_Buff[2]: 0x%08lx", (uint32_t)&Tx_Buff[2][0]);
  LOG_DEBUG("  sizeof(Tx_Buff[0]): %lu", sizeof(Tx_Buff[0]));
  LOG_DEBUG("  ETH_MAX_PACKET_SIZE: %d", ETH_MAX_PACKET_SIZE);
}
#endif

