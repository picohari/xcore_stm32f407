# LwIP library path
LIB_LWIP = ./lib/LwIP-2.1.2

# LwIP source folder
LWIP_SRC = $(LIB_LWIP)/src

# Mapping for lwIP make
LWIPDIR = $(LWIP_SRC)

LWIP_INCLUDE_DIRS = $(LWIP_SRC)/include \
					$(LIB_LWIP)/system \
					./src/config \

# Basic lwIP files inclusion
#include $(LWIP_SRC)/Filelists.mk

CSRC += $(LWIP_SRC)/netif/ppp/auth.c \
		$(LWIP_SRC)/netif/ppp/ccp.c \
		$(LWIP_SRC)/netif/ppp/chap_ms.c \
		$(LWIP_SRC)/netif/ppp/chap-md5.c \
		$(LWIP_SRC)/netif/ppp/chap-new.c \
		$(LWIP_SRC)/netif/ppp/demand.c \
		$(LWIP_SRC)/netif/ppp/eap.c \
		$(LWIP_SRC)/netif/ppp/eui64.c \
		$(LWIP_SRC)/netif/ppp/fsm.c \
		$(LWIP_SRC)/netif/ppp/ipcp.c \
		$(LWIP_SRC)/netif/ppp/ipv6cp.c \
		$(LWIP_SRC)/netif/ppp/lcp.c \
		$(LWIP_SRC)/netif/ppp/magic.c \
		$(LWIP_SRC)/netif/ppp/mppe.c \
		$(LWIP_SRC)/netif/ppp/multilink.c \
		$(LWIP_SRC)/netif/ppp/ppp.c \
		$(LWIP_SRC)/netif/ppp/pppapi.c \
		$(LWIP_SRC)/netif/ppp/pppcrypt.c \
		$(LWIP_SRC)/netif/ppp/pppoe.c \
		$(LWIP_SRC)/netif/ppp/pppol2tp.c \
		$(LWIP_SRC)/netif/ppp/pppos.c \
		$(LWIP_SRC)/netif/ppp/upap.c \
		$(LWIP_SRC)/netif/ppp/utils.c \
		$(LWIP_SRC)/netif/ppp/vj.c \
		$(LWIP_SRC)/netif/bridgeif.c \
		$(LWIP_SRC)/netif/bridgeif_fdb.c \
		$(LWIP_SRC)/netif/ethernet.c \
		$(LWIP_SRC)/netif/lowpan6.c \
		$(LWIP_SRC)/netif/lowpan6_ble.c \
		$(LWIP_SRC)/netif/lowpan6_common.c \
		$(LWIP_SRC)/netif/slipif.c \
		$(LWIP_SRC)/netif/zepif.c \
		$(LWIP_SRC)/netif/ppp/ecp.c \
		$(LWIP_SRC)/apps/http/httpd.c \
		$(LWIP_SRC)/apps/http/fs.c \
		$(LWIP_SRC)/api/api_lib.c \
		$(LWIP_SRC)/api/netbuf.c \
		$(LWIP_SRC)/api/netifapi.c \
		$(LWIP_SRC)/api/api_msg.c \
		$(LWIP_SRC)/api/sockets.c \
		$(LWIP_SRC)/api/netdb.c \
		$(LWIP_SRC)/api/err.c \
		$(LWIP_SRC)/api/if_api.c \
		$(LWIP_SRC)/api/tcpip.c \
		$(LWIP_SRC)/core/tcp_in.c \
		$(LWIP_SRC)/core/inet_chksum.c \
		$(LWIP_SRC)/core/mem.c \
		$(LWIP_SRC)/core/tcp.c \
		$(LWIP_SRC)/core/altcp.c \
		$(LWIP_SRC)/core/altcp_tcp.c \
		$(LWIP_SRC)/core/init.c \
		$(LWIP_SRC)/core/sys.c \
		$(LWIP_SRC)/core/def.c \
		$(LWIP_SRC)/core/stats.c \
		$(LWIP_SRC)/core/tcp_out.c \
		$(LWIP_SRC)/core/raw.c \
		$(LWIP_SRC)/core/timeouts.c \
		$(LWIP_SRC)/core/ip.c \
		$(LWIP_SRC)/core/memp.c \
		$(LWIP_SRC)/core/udp.c \
		$(LWIP_SRC)/core/pbuf.c \
		$(LWIP_SRC)/core/altcp_alloc.c \
		$(LWIP_SRC)/core/dns.c \
		$(LWIP_SRC)/core/netif.c \
		$(LWIP_SRC)/core/ipv4/ip4_frag.c \
		$(LWIP_SRC)/core/ipv4/autoip.c \
		$(LWIP_SRC)/core/ipv4/ip4.c \
		$(LWIP_SRC)/core/ipv4/igmp.c \
		$(LWIP_SRC)/core/ipv4/etharp.c \
		$(LWIP_SRC)/core/ipv4/ip4_addr.c \
		$(LWIP_SRC)/core/ipv4/dhcp.c \
		$(LWIP_SRC)/core/ipv4/icmp.c \
		$(LWIP_SRC)/core/ipv6/inet6.c \
		$(LWIP_SRC)/core/ipv6/mld6.c \
		$(LWIP_SRC)/core/ipv6/ip6_addr.c \
		$(LWIP_SRC)/core/ipv6/nd6.c \
		$(LWIP_SRC)/core/ipv6/icmp6.c \
		$(LWIP_SRC)/core/ipv6/ethip6.c \
		$(LWIP_SRC)/core/ipv6/ip6_frag.c \
		$(LWIP_SRC)/core/ipv6/ip6.c \
		$(LWIP_SRC)/core/ipv6/dhcp6.c \
		$(LWIP_SRC)/apps/mqtt/mqtt.c \



#		$(LWIPNOAPPSFILES) \
		$(LWIPAPPFILES) \

CSRC +=   $(LIB_LWIP)/system/OS/sys_arch.c \

INCDIR += $(LWIP_INCLUDE_DIRS) \



# Application specific source files
#CSRC += $(LWIP_SRC)/apps/http/fs_custom.c \

#INCDIR += $(LWIP_SRC)/apps/http \

#CSRC += $(LWIP_SRC)/apps/httpd/base64.c \
#        $(LWIP_SRC)/apps/httpd/sha1_ws.c \
