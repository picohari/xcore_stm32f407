# STM HAL driver 1.28.3
LIB_HAL = ./drv/$(MCU_FAMILY)_HAL_1.28.3

HAL_SRC = $(LIB_HAL)/Src

CSRC += $(HAL_SRC)/stm32f4xx_hal_adc.c \
		$(HAL_SRC)/stm32f4xx_hal_adc_ex.c \
		$(HAL_SRC)/stm32f4xx_hal.c \
		$(HAL_SRC)/stm32f4xx_hal_cec.c \
		$(HAL_SRC)/stm32f4xx_hal_cortex.c \
		$(HAL_SRC)/stm32f4xx_hal_crc.c \
		$(HAL_SRC)/stm32f4xx_hal_cryp.c \
		$(HAL_SRC)/stm32f4xx_hal_cryp_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_dac.c \
		$(HAL_SRC)/stm32f4xx_hal_dac_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_dcmi.c \
		$(HAL_SRC)/stm32f4xx_hal_dcmi_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_dfsdm.c \
		$(HAL_SRC)/stm32f4xx_hal_dma2d.c \
		$(HAL_SRC)/stm32f4xx_hal_dma.c \
		$(HAL_SRC)/stm32f4xx_hal_dma_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_dsi.c \
		$(HAL_SRC)/stm32f4xx_hal_exti.c \
		$(HAL_SRC)/stm32f4xx_hal_flash.c \
		$(HAL_SRC)/stm32f4xx_hal_flash_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_flash_ramfunc.c \
		$(HAL_SRC)/stm32f4xx_hal_fmpi2c.c \
		$(HAL_SRC)/stm32f4xx_hal_fmpi2c_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_fmpsmbus.c \
		$(HAL_SRC)/stm32f4xx_hal_gpio.c \
		$(HAL_SRC)/stm32f4xx_hal_hash.c \
		$(HAL_SRC)/stm32f4xx_hal_hash_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_hcd.c \
		$(HAL_SRC)/stm32f4xx_hal_i2c.c \
		$(HAL_SRC)/stm32f4xx_hal_i2c_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_i2s.c \
		$(HAL_SRC)/stm32f4xx_hal_i2s_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_irda.c \
		$(HAL_SRC)/stm32f4xx_hal_iwdg.c \
		$(HAL_SRC)/stm32f4xx_hal_lptim.c \
		$(HAL_SRC)/stm32f4xx_hal_ltdc.c \
		$(HAL_SRC)/stm32f4xx_hal_ltdc_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_mmc.c \
		$(HAL_SRC)/stm32f4xx_hal_nand.c \
		$(HAL_SRC)/stm32f4xx_hal_nor.c \
		$(HAL_SRC)/stm32f4xx_hal_pccard.c \
		$(HAL_SRC)/stm32f4xx_hal_pcd.c \
		$(HAL_SRC)/stm32f4xx_hal_pcd_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_pwr.c \
		$(HAL_SRC)/stm32f4xx_hal_pwr_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_qspi.c \
		$(HAL_SRC)/stm32f4xx_hal_rcc.c \
		$(HAL_SRC)/stm32f4xx_hal_rcc_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_rng.c \
		$(HAL_SRC)/stm32f4xx_hal_rtc.c \
		$(HAL_SRC)/stm32f4xx_hal_rtc_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_sai.c \
		$(HAL_SRC)/stm32f4xx_hal_sai_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_sd.c \
		$(HAL_SRC)/stm32f4xx_hal_sdram.c \
		$(HAL_SRC)/stm32f4xx_hal_smartcard.c \
		$(HAL_SRC)/stm32f4xx_hal_smbus.c \
		$(HAL_SRC)/stm32f4xx_hal_spdifrx.c \
		$(HAL_SRC)/stm32f4xx_hal_spi.c \
		$(HAL_SRC)/stm32f4xx_hal_sram.c \
		$(HAL_SRC)/stm32f4xx_hal_tim.c \
		$(HAL_SRC)/stm32f4xx_hal_tim_ex.c \
		$(HAL_SRC)/stm32f4xx_hal_uart.c \
		$(HAL_SRC)/stm32f4xx_hal_usart.c \
		$(HAL_SRC)/stm32f4xx_hal_wwdg.c \
		$(HAL_SRC)/stm32f4xx_ll_adc.c \
		$(HAL_SRC)/stm32f4xx_ll_crc.c \
		$(HAL_SRC)/stm32f4xx_ll_dac.c \
		$(HAL_SRC)/stm32f4xx_ll_dma2d.c \
		$(HAL_SRC)/stm32f4xx_ll_dma.c \
		$(HAL_SRC)/stm32f4xx_ll_exti.c \
		$(HAL_SRC)/stm32f4xx_ll_fmc.c \
		$(HAL_SRC)/stm32f4xx_ll_fmpi2c.c \
		$(HAL_SRC)/stm32f4xx_ll_fsmc.c \
		$(HAL_SRC)/stm32f4xx_ll_gpio.c \
		$(HAL_SRC)/stm32f4xx_ll_i2c.c \
		$(HAL_SRC)/stm32f4xx_ll_lptim.c \
		$(HAL_SRC)/stm32f4xx_ll_pwr.c \
		$(HAL_SRC)/stm32f4xx_ll_rcc.c \
		$(HAL_SRC)/stm32f4xx_ll_rng.c \
		$(HAL_SRC)/stm32f4xx_ll_rtc.c \
		$(HAL_SRC)/stm32f4xx_ll_sdmmc.c \
		$(HAL_SRC)/stm32f4xx_ll_spi.c \
		$(HAL_SRC)/stm32f4xx_ll_tim.c \
		$(HAL_SRC)/stm32f4xx_ll_usart.c \
		$(HAL_SRC)/stm32f4xx_ll_usb.c \
		$(HAL_SRC)/stm32f4xx_ll_utils.c \

# New, F7-style driver modules
CSRC +=	$(HAL_SRC)/stm32f4xx_hal_eth.c \
		$(HAL_SRC)/stm32f4xx_hal_can.c \

# Legacy driver modules
#CSRC += $(HAL_SRC)/Legacy/stm32f4xx_hal_eth.c \
		 $(HAL_SRC)/Legacy/stm32f4xx_hal_can.c \

# Only available in 1.28.3
CSRC += $(HAL_SRC)/stm32f4xx_hal_fmpsmbus_ex.c \

# Unused templates, came up here by ls'ing the directory
		#$(HAL_SRC)/stm32f4xx_hal_msp_template.c \
		#$(HAL_SRC)/stm32f4xx_hal_timebase_rtc_alarm_template.c \
		#$(HAL_SRC)/stm32f4xx_hal_timebase_rtc_wakeup_template.c \
		#$(HAL_SRC)/stm32f4xx_hal_timebase_tim_template.c \

# Includes
INCDIR += $(LIB_HAL)/Inc \
	   += $(LIB_HAL)/Inc/Legacy \
