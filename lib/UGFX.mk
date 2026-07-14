# uGFX library path
GFXLIB = ./lib/ugfx-2.9

# uGFX main makefile skript
include $(GFXLIB)/gfx.mk

# uGFX driver and boad skript
include $(GFXLIB)/boards/base/STM32F407i-EVK/board.mk

# uGFX source and ..
CSRC   += $(GFXSRC) \

# include directories
INCDIR += $(GFXINC) \

# Path to FATFS library
# FATFS_LIB = $(GFXLIB)/3rdparty/fatfs-0.13/source

#CSRC += $(FATFS_LIB)/ff.c \
		$(FATFS_LIB)/ffsystem.c \
		$(FATFS_LIB)/ffunicode.c \
		$(FATFS_LIB)/diskio.c \

#INCDIR += $(FATFS_LIB)\
