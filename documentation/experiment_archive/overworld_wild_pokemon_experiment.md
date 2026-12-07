# Visible Wild Pokemon In The Overworld

Research and development log for the experimental visible-wild-Pokemon system.
This document deliberately separates confirmed behavior, static conclusions,
and hypotheses that still require a ROM build or real-hardware test.

## Goal

Load wild Pokemon into routes and dungeons from the map's existing encounter
table. The objects must appear in the field, move, and disappear after a finite
time. The experiment has since reached visible shiny forms, contact battles,
and the first data-driven species behavior diagnostic. Later milestones may add
richer behavior, special encounter methods, and a data-editing tool.

## Validation State

- Milestone 1 implementation: successful in the current melonDS test cycle.
- Milestone 2 visible Surf implementation: successful in the current melonDS
  test cycle; Magikarp appeared in inland water and Tentacool in the sea.
- Milestone 3 contact battle, first implementation: failed in melonDS because
  scheduling script 2074 synchronously from the injected input hook froze the
  overworld even when the script contained only `end`.
- Milestone 3 contact battle, deferred implementation: complete in source;
  failed in melonDS with the same full-overworld freeze.
- Milestone 3 diagnostic build with Portable PC script 2010: failed with the
  same full-overworld freeze before the PC interface appeared.
- Milestone 3 diagnostic stage A: successful; the contacted object disappears,
  the player can enter its tile, and the overworld continues normally without a
  `SysTask` or script.
- Milestone 3 diagnostic stage B: restores only the deferred `SysTask`, which
  terminates before flags or scripts; failed because the Pokemon disappeared
  and the overworld then froze.
- Milestone 3 diagnostic stage C: removes the failed `SysTask` and performs the
  pending-contact wait inside the normal per-frame update; failed only when the
  player moved into the vacated tile, while remaining still reached the timeout
  and allowed a later Pokemon to spawn.
- Milestone 3 diagnostic stage D: removes
  `MapObject_IsSingleMovementActive()` from the equal-coordinate path; partial
  success, with the freeze eliminated but occasional missed contact while the
  Pokemon is moving.
- Milestone 3 diagnostic stage E: checks the attempted player tile against both
  previous and current Pokemon coordinates; failed intermittently because the
  player could still collide with a solid Pokemon without registering contact.
- Milestone 3 diagnostic stage F: uses the field engine's `PushCheck` and
  `PushSite` collision result instead of Pokemon-coordinate heuristics; failed
  because no visible Pokemon contact was recognized.
- Milestone 3 diagnostic stage G: restores previous/current coordinate checks
  and tests the player's current tile before its directional adjacent tile;
  contact normally worked until a traditional grass encounter returned to the
  field and produced an unmanaged second Pokemon.
- Milestone 3 stage H: successful in melonDS. The reconciling registry is
  currently capped at one slot but structured for multiple simultaneous
  Pokemon. Contact removal remained reliable with and without speedup, before
  and after traditional wild battles, while walking, running, and cycling.
- Milestone 3 stage I-A: successful in melonDS. After the player reaches the
  contacted Pokemon's tile and its single-step movement flag clears, the field
  schedules previously unused common-script slot 27 (script ID 2027). With the
  diagnostic script containing only `end`, contact removal and the overworld
  continued normally without starting a battle.
- Milestone 3 stage I-B: failed in melonDS. Adding the real battle body to the
  proven script-2027 handoff froze the overworld as soon as the visible Pokemon
  disappeared, before any battle transition appeared.
- Milestone 3 stage I-B diagnostic D1: successful in melonDS. Dynamic
  variables, form forwarding, `WildBattleSp`, and loss handling were all
  disabled; script 2027 performed only `lockall`, `releaseall`, and `end`.
  The lower screen visibly entered its locked state for one frame, then the
  Pokemon disappeared and normal overworld control resumed.
- Milestone 3 stage I-B diagnostic D2: successful in melonDS. The C handoff
  wrote no battle variables or form; script 2027 added only
  `WildBattleSp SPECIES_RATTATA, 5, 0` between the validated lock and release
  commands. The level-5 Rattata battle started and both capture and defeating
  the Pokemon returned successfully. The transition began while the final
  player-step animation was still visually completing, and the partner remained
  one tile farther behind than its normal following position.
- Milestone 3 stage I-B diagnostic D2.5: partial success in melonDS. The
  eight-frame wait lets the current player animation and partner movement finish,
  but it exposed that the actual step into the wild Pokemon's tile had already
  been cancelled by collision. The pending battle can therefore remain armed
  until the player later enters that coordinate, even after taking a long detour.
- Milestone 3 stage I-B diagnostic D2.6: successful in melonDS. Contact
  detection and object removal run from the earlier request-preparation hook.
  The Pokemon remains visible when the player merely enters an adjacent tile,
  disappears only when the player pushes toward it, and the player then enters
  the vacated target normally before the literal battle begins.
- Milestone 3 stage I-B diagnostic D3A: failed in melonDS after contact removal.
  DeSmuME continued far enough to create a missingno-style opponent, showing
  that script 2027 was reached with invalid species/level data. The build itself
  reported no error.
- Milestone 3 stage I-B diagnostic D3A.1: failed identically to D3A: freeze in
  melonDS and missingno-style opponent in DeSmuME. Changing only the writer API
  did not make the values visible to script 2027.
- Milestone 3 stage I-B diagnostic D3A.2: successful in melonDS. Creating script
  context 2027 first and only then writing `0x8000/0x8001` with
  `SetScriptVar()` starts a battle against the visible Pokemon's actual species
  and table-derived level. Contact, capture, victory, and field return work.
- Milestone 3 stage I-B diagnostic D3B: partial success in melonDS. The forced
  roll produces shiny battles about 50% of the time, proving the stored bit and
  script handoff work, but every overworld object still uses its normal palette.
  Vanilla source review traced this to an object-ID allowlist in the follower
  renderer rather than to the roll or map-object parameter.
- Milestone 3 stage I-B diagnostic D3B.1: failed in melonDS. The hook is present
  in the built overlay and targets the newly linked validator, but visible shiny
  Pokemon still use normal overworld palettes while their battles remain shiny.
  This rules out a missing hook and points to runtime graphics-creation timing.
- Milestone 3 stage I-B diagnostic D3B.2: failed in melonDS. Redrawing the map
  object after its complete visible-wild identity is assigned still produces
  only normal overworld palettes, while the corresponding battles remain shiny.
  GDB later showed that the locally named `MapObject_GfxDraw()` never re-entered
  palette selection, so this was not a valid test of creation order.
- Milestone 3 stage I-B diagnostic D3B.3: failed in melonDS. Using vanilla's
  complete `ChangeMapObjSprite()` rebind still leaves every visible spawn on its
  normal palette, while the same stored identity continues to create shiny
  battles. The focused trace then proved that rebind timing and state are
  correct, but exposed a second vanilla ID allowlist inside the loader itself.
- Milestone 3 stage I-B diagnostic D3B.4: successful in melonDS. Shiny managed
  spawns now use their shiny overworld palette and start shiny battles, while
  normal spawns remain normal. A newly created shiny object is visible with its
  normal palette for one frame before `ChangeMapObjSprite()` completes the
  deliberate post-identity rebind; this is a known cosmetic artifact.
- Milestone 4 diagnostic D4: successful in melonDS. Three staggered Pokemon can
  coexist, move, despawn, enter battles independently, survive battle return as
  valid remaining objects, and be cleaned up by map reset without observed
  problems.
- Milestone 4 diagnostic D5: successful in melonDS. Deliberate defeat performs
  the normal blackout and returns the player to the Pokemon Center through the
  restored `LostBattle`, `releaseall`, `end` recovery branch.
- Milestone 4 diagnostic D6: failed in melonDS. Shiny overworld palettes still
  appear correctly, but no `SEQ_SE_DP_KIRAN` sound is audible when `PlaySE()` is
  called directly during object creation/rebind. GDB proved that the call is
  reached with argument `0x851`; replacing it with the known field sound 1500
  at that same call site is also silent, while a normal selection click remains
  audible after stopping at the same `PlaySE()` breakpoint. D6.1 therefore
  queued the shiny sound on its runtime slot and played it from the following
  field update, but KIRAN remained silent. A second GDB substitution at the
  delayed call site made sound 1500 audible, proving the timing is now valid and
  KIRAN alone is absent from the field sound heap. D6.2 explicitly loaded KIRAN
  before playback, but runtime validation remained silent. GDB then proved that
  `GF_Snd_LoadSeq(2129)` returns zero. SDAT metadata identifies its dependency
  on `BANK_SE_BATTLE`, which is not resident in the field sound group. D6.3 uses
  field-bank `SEQ_SE_PL_KIRAKIRA` and loads only its sequence. Its first runtime
  test froze the ARM9 because the newly exposed wrapper declaration omitted the
  required ARM/Thumb `LONG_CALL` interworking attribute. D6.3.1 corrects both
  declaration and definition. Runtime validation in melonDS succeeded: the
  field-compatible sparkle cue is clearly audible once when a shiny overworld
  Pokemon appears, without freezing the field engine.
- Milestone 4 diagnostic D7: successful in melonDS. Each shiny slot triggers
  vanilla overlay-1 `seed_kira` exactly once from the proven delayed cue path,
  together with the existing sound; normal spawns remain unaffected and the
  overworld continues without freezes.
- Milestone 4 diagnostic D8: successful in melonDS. The visible-wild identity,
  custom-palette opt-in, and shiny bit are passed to the vanilla parameterized
  map-object constructor before its first graphics setup. Shiny Pokemon now use
  their shiny palette from their first visible frame, with no normal-palette
  flash and no post-creation `ChangeMapObjSprite()` rebind.
- Static source review and melonDS validation of the active diagnostic goal:
  successful through D8.
- Milestone 4 diagnostic D9A: successful in melonDS. Route 2 north and south
  use a walking encounter rate of zero. Grass now produces only visible OW
  encounters, while the southern water terrain retains both random and visible
  OW encounters through its unchanged Surf rate.
- Milestone 4 diagnostic D9B: successful in the reported runtime test. Spawn
  density, timing, lifetime, movement ranges, and land/water preference now
  come from a separate per-map configuration table. Route 2's conspicuous
  two-object diagnostic profile respected its cap, timing, movement, and
  terrain-selection rules; all other maps retain the previously validated
  defaults.
- Milestone 4 diagnostic D10-A: failed partially in melonDS. Caterpie correctly
  remained stationary, validating the species movement override, but command
  103 displayed a double exclamation rather than the question mark implied by
  its decomp label. Pidgey was not present because the tested Route 2 south
  encounter table contains Weedle instead.
- Milestone 4 diagnostic D10-A.1: failed partially in melonDS. Caterpie showed
  the expected `!!` and Weedle showed `!`, but both stopped walking permanently
  after their icon ended. Both moved before the notification, unlisted species
  continued moving, and a map reload reset the behavior. This isolates the
  failure to an unreleased per-object held movement rather than species data,
  random walking, or global field state.
- Milestone 4 diagnostic D10-A.2: successful in melonDS. Caterpie remained
  stationary, Weedle resumed its normal movement after `!`, and no regression
  was reported. Each slot now tracks an active notification, waits for the same
  completion predicate used by vanilla's movement manager, and calls vanilla's
  held-state cleanup before returning the object to its normal movement type.
- Milestone 4 diagnostic D10-B.1: successful in melonDS. Caterpie displayed the
  follower heart reaction and Weedle retained its single `!`; no problem was
  reported in the tested path. The registry owns at most one reaction, queues
  additional requests while vanilla's module is busy, and defers contact or
  timed removal of the active effect's owner until completion.
- Milestone 4 diagnostic D10-B.2: focused runtime test succeeded in melonDS.
  Route 2 produced only Caterpie in the tested path, and successive spawns
  followed the complete deterministic reaction loop `0..13 -> 0` exactly as
  designed. The five generic face reactions are not named yet.
- Milestone 4 cleanup D10-B.3: focused runtime test succeeded in melonDS.
  Route 2's real species, radio, swarm, and Surf data are restored, while its
  intentional zero grass walk rate remains. Automatic gallery cycling is gone;
  Michele reported that the system works as before, with no regression in the
  tested path.
- Milestone 5 D11-A: successful in Michele's focused melonDS runtime gate.
  A fresh configurable `R` press targets only the managed Pokemon immediately
  in front of an idle player. The deferred field handoff marks that battle as
  an ambush; after the player's lead enters, a one-shot battle subscript prints
  `A surprise attack!` and raises Attack, Defense, Speed, Sp. Atk, and Sp. Def
  by one stage. Ordinary push contact still uses the original path and carries
  no ambush flag.
- Milestone 5 D11-A.1: successful in Michele's focused melonDS runtime gate,
  with an ergonomic caveat. Repeated `R` presses worked in many approaches, but
  some still required a minimum of timing precision. The buffer and one-shot
  consumption are functional; 18 frames are not yet considered the final UX
  value, especially for running or emulator speedup.
- Milestone 5 D11-A.2: successful in Michele's focused melonDS runtime gate.
  The dedicated animated `R` prompt appears at the actionable position without
  freezing, completes normally, and reappears after the player moves away and
  returns. The temporary deterministic Caterpie profile has been removed.
- ROM build: run by Michele; Codex did not invoke `make`.
- Emulator test: successful for spawn, movement, despawn, caves, and valid map
  transitions.
- Real Nintendo DS test: pending and required before calling the milestone
  hardware-validated.

First melonDS result:

- route spawns, random movement, despawn, cooldown, and species variety work;
- map cleanup works on ordinary route transitions;
- no visible performance loss at melonDS 60/60;
- no Pokemon appeared in the tested cave;
- one cave exit appeared to produce a white-screen freeze before the route
  music;
- outdoor route to cave and outdoor route to outdoor route worked.

Follow-up melonDS result after replacing the terrain check with the vanilla
walking-encounter predicate:

- Pokemon spawn, move, and despawn correctly on cave encounter tiles;
- route to cave, route to route, and cave to route transitions through valid
  warps work;
- the reported cave-exit freeze was reproduced whether the Pokemon was visible
  or already despawned, but was then traced to that exit targeting a nonexistent
  warp;
- a second, correctly configured exit from the same cave worked normally;
- the transition freeze is therefore not an implementation defect in the
  visible-wild-Pokemon system.

## Milestone 1 Scope

The first hardware gate intentionally supports only one visible land Pokemon at
a time:

