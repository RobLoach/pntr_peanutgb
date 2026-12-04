cmake_minimum_required(VERSION 3.14)
project(pntr_peanutgb
    DESCRIPTION "pntr_peanutgb"
    HOMEPAGE_URL "https://github.com/robloach/pntr_peanutgb"
    VERSION 0.0.1
    LANGUAGES C
)

# pntr_peanutgb
add_library(pntr_peanutgb INTERFACE)
target_include_directories(pntr_peanutgb INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

# Options
if ("${CMAKE_SOURCE_DIR}" STREQUAL "${CMAKE_CURRENT_SOURCE_DIR}")
    set(PNTR_PEANUTGB_IS_MAIN TRUE)
else()
    set(PNTR_PEANUTGB_IS_MAIN FALSE)
endif()

if (PNTR_PEANUTGB_IS_MAIN AND EMSCRIPTEN)
    set(PNTR_PEANUTGB_BUILD_WEB_DEFAULT TRUE)
else()
    set(PNTR_PEANUTGB_BUILD_WEB_DEFAULT FALSE)
endif()

option(PNTR_PEANUTGB_BUILD "Build pntr_peanutgb" ${PNTR_PEANUTGB_IS_MAIN})
option(PNTR_PEANUTGB_BUILD_SDL "Build: SDL" ${PNTR_PEANUTGB_IS_MAIN})
option(PNTR_PEANUTGB_BUILD_RAYLIB "Build: raylib" ${PNTR_PEANUTGB_IS_MAIN})
option(PNTR_PEANUTGB_BUILD_RGFW "Build: RGFW" ${PNTR_PEANUTGB_IS_MAIN})
option(PNTR_PEANUTGB_BUILD_CLI "Build: CLI" ${PNTR_PEANUTGB_IS_MAIN})
option(PNTR_PEANUTGB_BUILD_LIBRETRO "Build: libretro" ${PNTR_PEANUTGB_IS_MAIN})
option(PNTR_PEANUTGB_BUILD_WEB "Build: Emscripten" ${PNTR_PEANUTGB_BUILD_WEB_DEFAULT})
option(PNTR_PEANUTGB_BUILD_TEST "Build: Test" ${PNTR_PEANUTGB_IS_MAIN})

if (PNTR_PEANUTGB_BUILD)
    list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

    find_package(pntr REQUIRED)
    find_package(pntr_app REQUIRED)

    set(SOURCES
        ${PROJECT_SOURCE_DIR}/bin/pntr_peanutgb.c
    )

    set(LIBRARIES
        pntr
        pntr_app
        pntr_peanutgb
    )

    set(BUILD_SHARED_LIBS FALSE)

    # SDL
    if (PNTR_PEANUTGB_BUILD_SDL AND NOT EMSCRIPTEN)
        add_executable(${PROJECT_NAME}_sdl
            ${SOURCES}
        )

        target_compile_definitions(${PROJECT_NAME}_sdl PUBLIC PNTR_APP_SDL)

        # SDL
        find_package(SDL3 REQUIRED)

        # SDL_mixer
        set(SDLMIXER_BUILD_SHARED_LIBS false)
        set(SDLMIXER_VORBIS STB)
        set(SDLMIXER_INSTALL OFF)
        set(SDLMIXER_DEPS_SHARED OFF)
        set(SDLMIXER_VENDORED OFF)
        set(SDLMIXER_SAMPLES OFF)
        set(SDLMIXER_CMD OFF)
        set(SDLMIXER_FLAC OFF)
        set(SDLMIXER_MOD OFF)
        set(SDLMIXER_MP3 OFF)
        set(SDLMIXER_MIDI_NATIVE OFF)
        set(SDLMIXER_OPUS OFF)
        set(SDLMIXER_OPUS_SHARED OFF)
        set(SDLMIXER_MIDI_FLUIDSYNTH OFF)
        set(SDLMIXER_MP3_MPG123 OFF)
        set(SDLMIXER_MP3_DRMP3 OFF)
        set(SDLMIXER_MOD_XMP OFF)
        set(SDLMIXER_MOD_MODPLUG OFF)
        set(SDLMIXER_FLAC_DRFLAC OFF)
        set(SDLMIXER_FLAC_LIBFLAC OFF)
        set(SDLMIXER_VORBIS_VORBISFILE OFF)
        set(SDLMIXER_WAVPACK OFF)
        set(SDLMIXER_SAMPLES_INSTALL OFF)
        find_package(SDL3_mixer REQUIRED)

        target_link_libraries(${PROJECT_NAME}_sdl PUBLIC
            ${LIBRARIES}
            SDL3::SDL3
            SDL3_mixer::SDL3_mixer-static
        )
        set_property(TARGET ${PROJECT_NAME}_sdl PROPERTY C_STANDARD 11)
    endif()

    # raylib
    if (PNTR_PEANUTGB_BUILD_RAYLIB)
        find_package(raylib QUIET)
        add_executable(${PROJECT_NAME}_raylib
            ${SOURCES}
        )
        target_compile_definitions(${PROJECT_NAME}_raylib PUBLIC PNTR_APP_RAYLIB)

        # Platform Updates
        if (EMSCRIPTEN)
            set_target_properties(${PROJECT_NAME}_raylib PROPERTIES OUTPUT_NAME "index")
            set_target_properties(${PROJECT_NAME}_raylib PROPERTIES SUFFIX ".html")
            set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s ASSERTIONS=1 -s WASM=1 -s ASYNCIFY --shell-file ${PROJECT_SOURCE_DIR}/cmake/shell.html")
        else()
            set_property(TARGET ${PROJECT_NAME}_raylib PROPERTY C_STANDARD 11)
        endif()

        if (APPLE AND NOT EMSCRIPTEN)
            target_link_libraries(${PROJECT_NAME}_raylib PUBLIC "-framework IOKit")
            target_link_libraries(${PROJECT_NAME}_raylib PUBLIC "-framework Cocoa")
            target_link_libraries(${PROJECT_NAME}_raylib PUBLIC "-framework OpenGL")
        endif()

        target_link_libraries(${PROJECT_NAME}_raylib PUBLIC
            ${LIBRARIES}
            raylib_static
        )
    endif()

    # RGFW
    if (PNTR_PEANUTGB_BUILD_RGFW AND NOT EMSCRIPTEN)
        find_package(rgfw REQUIRED)
        add_executable(${PROJECT_NAME}_rgfw
            ${SOURCES}
        )
        target_compile_definitions(${PROJECT_NAME}_rgfw PUBLIC PNTR_APP_RGFW)
        set_property(TARGET ${PROJECT_NAME}_rgfw PROPERTY C_STANDARD 11)

        if (APPLE)
            target_link_libraries(${PROJECT_NAME}_rgfw PUBLIC "-framework CoreVideo" "-framework Cocoa" "-framework IOKit")
        elseif (WIN32)
            target_link_libraries(${PROJECT_NAME}_rgfw PUBLIC gdi32)
        else()
            target_link_libraries(${PROJECT_NAME}_rgfw PUBLIC X11 Xrandr ${CMAKE_DL_LIBS} m)
        endif()

        target_link_libraries(${PROJECT_NAME}_rgfw PUBLIC
            ${LIBRARIES}
        )
    endif()

    # CLI
    if (PNTR_PEANUTGB_BUILD_CLI AND NOT EMSCRIPTEN)
        add_executable(${PROJECT_NAME}_cli
            ${SOURCES}
        )
        target_compile_definitions(${PROJECT_NAME}_cli PUBLIC PNTR_APP_CLI)
        target_link_libraries(${PROJECT_NAME}_cli PUBLIC
            ${LIBRARIES}
        )
        set_property(TARGET ${PROJECT_NAME}_cli PROPERTY C_STANDARD 11)
    endif()

    # libretro core
    if (PNTR_PEANUTGB_BUILD_LIBRETRO AND NOT EMSCRIPTEN)
        find_package(libretro_common REQUIRED)
        find_package(libretro_deps REQUIRED)

        add_library(${PROJECT_NAME}_libretro SHARED
            ${SOURCES}
            "${libretro_common_SOURCE_DIR}/audio/audio_mix.c"
            "${libretro_common_SOURCE_DIR}/audio/audio_mixer.c"
            "${libretro_common_SOURCE_DIR}/audio/conversion/float_to_s16_neon.c"
            "${libretro_common_SOURCE_DIR}/audio/conversion/float_to_s16.c"
            "${libretro_common_SOURCE_DIR}/audio/conversion/mono_to_stereo_float.c"
            "${libretro_common_SOURCE_DIR}/audio/conversion/s16_to_float_neon.c"
            "${libretro_common_SOURCE_DIR}/audio/conversion/s16_to_float.c"
            "${libretro_common_SOURCE_DIR}/audio/conversion/stereo_to_mono_float.c"
            "${libretro_common_SOURCE_DIR}/audio/resampler/audio_resampler.c"
            "${libretro_common_SOURCE_DIR}/audio/resampler/drivers/nearest_resampler.c"
            "${libretro_common_SOURCE_DIR}/audio/resampler/drivers/sinc_resampler.c"
            "${libretro_common_SOURCE_DIR}/compat/compat_posix_string.c"
            "${libretro_common_SOURCE_DIR}/compat/compat_snprintf.c"
            "${libretro_common_SOURCE_DIR}/compat/compat_strcasestr.c"
            "${libretro_common_SOURCE_DIR}/compat/compat_strl.c"
            "${libretro_common_SOURCE_DIR}/compat/fopen_utf8.c"
            "${libretro_common_SOURCE_DIR}/formats/wav/rwav.c"
            "${libretro_common_SOURCE_DIR}/features/features_cpu.c"
            "${libretro_common_SOURCE_DIR}/encodings/encoding_utf.c"
            "${libretro_common_SOURCE_DIR}/file/config_file_userdata.c"
            "${libretro_common_SOURCE_DIR}/file/config_file.c"
            "${libretro_common_SOURCE_DIR}/file/file_path.c"
            "${libretro_common_SOURCE_DIR}/file/file_path_io.c"
            "${libretro_common_SOURCE_DIR}/memmap/memalign.c"
            "${libretro_common_SOURCE_DIR}/lists/string_list.c"
            "${libretro_common_SOURCE_DIR}/streams/file_stream.c"
            "${libretro_common_SOURCE_DIR}/streams/file_stream_transforms.c"
            "${libretro_common_SOURCE_DIR}/streams/memory_stream.c"
            "${libretro_common_SOURCE_DIR}/string/stdstring.c"
            "${libretro_common_SOURCE_DIR}/vfs/vfs_implementation.c"
        )
        target_link_libraries(${PROJECT_NAME}_libretro PUBLIC
            ${LIBRARIES}
        )

        target_include_directories(${PROJECT_NAME}_libretro PUBLIC
            "${libretro_common_SOURCE_DIR}/include"
            "${libretro_deps_SOURCE_DIR}"
        )

        target_compile_definitions(${PROJECT_NAME}_libretro PUBLIC
            PNTR_APP_LIBRETRO
            HAVE_RWAV=1
            PATH_MAX=1024
            __LIBRETRO__
            HAVE_STB_VORBIS
        )

        set_property(TARGET ${PROJECT_NAME}_libretro PROPERTY C_STANDARD 11)
        set_target_properties(${PROJECT_NAME}_libretro PROPERTIES PREFIX "" POSITION_INDEPENDENT_CODE ON)
    endif()

    # Emscripten
    if (PNTR_PEANUTGB_BUILD_WEB AND EMSCRIPTEN)
        add_executable(${PROJECT_NAME}_web
            ${SOURCES}
        )
        target_compile_definitions(${PROJECT_NAME}_web PUBLIC PNTR_APP_WEB)
        target_link_libraries(${PROJECT_NAME}_web PUBLIC
            ${LIBRARIES}
        )
        set_target_properties(${PROJECT_NAME}_web PROPERTIES SUFFIX ".html")
        set_target_properties(${PROJECT_NAME}_web PROPERTIES OUTPUT_NAME "index")
        set_property(TARGET ${PROJECT_NAME}_web PROPERTY C_STANDARD 11)
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -s ASSERTIONS=1 -s WASM=1 --shell-file ${PROJECT_SOURCE_DIR}/cmake/shell.html")
    endif()

    # Testing
    if (PNTR_PEANUTGB_BUILD_TEST AND NOT EMSCRIPTEN)
        include(CTest)
        if (BUILD_TESTING)
            add_subdirectory(test)
        endif()
    endif()
endif()
