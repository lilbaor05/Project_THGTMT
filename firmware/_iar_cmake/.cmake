set(SDK_PATH "C:/Users/Nguyen Gia Bao/SimplicityStudio/SDKs/simplicity_sdk")
set(COPIED_SDK_PATH "simplicity_sdk_2025.6.3")
set(PKG_PATH "C:/Users/Nguyen Gia Bao/.silabs/slt/installs")

add_library(slc_ OBJECT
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
)
target_compile_options(slc_ PUBLIC
    $<$<COMPILE_LANGUAGE:C>:--cmse>
    $<$<COMPILE_LANGUAGE:C>:--cpu=Cortex-M33.no_dsp>
    $<$<COMPILE_LANGUAGE:C>:--cpu_mode=thumb>
    $<$<COMPILE_LANGUAGE:C>:--fpu=VFPv5_sp>
    $<$<COMPILE_LANGUAGE:C>:--endian=little>
    $<$<COMPILE_LANGUAGE:C>:--cmse>
    $<$<COMPILE_LANGUAGE:C>:-Ohz>
    $<$<COMPILE_LANGUAGE:C>:--use_c++_inline>
    $<$<COMPILE_LANGUAGE:C>:--debug>
    $<$<COMPILE_LANGUAGE:C>:-e>
    $<$<COMPILE_LANGUAGE:CXX>:--cmse>
    $<$<COMPILE_LANGUAGE:CXX>:--cpu=Cortex-M33.no_dsp>
    $<$<COMPILE_LANGUAGE:CXX>:--cpu_mode=thumb>
    $<$<COMPILE_LANGUAGE:CXX>:--fpu=VFPv5_sp>
    $<$<COMPILE_LANGUAGE:CXX>:--endian=little>
    $<$<COMPILE_LANGUAGE:CXX>:--cmse>
    $<$<COMPILE_LANGUAGE:CXX>:-Ohz>
    $<$<COMPILE_LANGUAGE:CXX>:--use_c++_inline>
    $<$<COMPILE_LANGUAGE:CXX>:--debug>
    $<$<COMPILE_LANGUAGE:CXX>:-e>
    $<$<COMPILE_LANGUAGE:ASM>:--cpu=Cortex-M33.no_dsp>
    $<$<COMPILE_LANGUAGE:ASM>:--cpu_mode=thumb>
    $<$<COMPILE_LANGUAGE:ASM>:--fpu=VFPv5_sp>
    $<$<COMPILE_LANGUAGE:ASM>:--endian=little>
)

set(post_build_command )

target_link_options(slc_ INTERFACE
    --config ${CMAKE_CURRENT_LIST_DIR}/../autogen/linkerfile.icf
    --map "$<TARGET_FILE_DIR:>/.map"
)

# BEGIN_SIMPLICITY_STUDIO_METADATA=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END_SIMPLICITY_STUDIO_METADATA
