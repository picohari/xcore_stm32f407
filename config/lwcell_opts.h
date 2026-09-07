/**
 * \file            lwcell_opts_template.h
 * \brief           Template config file
 */

/*
 * Copyright (c) 2024 Tilen MAJERLE
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without restriction,
 * including without limitation the rights to use, copy, modify, merge,
 * publish, distribute, sublicense, and/or sell copies of the Software,
 * and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE
 * AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 *
 * This file is part of LwCELL - Lightweight cellular modem AT library.
 *
 * Author:          Tilen MAJERLE <tilen@majerle.eu>
 * Version:         v0.1.1
 */
#ifndef LWCELL_OPTS_HDR_H
#define LWCELL_OPTS_HDR_H

/* Rename this file to "lwcell_opts.h" for your application */

/*
 * Open "include/lwcell/lwcell_opt.h" and
 * copy & replace here settings you want to change values
 */

/* Debug options */
#define LWCELL_CFG_DBG              LWCELL_DBG_ON
#define LWCELL_CFG_DBG_TYPES_ON     LWCELL_CFG_DBG_THREAD | LWCELL_DBG_TYPE_TRACE | LWCELL_DBG_LVL_SEVERE

#define LWCELL_CFG_DBG_INIT         LWCELL_DBG_ON
#define LWCELL_CFG_DBG_MEM          LWCELL_DBG_OFF
#define LWCELL_CFG_DBG_INPUT        LWCELL_DBG_ON
#define LWCELL_CFG_DBG_THREAD       LWCELL_DBG_ON
#define LWCELL_CFG_DBG_ASSERT       LWCELL_DBG_ON
#define LWCELL_CFG_DBG_IPD          LWCELL_DBG_ON
#define LWCELL_CFG_DBG_PBUF         LWCELL_DBG_ON
#define LWCELL_CFG_DBG_CONN         LWCELL_DBG_ON
#define LWCELL_CFG_DBG_VAR          LWCELL_DBG_OFF
#define LWCELL_CFG_DBG_NETCONN      LWCELL_DBG_ON
#define LWCELL_CFG_DBG_GNSS         LWCELL_DBG_ON       /* Enable debug of GNSS module */

#define LWCELL_USART_DMA_RX_BUFF_SIZE       4096        /* USART DMA RX buffer size */

#define LWCELL_CFG_RESET_DELAY_AFTER       15000        /* Delay after bootup or reset */
#define LWCELL_CFG_RESET_ON_INIT               1        /* Perform reset on startup */

#define LWCELL_CFG_AT_ECHO                     0        /* Disable AT echo on module */
#define LWCELL_CFG_INPUT_USE_PROCESS           1        /* Use input processing thread to handle incoming data */

/* Enable network, conn and netconn APIs */
#define LWCELL_CFG_NETWORK                     1        /* Enable network API */
#define LWCELL_CFG_CONN                        1        /* Enable connection API */
#define LWCELL_CFG_NETCONN                     1        /* Enable netconn API */

#define LWCELL_CFG_GNSS                        1        /* Enable GNSS functions */

/* Set default log output to our logging system */
#define LWCELL_CFG_DBG_OUT(fmt, ...)                        \
    do {                                                    \
        extern int log_printf(const char* format, ...);     \
        extern void log_uart(void);                         \
        log_printf(fmt, ##__VA_ARGS__);                     \
        log_uart();                                         \
    } while (0)


#endif /* LWCELL_OPTS_HDR_H */
