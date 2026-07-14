/*
 * cli_task.c
 *
 * Smart, expandable terminal/CLI task for FreeRTOS + STM32 HAL + FreeRTOS+CLI
 * - Handles simple escape sequences (arrow keys, home/end, delete)
 * - Line editing, history, and basic printable character handling
 * - Uses an ISR-safe queue for received bytes (user must rearm UART in ISR)
 *
 * Notes:
 * - This file is a drop-in replacement for a typical CLI task implementation.
 * - You must provide the HAL UART receive callback to call CLI_RxByteFromISR()
 *   or adapt to your project's UART API.
 * - This implementation intentionally keeps dependencies minimal:
 *     FreeRTOS.h, queue.h, task.h, semphr.h, string.h, stdio.h
 * - Output uses a blocking HAL transmit for simplicity. You can replace with
 *   a non-blocking/transmit-queue approach if needed.
 *
 * Integration checklist:
 *  1) Ensure rx queue is created before enabling UART Rx interrupts.
 *     Call CLI_Init() (or CLI_CreateRxQueue()) before starting reception.
 *  2) In your HAL UART RxCpltCallback call:
 *       void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
 *           (void) huart; // if unused
 *           CLI_RxByteFromISR(rx_byte, &xHigherPriorityTaskWoken);
 *           portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
 *           HAL_UART_Receive_IT(&huartX, &rx_byte, 1); // rearm if using IT
 *       }
 *  3) Register CLI task with FreeRTOS (xTaskCreate) or call CLI_Task() from your task creation code.
 *
 * Copyright: adapted to user's request (smart terminal, escape handling, safety fixes)
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>

#include "cmsis_os2.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "FreeRTOS_CLI.h"   // FreeRTOS+CLI
#include "cli_task.h"
#include "usart.h"          // user should implement HAL transmit wrappers here
#include "log.h"            // optional logging macros
 
/* Configuration -----------------------------------------------------------*/
#ifndef CLI_RX_QUEUE_LENGTH
#define CLI_RX_QUEUE_LENGTH        128
#endif
#ifndef CLI_LINE_BUFFER_SIZE
#define CLI_LINE_BUFFER_SIZE      128
#endif
#ifndef CLI_HISTORY_SIZE
#define CLI_HISTORY_SIZE          8
#endif
 
/* UART send function - adapt to your platform. This example uses HAL blocking.
    Implement in usart.c or modify these wrappers. */
//extern UART_HandleTypeDef huart2; // or the UART handle you use
 
static void cli_send_raw(const char *s, size_t len)
{
    if (len == 0) return;
    HAL_UART_Transmit(&huart3, (uint8_t *)s, (uint16_t)len, 100);
}

static void cli_send_str(const char *s)
{
    cli_send_raw(s, strlen(s));
}

/*
static void cli_send_char(char c)
{
    HAL_UART_Transmit(&huart3, (uint8_t *)&c, 1, 100);
}
*/
 
/* RX queue and helpers ----------------------------------------------------*/
//static QueueHandle_t xRxQueue = NULL;

void CLI_CreateRxQueue(void)
{
    if (xRxQueue == NULL) {
        xRxQueue = xQueueCreate(CLI_RX_QUEUE_LENGTH, sizeof(uint8_t));
        configASSERT(xRxQueue);
    }
}
 
/* ISR-safe call: push a received byte into CLI RX queue. Call from UART ISR.
   xHigherPriorityTaskWoken may be NULL if caller does not need yield info.
void CLI_RxByteFromISR(uint8_t b, BaseType_t *pxHigherPriorityTaskWoken)
{
    if (xRxQueue == NULL) return;
    xQueueSendFromISR(xRxQueue, &b, pxHigherPriorityTaskWoken);
}
*/
    
/* Blocking safe call (from tasks) */
bool CLI_RxByte(uint8_t *pByte, TickType_t ticks)
{
    if (xRxQueue == NULL) return false;
    if (xQueueReceive(xRxQueue, pByte, ticks) == pdTRUE) return true;
    return false;
}
 
/* Terminal/line-editor state ----------------------------------------------*/
typedef enum {
    ES_NORMAL = 0,
    ES_ESC,      // saw ESC (0x1B)
    ES_CSI       // saw ESC [
} esc_state_t;
 
static char linebuf[CLI_LINE_BUFFER_SIZE];
static size_t line_len;
static size_t cursor_pos;
 
/* simple circular history (indexed newest..oldest). stores null-terminated strings */
static char history[CLI_HISTORY_SIZE][CLI_LINE_BUFFER_SIZE];
static int history_count = 0;   // number of entries stored (<= CLI_HISTORY_SIZE)
static int history_head = 0;    // next index to write (newest)
static int history_idx = -1;    // current browsing index (-1 = not browsing)
 
