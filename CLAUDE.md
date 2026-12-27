# CLAUDE.md

**Anime Game Remap** (formerly `FixRaidenBoss2`) — a library/CLI that remaps mods installed on
one character onto another character's skin, for GIMI-style mods. This repo is the monorepo for
the script/CLI/API distributions, its docs site, and its test suites.

Detailed operating instructions — how to build, test, document, and extend this project — live
under [`AI Agent Help/`](AI%20Agent%20Help/README.md), split by topic. **Read the file(s) below
relevant to your task before guessing at commands or conventions**; don't rediscover the
build/test/doc pipelines from scratch when they're already written down.

## Working on a remap? The epoch gate (the maintainer has had to repeat this to several agents)

**A wasted epoch costs its own time plus the epoch that repeats it.** Do these steps at every epoch, in-game or code review;
do not go by memory. After a context summary, read this block again and carry the ledger's paths in the summary.

**Before an epoch starts:**
1. Every item flagged so far has an outcome: FIXED and re-shot on this build, NOT THE REMAP'S (the original shows the
   same), or a MEASURED limitation. One without an outcome: do not start.
2. In-game: `Tools/Misc/Diagnostics/epochLedger.py make` has listed every mod, scene, FORM (an ultimate is its own scene)
   and toggle. Every check that needs no game is done, and every original is seen whole on its own character.

**While it runs:** a fresh agent does the looking or the reviewing. **Your own look is never an epoch**, however thorough.

**After it:**
1. In-game: `epochLedger.py check` says CLEAN or NOT CLEAN, not you. A view nobody saw is NOT CLEAN.
2. Fix EVERY flagged item, small ones too, then go back to "Before". Never "left for the maintainer" or "glance at later".
3. Never stop while the last epoch found something and epochs remain. At most 10 per direction, then the confidence gate.

The full rules are Creating Remaps' "THE IN-GAME AUDIT", "THE CODE REVIEW EPOCHS" and "THE CONFIDENCE GATE".

## Which guide to read

| Topic | File | Read it when you're... |
| --- | --- | --- |
| Overview | [`AI Agent Help/Overview/CLAUDE.md`](AI%20Agent%20Help/Overview/CLAUDE.md) | new to the repo — project purpose, full directory layout, branch/PR norms. **Also opens with "Working a feature or bug request here" — read that before starting any task, whatever the subsystem** |
| Setup | [`AI Agent Help/Setup/CLAUDE.md`](AI%20Agent%20Help/Setup/CLAUDE.md) | bootstrapping the API from a fresh clone, **on Windows or Linux** — prerequisites (which VS components, which Python, the exact `pybind11`/Doxygen versions), submodules, the cold-start `-pb -pi -d` build, the Linux/WSL port and its cross-OS traps, and how to tell a broken setup from the suite's pre-existing failures. **Read this before [Building](AI%20Agent%20Help/Building/CLAUDE.md) if `import FixRaidenBoss2` doesn't work yet** |
| Building | [`AI Agent Help/Building/CLAUDE.md`](AI%20Agent%20Help/Building/CLAUDE.md) | compiling the C++ core, pybind11 bindings, or Cython extensions (assumes Setup is done) -- **or wondering why a rebuild is taking so long**, which has its own "Build speed" section |
| Testing | [`AI Agent Help/Testing/CLAUDE.md`](AI%20Agent%20Help/Testing/CLAUDE.md) | running the unit or integration test suites |
| Documentation | [`AI Agent Help/Documentation/CLAUDE.md`](AI%20Agent%20Help/Documentation/CLAUDE.md) | writing/building Doxygen or Sphinx docs |
| Architecture | [`AI Agent Help/Architecture/CLAUDE.md`](AI%20Agent%20Help/Architecture/CLAUDE.md) | writing new C++ core code or pybind11 bindings |
| Creating Remaps | [`AI Agent Help/CreatingRemaps/CLAUDE.md`](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md) | adding or fixing the remap for **one character** — the `IniParser`/`IniFixer` pair, where the hash/index data comes from, and the A/B-against-the-old-script loop that is the only thing that actually proves a remap works. **Read this before touching `data/IniParseData/` or `data/IniFixData/`** |
| Ini Graph Editing | [`AI Agent Help/IniGraphEditing/CLAUDE.md`](AI%20Agent%20Help/IniGraphEditing/CLAUDE.md) | working on `IniSectionGraph`, `GraphTools`, `CallGraph`, or a `graphEdits/`/`graphGroupEdits/`/`regEdits/` strategy (`RegSurroundedAdd`-style .ini graph edits, `run =` call/cycle handling, dataflow analysis over the graph, or completing a simpler `GraphInherit`-style stub). **`regEdits/` is C++/pybind11 now** — pair this with **Architecture** for anything in that family |
| Texture Editing | [`AI Agent Help/TextureEditing/CLAUDE.md`](AI%20Agent%20Help/TextureEditing/CLAUDE.md) | working on `TextureFile`, `TexEditor`, `TexCreator`, or a `texFilters/`/`pixelTransforms/` strategy (the Compressonator/Pillow dual-engine `.dds` pipeline, the `readPillowImg` buffer-native-vs-`.img` design, or save-format/gamma behavior) — **also read its first section if you just want to *look at* a `.dds`**, which the Read tool cannot open directly |
| Buf Files | [`AI Agent Help/BufFiles/CLAUDE.md`](AI%20Agent%20Help/BufFiles/CLAUDE.md) | working on `BufFile`, `BlendFile`, `PositionFile`, `IbFile`, `VbFile`, the `BufDataType`/`BufElementType` family, `BufTools` or `bufEditors/` — and **mandatory before touching the 3dmigoto dump text format** (`getDumpStr`/`readDumpStr`), where this repo's own notebooks are a reverse-engineering rather than the spec, and the obvious sample folders will validate you in a circle |
| Tools | [`AI Agent Help/Tools/CLAUDE.md`](AI%20Agent%20Help/Tools/CLAUDE.md) | touching anything under `Tools/` — the builders, the `CIPipeline`, the script, or the shared `AGRemapUtils` library. **Nothing tests this layer and it rots silently: run the tool before you change it.** One session found three tools that could not run at all, each broken by the API's package moving during the C++ migration. Also covers the `##### Script` keyword sections and the substring trap in them, and where an option goes now that the script no longer contains the API |
| CI | [`AI Agent Help/CI/CLAUDE.md`](AI%20Agent%20Help/CI/CLAUDE.md) | touching anything under `.github/workflows`, or a CI run, badge or pull request check behaves oddly -- the map of the eleven workflows, **why renaming a job strands branch protection** (checks are matched by the job-name CHAIN), why the testers need the API's own dependencies installed, which cache works (z3) and which cannot (`cbuild`: checkout resets mtimes), cibuildwheel's copied-not-mounted container, what a "No status" badge means, and how to see the remote when `git fetch` is blocked here. **Run `Tools/Misc/Diagnostics/checkWorkflowWiring.py` before and after any workflow change** |
| Vertex Group Remaps | [`AI Agent Help/VGRemaps/CLAUDE.md`](AI%20Agent%20Help/VGRemaps/CLAUDE.md) | touching `data/VGRemapData.cpp`, `Data/RemapDrafts/`, `Tools/VGRemapFinder`, or a **"the model is warped / kinked in game"** bug -- where the blend-weight table sits in the maintainer's 8-step remap process, the rule that **every source vertex group must map somewhere** (an unmapped one becomes a *negative* bone index, not nothing), which geometry copy matches the library's versions, and the two recipes: a new character's remap end to end, and diagnosing a deformed model in minutes |
| Game View | [`AI Agent Help/GameView/CLAUDE.md`](AI%20Agent%20Help/GameView/CLAUDE.md) | about to **ask the maintainer for an in-game screenshot, a frame dump, or "does it look right now?"** -- don't; `Tools/GameView` takes screenshots, drives keyboard and mouse, reloads 3DMigoto and reports the reload's warnings per mod, takes labelled frame dumps, and parks / restores mod folders. Covers the elevated helper the USER starts (Genshin runs as admin, and Windows silently drops input from anything that is not), the per-mod verification loop, how to get a character on screen, and the rules: **never click anything that spends or sends, and never press Enter in the overworld (it opens chat)**. Also read it before **changing how GameView reads `d3d11_log.txt`** (a bug report against `reload` / `log`): the log is buffered, 3DMigoto goes silent while it loads Resource files, and `Tools/GameView/tests/` has the replay and parser tests |

**A REFACTOR OR NEW SUBSYSTEM: GET THE END SHAPE APPROVED ON ONE LITERAL EXAMPLE FIRST (2026-12-15).** The GI fixer
refactor took a month, and its shape ([`RemapFixerShape.md`](AI%20Agent%20Help/Design/RemapFixerShape.md)) was approved
only three weeks in. Once it was approved, the rest took ten days. Write the hardest case end to end in the target shape
and get it approved before slicing. **The example must be the WHOLE thing, never a sketch with `...` for the hard parts,
and never quote its size against real code** (2026-12-15: a "~220-line" WWMI Lynae sketch, compared with the 966-line
list, came out at 866 once written in full -- the maintainer approved a shape that only looked simple). Then:

* The approved example is the spec, and the compiled code follows it.
* Measure the existing API in a scratch copy before proposing an addition.
* Keep the `.pyd` you are changing from.
* Read `ini fixed N/M` before an A/B's `IDENTICAL`.
* Read every folder the old-vs-new effect check changes before any in-game epoch.

