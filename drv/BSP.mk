# Board supply packages, all kind of low-level drivers
LIB_BSP = ./drv/BSP

# Sources
CSRC +=  $(LIB_BSP)/XCore407I/XCore407I.c \
		 $(LIB_BSP)/Components/dp83848/dp83848.c \

# Includes
INCDIR += $(LIB_BSP)/XCore407I \
		  $(LIB_BSP)/Components/dp83848 \
