#!/bin/zsh
# Make the release ZIPs from build into release/<version> (NikoLiberty4 2026-12-28: the pictures apart from the patch, and six variants):
#   PES6-PC-WidescreenPatch_<version>_Standalone_{Windows,Mac,Linux}.zip   d3d8.dll + core
#   PES6-PC-WidescreenPatch_<version>_Kitserver_{Windows,Mac,Linux}.zip    widescreen6.dll + core, in the folder kitserver
# All are unpacked into the game folder. The patch's DLLs are the same on every system; the Mac ZIPs also have a faster Direct3D
# (third_party). The HDAssets ZIP is made by tools/release.sh of the repository PES6-PC-WidescreenPatch-HDAssets.
# Build first (src/ws6/build.sh). The version comes from src/ws6/version.h. Nothing is uploaded.
set -e
HERE=${0:A:h}
BUILD=$HERE/../build
OUT=$HERE/../release
TP=$HERE/../third_party
V=$(sed -n 's/^#define WS6_PATCH_VERSION "\(.*\)".*/\1/p' $HERE/../src/ws6/version.h)
[[ -n $V && -f $BUILD/widescreen6_core.dll && -f $BUILD/d3d8.dll && -f $BUILD/widescreen6.dll ]] || { echo "build first: src/ws6/build.sh"; exit 1; }
OUT+=/$V; mkdir -p $OUT; T=$(mktemp -d); trap 'rm -rf $T' EXIT

pack() {    # variant, system
    local n=$1_$2 d=$T/$1_$2 z=$OUT/PES6-PC-WidescreenPatch_${V}_$1_$2.zip p sub conv remove i=2 check again=
    if [[ $1 = Standalone ]]; then p=$d sub='the game folder, beside PES6.exe' conv=d3d8_dxvk.dll remove='d3d8.dll and widescreen6_core.dll'
    else p=$d/kitserver sub='the kitserver folder' conv=d3d8.dll remove='widescreen6.dll and widescreen6_core.dll in the kitserver folder'; fi
    if [[ $1 = Kitserver ]]; then check='Check the two lines in kload.cfg, and that Kitserver itself works.'; again=' kload.cfg stays as it is.'
    else check='Check that d3d8.dll lies beside PES6.exe'; [[ $2 = Windows ]] && check+='. Another mod may use a d3d8.dll of its own: only one can be there.' || check+=', and the DLL setting of step 2.'; fi
    mkdir -p $p; cp $BUILD/widescreen6_core.dll $p
    [[ $1 = Standalone ]] && cp $BUILD/d3d8.dll $p || cp $BUILD/widescreen6.dll $p
    if [[ $2 = Mac ]]; then     # beside our own d3d8.dll the converter has the name the loader looks for
        mkdir $d/widescreen6_licences; cp $TP/d3d8to9/d3d8.dll $d/$conv; cp $TP/dxvk-mac/d3d9.dll $d/
        cp $TP/d3d8to9/LICENSE.md $d/widescreen6_licences/d3d8to9.txt; cp $TP/dxvk-mac/LICENSE $d/widescreen6_licences/dxvk.txt
        remove+="; beside PES6.exe also $conv and d3d9.dll"
    fi
    {
        print -r -- "Widescreen Patch $V for PES 6 (PC)"
        print -r -- "$1 version for ${${2/Linux/Linux and Steam Deck (Proton)}/Mac/Mac (Wine)}"
        print -r -- "
Installation
------------"
        [[ $1 = Kitserver ]] && print -r -- "You need Kitserver 6, already installed in the game folder.$([[ $2 = Windows ]] || print -r -- " Its setup.exe has to be run once through ${${2/Linux/Proton}/Mac/Wine}, in the
same prefix or bottle as the game.")
"
        print -r -- "1. Unpack this ZIP into the game folder, where PES6.exe is.$([[ $1 = Kitserver ]] && print -r -- ' The files for Kitserver go into its folder kitserver.')"
        [[ $1 = Kitserver ]] && print -r -- "$((i++)). Open kload.cfg in the kitserver folder and add the patch as the last module: raise DLL.num by one and add a line with the next
   number. For example, with 15 modules (DLL.0 to DLL.14) so far:
     DLL.num = 16
     DLL.15 = \"kitserver\\widescreen6.dll\""
        case $2 in
        Mac) print -r -- "$((i++)). Tell Wine to use the DLLs in the game folder instead of its own: d3d8 and d3d9 = native, then builtin. Your app may have a list
   of DLL overrides; winecfg has one too (Libraries). As an environment variable:
     WINEDLLOVERRIDES=\"d3d8=n,b;d3d9=n,b\"
   $([[ $1 = Standalone ]] && echo 'Without this step the patch does not load.' || echo 'Without this step the game is very slow.')" ;;
        Linux) if [[ $1 = Standalone ]]; then print -r -- "$((i++)). Tell Proton to use the d3d8.dll of the patch. In Steam, enter this as the launch options of the game:
     WINEDLLOVERRIDES=\"d3d8=n,b\" PROTON_DXVK_D3D8=1 %command%
   Other launchers have a field for environment variables: enter the first two parts there.
   Without the first part the patch does not load. The second part makes the game faster; Proton-GE does that by itself."
            else print -r -- "$((i++)). In Steam, enter this as the launch options of the game:
     PROTON_DXVK_D3D8=1 %command%
   Other launchers have a field for environment variables: enter the first part there. It makes the game faster; Proton-GE does
   that by itself. No DLL override is needed: Kitserver loads the patch."; fi ;;
        esac
        print -r -- "
