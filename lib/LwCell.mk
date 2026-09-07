# lwcell library path
LIB_LWCELL = ./lib/lwcell/lwcell

# lwcell extras path
LIB_LWCELL_SNIPPETS = ./lib/lwcell/snippets

# lwcell port definition
LIB_LWCELL_SYS_PORT = freeRTOS
# LIB_LWCELL_SYS_PORT = cmsis_os

# lwcell low-level definition (generic driver for STM32 is included with this file)
# CSRC += $(LIB_LWCELL)/src/system/lwcell_ll_stm32_hal.c \

# lwcell source files
CSRC += $(LIB_LWCELL)/src/lwcell/lwcell.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_buff.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_call.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_conn.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_debug.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_device_info.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_evt.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_ftp.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_gnss.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_http.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_input.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_int.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_mem.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_mqtt.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_network.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_operator.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_parser.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_pbuf.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_phonebook.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_ping.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_sim.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_sms.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_threads.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_timeout.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_unicode.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_ussd.c \
		$(LIB_LWCELL)/src/lwcell/lwcell_utils.c \

# lwcell API files
CSRC += ${LIB_LWCELL}/src/api/lwcell_netconn.c \
    	${LIB_LWCELL}/src/api/lwcell_network_api.c \


# lwcell mqtt application
CSRC += ${LIB_LWCELL}/src/apps/mqtt/lwcell_mqtt_client.c \
    	${LIB_LWCELL}/src/apps/mqtt/lwcell_mqtt_client_api.c \
    	${LIB_LWCELL}/src/apps/mqtt/lwcell_mqtt_client_evt.c \

# lwcell snippets & addons
# CSRC += ${LIB_LWCELL_SNIPPETS}/

# lwcell Includes
INCDIR += $(LIB_LWCELL)/src/include \

# lwcell System Port Include
CSRC   += $(LIB_LWCELL)/src/system/lwcell_sys_${LIB_LWCELL_SYS_PORT}.c \

INCDIR += $(LIB_LWCELL)/src/include/system/port/${LIB_LWCELL_SYS_PORT}







