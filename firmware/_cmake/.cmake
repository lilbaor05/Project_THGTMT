set(SDK_PATH "C:/Users/Nguyen Gia Bao/SimplicityStudio/SDKs/simplicity_sdk")
set(COPIED_SDK_PATH "simplicity_sdk_2025.6.3")
set(PKG_PATH "C:/Users/Nguyen Gia Bao/.silabs/slt/installs")

add_library(slc_ OBJECT
    "${SDK_PATH}/platform/common/src/sl_assert.c"
    "${SDK_PATH}/platform/common/src/sl_syscalls.c"
    "${SDK_PATH}/platform/Device/SiliconLabs/EFR32MG21/Source/startup_efr32mg21.c"
    "${SDK_PATH}/platform/Device/SiliconLabs/EFR32MG21/Source/system_efr32mg21.c"
    "${SDK_PATH}/platform/service/memory_manager/src/sl_memory_manager_region.c"
)

target_include_directories(slc_ PUBLIC
   "../config"
   "../autogen"
    "${SDK_PATH}/platform/Device/SiliconLabs/EFR32MG21/Include"
    "${SDK_PATH}/platform/CMSIS/Core/Include"
    "${SDK_PATH}/platform/common/inc"
    "${SDK_PATH}/platform/service/memory_manager/inc"
)

target_compile_definitions(slc_ PUBLIC
    "EFR32MG21A020F1024IM32=1"
    "SL_CODE_COMPONENT_SYSTEM=system"
    "SL_COMPONENT_CATALOG_PRESENT=1"
)

target_link_libraries(slc_ PUBLIC
    "-Wl,--start-group"
    "gcc"
    "c"
    "m"
    "nosys"
    "-Wl,--end-group"
)
target_compile_options(slc_ PUBLIC
    $<$<COMPILE_LANGUAGE:C>:-mcpu=cortex-m33>
    $<$<COMPILE_LANGUAGE:C>:-mthumb>
    $<$<COMPILE_LANGUAGE:C>:-mfpu=fpv5-sp-d16>
    $<$<COMPILE_LANGUAGE:C>:-mfloat-abi=hard>
    $<$<COMPILE_LANGUAGE:C>:-mcmse>
    $<$<COMPILE_LANGUAGE:C>:-Wall>
    $<$<COMPILE_LANGUAGE:C>:-Wextra>
    $<$<COMPILE_LANGUAGE:C>:-Os>
    $<$<COMPILE_LANGUAGE:C>:-fdata-sections>
    $<$<COMPILE_LANGUAGE:C>:-ffunction-sections>
    $<$<COMPILE_LANGUAGE:C>:-fomit-frame-pointer>
    $<$<COMPILE_LANGUAGE:C>:-g>
    $<$<COMPILE_LANGUAGE:C>:-fno-lto>
    $<$<COMPILE_LANGUAGE:C>:--specs=nano.specs>
    $<$<COMPILE_LANGUAGE:CXX>:-mcpu=cortex-m33>
    $<$<COMPILE_LANGUAGE:CXX>:-mthumb>
    $<$<COMPILE_LANGUAGE:CXX>:-mfpu=fpv5-sp-d16>
    $<$<COMPILE_LANGUAGE:CXX>:-mfloat-abi=hard>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-mcmse>
    $<$<COMPILE_LANGUAGE:CXX>:-Wall>
    $<$<COMPILE_LANGUAGE:CXX>:-Wextra>
    $<$<COMPILE_LANGUAGE:CXX>:-Os>
    $<$<COMPILE_LANGUAGE:CXX>:-fdata-sections>
    $<$<COMPILE_LANGUAGE:CXX>:-ffunction-sections>
    $<$<COMPILE_LANGUAGE:CXX>:-fomit-frame-pointer>
    $<$<COMPILE_LANGUAGE:CXX>:-g>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-lto>
    $<$<COMPILE_LANGUAGE:CXX>:--specs=nano.specs>
    $<$<COMPILE_LANGUAGE:ASM>:-mcpu=cortex-m33>
    $<$<COMPILE_LANGUAGE:ASM>:-mthumb>
    $<$<COMPILE_LANGUAGE:ASM>:-mfpu=fpv5-sp-d16>
    $<$<COMPILE_LANGUAGE:ASM>:-mfloat-abi=hard>
    "$<$<COMPILE_LANGUAGE:ASM>:SHELL:-x assembler-with-cpp>"
)

set(post_build_command )
set_property(TARGET slc_ PROPERTY C_STANDARD 17)
set_property(TARGET slc_ PROPERTY CXX_STANDARD 17)
set_property(TARGET slc_ PROPERTY CXX_EXTENSIONS OFF)

target_link_options(slc_ INTERFACE
    -mcpu=cortex-m33
    -mthumb
    -mfpu=fpv5-sp-d16
    -mfloat-abi=hard
    -T${CMAKE_CURRENT_LIST_DIR}/../autogen/linkerfile.ld
    --specs=nano.specs
    "SHELL:-Xlinker -Map=$<TARGET_FILE_DIR:>/.map"
    -fno-lto
    -Wl,--gc-sections
)

# BEGIN_SIMPLICITY_STUDIO_METADATA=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=END_SIMPLICITY_STUDIO_METADATA
