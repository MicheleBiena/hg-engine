# Upstream merge investigation — November 2026

**Cleanup, 2026-11-23:** the temporary `.merge-upstream` worktree and its
intermediate ROMs and diagnostic scripts have been removed after the merge.
Mentions of those paths below describe historical steps. The tested ROM is
`test-merge-2026-11.nds`, the corrected build input is
`rom-merge-fixed-v3.nds`, and the Route 4 diagnostic save is preserved as
`salvataggi/test-percorso-4-pre-lotta.sav`. The original `rom.nds`, `test.sav`,
`test.mch`, and the local `data/Encounters.c` edits are preserved.

This document records the investigation and completed merge. The comparison uses local
`cb65be2f2`, its upstream merge base `dacca858e`, and upstream `b578c9906`.
Michele confirmed that starting a new game is acceptable; preserving existing
save files is therefore not a requirement for this merge.

## Form data

Comparing `data/PokeFormDataTbl.c` in the local and upstream revisions found:

- Upstream swaps Darmanitan's Galarian and Zen Mode form slots, changes the
  Alcremie forms, and combines the two Zygarde Complete entries into one.
- Local Meowstic Shadow remains the fourth form. Upstream has only the first
  three entries. Keep Shadow at form 4 when combining the tables.
- Local Kecleon Alt and Sinfae Shadow are absent from upstream's form table
  and have been retained. Michele chose to follow upstream and remove the five
  additional Revavroom forms.
- Upstream adds entries for Arceus, Burmy, Deoxys, Giratina, Pichu, Rotom,
  Shaymin, Unown and Wormadam. Its `PokeOtherFormMonsNoGet` also changes to
  use the form table instead of several hard-coded special cases, so retain
  those entries and review the associated sprite and icon changes together.

These are differences in source tables, not proof that every affected form is
used by this project. Search scripts, trainers and external DSPRE data before
changing any existing references. `data/Encounters.c` currently uses Kecleon
form 1 and had local user edits that were preserved and later committed.

## Overworlds and generated graphics

Keep `MON_OVERWORLD_TAG_START` at 1050, as documented in `LEFTOFF.md`. The
upstream merge changes species/form constants and overworld generation; numeric
event references must be compared against the actual resulting table, even if
the tag base stays unchanged. Preserve local custom followers and the
`get_mon_ow_tag` handling for Meowstic Shadow. Keep padding for forms without
overworlds when adapting the graphics generator.

On 2026-11-19 Michele extracted the ROM with DSPRE. The new extraction is in
`rom_DSPRE_contents/unpacked/eventFiles`; it replaces the earlier instruction
to use `test_DSPRE_contents`. All 493 event files parsed with the upstream event
format, containing 2,690 object events. Comparing the old checkout's species
tags with the proposed merged species tags found two object references whose
meaning changes:

| Event file | Object ID | Species | Old tag | Proposed tag |
| --- | ---: | --- | ---: | ---: |
| `0009` | 7 | Pikachu Partner | 2355 | 2354 |
| `0047` | 9 | Kecleon Alt | 2531 | 2584 |

The other object references in the Pokémon follower range map to the same
species in the old and merged source tables. Michele confirmed in DSPRE that
the two objects have the expected appearances, including Kecleon Alt at 2531.
Copies with only the two tag fields updated are prepared in
`.merge-upstream/merge-event-preview/0009` and
`.merge-upstream/merge-event-preview/0047`. The
original extracted files have not been changed. Apply these copies only after
checking their source files have not changed, and make sure DSPRE uses the
updated events when rebuilding the ROM. Source SHA-256 at analysis time:

- `0009`: `f6d9323c0485825ebd55ec71203302a1da64836f8397c1172fbff34a2344ab21`
- `0047`: `3b318b34fe08a2e5227c1f1060427c5e3afb8464f7412bcdce3521e938ab7beb`

The direct fixed-tag mappings used by the events below tag 1050 also showed no
source-level changes between these two tables.

