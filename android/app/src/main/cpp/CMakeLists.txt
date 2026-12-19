cmake_minimum_required(VERSION 3.22)
project(outonparole C)

get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/../../../../.." ABSOLUTE)
set(CMAKE_C_STANDARD 11)

# ---------------------------------------------------------------- raylib 6.0 sources
# CI clones them into android/third_party/raylib; otherwise CMake fetches them on first configure.
set(RAYLIB_TAG "6.0" CACHE STRING "raylib git tag")
set(RAYLIB_DIR "${REPO}/android/third_party/raylib")
if(NOT EXISTS "${RAYLIB_DIR}/src/rcore.c")
    include(FetchContent)
    FetchContent_Declare(raylib_src GIT_REPOSITORY https://github.com/raysan5/raylib.git GIT_TAG ${RAYLIB_TAG}
                         GIT_SHALLOW TRUE SOURCE_SUBDIR does-not-exist)   # we only want the files, not raylib's own CMake
    FetchContent_MakeAvailable(raylib_src)
    set(RAYLIB_DIR "${raylib_src_SOURCE_DIR}")
endif()
set(RL "${RAYLIB_DIR}/src")

# ---------------------------------------------------------------- NDK native_app_glue
if(NOT CMAKE_ANDROID_NDK)
    set(CMAKE_ANDROID_NDK "${ANDROID_NDK}")
endif()
set(GLUE "${CMAKE_ANDROID_NDK}/sources/android/native_app_glue")

# ---------------------------------------------------------------- generated data (models and sound as C arrays)
# build/assets.c : real art from tools/pack.py (copy it to art/assets.c), else stand-in models
# build/sfx.c    : tools/pack_sfx.py (needs ffmpeg with libvorbis)
find_package(Python3 COMPONENTS Interpreter)
if(EXISTS "${REPO}/art/assets.c" AND NOT EXISTS "${REPO}/build/assets.c")
    file(MAKE_DIRECTORY "${REPO}/build")
    file(COPY "${REPO}/art/assets.c" DESTINATION "${REPO}/build")
endif()
foreach(pair "assets.c;placeholder_assets.py" "sfx.c;pack_sfx.py")
    list(GET pair 0 out)
    list(GET pair 1 script)
    if(NOT EXISTS "${REPO}/build/${out}")
        if(NOT Python3_FOUND)
            message(FATAL_ERROR "build/${out} is missing and python3 was not found to generate it (tools/${script})")
        endif()
        execute_process(COMMAND ${Python3_EXECUTABLE} "${REPO}/tools/${script}" WORKING_DIRECTORY "${REPO}"
                        RESULT_VARIABLE rc OUTPUT_QUIET)
        if(NOT rc EQUAL 0 OR NOT EXISTS "${REPO}/build/${out}")
            message(FATAL_ERROR "tools/${script} failed. It needs python3, numpy and (for sound) ffmpeg with libvorbis")
        endif()
    endif()
endforeach()

# ---------------------------------------------------------------- raylib, Android backend, OpenGL ES 3
set(RL_SOURCES "")
foreach(m rcore rshapes rtextures rtext rmodels utils)
    if(EXISTS "${RL}/${m}.c")
        list(APPEND RL_SOURCES "${RL}/${m}.c")
    endif()
endforeach()

# same trimmed feature set as tools/rl.sh. no raudio: the game has its own mixer (src/audio.c, src/out.c)
set(RL_FEATURES
    SUPPORT_FILEFORMAT_OBJ=0 SUPPORT_FILEFORMAT_MTL=0 SUPPORT_FILEFORMAT_IQM=0 SUPPORT_FILEFORMAT_GLTF=0
    SUPPORT_FILEFORMAT_VOX=0 SUPPORT_FILEFORMAT_M3D=0 SUPPORT_MESH_GENERATION=0 SUPPORT_CAMERA_SYSTEM=0
    SUPPORT_GESTURES_SYSTEM=0 SUPPORT_RPRAND_GENERATOR=0 SUPPORT_MOUSE_GESTURES=0 SUPPORT_SCREEN_CAPTURE=0
    SUPPORT_AUTOMATION_EVENTS=0 SUPPORT_FILEFORMAT_BMP=0 SUPPORT_FILEFORMAT_GIF=0 SUPPORT_FILEFORMAT_QOI=0
    SUPPORT_FILEFORMAT_DDS=0 SUPPORT_FILEFORMAT_TTF=0 SUPPORT_FILEFORMAT_FNT=0 SUPPORT_FILEFORMAT_WAV=0
    SUPPORT_FILEFORMAT_MP3=0 SUPPORT_FILEFORMAT_QOA=0 SUPPORT_FILEFORMAT_XM=0 SUPPORT_FILEFORMAT_MOD=0
    SUPPORT_FILEFORMAT_FLAC=0)

add_library(raylib_obj OBJECT ${RL_SOURCES})
# NOTE: do not add ${RL}/external here: its dirent.h (Windows) would shadow the NDK's <dirent.h>.
# raylib includes its bundled headers as "external/..." relative to ${RL}.
target_include_directories(raylib_obj PUBLIC "${RL}" "${RL}/external/glfw/include" "${GLUE}")
target_compile_definitions(raylib_obj PUBLIC PLATFORM_ANDROID GRAPHICS_API_OPENGL_ES3 _DEFAULT_SOURCE ${RL_FEATURES})
target_compile_options(raylib_obj PRIVATE -w -O2 -ffunction-sections -fdata-sections)

# ---------------------------------------------------------------- the game
file(GLOB GAME_SOURCES "${REPO}/src/*.c")

add_library(main SHARED
    ${GAME_SOURCES}
    "${REPO}/build/assets.c" "${REPO}/build/sfx.c"
    $<TARGET_OBJECTS:raylib_obj>
    "${GLUE}/android_native_app_glue.c")

target_include_directories(main PRIVATE "${REPO}/src" "${GLUE}" "${RL}")
target_compile_definitions(main PRIVATE PLATFORM_ANDROID GRAPHICS_API_OPENGL_ES3 _DEFAULT_SOURCE)
target_compile_options(main PRIVATE -O2 -fno-strict-aliasing -ffunction-sections -fdata-sections
                       -Wno-implicit-const-int-float-conversion -Wno-deprecated-declarations)
target_link_options(main PRIVATE -u ANativeActivity_onCreate -Wl,--gc-sections -Wl,-z,max-page-size=16384 -Wl,--wrap=fopen)
target_link_libraries(main PRIVATE android log EGL GLESv3 aaudio m dl)