static esc_state_t esc_state = ES_NORMAL;

char *pcOutputString;
 
/* Helpers -----------------------------------------------------------------*/
static void cli_prompt(void)
{
    cli_send_str("\n\r\033[0;32\033[mstm32\033[m:> ");
}
 
static void redraw_line(void)
{
    /* Move to start of line, clear line, print prompt + buffer, move cursor */
    char seq[32];
    // Carriage return + erase to end of line
    cli_send_str("\r\x1B[K");
    cli_send_str("\033[0;32\033[mstm32\033[m:> ");
    cli_send_raw(linebuf, line_len);
    // Move cursor to position (after prompt). If cursor at end, nothing to do.
    size_t after = line_len - cursor_pos;
    if (after > 0) {
        // move left 'after' times
        // Use CSI n D (cursor left)
        int n = (int)after;
        int written = snprintf(seq, sizeof(seq), "\x1B[%dD", n);
        if (written > 0) cli_send_raw(seq, (size_t)written);
    }
}
 
static void insert_char_at_cursor(char c)
{
    if (line_len + 1 >= CLI_LINE_BUFFER_SIZE) return; // no space
    // shift right
    memmove(&linebuf[cursor_pos + 1], &linebuf[cursor_pos], line_len - cursor_pos);
    linebuf[cursor_pos] = c;
    ++line_len;
    ++cursor_pos;
    redraw_line();
}

static void delete_char_before_cursor(void)
{
    if (cursor_pos == 0) return;
    memmove(&linebuf[cursor_pos - 1], &linebuf[cursor_pos], line_len - cursor_pos);
    --cursor_pos;
    --line_len;
    linebuf[line_len] = '\0';
    redraw_line();
}
 
static void delete_char_at_cursor(void)
{
    if (cursor_pos >= line_len) return;
    memmove(&linebuf[cursor_pos], &linebuf[cursor_pos + 1], line_len - cursor_pos - 1);
    --line_len;
    linebuf[line_len] = '\0';
    redraw_line();
}

static void move_cursor_left(void)
{
    if (cursor_pos == 0) return;
    --cursor_pos;
    cli_send_str("\x1B[1D");
}

static void move_cursor_right(void)
{
    if (cursor_pos >= line_len) return;
    ++cursor_pos;
    cli_send_str("\x1B[1C");
}
 
static void history_add(const char *s)
{
    if (s == NULL) return;
    size_t len = strlen(s);
    if (len == 0) return; // don't store empty commands

    // Prevent duplicate consecutive entries
    int prev = (history_head + CLI_HISTORY_SIZE - 1) % CLI_HISTORY_SIZE;
    if (history_count > 0 && strcmp(history[prev], s) == 0) return;

    // write into head
    strncpy(history[history_head], s, CLI_LINE_BUFFER_SIZE - 1);
    history[history_head][CLI_LINE_BUFFER_SIZE - 1] = '\0';
    history_head = (history_head + 1) % CLI_HISTORY_SIZE;
    if (history_count < CLI_HISTORY_SIZE) history_count++;
}

static void history_start_browse(void)
{
    if (history_count == 0) {
        history_idx = -1;
        return;
    }
    history_idx = (history_head + CLI_HISTORY_SIZE - 1) % CLI_HISTORY_SIZE; // newest
}
 
static void history_prev(void) // older (up arrow shows previous command)
{
    if (history_count == 0) return;
    if (history_idx == -1) history_start_browse();
    else history_idx = (history_idx + CLI_HISTORY_SIZE - 1) % CLI_HISTORY_SIZE;
    // copy history into line
    strncpy(linebuf, history[history_idx], CLI_LINE_BUFFER_SIZE - 1);
    linebuf[CLI_LINE_BUFFER_SIZE - 1] = '\0';
    line_len = strlen(linebuf);
    cursor_pos = line_len;
    redraw_line();
}

static void history_next(void) // newer
{
    if (history_count == 0) return;
    if (history_idx == -1) return; // nothing to do
    history_idx = (history_idx + 1) % CLI_HISTORY_SIZE;
    if (history_idx == history_head % CLI_HISTORY_SIZE) {
        // passed newest -> clear
        linebuf[0] = '\0';
        line_len = 0;
        cursor_pos = 0;
        history_idx = -1;
    } else {
        strncpy(linebuf, history[history_idx], CLI_LINE_BUFFER_SIZE - 1);
        linebuf[CLI_LINE_BUFFER_SIZE - 1] = '\0';
        line_len = strlen(linebuf);
        cursor_pos = line_len;
    }
    redraw_line();
}
 
