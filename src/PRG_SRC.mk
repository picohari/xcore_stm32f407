# Global application path
PRG_SRC = ./src

# HTTPD Server
CSRC += $(PRG_SRC)/srv/httpd/httpd_server.c \
		$(PRG_SRC)/srv/httpd/cgi_functions.c \
		# $(SRC_SYS)/srv/httpd/fsdata_custom.c \  # Already included in fs.c through HTTPD_FSDATA_FILE

# Rotary encoder wheel
CSRC += $(PRG_SRC)/hw/encoder/encoder.c \

# Main application
CSRC += $(PRG_SRC)/app/linuxcnc_ctrl.c \

# Application includes
INCDIR += $(PRG_SRC)/srv/httpd \
		  $(PRG_SRC)/hw/encoder \
		  $(PRG_SRC)/app \

