#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)

mapfile -t FILES < <(find "${ROOT_DIR}" -type f \( -name "*.h" -o -name "*.hpp" -o -name "*.cpp" -o -name "*.cxx" \) \
  -not -path "${ROOT_DIR}/build/*")

if [ ${#FILES[@]} -eq 0 ]; then
  echo "No C/C++ files found to format."
  exit 0
fi

clang-format --version

clang-format --dry-run --Werror "${FILES[@]}"
