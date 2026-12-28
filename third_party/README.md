# Files by others

For the Mac ZIPs: they replace the slow Direct3D 8 of Wine on a Mac. The game draws with Direct3D 8, `d3d8to9` turns that into Direct3D 9, and DXVK turns Direct3D 9 into Vulkan.

| File | What it is | Changes | Licence |
|---|---|---|---|
| `d3d8to9/d3d8.dll` | [d3d8to9](https://github.com/crosire/d3d8to9) 1.17.0 by Patrick Mours | `direct_shaders.patch`; build it with `build.sh` | BSD 2-clause, `LICENSE.md` |
| `dxvk-mac/d3d9.dll` | [DXVK](https://github.com/doitsujin/dxvk) 1.10.4-async by Philip Rebohle and Joshua Ashton, as built for Macs by the [Sikarugir](https://github.com/Sikarugir-App) project | The "Wine builtin DLL" mark in the file header is blanked, so that Wine loads it from the game folder | zlib, `LICENSE` |

Linux does not need them: Proton comes with a newer DXVK of its own.
