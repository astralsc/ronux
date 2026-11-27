# Copyright 2026 Mocktail Project Authors
# Licensed under the Apache License, Version 2.0.

include_guard(GLOBAL)

get_filename_component(RONUX_PLATFORM_GRAPHICS_ROOT
  "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE
)

find_package(SDL3 3.4 REQUIRED CONFIG)
find_path(RONUX_EGL_INCLUDE_DIR EGL/egl.h REQUIRED)
find_path(RONUX_GLES3_INCLUDE_DIR GLES3/gl3.h REQUIRED)

set(RONUX_WINDOW_ICON_PNG "${RONUX_PLATFORM_GRAPHICS_ROOT}/assets/ronux.png")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${RONUX_WINDOW_ICON_PNG}"
)
file(READ "${RONUX_WINDOW_ICON_PNG}" RONUX_WINDOW_ICON_HEX HEX)
string(LENGTH "${RONUX_WINDOW_ICON_HEX}" RONUX_WINDOW_ICON_HEX_LENGTH)
set(RONUX_WINDOW_ICON_BYTES "")
set(RONUX_WINDOW_ICON_HEX_OFFSET 0)
set(RONUX_WINDOW_ICON_COLUMN 0)
while(RONUX_WINDOW_ICON_HEX_OFFSET LESS RONUX_WINDOW_ICON_HEX_LENGTH)
  string(SUBSTRING "${RONUX_WINDOW_ICON_HEX}"
    ${RONUX_WINDOW_ICON_HEX_OFFSET} 2 RONUX_WINDOW_ICON_BYTE
  )
  string(APPEND RONUX_WINDOW_ICON_BYTES
    "0x${RONUX_WINDOW_ICON_BYTE}, "
  )
  math(EXPR RONUX_WINDOW_ICON_HEX_OFFSET
    "${RONUX_WINDOW_ICON_HEX_OFFSET} + 2"
  )
  math(EXPR RONUX_WINDOW_ICON_COLUMN
    "${RONUX_WINDOW_ICON_COLUMN} + 1"
  )
  if(RONUX_WINDOW_ICON_COLUMN EQUAL 12)
    string(APPEND RONUX_WINDOW_ICON_BYTES "\n    ")
    set(RONUX_WINDOW_ICON_COLUMN 0)
  endif()
endwhile()

set(RONUX_PLATFORM_GENERATED_INCLUDE_DIR
  "${CMAKE_CURRENT_BINARY_DIR}/generated"
)
file(MAKE_DIRECTORY
  "${RONUX_PLATFORM_GENERATED_INCLUDE_DIR}/ronux/platform"
)
configure_file(
  "${RONUX_PLATFORM_GRAPHICS_ROOT}/cmake/templates/sdl_window_icon_data.h.in"
  "${RONUX_PLATFORM_GENERATED_INCLUDE_DIR}/ronux/platform/sdl_window_icon_data.h"
  @ONLY
)

set(RONUX_ANGLE_HEADERS_INCLUDE_DIR
  "${RONUX_PLATFORM_GRAPHICS_ROOT}/third_party/angle_headers/include"
)
if(NOT EXISTS
    "${RONUX_ANGLE_HEADERS_INCLUDE_DIR}/EGL/eglext_angle.h")
  message(FATAL_ERROR "pinned ANGLE EGL extension header is unavailable")
endif()
add_library(ronux_angle_headers INTERFACE)
target_include_directories(ronux_angle_headers SYSTEM INTERFACE
  "${RONUX_ANGLE_HEADERS_INCLUDE_DIR}"
)
add_library(Ronux::AngleHeaders ALIAS ronux_angle_headers)

add_library(ronux_platform_sdl STATIC
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/platform/sdl_application_metadata.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/platform/sdl_display_refresh_capabilities.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/platform/sdl_event_converter.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/platform/sdl_gamepad_manager.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/platform/sdl_platform_runtime.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/platform/sdl_text_clipboard.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/platform/sdl_window_icon.cc
)
target_include_directories(ronux_platform_sdl PUBLIC
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/include
)
target_include_directories(ronux_platform_sdl PRIVATE
  ${RONUX_PLATFORM_GENERATED_INCLUDE_DIR}
)
target_link_libraries(ronux_platform_sdl PUBLIC SDL3::SDL3)
target_compile_features(ronux_platform_sdl PUBLIC cxx_std_17)
target_compile_definitions(ronux_platform_sdl PRIVATE
  RONUX_PROJECT_VERSION="${PROJECT_VERSION}"
)
add_library(Ronux::PlatformSdl ALIAS ronux_platform_sdl)

