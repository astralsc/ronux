# Copyright 2026 Mocktail Project Authors
# Licensed under the Apache License, Version 2.0.

include_guard(GLOBAL)

get_filename_component(RONUX_AUDIO_ROOT
  "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE
)

# SDL 3.4 provides the callback needed for OpenSL buffer completion.
find_package(SDL3 3.4 REQUIRED CONFIG)
find_package(Threads REQUIRED)

add_library(ronux_audio_core STATIC
  ${RONUX_AUDIO_ROOT}/src/audio/audio_sink.cc
)
target_include_directories(ronux_audio_core PUBLIC
  ${RONUX_AUDIO_ROOT}/include
)
target_compile_features(ronux_audio_core PUBLIC cxx_std_17)
set_target_properties(ronux_audio_core PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)
add_library(Ronux::AudioCore ALIAS ronux_audio_core)

add_library(ronux_audio_sdl SHARED
  ${RONUX_AUDIO_ROOT}/src/audio/sdl_audio_capture.cc
  ${RONUX_AUDIO_ROOT}/src/audio/sdl_audio_sink.cc
)
target_include_directories(ronux_audio_sdl PUBLIC
  ${RONUX_AUDIO_ROOT}/include
)
target_link_libraries(ronux_audio_sdl PUBLIC
  Ronux::AudioCore
  SDL3::SDL3
)
target_compile_features(ronux_audio_sdl PUBLIC cxx_std_17)
set_target_properties(ronux_audio_sdl PROPERTIES
  POSITION_INDEPENDENT_CODE ON
  BUILD_RPATH_USE_ORIGIN TRUE
  BUILD_RPATH "\$ORIGIN"
  INSTALL_RPATH "\$ORIGIN"
)
add_library(Ronux::AudioSdl ALIAS ronux_audio_sdl)

add_library(ronux_audio_fmod_java_runtime STATIC
  ${RONUX_AUDIO_ROOT}/src/audio/fmod_java_audio_runtime.cc
)
target_include_directories(ronux_audio_fmod_java_runtime PUBLIC
  ${RONUX_AUDIO_ROOT}/include
)
target_link_libraries(ronux_audio_fmod_java_runtime PUBLIC
  Ronux::AudioSdl
  Threads::Threads
)
target_compile_features(ronux_audio_fmod_java_runtime PUBLIC cxx_std_17)
set_target_properties(ronux_audio_fmod_java_runtime PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)
add_library(Ronux::FmodJavaAudioRuntime ALIAS
  ronux_audio_fmod_java_runtime
)

add_library(ronux_fmod_jni_audio_bridge STATIC
  ${RONUX_AUDIO_ROOT}/src/audio/fmod_jni_audio_bridge.cc
  ${RONUX_AUDIO_ROOT}/src/audio/webrtc_jni_audio_bridge.cc
)
target_include_directories(ronux_fmod_jni_audio_bridge PUBLIC
  ${RONUX_AUDIO_ROOT}/include
)
target_link_libraries(ronux_fmod_jni_audio_bridge PUBLIC
  Ronux::FmodJavaAudioRuntime
  Ronux::LegacyJni
)
target_compile_features(ronux_fmod_jni_audio_bridge PUBLIC cxx_std_17)
set_target_properties(ronux_fmod_jni_audio_bridge PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)
add_library(Ronux::FmodJniAudioBridge ALIAS
  ronux_fmod_jni_audio_bridge
)

add_library(ronux_audio_opensl_adapter STATIC
  ${RONUX_AUDIO_ROOT}/src/audio/opensl_simple_buffer_queue.cc
)
target_include_directories(ronux_audio_opensl_adapter PUBLIC
  ${RONUX_AUDIO_ROOT}/include
)
target_link_libraries(ronux_audio_opensl_adapter PUBLIC
  Ronux::AudioCore
  Threads::Threads
)
target_compile_features(ronux_audio_opensl_adapter PUBLIC cxx_std_17)
set_target_properties(ronux_audio_opensl_adapter PROPERTIES
  POSITION_INDEPENDENT_CODE ON
)
add_library(Ronux::AudioOpenSlAdapter ALIAS
  ronux_audio_opensl_adapter
)