- read `EncounterData` for the current map;
- require a non-zero walking encounter rate;
- use the game's weighted 12-slot land roll;
- select morning, day, or night species using the RTC helper;
- decode encounter forms stored as `species | (form << 11)`;
- find a nearby encounter-capable tile that is not surfable water;
- create one field object with the existing Pokemon overworld tag;
- use movement behavior `3`, DSPRE's "Walking around in all directions";
- constrain wandering to a two-tile X/Y range;
- remove the object after 600 field updates;
- wait before trying to spawn another object.

Not included in Milestone 1: battle on contact, level/PID persistence, shiny
state, gender sprite selection, surfing encounters, multiple simultaneous
objects, map-specific density, species behavior, spawn/despawn effects, audio,
save persistence, and a configuration tool.

## Milestone 2 Scope: Visible Surf Encounters

The second gate extends the same single-object lifecycle to the map's normal
Surf table:

- require a non-zero Surf encounter rate;
- use the vanilla five-slot Surf roll with 60/30/5/4/1 weights;
- decode species and form from the selected Surf slot;
- accept only metatiles recognized by the vanilla
  `MetatileBehavior_IsSurfableWater()` predicate;
- use random movement with a one-tile X/Y range;
- require the complete 3x3 movement area around the spawn point to be surfable
  water, preventing the object from wandering onto shore;
- when a map has both land and Surf encounters, choose the first habitat using
  their encounter rates as relative weights and fall back to the other habitat
  if no valid tile is found nearby;
- retain the Milestone 1 timers, one-object cap, safe removal, and map-change
  reset.

Fishing, water-edge-only spawning, battle interaction, level persistence, water
effects, wake animations, and species-specific swimming behavior remain outside
this milestone.

The 3x3 rule is confirmed to exclude some smaller water sections that should
still be eligible for visible encounters. It remains a deliberate safety limit,
not a data-table limitation. A later adaptive movement controller can reduce the
range, keep a Pokemon stationary, or validate each attempted step independently.

## Milestone 3 Scope: Battle On Contact

The third gate turns the visible object into the source of a normal wild battle:

- store the selected species, form, and level for the lifetime of the object;
- use the fixed land level or roll inclusively between the selected Surf slot's
  minimum and maximum levels;
- detect an attempted entry when the player holds a direction toward the
  adjacent object;
- remember the object's tile and remove the runtime object, allowing the normal
  movement code to move the player onto that now-free tile;
- do not consume the D-pad request and do not start a script synchronously from
  the injected input hook;
- advance the pending-contact state from the already stable per-frame field
  update, without creating a `SysTask`;
- wait until the player occupies the remembered tile and test
  `MAPOBJECTFLAG_SINGLE_MOVEMENT` directly, avoiding the unsafe external
  `MapObject_IsSingleMovementActive()` declaration used by an earlier build;
- first validate script-engine handoff through unused vanilla-range common
  script ID `2027`, whose Stage I-A body is only `end`;
- after the successful diagnostic, create script context 2027 first, write
  species and level to special variables `0x8000` and `0x8001`, and run the
  normal `WildBattleSp` sequence in that same script slot;
- in diagnostic D3B, also write the spawn's shiny bit to `0x8002` and branch to
  the literal shiny or normal form of `WildBattleSp`;
- start the normal respawn cooldown after handing off to the script;
- cancel the pending handoff on a map change or after a 120-frame timeout if
  the player never reaches the remembered tile.

Through D3A.2 this milestone preserved only species, form, and level. D3B adds a
shared shiny identity bit, but still does not preserve PID, gender, nature,
ability, IVs, or held item. The 50% roll is intentionally a diagnostic for
validating palette/battle agreement, not the intended final shiny rate.
Alternate-form forwarding and player-defeat handling remain isolated from this
test gate.

## Research Log

### 1. Existing Project Data Flow

The merged project already provides both halves needed by the experiment:

- `data/Encounters.c` and `include/encounter.h` define the encounter tables;
- `src/field/overworld_table.c` maps Pokemon tags to the already generated
  follower overworld graphics.

This means the experiment does not need a second species list or duplicate
sprite archive. The encounter table remains the source of truth.

### 2. Runtime Object Creation

`CreateSpecialFieldObject` is the project's name for the vanilla
`MapObject_Create` routine at `0x0205E294`. Inspection of the current
pokeheartgold decompilation confirmed that it creates an object from coordinates,
direction, sprite tag, movement behavior, and map ID.

The created object is changed to:

- object ID `0xF0`, outside ordinary map-event IDs used by this prototype;
- script ID `0xFFFF`, so pressing A does not launch a placeholder script;
- X/Y range `2`, so random walking remains local.

Source reference:
https://github.com/pret/pokeheartgold/blob/master/src/map_object.c

### 3. Safe Removal

The already exposed `DeleteMapObject` points to vanilla `MapObject_Delete` at
`0x0205E400`. That routine also sets the object's event flag. A runtime-only wild
object has event flag `0`, so using it would mutate unrelated persistent flag
state.

The prototype therefore exposes `MapObject_Remove` at `0x0205E3CC`. This tears
down the object and its task without setting an event flag. The address was
checked against both the current pokeheartgold source ordering and the function
boundary in `base/arm9.bin`.

### 4. Per-Frame Hook

The field overlay already hooks the request-processing loop for the Portable PC.
`OverworldWildPokemon_Update()` is called from that existing C path, avoiding a
second invasive branch patch in overlay 1.

The hook entry is installed through nested `#ifdef` blocks when either
`IMPLEMENT_PORTABLE_PC` or `IMPLEMENT_OVERWORLD_WILD_POKEMON` is enabled, so the
visible-wild experiment is not logically dependent on the Portable PC feature.

### 5. Encounter Selection

`WildEncounters_ReadFromNarc()` already accepts a map ID and resolves the correct
encounter record. The prototype reuses
`EncounterSlot_WildMonSlotRoll_Land()` rather than inventing equal weights. This
preserves the game's 20/20/10/10/10/10/5/5/4/4/1/1 slot distribution.

Morning/day/night selection uses `GF_RTC_GetTimeOfDayWildParam()`. Encoded form
bits are passed to `get_mon_ow_tag()`, so an explicitly form-encoded encounter can
use the matching existing overworld asset.

### 6. Spawn Tile Selection

The prototype scans a fixed ring of positions around the player. After the first
emulator failure, a candidate is accepted only when:

- coordinates are non-negative;
- it remains inside the player's current known-valid 32x32 map block;
- `MetatileBehavior_CanGenerateEncounters()` accepts its behavior;
- `MetatileBehavior_IsSurfableWater()` rejects it from the land habitat;
- no active map object already occupies the tile.

The encounter-capable predicate is at ARM9 `0x0205B994`. Its function boundary
and bit-test against the vanilla metatile table were verified in `base/arm9.bin`
and against the current pokeheartgold decompilation:
https://github.com/pret/pokeheartgold/blob/master/src/metatile_behavior.c

The fixed ring avoids heap allocation, floating point, pathfinding, and a full
map scan in the per-frame path. Actual spawn work happens only when a timer
expires.

### 7. Surf Encounter Selection And Water Classification

`EncounterSlot_WildMonSlotRoll_Surfing()` already implements the game's
60/30/5/4/1 distribution for the five `surfSlots` in `EncounterData`. The
prototype calls it directly instead of treating the slots as equally likely.

Water classification uses `MetatileBehavior_IsSurfableWater()` at ARM9
`0x0205B778`. The address was checked against the function boundary in
`base/arm9.bin` and the current pokeheartgold decompilation. The function tests
the surfable-water flag in the vanilla metatile behavior table:
https://github.com/pret/pokeheartgold/blob/master/src/metatile_behavior.c

The spawn search still examines only the fixed ring around the player. A water
candidate additionally needs a complete 3x3 surfable area within the same
known-valid 32x32 map block. This trades some spawn availability in narrow water
channels for a strict guarantee that the existing random-walk range cannot reach
a bank.

### 8. Contact Detection And Battle Handoff

The player cannot enter a tile while the visible Pokemon object still occupies
it. Adjacency plus the held direction is therefore only the detection point for
an attempted entry, not the actual battle trigger. The corrected prototype
records the Pokemon coordinates, removes the object, and returns without
clearing the directional request. Normal field movement can then put the player
on the same tile formerly occupied by the Pokemon.

The first implementation called `EventSet_Script()` immediately inside the
injected field-input hook. melonDS showed that this stalls the overworld task:
music continues, the emulator does not crash, but field input and motion stop.
Replacing the body of script 2074 with only `end` did not change the result. A
separate L-button diagnostic that launched the same script without touching a
Pokemon object froze in the same way. The runtime object, collision test,
`WildBattleSp`, and script body are therefore not required to reproduce the
failure.

The revised handoff creates a main-queue `SysTask` instead. It waits until the
player coordinates equal the remembered Pokemon coordinates and
`MapObject_IsSingleMovementActive()` reports that the step has completed. Only
then does it schedule common script 2074, outside the injected input callback.
The task self-destructs before the script starts. It is also destroyed on a map
change, and a 120-frame timeout prevents a pending contact from surviving if
the attempted movement never completes.

The deferred build failed as well. At contact the BGM continued, while player
input, the visible Pokemon, and every other overworld element stopped moving.
The result was the same whether the player stepped toward the Pokemon or the
Pokemon's random movement brought it toward the player. This proves that moving
the script request out of the injected callback did not resolve the stall.

The next diagnostic build kept the same contact, removal, movement-completion,
and `SysTask` path but replaced script 2074 with common script 2010. It also set
the Portable PC transient flag `0x51F`, matching the project's already working
NULL-object Portable PC invocation and preventing NPC-PC animations. It failed
with the same freeze while the player attempted the contact step; the Portable
PC interface never appeared. Because the script may not have been reached, this
result does not by itself implicate script 2010 or `lockall`.

Diagnostic stage A stopped immediately after `MapObject_Remove()`: it cleared
the stored encounter identity, started the ordinary respawn cooldown, and did
not create a `SysTask`, set a flag, or call `EventSet_Script()`. It succeeded in
melonDS. The Pokemon disappeared, the player could enter the vacated tile, and
the overworld continued normally. Contact detection, runtime-object removal,
and their invocation point are therefore cleared by this test.

Diagnostic stage B restores `CreateSysTask()` and the existing wait for equal
player/target coordinates plus completed player movement. When that condition
is reached, the task clears the pending state, starts the respawn cooldown,
destroys itself, and returns before setting any flag or calling any script. A
later visible Pokemon spawn after the cooldown is the observable proof that the
task completed rather than remaining pending until its timeout.

Stage B failed: the Pokemon disappeared successfully, then the overworld froze
before another Pokemon could spawn. Because this build returned before every
flag and script operation, the new `SysTask` path itself introduced the failure.
It must not be used for this feature.

Diagnostic stage C deletes the extra task entirely. `battlePending`, the target
coordinates, and the 120-frame timeout remain in the static feature state, but
they are advanced by the already stable `OverworldWildPokemon_Update()` call.
After the player reaches the vacated tile and finishes moving, the same update
clears the pending state and starts the respawn cooldown without launching a
script. This tests the required timing condition without adding another DS task
queue participant.

Stage C produced a decisive partial result. After contact the Pokemon
disappeared. If the player remained still, the 120-frame timeout completed and a
later Pokemon spawned normally. If the player moved into the vacated tile, the
overworld froze. Because C short-circuit evaluation calls
`MapObject_IsSingleMovementActive()` only after both coordinates match, this is
the first operation unique to the failing branch. No other tracked source in
this checkout calls that binding, so its behavior is not independently
validated here.

Diagnostic stage D removes only that call. Equal player/target coordinates now
complete the pending contact immediately, without trying to distinguish the
start and end of the step animation. No script is launched yet. If this passes,
the movement-active helper must remain excluded until its address, ABI, and
semantics can be verified independently.

Stage D eliminated the freeze and normally allowed the player to enter the
vacated tile and a later Pokemon to spawn. It was only a partial success:
occasionally pushing against a walking Pokemon did not register contact, leaving
the Pokemon visible and solid. `LocalMapObject` stores both `xPrev/yPrev` and
`xCurr/yCurr`; during a movement step, collision and the visible interpolation
can still involve the previous tile after the current coordinates have advanced
to the destination. Checking only `MapObject_GetCurrentX/Y()` therefore leaves
an intermittent gap.

Diagnostic stage E derives the exact adjacent tile attempted by the held D-pad
direction and compares it with both coordinate pairs. If either pair matches,
that attempted tile is stored as the contact target before the Pokemon is
removed. This preserves the successful no-task/no-movement-helper architecture
while covering a Pokemon that is between tiles.

Stage E still missed some collisions. In those cases the player visibly pushed
against the solid Pokemon, but neither previous/current coordinate comparison
caused removal. Stage F tested the hypothesis that the request fields
`PushCheck` and `PushSite` represented the vanilla collision result and blocking
object ID at this hook point. The runtime result below disproved that
interpretation for this use.

Diagnostic stage F passes `PushCheck` and `PushSite` from
`CheckOverworldRequestFlags()` into the visible-wild update. Contact is accepted
only when `PushCheck` is set and `(u8)PushSite` equals the runtime Pokemon object
ID `0xF0`. The held direction is then used solely to record the adjacent tile
the player attempted to enter. No `SysTask`, movement-active helper, or script
is involved in this gate.

Stage F recognized zero contacts: every visible Pokemon remained solid. These
fields therefore do not identify generic runtime-object collision in the state
observed by this hook and must not be used for this feature.

Diagnostic stage G restores the stage-E coordinate test, but first checks
whether the player's current tile already equals either the previous or current
Pokemon tile while a D-pad direction is held. This covers the timing window in
which the player coordinate has already advanced to the blocked tile. Only when
there is no such overlap does it test `player + held direction`. The actual
matched tile is retained as the pending contact target.

Extended testing identified the actual boundary behind the intermittent solid
Pokemon. Before any traditional random encounter, only one visible wild object
existed and repeated contact tests worked with and without emulator speedup.
After fleeing a grass encounter, a second visible Pokemon could appear; from
that point collision became inconsistent. One object was tracked by the single
static pointer and the other was an unmanaged object restored by the field
engine.

Vanilla serializes every active `LocalMapObject` around field/battle lifecycle
transitions, including runtime-created visible wild objects. ID, type, script,
parameters, ranges, and coordinates are restored into newly allocated object
slots. A raw pointer in overlay state is therefore not a persistent identity.
If that state is reset or points at the pre-battle slot, the restored object can
become an orphan while the spawn timer creates another one. Contact code then
recognizes only the newly tracked object.

Stage H replaces that ownership model with a fixed registry. The current gate
uses one active slot, but IDs are allocated from a reserved base and all contact,
lifetime, and spawn paths iterate the registry. Each object stores:

- species in parameter 0;
- packed form and level in parameter 1;
- shiny identity as a boolean in parameter 2.