add_library(ronux_graphics_foundation STATIC
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/graphics/graphics_backend.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/graphics/angle_probe.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/graphics/bionic_egl_bridge.cc
)
target_include_directories(ronux_graphics_foundation
  PUBLIC ${RONUX_PLATFORM_GRAPHICS_ROOT}/include
  PRIVATE ${RONUX_EGL_INCLUDE_DIR}
)
target_link_libraries(ronux_graphics_foundation PRIVATE
  Ronux::AngleHeaders
  ${CMAKE_DL_LIBS}
)
target_compile_features(ronux_graphics_foundation PUBLIC cxx_std_17)
add_library(Ronux::GraphicsFoundation ALIAS ronux_graphics_foundation)

add_library(ronux_gles_text_overlay STATIC
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/graphics/gles_text_overlay_compositor.cc
)
target_include_directories(ronux_gles_text_overlay
  PUBLIC ${RONUX_PLATFORM_GRAPHICS_ROOT}/include
  PRIVATE ${RONUX_GLES3_INCLUDE_DIR}
)
target_link_libraries(ronux_gles_text_overlay PUBLIC SDL3::SDL3)
target_compile_features(ronux_gles_text_overlay PUBLIC cxx_std_17)
ronux_apply_compile_options(ronux_gles_text_overlay)
add_library(Ronux::GlesTextOverlay ALIAS ronux_gles_text_overlay)

add_library(ronux_sdl_vulkan_wsi STATIC
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/graphics/sdl_vulkan_wsi.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/graphics/android_vulkan_wsi_adapter.cc
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/src/graphics/present_mode_policy.cc
)
set_target_properties(ronux_sdl_vulkan_wsi PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)
target_include_directories(ronux_sdl_vulkan_wsi PUBLIC
  ${RONUX_PLATFORM_GRAPHICS_ROOT}/include
)
target_link_libraries(ronux_sdl_vulkan_wsi PUBLIC SDL3::SDL3)
target_link_libraries(ronux_sdl_vulkan_wsi PUBLIC Vulkan::Headers)
target_compile_features(ronux_sdl_vulkan_wsi PUBLIC cxx_std_17)
add_library(Ronux::SdlVulkanWsi ALIAS ronux_sdl_vulkan_wsi)

if(BUILD_TESTING AND TARGET GTest::gtest_main)
  add_executable(gles_text_overlay_compositor_test
    ${RONUX_PLATFORM_GRAPHICS_ROOT}/tests/gles_text_overlay_compositor_test.cc
  )
  target_include_directories(gles_text_overlay_compositor_test PRIVATE
    ${RONUX_GLES3_INCLUDE_DIR}
  )
  target_link_libraries(gles_text_overlay_compositor_test PRIVATE
    Ronux::GlesTextOverlay
    GTest::gtest_main
  )
  add_executable(bionic_egl_bridge_test
    ${RONUX_PLATFORM_GRAPHICS_ROOT}/tests/bionic_egl_bridge_test.cc
  )
  target_link_libraries(bionic_egl_bridge_test PRIVATE
    Ronux::GraphicsFoundation
    GTest::gtest_main
  )
  add_dependencies(bionic_egl_bridge_test stub_egl)

  add_executable(platform_graphics_foundation_test
    ${RONUX_PLATFORM_GRAPHICS_ROOT}/tests/platform_graphics_foundation_test.cc
  )
  add_executable(display_refresh_capabilities_test
    ${RONUX_PLATFORM_GRAPHICS_ROOT}/tests/display_refresh_capabilities_test.cc
  )
  add_executable(present_mode_policy_test
    ${RONUX_PLATFORM_GRAPHICS_ROOT}/tests/present_mode_policy_test.cc
  )
  target_link_libraries(present_mode_policy_test PRIVATE
    Ronux::SdlVulkanWsi
    GTest::gtest_main
  )
  target_link_libraries(display_refresh_capabilities_test PRIVATE
    Ronux::PlatformSdl
    GTest::gtest_main
  )
  target_link_libraries(platform_graphics_foundation_test PRIVATE
    Ronux::PlatformSdl
    Ronux::GraphicsFoundation
    Ronux::SdlVulkanWsi
    GTest::gtest_main
  )
  include(GoogleTest)
  gtest_discover_tests(gles_text_overlay_compositor_test)
  gtest_discover_tests(bionic_egl_bridge_test)
  gtest_discover_tests(platform_graphics_foundation_test)
  gtest_discover_tests(display_refresh_capabilities_test)
  gtest_discover_tests(present_mode_policy_test)
endif()
