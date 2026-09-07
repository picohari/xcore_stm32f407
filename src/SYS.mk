# Source files of project
SRC_SYS = ./src

# OS related
CSRC += $(SRC_SYS)/os/log.c \
		$(SRC_SYS)/os/syscalls.c \
		$(SRC_SYS)/os/sysmem.c \
		$(SRC_SYS)/os/freertos.c \
		$(SRC_SYS)/os/lwip.c \

# HAL & Drivers
CSRC += $(SRC_SYS)/hal/stm32f4xx_hal_msp.c \
		$(SRC_SYS)/hal/stm32f4xx_hal_timebase_tim.c \
		$(SRC_SYS)/hal/stm32f4xx_it.c \

# Hardware API
CSRC += $(SRC_SYS)/hw/usart/usart.c \
		$(SRC_SYS)/hw/gpio/gpio.c \
		$(SRC_SYS)/hw/timer/tim.c \
		$(SRC_SYS)/hw/ethernet/ethernetif.c \
		$(SRC_SYS)/hw/nand_flash/fsmc.c \
		$(SRC_SYS)/hw/rtc/rt_clock.c \

# Addons & Modules
CSRC += $(SRC_SYS)/cli/cli_task.c \
		$(SRC_SYS)/cli/cli_commands.c \

# Main Application
CSRC += $(SRC_SYS)/main.c \

# Includes Hardware & HAL
INCDIR += $(SRC_SYS)/hw/usart \
		  $(SRC_SYS)/hw/gpio \
		  $(SRC_SYS)/hw/timer \
		  $(SRC_SYS)/hw/ethernet \
		  $(SRC_SYS)/hw/nand_flash \
		  $(SRC_SYS)/hw/rtc \

# Includes OS & Application
INCDIR += ./config \
		  $(SRC_SYS) \
		  $(SRC_SYS)/hal \
		  $(SRC_SYS)/os \
		  $(SRC_SYS)/cli \