First start
-----------
You do not need settings.exe: start the game and open Options > Graphics Settings. If that page is there, the patch works.
Choose your resolution and Window Mode (windowed, borderless or full screen) there.
An Xbox controller works right away. For other controllers and to change the keyboard keys, use settings.exe as before.

Where to find things
--------------------
Options > Graphics Settings             resolution, window mode, quality, VSync, brightness and colours, Skip Intro
Pause menu > Camera Type                zoom and height of each camera
Pause menu > Screen Settings            size of the match display (Gameplay UI Scale), radar, gauges, names; the second page has
                                        Presentation Style and the picture settings
widescreen6.ini                         all settings, each with an explanation. It appears beside widescreen6_core.dll at the
                                        first start. Close the game before you edit it

High resolution assets (optional)
---------------------------------
Sharper menus, the custom font and the Modern Presentation Style need the HDAssets ZIP too.
Unpack it into $sub, so that widescreen6_assets lies beside widescreen6_core.dll. Without it the game keeps its original look.
They work with the game in English and Spanish. The HDIntro ZIP (the intro video in HD) goes into the same place, after HDAssets."
        [[ $2 = Windows ]] || print -r -- "
Sound
-----
Under Wine and Proton the patch replaces the sound effects engine of the game by itself. No winetricks are needed for it."
        print -r -- "
No new game content
-------------------
This patch does not change team names, player names, emblems, kits, balls, boots, stadiums or other 3D models: you see the ones in
your copy of the game. For current teams or other content you need additional mods.

Compatibility
-------------
It is not guaranteed that this patch works together with other PES 6 patches or mods. Keep a copy of your game folder.

If something goes wrong
-----------------------
- No Graphics Settings page, and no widescreen6.ini: the patch was not loaded.
  $check
- widescreen6.ini is there, but the picture is not wide: your PES6.exe is probably a different version, or was changed by another
  patch. Try it with an unmodified copy of the game.
- The game closes or looks wrong: try it without other mods first. To go back to the default settings, close the game and delete
  widescreen6.ini.
- Report a problem: https://github.com/NikoLiberty4/PES6-PC-WidescreenPatch/issues
  Please give your system, your version of the game, your other mods and a screenshot.

Update to a new version
-----------------------
Close the game and unpack the new ZIP over the old files. Your settings are kept.$again

Remove the patch
----------------
Delete $remove.
Then widescreen6.ini and widescreen6_assets, if they are there.$([[ $1 = Kitserver ]] && print -r -- '
First take its line out of kload.cfg and lower DLL.num by one.')"
        [[ $2 = Mac ]] && print -r -- "
Files by others
---------------
They replace the Direct3D 8 of Wine, which is very slow on a Mac. Their licences are in the folder widescreen6_licences.
- $conv: d3d8to9 1.17.0 by Patrick Mours, changed for this patch: shaders are handed on as they are.
  https://github.com/crosire/d3d8to9
- d3d9.dll: DXVK 1.10.4-async by Philip Rebohle and Joshua Ashton, Mac build of the Sikarugir project, changed: the \"Wine builtin
  DLL\" mark in the file header is blanked. https://github.com/doitsujin/dxvk and https://github.com/Sikarugir-App"
        true
    } > $d/README-widescreen6.txt
    cp $HERE/../LICENSE $d/LICENSE-widescreen6.txt      # MIT: the notice goes with every copy
    [[ $2 = Windows ]] && perl -pi -e 's/\r?\n/\r\n/' $d/README-widescreen6.txt $d/LICENSE-widescreen6.txt     # for Notepad
    rm -f $z; (cd $d && zip -qrXD $z . -x '.*' '*/.*'); echo "${z:t}: $(du -h $z | cut -f1 | tr -d ' ')"
}
for v in Standalone Kitserver; do for s in Windows Mac Linux; do pack $v $s; done; done
