#ifndef __CLI_TASK_H__
#define __CLI_TASK_H__


#include "config.h"

#include "FreeRTOS.h"
#include "task.h"

#include "FreeRTOS_CLI.h"


/* The CLI commands are defined in CLI-commands.c. */
void vRegisterSampleCLICommands( void );

void CLI_thread(void *argument);

#endif /* __CLI_TASK_H__ */