A disposable ROM was prepared as `.merge-upstream/rom-merge-test.nds` using
`merge-event-preview/prepare_rom.py`. Before modifying the two archive members,
the script verifies that they match the extracted DSPRE events and their recorded
SHA-256 hashes. It then reopens the saved ROM and checks all 493 event members
and all filesystem files against the intended result. ARM9, ARM7, both overlay
tables, banner, game code and CPU entry/load addresses also matched the original
when read with ndspy. The ROM was repacked, so physical offsets and file size
changed; boot and in-game validation are still required. The original ROM and
DSPRE files were not modified. `BUILD_DUMPED_EVENTDATA` is disabled, so the
current build configuration should retain the patched event archive.

## Integration sequence

1. Resolve species/form constants, the form tables and all local custom data
   together with upstream's form changes. Compare every form index and check
   that corresponding sprite and follower assets exist.
2. Integrate the sprite generator and regenerate its makefile only after the
   combined constants and assets are consistent. Check its output and the
   battle-only overworld padding.
3. Compare old and new numeric overworld mappings against the current DSPRE
   events; migrate references where needed and retain the 1050 tag base.
4. Resolve the remaining code, battle scripts, learnsets and build changes.
   Preserve trainer text escaping described in `LEFTOFF.md`.
5. Run focused validations, then have Michele run the full build per the local
   workflow. Smoke-test boot, outdoor maps, DSPRE NPCs, custom forms/followers,
   trainer dialogue and representative battles before treating the merge as
   validated.

The initial `git merge --no-commit` produced 15 conflicted paths and was
aborted. A second merge is in progress in the separate Git worktree at
`.merge-upstream`; it is not ready to merge into main. It was recreated outside
`build`, and its staged Git tree was verified identical to the earlier worktree
(`5b0f29095d6fb14375e46643ed7ba68517656b0f`). The earlier worktree has been
removed, so cleaning the main checkout's `build` will not delete this copy.
The user's unstaged `data/Encounters.c` edits were copied to the new worktree
as unstaged changes; they have not been included in the staged merge index.
Recheck the two copies before building or transferring the merge if either is
edited subsequently.

In that worktree, all 15 Git conflicts have been resolved and staged. The
species and sprite-offset tables use upstream data plus the seven local
species/form entries. The learnsets use upstream data plus the five local
learnsets. The local portable-PC flag names were preserved as aliases in
upstream's new `asm/include/flags.inc`. Sprite rules were regenerated with the
local battle-only padding support.

Basic checks found no duplicate designated species entries or undefined species
constants in the reviewed tables, and all 12,314 generated sprite rule source
references exist. The learnset generator produced all four output tables in a
temporary directory, including the local species/form entries; trainer
validation passed for 738 trainers and 1,797 party Pokémon. The machine move
description updater also completed a dry run. A compiled trainer data
generator produced 1,771 raw messages, matching 1,771 map entries and 1,771
concatenated lines; no raw message contained literal line-control characters.
The ARM compiler accepted syntax-only checks on all 53 changed project C files
outside battle-test fixtures, including the species/form tables, `src/pokemon.c`
and the overworld table.

Upstream defined `DISABLE_END_OF_TURN_WEATHER_MESSAGE` unconditionally in
`battle_constants.h`, overriding the setting in `config.h`. The merge removes
that duplicate and includes `config.h` in the weather subscript. Preprocessing
with the setting both enabled and disabled confirmed that it selects the
expected script path. The project's current setting remains enabled.

The worktree's `nitrogfx` submodule has been initialized at the recorded
revision. Its Git link uses a relative path so both Windows Git and WSL Git can
find the worktree. Cargo was absent from the checked WSL PATH; a temporary Rust
toolchain was used to build upstream's pinned `dsrom` revision
(`3bfef542191764df2afa39254bbf18f68c621d22`), and the resulting binary was
copied to `tools/dsrom` in the new worktree. The temporary Rust toolchain was
removed along with the old worktree. The worktree's isolated `.venv`
has the upstream Python requirements and `pip check` passed. `make -q` parsed
the Makefile with the trial ROM. Michele ran a full build, producing `test.nds`;
the battle regression described below was found afterward. For the next build,
use `make -j12 ROMNAME=rom-merge-fixed-v3.nds` from `.merge-upstream`, after
finishing the obsolete-patch audit. It produces `test.nds` in the worktree.

No merge commit exists. These checks do not establish build or runtime
compatibility. The event changes above must still be
applied to the correct ROM and checked before integration can be considered
validated.

