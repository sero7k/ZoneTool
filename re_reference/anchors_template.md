# <GAME> <BUILD> anchors

Addresses of the <GAME> <BUILD> executable. Say if they are RVAs (image base 0) or full addresses, and give the image base. Say which `re_reference/<game>/<build>/` dump has the same build.

Give each row a proof level from `AGENTS.md`. Code that depends on a `hint` row goes into the "Re-verify" list of the task file.

## Stream

| Address | Function | Facts | Proof |
|---|---|---|---|
| | Load_Stream | | |
| | push stream | | |
| | pop stream | | |
| | push preload | | |
| | pop preload | | |

## Zone load

| Address | Function | Facts | Proof |
|---|---|---|---|
| | header check | | |
| | asset loop | Return address that crash triage looks for | |
| | `Load_XAsset` switch (active) | | |

## Loaders

| Address | Loader | Facts | Proof |
|---|---|---|---|

## Header

| Offset | Field |
|---|---|
