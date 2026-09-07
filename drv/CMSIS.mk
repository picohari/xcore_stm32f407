# CPU & STARTUP CMSIS
LIB_CMSIS = ./drv/CMSIS-5.6.0

# Loads only bare-metal startup code and system definitions for this processor

MCU_FAMILY_LOWERCASE = $(shell echo $(MCU_FAMILY) | tr '[:upper:]' '[:lower:]')

MCU_MODEL_FAMILY_LOWERCASE  = $(shell echo $(MCU_MODEL_FAMILY) | tr '[:upper:]' '[:lower:]')


#USE_OPT += -DCMSIS_device_header=\"$(MCU_FAMILY_LOWERCASE).h\"

# C system code
CSRC   += $(LIB_CMSIS)/Device/ST/$(MCU_FAMILY)/Source/Templates/system_$(MCU_FAMILY_LOWERCASE).c

# Assembler startup code
ASMSRC += $(LIB_CMSIS)/Device/ST/$(MCU_FAMILY)/Source/Templates/gcc/startup_$(MCU_MODEL_FAMILY_LOWERCASE).s

# Includes
INCDIR += $(LIB_CMSIS)/Device/ST/$(MCU_FAMILY)/Include \
          $(LIB_CMSIS)/Include \


# See FreeRTOS makefile for cmsis_os2 sources