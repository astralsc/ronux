# Copyright 2026 Mocktail Project Authors
# Licensed under the Apache License, Version 2.0.

include_guard(GLOBAL)

get_filename_component(RONUX_ELF_COMPAT_ROOT
  "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBELF REQUIRED IMPORTED_TARGET libelf)
find_package(nlohmann_json CONFIG REQUIRED)

add_library(ronux_compat STATIC
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_atfork_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_dns_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_host_libc_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_large_file_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_prctl_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_rwlock_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_signal_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_socket_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_semaphore_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_pthread_create_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_pthread_key_runtime.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/bionic_sysconf.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/elf_build_id.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/build_profile.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/payload_compatibility.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/host_allocator_bridge.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/host_abi_experiment.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/host_abi_profile.cc
  ${RONUX_ELF_COMPAT_ROOT}/src/compat/host_abi_profile_loader.cc
)
add_library(Ronux::Compat ALIAS ronux_compat)
target_include_directories(ronux_compat PUBLIC
  ${RONUX_ELF_COMPAT_ROOT}/include
)
target_compile_definitions(ronux_compat PRIVATE
  "RONUX_INSTALL_LIBDIR=\"${CMAKE_INSTALL_LIBDIR}\""
)
target_link_libraries(ronux_compat PUBLIC
  PkgConfig::LIBELF
  nlohmann_json::nlohmann_json
  Threads::Threads
)
target_link_libraries(ronux_compat PRIVATE OpenSSL::Crypto)
target_compile_features(ronux_compat PUBLIC cxx_std_17)

if(COMMAND ronux_apply_compile_options)
  ronux_apply_compile_options(ronux_compat)
endif()
