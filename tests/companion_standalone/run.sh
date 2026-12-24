#!/usr/bin/env bash
# Standalone Linux/g++ build and run of the Companion bridge + Clean Feed
# controller regression test. The real InRealmCompanionSlAdapter needs the full
# Viewer headers, so this harness links adapter_stub.cpp instead (the tested
# code paths are the protocol, validation, and Clean Feed transaction logic).
#
# Usage:
#   BOOST_JSON_INCLUDES="/path/boost-json/include:/path/boost-core/include:..." \
#       tests/companion_standalone/run.sh
#
# BOOST_JSON_INCLUDES is a colon-separated list of include directories that
# provide Boost.JSON (>= 1.75) and any newer Boost headers it needs on top of
# the system Boost installation (e.g. from boostorg/json, core, assert,
# container_hash, describe, throw_exception, mp11, config, system, variant2).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
OUT_DIR="${TMPDIR:-/tmp}/inrealm-companion-standalone"
mkdir -p "$OUT_DIR"

EXTRA_INCLUDES=()
if [[ -n "${BOOST_JSON_INCLUDES:-}" ]]; then
  IFS=':' read -r -a _dirs <<< "${BOOST_JSON_INCLUDES}"
  for dir in "${_dirs[@]}"; do
    [[ -n "$dir" ]] && EXTRA_INCLUDES+=("-I${dir}")
  done
fi

CXX="${CXX:-g++}"
"${CXX}" -std=c++17 -O1 ${EXTRA_INCLUDES[@]+"${EXTRA_INCLUDES[@]}"} \
  -I"${ROOT}/hybridworld/companion" \
  "${ROOT}/hybridworld/companion/inrealm_companion_bridge.cpp" \
  "${ROOT}/hybridworld/companion/inrealm_clean_feed_controller.cpp" \
  "${ROOT}/tests/companion_standalone/adapter_stub.cpp" \
  "${ROOT}/tests/test_companion_interface.cpp" \
  -o "${OUT_DIR}/test_companion_interface"

"${OUT_DIR}/test_companion_interface"
echo "companion standalone test: PASS"
