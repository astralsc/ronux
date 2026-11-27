#!/usr/bin/env bash
# Copyright 2026 Mocktail Project Authors
# Apache 2.0 License
#
# Verifies the vendored upstream snapshots. All dependencies are checked into
# the tree, so no submodule initialisation or network access is needed.
#
#   ./scripts/check_vendored_deps.sh

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
cd "${PROJECT_ROOT}"

GREEN='\033[0;32m'; CYAN='\033[0;36m'; RESET='\033[0m'
info()    { echo -e "${CYAN}[info]${RESET}  $*"; }
success() { echo -e "${GREEN}[ok]${RESET}    $*"; }

info "Verifying vendored dependency provenance…"
cmake \
  -DRONUX_SOURCE_DIR="${PROJECT_ROOT}" \
  -P "${PROJECT_ROOT}/tests/upstream_dependency_provenance_test.cmake"

success "Vendored dependencies are intact"
