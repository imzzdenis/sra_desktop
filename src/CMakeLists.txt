cmake_minimum_required(VERSION 3.15)
project(sra_desktop LANGUAGES C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 11)

find_package(FLTK CONFIG REQUIRED)
find_package(FluidSynth CONFIG REQUIRED)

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

add_executable(sra_desktop32 WIN32
    midi_msg.c
    sra_config.c
    synth_engine.c
    sra_engine_desktop.c
    midi_device_win.c
    sra_ui_fltk.cpp
    main.cpp
)

target_include_directories(sra_desktop32 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(sra_desktop32 PRIVATE
    sracore
    fltk::fltk
    FluidSynth::libfluidsynth
    winmm
)

if(MSVC)
    target_compile_definitions(sracore PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_definitions(sra_desktop32 PRIVATE _CRT_SECURE_NO_WARNINGS)
    set_target_properties(sra_desktop32 PROPERTIES
        LINK_FLAGS "/ENTRY:mainCRTStartup"
    )
endif()
