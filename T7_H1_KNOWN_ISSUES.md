# BO3 (T7) to MWR (H1): open issues

Remove a row when its fix is seen in the game. "Reported" rows come from the 25 to 27 December handover and were not measured again.

| Issue | Where | State |
|---|---|---|
| Capture the Flag and Kill Confirmed have no result | Shoot House | Not tested: the 27 Dec run was closed from outside before these modes started. Six other modes passed |
| Smoke up to 13.6 times too bright | Evac | Fixed in code, not seen in the game |
| The garage lamp is green and has a hard beam edge | Nuk3town | Reported |
| Lounge lights of the orange house | Nuk3town | Fixed in code, no picture |
| Dark band on wrapped boxes, ball lamp brightness | Chinatown | Needs BO3 pictures |
| Two brushes have no closed hull | Chinatown | Reported |
| The edge check of cone images compares wrongly, some lamps get a round cone | All maps | Reported |
| Model pool: Splash peaked at 4288 of 4352 | Splash | Measure again |
| Crash "TOO MANY ANIMATED BONES" | Evac, older build | Needs two clean 600 s matches |
| No usable frame rate numbers | All maps | Open |
| A tower wall stands in the sun, BO3 shades it by a cloud: models near the camera miss the cloud shade | Citadel (`mp_ruins`), perhaps others | Cause found, fix in work |
| The glowing red lines of a tower are missing in one view, a draw limit of MWR is suspected | Citadel (`mp_ruins`) | Open |
| The game sometimes stays in the main menu after a start | Client | Cause unknown |
| The thin water trickle of the fountain is missing | Empire (`mp_rome`) | Open |
| Maps built before 31 December need a rebuild for the reflection fades and the water | All maps but `mp_rome`, `mp_skyjacked`, `mp_ruins` | Open |
| Maps built before round 5 need a rebuild | apartments, ethiopia, metro, nuketown_x, redwood_ice, sector, waterpark, mountain | Open |

## Limits of MWR

| What is different | Where | Reason |
|---|---|---|
| The map does not convert | City | 88540 world surfaces, MWR allows 65535. Its robots are driven, MWR has no such vehicle |
| Hanging props sway in a simpler way | Ruins moss, flags, vines | All skeletons of one picture share 262128 bytes (1.15 0x343200). Props without room for bones sway in the vertex shader with waves fitted to the BO3 animation. The log gives the share of the motion for each prop |
| A prop of blocks shows small steps of light between its blocks | Rome pillars | MWR gives each prop one set of ambient colors. BO3 lights each pixel |
| Lamps that share a prop with a blocked lamp give it no highlight | Ruins walls | A prop has one visibility for all its lamps. A lamp that does not fit is baked |
| Hanging meat and chair tops do not swing when they are hit | Kung Fu, Conduit | BO3 hangs them on a physics joint. The MWR hinge only takes a prop whose pose is a turn around its axis |
| No ripples in the water below a waterfall | Banzai | MWR has no ripple simulation. The waves of BO3 are less than one unit high |
| Areas that do not count for Hardpoint count | Shrine, Banzai | The mode script of MWR has no such areas |
| A layer inside a liquid does not drift | Miniature | MWR has no scrolling layer below a surface |
| No glitter on some snow | Rise, `lit_decal_sparkle_add` | Not converted yet. BO3 stores the glitter for its own light pass. The snow itself is there |
| One place of blowing sand is hidden below a roof | Cryogen | BO3 leaves the roof test out for that place. The converter decides by the material |

## Not a converter fault

- A scope lens can look white in the crypt of `mp_ruins`. The BO3 cubes there hold the bright sky above the open roof, and the MWR gun shader mirrors it without the limit of BO3.
- Shoot House places `fx_fol_leaves_vine_dead_fall_lng_line_100`. The BO3 map zone holds only `fx_fol_leaves_vine_dead_fall_lng_line`, so the converter has nothing to convert for that one place.

## Parts that stay from MWR

The converter takes the BO3 data for these parts, but the MWR engine needs its own outer part.

| Part | From BO3 | From MWR | Reason |
|---|---|---|---|
| Sprite effects | Textures, colors, blend, animation, pixel shader math | Technique list and vertex program | The MWR particle code fills its own vertex layout |
| Invisible shadow casters | Mesh, flags | Techset `wc_shadowcaster` | The pass writes depth only. The MWR world vertex layout decides the shader |
| Broken glass | Pane, textures, break effects, sounds | Physics preset `glass_chunk` | `GlassDef` of BO3 has no physics preset |
| Scope reticles | Reticle image, color, size | Techset `m_reflexsight_hss` | The MWR scope pass has its own constants |

A glass pane without a BO3 effect breaks with a stock MWR effect. A null effect crashes the game (0x1402F9EE0). The log names each case.
