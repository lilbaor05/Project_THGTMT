####################################################################
# Automatically-generated file. Do not edit!                       #
# Makefile Version 16                                              #
####################################################################

BASE_SDK_PATH = C:/Users/Nguyen\ Gia\ Bao/SimplicityStudio/SDKs/simplicity_sdk
BASE_PKG_PATH = C:/Users/Nguyen\ Gia\ Bao/.silabs/slt/installs
UNAME:=$(shell $(POSIX_TOOL_PATH)uname -s | $(POSIX_TOOL_PATH)sed -e 's/^\(CYGWIN\).*/\1/' | $(POSIX_TOOL_PATH)sed -e 's/^\(MINGW\).*/\1/')
ifeq ($(UNAME),MINGW)
# Translate "C:/super" into "/C/super" for MinGW make.
SDK_PATH := /$(shell $(POSIX_TOOL_PATH)echo $(BASE_SDK_PATH) | sed s/://)
PKG_PATH := /$(shell $(POSIX_TOOL_PATH)echo $(BASE_PKG_PATH) | sed s/://)
endif
SDK_PATH ?= $(BASE_SDK_PATH)
PKG_PATH ?= $(BASE_PKG_PATH)
COPIED_SDK_PATH ?= simplicity_sdk_2025.6.3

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
 '-DSL_CODE_COMPONENT_SYSTEM=system' \
 '-DSL_COMPONENT_CATALOG_PRESENT=1'

ASM_DEFS += \
 '-DEFR32MG21A020F1024IM32=1' \
 '-DSL_CODE_COMPONENT_SYSTEM=system' \
 '-DSL_COMPONENT_CATALOG_PRESENT=1'

INCLUDES += \
 -Iconfig \
 -Iautogen \
 -I$(SDK_PATH)/platform/Device/SiliconLabs/EFR32MG21/Include \
 -I$(SDK_PATH)/platform/CMSIS/Core/Include \
 -I$(SDK_PATH)/platform/common/inc \
 -I$(SDK_PATH)/platform/service/memory_manager/inc

GROUP_START =-Wl,--start-group
GROUP_END =-Wl,--end-group

PROJECT_LIBS = \
 -lgcc \
 -lc \
 -lm \
 -lnosys

LIBS += $(GROUP_START) $(PROJECT_LIBS) $(GROUP_END)

LIB_FILES += $(filter %.a, $(PROJECT_LIBS))

C_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -std=c18 \
 -mcmse \
 -Wall \
 -Wextra \
 -Os \
 -fdata-sections \
 -ffunction-sections \
 -fomit-frame-pointer \
 -g \
 -fno-lto \
 --specs=nano.specs

CXX_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -std=c++17 \
 -fno-rtti \
 -fno-exceptions \
 -mcmse \
 -Wall \
 -Wextra \
 -Os \
 -fdata-sections \
 -ffunction-sections \
 -fomit-frame-pointer \
 -g \
 -fno-lto \
 --specs=nano.specs

ASM_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -x assembler-with-cpp

LD_FLAGS += \
 -mcpu=cortex-m33 \
 -mthumb \
 -mfpu=fpv5-sp-d16 \
 -mfloat-abi=hard \
 -T"autogen/linkerfile.ld" \
 --specs=nano.specs \
 -Xlinker -Map=$(OUTPUT_DIR)/$(PROJECTNAME).map \
 -fno-lto \
 -Wl,--gc-sections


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
$(OUTPUT_DIR)/sdk/platform/common/src/sl_assert.o: $(SDK_PATH)/platform/common/src/sl_assert.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/common/src/sl_assert.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/common/src/sl_assert.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_assert.d
OBJS += $(OUTPUT_DIR)/sdk/platform/common/src/sl_assert.o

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

$(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_region.o: $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_region.c
	@$(POSIX_TOOL_PATH)echo 'Building $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_region.c'
	@$(POSIX_TOOL_PATH)mkdir -p $(@D)
	$(ECHO)$(CC) $(CFLAGS) -c -o $@ $(SDK_PATH)/platform/service/memory_manager/src/sl_memory_manager_region.c
CDEPS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_region.d
OBJS += $(OUTPUT_DIR)/sdk/platform/service/memory_manager/src/sl_memory_manager_region.o

# Automatically-generated Simplicity Studio Metadata
# Please do not edit or delete these lines!
# SIMPLICITY_STUDIO_METADATA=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=END_SIMPLICITY_STUDIO_METADATA
# END OF METADATA