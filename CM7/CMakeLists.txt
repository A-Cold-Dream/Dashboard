cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Compiler options
set(STM32_MCU_FLAGS  "-mcpu=cortex-m7 -mfpu=fpv5-d16 -mfloat-abi=hard " )

#Linker options
set(STM32_LINKER_SCRIPT stm32h757xx_flash_CM7.ld)
set(STM32_LINKER_OPTION  )

# Set the project name
set(CMAKE_PROJECT_NAME Dashboard_CM7)
project(${CMAKE_PROJECT_NAME})

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Include mx-generated
include("mx-generated.cmake")

set(LVGL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Middlewares/Third_Party/LVGL")
set(MYUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../Middlewares/MyUI")
file(GLOB_RECURSE lvgl_sources CONFIGURE_DEPENDS "${LVGL_DIR}/src/*.c")
# Debug 下只优化 LVGL 库，保留应用和底驱的单步调试。
set_source_files_properties(${lvgl_sources} PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Debug>:-Os>")
file(GLOB_RECURSE myui_sources CONFIGURE_DEPENDS
    "${MYUI_DIR}/generated/*.c"
    "${MYUI_DIR}/custom/*.c"
)


# In order to use CMake for cross-compiling
set(CMAKE_CXX_COMPILER_FORCED "true")

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    H757_USE_LVGL=1 LV_CONF_INCLUDE_SIMPLE
)

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    ${CMAKE_CURRENT_SOURCE_DIR}/../Components/Display/LCD
    ${CMAKE_CURRENT_SOURCE_DIR}/../Components/Display/TOUCH
    ${CMAKE_CURRENT_SOURCE_DIR}/../System
    "${LVGL_DIR}"
    "${MYUI_DIR}/generated"
    "${MYUI_DIR}/custom"
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    ${CMAKE_CURRENT_SOURCE_DIR}/../Components/Display/LCD/LCD.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../Components/Display/TOUCH/touch.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../Components/Display/LCD/lv_port_h757.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../System/system_init.c
    ${lvgl_sources}
    ${myui_sources}
)
# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# 先声明 AXI SRAM，让链接器在用量报告中单独列出 DMA 缓冲。
set(LCD_DMA_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/lcd_dma.ld")
string(PREPEND CMAKE_EXE_LINKER_FLAGS "-T \"${LCD_DMA_SCRIPT}\" ")
set_property(TARGET ${CMAKE_PROJECT_NAME} APPEND PROPERTY LINK_DEPENDS "${LCD_DMA_SCRIPT}")

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined libraries
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Validate that STM32CubeMX code is compatible with C standard
if((CMAKE_C_STANDARD EQUAL 90) OR (CMAKE_C_STANDARD EQUAL 99))
    message(ERROR "Generated code requires C11 or higher")
endif()









