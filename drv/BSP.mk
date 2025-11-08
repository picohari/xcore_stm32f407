
LIB_BSP = ./drv/BSP


CSRC +=  $(LIB_BSP)/Components/dp83848/dp83848.c \

#$(LIB_BSP)/XCore407I/XCore407I.c \

INCDIR += $(LIB_BSP)/XCore407I \
		  $(LIB_BSP)/Components/dp83848 \