Managed objects are identified by a documented reserved ID range plus script ID
`0xFFFF`. Parameter 2 is no longer available for future movement/behavior
configuration; D3B uses the follower graphics convention in which it selects
the normal `tsure_poke0.pal` or shiny `tsure_poke1.pal` overworld palette.

At every update the registry is reconciled against the real map-object pool.
Restored marked objects are adopted and their encounter identity is rebuilt
from the serialized parameters. A second object claiming the same slot is
removed as a duplicate. Map changes remove marked runtime objects and reset the
registry, while a same-map return from battle preserves and adopts them. Raising
the cap later will allocate distinct IDs and slots without returning to a
single-pointer design.

Stage H passed extended melonDS testing. Exactly one visible Pokemon appeared at
a time and contact removal remained reliable with and without emulator speedup,
with traditional random battles both enabled and exercised, and while walking,
running, or cycling. This confirms the orphan/restoration diagnosis for the
previous intermittent solid-object failures.

Traditional random encounters remain enabled in Stage H. Final encounter policy
must be independent from object ownership:

- coexistence mode keeps vanilla encounter rates and visible Pokemon together;
- replacement mode disables traditional encounters but explicitly enables
  visible-table loading even when the vanilla rate is zero.

The current implementation still uses nonzero walk/Surf rates to decide whether
a visible table is available. Merely setting those rates to zero now would also
disable visible spawning, so replacement mode requires a separate configuration
flag or per-map data field rather than an implicit rate check.

The failed script-2074 prototype used `WildBattleSp`, the existing flee-enabled
wild-battle path. After Stage I-A validated routing through script 2027, Stage
I-B moved the same battle command into that vanilla-range slot so it can inherit
the engine's normal task, overlay, audio, transition, capture, loss, and field
restoration lifecycle.

`WildBattleSp` accepts species and level but no explicit form. hg-engine already
has a global `space_for_setmondata` bridge in wild-party creation, but this
experiment does not write it yet: alternate forms remain a separate diagnostic
gate rather than being mixed into the shiny test.

Exported vanilla DSPRE scripts showed that `WildBattleSp` is followed by
`CheckBattleIsLost` and a `LostBattle` branch. The current narrow diagnostic does
not yet restore that protocol. Capture, victory, and ordinary field return are
validated, but deliberate player defeat remains outside the accepted result.

## DS Resource And Stability Notes

- The state is a small static structure in field overlay 131; there is no heap
  allocation and no large DTCM stack use.
- Only one extra `LocalMapObject` is active in this milestone. Creation can still
  return `NULL` if the map object's fixed pool is full; this is handled as a
  failed spawn and retried later.
- Sprite graphics reuse the existing field/follower NARC and tag table. No new
  VRAM bank or sprite archive is introduced.
- Random-walking objects consume the game's global RNG, as ordinary wandering
  NPCs already do. This may affect Gen IV RNG manipulation and must be treated as
  a gameplay consequence, not a performance bug.
- Emulator success is insufficient for final validation. Object-pool pressure,
  field transitions, timing, and long-session stability must be checked on real
  hardware.
- Surf support adds at most nine metatile checks for each water candidate and
  runs only when the spawn timer expires, not on every field update.

## Failed Or Rejected Paths

### Reusing `CreateFollowingSpriteFieldObject`

Rejected. The follower helper assigns the reserved partner object ID, movement
`0x30`, KEEP flags, follower parameters, and follower-specific callbacks. It is
designed for the single party follower and is unsafe as a pool for independent
wild objects.

### Using `DeleteMapObject`

Rejected. It sets the object's event flag before removal. Runtime wild objects
must be removed without touching save flags.

### Duplicating Encounter Tables

Rejected. A separate visible-encounter table would immediately drift from
`data/Encounters.c`. Species behavior and density should eventually be separate
configuration layers, but species availability must continue to come from the
normal encounter data.

### Spawning On Arbitrary Nearby Coordinates

Rejected. Object creation itself does not prove a tile is suitable. The first
prototype limits candidates to known encounter-terrain permissions and checks
object occupancy.

The initial implementation still checked only for negative coordinates. That was
insufficient near exits and map edges: `GetMetatileBehaviorAt()` could receive a
candidate outside the loaded map matrix. The corrected MVP refuses candidates
outside the player's current 32x32 map block. The current pokeheartgold source
also documents a bounds-check bug in the coordinate-to-matrix path, so callers
must not use arbitrary unchecked coordinates:
https://github.com/pret/pokeheartgold/blob/master/src/unk_02054E00.c

### Treating Map Permissions As Metatile Behaviors

Failed in the first emulator build. Values `0x02`, `0x03`, and especially
`0x0A` came from Gen IV map movement-permission documentation, but
`GetMetatileBehaviorAt()` returns the engine's metatile behavior ID. These are
different domains. The hardcoded comparison explained why the tested cave never
found a spawn tile and was replaced by the game's own
encounter-capable predicate at `0x0205B994`.

Later Surf research showed that this flag is not land-exclusive: some surfable
water behaviors carry both the water and encounter flags. The final land check
therefore also requires `!MetatileBehavior_IsSurfableWater()`. Using only the
encounter flag can put a land-table species on water and must not be restored.

### Hardcoding Water Behavior IDs

Rejected for the same reason. Water appearance, movement permissions, and
metatile behavior IDs are different concepts. Surf spawn eligibility must use
the engine's own `MetatileBehavior_IsSurfableWater()` table flag.

### Allowing A Water Spawn Directly Beside Shore

Rejected for this milestone. Movement behavior `3` is generic random walking;
checking only the center tile would not prove every coordinate inside its range
is water. Surf spawns therefore use range `1` and require all nine tiles in that
range to be surfable. Narrow channels may intentionally produce no visible
Pokemon until a future water-specific movement controller exists.

### Scheduling Script 2074 On Contact

Failed in melonDS. Calling `EventSet_Script(fieldSystem, 2074, NULL)` from
`CheckOverworldRequestFlags()` freezes the overworld task while BGM keeps
playing and melonDS itself remains responsive. The failure persists when script
2074 contains only `end`, and it is reproduced by an L-button diagnostic far
from every visible Pokemon. Do not use script 2074 as the next battle route.

Static inspection of the generated `build/a012/2_003` confirmed that its script
table contains entries 0 through 74 and the terminator follows entry 74. The
new common-script index is therefore present in the built archive. That proves
the archive was generated, but it does not prove every runtime resolver accepts
the appended index or that every call path treats it like an original common
script.

### Reusing Unused Vanilla-Range Common Script 2027

Static search found no `callstd`, `EventSet_Script`, or symbolic standard-script
reference to common-script slot 27. Its original body was only `end`, making ID
2027 the narrowest diagnostic route inside the vanilla common-script range.

Stage I-A preserves that no-op body and schedules it only after both conditions
are true:

1. the player coordinates match the tile vacated by the contacted Pokemon;
2. the player's `LocalMapObject.flags` no longer contains
   `MAPOBJECTFLAG_SINGLE_MOVEMENT`.

Reading the flag directly is deliberate. An earlier experiment calling the
locally declared `MapObject_IsSingleMovementActive()` froze during the pending
step. The direct flag test uses data already available in the validated object
layout and introduces no additional engine call.

Stage I-A succeeded. Stage I-B keeps ID 2027 and replaces its body with the
validated settling wait, `lockall`, `WildBattleSp`, `releaseall`, and `end`.
Battle-loss handling remains deliberately absent from the current diagnostic.
Script 2074 and its symbolic constant were removed rather than left as a second
battle entry point.

### Using The Old `WildBattle` Script Command

Rejected. In this engine command 249 is the fixed rocket-trap-style battle and
does not allow ordinary fleeing. `WildBattleSp` command 589 follows the normal
flee-enabled wild-battle setup. D3B selects between two literal command
encodings because its final shiny argument is an immediate byte: normal spawns
use `0`, shiny spawns use `1`.

### Waiting For Equal Coordinates While The Pokemon Object Is Active

Rejected. A live `LocalMapObject` blocks the player before both can occupy the
same tile. The corrected sequence detects attempted entry from adjacency,
removes the blocking object, lets normal movement complete, and only then uses
equal coordinates as the final battle condition.

### Attributing The Cave-Exit Freeze To Runtime Cleanup

False alarm. The first tested cave exit targeted a nonexistent warp. It froze
both while a visible Pokemon was active and after that Pokemon had despawned,
which initially made map cleanup look suspicious. A second valid exit worked,
and the invalid warp was identified as the actual cause.

Do not use this result as evidence for changing object removal, map-change reset,
or the field hook. When investigating future transition failures, first verify
the source warp, destination map, destination warp ID, and destination
coordinates independently of this feature.

### Scanning The Entire Map Every Frame

Rejected for DS performance and complexity. Candidate checks use a small fixed
ring and run only at spawn time.

### Broad Filesystem Search For The ARM Toolchain

Failed during research: a recursive scan from `C:\` timed out. It provided no
useful evidence and should not be repeated. Toolchain validation belongs in the
user-run build environment.

### Using A Full C Expression In `hooks`

Rejected during static review before build. `scripts/make.py` does not invoke a
normal C preprocessor for the hook list: its custom parser supports `#ifdef`,
`#ifndef`, `#else`, and `#endif`, but not `#if defined(A) || defined(B)`. The OR
condition is therefore expressed with nested supported directives. Reintroducing
the full expression would unbalance the parser's conditional stack and break the
build insertion step.

### Local Syntax-Only Compilation

Unavailable in this PowerShell sandbox. WSL is enabled but has no Linux
distribution, and the expected native devkitARM/MSYS2 compiler paths are absent.
No toolchain was installed or downloaded. The implementation therefore advances
to the required user-run full build with static validation only.

### Treating Emulator Framerate As Hardware Proof

Rejected by design. melonDS is useful for correctness triage, but real DS bus,
object-pool, and timing behavior remain the acceptance gate.

## Hardware Test Gate 1

Build `test.nds`, enter a route with grass and a cave floor with normal walking
encounters, and observe:

1. no visible object during the first roughly two seconds;
2. one species drawn from that map's current time-of-day land table appears on a
   nearby encounter tile;
3. it walks randomly within a small area;
4. it disappears after roughly ten seconds;
5. another may appear after the cooldown;
6. menus, warps, doors, map transitions, follower behavior, and normal random
   battles still work;
7. no Guru Meditation, freeze, wrong sprite, persistent event disappearance, or
   steadily worsening performance occurs.

Test at least one crowded map. A full map-object pool should cause a skipped
spawn, not a crash.

### Retest Added After The Apparent Emulator Failure

Before proceeding to hardware, repeat this exact transition matrix in melonDS:

1. wait for at least one visible cave Pokemon, then exit cave to outdoor route;
2. repeat cave to route after the Pokemon has despawned;
3. verify route to cave and route to route still work;
4. confirm the destination route completes its fade and starts its BGM.

Result: passed when using a valid destination warp. Cave Pokemon may be active or
despawned without affecting the transition. The original failing exit was a map
configuration error and is not a regression test for this implementation.

## Emulator Test Gate 2: Visible Surf Encounters

Build `test.nds` and test a map whose encounter entry has both `rateSurf > 0`
and a body of water at least 3x3 near the player:

1. verify that a species from the map's Surf table appears on water;
2. confirm it moves but never enters land, shore, waterfall, or non-surfable
   decorative water tiles;
3. observe multiple spawn cycles and verify the 60/30/5/4/1 slot weighting is
   qualitatively plausible rather than equal;
4. move away from water and confirm land Pokemon can still spawn normally;
5. test a map containing both grass and nearby water and confirm both habitat
   tables can appear over time;
6. test a narrow water channel smaller than the required 3x3 area and confirm it
   skips the water spawn without freezing;
7. transition between route, cave, and water-bearing maps with the object active
   and despawned; cleanup, BGM, input, follower, and normal encounters must remain
   functional;
8. observe FPS and long-session stability, then repeat the accepted behavior on
   real Nintendo DS hardware before release.

Result: passed in melonDS. Magikarp appeared in inland water and Tentacool in the
sea. Spawn, movement, and despawn remained functional. Small water regions below
the required 3x3 movement area were identified as a desired future extension,
not a failure of Surf-table selection.

## Emulator Test Gate 3A: Script 2027 No-Op Handoff

This diagnostic build intentionally cannot start a battle. Build `test.nds`,
wait for a visible land Pokemon, and walk toward its occupied tile:

1. the overworld Pokemon must disappear when entry is attempted;
2. the player must finish entering the exact tile that it occupied;
3. after the step finishes, common script 2027 executes only `end`;
4. field input, NPC and wild-object movement, BGM, menus, and later spawn cycles
   must continue normally;
5. repeat while walking, running, cycling, with and without speedup, and after
   returning from a traditional random battle;
6. no battle transition is expected in this build.

Success proves that the field can hand control to an original-range common
script at the required post-step timing. Failure means the script handoff or
timing still needs isolation; `WildBattleSp` must not be added yet.

Result: passed in melonDS. The Pokemon disappeared, the player completed the
contact step, script 2027 returned, and the overworld continued normally. The
no-battle behavior is also worth preserving as a configurable future contact
policy: it can support collection, chase, timed-catch, or "whack-a-mole" style
minigames without maintaining a separate spawn system.

## Emulator Test Gate 3B: Battle On Contact

Build `test.nds`, wait for a visible land Pokemon, and walk toward its occupied
tile:

1. the overworld object must disappear when entry is attempted;
2. the player must visibly enter the tile that the Pokemon occupied, rather
   than starting the battle while still on the adjacent tile;
3. the battle transition must start after that step finishes, without freezing
   field input or leaving the player walking in place;
4. a normal wild battle must begin with the same species and expected encounter
   level;
5. fleeing, defeating, and catching the Pokemon must each return safely to the
   field without immediately retriggering the encounter;
6. repeat with a Surf-table Pokemon while the player is surfing;
7. test at least one explicitly form-encoded encounter and confirm the battle
   form matches the overworld form;
8. hold the D-pad during battle return and confirm no duplicate battle starts;
9. let a Pokemon despawn without contact and confirm no battle starts;
10. verify ordinary NPC collision, A-button interaction, menus, follower,
   random encounters, warps, BGM, input, and FPS still behave normally.

Result of the first complete Stage I-B build: failed in melonDS. The visible
Pokemon disappeared, then the overworld froze before the player completed the
handoff or any battle transition appeared.

### Diagnostic D1: Field Lock Only

This build deliberately cannot start a battle. Script 2027 contains only
`lockall`, `releaseall`, and `end`, while the C handoff does not write battle
variables or `space_for_setmondata`.

