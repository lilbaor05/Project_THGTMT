####################################################################
# Automatically-generated file. Do not edit!                       #
# Makefile Version 16                                              #
####################################################################

BASE_SDK_PATH = C:/Users/Nguyen\ Gia\ Bao/SimplicityStudio/SDKs/simplicity_sdk_3
BASE_PKG_PATH = C:/Users/Nguyen\ Gia\ Bao/.silabs/slt/installs
UNAME:=$(shell $(POSIX_TOOL_PATH)uname -s | $(POSIX_TOOL_PATH)sed -e 's/^\(CYGWIN\).*/\1/' | $(POSIX_TOOL_PATH)sed -e 's/^\(MINGW\).*/\1/')
ifeq ($(UNAME),MINGW)
# Translate "C:/super" into "/C/super" for MinGW make.
SDK_PATH := /$(shell $(POSIX_TOOL_PATH)echo $(BASE_SDK_PATH) | sed s/://)
PKG_PATH := /$(shell $(POSIX_TOOL_PATH)echo $(BASE_PKG_PATH) | sed s/://)
endif
SDK_PATH ?= $(BASE_SDK_PATH)
PKG_PATH ?= $(BASE_PKG_PATH)
COPIED_SDK_PATH ?= simplicity_sdk_2024.6.0

# This uses the explicit build rules below
PROJECT_SOURCE_FILES =

C_SOURCE_FILES   += $(filter %.c, $(PROJECT_SOURCE_FILES))
CXX_SOURCE_FILES += $(filter %.cpp, $(PROJECT_SOURCE_FILES))
CXX_SOURCE_FILES += $(filter %.cc, $(PROJECT_SOURCE_FILES))
ASM_SOURCE_FILES += $(filter %.s, $(PROJECT_SOURCE_FILES))
ASM_SOURCE_FILES += $(filter %.S, $(PROJECT_SOURCE_FILES))
LIB_FILES        += $(filter %.a, $(PROJECT_SOURCE_FILES))

C_DEFS += \
 '-DEFR32MG21A020F1024IM32=1' \
 '-DSL_BOARD_NAME="BRD4180B"' \
 '-DSL_BOARD_REV="A03"' \
 '-DHARDWARE_BOARD_DEFAULT_RF_BAND_2400=1' \
 '-DHARDWARE_BOARD_SUPPORTS_1_RF_BAND=1' \
 '-DHARDWARE_BOARD_SUPPORTS_RF_BAND_2400=1' \
 '-DHFXO_FREQ=38400000' \
 '-DSL_COMPONENT_CATALOG_PRESENT=1' \
 '-DCMSIS_NVIC_VIRTUAL=1' \
 '-DCMSIS_NVIC_VIRTUAL_HEADER_FILE="cmsis_nvic_virtual.h"' \
 '-DMBEDTLS_CONFIG_FILE=<sl_mbedtls_config.h>' \
 '-DSL_MEMORY_POOL_LIGHT=1' \
 '-DSL_CODE_COMPONENT_POWER_MANAGER=power_manager' \
 '-DMBEDTLS_PSA_CRYPTO_CONFIG_FILE=<psa_crypto_config.h>' \
 '-DSL_RAIL_LIB_MULTIPROTOCOL_SUPPORT=0' \
 '-DSL_RAIL_UTIL_PA_CONFIG_HEADER=<sl_rail_util_pa_config.h>' \
 '-DSL_CODE_COMPONENT_CORE=core' \
 '-DSL_CODE_COMPONENT_SLEEPTIMER=sleeptimer' \
 '-DSLI_RADIOAES_REQUIRES_MASKING=1'

ASM_DEFS += \
 '-DEFR32MG21A020F1024IM32=1' \
 '-DSL_BOARD_NAME="BRD4180B"' \
 '-DSL_BOARD_REV="A03"' \
 '-DHARDWARE_BOARD_DEFAULT_RF_BAND_2400=1' \
 '-DHARDWARE_BOARD_SUPPORTS_1_RF_BAND=1' \
 '-DHARDWARE_BOARD_SUPPORTS_RF_BAND_2400=1' \
 '-DHFXO_FREQ=38400000' \
 '-DSL_COMPONENT_CATALOG_PRESENT=1' \
 '-DCMSIS_NVIC_VIRTUAL=1' \
 '-DCMSIS_NVIC_VIRTUAL_HEADER_FILE="cmsis_nvic_virtual.h"' \
 '-DMBEDTLS_CONFIG_FILE=<sl_mbedtls_config.h>' \
 '-DSL_MEMORY_POOL_LIGHT=1' \
 '-DSL_CODE_COMPONENT_POWER_MANAGER=power_manager' \
 '-DMBEDTLS_PSA_CRYPTO_CONFIG_FILE=<psa_crypto_config.h>' \
 '-DSL_RAIL_LIB_MULTIPROTOCOL_SUPPORT=0' \
 '-DSL_RAIL_UTIL_PA_CONFIG_HEADER=<sl_rail_util_pa_config.h>' \
 '-DSL_CODE_COMPONENT_CORE=core' \
 '-DSL_CODE_COMPONENT_SLEEPTIMER=sleeptimer' \
 '-DSLI_RADIOAES_REQUIRES_MASKING=1'

INCLUDES += \
 -Iconfig \
 -Iautogen \
 -I. \
 -I../common \
 -I$(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Include \
 -I$(SDK_PATH)/platform/common/inc \
 -I$(SDK_PATH)/protocol/bluetooth/bgcommon/inc \
 -I$(SDK_PATH)/protocol/bluetooth/inc \
 -I$(SDK_PATH)/protocol/bluetooth/bgstack/ll/inc \
 -I$(SDK_PATH)/hardware/board/inc \
 -I$(SDK_PATH)/platform/service/clock_manager/inc \
 -I$(SDK_PATH)/platform/service/clock_manager/src \
 -I$(SDK_PATH)/platform/CMSIS/Core/Include \
 -I$(SDK_PATH)/hardware/driver/configuration_over_swo/inc \
 -I$(SDK_PATH)/platform/driver/debug/inc \
 -I$(SDK_PATH)/platform/service/device_manager/inc \
 -I$(SDK_PATH)/platform/emdrv/dmadrv/inc \
 -I$(SDK_PATH)/platform/emdrv/dmadrv/inc/s2_signals \
 -I$(SDK_PATH)/platform/middleware/glib/dmd \
 -I$(SDK_PATH)/platform/middleware/glib \
 -I$(SDK_PATH)/platform/emdrv/common/inc \
 -I$(SDK_PATH)/platform/emlib/inc \
 -I$(SDK_PATH)/platform/middleware/glib/glib \
 -I$(SDK_PATH)/platform/driver/i2cspm/inc \
 -I$(SDK_PATH)/platform/service/interrupt_manager/inc \
 -I$(SDK_PATH)/platform/service/interrupt_manager/inc/arm \
 -I$(SDK_PATH)/platform/service/iostream/inc \
 -I$(SDK_PATH)/hardware/driver/memlcd/src/ls013b7dh03 \
 -I$(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/config \
 -I$(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/config/preset \
 -I$(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/inc \
 -I$(SDK_PATH)/util/third_party/mbedtls/include \
 -I$(SDK_PATH)/util/third_party/mbedtls/library \
 -I$(SDK_PATH)/hardware/driver/memlcd/inc \
 -I$(SDK_PATH)/hardware/driver/memlcd/inc/memlcd_usart \
 -I$(SDK_PATH)/platform/service/memory_manager/inc \
 -I$(SDK_PATH)/platform/service/memory_manager/src \
 -I$(SDK_PATH)/platform/service/memory_manager/profiler/inc \
 -I$(SDK_PATH)/platform/emdrv/nvm3/inc \
 -I$(SDK_PATH)/platform/service/power_manager/inc \
 -I$(SDK_PATH)/platform/security/sl_component/sl_psa_driver/inc \
 -I$(SDK_PATH)/platform/radio/rail_lib/common \
 -I$(SDK_PATH)/platform/radio/rail_lib/protocol/ble \
 -I$(SDK_PATH)/platform/radio/rail_lib/protocol/ieee802154 \
 -I$(SDK_PATH)/platform/radio/rail_lib/protocol/wmbus \
 -I$(SDK_PATH)/platform/radio/rail_lib/protocol/zwave \
 -I$(SDK_PATH)/platform/radio/rail_lib/chip/efr32/efr32xg2x \
 -I$(SDK_PATH)/platform/radio/rail_lib/protocol/sidewalk \
 -I$(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions \
 -I$(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions/efr32xg21 \
 -I$(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_power_manager_init \
 -I$(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_rf_path \
 -I$(SDK_PATH)/platform/security/sl_component/se_manager/inc \
 -I$(SDK_PATH)/platform/security/sl_component/se_manager/src \
 -I$(SDK_PATH)/platform/common/toolchain/inc \
 -I$(SDK_PATH)/platform/service/system/inc \
 -I$(SDK_PATH)/platform/service/sleeptimer/inc \
 -I$(SDK_PATH)/platform/security/sl_component/sl_protocol_crypto/src \
 -I$(SDK_PATH)/platform/service/udelay/inc

GROUP_START =-Wl,--start-group
GROUP_END =-Wl,--end-group

PROJECT_LIBS = \
 -lgcc \
 -lc \
 -lm \
 -lnosys \
 $(SDK_PATH)/protocol/bluetooth/bgcommon/lib/build/gcc/cortex-m33/bgcommon/release/libbgcommon.a \
 $(SDK_PATH)/protocol/bluetooth/bgstack/ll/lib/libbluetooth_controller_efr32xg21_gcc_release.a \
 $(SDK_PATH)/protocol/bluetooth/build/gcc/cortex-m33/bt_host/hal/release/libbt_hal_series2.a \
 $(SDK_PATH)/protocol/bluetooth/build/gcc/cortex-m33/bt_host/release/libbt_host.a \
 $(SDK_PATH)/platform/emdrv/nvm3/lib/libnvm3_CM33_gcc.a \
 $(SDK_PATH)/platform/radio/rail_lib/autogen/librail_release/librail_efr32xg21_gcc_release.a

LIBS += $(GROUP_START) $(PROJECT_LIBS) $(GROUP_END)

LIB_FILES += $(filter %.a, $(PROJECT_LIBS))

C_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -std=c18 \
 -Wall \
 -Wextra \
 -Os \
 -fdata-sections \
 -ffunction-sections \
 -fomit-frame-pointer \
 -imacros sl_gcc_preinclude.h \
 -mcmse \
 --specs=nano.specs \
 -g

CXX_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -std=c++17 \
 -fno-rtti \
 -fno-exceptions \
 -Wall \
 -Wextra \
 -Os \
 -fdata-sections \
 -ffunction-sections \
 -fomit-frame-pointer \
 -imacros sl_gcc_preinclude.h \
 -mcmse \
 --specs=nano.specs \
 -g

ASM_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -imacros sl_gcc_preinclude.h \
 -x assembler-with-cpp

LD_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -T"autogen/linkerfile.ld" \
 --specs=nano.specs \
 -Xlinker -Map=$(OUTPUT_DIR)/$(PROJECTNAME).map \
 -Wl,--wrap=_free_r -Wl,--wrap=_malloc_r -Wl,--wrap=_calloc_r -Wl,--wrap=_realloc_r \
 -Wl,--gc-sections \
 -Wl,--no-warn-rwx-segments


####################################################################
# Pre/Post Build Rules                                             #
####################################################################
pre-build:
	# No pre-build defined

post-build: $(OUTPUT_DIR)/$(PROJECTNAME).out
	# No post-build defined

####################################################################
# SDK Build Rules                                                  #
####################################################################
$(OUTPUT_DIR)/sdk/hardware/board/src/sl_board_control_gpio.o: $(SDK_PATH)/hardware/board/src/sl_board_control_gpio.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/hardware/board/src/sl_board_control_gpio.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/hardware/board/src/sl_board_control_gpio.c
CDEPS += $(OUTPUT_DIR)/sdk/hardware/board/src/sl_board_control_gpio.d
OBJS += $(OUTPUT_DIR)/sdk/hardware/board/src/sl_board_control_gpio.o

$(OUTPUT_DIR)/sdk/hardware/board/src/sl_board_init.o: $(SDK_PATH)/hardware/board/src/sl_board_init.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/hardware/board/src/sl_board_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/hardware/board/src/sl_board_init.c
CDEPS += $(OUTPUT_DIR)/sdk/hardware/board/src/sl_board_init.d
OBJS += $(OUTPUT_DIR)/sdk/hardware/board/src/sl_board_init.o

$(OUTPUT_DIR)/sdk/hardware/driver/configuration_over_swo/src/sl_cos.o: $(SDK_PATH)/hardware/driver/configuration_over_swo/src/sl_cos.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/hardware/driver/configuration_over_swo/src/sl_cos.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/hardware/driver/configuration_over_swo/src/sl_cos.c
CDEPS += $(OUTPUT_DIR)/sdk/hardware/driver/configuration_over_swo/src/sl_cos.d
OBJS += $(OUTPUT_DIR)/sdk/hardware/driver/configuration_over_swo/src/sl_cos.o

$(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/memlcd_usart/sl_memlcd_spi.o: $(SDK_PATH)/hardware/driver/memlcd/src/memlcd_usart/sl_memlcd_spi.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/hardware/driver/memlcd/src/memlcd_usart/sl_memlcd_spi.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/hardware/driver/memlcd/src/memlcd_usart/sl_memlcd_spi.c
CDEPS += $(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/memlcd_usart/sl_memlcd_spi.d
OBJS += $(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/memlcd_usart/sl_memlcd_spi.o

$(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/sl_memlcd.o: $(SDK_PATH)/hardware/driver/memlcd/src/sl_memlcd.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/hardware/driver/memlcd/src/sl_memlcd.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/hardware/driver/memlcd/src/sl_memlcd.c
CDEPS += $(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/sl_memlcd.d
OBJS += $(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/sl_memlcd.o

$(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/sl_memlcd_display.o: $(SDK_PATH)/hardware/driver/memlcd/src/sl_memlcd_display.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/hardware/driver/memlcd/src/sl_memlcd_display.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/hardware/driver/memlcd/src/sl_memlcd_display.c
CDEPS += $(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/sl_memlcd_display.d
OBJS += $(OUTPUT_DIR)/sdk/hardware/driver/memlcd/src/sl_memlcd_display.o

$(OUTPUT_DIR)/sdk/platform/common/src/sl_assert.o: $(SDK_PATH)/platform/common/src/sl_assert.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/common/src/sl_assert.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/common/src/sl_assert.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_assert.d
OBJS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_assert.o

$(OUTPUT_DIR)/sdk/platform/common/src/sl_core_cortexm.o: $(SDK_PATH)/platform/common/src/sl_core_cortexm.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/common/src/sl_core_cortexm.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/common/src/sl_core_cortexm.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_core_cortexm.d
OBJS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_core_cortexm.o

$(OUTPUT_DIR)/sdk/platform/common/src/sl_slist.o: $(SDK_PATH)/platform/common/src/sl_slist.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/common/src/sl_slist.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/common/src/sl_slist.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_slist.d
OBJS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_slist.o

$(OUTPUT_DIR)/sdk/platform/common/src/sl_string.o: $(SDK_PATH)/platform/common/src/sl_string.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/common/src/sl_string.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/common/src/sl_string.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_string.d
OBJS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_string.o

$(OUTPUT_DIR)/sdk/platform/common/src/sl_syscalls.o: $(SDK_PATH)/platform/common/src/sl_syscalls.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/common/src/sl_syscalls.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/common/src/sl_syscalls.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_syscalls.d
OBJS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_syscalls.o

$(OUTPUT_DIR)/sdk/platform/Device/SiliconLabs/EFR32MG21/Source/startup_efr32mg21.o: $(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Source/startup_efr32mg21.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Source/startup_efr32mg21.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Source/startup_efr32mg21.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/Device/SiliconLabs/EFR32MG21/Source/startup_efr32mg21.d
OBJS += $(OUTPUT_DIR)/sdk/platform/Device/SiliconLabs/EFR32MG21/Source/startup_efr32mg21.o

$(OUTPUT_DIR)/sdk/platform/Device/SiliconLabs/EFR32MG21/Source/system_efr32mg21.o: $(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Source/system_efr32mg21.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Source/system_efr32mg21.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Source/system_efr32mg21.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/Device/SiliconLabs/EFR32MG21/Source/system_efr32mg21.d
OBJS += $(OUTPUT_DIR)/sdk/platform/Device/SiliconLabs/EFR32MG21/Source/system_efr32mg21.o

$(OUTPUT_DIR)/sdk/platform/driver/debug/src/sl_debug_swo.o: $(SDK_PATH)/platform/driver/debug/src/sl_debug_swo.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/driver/debug/src/sl_debug_swo.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/driver/debug/src/sl_debug_swo.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/driver/debug/src/sl_debug_swo.d
OBJS += $(OUTPUT_DIR)/sdk/platform/driver/debug/src/sl_debug_swo.o

$(OUTPUT_DIR)/sdk/platform/driver/i2cspm/src/sl_i2cspm.o: $(SDK_PATH)/platform/driver/i2cspm/src/sl_i2cspm.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/driver/i2cspm/src/sl_i2cspm.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/driver/i2cspm/src/sl_i2cspm.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/driver/i2cspm/src/sl_i2cspm.d
OBJS += $(OUTPUT_DIR)/sdk/platform/driver/i2cspm/src/sl_i2cspm.o

$(OUTPUT_DIR)/sdk/platform/emdrv/dmadrv/src/dmadrv.o: $(SDK_PATH)/platform/emdrv/dmadrv/src/dmadrv.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emdrv/dmadrv/src/dmadrv.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emdrv/dmadrv/src/dmadrv.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emdrv/dmadrv/src/dmadrv.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emdrv/dmadrv/src/dmadrv.o

$(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_default_common_linker.o: $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_default_common_linker.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_default_common_linker.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_default_common_linker.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_default_common_linker.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_default_common_linker.o

$(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_hal_flash.o: $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_hal_flash.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_hal_flash.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_hal_flash.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_hal_flash.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_hal_flash.o

$(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_lock.o: $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_lock.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_lock.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emdrv/nvm3/src/nvm3_lock.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_lock.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emdrv/nvm3/src/nvm3_lock.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_acmp.o: $(SDK_PATH)/platform/emlib/src/em_acmp.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_acmp.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_acmp.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_acmp.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_acmp.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_burtc.o: $(SDK_PATH)/platform/emlib/src/em_burtc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_burtc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_burtc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_burtc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_burtc.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_cmu.o: $(SDK_PATH)/platform/emlib/src/em_cmu.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_cmu.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_cmu.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_cmu.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_cmu.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_core.o: $(SDK_PATH)/platform/emlib/src/em_core.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_core.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_core.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_core.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_core.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_dbg.o: $(SDK_PATH)/platform/emlib/src/em_dbg.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_dbg.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_dbg.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_dbg.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_dbg.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_emu.o: $(SDK_PATH)/platform/emlib/src/em_emu.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_emu.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_emu.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_emu.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_emu.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_gpcrc.o: $(SDK_PATH)/platform/emlib/src/em_gpcrc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_gpcrc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_gpcrc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_gpcrc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_gpcrc.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_gpio.o: $(SDK_PATH)/platform/emlib/src/em_gpio.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_gpio.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_gpio.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_gpio.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_gpio.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_i2c.o: $(SDK_PATH)/platform/emlib/src/em_i2c.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_i2c.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_i2c.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_i2c.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_i2c.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_iadc.o: $(SDK_PATH)/platform/emlib/src/em_iadc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_iadc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_iadc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_iadc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_iadc.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_ldma.o: $(SDK_PATH)/platform/emlib/src/em_ldma.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_ldma.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_ldma.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_ldma.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_ldma.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_letimer.o: $(SDK_PATH)/platform/emlib/src/em_letimer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_letimer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_letimer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_letimer.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_letimer.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_msc.o: $(SDK_PATH)/platform/emlib/src/em_msc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_msc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_msc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_msc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_msc.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_prs.o: $(SDK_PATH)/platform/emlib/src/em_prs.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_prs.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_prs.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_prs.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_prs.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_rmu.o: $(SDK_PATH)/platform/emlib/src/em_rmu.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_rmu.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_rmu.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_rmu.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_rmu.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_rtcc.o: $(SDK_PATH)/platform/emlib/src/em_rtcc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_rtcc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_rtcc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_rtcc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_rtcc.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_se.o: $(SDK_PATH)/platform/emlib/src/em_se.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_se.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_se.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_se.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_se.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_system.o: $(SDK_PATH)/platform/emlib/src/em_system.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_system.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_system.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_system.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_system.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_timer.o: $(SDK_PATH)/platform/emlib/src/em_timer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_timer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_timer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_timer.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_timer.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_usart.o: $(SDK_PATH)/platform/emlib/src/em_usart.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_usart.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_usart.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_usart.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_usart.o

$(OUTPUT_DIR)/sdk/platform/emlib/src/em_wdog.o: $(SDK_PATH)/platform/emlib/src/em_wdog.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/emlib/src/em_wdog.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/emlib/src/em_wdog.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_wdog.d
OBJS += $(OUTPUT_DIR)/sdk/platform/emlib/src/em_wdog.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/dmd/display/dmd_memlcd.o: $(SDK_PATH)/platform/middleware/glib/dmd/display/dmd_memlcd.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/dmd/display/dmd_memlcd.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/dmd/display/dmd_memlcd.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/dmd/display/dmd_memlcd.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/dmd/display/dmd_memlcd.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_narrow_6x8.o: $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_narrow_6x8.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_narrow_6x8.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_narrow_6x8.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_narrow_6x8.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_narrow_6x8.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_normal_8x8.o: $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_normal_8x8.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_normal_8x8.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_normal_8x8.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_normal_8x8.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_normal_8x8.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_number_16x20.o: $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_number_16x20.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_number_16x20.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/fonts/glib_font_number_16x20.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_number_16x20.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/fonts/glib_font_number_16x20.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/bmp.o: $(SDK_PATH)/platform/middleware/glib/glib/bmp.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/bmp.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/bmp.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/bmp.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/bmp.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib.o: $(SDK_PATH)/platform/middleware/glib/glib/glib.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/glib.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/glib.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_bitmap.o: $(SDK_PATH)/platform/middleware/glib/glib/glib_bitmap.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/glib_bitmap.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/glib_bitmap.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_bitmap.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_bitmap.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_circle.o: $(SDK_PATH)/platform/middleware/glib/glib/glib_circle.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/glib_circle.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/glib_circle.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_circle.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_circle.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_line.o: $(SDK_PATH)/platform/middleware/glib/glib/glib_line.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/glib_line.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/glib_line.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_line.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_line.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_polygon.o: $(SDK_PATH)/platform/middleware/glib/glib/glib_polygon.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/glib_polygon.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/glib_polygon.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_polygon.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_polygon.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_rectangle.o: $(SDK_PATH)/platform/middleware/glib/glib/glib_rectangle.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/glib_rectangle.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/glib_rectangle.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_rectangle.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_rectangle.o

$(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_string.o: $(SDK_PATH)/platform/middleware/glib/glib/glib_string.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/middleware/glib/glib/glib_string.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/middleware/glib/glib/glib_string.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_string.d
OBJS += $(OUTPUT_DIR)/sdk/platform/middleware/glib/glib/glib_string.o

$(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/pa-conversions/pa_conversions_efr32.o: $(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions/pa_conversions_efr32.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions/pa_conversions_efr32.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions/pa_conversions_efr32.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/pa-conversions/pa_conversions_efr32.d
OBJS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/pa-conversions/pa_conversions_efr32.o

$(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/pa-conversions/pa_curves_efr32.o: $(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions/pa_curves_efr32.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions/pa_curves_efr32.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/radio/rail_lib/plugin/pa-conversions/pa_curves_efr32.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/pa-conversions/pa_curves_efr32.d
OBJS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/pa-conversions/pa_curves_efr32.o

$(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/rail_util_power_manager_init/sl_rail_util_power_manager_init.o: $(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_power_manager_init/sl_rail_util_power_manager_init.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_power_manager_init/sl_rail_util_power_manager_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_power_manager_init/sl_rail_util_power_manager_init.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/rail_util_power_manager_init/sl_rail_util_power_manager_init.d
OBJS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/rail_util_power_manager_init/sl_rail_util_power_manager_init.o

$(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/rail_util_rf_path/sl_rail_util_rf_path.o: $(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_rf_path/sl_rail_util_rf_path.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_rf_path/sl_rail_util_rf_path.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/radio/rail_lib/plugin/rail_util_rf_path/sl_rail_util_rf_path.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/rail_util_rf_path/sl_rail_util_rf_path.d
OBJS += $(OUTPUT_DIR)/sdk/platform/radio/rail_lib/plugin/rail_util_rf_path/sl_rail_util_rf_path.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_attestation.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_cipher.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_entropy.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_hash.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_hash.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_hash.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_hash.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_hash.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_hash.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_key_derivation.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_key_handling.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_signature.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_signature.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_signature.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_signature.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_signature.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_signature.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_util.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_util.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_util.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sl_se_manager_util.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_util.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sl_se_manager_util.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.o: $(SDK_PATH)/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/se_manager/src/sli_se_manager_mailbox.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.o: $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sl_mbedtls.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.o: $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sl_psa_crypto.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.o: $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_mbedtls_support/src/sli_psa_crypto.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.o: $(SDK_PATH)/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_protocol_crypto/src/sli_protocol_crypto_radioaes.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.o: $(SDK_PATH)/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_protocol_crypto/src/sli_radioaes_management.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sl_psa_its_nvm3.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_common.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_driver_init.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_psa_trng.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_aead.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_builtin_keys.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_cipher.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_derivation.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_key_management.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_mac.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_driver_signature.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_aead.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_cipher.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_driver_mac.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_opaque_key_derivation.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_aead.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_cipher.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_hash.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_driver_mac.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_transparent_key_derivation.o

$(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.o: $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.d
OBJS += $(OUTPUT_DIR)/sdk/platform/security/sl_component/sl_psa_driver/src/sli_se_version_dependencies.o

$(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager.o: $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager.o

$(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_hal_s2.o: $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_hal_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_hal_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_hal_s2.o

$(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_init.o: $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_init.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_init.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_init.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_init.o

$(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.o: $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/clock_manager/src/sl_clock_manager_init_hal_s2.o

$(OUTPUT_DIR)/sdk/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg21.o: $(SDK_PATH)/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg21.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg21.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg21.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg21.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/device_manager/devices/sl_device_peripheral_hal_efr32xg21.o

$(OUTPUT_DIR)/sdk/platform/service/device_manager/src/sl_device_clock.o: $(SDK_PATH)/platform/service/device_manager/src/sl_device_clock.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/device_manager/src/sl_device_clock.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/device_manager/src/sl_device_clock.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/device_manager/src/sl_device_clock.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/device_manager/src/sl_device_clock.o

$(OUTPUT_DIR)/sdk/platform/service/device_manager/src/sl_device_peripheral.o: $(SDK_PATH)/platform/service/device_manager/src/sl_device_peripheral.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/device_manager/src/sl_device_peripheral.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/device_manager/src/sl_device_peripheral.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/device_manager/src/sl_device_peripheral.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/device_manager/src/sl_device_peripheral.o

$(OUTPUT_DIR)/sdk/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.o: $(SDK_PATH)/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/interrupt_manager/src/sl_interrupt_manager_cortexm.o

$(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream.o: $(SDK_PATH)/platform/service/iostream/src/sl_iostream.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/iostream/src/sl_iostream.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/iostream/src/sl_iostream.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream.o

$(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream_uart.o: $(SDK_PATH)/platform/service/iostream/src/sl_iostream_uart.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/iostream/src/sl_iostream_uart.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/iostream/src/sl_iostream_uart.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream_uart.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream_uart.o

$(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream_usart.o: $(SDK_PATH)/platform/service/iostream/src/sl_iostream_usart.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/iostream/src/sl_iostream_usart.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/iostream/src/sl_iostream_usart.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream_usart.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/iostream/src/sl_iostream_usart.o

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.o: $(SDK_PATH)/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/profiler/src/sli_memory_profiler_stubs.o

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager.o: $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager.o

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.o: $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_dynamic_reservation.o

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_pool.o: $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_pool.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_pool.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_pool.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_pool.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_pool.o

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_region.o: $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_region.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_region.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_region.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_region.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_region.o

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_retarget.o: $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_retarget.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_retarget.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_retarget.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_retarget.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_retarget.o

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sli_memory_manager_common.o: $(SDK_PATH)/platform/service/memory_manager/src/sli_memory_manager_common.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/src/sli_memory_manager_common.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/src/sli_memory_manager_common.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sli_memory_manager_common.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sli_memory_manager_common.o

$(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager.o: $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager.o

$(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager_debug.o: $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager_debug.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager_debug.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager_debug.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager_debug.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager_debug.o

$(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager_hal_s2.o: $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager_hal_s2.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager_hal_s2.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/power_manager/src/sl_power_manager_hal_s2.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager_hal_s2.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/power_manager/src/sl_power_manager_hal_s2.o

$(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer.o: $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer.o

$(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.o: $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_burtc.o

$(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_prortc.o: $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_prortc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_prortc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_prortc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_prortc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_prortc.o

$(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_rtcc.o: $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_rtcc.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_rtcc.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_rtcc.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_rtcc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_rtcc.o

$(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.o: $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/sleeptimer/src/sl_sleeptimer_hal_timer.o

$(OUTPUT_DIR)/sdk/platform/service/system/src/sl_system_init.o: $(SDK_PATH)/platform/service/system/src/sl_system_init.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/system/src/sl_system_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/system/src/sl_system_init.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/system/src/sl_system_init.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/system/src/sl_system_init.o

$(OUTPUT_DIR)/sdk/platform/service/system/src/sl_system_process_action.o: $(SDK_PATH)/platform/service/system/src/sl_system_process_action.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/system/src/sl_system_process_action.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/system/src/sl_system_process_action.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/system/src/sl_system_process_action.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/system/src/sl_system_process_action.o

$(OUTPUT_DIR)/sdk/platform/service/udelay/src/sl_udelay.o: $(SDK_PATH)/platform/service/udelay/src/sl_udelay.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/udelay/src/sl_udelay.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/udelay/src/sl_udelay.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/udelay/src/sl_udelay.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/udelay/src/sl_udelay.o

$(OUTPUT_DIR)/sdk/platform/service/udelay/src/sl_udelay_armv6m_gcc.o: $(SDK_PATH)/platform/service/udelay/src/sl_udelay_armv6m_gcc.S
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/udelay/src/sl_udelay_armv6m_gcc.S'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(ASMFLAGS) -c -o $@ $(SDK_PATH)/platform/service/udelay/src/sl_udelay_armv6m_gcc.S
ASMDEPS_S += $(OUTPUT_DIR)/sdk/platform/service/udelay/src/sl_udelay_armv6m_gcc.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/udelay/src/sl_udelay_armv6m_gcc.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/bgcommon/src/sli_bgcommon_debug_efr32.o: $(SDK_PATH)/protocol/bluetooth/bgcommon/src/sli_bgcommon_debug_efr32.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/bgcommon/src/sli_bgcommon_debug_efr32.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/bgcommon/src/sli_bgcommon_debug_efr32.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/bgcommon/src/sli_bgcommon_debug_efr32.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/bgcommon/src/sli_bgcommon_debug_efr32.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sl_bt_stack_init.o: $(SDK_PATH)/protocol/bluetooth/src/sl_bt_stack_init.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sl_bt_stack_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sl_bt_stack_init.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sl_bt_stack_init.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sl_bt_stack_init.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_accept_list_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_accept_list_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_accept_list_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_accept_list_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_accept_list_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_accept_list_config.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_advertiser_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_advertiser_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_advertiser_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_advertiser_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_advertiser_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_advertiser_config.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_connection_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_connection_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_connection_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_connection_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_connection_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_connection_config.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_dynamic_gattdb_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_dynamic_gattdb_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_dynamic_gattdb_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_dynamic_gattdb_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_dynamic_gattdb_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_dynamic_gattdb_config.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_host_adaptation.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_host_adaptation.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_host_adaptation.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_host_adaptation.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_host_adaptation.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_host_adaptation.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_l2cap_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_l2cap_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_l2cap_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_l2cap_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_l2cap_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_l2cap_config.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_pawr_advertiser_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_pawr_advertiser_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_pawr_advertiser_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_pawr_advertiser_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_pawr_advertiser_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_pawr_advertiser_config.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_periodic_advertiser_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_periodic_advertiser_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_periodic_advertiser_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_periodic_advertiser_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_periodic_advertiser_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_periodic_advertiser_config.o

$(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_sync_config.o: $(SDK_PATH)/protocol/bluetooth/src/sli_bt_sync_config.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/protocol/bluetooth/src/sli_bt_sync_config.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/protocol/bluetooth/src/sli_bt_sync_config.c
CDEPS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_sync_config.d
OBJS += $(OUTPUT_DIR)/sdk/protocol/bluetooth/src/sli_bt_sync_config.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/cipher.o: $(SDK_PATH)/util/third_party/mbedtls/library/cipher.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/cipher.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/cipher.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/cipher.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/cipher.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/cipher_wrap.o: $(SDK_PATH)/util/third_party/mbedtls/library/cipher_wrap.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/cipher_wrap.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/cipher_wrap.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/cipher_wrap.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/cipher_wrap.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/constant_time.o: $(SDK_PATH)/util/third_party/mbedtls/library/constant_time.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/constant_time.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/constant_time.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/constant_time.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/constant_time.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/platform.o: $(SDK_PATH)/util/third_party/mbedtls/library/platform.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/platform.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/platform.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/platform.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/platform.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/platform_util.o: $(SDK_PATH)/util/third_party/mbedtls/library/platform_util.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/platform_util.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/platform_util.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/platform_util.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/platform_util.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_aead.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_aead.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_aead.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_aead.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_aead.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_aead.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_cipher.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_cipher.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_cipher.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_cipher.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_cipher.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_cipher.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_client.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_client.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_client.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_client.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_client.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_client.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_driver_wrappers_no_static.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_driver_wrappers_no_static.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_driver_wrappers_no_static.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_driver_wrappers_no_static.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_driver_wrappers_no_static.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_driver_wrappers_no_static.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_ecp.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_ecp.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_ecp.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_ecp.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_ecp.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_ecp.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_ffdh.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_ffdh.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_ffdh.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_ffdh.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_ffdh.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_ffdh.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_hash.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_hash.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_hash.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_hash.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_hash.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_hash.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_mac.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_mac.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_mac.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_mac.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_mac.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_mac.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_pake.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_pake.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_pake.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_pake.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_pake.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_pake.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_rsa.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_rsa.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_rsa.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_rsa.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_rsa.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_rsa.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_se.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_se.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_se.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_se.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_se.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_se.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_slot_management.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_slot_management.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_slot_management.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_slot_management.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_slot_management.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_slot_management.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_storage.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_storage.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_storage.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_crypto_storage.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_storage.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_crypto_storage.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_util.o: $(SDK_PATH)/util/third_party/mbedtls/library/psa_util.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/psa_util.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/psa_util.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_util.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/psa_util.o

$(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/threading.o: $(SDK_PATH)/util/third_party/mbedtls/library/threading.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/util/third_party/mbedtls/library/threading.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/util/third_party/mbedtls/library/threading.c
CDEPS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/threading.d
OBJS += $(OUTPUT_DIR)/sdk/util/third_party/mbedtls/library/threading.o

$(OUTPUT_DIR)/project/_/common/protocol.o: ../common/protocol.c
	@$(POSIX_TOOL_PATH)echo 'Building ../common/protocol.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ ../common/protocol.c
CDEPS += $(OUTPUT_DIR)/project/_/common/protocol.d
OBJS += $(OUTPUT_DIR)/project/_/common/protocol.o

$(OUTPUT_DIR)/project/_/common/sensor_math.o: ../common/sensor_math.c
	@$(POSIX_TOOL_PATH)echo 'Building ../common/sensor_math.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ ../common/sensor_math.c
CDEPS += $(OUTPUT_DIR)/project/_/common/sensor_math.d
OBJS += $(OUTPUT_DIR)/project/_/common/sensor_math.o

$(OUTPUT_DIR)/project/app.o: app.c
	@$(POSIX_TOOL_PATH)echo 'Building app.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ app.c
CDEPS += $(OUTPUT_DIR)/project/app.d
OBJS += $(OUTPUT_DIR)/project/app.o

$(OUTPUT_DIR)/project/autogen/sl_bluetooth.o: autogen/sl_bluetooth.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_bluetooth.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_bluetooth.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_bluetooth.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_bluetooth.o

$(OUTPUT_DIR)/project/autogen/sl_board_default_init.o: autogen/sl_board_default_init.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_board_default_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_board_default_init.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_board_default_init.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_board_default_init.o

$(OUTPUT_DIR)/project/autogen/sl_event_handler.o: autogen/sl_event_handler.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_event_handler.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_event_handler.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_event_handler.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_event_handler.o

$(OUTPUT_DIR)/project/autogen/sl_i2cspm_init.o: autogen/sl_i2cspm_init.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_i2cspm_init.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_i2cspm_init.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_i2cspm_init.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_i2cspm_init.o

$(OUTPUT_DIR)/project/autogen/sl_iostream_handles.o: autogen/sl_iostream_handles.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_iostream_handles.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_iostream_handles.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_iostream_handles.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_iostream_handles.o

$(OUTPUT_DIR)/project/autogen/sl_iostream_init_usart_instances.o: autogen/sl_iostream_init_usart_instances.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_iostream_init_usart_instances.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_iostream_init_usart_instances.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_iostream_init_usart_instances.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_iostream_init_usart_instances.o

$(OUTPUT_DIR)/project/autogen/sl_power_manager_handler.o: autogen/sl_power_manager_handler.c
	@$(POSIX_TOOL_PATH)echo 'Building autogen/sl_power_manager_handler.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ autogen/sl_power_manager_handler.c
CDEPS += $(OUTPUT_DIR)/project/autogen/sl_power_manager_handler.d
OBJS += $(OUTPUT_DIR)/project/autogen/sl_power_manager_handler.o

$(OUTPUT_DIR)/project/main.o: main.c
	@$(POSIX_TOOL_PATH)echo 'Building main.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ main.c
CDEPS += $(OUTPUT_DIR)/project/main.d
OBJS += $(OUTPUT_DIR)/project/main.o

$(OUTPUT_DIR)/project/rc522.o: rc522.c
	@$(POSIX_TOOL_PATH)echo 'Building rc522.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ rc522.c
CDEPS += $(OUTPUT_DIR)/project/rc522.d
OBJS += $(OUTPUT_DIR)/project/rc522.o

$(OUTPUT_DIR)/project/sensors.o: sensors.c
	@$(POSIX_TOOL_PATH)echo 'Building sensors.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ sensors.c
CDEPS += $(OUTPUT_DIR)/project/sensors.d
OBJS += $(OUTPUT_DIR)/project/sensors.o

# Automatically-generated Simplicity Studio Metadata
# Please do not edit or delete these lines!
# SIMPLICITY_STUDIO_METADATA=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END_SIMPLICITY_STUDIO_METADATA
# END OF METADATA