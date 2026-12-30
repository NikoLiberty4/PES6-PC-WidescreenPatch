#!/bin/zsh
# Build into build/:
#   widescreen6_core.dll      the core (all features); with [Debug] LiveReload = 1 the loaders reload it whenever the file changes
#   d3d8.dll         standalone loader (next to PES6.exe)
#   widescreen6.dll  kitserver 6 module loader (kitserver\, listed in kload.cfg)
# The loaders look for widescreen6_core.dll in their own folder.
# SSE2 maths (2026-12-24): x87 is emulated in software by Rosetta and slow under FEX / Prism: a menu row change took
# 200 ms. The game keeps its stack only 4-byte aligned: -mincoming-stack-boundary=2 lets every function align its own.
set -e
cd ${0:A:h}
OUT=../../build; mkdir -p $OUT
CC=(i686-w64-mingw32-gcc -O2 -msse2 -mfpmath=sse -mincoming-stack-boundary=2 -Wall -Wno-unused-function -Wno-format-truncation -shared -s -static-libgcc)
# PES 6's own match pictures go into the core (mo_bin in ws6.c), if the file is there (tools/extract_match.py makes it from your copy of the game)
mo=(); [[ -f match_orig.bin ]] || { mo=(-DNO_MATCH_ORIG); echo "NOTE: no match_orig.bin; a mod's scoreboard is kept, without Classic and Modern"; }
$CC[@] $mo[@] -o $OUT/widescreen6_core.dll ws6.c -lgdi32 -lshell32 -lwinmm -lole32
# the pictures are not built: they are the folder widescreen6_assets of the repository PES6-PC-WidescreenPatch-HDAssets, beside PES6-PC-WidescreenPatch. Only compare the names
ASSETS=${WS6_ASSETS:-../../../PES6-PC-WidescreenPatch-HDAssets}/widescreen6_assets
if [[ -d $ASSETS ]]; then
    want=(${(f)"$(sed -n 's/^ASSET([^"]*"\([^"]*\)".*/\1/p' assets.h)"}); have=($ASSETS/*.(png|jpg|ttf)(N:t))
    miss=(${want:|have}); more=(${have:|want})
    (( ${#miss} )) && echo "NOTE: in assets.h, not in $ASSETS (the game keeps its own look there): $miss"
    (( ${#more} )) && echo "NOTE: in $ASSETS, not in assets.h (never read): $more"
else echo "NOTE: no $ASSETS: nothing to compare assets.h with; the patch works without it"; fi
$CC[@] -o $OUT/d3d8.dll loader.c dmx.c d3d8.def -Wl,--enable-stdcall-fixup -lwinmm
$CC[@] -DKS_MODULE -o $OUT/widescreen6.dll loader.c dmx.c -lwinmm
shasum $OUT/widescreen6_core.dll $OUT/d3d8.dll $OUT/widescreen6.dll
