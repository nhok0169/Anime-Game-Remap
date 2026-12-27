# GameView: checking a remap in the game yourself

Until 2026-09-23 every in-game check of a remap went through the maintainer: an agent asked for a
screenshot, a frame dump, or "does it still kink?", and waited. The maintainer's words: *"Im
getting tired, my wish is that when I tell them the remap and some of my mod folder locations,
asset folder locations, etc..., they can automatically go through entire remap pipeline without
me."* [`Tools/GameView`](../../Tools/GameView/README.md) is the part of that which touches the
game. It takes screenshots, sends keyboard and mouse input, reloads 3DMigoto, takes frame dumps and
chooses which mods are loaded.

**Use it instead of asking. The maintainer's stated rule (2026-09-23): "the only time I should
really intervene is at the end when they finished the entire remap, and want my final check."**
Given a remap, the mod folders and the asset folders, the whole pipeline is yours: the downloads,
the fix, testing **every mod of the character in that folder** in game, and documenting the
result in the README and Sphinx. Stop early for only five things: the helper's UAC click (below),
a game login, anything that spends or sends, a decision the guides say is the maintainer's, and the
new download folders once step 1 of the remap pipeline has built them (commit them and stop, so the
maintainer can merge them into GitHub's `master` -- see Creating Remaps' pipeline).
Everything else, including a failed test, is yours to diagnose and retry. **Ask for the final check only once you are
confident the remap is perfect (Creating Remaps' "THE CONFIDENCE GATE", step 14, 2026-12-25).** The final check is one
message, with the evidence (kept screenshots, `pair`s of base vs remap per mod, the warnings that
remain and why). Read the tool's README for the command reference. This file is how to use it well.

**A RE-FIX IS NOT A RELOAD, AND THE GAME WILL HAPPILY SHOW YOU YESTERDAY'S BUILD (2026-10-06).**
Rebuilding and re-running the fix changes the files on disk; 3DMigoto keeps serving what it already
has until `reload`. On 2026-10-06 that cost a round outright: a push was re-aimed from 10.2 cm of
forward lean to 6.4, the mod was re-fixed, the change was reported as ready to look at -- and the
maintainer, looking at the still-resident old buffers, said the braids were pushed forward *even
more*. **Never say a change is ready to look at until a `reload` has run since the last fix**, and
when a report contradicts a measurement, check that the game is showing the build you measured
before doubting the measurement.


## AN ARROW KEY THIS TOOL SENT ARRIVED AS A NUMPAD KEY (fixed 2026-09-27)

`key left`, `key ctrl+left`, `key alt+down` -- every arrow, modified or not -- did **nothing**, in
total silence, while `f7`, `ctrl+f7`, `esc` and `numpad4` all worked. That pattern reads as a broken
MODIFIER and is nothing of the kind.

`sendKeyScan` asks Windows for a key's scan code with `MapVirtualKeyW(vk, MAPVK_VK_TO_VSC_EX)`,
which is documented to put `0xE0` in the high byte for an extended key, and sets
`KEYEVENTF_EXTENDEDKEY` when it sees one. Measured on this machine:

```
VK_LEFT      0x025  MAPVK_VK_TO_VSC 0x004b   MAPVK_VK_TO_VSC_EX 0x004b   extended? False
VK_NUMPAD4   0x064  MAPVK_VK_TO_VSC 0x004b   MAPVK_VK_TO_VSC_EX 0x004b   extended? False
```

It does not report it. **Bare scan `0x4B` is numpad 4** -- the navigation cluster and the numpad
share scan codes and the extended flag is the only thing telling them apart -- so every arrow was
delivered as a numpad press, which is a perfectly valid thing to press and so provokes no error
anywhere. `win32.EXTENDED_VKS` now forces the flag from a table instead of asking the OS.

This matters more than it sounds: **most mod toggles are arrows**. One Chisa mod binds all four, plus
`alt` and `ctrl` variants of each, and none of them could be driven at all.

**The lesson is how it was found, not the table.** Three reasonable-looking readings came first and
all were wrong -- "the modifier is broken", "the hotkey's `condition = $object_detected` is false",
"the mod's toggle is broken by the fix". What settled it was **rebinding the mod's own hotkey** to
one candidate at a time (`VK_F7`, `ctrl VK_F7`, `VK_LEFT`, `ctrl VK_LEFT`, `VK_NUMPAD4`) against a
single unmistakable effect -- blonde gyaru hair against black OG hair, a 67% pixel change -- so each
answer was a yes or a no rather than a judgement. `keyProbe.py` / `chordTry.py` in that session's
scratchpad are the shape of it.

**And before any of that: prove the keypress landed at all.** A diff of two screenshots said 19% of
the head had changed, which read as "the toggle worked"; painting the changed pixels showed every one
was leaves and canopy. When a toggle switches a texture, **paint the two branch files different flat
colours** -- then "did it switch" is a colour, not a statistic.

## Before the first command

1. **Is the game running?** `py -3 main.py status` (from `Tools/GameView`). If not, `launch GIMI`
   / `launch WWMI` starts it the maintainer's way. GIMI uses its own `3DMigoto Loader.exe`, because
   XXMI's injection is blocked by Genshin. The game then sits on its door / login screen: screenshot
   it and click through. A login that asks for a password or a code is the maintainer's to do. Stop
   and ask.
2. **Is the helper running?** `status` says. Genshin runs as administrator, and Windows silently
   drops input a non-elevated process sends to it: `SendInput` reports success and nothing moves.
   Every interactive command is forwarded to the elevated helper, which **the user has to start**:
   `helper start` pops one UAC prompt. The helper lives until logoff or reboot, so that is one click
   per WINDOWS session, not per agent: check `helper status` first and ask only if it is not
   running, at the START of the work. If the prompt goes unanswered, the command fails after 60 s. Ask the maintainer to click it, or to run `helper serve` from an admin terminal. Do not
   look for a way around the prompt. A registered highest-privilege task was proposed for that and
   refused as unrequested persistence.
   **The helper runs under whichever Python started it, and screenshots need Pillow in THAT one**
   (2026-09-29; it happened AGAIN on 2026-10-04 and cost another round trip, so `helper start` now
   REFUSES an interpreter without Pillow and names the fix. If a capture fails with a bare
   `ModuleNotFoundError: No module named 'PIL'` anyway, the helper predates that check: `helper stop`
   then `py -3.9 main.py helper start`. The `helper.json` beside `config.json` in the scratch folder
   -- `status` prints its path -- records which Python a RUNNING helper is on, which is the one
   question `helper status` does not answer.)
   A helper started under the laptop's 3.12, which has no Pillow, drove keys fine and
   failed every capture. Ask for it to be restarted under the Python that has Pillow (`py -3`, 3.9
   there; habit 77 says to check with `py -0`), rather than installing packages into another one.
3. **Is hunting on?** `status` shows `hunting` per importer. `show_original` (F9, which `compare`
   uses) and `analyse_frame` (F8, the dump) only work while it is **1**. WWMI ships `2`
   (soft-off); `dump` toggles it for itself, and `toggle` does it by hand.

4. **Get a turn.** Other agents share this machine, so every command below that touches the game or
   the loaded mods is refused without one. See the next section.

## YOU SHARE THE MACHINE: REGISTER A TASK AND TAKE TURNS (2026-12-22)

Several agents run remaps at once, on the same game or different ones, and there is one keyboard, one
cursor and one foreground window. A scheduler decides who has them. The rules and settings are in
[the tool's README](../../Tools/GameView/README.md) ("Taking turns"). What to do:

```bash
py -3 main.py task register --agent <you> --game WWMI --about "Lynae5 on the skin, studio angles"   # -> T7
py -3 main.py task acquire T7           # exit 75 = not yet: run it again (your place is kept)
py -3 main.py --task T7 <command>       # every command in this guide that touches the game or Mods
py -3 main.py task done T7
```

- **Prepare before you acquire, and look at the results after `done`.** Fix the mods, write the `do`
  sequence and choose the crops first. Reading images, `crop`, `pair` and `log` need no turn. After 3
  minutes without a command, the turn goes to whoever is waiting.
- **You get 10 minutes, then you are switched out if somebody is waiting.** Every command prints the
  time left. Work in units that fit: one mod loaded, reloaded and shot. If the next unit does not fit,
  `task yield`.
- **A job that would be ruined by a switch gets `--estimate`** (at most 25 minutes): a full frame dump,
  or a timed series that must share one camera. Estimate the whole task honestly. A task that runs past
  the limit is cut at 27 minutes, and its agent then loses the right to estimate for a while. Do not add
  an estimate just to get a longer turn: `schedule.log` keeps the time used next to the estimate.
- **Splitting work into small tasks is welcome, and buys no extra time.** Each `done` is a clean place
  to switch. Time is charged to your `--agent` name, so keep the SAME name for all your tasks. A game
  subagent takes its own name, and registers its own task.
- **Leave `--priority` alone** unless the maintainer gave you one.
- **After every `acquire`, read what it printed.** If somebody else had the machine, the game may be on
  another screen, with another character and other toggles. Take a screenshot before any input, and
  `reload` if it says it put your mods back. The same goes for exit code 75 with `CUT`: that command did
  not finish.
- **While you wait, another agent may move your mod out of `Mods/`** (it comes back with your turn). Run
  a fix on a mod only during your turn, or on a copy outside `Mods/`.
- **"Is the game free" is not "may I use it".** The scheduler shares the machine between agents. The
  maintainer is not in the queue, so the rule about asking before you drive the game still stands.
- A script that calls `main.py` itself (`cardSeries.py`, `wwmiOrbit.py`) works unchanged with
  `AGREMAP_GAMEVIEW_TASK=T7` in its environment.
- **`needs a turn` never appears, or `unrecognized arguments: --task`:** that checkout, or the one the helper
  was started from, predates the scheduler. Merge it in, and ask for the helper to be restarted from
  the updated checkout.

## The loop, per mod under test

(With `--task <ID>` on each command that touches the game or `Mods/`.)

```bash
py -3 main.py mods GIMI only CitlaliWhisper5          # park everything else; libraries stay
# ... run the fix on the mod folder (FixRaidenBoss7.py / the prototype) ...
py -3 main.py reload --mod "CitlaliWhisper5"          # F10, awaited; warnings from THIS mod only
py -3 main.py do "key esc; wait 2; ..."               # get the character on screen (recipes below)
py -3 main.py compare --crop 0.3 0.05 0.4 0.9 --space frac --name CitlaliFix
py -3 main.py crop 600 150 300 300 --name face          # look closer, no re-capture
py -3 main.py dump --label CitlaliGothRemap            # only when the picture cannot answer it
py -3 main.py mods GIMI restore                        # ALWAYS, before you finish
```

### Every mod of a character, from a folder the maintainer names

The maintainer expects a remap tested on **all** the character's mods they point you at, not one.
`--from <folder>` loads from that folder, and parking returns each mod to the folder it came from:

```bash
py -3 main.py mods GIMI scan --from "<their folder>"   # every mod folder: .ini count, already fixed?, character hint
py -3 main.py mods GIMI only "<mod 1>" --from "<their folder>"
#   fix it, reload --mod, look (the loop above) ... then the next one:
py -3 main.py mods GIMI only "<mod 2>" --from "<their folder>"   # mod 1 goes back to <their folder>
py -3 main.py mods GIMI restore                                  # at the end: everything where it was
```

- `scan`'s hint is the commonest first word of a mod's `TextureOverride` sections, and it is only
  a guess, because authors name sections after the base character while building on a skin. The fix
  run's own classification decides which mods are the character's.
- **`restore` replays the WHOLE journal, including moves from earlier sessions** (2026-10-04). It is
  not "undo what I did": `mods-journal-GIMI.json` persists, so a restore at the end of your work can
  LOAD a mod somebody parked days ago. One run came back with 33 mods loaded where the session had
  started at 32, the extra being a `Yaoyao5Tri` nobody had touched that day. **Record the loaded set
  before you start** (`mods <IMP> list`) and diff against it afterwards rather than trusting the
  restore, and park anything it resurrected. A folder you deleted by hand is reported as
  `could not undo ... (already moved by hand?)`, which is harmless.
- Moves are renames only. A mod folder on another drive than the importer is refused, because a
  cross-drive move is a copy plus a delete of the maintainer's original.
- The fix edits the mod IN PLACE (backups and `-u` undo are the API's), the maintainer's own way.
  Keep a list of what you fixed so the final report can say, and so an undo is one command per mod
  if they reject it.
- Pick the ORDER by structural axis (Creating Remaps' "choosing test mods by structural axis"): the
  identity mod first, then one mod per shape the fix has to handle.
- **`only X --from F` does not replace a mod named X that is already in `Mods`** (2026-09-29): the
  loaded one stays, and you look at the wrong build without knowing it. Park the loaded one first
  (`only` with another name, or an empty selection), then load from `F`. Check which copy is loaded
  from `reload --mod`'s path, not from its name.
- **`restore` returns to the state when the journal STARTED**, which can include a test copy you
  loaded before an earlier restore. List `Mods` after restoring and park anything of yours that is
  still there.
- **And the journal outlives sessions** (2026-10-05): one `restore` after two moves of mine replayed
  ~90 moves from earlier sessions (every Chisa folder, Lynae5, ...). It came out right only because
  they netted to zero. When you moved only a few folders, undo them with explicit `park` / `load`
  and compare `ls Mods` against the listing you took at the start.
- **`park` sends a mod back to WHEREVER it came from, which can be a dead session's scratch folder**
  (2026-10-13). `park SanhuaExorcist3` moved the maintainer's installed mod to
  `%TEMP%\claude\...\<another session id>\scratchpad\ex\before\SanhuaExorcist3`, because that is
  where an earlier agent had loaded it from, and `load <name>` then could not find it: it is not under
  the importer any more. Nothing is lost -- `mods-journal-<IMP>.json`'s last entries name the exact
  destination, and `load <name> --from <that folder>` puts it back. **Read the park's own output line**
  (it prints the destination) rather than `tail`ing it away, and if a mod you parked is the
  maintainer's live one, put it back by `--from` before you finish.
- **A before/after of a mod's OLD state** is one `load --from`: keep the pristine copy in scratch,
  `park` the updated one, `load <name> --from <scratch>`, `compare`, and `park` it again (it goes back
  to scratch). That pair is what showed the Sanhua hash restoration worked, and that one of the mods
  looked the same either way and so proved nothing.

### Proving a shared-code change in game: the old build against the new (2026-09-29)

When a fix changes shared code, the other characters it touches need an in-game look too (Overview
habit 83). Fix one copy of the mod with the OLD build and one with the NEW build. Stage both on the
importer's drive, e.g. `GIMI\compareFace\old\<mod>` and `...\new\<mod>`, because a cross-drive
folder is refused. Then load each in turn with `only <mod> --from <that folder>`, parking in between,
at the same camera. The outfit shop preview is the best rig for a face or a colour: the base card and
the skin card show the base mod and the remap one click apart. **Also, the character screen keeps
the model's rotation across a reload**, so a drag-to-angle done once holds for both builds. Crop the
part at full resolution from several shots into one strip per build (the idle moves the face), and
compare strips, not single frames. Delete the staged copies, or list them for the maintainer, when
you finish.

Write coordinates in any script you keep with `--space frac`. The window has been 1920x1037,
3440x1382 and 3840 wide in different sessions, and a script in `view` pixels breaks silently when
that changes.

- **`reload --mod` must come back empty, or with warnings you can explain.** It reads the lines
  3DMigoto logged during that reload and attributes each to the section it was parsing, which is
  what the orange overlay text cannot tell you. A new `Unrecognised entry` or `entry outside of
  section` under the mod you just fixed is a bug in the fix, found without a screenshot.
  "Empty" means the line that says **how many sections it parsed**, with a non-zero
  `TextureOverride` count. `NOTHING WAS CHECKED` is not empty, and neither is a `NOTE` about
  `namespace` .ini files, whose sections `--mod` cannot attribute. A `Duplicate TextureOverride
  hash` is listed under every section 3DMigoto names for it. For a fix that writes a second
  `...RemapFix1.ini` next to the original, expect it under both files: that is a real double
  match to explain, not noise. (Until 2026-09-23 the wait could stop while 3DMigoto was loading
  Resource files, and five Charlotte mods came back "empty" with these warnings in the log.)
  **If the orange overlay shows warnings the command did not, suspect the tool first** and grep
  `d3d11_log.txt` after the last `Reloading d3dx.ini`: a branch without the 2026-09-23 fix said
  "no warnings" for `CharlotteHurlock2` over 47 real ones.
- **`compare` is the default picture.** It is the same frame with mods and with every mod off
  (F9 held): same pose, camera and light. For a REMAP, "mods off" is the target's own skin, which is the
  baseline for "did the mod replace everything it should". What it does **not** give you is the
  source mod on its source character. Take that as its own screenshot, using the same camera
  recipe with the source character, and put the two together with `pair`.
- **Crop before you conclude.** A 1568 px view of a 3440 px ultrawide frame loses the detail most
  symptoms live in: a seam, a kink at the elbow, a speckled texture. `crop` re-reads the
  full-resolution shot.
- **Dump only when the picture cannot answer.** A GIMI dump is ~4 GB and 90 s. `--options "dump_ib
  txt"` (or any `analyse_options`) makes a small one for a narrow question, and the tool restores
  `d3dx.ini` byte-for-byte. **`--options "log"` writes only `log.txt` (every draw's shaders, buffers and texture
  hashes) and small `.dsc` files: ~1-2.5 MB, which is what makes an OVERWORLD dump safe on WuWa** (2026-11-12: four
  such dumps of Changli standing in the field, no hang; it is enough for `wwmiUpdateRows.py` and any draw table, not
  for asset extraction). Label every dump the maintainer's way (`FrameAnalysis-<What>-<time>`),
  and **never dump a character with a mod of that character installed** when the dump is for asset
  extraction: see [Vertex Group Remaps](../VGRemaps/CLAUDE.md). `mods ... only` with an empty
  selection is how you get there, and `mods ... restore` is how you come back.
- **TAKE THE DUMP FROM THE CHARACTER MENU, NOT THE OVERWORLD (the maintainer's rule, 2026-09-30;
  BOTH GAMES).** The character / Resonator screen draws the character and almost nothing else, and
  a frame dump holds *everything on screen*. The overworld does not just cost disk: it is the
  reason for two failures this repo has already paid for.
  - **It can kill the game.** ChisaParfait standing in an overworld field at WuWa 3.7 dumped
    **36857 files, 9.8 GB, 558 draw calls**, and the game was gone by the next command.
  - **An unrelated object aborts the extraction.** `wwmiExtractDump.py` runs WWMI Tools' own
    extractor, which walks *every* vb0 object in the dump and raises on the first one whose
    skeleton buffer is shorter than its highest blend index -- an NPC, a prop, a creature. The
    message names neither the object nor its hash (`skeleton of Component_0 has only 43 bones,
    while there are 83 VGs declared`), so a dump whose own character is perfectly readable looks
    exactly like a dump that is unusable.
  - And it is the same reason a register read off an overworld dump may belong to a passer-by
    rather than to the character -- Creating Remaps' "A REGISTER A DRAW INHERITED MAY BELONG TO A
    DIFFERENT CHARACTER ENTIRELY", which cost an in-game round on a yellow kimono.
  The character menu also shows the model close and lit, which is what streams its textures in at
  full size -- the other half of the LOD-bias trap in [Vertex Group Remaps](../VGRemaps/CLAUDE.md).
- **A texture that looks unchanged may be a cache, not a failed fix.** 3DMigoto can keep serving
  a texture it already loaded (Creating Remaps' "A SCREENSHOT IS EVIDENCE ABOUT THE GAME'S STATE").
  Check the written `.dds` first. If the file is right and the game is not, `close --force` then
  `launch` settles it.

## DUMP ONLY ONE CHARACTER IN THE OVERWORLD (Zani, 2026-12-23)

A character may be drawn from several models: Zani has one in the menu, a torso and legs in the overworld, and another
torso in her Resonance Liberation. A full overworld dump is ~10 GB and can kill the game. A dump of only her draws is small
(1.3 GB with the textures) and safe:

* Set the GLOBAL `analyse_options = log` in `d3dx.ini` (back the file up first), and put a temporary mod in `Mods`.
* The mod has one `TextureOverride` per component (`hash` = the vb0, `match_first_index`, `match_index_count`), each with
  `analyse_options = dump_rt dump_tex dds dump_cb dump_vb dump_ib buf txt`.
* It also has one `ShaderOverride` per shape-key compute shader with the same line and `allow_duplicate_hash = overrule`:
  `cfa3cff14d6c4072`, `54d648ecf7b56c38`, `d819c651f98505d6`, `9bf4420c82102011`, `7a8396180d416117`, `6e746cde9da98965`,
  `6187b41fd4f9859a` (WuWa 4.0). Without `dump_rt`, or without the first of them, the extractor stops with a `KeyError`.
* `reload` once, `toggle` hunting on, then F8. Later dumps need no reload. Afterwards restore the ini, delete the mod, `reload`.

For a model that appears only in an ultimate, use the character's own Resonance Liberation tutorial, where the ultimate is
ready at once; the maintainer can press F8 there. If `wwmiExtractDump.py` raises `IndexError` in `shapekey_builder`, two
models with shape keys were in the frame and the wanted one ran second: take a dump where it runs first.

**Another session's test programs can take the focus.** Console windows opened by a `core/tests` run came to the front every
second or two, so keys and clicks only hovered, and a check for a moving picture passed on the console text. If input seems
ignored, look for a `*_test` window in `main.py windows` and act once there is none.

## `dump --options` DOES NOT RESTORE THE SETTING IF THE HELPER TIMES OUT (2026-10-02)

`--options` narrows `analyse_options` for one dump and restores it afterwards -- but the restore is
part of the normal finish, and on WWMI the finish usually does not happen. The wait ends on the log
line `Frame analysis saved`, call logging is off here and must stay off, so it falls back to
settle detection and can run to its 900s timeout. The dump data is complete on disk either way; what
is lost is the rename to `--label` and **the restore**.

A dump taken this way left `analyse_options = dump_cb dump_vb dump_ib buf txt` in the importer's
`d3dx.ini`, which would silently have narrowed every later frame dump the maintainer took -- no
textures, no render targets, and nothing to say so.

**Check `grep analyse_options <importer>/d3dx.ini` after any `dump --options` that did not rename
its folder.** The original is not something to reconstruct from memory: **XXMI keeps dated backups
of the whole importer folder under `XXMI-Launcher-Portable-*/Backups/<IMP> <date>/`**, and the
`d3dx.ini` in there is the reference. Two of them agreeing, plus the live file being short by
exactly the bytes of the missing tokens, is what makes the restore a fact rather than a guess --
here `dump_rt dump_tex ` is 17 characters and the file had shrunk by 17 bytes.

## Two things `mods` and `key` got wrong during a sweep (2026-10-01)

- **`mods <IMP> restore` replays its journal and can over-apply it.** Twice in one session it put a
  DIFFERENT mod back than the one that had been loaded -- the maintainer's set contained `Chisa2`
  and the restore left `Chisa6` loaded in its place, both times. Always `mods <IMP> list` after a
  restore and compare against the set you wrote down before you started; correct it with an
  explicit `park` / `load` pair.
- **An Alt chord does not reach WuWa.** `key alt+vk_up`, `key alt+vk_up --vk` and
  `hold "alt+vk_up" 1` all leave the mod's toggle variable untouched in `d3dx_user.ini`, while
  plain keys (`vk_numpad5`, `h`, `]`) move it immediately. The chord code itself is right -- it
  presses in order, holds, releases in reverse -- so something above it swallows Alt. A mod whose
  toggles are `Alt VK_UP` / `Alt VK_DOWN` cannot be exercised by this tool today; say so rather
  than reporting the toggle as working or as broken.

**And read a toggle's `condition` before blaming the key.** The mod that prompted this
(`Sanhua3`) gates every toggle on `condition = $object_detected`, which its companion `.ini` sets
from sections matching the SOURCE's hashes -- so on the remapped character the toggles are inert
whatever key arrives. `d3dx_user.ini` tells you which of the two you have: if the variable does not
move, the key never arrived; if it moves and nothing renders differently, the condition is false or
the branch draws nothing.

## `mods only` STOPS HALFWAY WHEN A SAME-NAMED FOLDER IS ALREADY PARKED, AND OTHER TRAPS OF A NEW DAY (2026-10-10)

- **`only` refuses a name clash after it has started moving.** It parks the loaded set one folder at a
  time, so when one of them already has a namesake in the importer folder (the maintainer had `GIMI/Ayaka7`
  AND `GIMI/Mods/Ayaka7`) it stops with `... already exists; not overwriting it` with everything before it
  alphabetically parked and nothing loaded. A test copy named like a parked mod (`--from <x>/CherryHutao6`
  while `GIMI/CherryHutao6` exists) hits the same wall. Record `mods <IMP> list` first; use an explicit
  `park <the conflicting mod>` plus `load <copy> --from <folder>`; stage test copies under a distinct name
  (`CherryHutao6Fixed`); diff `mods list` against the record at the end.
- **`mods <IMP> restore` replays the WHOLE journal, older sessions included** (2026-10-20). After an `only` that stopped
  on a clash, `restore` put that run's folders back -- and also moved `LumineHeaven3`, parked by some earlier session,
  from the importer folder INTO `Mods`, then left the journal empty, so nothing recorded what it had done. Before a
  `restore`, read `mods-journal-<IMP>.json` in GameView's scratch folder; after a surprise, `find <importer> -maxdepth 3
  -type d -newerct "<time>"` lists every folder a rename touched (a move changes the folder's ctime, not its mtime).
  For a one-off swap, two plain `mv`s you write down yourself are safer than `only`.
- **The Dressing Room remembers its last TAB.** `key r` can reopen it on Wind Glider, where a card click previews a glider
  and every following shot shows the wrong thing; `key w` steps back up to Outfit. Its cards also move with the window:
  read their positions off a fresh screenshot.
- **The window can change size between sessions** (3440x1440 one day, 1920x1080 the next). A view
  coordinate taken from an older screenshot then lands on another control -- one card click stepped the
  outfit preview to a different character. Take positions from a FRESH screenshot and click with
  `--space frac`.
- **After a logoff or reboot the helper is gone** (`helper status` before anything else), and the game
  may come up wherever the user left it -- a Dressing Room with a skin equipped. Back out without
  switching what is equipped.
- **A second `Esc` from a character screen opens the Paimon menu, UID top LEFT.** When a capture might show
  it, blank the top-left corner of the file with Pillow before reading it, and delete any capture that
  showed the UID. After the all-characters grid (below), ONE `Esc` landed there (2026-10-21).
- **The character screen reads `E` / `Q` as next / previous character -- inside a mod's `Alt+E` too**
  (2026-10-21). YelanTranquil3's transparency toggle is `Alt+E`: the toggle fired AND the screen moved on to the
  next character, so the shot showed someone else. Press `Q` to step back, or toggle in the overworld.
- **Picking a character from the character screen's ALL-CHARACTERS GRID (bottom-left button) can put her in the
  PARTY** (2026-10-21): it swapped Yelan in for Sandrone in slot 3 and made her active. Take an overworld shot of
  the party first, and tell the maintainer if it changed -- party setup is theirs. The grid also reorders
  (recently viewed first), so read positions off a fresh screenshot every time.

## ASK THE LOG WHICH SHADERS A THIRD-PARTY MOD IS PATCHING (2026-10-01)

A Chisa mod's heart eyes stopped appearing after WuWa 3.7, and the obvious reading -- that the
remap had lost them -- was wrong twice over. They are not a texture swap: the mod points RabbitFX's
GlowMap at a pink heart and runs `CommandList\RabbitFX\Run` on the eye draw, and every line of that
command list sits inside `if ps == 1718.1`, a `filter_index` RabbitFX sets on the shaders **it**
patched. Forcing the block unconditional (so the toggle's state could not be the explanation) still
showed nothing -- which says the eye draw's shader was never patched, and says nothing about why.

3dmigoto answers that directly, and this is the cheapest in-game question in the whole repo. Set
`[Logging] calls = 1` in the importer's `d3dx.ini`, `reload`, and `d3d11_log.txt` carries one line
per match:

```
ShaderRegex: ps_5_0 2f93cd572b00b673 matches [ShaderRegex\RabbitFX\Main]
```

plus, from each patched shader's `post run`, proof that it then RUNS rather than merely matching.
At WuWa 3.7, RabbitFX 8.2 patched **10** pixel shaders under `Main` and **2** under
`TexturelessOutline` (running 7799 and 1418 times), and matched **nothing** under `Eye`,
`Transparent`, `SingleOutput`, `Outline` or `SoundTattooCensorFilter`. The eye pass both Chisa and
ChisaParfait draw through (`e04f4df80ee6b0ab`) is absent from the patched list, so the eye glow is
dead for every character and every mod, remapped or not -- and the body effects are fine, which is
why the mod looks mostly right.

**The read is per REGEX, and that is the part that generalises.** A shader-patching mod has several
independent patterns; an update breaks some and not others. "Is RabbitFX working?" has no single
answer -- ask which pattern the part in front of you needs, and whether THAT one matched.

Three mechanics decide whether this costs two minutes or an afternoon:

- **the log opens at RUNTIME.** `calls = 1` plus one `reload` is enough; no game restart, which
  matters because a restart can land on a login screen and a login is the maintainer's to do.
- **turn it off within SECONDS.** With `debug = 1` (what this install ships) it wrote **1.7 GB in
  about four seconds** at 2560x1440. Put `calls` back, `reload`, and confirm the size has stopped
  moving before reading anything.
- **the game holds the handle open**, so the file cannot be deleted while it runs -- `: >
  d3d11_log.txt` truncates it in place, which is what puts `status` back to `log: 0.0 MB`.

A corollary for our own output: a mod that asks RabbitFX to bind its textures
(`run = Commandlist\RabbitFX\SetTextures`, which fills `ps-t60`-`ps-t65`) is relying on that patch
for its ART, not just an effect. The WuWa fix drops those calls and binds the mod's textures to the
target's own registers itself, so a remapped mod does not depend on RabbitFX at all -- which is
right, and also means a RabbitFX outage shows up on the mod's OWN character while the remap looks
fine. Compare the two before blaming either.

## A SHADER LEFT SELECTED IN HUNTING HIDES ITS DRAWS IN EVERY LATER DUMP (2026-12-26)

Stepping to a shader to mark it (`numpad 4/5/6`, or `1/2/3` for pixel shaders) leaves it SELECTED, and `marking_mode = skip`
hides what is selected whenever hunting is on. Turning hunting off or reloading keeps the selection. A frame dump needs
hunting on, so the next dumps lacked the character's main draws while every comparison said "no difference".

* After marking, press `key vk_add --vk` (`done_hunting`) while hunting is still on.
* Grep each dump's `log.txt` for `SKIPPED DUE TO HUNTING` before using it: any hit makes the dump void.
* Move what marking wrote out of `ShaderFixes` at once, before a reload loads it as a replacement.

## Observing a remap in game: see it yourself, before the maintainer does (the maintainer's rule, 2026-09-27)

**Be diligent and look at the details.** Most of what the maintainer reported on Neuvillette -> NeuvilletteMelusent
was visible to the agent in its own screenshots and went unnoticed: Neuvillette2's inner dress drawing flat light
blue instead of its texture, NeuvilletteMelusent1 wearing the default outfit's colours ("all the textures are
wrong") while the agent checked only its eyes, a flap clipping the leg that a single idle frame happened to hide,
and two whole rounds of screenshots of NILOU because the preview had closed back to the shop grid. Each cost the
maintainer a message and a round trip. Before you report, look for yourself:

* **Prove the page before every capture.** Read the outfit's name (a crop of the name area; compare the bright
  text pixels with a known shot) -- the preview closes back to the shop grid now and then, and a blind card
  click opens someone else's outfit. And the window can flip between 1920 and 3840 wide mid-session: take the
  scale from a fresh screenshot, never from an old one.
* **Every angle.** Drag LEFT / RIGHT to turn the character about the vertical axis (front, both sides, back),
  and drag UP / DOWN to tilt the view up and down -- the underside of a skirt or coat, the inside of a cape, the
  top of the head. A part's inside and underside are where lining, backface and clipping faults live.
* **Every distance.** Scroll a LOT: zoomed right in on the face, the hems, a flap against the leg; zoomed right
  out for the silhouette. A texture fault can be invisible at the default framing.
* **Every toggle the mod has.** Read the mod's `[Key...]` sections and cycle each one (outfit variants, merged
  master `$swapvar`s, accessories, a help menu) -- and in the outfit PREVIEW, since on the shop grid a key does
  nothing (Creating Remaps' "test mod toggles").
  **Press a mod's key with `key <k> --vk` (2026-09-27).** A mod's `key = vk_down` is 3DMigoto polling a VIRTUAL
  key, and the arrows' default path (by scan code, extended) never reached it: a whole round of toggle pairs on
  Yaoyao came back identical state after state, which reads as "the toggle works on both" and proved nothing. The
  check that catches it is a toggle whose states LOOK different -- see one change before believing any pair.
* **Over time, not one frame.** The idle animation moves the limbs: a timed series (several shots a couple of
  seconds apart) shows a clip or a fold one frame can hide.
* **Against the mod on its OWN character**, part by part -- colours, every garment, the face, the eyes.
  "Looks plausible" is not a check: a remap drawing the target's default outfit looks plausible.
* **In the overworld, for a character the account has unlocked.** Walk with `hold w 2` (WASD moves; never
  press Enter there, it opens chat), which shows cloth swinging and legs stepping as the preview never does.
  Change the time of day from the game menu's CLOCK: on Genshin it is on the menu's LEFT side bar, on WuWa on its
  BOTTOM bar -- daylight and night light a surface differently, and a lighting fault may show only in one.

Say in your report what you looked at and what you did not. A fault the maintainer has to find in a screenshot you
already took is a fault you missed.

## Keeping a screenshot for the next agent

Scratch shots live in `~/.claude/gameview/shots/` and nobody else sees them. When a picture is
evidence the next agent needs (the broken state behind a guide's paragraph, a before/after pair),
add `--keep Char/Version/Name` to `screenshot` / `compare` / `crop` / `pair`. It lands as a
<=1920 px `.jpg` in [`CreatingRemaps/Images`](../CreatingRemaps/Images), in the folder's existing
convention (`Citlali/6_7/CitlaliHeadFix.jpg`), and should be linked from the paragraph it
supports. Do not keep routine shots: the folder is committed.

## Getting a character on screen (Genshin, verified 2026-09-23)

| want | how |
| --- | --- |
| a controlled studio view of a party member | overworld -> `key c` opens the character screen (verified). From the Paimon menu (`esc`) click the **Character** tile instead: `c` does nothing there. Every owned character is in the avatar row across the top, and clicking one switches. `drag` across the model turns it; `scroll` zooms |
| the wardrobe / a different outfit of that character | on the character screen, `key r` (verified). **Switch** equips the selected outfit. A remap ONTO a skin is only visible while the character wears that skin, so switching is allowed; note what was equipped and switch back before you finish |
| a skin the account does NOT own | Shop -> Character Outfits -> an outfit opens a live preview of it. **View only; see the rules below.** The eye icon bottom left hides the UI |
| the overworld | `esc` until the minimap is back. `look DX DY` turns the camera (the cursor is captured there, so a mouse MOVE turns it; `drag` does not -- `look 500 0` is about a quarter turn), `1`-`4` switch party members, `hold w 1.5` walks |
| hide the UI | outfit preview: the eye icon bottom left. The character screen has no hide button. Crop instead |

The character screen's lighting is the same every time, which is why it beats the overworld for
before/after pairs. Record the exact steps you used (`do --file` keeps them) so the next shot
repeats the camera.

### The Genshin outfit shop, driven (Charlotte, Hu Tao; 2026-09-23/24)

The shop preview is the fastest before/after rig there is: the base card and the skin card sit side
by side (top right, view `1285,118` and `1412,118` at 3440x1382), a mod of the base shows on the first
and a remap onto the skin on the second, or the other way round. What the Charlotte pair taught about
driving it:

- **A reload (F10) sometimes drops the preview back to the shop GRID** (and sometimes does not): take a
  screenshot after every `reload` and reopen the outfit card before you click a variant card, or the
  click lands on another character's card.
- **The left / right arrows (view `88,328` / `1478,328`) step through the grid in order**, one outfit
  per click. That is the way from one character's preview to another's without leaving the shop; the
  "Character Outfits" header top left is NOT a back button. Read the title under the price after each
  step rather than counting clicks.
- **`Esc` in a preview hides the UI; a SECOND `Esc` leaves the shop for the overworld and opens the
  Paimon menu, which prints the account UID top LEFT** -- outside the 4% the tool crops. One screenshot
  of it was taken and deleted on 2026-09-24. Never press `Esc` twice in the shop, and if you must, do
  not screenshot until the Paimon menu is closed. Back into the shop from there: the Paimon menu's
  **Shop** tile (view `162,245`), then **Character Outfits** (view `130,152`), then `scroll -25 --at
  900 400` for the outfits far down the grid.
- **Both cards can play the base outfit's idle** (Charlotte's newspaper): the pose does not say which
  card is shown, and a shot right after a card click can catch the switch. Wait 12 s after a card
  click, and when two shots of "different cards" look alike, check the title before believing either.
- **A merged mod's variants cycle on its own key** (`h` / `n` for `namespace_merge.py` masters; the
  number keys for CharlotteHurlock4) and the master PERSISTS the variable: press it until you are back
  where you started. A parked master's persisted value is dropped from `d3dx_user.ini` at the next
  save (the reload says so in a NOTICE) -- restoring the folder brings the mod back, not the variant.
  **Putting the file back takes TWO reloads (2026-12-24):** F10 first saves the values 3DMigoto holds in memory over the file, so a
  backup copied in before a single F10 is lost, and with it every toggle of the parked mods. Load the folders, F10, copy the backup
  in, F10 again, then compare the file with the backup.

### Five more things the shop and the character screen do (2026-10-07)

- **Amber's outfit names are the opposite of what the mod types suggest.** In her Dressing Room,
  **"100% Outrider" is the `Amber` model** (the classic one, equipped on this account), and
  **"5-Star Outrider" is `AmberCN`**. It is not in the shop at all. Selecting a card previews it; only
  **Switch** equips, so a remap onto AmberCN is seen by selecting the 5-Star card without switching.
  Re-select the equipped card before you leave.
- **Find a character fast with the list's FILTER, not by scrolling.** On the character screen the grid
  button (bottom left) opens the full list, and its filter takes element + weapon (Pyro + Bow gave Amber
  alone). Scrolling that list with `scroll` once opened an Ascension Materials panel and once closed the
  list. Clear the filter (its `Clear` chip) before you leave; it persists.
- **A "Sold out" outfit card still opens its preview** (Tranquil Banquet), so a skin whose shop run is
  over is still testable there.
- **From an outfit preview, X goes to the shop GRID, and X on the grid goes straight to the OVERWORLD**.
  It does not pass through the Paimon menu. Getting back IN goes through the Paimon menu (`esc`, then the
  Shop tile), which shows the UID top left. Click through it blind and verify with
  `screenshot --crop 0.3 0 0.7 0.95 --space frac`. That writes only the crop to disk, so nothing outside
  it is ever saved.
- **The first click of a `do` sequence sometimes does not land** (it hit about half the time on the X and
  the card buttons). Write `move X Y; wait 1; click X Y`, and check the result before the next step. A
  click that silently missed reads exactly like a click that worked until the next screenshot.

## Getting a character on screen (WuWa, the maintainer's notes + verified 2026-09-23)

WuWa does not keep a character's base look and skins together in one shop, so **first find out
whether the account owns the character**:

| want | how |
| --- | --- |
| does the account own this character? | `esc` (game menu) -> **Gallery** -> **Crossing Stars**, and check whether the character is unlocked |
| an OWNED character, base or skin | overworld -> `key c` (character menu, verified; the first frame after it is a black fade, so `wait 5`). The roster is down the right. The shirt button at the bottom right opens **Resonator Outfits** (verified): the outfit cards are on the left, **Wear Outfit** equips one, and the eye icon hides the UI. **The SELECTED card is the model drawn**, worn or not: a dump taken with the skin's card selected caught SanhuaExorcist when base Sanhua was wanted (2026-10-05), so click the card you need and check the dump's `vb0`. Same switch-back rule as Genshin |
| an UNOWNED character's base look | Gallery -> Crossing Stars -> the character |
| an UNOWNED character's skin | `esc` -> **Shop** -> **Outfit Store**. **View only**: the rules below apply in full |
| the TEAM MENU (since 3.8 it draws the party's **3D models** with shaders of its own -- a remap can look right in the studio and the overworld and wrong here: the maintainer's Changli2 on Laurel Nymph rendered orange, 2026-11-13) | `esc` -> **Team**. Check every remap here too. The ESC menu shows the UID (masked by GameView). Restore the team, order and active character after any change |

**The roster down the right is not the whole roster --- the SQUARES icon at the bottom right of the
character screen opens the full `Resonators` grid** (the maintainer's tip, 2026-10-13). That is how
to reach a character the strip does not show. Three things go with it, all learned the slow way in
the maintainer's own save:

* **Neither list pages.** The right-hand strip and the grid both ignored the mouse wheel AND a
  click-drag, so only what is already drawn is reachable --- about six portraits in the strip,
  twelve cards in the grid. Lynae could not be reached either way; Chisa was in the strip (the third
  portrait) and in the grid's first row. If a character is not drawn, ask the maintainer rather than
  clicking around their save: every attempt is a click into an account you do not own.
* **Read the NAME the click produces, never the portrait.** Selecting a card previews the character
  and writes the name large on the right. Two teal-haired characters (Rebecca and Lynae) were
  confused from the portrait alone twice in one session, and each wrong guess changed which
  character the maintainer's screen was left on.
* **Selecting a card is safe** --- it previews, it does not equip. Equipping is the separate
  **Wear Outfit** button, and the SELECTED card is the model drawn whether worn or not (the row
  above).

**Put the character selection back when you finish, or say that you could not.** It is the
maintainer's live screen; the mods are the part that must be restored exactly, but leaving their
save on a different character with no mention of it is how a later session starts from a state
nobody meant.

Two WuWa specifics about the tool:

- **Hunting ships soft-off (`hunting = 2`) and there is no on-screen overlay to read its state.**
  `toggle` flips it without knowing which way it went. `compare` and `dump` need it ON; `dump`
  toggles it for itself when no dump starts. When a `compare` comes back identical on a mod you know
  draws, toggle and try again before concluding anything.
- **And `reload` is what usually undid it (2026-09-25).** F10 re-reads `d3dx.ini`, where `hunting`
  is `2`, so a reload silently puts hunting back to soft-off. The natural order --- fix the mod,
  `reload`, `compare` --- therefore produces two IDENTICAL halves every time, which reads exactly
  like a mod that does not draw. Toggle **after** the reload, not before.
- **The log stays EMPTY even with `calls = 1`, because XXMI's WWMI logging is off at the launcher**
  (2026-10-13). Setting `[Logging] calls = 1` in `d3dx.ini` and reloading left `d3d11_log.txt` at
  0.0 MB, so the "ASK THE LOG WHICH SHADERS A THIRD-PARTY MOD IS PATCHING" route below needs the
  maintainer to flip XXMI's own switch first -- ask, or answer the question from the frame dumps
  instead (`Tools/Misc/Diagnostics/wwmiRabbitPatched.py` reads which shaders ran a RabbitFX regex
  command list out of the dumps already on disk).
- **`reload --mod`'s "no warnings" is an empty check here.** It reads `d3d11_log.txt`, and WWMI's
  call logging is off --- which it must stay for any run measured in minutes (110 GB in 40 of
  them). The one exception is deliberate and lasts SECONDS: "ASK THE LOG WHICH SHADERS A
  THIRD-PARTY MOD IS PATCHING" below turns it on for a single reload to read what a shader-patching
  mod matched, and off again before anything else. Even that wrote 1.7 GB. `status` shows `log: 0.0 MB`
  when that is the case, and then the line means "nothing was read", not "nothing was wrong"
  (Overview's habit 66). On WWMI the picture is the evidence; the log is not available.
- **A frame dump can kill WuWa.** Unreal's own watchdog ends the game with "Hang detected on
  GameThread" when a frame takes too long, and 3DMigoto freezes the frame for the whole dump. With
  XXMI's WWMI call and debug logging on (every call is written to `d3d11_log.txt`, which grew 110 GB
  in 40 minutes on 2026-09-23), the first full dump attempt was killed partway. Keep WWMI's
  logging OFF in XXMI's settings, which is the maintainer's switch to flip, not yours. Narrow the
  dump with `--options` when the question allows; that also avoids the reload wait, which never sees
  the log go quiet while call logging floods it.

## Navigating the shop and the character screen across a long round (2026-10-12)

- **`click` and `drag` take VIEW coordinates** (the `.view.png` scale, 1 view px = 1.224 full px at 1920 wide).
  Full-resolution numbers miss: a click meant for the shop's close button at full `(1840, 48)` did nothing.
- **From an outfit preview, the close button (view `1505,40`) goes to the shop grid, and again to the overworld.**
  From the overworld `key c` can land on the PAIMON MENU instead of the character screen; its Character tile is
  at view `414,470`. **The Paimon menu shows the UID top left: black out the top-left 45 x 35 % of any capture
  before reading it**, and delete one that slipped through.
- **The character screen's grid button (view `62,822`) lists every owned character.** A party nickname replaces
  the name ("Alice" is the Traveler), so pick by portrait.
- **Turn hunting off only when its green line is visible**; `toggle` flips blind, and a `reload` turns it back on.
- **Read the outfit title after every arrow click** (crop view `1420,720` to `1860,830`) -- see Creating Remaps'
  "AN IN-GAME ROUND OVER MANY MODS".

## Rules for driving the game

This is the maintainer's real account, and the tool presses real keys.

- **Never click anything that spends or sends.** That covers Purchase / Buy / Confirm in the Shop,
  Wish, Battle Pass or Crystal Top-Up, and the chat box. **`Enter` opens chat** in Genshin, so do not
  press it in the overworld; `type` only into a box you have seen on screen. Treat co-op, friend
  and mail screens the same way. If the only way on is a paid or a sending step, stop and ask.
- **No screenshot may show the player's account id** (the maintainer, 2026-09-23). Both games print
  it bottom right: Genshin `UID: ...`, WuWa `User ID: ...`. The tool cuts the bottom 4% off every
  capture before anything is saved (`uidStrip` in the config), so every `crop`, `compare`, `pair`
  and `--keep` is already clean. Do not set `uidStrip` to 0. Do not `pair` or `--keep` an image the
  tool did not capture, such as one of the maintainer's own screenshots or a Windows Snipping Tool
  file, without cropping its bottom yourself first. If a kept image ever shows an id, crop and
  re-save it before committing.
  **The menus print it somewhere else per game, so the black box follows the GAME (2026-10-27).**
  Every capture also blacks out `uidRects` for the game being driven (`-g/--game`, an alias of
  `-i/--importer`, and auto-detected from the running game): WuWa's Terminal box (x 0.20-0.39,
  y 0.35-0.43) for WWMI and GIMI, and ZZZ's top-left corner (x 0-0.20, y 0-0.18) for ZZMI, where the
  profile header prints it (measured at x 0.071-0.155, y 0.131-0.147 on 3440x1440). The WuWa box had
  covered the middle of ZZZ's character previews. `uidRects` in the config overrides it, as a list
  for every game or a `{importer: [...]}` mapping. To measure a new game's position, grab the window
  IN MEMORY with `uidRects=[]` and print where its bright text runs lie -- never save or view the
  unmasked image.
- **Look before every click.** Take a screenshot after each navigation step and click only
  coordinates read off the newest view. `view` coordinates are refused if the window was resized,
  but not if the screen merely changed underneath them.
- **Leave it as you found it.** Run `mods <IMP> restore`, switch any outfit you changed back, return
  to the overworld, and do not change game settings without asking. The exception is WuWa's LOD-bias setting that
  [Vertex Group Remaps](../VGRemaps/CLAUDE.md) says a dump needs; ask first even for that. Do not
  delete frame dumps. They are the maintainer's evidence as much as yours, and several are
  referenced by name in these guides.
- **The tool takes the foreground.** Each interactive command focuses the game and then hands focus
  back. While a `do` sequence runs, the maintainer's own keyboard and mouse fight it. Batch steps
  into one `do` so each window of it is short.
- **The game is the maintainer's to play too (2026-10-17).** In a long session they may pick it up
  between your rounds (one interrupted a Lynae epoch to collect an echo). Before driving the game
  after a pause, ask. If a screenshot shows a scene your script did not put there, stop and ask. Never
  fight them for focus.
- **"Application Hang Detected" on WuWa: press OK, then look (the maintainer, 2026-12-23).** It is Unreal's
  watchdog, and it comes up while a mod reload stalls the game. It used to be "click nothing, and ask"; the maintainer
  found the game carried on each time they pressed OK. It is a window of its own, so a capture of the game may not show
  it: `main.py windows` lists it, and `--window "Application Hang Detected"` captures and clicks it. Look at the dialog
  first and press only its OK, then take one screenshot of the game before any other input. **If the game crashed or
  closed, stop and tell the maintainer.** This covers that one dialog: one that looks different or has no OK, and any
  other dialog you did not expect, is still "click nothing, and ask".
- **Stopping a script does not stop what it started.** `TaskStop` on a wrapper leaves its child
  `compare` / `shot` / `main.py` processes running, and they keep moving mods and pressing keys. Kill them by
  command line, then check `Mods` and the persisted `.ini` lines before the next run.
- **Look at the scene before a scripted run.** A script written for the character studio, started
  from the overworld, takes a whole run of useless shots. It can also press keys the overworld
  treats differently.

## How `d3d11_log.txt` behaves (read before changing `reload` or `log`)

Each fact below was measured on the GIMI log on 2026-09-23, and each one broke a detector that assumed otherwise.

- **The log is buffered.** `d3dx.ini` ships `[Logging] unbuffered=0`, so the last few KB of anything
  3DMigoto logs stay in its memory until more is logged. A reload's real last line (`> successfully
  reloaded shaders from ShaderFixes`) was still not on disk 90 s after that reload. It lands only when
  the NEXT reload starts. **Never wait for a final line.** Wait for one that has plenty of text
  after it. `reload` waits for `> d3dx.ini reloaded`, which came after every section header and warning in
  all 15 reloads of that log.
- **"The log went quiet" is not "the reload ended".** 3DMigoto logs the `[Resource...]` sections,
  then loads every Resource file without logging anything, then logs the `[TextureOverride...]`
  sections. A 1.5 s quiet window fell in that gap, and `reload --mod` printed "no warnings" for five
  Charlotte mods that had Duplicate-hash and `Unrecognised entry` warnings in the log.
- **A warning is not always about the section above it.** `Possible Mod Conflict: Duplicate
  TextureOverride hash=...` is followed by the name of every section carrying that hash, in any mod,
  in the same `[Kind\Mods\...]` format as a section being parsed, and then `If this is intentional...`.
  Those names are part of the warning, not new sections being parsed.
- **`--mod` goes by path, and a `namespace =` .ini has no `Mods\` path.** Its sections are logged as
  `[Resource\global\ORFix\...]`. The only sign that it belongs to a mod folder is the `Processing
  "...\Mods\<mod>\x.ini"` line. `reload` and `log` name such files instead of reporting them clean.
- **The whole history is in the file.** Every reload since the game started is there, each opening
  with `Reloading d3dx.ini` and a `D3D11 DLL starting init - ... <time>` line. When a report says the
  tool got a reload wrong, **replay that reload's slice of the log through the parser** before you
  change the parser. The Charlotte report pointed at the parser, and the replay showed the parser
  was fine: the text `reload` had read was incomplete. `py -3 -m unittest discover -s tests` (from
  `Tools/GameView`) runs the parser tests on real lines and the wait tests on a fake log with the
  silent gap.
- **Another session may be driving the game.** Before you press anything, look at the newest
  `D3D11 DLL starting init` time and the log's size. If a reload happened minutes ago and you did not
  do it, someone else is testing, and an F10 from you lands in the middle of their check. A log-only
  question is answered with `log --problems --mod`, which reads without pressing anything.

## When it does not work

| symptom | cause |
| --- | --- |
| a command "worked" and nothing happened in game | the input did not reach an elevated game. Check that `status` says `helper: running`; the helper route is automatic when it is |
| `could not bring ... to the foreground` | a UAC prompt or another elevated window is on top, or the game is minimised. `screenshot --screen` shows the desktop |
| `no frame dump started` | hunting off (`status`), a menu of the OS on top, or F8 pressed during a reload. The tool waits the reload out and re-presses twice, so the first two are the usual cause |
| `no frame dump started` on every try, hunting toggled both ways, `--vk` too, while `c` / `esc` work | **the game is running WITHOUT 3DMigoto** (2026-10-04: WuWa started outside XXMI). The tell: a loaded mod of the on-screen character does not apply (Chisa wore a game outfit with her sweater mod in `Mods`, and wore the mod after a relaunch). `close`, then `launch WWMI`; the account was still logged in, so it went straight to "Tap to land" |
| clicks in ONE corner do nothing while the rest of the page answers | **another program's invisible window lies over the game there** (2026-12-23: an antivirus notification, see-through, over the bottom right 448 x 408 pixels: WuWa's Outfits and Wear Outfit buttons). No screenshot shows it. Ask Windows which window is at the point (`WindowFromPoint`, then `GetAncestor`) BEFORE clicking there again, since each click lands in that program. Click a part of the button outside it, or ask the maintainer to dismiss it; never click it away yourself |
| `reload` warns the log never said `Reloading d3dx.ini` | the key did not arrive (focus), or the importer logs nothing. On the maintainer's WWMI the log is OFF (`status`: `log: 0.0 MB`), so the warning appears on every reload, including ones that worked (2026-12-17): judge the reload from the picture, never from the warning alone |
| `compare`'s "original (F9)" half shows the mod too | F9 needs hunting **1**, and WWMI ships `2` (soft-off; step 3 of the start-up checks). The two halves then differ only by the idle animation, which reads as "the remap matches the original". `toggle` first, and `toggle` back when done |
| a `crop` cuts the wrong part of a shot | `crop`'s X Y W H are in `view` space by default (the down-scaled view image, `1 view px = 1.633 full px` on a 2560-wide client). For pixel coordinates of the full capture, pass `--space client` |
| after the TEAM menu, `esc esc` leaves the game in the **Terminal** (the ESC menu), not the overworld | close it with its X at the top right (`click` on it), then switch back the active character (number keys `1`-`3` switch the party member in the overworld; they change no team) |
| two screenshots minutes apart are pixel-identical, and a reload or a file swap "changed nothing" (WuWa, Claude desktop app) | **the game stopped rendering when the Claude window took the focus back, and the screenshot is a FROZEN frame** from before the change (2026-10-27). It made a fresh load of a FIXED `.ini` look broken and an old one look fixed. Foreground the game (ALT tap + `SetForegroundWindow`), wait a couple of seconds, and judge only a frame proven LIVE: keep capturing until two consecutive captures differ (the idle animation moves), and read that one. Two identical captures are no evidence about the current state |
| `crop` shows the same picture after a change | `crop` cuts from the LAST screenshot; it takes no new one. Take a `screenshot` first, every time |
| a black screenshot | exclusive fullscreen, HDR, or a loading screen. Try `--method print`, or set the game to borderless |
| clicks land in the wrong place | the view is from before a resolution change, or the click was in `client` space with `view` numbers. Take a fresh screenshot |
| the game vanished (WuWa) | read the newest `Client/Saved/Crashes/*/CrashContext.runtime-xml` under the game folder. Its `Client.log` is encrypted, but this file's `ErrorMessage` and call-stack module names are plain text. "Hang detected on GameThread" means a frame dump ran too long; `0xc0000417` with `d3d11` on top is 3DMigoto itself |
| every command takes ~3 s | two Python start-ups (client + helper child) and a focus hand-off. Put steps in one `do` |
| keys work, every screenshot fails in the helper | the helper runs under a Python without Pillow. Ask for it to be restarted under the one that has it |
| the fix changed and the game shows the old result | a same-named mod was already in `Mods`, and `only --from` kept it. Park it, then load |
| a mod's toggle key "works" and nothing changes | the key went by scan code; 3DMigoto reads a mod's `vk_...` by virtual key. `key <k> --vk` |
| the shop UI is gone, a green `VS:0/0 PS:0/0 ... IB:n/m skip` line is at the top | hunting is ON and its selected IB is the shop UI's own (`35a2ed91`), which hunting hides. GIMI's `d3dx.ini` ships `hunting = 1`, so **every `reload` turns it back on a few seconds after it returns**, and the IB selection survives. `toggle`, but only when the overlay is really there -- `toggle` flips blind, and a scripted "toggle when the page check fails" turned it ON. The overlay is ~2600 pixels of `g > 200, g - r > 40` in the band 12-42 px below the top, 640-1280 across a 1920-wide shot |

## What the first session found with it (2026-09-23)

The first `reload --mod "Bennett*"` against the maintainer's live GIMI folder listed `Unrecognised
entry: override_byte_stride` and `override_vertex_count` in every `...VertexLimitRaise...RemapFix`
section the fix writes. The old-loader `d3d11.dll` GIMI is launched with does not know those keys, so
on that install the vertex-limit raise is silently not applied. Nothing in the fix's own output
could have shown it; only the log could. It is recorded here as found and **not yet investigated**.