1. touch a visible Pokemon and confirm it disappears;
2. confirm the player completes the step onto its former tile;
3. verify input, BGM, NPC movement, and later visible spawns continue;
4. confirm no battle transition starts.

If D1 freezes, `lockall` is unsafe at this invocation point. If it succeeds,
the next diagnostic can add a literal-species `WildBattleSp` while keeping all
dynamic encounter data disabled.

Result: passed in melonDS. The lower screen briefly showed the disabled state
caused by `lockall`, confirming that the command executed; `releaseall` then
restored normal input and the overworld continued. The complete Stage I-B
freeze is therefore not caused by field locking alone.

### Diagnostic D2: Literal Wild Battle

The C handoff remains identical to D1 and does not write `0x8000`, `0x8001`, or
`space_for_setmondata`. Script 2027 performs:

```text
lockall
WildBattleSp SPECIES_RATTATA, 5, 0
releaseall
end
```

Every contacted overworld Pokemon therefore starts a level-5 Rattata for this
diagnostic. Test only battle start and an ordinary flee/return; player defeat is
outside D2 because the loss branch is deliberately absent. If D2 freezes,
`WildBattleSp` itself is incompatible with this invocation path or timing. If it
succeeds, D3 can restore dynamic species, level, and form while leaving loss
handling disabled.

The first D2 build did not produce a ROM: ARMIPS reported `SPECIES_RATTATA` as
undefined. The constant exists in `asm/include/species.inc`, but unlike
`armips/global.s`, this standalone common-script source did not import that
file. Adding the guarded include fixes the source-level dependency without
replacing the readable species symbol with a magic number.

Runtime result after correcting the include: passed. A level-5 Rattata battle
started, and catching or defeating it returned safely to the field. The test
also exposed a sequencing issue rather than a battle failure: the transition
overlapped the visible end of the player's contact step, while the following
partner had not yet closed the extra tile of distance. Dynamic encounter data
must remain disabled until a small post-step settling gate is validated.

### Diagnostic D2.5: Post-Step Settling Window

D2.5 changes only the script timing:

```text
WaitTime 8, VAR_SPECIAL_RESULT
lockall
WildBattleSp SPECIES_RATTATA, 5, 0
releaseall
end
```

Starting a script context prevents another player input from beginning during
the window, while delaying `lockall` leaves existing field movement free to
finish. The gate succeeds only if the player's step visibly settles, the
partner returns to its normal following position, and the literal Rattata
battle still starts and returns safely.

Result: partial. The player and partner both completed their already active
steps before the battle, so the settling window works as intended. However, the
directional press that removed the adjacent wild object had already been
classified as collision with an NPC. Removing that object in the later request
hook did not retroactively authorize the blocked step. The pending target then
remained `(battleX, battleY)` until any future route happened to cross it, which
incorrectly started the delayed battle.

This result confirms two separate phases:

1. collision/request generation decides that the attempted step is blocked;
2. `CheckOverworldRequestFlags()` later removes the runtime object and observes
   the already prepared request.

Additional fixed waiting cannot solve phase 1. The next implementation must
either remove the wild object before collision/request generation or explicitly
replace the cancelled request with a controlled one-tile movement, then cancel
the pending encounter if that immediate movement cannot complete.

### Diagnostic D2.6: Pre-Collision Removal

D2.6 splits contact handling from the ordinary lifecycle update:

- `SetOverworldRequestFlags()` invokes a small contact pre-pass using the held
  directional input already present in the request structure;
- the pre-pass reconciles the managed-object registry, identifies the adjacent
  wild Pokemon, stores origin and target coordinates, and removes the object;
- request generation can then see the tile without the blocking object and
  perform the player's ordinary walking/running/cycling movement;
- the later `OverworldWildPokemon_Update()` never performs fresh contact
  detection. It only waits for the immediate target step to finish before
  scheduling script 2027;
- if player coordinates leave the stored origin without becoming the target,
  the pending encounter is cleared and cannot fire during a later detour.

The hook list now enables `SetOverworldRequestFlags_hook` when either Portable
PC or visible wild Pokemon are configured, while preserving the hook parser's
supported nested-conditional syntax. D2.6 intentionally keeps the fixed
level-5 Rattata battle and the eight-frame script settling window.

Result: passed in melonDS. Moving onto a tile adjacent to the Pokemon does not
remove it. Pushing toward the occupied tile removes it before collision
resolution, the player enters that exact tile, the partner settles, and the
literal battle starts. The delayed-coordinate battle from D2.5 no longer occurs.

### Diagnostic D3A: Dynamic Species And Level

D3A preserves the complete D2.6 contact path and changes only battle identity:

- C writes the stored encounter species to special variable `0x8000`;
- C writes the stored fixed/rolled encounter level to `0x8001`;
- script 2027 passes those variables to `WildBattleSp` after the existing
  eight-frame settling window;
- `space_for_setmondata` remains untouched, so alternate-form verification is
  deferred to a later form-specific gate;
- `CheckBattleIsLost` remains absent, so intentional player defeat is still
  outside this gate.

The video-worthy success condition is a visible species disappearing only on a
push toward its tile, followed by a battle against that same species at its
table-derived level and a safe capture/victory return.

The first D3A runtime failed in melonDS immediately after disappearance. The
same ROM continued in DeSmuME and entered a battle with an invalid
missingno-style opponent. DeSmuME is not accepted as a correctness target here,
but that symptom is useful evidence that `WildBattleSp` executed with corrupt
arguments rather than failing to dispatch.

Static review identified the API mismatch. This project provides
`SetScriptVar()` specifically as a convenience wrapper with two routes:

- ordinary saved variables below `0x8000` use `SetScriptVarPassSave()`;
- special variables at or above `0x8000` use `GetVarPointer()` and direct
  halfword assignment.

D3A had instead called the lower-level `VarSet()` directly. D3A.1 replaces only
those two calls with `SetScriptVar(0x8000, species)` and
`SetScriptVar(0x8001, level)`. Contact, pre-collision removal, origin guard,
eight-frame settling, script ID, form exclusion, and loss exclusion are
unchanged.

D3A.1 failed with the same melonDS freeze and DeSmuME missingno symptom. This
shows the wrapper alone is insufficient when called before `EventSet_Script()`.
The special `0x8000+` storage is associated with event-script work, so D3A.2
reverses only the ordering: `EventSet_Script(2027)` creates the target context,
then both `SetScriptVar()` calls populate it before the scheduler can execute
the first script command.

Result: passed in melonDS. The contacted Pokemon disappears only when the player
pushes toward it, the player completes the step into the vacated tile, and the
battle uses that Pokemon's real species and table-derived level. Capture and
defeating the Pokemon both return safely to the field. The working order must
not be reversed: scheduling script 2027 before writing its special variables is
part of the validated handoff protocol.

### Diagnostic D3B: Forced 50% Shiny Identity

D3B adds one property to the validated D3A.2 identity without changing contact
timing, species selection, level selection, object ownership, or script ID:

- every successful spawn rolls `gf_rand() % 2`, producing an intentional 50%
  shiny diagnostic rate;
- the result is stored in the registry slot and in map-object parameter 2, so a
  restored object keeps the same palette identity;
- parameter 2 follows vanilla's follower layout: bit 0 records whether the
  object should use the normal `tsure_poke0.pal` or shiny `tsure_poke1.pal`;
- contact copies the same bit into pending battle state;
- after `EventSet_Script(2027)`, C writes it to special variable `0x8002` beside
  species and level;
- script 2027 branches between `WildBattleSp ..., 0` and
  `WildBattleSp ..., 1`, because the shiny argument is encoded as an immediate
  byte and cannot directly consume a script variable.

Success requires identity agreement, not merely a high shiny count: every
normal overworld palette must enter a normal battle and every shiny overworld
palette must enter a shiny battle. Test land and Surf spawns, natural despawn,
contact, ordinary battle return, and map transitions. A palette mismatch after
object creation isolates the next investigation to the field graphics path; it
does not justify rerolling shiny state at contact.

Runtime result: partial. Approximately half of the contact battles are shiny,
but none of the corresponding overworld objects displays the shiny palette.
This proves that `slot.shiny`, pending state, special variable `0x8002`, and the
two `WildBattleSp` branches agree. The failure is limited to the field renderer.

Vanilla HeartGold source establishes the missing rule:

1. `FollowMon_CreateMapObject()` clears map-object parameter 2, then
   `FollowMon_SetObjectParams()` writes shiny state into bit 0 while preserving
   the other follower flags.
2. The overlay function at `ov01_0220553C` does not return that bit for every
   object. It first requires object ID `0xFD`, `0xFA`, or `0xFB`; every other ID
   returns false even when parameter 2 bit 0 is set.
3. The model setup path in `overlay_01_021F72DC.s` calls that validator before
   invoking the shiny-palette setup routine.

The visible-wild registry reserves IDs beginning at `0xF0`, so its objects fail
the vanilla ID allowlist by design. Calling `MapObject_SetParam(..., 1, 2)` is
therefore correct but insufficient. Changing draw timing or rerolling the flag
cannot fix this result.

The preferred next experiment is a narrow extension of the vanilla shiny
validator so it also accepts the visible-wild reserved ID range. Reusing
`0xFA/0xFB/0xFD` is rejected: those IDs belong to vanilla special/follower
objects, provide too few collision-free slots, and conflict with the planned
multiple-Pokemon registry. Manually reimplementing palette loading is also a
poor first choice because it would duplicate overlay resource and VRAM-transfer
logic that already works once the validator accepts the object.

### Diagnostic D3B.1: Extended Shiny-Palette Validator

D3B.1 replaces only overlay 1 function `ov01_0220553C` at `0x0220553C`. The hook
uses the existing full-function Thumb trampoline with `r3` as its ABI scratch
register and calls `OverworldWildPokemon_IsShinyPaletteObject()` from the linked
C payload.

The replacement intentionally mirrors vanilla before extending it:

- IDs `0xFD`, `0xFA`, and `0xFB` still return parameter 2 bit 0 exactly as in
  the original function;
- a visible-wild object returns that bit only if its ID is inside
  `[OW_WILD_OBJECT_ID_BASE, OW_WILD_OBJECT_ID_BASE + OW_WILD_MAX_ACTIVE)` and
  its script ID is the private `0xFFFF` marker;
- every other object still returns false.

Checking both the reserved ID and marker is important. Expanding the predicate
to every object with parameter 2 bit 0 set would reinterpret unrelated event
parameters as shiny state. Keeping the upper bound derived from
`OW_WILD_MAX_ACTIVE` also makes the hook expand automatically with the planned
multi-object registry.

This stage changes neither the 50% roll nor contact/battle state. Its success
condition is that normal visible objects remain normal, shiny visible objects
load `tsure_poke1.pal`, and each still starts a battle with the matching shiny
state. Vanilla party followers must also retain their normal and shiny palettes.

Runtime result: failed with the same visible behavior as D3B. Shiny battles still
occur at the forced rate, but their overworld objects retain the normal palette.
Post-build binary inspection confirmed both parts of the patch:

- overlay 1 offset `0x1FC3C`, corresponding to runtime address `0x0220553C`,
  contains the expected `ldr r3; bx r3` full-function hook;
- its Thumb destination is `0x023C9679`, inside the freshly rebuilt field
  payload, and the target machine code contains the vanilla ID comparisons plus
  the managed-object predicate and parameter-2 read.

The hook was therefore neither omitted nor linked to stale code. The next
hypothesis is creation timing. Visible Pokemon are spawned while the field
renderer is already active, so `CreateSpecialFieldObject()` may perform the
initial normal-palette setup before the caller assigns reserved ID, private
script marker, and shiny parameter. Vanilla followers are normally created
during map preparation, leaving their parameters available before the later
bulk graphics setup. This remains a hypothesis until an explicit post-parameter
graphics refresh is isolated in the next diagnostic build.

### Diagnostic D3B.2: Post-Parameter Graphics Refresh

D3B.2 keeps the confirmed D3B.1 validator and changes only the end of successful
object creation. After assigning the reserved ID, private script marker, all
three parameters, and movement ranges, it calls `MapObject_GfxDraw()` once for
the new runtime object.

This deliberately isolates initialization order:

- if the shiny palette appears and still matches the battle, the first graphics
  setup occurred before the runtime identity was available;
- normal spawns must remain normal, proving the redraw uses parameter 2 rather
  than blindly applying the alternate palette;
- if every spawn remains normal, no further speculative palette patches should
  be attempted without tracing the overlay resource path;
- a duplicate model, flicker, disappearing object, or resource instability is
  also a failure, because it would show that `MapObject_GfxDraw()` is not a safe
  refresh API for an already created runtime object.

The refresh is diagnostic and must not yet be treated as final architecture,
even if the visual result succeeds. Long-session and multiple-object resource
ownership will require separate validation before retaining it permanently.

Runtime result: failed. No shiny overworld palette appeared, while shiny battles
continued to occur at the forced rate. There was no reported improvement from
the explicit redraw. D3B, D3B.1, and D3B.2 have now failed the same visual goal
through three isolated approaches: stored palette bit alone, extended vanilla
ID validation, and post-parameter graphics setup.

The requested melonDS GDB trace then supplied the missing evidence. Calls to the
palette validator show the runtime wild object's changing Pokemon graphics tag
on an object whose fields are still `id=0`, `script=0`, and `param2=0`. No call
ever reaches the validator with managed ID `0xF0`, private script `0xFFFF`, or
the completed shiny parameter. No `LOAD` event for `ov01_02205808` appears.
This proves initial graphics setup precedes the caller's identity assignments
and the D3B.2 call does not re-enter palette selection.

Upstream source also corrects the local function-name assumption:

- local `MapObject_GfxDraw` at `0x0205F484` is vanilla `sub_0205F484`, which only
  invokes the already installed `unkC8` callback;
- it is not a graphics-resource refresh, explaining why D3B.2 produced no new
  `CHECK` line with ID `0xF0`;
- `ChangeMapObjSprite` at `ov01_021FA930` is the actual rebind path. It tears down
  the active graphics state and reaches `sub_0205E38C`, which sets the sprite,
  reinitializes object graphics callbacks, clears the relevant setup flag, and
  starts graphics setup again.

The next evidence-backed gate should therefore remove the misnamed
`MapObject_GfxDraw()` diagnostic and call `ChangeMapObjSprite(mapObject,
overworldTag)` after the complete runtime identity is installed. This is not a
new palette implementation: it asks vanilla to rebuild the same sprite after
the ID and shiny bit are available. If that rebind still produces no managed
`CHECK`/`LOAD` lines, the feature returns to blocked status rather than widening
IDs or adding more palette calls.

### Diagnostic D3B.3: Vanilla Sprite Rebind

