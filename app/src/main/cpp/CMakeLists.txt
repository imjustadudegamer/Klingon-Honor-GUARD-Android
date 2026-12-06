cmake_minimum_required(VERSION 3.22.1)
project(KHG LANGUAGES C CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")
include(KhgOptions)

file(READ "${CMAKE_CURRENT_LIST_DIR}/VERSION" KHG_VERSION_RAW)
string(STRIP "${KHG_VERSION_RAW}" KHG_VERSION)
add_compile_definitions(KHG_VERSION="${KHG_VERSION}")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# AppRun's LD_LIBRARY_PATH is the only library lookup mechanism in the AppImage.
# Do not emit a build-tree RUNPATH into the shipped binary.
if(KHG_TARGET_LINUX)
  set(CMAKE_SKIP_RPATH ON)
  set(CMAKE_SKIP_BUILD_RPATH ON)
  set(CMAKE_BUILD_WITH_INSTALL_RPATH OFF)
  set(CMAKE_INSTALL_RPATH "")
endif()

# Privacy: strip build-machine paths from __FILE__ and debug info so shipped
# binaries and crash logs never leak a developer's home directory.
add_compile_options(
    "-ffile-prefix-map=${CMAKE_SOURCE_DIR}/="
    "-ffile-prefix-map=${CMAKE_BINARY_DIR}/=")

if(KHG_TARGET_ANDROID)
  add_compile_definitions(
      KHG_TARGET_ANDROID=1 KHG_TARGET_LINUX=0
      PLATFORM_ANDROID=1 UNREAL_ANDROID=1
      WITH_SDL2=1 WITH_GLES2=1 WITH_OPENAL=1)
  if(ANDROID_ABI STREQUAL "arm64-v8a")
    add_link_options("-Wl,-z,max-page-size=16384")
  endif()
else()
  if(KHG_ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
  endif()
  add_compile_definitions(
      KHG_TARGET_ANDROID=0 KHG_TARGET_LINUX=1
      PLATFORM_LINUX=1
      KHG_LINUX_PORTABLE_DEFAULT=$<BOOL:${KHG_LINUX_PORTABLE_DEFAULT}>
      WITH_SDL2=1 WITH_OPENAL=1)
endif()

set(UE1_ROOT "${CMAKE_CURRENT_LIST_DIR}/UE1")
set(SDL2_ROOT "${CMAKE_CURRENT_LIST_DIR}/thirdparty/SDL2")
set(OPENAL_ROOT "${CMAKE_CURRENT_LIST_DIR}/thirdparty/openal-soft")
set(FFMPEG_ROOT "${CMAKE_CURRENT_LIST_DIR}/thirdparty/ffmpeg")

if(NOT EXISTS "${UE1_ROOT}/Source/CMakeLists.txt" OR NOT EXISTS "${SDL2_ROOT}/CMakeLists.txt" OR NOT EXISTS "${OPENAL_ROOT}/CMakeLists.txt")
  message(FATAL_ERROR "Native sources are missing: UE1/Source, thirdparty/SDL2 or thirdparty/openal-soft")
endif()

# --- libxmp -----------------------------------------------------------------
set(UE1_LIBXMP_DIR "${CMAKE_CURRENT_LIST_DIR}/thirdparty/libxmp")
if(NOT EXISTS "${UE1_LIBXMP_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "libxmp source missing at ${UE1_LIBXMP_DIR}")
endif()
set(BUILD_STATIC ON CACHE BOOL "Build libxmp static" FORCE)
set(BUILD_SHARED OFF CACHE BOOL "Do not build libxmp shared" FORCE)
set(BUILD_LITE OFF CACHE BOOL "Use full libxmp" FORCE)
set(WITH_UNIT_TESTS OFF CACHE BOOL "Disable libxmp tests" FORCE)
set(LIBXMP_PIC ON CACHE BOOL "Build libxmp with PIC" FORCE)
add_subdirectory("${UE1_LIBXMP_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/libxmp" EXCLUDE_FROM_ALL)

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/ue1_xmp_real_dummy.c" "void ue1_xmp_real_dummy(void) {}\n")
add_library(ue1_xmp_stub STATIC "${CMAKE_CURRENT_BINARY_DIR}/ue1_xmp_real_dummy.c")
target_link_libraries(ue1_xmp_stub PUBLIC xmp_static)
target_include_directories(ue1_xmp_stub PUBLIC "${UE1_LIBXMP_DIR}/include")
target_compile_definitions(ue1_xmp_stub PUBLIC WITH_LIBXMP=1 WITH_XMP=1)

# --- SDL2 -------------------------------------------------------------------
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
if(KHG_TARGET_LINUX)
  set(SDL_X11 ${KHG_LINUX_X11} CACHE BOOL "" FORCE)
  set(SDL_WAYLAND ${KHG_LINUX_WAYLAND} CACHE BOOL "" FORCE)
  set(SDL_KMSDRM OFF CACHE BOOL "" FORCE)
  set(SDL_OPENGLES OFF CACHE BOOL "" FORCE)
  set(SDL_OPENGL ON CACHE BOOL "" FORCE)
  set(SDL_ALSA ON CACHE BOOL "" FORCE)
  set(SDL_PULSEAUDIO ON CACHE BOOL "" FORCE)
  set(SDL_PIPEWIRE OFF CACHE BOOL "" FORCE)
  set(SDL_JACK OFF CACHE BOOL "" FORCE)
  set(SDL_VULKAN ON CACHE BOOL "" FORCE)
endif()
add_subdirectory("${SDL2_ROOT}" "${CMAKE_BINARY_DIR}/SDL2")

# --- OpenAL Soft ------------------------------------------------------------
set(LIBTYPE SHARED CACHE STRING "" FORCE)
set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
set(ALSOFT_TESTS OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_CONFIG OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_HRTF_DATA OFF CACHE BOOL "" FORCE)
set(ALSOFT_INSTALL_AMBDEC_PRESETS OFF CACHE BOOL "" FORCE)
set(ALSOFT_EMBED_HRTF_DATA ON CACHE BOOL "" FORCE)
if(KHG_TARGET_ANDROID)
  set(ALSOFT_BACKEND_OPENSL ON CACHE BOOL "" FORCE)
  set(ALSOFT_BACKEND_OBOE OFF CACHE BOOL "" FORCE)
else()
  set(ALSOFT_BACKEND_OPENSL OFF CACHE BOOL "" FORCE)
  set(ALSOFT_BACKEND_OBOE OFF CACHE BOOL "" FORCE)
  set(ALSOFT_BACKEND_ALSA ON CACHE BOOL "" FORCE)
  set(ALSOFT_BACKEND_PULSEAUDIO ON CACHE BOOL "" FORCE)
  set(ALSOFT_BACKEND_PIPEWIRE ON CACHE BOOL "" FORCE)
  set(ALSOFT_BACKEND_JACK OFF CACHE BOOL "" FORCE)
endif()
add_subdirectory("${OPENAL_ROOT}" "${CMAKE_BINARY_DIR}/openal-soft")

if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
  if(TARGET xmp_static)
    target_compile_options(xmp_static PRIVATE -Wno-unused-function -Wno-tautological-compare)
  endif()
endif()
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
  foreach(_ue1_thirdparty_cxx_target IN ITEMS OpenAL alsoft.common)
    if(TARGET ${_ue1_thirdparty_cxx_target})
      target_compile_options(${_ue1_thirdparty_cxx_target} PRIVATE
        -Wno-sign-conversion -Wno-shorten-64-to-32 -Wno-unknown-warning-option)
    endif()
  endforeach()
endif()

# --- Engine variables -------------------------------------------------------
set(USE_SDL ON CACHE BOOL "" FORCE)
set(BUILD_EDITOR OFF CACHE BOOL "" FORCE)
set(BUILD_SOFTDRV OFF CACHE BOOL "" FORCE)
set(BUILD_NOPENGLDRV OFF CACHE BOOL "" FORCE)
set(BUILD_NOPENGLESDRV OFF CACHE BOOL "" FORCE)
set(BUILD_VULKANDRV ${KHG_ENABLE_VULKAN} CACHE BOOL "" FORCE)
set(BUILD_NULLSOUNDDRV ON CACHE BOOL "" FORCE)
set(BUILD_NOPENALDRV ON CACHE BOOL "" FORCE)
set(BUILD_WINDRV OFF CACHE BOOL "" FORCE)
set(BUILD_STATIC ON CACHE BOOL "" FORCE)

set(SDL2_INCLUDE_DIR "${SDL2_ROOT}/include" CACHE PATH "" FORCE)
if(TARGET SDL2::SDL2)
  set(SDL2_LIBRARY SDL2::SDL2 CACHE STRING "" FORCE)
else()
  set(SDL2_LIBRARY SDL2 CACHE STRING "" FORCE)
endif()

set(OPENAL_INCLUDE_DIR "${OPENAL_ROOT}/include" CACHE PATH "" FORCE)
if(TARGET OpenAL)
  set(OPENAL_LIBRARY OpenAL CACHE STRING "" FORCE)
else()
  set(OPENAL_LIBRARY openal CACHE STRING "" FORCE)
endif()
set(LIBXMP_INCLUDE_DIR "${UE1_LIBXMP_DIR}/include" CACHE PATH "" FORCE)
set(LIBXMP_LIBRARY ue1_xmp_stub CACHE STRING "" FORCE)

# --- FFmpeg -----------------------------------------------------------------
if(KHG_ENABLE_FMV)
  set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include" CACHE PATH "" FORCE)
  if(KHG_TARGET_ANDROID)
    foreach(_ff avutil avcodec avformat swscale swresample)
      if(NOT TARGET ff_${_ff})
        add_library(ff_${_ff} SHARED IMPORTED GLOBAL)
        set_target_properties(ff_${_ff} PROPERTIES
          IMPORTED_LOCATION "${FFMPEG_ROOT}/lib/${ANDROID_ABI}/lib${_ff}.so")
      endif()
    endforeach()
    set(KHG_FFMPEG_LIBS ff_avformat ff_avcodec ff_avutil ff_swscale ff_swresample)
  else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(KHG_FFMPEG REQUIRED IMPORTED_TARGET
      libavformat libavcodec libavutil libswscale libswresample)
    set(KHG_FFMPEG_LIBS PkgConfig::KHG_FFMPEG)
    set(FFMPEG_INCLUDE_DIR ${KHG_FFMPEG_INCLUDE_DIRS})
  endif()
else()
  set(KHG_FFMPEG_LIBS "")
  set(FFMPEG_INCLUDE_DIR "")
endif()

list(APPEND CMAKE_MODULE_PATH "${UE1_ROOT}/Source/cmake")
add_subdirectory("${UE1_ROOT}/Source" "${CMAKE_BINARY_DIR}/UE1")

# --- Platform link closure --------------------------------------------------
if(KHG_TARGET_ANDROID)
  if(TARGET Unreal)
    target_link_libraries(Unreal android log GLESv2 EGL)
  endif()
else()
  if(TARGET Unreal)
    target_link_libraries(Unreal dl m pthread)
  endif()
endif()

if(TARGET NSDLDrv)
  if(KHG_TARGET_ANDROID)
    target_link_libraries(NSDLDrv android log GLESv2 EGL ${KHG_FFMPEG_LIBS})
  else()
    target_link_libraries(NSDLDrv ${KHG_FFMPEG_LIBS})
  endif()
  if(FFMPEG_INCLUDE_DIR)
    target_include_directories(NSDLDrv PRIVATE "${FFMPEG_INCLUDE_DIR}")
  endif()
endif()

foreach(_ue1_music_target IN ITEMS Unreal khg UE1)
  if(TARGET ${_ue1_music_target})
    target_link_libraries(${_ue1_music_target} ue1_xmp_stub)
  endif()
endforeach()

if(KHG_TARGET_LINUX AND KHG_BUILD_TESTS)
  enable_testing()
  add_executable(khg_config_test
    tests/host/khg_config_test.cpp platform/common/KhgConfigPortable.cpp)
  target_include_directories(khg_config_test PRIVATE platform/common)
  add_test(NAME khg_config_test COMMAND khg_config_test)

  add_executable(khg_paths_test
    tests/host/khg_paths_test.cpp platform/common/KhgPaths.cpp)
  target_include_directories(khg_paths_test PRIVATE platform/common)
  target_compile_definitions(khg_paths_test PRIVATE
    KHG_SOURCE_TEMPLATE="" KHG_LINUX_PORTABLE_DEFAULT=0)
  add_test(NAME khg_paths_test COMMAND khg_paths_test)
endif()

if(KHG_TARGET_LINUX)
  install(TARGETS Unreal RUNTIME DESTINATION bin)
  install(FILES "${CMAKE_CURRENT_LIST_DIR}/../assets/ue1_config/Unreal.ini"
          DESTINATION share/khg RENAME Unreal.ini.default)
  if(EXISTS "${CMAKE_SOURCE_DIR}/../../../../CREDITS.md")
    install(FILES "${CMAKE_SOURCE_DIR}/../../../../CREDITS.md" DESTINATION share/doc/khg)
  endif()
  if(EXISTS "${CMAKE_SOURCE_DIR}/../../../../THIRDPARTY.md")
    install(FILES "${CMAKE_SOURCE_DIR}/../../../../THIRDPARTY.md" DESTINATION share/doc/khg)
  endif()
endif()
