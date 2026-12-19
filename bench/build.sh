#!/bin/bash
# build the in-memory benchmark against the locally built Scripal library (cmake-build/libscripal.so)
# needs: g++, libpcre2-dev, libboost-regex-dev, Poco headers (as for building Scripal)
set -euo pipefail
benchDir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
rootDir="$(dirname "$benchDir")"

if [ ! -f "$rootDir/cmake-build/libscripal.so" ]; then
  echo "build Scripal first: cmake --build $rootDir/cmake-build --target so_scripal" >&2
  exit 1
fi

# -lpcre2-8 before -lscripal: libscripal.so exports Poco's bundled PCRE2 (built without JIT),
# the system PCRE2 must win the symbol lookup
g++ -O2 -std=c++17 -o "$benchDir/bench" "$benchDir/bench.cpp" \
  -I"$rootDir/inc" -Wl,--no-as-needed -lpcre2-8 -lboost_regex \
  -L"$rootDir/cmake-build" -lscripal -Wl,-rpath,"$rootDir/cmake-build"
echo "built $benchDir/bench"
