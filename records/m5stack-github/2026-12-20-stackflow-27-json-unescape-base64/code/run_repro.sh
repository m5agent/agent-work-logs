#!/usr/bin/env bash
set -euo pipefail
cd /tmp/stackflow-check
D=/tmp/stackflow-check/ext_components/StackFlow/stackflow
g++ -std=gnu++17 -g -fsanitize=address -include cstdint -include cstring -include cerrno -include stdexcept \
  -I"$D" -I/opt/homebrew/include t.cpp "$D/StackFlowUtil.cpp" -L/opt/homebrew/lib -lzmq -lpthread -o t
ASAN_OPTIONS=detect_leaks=0 ./t; echo "exit=$?"
