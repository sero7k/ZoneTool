# x64 ZoneTool

x64-zt is a standalone fastfile unlinker and linker for x64 Call of Duty titles. x64-zt can link, unlink, and convert assets between games with accurate conversions for the source & target engines in mind.

> [!WARNING]
> `main` currently contains the old x64-zt code. `develop` has been overhauled and is pending a major release. to try the new x64-zt, you can check out [Pre-build releases](https://github.com/auroramod/x64-zt/releases) (which can be unstable and/or prone to errors)

## Asset conversion

x64-zt can take a map, weapon or other asset from one Call of Duty and convert it to work in another. Each arrow below is a conversion that you can do:

![x64-zt conversion graph](.github/assets/conversion.svg)

**No arrow between two games?** Go through the games in between to achieve it *(green line conversion with star is best)*. For example, to get an IW7 map into IW9:

1. Convert the map from IW7 to IW8, and build it.
2. Convert that new IW8 map to IW9, and build it again.

**What does the star mean?** Shaders are the small programs that tell a game how to draw a surface. A star means that x64-zt converts the original shaders, so the result looks as close to the original game as possible. Without a star, it usually uses the closest shaders that the new game already has. More games will get a star over time.

### Compatibility

What each route converts. The dot shows how far the route is, as in the graph.

![x64-zt compatibility by route and asset](.github/assets/compatibility.svg)

The Black Ops III routes:

- **T7 → H1** converts directly, without a step through IW7. Skyjacked, Empire (`mp_rome`) and `mp_shrine` run on the present build with every prop in place and match BO3 in the game. Citadel (`mp_ruins`) runs too, with two visible faults left. Effects and weapons are still in work, `T7_H1_KNOWN_ISSUES.md` lists the open points. New fixes land on [`t7-h1-ruins`](https://github.com/sero7k/ZoneTool/tree/t7-h1-ruins) first.
- **T9 → T7** is partial, on [`t9-t7-green`](https://github.com/sero7k/ZoneTool/tree/t9-t7-green). WMD, Checkmate, Miami Strike and Zoo run on one build with every prop, and a full match with bots ends on each of them. The light does not match Cold War yet.
- **H1 → T7** is new and partial, on [`h1-t7`](https://github.com/sero7k/ZoneTool/tree/h1-t7), with native shader conversion. Shipment runs and looks close to MW Remastered. Crash converts, but has not been started in the game yet.
- **T8 → T7** and **IW8 → H1** are at the start.

The [x64-zt documentation](https://docs.auroramod.dev/x64-zt#game-conversion-support) has more information about asset conversion.

## Quick start

A **zone** (or fastfile) is a `.ff` file that holds game assets, such as a map. Put `zonetool.exe` in your game folder, next to the game exe, and open a terminal there.

**1. Dump a zone** to get its files:

```bash
zonetool.exe dumpzone mp_shipment
```

**2. Copy the files** to where x64-zt builds from. `my_zone` can be any name:

| Copy | To |
|---|---|
| Everything in `dump/mp_shipment/` | `zonetool/my_zone/` |
| `dump/mp_shipment/mp_shipment.csv` (the asset list) | `zone_source/my_zone.csv` |

**3. Make your changes**, then build:

```bash
zonetool.exe buildzone my_zone
```

Your new zone is `zone/my_zone.ff`.

**To convert to another game**, add `--target` when you dump. Then do steps 2 and 3 in the folder of that game:

```bash
zonetool.exe dumpzone mp_shipment --target s2
```

> [!CAUTION]
> `buildzone` replaces a zone that has the same name. Use a new name, or back up the original first.

## Building

You can use `generate.bat`, which uses Visual Studio 2022/2026 and Windows to do so. You can supply specific games through the generate file to include games you're not actively working on:

```bash
generate.bat --games=h1,iw7
```

| Option | Effect |
|---|---|
| `--games=<list>` | Games to build: `all` (default), or a list such as `h1,s2,iw7` |
| `--no-convert` | Skips the converter projects |
| `--copy-to=<folder>` | Copies `zonetool.exe` and `umbra-tomegen.exe` to this folder after each build |

Then open `build/x64-zt.sln`, or build Release x64 with MSBuild. The result is `build/bin/x64/Release/zonetool.exe`. A converter builds only when its source and target games are both selected.

## Guides

- [x64-zt documentation](https://docs.auroramod.dev/x64-zt)
- [Zonetool Extra](https://docs.auroramod.dev/zonetool-extra)
- [Map porting IW3/4/5 → H1](https://docs.auroramod.dev/map-porting-iw5)
- [Map porting S1 ↔ H1 ↔ H2](https://docs.auroramod.dev/map-porting-s1)
- [Weapon porting H1 → S2](https://docs.auroramod.dev/h1-to-s2-weapon)
- [Weapon porting IW7 → IW8](https://docs.auroramod.dev/iw7-to-iw8-weapon)

If you get stuck, feel free to ask the community in the [Aurora Discord server](http://auroramod.dev/discord).