See [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "A REFACTOR: GET THE END SHAPE APPROVED ON ONE LITERAL EXAMPLE
FIRST". **The GI refactor is DONE (2026-12-14)**: every GI parser and fixer is one list of edits in that shape. **So is
WuWa (2026-12-16)**: every WuWa builder row is a `<Source>List` (the shared `WWMIList` over the pair's `Table`, plus the
pair's own steps), identical by file to the Python `Tools/Misc/Prototypes/<source>ListTarget.py` on all 72 real mods.
`WWMIFixerConfig`, `WWMIParserConfig`, `makeWWMIFixer` / `makeWWMIParser`, `WWMITextureFacts`, `LynaeData`, the per-pair
`*Fixer` / `*Parser` / `*Textures` files and `genWWMIAssetData.py` are GONE -- every older note below that names them is
history. The WWMI data tables are kept by hand, and `WWMIFixer` / `WWMIParser` hold only WWMI's facts. **And ZZZ (2026-12-17)**:
Miyabi -> MiyabiBlossom is `MiyabiList`, the shared `ZZMIList` over her `Table` (one fixer factory for every target
component), identical by file to `Tools/Misc/Prototypes/miyabiList.py` on her 12 real and 8 synthetic mods;
`ZZMIFixerConfig`, `makeZZMIFixer` / `makeZZMIParser`, `ZZMIModObjs` and `MiyabiFixer` / `MiyabiParser` are GONE. See
[`RemapFixerShape.md`](AI%20Agent%20Help/Design/RemapFixerShape.md)'s "The swap and the retirement". **A `GraphVarApply`
step whose value may be none returns `std::optional<std::optional<T>>`** (an outer `nullopt` files nothing, and the
next step's read throws): it bit twice in the WuWa port.

**BEFORE ANY DESIGN, READ [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'S "DESIGN BEFORE CODE" (2026-11-13).** The
WWMI fixer refactor took about two weeks, and most of it went on design mistakes the maintainer had to correct one at a
time, each costing a build and an ~80-minute check to add and again to remove. They are now eleven questions to answer
in the proposal before writing code: which layer it is, whether the API already does it, what a new edit does to the
graph, one decision / one source, visible list steps, no hard-coded game data, both languages, does anything read it,
and measure instead of arguing. Plus how to size a check to a change. **For any WuWa remap, read
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A WUWA REMAP NOW" first**: config = choices, game data
= versioned tables, three scenes per epoch (studio, overworld, TEAM MENU), and staging with a `file://` download URL.

**AGENTS CAN LOOK AT THE GAME THEMSELVES NOW (2026-09-23).** Every in-game check used to be a
round trip through the maintainer, and they asked for that to stop: an agent given a remap and the
mod / asset folders should be able to run the whole pipeline alone. `Tools/GameView` is the game
half of that. `compare` shows the same frame with mods and with F9 held (every mod off), and
`reload --mod X` lists the warnings 3DMigoto logged for that one mod. Its first run found every
`VertexLimitRaise` section the fix writes rejected as `Unrecognised entry` by the old-loader GIMI
the maintainer uses. **The maintainer steps in ONCE, at the end, for the final check** (Overview
habit 69). Before that, stop only for what the tool cannot do: the UAC click that starts its helper
(once per Windows session, asked at the start), a game login, anything that spends or sends,
decisions the guides call theirs, and **the new download folders once pipeline step 1 has built
them** -- commit them, stop, and tell the maintainer, who merges them into GitHub's `master` (the
fix fetches downloads from `master` at run time, so until then every download 404s). A remap is tested on **every** mod of the character in the folder
they name: `mods <IMP> only <mod> --from <folder>` swaps one in, and the previous one goes back
where it came from. On WuWa, a frame dump with XXMI's WWMI call/debug logging on froze the game long
enough for Unreal's watchdog to kill it, and turning that logging off is the maintainer's switch.
**Agents share the machine through a scheduler (2026-12-22):** GameView refuses any command that touches the
game or `Mods/` until you `task register`, `task acquire` and pass `--task <ID>` -- read Game View's "YOU SHARE THE
MACHINE" first. For in-game remap work, also Creating Remaps' "AN EPOCH IS MANY TURNS".
**No screenshot may show the player's game UID** (bottom right in both games). GameView cuts the
bottom of every capture for that, and an image from anywhere else is cropped the same way before it
is kept or shown. See [Game View](AI%20Agent%20Help/GameView/CLAUDE.md).

**A NEW `char <-> skin` REMAP HAS A FIXED PIPELINE (STEPS 1-14, NO 8 SINCE 2026-10-13), WRITTEN DOWN BY THE MAINTAINER
(2026-09-23).** In short: downloads -> RemapDraft -> mod data in the API (vertex group remap,
hashes, indices, ...) -> identity mods of both -> prototype `char -> skin` from the library API, noting its gaps -> test it on
a VARIETY of mods -> port it into the API, filling each gap with a new or extended module
(`GraphGroupEdit`, `RegEdit`, `GraphEdit`, `IniResource`, `ResEdit`, tools), A/B'd identical to the prototype -> the
audit -> the IN-GAME AUDIT by a game subagent, in epochs, which is where the port is tested on ALL the mods -> the
same prototype / test / port / audits for `skin -> char` -> **step 12, CODE REVIEW EPOCHS (the maintainer, 2026-12-17)**
-> README and Sphinx docs -> **step 14, THE CONFIDENCE GATE (the maintainer, 2026-12-25)** -> the maintainer's final check.
**Step 14: BEFORE YOU ASK FOR THE FINAL CHECK, BE CONFIDENT THAT THE REMAP IS PERFECT AND CONTAINS NO MISTAKES.** The final
check is a quick verification, never the place where mistakes are caught: the maintainer is tired and will not babysit
agents (the Chisa remap should have taken 1-2 days and took weeks). Confident means the last in-game epoch of EACH
direction found nothing on the very build you hand over, and no flagged item is open, unsure or only checked in files.
**If you are not confident, do not hand over a list of faults**: write a REFLECTION (did you use every epoch
effectively, correcting ALL the mistakes a game or review agent flagged before starting the next one; why it took so long, why it still
failed, what is challenging you, and an ETA of when the remap will finish), then ask permission to redo parts of the pipeline. On their yes, ALL epoch counts
reset. See Creating Remaps' "THE CONFIDENCE GATE".
**Step 12: a read-only review agent judges both directions' fix -- the compiled list and its Python twin -- for the
SIMPLICITY and TRANSPARENCY of a list of `BaseIniGraphEdit`s, measured against the 4.x API's
`data/IniFixBuilderData.py.txt` / `IniParseBuilderData.py.txt`, which is what the refactor is bringing back.** You fix
what it finds (A/B, sweep, in-game re-shoot of anything that could move), and a new agent runs the next epoch, until
one finds nothing -- at most 10, then step 14. See Creating Remaps' "THE CODE REVIEW EPOCHS".
**DO THE FIRST THING RIGHT (2026-09-27).** A mistake early in the pipeline costs exponentially more
later: Neuvillette's torn / folded / clipping coat was one wrong vertex group step, and cost two extra days of
back-and-forth debugging that a correct RemapDraft would have avoided. **And observe in game diligently** --
every angle (drag left / right and up / down), every distance (scroll), every toggle, a timed series, the
overworld (WASD; the menu's clock sets the time of day), always against the mod on its own character: most
of the faults the maintainer reported were visible in the agent's own screenshots. See Game View's "Observing
a remap in game".
**After the RemapDraft, a vertex group BEHAVIOUR audit (2026-09-27)**: the mathematically closest group
is not necessarily right for a cape, coat tail, flap or skirt -- predict how each such part moves on the
target's bone (Neuvillette's coat tore on a component seam, swung on the knees, folded on the skirt bones and
clipped on the pelvis). See Creating Remaps' "THE VERTEX GROUP BEHAVIOUR AUDIT".
**AND AFTER THE AUDIT OF EACH COMPILED FIX, AN IN-GAME AUDIT BY A GAME SUBAGENT, IN EPOCHS (the maintainer's rule,
2026-10-13).** The maintainer's final check is simple: in game, every angle of every mod and every toggle variant,
original against remap, in the character studio and the overworld. LynaePeppermint -> Lynae was rammed through in
under a day without that, and then cost days of rounds in which the maintainer found nearly every bug -- each one
visible in a screenshot the agent could have taken. So a game subagent now does that check first: one EPOCH is every
mod, every toggle, every angle, original (or a `<Mod>Restored` copy if the original is broken) against remap, plus
the overworld if the skin is owned; it reports every issue, the remap agent fixes them, and it runs another epoch,
until one finds nothing. Only then does the maintainer look -- to approve, not to find bugs. See Creating Remaps'
"THE IN-GAME AUDIT".
**HARD LIMIT: 10 EPOCHS PER DIRECTION (the maintainer, 2026-10-16).** If the 10th epoch still is not clean, STOP:
write up what is open and go to step 14 (a reflection and a request to redo; a yes resets the count). Lynae <-> LynaePeppermint ran for days
with new bugs in every round; do not start an 11th. **Spend the budget on MECHANISMS, not on one number per epoch
(2026-10-26):** Aether <-> AetherHeaven used all twenty, most on drape magnitudes probed one value at a time. Bracket a
magnitude yourself between epochs (prototype options, a few variants, `Tools/Misc/Diagnostics/cardSeries.py`), and
make the game agent report the same NUMBERS every epoch -- its eye called a cape slit fixed that its own metric next
epoch measured at twice his. See Creating Remaps' "RUNNING THE EPOCHS: what twenty on Aether taught".
**USE EVERY EPOCH TO THE FULLEST (the maintainer, 2026-12-23, and again 2026-12-27): follow "The epoch gate" at the top of
this file.** Jinhsi <-> JinhsiBlossom was reported done with four reverse epochs unused and three flagged spots unsettled;
Hiyuki <-> HiyukiNoire counted three of its own looks as epochs and called the last one clean with a whole form unseen.
**"CLEAN" MEANS THE EPOCH FOUND NOTHING -- AND A REMAP ADDS NO SHADER OR TEXTURE IT CAN DO WITHOUT (2026-10-17).**
Filing an epoch's findings as limitations afterwards does not make that epoch clean; say which limitations are
MEASURED to be out of reach and which only "cause not found", and hand the second kind over as open. Before starting
an epoch, re-shoot every item fixed in ANY earlier epoch on the new build yourself: one Lynae build brought back an
epoch-6 fault and voided an epoch run. And from the maintainer's GI experience: **game shaders break on updates far
faster than meshes or textures**, so a remap reaches for its own `.hlsl` or an extra texture (TexFx-style glow or
luminosity channels included) only when a measured fault has no other fix, and lists every shipped shader as an
update risk. Lynae <-> LynaePeppermint ships ten. **BUT "NO SHADER" MEANS NOT AS THE FIRST FIX, NEVER "DOCUMENT A
LIMITATION INSTEAD" (the maintainer, 2026-10-25):** "if you are backed into a corner with no other options, I rather
you change in game shaders, than to back out and document it as a limitation." Once registers, texture edits,
downloads and routing are exhausted, a fault a shader can fix -- transparency, a cut-out, a glow -- is fixed with the
source's own game shader (`WWMIFixerConfig::Shader`), and before closing a pair every limitation in
`Docs/src/remapGrading.rst` is re-asked "would the source's own shader fix this?" (Creating Remaps' "A REMAP ADDS NO
SHADER OR TEXTURE IT CAN DO WITHOUT"). **The game is also the maintainer's**: ask before driving it in a
session where they may be playing, and if an "Application Hang Detected" dialog appears, press its OK, look at
the game before any other input, and tell the maintainer if it closed (their rule, 2026-12-23). See
Creating Remaps' "RUNNING THE EPOCHS: what eight of them on Lynae taught" and Overview habits 116-118.
**THE MAINTAINER RAN CHANGLI <-> CHANGLINYMPH'S FINAL CHECK THREE TIMES (2026-10-25/27), AND EVERY EXTRA ROUND WAS
AVOIDABLE.** Four "limitations" handed over as done were fixed within a day with the source's own game shaders, and
one epoch never reached the overworld because nobody had asked for "Wear Outfit". A brief also called a behaviour
"not a fault" without checking the original. Then two later reports turned out not to be remap bugs at all, each
settled by measuring rather than reasoning: a shape-key buffer the overworld character kept from before the mod
was loaded, and a mod's own auto mode, checked against the original outfit. Read Overview habits **128-133**
(earn a limit; verify every "not a fault"; measure the report and the original; re-fix every copy the game runs;
state a reload does not reset; ask for game permissions up front) and Creating Remaps' **"COPYING A GAME SHADER
ONTO THE OTHER CHARACTER: the checklist"** -- vertex signature, constant-buffer registers, no `ref ps-tN` (the
overworld's layout differs), effect-only overlays, the source's own cut-off, the camera-near fade, `fxc` before
the game.
**CHISAPARFAIT4 RENDERED ITS WHOLE SKIN BLACK ON CHISA (2026-10-27), AND FINDING IT TOOK MINUTES WHILE PROVING IT
TOOK HOURS.** The cause was one line: a command list the fix copies from the mod runs AFTER the fix's texture list,
and it bound the mod's `.jpg` detail code map on `ps-t2`, which is Chisa's DIFFUSE. Every pre-flight check passed.
What found it was reading the remapped section in the order 3DMigoto runs it. What nearly un-found it was the game:
WuWa **stops rendering while the Claude window has focus**, so a screenshot can be a frozen frame from before the
change, and `GameView crop` re-cuts the LAST screenshot. Read Overview habits **134-137** (a vague report means go
and look; prove every probe with A B A B on live frames; hand the maintainer the `AG_REMAP_REPO` command, in
PowerShell, for a fix that is not merged; read the generated section in execution order) and Creating Remaps'
"A CARRIED LINE OF NO KNOWN ROLE ON A REGISTER THE PLAN BINDS".

**After every prototype and every compiled fix, a full AUDIT (the maintainer's rule, 2026-09-27)**:
against every mistake earlier agents made and every issue you hit, and against every mod a person
COULD make -- some characters have almost no mods to test on, so the fix must be right for the ones
nobody has, and the worst outcome is an external user reporting a remap bug on GitHub or GameBanana.
The audit of NeuvilletteMelusent -> Neuvillette found four lessons from the other template missing,
and a fix run that silently deleted a mod's recolour `.ini`. See Creating Remaps' "THE AUDIT GATE".
Each step's detail and tools are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s **"THE MAINTAINER'S REMAP
PIPELINE, END TO END"**, its first section. Read it before starting any new pair.

**CHARLOTTE <-> CHARLOTTEHURLOCK IS COMPILED BOTH WAYS (2026-09-24), THE FIRST PAIR AN AGENT RAN
THROUGH THE WHOLE PIPELINE ALONE -- AND FIVE OF ITS FINDINGS ARE IN SHARED CODE, NOT CHARLOTTE'S.**
`isKeyFullyCover` counted an EXTERNAL `run =` (ORFix, TexFx) as covering every key, so the merge left
a slot that calls ORFix itself undrawn (Charlotte in her own outfit under the skin's hair). A hash two
characters share now votes for neither in the classifier (`61b441bd`, YelanTranquil's and
CharlotteHurlock's eyes). A fix-library path is matched case-insensitively. The merge template tells a
**texture-only recolour** (`this =` on the skin's slot texture hashes, now `tex_<slot>_<role>` rows)
from a file that only **watches** the skin (a help overlay or a merged master's `$active` section),
which now gets its own sections on the target's hashes and nothing drawn -- the old script's shape. And
**namespace-merged mods** (`namespace_merge.py`: every key under `if $\<Char>\Master\swapvar == n`)
were misread three ways (classification, the index rewrite's window, where the draw lands) -- fixed,
proved against a de-namespaced control, and checked in game on HuTao4 / CherryHuTao4. A merged member's
TexFx registers (`ps-t69` / `ps-t70`) are cleared after its draw now, or they colour every later
member's outline. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "CHARLOTTE <->
CHARLOTTEHURLOCK" and "A NAMESPACE-MERGED MOD", and [Game View](AI%20Agent%20Help/GameView/CLAUDE.md)'s
outfit-shop notes (**a second `Esc` in the shop opens the Paimon menu, which shows the UID top LEFT**).

**"JAGGED POLYGONS" OR SHARDS ON A REMAP ARE USUALLY THE GAME'S INDEX BUFFER, NOT THE VERTEX GROUPS
(2026-10-10/12).** A Fischl mod's dress, which the mod never draws, was downloaded and drawn over its own
vertices; an audit found the same bug in six more mod shapes (the skip inside a CommandList, a variant that only
skips, a variant that turns the mod off, a skin slot in some variants, an empty split, a section in a sibling
`.ini`), all fixed on branch `fix-fischl-undrawn-dress`. Run `Tools/Misc/Diagnostics/checkUndrawnDL.py` on the
fixed folder first. The same work found that a merged master whose sections only `run =` their lists got NO
`NNFix` (CherryHuTao on Hu Tao rendered neon green; 24 of 245 sweep mods), and that its first fix doubled the
call after draws -- which `bareFixCalls.py`, already in the repo, catches. A mod GREEN on its own outfit and right
on the target is the old mod, not the remap. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s
"A DOWNLOADED INDEX BUFFER OVER THE MOD'S VERTICES" and "AN IN-GAME ROUND OVER MANY MODS", and
[Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s habits 110-115 (prove shared-code changes by a sweep, read a
checker's "checked N" before its zero, hand-edit then code, sub-agent audits, journal your folder moves).

**A MOD THAT ONLY REPLACES TEXTURES (`hash = <a texture> / this = Resource...`) IS REMAPPED ON EVERY GI
TEMPLATE NOW (2026-10-07); BEFORE, ONLY THE MERGE CARRIED IT.** A synthetic recolour lost its texture on all
48 classic and component directions, and one with its section named after nothing classified as nothing
(0 of 48 found). Texture hashes one character alone claims now vote in the classifier, both parsers bind the
override in place of the download (`GIMITemplateParser::textureOverrides`), and the component fixer fetches a recolour's downloads
before it splits. Which files draw the source's model is a table: an icon file, a position watcher, a
face-only or shared-texture recolour, and a tweak whose sibling `.ini` draws the mesh each keep only their own
sections (each used to draw a second vanilla model over the real mod). A recolour's binding follows the
download's register, so the skins whose download layout was wrong (LisaStudent, XianglingCheer, CherryHuTao and
the rest #286 fixed) lost it until that fix. Seen in game on all three templates with channel-rotated test textures,
and it moved one Integration Tester golden (a Kirara mod forced to Rosaria now draws nothing of Rosaria). See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A RECOLOUR BY TEXTURE HASH ALONE" and
[Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s habits 101-104 (committing beside a user's work, merging in a
worktree, comparing fixes of different folder sets, and goldens that move with what a file draws).

**A SIBLING RECOLOUR KEEPS ITS TOGGLE NOW, AND THE FIRST WAY OF DOING IT MADE EVERY UNDO DELETE THE
AUTHOR'S `[Constants]` (2026-10-10).** CherryHutao6's `left` key (textures.ini's `$color`) did nothing on Hu
Tao. One `.ini` cannot read another's variable: 3DMigoto names a file with no `namespace =` after its PATH,
and a path reference stops at the first space -- measured in game, not argued. So the fix declares a copy
(`$colorRemapRef`) in a `[Constants]` of its own (3DMigoto merges repeats), drives it with a copy of the
sibling's key section, and binds the recolour after the download under the same `if`. The remover deleted
sections by NAME wherever they sat, so that `[Constants]` took the author's with it on undo while every suite
stayed green; a fix / re-fix / undo cycle on a real copy found it (Overview habit 106). The same report's
"current build" was `master` while the maintainer's launcher ran uncommitted work (habit 105). See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A RECOLOUR'S TOGGLE IS CARRIED".

**THREE LATER CHARLOTTE REPORTS, THREE DIFFERENT ANSWERS, AND NONE OF THEM WAS THE VERTEX
GROUPS' FAULT (2026-09-24).** *Black shards on a cardigan*: a skin's slots draw on
DIFFERENT pixel shaders, and her body had been routed through the skin's hair-shader slot
(`GIMIComponentFixerConfig::Component::objSlotIndices` gives each source object its own slot now).
*Skirt triangles up to the chest*: the merge downloaded index buffers for slots the MOD never draws
(it skips the component and declares no section for them) and drew them over the mod's own vertices;
such a slot is now left undrawn (`IniParseData::isUndrawn`). *Turquoise turned red*:
the fix was right -- the mod's textures ARE red, and the maintainer's old-loader GIMI rejects the
newer-API lines that bind them on its own character. Each was settled by ONE hand edit of the fixed
`.ini` or one look at the mod's texture, before any code changed (Overview habits 79-80). And
`GameView reload --mod` had been answering "no warnings" over real ones by reading only until the
log paused (habit 78) -- fixed, but distrust any earlier empty answer from it. Creating Remaps' Charlotte
points 8-9 and its START HERE table map each symptom to its cause.

**YAOYAO <-> YAOYAOBAMBOO IS COMPILED BOTH WAYS (2026-09-27), AND FOUR OF ITS FIVE SHARED-CODE FINDINGS ARE ABOUT
MERGED MASTERS.** The two characters SWAP their diffuse alphas (her body shader reads 255 as a glow:
`GIMIMergeFixerConfig::diffuseEdits`), share one face hash (`faceOnlyWhenMoved`), and the synthetic skin masters found
the merge re-issuing branch 0's textures in every branch, a single-slot object undrawn in a branch that left it to the
game, and untrusted-name slots never shifted (`byNameOf`). **And GameView's arrow keys never reached a mod's
`vk_...` toggle** -- `key --vk`; a round of identical toggle pairs had proved nothing. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "YAOYAO <-> YAOYAOBAMBOO" and
[Game View](AI%20Agent%20Help/GameView/CLAUDE.md)'s "When it does not work".
**Its two last faults (2026-09-29) are both general.** *Dark shards in layered hair* were the OUTLINE
shell of the hair's inner faces, which `Component::innerOutlineObjs` (core `InnerLayerOutline`) now
zeroes per triangle. They were found only after five wrong guesses, by eliminating WHAT first and then
painting one index slice's outline at a time (`Tools/Misc/Diagnostics/outlinePaint.py`; Overview habit
82). *White cheeks, on her own outfit too*, were a face swap that had existed all along and NEVER RAN:
the face hash is shared with the skin, and a versionless `ModMappedAssets::getKey` looked only in the
skin's newer bucket, so the face was never classified. Charlotte had the same gap, now fixed with it
(habits 81 and 83).

**LUMINE <-> LUMINEHEAVEN IS COMPILED BOTH WAYS (2026-09-29), AND ITS TWO LESSONS ARE ABOUT WHAT NOT TO CARRY.** The skin
is previewed in the character menu's Dressing Room, not the shop, and no asset repo has it (a frame dump built its
downloads). The two characters draw DIFFERENT face meshes, so a face atlas cannot move between them: no face is carried
either way (the lashes vanished when it was). Yaoyao's head fix was half right here: the diffuse alpha (orange hair
without it) yes, the band move (it gilded her hair) no. Older mods' metal map at `ps-t2` needs `SourceLayout::Plain`. And a
skin mod written in the game's register order got a doubled role from a per-register download (dark eyes on Lumine):
`GIMIComponentParser::Table::downloadsByName`, new and off by default. **The maintainer's first check (2026-09-30) found
two more, both general:** a mirrored inner layer pokes through a coat that models its own lining (grey polygons;
`Component::mirrorBackedReach` gives a triangle with a layer facing the other way right behind it no twin), and a skin
slot holding cloth beside hair went to her head draw, which shades everything as hair (white sleeves yellow in shade;
the slot is SPLIT per triangle by light map band now, hair to her head and cloth to her body:
`GIMIMergeFixerConfig::Slot::splitFrom`), and small dark red squares on a layered jacket were the skin's wider OUTLINE shells coming through
it (Yaoyao's `innerOutlineObjs`, on body and dress; a band move had only darkened them). **Then three that reach
every agent-built pair (2026-09-30/10-01):** a mod's TexFx call names its OWN character's layout (`T.0` plain, `T.1`
normal map), so both multi-component templates now move it onto the target's (`texFxLayoutSwitch`, on by default --
eleven directions had been missing it); a two-sided source shader textures back faces through `TEXCOORD1`
(`Component::mirrorBackUV`); and a glow (diffuse alpha 255) the target tints gold is cleared WITH its brightness baked
into the colour, tapered so bright blues do not clip to cyan. **Before "fixing" a slot layout two configs disagree
on, trace both through `ORFix.ini`** (Creating Remaps' "A FIX LIBRARY DECIDES WHAT A PASS READS"): YelanTranquil's
slot C differs between its two configs and renders identically, and the "fix" lost two verified texture edits. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "LUMINE <-> LUMINEHEAVEN".

**LYNAE <-> LYNAEPEPPERMINT IS COMPILED BOTH WAYS (2026-10-06), THE THIRD WUWA PAIR, AND THE REVERSE MERGES TWO
COMPONENTS ONTO ONE SLOT.** Lynae's props slot renders through a glass / foil layer that ordinary cloth barely
reaches (137 pixels for her own props in a vanilla frame dump), so the skin's coat and jacket both go through her
jacket slot, the second in a copy `.ini`. On a target past 256 bones that copy needs
`WWMIFixerConfig::copiesShareSkeleton`: without it the copy's skeleton was zero for the other slots, and its repeated
bone-data marker and shape-key overrides drew the whole model as giant polygons. (Superseded: both now draw from the mod's
own `.ini` on her lower-body slot, and the flag and its `copyMerges` step went on 2026-11-09, inert on all 107 mods.) `Binding.srcComponent` had never been
bound to Python. And two black bands down the backs of her thighs were her lower body's OUTLINE pass (`30ab50e7`,
which an earlier note had called her sheer pass) drawing with a flat white outline mask. **And a "second shadow body, only when she moves" was the fix's own
skeleton remap running at the top of every slot's merge list** -- windows of different ages, so the parts of one body
were drawn a frame apart; it now runs once a frame, latched on the host's `$object_detected` (every target past 256
bones, ChisaParfait -> Chisa included; `Tools/Misc/Diagnostics/wwmiRemapLatch.py`). Such a ghost needs the character
to RUN: turning her in a menu moves no bones. **And legs tapering to spikes at her feet (Lynae4, 2026-10-10)** were a
component the MOD hides -- its section draws nothing, so none of the fix's additions landed and that slot's bone window
was never merged; such a section is now treated as an undrawn slot and gets the merging hide section. **A face warmer
than the body (Lynae5)** was the body's `ps-t2` MATERIAL-CODE map: skin is code 0 on Lynae and 4 on the skin, so it is
swapped both ways (`lynaeSkinCodeSwap`, gone since 2026-11-09: her own shaders draw those parts now), and `TextureFile` reads single-channel 8-bit `.dds` it used to call empty.
**Eyes flickering to the skin's colour** were one pass drawn with either of two vertex shaders frame to frame, the
texture lists gated on only one -- union every skin's and dump's vertex shaders per pixel shader. **A mouth twitching
open on a blink** was the shape keys: the game drives them by SLOT and the two skins number them differently (2 of 105
at the same index) -- `WWMIFixerConfig::shapeKeyOrder` rewrites a mod's shape-key buffers in the target's order, from
`Tools/Misc/Diagnostics/wwmiShapeKeyOrder.py`; check it for every WuWa pair. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "LYNAE <-> LYNAEPEPPERMINT".

**CHANGLI <-> CHANGLINYMPH IS COMPILED BOTH WAYS (2026-10-20/21), THE FOURTH WUWA PAIR, AND THE FIRST WHOSE TWO
CHARACTERS READ A DIFFERENT BLEND WIDTH.** Changli writes four influences a vertex and her skin eight, and the game reads
the blend through the TARGET's layout: `WWMIFixerConfig::targetInfluences` widens and NARROWS (heaviest slots, a repeated
bone merged). Her older mods name texture hashes from before her 2.6 rehash, and WWMI-Assets' own git history records
each rehash as a rename (`Tools/Misc/Diagnostics/wwmiAssetLineage.py`; the rows go into `HashData` typed by role). A file
two resource sections declare is named by the one a section USES (and a re-fix must skip its own previous sections, which
only a fix-twice comparison catches); an `.ini` in a mod's subfolder is read when it is LINKED (see below). And alpha MEANS different
things per shader: on the skin's see-through shaders it is opacity (up to 255), on Changli's opaque ones a scalar that
lights the part above ~117 -- so the reverse clamps it, and pads the texels the skin's shader cuts away, or her fine gold
chains draw as dark cords. **Since 2026-10-25 every one of its four shader-shaped limits is FIXED with a game shader**
(the maintainer's rule above): the skin's sheer dress and shawl are drawn on Changli by HER OWN see-through passes (a
screen-door dither, not a blend), and Changli's tattoo and feather glow on the skin by HERS -- the glow through the new
`SourceComponent::overlay`, because her whole upper-body shader drew the dress dark red there. A copied shader must
fit the target draw's vertex outputs and constant-buffer registers (a missing `COLOR0` shifted every input), and
carry the overworld's camera-near fade: each character reads it from a different place, so the copies stayed solid
while the body dithered out (fixed 2026-10-26; forward epoch 7 and reverse epoch 8 both clean after it). A mod
component drawn from its OWN mesh files (Changli13's coat) is remapped since 2026-10-24 (`WWMIFixer::readOwnMeshes`). See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "CHANGLI <-> CHANGLINYMPH".
**A REFACTOR BRANCH MUST TAKE `master` IN, AND ITS OWN SWEEPS CANNOT TELL YOU WHEN (2026-11-06).** `add-miyabi` refactored
`WWMIFixer` for 88 commits without merging `master`, which meanwhile gained ~900 old-style lines there (Changli's game
shaders, overlays, own meshes, linked-.ini glow; ChisaParfait4's carried-code-map rule). Every sweep compared the branch
with itself, so all said SAME while the branch lacked all of it; Changli13's "pre-existing" errors were that gap. The
merge re-expressed each feature as API (`WWMIBlend::componentBlend`, `IniParseData::linkedLines`, `GraphVarRename`,
`IfTemplate::removeEmptyBlocks`, `ShaderDraw::before`) and was checked AGAINST A `master` BUILD, normalised for the
refactor's deliberate changes (texture names, placement beside the `.ini`) -- which also showed three master defects
(unbound declarations, an undeclared list, a toggle group paired with the wrong panel texture). Build the other side and
compare to it; see Creating Remaps' Changli section for what moved where.

**AETHER <-> AETHERHEAVEN IS COMPILED BOTH WAYS (2026-10-25), LUMINE'S TWIN, AND ITS DRAPES TOOK MOST OF THE EPOCHS.**
Four shared-code findings: a slot section that only says `handling = skip` is a hidden slot (the merge drew the skin's
bangs on a mod hiding them); two drawn objects reading one diffuse get an edited file each (Aether9's glows went out);
the merge template has `pushAway` now (`GIMIMergeFixerConfig::Component::pushAway`, sharing `VGPushAway::displacement`);
and a band move can be gated by the diffuse's HUE -- his shader keeps a surface's hue in shade where the skin's
multiplies a tinted ramp row. A cape between two wrong bones is a `splitGroups` SHARE (60 / 40), and a drape MODELLED
splayed out needs a displacement rather than a bone: hand-edit the fixed `RemapPosition.buf` to prove it first. Judge
drape from full-size crops in a strip across rounds, never a sheet thumbnail. **Then (2026-10-26) three more, all
opt-in or bug-only:** a light map toggled against several diffuses gets a band edit per diffuse
(`GIMIComponentFixerConfig::lightMapPerDiffuse`), the merge has `splitGroups` too, and in a merged master a member that
borrows another branch's ib takes THAT branch's textures (a variant without eyes drew them with the body atlas). **Both
directions stopped at the 10-epoch limit, handed over OPEN.** See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "AETHER <-> AETHERHEAVEN".

**NEUVILLETTE <-> NEUVILLETTEMELUSENT IS COMPILED BOTH WAYS (2026-09-25), AND THE SKIN HAS ONE REAL MOD --
SO FOUR SYNTHETIC ONES WERE BUILT, AND TWO OF THEM FOUND LIBRARY BUGS.** The skin's main mesh is an UNNAMED
component (`""`, filed as `NeuvilletteMelusentMain`), which the merge could not name (`Component::modTypeName`);
every skin component carries a 12-byte Texcoord where Neuvillette reads 20 (`GIMIMergeFixerConfig::texcoordStride`);
a 16-bit mod had every merged `drawindexed` HALVED; and a mod whose mesh binds no textures and recolours in a
SEPARATE `tex.ini` now carries the recolour over (the mesh file reads its siblings' `this =`, the recolour file
defers). Forward, three shared-code bugs: a merged master's `.ini` GROUP whose object is empty in one variant bound
the SOURCE's raw buffers on the target's hashes (the variant shattered), a component OWNER that drew nothing dropped
the hide sections, and a generated copy bound downloads it never declared. `texRegsByName` now believes a file's
NAMES only when the section makes no fix call of its own and every name is one distinct role -- one mod labels its
textures one position off and drew flat yellow. **Build synthetic variants from the identity mod for a skin with few
mods** (`Tools/Misc/Prototypes/neuvilletteMelusentSynth.py`), and **run every fix twice**: a re-run found a resource
the second pass stopped declaring. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s
"NEUVILLETTE <-> NEUVILLETTEMELUSENT".

**THE PYTHON CONSTANTS ARE THE BOUND C++ ONES NOW (2026-10-01).** `IniKeywords`, `FileExt`,
`FilePrefixes`, `FileTypes` and `IniGraphModObjKeywords` are plain strings (`IniKeywords.Hash` is
`"hash"` -- there is no `.value`), `DownloadMode` / `RegFillMissingMode` / `IniGraphReplaceMode` /
`IfPredPartType` are `py::enum_`s, `Version` is one version (formerly `CppVersion`) and
`VersionSet` the collection the pure-Python `Version` was, and `IntTools` / `IniNamingTools` are
the bindings formerly prefixed `Cpp`. A prototype written before then needs `.value` dropped and
those names updated. **Before deleting any pure-Python module, grep the bindings for its name as a
string**: one deletion broke a merge's copy naming while every test stayed green. See
[Architecture](AI%20Agent%20Help/Architecture/CLAUDE.md)'s "THE PYTHON CONSTANTS ARE THE C++ ONES NOW".

**A COUNTER THAT CAN ONLY EVER BE ZERO READS EXACTLY LIKE A ZERO THAT MEANS SOMETHING
(2026-09-10).** Two of this repo's own summary lines were saying nothing, for weeks, and both
looked like ordinary results. The run reported *copied 0 files from existing downloads* on every
mod --- which reads as "this one had no repeats" and actually meant the download cache had been
unreachable since the strategy builders were de-flyweighted, so one XingqiuBamboo texture was
fetched from github **36 times** in a run. And *fixed 1 Blend.buf files* was a set keyed by path,
so it could not distinguish one file from one file remapped twice --- which a merge does by
construction. **When a number looks right, check that it is capable of being wrong**; both of
these were found by counting the log lines rather than reading the summary. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "Verifying".

**A DOWNLOAD THAT FAILS AND THEN WORKS ON A RE-RUN WAS THE NAME LOOKUP, AND IT RETRIES FOR ~23s NOW
(2026-10-02).** Tallied over every earlier session's transcript, the flaky failure was always
`Could not resolve host: github.com`, and it outlasted the old retry window (3 attempts, 1s + 2s).
`FileDownload` now makes 6 attempts (waits 1/2/4/8/8s, `maxRetryDelay`). It shares one DNS cache,
TLS session cache and connection pool across the process (a curl share handle), so a run resolves
each host about once. It also aborts a transfer stalled for 60s. `DownloadCache::markHostUnreachable` gives
every other file on a dead host one quick try, so an offline run pays the back-off once.
**If you touch that sharing, keep the retry's cache bypass**: libcurl caches FAILED lookups too, and a
retry that read one would fail instantly without asking the resolver. Habit 89 in
[Overview](AI%20Agent%20Help/Overview/CLAUDE.md) has the method; [Testing](AI%20Agent%20Help/Testing/CLAUDE.md)
has a compile line for `FileDownload_curl_test` that links (its header comment now carries it too).

**HOW FAST IS THIS LIBRARY AGAINST THE OLD PURE-PYTHON SCRIPT? MEASURED, AND EVERY ROW IS A WIN NOW
(2026-09-20).** Over 22 of the maintainer's own mods, with `--download Disabled` passed to **both**
(their defaults differ, and without it one side is timed doing network work the other refuses):
**1.62x** faster fixing each mod by its own invocation (99.1s vs 61.3s), **1.57x** fixing the whole
folder in one (85.8s vs 54.5s), **2.52x** on `Ayaka6` (244.2s vs 96.8s), and slightly ahead on
startup too (0.80s vs 0.74s).

**Both rows this library used to LOSE were fixed costs with nothing to do with remapping a mod, and
both went the same day.** Startup was **1.59s**, which made the per-mod row a dead heat (105.4s vs
107.9s): an eager `numpy` import worth 240ms of every run, plus `BaseAhoCorasickDFA::add` rebuilding
the whole automaton per keyword (0.40s to file the library's own 49 mod types). **The DLL sizes this
file used to blame are not it** -- `libz3` (16 MB) loads in 11ms, `core.pyd` in 28ms. And texture
editing was **~2x SLOWER** (20.3s vs 41.7s on the six mods that edit textures; **1.32x faster** now,
24.4s vs 18.5s): a texture edit costs **7.3x** less than it did that morning (a 4096x4096 `BC7`
round trip 2.84s -> 0.35s, beating Pillow's 0.62s) after three byte-identical changes -- a gamma
lookup table, **decoding `BC7` per block across threads** instead of through
`CMP_ConvertMipTexture`, and one linear pass for the gamma instead of 33 million
`getPixel`/`setPixel` calls. The decode alone was **85%** of a texture edit and is 11.8x faster;
`BC1` is deliberately NOT claimed, because the one `BC1` texture in the corpus decoded differently
the two ways (1456 of 67M bytes, off by one) -- found only by decoding all 171 corpus textures both
ways, which is how a format gets qualified here.

See [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "Startup: where the 1.59s went" and habit 62
(a stage whose boundary you did not check is a stage you invented --- make the parts sum to the
whole), [Architecture](AI%20Agent%20Help/Architecture/CLAUDE.md)'s "`add` on an Aho-Corasick
automaton is a FULL REBUILD", and
[Texture Editing](AI%20Agent%20Help/TextureEditing/CLAUDE.md)'s "AND THEN THE DECODE WAS ALL OF IT".
The advantage also grows with the
`.ini`: `Ayaka6` (194 `.ini`, ~200 toggles) is **244.2s -> 96.8s**, producing the same 193
`RemapBlend.buf` contents. `--compressTextures` is ours alone and costs 10-14x
(`CherryHutao1` 19.6s -> 278.8s for a 4x smaller file); at default settings **both** write
uncompressed 32-bit `.dds`. Full table, method and caveats in
[Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "The old pure-Python script vs the C++ API,
measured", and the trap that nearly made the numbers meaningless is its habit 60: **the two sides'
summary counters do not mean the same thing**, so compare hashed artifacts, never the reported
counts.

**Whatever your task is, read [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "Working a
feature or bug request here: the habits that pay" first.** It is over a hundred short habits (150 as of 2026-12-22), none of
them about the domain, all of them about how *this* codebase fails --- and the failure mode it opens with
is the one that has cost the most time by far: **code that runs, logs success, and does nothing.**
"The run was clean" is never evidence here. It also covers the two test trees (grep both, or you
will conclude there is no coverage when there is), when a divergence from the old script is *not*
a bug, and how to prove a refactor changed nothing.

**CLEAN UP AFTER YOURSELF BEFORE YOU CALL ANY TASK DONE (the maintainer, 2026-11-23).** Agent sessions had left
**~518 GB** of A/B copies, regression sweeps, scratch builds and logs in `C:\Users\3dark\AGRemapBuild`, a quarter
of the maintainer's SSD, and none of it was ever deleted. Keep your scratch output in your session's scratchpad or
ONE task-named folder, and delete everything you made before your final message: copies of fixed mods, sweep
`work` folders, frame-dump extracts, synthetic corpora, scratch builds, `.bat` runners, logs and your own
worktrees. Keep something only if the maintainer still needs it, and give its path and size in your report.
**Never delete `AGRemapBuild\cbuild`** (the live build tree, which `Fix-Raiden-Boss\cbuild` links to), and
unlink a junction with `cmd /c rmdir`, never with a recursive delete, which follows it into the target. See
[Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s habit 141.

**AFTER A GAME UPDATE, A PAIR'S LITERAL ABOUT A GAME PASS IS A BUG WAITING; AND MEASURE BEFORE YOU OFFER A RULE
(2026-12-17).** ChisaParfait -> Chisa lost Chisa's dark outlines at WuWa 3.8 because a version-blind pair switch
(`noDraw`) blocked a pass that was a ghost-limb fix at 3.7 and is her OUTLINE at 3.8. It is a versioned
`DrawPasses` row now (`<pass>.draw = none`). Grep a pair's list for any literal naming a pass, register or slot:
each is version data. Prove such a fix on both sides (old version byte-identical, new version moving only the
intended lines, the picture old build against new). And a fix you commit leaves the maintainer's INSTALLED mods
on the old fix until they are re-fixed, which happens only on their word and after a backup outside `Mods`. Separately: when
a mod needs a classification rule, measure the candidate signals on the mod BEFORE listing options, and never list
one that reads the diffuse's colour (Sanhua7's clothing-as-skin had no signal left and is a documented limitation).
See [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s habits 142-144 and
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A PART THE SOURCE HAS NO MATERIAL DATA FOR".

**Three of the newest habits are about not damaging other people's work, and apply before your first
git command (2026-10-26).** The maintainer's checkout is worked on by several agent sessions at once.
**Habit 123: git's stash is one stack per repository, shared by all of them -- never `git stash`,
`checkout -- <dir>`, `clean` or `reset` the whole tree** (a bare stash swept up about 20 other agents'
uncommitted files, and a later pop returned someone else's months-old stash; Testing's older "stash for a
clean baseline" recipe is now qualified for this). **Habit 124: a background sub-agent that can run
builds and git is not a read-only auditor** -- prohibit those in its prompt, and re-check `git status`,
`git stash list` and running processes yourself afterwards. **Habit 125: search `core/include`,
`core/src`, `core/tests` and `py/src`, never `core` or the cpp root** -- `core/xml` is 67 MB and makes
`Grep`/`Glob` time out with an error that reads like "no matches". Separately, a request to add a
**new game** (a fourth `GameTypeId`, like ZZZ was) has an eight-step checklist, including the one step
nothing tests, in [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A NEW GAME COMES
BEFORE ITS FIRST `ModTypeId`"; and refreshing `core.pyi`/`core/xml` after a binding change is a
splice-only recipe, in [Documentation](AI%20Agent%20Help/Documentation/CLAUDE.md)'s "Refreshing the
committed artifacts".

**EVERY DOC COMMENT AND DOCSTRING IS PUBLISHED, AND THE SITE'S READER IS A NEW API USER (2026-10-01).** Doxygen
comments in `core/`, pybind11 `R"(...)"` docstrings and Python docstrings all render on the Read the Docs site,
and an audit that day removed ~1,200 lines of work log from the two reference pages -- dates, "a port of / mirrors
the pure-Python original", "until 2026-09-17 this ...", per-mod debugging stories -- plus ~90 method docs that had
gone plain WRONG (real fixes documented as "Stub for ..."). Write a doc comment as the present-tense contract;
the story goes in `AI Agent Help/` or a plain `//` comment. A new public class or function also needs an entry on
`Docs/src/api.rst` / `coreAPI.rst` (164 exports had none). After changing comments, regenerate `core.pyi` /
`core/xml` (the site renders those, not the sources) and run `Tools/Misc/Docs/auditApiDocs.py --html <build>`.
See Overview habit 87 and [Documentation](AI%20Agent%20Help/Documentation/CLAUDE.md)'s "THE REFERENCE PAGES ARE
FOR A NEW USER", which also has the Linux recipe for regenerating both artifacts (`CASE_SENSE_NAMES = NO`).

**THE REFERENCE PAGES SHOW WHAT A CLASS INHERITS NOW, AND THE HAND-WRITTEN PAGES HAVE SIX QUIET TRAPS (2026-10-02).**
`conf.py` turns autodoc's `inherited-members` on for every Python class (so never write it per class again), and
the Doxyfile's `INLINE_INHERITED_MEMB = YES` does the same for C++ -- which Breathe can only render through
`Docs/src/extensions/doxygenInherited.py`, because Doxygen gives every inherited copy its PARENT's id and the C++
reference is one page (886 duplicate-anchor warnings read raw). When writing pages: `` `x` `` is italics and
``` ``x`` ``` is code, a `| ` line block in a table cell swallows a `code-block`, a README image comes from
`raw.githubusercontent.com` (a `/blob/` URL is not an image), and the command-option tables are a fifth hand-kept
list that had lost `--fromVersion`. See [Documentation](AI%20Agent%20Help/Documentation/CLAUDE.md)'s "EVERY CLASS
PAGE LISTS WHAT IT INHERITS" and "WRITING THE `.rst` PAGES", and [Tools](AI%20Agent%20Help/Tools/CLAUDE.md) for
running the CIPipeline on Windows and the one `core.pyi` line it rewrites as noise.

**A request for a NEW class may describe one that already exists (habit 53, 2026-09-18).**
"Build a `GraphCompose` edit" turned out to be `GraphInherit` with one pluggable piece added, and
the maintainer, shown that, chose to extend it. Before the first header of any new
`regEdits`/`graphEdits`/`graphGroupEdits` class (or any strategy), grep the family for the
primitive it would call. If something already does the core of it, show it and ask: extend,
subclass or rename.

**A PROTOTYPE IS BUILT FROM THE LIBRARY, NOT BESIDE IT (2026-09-22).** The maintainer's standing
complaint, about every agent: prototypes under `Tools/Misc/Prototypes/` reinvent what the library
already does. `chisaParfaitFix.py` hand-rolled its whole texture half -- re-parsing the `.ini`,
expanding `$swapvar` toggles by string, writing `.dds` files and resource sections as text -- while
only its blend went through `ResRegCollect`, and two shipped bugs (lost toggles, a mod's own `ps-tN`
lines overriding the fix) were ones the section graph would have carried for free. "Otherwise I might
as well make you write the prototype without any library." **Before writing any helper, grep
`core.pyi` for the primitive; when the request names library classes, use them; where the library
truly lacks something, say so in a comment and keep the custom part minimal.** Creating Remaps'
"A prototype is built FROM the library" has the need -> class table.

**AND THE SAME RULE HOLDS FOR THE LIBRARY ITSELF: USE THE API FIRST, EVERYWHERE (the maintainer, 2026-11-01 --
"as I already told you many times").** Fixers, parsers and core code are held to it as much as prototypes. Search
the WHOLE API (`core.pyi`, `core/include`) for the functionality before writing any helper or class; only when
nothing in it satisfies the problem do you add a general capability to the API -- and then use it. Four classes were
retired for breaking this: `IniScan` (a second `.ini` reader beside `IniFile`), `ModBranches` (values
with their branch condition, which `GraphCollect` rows already carry, over its own graph walk beside
`IniSectionGraph`), `TextureOverrides` (texture overrides and their `if` headers, which rows and `IniParseData`
already file) and the pure-Python `DownloadData` (a second class beside the C++ one). Each cost a binding proposal
the maintainer had to question, and then its own retirement. **`ModBranches` is gone (2026-11-02)**, every job to the
class that owns it: a value with its condition is `IniFile::sectionGraph` + `GraphCollect::rowsOf`; choosing among them
is `GraphCollect::valueUnder` / `onlyUnder` / `anyUnder` / `states`; a per-branch `draw` is
`RegBranchAdd::perBranchReplacements` / `perBranchRemovals`; `firstVal` is `IfTemplate::firstVal`; a key as an author
spells it is `IniNamingTools::sameKey`. "If there is no purpose, then it does not need to exist" (the maintainer).
**`TextureOverrides` went the same way (2026-11-02):** an override is `GIMITemplateParser::textureOverrides` (the
first `this =` row of each hashed section), whether one character alone draws a texture is the classifier's own count
`GlobalIniClassifiers::claims` (it had been computed twice), the objects a texture is filed under are
`ModMappedAssets::getKeys` (`getKey` returning every match), and adopting a sibling's section is
`GIMITemplateParser::adoptSection` -- `sectionGraph`, `IfTemplate::deepcopy` and a `RegNewVals` rename, where it had
re-read the sibling's raw lines and string-replaced the text. A toggled recolour is carried under ONE
`if <IfPredPart::getIfPredStr(row.condition)>` rather than a rebuilt copy of the author's `if` / `else` chain (the
maintainer's choice): a `this =` in an `else if` now reads `if !($c == 0) && $c == 1`. Still open, and old: only a
section's FIRST `this =` is read, so the `else` branch of a toggled recolour is not carried.

**A GI SWEEP CORPUS NOW EXISTS ON EVERY MACHINE (2026-11-02):** `Tools/Misc/Diagnostics/giSynthCorpus.py <out> --list
<corpus.txt>` builds 503 folders from `Data/Mod Downloads/GI` -- every GI character's identity mod plus a merged master,
a master with an `ib = null` branch, toggled draw ranges, 16-bit index buffers, a missing part, a toggled recolour by
texture hash (in a sibling `.ini` and in the mesh's own) and an object's section in a sibling `.ini` -- for
`regressBuilds.py`. **The recolour shapes reach the conditional binding only with downloads ON**
(`--download normal`): the recolour is bound over the object's download, and `disabled` registers none. It covers the templates' STRUCTURAL axes on all 57 characters, not what real mods do; the
maintainer's 245 real GI mods (on the other machine) are still the sweep that settles a GI change.
**ZZZ has one too (2026-11-02):** `Tools/Misc/Diagnostics/zzzSynthCorpus.py <identity mod> <out> --list <corpus.txt>`
adds to a character's identity mod the shapes a ZZMI fix reads it for -- a recolour by texture hash in a sibling, a
subfolder and a `DISABLED` folder, the extra objects skipped behind a toggle (in an `if` and in an `else`), a Body
pre-skinned and drawn from the Legs section, the same with toggled halves. This machine has no other ZZZ input: only
the two identity mods, and the Integration Tester has no ZZZ fixture.
**AGRemap is folder agnostic (the maintainer):** it does not care where `.ini` files or resources live -- `Mods`, a
downloads folder, another drive. So "the same mod" is never a guess from folder layout (two folders up, the folder
below) or from the game hashes two files share: it is what an `.ini` NAMES.
**ONE `.ini` READS ANOTHER ONLY THROUGH THE RUN'S `IniSharedState`, AND ONLY A LINKED ONE (2026-11-02).** A fixing
`RemapService::fix` reads every `.ini` it reaches -- `DISABLED` ones too, since the fix fixes them and re-enabling one
must work -- undone, before it fixes any (`undoIni` in the walk, `fixIni` after), finds the folders to walk from what
each undone file names (its resource files, on any drive), and hands every file it fixes the state
(`IniFile::sharedState`, `IniFile::linkedInis`). Two files are LINKED when one references a namespace the other
declares (`$\X\var`, `CommandList\X\...`, `Resource\X\...`) or both name one resource file -- the maintainer: "I
don't really like heuristics unless you have no other choices". So the parsers' and fixers' folder walks went
(`IniFile::loadedSiblings`, `GIMITemplateParser::siblingInis`, WWMI's "beside and two folders up",
`WWMITextureFacts::readInisBelow`, ZZMI's walk below), and nothing re-reads another file from disk, where it may
already hold a fix. Measured before building, with those walks switched off: of the real mods here only Sanhua2,
Sanhua3 and Changli13 used another file, and all three are linked (copies sharing 22-35 resource files; LOD files
referencing `sanhuacloak`; `textures.ini` referencing `entei`). What is lost: a split mod whose side file names
nothing of the main file, and a recolour that shares no file and no namespace with its mesh -- each is fixed on its
own. `IniFile::loadedInis` stays for one PHYSICAL question: WWMI's `editFileTag`, two files writing edits into one
folder, now asked of the state's files there.

**EVERY C++ CLASS IS FOR PYTHON TOO (the maintainer, 2026-10-31).** "Ideally we want all classes from C++ to be
exposed to Python. A Python API User should have the same capability of using the API compared to a C++ API User."
So a change that adds or moves capability into a C++ class -- a base class, a helper, a config field, a row-name
constant -- binds it in the same change (a trampoline when the class is meant to be derived from), with `core.pyi`
and the docs refreshed. **A capability a C++ SUBCLASS adds belongs on the shared template, not on a second binding
(2026-11-02):** `TemplateParser` / `TemplateFixer` sit beside the Python `GIMIParser` / `GIMIFixer` (both derive the
same core templates, with a different context), so binding them would make two Python classes for one job; their
`RowSteps` / `addRowSteps` / `resourceNamed` moved down into `GIMIParser` instead. `TemplateFixer`'s fix sections,
give-up and renames needed no move -- `GraphEditVariables`, `GraphVarTake` / `GraphCreate::sectionsOf`,
`GraphGroupRemove`, `GraphRename` and `RegAssetRemap` are bound, and a Python fixer lists them as edits. **And an edit
BUILT in C++ whose class has no Python class of its own reaches Python as `BaseIniGraphGroupEdit`, whose `edit` was a
no-op** -- it now runs the C++ edit (and `GIMIParser` files its `IParseResult`), so a C++-built step works in a Python
step list. Before choosing where a helper goes, grep `core.pyi` for its class: on 2026-10-31
`TemplateFixer`, the base of all four fixer templates, had no binding at all (its own doc said "C++ only"), and a
rough header-vs-stub count found ~180 non-character classes and structs with no Python class of the same name. The
acceptance test of the fixer refactor is rewriting a template fixer in Python from the API alone, which only works
once what it needs is reachable. **And it is an IF AND ONLY IF (the maintainer, 2026-11-01): the C++ side must be as
powerful as the Python side too** -- a capability that exists only in a binding's Python override (a `fixFunc`, a
Python `buildResModel` doing the real work) is a C++ gap, and one class doing a job is bound ONCE rather than as two
Python classes for the same thing. See [Architecture](AI%20Agent%20Help/Architecture/CLAUDE.md)'s "EVERY C++ CLASS IS
FOR PYTHON TOO".

**EDITS PASS DATA THROUGH NAMED VARIABLES: `GraphEditVariables` (2026-10-31).** When one edit hands data to a later
one, keep it in a variable of a `GraphEditVariables` (`GraphVarTake` saves sections into one, `GraphCreate::sectionsOf`
writes them out as a graph in each group -- `VarSectionsCreate` until it was folded in, 2026-11-02) rather than writing a
new holder class. **Since 2026-11-06 a variable holds ANY value (`GraphEditVariables::Value`) and the parser owns
variables too** (`IniParseData::variables()`: every `GraphCollect` files its rows there, `collected(name)` reads them),
both at the maintainer's question of why it was restricted to sections and to the fixer. `GraphEditVariables::apply`
makes a variable from others (value in, value out, `into` replaced) and **`GraphVarApply`** runs it in a parser's step
list -- it replaced the parser's `parseReaders`, which are gone (2026-11-06): WWMIParser's skeleton numbering, resource
data (`IniParseData::ResourceData` in `ResourceDataVar`), role files (`RoleFileData` in `RoleFilesVar`) and draw splits
are four `GraphVarApply` steps, and the getters read those variables, so a parser is ONE list of edits --
`GIMIParser::commandEdits` (with `deferCommandEdits` to run it on the first ask of the parse data), which replaced
the old single `commandEdits` edit AND the `parseSteps` / `deferredParseSteps` lists the same day. **A character's
texture edit is a general filter with its table** (`ChannelMapFilter`, `GuidedScaleFilter`, 2026-11-06; Texture
Editing's first section): sixteen pixel loops in character files had kept a Python fixer from making the same edits.
And the names a WWMI fix writes (`WWMINames`) and the readings it shares (`IniParseData::drawRangeOf`,
`WWMITextureFacts::roleOfHashType`, `WWMIParserConfig::slotOf`) are bound, so a
Python parser or fixer spells and reads them as the compiled ones do. See
[Ini Graph Editing](AI%20Agent%20Help/IniGraphEditing/CLAUDE.md)'s variables section.
**THE PYTHON ACCEPTANCE TEST MIRRORS THE C++ (the maintainer, 2026-11-02; and 2026-11-04: it is a test OF THE REFACTOR,
not kept after it -- so never make the Python shorter or cleverer than the C++, simplify the C++ and mirror it):** the explicit Python parser and fixer
(`Tools/Misc/Prototypes/sanhuaExorcistEdits.py`, Sanhua -> SanhuaExorcist) only show the C++ is simple if they follow
it step for step -- so a step is simplified IN C++ first, onto API both sides share, and the Python then mirrors it.
Step 5 (the texture lists) is split into four layers: the parser's reading (`IniParseData::resourceOfFile`, the
resource the mod USES for a file), the character's data, one stand-in rule in `WWMIFixer` (`standIn`: the invented
texture, else the source's game texture downloaded; `planGameDefaults`: the source's game texture as the default where
the mod's file reaches only some draws), and existing edits that write it. **Which file a texture role takes is `IniParseData::roleFilesOf` (2026-11-04)**, read
off what the `.ini` states -- `TextureRoleChooser` ranked its last ties by file-name length and spelling, which
decided 19 choices in 8 WuWa mods (one a hair diffuse repacked as the normal map); one hash in two sections now takes
the one 3DMigoto applies last (`match_priority`, then section name). See Creating Remaps' "WHICH FILE A ROLE TAKES".
**A linked `.ini` is read by the same parse
with only the resource-data reader** (`WWMIParser`'s only-this-file mode, mirrored as `makeParser(..., onlyThisFile = True)`):
its recolours are `GIMITemplateParser::textureOverrides` (bound as `GIMIParser.textureOverrides`) and its files
`IniParseData::resourceFile`. Sanhua3's RabbitFX cloak needed no RabbitFX code at all -- check which config fields a
character's row actually SETS before planning a step around one. **The sections a WWMI fix writes to drive WWMI
itself** (a hidden slot, the merged skeleton, the blend remap) are fixed templates in `WWMISections` (bound; it was
a file-local class misnamed `Runtime`), and a register edit meant for only some sections of a graph is a
`RegPartEdit` (an edit plus a section filter) in both languages -- `GraphGroupEdit.keyFilters` picks LINES, which a
line-adding edit ignores. **A Python fixer must keep its `Z3Context` alive as long as its sections** (hand it to
`GraphCreate.z3`) -- but that only made the next bug rarer.
**A PYTHON WRAPPER COULD OUTLIVE ITS C++ OBJECT AND BE HANDED BACK FOR THE NEXT ONE AT THAT ADDRESS; IT CANNOT NOW
(2026-11-03).** The Python mirror lost one mod's texture lists (one `[]` section) in 2-4 of 8 whole-folder runs: a
graph BORROWS sections it does not own, the owner (a per-call graph view, the previous file's fixer, an `IniFile`)
freed first, and pybind11 -- which finds a wrapper by address -- gave the dead wrappers to new sections. Now
`IfTemplate` / `IfTemplatePart` / `IniSectionGraph` report their destruction (`AGRemapCore::ObjectLifetime`), the
binding invalidates every non-owning wrapper at that address (any use raises `... Python instance was disowned`),
those classes are `py::smart_holder` (the default holder would read raw memory instead), and graphs an edit takes
over live as long as the parser or fixer running it (`PyIniGraphGroups::KeepScope`). ASan saw nothing in 29 runs
(the address holds a live object, and its quarantine never reuses one); a destructor hook over pybind11's instance
map found it in one. **The same mechanism made the mirror SEGFAULT in about 1 run in 10, and on an owning return it
is worse:** `IniFile::siblingOf` returns a new file by `unique_ptr`, and pybind11's default holder, finding the
freed wrapper of an earlier file RemapService had lent the parser factory at that address, returned THAT wrapper and
deleted the new file (500 of 2000 calls, measured). `IniFile` is watched and `py::smart_holder` now. Any class C++
both lends by reference and creates by owning return is exposed the same way. See
[Architecture](AI%20Agent%20Help/Architecture/CLAUDE.md)'s "A pybind11 wrapper for a raw, non-owning pointer".

**THE APPROVED SHAPE OF A FIX, AND THE MIGOTO / GI SPLIT (2026-12-04).** The maintainer approved
[`AI Agent Help/Design/RemapFixerShape.md`](AI%20Agent%20Help/Design/RemapFixerShape.md) as the end goal: a parser is a
`GIMIParser` with a classifier and ONE list, a fixer a `GIMIFixer` with ONE list around one explicit `GraphGroupRemap`,
every rule written out where it runs (`GraphVarFilter`, list `GraphCollect.rowsOf`, `LogicTools.conditionOf` /
`sometimes` / `always` / `never` where a rule reasons over conditions), no helper functions hiding a rule and no local
aliases -- `keqingList.py` and `yelanList.py` are written in it. **A rule that asks whether a line EXISTS must not be
rewritten as `sometimes(conditionOf(...))`**: on a variant whose lines can never run, the two disagree, and the list then
stops matching the compiled fix (the design file has the measured case). The generic graph classes are now **`MigotoParser` / `MigotoFixer`** (the old template `GIMIParser` /
`GIMIFixer`, used by WuWa and ZZZ too); **`GIMIParser` / `GIMIFixer` are the GI classes** under `TemplateParser` /
`TemplateFixer`, holding the GI statics (`isFixLibraryCall`, `reflectionKeys`, `faceMoves`, ..., `meshKeys`,
`bindsMesh`). `GIMITemplateParser` is that `GIMIParser` now, and `textureOverrides` moved to `TemplateParser` (older
notes below still say `GIMITemplateParser::textureOverrides`).

**THE CLASSIC GI FIXER IS ONE LIST OVER A TABLE (2026-11-17): `GIMIClassicFixer`.** `makeGIMICharFixer` /
`GIMICharFixerConfig` went on 2026-11-15 and `GIMISteps`' step functions on 2026-11-17. Every classic row is its
`GIMIClassicFixer::Table` (splits, register removals and remaps, texture edits, fix calls, ...) and `S::fixer(t)` runs ONE
list written out once (`declareDownloads`, `split`, `blendRemap`, ..., `remapHashes`, `newVals`, `faceSwap`, `texAdd`); a
row that leaves a step out uses the generic `TemplateFixer::withList(S::fixer(t), S::without({...}))`. `GIMISteps` keeps
only the parser -> fixer contract (records, variables, `declareDownloads`); `carryToggles` / `CarriedVar` are gone (inert).
Bound to Python (`FixRaidenBoss2.GIMIClassicFixer.fixer(table)`, `.withList` to change the list). The literal acceptance
lists are `Tools/Misc/Prototypes/amberList.py`, `monaList.py` and `ayakaList.py`; **the maintainer kept the two classes
as CONVENIENCE classes on the condition that each has an acceptance test USING it** -- `amberTable.py` / `monaTable.py`,
compared with the literal ones (all identical to the compiled fix, 2026-11-18). See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A CLASSIC GI FIXER IS ONE LIST OVER A TABLE", which also
maps every old config field and step to its table field for reading older notes.
**AND THE SKIN PARSER (2026-11-18): `GIMIComponentParser`, one list over a table, for the eight multi-component GI
sources.** `makeGIMIComponentParser` / `GIMIComponentParserConfig` are gone; the merge fixer now declares the parser's
downloads itself (`GIMISteps::declareDownloads`) and reads the roots the parser's graphs hold, so no parser writes into the
`.ini`. `declareDownloads` declares a resource ONCE over every object naming it (a donor slot's download is the borrowing
slots' too), and `RegFillMissing::bindBefore` replaced the parser's draw-before-bind rule. Its convenience-class test is
`Tools/Misc/Prototypes/yelanTable.py` (compiled fixer after it), compared with `listAB.py --processes`. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "THE SKIN PARSER IS ONE LIST TOO".
**AND THE MERGE FIX FROM THE RAW API (2026-11-18): `yelanList.py` writes YelanTranquil -> Yelan's parser AND fixer as
lists of generic edits** -- the maintainer: an acceptance list builds the fix "using the raw API without using GIMI/WWMI
specific fixers/parsers", which the parser-only version (feeding the compiled fixer `GIMISteps` records) did not. It
needed five general bindings (`beginGroup` reaching a Python grouped builder, `ResGroupCollect.combineQueries`,
`BaseResEdit.extraKVPs` / `filePerSection`, `VGMergeGroupResource.ibBytesPerIndex`, `TexFxLayout`), and it is the shape
the C++ merge fixer is reshaped to next. The fixer reads the mod AFTER the parser's fills (they edit the `.ini`'s own
sections). **Its fixer is Keqing's merge plus one `ResGroupCollect`** (the maintainer, 2026-11-19: "the only thing
complicated is remapping objects ... GraphGroupRemap ... Other than that, you just do grouped resource collection"):
`keqingList.py` / `keqingOpulentList.py` (the classic merge and split, identical to the compiled fix on all 29 Keqing
folders) came first, and Yelan's list is that list with one layout decision and the buffer merge -- 169 lines, the Eye
drawn from a copy `.ini` (`GraphGroupRemap`) where the compiled fixer still appends it to the Bang. It needed
`ResGroupCollect.optionalResTypes` (a slot `null` in one variant dropped the whole variant) and a `GIMIObjPartFilter`
binding that keeps its filter alive and calls the C++ filter (the namespace-merged fallback was missing). Its parser is
Ayaka's too (327 -> 158 lines). **And slice A compiled it (2026-11-19):** `GIMIClassicParser` / `GIMIClassicFixer` take a
skin's `components`, and the Yelan and Bennett rows run them -- equal to the lists on all 46 runs. **Slice B (2026-11-20)
moved CharlotteHurlock -> Charlotte** (`charlotteHurlockList.py`; a target that reads a normal map, bindings by name,
`TexRegLayout` bound) and found four gaps slice A had, all fixed: a copy `.ini` bound a resource only the mod's own
`.ini` declared (3DMigoto namespaces resources per file -- `check_sections.py` is per file now), downloads-off borrowing
slots bound nothing, a recolour-only file drew nothing, and a slot that draws got a second `drawindexed = auto`. Compare
two fix layouts by what they DRAW (`Tools/Misc/Diagnostics/fixDrawTable.py`). **Since 2026-11-25 all eight skins run the
classic classes** (Citlali's outline gate through `vs` as a predicate variable, Lumine's and Aether's hair split by
`IbSplitGroupResource`), and `makeGIMIMergeFixer` / `GIMIComponentParser` are deleted (2026-11-25). **Since 2026-12-04 so
are the eight forward splits onto a skin** (`GIMIClassicFixer::Table::splitInto`; `makeGIMIComponentFixer` and
`bindingParser` deleted), and a section's layout is one reader, `TexRegLayout::readRows(..., placedRoles)`. See Creating
Remaps' "THE MERGE FIX AS A LIST", "CITLALI, LUMINE AND AETHER ARE ON THE CLASSIC CLASSES TOO" and "SLICE 5".
**AND SO IS THE CLASSIC GI PARSER (2026-11-16): ONE LIST, `GIMIClassicParser`.** `makeGIMICharParser`,
`GIMICharParserConfig` and the short-lived `GIMIParseSteps` (eight step functions, each hiding several rules -- the
maintainer: "a parser and fixer are a list of edits, simple") are gone. All 57 classic parse rows are now a
`GIMIClassicParser::Table` and `return GIMIClassicParser::parser(config);`, and the parser's constructor writes ONE list
of twenty named steps, one rule each (`readRecolours`, `readAdoptions`, `adopt`, `everyFile`, `notRecoloured`,
`notUndrawn`, `notSiblingSupplied`, `notUnneeded`, `noFiles`, `noRecolours`, `noCarried`, `recolourOnly`, `invent`,
`fill`, `toggledBound`, `bindPlain`, `bindToggled`, `declareRefs`, `skipGameDraw`, `raiseVertexLimit`). A DECISION is a
`GraphVarApply` (its inputs, the rule, the variable it files); an EDIT builds library edits from those variables; steps
hand each other data only through `IniParseData::variables()`. `parser(table, rewrite)` hands the list to a rewrite
(bound: `FixRaidenBoss2.GIMIClassicParser.parser(table, lambda steps: ...)`). SAME on 552 synthetic and 132 real
folders with downloads ON. The two multi-component templates are still templates. **Since 2026-11-17 `parser` is
`amberList.py`'s shape** -- a plain `TemplateParser`, texture overrides classified as objects of their own, NO recolour
bound (the fixer remaps the override's hash) -- and that twenty-step list is `bindingParser`, kept for the eight
multi-component sources, whose component fixer reads the bound recolours. See Creating Remaps' "A CLASSIC GI
PARSER IS ONE LIST NOW".

**A FIXER IS A LIST OF EDITS, NOT A PROGRAM (the maintainer, 2026-10-27 -- the SECOND time they have had to say
it, after the Chisa remap).** The intended shape of every fixer, template or not, is a composition of the
library's `BaseIniPartEdit`s -- `GraphGroupEdit`s, `GraphEdit`s and `RegEdit`s -- as simple as the Kirara example
in `Docs/src/apiExamples.rst` (a config of edits handed to `makeGIMICharFixer`) or the old pure-Python fixers in
`data/IniFixBuilderData.py.txt` (each a list of edits). "I don't expect agents to blow it up to 9600 lines of code
for a fixer." When a fix needs behaviour the API does not have, **add it to the API as a general edit (or a
`BufFile` / `TexFilter` / `IniResource` capability) with its full surface -- core, binding, tests, Sphinx -- and
make the fixer use it**; never an ad-hoc helper, a raw-text pass over the rendered `.ini`, raw-byte buffer code or
a hand-written `[Section]` string inside the fixer. The templates grew the opposite way -- `WWMIFixer.cpp` 9636
lines, `GIMIMergeFixer.cpp` 3421, `GIMIComponentFixer.cpp` 2578, `ZZMIFixer.cpp` 1294 with its own section parser,
texcoord byte cutter, band filter and `groupToStr` text passes -- and are being moved back onto edits (ZZMI reads
the mod through the parser's rows since 2026-11-02, `IniParseRows::Sections` / `TemplateFixer::parseData`, as WWMI
does; a skip gate is written as one `if <IfPredPart::getIfPredStr(condition)>`). Before any
new fixer code: name the edit each step is, grep the edit families for it (Overview habit 53), and if it is
missing, the work item is the EDIT, not the fixer. **And the refactor is not moving code (the maintainer,
2026-10-31):** a slice is judged by how much of the fixer's logic BECOMES configured edits plus data -- a loop
relocated into a data module or a helper, doing the same thing, is no progress.

**A LIST OF EDITS NAMES NO GAME: A GAME IS JUST A CONTEXT (the maintainer, 2026-11-08).** "Will a Python API user
understand the difference between a `WWMISections.RemapFiles`, a `GISections.RemapFiles` and a `ZZZSections.RemapFiles`?"
No -- each is a black box. So the Python acceptance test is `Tools/Misc/Prototypes/editList.py`: generic edits only,
every parameter READ FROM THE API -- the mod types' asset tables and the pair's configs off its builder rows -- with no
helper redoing an API capability (the maintainer, 2026-11-08: "most of your changes were lazy instead of considering good
design"; a first version copied the data into a `pairData/` file and the WWMI math into helpers, both gone). A capability
filed under a game class but generic MOVES to a generic class: `BlendFile::byteElements` / `idElements` / `influencesOf`,
`BufFile::linesOf`, `VGRemap::compact`, `Hashes::age` (WWMIBlend and WWMIParser call them). Its test: the same list, run on
a mod of another character of ANY game (`Tools/Misc/Diagnostics/listCrossRun.py`: GI, ZZZ, another WuWa character) or on
a fuzzed `.ini` (`iniFuzz.py` + `fuzzRun.py`), never crashes and writes nothing when nothing of its source is found -- a
FOUND / NOTHING marker pair and `GraphGroupRemove(onlyWith = NOTHING)`, not a game rule's give-up. A setting an edit
takes is a CONSTRUCTOR argument (`GraphCreate(sectionsOf, z3, onlyWith, onlyWithout)`, `VGRemapBlendReplace(row, ...)`),
never a helper that sets properties. The sections the WWMI runtime needs (hide, bypass, merged skeleton, merge lists,
blend remap) are written IN the list with `SectionText`, line by line from the pair's values -- not through
`WWMISections`, whose one call per section kind hid what the fix writes.
**THE PARSER CLASSIFIES; THE FIXER'S LIST READS AND FIXES (the maintainer, 2026-11-08: "get all the required graphs you
need through classification, then do whatever fix you need in the fixer").** `editList.py`'s parser is one `GIMIParser`
with its objects and a classifier (`GIMISectionClassifier` over the source's hash and index tables, plus a predicate for
the watcher and the catch-all texture), and nothing else. Reading the mod (the `GraphCollect` rows, `IniParseData.
resourceDataOf` / `roleFilesOf`, `WWMIFixerConfig.roleResources`) is the first part of the FIXER's list (`READ`), because
**a fixer files a step's result (`IParseResult`) into the `.ini`'s parse data exactly as a parser does** (both
`GIMIFixer`s, 2026-11-08), so one edit means the same in either list. A callable of a list reads the `.ini` it runs on
through **`EditScope`** (`EditScope.ini()` / `parseData()` / `modType()`, open while a Python parser's or fixer's list
runs), and `IniFile.resourceNamed` answers which resource a value names without the parser. The list scope is its own
stack (`PyListScope`), never `PyEditScope`'s, whose presence tells an edit it runs from Python (a build with both on one
stack crashed on Sanhua3; with them apart it runs clean). **A callable that runs AFTER the list sees no scope**: a
resource's `fixFunc` runs when `RemapService` fixes resources, so it reads only the resource (`createBlend()`, its paths)
-- Lynae's blend remap wrote nothing until it did. A linked `.ini` no fixer runs on is read by a parser running
`READ_LINKED`. A whole-file graph is made IN the list (`GraphCreate(sectionsOf = the scope's sections)`), never
classified: the fixer snapshots its classified graphs as the mod's sections to hide. Checked: all 14 Sanhua mods and
LynaeIdentity A/B as before (only the download cache's `*RemapDL.dds` vary), the cross-game mods write nothing, 60 fuzzed
mods neither crash nor hang.
**THE TEST OF A LIST IS A TWEAK BY AN API USER (the maintainer, 2026-11-08: "component 0 onto slot 3, her body all
blue", and the Changli list without WWMIFixer / WWMIParser).** `editList.py` failed it at first: the plan was read by ten
comprehensions at import. Now `SLOT_REMAP` is the ONLY step that knows which slot a source object goes to -- every step
after it addresses TARGET objects (and must match names as the remap left them: the shared list is
`<name><Target>RemapFix` by then, which cost a round), and a texture list's guard is read off `SLOT_REMAP.remap` when the
list is written. `Tools/Misc/Prototypes/editListTweaks.py` is the tweak: one remap entry changed, one `ResRegCollect` +
`TexReplace` added. The list uses no `WWMIFixerConfig` FUNCTION (its fields stay as the pair's data): role resolution is
one `GraphVarApply` over `IniParseData.roleFile` / `resourceOfFile`, downloads are `DownloadTools.url` /
`fixedFileName`, the blend width is read off the row. `onlyWith` / `onlyWithout` take any-of LISTS (on `GraphCreate`,
`GraphGroupEdit`, `GraphGroupRemove`, sharing `BaseIniGraphGroupEdit::gatesPass`), which retired the FOUND / NOTHING
marker graphs. The WWMI runtime's registers and formats are `IniKeywords` now (`WWMIRemapperForwardReg`, `RWBuffer`,
`FormatR16UInt`, ...), in C++ `WWMISections` too. **`Tools/Misc/Docs/genConstantStrings.py` is stale**: it rewrites
`PyConstantStrings.cpp` WITHOUT the hand-bound `IniComments` (the module then fails to import) -- splice its new blocks
into the committed file instead. And a callable a resource runs AFTER the list (`VGRemapBlendReplace`'s widening calls
`elements` again) sees no scope: a list's `elements` must not read it. Do not swap that call for the resource's stored
`blendElements` -- those were built from the `.ini`'s RELATIVE path, so the compiled fix's width probe read no file and
every ChangliNymph -> Changli blend changed in the sweep.
**THE PARSER CLASSIFIES TEXTURE ROLES TOO: `WWMISectionClassifier` (2026-11-08, prototype in
`Tools/Misc/Prototypes/wwmiSectionClassifier.py`, the maintainer's suggestion).** A hash table alone binds the wrong file
when an author's overrides mislabel a texture (Sanhua2's skin diffuse), so which file plays which role is read off the
whole mod (`IniParseData.roleFilesOf`) by the classifier's own parser edits, filed as graphs per (component, role):
the resource the mod uses, the override that toggles it, or a `RemapRef` to write. `sanhuaList.py` -- literal tables,
existing edits, no helpers -- then binds a role with one `GraphInherit`. Two crashes on the way, both intermittent and
both invisible in review: a Python subclass of a bound C++ class must call `super().__init__` BEFORE setting any
attribute (2 runs in 3 died at import), and a `Z3Context()` made inside a callable dies with it while the sections built
in it live on -- keep one context the object owns. An empty graph an edit leaves behind still counts for
`onlyWith` / `onlyWithout`: drop it (`GraphFilter(..., removeEmptied = True)`) where absence means "none".
**LYNAE IS A LITERAL LIST TOO (2026-11-08): `Tools/Misc/Prototypes/lynaeList.py`, and the maintainer's tweak of it is THREE
TABLE LINES** (`lynaeListTweak.py`: component 0 onto slot 3, slot 0 in `HIDDEN`, a blue `TEX_EDITS` entry). On
LynaeIdentity it matches the compiled fix byte for byte -- blend, blend-remap tables, her five shaders and constants, the
reordered shape keys, the props code edit -- except two `*GameRemapDL` guide downloads the COMPILED fix declares and binds
nowhere (edits it then skips, her own shaders drawing those parts). Its bulk data comes from the bound `LynaeData` (shaders,
code tables, shape-key order, texture facts), so it uses no `WWMIFixerConfig` at all; past-256 runtime, shader draws
(`RegAnchorAdd` Replace on `drawindexed` + `SectionText` per draw), `FileAddCreate` / `FileRefAdd` and
`WWMIShapeKeys.reordered` / `WWMIBlend.writeRemap` cover everything else. Three traps: **a resource edit finds the section it
copies BY NAME IN ANY GRAPH, first match** (`BaseResEdit::sourceSections`), so an empty stand-in graph of the same name made
`TexReplace` copy an empty section -- drop helper graphs once used; **gate a step after the remap on TARGET objects** (the
sources are gone); and a fix's graph a copy `.ini` binds from must be in the remap's every-file list. **API gap:**
`FileAddCreate.files` / `FileRefAdd.files` are fixed when the edit is built, while their place (beside the mod's mesh) and
contents (the mod's shape keys) are per mod, so the list sets them in a step (`fixFiles`); a per-`.ini` `files` is the
general fix. **Open for real Lynae mods** (13 A/B'd): the 3.6 vb0 / bone row and pre-merge `LegacyLift` (Lynae5 and the
blend bytes of 9 mods), `cleanTexcoords`, the draw reroutes and `LynaeFilm` (Lynae8/9/11), RabbitFX pins / `offPasses`,
watcher files, game defaults for toggled roles. Not yet `IniKeywords`: `CustomShader`, `o3`, `ps`, `blend`, `cull`,
`rasterizer_state_merge`.
**AND THE PARSER IS IN THE LIST TOO: `WWMISectionClassifier` only classifies (hash / index, like `GIMISectionClassifier`),
and each list's `PARSE` reads every role with plain collects (2026-11-08, the maintainer: "a ResRegCollect cannot collect the
resource that you want so you go with roleFiles?").** Per role: a `ResRegCollect` of the `this` of the mod's override of the
role's hash, else of what the component binds at the role's register (a literal `SOURCE_REGISTERS` table), and a `GraphCopy`
of a toggling override. A/B'd on 14 Sanhua and 14 Lynae mods against the compiled fix (`roleFilesOf`), compared by the FILE
a binding resolves to: the RANKING was never needed (every conflict was one file under two resource names, or one hash
overridden twice, where 3DMigoto's last line wins the same way). What real mods DO need is now its own visible step of
`PARSE`: a mask role REFUSES a flat file (`TexThumbprint.channelIsConstant`; most Lynae mods and her identity -- her game
mask is bound instead), a file missing from the folder is no candidate (Sanhua3's `disabled` copy), a LINKED `.ini`'s files
on the component's draw are declared as `RemapRef`s (Sanhua3's LOD0: a second parser with a small `LINKED_PARSE`), and an
UNDRAWN component (draws nothing, skips the game's draw) is dropped -- and the fixer hides EVERY target slot nothing lands
on (`onlyWithout`), which also made the Lynae tweak two table lines. A toggle copy is per (role, register, raw): one per
(component, role) bound at two registers (a main list and a pass's) was renamed twice and bound the wrong register. After
it: every Sanhua mod matches the compiled fix by file, and every Lynae mod differs only in the seven features still open.
**Then six of Lynae's seven open features went into her list (2026-11-08), each a visible step or table, each A/B'd:** her bone
NUMBERING read off the mod's geometry (`SkeletonNumberingProbe`, her 3.6 -> 3.7 renumbering) choosing the vertex group row;
a mod from before the merged skeleton lifted (`WWMIBlend.LegacyLift` + `LynaeData.vgMaps36`) and its hidden slot skipped
outright (it declares no `ResourceMergedSkeleton`); the cleaned texcoords (`TexcoordFile.straddling` / `clean`); WATCHER
files (a new classifier object, `("", "watch")`); a toggle of one `this` gets her game texture first; RabbitFX pinned on a
part her shader draws (`RabbitFX.textureTag` / `routingFlags`); the bypass, the stash, the shader backups and the draw
numbering read off what the mod has. 11 of 14 Lynae mods now match by file; only the DRAW REROUTES (Lynae8 / 9 / 11) are
open. Two lessons: **a set-of-lines A/B hides a section that lost its lines** when the same lines appear elsewhere in the
file -- look at the section itself; and **a `sed '/^$/q'` print stops at a blank line inside a section**, which made a
healthy toggle copy look empty for an hour.
**And the reroutes are in too: every Lynae mod matches the compiled fix by file (2026-11-08)**, except three known
differences: the two guide downloads the compiled fix declares and binds nowhere; one game texture under another download
name (Lynae11); and Lynae9's bangs / hair, whose toggle the compiled fix reads only on the main pass (her game texture, then
the first variant on the outline pass) where the list copies the toggle for both -- the list is right there, the compiled
fix is the one to correct. A reroute is the source component's section copied again by the remap, into the same file, with
a few edits after the remap (its lists and merge in place of the component's, only the draws it takes); which draws it takes
is one parser step over `DrawUVCoverage`. Draws in a list a section CALLS are not the component's (they stay as the mod drew
them); a row's `rootSection` is set only by a `withConditions` collect. And Python's `next(gen, default)` evaluates the
default EAGERLY -- one such default looked a split draw up in the wrong list.
**THE MAINTAINER (2026-11-08): NO HARDCODED GAME DATA IN A LIST -- "what if the game version changes ... what if a user wants
to apply a fix based on a previous version of the game?"** The lists hardcode `FROM, TO = 3.7` and the `3_7` download
folder, copy `HashData` (`VB0_VERSIONS`, the version-blind `fallbackTextures`), and carry game data no asset table holds yet
(her shader passes' hashes and tags, the shape-key dispatch height, her shader code and constants, the shape-key order, the
RabbitFX tags, the film mask) -- as do the compiled `WWMIFixerConfig`s. Versions come from the RUN, hashes and indices from
the versioned asset tables, and what has no table gets one (proposed first: an API change); a list keeps only the pair's
version-free choices.
**SIX TABLES NOW HOLD IT, AND BOTH LISTS READ THEM PER RUN (2026-11-08).** `ModType`'s `DrawPasses`, `TextureRegisters`,
`GameShaders`, `ShapeKeyDispatchSizes`, `BoneCentroids` and `ShapeKeyRemaps`, plus skeleton numberings as `VGRemaps` self-rows,
generated from the WWMI configs by `Tools/Misc/Diagnostics/genWWMIAssetData.py` (`--check` reads them back). `lynaeList.py` and
`sanhuaList.py` build their lists in `lists(FROM, TO)`, at the run's versions (`--fromVersion` / `--version`, else the newest vb0),
and keep only CHOICES at the top: which component goes where, which source role lands on which layout role (`MAIN` /
`ROLES_ON_TARGET`), which part her own shader draws, which roles are left to the game (`GAME_LEFT`). Four conventions to know:
**`<role>@<pass>`** is where another pass of a slot binds a role (`upperDiffuse@other`; `getTextureRole(..., drawPass = "other")`
reads them, the default reads only the main pass); **a self-numbering needs its reference row** (`Lynae 3.7 -> 3.7` identity) or
the newest-at-or-below lookup hands a 3.7 mod the 3.6 renumbering; **a download's folder is its hash row's version**
(`DownloadTools::versionFolder`); and a generator block that writes "what the table lacks" must judge that by the SOURCE text
outside its own block -- judged by the built module, the second run wrote it empty. Checked: both table-reading lists are
byte-identical to the literal ones on all 14 Lynae and 14 Sanhua mods, the 174-folder WWMI sweep is SAME, and moving a
component to another slot is now THREE table lines (its slot, its role on the new slot's other pass, the edit) -- the list
refuses (`need`) rather than bind a register the table has no row for. A new `test_*.py` must also be registered in
`UnitTester/Tests/__init__.py`: `main.py` runs only what it imports, and an unregistered file passes by never running.
**Then the rest of it (same day):** `MaterialCodes` (what a code map's bits mean: `propsDetail.flags.film` = `0x10`,
`pouchDetail.material.plain` = `15` -- Lynae's props code table is now one line built from them, and the reroute flags are
read too) and `MaterialColours` (a mask's material colour, a real `Colour`: Sanhua's invented skin mask); a character's
`vg_map`s are `VGRemaps` rows from each component onto her merged skeleton (`""`), not a new table; the three textures
stashed off the skin's lower body are the game's shared effect textures (`glow` / `flow` / `noise`, read off the frame dumps)
as ordinary `TextureRegisters` rows. And **the shared colours are C++ constants again** (`Colours` / `ColourRanges`, bound):
the 2026-10-01 commit that deleted the Python `Colours` enum "as repeating the C++ core" had in fact copied it into a dozen
fixers as locals. **And the last two (the maintainer's choices):** her RabbitFX tags come from what her own draws bind
(`DrawPasses`' `main.ps-t0`..`t3`, a hash each) and how the game CREATES that texture (`TextureDescs`: format, size, mips, from
a frame dump's `.dsc` -- a saved `.dds` copy has dropped its mips, and then the rule answers 4 where the game's is 3), through
`RabbitFX::tagOf`; and her props film stand-in is her game code map, fetched "like a download" (`FileDownload`, into a
temp folder, none when downloads are disabled) and read as a mod's own code map is. `lynaeList.py` no longer reads
`LynaeData` at all. Her bangs and hair share BOTH shaders: a dump's draws of a slot are told apart by the textures of its
own roles, never by shader hashes alone.
**AND THE COMPILED WWMI FIXES READ THE TABLES TOO (2026-11-08): `WWMIFixerConfig::withGameData` and
`WWMIParserConfig::withGameData`.** The eight pair configs keep only the pair's CHOICES. The fixer fills each config at the
run's versions, as soon as it knows both characters; the parser fills its own when it is built. They fill:

* passes, `filter_index` tags and shape keys;
* game shaders, by name (`Shader::ofGame`, `Shader::passGame`);
* an invented colour (`CreatedTexture::material`);
* vertex group maps, vb0 versions (`sourceVersionFromVb0`);
* a copied game shader's registers, left empty in the config: where the draw it was read from binds each role
  (`Shader::component`, default the plan entry's), and the target slot's for a capture (`Shader::stashed`, which
  also fills `stashRegs`) or a `ref` (`Shader::refRoles`) -- 2026-11-09, `stashRoles` is gone;
* skeleton numberings and centroids;
* texture thumbprints, from a new `TextureThumbprints` table.

A config names an other pass `other` / `other2`, and the table gives its shader. The per-character `<Char>Skeleton` and
`<Char>Thumbprints` files are deleted, and so are `LynaeData`'s four copies of that data. Moving them changed no fix:

* filled at their own versions, all eight fix configs and all eight parser configs equal the literal configs from before,
  field by field;
* the 174-folder WWMI sweep and the 97-folder GI/ZZZ sweep against the build before the move are all SAME.

`genWWMIAssetData.py` reads the FILLED configs now, so it is a fixed point: a re-run rewrote no table byte.
`wwmiTextureThumbs.py --name X --version V` prints a character's thumbprint rows. **Python that reads a config's fields calls
`withGameData` first** -- `ofFactory` returns the bare config, whose `slotPasses` is empty. **Still literal**, with no table
yet: `sharedMeshes` / `hiddenMeshes` / `meshCounterparts`, the
register ids in `plan`, `removedRegs`, the texture role tables, reroutes, the code tables, and the other invented colours.
(The literal `passVertexShaders` / `filterIndices` the Chisa, ChisaParfait and Changli configs kept went on 2026-11-12:
emptied, all 41 of their mods fixed byte-identically at 3.7 and 3.8.) See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A WWMI PAIR'S GAME DATA IS IN VERSIONED TABLES".
**CHANGLI HAS BOTH ACCEPTANCE TESTS NOW (2026-11-08), AND BOTH MATCH THE COMPILED FIX ON ALL 27 OF HER MODS.**
`Tools/Misc/Prototypes/changliAcceptance.py` builds the Changli -> ChangliNymph `WWMIParserConfig` / `WWMIFixerConfig` in
Python from the API alone (every register, pass, shader, mesh and colour read off the tables, `need()` refusing a missing
row) and runs `makeWWMIParser` / `makeWWMIFixer`: 27 of 27 byte-identical. `Tools/Misc/Prototypes/changliList.py` is the
literal list (no `WWMIParser` / `WWMIFixer`), in `lynaeList.py`'s shape: 27 of 27 identical by file and binding, its one
deliberate difference the overlay's textures in a list of their own (`...TexturesOverlay`, the same files on the same
draws, so toggles reach them). The maintainer's complaint that got it there: **an acceptance test that hardcodes a shader
hash, an index or a register (`cs-t0`!) is not one** -- they are tables (`TextureRegisters`, `DrawPasses`, `GameShaders`,
`MaterialColours`, `Hashes`) or `IniKeywords` / `RabbitFX` constants (nine new ones: the WWMI runtime's `cs-t33` / `cs-t0`
/ `cs-t1` / `vb2` / `vb4` / `o3` and the two merged-skeleton overrides; `RabbitFX.Registers`). **It found a COMPILED bug,
not yet seen in game:** a shader's constant buffers were collected one register per `ResRegCollect` into ONE shared
`FileAddCreate`, so the second register's file was never built -- the overlay's `ps-cb4` was bound to an undeclared
resource on every mod that draws her tattoo (fixed: one collect, `extraSrcRegs` for the rest). **Still literal in both**,
with no table yet: the skin's blend width (8) and the bangs-outline gain (1.4035). Four list traps are in Creating Remaps'
"CHANGLI'S TWO ACCEPTANCE TESTS".
**THE COMPILED WWMI FIX HAS ONE WAY TO BE TWEAKED NOW: `withList` (2026-11-09, the maintainer's choice).** `wwmiSteps` /
`wwmiSlotRemapStep` -- a second list of empty proxy steps a fixer filled at run time, beside `withList`'s real one -- are
gone, with the two run-time hooks only they used (`GraphGroupRemap::remapAtRun`, `IterGraphGroupEdit::makeRunEdits`), so
`makeWWMIFixer(config)` takes the config alone. Which slot a component goes to has ONE source, `config.plan[c].slot`: the
fixer builds its `slotRemap` step from it, and every later step reads the same plan (`Tools/Misc/Prototypes/lynaeTweaks.py`:
`plan[0].slot, plan[1].slot = 1, 2` moves both, guards, numbers and texture lists included -- checked in the fixed `.ini`).
The fix's own sections are one named step per KIND after `fixSections` (`textureLists`, `hideSections`, `shaderDraws`, ...:
`TemplateFixer::addFixSection(kind, ...)`, `declareFixSectionKinds`, `GraphCreate::append`), so a user removes or
replaces one kind as one step. A `CustomShader`'s bindings are typed (`Shader::stashed`, `Shader::gameRoles`) where they
were `"stash ..."` / `"role ..."` strings in `lines`; the merged skeleton's size is derived from the target's vg tables
(`768 * ceil(3 * bones / 768)`, `WWMINames::MergedSkeletonStep`) -- which corrected legacy ChisaParfait mods from 768 to
1536 -- and a config's RabbitFX tags are filled by `withGameData`. The WWMI runtime's and `CustomShader`'s keys are
`IniKeywords` (`CustomShader`, `Ps`, `BlendState` -- `Blend` was already the section-name word --, `Cull`, the stencil and
depth keys, three formats). Removed as dead: the back-face mirror twin (`mirroredComponents`, empty since 2026-10-03).
Checked: the 174-folder WWMI and 97-folder GI/ZZZ sweeps (only line ORDER inside two `CustomShader`s and Chisa17's skeleton
size moved), every literal list and both Changli tests against the compiled fix, the Unit Tester.
**Then three more literals went to the tables (same day), byte-identical on both sweeps:** a config's target `version`
defaults to the target's newest `vb0` (the eight literal ones each equalled it, and each would go stale at its next model);
`offPasses` name a pass (`"other"`) and `sharedMeshes` a `HashData` mesh type (`blindfoldMesh`; ChisaParfait's `hairRibbon` went on 2026-11-10),
both resolved by `withGameData` -- a shared mesh's later passes bind as `<role>@main2`; and a texture edit reads the run's
tables through `TexEditContext::source` / `target` / `fromVersion` / `toVersion`, so Lynae's props code table is built from
`MaterialCodes` as `lynaeList.py` builds it (`LynaeData.propsPlainCodeTable` is gone). **Still literal and why:** the
per-character texture facts (`*Textures.cpp`) -- roles bound only on other passes have no `TextureRegisters` row, and a download folder (Chisa's `2_8` holds 3.6
hashes) is not its hash rows' version; until those are settled the compiled fix misses mod files the lists find (the
identity mod's own film foil, a downloaded copy bound instead). **A mesh type and a texture role never share a name**
(the maintainer, 2026-11-09): Changli's and the skin's blindfold MESH is the `HashData` / `DrawPasses` /
`TextureRegisters` type `blindfoldMesh`, and `blindfold` is only the texture role it binds -- with one name for both, the
classifier needed `hashOnlyObjs` to keep the mesh's vb0 from being read as a texture hash.
**And what audit epoch 3 found (2026-11-09), every step SAME on the 174-folder WWMI sweep:** a copied game shader's
registers are where the draw it was read from binds each role (`Shader::component`, filled from `TextureRegisters` --
see the list above); NO `filter_index` is made up any more (`filterBase` / `filterStep` are gone, and
`ShaderFilterTags::addGiven` refuses a pass shader the tables give no tag -- measured first: no pair derived one); the
game's shape-key stream is `IniKeywords::WWMIShapeKeyStreamReg` / `WWMINames::ShapeKeyStreamStride`, not two config
fields; the lines every remapped section drops are a DEFAULT (`WWMIFixerConfig::gameRemovedRegs`: the source's three
skeleton overrides and RabbitFX's routing -- six configs had copied the block; Sanhua's pair sets none), and
`hiddenObjs` / `zeroShapeKeyStream` default to what the pairs set; a draw split names its flag
(`DrawSplit::flag`, `<codeRole>.flags.<flag>` in `MaterialCodes`); and `WWMIParserConfig::withGameData` reads at the
RUN's version. **Open from that audit:** Chisa's three pixel loops (`maskFilter` gates on the DIFFUSE's colour,
`islandMask` reads buffers and rasterises by hand where `DrawUVCoverage` / `IbFile` / `TexcoordFile` exist), the
target-mask colours with no `MaterialColours` row, and literal `passVertexShaders` that are one-shader SUBSETS of a
`DrawPasses` row (ChisaParfait `259b766b` / `32414b55`, Changli `705575a2`).
**A TEXTURE ROLE'S KIND IS A TABLE NOW, `TextureKinds` (the maintainer's go-ahead, 2026-11-09).** Where a fix binds one
role in another's place by KIND (`upperDiffuse` for `lowerDiffuse`), the kind used to be the role name from its first
capital letter. It is a versioned table now (`core/src/data/TextureKindData.cpp`: version, character, slot, role ->
kind; `ModType::getTextureKind` / `getTextureKinds`), `withGameData` fills `WWMIFixerConfig::roleKinds` from both
characters' rows, `kindOf` / `registerOf` read it, and **a role a config names with no row is REFUSED** -- so a new role
is a new row, never a silently kindless one. The table is KEPT BY HAND (`genWWMIAssetData.py --check` fails on a missing
row, since it fills every config). Its first 244 rows were written from the old spelling rule, so nothing moved, and they
carry the rule's quirks for a later pass to correct ON PURPOSE (each changes output): Sanhua's invented `SkinMask` is kind
`SkinMask`, not `Mask`; `ClothMask` / `flatClothMask` are `ClothMask`; Chisa's flat stand-ins are kinds of their own
(`DetailZero000000FF`, `Flat050000FF`); `hairTipRamp` is `TipRamp`.
**And the table getters are typed:** `getDrawPassNames` (a slot's `main`, `main2`, ... or `other`, ...),
`getDrawPassShaders` / `getDrawPassTags` (lists) and `getGameShaderBuffer` (32-bit words) -- no caller splits commas,
parses hex or loops `main` / `main2` itself any more (`withGameData`, `lynaeList.py`, `sanhuaList.py`, `changliList.py`,
`changliAcceptance.py`).
**Audit epoch 4 (2026-11-09), every step SAME on the 174-folder WWMI sweep and the lists against this morning's run:**
`typeRoles` (config and texture facts) was read by NOTHING and is gone -- the previous round had just bound it, so grep
for a READER before binding a field; "which slot does this object name" is one function,
`WWMIParserConfig::slotWithPrefix` (four hand copies called it); a reroute's source component is
`WWMIFixerConfig::componentOf`; a character's component count and merged-bone count are `ModType::getComponentCount` /
`getMergedBoneCount` with `WWMIFixerConfig::mergedSkeletonSlotsFor` (the lists had counted components by a different
table); the colours Changli, ChangliNymph and SanhuaExorcist invent are `MaterialColours` rows; and the WWMI-tool
conventions no pair set are CONSTANTS, not config fields -- `WWMINames::SlotPrefix` / `OverrideSharedResourcesList` /
`CleanupSharedResourcesList`, `IniKeywords::TexRegPrefix` / `Vb0` / `WWMIBlendReg` / `WWMITexcoordReg`,
`WWMINames::BoneDataFilter` (the fixer's and the parser's own copies of the slot prefix could drift apart). **Open from it,
each changing output or needing the maintainer:** `currentPoseInCb3Only` (character data as a switch), the copied shaders' stencil / cull / blend state (no table holds pipeline state), and Lynae's props edit naming its components literally.
**Audit epoch 5 (same day), SAME everywhere:** `bindPrevPoseAlways` (a switch no pair set, whose other side "is never
right") is gone -- the fix always binds the remapped previous pose; the lists read a `drawindexed` value with
`IniParseData.drawRangeOf` and a slot name with `WWMINames.SlotPrefix` / `WWMIParserConfig.slotWithPrefix`, and
`sanhuaList.py` / `lynaeListTweak.py` count slots with `getComponentCount`. Left for the maintainer: `copyPreamble`'s
default (every GIMI template shares the field), per-character `sourceLabels` / `targetLabels` as a table, and `hiddenObjs`
(no compiled pair sets it; an older Changli prototype's `hideShapeKeys` option does). **A removal script that cuts "up to
the next binding" must assert how much it cut**: one such cut, after an earlier batch had moved the end of the chain, took
180 lines of `PyWWMIBuilders.cpp` with it, and the stub diff against the spliced `core.pyi` is what proved the rebuild exact.
**Audit epoch 6 (same day), SAME everywhere:** the section templates' `Skeleton::bindPrevPoseAlways` (always set) and
`Skeleton::boneDataFilter` (always the WWMI constant) are gone too; a character's download game folder, folder and prefix
are her `ModType`'s game and name, filled by `withGameData` (the eight `*Textures.cpp` no longer spell them; the version
folder is still literal); `WWMITextureFacts::identifyTexture`, a hook nobody set, is gone; `WWMISections.cpp` spells its
names with the constants; and the parser's slot test is `slotOf`. **Open from it, changing output:** Lynae's compiled parser
reads her props film mask from a generated, unversioned 256-block bitmask (`lynaePropsFilmFlags`), where `lynaeList.py`
downloads her game code map at the run's version and reads it at full resolution.
**COMPLEXITY EPOCH 1 (2026-11-09): MEASURE WHAT A STEP OR A FEATURE DOES BEFORE ARGUING ABOUT IT.** Every named step of the
compiled fix can be taken out without a rebuild (`factory.withList(lambda steps: [s for s in steps if s.name != X])` on
`CppStrategyOverrides.setFixer`), and every config feature by editing the config in Python (`WWMIFixerConfig.ofFactory` ->
change -> `makeWWMIFixer`); fix copies of the mods and compare md5s. Of the 39 step names, 38 change output on 31 real
mods (16 on more than half); only `copyMerges` changed nothing, on all 107 mods of the eight characters, and a reading of
when it could fire found no config that reaches it -- it went, with `copiesShareSkeleton`. Of 19 features graded C / D /
superseded by a provenance read of the configs and guides, four changed nothing and went: Lynae -> LynaePeppermint's
SkinCode / Red / Sheer / Film edits (her own shaders draw those parts, and an edit never reaches a component its own
shader draws -- their one effect was two `*GameRemapDL` downloads declared and bound by nothing), LynaePeppermint ->
Lynae's Repack / SkinCode edits, and her literal props-pass shaders; `LynaeSkinCodes` went with them. **"No file is
written and bound by nothing" is not the same check as "nothing is declared and bound by nothing"**: a declared,
unreferenced resource passes the first. The rest change output and went to the game (2026-11-10), each built twice
(shipped and without it, `factoryOf` -> config edit -> `makeWWMIFixer`, ONE PROCESS PER FIX or the edit leaks into the
next) and A/B'd on the same live camera: **four went** -- Changli's made `noGlow` texture and her bangs' outline gain,
ChisaParfait -> Chisa's hair-normal repack (the binding stays: that map is UV-mapped), and Chisa's `hairRibbon` shared
mesh -- and **two stay**, each worse without it: ChangliNymph's `offPasses` and Chisa's slot-5 flats (Chisa6's knit
sweater went maroon again, Chisa18's shirt panel white). **Pick the test mod by what the feature touches**: the slot-5
round on Chisa13 said "identical" because that mod draws a 92-triangle bead through slot 5. **And a table row can be
dead while its label says current**: the `hairRibbon` passes, labelled 3.7, were 3.5 vertex shaders found in none of
the 66 dumps since 3.7 (the mesh is still drawn, by other shaders), so the feature had silently not fired since the
update -- list every `DrawPasses` hash no dump since the version has drawn before trusting a gate. A few other
ChisaParfait 3.7 rows carry a stale 3.5 shader beside live ones and are left alone (a menu dump does not prove a
shader absent from the overworld). **Complexity epoch 2 (2026-11-10) kept both features it tested:** without
`cleanTexcoords` (it zeroes NaN second UVs, mostly), Chisa15 / Chisa5 / Lynae7 draw only a floating head, Lynae3 loses its
jacket, dress and wings, and Chisa13 its skirt -- on Changli -> ChangliNymph it changed nothing visible. Without
`carryByRegisterRole`, Lynae3's `$Wish` toggle (U, default 0, behind `if $Wish == 1`) does nothing on the skin. A
feature whose effect sits behind a non-default toggle needs a copy with the toggle forced on, or the A/B proves nothing.
**Audit epoch 7 (2026-11-10), after the cuts:** `TexEdit::sourceGameRoles` had outlived its last user by a month, and
with it went `TexEditTargets::references`, `TexEditContext::gameFileOfRole` / `fileOrGame` and `texEditTargets`'
`sourceName`; the sweep stayed SAME on 174 folders. **The Python mirror had drifted in three ways that no check had
caught, because its A/B had not been run since the table batches:** it wrote the fix's sections in the old order rather
than one step per kind (it uses `GraphCreate(..., append = True)` per kind now), it had the overlay `ps-cb4` bug the
compiled fix lost on 2026-11-08 (a `ResRegCollect` takes a LIST of registers), and it skipped every Lynae mod, because
`TexEditContext.source` / `target` were read-only from Python (now settable). Its 68-mod A/B is line-identical again.
**Run the mirror A/B with every batch that touches the C++ it mirrors**, not only when the mirror itself changes; and
compare by section (`secDiff.py`-style) before reading a line count, which mixes order with content.
**Audit epoch 8 (same day), mirror against compiled:** the mirror filled its configs once at import, at their literal
versions, and ignored the `.ini`'s `toVersion`. It now refills both per mod at the run's versions (`fillParse` /
`fillFix`), as `WWMIParser` and `WWMIFixer::readGameData` do. It also asks the bound `Hashes.getKey` / `Hashes.age`
where it had hand-rolled them, and finds `BlendRemapVertexVG` by its `IniKeywords` name rather than a substring. The
fixer's last two literal names are `WWMINames::OwnMeshBlend` / `RabbitFXPin`, and `GIMIParser.sectionTargets` is bound
under its own name (it was `_sectionTargets`). SAME on 174 folders, mirror 68 of 68, Changli 27 of 27. **Then the
three structural items, each SAME on the sweep and line-identical on the mirror A/B:** the mirror's steps are the
compiled list's (the 16 per-object kinds, `fixSections` and its kinds, `fixFiles`), so a tweak by step name works on
both; the fixer's drawn reading is ONE bound decision, `WWMIFixerConfig::drawnOf` (`Drawn`: present / silent / draw
ranges / reroutes / own meshes / shaders / overlays / marks / legacy / the give-up text; `readReroutes`, `readShaders`,
`readOwnMeshes` and `presentResetsObjectDetected` are gone); and the parser's four step bodies are `WWMIParserConfig`
functions (`resourceDataRules`, `replacesTexturesByHash`, `roleFileRules`, `drawnSlots`, `skeletonNumbering`,
`splitDraws`), whose `std::function`s capture by value. The mirror went from 1765 to 1567 lines and now follows the
C++ where it had quietly differed (a slot past the source's count, a legacy mod with no `sourceVgMaps` trying the
watcher, the textures gate, the `vg_offset` test). Still private: `settleOwnMeshes` (it writes fix files) and a linked
`.ini`'s parser (it needs a parser instance).
**Audit epoch 9 (same day) cleaned up after those slices, every check unchanged:** the fixer keeps one `Drawn` and no
copies of its fields; `SectionTargets` is `IniParseData::SectionTargets` (with `sectionTargetsOf`), re-exported by both
configs; the parser's `drawnSlots` is `slotSections` (it lists undrawn slots too); "is this a merged-skeleton mod" is
ONE bound function, `WWMIParserConfig::mergedSkeleton`, which `drawnOf`'s `legacy` and `skeletonNumbering` both call;
every slot count is `ModType::getComponentCount` (measured equal to the `Indices` count for all eight characters at every
version first); and a linked `.ini`'s parser no longer refills game data its parent filled. Open, the maintainer's call:
the `rerouteShaders` step names every component drawn by its own shader, not only reroutes, and renaming a step changes
what a user's list edit matches.
**Audit epoch 10 (same day) found nothing beyond the known-open list but what the moves left behind in `WWMIFixer.cpp`,
now gone:** nine methods nothing called, five members written and never read, the two `AGREMAP_WWMI_ROLES` /
`AGREMAP_WWMI_PICK` debug dumps (the migration they compared is finished), ~17 includes, orphaned comments, and
`WWMISections::Hide::mergeOnly` (set by nothing since the copy merge went). 4916 -> 4608 lines; every check unchanged.
**An "unused include" grep by the header's NAME misses what it declares under another name**: dropping `BufInt.h`
broke the build on `BufUnSignedInt`. Step 4's refactor loop ends here. Also open for the maintainer: `LynaeData`, a
per-character class whose shader getters repeat the `GameShaders` table (one test uses it).

**THE LIST IS FOR TRANSPARENCY: AN API USER TWEAKS A FIX BY READING ITS LIST (the maintainer, 2026-11-06).** Their test:
take the Lynae fix and send component 0 through another slot. A hidden class or an implicit rule makes them read all the
internals and hack the API; a list of generic edits shows what to change. So a fix's DECISIONS are bound functions of
the config (`WWMIFixerConfig.roleResources` / `gameDefaults` / `texEditTargets` / `rabbitFXFlags` / `linkedLines` /
`textureLists` / `toggleLists` / `modTexLines` / `fileGroups`, which file each component goes in), and the list is the
edits built from them (a first version ran each decision as a lazy `GraphVarApply` step with stages built when the list
reached them; it was replaced by the eager list below, which a user reads and rewrites directly). The mirror
(`sanhuaExorcistEdits.py`) does the same in Python. **Every texture list is
DATA now (2026-11-07)**: `textureLists` gives each list's lines (`<reg> = <value>` with the role it binds), `toggleLists`
turns a line binding a mod-toggled texture into a `run =` of a copy of that toggle, and the writers only print lines --
so a user changes a list's lines in a step of their own. `bindLine` (a memo of toggle copies built while writing) is gone.
`modTexLines` is the same for the mod's OWN `ps-t` lines: each one the fix moves to another register or drops, listed. The tweak found a coupling no rule should paper over: `extraPassRegs` is
keyed by TARGET slot but names SOURCE roles, so moving a component means editing it (`Tools/Misc/Prototypes/lynaeBangsOnHair.py`);
a kind-swapping `passBindingsOf` was built and reverted the same day.
**The Lynae tweak was ONE example (the maintainer, 2026-11-07): "there are like thousands of examples an API user can
make"** -- "make Lynae's body all blue" is another. So the requirement is structural, not a list of scenarios: every
part of the output is data before anything writes it, and the writers decide nothing. **The compiled `WWMIFixer` builds
its list EAGERLY (2026-11-07, the maintainer's go-ahead):** its constructor decides (the `WWMIFixerConfig` functions --
`fileGroups`, `roleResources`, `withReroutes`, `gameDefaults`, `texEditTargets`, `linkedLines`, `rabbitFXFlags`,
`textureLists`, `modTexLines`, `blendWidth`, `removedLines`) and builds a list of GENERIC edits keyed by target object
(`(target mod, "component<slot>")`), each named: `copies`, `toggles`, `slotRemap`, `textureListCalls`, ..., `slotValues`,
`hashes`, ..., `blend`, `rebind`, then **`fixSections`** (the fix's own sections into graph `(0, "", "fixSections")`) and the
edits on those (`shaderFiles`, `fixFiles`, `latch`, `texEdits`). **`CppIniFixFactory.withList(fn)` hands `fn` that WHOLE
list** (`TemplateFixer::list()`; until 2026-11-07 the `fixSections` half was a hidden second list, `fixSectionEdits`,
so the texture lists could not be touched) and runs what it returns -- edited, reordered, or replaced outright.
**An edit built in Python IS the C++ class** (one-class bindings: arguments parsed into the C++ members when built or set,
callables kept in functors that read back as themselves, `PyEditScope` handing them the call's own Python `modType` /
`ini` / graphs), so it runs in a compiled list. The resource edits were the last gap: their `buildResModel` cast the
context to the Python one and SEGFAULTED in a compiled list; on the C++ context they now run their own C++ side.
`Tools/Misc/Prototypes/lynaeTweaks.py` is the demonstration: component 0 onto slot 1 (the `slotRemap` step's `remap`
edited), the upper body's diffuse all blue (a `ResRegCollect` + `TexReplace` over the texture lists), an ORFix call
(`RegDelimitedAdd`, once per path) and the lower body without its diffuse (`RegRemove` with a key filter), each a few
lines. **And a config "hides your own complexity" (the
maintainer, same day)**: its behaviour switches are branches in the template and its game data is version-blind (a
3.x config on a 4.x row breaks silently) -- a switch belongs in the list as a step present or absent, version data in
the versioned asset tables. **A shipped config is read off its builder row**: `WWMIFixerConfig::ofFactory(
modType.iniFixBuilder.factoryOf(from, to, fromVersion, toVersion))` (and `WWMIParserConfig::ofFactory` /
`IniParseBuilder::factoryOf`); the hand-kept `of()` registries are gone.

**BUT A NEW EDIT MUST EDIT THE GRAPH (the maintainer, 2026-10-31).** Asked what a proposed `DrawTexelSplit` parse
step, and the then-existing `SkeletonNumberingRead` (retired the same day), offered that the other edits could not express, the honest answer
for both was NOTHING: each reads rows `GraphCollect` already files (resource filenames, keys, draw ranges) and then
does BUFFER math. "You are making way too many design mistakes by putting modules that are too specific as new
edits, when they are more game specific functionalities ... we don't want to fall into the same mistake of the old
API where modules were too specific to GI." So before proposing an edit, say what it does to the GRAPH that no
composition of existing edits can. Reading the files a `.ini` names is `GraphCollect` rows plus a `GraphVarApply` over them
(`ParseDataStep` -- functions INSTEAD of edits -- was the mistake, and is gone) calling a bound capability of the buffer or texture class (`BlendFile`, `TextureFile`, `DrawUVCoverage`, ...); the
game's policy -- which component, which flag -- stays in that game's parser or fixer config. See
[Ini Graph Editing](AI%20Agent%20Help/IniGraphEditing/CLAUDE.md)'s first section.

**A DESIGN MISTAKE COSTS EXPONENTIALLY, AND HERE EVERY ONE COSTS A SWEEP (the maintainer, 2026-10-31).** One session
built `DrawTexelSplit`'s proposal, `SkeletonNumberingRead` and `ParseDataStep`, each an "edit" that edited nothing,
and each cost a build, a doc splice and a ~30-minute sweep to add and again to remove; the fixer refactor itself is the
same cost at scale. So, BEFORE any code: read the code a slice touches (two slices were estimated unread and turned
out to be fixer policy, not moves); write in the proposal which layer it is (edit, buffer / texture capability,
parser data, game data, fixer policy), what an edit does to the graph that existing edits cannot, why an existing
class (`IniParseData::defer`, `GraphCollect`, ...) does not already cover it, and that no game rule hides behind a
library name; then build several slices and sweep them ONCE, keeping each slice's build to bisect a difference.
**And testing is the expensive part (the maintainer, 2026-11-06):** the WWMI refactor's full check is ~80 minutes -- the
ZZZ/GI sweep 2, the 174-folder WWMI sweep 37, the Unit Tester 1, the Python mirror's A/B over 68 mods 38. So batch
changes before testing, run only the stages a batch can affect (the sweeps when C++ changed, the A/B when the mirror
or the C++ it mirrors changed), and run the sweeps and the A/B in parallel -- they share nothing.

If you're unsure which applies, start with **Overview** — it's the map the rest assume you have.
These files were authored from hands-on, verified work in five subsystems: the C++ core / pybind11
`OrderedMultiMap`/`IfContentPart` layer, the Python-side `.ini` graph model and its
dataflow-analysis-based graph edits (see **Ini Graph Editing**), — separately, later — the
Compressonator-backed C++ port of the texture-editing pipeline (see **Texture Editing**), and,
later still, the full pure-Python-to-C++ replacement of the `iniFixers/regEdits/` family (see
**Architecture** for the porting patterns it produced), then the `ModType` strategy
/ asset layer: its three `Ini*Builder`s and `Ini*BuilderData` tables, its four asset attributes
(`hashes`/`indices`/`vertexCounts`/`vgRemaps`), and the `ModAssets`/`ModDictAssets`/
`ModMappedAssets` lookup family underneath them (see **Architecture**'s last three sections), and
then the `iniRemovers/` family: a from-scratch C++ `RemapIniRemover` (a reachability-based
replacement, not a port), its `IniRemoveContext`/`IniRemovalContext` seams, and the full deletion of
the pure-Python `RemapIniRemover`/`BaseIniRemover`, and — most recently — the whole `RemapService`
layer: the model/UI split into `AGRemapCore::RemapService` + `AGRemapCore::RemapServiceCLI`, the
rewiring of `main.py` onto it, and the deletion of `remapService.py` and `model/Mod.py` — each file
says so where relevant, so treat claims about less-explored subsystems as a starting point to
verify, not gospel.

**`data/IniParseBuilderData.py.txt` and `data/IniFixBuilderData.py.txt` are REFERENCE ONLY --- the
live tables are C++.** They are the pre-migration pure-Python tables, kept so an agent can read what
a character's fix used to do. Editing them changes nothing, and they cannot be wired back up:
`CppIniParseBuilderArgs` is bound opaque ("there is no way to build one from Python yet"), so the
version-keyed tables are unreachable from `ModData.IniParseBuilderArgs`. The real ones are
`core/src/data/Ini{Parse,Fix}BuilderData.cpp`, with **one folder per character** under
`core/{include/AGRemapCore,src}/data/Ini{Parse,Fix}Data/<Name>/` (2026-09-08). A file shared by more
than one character -- `GIMICharFixer`, `GIMICharParser`, `DarkDiffuse`, `JeanShading` -- stays at the
top level of those directories instead.

**A "port this pure-Python class to C++" request is a well-trodden path here, not a one-off.**
Several have landed already, and the accumulated conventions are load-bearing — read
**Architecture**'s "Two different outcomes for porting a class to C++/pybind11" (plus the sections
after it on templating for pybind reach, still-pure-Python collaborator types, and how a binding
holds a Python-supplied argument) *before* writing the first header, and **Testing**'s note on
reading the class's existing `test_Xxx.py` as a behavioural contract before designing the binding.

**If your task touches `model/strategies/` at all — a parser, fixer, remover or resource edit —
read Architecture's "The strategy context seam" section first.** It is the one architectural pattern
you cannot work around: a C++ strategy never holds an `AGRemapCore::IniFile*`, it holds a
pure-virtual context interface with **two** implementations (a `Py*` one reached from Python, and an
`IniFileXxx*` one that wraps the C++ `IniFile`). Adding a method to a seam is half-done until both
sides implement it, and only one of those halves is a compile error.

**`IniFile` is the C++ class now — the pure-Python `model/files/IniFile.py` was deleted on
2026-09-03**, so any older note describing a "still-pure-Python `IniFile`" (including inside doc
comments) is stale. `AGRemapCore::IniFile::parse()`/`fix()` are **live** for a plain C++ caller too;
the old "they are inert" warning is likewise obsolete, though its one surviving half still holds:
core deliberately has no section renderer, so don't add an `IfTemplate::toStr` — the renderer is
handed in as a callback (`AGRemapCore::renderIfTemplate`). Architecture's "`IniFile` is the C++
class now" section covers what changed in its constructor and which ~33 methods moved out to the
strategies rather than disappearing.

**The MVC view is C++ now too (2026-09-03): `AGRemapCore::BaseLogger` (abstract, owns all formatting)
and `Logger`, bound as `BaseLogger`/`Logger`; `view/Logger.py` is deleted.** A task that needs to
send output somewhere new (a GUI, a backend server talking to a frontend) subclasses `BaseLogger` and
implements `write`/`read` -- from Python or C++, both are reached through the trampoline. Read
**Architecture**'s "The view is C++ now" before touching it; in particular the Python-facing `Logger`
is deliberately *not* a binding of the core `Logger`, and `Model.print` forwards kwargs by name, so
`py::arg` names must match the old Python parameter names exactly.

**Text handling in the C++ core is grapheme-aware, and the maintainer wants it kept that way
(2026-09-03).** Every file-local `toLowerAscii`/`stripAscii`/`std::isspace`-loop helper that had
accumulated in `model/` was deleted in favour of `AGRemapCore::StringTools` (`strip`/`lstrip`/
`rstrip`/`isSpace`/`toLower`/`firstGraphemes`/`lastGraphemes`/`startsWith`/`endsWith`/
`equalsIgnoreCase`/`endsWithIgnoreCase`/`countGrapheme`, all utf8proc-backed, all per grapheme). If a
new feature needs whitespace, case, or a character index, use those or `GraphemeRange`; byte-wise
`find`/`substr` against ASCII *delimiters* (`[`, `=`, `;`, `\n`) are fine. Indices this library hands
out are grapheme indices, and a byte cursor and a grapheme cursor must be separate variables --- see
**Architecture**'s "Text handling in core is grapheme-aware" section for the full rule set, what was
deliberately left byte-wise, and the hand-built test that covers it.

**FIFTY-EIGHT GI characters are real now (Aether / AetherHeaven, 2026-10-25; count them with
`ls -d "Anime Game Remap (for all users)/api/src/cpp/core/src/data/IniFixData/*/"` rather than
trusting this number -- the written one has been wrong before), in SIX different shapes, and which
one you have decides almost everything else.** Five of them are below; the sixth is the
multi-component skin -- Yelan/YelanTranquil and Bennett/BennettAdventure -- which has its own
sections further down and its own two templates. `raiden6_1` remaps onto a boss that **shares the source's geometry**
(hashes kept, originals hidden). Amber/AmberCN, Mona/MonaCN, Rosaria/RosariaCN and
Ningguang/NingguangOrchid remap onto a **different model** -- a CN skin or another outfit (hashes
replaced, originals left alone, indices forward-looked-up). Jean/JeanCN/JeanSea add the third: **two
targets, and one of them draws objects the source does not have**, so Jean's `body` graph is *split*
into JeanSea's `body` + `dress`. **Ganyu/GanyuTwilight** are the fourth, and the pair that stresses
the fix libraries: a `$swapvar`-branching `CommandList`, `moveDrawIndexed`, `ORFix`, the only
characters so far that re-issue **`TexFx`** -- whose placement rule is genuinely different from
`NNFix`/`ORFix`'s -- and, in the Ganyu direction, the only fix that has to **invent** a texture
rather than drop or edit one.

**Keqing/KeqingOpulent and Shenhe/ShenheFrostFlower add the fifth: the MERGE**, where the source
draws objects the target has nowhere to put. Two sources landing on one target collide, so the
fix writes **more than one `.ini` file** and the game overlaps them -- two for Keqing, and three
for ShenheFrostFlower, whose head, body and extra all come through Shenhe's single `body` draw
call. It is the same `objSplits` field as the split, read the other way round.

**The lantern-rite batch (Xiangling/XianglingCheer, HuTao/CherryHuTao, Xingqiu/XingqiuBamboo)
adds no sixth shape but stresses one thing none of the others did: EDITING TEXTURES, and a
merge that has to edit them DIFFERENTLY per source.** `GIMICharFixerConfig` grew three
source-keyed fields for it -- `srcObjRegRemovals`, `srcObjRegRemaps`, and `TexEdit::srcObj` --
because everything else in that config is keyed by the TARGET, which is right for a split (one
source per target) and wrong for a merge (several). It also brought the first `positionEdit`:
XianglingCheer's model sits at a different height, so her `Position.buf` is shifted as it is
copied. All of the classic-shape characters are verified against the old pure-Python script, and
**every GI character is now confirmed in game** -- the lantern-rite batch on 2026-09-10, Ayaka/Nilou
on 2026-09-11, Klee/Barbara/Lisa on 2026-09-12, Diluc, Fischl, Kaeya and Arlecchino on 2026-09-13,
Yelan on 2026-09-13 and Bennett on 2026-09-15.

**Ayaka/AyakaSpringbloom, Nilou/NilouBreeze and Kirara/KiraraBoots (2026-09-11) added no new
shape either, and every one of them needed the TEMPLATE extended rather than a row transcribed.**
Four config fields came out of it -- register-value predicates (`RegRef`, `RegValChecks`),
per-object download registers, a texture edit that COPIES instead of moving (`TexEdit::toReg`),
and value-gated texture edits -- plus two real bugs in shared code: a section the parser INVENTS
for a missing object carried no `hash` or `match_first_index`, and two texture edits of one
source wrote to one FILE. AyakaSpringbloom -> Ayaka is the second merge, and the one that swaps
head and body.

**A MOD FOLDER NAMED IN A NON-LATIN SCRIPT WORKS END TO END NOW (2026-09-11), AND DID NOT
BEFORE.** A Korean-named AyakaSpringbloom mod had all 7 of its `.ini` files skipped, and then --
once those were fixed -- reported `editted 18 *.dds files and skipped 0` having written **none** of
them. Two separate causes, both worth knowing because the rule they break is already written down:
**(1)** ten `std::ofstream(str)` / `std::filesystem::path(str)` sites that the "all ~96 conversion
sites" sweep of 2026-09-07 missed, two of them in `py/` (see **Architecture**'s path section, which
now carries a re-runnable grep -- check it rather than trusting a past sweep); **(2)**
Compressonator's narrow-`char` C API, which that same section used to call out of reach. It is not:
when the path is not pure ASCII the library never sees it, and `std::filesystem` stages the bytes
through an ASCII scratch file. `TextureFile::save` also stopped DISCARDING its write result, which
is what hid the whole thing. See **Texture Editing**.

**And the console rendering it wrong is a DIFFERENT thing from the data being wrong** -- single-
encoded mojibake (`Ayaka∞òä...`) is correct UTF-8 drawn in CP437 and cosmetic; double-encoded
(`Ayaka├¼ΓÇó...`) is a real active-code-page round trip and a bug. The CLI now sets the console code
page to UTF-8 for the duration of a run and restores it afterwards.

**Lisa/LisaStudent, Klee/KleeBlossomingStarlight and Barbara/BarbaraSummertime (2026-09-12) needed
no template change at all -- and three of the six were WRONG anyway, in a way that passed a clean
A/B.** A config written from the remap's shape alone (`drawnObjs` + `objSplits`) runs, logs success,
generates every section name the old script does, and performs none of the character's texture work:
the tell was that the old script edited two `.dds` files for Klee and ours edited zero. The lesson is
the transcription step, not the shapes: **account for every entry in the character's pure-Python
`IniFixBuilderData.py.txt` row**, match it by function NAME rather than by what sits nearest it in
the file, and do not carry over a field because a neighbouring character has one. Two corollaries
worth knowing before the next batch: `preRegEditOldObj` decides whether a SPLIT's second half
inherits a texture edit (Klee sets it, Jean does not, and they need opposite configs because of it),
and **`--ab`'s section check compares section NAMES, not their contents** -- compare the bodies too.
See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "The SHAPE tells you
`objSplits` and nothing else".

**THE .INI CLASSIFIER READS HASHES NOW, AND UNTIL 2026-09-12 IT NEVER HAD.** A mod whose author
named every section after the BASE character while building on the SKIN's model --- `lisa` for a
LisaStudent model, `xianglingpifu` (皮肤, "skin") for XianglingCheer --- classified as the base
character, and the fix then ran the wrong direction and wrote `HashNotFound` into every hash it
could not reverse-look-up. `IniClassifier` had the machinery all along: `addGIModType` takes a
hash set, `incModTypeCountByHash` weighs a hash at **2** against a section name's **1**, and
`readLine` already skips a `hash =` inside a `Remap`-named section so an already-fixed mod's
target hashes cannot vote. The GI population simply passed `{}`. It now passes the five hash
types that actually IDENTIFY a character --- `ib`, `draw_vb`, `position_vb`, `blend_vb`,
`texcoord_vb`, unique across all 357 of their rows --- and no texture hashes, which are shared
assets (`b0e08915` is filed under **forty** names). Measured over 150 real mod `.ini` files: 141
classify identically, 9 change, and all 9 are corrections (4 of them files that classified as
*nothing* and were being skipped). See **Overview**'s "A live feature with an empty input", and
**Creating Remaps**' "Widening what CLASSIFIES runs fixer rows that have never run" --- which is
what this immediately did.

**Diluc/DilucFlamme, Fischl/FischlHighness and Kaeya/KaeyaSailwind (2026-09-12) brought three
things no earlier character has, all of them in the MERGE and SPLIT machinery.** A merge whose
**head is listed twice** -- ``{"head", {"head", "head"}}`` -- so it appears in BOTH generated
``.ini`` files rather than only the first; Lisa's and Keqing's merges do not, and without it the
second file draws a body with no head. A split into **four** targets, where KaeyaSailwind's
dress becomes Kaeya's ``dress`` AND his ``extra`` -- an index no Kaeya ``.ini`` declares and
that his own parser does not list, because it exists only as the far half of that split. And
**register removals that are not registers**: ``ResourceRef<Obj>Diffuse``,
``ResourceRef<Obj>LightMap`` and ``$CharacterIB``, the 3dmigoto reflection-support keys, which
name the SOURCE's slots and so aim the reflection pass at the wrong textures if carried across.
See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "Three things the merge and
the split can do".

**ARLECCHINO IS NOT THE RAIDEN SHAPE, DESPITE REMAPPING ONTO A BOSS (2026-09-13).** The boss in
the name is the whole trap: Raiden's remap KEEPS the source's hashes and hides the originals,
and hers REPLACES them (ib ``e811d2a1`` becomes ``480f1267``, every vertex buffer likewise) while
the indices are IDENTICAL on both sides, so the forward index lookup is a no-op that still has to
happen. That is the Mona/MonaCN shape, so she goes through the template and Raiden stays
hand-written. **Read the hash and index tables before picking a shape off the character's name.**
She also has no 6.1 row -- her 5.7 one serves 6.1, as NilouBreeze's does -- and her pure-Python
parse row registers NO downloads, the only 5.x row in that table setting neither ``bufDownloads``
nor ``objFileDownloads``. The assets were on disk all along; only six object textures were
missing from ``Data/Mod Downloads/GI/Arlecchino/5_4`` and they came out of
GI-Model-Importer-Assets.

**THERE ARE TWO GAME VERSIONS NOW, AND THE OLD SCRIPT'S `--version` IS THE ONE BEING FIXED *TO*
(2026-09-13).** `FixRaidenBoss6.py` has a single `version`, and it drives four selections at once:
the parser row, the fixer row, the version-keyed hashes and the indices. This checkout splits it,
because those are independent -- the ordinary case is a mod written for an old version fixed with
the newest fix, which one option cannot express. `--version` / `-v` is `RemapService::toVersion`
and picks the **fixer** (the pure-Python meaning, kept); `--fromVersion` / `-fv` is
`RemapService::fromVersion` and picks the **parser** and the hashes/indices. So reproducing the old
script at version X means passing **both**. Two corollaries for the historical rows:
`makeGIMICharFixer`'s defaults are 6.1-era, so a pre-6.x row must switch off `swapFaceRegs` (a GI
6.x shader correction), `removeSrcFixCalls` (in pure-Python that strip is a `RegRemove` every 6.1
row carries and no 4.0 row does -- left on, it deletes the modder's own `NNFix` call and puts
nothing back) and the default `NNFix` re-issue; and **a count of `NNFix` lines in the output is not
evidence about the fixer**, because the fix copies section bodies and many mods already call it --
that mistake made the verification oracle look broken for a day when it was working. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md).

**Placement of the re-issued draw call and of the three external libraries was substantially
reworked on 2026-09-08, and the old script is NOT the reference for it** -- matching its topology
reproduced a real bug that silently disabled a mod's transparency. Read
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "The three external libraries" and
"Where `drawindexed` goes decides whether the mod's own effects work" before touching any of it.

**A NEW REMAP NO LONGER COSTS A REBUILD PER IDEA (2026-09-09).** `CppStrategyOverrides` registers
a parser or fixer at runtime, ahead of the compiled-in row, so a remap is now **prototyped from
Python until it works, then transcribed into the C++ tables and rebuilt once**. For a character
of the standard GIMI shape the prototype is a `GIMICharFixerConfig` handed to
`makeGIMICharFixer` --- the same factory the compiled characters use, so the transcription is
nearly mechanical. Two worked examples live in `Tools/Misc/Prototypes/` (copies of the maintainer's
`Importer/GIMI/Mods/` scripts): `overrideScript.py` (the config route, `--ab` proves it
byte-identical to the compiled fix) and `overrideScript2.py` (hand-built from the individual
edits, for a fix the config cannot express).
See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s opening section, and
**attach a logger or read `RemapService.stats` before believing a prototype did nothing** --- a
fix that raises is recorded in `stats.ini.skipped` and printed nowhere else.

**A character with several targets is several rows in `IniFixBuilderData`, NOT a `MultiModFixer`** --
that table is keyed by `(from mod, to mod)`, which is what made the pure-Python indirection
unnecessary. **Read [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md) and copy whichever
shape matches your character** --- it opens with the order of operations, with where to find a free
specification for the character (several have full Integration Tester goldens), and records the
silent ways a remap can be wrong while every log line still says it worked.
**Everything below about the fix being stubbed still holds for every OTHER character.**

Every character on the classic `makeGIMICharFixer` template also carries the **face diffuse
register swap** (white shiny cheek spots), which has no pure-Python equivalent. The two
multi-component templates do it differently and you cannot copy the field across: the merge names
the target's face register outright (`GIMIMergeFixerConfig::faceReg`) and the component template has
no equivalent at all, because a skin of several components binds its face in its own slot. **The obvious diagnosis is the wrong one and was built and thrown
away once already:** the spots are not an opaque blush mask needing a transparent alpha, they are GI
6.x having swapped which register the shader reads the face diffuse and the face lightmap out of, so
a section still binding its diffuse to `ps-t0` hands it to the lightmap slot. The fix is a two-way
`RegRemap` (`ps-t0` <-> `ps-t1`) over the face graph --- one of the things NNFix does under the
hood. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "The face diffuse".

**THE FIX IS LIVE FOR FIFTY-EIGHT GI CHARACTERS (verified end-to-end, and every one of them in
game -- Citlali through her prototype, which the compiled fix is A/B-identical to). Earlier revisions of this
file said every `IniFixer`/`IniParser` was stubbed and that `IniFile::getResources()` comes back
empty --- that is NO LONGER TRUE, and believing it will cost you the best verification tool the repo
has.** Real fixers and parsers exist for **Aether, AetherHeaven, Amber, AmberCN, Arlecchino, Ayaka, AyakaSpringbloom,
Barbara, BarbaraSummertime, Bennett, BennettAdventure, Charlotte, CharlotteHurlock, CherryHuTao, Citlali, Diluc, DilucFlamme, Fischl,
FischlHighness, Ganyu, GanyuTwilight, HuTao, Jean, JeanCN, JeanSea, Kaeya, KaeyaSailwind, Keqing,
KeqingOpulent, Kirara, KiraraBoots, Klee, KleeBlossomingStarlight, Lisa, LisaStudent, Lumine, LumineHeaven,
Mona, MonaCN, Neuvillette, NeuvilletteMelusent, Nilou, NilouBreeze, Ningguang, NingguangOrchid, Raiden, Rosaria, RosariaCN, Shenhe,
ShenheFrostFlower, Xiangling, XianglingCheer, Xingqiu, XingqiuBamboo, Yaoyao, YaoyaoBamboo, Yelan, YelanTranquil**
(`core/src/data/Ini{Fix,Parse}Data/`), a real run generates remapped sections,
and `fixResources` really does correct `Blend.buf` files and really does write textures. Confirmed by
running the CLI over the in-repo Jean fixture and watching two `.dds` files appear.

Two consequences, both the opposite of what this file used to say:
- **"The fix produces correct output" IS a usable acceptance criterion now** --- for these fifty-eight.
  Prefer it over any unit test when the change could possibly affect a fix.
- **Characters outside that list still have no fixer**, so a run over one of *those* still writes
  only the credit header. That is the stub, not a bug. Check
  `ls "Anime Game Remap (for all users)/api/src/cpp/core/src/data/IniFixData/"` before concluding
  anything --- the list grows, and this paragraph will go stale the same way the last one did.

**THE UNIT TESTER IS GREEN ON BOTH OPERATING SYSTEMS NOW, AND "THE BASELINE HAS 7 ERRORS" IS DEAD
ADVICE (2026-09-17).** Windows: **2422 tests, 0 failures, 0 errors** (re-measured 2026-10-04; it
was 2288 when this line was written, so run the suite rather than trusting the number). Linux: the
same suite, and
**0 failures too since 2026-09-18** --- the 11 it used to report were called "test-side assumptions",
and TWO of them were product bugs: the pure-Python `IniNamingTools.getFixedFile` wrote `./x` into a
`.ini` path on Linux where the core writes `.\x`, and `IfTemplateNode.children` listed branches in
reverse on Linux (an `unordered_map`). **A failure that happens on only one OS is a finding, not a
baseline** --- see [Testing](AI%20Agent%20Help/Testing/CLAUDE.md)'s "The first CI run". The seven
`baseIniFileTest.py` classes that had run **zero** tests since the pure-Python `IniFile` was deleted
run again, so **any error is yours**, and "a change only those classes cover is unverified" no longer
holds. Two things to know before writing a test that needs an `.ini` file: it is a REAL temporary file
with a runtime `ModType` passed through `overrideModTypes` and the strategy injected via
`CppStrategyOverrides` (assigning `_iniParser` is gone with the pure-Python class), and a
Python-built parser must not be reused across `IniFile.clear()`. See
[Testing](AI%20Agent%20Help/Testing/CLAUDE.md)'s "The `.ini` fixture classes run on the C++ `IniFile`",
which also lists the behaviours whose expectations moved on purpose.

**The Integration Tester works again and its goldens are CURRENT C++ output (2026-09-17)** --- regenerated
on Linux after its fixtures gained real hashes (the C++ parsers match by hash, so the old hash-less
fixtures pinned a fix that did nothing). The pre-migration goldens are in git history. See
[Testing](AI%20Agent%20Help/Testing/CLAUDE.md)'s "Integration Tester" before regenerating them --- it has
the five-step loop and its three tools (`Tools/Misc/Linux/integrationTest.sh`,
`Tools/Misc/Diagnostics/goldenChanges.py`, `Tools/Misc/Docs/genApiExamples.py`). **`Docs/src/apiExamples.rst`
is generated from those goldens**, so an API change that moves an example is a test change plus a
regeneration, never a hand edit of the page (see [Documentation](AI%20Agent%20Help/Documentation/CLAUDE.md)).

**But DO still run the real entry point over a real mod before calling a change done.** The suites
cannot see the class of bug that matters most here. Confirmed the expensive way (2026-09-05): a
default run **emptied every `.ini` file it touched** --- 31 lines of someone's mod replaced by 9
lines of boilerplate, and with `--deleteBackup` no backup either --- while 10 C++ standalone suites
and 1913 Python tests stayed green. Undo-only passed and fix-only passed; only the two *in sequence*,
which is what every real run does, was broken. See [Testing](AI%20Agent%20Help/Testing/CLAUDE.md)'s
"A green suite does not mean the product works" for the two-minute smoke check, and its **"Real mod
data: what is in the repo and which path each fixture exercises"** for the inventory --- which
fixture to point the CLI at depends on what you changed, and picking the wrong one is why a texture
change can look untested when it is two minutes from being proven. Short version: the Raiden
fixture exercises `.ini` rewriting only, and **`inputs/multiFix/select/Jean` is the one that writes
textures**.

**`remapService.py` and `model/Mod.py` are DELETED (2026-09-05); `main.py` drives
`RemapServiceCLI`.** The live entry path is now `main.py` (argparse) -> the Python `RemapServiceCLI`
(`remapServiceCLI.py`, which subclasses the bound `CppRemapServiceCLI` purely to own the things that
name command-line options: `addTips` and the `ConflictingOptions` check) -> `AGRemapCore::
RemapServiceCLI` (log file, tips hook, the "Types of Mods To Fix" banner, and every string ->
model conversion) -> `AGRemapCore::RemapService` (the model: folder walk, per-`.ini` handling, stats,
summary). Argparse stays out of core on purpose. See [Architecture](AI%20Agent%20Help/Architecture/CLAUDE.md)'s
"The `RemapService` / `RemapServiceCLI` split".

**VERTEX GROUP REMAPS HAVE A TOOL AND A RULE NOW (2026-09-09).** `Tools/VGRemapFinder` proposes
the blend-weight table for a pair of skins from their geometry (dumps, a mod's `.buf` files, or a
raw frame analysis) at 89.6% agreement with the hand-made drafts, scores itself against them
(`benchmark.py`) and against the shipped table (`-C`), and found issue #213 in one run: the
shipped `KeqingOpulent -> Keqing` row had **no entry** for two elbow helper bones, and
`BlendFile::remapIndices` writes an unmapped source group as bone `-index-1` with its weight
kept -- a kink, logged nowhere. Every such gap in `VGRemapData.cpp` was then filled (six
directions), and the rule is now explicit: **every source vertex group maps to something**. When
a model deforms in game, `Tools/Misc/Prototypes/overrideVgRemap.py --dump`'s `unmapped source
groups` line is the first thing to read. See [Vertex Group Remaps](AI%20Agent%20Help/VGRemaps/CLAUDE.md).
**Every draft workbook opens with a `Credits` sheet (2026-09-14)**, and a Council member who edits
any sheet of one adds their own row there -- `<Council name>: The <nth> member of The Council`,
linked to the Council README -- *after* joining, never before. `Data/RemapDrafts/README.md` has the
layout; the Council ritual in Overview has it as its last step.

**AND THE FINDER PROPOSES BY PROXIMITY, WHICH IS NOT THE SAME QUESTION AS WHICH PART A BONE IS
(2026-09-22).** `Tools/VGRemapFinder` ranks candidates by distance --- a property of ONE bone ---
while which assembly a bone belongs to is a property of the whole model, and the two disagree
wherever two parts sit close together. The maintainer has always closed that gap by hand (on
Diluc, jacket bones go to jacket bones even where a leg bone is nearer); **a finder proposal is a
draft, never a result**, and the review pass is now invariant 5 in
[Vertex Group Remaps](AI%20Agent%20Help/VGRemaps/CLAUDE.md). What skipping it cost: **Chisa's
jacket shoulders were mapped onto ChisaParfait's HAIR** and took three in-game rounds to find. The
hair bones sit 4.7-6.3 units from the shoulder bones they stood in for, so they are a good answer
to "what is nearest" and a wrong answer to "what is this" --- and hair is PHYSICS-simulated, so
the jacket swung with it ("floating like jello") and leaned at rest ("skewed to the right").
**Neither a distance check nor a symmetry check can see this**: the mapping was symmetric the
whole time, and making it more symmetric only made the wobble symmetric. On WuWa the part is
written down (a bone's vg window names its component, and component 1 was the hair on both
characters): `Tools/Misc/Diagnostics/vgSymmetry.py --hair <N>` prints the component grid and every
bone sent into it. On GI it comes from `VertexGroups`' `objects` column and the centroids. **A
crossing is not automatically a fault** --- two characters split the TORSO at different heights,
and 29% of Chisa's body maps across components correctly; what matters is a crossing between
different KINDS.

**AND ONE MOD-MANAGER-PACKAGED MOD FOUND FOUR MORE, THREE OF THEM NOTHING TO DO WITH CHISA
(2026-09-22).** A mod packaged by a manager (GUID filenames, buffers under a `.assets` extension, a
`res/` folder of UI art) declares `[Constants]` **three times in one file**, and a
`{section: lines}` dict keeps one of them -- so `global $mesh_vertex_count` sat at line 208 and the
run skipped the whole `.ini` saying it was missing. **When a run names a key it cannot find, grep
the file for that key before believing it.** What a repeat MEANS is 3DMigoto's rule, which
`IniFile` follows since 2026-10-29 (`IniFile::mergesRepeatedSection`): a repeat of a prefixed section
(`TextureOverride...`, `Resource...`, `CommandList...`) is rejected and the first runs, a repeat of any
other name (`[Constants]`, `[Present]`) is appended to the first.
**A mod may also UV half a part into the [1, 2) TILE and rely on the sampler wrapping** -- one side
of the body then renders flat and pale where the other has its detail (reported as a nipple, a
fishnet and a tonal step, all one defect), and NEITHER character's own model ever leaves [0, 1), so
the game never exercises its own address mode there and the two passes are free to differ. The fix
folds U back, which is **wrap-equivalent** -- measured at 100.000% of vertices selecting the same
texel -- so it does nothing on a pass that wraps and cannot regress one. **A mod's body shape may be
a SHAPE KEY** with its clothing modelled in variants sized for each shape: with the shape keys not
applied the body never morphs and the un-taken variant is buried INSIDE the skin, which reads as "the
toggle removes her bra and stockings" -- and it vanishes in a `--paint` build too, which is the
measurement that proves it is geometry rather than texture. And the `--shapeKeys retarget` that fixes
it was **inert while printing success**, because a reverse lookup run VERSIONLESS resolves a value
the two characters SHARE (their shape-key checksum, 2610) to the wrong one and writes
`ChecksumNotFound`: `getKey('2610', None)` answers ChisaParfait and `getKey('2610', '2.8')` answers
Chisa. **Any `<Something>NotFound` in generated output is that shape of bug**, and grepping for it is
a cheap acceptance check. All four are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md).

**THE FIRST WUWA REMAP DRAFT EXISTS (2026-09-18): Sanhua <-> SanhuaExorcist, both directions, in
`Data/RemapDrafts/SanhuaRemapDraft.xlsx`.** `Tools/VGRemapFinder` reads WWMI-Assets' format now
(`Metadata.json` + `Component N.fmt/.vb/.ib`, no API needed), and the thing to know before touching
any WuWa geometry is that a WWMI character's several components are **one merged skeleton**: each
component's `vg_map` in `Metadata.json` maps its own bone indices into it, that is the space a WWMI
mod's blend buffer uses, and it is the space the maintainer's hand-made draft was already in (208 rows,
blanks exactly at the 24 merged indices no component reaches). The reverse sheet was reviewed from
three signals per row and is **not checked in game**. **Both characters are REGISTERED in the
library (2026-09-19)**: `WWMIBuilder` (`ModTypeId::Sanhua` / `SanhuaExorcist`, game `WuWa`, no
section keywords -- a WWMI `.ini` classifies by `vb0` hash under `$\WWMIv1`), rows in `HashData`,
`IndexData` (typed `componentN`), `VertexCountData` and `VGRemapData` (both directions), and **four
new `Indices`-shaped asset tables** for what GI never carried -- `IndexCounts`, `VGOffsets`,
`VGCounts`, `ShapeKeyChecksums` -- as `ModType` members with `getIndexCount` and friends, remappable
by the same reverse-then-forward lookup as an index. **Sanhua's parse row and the Sanhua ->
SanhuaExorcist fix row are REAL since 2026-09-19** (`makeWWMIParser` / `makeWWMIFixer`, the
FOURTH fixer template -- see the paragraph after this one); the reverse direction and
SanhuaExorcist's own parser are still stubs. **Download
folders for both exist** (`Data/Mod Downloads/WuWa/<Name>/2_5`: the identity mod's whole-mesh buffers,
every asset texture by hash, the asset's manifests; nothing fetches them until `DownloadTools::urlPath`
takes a game folder). **Registering
it found a latent classifier bug**: a WuWa `.ini` left the shared `IniClassifier`'s DFA parked on its
WuWa state and every GI file classified after it came back as nothing (fixed: each entry point now
resets to `start`). See Creating Remaps' "Adding a `ModTypeId`" for the WuWa differences. **Both IDENTITY mods exist too (2026-09-19)**, built by
`Tools/Misc/Prototypes/wwmiIdentityMod.py` into `WWMI/SanhuaIdentity` and `WWMI/SanhuaExorcistIdentity`
--- and a WWMI mod is ONE mesh with per-component draw ranges, a Blend buffer of 8 bytes a vertex, and
SPARSE shape keys rebuilt from the dumps, none of which a GIMI-shaped reader or writer can handle.
**And the forward remap is PROTOTYPED (`Tools/Misc/Prototypes/sanhuaExorcistFix.py`, 2026-09-19), from
two frame dumps read with `Tools/Misc/Diagnostics/wwmiDrawTable.py`**: shader families decide which
target slot draws which source component (bones do not, under a merged skeleton), the material mask's
skin code is `(255, 77, 0)` by measurement, and textures are bound by register on the target's draws
because WuWa texture hashes drift with both streaming and game version. **It fixes IN PLACE through
the API like the Yelan / Bennett prototypes** (a Python-built parser and fixer on `CppStrategyOverrides`,
`RemapService` over the folder, the fix block in the mod's own `.ini`, undo and backups the API's) --
and the GIMI pipeline took a WWMI `.ini` with three changes: a section line with no `=` (3dmigoto's
`local $var`) used to be DROPPED on parse and now round-trips through both renderers,
`GIMIFixer.appendedSections` is bound, and a versionless reverse lookup resolves `0` through GI's
6.1 bucket rather than WuWa's 2.5 (the classifier is handed `2.5`; the game-scoped fix is open).
**Seen in game once (2026-09-19): head, face, top, skirt and arms right; the bangs wrong (component 0
is the BANGS, drawn on hair-shader passes that differ per skin -- fixed by gating on a LIST of passes)
and the back ribbons and belt tassel curled (chains Exorcist has no counterpart for, landing 5-20 cm
from where their vertices sit -- `--anchor ribbons` pins them to their root, the Yelan lesson 5;
`Tools/Misc/Diagnostics/wwmiBoneTally.py` is what measured it). Then the maintainer's OWN working
hand remap turned out to apply the SAME table without waving: what it has off is the SHAPE-KEY
override, so `--shapeKeys` is opt-in now (Sanhua's 30805 shape-key vertices on a buffer the game
sizes for Exorcist's 27267 is the suspect) and the bangs bind the shared default mask at `ps-t1`.
Then a four-way bisect on that mesh found the real thing: the torso, face and eye draws read a SIXTH
vertex stream (`vb6`) of the game's live shape-key offsets BY VERTEX ID, which WWMI's override never
rebinds, so a mod vertex through those slots takes whatever offset the target's buffer holds at the
same index -- 67% of the arm skin, 11% of the bodice, 1% of the skirt. Every remapped section now
binds `vb6` to a zero-offset buffer the fix writes -- which did NOT clear it; the live lead is the
maintainer's: every clean variant had ONE remapped section per Exorcist draw, so the fix now splits
the extra sections of a draw window into their own `.ini` files, the GIMI merge's shape.** See
[Vertex Group Remaps](AI%20Agent%20Help/VGRemaps/CLAUDE.md)'s "WuWa: Sanhua <-> SanhuaExorcist" ---
including why the broken-build check for a new reader is a group COUNT and not a score, the four facts
of a WWMI mod's anatomy, and that `py -3.11`, not `py -3`, is the Python with `openpyxl` on the Xeon -- the laptop has no 3.11 and
`openpyxl` is on its `py -3` (Overview habit 77: run `py -0` and ask).

**AND THE WUWA FIX IS COMPILED (2026-09-19): `makeWWMIFixer` / `makeWWMIParser` ARE THE FOURTH
TEMPLATE, for a MULTI-COMPONENT character onto a MULTI-COMPONENT skin -- which every WuWa pair is.**
`data/IniFixData/WWMIFixer.{h,cpp}` and `data/IniParseData/WWMIParser.{h,cpp}`, with Sanhua's own
choices in `IniFixData/Sanhua/SanhuaFixer.cpp` (a `WWMIFixerConfig`: the target's passes per slot,
the plan of source component -> target slot + registers, the texture roles by hash, the name
convention, the invented skin mask) and her texture THUMBPRINTS in `Sanhua/SanhuaThumbprints.cpp`,
generated by `Tools/Misc/Diagnostics/wwmiTextureThumbs.py`. ONE row for the pair, not one per
target component: a WWMI character's components are draw slots of one mesh, not mod types. The
prototype (`Tools/Misc/Prototypes/sanhuaExorcistFix.py`) is the oracle and stays working:
`Tools/Misc/Diagnostics/abWWMI.py <mod>` fixes two scratch copies and diffs them, and on four mods
(the identity, a succubus, the frost mod, the RabbitFX cloak with LOD folders) every remapped
section is identical and every `RemapBlend.buf` byte-identical. The copies are now the prototype's
shape too (`GIMIFixer::appendedSectionsInCopies` / `copyHiddenSectionNames`): the first in-game run
of the compiled cloak mod drew every body part with the FIRST claimant's textures while its copies
referenced the texture lists across files, and the prototype's self-contained copies drew it right.
Four things
the port found, all in shared code, are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "WUWA IS COMPILED": a builder-table
factory that asks the mod type REGISTRY at table-build time gets nothing (it is empty then -- the
parser had no slot objects and classified every slot section as nothing while the hash-only ones
worked); the group remap (`GraphGroupRemap`) both creates the extra copies AND renames the called
lists before any later edit runs, so an anchor has to be matched under both names; **an undo deletes
every file a resource section inside the fix block names** -- 17 of the cloak mod's 19 textures went,
and `IniKeywords::RemapRef` now marks a section that only REFERENCES one of the mod's files; and
pixel identity needs no download: a 16 x 16 grayscale thumbprint of each game texture in the config
makes the same decision as the full-size correlation on every one of 19 files. **A fifth, from the
first mod that reuses one atlas for two components: a texture FILE plays EVERY role its hashes name**
-- the index took the first matching hash and stopped, the bodice got no texture list, and the
Exorcist's own textures drew on it as an all-red body (prototype and compiled alike, so the A/B was
blind to it; the prototype's per-slot table was not). **And a sixth, which is what the red actually
was: a role the mod ships NO file for is bound to the SOURCE's own game texture, downloaded** -- the
mod's UVs are the source's, and the Exorcist's mask at those UVs shaded cloth as skin. That is the
first WuWa download (`WWMIFixerConfig::fallbackTextures`; `DownloadTools::urlPath` takes a game
folder now). **Not seen in game through the compiled path yet.** Open: WuWa BUFFER downloads (only textures are fetched so far), the
reverse direction, retargeting the shape keys, the skin's LOD hashes.

**WUTHERING WAVES 3.7 MOVED ONE CHARACTER OF THE FOUR, NOT ALL OF THEM (2026-09-30).** The 3.7
update changed the game's model system and every WuWa mod stopped matching, which reads as a rehash
of everything. It is not: re-dumped and rebuilt, `Chisa`, `Sanhua` and `SanhuaExorcist` are
**byte-identical** to their shipped download folders, hashes included, and only **ChisaParfait**
moved -- `vb0` `e611d493` -> `95ecef77`, plus small edits to `Position` / `Texcoord` / `Color` /
`ShapeKeyVertexOffset`, with every count, offset, texture hash, `cb4`, `shapekey_offsets` and
`shapekey_scale` unchanged. `Data/Mod Downloads/WuWa/ChisaParfait/3_7` is the new folder; the other
three need none. **A mod failing to match says nothing about which asset moved** -- and an earlier
narrow OVERWORLD dump that reported "Chisa 4 of 56 hashes present" was measuring characters that were
never drawn in that frame. Two rules came out of it, both written up: **take a frame dump from the
CHARACTER MENU, not the overworld** (the maintainer's, for both games -- an overworld dump was 9.8 GB
and killed the game, and WWMI Tools' extractor aborts on an unrelated NPC whose skeleton buffer is
short, naming neither the object nor its hash), and a WuWa download folder is now proved a second way
by `Tools/Misc/Diagnostics/wwmiCheckDownload.py`, against the dump's own bytes rather than the reader
that built it. See [Game View](AI%20Agent%20Help/GameView/CLAUDE.md)'s dump rules and
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "Proving a NEW download folder".

**WUTHERING WAVES 4.0 (2026-12-22) MOVED THE GAME'S CONSTANT-BUFFER ROWS, SO EVERY COPIED GAME SHADER WAS LIT WRONGLY WITH
EVERY HASH RIGHT.** One row inserted at 20 of `cb3` turned silver Jinhsi blue on Peach Blossom and Lynae's blonde hair
grey-brown. The 4.0 `GameShaders` rows are the earlier captures with the rows moved. It also rehashed pass shaders
(`wwmiUpdateFromTables.py` derives the rows with no old dump), rebuilt LynaePeppermint (new `vb0`, renumbered bones) and redrew
five normal maps. **After an update, diff the shaders, the registers AND the buffer rows, and judge each remap beside its
source's own card in one sheet**: the brown hair had been passed as right on its own. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "WUTHERING WAVES 4.0".

**MANY SMALL FAULTS ON ONE PART CAN BE ONE CORRUPTED BONE WINDOW (Jinhsi <-> JinhsiBlossom, 2026-12-22).** Two remapped sections on
one draw share the game's bone buffers: the first left the merged skeleton bound, so the second's merge wrote the bangs' bones over the
skirt's. Five epochs reported it as missing ribbons, navy shards, a pink block and folds, and vertex group rows were tuned
against it. `WWMIList` parks and restores those buffers now. Compare each slot's bone window with every slot's own bones, and once
a root cause is fixed, re-test every earlier fix made for its symptoms. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "TWO SECTIONS ON ONE DRAW SHARE THE GAME'S BONE BUFFER".

**WUTHERING WAVES 3.8 (2026-11-11) MOVED NO MODEL AND BROKE EVERY REMAP'S TEXTURES: IT REHASHED THE SHADERS (2026-11-12).**
Every pass shader of the eight characters has a new hash, so every `if vs == <tag>` gate a fix writes matched nothing; and
six characters' material shaders gained one texture (`99527ecc`), which moved every register after it one on. The fix is
data: 3.8 rows in `DrawPasses` and `TextureRegisters` (blocks `KEPT BY HAND`, which `genWWMIAssetData.py` keeps), read off
mod-free menu dumps against the 3.7 ones -- 3.7's rows stay for a fix made for 3.7. A default run reaches them because the
target version now defaults to `WWMIFixerConfig::newestVersionOf` (her newest model OR her newest `DrawPasses` row --
it was the newest `vb0`, which a shader-only update never moves), and a config's literal registers move with their role's
`TextureRegisters` row. **On the next game update, diff the shaders and the register layout before anything else.** See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A GAME UPDATE THAT REHASHES SHADERS", which lists what is
still open (the overworld shaders of the outfits no dump wore -- SanhuaExorcist, ChisaParfait, Lynae's and Changli's base -- ChisaParfait's shadow-map pass, the blindfold meshes, the copied
game shaders' 3.7 code -- Lynae's five have 3.8 rows since 2026-12-15, captured by hunting marks, which also found her
upper body's `ramp` register missing from the 3.8 rows: compare a copied shader's sampled registers old vs new). **`Tools/Misc/Diagnostics/wwmiUpdateRows.py` derives the rows from dumps**, and a log-only dump
(`dump --options "log"`, ~2 MB) is safe in the OVERWORLD and the TEAM MENU, which draw what a menu dump misses: the face's and Laurel
Nymph's eyes' overworld vertex shaders were missing from every 3.8 gate until one was taken. **The TEAM MENU (`esc` ->
Team) is a third scene since 3.8**: it draws the party as 3D models, and Laurel Nymph's body there uses two vertex shaders
(`db32afc6`, `4dbd830e`) no other scene does -- the maintainer's remapped Changli rendered orange until team-menu log dumps
added them (2026-11-13). Every WuWa remap is checked in the studio, the overworld AND the team menu. **And every remap a
player already INSTALLED is stale until it is fixed again**: the maintainer's live Changli2, fixed in October, drew her
skin and dress orange-pink at 3.8 while the same mod fixed by the new build matched the original -- so a report about
scratch copies must say they are NOT what F10 reloads, and an "original" to judge against must itself render after the
update (their `Changli2Restored` was a 1.2 mod and drew vanilla).

**A WUWA REMAP TO DEBUG OR A NEW WUWA PAIR: three sections of [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)
carry everything the in-game rounds taught (2026-09-19).** "WuWa triage" maps every report's WORDS
so far to its cause (a hue over body and clothes is the MASK; one part in another's texture is a
role with no file; everything in one part's textures is the copies; wavy is `vb6` and the
one-section-per-draw rule); "choosing test mods by structural axis" is the five Sanhua mods and the
one thing each exercises, with the warning that the maintainer moves them between `WWMI/Mods` and
its parent between turns; "The next WuWa pair" is the config checklist in the order to fill it
(`slotPasses` from a dump, the plan by shader family, roles current AND older, thumbprints, the
measured skin code, `fallbackTextures` with the download folder, labels) and the three loop
mechanics that differ from GI: the launcher lives in `WWMI/Mods`, the prototype's copy beside it is
LF and must be re-synced after every change, and the A/B is per mod before AND after a rebuild.
**The prototype's per-slot table is the instrument** -- `GAME (mod has none)` on a register is the
first line to read on any texture report; the compiled fixer prints nothing by request.

**A SKIN CAN BE SEVERAL COMPONENTS, EACH WITH ITS OWN VERTEX GROUP NUMBERING (2026-09-12).**
YelanTranquil is a `Body`, a `Bang` and an `Eye` with separate buffers, and WuWa characters are
built that way throughout. A vertex group is `(component, index)` from here on: the finder
matches across all of a target's components, the drafts carry one column per target component
(the maintainer's Yelan convention), and `VGRemapData.cpp` holds one row per (source component,
target component) in the component slots every older row leaves as `""`. Yelan/YelanTranquil are
`ModTypeId`s with remap rows and **no `GIBuilder` factory**; a component column for `HashData`
is the open fixer-side work. **The per-component split of a mod's buffers is core now**
(`model/buffers/VGComponentSplit`, negative index + fill cut, a port of the tool's
`ComponentSplit.py`) **and it runs as a RESOURCE GROUP**: `VGSplitGroupResource` fixes a mod's
blend / position / texcoord / ib members together, `BufReplace` names and builds each member, and
`ResGroupCollect` collects them -- the ib and the vertex buffers depend on each other (issue #190),
so a `ResRegCollect` per buffer is the naive shape. **The whole Yelan -> YelanTranquil fix runs
through the API from Python on that** (`Tools/Misc/Prototypes/yelanTranquilFix.py`: a runtime
`ModType`, one hand-built fixer per component). Doing so found two bindings that had always passed
their tests: a `RemapBlendResource.fixFunc` the C++ service loop could not call (non-copyable
cast) and a `resourceRemapBlend` type the stats never counted. Everything here is **built on
Linux only -- the Windows `.pyd` needs a rebuild**, and `FixRaidenBoss2/__init__.py` guards the
new names with a `try` until it has one. See
[Vertex Group Remaps](AI%20Agent%20Help/VGRemaps/CLAUDE.md)'s "A character of SEVERAL components"
and its recipe's step 8.

**THAT FIX IS CONFIRMED IN GAME ON FOUR YELAN MODS (2026-09-12), AND EACH ONE FOUND SOMETHING THE
ONE BEFORE HAD HIDDEN.** The china dress uses no jacket bones and paints no fur; the Fontaine
outfit hangs a cape on the jacket chains (crooked, until they anchored symmetrically) and paints
its stockings on the alpha the target shades as skin; the Clorinde port keeps CLORINDE's band
legend (hair on the skin band), and its hair speckled because no written texture carried a mip
chain. The maintainer's answer to "which mod next" was **the identity mod**: the character's own
model as a mod (`Tools/Misc/Prototypes/identityMod.py`), every bone and every band of the real
skin in one folder -- and it read Yelan's true legend (255 = fur, not cloth) off her own textures.
Read [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s **"The Yelan lessons, for
ANY new remap"** before starting a remap, and its **"Porting the Yelan prototype into C++"**
checklist before transcribing one; the diagnostics that found each of these are
`Tools/Misc/Diagnostics/modTally.py` and `boneCentroids.py`. Two things that changed under the
API for it: `TextureFile::save` / `TexEditor` / `TexCreator` take a `mipmaps` flag (default off,
so no compiled character's output moved), and `RegFillMissingMode::BottomCover` fills a section's
LAST part. **Every script the guides mention that lives outside the repo is copied under
`Tools/Misc/`** (its README says what each is).

**AND THE PORT LANDED (2026-09-13): YELAN IS COMPILED, THROUGH A SECOND FIXER TEMPLATE.**
`makeGIMIComponentFixer(config, component)` (`data/IniFixData/GIMIComponentFixer.{h,cpp}`) is to a
skin of several components what `makeGIMICharFixer` is to the classic shape -- one fixer per target
component, the target's components as target-only `ModTypeId`s (`YelanTranquilBody` / `Bang` /
`Eye`, like the boss ids: no factory, never registered), the mod's buffers split once at
construction and collected as one resource group per `.ini` group. Every GI character from Bennett
on is this shape, so the next one is a config in its own `IniFixData/<Name>/` folder plus rows, not
new machinery. The A/B against the prototype is byte-identical on every buffer over three mods and
the identity. Four framework findings came out of it, each written up in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)' "Yelan is COMPILED now": the
reverse lookup's version-bucket rule (why the slot indices are in the config and not in
`IndexData`), the shared parser now filtering hash lookups by its own name, `ResGroupCollect`'s
inert-from-C++ seam (fixed), and a registered mod type with no keyword crashing the classifier
population. Still Linux-built only. The Linux suite run also caught a real bug in an untouched
binding -- `parseIniReplaceVals` walked a reference into a temporary, silent on MSVC, a segfault
under GCC 13 -- fixed; see Architecture's pybind gotchas. **Confirmed in game on 2026-09-13.**
**AND SO IS THE REVERSE (2026-09-14): `YelanTranquil -> Yelan` IS THE THIRD FIXER TEMPLATE.**
`makeGIMIMergeFixer` is to a multi-component SOURCE on a one-mesh target what
`makeGIMIComponentFixer` is to the other direction, with `GIMIComponentParser::parser` beside it and
`VGComponentMerge` / `VGMergeGroupResource` / `VGMergeGroupResBuilder` mirroring the split trio
in core. Always ONE `.ini` group out. Four findings are written up in Creating Remaps' "The
reverse direction is COMPILED TOO", and the first is the one to read before any of it:
**the remap graph is directional, and a multi-component skin has to be named as a remap SOURCE
under each COMPONENT name** -- `ModMappedAssets::replace` is reverse-then-forward, so without
those edges every hash in the output is `HashNotFound` while the buffers stay byte-perfect.
The other three: **byte-identical buffers say nothing about the `.ini`** (compare it separately,
resolving each resource to the md5 of the file it names), a per-register **download fires
spuriously when the register is not fixed across mods** and then overwrites the modder's own
texture, and a mod **missing a whole component** needs both halves -- `objIdentityKVPs` so the
invented section carries a `hash`, and a configured vertex count because `IniFile::fix` runs
before `fixResources` fetches the download. Creating Remaps' "Adding a `ModTypeId`: every place
it enters" is still the checklist for the eight places a new type has to be named before it
exists.

**A PART'S CONDITION WAS WRONG BEHIND A `run =`, FOR AS LONG AS ANYTHING HAS ASKED (2026-09-16).**
`IniSectionGraph::iterByQuery` reports the predicate each part sits under, and its per-depth counter
was a `std::vector` **indexed by depth** but **grown per node** -- which drift the moment a `run =`
is followed, running the index past the end where `operator[]` is undefined behaviour. An
`if`/`else if` chain behind a call gave every branch after the first the FIRST branch's predicate as
well as its own: `$swapvar == 0 AND $swapvar != 0 AND $swapvar == 1`, unsatisfiable. **An `.ini`
renders from its PARTS, so the output was well formed the whole time** and only a caller asking what
a part's CONDITION was could see it -- 772 files over 18 characters are byte-identical across the
fix, because nothing else was asking. Pinned by `core/tests/IniSectionGraph_RunQuery_test.cpp`, whose
first version was written without the `run =` and without the nested `if` a collect leaves behind,
passed against the broken build, and would have shipped meaning nothing. See
[Ini Graph Editing](AI%20Agent%20Help/IniGraphEditing/CLAUDE.md).

**AND FIXING A MERGED MASTER IS ITS OWN SHAPE (2026-09-16).** Its `TextureOverride` carries nothing
but `hash`, `match_first_index` and `run =`, so a read that looks only at the matched section finds
no registers and no draws -- which left the mod's NORMAL map bound where the target's shader reads
the diffuse (every surface pale and flat) and a merged object's second member never drawn (no lower
body). And a master is twelve mods behind one `.ini`, so an appended draw's count and offset are per
BRANCH: `RegBranchAdd` puts the block inside the branch with the numbers that branch's own index
buffers give, where `RegBottomAdd` can only carry one set for all of them. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "FIXING A MERGED MASTER".

**AN UNDO IS ONLY AS COMPLETE AS WHAT A FIX WROTE INSIDE ITS OWN BLOCK (2026-09-16).** A section
appended after a fix's closing line survived every undo and hid BennettAdventure's bangs with no mod
installed; a fixer that gave up wrote the mod's own sections again under their source names, which
an undo then used to delete the AUTHOR's sections of the same name. Both multi-component templates
now write nothing when they give up (`GraphGroupRemove`) and render their extra sections inside the
block -- and the fix went into the writers, not the shared remover. Before debugging a merged mod
that works only on its first variant, **diff the `[KeySwap]` of every `.ini` in the folder**: a
merge writes a second `RemapFix1.ini`, and two files on different `$swapvar` values draw one
variant's head over another's buffers. When a remap is done, it is documented in three places. All of
this is in [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md) ("Undo is only as complete",
"Triage", "Closing out a remap"), and [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s habits 39-43
carry the operating side: WSL through script files, restoring the maintainer's live mods, the whole
surface a new graph edit ships with, building the docs on Linux, and fixing the writer rather than
the shared reader.

**AND AN UNDO USED TO RECOGNISE A FIX BY THE SUBSTRING `Remap`, WHICH A MOD'S OWN SECTION CAN HOLD
(2026-09-20).** Outside the fix's boilerplate, any section whose name merely CONTAINED `Remap` was
taken for a previous fix's leftover, removed, and the file it named deleted. WWMI's blend remap --
what every Wuthering Waves character past 256 bones carries -- declares
`ResourceBlendRemapVertexVGBuffer` and two more, so an undo deleted three `.buf` files of Chisa's
identity mod **on a mod that had never been fixed**, every fix undoing first. `RemapIniRemover` now
asks for `<modName>Remap` (`IniNamingTools::getRemapName`'s shape) using a new
`IniRemoveContext::modTypeNames()`, defaulted to empty so a hand-built remover keeps the old rule;
inside the boilerplate nothing changed. Two general lessons in it: **a keyword test over names a
third party also writes is a landmine** (the `##### Script` substring trap again, in the remover),
and when the two remover suites went red, the fixtures -- which named their leftovers
`<object>Remap<element>` while their own mod types are `TestMod` and `Amber` -- were what had to
move, not the rule. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "An undo
recognises a fix by `<modName>Remap`".

**THE SECOND WUWA PAIR IS REGISTERED AND PROTOTYPED: CHISA <-> CHISAPARFAIT (2026-09-20); THE
FORWARD DIRECTION HAS BEEN SEEN IN GAME ONCE AND WAS WRONG, FOR A REASON WORTH KNOWING BEFORE ANY
SOURCE PAST 256 BONES.** A mod of such a character carries three lines per component --
`Resource{BlendBuffer,MergedSkeleton,ExtraMergedSkeleton}Override = ref ...Component<N>` -- that
point the draw at WWMI's blend remap of the SOURCE, and copied into a remapped section they are an
inverse of the whole fix rather than a stale binding: the two shaders are exact inverses of each
other, so the pair feeds the draw the source's OWN merged index against the target's skeleton. The
components with a blend remap collapse into a drape while the ones without render correctly, which
reads in game as "a secondary jello body" under an intact head. The remap data was innocent and
looked guilty for hours; what settled it was skinning the mod's mesh under three skeletons rebuilt
from the frame dumps' `vs-cb4` and comparing the pictures. Both are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A SOURCE PAST 256 BONES CARRIES
THREE LINES THAT UNDO THE REMAP", with the per-section check that fails against the broken build.
**The second round left the geometry right and the whole body under a translucent red**, which was
the MATERIAL MASK: two skins of one character can pack it differently, and Chisa marks bare skin
with `R = 255` where the Parfait skin marks it with `R = 0`, so her own mask tells the skin's shader
that 97% of her clothes is flesh. The fix repacks the mask into the target's layout rather than
binding the mod's, and the way to learn a legend is to ask the DIFFUSE under each region how
flesh-coloured it is -- see "TWO SKINS OF ONE CHARACTER CAN PACK THEIR MATERIAL MASK DIFFERENTLY".
**And a THIRD round found what the red actually was: a register the TARGET's shader reads and the
source's does not.** The skin's clothing pass takes an `R8_UNORM` map at `ps-t2` that Chisa's has no
input for, so hers stayed bound and its codes landed at the mod's UVs -- and it reads as a near-black
texture while being a small-integer code per pixel (median 4, max 82), which is why `4` where `0`
belongs is a different material rather than a darker one. The fix binds a flat neutral there. It was
found by BISECTING with a flat colour per register over four in-game rounds, and the two strongest
hypotheses on the way were both wrong; the method is in "A REGISTER THE TARGET'S SHADER READS AND THE
SOURCE'S DOES NOT". **THEN FOUR ROUNDS WENT ON ONE PART -- her hair RIBBON, right in colour and
wrong in surface -- and the first two of them chased a difference that was not there, because the
MEASUREMENT was wrong.** Comparing a part between two screenshots means selecting its pixels, and a
statistic over the wrong region reads exactly like one over the right region: "every reddish pixel
in the left 45%" swallowed the character-portrait card in the corner, and "the largest connected red
component" took the ear, the neck, and on one shot the WEAPON BLADE. Both tables said the base had
three times the remap's highlights, which is the opposite of the truth. Selecting by SATURATION
inside a centroid window, and reporting the part as a ratio to the hair and skin of the SAME shot,
says the base is simply DARKER. See [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "A screenshot
statistic is only as good as its mask" and `Tools/Misc/Diagnostics/screenshotPart.py`, whose
`--preview` paints the pixels it used. Under a correct mask the ribbon was three real defects, each
its own section in Creating Remaps: **a pass is a register layout and only the draw that SETS it
says what it is** (of the four draws of that slot one sets the whole set and three inherit, so a
carried-forward slot table reads as four layouts -- and that pass turns out to be the clothing
layout with `ps-t0` and `ps-t2` exchanged, so the config had the diffuse on the detail slot and the
normal map on the MATCAP slot; `Tools/Misc/Diagnostics/wwmiPassLayout.py`); **the mask's GREEN
channel is how shiny a surface is**, not a material id, so the flat cloth code invented for a role
the source lacks says "the mattest cloth on the model"; and **a shader family is a COLOUR GRADE** --
her ribbon is painted by a hair shader and the skin has nowhere to draw it but a cloth one, which
renders the same diffuse at x1.15 where hers renders it at (0.89, 0.69, 0.66), and the only place to
put that back is the texture (`ColourGrades`, the GI side's `DarkDiffuse` idea, written with the
sRGB bit or it undoes itself). **The geometry fix, the mask repack, the neutral binding and all
three ribbon fixes are confirmed in game; the reverse direction is unseen.** What is left on the
ribbon is a measured ceiling rather than a defect: split into a gain and an additive ambient from
two texture points, the cloth shader's ambient floor is sRGB 44-52 per channel and the base's ribbon
renders AT it, so the last 11 of green and 15 of blue are not reachable by any texture edit --
brightness now matches exactly (part/hair 1.56 against 1.56) and saturation is 0.585 against 0.659.
Past that lies routing the component through one of the target's HAIR slots, which merges it into a
hair draw. WWMI-Assets has neither of them, so everything comes from frame dumps
(`Tools/Misc/Prototypes/wwmiExtractDump.py`, which runs WWMI Tools' own extractor outside Blender):
the download folders `Data/Mod Downloads/WuWa/Chisa/2_8` and `ChisaParfait/3_5`, both `ModTypeId`s
with their hash / index / count / vg / shape-key rows, a `VGRemapData` row each way out of
`Data/RemapDrafts/ChisaRemapDraft.xlsx` (the finder's proposal, unreviewed), and
`Tools/Misc/Prototypes/chisaParfaitFix.py`. Four things that pair taught, all in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "The SECOND WuWa pair": pair the
slots by GEOMETRY when the two are skins of one character (IoU 1.00 on three of them settles in
minutes what shader names argue about), a role sits at a DIFFERENT register on the two skins (the
diffuse moves from `ps-t2` to `ps-t3`), a character past 256 bones keeps her ids in
`BlendRemapVertexVG.buf` rather than `Blend.buf` so remapping the latter is a no-op, and such a mod
binds `vb4` twice. **A dump's textures also come out at 512 x 512 unless the game's LOD bias is
Ultra High** -- one setting in its own sqlite settings store, not in `GameUserSettings.ini` -- and a
dump taken with a mod of that character installed describes the MODDED pipeline (see
[Vertex Group Remaps](AI%20Agent%20Help/VGRemaps/CLAUDE.md)).

**AND THE "TWO SKINS PACK THEIR MASK INVERSELY" FINDING ABOVE IS WRONG, WHICH IS WHAT A RED STAIN
ON A KIMONO TURNED OUT TO BE (2026-09-20).** Chisa and ChisaParfait **both** mark bare skin with
`R = 255`. The inverse reading came from a percentage-of-flesh-like-pixels test over the two atlases
(88% against 52%), which her pale cream atlas defeats -- "flesh-like" fires on her clothes as
readily as on her skin -- so the repack was mapping Chisa's skin to the target's cloth code and her
kimono to the target's SKIN code, shading the garment with subsurface scattering. **Rendering the
two masks' R channels beside their diffuses settles it in one glance** (Chisa's is black with one
white patch, exactly where her diffuse is flesh; the skin's is white over a bare torso), and it
outlived four fixes aimed at registers because it was never in a register. Two corollaries: a repack
that rewrites ONE channel leaves the others in the source's packing (her codes carry `B ~126, A 0`
where his carry `B 0, A 255`), and G is kept from the MOD because green is how shiny a surface is.
**And a FLAT mask is not a neutral one** -- Chisa's hair mask is a flat `(255, 0, 126, 0)`, i.e. "all
of this is skin", which shaded the crown of the hair red; a flat texture has no UV dependence, so the
"bind the source's, the UVs are the source's" rule does not apply and the register is better left to
the game. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md).

**AND A FIFTH ROUND, ON A KIMONO MOD, FOUND TWO MORE -- ONE OF THEM A FIX OF MINE THAT MADE THINGS
WORSE (2026-09-20).** **(1) A REGISTER A DRAW INHERITED MAY BELONG TO A DIFFERENT CHARACTER
ENTIRELY.** `wwmiPassLayout.py` marks an inherited register `~`, and that was read as "what Chisa
binds there" -- but a frame dump holds everything on screen, and the draw that had last written her
upper body's `ps-t5` appears **byte-identically in the other skin's dump too**: an NPC standing in
both scenes. Its ramp was transcribed into the fix as hers and **the kimono came back yellow**, a
fresh worse symptom in place of the red one being fixed. `--against <the other dump>` now marks such
a register `!`, and the rule is that **only a `sets` line is evidence about a character**. The same
question, asked of every candidate, also separates the three shared globals the plan was about to
"fix" (both characters' own draws set them) from the one genuinely per-character pair: the 512 x 25
subsurface lookup, Chisa's `06790f7e` against the skin's redder `6a9ec87e`, which is what put a red
cast on her decollete. **(2) DO NOT PICK A RIGID ANCHOR OFF A BONE'S `vs-cb4` TRANSLATION COLUMN** --
that is a skinning matrix, not a pose, and reading it named a bone that put her fox mask and hairpins
90 units away at her hip. Nor score candidates by whether the part keeps its axis-aligned extents: an
AABB is not rotation invariant, and that test rejected 267 of 272 bones including the right one. Skin
the part with each candidate, keep the ones whose **RMS radius from the centroid** is unchanged, and
take the one the surrounding geometry already moves with --
`Tools/Misc/Diagnostics/wwmiAnchorSearch.py`. Also: `AnchorChains`' key is a **source** bone and the
chain takes whatever IT maps to, so writing the target id there is a silent no-op-shaped error, and
the part's OTHER bones have to be anchored too (27% of that prop's weight sat on a bone outside the
chain, which left it torn between two places). Both are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md).

**AND AN UNDO USED TO RECOGNISE A FIX BY THE SUBSTRING `Remap`, WHICH A MOD'S OWN SECTION CAN HOLD
(2026-09-20).** Outside the fix's boilerplate, any section whose name merely CONTAINED `Remap` was
taken for a previous fix's leftover, removed, and the file it named deleted. WWMI's blend remap --
what every Wuthering Waves character past 256 bones carries -- declares
`ResourceBlendRemapVertexVGBuffer` and two more, so an undo deleted three `.buf` files of Chisa's
identity mod **on a mod that had never been fixed**, every fix undoing first. `RemapIniRemover` now
asks for `<modName>Remap` (`IniNamingTools::getRemapName`'s shape) using a new
`IniRemoveContext::modTypeNames()`, defaulted to empty so a hand-built remover keeps the old rule;
inside the boilerplate nothing changed. Two general lessons in it: **a keyword test over names a
third party also writes is a landmine** (the `##### Script` substring trap again, in the remover),
and when the two remover suites went red, the fixtures -- which named their leftovers
`<object>Remap<element>` while their own mod types are `TestMod` and `Amber` -- were what had to
move, not the rule. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "An undo
recognises a fix by `<modName>Remap`".

**THE SECOND WUWA PAIR IS REGISTERED AND PROTOTYPED: CHISA <-> CHISAPARFAIT (2026-09-20); THE
FORWARD DIRECTION HAS BEEN SEEN IN GAME ONCE AND WAS WRONG, FOR A REASON WORTH KNOWING BEFORE ANY
SOURCE PAST 256 BONES.** A mod of such a character carries three lines per component --
`Resource{BlendBuffer,MergedSkeleton,ExtraMergedSkeleton}Override = ref ...Component<N>` -- that
point the draw at WWMI's blend remap of the SOURCE, and copied into a remapped section they are an
inverse of the whole fix rather than a stale binding: the two shaders are exact inverses of each
other, so the pair feeds the draw the source's OWN merged index against the target's skeleton. The
components with a blend remap collapse into a drape while the ones without render correctly, which
reads in game as "a secondary jello body" under an intact head. The remap data was innocent and
looked guilty for hours; what settled it was skinning the mod's mesh under three skeletons rebuilt
from the frame dumps' `vs-cb4` and comparing the pictures. Both are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "A SOURCE PAST 256 BONES CARRIES
THREE LINES THAT UNDO THE REMAP", with the per-section check that fails against the broken build.
**The second round left the geometry right and the whole body under a translucent red**, which was
the MATERIAL MASK: two skins of one character can pack it differently, and Chisa marks bare skin
with `R = 255` where the Parfait skin marks it with `R = 0`, so her own mask tells the skin's shader
that 97% of her clothes is flesh. The fix repacks the mask into the target's layout rather than
binding the mod's, and the way to learn a legend is to ask the DIFFUSE under each region how
flesh-coloured it is -- see "TWO SKINS OF ONE CHARACTER CAN PACK THEIR MATERIAL MASK DIFFERENTLY".
**And a THIRD round found what the red actually was: a register the TARGET's shader reads and the
source's does not.** The skin's clothing pass takes an `R8_UNORM` map at `ps-t2` that Chisa's has no
input for, so hers stayed bound and its codes landed at the mod's UVs -- and it reads as a near-black
texture while being a small-integer code per pixel (median 4, max 82), which is why `4` where `0`
belongs is a different material rather than a darker one. The fix binds a flat neutral there. It was
found by BISECTING with a flat colour per register over four in-game rounds, and the two strongest
hypotheses on the way were both wrong; the method is in "A REGISTER THE TARGET'S SHADER READS AND THE
SOURCE'S DOES NOT". **THEN FOUR ROUNDS WENT ON ONE PART -- her hair RIBBON, right in colour and
wrong in surface -- and the first two of them chased a difference that was not there, because the
MEASUREMENT was wrong.** Comparing a part between two screenshots means selecting its pixels, and a
statistic over the wrong region reads exactly like one over the right region: "every reddish pixel
in the left 45%" swallowed the character-portrait card in the corner, and "the largest connected red
component" took the ear, the neck, and on one shot the WEAPON BLADE. Both tables said the base had
three times the remap's highlights, which is the opposite of the truth. Selecting by SATURATION
inside a centroid window, and reporting the part as a ratio to the hair and skin of the SAME shot,
says the base is simply DARKER. See [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "A screenshot
statistic is only as good as its mask" and `Tools/Misc/Diagnostics/screenshotPart.py`, whose
`--preview` paints the pixels it used. Under a correct mask the ribbon was three real defects, each
its own section in Creating Remaps: **a pass is a register layout and only the draw that SETS it
says what it is** (of the four draws of that slot one sets the whole set and three inherit, so a
carried-forward slot table reads as four layouts -- and that pass turns out to be the clothing
layout with `ps-t0` and `ps-t2` exchanged, so the config had the diffuse on the detail slot and the
normal map on the MATCAP slot; `Tools/Misc/Diagnostics/wwmiPassLayout.py`); **the mask's GREEN
channel is how shiny a surface is**, not a material id, so the flat cloth code invented for a role
the source lacks says "the mattest cloth on the model"; and **a shader family is a COLOUR GRADE** --
her ribbon is painted by a hair shader and the skin has nowhere to draw it but a cloth one, which
renders the same diffuse at x1.15 where hers renders it at (0.89, 0.69, 0.66), and the only place to
put that back is the texture (`ColourGrades`, the GI side's `DarkDiffuse` idea, written with the
sRGB bit or it undoes itself). **The geometry fix, the mask repack, the neutral binding and all
three ribbon fixes are confirmed in game; the reverse direction is unseen.** What is left on the
ribbon is a measured ceiling rather than a defect: split into a gain and an additive ambient from
two texture points, the cloth shader's ambient floor is sRGB 44-52 per channel and the base's ribbon
renders AT it, so the last 11 of green and 15 of blue are not reachable by any texture edit --
brightness now matches exactly (part/hair 1.56 against 1.56) and saturation is 0.585 against 0.659.
Past that lies routing the component through one of the target's HAIR slots, which merges it into a
hair draw. WWMI-Assets has neither of them, so everything comes from frame dumps
(`Tools/Misc/Prototypes/wwmiExtractDump.py`, which runs WWMI Tools' own extractor outside Blender):
the download folders `Data/Mod Downloads/WuWa/Chisa/2_8` and `ChisaParfait/3_5`, both `ModTypeId`s
with their hash / index / count / vg / shape-key rows, a `VGRemapData` row each way out of
`Data/RemapDrafts/ChisaRemapDraft.xlsx` (the finder's proposal, unreviewed), and
`Tools/Misc/Prototypes/chisaParfaitFix.py`. Four things that pair taught, all in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "The SECOND WuWa pair": pair the
slots by GEOMETRY when the two are skins of one character (IoU 1.00 on three of them settles in
minutes what shader names argue about), a role sits at a DIFFERENT register on the two skins (the
diffuse moves from `ps-t2` to `ps-t3`), a character past 256 bones keeps her ids in
`BlendRemapVertexVG.buf` rather than `Blend.buf` so remapping the latter is a no-op, and such a mod
binds `vb4` twice. **A dump's textures also come out at 512 x 512 unless the game's LOD bias is
Ultra High** -- one setting in its own sqlite settings store, not in `GameUserSettings.ini` -- and a
dump taken with a mod of that character installed describes the MODDED pipeline (see
[Vertex Group Remaps](AI%20Agent%20Help/VGRemaps/CLAUDE.md)).

**AND THE "TWO SKINS PACK THEIR MASK INVERSELY" FINDING ABOVE IS WRONG, WHICH IS WHAT A RED STAIN
ON A KIMONO TURNED OUT TO BE (2026-09-20).** Chisa and ChisaParfait **both** mark bare skin with
`R = 255`. The inverse reading came from a percentage-of-flesh-like-pixels test over the two atlases
(88% against 52%), which her pale cream atlas defeats -- "flesh-like" fires on her clothes as
readily as on her skin -- so the repack was mapping Chisa's skin to the target's cloth code and her
kimono to the target's SKIN code, shading the garment with subsurface scattering. **Rendering the
two masks' R channels beside their diffuses settles it in one glance** (Chisa's is black with one
white patch, exactly where her diffuse is flesh; the skin's is white over a bare torso), and it
outlived four fixes aimed at registers because it was never in a register. Two corollaries: a repack
that rewrites ONE channel leaves the others in the source's packing (her codes carry `B ~126, A 0`
where his carry `B 0, A 255`), and G is kept from the MOD because green is how shiny a surface is.
**And a FLAT mask is not a neutral one** -- Chisa's hair mask is a flat `(255, 0, 126, 0)`, i.e. "all
of this is skin", which shaded the crown of the hair red; a flat texture has no UV dependence, so the
"bind the source's, the UVs are the source's" rule does not apply and the register is better left to
the game. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md).

**AND A FIFTH ROUND, ON A KIMONO MOD, FOUND TWO MORE -- ONE OF THEM A FIX OF MINE THAT MADE THINGS
WORSE (2026-09-20).** **(1) A REGISTER A DRAW INHERITED MAY BELONG TO A DIFFERENT CHARACTER
ENTIRELY.** `wwmiPassLayout.py` marks an inherited register `~`, and that was read as "what Chisa
binds there" -- but a frame dump holds everything on screen, and the draw that had last written her
upper body's `ps-t5` appears **byte-identically in the other skin's dump too**: an NPC standing in
both scenes. Its ramp was transcribed into the fix as hers and **the kimono came back yellow**, a
fresh worse symptom in place of the red one being fixed. `--against <the other dump>` now marks such
a register `!`, and the rule is that **only a `sets` line is evidence about a character**. The same
question, asked of every candidate, also separates the three shared globals the plan was about to
"fix" (both characters' own draws set them) from the one genuinely per-character pair: the 512 x 25
subsurface lookup, Chisa's `06790f7e` against the skin's redder `6a9ec87e`, which is what put a red
cast on her decollete. **(2) DO NOT PICK A RIGID ANCHOR OFF A BONE'S `vs-cb4` TRANSLATION COLUMN** --
that is a skinning matrix, not a pose, and reading it named a bone that put her fox mask and hairpins
90 units away at her hip. Nor score candidates by whether the part keeps its axis-aligned extents: an
AABB is not rotation invariant, and that test rejected 267 of 272 bones including the right one. Skin
the part with each candidate, keep the ones whose **RMS radius from the centroid** is unchanged, and
take the one the surrounding geometry already moves with --
`Tools/Misc/Diagnostics/wwmiAnchorSearch.py`. Also: `AnchorChains`' key is a **source** bone and the
chain takes whatever IT maps to, so writing the target id there is a silent no-op-shaped error, and
the part's OTHER bones have to be anchored too (27% of that prop's weight sat on a bone outside the
chain, which left it torn between two places). Both are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md).

**A WUWA MOD THAT LOOKS WRONG ON ITS *OWN* CHARACTER IS ITS TEXTURE HASHES, NOT THE REMAP (2026-10-05).**
All 13 Sanhua / SanhuaExorcist mods drew the game's textures at their own UVs at 3.7. Each overrode
either an old hash or WWMI-Assets' current one, and with texture quality on Ultra High the game binds
neither: it binds the "live" hash 3DMigoto computes once a texture's mips have streamed in. A frame
dump of the BASE outfit in the character menu says which in minutes. `wwmiTextureFix.py --live
<Name>LiveHashes.json` adds a live twin to every override (undo the remap first, fix again after),
and each fix config's `roles` holds the live hashes too. Every generation goes in `HashData` too --
current as `<role>`, live as `<role>Live`, undated older ones as `<role>Old`, `<role>Old2` (since
2026-10-28, so the parser classifies a texture override by its hash; nothing remaps them). The same session found the fix had stopped seeing textures that ANOTHER `.ini`
of the mod binds on the same draw (a RabbitFX cloak's namespaced file one folder up), fixed by
`WWMIFixer::readSameDrawInis`. And a "still broken" report afterwards was the released
`AGRemap-5-0-0.py` (the pip-installed API) re-fixing the mod: **diff the live folder against your
verified output before reopening code** (Overview habits 93-94; `Tools/Misc/Diagnostics/abFixBindings.py`
A/Bs two fixed copies by what they bind). See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s
"THE MOD LOOKS WRONG ON ITS OWN CHARACTER" and its two START HERE rows.

**A SYMPTOM MAY BELONG TO A THIRD-PARTY MOD, AND 3DMIGOTO'S LOG SAYS SO IN TWO MINUTES
(2026-10-01).** A Chisa mod's heart eyes went missing after WuWa 3.7 and read as a remap
regression. They are a RabbitFX glow, not a texture, and RabbitFX chooses the shaders it patches
with a bytecode REGEX rather than hashes -- so a game update that rewrites a shader family drops
every effect riding on it, silently, with no file changing anywhere. `[Logging] calls = 1` plus one
`reload` names each regex and what it matched: at 3.7 RabbitFX 8.2 patches 10 shaders under `Main`
and **nothing** under `Eye`, so the glow is gone for every character and every mod while the body
effects work. **The families fail independently, so "the FX mod still works" is not an answer about
the part in front of you.** Two traps: with `debug = 1` the log writes **1.7 GB in four seconds**,
and the game holds its handle open so it can only be truncated, not deleted. See
[Game View](AI%20Agent%20Help/GameView/CLAUDE.md)'s "ASK THE LOG WHICH SHADERS A THIRD-PARTY MOD IS
PATCHING".

**A REMAP IS TESTED BEFORE THE GAME IS OPENED, AND CHISA <-> CHISAPARFAIT IS WHY (2026-10-04).**
That pair took **two weeks**; five GI pairs landed in the same window, and a GI pair now takes
about a day. The domain was not the difference --- how much each in-game round was made to
answer was. An in-game round needs the game up, a mod swapped, a reload, a capture and often the
maintainer; a structural check over the fixed `.ini` costs seconds and names a large share of the
same faults. [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s **"THE PRE-FLIGHT"**
is the eleven checks to run over EVERY mod first (the eleventh, reading each remapped section in execution order, added 2026-10-27), with what each one has actually caught --- a
dangling `filename =` that made a mod render nothing but its weapon, a texture written and bound
by nothing while the summary said `editted 4 *.dds files`, a remapped section keeping the three
lines that undo the remap. Two rules go with it. **The identity mod is the cheapest input and
the one that cannot fail most of them** --- it is the game's own model rebuilt as a mod, and in
three days it hid a regression that collapsed every real Chisa mod, a check reading the wrong
index window, and a round of texture faults; it is the right FIRST mod and never the last.
**And a check that fails is a hypothesis until you reproduce it by hand** (Overview habit 90):
three of this repo's own diagnostics reported correct output as broken in one session, and the
repair each false FAIL invites is a change to working code.

**A PART THAT HANGS AND CLIPS MAY HAVE NO RIGHT ANSWER, AND FIVE ROUNDS WENT BY BEFORE THAT WAS SAID
OUT LOUD (2026-10-06).** Citlali's braids are modelled 4-11 cm INSIDE her body at rest -- her own
hair bones carry them out at runtime -- and CitlaliWhisperofStars has no hair bone below y 1.24. So
the fix displaces the braid to stand in for a bone, and a fixed offset cannot follow a pose. The
useful parts of that, all general:

- **Ask whether the part's REST pose is already inside the body before blaming the remap.** It often
  is; the source character's bones are what take it out.
- **Measure clearance in 3-D AND per narrow x bin.** Nearest-vertex distance cannot tell inside from
  outside; the per-axis measure conflates a nearby protrusion with the surface under the part. Using
  only the axis measure justified a push nearly twice the size it needed for several rounds.
- **The cheapest displacement is the one that leaves the SILHOUETTE soonest**, which is rarely the
  axis the clip appears along -- a body is much shallower beside the bust than in front of it.
- **A push has two ends**: what it clears at the bottom, and what its root is driven into at the top
  (`VGPushAway::fade`, new 2026-10-06, stops it before the parting).
- **A user's successive rejections are a BOX, not a queue** (Overview habit 95), and **when three
  consecutive fixes each relocate the symptom by millimetres, re-derive the measurement** (habit 96).
- **Say when it is a boundary rather than a bug** (habit 97). The maintainer asked for that directly.

**THE UNDO DELETES ONLY WHAT A FIX MADE, AND A `.ini` IS READ THE WAY 3DMIGOTO READS IT (2026-10-20/21).** One
outfit of Lumine11 (a namespace-merged LumineHeaven mod) rendered green and red on Lumine: its author's malformed
header `[Textrun = ...ORFix` / `ureOverride...]` is a dead section to 3DMigoto and was two keys of the section above
to our parser. The parser follows 3DMigoto's rule now, and **3DMigoto's `IniHandler.cpp` is the spec for any parse
question** (Overview habit 120). Re-fixing that mod then deleted the author's line, because the remover deleted
every occurrence of a name its fix block held; the maintainer's rule is that **outside a fix block only a name
carrying the reserved `Remap` keyword is the fix's** (habit 121). That change passed a 92-folder sweep and failed
four Integration Tester goldens in CI -- **run the Integration Tester AND a sweep before pushing fix or undo code**
(habit 119; `Tools/Misc/Diagnostics/regressBuilds.py`), and re-check moved folders with downloads ON (habit 122).
The merge template's fixes for a namespace-merged skin mod (slot lookup, draws inside the variant guard, a doubled
fix call after TexFx, black TexFx parts, the duplicate vertex-limit overrides in both multi-component templates)
are in Creating Remaps' "A NAMESPACE-MERGED SKIN MOD ONTO ITS CHARACTER".

**FOUR THINGS TO READ BEFORE ANY TASK, DEPENDING ON WHICH KIND YOU HAVE (2026-09-14; a third added
2026-09-20, a fourth 2026-09-22).** They are the lenses the maintainer keeps having to re-teach, and each now has its own
writing:

- **A feature or a bug** --- [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s habits **34-37**
  and **55-56** (a symptom that survives a verified fix is a second bug, so re-read the report's
  words; and snapshot every test input's output with the current build BEFORE rebuilding, because
  the prototype-vs-compiled A/B is blind to a change that lands on both sides), and 34 above all: **run a new check against the BROKEN build before you trust it on the fixed
  one.** Three checks written in one session each passed a fix that was wrong, and the first of
  them shipped --- one had `.strip()`ed away the nesting that was the whole question, one quietly
  skipped two of the five mods it claimed to cover, and one counted per section where the question
  was per path. Keeping the previous output directory and requiring the new check to FAIL against
  it costs one command. The other three cover reading the artifact instead of reasoning about it,
  a checkout several agents and the maintainer are all moving files in, and two build-tool failures
  that look like your bug.
- **A remap to create or debug** --- [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s
  four new sections, starting with **"A `TextureOverride` binds registers only for the draw its hash
  matches"**: a mesh slot whose section binds no `ps-t` renders with the **GAME's** textures, so
  whether a slot uses the mod's art or the game's is decided by whether that mod's author bothered
  to write a register line --- and five mods of one skin will disagree about it. The way to learn
  that is to parse the mod's own sections into a per-slot table, never to reason about which
  textures a slot ought to use; one such table explained every reported failure at once and refuted
  three careful diagnoses. The other three: crop the UV island and LOOK at it when the symptom is on
  a texture, pick test mods by STRUCTURAL axis rather than by character, and what `drawindexed =
  auto` actually does.
- **A report from the maintainer about a mod in game** --- habits **64-68**, which are about
  reading the EVIDENCE rather than the domain: the fixed mod tells you which SCRIPT ran (their own
  copy of the prototype goes stale and re-fixes in seconds, which reads exactly like a bug you just
  wrote), the mod folders move between `GIMI/Mods` and its parent while you work (so a path baked
  into a runner gives a clean `.ini fixed: 0` that reads like deletion), a check that cannot say
  "nothing was checked" will report a tidy zero over paths that shattered on a space, a repo
  diagnostic's exit code may conflate two answers, and an A/B over a mod that DOWNLOADS is not
  deterministic.
- **"Make this faster"** --- [Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s **"MAKE THIS FASTER:
  the recipe, and what it has cost to skip a step"**. Four speed-ups landed in one day and **every
  one was a fixed cost nobody had measured, in a place nobody had guessed** -- an eager `numpy`
  import, an automaton rebuilt per keyword, a library decode that was 85% of a texture edit, a
  registry rebuilt on each of the two calls a run makes. The recipe is six steps, and the two that
  are skipped hardest are **print each CALL rather than the total** (a one-time 0.28s init summed
  with a 0.004s one reads as a 0.15s per-file cost, which is a different bug with a different fix)
  and **add a switch so the old path stays reachable** (`AGREMAP_TEXCACHE=0`, `AGREMAP_BC7_DECODE=0`)
  so the A/B happens inside ONE binary. It also carries the env-gated instrumentation pattern and
  its one hard rule: **restore from your own backup, never `git checkout`** -- every file worth
  instrumenting here is already modified by the work in progress.

**AND THE FIRST IN-GAME RUN OF IT FOUND TWO THINGS THAT ARE NOT ABOUT YELAN AT ALL (2026-09-14).**
**(1) `NNFix` AND `ORFix` ARE INVOLUTIONS, so the rule is once per PATH, not once per DRAW.** They
re-slot the bound `ps-t` registers rather than setting them -- `NNFix` reads the diffuse out of
`ps-t0` and the light map out of `ps-t1`, and `CommandListLDX` writes them back the other way round
-- so a second call over one set of bindings undoes the first and the model renders **flat green**.
The old "immediately before every `drawindexed`" rule holds only while no path draws twice, and
**66 sections across 14 mod folders** of one real library draw several times in a single pass
(independent `if` toggles, not an exclusive chain -- and GIMI writes a chain as `else if`, so a
tally looking for `elif` will tell you there are none). `RegDelimitedAddMode::PerPath` is the
corrected rule and ALL THREE templates pass it (the component one only since 2026-09-21 -- it was
missed, and a Citlali mod drawing its body as nine toggled ranges got 9 `ORFix` calls on one path); the acceptance test is a whole mod library fixed into
scratch copies -- **157 folders, 7851 remapped sections, 867 `.ini` files, 0 violations**
(`Tools/Misc/Diagnostics/fixCallPaths.py`). The precise invariant is per path per **binding
generation**: re-binding a `ps-t` resets the count, because a call is undone by the next only while
the registers underneath it have not moved -- so the per-member `ps-t` / `NNFix` / `drawindexed`
blocks the merge emits are two calls on one path and both correct. **(2) A TARGET OBJECT SEVERAL COMPONENTS MERGE ONTO IS NOT ONE DRAW CALL**: the
merged index buffer is member after member, and a mod's own `drawindexed` lines address its own
buffer, so they cover the FIRST member and stop -- Yelan rendered with her fringe and no eyes while
every buffer was byte-perfect. The appended draw has to land at the section's OWN depth
(`RegFillMissingMode::BottomCover`), not "as late as possible" -- a `RegSurroundedAdd` with
`latest = true` puts it inside the last `if` block, which shipped once and gave her eyes only while
one toggle was on. A checker that `.strip()`s a `.ini` line before judging it cannot see that at
all; track the `if`/`endif` depth. Both are written up in Creating Remaps' "The fix libraries are
involutions" and "A target object several components merge onto is not one draw".

**THE LIGHT MAP BAND LEGEND IS A SHARED FILTER NOW (2026-09-15), AND IT SURFACED AN OPEN BUG.**
`MaterialBandRemapFilter` (`model/strategies/texEditors/texFilters/`) takes a character's legend as
a TABLE of `{source band or range -> target band, optional diffuse gate}` and hands both fixer
templates the `lightMapEdit` they already wanted, replacing two ~90%-identical hand-written closures
whose third and fourth copies were **already stubbed** in Bennett's two prototypes. The moves are
applied SIMULTANEOUSLY, every decision from the ORIGINAL alpha, because a legend is a *permutation*
and in sequence a permutation chases itself. Refactor acceptance: 183 files over five mods, all
byte-identical to the previous build; `core/tests/MaterialBandRemapFilter_test.cpp` was proved to
fail against a deliberately sequential build first. **The open bug it found is not in the filter**:
the band gates read a DOWNLOADED diffuse for any component the mod lacks, so when the download does
not land every gate passes and 33312 pixels move that should not -- **the same mod fixed twice gives
two different light maps**, alternating run to run. See Creating Remaps' "A downloaded texture that
does not land changes the band output".

**BENNETT AND BENNETTADVENTURE ARE COMPILED IN BOTH DIRECTIONS (2026-09-15).** The data landed
first, on 2026-09-14, as a deliberate half-step, and all of it is still what the fix reads from.
Both download folders are in (`GI/Bennett/4_0`, 10 files; `GI/BennettAdventure/5_7`,
20 files), and so are the five `ModTypeId`s -- `Bennett`, `BennettAdventure`, and the three
target-only component ids `BennettAdventure{Body,Bang,Eye}`, the YelanTranquil arrangement -- plus
`HashData` (Bennett at **4.0 / 4.1 / 4.3 / 4.4**, following his `hash.json`'s history in the assets
repo, and the skin's three components at 5.7), `IndexData`, `VertexCountData`, five `VGRemapData`
rows and `Data/RemapDrafts/BennettRemapDraft.xlsx`. The counts the suites hardcode moved with it:
GI mod types **45 -> 47**, `VertexCountData` **44 -> 45**, `VGRemapData` **58 -> 63**, the remove
table **45 -> 47** -- and with the fix, the parse table **57 -> 59** and the fix table
**125 -> 128**. Read [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "Recipe: a
classic-shape mod onto a multi-component skin (Bennett and after)" before adding the fix, and its
new "Proving a NEW download folder" before adding another character's assets --- the pipeline is
proved by rebuilding six *shipped* folders byte-identically, because a new one has no golden.
**The vertex group rows are PROPOSED, not confirmed in game**, and Bennett has no hand-made draft
to score against.

**THE PROTOTYPES CAME FIRST AND ARE STILL THE ORACLE (2026-09-15).**
`Tools/Misc/Prototypes/bennettAdventureFix.py` (Bennett -> BennettAdventure) and
`adventureToBennettFix.py` (the reverse), both confirmed in game on real mods, are what the compiled
pair was A/B'd against -- five reverse-direction buffers byte-identical, and a forward file set
matching on everything but a preamble, one extra download and 2431 bytes of one light map. Keep them
working: they are the only thing that can tell a transcription error from a template gap.

**THE PORT NEEDED SIX TEMPLATE CHANGES, AND NONE OF THEM IS ABOUT BENNETT.** Each was invisible on
YelanTranquil because her shapes happen to line up, and each defaults to the previous behaviour so
no compiled character's output moved: a line edit may change a buffer's **stride** (and the copied
resource section still DECLARES the old one, which is the half that renders blank white); a merged
master is **several mods behind one `.ini`**, so the merge follows `run =` and then runs once per
`$swapvar` branch; `ib = null` is a **hidden object**, not a missing component, so it must not
trigger a download; a component taken from downloads brings the GAME's UVs and so needs the game's
**atlas with it**; a band legend is per **object**, not per character; and the section that hides an
unremapped component has an **owner** -- the last configured component's fixer, because each fixer's
output replaces the `.ini` rather than adding to it. All six, with what each cost to find, are in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "BENNETT IS COMPILED NOW, IN BOTH
DIRECTIONS".

**AND THE MERGE PAIRS BRANCHES BY SATISFIABILITY (2026-09-16), WHICH FIXED A BUG THE "SAFE" CASE
ALREADY HAD.** Which branch of one component's `CommandList` belongs with which branch of another's
is decided by asking `Z3` whether the two conditions can hold at the same time, not by index. The
missing piece was an identity: `ResGroupCollect` already computes the query each group co-occurs
under and called `build()` with nothing, so a builder could only count its own calls.
`GroupedResBuilder::beginGroup` hands the query over -- a defaulted no-op, so the split builder and
the `Python` `IniGroupedResBuilder` are untouched -- and `VGMergeGroupResBuilder` takes a resolver
instead of a list of configs.

Pairing by position was not only fragile in theory. `ib = null` used to be DROPPED from a slot's
branch list, so a slot nulled in three of twelve branches had nine entries describing twelve states,
and **four of that mod's twelve merged index buffers were wrong** -- on an `if / else if` chain, the
shape that was supposed to be the safe one. One of the four hands "Nude" the index buffer of "Nude
*Gloveless*" at **exactly the same byte count**, so nothing short of a checksum could see it. The
acceptance test is to reverse a `CommandList`'s chain in the MOD -- a different `.ini` saying the
same thing -- and require the output not to move: 0 of 321 files under satisfiability, 11 under
position. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "BENNETT IS COMPILED
NOW".

What the real mods taught, none of which the identity mod can show, is in
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s **"THE IDENTITY MOD IS THE EASY CASE
IN FOUR SEPARATE WAYS"**: a mod that draws for itself carries a stale draw COUNT after the split, a
mod carries whichever VERSION's hashes its author dumped, a merged mod binds nothing directly and
hides its buffers behind `run =` command lists, and an index buffer may be 16-bit -- which only
errors when its byte count does not divide by four. And **a target component nothing is remapped onto
still draws the SKIN's own geometry**: BennettAdventure's bangs sat on top of Bennett's hair as two
different whites, and the reasoning that had left them drawing was simply wrong.

**The method that found it is worth more than the finding** -- see
[Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "WHEN YOU CANNOT TELL WHAT A DRAW IS USING,
REPLACE THE TEXTURE WITH SOMETHING UNMISTAKABLE". Three measured hypotheses missed; one flat purple
texture settled it in a single run. It is a tool now:
`Tools/Misc/Diagnostics/purpleSlot.py <mod> --component Eye`, reversible with `--off`.

**A SECOND ROUND ON TWO MORE REAL MODS (2026-09-15) FOUND FOUR MORE, AND NOT ONE OF THEM WAS ABOUT
BENNETT.** Blank white eyes were a remapped section binding `ps-t2` and `ps-t3` that the target's
Eye slot does not bind -- her own mod leaves them to the GAME -- and the same trim found the Body
binding `ps-t2` TWICE, so the remapped light map, band move and all, had been silently discarded by
the metal map for four rounds. A second pair of eyes on a HuoHuo-over-Bennett mod was her own Eye
component still drawing, because the hide pass asked what was REQUESTED (`--components`) rather than
what the output actually DRAWS, and that mod weights nothing to the vertex groups the Eye row names.
A mod that looked broken as Bennett while the skin drew perfectly was a merged mod's DISABLED
variants carrying 4.0 hashes, because GIMI's hash-update tools skip `DISABLED*`. And a Texcoord pass
that had **never changed a byte** was credited with a fix throughout.

All four are in [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md) -- "A REMAPPED SECTION
MAY BIND ONLY WHAT THE TARGET'S SLOT BINDS", "A MERGED MOD'S DISABLED VARIANTS CARRY STALE HASHES",
and the request-versus-result correction to "A TARGET COMPONENT NOTHING IS REMAPPED ONTO" -- plus
[Overview](AI%20Agent%20Help/Overview/CLAUDE.md)'s "A PASS THAT NEVER FIRES LOOKS EXACTLY LIKE A
PASS THAT WORKS". **The identity mod is the ground truth for a target's register layout**, which is
the strongest argument yet for building one first.

**THE SCRIPT NO LONGER CONTAINS THE API (2026-09-10), AND NEITHER DID THREE OTHER TOOLS STILL
WORK.** `script build/`'s `AGRemap.py` used to be the whole pure-Python API flattened into one file
by the `ScriptBuilder`. That is impossible now --- a single `.py` cannot carry a compiled extension
module --- so the script *references* the API instead (a path in a `dev` build, a pypi download in a
`prod` one) and went from **31732 lines to 490**. Its source is its own tool at `Tools/Script`, and
the `ScriptBuilder` topologically compiles *that*. The same session found `ScriptBuilder`,
`APIMirrorBuilder` and the script build's own output path all broken by the API's package having
moved to `src/py/` during the C++ migration, none of which anything reported.
**Read [Tools](AI%20Agent%20Help/Tools/CLAUDE.md) before touching anything under `Tools/`, and run
the tool before you change it.**
**A `prod` script's `--help` no longer downloads the API (2026-10-04)**: with the package not
installed it prints only the script's own options. **Every other run UPDATES the API by default**
(`--disableUpdate/-dup` opts out; the old opt-in `--update/-up` is gone), and an installed API at
or below `4.6.4` -- the old pure-Python library -- counts as not installed. A change to the script is tested from the
COMPILED `AGRemap.py` (`ScriptBuilder --env prod`) in a scratch venv, never from `Tools/Script/main.py`,
which is always the `dev` path -- Tools' "Changing the script: the loop" has the ten-minute recipe.
**pip is run as a SUBPROCESS (`sys.executable -m pip`), never `pip.main` (2026-10-20)**: an in-process
pip 26.2+ flags every import made after the install, which gave a Python 3.14 user 133 `DEPRECATION` lines and
becomes an error in pip 26.3. Tools' loop section has the scratch-venv reproduction.

**THE PUBLISHED DOCS COMPILE NOTHING, SO TWO TRACKED ARTIFACTS *ARE* THE SITE (2026-09-17).** Read the
Docs installs `Docs/requirements.txt` and runs Sphinx --- no submodules, no CMake, no Doxygen and no pip
install of the API, since that would mean building z3 (~45 minutes) against a build time limit.
`coreAPI.rst` renders from the committed `core/xml` and `api.rst` from the committed `core.pyi`, through
`Docs/src/extensions/compiledStubs.py`, which stands in for every extension module that is *not* built
beside its stub and steps aside for one that is. So **a pybind11 class you add without regenerating
`core.pyi` renders on your machine and is absent from the published site**, and a stale artifact publishes
a signature the library no longer has --- `git status` on those two is part of finishing a docs change.
Its config was fatal to any branch carrying the C++ API --- it pip-installed the API *and* ran Doxygen from
a working directory where the Doxyfile's relative `INPUT` means nothing --- which the published `latest` did
not notice only because the default branch (`nhok0169`, now `master`) was still the pure-Python library
until 2026-09-18. Test the
published path with `AGREMAP_DOCS_STUBS=force` in front of the usual Sphinx command; see
[Documentation](AI%20Agent%20Help/Documentation/CLAUDE.md).

**THE FOLDER WALK VISITED EVERY BATCH OF FOLDERS BACKWARDS UNTIL 2026-09-20.** `RemapService`'s
walk pushed folders at the back of its queue and took them off the back as well --- the shape an
iterative depth-first walk falls into --- and every batch it queues is already in the order it
should be reported in, so a `Mods` folder holding `A`, `B`, `C` was walked `C`, `B`, `A`, and a
subtree came out after the sibling that follows it. **No file output ever depended on it**: the same
fixture fixed with both builds gave 132 byte-identical files. `summaryLog.txt` did, through its
"skipped due to warnings" list, so the Integration Tester failed 7 of 24 and its **22 log goldens
were regenerated on Linux**. See [Architecture](AI%20Agent%20Help/Architecture/CLAUDE.md)'s "The
folder walk reported every batch BACKWARDS" and [Testing](AI%20Agent%20Help/Testing/CLAUDE.md).

**CITLALI -> CITLALIWHISPEROFSTARS IS COMPILED (2026-09-21), AND THE PORT FOUND TWO BUGS IN THE
COMPONENT TEMPLATE THAT BENNETT AND YELAN SHARE.** A mod that draws an object as several TOGGLED
RANGES (`drawindexed = <count>, <start>, 0`, nine for one real Citlali mod) was carried through the
split with its own numbers -- which overrun the split buffer and, after a removal in the middle
(her eyes), draw the wrong triangles -- and got one `ORFix` per range on one path, which undoes
itself. The template now remaps each range through the split (`VGComponentBuffers::keptTriangleIds`,
bound, and a file-local `DrawRangeRemap`) and passes `RegDelimitedAddMode::PerPath` like the other
two. Bennett's prototype had the first bug differently: it replaced every count with the full split
size, drawing a toggled object once per range with nothing left to hide. Two opt-in config fields came
with it -- `sourceLayout` (Citlali's own sections are already the normal-map layout, so no register
shift or invented normal map) and `faceSwapOnlyFromDiffuseReg` -- and `GIMICharParserConfig::faceDownload`.
Bennett, Yelan and Klee mods are byte-identical across all of it. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "CITLALI IS COMPILED".

**CITLALIWHISPEROFSTARS -> CITLALI IS COMPILED (2026-09-22), AND THE THREE THINGS IT ADDED ARE
TEMPLATE OPTIONS RATHER THAN ANYTHING OF HERS.** The reverse of the Citlali rows, prototyped first
(`Tools/Misc/Prototypes/citlaliFromWhisperFix.py`, still the oracle -- `abCitlaliRev.py` proves the
compiled fix identical to it on all six of the maintainer's skin mods) and confirmed in game on
four. **`GIMIMergeFixerConfig::targetLayout`** carries a source normal map through to a target that
reads one under `ORFix`, where Yelan's and Bennett's read two under `NNFix`;
**`GIMIMergeFixerConfig::texRegsByName`** puts every carried binding on the register its resource
NAME says, because **a mod dumped from the game is written in the GAME's register order and `ORFix`
reads a different one** -- the skin's mods bind light map / normal map / diffuse at `ps-t0/1/2`,
which is what her own draw of `ib f117984b` binds in a frame dump, and handing that to `ORFix`
rotates every role (one mod's shoes, eyes and sleeping mask were wrong in game while every slot the
fix had DOWNLOADED was right). The rule itself lives in `data/IniFixData/TexRegLayout.h` so all
three templates can reach it, on top of `RegValChecks` -- whose header already records why the
pixels are deliberately not consulted. **And a FACE draw takes no fix library call at all**
(the maintainer, after testing: "NNFix/ORFix does not work well for face in GI"), so the merge
strips any a mod carried -- this one's face arrives through GIMI's newer API, and
`GIMIApiNormalizer` faithfully turns its `SetTextures` into the traditional call, which is right
everywhere except the one object the fix binds by hand.

**FIVE USER-REPORTED CITLALI BUGS ON ONE BRAID, AND EACH FIX EXPOSED THE NEXT (2026-10-04/05).**
Her two long front locks are four-link chains (`23 -> 24 -> 25 -> 26` and the mirror) hanging from
the temple to the chest, and three separate faults were stacked on them.
**(1) The chain was CUT ACROSS TWO COMPONENTS** -- top two links to the skin's Bangs, bottom two to
its Body -- so one braid was skinned in two index spaces by two unrelated bones. *"Clipped to the
arms and not free flowing"*: the bottom two links are most of the braid and rode a Body bone, and no
Body bone animates there. *"Dislocated from her hair"*: a `VGPushAway` added to clear the arm can
only move the half that lives in the component it is configured on, so the braid broke at the seam.
**ONE part belongs on ONE component's bones** -- the Neuvillette lesson, where his capes ripped along
a component seam. All four links now go to the skin's own front lock. The ROOT link (`23` / `29`) was moved onto the Bangs HEAD bone (`0`) on 2026-10-06, so the chain is `0 -> 5 -> 7`: see "A LOCK'S ROOT BELONGS TO THE HEAD".
**(2) Then it was DAMPED, and that was a fix of mine that made it worse.** `splitGroups` shared each
lower link's weight with the Bangs' head bone, on the argument that bone 7's lever is 3.8 cm while
the braid hangs 24 cm below it, so the skin's hair sim would move her tip "six times too far". The
arithmetic is right and the conclusion is wrong -- **a longer lock swinging further at the tip is
what hair does** -- and the user's next words were "stationary, solid with her head", which is
exactly what 65-80% of the weight on the head bone looks like. It carries the hair bones' full
weight now and swings.
**(3) What remained was a genuine clip, and a push is the right tool once the braid is whole**:
OUT and forward -- about 6.3 cm sideways and 6.4 forward, both sides --
over the LOWER TWO links of each braid only. **GOING SIDEWAYS WAS WORTH FAR MORE THAN GOING FORWARD, and the
reason generalises: a body is much SHALLOWER just outside the bust than in front of it.** On this
mod's own body at y 1.10-1.14 the front surface is at z 0.124-0.149 inside |x| 0.10 and z 0.015-0.026
outside it, so the first 3 cm of lateral travel carries the braid off the breast and buys ~10 cm of
clearance, where forward travel only ever buys its own length. An almost purely forward push (1.5 cm
sideways against 9.4) cleared the body by 0.4 cm at best, a margin the idle kept closing; the same
push angled out clears by 3.5-10 cm in every band. **When a part clips a torso, ask where the
SILHOUETTE ends before reaching for more distance** -- the clearance a displacement buys is a
property of the surface it crosses, not of its size. **That edge also makes these numbers a FLOOR
rather than a preference**: told the braids now sat too far out, sweeping both against the body per
VERTEX showed that coming back inside |x| 0.105 puts a braid in front of the bust again, where it
needs ~12 cm of forward travel to clear and reads as detached. Her left had room and came in 1.4 cm;
her right was already at its minimum. **Sweep the parameter against the mod's own body before the
next in-game round** -- it costs seconds and turns "a bit closer" into a number with a known margin.
Two more numbers matter and neither is the distance. **Which groups a `VGPushAway` names is what sets how far UP it reaches** --
it weighs each vertex by its share of them -- so naming all four links gave the fringe a share of
0.39 on average at y 1.36-1.40, which at 4 cm was 1.5-2.6 cm and unnoticed and at 6.5 cm was
2.5-4.6 cm and drew a report that her BANGS stood forward off her face. Naming only the lower two
moves nothing above y 1.356 at all and ramps from 0.5 cm at y 1.34 to the full 6.6 cm by y 1.10, so
the braid BENDS from where it leaves the head instead of the whole lock translating. And the
distance was measured at 1 cm steps against the mod shown on Citlali herself -- 2.5 cm and 4 cm each
still lost a braid in the shoulder -- and it is **PER SIDE**: 9.6 cm on her LEFT against 6.5 cm on
her right. It shipped symmetric twice first, on an argument built entirely from the files -- the
MOD's two braids are mirror-exact (mean z agreeing to 0.0000 in every height band below y 1.30, and
their share profiles agree band for band) and the skin's bones 7 and 8 are a mirror PAIR (centroids
-0.059 / +0.063 at the same y 1.279 and the same 1.241-1.379 span) -- so a per-side value "could
only be tuned to the one animation it was measured in". The user reported her left braid clipping
THREE times. **MIRROR-EXACT INPUTS DO NOT GIVE A MIRROR-EXACT PICTURE**: the difference lives in the
target's standing IDLE, which no file in the repo can see, and a symmetry argument assembled from
the buffers cannot outvote the frame. Compare the two sides WITHIN a picture rather than arguing
from disk -- and here the caveat cost nothing, because a skin the player does not own can only ever
be seen in the shop preview's idle, so that idle IS the test.
**That group list is the one the FIRST push used, and it was wrong then and right now.** On
2026-10-04 it drew "the braid is dislocated from her hair", because the chain was still cut across
two components and moving the lower links broke it at a hard seam. In ONE component on ONE chain the
same list is a smooth bend. **A field that was wrong under a broken row can be right once the row is
fixed; re-test it rather than ruling it out from memory.**
**(5) A PUSH ALSO REACHES UPWARDS, INTO WHAT THE PART GROWS OUT OF -- `VGPushAway::fade` IS NEW FOR
IT.** The last report on this braid was that it cut into her BANGS. A share tapers upwards, so a push
sized for the bottom of a lock still moves its top a centimetre or two, and up there the braid passes
her own fringe with **4 mm** to spare -- an 11 cm push closed that to **1.0 mm**. Neither `from` nor
`distance` can fix it (every candidate that still clears the body leaves 1.0-1.6 mm, including ones
with no lateral component at all): the problem is the push's REACH. `fade` is ``{full, none}``
heights, mirroring `positionOffsetFade` and defaulted off so no existing output moves; Citlali's
``{1.22f, 1.32f}`` restores the gap to the no-push baseline with the body clearance unchanged.
**A push has TWO ends to measure** -- what it clears at the bottom AND what its root is driven into
at the top. And **predict the parameters on the OUTPUT before building them**: a no-push control and
the shipped build share a vertex order, so subtracting recovers every vertex's share, and any
``(from, distance, fade)`` can then be replayed against the real geometry in milliseconds. The
prediction and the build agreed to the millimetre here.
**(4) AND A SPLIT THAT CUTS THROUGH A BLENDED REGION RIPS -- ONLY WHEN THE MODEL MOVES.** A later
report of a "slight dislocation/rip" at her temple, "only noticeable when she moves", was not the
push at all: on the mod's mesh the hairline blends from the scalp (source `91`) into the lock
(`21`/`22`/`23`), and a split must give each vertex to ONE component, where it can only reference
that component's bones -- so the blend becomes a hard switch. **104 vertices at y 1.355-1.453 exist
in both buffers at the same point**, on `Bangs 3/4/5/6/9` one side and `Body 7` (the skin's HEAD) the
other. Still, they coincide exactly; moving, the chain swings and the head does not, and the surface
opens. **`overlapRings` is the field written for it** and it already existed -- a band drawn by BOTH
components, ownership unchanged, so a gap narrower than it is covered by the other side's copy --
**and it is useless without `standIns`**, which is the half that is easy to miss: the band is the
NEIGHBOUR's triangles, so its vertices carry the neighbour's groups, an unowned weight is DROPPED,
and the band renormalises onto the lock chain. It then swings with the lock while the hair under it
stays with the head, which does not read as a hole but as **a patch that shades or slides against
its surroundings** ("that shadow line not aligning"). `standIns = {{91, 0}}` puts the scalp on the
component's own head bone and the band moves with what it covers; the check is the dominant bone by
height (y 1.38-1.42 went from `3:43, 4:31, 9:26` to `0:86`). Set the two together, always. The
fix that suggests itself, pinning the lock's root to the head bone, closes the gap by making the root
RIGID, which is the damping mistake above in another hat (habit 53: grep the config's fields first).
**Find it without the game** by indexing one component's vertices on a 1 mm grid and reporting every
coincident pair whose dominant bone differs -- and **clear a suspect parameter with a CONTROL BUILD**
rather than an argument: the push was the obvious suspect, and a `distance = 0` build diffed vertex
by vertex showed nothing above y 1.36 moves at all, against an artifact at y 1.45.
**AND ONE THING NO PUSH CAN FIX, recorded so the next report is not chased**: when she BENDS, both
braids pass through her chest. The skin has no hair bone below y 1.24, so the whole braid hangs off a
chain parented to the HEAD; bending rotates the torso forward about the hips while the braid stays
with the head, and the chest sweeps into it. No static displacement follows a pose, and the Bangs
component has no body bone to share weight with even if that were wanted. On Citlali the same motion
is absorbed by her own hair sim.
**What made this cost six reports is a measurement that was true and a conclusion that was not.**
The three Body bones tried for the lower half -- the torso `56`, the clavicle, the front dress chain
`70-73` -- really do render identically, because a bone's skinning matrix is the IDENTITY at the
character's own rest pose. "So the carrier does not matter" does NOT follow: the carrier decides
whether the part MOVES, which is the half a still frame cannot show. **Judge a carrier on an idle
SERIES, never on a pose-matched still.** Five methods that did work: **displace the geometry you
suspect a long way and reload** (if nothing moves, it was innocent); **iterate on the mod's own fixed
`*Remap*.buf` and press F10**, a ~20 second loop that tries any carrier, weighting or push without a
rebuild; **ask the user for the base shot** -- the same mod on its own character settled in one
picture what four rounds of argument could not; **FLAG an axis rather than deriving it** -- "model
+x is the viewer's right" came from a cross product, is WRONG for this preview, and sent one round of
pushing at the braid that was already fine, where shoving the `x > 0` vertices 30 cm sideways
answered it in two minutes; and **print the share profile by height before shipping a push**, which
is the table that would have caught the bangs before the user did. One trap that cost a round of its
own: **"the part vanished" was the camera** -- the braid is invisible from the front and from most of
a 360 sweep because the loose hair hangs over it. *Her feet sank into the ground in the
overworld*: **two skins of one character can stand on different GROUND PLANES** -- a mod renders at
the SOURCE's coordinates while the game plants the character by the TARGET's, and Citlali's sole sits
0.045 below the skin's, so every mod of the pair stood 4.5 cm low. It is DIRECTIONAL and the mirror
was there too, unreported: a skin mod carried back onto Citlali FLOATS by the same 4.5 cm. Both
directions are fixed. `positionOffset` already existed on both multi-component templates, documented in
terms of NeuvilletteMelusent's EYES, which is why two later sessions did not find it (habit 53) -- but a
UNIFORM lift is only half of it, and shipping that half broke the FACE. A mod that carries no face mesh
gets the GAME's, drawn at the TARGET's fixed height, so lifting every vertex put the feet right and left
the face 4.5 cm below the head. **A character and a skin of different HEIGHT cannot be matched by a rigid
translation at all**: the new `positionOffsetFade` takes the lift to nothing by the height of the face, so
the head stays where the game's face is and the difference is taken up through the body -- which is where
the two models actually differ (the skin's foot and knee groups sit 2-6 cm higher, its head group 1 cm
lower). Both bugs were proved from the shipped output before anything
was changed, and the acceptance check needs no game: the remapped `Position.buf` must bottom out at
the TARGET's sole. See [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "TWO SKINS OF
ONE CHARACTER MAY STAND ON DIFFERENT GROUND PLANES" (with the one-minute measurement, and the two
checks that make it a measurement rather than a guess) and
[Vertex Group Remaps](AI%20Agent%20Help/VGRemaps/CLAUDE.md)'s Citlali section.

**AND `RegDelimitedAddMode::PerBindingGeneration` IS THE RULE THE ENUM'S OWN DOCS HAVE DESCRIBED
SINCE 2026-09-14.** `PerPath` assumes an addition is invalidated only by its delimiter; the fix
libraries are also invalidated by a RE-BINDING, so a section that binds twice needs two calls and one
that binds once needs one. Three register maps say it: `invalidatorRegs` opens a generation,
`coveredRegs` is a generation **the mod already serves itself** (the author's own call, kept rather
than doubled), `delimiterRegs` consumes it. Empty invalidators make it exactly `PerPath`, which is
how its test proves it is not silently the old mode. See
[Ini Graph Editing](AI%20Agent%20Help/IniGraphEditing/CLAUDE.md), and **do not switch an existing
`PerPath` caller over** -- those placements are verified in game and the two modes agree only while
nothing rebinds.

**THE TEST COUNTS IN `core/tests` WERE THREE ROWS STALE BEFORE ANY OF THIS, AND FOUR SUITES FAILED
THE MOMENT THEY WERE COMPILED.** `BuilderData_test` asserted 63/132/51 against a real 64/135/53,
`ModTypeRemaps_test`'s oracle said 51 with 53 rows present, `VertexCounts_test` said 49 with 50 --
every one of them left by the Chisa pair, because **nothing builds `core/tests`**. A `std::printf`
of the sizes settled all of it in one run: **print the number before believing the arithmetic in the
message**, since each of those asserts carries a comment deriving its count from a history that had
drifted. (`TextureFile_Bc7Decode_test` "failing" is a runner artifact -- it takes a `.dds` argument
and exits 2 on usage.)

**THE CHARACTER LIST LIVES IN FOUR PLACES OUTSIDE THE LIBRARY, AND ON 2026-09-20 THREE OF THEM WERE
WRONG.** The mod-type table is in `api/README.md`, `apiMirror/README.md` and
`Docs/src/commandOpts.rst` (all three now with a **Game** column, `GI` / `WuWa`), the per-remap
table is `Docs/src/remapGrading.rst`, and the Python `ModTypes` enum is a fourth list of the same
thing. Generated from `GIBuilder`/`WWMIBuilder` and diffed, the tables turned out to carry a
misspelled character (`BarabaraSummertime` --- a name no `--types` argument could match) and a
missing alias, and the enum was **six characters behind** (Bennett, BennettAdventure, Yelan,
YelanTranquil, Sanhua, SanhuaExorcist), which is what the CLI's `--help` was printing. All four are
in step now, `--help` prints the docs link instead of a list that grows with every remap, and
`core/xml` --- which had not been regenerated since Bennett --- was brought back in step with the
pinned Doxygen. (That last one keeps the committed ARTIFACT current and **does not publish
anything**: `coreAPI.rst` lists framework classes by hand, and a built site has zero pages naming
`SanhuaExorcistFixer`, `CitlaliWhisperofStarsFixer` or `BennettAdventureFixer` --- measured
2026-09-25, and the guides that said otherwise are corrected.) **Generate these lists, never retype
them**: see [Documentation](AI%20Agent%20Help/Documentation/CLAUDE.md)'s "A CHARACTER IS FOUR DOC
TABLES" and [Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "Closing out a remap".

**SEVEN THINGS THE COMPILED WUWA FIX BOUND OVER THE MOD'S OWN ART, AND THE ORDER THEY WERE FOUND IN
MATTERS MORE THAN ANY OF THEM (2026-09-25).** The A/B against the prototype on ONE mod said clean.
The same A/B on a SECOND mod said four things: a role matched only against the CURRENT version's
hashes (eleven roles fell back to downloading the GAME's texture, so a painted outfit rendered
vanilla), a RabbitFX mod that binds no `ps-t` at all, a role the plan does not name never resolved
to the mod's own file, and **every texture edit written to disk and bound by no section** while the
summary said `editted 4 *.dds files and skipped 0`. Then the GAME said three more, one of which no
A/B could ever say: a mod-manager-packaged mod --- GUID `.assets` files, no `Position.buf` anywhere
--- rendered **nothing but its weapon**, because two mesh paths were still built as siblings of the
index file, so no blend was written and the `.ini` bound `vb4` to a file that was not there. Both
sides of the A/B read the same wrong path and produced the same nothing. What named it in two
minutes was checking every `filename =` in the fixed `.ini` against the disk: **one dangling
reference out of 105**, and that check is worth running on any mod that renders wrong. Plus: a mod's
texture toggle stopped working while its geometry kept switching (the gyaru hair drawn with the OG
hair's texture --- 10 of 18 of one character's mods have a toggled role, and a Sanhua mod has one
too), and an edit reached one variant of a role bound in several. See
[Creating Remaps](AI%20Agent%20Help/CreatingRemaps/CLAUDE.md)'s "WHAT THE COMPILED WUWA FIX BOUND
OVER THE MOD'S OWN ART" and "A MOD'S TEXTURE TOGGLE STOPPED WORKING".

**AND THEY WENT BEHIND AGAIN WITHIN TWO DAYS, SO IT IS A DIAGNOSTIC NOW (2026-09-22).**
`Tools/Misc/Diagnostics/checkModTypeTables.py` asks the builders and diffs all four; run against the
tree that had just compiled two remaps it found **all four missing BOTH the Citlali and the Chisa
pairs** -- four characters, neither noticed by reading and neither caught by any suite. A remap is
not closed until it prints `ALL FOUR AGREE WITH THE LIBRARY`. Two traps in adding the rows:
`commandOpts.rst` holds THREE list-tables whose rows look identical, so an insertion that scans the
whole file puts the character in the DOWNLOAD-MODE table (scope by the mod-type header first), and a
row's Description is the character's short description -- the bold line of its entry in the `ModTypes`
enum's docstring (`**Amber Chinese mods**`), copied verbatim -- not the classifier's regex or hash
(the maintainer's choice, 2026-10-01).

**Seven repo-mechanics traps that have each cost a full edit-diagnose-repair cycle, none of them
visible from the code:** (1) nearly every tracked text file is **CRLF** (`core.autocrlf=true`), so an
exact-string patch script must normalise to LF before matching and write CRLF back, or every anchor
reports "found 0". **Two corollaries that each cost a cycle on 2026-09-20.** *Assert the anchor
count*: `str.replace` silently does nothing when it matches nothing, so a script that ends
`print("patched")` will tell you it worked having changed not one character --- `assert
t.count(old) == 1` before every replacement, and print which anchor failed. And *the read is half
the line-ending bug*: `open(p, encoding="utf-8").read()` uses universal newlines and hands back LF
regardless, so reading that way and writing with `newline=""` **converts the whole file to LF**
without touching a single line you meant to change. Read binary (or with `newline=""`), normalise
explicitly, write back explicitly -- then re-check `file` or `git diff --shortstat` against
`--ignore-cr-at-eol`; (2) the Bash tool's heredocs eat backslashes (`\ref` arrives as a carriage
return + `ef`), so write patch scripts with the Write tool and run them by path -- **and "eat" is
too kind: it TRANSLATES, so the damage can be a byte that prints as nothing.** A Python
`re.sub` replacement written `r"\1facts."` in a heredoc arrived as `r"<0x01>facts."`: the group
reference had become the control character, `grep` showed the line looking *correct*, and the
substitution would have deleted the indentation of every line it touched. Confirmed with
`cat -A` (`^A`), and fixed by rewriting the byte. **If a heredoc-written script behaves oddly around a
backslash, `cat -A` the line before re-reading it** -- an escape that survived and one that became a
control byte look identical in every ordinary view -- **and `sed -i`
mangles the same things in two more ways**: it rewrites a CRLF file as **LF** (silent whole-file
line-ending churn in your diff) and it eats the doubled backslash in this codebase's RST plurals
(`:cpp:enum:`X`\\s` arrives as `X`s`, which is broken RST). **The same eating happens to a `py -3 -c` one-liner run
from the Bash tool** --- `.replace('/', '\\')` arrives as `.replace('/', '\')` and Python reports an
unterminated string literal, which reads like your own quoting and is the tool's; a one-liner that
needs a backslash goes in a script file too (or writes it as `chr(92)`). Prefer a Python patch script for any
file with CRLF or doc comments; if you do use `sed -i`, normalise the file back to CRLF afterwards
and check with `git diff --stat` against `git diff --stat --ignore-cr-at-eol` (the two must agree).
**And a swallowed `\r` keeps costing after it is committed**: git's CRLF normalisation refuses to
touch a file containing a LONE carriage return, so that file's working copy is compared raw and
**every diff of it is a whole-file rewrite** -- 419 changed lines where 14 were real, which reads
exactly like the line-ending churn of trap (1) and is not. If `--ignore-cr-at-eol` shrinks a file's
diff to almost nothing, grep it for a carriage return that is not followed by a newline: `TexEdit.h`
carried one inside `\ref resSubType` (a broken Doxygen reference) from an older heredoc until
2026-09-11; (3) the dev Python and the VS install root have both MOVED since much of this
documentation was written, and that pair has now flipped **five** times -- as of 2026-09-20 `py -3`
is **3.13** (the built module is `core.cp313-win_amd64.pyd`) and `vcvarsall.bat` lives under
`Program Files (x86)\Microsoft Visual Studio\18\BuildTools`, with no
`Program Files\Microsoft Visual Studio` existing at all -- the exact reverse of what this line said
on 2026-09-09, which was itself the reverse of the day before. A script carrying the older reading
fails with **`COMPILE_EXIT=9009`** (`cl` is not on the PATH because `vcvarsall.bat` was never
found), which names nothing. **Read the version off
`cbuild/CMakeCache.txt` and locate `vcvarsall.bat` with a `find` rather than trusting any number or
path written down anywhere, this line included**. **And the pair is per-MACHINE, not merely
per-date (2026-09-20): on the 6-core laptop, measured the same day as the reading above, `py -3` is
3.9.3 (module `core.cp39-win_amd64.pyd`) and the only `vcvarsall.bat` is Community under
`Program Files` -- the exact reverse of this sentence, on the other computer.** See
**Building**'s prerequisites;
(4) a `.bat` launched from the Bash tool as `cmd //c C:\Users\...\build.bat` has its backslashes
stripped, never runs, and still exits 0 -- so the "build" silently leaves the *previous* `.pyd` in
place for your tests. Launch build/test batch files from the **PowerShell** tool with
`cmd /c "<full path>"` instead, and verify by the `.pyd`'s mtime (see **Building**); (5) checking
out a release ref from before 2026-09-18 **deletes `api/src/cpp` out from under you** (the release
branch, `nhok0169` then and `master` now, predated the C++ core until `development` was merged into it
that day) and strands `development`'s submodules under `api/extern/` as part of ~11k untracked files,
so move your working directory to the repo root before switching and **never `git add -A` there** --
see **Overview**'s operating norms, which also say why released packages NEED a branch named
`nhok0169` (GitHub's rename redirect does not cover `raw/` downloads, so they 404 without one); (6) **every repo path contains both spaces and parentheses**
(`Anime Game Remap (for all users)`), so an unquoted shell variable holding a path silently
shatters into pieces -- `for f in $(git diff --name-only ...); do git checkout -- $f; done` reports
`error: pathspec 'Anime' did not match any file(s)` and **changes nothing while looking like it
ran**. Quote every expansion (`"$f"`), or do path-list work in a Python script with a real argument
list (`subprocess.run(["git", "checkout", "--", *paths])`) instead of the shell;
(7) **`open(f, "wb").write(open(f, "rb").read().replace(...))` DELETES THE FILE.** Python evaluates
the call's owner before its arguments, so the `"wb"` open truncates `f` to zero bytes and the read
that was supposed to supply the new contents then returns `b""`. It exits 0 and prints whatever you
told it to print. Three headers were emptied this way in one line on 2026-09-11 --- in a *cleanup*
script, normalising line endings, run after the real work was finished and verified. **Read into a
variable first, then open for writing**, and note that an emptied file is not obviously wrong in
`git status` (it reports "modified") or in `git diff --stat` (it reports deletions, which a big
refactor also does): what gives it away is a file whose stat line has **insertions of zero**.
Recovery, if it happens: the working tree is the only copy, so restore the file from the last commit
that had it and replay the session's edits --- every patch script's exact text is in the session
transcript under `~/.claude/projects/<slug>/<session>.jsonl`, and a full build is what proves the
reconstruction complete.

**BUILD TIMES ARE A PROPERTY OF THE MACHINE, AND THE MAINTAINER HAS TWO VERY DIFFERENT ONES
(2026-09-17).** The figures in the next paragraph are from a 24-thread, 31 GB Xeon. On the
maintainer's other computer -- a 6-core, 16 GB laptop whose repo lives on an **external USB disk**,
often with the game open holding ~7 GB -- the same "tuned" build took 10-30 minutes and agents kept
trying to fix it in code. What was actually wrong, in order of size: the build tree was on the USB
disk (a one-file rebuild 171s there, 20s on the internal SSD), then RAM, then compile work. On
that laptop `cbuild` is now a junction to the SSD, and **`Tools/APIBuilder --buildLocation` (or
`AGREMAP_BUILD_LOCATION`) is how any other checkout or worktree gets the same**. Three code-side
changes landed with it and are now conventions: `bindings.cpp` **declares** each `initCppXxx`
instead of including its header; MSVC builds with `/Zc:inline`; and core class templates used at
`<std::string, std::string>` are **explicitly instantiated** (`extern template` in the header, an
`XxxInstantiation.cpp` beside the source -- follow it for a new template). Measured on the laptop,
none of these helped: fewer `ninja -j` jobs (even with the game open), `/O1`, or sccache as the
default. **Before optimising a build, say which machine you are on and where `cbuild` physically
is** (`Get-Item <repo>\cbuild | Select LinkType,Target`). Building's "Build speed on a small
machine" and the sections after it have the numbers.

**On the Xeon, the build is no longer the ten-minute wall this file's older advice was written
around (2026-09-08).** A one-line change to a
`core/src/*.cpp` rebuilds in about **8 seconds**, a change to a widely-included `core/include`
header in about **2 minutes**, and a tree that has to build every object from scratch comes back
from the compiler cache in about **30 seconds**. Getting there was a measured exercise, and the
result is five CMake options documented in [Building](AI%20Agent%20Help/Building/CLAUDE.md)'s
**"Build speed"** section: `AGREMAP_ENABLE_LTO` (off for `python_dev`, on for wheels --- pybind11's
default `/GL`+`-LTCG` was the entire 57s floor for *any* change), `AGREMAP_PCH` / `AGREMAP_PCH_LIB`,
`AGREMAP_SCCACHE`, and `AGREMAP_UNITY_BUILD`. Four things to know before you touch any of it:
**(1)** `AGREMAP_SCCACHE` and the two PCH options are **mutually exclusive** --- sccache refuses to
cache a compilation that uses a precompiled header and says so only in `sccache --show-stats`, so
running both is the worst configuration available; turning sccache on disables them for you.
**(2)** the committed default is sccache **off** (so a machine without sccache, and the
Linux/wheel paths, still work). This line used to say this machine's `cbuild` had it **on**;
**as of 2026-09-12 it does not** --- `AGREMAP_SCCACHE:BOOL=OFF` with `AGREMAP_PCH:BOOL=ON`, which
is the other side of the mutual exclusion in (1). Read the four options out of
`cbuild/CMakeCache.txt` rather than trusting any of this, including this sentence; the
configuration drifts and the performance advice is worthless against the wrong one. **(3)** `AGREMAP_UNITY_BUILD` is wired up,
measured, and deliberately **off**: on 24 threads it tripled the cost of the common single-file
edit. Don't "fix" it by turning it on. **(4)** any source given per-file `COMPILE_OPTIONS` (today
just `VGRemapData.cpp`, at `/Od`) **must** also carry `SKIP_PRECOMPILE_HEADERS` and
`SKIP_UNITY_BUILD_INCLUSION` --- the flags silently stop applying otherwise, and that one file went
from 14s to 144s the first time this was missed. If a build feels slow, check what `cbuild` was
configured with before optimising anything.

**MOD FIXING ITSELF WAS FIRST RUN ON LINUX ON 2026-09-11, and that is a different claim from the
port building.** The same mod fixed on Windows and under WSL now produces **148 of 148 files
byte-identical** -- `.ini` files, textures, blends, downloads, backups. Getting there needed two
fixes, and the first alone looked like success: a `.ini` says `filename = .\Sub\file.buf`, which
on POSIX is one nonexistent filename rather than a path, so every mod pointing into a subfolder
failed; fixing the READ then had Linux WRITE `./Sub/...` back into a file a Windows game reads.
See **Architecture**'s "A path INSIDE a `.ini` is a Windows path, on every OS", and
**Overview**'s habit 28 for why the acceptance test is a byte comparison against Windows rather
than a clean run.

**And the setup notes were written from ONE Linux box.** A second environment (Ubuntu 22.04)
found six things they do not cover -- the GCC floor is 13 and it is *Z3* that sets it, `pybind11`
is missing from `Tools/APIBuilder/requirements.txt`, `wsl -u root` makes the "needs root" step
unattended, a changed compiler needs a fresh build tree, a Linux build silently modifies three
TRACKED `.so` binaries, and numpy's ABI is not its Python version. All six are at the top of
[Setup](AI%20Agent%20Help/Setup/CLAUDE.md)'s Linux section.

**This repo is cross-platform as of 2026-08-31, and that is newer than most of the documentation
around it.** The API has been built, imported and tested on Linux (WSL2 / Ubuntu 24.04 and 22.04,
GCC 13) as well as Windows. The C++ core and Cython layer turned out to be fully portable — every bug that
port surfaced was in CMake glue, vendored third-party code, or `APIBuilder`, and several were
`if(WIN32)` blocks with no `else()` that fail only on the other OS, sometimes only at runtime. If
your task touches the build system at all, read **Setup**'s Linux section and **Overview**'s
operating norms first: they cover which tool versions are pinned to committed artifacts
(`core.pyi` ↔ pybind11 3.0.4, `core/xml` ↔ Doxygen 1.17.0), the two `APIBuilder` functions that
delete things *before* checking their preconditions, and why a checkout shared between the two
OSes needs `-i` on both sides.

**Not every port has a Python test to read, though — and increasingly it won't.** Work landing in
`AGRemapCore` with no pybind11 binding is unreachable from `Testing/Unit Tester`, so a green Python
suite proves *no regression*, not *new code covered*. **Testing**'s "C++-only work is invisible to
the Python suite" section covers what to write instead, and **Building**'s standalone-test sections
cover how to compile it — including the static-lib link line you'll need the moment a test touches
`IniFile::parse`/`fix`.

**AND IF YOU BUILD THEM FROM A LIST YOU TYPED, THE LIST IS THE COVERAGE (2026-09-12).** A
hand-maintained runner covering the suites a session happened to care about ran **24 of 46**
test files for a whole day. In the gap: four assertions in `IniNamingTools_test`, broken that
morning by this session's own `.ini`-paths-are-Windows-paths commit, and three Z3 suites that
had never compiled under it at all because they include a private header from `core/src` that
the compile line did not have on its include path. **Glob `core/tests/*_test.cpp` instead of
listing them**, and put `/I <core>/src` on the line -- with both, 45 of 46 build and pass. See
[Testing](AI%20Agent%20Help/Testing/CLAUDE.md).

**The flip side of that, and the single easiest way to leave a mess behind: `core/tests/*.cpp` are
built by nothing.** Change a core class's shape — make it a template, add a parameter to a `virtual`,
rename a method — and every test file mentioning it stops compiling, with no build, no CI and no
Python test failing to tell you. One sat broken for several sessions this way. Before you call a
`core/` interface change done, `grep -rl <the changed name> core/tests/` and rebuild every hit; see
**Testing**'s note for the full story.