D3B.3 implements exactly the evidence-backed replacement above. Successful
spawn creation still assigns ID, script marker, species, packed form/level,
shiny bit, and movement ranges in the same order. It then calls
`ChangeMapObjSprite(mapObject, overworldTag)` with the object's existing Pokemon
tag instead of calling `MapObject_GfxDraw()`.

The expected trace sequence for a shiny spawn is now:

1. initial `CHECK` during `CreateSpecialFieldObject()` may still show the
   temporary `id=0`, `script=0`, and `p2=0` object;
2. the rebind must produce a second `CHECK` for the same object address with
   `id=0xF0`, `script=0xFFFF`, and parameter 2 bit 0 set;
3. the extended validator returns true and the overlay reaches `LOAD` at
   `ov01_02205808` for that managed object;
4. the visible palette and later battle shiny state agree.

Normal spawns must produce the managed `CHECK` with parameter 2 bit 0 clear and
must not enter the shiny `LOAD` path. Any duplicate model, flicker, missing
object, crash, or resource degradation remains a failure even if the palette is
correct.

Runtime result: failed with the same behavior as D3B through D3B.2. Visible
objects still use normal palettes and battle shininess remains correct. The next
trace must separately log entry into `ChangeMapObjSprite` at `0x021FA930`, the
managed-ID validator at `0x0220553C`, and the shiny loader at `0x02205808`.
Without those three observations, do not replace the rebind or add another
palette call.

The focused trace then produced all three events for the same shiny object:

```text
REBIND obj=0x22afc44 id=0xf0 script=0xffff p2=0x1 tag=0x427
CHECK_MANAGED obj=0x22afc44 id=0xf0 script=0xffff p2=0x1
LOAD_MANAGED obj=0x22afc44 id=0xf0 p2=0x1 r0=0x1 r2=0x2357df0
```

This confirms that D3B.3 fixes the timing problem completely: the rebind sees
the final identity, the extended predicate recognizes the reserved object, and
the shiny bit reaches the loader as `r0=1`. However, `LOAD_MANAGED` only proves
entry into `ov01_02205808`; it does not prove that the function reached its
palette-copy calls.

Inspection of that function exposes a second, independent vanilla allowlist.
After preparing the graphics state, `ov01_02205808` reads the object ID again,
accepts only `0xFD`, `0xFA`, or `0xFB`, and branches directly to its epilogue for
every other ID. The relevant original bytes are:

```text
02205830: FD 28 03 D0 FA 28 01 D0 FB 28 16 D1
                                           ^ bne 0x0220586A
```

For managed ID `0xF0`, this explains the complete observed combination: the
outer predicate and loader breakpoint succeed, the battle is shiny, but no
alternate overworld palette is installed.

### Diagnostic D3B.4: Remove The Loader's Duplicate ID Gate

D3B.4 replaces only the final Thumb `bne` at `0x0220583A` with the ARMv5TE-safe
NOP encoding `C0 46` (`mov r8, r8`). It does not remove the authoritative
predicate at `0x0220553C`: vanilla follower IDs and managed wild IDs must still
pass that hook before the renderer calls the loader. The patch only prevents
`ov01_02205808` from rejecting an object that the outer predicate has already
accepted.

Expected result:

1. shiny managed spawns use their shiny overworld palette and start a shiny
   battle on contact;
2. normal managed spawns retain their normal overworld palette and battle
   state;
3. ordinary NPCs and map objects remain unchanged;
4. spawn, movement, despawn, collision, battle return, and map transitions
   continue to behave as in the last successful core build.

Runtime result: successful in melonDS. Overworld and battle shininess now agree.
The expected one-frame normal-palette flash remains at shiny object creation
because `CreateSpecialFieldObject()` performs the initial graphics setup before
the experiment can assign its managed ID and shiny parameter. The immediate
`ChangeMapObjSprite()` rebind then installs the correct shiny palette. This is
cosmetic and is deferred rather than reopening the now-correct identity and
palette pipeline.

### Diagnostic D4: Staggered Multiple Active Spawns

The existing state already owns an array of independent slots, one lifetime
timer per slot, and one global spawn cadence. Raising `OW_WILD_MAX_ACTIVE` from
1 to 3 creates one Pokemon at a time rather than a simultaneous burst. With the
current constants, the implemented cadence is:

- first spawn after 120 frames (about 2 seconds);
- another spawn every 180 frames (about 3 seconds) while a slot is free;
- each Pokemon remains for 600 frames (about 10 seconds);
- at most three managed objects exist simultaneously, using IDs `0xF0` through
  `0xF2`.

The D4 validation covered simultaneous objects, battles, and map reset in
melonDS and succeeded without observed problems. The three-slot registry and
staggered cadence are therefore accepted for the experiment. Longer stress
tests, crowded maps, and real Nintendo DS performance remain release gates.

### Diagnostic D5: Vanilla Wild-Battle Loss Handling

Before D5, the common script released the field immediately after either
`WildBattleSp` branch without inspecting the battle result. Exported vanilla
HGSS event scripts consistently follow a wild battle with this protocol:

```text
CheckBattleIsLost VAR_SPECIAL_RESULT
compare VAR_SPECIAL_RESULT, 0
goto_if_eq lost
releaseall
end

lost:
LostBattle
releaseall
end
```

D5 adds only that branch to common script 2027. No C registry or contact state
changes. Validation must intentionally lose to a visible Pokemon
and confirm the normal blackout/respawn flow, controls and BGM at the recovery
location, cleanup of all managed objects from the old map, and later spawning
on the recovered map when its encounter table permits it. Runtime result:
successful in melonDS; deliberate defeat performed the normal blackout and
returned the player to the Pokemon Center.

### Diagnostic D6: Shiny Spawn Sound

After D5 succeeded, D6 adds a shiny-only field sound as an isolated cosmetic
gate. The first implementation played `SEQ_SE_DP_KIRAN` through `PlaySE()`
immediately after the completed shiny sprite rebind. The call existed only on
the successful creation path, not in registry reconciliation or per-frame
updates. Normal spawns had to remain silent, each shiny spawn had to trigger the
sound exactly once, and simultaneous/staggered objects could not replay it
during movement, battle return, or map cleanup. Runtime validation failed: no
sound was audible for visible shiny spawns.

The GDB diagnostic stopped at vanilla `PlaySE()` (`0x0200604C`) with `r0 =
0x851`, proving that the shiny condition and dispatch timing reach the intended
function with `SEQ_SE_DP_KIRAN`. Replacing `r0` with 1500 at that spawn call site
still produced no sound. To rule out the breakpoint itself, a second breakpoint
was triggered by a normal `SEQ_SE_DP_SELECT` menu click; after continuing, that
click was audible. The failure is therefore tied to the creation/rebind call
context rather than a missed shiny condition, the KIRAN ID alone, or GDB
suppressing one-shot audio.

D6.1 removes `PlaySE()` from the creation path. Each runtime slot carries a
one-frame cue delay, set only after a successful shiny creation (renamed
`shinyCueDelay` in D7 when it began driving both audio and stars). Registry
reconciliation preserves the delay only when the same object pointer survives;
newly discovered/restored objects receive zero, preventing battle return or map
reconstruction from replaying the cue. The ordinary field update consumes the
delay and calls `PlaySE(SEQ_SE_DP_KIRAN)` exactly once on the following frame.
Runtime validation still produced no KIRAN sound. GDB stopped at this delayed
call with `r0 = 0x851`; changing it to 1500 made the selection sound audible.
This proves that D6.1 corrected the call context and that the remaining failure
is KIRAN's absence from the active field sound heap.

D6.2 called `GF_Snd_LoadSeq(SEQ_SE_DP_KIRAN)` when the one-frame request matured,
then called `PlaySE()` only when loading succeeded. Runtime validation remained
silent. A breakpoint at `GF_Snd_LoadSeq()` confirmed `r0 = 0x851` on entry and a
temporary breakpoint at its Thumb return address (`0x023C998C`) observed `r0 =
0`, proving that the loader rejected the request rather than playback losing a
successfully loaded cue.

The unpacked SDAT metadata explains that result: sequence 2129 uses
`BANK_SE_BATTLE` (bank 751) and its `WAVE_ARC_SE_BATTLE`, while field exploration
keeps `BANK_SE_FIELD` and `BANK_BASIC` resident. Loading the entire battle bank
for a cosmetic overworld cue is both unsuccessful in the current heap and the
wrong long-term resource policy.

D6.3 instead selects `SEQ_SE_PL_KIRAKIRA` (1418), whose existing metadata uses
`BANK_SE_FIELD` (bank 750), `WAVE_ARC_BASIC`, and `WAVE_ARC_SE_FIELD`. It calls
`GF_Snd_LoadSeqEx(..., NNS_SND_ARC_LOAD_SEQ)` so only the small missing SSEQ is
loaded and the already resident field bank/wave archives are reused. The
one-shot slot delay and reconciliation safeguards are unchanged. Static
implementation was complete, but its first runtime validation froze the field
engine as soon as a shiny appeared while the ARM7 continued playing the BGM.

The focused GDB trace stopped at `GF_Snd_LoadSeqEx()` with the correct arguments
(`r0 = 1418`, `r1 = 1`) and then raised `SIGILL` at `0x023DD134`. At the fault,
`cpsr = 0x1F` had the Thumb bit clear even though the target region contains
Thumb code; GDB consequently decoded it as nonsensical ARM instructions. The
new public declaration of this injected Thumb wrapper lacked `LONG_CALL`, so its
ARM caller branched without the required interworking state switch. D6.3.1 adds
`LONG_CALL` to both the declaration and definition of `GF_Snd_LoadSeqEx()`.
Runtime validation succeeded in melonDS. `SEQ_SE_PL_KIRAKIRA` is clearly audible
when a shiny overworld Pokemon appears, the cue is emitted once, and field
execution continues normally. This validates both the field-bank replacement
and the ARM/Thumb interworking fix.

### Future Experiment D6.4: Exact Battle Shiny Sound with a Private Bank

External implementation feedback identified `SEQ_SE_DP_REAPOKE` (1808), not
`SEQ_SE_DP_KIRAN` (2129), as the exact sound used by the battle shiny animation.
It still cannot be loaded unchanged in the overworld: local SDAT metadata assigns
it to `PLAYER_SE_1` and `BANK_SE_BATTLE`, whose second wave archive is the large
`WAVE_ARC_SE_BATTLE`.

The local unpacked SDAT confirms the proposed minimal dependency precisely:

- the 180-byte REAPOKE SSEQ contains one instrument-selection command, selecting
  program 96;
- program 96 in `BANK_SE_BATTLE` is a single instrument using wave 13 from wave
  archive slot 1;
- decimal wave 13 is `WAVE_ARC_SE_BATTLE/0D.swav`, a 1,420-byte source file;
- the complete battle bank is 5,108 bytes and its complete wave archive is
  85,568 bytes;
- a 97-entry sparse private bank retaining program 96 is estimated at 460 bytes,
  while a one-wave private SWAR is estimated at 1,460 bytes. Including the SSEQ,
  the required payload is approximately 2,100 bytes rather than the complete
  battle dependency set.

This makes the suggestion technically sound. The safe implementation must alter
the rebuilt SDAT metadata, not merely the runtime call:

1. create a sparse private bank containing only instrument 96, remapped to wave
   0 of a private wave archive;
2. build that private wave archive from the extracted battle wave `0D.swav`;
3. retarget only `SEQ_SE_DP_REAPOKE` to the private bank while retaining
   `PLAYER_SE_1` and the original sequence data;
4. make the SDAT rebuild injection idempotent so repeated builds cannot append
   duplicate bank or wave-archive records;
5. replace the D6.3.1 field cue with
   `GF_Snd_LoadSeqEx(SEQ_SE_DP_REAPOKE, NNS_SND_ARC_LOAD_ALL)` followed by
   `PlaySE()` only after a successful load;
6. verify heap headroom, one-shot playback, ordinary field audio, battle entry,
   battle return, multiple shiny spawns, and map transitions in melonDS and on
   hardware.

This route is deliberately deferred and is not part of the current D7 build.
The confirmed PL_KIRAKIRA implementation remains the rollback point until a
future private-bank experiment passes runtime validation.

### Diagnostic D7: Vanilla `seed_kira` Shiny Spawn Effect

Read-only research confirms that a new renderer is not required. The engine has
generic SPA/SPL particle structures and loaders, but the particle-system instance
currently exposed by the reconstructed code is tied to specific UI or battle
contexts and must not be borrowed blindly for the overworld.

More importantly, vanilla field overlay 1 contains a dedicated
`Field3dObjectTaskManager` with update, render, and destroy callbacks. It also
contains temporary field effects anchored to a `LocalMapObject`: the effect
captures the object's map identity, follows its world position, renders through
the field 3D task queue, and invalidates itself safely when the object disappears.
This lifecycle matches a shiny-spawn burst much better than a battle particle
effect.

Static inspection identified the exact existing resource and entry point. NARC
`a/1/0/3` contains texture member 26 and model member 128, both named
`seed_kira`. Overlay-1 function `ov01_021FE66C(LocalMapObject *)` creates its
self-terminating field task. Vanilla already invokes it for an Apricorn-tree
state change, so the ABI and object type match this experiment rather than being
inferred from a battle or UI particle system.

The D7 diagnostic exposes that Thumb function as
`FieldEffect_SpawnSeedKira`, preserving `LONG_CALL` interworking, and invokes it
from the same one-frame delayed shiny cue already proven by D6. The effect is
started only after the runtime object identity and shiny palette rebind are
complete. Its task snapshots the object's field position, animates five scale
phases, shares the vanilla reference-counted field resources, and destroys
itself; it consumes no additional map-object slot and needs no cleanup hook.

Runtime validation must verify:

1. exactly one visible star burst for each shiny spawn and none for normal
   spawns;
2. the burst is positioned on the spawned Pokemon and the existing shiny sound
   still plays once;
3. two or more simultaneous shiny spawns do not corrupt their shared resources;
4. despawn, contact battle, battle return, map transition, and cave/water spawns
   remain safe;
5. field input, BGM, NPC animation, FPS, and ordinary Apricorn-tree effects are
   unchanged.

Runtime result: successful in melonDS. The visible result matches the diagnostic
contract: shiny spawns produce one correctly positioned `seed_kira` burst and
the existing shiny sound, while the field continues normally. No new map-object
ownership or cleanup failure was observed.

A transient auxiliary map object with an animated star sprite remains a simpler
fallback, but it consumes an object slot and would require its own graphics,
positioning, and cleanup rules. The vanilla field-effect task path is preferred.

### Diagnostic D8: Creation-Time Shiny Palette Without Rebind Flash

