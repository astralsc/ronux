# Copyright 2026 Mocktail Project Authors
# Licensed under the Apache License, Version 2.0.

include_guard(GLOBAL)

find_package(PkgConfig REQUIRED)
pkg_check_modules(UTF8PROC REQUIRED IMPORTED_TARGET libutf8proc)
find_package(SDL3_ttf REQUIRED CONFIG)
pkg_check_modules(FONTCONFIG REQUIRED IMPORTED_TARGET fontconfig)

get_filename_component(RONUX_INPUT_ROOT "${CMAKE_CURRENT_LIST_DIR}/.."
  ABSOLUTE
)

add_library(ronux_input_runtime STATIC
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_gamepad_input.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_input_native_adapter.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_input_router.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_native_text_box_info_reader.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_text_display_state.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_text_editor.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_text_font_resolver.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_text_surface_overlay.cc
  ${RONUX_INPUT_ROOT}/src/runtime/roblox_window_input_runtime.cc
)
add_library(Ronux::InputRuntime ALIAS ronux_input_runtime)
target_include_directories(ronux_input_runtime PUBLIC
  ${RONUX_INPUT_ROOT}/include
)
target_include_directories(ronux_input_runtime PRIVATE
  ${RONUX_INPUT_ROOT}/src
)
target_link_libraries(ronux_input_runtime PUBLIC
  Ronux::PlatformSdl
  Ronux::Runtime
  ronux_window
  PkgConfig::UTF8PROC
  PRIVATE
    PkgConfig::FONTCONFIG
    SDL3_ttf::SDL3_ttf
    nlohmann_json::nlohmann_json
)
target_compile_features(ronux_input_runtime PUBLIC cxx_std_17)
ronux_apply_compile_options(ronux_input_runtime)

if(BUILD_TESTING AND TARGET GTest::gtest_main)
  add_executable(roblox_input_router_test
    ${RONUX_INPUT_ROOT}/tests/roblox_gamepad_input_test.cc
    ${RONUX_INPUT_ROOT}/tests/roblox_input_router_test.cc
  )
  target_link_libraries(roblox_input_router_test PRIVATE
    Ronux::InputRuntime
    GTest::gtest_main
  )
  ronux_apply_compile_options(roblox_input_router_test)

  add_executable(roblox_text_editor_test
    ${RONUX_INPUT_ROOT}/tests/roblox_text_editor_test.cc
  )
  target_link_libraries(roblox_text_editor_test PRIVATE
    Ronux::InputRuntime
    GTest::gtest_main
  )
  ronux_apply_compile_options(roblox_text_editor_test)

  add_executable(roblox_text_display_state_test
    ${RONUX_INPUT_ROOT}/tests/roblox_text_display_state_test.cc
  )
  target_link_libraries(roblox_text_display_state_test PRIVATE
    Ronux::InputRuntime
    GTest::gtest_main
  )
  ronux_apply_compile_options(roblox_text_display_state_test)

  add_executable(roblox_text_font_resolver_test
    ${RONUX_INPUT_ROOT}/tests/roblox_text_font_resolver_test.cc
  )
  target_link_libraries(roblox_text_font_resolver_test PRIVATE
    Ronux::InputRuntime
    GTest::gtest_main
  )
  ronux_apply_compile_options(roblox_text_font_resolver_test)

  add_executable(roblox_input_native_adapter_test
    ${RONUX_INPUT_ROOT}/tests/roblox_input_native_adapter_test.cc
  )
  target_link_libraries(roblox_input_native_adapter_test PRIVATE
    Ronux::InputRuntime
    Ronux::LegacyJni
    GTest::gtest_main
  )
  ronux_apply_compile_options(roblox_input_native_adapter_test)

  add_executable(roblox_native_text_box_info_reader_test
    ${RONUX_INPUT_ROOT}/tests/roblox_native_text_box_info_reader_test.cc
  )
  target_link_libraries(roblox_native_text_box_info_reader_test PRIVATE
    Ronux::InputRuntime
    Ronux::LegacyJni
    GTest::gtest_main
  )
  ronux_apply_compile_options(roblox_native_text_box_info_reader_test)

  include(GoogleTest)
  gtest_discover_tests(roblox_input_router_test)
  gtest_discover_tests(roblox_text_editor_test)
  gtest_discover_tests(roblox_text_display_state_test)
  gtest_discover_tests(roblox_text_font_resolver_test)
  gtest_discover_tests(roblox_input_native_adapter_test)
  gtest_discover_tests(roblox_native_text_box_info_reader_test)
endif()
