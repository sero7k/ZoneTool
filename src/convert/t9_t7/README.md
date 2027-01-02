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
| c141 | `5c54b9c` |
| c143 | `cdab4c6` |
| c146 | `5c6083c` |
| c147 | `70dec9a` |
| c148 | `78d2a12` without `2f5c634` and `fab36d6` |
| c149 | `fee2acf` |
| c150 | `25df539` |
| c151 | `29dda58` |
| c152 | `e38be29` |
| c153 | `42f7b9b` |
| c154 | `caf1068` |
| c155 | `3735619` |
| c156 | `fa62596` |
| c157 | `1792ab2` |
| c158 | `42c4408` |
| c159 | `7b23302` |
| c161 | `1cd3d6f` |

c139 was made again from a new clone in an empty work folder. It has the same 26108 assets as the first build and the same streamed data, and it plays in the game.

## Convert and install the map

Start in an empty work folder. `<cw>` is the Cold War folder, `<bo3>` is the Black Ops 3 folder.

```powershell
zonetool.exe -game t9 -path <cw> dumpzone mp_village_rm --target t7 -target_path <bo3> -display_name Standoff -max_image_size 2048 -reference_map mp_western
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
| `loadingimage.png` | The picture of the loading screen |

If a stock BO3 map has the same layout, add `-reference_map <zone>` to the dump command. The converter reads the map entities of that zone from your own BO3 files. It finds the shift between the two maps from the objectives. Then it fills only what Cold War lacks: Safeguard, the Uplink goals and the places of the winners. The camera for the winners' picture comes from the same zone, without the option from `mp_sector`. If the objectives do not fit, the option changes nothing. For Standoff, use `-reference_map mp_western`.

Build the map zone before the language zone. The language zone goes into the map folder only if that folder exists.

The first dump is slow, because it compresses all pictures. A second dump in the same work folder uses the cache. Use `-threads 4` to keep the PC usable.

## Play

Start BOIII. Select Multiplayer, Custom Games, Change Map, Custom Maps, Standoff.

## T9 reader

A T9 zone holds only the top level of the smallest stream part of a picture. The lower levels are zero. `fill_empty_levels` in `src/games/t9/assets/image.cpp` makes them from the last filled level. This changes the output of each T9 converter, also `t9_iw8`. Dump a `t9_iw8` map again to get the levels.

## Moving parts

- Scene props play the animations of their scenes. A scene that waits for a trigger or a script shows its first shot. Animations keep their root motion and their loop sounds.
- Props and vehicles that break use BO3 destructibles.
- Express has its train: path, gates, kills with a killcam, sounds, effects and rumble. The map script starts it.
- The objects that a Cold War map script moves or removes in a game mode, for example the table of Drive-In, are in `assets/map_rules.cpp`.
- The sea of Hijacked draws with its own shader. The waves are loops of the Cold War cascades.

## Game modes

- Entities of modes that BO3 does not have (`script_gameobjectname` with 12v12, 10v10, control, onslaught and so on) are left out.
- Demolition uses the bomb sites of Search and Destroy when the map has none of its own.
- Capture the Flag uses the Domination flags A and C when the map has no flags.
- A mode without start points takes those of Team Deathmatch or Search and Destroy.
- The log has one line for each mode: `mode "dom" is complete`, or the reason why the mode cannot start.

## Not converted

- Weapons, equipment, player movement, HUD and menus.
- The Cold War music, announcer and voice lines.
- Safeguard spawns. Cold War has no data for them.
- User edges of the navmesh. The map entities hold the climbs and jumps as negotiation nodes.
- Trails, vector fields and sound elements of effects, and effects that an effect emits or attaches.
- Moving cloud shadows. The sun loses the mean of the cloud picture.
- Characters in scenes. They stay in their rest pose.
- Streamed animations, animations of more than 255 bones, and looping animations with root motion.
- In lens flares: the size curve of the second axis, and the exact places of random parts.

## Values that are matched, not proven

The converter reads all other values from the map data. Only `assets/map_rules.cpp` and `assets/train.cpp` hold names and places of one map. They come from the Cold War map scripts.

These values match Cold War pictures of Standoff. `-look <name>=<value>,...` changes them for a different map.

| Value | Option |
|---|---|
| Sky picture, 1 of its T9 scale: the T9 sky shader has no other factor | `sky_picture` |
| Sun color, 1 1 1: the light of the map, turned from BT.2020 to BT.709 | `sun_red`, `sun_green`, `sun_blue` |
| Sun and lamps, 1.3. The mean ratio of the two diffuse shaders over all views at roughness 0.75. It is 1.1 at 0.5 and 1.5 at 1 | `direct_light` |
| Haze round the sun, 1 of the light that the sun gives to the air. The converter measures the lit share of the air | `sun_haze` |
| Density of the ground mist and horizon mist, 0.3 | `mist` |
| Brightness of the same mist, 0.85 | `mist_light` |
| Light through leaves, 0.6 | `leaf_light` |
| Sun shadow on surfaces in grazing sun: T9 moves the lit point along the normal, BO3 by the same length along the ray. The rest is in the shadow tree, 2 units for all distances. Off for T8 | `wall_shadow_offset`, `get_grazing_offset` in `assets/sun.cpp` |
| Leaves stand 2 units farther from the sun in the sun shadow | `leaf_shadow_offset` |
| Highest light of flames and sparks, 1200. The flames of the tower are as weak as in T9 | `effect_glow` |
| Highest glow of effects that follow the exposure, 2048 as 99 % of the stock sprites. T9 has flashes of 65536 | `effect_flash` |
| Glow of muzzle flashes in units of the exposed white, 6.5 as the stock ones (256 x 0.16 x 0.16) | `effect_muzzle` |
| Brightness of lens flares, 0.1 | `lens_flare` |
| Sea shader, 1: the law of the Cold War sea, 0: the water shader of BO3 | `native_sea` |

These rules are relative to the data of the map. Check their result on a new map.

| Rule | Place |
|---|---|
| Light grids, 1.066. T9 multiplies them by the mean of its diffuse law, BO3 does not. Mean over all views at roughness 0.75, as the sun | `build_probe_volumes` in `assets/sun.cpp` |
| Light grids where probes overlap: the override probes alone if their weights reach 1, else the mean of all | `average_overlaps` in `assets/sun.cpp` |
| Distance fade of lamps: start and range of T9 as the size on the screen that BO3 fades by. Equal at the middle and at the end of the fade | `set_distance_fade` in `assets/comworld.cpp` |
| Bloom: strength, curve and tint of the T9 bloom record on light over 1.5, the bright pass of T9. BO3 has no threshold; an input exponent of 2.5 with a knee at 10 and an input black come nearest. The pass acts on each channel, T9 takes the luma | `set_bright_bloom` in `assets/image.cpp` |
| Screen signal: the output table of the last T9 pass, output table 4 of the map, else the page of output table 5 that volume category 5 names, else a stock picture of `core_bootstrap`. Output tables 0 to 3 (one for each light state, behind the stock picture) are not applied | `make_output_table` in `assets/image.cpp` |
| Air before the sky picture: fog records of the T9 light state | `add_sky_air` in `assets/sun.cpp` |
| Sun on surfaces: color and intensity of the map through the stock air table `$pbrsky_transmittance_sun`, as in the light pass of T9. The air of the map counts for the fog and the sky only. Without the table: the air of the map | `get_surface_sun_light` in `assets/sun.cpp` |
| Exposure of the map and of the local probes | `set_exposure_probes` in `assets/sun.cpp` |
| Exposure bias: the mean of the exposure curve over the light that the baked views meter. BO3 has one bias for each map. The light at the eye takes what the curve there differs from the mean, for the share of the picture too, 1 stop at most | `get_mean_compensation`, `curve_share` in `assets/sun.cpp` |
| Light at the eye: the stored light grids that the T9 meter reads, with their cells and overrides. Where no grid counts, the light of the cubes | `assets/eye_light.hpp`, `read_stored_light` in `assets/sun.cpp` |
| Exposure bias of 0.54 EV: T9 meters the mean of 3x2 blocks, BO3 the log of each pixel. Measured on four views of three maps, 0.39 to 0.80 | `picture_meter` in `look.hpp` |
| Weight of the baked light in the exposure: the weight of the map, 0.5 at most in BO3 | `share` in `set_exposure_probes` in `assets/sun.cpp` |
| Leaf brightness without wind, 1 + the scatter colour | `treeCanopyScatterColor` in `assets/material.cpp` |
| Largest lamp shade without a shadow, 72 units | `is_nearer_than_shadow` in `assets/gfxworld.cpp` |
| Shadow softness of area lamps, from the emitter and the range, 8 texels at most | `get_shadow_softness` in `assets/comworld.cpp` |
| Smallest lamp radius with a shadow, 64 units | `has_shadow` in `assets/comworld.cpp` |
| Cable ends and sag | `find_cables` in `assets/mapents.cpp`, `add_cables` in `assets/gfxworld.cpp` |
