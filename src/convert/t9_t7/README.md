# Cold War (T9) maps to Black Ops 3 (T7)

This guide tells you how to make a converted map again from the game files. The repository holds no game files and no built zones. The tested map is `mp_village_rm` (Standoff).

## What you must have

- Black Ops Cold War, the Battle.net install with its CASC `Data/` folder.
- Black Ops 3 with its stock zones in `zone/`. The converter reads stock materials, techsets, scripts and the zone template from `core_*`, `mp_common`, `mp_nuketown_x`, `mp_aerospace`, `mp_sector` and other map zones.
- BOIII, to load the map as a custom map.
- Visual Studio 2022 with "Desktop development with C++", and Git.
- About 40 GB of free disk space for the dump and the built map.

## Build ZoneTool

```powershell
git clone --recurse-submodules -b t9-t7 https://github.com/sero7k/zonetool.git
cd zonetool
.\generate.bat --games=t7,t9
$msbuild = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.Component.MSBuild -find MSBuild\**\Bin\MSBuild.exe
& $msbuild build\x64-zt.sln -p:Configuration=Release -p:Platform=x64 -m -v:minimal -nologo
```

The result is `build\bin\x64\Release\zonetool.exe`. Keep `umbra-tomegen.exe` next to it. The converter runs it.

To make a tested version of Standoff, check out its commit first, then run `git submodule update --init --recursive`.

| Build | Commit |
|---|---|
| c139 | `542a66e` |
| c140 | `8152bfe` |

## Convert and install the map

Start in an empty work folder. `<cw>` is the Cold War folder, `<bo3>` is the Black Ops 3 folder.

```powershell
zonetool.exe -game t9 -path <cw> dumpzone mp_village_rm --target t7 -target_path <bo3> -display_name Standoff
cd dump\mp_village_rm
zonetool.exe -game t7 -path <bo3> buildzone mp_village_rm -use_usermaps
zonetool.exe -game t7 -path <bo3> buildzone en_mp_village_rm -use_usermaps
```

`buildzone` writes the map to `<bo3>\usermaps\mp_village_rm\zone`:

| File | Content |
|---|---|
| `mp_village_rm.ff`, `mp_village_rm.xpak` | The map and its streamed data |
| `en_mp_village_rm.ff` | The language zone |
| `snd\all\mp_village_rm.all.sabl`, `.sabs` | The map sounds |
| `workshop.json`, `previewimage.png` | The name and the picture in the map list |

Build the map zone before the language zone. The language zone goes into the map folder only if that folder exists.

The first dump is slow, because it compresses all pictures. A second dump in the same work folder uses the cache. Use `-threads 4` to keep the PC usable.

## Play

Start BOIII. Select Multiplayer, Custom Games, Change Map, Custom Maps, Standoff.

## Not converted

- Doors and vehicles that break, and breakable props. They are static models.
- Scene animations. The props stand still.
- Bot jumps, mantles and drops. Bots walk only.
- The Cold War music and announcer.
- Safeguard spawns. Cold War has no data for them.

## Values that are measured on Standoff

The converter reads all other values from the map data. These values match Cold War pictures of Standoff and are not proven. Check them before you convert a different map.

| Value | Place |
|---|---|
| Turn of the sky picture, 74 degrees | `sky_yaw_offset` in `assets/sun.cpp` |
| Range of the sky picture | `compress_sky_range` in `assets/sun.cpp` |
| Sky brightness, 0.7 | `sky_match` in `assets/gfxworld.cpp` |
| Exposure of the map and of the local probes | `set_exposure_probes` in `assets/sun.cpp` |
| Haze round the sun, 0.35 | atmosphere bank in `assets/sun.cpp` |
| Leaf brightness, 1.6 | `treeCanopyScatterColor` in `assets/material.cpp` |
| Cable ends and sag | `find_cables` in `assets/mapents.cpp`, `add_cables` in `assets/gfxworld.cpp` |
