project(NSDLDrv CXX)

set(SRC_FILES
  "Src/NSDLViewport.cpp"
  "Src/NSDLClient.cpp"
  "Src/NSDLDrv.cpp"
  "Src/FMVPlayer.cpp"   # [KHG] Indeo5/IV50 FMV playback (FFmpeg) for the playavi handler
)

add_library(${PROJECT_NAME} ${LIB_TYPE} ${SRC_FILES})

if(KHG_TARGET_LINUX)
  target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../../platform/linux"
    "${CMAKE_CURRENT_LIST_DIR}/../../../platform/common")
endif()

target_include_directories(${PROJECT_NAME}
  PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/Inc
  PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/Src
  ${SDL2_INCLUDE_DIR}
  ${FFMPEG_INCLUDE_DIR}   # [KHG] FFmpeg headers for FMVPlayer.cpp
)

target_link_libraries(${PROJECT_NAME} ${SDL2_LIBRARY} Engine Core)

target_compile_definitions(${PROJECT_NAME} PRIVATE NSDLDRV_EXPORTS UPACKAGE_NAME=${PROJECT_NAME})
