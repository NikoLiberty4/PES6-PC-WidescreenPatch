#!/bin/zsh
# Builds d3d8.dll here: d3d8to9 v1.17.0 with direct_shaders.patch, which hands the game's shaders on as they are. The original
# rebuilds them as text, and the shader assembler of Wine rejects that: players were drawn as flat shapes.
set -e
HERE=${0:A:h}; T=$(mktemp -d); trap 'rm -rf $T' EXIT
curl -fsSL https://github.com/crosire/d3d8to9/archive/refs/tags/v1.17.0.tar.gz | tar -xz -C $T
cd $T/d3d8to9-1.17.0; patch -s -p0 < $HERE/direct_shaders.patch
i686-w64-mingw32-g++ -std=c++17 -O2 -DNDEBUG -DD3D8TO9NOLOG -DUNICODE -D_UNICODE -shared -static -s -Wno-delete-non-virtual-dtor -Wno-unknown-pragmas \
  -mincoming-stack-boundary=2 -Wl,--enable-stdcall-fixup -o ${1:-$HERE/d3d8.dll} source/d3d8to9.cpp source/d3d8to9_*.cpp source/d3d8types.cpp \
  source/interface_query.cpp res/d3d8.def -ld3d9 -lgdi32 -luser32 -luuid