/* ESC/Csi handling --------------------------------------------------------*/
static void handle_csi_sequence(char final)
{
    switch (final) {
        case 'A': // Up
            history_prev();
            break;
        case 'B': // Down
            history_next();
            break;
        case 'C': // Right
            move_cursor_right();
            break;
        case 'D': // Left
            move_cursor_left();
            break;
        case 'H': // Home
            while (cursor_pos > 0) move_cursor_left();
            break;
        case 'F': // End
            while (cursor_pos < line_len) move_cursor_right();
            break;
        case '3': // Delete sequence often ESC [ 3 ~ -> need to handle tilde
            // handled outside when we see '~'
            break;
        default:
            break;
    }
}

/* Main CLI processing -----------------------------------------------------*/
static void process_enter_line(void)
{
    // Null-terminate
    linebuf[line_len] = '\0';

    // Echo newline
    cli_send_str("\r\n");

    if (line_len > 0) {
        // Add to history
        history_add(linebuf);

        // Process command via FreeRTOS+CLI
        BaseType_t xMoreDataToFollow;
        do {
            /* FreeRTOS_CLIProcessCommand expects a null-terminated string and
            writes to the provided output buffer. Use a reasonably sized
            buffer on the stack (but bounded). */
            //char output[256];
            memset(pcOutputString, 0, configCOMMAND_INT_MAX_OUTPUT_SIZE);
            xMoreDataToFollow = FreeRTOS_CLIProcessCommand(linebuf, pcOutputString, configCOMMAND_INT_MAX_OUTPUT_SIZE);
            if (strlen(pcOutputString) > 0) cli_send_str(pcOutputString);
        } while (xMoreDataToFollow != pdFALSE);
    }

    // reset line for next input
    line_len = 0;
    cursor_pos = 0;
    linebuf[0] = '\0';
    history_idx = -1;

    cli_prompt();
}

void CLI_thread(void *pvParameters)
{
    (void) pvParameters;

    CLI_CreateRxQueue();
    vRegisterSampleCLICommands();

    pcOutputString = FreeRTOS_CLIGetOutputBuffer();

    osDelay(1000);

    // Initial prompt
    // cli_send_str("\r\nWelcome! Type 'help' for commands.\r\n");
    cli_prompt();

    for (;;) {
        uint8_t b;
        if (!CLI_RxByte(&b, portMAX_DELAY)) continue;

        // Process byte with escape state machine
        if (esc_state == ES_NORMAL) {
            if (b == 0x1B) { // ESC
                esc_state = ES_ESC;
            } else if (b == '\r' || b == '\n') {
                process_enter_line();
            } else if (b == '\b' || b == 127) { // backspace (127 DEL)
                delete_char_before_cursor();
            } else if (b >= 0x20 && b <= 0x7E) { // printable ASCII
                insert_char_at_cursor((char)b);
            } else {
                // ignore other control chars for now
            }
        } else if (esc_state == ES_ESC) {
            if (b == '[') {
                esc_state = ES_CSI;
            } else {
                // unsupported sequence, reset
                esc_state = ES_NORMAL;
            }
        } else if (esc_state == ES_CSI) {
            // CSI sequences can be in forms: <final>  or <n><final> or <n>~
            if ((b >= 'A' && b <= 'D') || b == 'H' || b == 'F') {
                handle_csi_sequence((char)b);
                esc_state = ES_NORMAL;
            } else if (b == '3') {
                // expect '~' next for delete
                // read next byte (blocking short time)
                uint8_t nb;
                if (CLI_RxByte(&nb, pdMS_TO_TICKS(10))) {
                    if (nb == '~') delete_char_at_cursor();
                }
                esc_state = ES_NORMAL;
            } else if (b >= '0' && b <= '9') {
                // consume parameter(s) until a final byte
                // implement simple consume until a letter or '~'
                uint8_t paramBuf[8];
                size_t pi = 0;
                paramBuf[pi++] = b;
                // read with small timeout to collect the rest of sequence
                uint8_t nb;
                for (;;) {
                    if (!CLI_RxByte(&nb, pdMS_TO_TICKS(10))) break;
                    paramBuf[pi++] = nb;
                    if ((nb >= 'A' && nb <= 'Z') || (nb >= 'a' && nb <= 'z') || nb == '~') break;
                    if (pi >= sizeof(paramBuf)) break;
                }
                // handle simple delete case ending with '~'
                if (paramBuf[pi-1] == '~') {
                    if (paramBuf[0] == '3') delete_char_at_cursor();
                }
                esc_state = ES_NORMAL;
            } else {
                // unknown, reset
                esc_state = ES_NORMAL;
            }
        }
    }
}


/* Optional helper: register CLI task creation convenience */
BaseType_t CLI_StartTask(UBaseType_t uxPriority, uint16_t usStackDepth)
{
    CLI_CreateRxQueue();
    BaseType_t rc = xTaskCreate((TaskFunction_t)CLI_thread, "CLI", usStackDepth, NULL, uxPriority, NULL);
    return rc;
}

/* END OF FILE */
