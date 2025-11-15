# Source files of project

# OS related
CSRC += ./src/os/log.c \
		./src/os/syscalls.c \
		./src/os/sysmem.c \
		./src/os/freertos.c \
		./src/os/lwip.c \

# HAL & Drivers
CSRC += ./src/hal/stm32f4xx_hal_msp.c \
		./src/hal/stm32f4xx_hal_timebase_tim.c \
		./src/hal/stm32f4xx_it.c \

# Hardware API
CSRC += ./src/hw/usart/usart.c \
		./src/hw/gpio/gpio.c \
		./src/hw/timer/tim.c \
		./src/hw/ethernet/ethernetif.c \
		./src/hw/nand_flash/fsmc.c \

# Addons & Modules
CSRC += ./src/cli/cli_task.c \
		./src/cli/cli_commands.c \

# Main Application
CSRC += ./src/main.c \


# Includes Hardware & HAL
INCDIR += ./src/hw/usart \
		  ./src/hw/gpio \
		  ./src/hw/timer \
		  ./src/hw/ethernet \
		  ./src/hw/nand_flash \

# Includes OS & Application
INCDIR += ./config \
		  ./src \
		  ./src/hal \
		  ./src/os \
		  ./src/cli \

