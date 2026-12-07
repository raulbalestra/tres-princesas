# As Três Princesas - SDL port (Mac/PC test build and Android APK). The Wii build stays in game/Makefile.
cmake_minimum_required(VERSION 3.16)
project(tres_princesas C ASM)

set(TP_ROOT ${CMAKE_CURRENT_LIST_DIR}/../..)
set(SRC ${TP_ROOT}/game/source)
set(GEN_DATA ${CMAKE_CURRENT_BINARY_DIR}/sdl_gen)
find_program(TP_PYTHON NAMES python3 python REQUIRED)

# game/data/* -> .incbin assembly with the same symbols bin2o produces for the Wii
file(GLOB TP_DATA_FILES ${TP_ROOT}/game/data/*)
add_custom_command(
    OUTPUT ${GEN_DATA}/embedded_data.S
    COMMAND ${TP_PYTHON} ${TP_ROOT}/tools/embed_data.py ${GEN_DATA}
    DEPENDS ${TP_DATA_FILES} ${TP_ROOT}/tools/embed_data.py
    COMMENT "Embedding game data")
execute_process(COMMAND ${TP_PYTHON} ${TP_ROOT}/tools/embed_data.py ${GEN_DATA})   # headers must exist at configure time
set_source_files_properties(${GEN_DATA}/embedded_data.S PROPERTIES OBJECT_DEPENDS "${TP_DATA_FILES}")

set(TP_SOURCES
    ${SRC}/game/player.c ${SRC}/game/entities.c ${SRC}/game/boss.c ${SRC}/game/level.c ${SRC}/game/world.c
    ${SRC}/scenes/scene.c ${SRC}/scenes/menus.c ${SRC}/scenes/save.c
    ${SRC}/render/render.c ${SRC}/render/particles.c
    ${SRC}/audio/audio.c
    ${SRC}/core/core.c ${SRC}/core/assets.c
    ${CMAKE_CURRENT_LIST_DIR}/main_sdl.c ${CMAKE_CURRENT_LIST_DIR}/input_sdl.c ${CMAKE_CURRENT_LIST_DIR}/debug_sdl.c
    ${CMAKE_CURRENT_LIST_DIR}/audio_backend.c ${CMAKE_CURRENT_LIST_DIR}/stb_impl.c
    ${GEN_DATA}/embedded_data.S)

if(ANDROID)
    add_library(main SHARED ${TP_SOURCES})     # SDL's Android activity loads libmain.so
    set(TP_TARGET main)
elseif(TP_MAC_BUNDLE)
    # self-contained "Tres Princesas.app" to share with other Macs: SDL2 built static from vendor/
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    add_subdirectory(${TP_ROOT}/vendor/SDL2-2.32.10 ${CMAKE_CURRENT_BINARY_DIR}/SDL2 EXCLUDE_FROM_ALL)
    set(TP_ICNS ${TP_ROOT}/build/TresPrincesas.icns)
    add_executable(tres-princesas MACOSX_BUNDLE ${TP_SOURCES} ${TP_ICNS})
    set_source_files_properties(${TP_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(tres-princesas PROPERTIES
        OUTPUT_NAME "Tres Princesas"
        MACOSX_BUNDLE_BUNDLE_NAME "Três Princesas"
        MACOSX_BUNDLE_GUI_IDENTIFIER "br.tresprincesas.jogo"
        MACOSX_BUNDLE_ICON_FILE TresPrincesas.icns
        MACOSX_BUNDLE_SHORT_VERSION_STRING "0.2"
        MACOSX_BUNDLE_BUNDLE_VERSION "1")
    set(TP_TARGET tres-princesas)
else()
    add_executable(tres-princesas ${TP_SOURCES})
    set(TP_TARGET tres-princesas)
endif()

target_include_directories(${TP_TARGET} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/compat ${CMAKE_CURRENT_LIST_DIR}
    ${SRC} ${SRC}/gen ${SRC}/core ${SRC}/render ${SRC}/audio ${SRC}/game ${SRC}/scenes
    ${GEN_DATA} ${TP_ROOT}/vendor/stb)
target_compile_definitions(${TP_TARGET} PRIVATE PLATFORM_SDL GAME_DEBUG=0 GAME_REV="sdl")
set_property(TARGET ${TP_TARGET} PROPERTY C_STANDARD 11)
set_property(TARGET ${TP_TARGET} PROPERTY C_EXTENSIONS ON)
target_compile_options(${TP_TARGET} PRIVATE $<$<COMPILE_LANGUAGE:C>:-Wall -Wno-unused-function -O2>)

if(ANDROID)
    target_link_libraries(${TP_TARGET} PRIVATE SDL2 m log android)
elseif(TP_MAC_BUNDLE)
    target_link_libraries(${TP_TARGET} PRIVATE SDL2::SDL2main SDL2::SDL2-static m)
else()
    find_package(SDL2 REQUIRED)
    target_link_libraries(${TP_TARGET} PRIVATE SDL2::SDL2main SDL2::SDL2 m)
endif()
