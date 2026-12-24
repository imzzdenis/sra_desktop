cmake_minimum_required(VERSION 3.15)
if(POLICY CMP0091)
    cmake_policy(SET CMP0091 NEW)
endif()
project(sra_desktop LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 11)

if(MSVC)
    add_compile_definitions(_WIN32_WINNT=0x0601 NTDDI_VERSION=0x06010000 _CRT_SECURE_NO_WARNINGS)
    add_compile_options(/Oi-)
endif()

include(FetchContent)
set(FLTK_BUILD_TEST         OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_EXAMPLES     OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_GL           OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLUID        OFF CACHE BOOL "" FORCE)
set(FLTK_BUILD_FLTK_OPTIONS OFF CACHE BOOL "" FORCE)
set(FLTK_OPTION_FILES       OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    fltk
    URL https://github.com/fltk/fltk/archive/refs/tags/release-1.4.5.tar.gz
)
FetchContent_MakeAvailable(fltk)

set(FLUIDSYNTH_DIR "" CACHE PATH "Path to extracted FluidSynth 2.2.x")
find_path(FLUIDSYNTH_INCLUDE_DIR fluidsynth.h
    HINTS "${FLUIDSYNTH_DIR}/include"
    REQUIRED
)
find_library(FLUIDSYNTH_LIBRARY
    NAMES fluidsynth.lib libfluidsynth.dll.a libfluidsynth fluidsynth
    HINTS "${FLUIDSYNTH_DIR}/lib"
    REQUIRED
)

add_library(sracore STATIC
    libsracore/sracore.c
    libsracore/sracore_chord.c
    libsracore/sracore_style.c
    libsracore/sracore_engine.c
    libsracore/smf.c
    libsracore/stl.c
    libsracore/sty.c
)
target_include_directories(sracore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/libsracore)

if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(SRA_TARGET_NAME sra_desktop64)
else()
    set(SRA_TARGET_NAME sra_desktop32)
endif()

add_executable(${SRA_TARGET_NAME} WIN32
    midi_msg.c
    sra_config.c
    synth_engine.c
    sra_engine_desktop.c
    midi_device_win.c
    sra_ui_fltk.cpp
    main.cpp
)

target_include_directories(${SRA_TARGET_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${FLUIDSYNTH_INCLUDE_DIR}
)
target_link_libraries(${SRA_TARGET_NAME} PRIVATE
    sracore
    fltk::fltk
    ${FLUIDSYNTH_LIBRARY}
    winmm
)

if(MSVC)
    set_target_properties(${SRA_TARGET_NAME} PROPERTIES
        LINK_FLAGS "/ENTRY:mainCRTStartup"
    )
endif()
