#!/usr/bin/env bash
# Compile every docs/formats/*.hpp on its own and all together, with warnings as errors.
# Usage: tools/check_headers.sh [compiler...]   (default: every one of clang++ g++ found)
set -u
cd "$(dirname "$0")/.." || exit 1
dir=docs/formats
compilers=("$@")
if [ ${#compilers[@]} -eq 0 ]; then
  for cc in clang++ g++; do command -v "$cc" >/dev/null && compilers+=("$cc"); done
fi
if [ ${#compilers[@]} -eq 0 ]; then echo "no C++ compiler found" >&2; exit 1; fi

flags=(-std=c++20 -fsyntax-only -Wall -Wextra -Wpedantic -Werror -I "$dir" -x c++ -)
rc=0
all=""
for h in "$dir"/*.hpp; do
  name=${h#"$dir"/}
  all+="#include \"$name\""$'\n'
  for cc in "${compilers[@]}"; do
    if printf '#include "%s"\n' "$name" | "$cc" "${flags[@]}"; then
      echo "ok   $cc $name"
    else
      echo "FAIL $cc $name"; rc=1
    fi
  done
done
for cc in "${compilers[@]}"; do
  if printf '%s' "$all" | "$cc" "${flags[@]}"; then
    echo "ok   $cc (all headers in one unit)"
  else
    echo "FAIL $cc (all headers in one unit)"; rc=1
  fi
done
exit $rc
