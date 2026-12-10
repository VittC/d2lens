#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
python3 tools/generate_i18n.py --check
binary=$(mktemp /tmp/d2lens-test.XXXXXX)
trap 'rm -f "$binary"' EXIT
for extra in '' '-DBCU_DISABLE_LOCAL_KEYGEN'; do
  "${CXX:-g++}" -std=c++11 -Wall -Wextra -Werror -pedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer -g $extra \
    -Itest/host/diag -Itest/host test/host/diag_bcu_test.cpp -o "$binary"
  ASAN_OPTIONS=detect_leaks=0 "$binary"
done
"${CXX:-g++}" -std=c++11 -Wall -Wextra -Werror -pedantic \
  -fsanitize=address,undefined -fno-omit-frame-pointer -g \
  -Itest/host/diag -Itest/host test/host/bcu_close_test.cpp -o "$binary"
ASAN_OPTIONS=detect_leaks=0 "$binary"
node test/host/web_bcu_test.js
for language in 0 1 2 3 4; do
  "${CXX:-g++}" -std=c++11 -Wall -Wextra -Werror -pedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer -g \
    -DTD5_LOG_LANGUAGE="$language" test/host/i18n_test.cpp -o "$binary"
  ASAN_OPTIONS=detect_leaks=0 "$binary"
done
