cmake_minimum_required(VERSION 3.16)
project(snes_emulator LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "RelWithDebInfo" "MinSizeRel")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB ALL_SOURCES
    src/misc/*.cpp
    src/snes/*.cpp
    src/snes/components/bus/ricoh_5a22/*.cpp
    src/snes/components/bus/ricoh_5a22/dma/*.cpp
    src/snes/components/bus/spc_700/*.cpp
    src/snes/components/cpu/ricoh_5a22/*.cpp
    src/snes/components/cpu/ricoh_5a22/core_65816/*.cpp
    src/snes/components/cpu/ricoh_5a22/core_65816/operations/*.cpp
    src/snes/components/cpu/spc_700/*.cpp
    src/snes/components/cpu/spc_700/operations/*.cpp
    src/snes/components/ppu/*.cpp
    src/snes/components/sdsp/*.cpp
    src/snes/components/sdsp/buffers/*.cpp
    src/snes/components/stores/cartridge/*.cpp
    src/snes/components/stores/cartridge/coprocessors/dsp/*.cpp
    src/snes/components/stores/cartridge/coprocessors/sa1/*.cpp
    src/snes/components/stores/cartridge/coprocessors/sdd1/*.cpp
    src/snes/components/stores/cartridge/coprocessors/superfx/*.cpp
    src/snes/components/stores/cartridge/mappers/*.cpp
)

set(SNES_SOURCES
    ${ALL_SOURCES}
    src/main.cpp
)

find_package(SDL3 REQUIRED CONFIG)
add_executable(snes_emulator ${SNES_SOURCES})

option(ENABLE_SANITIZERS "Enable sanitizers" OFF)

if(ENABLE_SANITIZERS)
    target_compile_options(snes_emulator PRIVATE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -g
    )

    target_link_options(snes_emulator PRIVATE
        -fsanitize=address,undefined
    )
endif()

target_include_directories(snes_emulator PRIVATE
    ${CMAKE_SOURCE_DIR}/src/frontend
    ${CMAKE_SOURCE_DIR}/src/misc
    ${CMAKE_SOURCE_DIR}/src/optable
    ${CMAKE_SOURCE_DIR}/src/optable/ricoh_5a22
    ${CMAKE_SOURCE_DIR}/src/optable/spc_700
    ${CMAKE_SOURCE_DIR}/src/snes
    ${CMAKE_SOURCE_DIR}/src/snes/components
    ${CMAKE_SOURCE_DIR}/src/snes/components/bus
    ${CMAKE_SOURCE_DIR}/src/snes/components/bus/ricoh_5a22
    ${CMAKE_SOURCE_DIR}/src/snes/components/bus/ricoh_5a22/dma
    ${CMAKE_SOURCE_DIR}/src/snes/components/bus/spc_700
    ${CMAKE_SOURCE_DIR}/src/snes/components/cpu
    ${CMAKE_SOURCE_DIR}/src/snes/components/cpu/ricoh_5a22
    ${CMAKE_SOURCE_DIR}/src/snes/components/cpu/ricoh_5a22/core_65816
    ${CMAKE_SOURCE_DIR}/src/snes/components/cpu/ricoh_5a22/core_65816/operations
    ${CMAKE_SOURCE_DIR}/src/snes/components/cpu/spc_700
    ${CMAKE_SOURCE_DIR}/src/snes/components/cpu/spc_700/operations
    ${CMAKE_SOURCE_DIR}/src/snes/components/ppu
    ${CMAKE_SOURCE_DIR}/src/snes/components/sdsp
    ${CMAKE_SOURCE_DIR}/src/snes/components/sdsp/buffers
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/cartridge
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/cartridge/coprocessors
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/cartridge/coprocessors/dsp
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/cartridge/coprocessors/sa1
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/cartridge/coprocessors/sdd1
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/cartridge/coprocessors/superfx
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/cartridge/mappers
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/open_bus
    ${CMAKE_SOURCE_DIR}/src/snes/components/stores/wram
)

target_link_libraries(snes_emulator PRIVATE SDL3::SDL3)

set(SNES_OPT_FLAGS
    -O3
    -march=native
    -mtune=native
    -flto=auto          
    -funroll-loops
    -fomit-frame-pointer
    -fstrict-aliasing
    -fno-semantic-interposition
    -fno-rtti
    -fmerge-all-constants
    -fno-plt
)

target_compile_options(snes_emulator PRIVATE
    $<$<CONFIG:Release>:${SNES_OPT_FLAGS};-DNDEBUG>
    $<$<CONFIG:RelWithDebInfo>:${SNES_OPT_FLAGS};-g>
)

target_link_options(snes_emulator PRIVATE
    $<$<CONFIG:Release>:-O3;-flto=auto>
    $<$<CONFIG:RelWithDebInfo>:-O3;-flto=auto>
)