## Battle investigation

Michele reported a trainer double battle freezing after the Pokémon enter and
before the command menu appears. The built `test.nds` contains both updated
event members and the trainer text counts match. Upstream introduces a hook at
`0x02248848` for command selection; its overlay 152 was confirmed in the built
ROM, with the expected code and load address. This hook is a hypothesis, not a
confirmed cause.

`test-menu-diagnostico.nds` is an A/B diagnostic copy of `test.nds` created by
`merge-event-preview/prepare_menu_diagnostic.py`: only the eight bytes at that
hook were restored from the source ROM. The file's SHA-256 is
`012532859ac966e5467d10d6a3b238b86a1b5710de9c966bdb78b88bdfcd04e1`.
It is not a proposed fix: other upstream battle changes remain active. Compare
the same trainer battle, party, save copy and emulator settings in both ROMs;
also compare a single trainer battle. Do not overwrite the user's save.

Michele tested the diagnostic ROM and reported the same freeze, including the
music stopping. The observed encounter was a double battle against one trainer;
the available trainers in this ROM use double battles. Thus restoring this one
hook alone did not resolve the issue. Check whether the test was started from a
normal save before battle or from an emulator save state before interpreting the
result further; the exact trainer and team are also useful for reproduction.

Michele confirmed the same issue on multiple trainers, that the old version
worked, and that the test started from a normal save. With a copy of his save
near the Route 4 trainer, DeSmuME reproduced the freeze. Execution tracing showed
the old `ServerDoTypeCalcMod` hook at `0x02251D28` still present in the input
ROM, jumping into unrelated newly linked code; the ARM9 then reached an invalid
instruction at `0x02251FB8`. Upstream removed that hook, but the project's
`rom.nds` was already patched, so the build left the old trampoline in place.

