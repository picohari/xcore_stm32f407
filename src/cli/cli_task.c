

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>

/* Example includes. */
#include "cmsis_os2.h"
#include "FreeRTOS.h"
#include "queue.h"

#include "cli_task.h"
#include "usart.h"
#include "log.h"




#define BUFFER_LEN 32
#define CLI_BUFFER_SIZE   1024


static char input[BUFFER_LEN];
static char input_b[BUFFER_LEN];

static char send_buffer[CLI_BUFFER_SIZE];

static void cli_writef (const char * format, ...)
{
  va_list args;
  unsigned int len = strlen(send_buffer);

  va_start(args, format);
  vsnprintf(&send_buffer[len], CLI_BUFFER_SIZE - len, format, args);
  va_end(args);

  HAL_UART_Transmit(&huart3, (uint8_t *)send_buffer, strlen(send_buffer), 0xFFFF);

  memset(send_buffer, 0, sizeof(send_buffer));

  return;
}




void CLI_thread(void *argument)
{

  (void) argument;

  static uint8_t saved = 0;
  static uint8_t index = 0;
  static uint8_t printPrompt = 1;

  uint8_t rx_char;

  char *pcOutputString;
  portBASE_TYPE xReturned;

  pcOutputString = FreeRTOS_CLIGetOutputBuffer();

  /* Register two command line commands to show task stats and run time stats respectively. */
  vRegisterSampleCLICommands();

  osDelay(1000);

  while(1) {

    /* Do we have to print the prompt? */
    if(printPrompt) {
      cli_writef("\r\n\033[0;32\033[mstm32\033[m:> ");
      //vt100_puts("> ");
      
      printPrompt = 0;
      memset(input, 0, sizeof(input));
    }


    //int const queue_rc = osMessageQueueGet(xRxQueue, &rx_char, NULL, 0);
    int const queue_rc = xQueueReceive(xRxQueue, &rx_char, portMAX_DELAY);
    if (queue_rc == pdFALSE) {
        index = 0;
        continue; // Try again
    }

    /* We have a character to process */
    //LOG_DEBUG("got:'%c'", rx_char);

    /* Check for simple line control characters (BS || DEL)*/
    if(((rx_char == 0x08) || (rx_char == 0x7f)) && index) {

      /* User pressed backspace */
      cli_writef("\010 \010");    /* Obliterate character */
      //vt100_putc('\b');
      index--;                    /* Then keep track of how many are left */
      input[index] = '\0';        /* Then remove it from the buffer */

    } else if(rx_char == '!') {   /* '!' repeats the last command */

      if(saved) {                 /* But only if we have something saved */
        strcpy(input, input_b);   /* Restore the command */
        //cli_writef("HIS: %s",input);
        index = strlen(input);
        goto parseme;
      }
    } else if(isprint((unsigned int) rx_char)) {

      /* We are only going to save printable characters */
      if(index >= sizeof(input)) {

        /* We are out of space */
        cli_writef("\x07");       /* Beep */
        continue;                 /* TODO: Check this!*/

      } else {

        /* Store char in buffer */
        input[index] = rx_char;
        index++;

        /* Echo it back to the user */
        cli_writef("%c", rx_char);
        //vt100_putc(rx_char);
      }
    } else if(rx_char == 0x1b) {  /* ESC Key - forward to terminal only */
        //vt100_putc(rx_char);

    } else if(rx_char == '\r') {

      /* Skip if empty input */
      if(index == 0) {
        printPrompt = 1;
        continue;
      }

      /* NULL Terminate anything we have received */
      input[index] = '\0';

      /* save current buffer in case we want to re-do the command */
      strcpy(input_b, input);
      saved = 1;

      /* The user pressed enter, parse the command */
    
    parseme:
      /* Send CR to console */
      cli_writef("\r\n");
      //vt100_putc('\r'); 
      index = 0;
      
      do {
        xReturned = FreeRTOS_CLIProcessCommand(input, pcOutputString, configCOMMAND_INT_MAX_OUTPUT_SIZE);
        cli_writef("%s", pcOutputString);
        //vt100_puts(pcOutputString);

      } while( xReturned != pdFALSE );

      printPrompt = 1;
      //vt100_putc('\r');
    }

    osDelay(1);

  }

}