add_library(ronux_audio INTERFACE)
target_link_libraries(ronux_audio INTERFACE
  Ronux::AudioSdl
  Ronux::AudioOpenSlAdapter
)
add_library(Ronux::Audio ALIAS ronux_audio)

# Desktop builds use opensl_abi.h when NDK headers are unavailable.
find_path(RONUX_OPENSL_CORE_INCLUDE_DIR SLES/OpenSLES.h)
find_path(RONUX_OPENSL_ANDROID_INCLUDE_DIR SLES/OpenSLES_Android.h)
if(RONUX_OPENSL_CORE_INCLUDE_DIR AND RONUX_OPENSL_ANDROID_INCLUDE_DIR)
  target_include_directories(ronux_audio_opensl_adapter PUBLIC
    ${RONUX_OPENSL_CORE_INCLUDE_DIR}
    ${RONUX_OPENSL_ANDROID_INCLUDE_DIR}
  )
  target_compile_definitions(ronux_audio_opensl_adapter PUBLIC
    RONUX_USE_SYSTEM_OPENSL_HEADERS=1
  )
  message(STATUS "Ronux audio: using system Android OpenSL headers")
else()
  message(STATUS
    "Ronux audio: Android OpenSL headers unavailable; using minimal queue ABI boundary"
  )
endif()

add_library(ronux_opensles SHARED
  ${RONUX_AUDIO_ROOT}/src/audio/opensl_playback_runtime.cc
)
target_include_directories(ronux_opensles PUBLIC
  ${RONUX_AUDIO_ROOT}/include
)
target_link_libraries(ronux_opensles PRIVATE
  Ronux::Audio
)
target_compile_features(ronux_opensles PRIVATE cxx_std_17)
set_target_properties(ronux_opensles PROPERTIES
  OUTPUT_NAME OpenSLES
  PREFIX "lib"
  SUFFIX ".so"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
  BUILD_RPATH_USE_ORIGIN TRUE
  BUILD_RPATH "\$ORIGIN"
  INSTALL_RPATH "\$ORIGIN"
)
target_link_options(ronux_opensles PRIVATE
  "-Wl,-soname,libOpenSLES.so"
  "-Wl,--exclude-libs,ALL"
)

if(BUILD_TESTING AND TARGET GTest::gtest_main)
  add_executable(audio_foundation_test
    ${RONUX_AUDIO_ROOT}/tests/audio_foundation_test.cc
    ${RONUX_AUDIO_ROOT}/stubs/libopensl_stub.cc
  )
  target_link_libraries(audio_foundation_test PRIVATE
    Ronux::Audio
    GTest::gtest_main
  )
  target_compile_features(audio_foundation_test PRIVATE cxx_std_17)
  include(GoogleTest)
  gtest_discover_tests(audio_foundation_test
    PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy"
  )

  add_executable(opensl_playback_runtime_test
    ${RONUX_AUDIO_ROOT}/tests/opensl_playback_runtime_test.cc
  )
  target_link_libraries(opensl_playback_runtime_test PRIVATE
    ronux_opensles
    Ronux::AudioSdl
    GTest::gtest_main
  )
  target_compile_features(opensl_playback_runtime_test PRIVATE cxx_std_17)
  gtest_discover_tests(opensl_playback_runtime_test
    PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy"
  )

  add_executable(fmod_java_audio_runtime_test
    ${RONUX_AUDIO_ROOT}/tests/fmod_java_audio_runtime_test.cc
  )
  target_link_libraries(fmod_java_audio_runtime_test PRIVATE
    Ronux::FmodJavaAudioRuntime
    GTest::gtest_main
    Threads::Threads
  )
  target_compile_features(fmod_java_audio_runtime_test PRIVATE cxx_std_17)
  gtest_discover_tests(fmod_java_audio_runtime_test
    PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy"
  )

  add_executable(fmod_jni_audio_bridge_test
    ${RONUX_AUDIO_ROOT}/tests/fmod_jni_audio_bridge_test.cc
  )
  target_link_libraries(fmod_jni_audio_bridge_test PRIVATE
    Ronux::FmodJniAudioBridge
    GTest::gtest_main
  )
  target_compile_features(fmod_jni_audio_bridge_test PRIVATE cxx_std_17)
  gtest_discover_tests(fmod_jni_audio_bridge_test
    PROPERTIES ENVIRONMENT "SDL_AUDIODRIVER=dummy"
  )
endif()