External implementation feedback proposed a two-bit contract for custom field
objects: parameter 2 mask `0x2` opts the object into the follower-palette path,
while mask `0x1` stores its actual shiny state. A shiny visible wild Pokemon is
therefore created with parameter 2 equal to `3`; a normal one uses `2`. Both
values remain private to explicitly opted-in custom objects, while vanilla
follower IDs continue reading their original parameter-2 shiny bit.

Read-only inspection confirmed why this can remove the known flash. The current
`CreateSpecialFieldObject()` entry at `0x0205E294` is vanilla
`MapObject_Create()`: it supplies zero for all three object parameters and then
calls the lower parameterized constructor at `0x0205E2B4`. That constructor
builds an `ObjectEvent` containing `param0`, `param1`, and `param2` before
`MapObject_CreateFromObjectEvent()` performs the initial graphics setup. Setting
parameter 2 after `CreateSpecialFieldObject()` returns is therefore inherently
too late for the first palette load.

D8 exposes the lower function as `CreateSpecialFieldObjectWithParams()` and
passes all spawn identity in the creation call:

- parameter 0: species;
- parameter 1: packed form and level;
- parameter 2: custom-palette bit `0x2` plus shiny bit `0x1` when applicable.

The hooked outer palette predicate at `0x0220553C` preserves the complete
vanilla follower-ID allowlist. For other objects it accepts only the explicit
custom bit, then returns only the shiny bit. The duplicate inner ID gate already
neutralized by D3B.4 remains behind that authoritative predicate. Registry
reconciliation now also masks only `0x1`; testing parameter 2 as a generic
nonzero value would incorrectly classify every normal custom object (`2`) as
shiny.

The successful post-creation `ChangeMapObjSprite()` route remains documented as
the rollback point, but D8 removes the call itself. Rebinding after construction
would reintroduce the exact one-frame normal-palette artifact this stage is meant
to eliminate and would duplicate a graphics-resource initialization that is no
longer necessary.

Runtime validation must verify:

1. shiny spawns are already shiny on their first visible frame, with no normal
   palette flash;
2. normal spawns remain normal even though their parameter 2 is now `2`;
3. the sound and `seed_kira` effect still occur exactly once per shiny spawn;
4. actual battle species, level, and shiny state still match the contacted
   overworld object;
5. simultaneous spawns, despawn, map reset, battle return, loss handling,
   caves, and water remain safe;
6. the normal follower Pokemon still selects normal and shiny palettes exactly
   as before.

Runtime result: successful in melonDS. Shiny Pokemon appear with the correct
shiny palette from their first visible frame; the normal-palette rebind flash is
gone. The broader regression matrix listed above and real Nintendo DS validation
remain separate release gates. The ROM build and runtime test were performed by
Michele; Codex did not invoke `make`.

### Diagnostic D9A: Route 2 With Zero Classic Walking Rate

The first OW-only test exposed a coupling left over from the prototype. The
visible-spawn manager used `EncounterData.rateWalk != 0` and
`EncounterData.rateSurf != 0` both as classic encounter rates and as proof that
the corresponding overworld species table existed. Setting Route 2's walking
rate to zero would therefore have disabled random grass battles and all visible
land Pokemon together.

D9A separates those responsibilities. Classic field encounter code still reads
the original rate fields. The visible-spawn manager now scans the current
morning/day/night land slots and the five Surf slots for at least one valid
species. Populated slots enable that OW terrain even when its classic rate is
zero. Empty tables remain disabled.

When both land and water tables exist, the first OW terrain attempt is now
selected independently with equal probability. If no valid spawn tile or slot
is found, the existing fallback tries the other terrain. Reusing
`rateWalk + rateSurf` as the OW weight would have made land Pokemon practically
unavailable whenever `rateWalk` was deliberately zero.

Both Route 2 encounter records are part of the test:

- `ENCDATA_R02_ROUTE_2_SOUTH_BELOW_VIRIDIAN_FOREST`: `rateWalk` changed from
  20 to 0; `rateSurf` remains 15;
- `ENCDATA_R02R0101_ROUTE_2_NORTH_ABOVE_VIRIDIAN_FOREST`: `rateWalk` changed
  from 20 to 0.

A full static audit of `data/Encounters.c` found no accidental dormant-table
activation: after this change, these two Route 2 records are the only entries
with `rateWalk = 0` and populated land slots. There are no entries with
`rateSurf = 0` and populated Surf slots.

This creates the intended authoring contract for future maps:

- walking rate above zero plus populated land slots: classic and OW encounters;
- walking rate zero plus populated land slots: OW-only land encounters;
- walking rate zero plus an empty land table: no land encounters.

Runtime validation must verify on both Route 2 sections that grass movement no
longer starts a random battle, visible land Pokemon still spawn, and touching
one still starts the matching battle. The southern section must also retain its
visible water Pokemon and ordinary Surf rate. Multiple spawns, shiny cues,
despawn, battle return, and map transitions must remain unchanged.

Runtime result: successful in melonDS. In Route 2 grass, no random encounter
starts and only visible OW Pokemon can be fought. In the southern water area,
both ordinary random Surf encounters and visible OW encounters remain active.
This validates the separation between classic rate fields and visible-spawn
table availability. The ROM build and test were performed by Michele; Codex did
not invoke `make`.

### Diagnostic D9B: Per-Map Spawn Profiles

The spawn manager previously mixed two different concepts in fixed constants:
its structural object capacity and the amount of activity desired on a map.
D9B keeps a hard capacity of three registry slots and object IDs, but reads the
runtime active limit from map configuration and clamps it to that capacity.
This prevents authored data from overrunning the fixed state layout while still
allowing a map to request zero, one, two, or three simultaneous Pokemon.

The new configuration record controls:

- initial delay before the first spawn;
- cadence between later spawn attempts;
- visible lifetime;
- maximum simultaneously active slots;
- independent land and water movement ranges;
- relative land and water selection weights.

The record and map override table live outside the manager in
`overworld_wild_pokemon_config.h` and `overworld_wild_pokemon_config.c`. This is
an intentional data boundary for a future editor: the runtime consumes complete
validated records and does not need map-specific branches. A missing override
uses the global default, preserving all previously tested maps.

| Profile | Active | First spawn | Cadence | Lifetime | Land range | Water range | Land:water |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Global default | 3 | 120 f | 180 f | 600 f | 2 | 1 | 1:1 |
| Route 2 north/south | 2 | 60 f | 120 f | 480 f | 1 | 0 | 3:1 |

At 60 FPS, the Route 2 diagnostic profile means roughly one second before the
first spawn, two seconds between attempts, and eight seconds of lifetime. Its
water movement range of zero intentionally accepts a single valid water tile:
the Pokemon can therefore appear in water sections smaller than 3x3, but stays
on its spawn tile. The land movement range remains one tile.

Land/water weights are independent of classic encounter rates introduced in
D9A. They choose the first terrain attempt only. If that terrain cannot provide
a valid table entry or spawn tile, the manager tries the other terrain, so the
observed short-run ratio can differ from 3:1. A zero/zero weight record safely
falls back to equal selection instead of performing modulo zero. A zero weight
does not disable a populated terrain because the fallback remains available;
terrain availability still comes from its populated encounter table.

Runtime validation must verify:

1. Route 2 produces its first Pokemon after about one second and later attempts
   about every two seconds until two slots are occupied;
2. Route 2 never shows a third managed Pokemon, and each unattended Pokemon
   disappears after about eight seconds before replacements continue;
3. land Pokemon remain within one tile of their origin;
4. water Pokemon do not walk and can appear on valid water sections smaller
   than 3x3, including isolated valid tiles when present on the test map;
5. the southern Route 2 section trends toward land more often than water over a
   long sample without requiring an exact 3:1 short-run result;
6. another encounter map retains the old three-slot, 120/180/600-frame,
   land-range-two, water-range-one defaults;
7. contact battles, actual species and level, shiny palette from the first
   frame, shiny sound and stars, battle return/loss, despawn, and map cleanup
   remain unchanged.

Runtime result: successful in the user-reported runtime test. Route 2 respected
the configured two-object cap, spawn timing, movement ranges, and weighted
terrain selection. No regression was reported for the validated interaction
path. Michele built and tested the ROM; Codex did not invoke `make`. The test
report did not identify a real Nintendo DS run, so hardware validation remains
a separate release gate.

### Diagnostic D10-A/D10-A.1/D10-A.2: Per-Species Behavior And Head Notifications

D10-A creates a second data boundary beside the per-map spawn configuration.
The map profile continues to control density, timing, terrain preference, and
normal movement range; the new species profile controls how a particular
species behaves and which optional notification it shows. This separation is
intended to remain suitable for a future editor and avoids embedding species
branches in the spawn manager.

The vanilla partner-Pokemon implementation was studied at pret/pokeheartgold
commit `f02bd74646ecc8593f8dce2b3dc6778f79e89aff`. Movement command 75 creates
the exclamation-mark effect. The decomp macro names command 103 as a question
mark, but D10-A runtime validation in this ROM showed that it renders a double
exclamation. The local armips macro table independently calls opcode `0x67`
`WaitDoubleExclamation`, confirming the observed identity. D10-A.1 therefore
records and exposes it as double exclamation rather than preserving the
misleading upstream name.
Both commands use the ordinary held-movement state machine: the effect handle
is created, polled until completion, destroyed, and then the movement is marked
complete. The visible-wild manager therefore reuses this complete lifecycle
instead of creating a separate task, map object, or custom icon renderer.

Two base-ARM9 functions are exposed to the experiment:

- `MapObject_AreBitsSetForMovementScriptInit()` at `0x02062108`, the readiness
  predicate used by the vanilla movement-script dispatcher;
- `MapObject_SetHeldMovement()` at `0x0206214C`, which starts the selected
  one-shot movement on the existing Pokemon object.

The notification is queued for 30 field frames after spawn. If the Pokemon is
still completing a random-walk step when the delay expires, D10-A retries on
the following frame until the exact vanilla readiness predicate succeeds. It
does not interrupt the step, lock the field, or start a script. Registry
reconciliation preserves a pending cue only for the same surviving object
pointer, so rediscovering an object after battle return cannot replay a cue
that was already consumed.

D10-A and D10-A.1 implemented only the start of vanilla's held-movement
protocol. The original `EventObjectMovementMan` also polls
`MapObject_IsMovementPaused()` after starting the command and, once complete,
calls `MapObject_ClearHeldMovementIfActive()`. Omitting that release left the
object animating in place after the icon but prevented its normal movement type
from running again.

D10-A.2 mirrors the missing half without creating a `SysTask`: an additional
byte in each existing registry slot records that its notification is active.
The ordinary manager update polls vanilla completion and immediately performs
vanilla cleanup. Reconciliation preserves this bit only while the same object
pointer survives. Contact, despawn, or map cleanup can still remove the object
through the already validated object-removal path.

The same diagnostic also disproved the first stationary implementation.
Constraining a random-walk object to X/Y range zero did not prevent its first
steps: Caterpie walked until its notification happened to leave the held state
active. D10-A.2 now selects the actual vanilla stationary object movement type
(`0`) for stationary profiles, while wandering profiles retain type `3`.
Range zero remains as an explicit spatial constraint, but is no longer asked
to act as the movement controller.

The corrected diagnostic profiles are deliberately conspicuous and use two
Route 2 south species available during morning, day, and night:

| Species/profile | Movement | Effective range | Spawn notification |
| --- | --- | ---: | --- |
| Default/unlisted | Wander | Map profile | None |
| Caterpie | Stationary | 0 | Double exclamation |
| Weedle | Wander | Map profile | Single exclamation |

Stationary behavior uses vanilla object movement type `0`, whose movement
callbacks are no-ops; its effective X/Y range is also set to zero. Wandering
behavior retains the validated random-walk type `3` and the range from the map
profile. Later profiles can extend the same data with chase, flee, or dedicated
species movement sequences after this lifecycle is validated.

Two tempting shortcuts were rejected and must not be reintroduced blindly:

- held-movement command 153 is vanilla's second exclamation animation, but
  `MapObject_SetHeldMovement()` asserts that the command is below `0x71`.
  Commands 75 and 103 are safe through this API; command 153 is not;
- calling the underlying overlay icon constructor directly would require each
  managed slot to own, poll, destroy, and clean up another effect handle during
  contact, despawn, battle transition, and map reset. The held movement already
  supplies that lifecycle.

The first runtime result was a partial failure: Caterpie remained stationary as
expected but showed `!!`, and Pidgey could not exercise its profile on Route 2
south because it is absent from that encounter record. This validated the
movement override while falsifying the assumed command-103 visual identity and
the chosen second diagnostic species. D10-A.1 corrects both assumptions without
changing spawn scheduling, collision, battle, or cleanup logic.

D10-A.1 then validated the two corrected icons but exposed the missing release:

- Caterpie and Weedle both walked before their notification and stopped after
  it, while continuing their idle bob animation;
- unlisted Pokemon continued walking normally;
- changing map reset the affected objects, and newly spawned profiled Pokemon
  repeated the walk-then-stop sequence.

This three-part result rules out a stationary Weedle profile and global freeze.
It identifies a held-movement lifecycle leak local to each notified object.
D10-A.2 adds the vanilla completion and release calls described above.

D10-A.2 runtime validation must verify:

1. on Route 2 south at any time of day, Caterpie never changes tile before,
   during, or after its notification; its ordinary idle bob is expected, and
   it shows one double exclamation roughly half a second after appearing;
2. Weedle wanders before its notification, pauses while showing one single
   exclamation at the same delay, and resumes wandering after the icon ends;
3. an unlisted species keeps the previously validated movement and shows no
   notification;
4. neither icon repeats every frame or replays after battle return/registry
   reconciliation;
5. normal and shiny Pokemon retain their correct first-frame palettes, and a
   shiny profile can show its stars, sound, and behavior notification safely;
6. touching a Pokemon while its icon is active or immediately after it ends
   removes the object, starts the correct battle, and returns without a leaked
   icon or overworld freeze;
7. simultaneous profiled spawns, timed despawn, battle loss, and map changes
   preserve the D4-D9 behavior and cleanup guarantees.

D10-A.2 runtime result: successful in the user-reported melonDS test. Caterpie
remained on its spawn tile, while Weedle paused for its single exclamation and
then resumed wandering. No regression was observed. Michele built and tested
the ROM; Codex did not invoke `make`. Real Nintendo DS validation remains a
separate release gate.

### Research D10-B: Vanilla Follower Reaction Vocabulary

The follower interaction system contains a second head-effect mechanism that
is separate from held-movement commands 75 and 103. In the studied
pret/pokeheartgold revision, normal follower interaction reads a value from 1
through 14, subtracts one, and passes the resulting reaction index to
`ov01_02203AB4()`. Script command 597 calls the same wrapper with index zero.

