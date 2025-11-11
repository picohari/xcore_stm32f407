# Source files of project

# OS related
CSRC += ./src/os/freertos.c \
		./src/os/lwip.c \
		./src/os/syscalls.c \
		./src/os/sysmem.c \
		./src/os/log.c \

# HAL & Drivers
CSRS += ./src/hal/stm32f4xx_hal_msp.c \
		./src/hal/stm32f4xx_hal_timebase_tim.c \
		./src/hal/stm32f4xx_it.c \

# Hardware API
CSRC += ./src/hw/ethernet/ethernetif.c \
		./src/hw/gpio/gpio.c \
		./src/hw/timer/tim.c \
		./src/hw/usart/usart.c \
		./src/hw/nand_flash/fsmc_mx.c \


# Main Application
CSRC += ./src/main.c \


# Includes Hardware & HAL
INCDIR += ./src/hw/ethernet \
		  ./src/hw/gpio \
		  ./src/hw/timer \
		  ./src/hw/usart \
		  ./src/hw/nand_flash \

# Includes OS & Application
INCDIR += ./config \
		  ./src \
		  ./src/hal \
		  ./src/os \