Michele supplied `C:/Users/Michele/Documents/hg-engine/rom.nds`; its SHA-1 is
`4fcded0e2713dc03929845de631d0932ea2b5a37`, matching the public US HeartGold
reference hash. The original 24-byte prologue matches the historical
[pokeheartgold disassembly](https://github.com/pret/pokeheartgold/blob/77a632e01831822a771760d1afdbfbcd7d3bd96b/asm/overlay_12_0224E4FC.s).
Comparing removed upstream patches also found the obsolete U-turn hook at
`0x02257FA0` and Encore byte replacement at `0x02240C66` still in the input. A
broader scan found an older Metronome hook at `0x022408AC`, removed before the
last upstream merge. The current Metronome function has its own entry hook, so
the old interior hook may be unreachable, but it was restored for safety.

`merge-event-preview/restore_old_hooks.py` creates `rom-merge-fixed-v3.nds`
and `test-hook-ripristinati-v3.nds` as separate copies with these four regions
restored from the verified clean ROM. The modified game ROM was tested from a
normal save on Route 4 in DeSmuME: the double trainer battle reached the move
menu and proceeded through both player and enemy moves, with no initial freeze.
The paired `test-hook-ripristinati-v3.sav` is a copy of Michele's diagnostic
save. Michele confirmed that v3 works in his emulator. The earlier v2 also
corrected the reproduced freeze; it lacks only the Metronome restoration.
These results are not yet proof that all old
patch remnants or other battle regressions have been eliminated. Future builds
must use the corrected input ROM rather than `rom-merge-test.nds`.

The four restoration entries were also added to the staged `bytereplacement`
file, which the build applies before installing current hooks. All bytes were
checked against the verified clean ROM, and `scripts/make.py`'s actual
`install()` applied all four correctly to an isolated overlay fixture. All four
replacement byte sequences were checked against the clean ROM. This keeps
these specific obsolete patches from surviving future builds even when the
project's already-patched input ROM is used. The corrected input ROM remains the
preferred explicit basis for the next trial build.

On 2026-11-20 the v3 automated test continued for multiple turns using the
Route 4 save. Both the v3 input ROM and the v3 diagnostic output were checked
against the clean ROM at all four restored regions and against the two reviewed
event files. The v3 diagnostic ROM has SHA-256
`674f08c62475378c37927f821f6a10eb74737ecc110eb6abf5584c92cad485a5`.
Michele confirmed that v3 works in his emulator. A complete rebuild from
`rom-merge-fixed-v3.nds` with the staged restorations is still pending.

As a limited audit, the v3 ROM's ARM9 and all 129 original ARM9 overlays were
scanned for modified hook-like trampolines targeting engine memory. All matched
current entries in `hooks`. This pattern scan cannot detect every kind of stale
patch or prove runtime correctness.

## Battle menu performance investigation

Michele reported a consistent pause when the lower battle menu appears. In an
automated Route 4 battle with v3, the upstream selection wrapper was called 229
times and loaded and unloaded overlay 152 on every call. The selection function
has been moved into the already loaded battle overlay, retaining its upstream
logic; the now-unused individual source, linker file and overlay constant were
removed. ARM compilation and a focused link succeeded; the linked battle overlay
used 77,820 of 81,920 bytes. A full rebuild is still required.

For A/B testing without a full rebuild, `test-menu-performance.nds` contains the
same selection routine linked into unused space in the existing battle overlay,
with a direct hook. `test-menu-performance.sav` is an independent copy of the
Route 4 save. In the automated battle, the menu routine ran 237 times with zero
loads of overlay 152 and the battle proceeded through multiple turns. This ROM is
an experimental binary patch, not the final build from the moved source. Its
SHA-256 is `43b86c59fb3bd968eed7590c70287678e8df2e714c27838e32848c73c8a1ad7d`.
Michele later reported that this diagnostic still pauses in melonDS.

On 2026-11-21 Michele reported that `test-menu-performance.nds` still pauses
each time Fight appears in melonDS. In the same saved double battle, DeSmuME
tracing measured 68 frames between the first enemy's command-selection request
and the player's request in the old ROM, versus 220 in the menu-only diagnostic.
During that interval the latter made 1,436 NARC reads of ability flags (archive
28, member 19); the old ROM made none. Loading the same 640-byte ability flag
table directly from the battle overlay reduced the interval to 98 frames and
eliminated those reads in the diagnostic. Both versions still loaded the damage
calculation overlay 138 a total of 86 times during that interval. These are
emulated-frame measurements for this encounter, not a guarantee of melonDS
timing or other battle performance.

The staged `src/battle/ability.c` includes the canonical
`data/AbilityFlags.c` table in the battle overlay and returns its entries
directly, preserving the existing invalid-ability behavior. The compiler's
dependency file tracks the table source; the compiled 640 bytes match the
generated NARC member exactly. ARM compilation and a focused link of the menu
and ability changes succeeded; 78,436 of 81,920 battle overlay bytes were used.

`test-menu-ability-cache.nds` is a binary diagnostic with both menu and ability
optimizations; its SHA-256 is
`766d52de15f9107aefa730ab515865863e08c9a02abe0e5c99e67cfa176f1fd2`.
`test-menu-ability-cache.sav` is a separate copy of the Route 4 save. DeSmuME
progressed through multiple turns, but Michele still needs to compare it in
melonDS. A complete rebuild from the staged sources remains necessary.

A second experimental binary, `test-menu-ability-message.nds`, builds on the
ability-cache diagnostic and moves the existing message-buffer implementation
into unused battle-overlay space, bypassing overlay 143 and the accompanying
unload/reload of overlay 6. The source move has NOT been staged: the diagnostic
is intended to establish whether this additional change is worthwhile and safe.
A DeSmuME run reached repeated command/target menus across multiple turns; this
is not a complete battle regression test. Its paired `.sav` is an independent
Route 4 save. Michele still needs to compare both diagnostics in melonDS.

On 2026-11-21 Michele reported in melonDS that the ability-cache diagnostic
improves responsiveness further but still has several frames of input lag; the
message-buffer diagnostic behaves similarly. The message-buffer source move
therefore remains experimental and unstaged.

Upstream history: commit cb2a1dd2e (2026-08-18, `ability flags in
codetables`) introduced GetAbilityFlags' NARC read and replaced a direct
Mold Breaker switch with a flag lookup. Commit 1ab222300 (2026-11-14, merged
in PR #1051 on Nov 16) moved SelectionScreenInput to an individually loaded
overlay. Neither is an ancestor of the pre-merge project HEAD; both are
ancestors of the selected upstream merge. Our traces and A/B results implicate
these changes in observed overhead, but do not prove the remaining input lag's
cause or exclude local effects.

Upstream issue #1017 reports directional keys failing in the Fight move menu
with melonDS JIT enabled; this is a different symptom and no linked PR/branch
was listed when checked. Issue #417 documents disabling branch optimizations
or JIT as a workaround for its related D-pad problem. The public PR listing
available during this check was cached and showed no obvious fix for the
measured menu latency, so its absence cannot be established conclusively.

Michele clarified that the remaining small input/movement hitches are confined
to the battle HUD; the Fight button now appears quickly. JIT on vs off in
melonDS made no perceptible difference, and the pre-merge ROM felt smoother.
In a DeSmuME comparison of that pre-merge ROM and the ability-cache diagnostic,
one scripted right-arrow press in the move selection screen changed the red
selection indicator at the same sampled frame in both. For 180 frames with the
command menu open and no input, the instrumented overlay-load and NARC-read
functions were not called in either build. These limited observations do not
reproduce or rule out the intermittent hitches in melonDS; no cause or fix for
the remaining issue has been established.

Michele reports the HUD hitches in the two-Dedenne battle are more noticeable
from turn two. A scripted DeSmuME comparison reached the second player command
request in both the pre-merge ROM and ability-cache ROM, entered the move menu,
and pressed right. In both runs the selection indicator changed in the same
sampled frame (frame 68 after the scripted sequence began; the press started at
frame 65). The preceding actions involved random battle outcomes, so the exact
battle states differed; this single input does not reproduce or exclude the
intermittent melonDS behavior.

Michele clarified that stuttering occurs as the main Fight/Bag/Run menu appears
and he presses A or moves toward Bag/Run. A second-turn DeSmuME trace showed
the player's menu request can precede enemy command requests; during the first
80 frames after Fight became visible, overlay 138 (damage calculation) was
loaded 84 times in one old-ROM run and 79 times in one ability-cache run.
Battle states differed, and these events alone do not prove the cause.

The disposable `test-menu-ai-prima.nds` starts from ability-cache and patches
the diagnostic selection function to make player command selection wait for
enemy command selection on subsequent turns, as it already does on turn one.
In one DeSmuME run both enemy command requests preceded the second-turn player
request and zero overlay 138 loads occurred during the first 80 frames after
Fight appeared. A scripted battle advanced through multiple turns. This changes
battle command timing and may delay menu appearance; it is an experiment, not
a fully verified fix. The paired save is an independent copy.

Michele confirmed `test-menu-ai-prima.nds` works without the perceived hitch.
A later diagnostic used that sequencing only in local trainer
double battles, excluding link, multi and Battle Frontier. Other battle types
retain upstream timing. Focused ARM compilation and linking succeeded: text and
data occupy 78,456 of 81,920 battle-overlay bytes. A scoped diagnostic ROM,
`test-menu-ai-trainer.nds`, was built with paired independent save. In one
DeSmuME run of the Route 4 battle, the enemy commands completed before the
second-turn player menu and no overlay 138 loads were observed during the first
80 frames after Fight appeared. Battle timing changes and edge cases still need regression testing.

Michele subsequently reported that the scoped diagnostic again delayed Fight
appearing. The AI-first sequencing was removed from the staged source because
it moves the delay rather than eliminating it; ability-table and selection
overlay optimizations remain staged. Two additional binary-only experiments,
short-circuiting Unnerve checks for non-berries and skipping weight calculation
for non-weight-based moves, each retained the same 98-frame AI interval in the
measured encounter (baseline scoped ROM also 98 frames). Neither was staged.
During the same interval both old and optimized builds loaded damage overlay 138
86 times: in one run the old ROM spread those loads over 44 frames, while the
new ROM spread them over 68 frames. This association needs further analysis;
it does not establish that disk loading alone causes the slowdown.

A controlled DeSmuME experiment reused overlay 138 only during the first AI
selection interval, with no other overlay loads in that interval. That reduced
loads from 86 to 1 and the interval from 98 to 49 frames. This establishes a
meaningful loading cost in the measured encounter, not universal correctness
of keeping an overlay resident.

The binary-only `test-menu-overlay-cache.nds` prototypes a broader overlay
manager: it reuses overlay 138, evicts it when idle and a conflicting overlay
needs its area, and cleans it up when the battle extension unloads; while its
code is executing, it will not evict it. It also retains the scoped AI-first
selection experiment and the ability cache. The paired save is independent.
A DeSmuME run measured 51 frames and 1 overlay-138 load in the first AI
interval, and reached multiple turns with other overlays being loaded. This is
a provisional binary experiment; it has NOT been integrated into maintained
source, nor does this limited test establish correctness for all battle modes,
conflicts, or transitions. Michele should evaluate responsiveness and report
any glitches or freezes.

## Merge preparation, 2026-11-23

Michele reported that `test-menu-overlay-cache.nds` feels close to the original
game, with a small remaining pause before Fight that is acceptable for now.
The tested overlay reuse and scoped local trainer-double command ordering have
now been implemented in the staged merge sources. The damage overlay stays
resident between calculations, is not evicted while in use, is released before
a conflicting overlay loads, and is cleaned up with the battle extension.
This is a change to shared overlay management, so the successful diagnostic is
not a substitute for testing a freshly built ROM across battle transitions.

Focused ARM compilation with warnings treated as errors and linking both the
primary and battle overlays succeeded. A host-side test of the actual overlay
manager (`tests/overlay_cache.c`) covers reuse, eviction, nested in-use guards
and battle cleanup. No full build was run by Codex, in keeping with the local
workflow. `upstream/main` was checked on 2026-11-23 and still points at
`b578c99069f93e419071ec58a1d9399d6e1f3051`.

The worktree's previously absent `rom.nds` is now a copy of
`rom-merge-fixed-v3.nds`, SHA-256
`01f8fc9e7be5f160fb91ed615e7ecf7a5ac03688a65f73420ed57c6c37e17c1f`.
Both corrected event files and all four restored hook regions were checked
against the reviewed event previews and clean ROM respectively. Its timestamp
is newer than `base/arm9.bin`, so the project's make rule will re-extract the
generated base data from this input. The original main-checkout ROM is intact.

Next Michele should run `make -j12` in the `.merge-upstream` worktree, without
`make clean`; then check the resulting ROM, trainer-text counts, events, boot,
battles including Bag/Pokemon/return to overworld, and custom followers. The
At that stage the merge remained uncommitted pending the full build and smoke tests. The preexisting
`data/Encounters.c` edit was kept unstaged and preserved at that point.

`git diff --cached --check` reports whitespace in 36 files, all byte-identical
to the chosen upstream version; the focused check of the locally changed overlay
and battle files passes. No whitespace-only edits were made to upstream files.

## Merge completion

Michele built the worktree on 2026-11-23 and reported that `test.nds` works.
The resulting archive contains the reviewed event 0009 and 0047, and trainer
text files, map entries and raw text lines each number 1,771. Merge commit
`0ba889f85fbaf14cf46604f1d7f9176055990d69` has parents `cb65be2f2` and
`b578c9906` and is now on main. The pre-existing unstaged `data/Encounters.c`
was restored byte-for-byte (Git blob hash `04345221a2184414a0b52bdca50e9bbda14e8b01`).
It was subsequently committed, and the temporary backup was removed during cleanup.
A copy of the tested ROM is `test-merge-2026-11.nds` (SHA-256
`4e5447d838e89137ff4aaa6d34e7073891195dd6a954b8df728137a0025d6d46`).
A copy of the tested input is `rom-merge-fixed-v3.nds` in the main checkout;
the original `rom.nds` was not overwritten. Future builds must select the
corrected input as documented in `LEFTOFF.md`. The reported smoke test does
not establish all battle types, special abilities, map events or follower
assets are correct; additional in-game regression remains appropriate.

## Encounter edits and final cleanup

The previously uncommitted encounter tables are now committed. They affect
Rock Tunnel 1F and Routes 1, 2 South, 3, 4 and 8, including changes to land
species, some levels, Route 1 surf and fishing, and Route 2's land swarm.
The merged ROM tested by Michele was built with these edits. The temporary
worktree and its intermediate ROMs were removed; the Route 4 diagnostic save
was retained separately. See `LEFTOFF.md` for the correct input ROM when
building from the main checkout.