The field-effect resources are stored in `NARC_a_1_0_3`. Their embedded texture
names establish this 14-entry vocabulary:

| Index | Embedded name | Conservative meaning |
| ---: | --- | --- |
| 0 | `fuki_heart` | Heart |
| 1 | `fuki_kao1` | Face 1; exact emotion pending runtime gallery |
| 2 | `fuki_kao2` | Face 2; exact emotion pending runtime gallery |
| 3 | `fuki_kao3` | Face 3; exact emotion pending runtime gallery |
| 4 | `fuki_kao4` | Face 4; exact emotion pending runtime gallery |
| 5 | `fuki_kao5` | Face 5; exact emotion pending runtime gallery |
| 6 | `fuki_onpu` | Musical note |
| 7 | `fuki_hatena` | Question mark |
| 8 | `fuki_bikkuri` | Surprise/exclamation |
| 9 | `fuki_ase` | Sweat |
| 10 | `fuki_komari` | Troubled/worried |
| 11 | `fuki_doku` | Poison/sick |
| 12 | `fuki_chinmoku` | Silence/ellipsis |
| 13 | `fuki_pikon` | Idea/notification ping |

The five generic face names must not be assigned stronger semantic labels from
memory or from their raw two-frame textures. A controlled in-game gallery is
the next reliable way to identify the smiles and other expressions exactly.

This is not a drop-in replacement for held movement. The vanilla wrapper
allocates a task environment and waits for the field effect to finish. The
underlying field-effect module accepts only one reaction at a time, attaches
the effect to a live map object, and validates that object during updates.
Removing its owner blindly during contact, timed despawn, battle transition, or
map cleanup can therefore create an invalid lifetime. Starting reactions on
several visible Pokemon simultaneously is also unsupported by the vanilla
module.

The D10-B.1 diagnostic is deliberately narrow: display reaction zero (heart) on
Caterpie, give the visible-wild registry explicit ownership of the single
active reaction, and defer removal of that owner until the effect has finished.
New reactions wait while the vanilla module is busy. Contact, timed despawn,
battle return/loss, and map change remain required gates before the remaining
13 reactions or simultaneous behavioral cues are enabled.

D10-B.1 calls the lower-level self-running effect at `ov01_02203A48` rather than
the vanilla `ov01_02203AB4` task wrapper. The wrapper allocates a child field
task whose only purpose is to wait for completion; using it for an ambient cue
would insert a task-manager dependency into ordinary field input. The direct
effect sets the same module-`0x12` active word synchronously. The manager polls
that word, which is cleared by the effect's terminal callback only after it has
stopped referencing its map object.

Each registry slot now preserves a queued/active reaction state across ordinary
reconciliation only when the exact map-object pointer survives. While a slot
owns the active reaction, collision treats that Pokemon as an ordinary solid
object and the lifetime timer may reach zero but cannot remove it. On the first
field frame after the module reports completion, contact and timed removal use
the previously validated paths again. If another managed or vanilla reaction
already owns the module, the request remains queued and retries once per field
frame; concurrent reaction effects are never started.

The diagnostic profile intentionally replaces only Caterpie's old `!!` with
the heart. Caterpie remains stationary, Weedle remains wandering with its
single `!`, and unlisted species retain no notification or reaction override.
The enum exposes all 14 verified resource indices, but D10-B.1 enables only the
heart so failures cannot be confused with resource identity.

D10-B.1 runtime validation must verify:

1. Caterpie remains stationary and shows one heart roughly half a second after
   spawning; it must not also show `!!`;
2. field input, other objects, music, shiny sound/stars, and Weedle's `!` remain
   active while the heart is visible;
3. pushing into Caterpie during the heart does not remove it mid-effect; once
   the heart ends, continued/new contact removes it, completes the step, and
   starts the correct battle;
4. if two Caterpie requests overlap, their hearts occur sequentially rather
   than simultaneously, and both objects remain valid;
5. normal timed despawn, battle return/loss, and a map change during or soon
   after the effect do not freeze, assert, leak an object, or replay the cue;
6. Weedle resumes walking after `!`, and unlisted species retain the validated
   D10-A.2 behavior.

D10-B.1 runtime result: successful in the user-reported melonDS test. Caterpie
spawned and displayed the heart while Weedle continued to display its existing
single exclamation. Michele built and tested the ROM; Codex did not invoke
`make`. The report validates the core reaction selection and coexistence with
the held-movement notification. Sequential overlapping hearts, contact during
the heart, timed removal, battle transitions, map-change cleanup, and real
Nintendo DS behavior remain explicit extended regression gates rather than
being inferred from this focused result.

### Diagnostic D10-B.2: Deterministic Reaction Gallery

D10-B.2 converts both Route 2 encounter records into a temporary Caterpie-only
test environment. All twelve morning, day, and night land slots in Route 2
south and north now contain Caterpie. Their Hoenn/Sinnoh radio replacements and
land swarms also contain Caterpie. Route 2 south previously exposed Magikarp,
Lotad, and Surskit through its Surf table; its Surf rate and five Surf slots are
temporarily disabled so the visible-spawn manager cannot fall back to a water
species when searching for terrain. Fishing tables remain unchanged because
the overworld feature does not consume them.

This encounter-table rewrite is diagnostic content, not a proposed final Route
2 design. It must be reverted after the reaction catalogue has been identified.
The original species composition is preserved in version history and in the
earlier D10-A/D10-B results in this diary.

Every Caterpie spawned on `MAP_R02` or `MAP_R02R0101` receives the next reaction
index at creation time. The index is stored in its registry slot rather than
being read again from the species profile when the effect starts. Queueing,
registry reconciliation, or a battle return therefore cannot advance or alter
an already assigned reaction. Leaving for another map resets the gallery to
index zero; remaining on the same map, including a battle return, preserves the
next index.

The visible order is:

| Spawn | Index | Resource |
| ---: | ---: | --- |
| 1 | 0 | Heart |
| 2 | 1 | Face 1 |
| 3 | 2 | Face 2 |
| 4 | 3 | Face 3 |
| 5 | 4 | Face 4 |
| 6 | 5 | Face 5 |
| 7 | 6 | Musical note |
| 8 | 7 | Question mark |
| 9 | 8 | Surprise/exclamation |
| 10 | 9 | Sweat |
| 11 | 10 | Troubled/worried |
| 12 | 11 | Poison/sick |
| 13 | 12 | Silence/ellipsis |
| 14 | 13 | Idea/notification ping |

The fifteenth Caterpie wraps back to the heart. With two visible slots, reaction
requests still pass through D10-B.1's single-owner module gate; the spawn order
is deterministic even if one request must wait for the preceding effect.

D10-B.2 runtime validation must verify:

1. only Caterpie appears as a visible wild Pokemon on both Route 2 sections at
   morning, day, and night;
2. the first 14 Caterpie show the reactions in the table's exact order, with no
   skipped, repeated, or overlapping effect;
3. the five face reactions can be described precisely enough to replace their
   provisional `Face 1` through `Face 5` names;
4. the fifteenth Caterpie wraps to the heart;
5. exiting and re-entering Route 2 restarts at the heart, while a battle return
   does not reset or scramble the next reaction;
6. contact, battle, timed despawn, shiny audio/stars/palette, multiple visible
   Caterpie, and map cleanup retain their validated behavior.

D10-B.2 focused runtime result: SUCCESS. Michele confirmed that the temporary
Caterpie-only setup produced the deterministic reaction loop exactly as
described: all indices from `0` through `13` appeared in order and the next
spawn wrapped back to `0` (heart). This validates the core encounter isolation,
per-spawn reaction binding, ordering, and wraparound. The report did not provide
the visual meaning of generic faces 1-5, so their final names remain pending.
The extended lifecycle checks listed above and real Nintendo DS behavior remain
separate regression gates. Michele built and tested the ROM; Codex did not
invoke `make`.

### Cleanup D10-B.3: Promote the Reaction Infrastructure

D10-B.3 removes the temporary gallery without removing the reusable reaction
system validated by D10-B.1 and D10-B.2. Both Route 2 records again contain
their real morning, day, and night species, radio replacements, and land
swarms. Route 2 south's Surf rate and Magikarp/Lotad/Surskit slots are restored.
The earlier intentional `.rateWalk = 0` setting remains on both Route 2 records,
so grass continues to produce visible overworld encounters without classic
step encounters; Surf retains both classic and overworld encounters.

The runtime no longer recognizes Route 2 as a special gallery map, stores a
gallery counter, or replaces Caterpie's configured reaction at spawn time. A
spawn now receives `spawnReaction` directly from its species behavior profile.
The complete 14-entry enum, per-slot reaction state, single-owner queue, and
lifetime-safe cleanup remain available for future species profiles. Caterpie
therefore returns to its configured stationary behavior plus heart reaction,
while Weedle wanders and displays its configured single `!` notification.

D10-B.3 runtime validation must verify:

1. Route 2 again produces the normal mixture of species rather than only
   Caterpie;
2. Caterpie is stationary and displays one heart instead of advancing through
   the gallery;
3. Weedle wanders, displays one `!`, and resumes movement afterward;
4. Route 2 grass still has no classic random encounters, while Route 2 south
   water again supplies both random Surf encounters and overworld Pokemon;
5. contact battles, multiple visible Pokemon, shiny palette/audio/stars,
   despawn, battle return, and map cleanup show no regressions.

D10-B.3 focused runtime result: SUCCESS. Michele reported that the restored
system works as before. The diagnostic Caterpie-only loop is gone, the permanent
species behavior path is active again, and no regression was reported in the
tested path. This is a focused melonDS result; the complete regression list
above and real Nintendo DS behavior remain extended gates. Michele built and
tested the ROM; Codex did not invoke `make`.

### D11: Player Ambush Encounters

D11 adds an optional second way to initiate contact with a visible wild
Pokemon. Ordinary collision remains unchanged. When the player presses a
configured ambush button while facing a managed Pokemon in the immediately
adjacent tile, the encounter starts without requiring the player to push into
that occupied tile. The narrow first range prevents accidental selection when
multiple Pokemon are visible; wider ranges or directional cones can be added
only after the basic ownership and battle handoff are stable.

The proposed default button is `R`. It does not overlap this experiment's
directional contact input, and the value should be a named configuration rather
than hard-coded throughout the manager. The field request hook already exposes
newly pressed keys separately from held directions, so the action can require a
fresh press rather than firing repeatedly while the button is held.

The ambush identity must travel with the same species, level, form, and shiny
identity already preserved by the pending-battle state. It must be cleared on
normal contact, cancelled handoffs, map changes, battle completion, and player
loss so it cannot leak into a later encounter. Inside the battle scene, after
the player's lead Pokemon is present and before normal command selection, the
ambush path should display a dedicated message such as `Attacco a sorpresa!`.

Implementation is intentionally divided into two validation gates:

- D11-A: configurable `R` press, adjacent facing target, safe battle handoff,
  in-battle ambush message, and a one-stage Attack/Defense/Sp. Atk/Sp. Def/Speed
  boost for the player's lead. The existing all-stat battle subscript provides
  the stat-stage behavior and animations; it should be reused rather than
  duplicating five independent mechanics.
- D11-B: optional capture-rate multiplier, applied only while the current battle
  carries the ambush identity. It belongs beside the existing ball-shake
  calculation and must be clamped safely. A configuration bitmask can then
  enable the omniboost, capture bonus, both, or neither without changing the
  field trigger.

The first D11-A runtime gate must verify that `R` does nothing when there is no
managed Pokemon directly ahead, ordinary directional contact still works, the
ambush target is removed exactly once, the correct species/shiny battle starts,
the message and boost occur once, and return/loss/map cleanup do not arm the
next encounter accidentally.

D11-A implementation status: SUCCESS in Michele's focused melonDS runtime
test. The configured `R` input started the adjacent-facing encounter, and the
message plus omniboost behaved as intended. The field trigger is configured as
`OVERWORLD_WILD_AMBUSH_BUTTON`, currently `PAD_BUTTON_R`. It requires a fresh
press, an idle player, and a managed Pokemon in the adjacent facing tile. The
target is removed through the existing registry, then one complete field frame
elapses before script 2027 is scheduled. This preserves the deferred contact
protocol that avoided the earlier input-hook freezes.

The ambush marker lives in the permanent ARM9 data area, because the field
overlay cannot safely own state needed after the battle overlay loads.
`ServerInit` consumes and immediately clears that marker into per-battle
`newBS` state. Once the ordinary send-out phase reaches command-selection init,
the controller runs subscript 509 exactly once, resumes the vanilla command
flow, prints battle message 1757, and reuses the existing all-stat boost
subscript. Normal contact explicitly hands off a false marker, and initial/map
cleanup clears stale field state. D11-B's capture multiplier is not part of
this build.

#### Proposed D11-A.1: Buffered Ambush Input

The next ergonomic gate should make repeated `R` presses reliable while the
player approaches the interaction point. A fresh press will refresh a short,
configurable input buffer instead of being discarded merely because the final
walking frame is still active. During that window the manager will retry the
same narrow eligibility predicate: idle player, managed Pokemon in the
immediately adjacent facing tile, no active reaction owner, and no pending
battle. The first valid match consumes the buffer and begins exactly one
ambush. Expiry, ordinary contact, map changes, menus/scripts, and battle
handoff must clear it. This keeps spam-friendly input without turning held `R`
into a long-range or automatic encounter action.

D11-A.1 runtime result: SUCCESS with an ergonomic caveat. Michele confirmed
that spamming `R` works in many cases, while other approaches still need a
minimum of precision. `OVERWORLD_WILD_AMBUSH_BUFFER_FRAMES` remains `18`,
approximately 0.3 seconds at the native DS refresh rate. Only a newly pressed
`R` refreshes the counter; holding the shoulder button does not. Each normal
field-input pass retries the existing adjacent-facing predicate while the
counter is nonzero. Beginning either an ambush or an ordinary contact consumes
the buffer, while expiry, map initialization/change, and the other field-action
buttons clear it. No task, script, battle logic, or alert graphics changed in
this stage.

This result validates the buffered-input architecture but not the final tuning.
The dedicated D11-A.2 prompt should now expose the exact actionable moment to
the player. After that visual gate, the buffer can be tuned from observed play
rather than lengthened blindly; speedup compresses an 18-frame game-time window
into a much shorter real-time interval and is an important separate test case.

#### Proposed D11-A.2: Dedicated Player Ambush Alert

