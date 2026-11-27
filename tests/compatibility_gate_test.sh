#!/usr/bin/env bash
# Copyright 2026 Mocktail Project Authors
# Licensed under the Apache License, Version 2.0.

set -Eeuo pipefail

if (( $# != 3 )); then
  printf 'usage: %s RONUX UNKNOWN_ELF COMPATIBILITY_MANIFEST\n' "$0" >&2
  exit 2
fi

ronux_binary="$1"
unknown_elf="$2"
compatibility_manifest="$3"

temporary_root="$(mktemp -d)"
trap 'rm -rf "${temporary_root}"' EXIT

set +e
mkdir -p \
  "${temporary_root}/run" \
  "${temporary_root}/assets" \
  "${temporary_root}/config" \
  "${temporary_root}/data" \
  "${temporary_root}/cache" \
  "${temporary_root}/state" \
  "${temporary_root}/auth"
output="$(
  env -i \
    PATH="${PATH}" \
    HOME="${HOME}" \
    XDG_RUNTIME_DIR="${temporary_root}/run" \
    RONUX_ISOLATED_CANARY=1 \
    RONUX_ALLOW_NO_COOKIE_LUA_APP=1 \
    RONUX_CONFIG_ROOT="${temporary_root}/config" \
    RONUX_DATA_ROOT="${temporary_root}/data" \
    RONUX_CACHE_ROOT="${temporary_root}/cache" \
    RONUX_STATE_ROOT="${temporary_root}/state" \
    RONUX_AUTH_ROOT="${temporary_root}/auth" \
    RONUX_COOKIE_FILE="${temporary_root}" \
    RONUX_ASSET_PATH="${temporary_root}/assets" \
    RONUX_SKIP_UPDATE_CHECK=1 \
    RONUX_AUTO_EXIT_AFTER_PRESENT_MS=5000 \
    ROBLOX_LIB_PATH="${unknown_elf}" \
    RONUX_COMPATIBILITY_MANIFEST="${compatibility_manifest}" \
    "${ronux_binary}" 2>&1
)"
status=$?
set -e

if (( status == 0 )); then
  printf 'unknown payload unexpectedly succeeded\n%s\n' "${output}" >&2
  exit 1
fi
if ! grep -Fq 'Unsupported Roblox Build ID' <<<"${output}"; then
  printf 'missing fail-closed Build-ID diagnostic\n%s\n' "${output}" >&2
  exit 1
fi
if grep -Fq 'unknown Roblox fixture reached native loading' <<<"${output}"; then
  printf 'unknown payload reached native loading\n%s\n' "${output}" >&2
  exit 1
fi

printf '%s\n' "${output}"
