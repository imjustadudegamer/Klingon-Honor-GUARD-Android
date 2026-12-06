# KHG unified target options.
#
# Exactly one of KHG_TARGET_ANDROID / KHG_TARGET_LINUX must be ON. Android is
# selected by Gradle's externalNativeBuild; Linux by CMakePresets.json. There is
# intentionally no runtime target switch: every platform difference is resolved
# here, at configure time.

option(KHG_TARGET_ANDROID "Build the Android target (NDK toolchain)" OFF)
option(KHG_TARGET_LINUX   "Build the Linux desktop target"          OFF)

option(KHG_ENABLE_VULKAN "Build the Vulkan render device" ON)
option(KHG_ENABLE_FMV    "Build the FFmpeg cutscene player" ON)
option(KHG_ENABLE_TOUCH  "Compile Android touch/JNI input hooks" OFF)
option(KHG_ENABLE_ANDROID_JNI "Compile Android JNI exports" OFF)

option(KHG_USE_BUNDLED_SDL2   "Build the vendored SDL2" ON)
option(KHG_USE_BUNDLED_OPENAL "Build the vendored OpenAL Soft" ON)
option(KHG_USE_BUNDLED_LIBXMP "Build the vendored libxmp" ON)
set(KHG_FFMPEG_MODE "prebuilt" CACHE STRING "FFmpeg mode: prebuilt or source")
set(KHG_FFMPEG_ROOT "" CACHE PATH "FFmpeg root containing include/ and lib/")

option(KHG_LINUX_X11     "Build SDL2 with the X11 video driver" ON)
option(KHG_LINUX_WAYLAND "Build SDL2 with the Wayland video driver" OFF)
option(KHG_LINUX_PORTABLE_DEFAULT "Default the user root next to the executable" OFF)
option(KHG_STRICT_WARNINGS "Enable the project's warning set" ON)
option(KHG_BUILD_TESTS "Build host-only fixture tests" OFF)
option(KHG_ENABLE_ASAN "Enable AddressSanitizer on Linux" OFF)

if(KHG_TARGET_ANDROID AND KHG_TARGET_LINUX)
  message(FATAL_ERROR "KHG_TARGET_ANDROID and KHG_TARGET_LINUX are mutually exclusive")
endif()
if(NOT KHG_TARGET_ANDROID AND NOT KHG_TARGET_LINUX)
  message(FATAL_ERROR "Set exactly one of KHG_TARGET_ANDROID=ON or KHG_TARGET_LINUX=ON")
endif()
if(KHG_TARGET_ANDROID AND NOT ANDROID)
  message(FATAL_ERROR "KHG_TARGET_ANDROID requires the Android NDK toolchain")
endif()
if(KHG_TARGET_LINUX AND ANDROID)
  message(FATAL_ERROR "KHG_TARGET_LINUX cannot be configured with the NDK toolchain")
endif()

if(KHG_TARGET_ANDROID)
  set(KHG_HOST_ANDROID TRUE)
  set(KHG_HOST_LINUX FALSE)
  set(KHG_DEFAULT_OUTPUT_NAME "Unreal")
else()
  set(KHG_HOST_ANDROID FALSE)
  set(KHG_HOST_LINUX TRUE)
  set(KHG_DEFAULT_OUTPUT_NAME "khg")
endif()