The visual alert should share D11-A.1's eligibility query so the prompt never
claims that `R` is available when the action would be rejected. It will be a
new field effect anchored above the player, not another entry in the Pokemon
follower-reaction gallery. The effect needs its own ownership flag, graphics,
palette, cell/animation data, spawn/despawn transition, and cleanup on target
loss, movement, map change, script lock, and battle start. This avoids both the
single-active follower-reaction limitation and visual confusion with hearts,
faces, or punctuation used to express Pokemon behavior.

The first art direction is a clearly recognizable Nintendo DS `R` shoulder
button inside a distinct prompt frame rather than the white speech/emotion
bubble used by Pokemon. Exact dimensions, OBJ palette budget, and archive
insertion must be derived from the existing field-effect asset pipeline before
drawing the final indexed sprite. D11-A.1 should be validated first; D11-A.2
then adds presentation without simultaneously changing input semantics.

#### Research and Implementation D11-A.2: Dedicated `R` Prompt

The archive and overlay study established the exact limits before runtime code
was changed:

- field-effect archive `a/1/0/3` contains 169 original members, indexed
  `0..168`;
- the 14 follower-reaction textures are members `2..15`, each a 4bpp BTX with
  two 32x32 frames;
- members `150..163` are the corresponding small frame-sequence resources;
- the common billboard/model resources and vanilla renderer can display the
  prompt without introducing a second 3D rendering implementation;
- vanilla reaction module `0x12` still owns only one active Pokemon reaction
  globally.

Several tempting paths were rejected:

1. Calling `FieldEffect_SpawnFollowerReaction()` on the player would compete
   with Caterpie hearts and the remaining follower vocabulary for module
   `0x12`. The prompt would become intermittent and could delay Pokemon
   cleanup.
2. Replacing one of members `2..15` would silently change a normal Pokemon
   reaction. Reusing member `16` or `164` was also invalid: inspection showed
   that they belong to unrelated grass/material effects, not unused follower
   slots.
3. Building a second raw Nitro 3D renderer would duplicate model, texture
   VRAM, VBlank-transfer, render-object, and destruction protocols already
   implemented by overlay 1. That is a much larger lifetime and hardware risk
   than this presentation feature requires.

The selected extension preserves the vanilla renderer while separating
ownership. Overlay 1's reaction constructor reads two literal pointers to its
14-pair resource table. `repoints` redirects only those literals to
`gOverworldWildFollowerReactionResources`, which copies all 14 original pairs
unchanged and appends pair 14. The new pair uses BTX member `169` and reuses the
proven frame timing of reaction zero, member `150`. `narcs.mk` extracts the
original archive at build time, converts the indexed source PNG, appends only
`3_169`, and recreates the archive. No original member is replaced.

The prompt does not register as module `0x12`. It gives the common field-effect
constructor a private module plus the same three-word owner record used by the
vanilla wrapper: field-effect manager, module pointer, and owning player map
object. The returned effect handle is retained by the visible-encounter
manager. The vanilla terminal callback clears the private module's active
word, while the manager can explicitly destroy the handle if the actionable
condition disappears. Ordinary Pokemon reactions therefore remain
independent.

The actionable predicate is the same function used by D11-A.1: the player must
be idle, facing a managed Pokemon in the immediately adjacent tile, and the
target must not own an active follower reaction. The manager emits one visual
pulse per continuous actionable window. Remaining in place does not replay it
every frame; moving or losing the target clears the latch, so returning to a
valid position can notify again. Beginning either ordinary contact or an
ambush destroys the prompt before battle handoff. A map transition forgets the
old handle without dereferencing it because the outgoing field-effect manager
owns transition cleanup.

The final source asset is a vertical 32x64 indexed PNG containing two 32x32
frames. It uses 9 of the available 16 palette indices. A dark navy shoulder
button, cyan mechanical rim, white `R`, and amber accent deliberately avoid the
white speech-balloon silhouette used by Pokemon emotions. The second frame
brightens the rim and adds a small gleam. The higher-resolution generated
concept is retained at
`documentation/assets/overworld_wild_ambush_alert_concept.png`; the actual DS
source is `data/graphics/field_effects/overworld_wild_ambush_alert.png`.

The first D11-A.2 build failed only during BTX conversion. The metadata named
the palette `overworld_wild_ambush_alert.pal`, but hg-engine's BTX tool always
resolves palette files as `<PNG base>-<JSON fileName>`. It consequently looked
for the duplicated and nonexistent path
`overworld_wild_ambush_alert-overworld_wild_ambush_alert.pal`. The fix follows
the established overworld-asset convention: the JSON now names the logical
palette `ow_ambush_r.pal`, while the physical source file is
`overworld_wild_ambush_alert-ow_ambush_r.pal`. The compiler and all link steps
had already succeeded; no code or field-effect architecture changed. Do not
repeat the original one-piece palette filename in future BTX assets.

The second build reached and opened the corrected palette, then failed with
`LF line endings aren't supported.` The shared `ReadJascPalette()` parser
requires `CRLF` after every line, including the last one; working follower
palettes use bytes `0D 0A`, while the newly written file contained only `0A`.
The source palette was therefore converted byte-for-byte to CRLF without
changing its 16 colors. Future hand-authored JASC palettes for this tool must
preserve both its `<PNG base>-<logical palette name>` naming convention and
its mandatory CRLF line endings.

The first runtime attempt then froze when the player completed the approach
that should activate the new prompt. A useful GDB trace could not initially be
collected because visible Pokemon continued walking or despawned while the
debugger commands were being prepared. D11-A.2 therefore temporarily added a
deterministic Route 2 profile without rewriting either encounter record:
`forcedSpecies` selected Caterpie after the ordinary level roll, the active cap
was one, movement ranges were zero, and lifetime zero meant infinite. This
produced one stationary Caterpie whose validated heart reaction remained
available while GDB was attached.

The deterministic scene exposed two separate debugging lessons. A conditional
breakpoint on the shared `FieldEffect_Create()` entry was unsafe because
Caterpie's normal heart reached the same function first; melonDS/GDB resumed
that rejected hit at PC zero. The reliable trace instead used the unique
D11-A.2 call site at `0x023C9CCC`, followed by the shared constructor entry at
`0x021F1620` and reaction initializer at `0x02203BB4`.

That focused trace proved that reaction `14`, the extended table pointers, pair
`{0xA9, 0x96}`, position, manager, and BTX member `169` were all valid. The
initializer then entered the ARM9 Data Abort loop at `0xFFFF0104`; abort LR
`0x0205F254` identified the faulting call at `0x0205F24C`,
`MapObject_GetID()`. Disassembly of vanilla wrapper `ov01_02203A48` revealed
the incorrect assumption: it passes a three-word owner record containing the
field-effect manager, module pointer, and real map object. The experimental
code had passed the private two-word module directly, so the constructor read
the following null state field as its map object and invoked
`MapObject_GetID(NULL)`.

D11-A.2 now keeps the private eight-byte module but passes a separate
three-word owner containing the player map object. Explicit destruction leaves
that record alive until the vanilla cleanup callback returns; natural
completion and map cleanup then clear both records. Do not reduce follower
reaction ownership to the two-word module again: the constructor itself needs
the third map-object word even though completion is signaled through the
module.

The corrected runtime gate succeeded in melonDS. Michele confirmed that the
dedicated `R` prompt appears, plays its animation, completes without freezing,
and appears again after leaving and returning to the actionable position. The
temporary `forcedSpecies` field and infinite-lifetime interpretation have now
been removed from both configuration and runtime. Route 2 again uses its real
encounter species and its previously validated D9B profile: two active slots,
`60/120/480`-frame timing, land/water movement ranges `1/0`, and terrain weight
`3:1`. Caterpie's stationary species behavior and heart remain intentional D10
features rather than diagnostic map overrides.

The broader regression gate remains:

1. approach a managed Pokemon without pressing `R`: one `R` pulse appears only
   after the player has finished the adjacent facing step;
2. keep standing in the same position: the prompt must finish without looping
   or suppressing Pokemon hearts/emotes;
3. move or let the Pokemon move out of the actionable tile while the prompt is
   active: it must disappear safely, then replay once after eligibility is
   reacquired;
4. press or spam `R` while approaching: the prompt and existing 18-frame input
   buffer must converge on exactly one ambush, correct species/shiny identity,
   message, and omniboost;
5. use ordinary directional contact while the prompt is visible: the target
   disappears once and the normal, non-ambush battle path remains intact;
6. test multiple visible Pokemon, a simultaneous Caterpie heart, timed
   despawn, menu/script entry, map change, battle return, and player loss for
   freezes, stale prompts, missing reactions, or delayed battles.

## Next Milestones After Success

1. Robust terrain families for buildings and special encounter methods.
2. Complete spawn identity with PID and gender, then replace the diagnostic
   shiny rate with final configurable odds.
3. Tune D11-A.1's validated short buffered `R` input window after D11-A.2
   prompt feedback.
4. Adaptive movement for narrow water and irregular terrain.
5. Extend the species profiles with chase, flee, and dedicated movement
   sequences after D10-A.2 notification and cleanup validation.
6. Add D11-B's configurable ambush capture multiplier now that D11-A is stable.
7. Configurable contact outcomes such as battle, remove-only minigame, or a
   custom script callback.
8. An external editor that writes validated behavior/density tables.

The Stage H, Stage I-A, and Stage I-B D1/D2/D2.6 melonDS gates have succeeded.
Field locking, literal `WildBattleSp`, pre-collision removal, immediate target
movement, partner settling, and cancellation of delayed battles are confirmed.
D3A exposed an invalid special-variable write; D3A.1 used the project's explicit
`>= 0x8000` writer but reproduced the failure. D3A.2 passed after creating script
context 2027 before writing its special variables. D3B now carries a forced 50%
shiny bit correctly into battle but exposed vanilla's object-ID palette gate.
D3B.1 extended that gate and was confirmed present in the built overlay, but did
not alter runtime palettes. D3B.2 also failed after explicitly redrawing the
object once its runtime identity was complete. The subsequent GDB trace proved
that this call never re-entered palette selection and exposed the correct
vanilla rebind API. D3B.3 used that API but also failed visually; progress is
no longer blocked because the focused three-function trace showed the rebind,
managed validator, and loader entry all succeeding. It also exposed the
loader's duplicate vanilla ID gate. D3B.4 neutralizes only that final gate and
has now succeeded in melonDS, with only the documented one-frame normal-palette
flash before the shiny rebind. D4 enabled the existing timers as a three-slot,
staggered spawn system and has succeeded in melonDS, including battles and map
reset. D5 restored vanilla wild-battle loss handling and succeeded with a normal
Pokemon Center return. D6's immediate shiny-only spawn sound attempt was silent;
GDB first isolated a creation/rebind timing problem; D6.1 deferred the one-shot
by one field update without replaying it during reconciliation. A delayed
substitution with sound 1500 then succeeded, isolating the remaining silence to
KIRAN not being loaded by the normal field sound set. D6.2 attempted an explicit
full load, but GDB measured a zero return value. SDAT inspection showed that
KIRAN depends on the battle bank. D6.3 therefore uses field-bank PL_KIRAKIRA and
loads only its SSEQ before playback. Its initial freeze was isolated by GDB to a
  missing `LONG_CALL` ARM/Thumb interworking attribute. D6.3.1 corrected both
  declaration and definition and succeeded in melonDS: PL_KIRAKIRA now plays
  once at shiny spawn without disrupting the field. D6.4 is retained only as a
  future private-bank experiment for the exact REAPOKE cue; local SDAT inspection
  confirms that it needs only program 96 and battle wave 13, for an estimated
  2.1 KB private payload. D7 calls the vanilla `seed_kira` field effect once
  after each shiny object's delayed cue and has succeeded in melonDS with the
  expected visual and audio result. D8 initializes the two-bit custom/shiny
  palette contract through vanilla's parameterized constructor and removes the
  post-creation sprite rebind. Its primary runtime goal has succeeded in melonDS:
  shiny Pokemon use the correct palette from their first visible frame. D9A
  then decoupled visible-table availability from the classic rate fields and
  succeeded in Route 2: grass is OW-only, while water supports both random and
  OW encounters. D9B moves density, timing, lifetime, movement ranges, and
  terrain preference into a separate per-map table while retaining a clamped
  three-slot structural ceiling. Its Route 2 diagnostic profile has succeeded:
  cap, timing, movement, and terrain selection matched the configured values.
  D10-A adds a separate per-species behavior table and reuses vanilla held
  movements for one-shot head notifications. Its first runtime test validated
  stationary Caterpie but proved that command 103 displays `!!`, not the `?`
  suggested by the decomp macro, and that Route 2 south does not contain
  Pidgey. D10-A.1 therefore keeps Caterpie as the stationary `!!` diagnostic
  and uses the route's Weedle as the wandering `!` diagnostic. Its runtime test
  showed that both objects moved before their icon but remained held afterward;
  unlisted species and map reset behaved normally. D10-A.2 now mirrors the
  missing vanilla completion/release half of the held-movement lifecycle. Its
  corrected runtime test succeeded: Caterpie stayed stationary, Weedle resumed
  walking after `!`, and no regression was reported. D10-B research then found
  the separate 14-entry follower reaction system, including heart, five generic
  faces, music, question, surprise, sweat, troubled, poison, silence, and idea
  effects. Because vanilla allows one such effect at a time and ties it to a
  live map object, D10-B.1 adds explicit single-owner lifetime handling and
  enables only Caterpie's heart for the first runtime gate. The focused runtime
  test succeeded: Caterpie showed the heart and Weedle retained `!`. D10-B.2
  temporarily made both Route 2 encounter records Caterpie-only and cycled
  their spawns through all 14 reaction indices. The focused gallery test also
  succeeded: the sequence ran from `0` through `13` and wrapped to heart exactly
  as designed. D10-B.3 restores Route 2's real species and Surf content and
  removes the automatic cycle while retaining the reusable reaction enum,
  queue, per-slot state, and Caterpie/Weedle profiles. Its focused runtime test
  succeeded with the system working as before. D11 is staged as an ambush
  system: D11-A's adjacent input, battle messaging, and omniboost succeeded in
  melonDS. D11-A.1's 18-frame new-press buffer also succeeded, with some
  approaches still requiring minimum precision. D11-A.2 now adds a separate
  one-shot player prompt, a 4bpp two-frame `R` asset, an appended field-effect
  archive member, and a 15th resource pair without occupying Pokemon reaction
  module `0x12`; its corrected three-word owner contract and animated replay
  gate have succeeded in melonDS. D11-B
  independently adds a configurable capture multiplier. Names for the
  five generic faces, the extended reaction lifecycle matrix, and real Nintendo
  DS validation remain mandatory before the system is considered release-ready
  or promoted out of the experiment.
