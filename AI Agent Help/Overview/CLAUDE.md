# Overview

What this project is, how the repo is laid out, and the operating norms that don't fit neatly
under Building/Testing/Documentation/Architecture. Read this one first if you're new to the repo;
it's the map the other [AI Agent Help](../README.md) files assume you have.

## DESIGN BEFORE CODE: THE QUESTIONS THE WWMI REFACTOR HAD TO BE TAUGHT ONE AT A TIME (2026-11-13)

The WWMI fixer refactor (`add-miyabi`, late October to 2026-11-13) took about two weeks. Most of that time was NOT
the problem's difficulty: it was design mistakes the maintainer had to catch and correct one by one, each costing a
build, a doc splice and a sweep to add and again to remove. The full check is about 80 minutes. Every question below
was taught at least once and usually twice. **Answer all of them in the proposal, BEFORE the first line of code**,
and show the answers. When you cannot answer one, you do not understand the task yet: read more code, not less.

1. **Which LAYER is this?** An *edit* (it changes the `.ini` graph), a *buffer / texture capability* (math on a
   `BlendFile`, `TextureFile`, `DrawUVCoverage`, ...), *parser data* (`GraphCollect` rows, `IniParseData`
   variables), *game data* (a versioned asset table), or *a pair's choice* (a config field). Most wrong designs
   put something in the wrong one of these, usually a game rule in a library class or buffer math in an "edit".
2. **Does the API already do it?** Grep `core.pyi` and `core/include` for the primitive (habit 53), and read what
   you find. Four classes (`IniScan`, `ModBranches`, `TextureOverrides`, the Python `DownloadData`) were each built
   beside an existing class, bound, and then retired. If something does the core of it, extend that.
3. **If it is a new edit: what does it do to the GRAPH that no composition of existing edits can?** If the honest
   answer is "nothing", it is not an edit. `DrawTexelSplit`, `SkeletonNumberingRead` and `ParseDataStep` each read
   rows and then did buffer math. Each cost a build and a sweep to add and to remove.
4. **Is it general, or a game rule behind a library name?** A class named after a game or a template whose body is
   generic moves to a generic class (`BlendFile::byteElements`, `VGRemap::compact`, `Hashes::age`). A game's policy
   (which component, which flag) stays in that game's config or tables. Ask "would a Python user understand the
   difference between `WWMISections.X` and `GISections.X`?" If not, it is a black box.
5. **ONE decision, ONE source.** When a fact is decided in two places, a user's tweak of one silently fails to steer
   the other. The compiled `slotRemap` step and `config.plan[c].slot` disagreed until `plan` became the only
   source. Test it the user's way: change the value in ONE place and read the fixed `.ini` (not the log).
6. **Is the fix VISIBLE?** A user tweaks a fix by reading its list of edits. No second list of proxy steps, no stage
   built lazily at run time, no "switch" field that branches inside the template: a switch is a step that is
   present or absent. If a tweak means reading the internals, the design failed (the maintainer's test: "component 0
   onto slot 3, her body all blue").
7. **Is any game data hard-coded?** Versions come from the RUN. Hashes, shaders, registers, colours, counts come from
   the versioned asset tables. A value with no table gets a table, and you propose it to the maintainer first.
   A literal `3.7`, a shader hash or `cs-t0` in a list or config is the bug the maintainer will find.
8. **Both languages.** A C++ capability is bound in the same change, and a capability that exists only in a Python
   override is a C++ gap. One class per job, bound once.
9. **Is this progress, or relocation?** Moving a loop into a data module or a helper, still doing the same thing, is
   not progress. A slice is judged by how much fixer LOGIC becomes configured edits plus data.
10. **Does anything READ it?** Before binding, documenting or keeping a field, grep for a reader. `typeRoles` was
    bound in one round and found read by nothing in the next.
11. **Can you MEASURE it instead of arguing?** Take a step out with `withList`, or edit a config in Python, fix
    copies, and compare md5s. That takes about 30 minutes and settles what a day of design debate does not. On
    2026-11-09 it showed that 4 of 19 suspect features changed nothing.

**When the maintainer asks "why does X exist" or "what does X do that Y cannot", answer the question literally.** In
this refactor the honest answer was "nothing" more often than not, and the right move was to remove X, not to
defend it. And when they state a rule once ("use the API first", "a fixer is a list of edits"), it applies to
every later design in the session. Check each new proposal against every rule they have stated so far. Do not wait
to be reminded.

**Testing is the expensive part, so plan it with the design:**

- **Batch, then check once.** Build several slices, keep each slice's build so a difference can be bisected, and run
  the full check once.
- **Run only the stages a change can affect.** Sweeps when C++ changed. The Python-mirror A/B when the mirror or
  the C++ it mirrors changed. Data-only rows need the Unit
  Tester (`test_GameDataTables.py` pins the tables), a sample A/B and a targeted epoch, not the 80-minute check.
- **Run the sweeps and the A/B in parallel.** They share nothing.
- **Run the mirror A/B with EVERY batch that touches mirrored C++.** It drifted three ways at once when it was
  skipped for a few batches.
- **A refactor branch compares against a `master` build, not against itself.** Its own sweeps say SAME while it
  lacks everything `master` gained.

## A REFACTOR: GET THE END SHAPE APPROVED ON ONE LITERAL EXAMPLE FIRST (the GI refactor, 2026-11-13 to 2026-12-14)

The GI fixer refactor took about a month. The maintainer approved the shape it ended in
([`Design/RemapFixerShape.md`](../Design/RemapFixerShape.md)) on 2026-12-04, three weeks in. Most of the weeks before
that went into slices that were built, swept and then rejected for not being that shape: step functions hiding several
rules (`GIMIParseSteps`), rule helpers and local aliases in the lists, convenience classes over tables, lists that copied
the compiled fix's special cases. Once the shape was written down, the remaining eight skins, five classic lists, Raiden,
six review epochs and the in-game epoch took about ten days. What would have cut it, for any refactor or new subsystem:

1. **Write ONE literal end-to-end example of the target shape for the HARDEST case, and get it approved, before slicing
   anything.** Here that was `yelanList.py` (a multi-component skin merged onto one mesh) plus `keqingList.py` (a merge into
   copy `.ini` files). Name the maintainer's words for the goal in the design doc ("around 190 lines", "4.x style, mistakes
   found within seconds"). Every slice is then judged against the example, not argued.
2. **The approved example is the spec, and the compiled code follows it.** Do not port a compiled special case into the
   example because the A/B needs it. Make the compiled code simpler and have the example mirror it. The merge list turned out
   to be the classic Keqing merge plus one `ResGroupCollect`. Copying the compiled fixer's per-skin branches had hidden that.
3. **Before proposing an API addition, try the existing API in a scratch copy of the example and MEASURE it.** Of the last
   two "still open" items (2026-12-14), one needed no API at all: `GraphGroupRemap`'s every-group flag already existed, built
   for WWMI. The other needed one option (`ResRegCollect.resourcesPerGroup`), and the measurement showed exactly what the
   existing `everyGroup` did wrong for GI.
4. **An A/B is evidence only if the run FIXED something.** Read the harness's `ini fixed N/M` before its `IDENTICAL`, and pick
   the corpus by the SOURCE's hashes rather than folder names. One Yelan A/B said "18 of 18 identical" over the target's own
   mods, where both sides fixed nothing.
5. **Keep the build you are changing FROM.** Copy `core*.pyd` aside before a rebuild, so the sweep can compare before and
   after. Without it, the fallback is weaker but cheap: the example at `HEAD` against the example now, both on the new
   build (`git show HEAD:<list> > <scratch>`), plus examples == compiled.
6. **Prove a new test discriminates without a rebuild.** Subclass the bound class in a scratch script so the new option is
   forced off, and run only the new tests: they must FAIL. (Import the class through the test module's own `FRB`; a second
   `import FixRaidenBoss2` registers the pybind types twice and dies.)
7. **Review epochs are cheap only when scoped.** Hand each reviewer what changed since the last epoch and the design doc's
   "NOT taken" list, so declined items are not raised again. The maintainer expected epoch 4 to find little and epoch 5 to
   be clean. Epoch 6 was.
8. **Judge an in-game epoch against `master`, regressions only, and keep the synthetic shapes in it.** The one regression
   the GI in-game epoch found was in a SYNTHETIC folder (`NeuvilletteMelusentSynthMerged`: a merged master whose variant 1
   has no coat). It drew no coat, then a yellow coat, and no real mod on the machine had that shape. Its fix
   (`FillMissingElse`, `IniFile::variableBounds`) was checked by fixing every corpus folder with the old build and the new
   one: only that folder changed. Read every folder such a diff lists before calling it intended.

## USE THE API FIRST, EVERYWHERE -- AND ADD TO IT ONLY WHAT IT TRULY LACKS (the maintainer, 2026-11-01)

The maintainer's most repeated rule, now written for the library and not only for prototypes: before writing a
helper or a class -- in a fixer, a parser, a binding, core code or a tool -- search the whole API (`core.pyi`,
`core/include`) for what you need. Use it when it is there. When nothing in the API satisfies the problem, add a
GENERAL capability to the API (core, binding, tests, docs) and use that. Never build a second version beside the
first.

What breaking it cost, measured on 2026-11-01: a proposal to bind four "unbound helpers" turned out to be four
duplicates -- `IniScan` of `IniFile`, `ModBranches` of `GraphCollect` rows plus `IniSectionGraph`, `TextureOverrides`
of rows plus `IniParseData`, and the pure-Python `DownloadData` of the C++ one -- each being retired instead
(`ModBranches` and `TextureOverrides` last, on 2026-11-02, by giving each of their jobs to the class that owns it --
see the root CLAUDE.md).
Before
proposing anything, audit every item yourself: what bound class already does it, who calls it, whether it is sugar,
and whether a game rule hides behind a library name. The section below is how to do that audit.

## AUDITING FOR "DOES THIS REPEAT THE LIBRARY" IS A READ, NOT A GREP (2026-09-30)

`WWMIFixer.cpp` was audited three times in one session and declared clean twice, and the maintainer
found more each time. The findings were real; the METHOD was the problem, and it failed the same way
each time:

1. grep for `std::filesystem`, `ofstream`, `reinterpret_cast` -> fix the hits -> "the file no longer
   reaches past the library". It still had five buffer reads written as per-line filters.
2. `dupBlocks.py` for repeated runs of identical lines -> fix them -> "0 repeated runs". A THIRD copy
   of the blend-layout derivation survived, because it carried different error messages and
   exact-line matching cannot see a near-duplicate.
3. count library types per function -> "dense library use everywhere". Density says nothing: a
   function can call `BufFile` on every line and still re-implement `BufFile::decodeAll`.

**A pattern search finds the mechanisms you thought of.** "This code re-implements a library concept"
has no textual signature at all -- it is a statement about meaning.

### What works instead

- **Enumerate, then walk.** `Tools/Misc/Diagnostics/fnInventory.py <file>` lists every function with
  its line span, brace-depth based. Read the list; read every function over some size. An audit that
  samples will miss whatever it did not sample, and will then report the file clean.
- **Read the library's surface FIRST, in full.** Dump the public methods of every type the file
  touches -- `BufFile`, `BlendFile`, `IbFile`, `VGComponentSplit`, `FileService`, `StringTools`. The
  decisive find of this pass was `BufFile::decodeAll`, whose own doc comment describes the exact job
  five hand-written filters were doing.
- **Count the idiom against the rest of the codebase.** Seven `fix(std::nullopt, {filter})` calls in
  this file and **zero** in the other ~300 source files settled whose idiom it was in one command.
  A construct that appears nowhere else is either a genuine special case or a reinvention, and the
  ratio tells you which to assume.
- **Ask what a function MEANS, then search the library for that sentence.** "Read a buffer's contents
  into per-vertex arrays" -> `decodeAll`. "The folder this path sits in" -> `parentOf`. "The size of a
  file" -> `fileSize`. The name of the concept is the search term, not the mechanism.

### And check the library's version fits before reaching for it

`VGComponentSplit::readBlend` is the library's own blend reader and looks like the obvious answer
here. It is fixed at FOUR influences (`std::array<double, 4>`, `if (column.valueInd >= 4) continue`)
and a Chisa mod carries eight, so using it would have silently dropped half of every vertex's
weights. The generalisation went into the caller as `bufRows(file, elementKey, width)` rather than
into `VGComponentSplit`, because widening that one changes the GI split path and this session's
corpus is WuWa. **A library function that does not fit is a finding, not a reason to hand-roll
silently** -- say which, and why.

## A DEFAULT PATH IS AN ASSUMPTION ABOUT SOMEONE ELSE'S FOLDERS (2026-09-30)

The maintainer's standing rule is that a fix may not assume a mod's folder structure -- a texture can
be anywhere, including outside the mod or on another drive. `WWMIFixer` broke it in three places, all
of them *derived-with-a-fallback* rather than plainly hardcoded, which is why they survived review:

| where | what it assumed | what it cost |
| --- | --- | --- |
| write | `DefaultMeshFolder` / `DefaultTextureFolder` when derivation found nothing | a `Meshes/` built inside a flat mod, holding only the fix's own output |
| write | the folder tally could not count the mod ROOT | 50 files in the root lost to 41 in a UI-art folder; every texture the fix made went in with the UI art |
| read | `positionFile_` initialised to `"Meshes/Position.buf"` | a mod declaring no such resource was read at a path the fix invented |

**The read one is the one to remember, because its failure mode is a clean run.** With the
`[ResourcePositionBuffer]` section deleted from a mod, the old build reported

```
- Out of the 1 *.ini files ... fixed 1 *.ini files and skipped 0
- Out of the 1 Blend.buf files ... fixed 1 Blend.buf files and skipped 0
- ... created 4 *.dds files ... editted 5 *.dds files ... downloaded 2 files
```

-- complete success, having used a file the mod no longer pointed at. It got away with it only
because that mod follows the convention; the mod-manager-packaged one in the same corpus (GUID names,
`.assets` buffers, no `Meshes/` at all) would have got a path that does not exist. The fix now says
*"its .ini declares no [ResourcePositionBuffer]"* and refuses.

Three things this generalises to:

- **A fallback default is a guess, and a guess about someone else's filesystem is the worst kind** --
  it is right exactly when it did not matter, and silent when it did.
- **The mod root is a folder.** Any tally over "which folder does this mod use" that keys on a path
  separator cannot see it, so the most popular location can never win. Count the empty string.
- **Ask what happens when the derivation finds NOTHING**, and prefer a location that is certainly
  inside the mod and certainly exists -- beside the `.ini` -- over a name that sounds right.

`Tools/Misc/Diagnostics/folderProbe.py <mod>` is the check: every directory the fix created that the
mod did not have, and every `filename =` in the output that does not resolve.

## A GUARD WHOSE OWN FILTER MAKES ITS CONDITION UNSATISFIABLE (2026-09-30)

`WWMIFixer`'s blend-remap writer collected the vertex group row's distinct target bones and then
refused a row too big for a 512-entry WWMI blend remap:

```cpp
if (dstBone >= 0 && (std::size_t)dstBone < WWMIBlendRemapSize) { used.insert(dstBone); }
...
if (used.size() > WWMIBlendRemapSize) { return bail(resource, "...more than the 512 a remap holds"); }
```

`used` can only ever hold values in `[0, 512)`, so `used.size() > 512` **cannot be true**. The
refusal was dead code -- and the filter that made it dead is the harm it was written to prevent: a
target bone at or past 512 is *dropped*, so it gets no `reverse[]` entry, so every vertex weighted to
it reads local 0. The comment directly above the dead `bail` describes that outcome precisely, as the
thing it exists to stop: *"a limb pinned to the root and nothing in the output to say so"*.

This is the "a counter that can only ever be zero" family in conditional form, and it is harder to see: a
count has a printed value you can stare at, while a branch that never runs looks exactly like a
branch guarding something that never happens. Two questions separate them:

- **Can the expression be true, given what built its operands?** Here the loop and the `if` are eight
  lines apart and the loop's own bound is the answer.
- **Is the condition about the same thing as the comment?** The comment is about *values a remap
  cannot name*; the code asks about a *count*. Where those differ, the code is usually the mistake --
  a count is the easy thing to write and the values are the question.

Fixed by asking about the values. It fires for no pair registered today, so the corpus came out
byte-identical over 3200 files, which is the whole point: **a guard becoming live must not move any
output.**

**Then prove it can fire -- and the first two attempts did not, each for its own reason.**

*Shrinking `WWMIBlendRemapSize` to 64* moved a second guard: an earlier gate reads the same constant
(`if (targetPast256_ && blendRemapBones_ > WWMIBlendRemapSize)`), fires first, clears
`targetPast256_` and routes the fix to the 8-bit lift -- so `writeBlendRemap` is never called and the
guard under test is never reached. The run printed `fixed 1 Blend.buf files and skipped 0`, which
reads exactly like "still dead". **A mutant that moves more than the thing under test is not a test
of that thing**; shrink the one expression, not the constant it shares.

*Probing a Chisa mod* was the wrong direction. The blend remap exists because the TARGET's ids pass
what a byte can name -- Chisa reaches 418, ChisaParfait stops at 250 -- so it is
`ChisaParfait -> Chisa` that takes the path, and a Chisa mod never enters the function at all.

With the classification shrunk to 64 and a **ChisaParfait** mod:

```
cannot fix Blend.buf: the vertex group row maps to target bone 77, which a WWMI blend remap of
512 entries cannot name (138 such bone(s))
- Out of the 1 Blend.buf files ... fixed 0 Blend.buf files and skipped 1 Blend.buf files
```

and on the real build, silent, `fixed 1 ... skipped 0`. `Tools/Misc/Diagnostics/boneGuardMutant.py`
carries both the mutant and the account of the first attempt.

That contrast -- **skipped 1** rather than **fixed 1** -- is the same accounting the `return false`
section above is about: without the throw, a file the fix refused to write is counted as neither.

The two guards are not redundant, which is the reason to keep both: the earlier one asks how MANY
distinct targets a row has, this one whether any SINGLE one is too high. A row with 300 targets, one
of them bone 600, passes the first and must fail the second.

## REPEATED CODE IS INVISIBLE TO READING, BECAUSE THE COPIES ARE FAR APART (2026-09-30)

An audit of `WWMIFixer.cpp` for "does this reinvent what the library already has" found five runs of
5+ lines that appear **twice in the file**, and not one had been noticed by reading it end to end
several times in one session. They sit 140 to 400 lines apart.

The instrument is `Tools/Misc/Diagnostics/dupBlocks.py <file> [min lines]`: the longest runs of
identical significant lines that occur more than once, ignoring indentation, comments, and lines that
are only braces (a run of `}` matches everywhere and says nothing). What it found:

| lines | what |
| --- | --- |
| ~20 | two `BufFile::Filter` lambdas whose whole traversal was shared, differing in four |
| 11 | the blend stride derivation, in two functions -- plus a third copy that *guesses* 4 |
| 7 | "is this file already registered", over two different resource lists |
| 7 | one fallback download's fields, in the two registration loops |
| 6 | a `{pass -> bindings}` map's keys |

Two things worth carrying:

- **A duplicate is often a missing parameter.** The two filters were one walk over a blend line's
  weighted influences with a different per-influence action, which is `std::function` -- the same
  shape as `BufFloat16::Rounding` being the difference between two half codecs (see Buf Files).
- **Run it before claiming a file is clean.** Grepping for library primitives found the rest of that
  audit (three file-local spellings of `BLENDINDICES`, six hand-rolled `BufValue` decodes, five bare
  `.ini` keys of which two are already `IniKeywords` constants, one hand-rolled `FileService::stem`);
  the *duplication* needed a tool.

## A REGEX THAT MATCHED NOTHING READS EXACTLY LIKE A FINDING (2026-09-30)

Asked whether the fix's download table could reach every role, a script reported:

```
fallbackTextures  22 role(s)   reachable from the plan   0
in the table, NOT reachable: accessoryDiffuse, accessoryNormal, bodySheen, faceDiffuse, ... (all 22)
```

Which is a dramatic finding, and was a regex matching nothing: the bindings are brace-initialised
`{"ps-t0", "frontHairMask"}` and the pattern wanted `Binding\{`. Corrected, 20 of the 22 are reachable
and the answer is two rows, not twenty-two. **A measurement of "how many X are missing" has the same
shape as "my matcher is broken", and the broken one is always the more alarming number** -- so assert
that the *denominator* was found, not just that the numerator is interesting. One line:

```python
assert found or not chunk.strip("{} \r\n\t"), "{}: matched no binding in {} characters".format(...)
```

The same session had the reverse failure, and it is the more dangerous one: a static read of
`<Name>Textures.cpp` concluded the parser could identify only one hash generation per role and that
**30 older Chisa hashes were unidentifiable**. An actual run (`AGREMAP_WWMI_ROLES=1`, one mod) printed
two of those 30 being identified by name. The table was the *fallback*; identification goes through
`HashData` first. **When a static reading of the data and a run of the product disagree, the run is
right** -- and the run cost one command.

## `return false` IS THE PATH THAT LOSES THE REASON (2026-09-29)

`RemapService::_fixResource` returning **false** is a bare `continue`: the resource is counted as
neither fixed nor skipped, and nothing is printed. A **thrown** exception is recorded against the
resource and its message appears in the summary's per-file list -- which is exactly where
*"skipped due to warnings (see log above)"* sends the user.

So a `return false` in a fixer is a file the fix decided it could not write, with no line anywhere
saying so and no entry in the accounting. `WWMIFixer` had **37** of them and **six**
`catch (const std::exception&) { return; }` discarding what `BufFile` had already said about the file
it could not read.

Measured by truncating a mod's `Blend.buf` by three bytes:

```
before:  (no line anywhere)      Out of the 1 Blend.buf files ... fixed 0 ... and skipped 0
after:   cannot fix Blend.buf: its Blend.buf does not divide evenly by its vertex count
                                 Out of the 1 Blend.buf files ... fixed 0 ... and skipped 1
```

**Throw, with the reason.** Not because throwing is tidier, but because it is the contract the
service is built around -- and because the numbers in the summary are wrong otherwise, which is the
"a counter that can only ever be zero" family from the other direction: here a counter that stays
zero *while a file failed*.

Three things this pass is worth remembering for:

- **Separate "nothing to do" from "gave up".** The texcoord clean had eleven silent exits and both
  kinds were the same `return;`. The feature being off, or no UV needing a fold, is not a failure and
  a line per mod would be noise. Not finding the resource it needs is.
- **A fallback default is a guess, and a guess needs the same scrutiny as a failure.** A declared
  `stride` that failed to parse fell back to 16, which mis-reads every vertex of a buffer that is not
  16 -- the mod stated a number and the fix ignored it. Giving up beats guessing; the default is for
  when the mod declares NOTHING, which is a different question.
- **Read the consequence, not the comment.** One guard said *"Refused rather than truncated"* and
  then cleared the flag that selects the wide path, routing to an 8-bit lift -- i.e. it truncated,
  sending every bone past 255 to bone 0. The refusal that really refuses sits in a function that
  guard makes unreachable.

The cheap grep: `grep -c "return false;"` in a fixer, then check how many have a `note(`/`log(` within
a few lines above. Zero of 37 did.

## A SAFETY NET OUTLIVES THE BUG IT CAUGHT, AND ONLY A COUNT SAYS SO (2026-09-29)

`WWMIFixer::verified()` re-read the fix's own rendered text and repaired three things a graph edit
was supposed to have done. It was written when a graph edit could not reach a section whose closing
`endif`s live in a CALLED section -- and the graph builders were taught that shape a week later
("all three now close whatever is still open when the parts run out", Ini Graph Editing).

Nobody went back. Counted over every WuWa mod folder on disk, 58 of them:

```
 0   a graph edit did not place ...
 0   a graph edit did not rewrite ...
19   a copy of the shared-resource override bound ...
```

Two of the three rules had been correcting nothing, anywhere, since the upstream fix. They were 130
lines, three hand-rolled `.ini` line parsers and a member -- and, worse than dead, they are the kind
of code that would have *hidden* a real graph-edit regression by quietly patching the text.

**A net that logs when it catches something can be counted. Count it before keeping it**, and prefer
a net that logs to one that silently repairs, for exactly this reason: the log is what made the
measurement possible at all.

**And when the surviving rule moved onto the model, matching the old output was NOT sufficient
evidence.** The oracle would also have been satisfied if something else were doing the rebind and
the new edit did nothing -- which is how two separate defects hid earlier the same day. The edit was
gated behind an env var and run both ways:

```
off -> vb4 = ref ResourceBlendBufferOverride
on  -> vb4 = ResourceChisaParfaitRemapBlendBuffer
```

One build. That is the difference between "the output is right" and "my code is what makes it right".

## DO NOT PIPE YOUR OWN MEASUREMENT THROUGH `tail` (2026-09-29)

The corpus run above was first captured as `py -3 probe.py | tail -40`. Its own summary line said
**19 corrections**; the 40 visible lines showed 13, all of one kind. Read off that, the breakdown was
"0, 0, 13" -- and deleting two code paths on it would have been a decision made without seeing 6 of
the corrections.

The tell was there: the script's total disagreed with what could be counted in the output. **When a
run prints a total, check it against what you can actually see**, and capture to a file rather than a
window. This is habit 34's family -- a check that silently covers less than it claims -- applied to
the thing doing the checking.

## A BLANKET `str.replace` CANNOT TELL A USE FROM THE DEFINITION (2026-09-29)

A patch script inserted two constants and then replaced the literal with the constant's name across
the whole file -- which rewrote the two declarations it had just written:

```cpp
const std::string WWMIBlendIndicesKey = WWMIBlendIndicesKey;   // self-initialised
```

Both constants end up **empty**. Every `line.find(<key>)` missed, the blend code read no vertex ids
from any buffer, and **it compiled clean**. The damage was the usual shape: one character's blend
"skipped due to warnings" across 25 mod folders and every other character's blend written with
different bytes, while the run reported `fixed 1 *.ini files and skipped 0`.

**The rule: a blanket rename runs BEFORE the definition is inserted, or excludes it.** An anchored
replacement asserts its match count (the repo's own rule, trap 1's first corollary) and would have
caught this; a bare file-wide `str.replace` has nothing to assert against, because both the use and
the definition match.

Two things worth taking from how it was found:

- **It was in the safest change on the list.** Replacing literals with constants is the item you
  would skip verifying. The four risky changes in the same batch were all fine.
- **Only the corpus sweep saw it**, because the acceptance test was *the manifest must be
  byte-identical*, not *the build must be clean*. A refactor that is supposed to change no output
  has exactly one honest check, and it is the bytes.

## AN AUDIT OF ONE SUBSYSTEM: THE SIX QUESTIONS THAT FOUND SOMETHING (2026-09-29)

Asked of `WWMIFixer.cpp` / `WWMIParser.cpp` (4200 lines) and worth asking of any file in `data/`.
Each is one grep, and five of the six found a real defect:

| Question | grep | What it found |
| --- | --- | --- |
| Raw file IO where a `BufFile` / `TextureFile` models the file? | `ifstream\|ofstream\|istreambuf` | the last of three sibling blend helpers still hand-rolled |
| Text re-parsed that the section model already holds? | `getline\|istringstream\|find('=')` | a repair pass with three `.ini` line parsers, and a hand-rolled `splitlines` |
| A keyword spelled as a literal? | `"(ps-t[0-9]*\|this\|hash\|type\|stride\|format)"` | 16 sites, one of them a file-local *re-declaration* of a constant that existed |
| A file-local constant whose literal is ALSO used? | declare-then-count both | one, two lines apart |
| A member written and never read? | count mentions; 2 means declare + assign | a list of discarded components nobody printed |
| **A config field the character rows fill that the template never reads?** | `config_.<field>` vs `config.<field>` | **two inert fields, one of them a whole feature** |

The last one is the highest-yield and the least obvious, because the rows look like they are
configuring something. It found `sourceLabels` (declared "a label for the log", filled by four
characters, read by nothing) and, earlier the same day, the thumbprint table that made a new feature
run against an empty input while reporting success. **Ask it of every config-driven template.**

Two findings were deliberately NOT patched, and that is part of the job: a text-level repair pass
whose proper fix is in shared graph machinery behind 52 characters, and a Python-bound config field
that is either deleted or given meaning. Both are decisions, and a decision belongs to the
maintainer (habit 53: show it and ask).

## What this project is

**Anime Game Remap** (formerly `FixRaidenBoss2`) — a library/CLI that remaps mods installed on
one character onto another character's skin, for Genshin-Impact-style GIMI mods. Ships three
ways: a standalone script, a CLI, and a Python API (`pip install AnimeGameRemap`). This repo is
the monorepo for all of it, plus its docs site and test suites.

Two remotes/branches matter:
- **`master`** — the main/release branch. It was called **`nhok0169`** until 2026-09-18, when
  `development` was merged into it and it was renamed; since that merge it carries the C++ core and
  the submodules too. Older notes, commit messages and issue threads still say `nhok0169` --- read
  that as `master`. **Downloads are the catch.** GitHub's redirect for a renamed branch covers the WEB pages
  (`/tree/nhok0169/...`, `/blob/...`) and **not raw file downloads**: `github.com/.../raw/nhok0169/...`
  returns **404** (checked 2026-09-18), while `.../raw/master/...` redirects to
  `raw.githubusercontent.com` and serves the file. Every package released before the rename downloads its
  assets from `.../raw/nhok0169/Data/Mod%20Downloads`, so **their downloads broke with the rename**, and
  so did `master`'s own until the URL change in `DownloadTools.cpp` / `FileDownloadData.py` reached it ---
  the first CI run on `master` after the rename failed 5 Integration Tester tests on nothing but 404s.
  What restores the released versions is a branch named **`nhok0169`** holding `Data/Mod Downloads`;
  it can stay frozen at the rename point, since an old release only asks for files it already knew
  about. **Check a URL in the exact form the product fetches** --- a `tree/` page redirecting proved
  nothing about `raw/`, and that one untested step is what this paragraph once got backwards.
- **`development`** — the active development branch (what you're usually on; branch new work off
  this, not off `master`).

## Repo layout

```
Anime Game Remap (for all users)/
  api/                          <- the Python API package + its native extensions
    CMakeLists.txt              <- top-level CMake orchestrator (core + py + cy subprojects)
    pyproject.toml              <- scikit-build-core build config; version lives here
    extern/                     <- vendored deps for the whole api build (z3, uni-algo, ...)
    src/
      cpp/
        core/                   <- AGRemapCore: standalone C++ static lib, no Python deps
          include/AGRemapCore/  <- public headers, Doxygen-documented
          src/                  <- .cpp/.tpp implementations
          Doxyfile              <- Doxygen config; run from this dir
          CMakeLists.txt
        py/                     <- pybind11 bindings around AGRemapCore -> compiled `core` module
          src/
          CMakeLists.txt
      cy/                       <- Cython extensions (CyDictTools, CyListTools, ...)
    src/py/FixRaidenBoss2/      <- the installable Python package (pure-Python code +
                                    the built `core.*.pyd`/`.so` + Cython outputs land here)
  script build/                 <- the older single-file-script distribution variant
Docs/                           <- Sphinx + Doxygen(Breathe) documentation site
Testing/
  Unit Tester/                  <- unittest-based suite, run via its own main.py
  Integration Tester/           <- end-to-end suite, run via its own main.py
Tools/
  APIBuilder/                   <- the build driver for api/ (what you use to compile everything)
  GameView/                     <- lets an agent see and drive the game: screenshots, input, 3DMigoto
                                   reload + its warnings, frame dumps, mod parking -- see Game View
  TexConverter/                 <- converts .dds textures to .png/.bmp/.jpg so they can actually be
                                   looked at (the Read tool can't open a .dds) -- see Texture Editing
  VGRemapFinder/                <- proposes a vertex-group remap (a Data/RemapDrafts workbook) from two
                                   characters' dumps; its benchmark.py scores any change against every
                                   hand-made draft at once -- see its README before tuning it
  Utilities/                    <- shared helper package (AGRemapUtils) used by the test runners
                                   and by every tool here -- it is published to PyPI, so keep its
                                   dependencies light. See Tools
  ModToDumpConverter/GI/        <- Jupyter notebooks that CONSUME the API -- see the note below,
  DumpToModConverter/GI/           they go stale when you change it
  ScriptBuilder/, CIPipeline/, ModAnalyzer/, ...  <- maintainer tooling, not usually needed for
                                    a feature PR
Examples/, Data/                <- end-user-facing sample content
AI Agent Help/                  <- you are here — agent operating instructions, split by topic
```

The C++ core (`AGRemapCore`) is a from-scratch reimplementation of pieces of the pure-Python
package for performance (tries, DFAs, ordered multimaps, if-template parts, etc.), and the Cython
layer (`api/src/cy`) fills a similar role for a few standalone dict/list utilities. Despite the
"optional acceleration" framing this suggests, `FixRaidenBoss2/__init__.py` does unconditional
`from .core import ...` / `from .CyDictTools import ...` / `from .CyListTools import ...` at
module load with no pure-Python fallback — so in practice these extensions are a hard dependency
of `import FixRaidenBoss2` succeeding at all, not something gracefully skipped when absent.

**Compiled native binaries are *not* tracked in git** — `*.pyd`/`*.so` are both listed in
`.gitignore` (verified with `git check-ignore -v` and `git ls-files -- "*.pyd" "*.so"`, which
returns nothing tracked anywhere in the repo). An earlier version of this file claimed the
opposite; don't trust that claim if you see it repeated elsewhere. Practical effect: if you change
C++ or Cython code, you must rebuild locally (see [Building](../Building/CLAUDE.md)) to get a
working `api/src/py/FixRaidenBoss2/` for your own testing, but there is nothing to `git add` for
the binary itself — don't go looking for a "commit the fresh build" step, and don't tell the user
you've committed one. Whether/how CI's Linux job (which does no C++/Cython build — see
[Testing](../Testing/CLAUDE.md)) ends up with a working `core`/`Cy*` extension at all is unverified
from this angle; don't assume a green CI run proves your native-code change is correct beyond what
you've verified locally.

## Working a feature or bug request here: the habits that pay

> **A LABEL IS NOT THE THING IT NAMES --- THE SAME MISTAKE THREE TIMES IN ONE DAY
> (2026-09-12).** Three separate wrong conclusions in one session, each from trusting a
> human-authored string as if it were data:
>
> | the label | what it was taken to mean | what it actually was |
> | --- | --- | --- |
> | an A/B directory named `c6_`/`f6_` | "before and after the flag" | two snapshots both taken AFTER |
> | `ModTypeId::AyakaSpringbloom` vs `getName` `AyakaSpringBloom` | the same key | a silent lookup miss, and 7 invented "improvements" |
> | `ResourceLisaStudentHeadDiffuse` | a diffuse texture | her NORMAL MAP, under an old name |
>
> The third cost the most: it produced a confident bug report against the old script
> ("it deletes the diffuse") and a `RegValChecks` guard written to fix a bug that was not
> there, which then had to be reverted. **Names in this codebase are chosen by people ---
> modders, past agents, the maintainer --- and the things they name move without them.**
> Before a name becomes evidence, ask what would confirm it independently: the register
> POSITION for a texture, the config source for a snapshot, a round-trip through the real
> lookup for a key. This is habit 1's family again: a wrong label, like a no-op, reads
> exactly like a right one.
>
> **A COUNTER THAT DISTINGUISHES THINGS THAT CANNOT DIFFER (2026-09-12).**
> `TexCreate::getFixResourceName` was deliberately impure --- every call advanced a counter so
> that successive textures got distinct names, documented as "the pure-Python original's own
> behaviour". Correct for a texture EDIT, where each source texture makes a different output.
> But edits are `TexReplace`; `TexCreate` has exactly one subclass, it holds ONE `TexCreator`,
> and a `TexCreator` takes a width, a height and a colour and reads no source file at all.
> Everything it made was identical by construction, so a mod binding the register in four
> `$swapvar` branches got four byte-identical 4MB `.dds` files. **When something is impure or
> stateful "to tell instances apart", check that the instances CAN differ** --- and check it
> against the class that actually owns the state, not the family it is filed under. This is the
> empty-input habit's mirror: there, a mechanism with no data; here, a mechanism whose data
> cannot vary.
>
> **A LIVE FEATURE WITH AN EMPTY INPUT (2026-09-12).** Habit 1 is code that runs and does
> nothing. This is its quieter cousin: code that is *correct*, *reachable*, *tested*, and never
> handed any data. `IniClassifier::addGIModType(modType, hashes, sectionKeywords)` weighs a hash
> hit at 2 and a section-name hit at 1, builds DFA states for the hashes, and already declines to
> count a hash inside a `Remap`-named section --- all deliberate, all documented. And for the whole
> life of the C++ classifier the only GI call site passed `{}` for `hashes`, so none of it ever
> ran for a Genshin mod. The comment there explained why, and was right at the time: *"Passing
> ModType::hashes here would be a behaviour change, not a port."* A port decision that outlived
> the port. **When something does not work and the mechanism for it appears to exist, check what
> the call site actually passes before concluding the mechanism is missing** --- and when you
> write "not a port" in a comment, you are filing a TODO that nothing will ever remind you of.

> **A ZERO IS A CLAIM ABOUT TWO INPUTS (2026-09-12).** "Nothing changed" and "I compared the
> wrong two things" print the same number. A `moveDrawIndexed` flag was reported as a no-op off a
> 9-of-9-identical diff whose two sides had both been generated after the flag was already on; the
> real before/after differs in all 9. Before believing a zero, `grep` one side for the thing you
> expect to be absent from it. This is the same failure as habit 1 seen from the other end: there,
> code that runs and does nothing reads as success; here, a measurement that compared nothing reads
> as a result.
>
> **AND SO IS A NON-ZERO --- READ THE ROWS, NOT THE TOTAL (2026-09-12, same day).** The same
> measurement run the other way round is just as wrong and much more flattering. A before/after of
> the .ini classifier reported **16** files improving; seven of them were an artifact of the
> before side, which looked its keyword table up by `getName` (`AyakaSpringBloom`) while the table
> is keyed by the enum (`AyakaSpringbloom`) --- one letter, and that character silently had no
> keywords at all on the before side, so of course she "improved". The real number is 9. Nothing
> in the total gave it away; what did was reading one changed row and finding it absurd --- the
> sections in that mod are literally named `TextureOverrideAyakaSpringBloomPosition`, so "names
> alone could not identify it" could not possibly be true. **Spot-check a changed row against the
> raw input before you quote the count**, especially when the count flatters the change you just
> made.

Written after several sessions where the *diagnosis* cost far more than the fix. None of this is
about the domain -- it is about how this particular codebase fails.

**1. Assume the failure is silent, and go looking for it.** This repo's dominant bug shape is not a
crash or a wrong value; it is a code path that runs, logs success, and does nothing. Confirmed
examples, all found the hard way: a fixer that renamed sections and wrote no remapped geometry; a
texture edit that logged `Editting texture for X.dds` and produced no file; downloads written into
the `.ini` and never fetched; a `.buf` copied without being remapped. **So "the run succeeded" is
never evidence.** Check the artifact -- the file exists, its bytes changed, the count went up.

**1b. The same shape wearing a number: a counter that CANNOT be wrong reads exactly like a
counter that happens to be right (2026-09-10).** Two of this program's own summary lines were
saying nothing for weeks. *Out of 40 download requests ... copied **0** files from existing
downloads* reads as "this mod had no repeats" and actually meant the download cache had been
unreachable since the strategy builders were de-flyweighted --- one texture fetched from github
36 times in a run. *fixed **1** Blend.buf files* was a `std::set` keyed by path, so it could not
distinguish one file from one file remapped twice --- which a merge does by construction. Both
were found by **counting the log lines and comparing**, never by reading the summary. When a
number looks right, ask what range it is even capable of taking.

**1c. And a check only sees what its own shape lets it see.** `check_dangling.py` follows a
`filename =` to the disk, so a register naming a resource section *nobody defines* passes it
silently --- there is no filename to follow. That shipped a CherryHuTao body with no lightmap,
reported in game as a completely different defect. The answer was a second check with a
different shape (`check_sections.py`), not a better version of the first. **When a check passes
on something you know is broken, ask what it is structurally unable to look at.**

A cousin of the same mistake, in a check written that same day: counting log lines by file
**basename** reported four mods as doing duplicate work, because six NingguangOrchid subfolders
each write their own `NingguangOrchidNingguangRemapBlend.buf` --- six files, not one file six
times. Key by the thing that is actually unique (here, folder + name) before believing a count.

**This has now happened THREE times, and the third one cost the most (2026-09-11), so treat the
pattern as the rule rather than the exception.** An AyakaSpringbloom texture edit was reading the
wrong object's texture and rendering her neck pale in game, through several rounds of "0 differ,
0 undefined, 0 dangling". Every check was honest and every one was blind:

* `cmp_binaries.py` selected files whose names END in `remaptex.dds` --- but an edited texture's
  name ends in a HASH (`AyakaBodyRemapTexMzY IMY.dds`), so it had never compared a single one.
* the baseline the comparison ran against was not pristine: `--undo` leaves generated BINARIES
  behind, so files written by an earlier run of the NEW script sat on the OLD side, being diffed
  against themselves.
* and the defect itself is invisible to a ``.ini``-level check by construction --- the file is
  internally consistent whichever texture the edit reads.

**Before trusting a green check, state what it is physically looking at and confirm the thing you
changed is in that set.** "It passed" and "it looked" are different claims, and this repo
punishes conflating them.

**1d. An upstream data source can be wrong, and can CORRECT itself later -- check its history
before you correct it yourself (2026-09-11).** Kirara's face rows in `HashData.cpp` had her face
diffuse filed as a `tex_face_normalmap` with the shared face LIGHTMAP hash sitting in the
diffuse's place, which read like a transcription slip. It was not: the 4.3/4.4 dumps of
`GI-Model-Importer-Assets` really do say that, and the repo fixed itself later in a "Characters
re-dump" commit that also stripped phantom face entries off **54** characters. `git log -p` on
the asset file settled in one command what reading the table could not.

**And the maintainer's standing policy is to FOLLOW that repo even where it is known to be
wrong**, recording the doubt rather than diverging --- see the pre-migration `HashData.py`'s own
notes on LisaStudent's ps-t0 ("in actuality, this a normal map"), ShenheFrostFlower's invented
normal maps ("Im just going to follow what GIMI assets has even though I know it is wrong") and a
`tex_dress_shadowramp` whose value is the string `000050-ps-t3`. Following the assets to a NEWER
state of the same file is within that policy; overruling them from your own reasoning is not.

**2. "Recorded" is not "consumed" -- grep the getter.** Several features were fully built, wired
into a model, and then read by nobody. The whole download feature was inert because
`RemapService::fixResources` walked `getResources()` and never `getFileDownloads()`. When you add
something to a registry, or find something already in one, `grep -rn "getTheThing"` across `core/`
and `py/` and confirm a real consumer exists.

**3. When a C++ path is inert, suspect the pybind layer took the override.** Whole halves of the
fixer layer were only ever reached from Python: the core class does the naming and the `Py*`
subclass does the work. This has now bitten twice in the same way (`RemapBlendReplace` needed
`VGRemapBlendReplace`; `TexReplace` needed `TexEditorReplace`, since merged back into `TexReplace`). Before using any `resEdits/` or
`graphGroupEdits/` class from plain C++, check whether its `Py*` counterpart overrides something
core does not. See [Creating Remaps](../CreatingRemaps/CLAUDE.md)'s "Seams that work from Python and
do nothing from C++".

**3b. The mirror image, when you are ADDING to a C++ class rather than calling it: a `Py*`/pure-Python
subclass that overrides the method will ignore your new option unless you route it twice.** Adding
`compress` to `AGRemapCore::TexCreator` gave the pure-Python `TexCreator` (which subclasses the
binding) a `compress` attribute it *inherited and silently ignored*, because its `fix()` replaces the
C++ one wholesale and called `texFile.save(img = img)` with no `compress` argument. An inherited
option that does nothing is worse than no option: it reads as supported. The sibling
`TexEditor.py` already did this correctly (`texFile.save(compress = self.compress)`), which is the
tell to look for --- **when you add a member to a bound C++ class, grep the pure-Python side for a
subclass of it and check every method that overrides one you touched.**

**4. Find the tests before you claim there are none.** There are **two** test trees and they do not
overlap: `api/src/cpp/core/tests/` (standalone C++, built by nothing) and
`Testing/Unit Tester/UnitTester/Tests/` (the Python suite). Grep **both**, and confirm your path
actually resolved -- a relative path that resolves nowhere greps clean and is indistinguishable from
real absence. That mistake led to "no tests cover this", a behaviour change, and nine red tests.

**5. A divergence from the old script is not automatically a bug in the new code.** Much of the
C++ layer is a *replacement* whose semantics the maintainer specified, not a port. When new output
disagrees with `FixRaidenBoss6.py`, work out which one is actually wrong before changing anything --
and if the behaviour was specified for you, raise it rather than silently re-specifying it. A
"fix" to `RegDelimitedAdd`'s documented placement rule broke nine tests that existed precisely to
pin it, and the maintainer then confirmed the original behaviour was correct.

**6. Prove a refactor by byte-identical output, not by green tests.** The suites here do not cover
the data layer well enough to catch a behaviour change in an extraction. Run the real entry point
before and after, and `cmp`/`md5sum` the produced `.ini` **and** the produced binaries. That is what
demonstrated the `DownloadTools` extraction changed nothing.

**7. Measure a third-party failure; do not infer it.** When Compressonator refused a `.dds`, reading
its source went nowhere. Two things settled it in minutes: a *cheap hypothesis test* with no build
(rewriting the file's header to say `mipMapCount = 1` -- it then loaded), and a ~50-line standalone
`.cpp` calling the two suspect functions and printing both status codes. Reach for those before a
long code read.

**8. Know what state your verification harness leaves behind.** The A/B scripts under the scratchpad
run several fixes **and then an undo**, so the tree you inspect afterwards is the *undone* one.
Inspecting it and concluding the feature did nothing is a mistake that costs a full cycle -- run a
single fix into its own directory when you want to look at fixed output.

**9. Rebuild, then verify the `.pyd` actually moved.** A stale `core.*.pyd` makes every subsequent
observation a lie. See [Building](../Building/CLAUDE.md) for the build-batch hygiene and the
mtime check; and note a run parked at `== Press ENTER to exit ==` holds the `.pyd` open and makes
the next build's copy step fail.

**9b. Under `Tools/`, run the tool before you change it -- expecting it to be broken.** Nothing
tests that layer, so a tool can sit broken for months because the only person who would notice is
whoever next runs it. One session that set out to add a single flag found **three** tools that could
not run at all, all broken by the same event: the API's package moving to `api/src/py/` during the
C++ migration. The worst of the three was not a crash but a *silently relocated output*. See
[Tools](../Tools/CLAUDE.md).

**10. A FAILING check is a claim too -- validate it before you report it.** Habit 1 says a success
can be fake. The inverse bites just as hard and is easier to believe, because a failure feels like
diligence. A comparison harness built the filename `"JeanJean" + "JeanCN"` -- a file that never
existed -- and `cmp -s` on two absent files returns non-zero, which is indistinguishable from a real
mismatch. That produced two confident, wrong "the blends differ" reports to the maintainer before
the paths were checked. **Before believing a negative, assert the thing you compared exists**: print
the resolved paths, `ls` them, confirm the anchor matched. The same rule as habit 4's "confirm your
path actually resolved", generalised past grep to every check you write.

The same harness fails the other way too, and that one reads as success. An A/B script whose source
mod folder had been moved copied nothing, fixed nothing, and reported *"(identical), 0 dangling"* --
a clean pass over two empty directories. **The maintainer swaps mod folders in and out of `Mods/`**
(3dmigoto tolerates only one mod per character, or the models interfere -- see
`CreatingRemaps/Images/Jean/6_1/JeanSeaAmalgamation.jpg`), so a path that worked an hour ago may be gone.
Assert the inputs exist and are non-empty before reporting either outcome.

**11. For anything that is the first of its kind, suspect core before suspecting yourself.** Code
paths here are exercised by whatever characters happen to exist, so a genuinely new *shape* tends to
land on machinery nobody has run. Jean was the first character to remap onto **two** targets, and
that alone surfaced two independent core bugs -- fixers overwriting each other's `.ini` text, and a
resource edit mutating the `.ini` file's own parsed sections. Neither was in the new data; both had
been waiting. When new data behaves oddly, ask early: *has this path ever actually run before?*

**12. Three layers, three separate checks: the text, the references, the bytes.** They fail
independently and an earlier one passing says nothing about a later one. Two bugs in one session
made this concrete: a `.ini` that named a `Blend.buf` a later removal had deleted (text fine,
reference dangling), and a `.ini` that was *perfect* while its `Blend.buf` had been remapped twice
(text fine, references fine, bytes wrong -- visible only as a warped model in game). So:

| layer | check |
| --- | --- |
| text | diff the generated section **names** against the old script's |
| references | `Tools/Misc/Diagnostics/check_dangling.py` -- every `filename =` exists on disk |
| **content** | diff each section's **body**, not just its name |
| bytes | `cmp` **every** produced `.buf`/`.dds` against the old script's, per sub-mod |

The bytes check is the one people skip and the only one that catches a *wrongly* remapped file, as
opposed to an unremapped one. Note that comparing the source against the output -- the check
`CreatingRemaps` documents for "was this remapped at all" -- passes happily on a file remapped
twice.

**And the content layer exists because a reference can resolve to the WRONG thing.** JeanSea's merge
left its second `.ini` file saying `vb1 = ResourceJeanSeaBlend` -- the mod's own untouched blend --
instead of the remapped one. Section names matched the old script exactly, every reference resolved
(that blend really is on disk), and both produced binaries were byte-identical, because the file that
was missing was one nothing asked for. Three of the four layers passed. Only reading the section body
found it, and in game it would have been another warped model.

**13. If the old implementation is faster or smaller, check it was doing the same work.** Not every
difference from `FixRaidenBoss6.py` is a regression in ours, and not every place it looks better is
a place it *was* better. Its texture editing ran ~250x faster than the C++ path, which looked
alarming until the file headers were read: `Pillow` has no BCn encoder, so it wrote 32-bit
uncompressed `.dds` and never encoded at all -- 32MB where ours writes 8MB of BC7. Compare the
artifacts' *format*, not just the clock.

**14. Your own analysis script is a claim too --- check it against ground truth before you report
it.** Habit 10 covers a *failing* check that was wrong. A **clean** one is more dangerous, because
nothing prompts you to look twice. Scanning `core/src` for anonymous-namespace helper names that
collide across files returned **zero**, and that got reported as fact and built on; the regex only
recognised `namespace {` at *file scope*, and in this codebase nearly all of them sit nested inside
`namespace AGRemapCore { ... }`. There were 21 collisions across 17 files, and MSVC found every one
of them the moment a build actually ran. **Before trusting a scan you wrote, make one real tool
agree with it** --- run the compiler, run the entry point, grep for a case you already know the
answer to. A script that reports "none" over a codebase whose shape you assumed is indistinguishable
from a script that reports "none" because it matched nothing.

**15. Benchmark the workload, not a proxy --- serial measurements lie about this machine.** The dev
box is 12 cores / 24 threads against roughly 300 translation units, so it runs out of memory
bandwidth long before it runs out of parallelism, and **anything that trades parallelism for less
total work loses here even though it looks like a large win in isolation.** Measured: a unity build
compiling 19 files one at a time went 61.0s -> 5.5s, an apparent 11x --- and in the real parallel
build it was a net *loss*, tripling the cost of a single-file edit; it is switched off for that
reason. A precompiled header measured ~2x per file and delivered 13% end to end. Both numbers were
honest; both were the wrong measurement. Two things make this cheap to get right: `cbuild/.ninja_log`
already records start/end milliseconds per edge, so the real critical path is on disk with no
instrumentation (that is what showed two serial steps were 136 of 138 seconds), and **a change you
built is still allowed to lose** --- measure it against the case you actually care about and be
willing to default it off, as happened here.

**16. Habit 5 has a converse that costs more: AGREEMENT with the old script is not correctness.**
Habit 5 says a divergence is not automatically a bug. The reverse trap is treating the old script's
output as the specification and steering towards it. **The old pure-Python script is much less
powerful than this library** -- it had no `RegFillMissing` and no complex graph filters, and
simulated them with chains of the tools it did have. Its `IbRemapData`/`IbDrawIndexedRename` chain
derives a draw call from wherever `ib` is bound, which is a *workaround*, and it places the draw
ahead of anything the section sets up afterwards. That silently killed a mod's transparency. A whole
session went into reproducing that topology exactly -- 25 draws matching 25, section by section --
because the A/B rewarded it at every step. **When the reference and the mechanism disagree, work out
what the output has to DO, and be ready for the answer that the old script is wrong.** The A/B is
still the best tool here; it just answers "did I change anything" and not "is this right".

**The cheapest possible instance of that, found 2026-09-11: two hash values in `HashData.cpp` had
SPACES inside them** --- `"29cf09   14"` for Nilou's dress lightmap, `"b0e089    15"` for
GanyuTwilight's. A hash is eight hex digits, so neither matched anything and both dress lightmaps
were silently never remapped. They are **not** a migration error: the identical typos sit in
`FixRaidenBoss6.py` (lines 4992 and 5122), and the generated table carried them faithfully --- which
is precisely why **no A/B could ever have reported it. Both scripts agreed, and both did nothing.**

Two things follow. First, `HashData.cpp` now documents a narrow carve-out from its own
follow-the-assets-repo policy: a value that could not have come from any dump at all (a typo, not a
wrong hash) is ours to repair, and each repair names its evidence. Second, the check that finds this
class of defect is not an A/B but a SHAPE SWEEP over the data --- every value should match
`^[0-9a-f]{8}$`, with ShenheFrostFlower's two `000050-ps-t3` shadow ramps as the only intended
exceptions. Thirty seconds, 873 rows, and it is the only thing that would have caught it. Run one
after any bulk edit to a data table, and ask what shape the values in it are supposed to have.

**17. Sample the rows that belong to your subject, or you will confirm the wrong mechanism.** The
sharpest self-inflicted wound of the session: a diagnostic printed one line per classifier decision,
`Select-Object -First 4` showed four saying `count=0`, and that became "the key is absent from the
colouring" -- a conclusion stated confidently, built on, and wrong, because those four rows belonged
to the `IB` sections, which genuinely have no such key. The rows for the section under investigation
said `count=1` and were never looked at. `-First N` / `head` on a filtered log is a **sample**, not a
summary; filter to the subject (`grep -A1 section=TheOneIMean`) or aggregate (`sort | uniq -c`)
before drawing a mechanism from it. The same instinct catches the cheaper version: `git show
HEAD:<path>` with a cwd-relative path returns nothing and grep dutifully reports `0`, which reads
exactly like "this content is absent from HEAD" when it means "that path does not resolve".

**18. A rename succeeding is not evidence a build succeeded.** The sharpest version of habit 1,
and it cost four build cycles in one session. Every defect in the resource-edit seam let the
*renaming* half of a fix run to completion, so the `.ini` file came out looking perfectly
plausible --- correct section names, correct references --- while the resource those names point
at was never built. A check on the text passes; only a check on `ini.getResources()`, or on the
file that should exist on disk, separates them. Whenever a change touches something that both
**names** and **builds**, assert on the built thing.

**19. `stats` is the diagnostic channel when nothing is printed.** `RemapService` catches a
per-`.ini` failure, records it in `stats.ini.skipped[path]`, and prints it only if a logger is
attached. An embedding caller --- a prototype script, a test --- has none, so a fix that raises
looks exactly like a fix that did nothing. Read `stats.ini.skipped` and `stats.download.skipped`
before concluding a path is inert; the exception object comes back intact, not stringified. Every
defect in the Python-override work was found this way, and none of them would have surfaced
otherwise.

**20. A bound API can accept the wrong type in silence.** Not every argument is validated on the
way in. `RegFillMissing`'s `fillMissing` takes a string, a list of `(key, value)` tuples, or a
callable --- and a `dict` is accepted without complaint and fills nothing, leaving a run reporting
`fixed=7 skipped=0` with one register missing from the output. When an edit silently does
nothing, re-read the parameter's accepted shapes before suspecting the edit itself.

**21. Tune against ALL the ground truth, never the case in front of you.** Blend-weighting the
vertex-group summaries moved one group either way on Ganyu, the character the finder was being
developed on, and was worth 2--5 points over the twenty draft directions; the same-object
restriction looked reasonable on one elbow and cost 12 points overall. `Tools/VGRemapFinder/
benchmark.py` exists so that no matching idea is ever judged on one character again. The general
form: when a repo has a corpus of hand-made truth (drafts, goldens, old-script output), score a
change on the whole corpus before believing the example it was written for.

**22. Mark what you generate, or it becomes ground truth.** A workbook the finder wrote landed in
`Data/RemapDrafts/`, the benchmark read it as a hand-made draft, and the total went up -- the
tool was scoring itself at 100%. Anything a tool writes into a folder that a check reads must
carry a mark the check knows (`About` sheet / `E1` cell here), and the check must skip it. The
same applies to a golden tree you regenerate and a fixture you copy.

**23. A generated edit to a data table is a claim: re-parse the result before writing it.** A
regex patcher for `VGRemapData.cpp` that mixed a positional group with named ones dropped the
closing `})},` of every row it touched, and the file still *looked* patched. The patcher now
re-parses its own output and asserts the row count and every row's pair count before the write;
the file was restored with `git checkout --`. Then rebuild and read the table back through the
bound API (`getVGRemap`), because the compiler accepting it proves the syntax, not the data.

**24. ONE mod per character is overfitting, and the maintainer will tell you so.** Every remap in
the 2026-09-11 batch was built and proven against a single mod folder per character, which is how a
texture-naming change came to look finished when it was not. Pointed at four different
AyakaSpringbloom mods from `Importer/GIMI/` instead of the one it was written against,
`AyakaSpringBloom3` immediately showed a case the other three do not have: two DIFFERENT edit names
over one source texture, producing identical bytes under different file names. **The wider library
at `Importer/GIMI/` holds several mods for most characters** -- `ls | grep -i <character>` -- and
they cost nothing extra to run. Use them, especially before believing a fix to something structural
is complete.

A second reason, learned the same day: **the maintainer rotates mod folders in and out of `Mods/`**,
because 3dmigoto tolerates only one mod per character there. A path that worked an hour ago can
simply be gone, and `ab_any.sh`'s `FATAL: source mod folder does not exist` guard exists for exactly
that -- without it the whole harness runs over empty directories and reports "(identical), 0
dangling", which reads as a pass.

**25. When a value cannot be evidenced, measure what it AFFECTS instead -- the answer is often
"nothing here".** `NilouBreeze`'s face diffuse hash was deferred twice because no asset dump, no
pure-Python row and no mod declared it, and a wrong hash fails as silently as a missing one. What
broke the deadlock was not more searching: setting the row to `deadbeef` and running the fix emitted
`hash = 0957b10f` -- the TARGET's real value. The source row is only a SEED for `RegAssetRemap` to
replace, so in that direction it merely has to EXIST. **A deliberately wrong value is a cheap
instrument**: if the output does not change, you have learned the input does not matter, and a
question you could not answer stops blocking you.

**26. An observer that can only sample intermittently reports false negatives.** Verifying that the
CLI sets the console code page meant watching `GetConsoleOutputCP` from a second thread while `fix()`
ran. The first run reported `[437]` -- the guard never fired -- and that was **wrong**: the sampler
was starved of the GIL while `fix()` held it, so it never sampled the window at all. Later runs
showed `[437, 65001]`, every time. **A sampling check that sees nothing has two explanations, and
"it never happened" is the less likely one.** Repeat it before believing a negative, and prefer an
observer that cannot miss (a log line, a recorded value) over one that polls.

**27. "Did it restore?" cannot distinguish a working guard from a no-op.** Same task, subtler
error. Forcing the console to CP437, running, and finding 437 afterwards proves nothing on its own
-- code that never touched the setting passes that check identically. **A test of a save/restore
pair has to observe the CHANGED state in the middle**, or it is only testing that nothing happened.
The same shape applies to any scoped mutation: a lock, a temp file, a working-directory change.

**28. "It ran and printed ENJOY" is not evidence on a second platform — compare the BYTES against
the one you trust.** The first Linux run of the CLI (2026-09-11) reported a clean fix while every
`.ini` that pointed into a subfolder was silently failing to open, because a Windows-authored
`filename = .\Sub\file.buf` is one nonexistent filename on POSIX. Fixing that produced a *second*
false success: the mod was now correct, and the generated `.ini` carried `./Sub/...` into a file a
Windows game reads. **Both were invisible in the summary line, and both showed up immediately in a
content-hash comparison of the two platforms' output on the same mod** — which finished at 148/148
identical once the second half landed.

So when porting to a new environment, the acceptance criterion is not "the run succeeds there" but
"it produces the same artifact as the platform that is known good". The harness is four lines of
`sha256` over both trees, and it is the only thing that distinguishes *working* from *running*.

A corollary from the same session: **one sample is not a platform test.** The first mod tried on
Linux worked, because its `.ini` happened to use bare filenames; the second failed on every
resource. Same lesson as habit 24, one layer up.

**29. When a measurement is impossible, doubt its LABEL before you doubt the machine.** Timing the
build on two OSes (2026-09-12) produced 635 seconds for a *no-op*, which cannot be true. The first
explanation was right in kind and wrong in fact -- a Linux build WAS running concurrently, and two
builds do measure each other -- so the run was repeated on a verified-idle machine and came back
**the same**. That looked like confirmation of a slow machine. It was not:

```
$ head -3 win_noop.log
[1/3] Building CXX object ... FileService.cpp.obj      <- a no-op does not do this
[2/3] Linking CXX static library AGRemapCore.lib
```

The "no-op" had never been one. The timing script for the OTHER platform `touch`es the same
shared source on `/mnt/e`, so each platform's benchmark silently invalidated the other's build.
The true Windows no-op is **0.4 seconds**. Three lessons, in order of how much they cost:

* **A wrong label survives repetition perfectly.** Re-running an experiment tests the machine, not
  your description of what the experiment does. Reproducibility is not validity.
* **Read the log, not just the stopwatch.** Four lines of output identified in seconds what two
  ten-minute runs could not.
* **Shared state between test rigs is not always obvious.** Two OSes, one checkout, one `touch` --
  the interference ran through a file neither script mentioned by the same name.

This is the same shape as habit 26's GIL-starved sampler, and the pair is worth reading together:
in both, the apparatus was broken and the subject was fine, and in both the giveaway was a result
that could not happen rather than one that merely looked surprising.

**30. Two build sides share one checkout, and only one of them may be yours (2026-09-12).** When
another agent owns the Windows `.pyd`, every C++ change is built and verified on WSL --
`Tools/Misc/Linux/linuxBuild.sh` (native build tree on ext4, copies the `.so` into the package
folder, prints both mtimes and both exit codes) -- and the Windows module falls behind the C++.
Three habits keep that workable: **(a)** a new binding name goes into `FixRaidenBoss2/__init__.py`
inside the `try` block at its end, so the stale side still imports; **(b)** a script meant to be
run by the maintainer takes a Windows-form path and translates it (`/mnt/<drive>/...`), finds the
repo from `AG_REMAP_REPO` or its own location, and offers `--wsl` to relaunch itself inside WSL
(`Tools/Misc/Prototypes/yelanTranquilFix.py` is the pattern); **(c)** the debt is written down
where the next Windows build will pay it: `core.pyi` is behind `VGComponentSplit`,
`VGSplitGroupResource`, `BufReplace`, `RegFillMissingMode.BottomCover` and the `mipmaps` flags,
and the `__init__.py` guard comes out once the `.pyd` is rebuilt. Two mechanics of driving WSL
from the Bash tool: `wsl -d Ubuntu-22.04 -- bash -lc '...'` with the whole command single-quoted
(a `$5` inside double quotes is expanded by the OUTER shell -- an `awk '{print $5}'` arrived as
`{print }`), and a heredoc inside it works but its `$` are the inner shell's. And the Bash tool's
`/e/...` paths are Git Bash's: a Windows Python given one reports "no such file", and needs
`E:/...`. **The rule that ends all of it (2026-09-13): anything for WSL that holds a variable, a
`$(...)`, or an `/mnt/...` argument goes into a `.sh` file in the scratchpad, and the Bash tool
runs `wsl -d <distro> -- bash -lc 'bash "/mnt/c/.../that.sh"'` and nothing else.** MSYS rewrites
`$S` and `/mnt/c/...` inside the wsl arguments in ways that differ call to call -- one run got
`/cmpA` instead of the scratchpad, the next `C:/Program Files/Git/mnt/c/...` -- and every failed
form looked like a typo. Two more from the same day: a header the Windows side refuses to write
(`PermissionError`, another process holding it) is written from WSL instead -- the same
`/mnt/e/...` file, no lock; and a background Unit Tester run that prints nothing has still
written `unitTestResults.txt` -- a crash mid-suite leaves the progress dots and no summary, and
`python -X faulthandler main.py` names the test (a runner with `verbosity = 2` into a
line-buffered file names it even when the fault handler shows no frames).

**30b. THE GUARD IN (a) IS NOT OPTIONAL --- AN UNGUARDED NEW BINDING NAME BRICKS THE OTHER SIDE
ENTIRELY (2026-09-20).** `FixRaidenBoss2/__init__.py` imports `WWMIBuilder` from `.core` at top
level, while `VGComponentSplit`, `VGComponentMerge` and the promoted graph edits all sit in
`try:`/`except ImportError` blocks at the end of that file for exactly this reason. A Windows
`.pyd` two days behind the WuWa work therefore did not import **at all** ---
`cannot import name 'WWMIBuilder' from 'FixRaidenBoss2.core'` --- so the whole package was dead
rather than merely missing a name, and no amount of reading the error at the call site helps.
**A name added to `__init__.py` before both platforms have built it goes in the guard block**, and
the guard comes out only once the lagging `.pyd` has been rebuilt.

**31. A one-off diagnostic that answered a question becomes a tool the same day.** Four scratch
scripts found the cape, the stockings, the port's legend and the missing mip chains; the
scratchpad dies with the session and a guide that says "sample the band under the diffuse" is
not the script that does it. `Tools/Misc/Diagnostics/modTally.py` and `boneCentroids.py` are those
scripts made generic and run once from their new home before the guides pointed at them. Do the
same for yours: if it printed the number that settled the argument, it belongs under `Tools/`.

**32. The guides' example paths are the maintainer's machine, and the copies live in
`Tools/Misc/`.** `Importer/GIMI/Mods/...` in a guide is a folder on one computer; an agent
elsewhere reads the copy (`Tools/Misc/README.md` maps each) and knows the live one may be newer.
When you write a script next to a mod because that is where it is useful, copy it into
`Tools/Misc/` before the session ends and say which is which.

**33. Ask the maintainer for the shape of the NEXT test, not just the verdict on the last.** After
three downloads had each exposed a different over-fit, the maintainer's answer was the identity
mod (Creating Remaps' "The Yelan lessons"), which covered in one folder what a fourth download
might have covered by luck. The question "what would cover the cases we have not seen" is
cheaper than the next bug report.

**34. RUN A NEW CHECK AGAINST THE BROKEN BUILD BEFORE YOU TRUST IT ON THE FIXED ONE (2026-09-14).**
This is the highest-value habit on the page and it costs one command. A check written after the fix
is a check whose failing case has never executed, and three of them passed a broken fix in one
session:

| the check | what it asserted | why it passed anyway |
| --- | --- | --- |
| "the Eye's appended draw exists and comes last" | true, and true | it `.strip()`ed each line, so it could not see the draw was nested inside `if $pubic == 1` and ran only on one toggle |
| "every member renders with the right texture" | over 5 mods | 2 of the 5 folders did not exist (the mods had moved); `analyse` returned quietly and the run printed success for 3 |
| "no section calls a fix library twice" | per SECTION | the question is per PATH — an `if`/`else if` chain has two calls and runs one |

The first shipped. The maintainer tested it in game and the eyes were still wrong. **The fix is
mechanical: keep the previous output directory, point the new check at it, and require it to FAIL
before you point it at the new one.** Doing exactly that on the fourth attempt is what finally made
the depth assertion trustworthy.

Two corollaries. **A missing input is not a pass** — a loop that walks folders must fail on one it
cannot find, not `continue`. And **check the property that would be wrong, not a property that
happens to be true**: "the draw exists" and "the draw runs unconditionally" differ by exactly the
bug.

**35. Read what the artifact DOES; do not reason about what it should do (2026-09-14).** Three
consecutive wrong diagnoses of one in-game symptom — the texture binding, then the material band,
then the geometry — each with a plausible mechanism, each contradicted by measurement within
minutes. What ended it was reading the mod's OWN `.ini` and tabulating, per slot, whether it
declares any `ps-t`. That table explained every observation at once and predicted a fourth bug
nobody had reported yet.

The generalisable form: when a subsystem has semantics (GIMI's, git's, the shader's), **find the
few lines that define the semantics and read them** — `ORFix.ini` said in six lines that `NNFix`
swaps `ps-t0`/`ps-t1`, which settled a rule a day of reasoning had not. Guessing produces a fix
per guess; reading produces one fix.

**36. This checkout is shared, and files move under you mid-session (2026-09-14).** Two things that
each cost a confused cycle:

- **Another session may COMMIT your edits.** `getComponentIds`, `makeRemapMap` and a `VGRemapData`
  correction were all swept into another session's Bennett commit. Before concluding your work is
  uncommitted, `git log --oneline -3 -- <file>`; before concluding someone reverted you, check
  whether it simply landed under a message about something else.
- **The checked-out BRANCH may change under you, and other sessions commit onto whatever is
  checked out (2026-10-02).** One session worked on `cleanup`, found two of another session's
  commits on it (a version bump and a mirror regeneration), and next day found the checkout on
  `finalize-docs` with someone else's uncommitted edits. Before every commit run `git branch
  --show-current` and `git status --short`, stage your OWN paths by name (never `git add -A`), and
  before every push read `git log origin/<branch>..<branch>` -- it lists exactly what the push sends.
- **The maintainer swaps mod folders between `GIMI/Mods/` and one level up while testing**, so a
  path that resolved an hour ago resolves to nothing now. Resolve a mod by NAME across both
  locations, and fail loudly when it is in neither (see habit 34).

**37. Two build-and-tooling facts that look like your bug and are not (2026-09-14).**
`Tools/APIBuilder`'s `cleanInstalls` `rglob`s the whole tree — including other sessions' git
worktrees under `api/src/cpp/.claude/worktrees/` — and after a host crash it can die with
`OSError: [WinError 433] A device which does not exist was specified` on a path Python reads fine a
minute later. Re-run before investigating. And **`pybind11_stubgen` can exit 0 having written
nothing** when it imports a `.pyd` that was still being replaced: check `core.pyi`'s mtime, not the
exit code — the same "verify by the artifact, not the return code" rule the `.bat` traps taught.

<br>

**38. WHEN A FEATURE PRODUCES NO OUTPUT, FIND OUT WHERE ITS OUTPUT DIES BEFORE THEORISING ABOUT
WHY IT WAS NEVER MADE (2026-09-15).** A `handling = skip` section that suppresses an unremapped
component was reaching the `.ini` never. Four mechanisms were proposed against that, each plausible,
each measured, each costing a build: a hash-key arity mismatch (real -- and a different bug), the
version bucket (disproved: the lookup resolves at 6.1, 5.7 and 4.0 alike), the remover stripping it
(disproved by running undo), and the assembly path (disproved by grep). The text was being built
correctly the whole time -- 76 bytes, measured -- and a later writer in the same run replaced the
file it had been added to.

Every one of those theories was about *production*, and the bug was in *survival*. One print where
the string is built and one where the file is written separates the two halves in a single run, and
neither guess after that is needed. The same shape as habit 35 -- read what the artifact does -- one
level earlier: **before asking why a value is wrong, confirm it still exists.**

**39. DRIVE WSL THROUGH A SCRIPT FILE, NEVER AN INLINE `wsl bash -c` (2026-09-16).** On the
Windows host the Bash tool is Git Bash, and it gets to a command before WSL does. Inline, three
things break silently and differently each time: `$var` and `$(...)` inside the quoted string come
out empty (`cd "$G/Mods/..."` became `cd "/Mods/..."`), a heredoc loses its backslashes (a Python
`"\\n"` arrives as `"\n"`, so an exact-match patch finds its anchor 0 times), and a `/mnt/c/...`
argument is rewritten into `C:/Program Files/Git/mnt/c/...`. One broken heredoc also left an empty
file named `]"` in `py/src/`, which only `git status` showed. **Write the script with the Write tool
into the scratchpad and run it as `MSYS_NO_PATHCONV=1 wsl bash /mnt/c/.../script.sh args`**; write a
patch for a source file the same way and run it with `py -3`. Every command in this session that
followed that rule worked the first time.

**40. THE MAINTAINER'S LIVE MOD FOLDERS: COPY, COMPARE, MOVE -- NEVER REPAIR IN PLACE (2026-09-16).**
Test mods under `Importer/GIMI/Mods/` are the maintainer's, and a fix run can damage them in ways
the undo cannot reverse (see Creating Remaps' "Undo is only as complete as what the fix wrote
inside its block"). When asked to restore one:

- **Find a genuinely original copy first**, and prove it: no `Remap` text in any `.ini`, the
  modder's own footer still at the end, no `RemapBKUP*` or `*RemapDL*` files. A `*_pristine` folder
  or a `RemapBKUP*.txt` is NOT proof -- both were polluted by the same broken runs as the live copy.
  For Bennett3 the original was the parked `GIMI/Bennett3Test`.
- **Require every non-`.ini` data file of the live folder to be byte-identical to it** before
  touching anything; stop if one is not.
- **Move, never delete**: everything the original lacks, plus the live `.ini` files, goes to
  `GIMI/<Mod>_restoreBackup/` keeping relative paths -- outside `Mods/`, so the game does not load
  it -- and a pre-existing backup folder stops the script rather than being overwritten.
- **Verify by file list and `cmp` of every file**, and say the counts.

**41. A NEW `regEdits` / `graphEdits` / `graphGroupEdits` CLASS SHIPS WITH ITS WHOLE SURFACE (2026-09-16).**
The maintainer's standing rule, and a fixer-local graph tool that is general belongs in one of those
packages rather than in the fixer's anonymous namespace. Name it noun first, like its family
(`GraphGroupRemove`, not `RemoveGraphGroup`). The checklist, every item of which was needed once:

| where | what |
| --- | --- |
| `core/include/.../<package>/Xxx.h` + `.tpp` | the template class and its Doxygen doc |
| `py/src/.../<package>/PyXxx.{h,cpp}` | hold the EXACT Python objects given (lists, callables) and re-derive the core members at the start of each `edit`, as the siblings do |
| `py/CMakeLists.txt`, `py/src/bindings.cpp` | the source, a `void initCppXxx(pybind11::module_ &m);` declaration (not an `#include`) and the `initCppXxx(m)` call after its base |
| `FixRaidenBoss2/__init__.py` | exported inside a `try`, while the Windows `.pyd` is older than the class |
| `Testing/Unit Tester/.../test_Xxx.py` + `Tests/__init__.py` | tests, including one that reassigns an attribute and checks it takes effect |
| `core.pyi` | regenerated with `pybind11_stubgen` into a SCRATCH folder, then diffed per class -- keep it only if the diff is your classes and `__all__` |
| `Docs/src/api.rst` + `coreAPI.rst` | an alphabetical entry in the right live group |
| `core/xml` | `Tools/Misc/Docs/doxygenSplice.py --run <scratch>`, then `--apply <Class> <Header.h>` from `<scratch>/xml`: it copies your compounds' XML and splices only THEIR blocks into the tracked `index.xml`. Do not copy the regenerated `index.xml` -- on 2026-09-18 it differed from the tracked one in **438** compounds, and it names files you did not copy, so Breathe dies with `Cannot find file` on a class you never touched |

A graph edit's Python test needs its `IniSectionGraph(..., z3Ctx = ...)`: without a context, a part
outside every `if` has no query and a query-driven edit raises.

**42. BUILD THE SPHINX DOCS FROM A COPY ON THE LINUX FILESYSTEM (2026-09-16).** With the Windows
`.pyd` stale, the only build that can autodoc a Linux-only class is a Linux one -- and Breathe
reading ~1400 XML files across `/mnt/e` spent over 40 minutes on `coreAPI` alone. Copy `Docs/`,
`api/pyproject.toml`, `api/src/py` and `api/src/cpp/core/xml` to one Linux-side tree with the same
relative layout (`conf.py` resolves them relatively), and install `Docs/requirements.txt` with
`pip install --target ~/sphinxlib` on `PYTHONPATH`, so the shared dev venv is not modified. The
whole build is then about three minutes. Baseline: **16 warnings, 0 errors** (re-measured 2026-09-17
--- see [Documentation](../Documentation/CLAUDE.md) for the breakdown and why the **26** this line used to
carry is stale), almost all of them from the hand-written tutorial / examples pages; a warning or error
naming `api` or `coreAPI` is yours. Two of the 16 are intersphinx inventory failures caused by the
Windows machine's proxy, so a Linux-side build of the same tree can legitimately report **14**. Then
grep the rendered HTML for the new class, as the Documentation guide says.

**43. FIX THE WRITER, NOT THE SHARED READER (2026-09-16).** When one fixer's output is not undone,
the obvious patch is to teach the remover about it. The maintainer's answer: *the remover is the
default every mod uses, and a change for one template should not move it*. The remover was right --
it takes everything inside a fix's block, and outside it only a `Remap`-named section it can
attribute by hash -- and the fix was to write the section inside the block. The same applies to the
classifier, the parser and `GIMIFixer`'s rendering: when a template produces something the shared
machinery mishandles, first ask whether the template is producing the wrong thing.

**44. A SLOW BUILD IS A QUESTION ABOUT THE MACHINE BEFORE IT IS A QUESTION ABOUT THE CODE
(2026-09-17).** Two agents were asked to speed up the Windows build; the first tuned flags on a
24-thread Xeon and reported success, and on the maintainer's laptop the build got *slower*. Nobody
had looked at the laptop: the repo on a USB disk, 16 GB with the game holding 7 GB, 6 cores. Before
touching a flag or a file, record **CPU/RAM, which physical disk `cbuild` is on, what else is
running**, and read `cbuild/.ninja_log`. Then **compile one TU alone with `/Bt+`** (front end vs
back end) and `/d1reportTime` (headers vs class definitions vs template bodies) -- the in-build
timings are inflated ~10x by contention and say nothing about where a file's cost is. That profile
is what showed "split the slow files" was the wrong fix (the 30 slowest TUs were 29% of the time)
and explicit instantiation the right one. Every measured result, including the rejected ones, is
in Building; add yours there, **with the machine and whether the game was open**.

**45. PROVE A BUILD-ONLY CHANGE CHANGED NOTHING, WITH TWO COMPARISONS AND A DOUBLE BASELINE
(2026-09-17).** A compiler flag, a PCH list, an explicit instantiation or a `bindings.cpp` rework
should not move behaviour, and "it compiled" does not show that. What was accepted for all of
them:

* **The bound surface.** Load the built `core.*.pyd` standalone with
  `importlib.machinery.ExtensionFileLoader("core", <ABSOLUTE path>)` after `os.add_dll_directory`
  on a folder holding it plus `libz3`/`libcurl`/`utf8proc.dll`, and dump every top-level name,
  class MRO, member and docstring to JSON. Compare byte for byte against the unchanged build. A
  relative path fails with `DLL load failed ... The parameter is incorrect`, which reads like a
  broken build and is not.
* **The real CLI.** Copy `FixRaidenBoss2/` to scratch **with its `Cy*.pyd` and DLLs**, drop in the
  `.pyd` under test, and run `remapMain` over a scratch copy of `multiFix/select` (Testing's smoke
  check). Hash every output file. **Run the unchanged module twice first** and require those two
  to agree: this fixture downloads, and one run in four lost a `*RemapDL.dds` on its own. A single
  differing download is a re-run, not a regression. It exercises the classic fixer path only; say
  so if your change reaches the multi-component one.
* **Never let the check touch the live package.** `main.py -f <scratch>` without `-i` still runs
  `cleanInstalls`, which deletes every `.pyd` under `api/` -- the real `FixRaidenBoss2` included --
  before installing into the scratch folder.

**46. THREE WAYS A MULTI-FILE EDIT FROM THE BASH TOOL GOES WRONG HERE, ALL SEEN IN ONE SESSION
(2026-09-17).** Trap (2) of the top-level CLAUDE.md, in forms it does not list: a Python patch script
**appended to through a heredoc** loses its `"\n"` escapes and its `"\r\n"` becomes a literal
line break (the script then fails to parse, or worse, half-applies); `printf '...\18\Community...'`
turns `\18` into an octal byte and `\v` into a vertical tab inside a generated `.bat`; and a
`cmd` `for` loop's `%time%` is expanded **once, when the loop is parsed**, so every "start" and
"end" timestamp in it is the same (read the log files' mtimes instead, or use `!time!` with
delayed expansion). **Write every script whole with the Write tool.** And when a patch script
applies several edits, make each file's replacements one read-modify-write that asserts every
anchor first: the one that did not did half its files and stopped.

**47. A FIXTURE THE CURRENT MATCHER CANNOT RECOGNISE TESTS NOTHING --- AND ITS GOLDEN RECORDS THAT
AS A PASS (2026-09-17).** The Integration Tester's fixtures were hand-written for the pure-Python
script, which matched sections by NAME. The C++ parsers match by HASH, the fixtures had none, and
so after the migration the Raiden tests "fixed" their mods into a credit header and nothing else ---
a golden regenerated from that would have pinned "nothing happens" forever, and the docs examples
built on it would have shown an empty fix. The repo guides had even recorded the header-only output
as known-good. **Before regenerating any golden, ask what the test is supposed to PRODUCE and check
it produced it** (`Tools/Misc/Diagnostics/goldenChanges.py` lists it per test in seconds); before
writing a fixture, give it whatever the live matcher keys on --- here, the character's real hashes
from `HashData.cpp`. This is habit 1 and "A live feature with an empty input" meeting in test data.

**48. A PYTHON CALLBACK THAT EDITS A C++ OBJECT: PROVE THE EDIT LANDS WITH A NO-OP CONTROL
(2026-09-17).** A `GIMICharFixerConfig.TexEdit` filter written in Python ran once per texture,
raised nothing, and wrote the UNEDITED texture --- `pybind11/functional.h` had handed it a copy (see
Architecture's "A Python callable converted to `std::function<void(T&)>` edits a COPY"). "It was
called" is the proof that fooled the first check. What settled it: run the edit and a no-op version
of it over the same input and compare a number the edit must move (the body diffuse averaged 75.4
with a no-op filter, 51.7 with the gamma filter --- and the SAME with both on the broken build).
Any new binding that takes a Python callable for a C++ callback gets that control before it is
believed.

Two checks that LOOK like they cover this and pass on the broken build (2026-09-17): **reading the
callable back** (`config.lightMapEdit is f`), and **calling the resource's `fix()` from Python**. The
second is the subtle one --- a resource you got from `iniFile.getResources()` already has a Python
wrapper, the cast finds it, and the reference survives. The copy happens only to an object created
INSIDE C++ that Python has never seen: the `TextureFile` a `TexEditor` opens, the `CachedFileStats`
a binding builds for the callback. So the test has to drive the real C++ caller over a real input
--- `test_GIMIComponentBuilders.py` fixes a YelanTranquil mod of 4x4 textures (real hashes, fake
buffers) in milliseconds, which is a pattern worth copying for any callback that reaches a file.

**49. FIVE WSL / `/mnt/e` FACTS, EACH OF WHICH COST A CYCLE (2026-09-17).**
- **A committed `.sh` is CRLF in this checkout** (no `.gitattributes`), and bash fails on the first
  line (`set: -: invalid option`, paths ending in `$'\r'`). Run it through `tr -d "\r"` into `/tmp`,
  as `Tools/Misc/Linux/integrationTest.sh`'s header shows.
- **`/mnt/e` fails transiently**: one `OSError: [Errno 22] Invalid argument` opening a log file for
  writing, one `Bus error` part way through the Unit Tester, neither reproducible. Re-run the
  affected tests once before investigating --- but only once; a failure that repeats is real.
- **Never `cp` a rebuilt `.so` over one a running process has loaded** --- on Linux that rewrites the
  mapped file under it. While a suite runs, build with `ninja core` alone and copy after it ends.
- **Standalone core tests write into the working directory**: `IniResources_test` leaves `dl/`,
  `dl-other/` and `dl-broken-other/` wherever it was launched, and the Bash tool's cwd is the repo.
  Launch them from a scratch folder, and check `git status` for untracked folders afterwards.
- **A backslash escape typed into a Bash-tool command reaches the file as the control character**
  --- a `tr -d "\r"` typed into a heredoc-written script became a literal carriage return (trap 2 of
  the top-level CLAUDE.md, again, in a comment). `file <script>` saying "with CR, LF line
  terminators" is the tell; write scripts with the Write tool.

**50. PROVE A NEW TEST FAILS ON THE OLD BUILD WITHOUT TOUCHING THE SHARED MODULE (2026-09-17).**
Habit 34 for a C++ change, when the package folder's `.so` is also what other agents are testing
against. **Before running `linuxBuild.sh`, copy the package's `core.cpython-*.so` somewhere** --- the
build overwrites it and nothing else keeps the old one. Then give the old module a Linux-side copy of
the package (`rsync` the `FixRaidenBoss2` folder into `/tmp/oldApi/api/src/py/`, put the saved `.so`
in it) and run `Tools/Misc/Diagnostics/unitTestIds.py <out> --api /tmp/oldApi/api [--only Class...]`
against it and without `--api` against the new build, then `diff` the two ID lists. Its docstring
has the commands. Three things it handles that a hand-rolled runner got wrong first:
- **Every test module runs `sys.path.insert(1, <shared API>)` on import**, so an old copy put at
  `sys.path[0]` is outranked and the "old build" run quietly tests the NEW module --- mine did, and
  its new tests "passed on the broken build". The tool imports the copy before any test module. The
  first line it prints is the path it loaded: read it.
- It writes failure IDENTITIES, so "13 failures before, 13 after" can be told apart from a swap.
- It never writes to the shared package, so it is safe while someone else's suite is running.

**The Windows half of the same proof is cruder and takes two minutes (2026-09-17):** copy the
installed `core.cp*-win_amd64.pyd` into the scratchpad BEFORE building, then `Copy-Item` it back
over the installed one, run the new tests (they must fail) and the repro (it must crash), and copy
the new one back. Verify each swap by `Get-FileHash`, not by having run the copy. It writes to the
shared package, so it is only safe when nobody else is testing --- check `tasklist` for `python`
first, and prefer the Linux recipe above when the checkout is busy. What it buys is worth the
minutes: it turned "the crash stopped happening" into "413 and 435 of 500 on the old build, 0 on the
new", which is the difference between a fix and a coincidence.

The same session's other two mechanics, both general:
- **`core.pyi` for a binding change: generate from a `/tmp` copy of the package on Linux, then
  `Tools/Misc/Docs/pyiSplice.py <generated>`** lists the classes that differ, `--show` diffs them,
  `--apply A B` splices only those. On a shared checkout the list is the check: a differing class
  you did not touch is another agent's, and stays out. Also look at the TYPES in the diff --- taking
  a callable as `py::object` turned every hint into `typing.Any`, which is why the helper binds
  `PyOptionalCallable<Sig>` instead (Architecture).
- **A session can be launched into a worktree it cannot do the work in, and then the edit tools
  refuse the main checkout** ("Edits there do not land on this session's branch"). That guard is
  there for the user, not a bug to route around: ask whether to edit the main checkout, and if yes,
  write patch scripts in the scratchpad and run them (CRLF-aware, one expected match per anchor,
  `--dry` first). See the worktree bullets under Operating norms for why the worktree was empty.

**51. A NONDETERMINISTIC CRASH IS A DETERMINISTIC INVARIANT YOU HAVE NOT FOUND YET (2026-09-17).**
A reused `GIMIParser` corrupted the heap, and the only symptom was `Windows fatal exception: access
violation` in `test_GraphInherit` --- a class sharing no code with the culprit. Three moves took it
from "unfindable in the binding" (where the previous session left it) to a named cause in under an
hour, none of them a debugger:

- **Ask WHEN, before asking WHERE.** Keeping the suspect object alive to the end of the process vs.
  dropping it and forcing a `gc.collect()` is two lines of Python and splits "corrupted while
  running" from "corrupted while being destroyed". Here: alive -> 2/2 clean, dropped -> 2/2 crash.
- **Then shrink the producer, not the crash.** The repro kept its shape with the fixer gone, the
  downloads gone and the command edits gone --- every one of those removed is a subsystem you no
  longer have to read.
- **Then find an invariant that the corruption breaks IN PROCESS, and count it.** The crash was
  1-in-2 to 4-in-4 depending on the run, so four-run samples said almost nothing; the invariant
  `IniSectionGraph({"s": section}).sections["s"] is section` failed 2583--3000 times out of 3000
  with the bug and 0 without it, needed no rebuild, and named the mechanism (a stale `pybind11`
  wrapper being handed back for a freed address) rather than a symptom. That probe became the
  regression test, which is the point: a test that crashes somewhere else pins nothing.

**The shape is worth recognising on sight**, because this codebase has a standing supply of it: a
crash in an unrelated test that constructs objects INLINE (`IniSectionGraph({"s": IfTemplate(...)})`)
usually means a non-owning wrapper outlived its C++ object and stayed in `pybind11`'s instance map.
The probe for that whole family is one line --- build a fresh object and ask whether you get your own
wrapper back. See Architecture's keep-alive section, and Testing's note on the `.ini` fixture classes.

**52. MERGING A SPAWNED TASK'S WORKTREE BACK: DIFF AGAINST THE MAIN CHECKOUT, NOT AGAINST THE
BRANCH POINT (2026-09-17).** A background task gets a worktree carrying the working tree AS IT WAS
when it was spawned. If anything else lands in the main checkout meanwhile --- another spawned task,
you, the maintainer --- then `git status` inside that worktree lists ITS work and YOURS together, and
copying its files back wholesale silently reverts whatever arrived after it branched. Two tasks
spawned from one session hit this the same afternoon: the second worktree still contained the
`renewStrategies()` test workaround that the first had DELETED from main, so taking its test files
whole would have resurrected a workaround for an already-fixed bug --- and the suite would still have
been green, because the workaround works.

The procedure that costs two minutes:

- `diff -q` each candidate file between the worktree and the main checkout's CURRENT copy. Files that
  compare equal are not theirs to bring (mine included `PyBlendEdit.cpp` and a core test that both
  sessions had inherited unchanged).
- Take only the files their task owned, and for each one grep for the names of anything that changed
  in main while they worked (`renewStrategies` here) before copying.
- **The guides need the same treatment.** Both sessions edited `AI Agent Help/Testing/CLAUDE.md` from
  different bases; the merge was to keep main's newer paragraph and splice in only their new section,
  never to copy the file.
- Then rebuild and run the suite. A merge that compiles proves nothing about which version of a
  paragraph survived.

**And committing a change set of this size needs the argument list chunked**: `git add` with ~1000
paths raises `FileNotFoundError: [WinError 206] The filename or extension is too long` from
`CreateProcess`, having staged nothing. The repo has over a thousand Integration Tester goldens, so
any mass `add`, `checkout --` or `rm --cached` hits it. Chunk the paths (100 per call) inside the
Python script that trap 6 of the top-level `CLAUDE.md` already tells you to use for path-list work.

**53. A REQUEST THAT NAMES A NEW CLASS MAY DESCRIBE ONE THAT ALREADY EXISTS -- FIND IT, SHOW IT, AND
ASK (2026-09-18).** "Build a new `GraphGroupEdit` called `GraphCompose` that inserts `<reg> = <root
of dest>` into src" described `GraphInherit` exactly: its `reg` was already a parameter, and `run`
is only the value its name suggests. The maintainer had forgotten it existed. Offered the choice,
they picked **extending it** over a subclass or a rename, so the session built the only part that
was new (a pluggable `adder`) instead of a second class. Every edit here ships with its whole
surface (habit 41), so a near-duplicate costs twice. Two things make this cheap:

- **Search by what the class DOES, not by its name.** Grep the family's headers for the primitive
  it would call. `addKVPsToBack`, `valOfSectionName` and `roots()` together find `GraphInherit` in
  one line. IniGraphEditing's primitive table is the index for this.
- **Ask before the first header, with the options and what each costs.** "Extend / subclass /
  rename" is one question with three answers the maintainer can pick in seconds. Your own reading
  of the request cannot settle it, and that includes the name they asked for.

**54. WHEN THE NEW TEST CANNOT EVEN COMPILE AGAINST THE OLD CODE, MUTATE THE NEW CODE INSTEAD
(2026-09-18).** Habit 34 says to run a new check against the broken build first. A C++ test of a new
API has no broken build to run against: the old headers lack the names, so "it fails on the old
build" means only that it does not compile. The equivalent proof is to break the new code where
the test claims to look, one line at a time, and require the test to fail. `core/tests/
GraphInherit_Adder_test.cpp` was accepted that way: commenting out the key filter hand-off, and
separately the replacement of `src` by a graph the edit returns, each made it fail. A patch script
turns a mutant on and off with one expected match per anchor, and `grep -c MUTANT` confirms it is
gone afterwards. Header-only templates make this cheap: only the test recompiles, not the `.pyd`.

The same session found the reason that test had to exist at all, and it will recur. **When a
binding reimplements a core dispatch on the Python side, the core dispatch is unreachable from the
Python suite.** `PyGraphInherit` runs an edit handed back by a Python adder through a real Python
`GraphGroupEdit`, so that a pure-Python subclass's own `edit` runs. That is correct, and it means
`GraphInherit`'s own C++ variant dispatch never runs from Python. But the dispatch is exactly what
a fixer compiled into core would use. So whenever your binding takes a different route from the
core for a good reason, write the C++ test for the core route in the same change, because no
Python test can ever fail for it. (Testing's "C++-only work is invisible to the Python suite" is
the general form. This is the case where the work *looks* covered, because the Python feature is
fully tested.)

**55. A SYMPTOM THAT SURVIVES A REAL FIX IS A SECOND BUG -- RE-READ THE REPORT'S WORDS BEFORE
RE-ARGUING THE FIRST FIX (2026-09-19).** The red-camellia report came in as "textures correct, body
all red". The investigation found a real bug (the bodice had no texture list at all), fixed it, and
proved it every way the repo knows -- and the next message was "the reddish hue is still there".
Both were true. The first fix was right and was not what the red was; the two words that decided
the second round were already in the second report: **hue**, and **body AND clothes**. A hue over
everything is a shading channel, not a diffuse -- the material mask -- and reading those words
before touching anything would have gone there directly. So when a report survives a fix you have
verified: do not re-verify the fix, and do not assume the report is stale. Ask what CLASS of bug
the remaining words describe (a wrong picture is a binding; a tint over everything is a mask,
a lightmap band or a shader parameter; a wrong shape is a vertex group), and go to that class.
Two corollaries. **A hypothesis the maintainer hands you ("check whether RabbitFX is installed
correctly") is answered with evidence both ways**: it WAS installed correctly, and it was ruled out
by reading the library's own shader patch (no glow map bound means no pixel changes) rather than by
argument -- the maintainer needs the negative stated as firmly as a positive. And **a report's
wording is the cheapest instrument you have**: it costs nothing and it was right twice before any
tool was run.

**56. SNAPSHOT EVERY TEST INPUT'S OUTPUT WITH THE CURRENT BUILD BEFORE YOU REBUILD (2026-09-19).**
The prototype-against-compiled A/B cannot measure a change that lands on both sides -- and a
texture-index rule shared by the prototype and the fixer did exactly that, twice in one session.
What measured it was one command per test mod, run BEFORE the rebuild, into a `before_<mod>` folder
(`Tools/Misc/Diagnostics/abWWMI.py <mod> --scratch <folder>` keeps the compiled output there), and a
`diff -rq` of each against the rebuilt output afterwards. That attributed every changed line to the
change: three mods byte-identical, one mod moved by exactly two bindings that the mod's own `.ini`
says are right, and the mod under test gained what it was supposed to gain. Without the snapshots the
frost mod's move would have been invisible until the next in-game report. Three mechanics around it:
**the build has to wait for those runs**, because a Python process with the module imported holds
`core.*.pyd` open and the install step fails (the fix is to wait, and `Get-CimInstance Win32_Process
-Filter "name = 'python.exe'"` tells you what a stray `python.exe` actually is before you kill it --
the one found this way was an unrelated app); **`abWWMI`'s `N differ` is a baseline, not a finding**
-- the copies differ from the prototype's by blank comment lines and always will, so the numbers that
mean something are `0 only prototype, 0 only compiled`; and **after the rebuild, the `after_<mod>`
folders are the next change's `before_`** -- keep them.

**57. TO PROVE A CHANGE MOVED NOTHING ELSE, BUILD BOTH SIDES AND DIFF THE TREE (2026-09-20).** Habit
56 is the version for work that has a prototype to A/B against. When there is none --- a change to
shared machinery, where the only question is "what ELSE moved" --- the equivalent is two builds and
one comparison, and it costs about five minutes:

```
copy the changed sources into the scratch folder   # they are the only copy
git checkout -- <those paths>                      # quote every path: they contain spaces and ()
build, run the entry point over a fixture into old/
copy the sources back, build, run the same fixture into new/
md5 every file of both trees and compare
```

The walk-order fix came out of it as **132 files, byte-identical, nothing only-in-either** --- which
is what made it safe to say the change moved only the order. Two things to keep in mind: pick a
fixture with SEVERAL mod folders (`Testing/Integration Tester/.../MixedModsTests/inputs/Mods` is 35
files and five folders, and it exercises skips, undo and downloads), and remember that **a tree diff
does not include the log** --- capture stdout per run and compare it separately, deliberately,
because that is where an ordering change actually shows.

**58. ANY LIST OF THE LIBRARY'S CONTENTS THAT LIVES OUTSIDE THE LIBRARY IS WRONG UNTIL YOU GENERATE
IT (2026-09-20).** Four such lists exist for mod types alone --- two READMEs, `commandOpts.rst`, and
the Python `ModTypes` enum --- and on the day they were first generated and diffed against
`GIBuilder`/`WWMIBuilder`, three were wrong: a misspelled name that no `--types` argument could
match, a missing alias, and an enum six characters behind, which is what `--help` printed. None of it
is visible by reading, all of it is a 30-line script (import the package, build `{name: (game,
aliases)}`, parse the table, print the differences), and the script is worth keeping in the scratch
folder for the next character. The same rule covers a count restated in a doc comment and a golden
that duplicates library data. **Reading a list to check a list does not work; only generating one
does.**

**59. READ WHAT A SUITE COMPARES BEFORE PREDICTING WHAT IT CATCHES (2026-09-20).** The Integration
Tester's `TestFileTools.LogFiles` is the regex `RemapFixLog\.txt$`, and `compareResults` skips only
what it matches --- so `summaryLog.txt`, written beside it from the log's own tail, is a real
expectation. Reading the name `isLog` and stopping there gave the confident and wrong conclusion
that log order was invisible to the suite; the suite then failed 7 of 24 on exactly that. It cuts
the other way too: `RemapFixLog.txt` is committed, diffs loudly, and asserts nothing. **Find the
assertion, not the artifact** --- and when a suite's goldens do have to be regenerated, check which
platform produced them (these carry POSIX separators inside the text: a Windows run corrupts them,
and nine of the 31 files a Linux regeneration touched differed in line endings only and had to be
`git checkout`ed back).

**60. A SPEED COMPARISON IS A WORK COMPARISON FIRST, AND THE TWO SIDES' COUNTERS DO NOT MEAN THE
SAME THING (2026-09-20).** Habit 13 says to check that a faster implementation was doing the same
work. Benchmarking AG Remap 4.6.4 against this library over 22 real mods found the trap in *both*
directions, and neither was visible from the summary lines. On `Arlecchino` the old script said
`editted 2 *.dds files and skipped 6` (six `FileNotFoundError`s) against our `editted 8 and skipped
0` --- and **both wrote exactly 2 files**, because our counter counts EDIT OPERATIONS and the old
one counts FILES. On `Ayaka6` the old reported `created 386 *.dds` to our `created 193`, which
reads as the old doing twice the work; those 386 are **one** distinct content written under two
names per toggle (`...BodyNormalMapRemapTex` *and* `...HeadNormalMapRemapTex`), so 193 of them are
pure duplication, ~772 MB of it. The only statement that survived scrutiny came from the artifacts:
**hash every file each side created and compare the sets of DISTINCT CONTENTS, not the counts.**
That is what showed the geometry agreeing exactly (193 `RemapBlend.buf`, identical content sets)
while the textures differed only in a `mips=0` vs `mips=1` header. Two corollaries for any future
run: the defaults differ (4.6.4's download mode is `Hardtexdriven`, ours is `Normal`), so pass
`--download Disabled` to both or you are timing the network; and texture output cannot be matched
by NAME across engines at all, because the fix appends a random suffix
(`...RemapTexH4H Bxs.dds` and `...RemapTexEKP H84.dds` are the same texture).

**61. BYTE-IDENTICAL OUTPUT OVER REAL MODS IS A BLIND SPOT, NOT A PROOF (2026-09-20).** Habit 6
says to prove a refactor by byte-identical output rather than by green tests. The converse is just
as sharp: an A/B can only see the paths the corpus drives. Three texture optimisations were checked
against 7 mods and **779 of 779 files came back identical with a real bug in them** --
:cpp:func:`TextureFile::saveAs` passes ``compress = "does dest end in .dds"``, so a ``.png``
destination reaches the writer with ``compress = false``, and the new fast path took that as its
cue and wrote **a DDS into a .png file**, magic bytes and all. No mod fix ever calls ``saveAs`` with
a non-``.dds`` name, so the corpus was structurally incapable of noticing; the Unit Tester's three
``saveAs`` cases failed immediately. **Run both, and when one of them is silent ask which paths it
actually exercises** -- the answer is usually narrower than the file count makes it look.

**Two measurement habits from the same session, both of which cost a wrong conclusion first:**
a phase split can hide the thing you are looking for (``write = roundTrip - decode`` quietly
attributed 4.2s of *gamma* work to the write, so the write was optimised first and bought almost
nothing), and **on the laptop a whole-mod timing cannot resolve anything** -- the spread is 96-158s
for identical work on one mod, wider than most effects. Measure the operation directly, or put the
change behind a switch and A/B it inside ONE binary, which is what ``AGREMAP_TEXCACHE=0`` is for.

**62. A STAGE YOU DID NOT CHECK THE BOUNDARY OF IS A STAGE YOU INVENTED --- MAKE THE PARTS SUM TO
THE WHOLE (2026-09-20).** Habit 61 says to split until each number names one operation. That is
only half of it: the split also has to be *disjoint*, and nothing warns you when it is not. Asked
where the library's 1.59s startup went, a first table blamed ``core.pyd``, because
``import FixRaidenBoss2.core`` measured 0.458s against 0.481s for the whole package. Both figures
were real and the conclusion was wrong: **importing a submodule imports its package first**, so
that 0.458s was the pure-Python layer plus the extension, and the extension on its own (imported
from the package folder, with no ``__init__`` above it) is **28ms**. The 16 MB ``libz3.dll`` that
this repo's own writing had blamed loads in **11ms**. The whole 450ms was Python-side, and the
answer was two things neither number could point at.

Two tells were there to be read and were not:

- **The parts did not sum.** 0.011 + 0.011 + 0.011 + 0.458 does not make 0.481, and three DLLs at
  11ms each cannot be what a stage measured at 458ms is made of.
- **A residual came out absurd.** "The Python layer on top of core" fell out as **23ms** --- for
  149 modules. A number that flattering about the part you are *not* suspecting is a sign the
  boundary is in the wrong place, not that the code is fast.

So: measure a **floor** (``python -c pass``, and ``python -S -c pass`` for it without ``site``),
measure each stage in a way that *excludes* the ones around it, and then check the arithmetic.
``python -X importtime`` prints self and cumulative time per module and settles the whole question
in one run --- prefer it to any hand-rolled ``perf_counter`` around an import, which can only ever
see the boundary you guessed.

**63. HABIT 34 FIRED, AND WHAT IT CAUGHT WAS A TEST COMPARING A THING AGAINST ITSELF (2026-09-20).**
Every earlier note here argues that a new check should be run against the BROKEN build first. This
is the session where doing it actually paid, and the failure was one no amount of re-reading the
test would have found. `TextureFile_Bc7Decode_test.cpp` decodes a texture twice -- once with the new
BC7 decoder, once through the framework, switched by `AGREMAP_BC7_DECODE` -- and requires the bytes
to match. Run against a build with a **deliberately corrupted pixel** in the fast path, it reported
`PASSED`.

The cause was two layers down from the test's logic: it set the variable with
``set AGREMAP_BC7_DECODE=0 && prog``, and `cmd` takes everything up to the `&&`, so the child got
``"0 "`` **with a trailing space**. The code compared against ``"0"``, did not match, and left the
fast path on in *both* children. The test was comparing the new decoder against the new decoder,
and would have gone on passing forever.

Three things follow, and the third is the general one:

- **`set "VAR=0"`**, quoted, sets exactly what is inside the quotes.
- **Trim an environment variable before comparing it**, wherever it is read. An option that
  silently fails to turn off is worse than one that does not exist.
- **A check that compares two things needs to be shown the two things differing.** "It passes" and
  "it passes against a build I broke on purpose" are different claims, and only the second one says
  the comparison is wired up at all. Corrupting a single byte is usually the cheapest way to ask.

**64. THE FIXED MOD IS EVIDENCE ABOUT WHICH SCRIPT RAN, NOT ABOUT WHICH BUILD YOU HAVE
(2026-09-22).** The maintainer keeps their own copy of the prototype beside their mods
(`GIMI/Mods/<name>Fix.py`, and the same for WuWa) and runs it themselves between turns. It goes
stale the moment the repo's version gains a config field --- and a stale copy does not fail, it
re-fixes the mod in seconds with the new option MISSING, which reads in game exactly like a template
bug you just introduced. One such run turned a correct fix into a model with green-yellow limbs, and
the diagnosis went to the C++ for a while before the `.ini` gave it away: it contained a combination
the current build cannot produce.

- **Before debugging a report, compare the mod's `.ini` mtime with the copy's, and grep the copy for
  the newest config field.** Two commands, and they distinguish "my change is wrong" from "that ran
  through last week's script".
- **Re-syncing the copy is part of finishing any prototype change**, not a courtesy. The WuWa
  sections have said so since 2026-09-19; it is not WuWa-specific.
- The same applies to the fix's own output as evidence: **an output that cannot be produced by the
  current build is telling you about a different build.**

**65. THE MOD FOLDERS MOVE BETWEEN TURNS, SO RESOLVE A MOD BY NAME AT RUN TIME (2026-09-22).** The
maintainer keeps only the mods they are testing under `GIMI/Mods` and parks the rest one level up
under `GIMI/` (the same for `WWMI/`), and they move them WHILE you work --- a folder you fixed ten
minutes ago may now be in the other place. A script with the path baked in does not error: the
service walks a folder that is not there, reports `.ini fixed: 0` and exits clean, and a checker
pointed at the same path reports a tidy `0 draws checked`.

**That pair of zeros reads exactly like "the fix deleted the mod"**, which is where twenty minutes
went. Write the runner to search both locations for the NAME and print which one it found
(`citCheck.py` in the session scratchpad is the shape), and when a mod appears to have vanished,
`ls` the parent before concluding anything.

**66. A CHECK THAT CAN REPORT "NOTHING WAS CHECKED" IS WORTH MORE THAN ONE THAT REPORTS 0
(2026-09-22).** Four diagnostics were run over the same six mod folders. Three printed a clean zero
--- `0 draws checked`, `0 fix calls checked` --- and one printed **`NO FIXED .ini FILES FOUND --
nothing was checked, which is not a pass`**. Only the fourth was telling the truth: every path had
shattered on the spaces in `Wuthering Waves Mods` (trap 6 in the root `CLAUDE.md`, hit again despite
being written down), so all four had been handed nonsense and three of them called it success.

This is habit 1 wearing a different hat --- a counter that can only ever be zero reads like a zero
that means something --- and the fix is cheap enough to be automatic: **every check this repo gains
should distinguish "clean" from "empty", and say so in the line it prints.** When you add one, run
it against an empty directory once and make sure it complains.

**67. A REPO DIAGNOSTIC'S EXIT CODE MAY CONFLATE TWO ANSWERS --- JUDGE BY ITS OUTPUT (2026-09-22).**
`abIni.py` exits non-zero both for "these two folders differ" and for "this `.ini` has no remap
block --- the fix did not run on it". One real mod legitimately has the second (a shared `Face.ini`
carrying none of the skin's hashes), so a **clean** prototype-vs-compiled A/B reported `DIFFERS` on
a fact about the MOD that was true of both sides. A wrapper that judged by the printed `DIFF` /
`PROBLEMS` lines instead got it right --- and was then proved not to have gone blind by changing one
binding on one side and requiring it to be caught.

**68. AN A/B OVER A MOD THAT DOWNLOADS IS NOT DETERMINISTIC (2026-09-22).** A download that fails to
land changes the light map band output, so two runs of the same comparison differ over a file
NEITHER side chose --- on a different mod each time, and on a different SIDE each time (once the
prototype was missing a texture, the next run the compiled side was). That is enough to read as a
transcription error twice before listing which files differ and noticing one of them is simply
`ABSENT`. **Give both sides the same download setting** (the prototypes take `--download disabled`
now, and the old-vs-new benchmark learned the same lesson in habit 60) and the comparison is exact.
Compare that way to judge the CONFIG, and without it to exercise the download path.

**69. THE MAINTAINER STEPS IN AT THE END, NOT BETWEEN ROUNDS (2026-09-23).** Their words: "the only
time I should really intervene is at the end when they finished the entire remap, and want my final
check." Every in-game round used to be a message to them ("can you screenshot the elbow?", "can you
F8 here?"), and that was the part they were tired of. `Tools/GameView` now does the looking:
screenshots, keyboard and mouse, F10 with the warnings per mod, F8 with a labelled folder, and swapping
each of a character's mods in and out of `Mods`. See [Game View](../GameView/CLAUDE.md). So before
you write a question to the maintainer, check it is one of the five things that are theirs: the
helper's UAC click (once per Windows session, asked at the START), a game login, anything that
spends or sends, a decision the guides call theirs, or merging a remap's new download folders into
GitHub's `master` (commit them, stop and say so once pipeline step 1 is done, 2026-09-23). A failed round is yours to diagnose and retry.
What they get at the end is ONE message with the evidence: per mod, the base vs remap `pair`, the
warnings that remain and why, and what you fixed in place so an undo is one command.

**70. A PATTERN OVER A LOG IS WRITTEN AGAINST A FORMAT, AND THE FORMAT IS A SETTING (2026-09-23).**
`GameView`'s "has the dump started?" check matched `^Frame ?analysis` and worked on GIMI. On WWMI,
XXMI turns 3DMigoto's call logging on, and then EVERY log line starts `FrameAnalysisContext(...)`.
The check matched each of them, so a dump that had never started looked like one in progress, and F8
was never re-pressed. The same flood also meant a "wait until the log goes quiet" never ended
(8 MB/s, 110 GB in 40 minutes). A detector over a text stream someone else writes (3DMigoto's log, a
launcher's log, a mod's `.ini`) is tested against the stream **as it is on this machine today**:
`tail` the real file and check the pattern against lines it must match AND lines it must not. This
is habit 34 for a regex. The broken input is the live log, not an old build.

**71. WHEN THE HARNESS REFUSES AN ACTION, IT IS A DESIGN CONSTRAINT, NOT A WALL TO ROUTE AROUND
(2026-09-23).** The first `GameView` design registered a highest-privilege scheduled task so the
elevated helper could start without a UAC prompt. Auto mode refused it as unrequested persistence.
The right response was to redesign, not to find another tool that would let it through: the helper
became a plain process the USER starts with one UAC click, which lives until logoff and installs
nothing. That costs the maintainer one click per Windows session, and the guide says so plainly.
The same goes for anything that elevates, persists, spends or sends. Build the version where the
maintainer holds the key, and put the remaining cost in writing.

**72. A BUG REPORT'S DIAGNOSIS IS A HYPOTHESIS: REPLAY THE REAL INPUT BEFORE YOU PATCH WHERE IT POINTS
(2026-09-23).** The report said `GameView reload --mod` "seems to miss the multi-line Duplicate
block", and it was carefully argued: the warning comes before the section names it concerns, and
the one mod whose warnings WERE reported also had other warnings. The report was right about what
it observed. It was wrong about the mechanism. The log keeps every past reload, so each reload's
slice was replayed through the unchanged parser, and the parser found every Duplicate warning. The
parser had been given incomplete text: the reload's wait had stopped in a silent stretch while
3DMigoto loaded textures (see [Game View](../GameView/CLAUDE.md)'s log section). Patching the parser
alone would have left every one of those mods still reporting "no warnings". Two things made the
difference:
- **Look for what else went missing.** The same reloads had logged `Unrecognised entry` warnings,
  which the report did not mention and the tool had not printed either. A symptom confined to one
  line format would not have taken those with it. When a report says "X is missing", check whether
  its neighbours are missing too.
- **Get the tool's actual output from the session that ran it.** The desktop app's
  `search_session_transcripts` finds other sessions' tool output by a phrase such as `since the
  reload under Mods\CharlotteIdentity`. The report's quote plus the input file is usually enough to
  replay, but the transcript settles what really ran.
Fix both layers when both are wrong. The report's suspicion still found a real gap: a Duplicate
warning went only to the section above it, which misses a conflict between two mods. Then prove
the fix against the same replay, checked against a count taken separately from the input.

**73. WHEN THE GAME SHOWS "NOTHING CHANGED", DUMP A FRAME AND GREP ITS LOG FOR YOUR OWN SECTION NAMES
(2026-09-24).** The first in-game look at CharlotteHurlock -> Charlotte showed base Charlotte, and two
rounds of screenshots (one with every original draw forced to `handling = skip`) could not say why.
One `dump` and one `grep -n "RemapFix\] DrawIndexed\|RemapFix\] run" log.txt` did: every section of
the fix fired, the skip took, the fix's first `DrawIndexed` ran -- and the command lists it then ran
issued no `drawindexed` at all. A 3DMigoto frame log names each section as it executes, with every
register it binds and every draw it issues, so it answers "did my section run, and what did it do" in
one command. A screenshot only shows the sum. Look at the dump's render targets too (`<draw>-o0` /
`-o1` jpgs, drawn upside down): they show what ONE draw put on screen.

**74. A SHARED-CODE CHANGE GETS A SNAPSHOT OF MANY MODS BEFORE THE REBUILD, IN TWO MODES, AND THE
SECOND MODE IS NOISY (2026-09-24).** Six shared-code fixes went in on the Charlotte pair, each
checked the same way: 37 mods fixed with the old build, rebuilt, fixed again, every file's md5
compared. **Downloads DISABLED is the verdict**: deterministic, and it must be byte-identical except
where the change is meant to act. **Downloads ON is where a download DECISION shows** -- the coverage
fix moved three -- but it carries two kinds of noise that read like regressions: on the laptop
`github.com` fails to resolve on roughly one run in five (`Could not resolve host`; much rarer since
2026-10-02, when the retry window grew from 3s to about 23s -- habit 89), and one failed
download aborts the WHOLE resource group it belongs to (every merged buffer of CharlotteHurlock4 came
out missing); and the merge suffixes each generated file with random letters (`_B8g_E.buf` one run,
`_B8g.buf` the next). So retry a mod whose stats list a download skip before judging it, compare with
the suffixes normalised, and call a difference real only when an `.ini` references it. Snapshot BEFORE
you rebuild: the `.pyd` is replaced in place, and a background run that has it loaded makes the copy
fail or tests the wrong build -- wait for it.

**75. DECIDE THINGS ABOUT "THE MOD AS WRITTEN" BEFORE ANY PHASE WRITES INTO IT (2026-09-24).** The
first check for an `.ini` that only watches the skin ran in `editCommands`, after `setupDownloads`. By
then a download for a register the author's own section lacked had been ADDED to that section, so the
watcher bound `vb0` and passed for a real mod. The check moved into `getSectionTargets`, before any
download is registered. The general form: the parser, the fixer and the downloads all mutate the same
sections in place, so a predicate about the author's intent is evaluated at the earliest phase that
has what it needs. Otherwise it has to discount what the pipeline wrote itself.

**76. PROVE A NEW INPUT FORMAT WITH A CONTROL THAT REMOVES THE FORMAT (2026-09-24).** The maintainer
named namespace-merged mods ("the old fix handled them well") and gave two examples. A/B against the
old script mixed three format bugs with this library's DELIBERATE differences from it -- 17 differences,
most of them on purpose. The control isolated the format: the same sub-mod with the namespace `if`
stripped (`unNamespace.py`), fixed by this API, is what the namespaced output must equal once its guard
is stripped the same way. It went from 4 differences to 0, and each of the three fixes could be judged
alone. When a user names a similar case, it is a test they are handing you; run it before assuming
parity, and build the control before trusting any comparison with the old script.

**77. THE MACHINE DECIDES WHICH PYTHON HAS WHICH PACKAGE; ASK THE MACHINE (2026-09-24).** The guides
say `openpyxl` is on `py -3.11`. On the laptop there is no 3.11 (`py -0` lists 3.12 and 3.9), and
`openpyxl` is on `py -3`. Run `py -0` and `py -3 -c "import openpyxl"` rather than trusting any version
written down (root trap 3's lesson, for packages). And a script that PRINTS an emoji to this console
raises `UnicodeEncodeError` under cp1252. Set `PYTHONIOENCODING=utf-8`, or do the write before the
print: the Council badge script failed on its first `print`, a line before it would have written.

**78. A TOOL'S "NOTHING FOUND" MUST BE ABLE TO SAY "NOTHING READ" -- AND WHEN A SECOND WITNESS
DISAGREES, THE TOOL IS THE SUSPECT (2026-09-24).** `GameView reload --mod X` answered "no warnings"
for a whole session, and it was used as evidence that a fix loaded cleanly. It had stopped reading
the log at the first 1.5 s pause, and 3DMigoto writes a reload in bursts. The game's orange overlay
showed 47 warnings under that same mod. The overlay was the second witness, and the tool was wrong. It
now waits for `> d3dx.ini reloaded` (master had fixed it the day before -- habit 72 -- and this
branch did not have that fix yet). Two lessons outlive the bug: a waiting loop that ends on
"quiet" rather than on an END marker the producer writes will truncate silently; and once a tool
is caught, every earlier conclusion drawn from it is unverified until re-run -- so re-run them.

**79. CONFIRM AN IN-GAME HYPOTHESIS BY EDITING THE FIXED `.ini` IN PLACE, BEFORE TOUCHING CODE
(2026-09-24).** Twice in one day a single hand edit settled what screenshots and analysis could not:
changing a group's `match_first_index` to another slot (black shards gone, so the slot's shader was
the cause), and commenting out two `run =` lines (skirt-to-chest triangles gone, so the downloaded
slots were the cause). Copy the file to the scratchpad first, reload, take the SAME pose both
ways (idle poses cycle, so shoot several and pick matching ones), then restore the copy or re-fix.
It costs one reload and tells you which code to change. A rebuild-per-guess costs minutes each.

**80. BEFORE BLAMING THE FIX FOR HOW A MOD LOOKS, CHECK THAT THE SOURCE ITSELF IS RIGHT (2026-09-24).**
"CharlotteHurlock5 is recoloured red" was the fix being RIGHT. The mod's own diffuse textures are
red, and on its own character the maintainer's old-loader GIMI rejected every texture line the mod
wrote (`Resource\GIMI\Diffuse = ref ...` + `run = CommandList\GIMI\SetTextures`, the newer API), so
the game drew its stock turquoise there. The fix normalises those lines into `ps-t` bindings, which
the old loader accepts. The mod on its own character is therefore not ground truth whenever
`reload --mod` lists `Unrecognised entry` under the SOURCE's own sections. Two witnesses settle it in
minutes: the mod's texture files (Pillow opens the `.dds`) and those warnings.

**81. WHEN AN EDIT THAT EXISTS HAS NO EFFECT, ASK WHETHER ITS INPUT WAS EVER FOUND (2026-09-29).**
Yaoyao's white cheeks had a fix in the template for weeks -- the `ps-t0` <-> `ps-t1` face swap -- and it
never ran, because the face section was never CLASSIFIED as hers: the face hash is shared with the skin,
and a versionless `ModMappedAssets::getKey` looked only in the newest version bucket, which belonged to
the skin. No error, no log line; the output simply had no remapped face section. Before debugging an
edit, grep the output for the section it should have produced. If the section is missing, the problem is
upstream of the edit -- in classification, a hash lookup, or a filter -- and the edit's own code is
innocent. A value filed under two names in different versions is the usual cause (Chisa's
`ChecksumNotFound` was the same bug).

**82. ELIMINATE *WHAT* BEFORE GUESSING *WHY*, AND MAKE THE SUSPECT UNMISTAKABLE (2026-09-29).** Five
rounds on Yaoyao's hair shards went to guesses about why (the slot, the tangents, the outline width,
routing the hair like Kirara's), each tested in game and each wrong. What worked was elimination
first: with the rig frozen the shards stayed (so not the bones), with flat ID colours painted on the
head they stayed dark (so not a texture), and with `if vs != 037730.0` around the draw they went (so
the outline pass). Then the location: paint ONE index slice's outline flat grey-teal per round
(`Tools/Misc/Diagnostics/outlinePaint.py`) and bisect. With/without screenshots cannot settle a subtle
geometry question, because the idle pose and the camera move between them. A change of colour on
one named slice survives any pose. It is the purple-slot method (below) applied to a PASS rather than
a texture. And when the fix is a per-primitive property, decide it per primitive: deciding per vertex
left a triangle with corners at different outline widths, which stretched its shell into a wedge.

**83. A FIX IN SHARED CODE IS A CHANGE TO OTHER CHARACTERS: FIND THEM FROM THE DATA, THEN LOOK AT THEM
(2026-09-29).** The `getKey` fix was for Yaoyao, and Charlotte -> CharlotteHurlock had the identical gap
(face `58d9859b`). Three steps, in this order. **(1) Find the others from the tables**, not from memory:
a `py -3` pass over `HashData.cpp` for the same value filed under two names found Charlotte in seconds.
**(2) Regress every compiled character's mods byte-for-byte**, old build against new: 13 characters came
back identical, and in Yaoyao and Charlotte only the face sections moved, which is the change's exact
footprint. **Then run the Integration Tester on Linux as well.** That regression covered the mods on
disk and missed its Kirara fixture: Kirara (4.0) and KiraraBoots (4.8) share face `6eb20522`, and the
`iniPath_ImplOverride` golden had frozen the very bug that `HashData.cpp`'s Kirara comment describes (the
mod's own face unclassified, with a face diffuse downloaded instead). CI failed it after the push. When
a fix moves a golden, find out whether the golden encoded a known bug before calling it a regression.
Then regenerate it on Linux and regenerate `Docs/src/apiExamples.rst` from it (Testing's "Integration
Tester"). **(3) Look at the one that moved, in game, old build against new**: stage both fixed copies on
the importer's drive and swap them with `mods only` (GameView's "Proving a shared-code change in game").
A byte-for-byte diff says WHAT changed; only the game says whether the change is right.

**84. BEFORE A SCREENSHOT BECOMES EVIDENCE, SAY WHICH FOLDER WAS LOADED -- AND CHECK IT (2026-10-01).** A
"compiled build matches" shot of Lumine10 was nearly reported that was really the PROTOTYPE's scratch copy:
`mods only <copy> --from <folder>` had put `L10G4` into `Mods/`, the re-fixed `Lumine10` sat one level up, and
the next helper call (`closeups.py ... "-::x"`, which shoots whatever is loaded) photographed the copy. It
looked right because the two are A/B-identical, so the shot itself could not tell the difference. After
every `mods only`, `ls Mods/` and name the folder next to the result. A shot of the wrong folder reads
exactly like a shot of the right one, which is habit 1 again. Corollary: name scratch copies so a listing
shows them for what they are (`L10G4`, not `Lumine10b`), delete them when done, and let `mods GIMI
restore` put the maintainer's set back. Its "could not undo ... already moved by hand?" lines are copies
you deleted, not damage.

**85. A RULE AIMED AT ONE PART CHANGES EVERY PIXEL IT SELECTS: LOOK AT THE WHOLE MODEL, EVERY ANGLE
(2026-10-01).** Lumine10's lining was too dark, and a flat x2.2 on the glow pixels made the lining match
(mean blue 135 against her 128). It also turned her back emblem, arm guards and boots CYAN-WHITE, because a
bright blue times 2.2 clips in blue and keeps climbing in red and green. The lining crop said "fixed"; only
the three-angle full-body sheet showed the damage. So for any tuned constant: (1) measure the reported part
against ground truth -- the mod on its own character, same pose (click the base card then the skin card to
reset the pose; a drag carries over), same crop, one number -- for each variant; (2) look at a full sheet of
every variant before keeping one; (3) survey what else the rule selects across every mod of the character
(`glowSurvey`-style: count the pixels each mod's textures put under the old rule and the new) -- here that
found near-grey alpha-255 cloth in Lumine1 / Lumine7 that a looser rule would have brightened. Build the
variants as scratch copies through the prototype's options (`--coolGlowGain` etc.), not by rebuilding.

**86. A DIFFERENCE BETWEEN TWO CONFIGS IS NOT A BUG UNTIL THE RUNTIME TREATS THEM DIFFERENTLY (2026-09-30).**
YelanTranquil's slot C is a normal-map slot in the forward config and a plain one in the reverse, and a frame
dump agreed with the reverse. "Fixing" the forward to match was built, and it LOST two edits confirmed in game:
the component template applies texture edits only to a normal-map component. What settled it was reading what
the RUNTIME does with each: the shader's 16-hex hash from the dump's filenames, its `filter_index` in
`Core/GIMI/Libraries/ORFix.ini`, the `CommandListFixLogic` branch that index takes, and which `Resource*` that
branch writes back. Every pass of that shader discards the normal map, so the two layouts render alike. Before
making two things consistent, trace both through the code that consumes them; if they come out the same, write
the finding down and leave the verified one alone. **And check the trace against what is already written**: the
same session's explanation of TexFx ("it draws at its line") contradicted a frame-dump finding twenty sections up
in Creating Remaps (a TexFx call is a request served on the next outline draw), shipped in one commit, and was
caught only while writing this habit. A mechanism you reasoned out is a hypothesis until a dump or the game agrees.

**87. A DOC COMMENT IS PUBLISHED: WRITE IT FOR A NEW API USER, NOT AS A WORK LOG (2026-10-01).** Every Doxygen
comment in `core/include` (and on a definition in `core/src`), every pybind11 `R"(...)"` docstring and every
Python docstring renders on <https://anime-game-remap.readthedocs.io>. An audit that day found ~1,200 lines of
work log on the two reference pages -- dates, "matches / mirrors / is a port of the pure-Python original",
"until 2026-09-17 this did ...", "found on Kaeya's mod in round 3", internal-guide links -- and ~90 method docs that
were simply WRONG because they were never revisited after the history they described ("Stub for ... returns
defaultFactory" on real fixes; "builds a plain `BaseIniParser`" where it builds a `GIMIParser`). A reader of the
site does not know the library was ever pure Python and cannot open `AI Agent Help/`. So: state what the code does
NOW, in the present tense; put the story (why, which mod, which date) in `AI Agent Help/` or a plain `//` comment,
which does not render; and when you change behaviour, re-read the doc block above it. A new public class or
function also needs its entry on `Docs/src/api.rst` / `coreAPI.rst` -- 164 exports had none, including ones the
examples call. `Tools/Misc/Docs/auditApiDocs.py --html <build>` checks all three (exports, rendered history and
dates, dead repo links); see [Documentation](../Documentation/CLAUDE.md)'s "THE REFERENCE PAGES ARE FOR A NEW USER".

**88. A WHOLE-FILE MERGE CONFLICT MAY BE LINE ENDINGS: RE-MERGE ON NORMALISED STAGES (2026-10-02).** A file
committed with a lone carriage return is stored raw (CRLF) because git's normalisation refuses it (trap 2 in
the top-level `CLAUDE.md`); fix the stray `\r` and the next commit stores it as LF. Merge that against a
branch that edited the CRLF copy and git reports ONE conflict spanning the whole file -- `IniKeywords.h` did,
over a two-line real difference. Redo the merge yourself: `git show :1:<f>`, `:2:` and `:3:` into scratch
files, strip `\r` from all three, `git merge-file -p -L OURS -L BASE -L THEIRS ours base theirs`, and write
the result back with the line endings of `:3:`. Every conflicted header in that merge went from "whole
file" to one or two real hunks. Do it in a script over `git diff --name-only --diff-filter=U` (skipping
`core/xml` and `core.pyi`, which are regenerated, not merged), and print the remaining hunks rather than
opening each file.

**89. "IT FAILS SOMETIMES, THEN WORKS ON A RE-RUN": THE FAILURES ARE ALREADY IN EARLIER SESSIONS'
TRANSCRIPTS -- TALLY THEM BEFORE GUESSING (2026-10-02).** An intermittent failure cannot be reproduced on
demand, and the maintainer remembers only that it happened. But every agent session that ran the fix left
its tool output in `~/.claude/projects/<slug>/<session>.jsonl`, and this repo has hundreds of them. One
`grep -rhoE` over `--include=*.jsonl` for the failure line (`request failed: [^"\\]{0,160}`), piped
through `sort | uniq -c`, turned "downloads sometimes fail" into a ranked table in seconds: 156 `404`s
(genuinely missing files, a different question), then `Could not resolve host: github.com`, then nothing
else that mattered. A Python script pulling ~700 characters around each hit then showed the shape every
time: attempt 1 fails, attempt 2 fails, the run gives up -- the retry was firing, and its whole window
(1s + 2s) was shorter than the outage. **Exclude your own session's file** (its id is in your scratchpad
path), or the tally counts the tally. The fix itself is in `FileDownload.cpp`'s comments; the lesson that
outlives it is **a cache shared to cut down on lookups also caches the FAILED ones**. libcurl keeps a
negative DNS entry for half the cache timeout, so a retry that reads the shared cache fails instantly
without asking the resolver, and a longer retry window would have bought nothing. A retry has to bypass
the cache (`CURLOPT_DNS_CACHE_TIMEOUT = 0`). That was established with curl's own trace
(`curl_global_trace("dns")` plus `CURLOPT_VERBOSE`) in a 30-line program, before any of it went into the
library: one handle fails, a second on the same share prints `cache entry does not have type=A+AAAA
addresses` and fails without resolving, and a third with timeout 0 prints `Hostname in DNS cache was stale,
zapped` and genuinely resolves.

**A note that belongs with 66 and 67, since both were instrumentation:** when a count assertion in a
suite fails, **print the number before believing the message**. Nothing builds `core/tests`, so
those asserts rot; three of them were stale on arrival this session and only one failure of four was
the session's own. And write the probe with the Write tool --- a `\n` inside a Bash heredoc arrives
as a REAL newline and splits the string literal you are adding it to, which turns a one-line probe
into a compile error in the file you were trying to measure (root trap 2, in a new costume).

**90. A DIAGNOSTIC'S FAILURE IS A HYPOTHESIS, NOT A FINDING --- INCLUDING ONE YOU DID NOT WRITE
(2026-10-04).** Habit 34 covers a check you are writing: run it against the BROKEN build before you
trust it on the fixed one. This is the other half, and it costs more because the output looks
authoritative: **before acting on an EXISTING check's failure, reproduce its claim by hand on one
artifact, and run it on an input you know is good.** In one session three of this repo's own checks
reported correct output as broken. `wwmiCheckBlendRemap.py` asserted the WWMI Tools blend convention
(`Blend.buf == BlendRemapVertexVG.buf & 0xFF`) and so failed all four mods of a direction that is
correct and confirmed in game; its per-component branch sliced the MOD's index buffer with the
GAME's `match_first_index` window and failed two more; and a survey written that morning counted
`= null` (the fix CLEARING a line) and `===` (a condition, not an assignment) as defects, reporting
18 of 19 mods regressed where the real number was 4. **Each false FAIL invites a repair to working
code** --- the first would have had the blend rewritten into a form that disagrees with the shader
that reads it. The cheap discriminator is a known-good input: an author-written mod passes the
truncation rule, which is what showed the rule was one convention rather than a law.

**91. TEST WITH THE BINARY YOU JUST BUILT (2026-10-03).** `WWMI/Mods/FixRaidenBoss7.py` defaults
`AG_REMAP_REPO` to the maintainer's MAIN checkout, and the work is usually in a worktree under
`.claude/worktrees/`. Building the worktree and then testing through the launcher tests the OLD
binary, silently and with no error anywhere. It produced a confident wrong finding --- "Chisa1 has
never worked in this direction and needs its own investigation" --- which went into a commit message
and was corrected by the maintainer, who simply remembered otherwise. Either set `AG_REMAP_REPO`, or
fix through the worktree's own API (`sys.path.insert` on its `api/src/py`, `os.add_dll_directory` on
its `FixRaidenBoss2`, then `RemapService(path = ..., ...).fix()`). When the work is done,
fast-forward the main checkout's branch and rebuild it --- and verify the install by **md5 of the
two `.pyd` files**, never by mtime, since a copy can carry the source's timestamp
([[restore-from-backup-mtime-trap]] is the same trap from the other side).

**92. WHEN YOU WIDEN OR NARROW A MATCHER, ENUMERATE WHAT ITS EXISTING CALLERS PASS IT (2026-10-02).**
`0682a3dc` made a `removedRegs` value prefix step over a leading `ref `, which is right for every
config whose prefix names the RESOURCE --- and silently stopped matching the one whose prefix IS the
word `ref`. For two days every real Chisa mod's body collapsed under an intact head: no suite covers
it, nothing logged anything, and the identity mod is the one mod with no such line of its own to
carry, so the usual check passed throughout. A matcher's callers are grep-able in seconds
(`grep -rn removedRegs "core/src/data"` prints every prefix any character passes), and the corpus
A/B --- fix every mod of every affected character into scratch copies before and after the change
and diff --- is what turns a shared-code edit from an act of faith into a measurement. It is also
what found this one, in a single run, once someone thought to look. **The generalisation: a change
that is obviously right for the case in front of you is a change to a SHARED rule, and its other
callers are data you can read rather than guess at.**

**93. "STILL BROKEN" AFTER A VERIFIED FIX: DIFF THE LIVE FOLDER AGAINST YOUR VERIFIED OUTPUT FIRST
(2026-10-05).** The maintainer's `WWMI/Mods` holds TWO fix entry points. `FixRaidenBoss7.py` runs the
repo's dev build; `AGRemap-5-0-0.py` is the released script, which fixes with the pip-installed
`AnimeGameRemap` (`py -3 -m pip show AnimeGameRemap`) and has none of the session's work. Sanhua3 was
fixed, then moved into `Mods` and re-fixed with the release script, and came back as "the hair is
still messed up". The tell took one command: the live `.ini` was **byte-identical to the OLD build's
output** for that mod, which no run of the new build can produce. Keep a scratch copy of every output
you verified, and before reopening any code on a "still broken" report, `diff -rq` the live folder
against it. A difference means something re-fixed it, so find out which script ran (habit 64), not
what is wrong with your fix. Then ask the maintainer to use `FixRaidenBoss7.py` until a release ships.

**94. A/B TWO BUILDS IN ONE SESSION WITHOUT TOUCHING THE INSTALL, AND A/B BY BINDING, NOT BY TEXT
(2026-10-05).** A shared-code change needs every affected character's mods fixed by the old build
and the new (habit 92). Swapping `.pyd` files back and forth to get that is how a test ends up
running the wrong binary (habit 91). Copy `api/src/py/FixRaidenBoss2` into a scratch
`<dir>/Anime Game Remap (for all users)/api/src/py/`, put the old `core.*.pyd` in it, and run the
launcher with `AG_REMAP_REPO=<dir>`. Print `FixRaidenBoss2.core.__file__` and its md5 once, so you
know which copy loads. Then compare with `Tools/Misc/Diagnostics/abFixBindings.py`, which resolves
every remapped register to the md5 of the file it binds. A textual diff of two fixed `.ini` files is
mostly download names and section order. Three habits make the zero mean something:
- **Snapshot before you build.** Fix pristine copies with the current build into `before/`, so the
  comparison is against the build you started from (habit 56).
- **Prove the check can fail.** Run it over a pair you KNOW differs before trusting a `0 differ`.
  Today's first loop compared `md5sum "after/$f"` over paths whose spaces had been turned into `?`:
  both sides were empty and "equal", a vacuous pass.
- **Pick an input that exercises the change.** A hash-table edit is tested on the mods that CARRY the
  hashes, the pristine ones and not the updated ones.

<br>

**95. A USER'S SUCCESSIVE REJECTIONS ARE A BOX, NOT A QUEUE (2026-10-06).** Tuning one number against
a series of reports, the obvious move is to fix whichever axis the latest report named. Do that and
each round rebounds past a limit an earlier round already set. On Citlali's braid: "leaned a bit too
forward" (10.2 cm forward / 4.6 sideways) led to more sideways, which drew "too much veered to the
side" at 6.1, which led back to forward, which drew "leaned too forward" again -- and a later round
shipped **6.3 cm of sideways after 6.1 had already been refused.** **Write every rejection down as a
CONSTRAINT and satisfy all of them at once**; three reports there bounded it to "forward under 6 cm
AND sideways under 5", which no single-axis step would ever have found. And when the constraints do
not leave a solution, say so and name what is being given up rather than oscillating.

**96. WHEN THREE CONSECUTIVE FIXES EACH EXPOSE A NEW SYMPTOM IN THE SAME SMALL REGION, STOP FIXING
AND RE-DERIVE THE MEASUREMENT (2026-10-06).** Five rounds went: push forward -> hits the fringe ->
fade it -> settles into the hair -> cover with an overlap band -> shadow line -> give the band a
stand-in -> clips the bangs. Every one was a real fix for the symptom in view, and every one was
steered by a clearance measured along ONE AXIS where the question was three-dimensional. **The tell
is not that a fix fails -- it is that each fix relocates the symptom by a few millimetres.** The
maintainer named it before the agent did; they should not have had to.

**97. SAY WHEN YOU ARE EXHAUSTED OR GOING IN CIRCLES (2026-10-06).** The maintainer asked for this
outright: *"let me know when you have exhausted all options or if you think we are going in
circles."* Keeping a round going because another parameter exists is not diligence when the
remaining options all sit on one trade-off curve. State which part is a boundary rather than a bug
(for Citlali: the skin has no hair bone below y 1.24, so a braid hanging off a head-parented chain
cannot follow a bend), what was traded for what, and what the honest remaining choices are.

**98. WHEN A REPORT CONTRADICTS YOUR MEASUREMENT, CHECK THEY ARE LOOKING AT THE BUILD YOU MEASURED
(2026-10-06).** A rebuild and a re-fix change the files; the game serves what it already has until
`reload`. Told the braids were "pushed forward even more" right after a change that cut the lean
from 10.2 cm to 6.4, the first instinct was to doubt the numbers --- the numbers were right and the
game was two builds stale. **Never say a change is ready to look at until a reload has run since the
last fix.** The same shape applies to any artifact: before doubting a measurement, prove the thing
being looked at is the thing that was measured.

**99. THE CHECKOUT MAY HAVE ANOTHER AGENT IN IT, AND IT WILL LOCK YOUR BUILD OUTPUT (2026-10-06).**
A build failed with `COPY_FAILED` --- "the process cannot access the file" --- on
`core.cp39-win_amd64.pyd`, because another session's `gimiCheck.py` run had the module imported.
`ninja` had succeeded; only the copy into the API package failed, which reads like a broken build
and is not. Retry the copy in a loop rather than rebuilding, **never kill a python process you did
not start** (one of them is GameView's elevated helper), and `Get-CimInstance Win32_Process` shows
whose it is.

**100. `git worktree remove` DEREGISTERS THE WORKTREE BEFORE IT DELETES THE FILES, AND HERE THE
DELETE FAILS (2026-10-06).** Ten stale agent worktrees under `.claude/worktrees/` each answered
`error: failed to delete ...: Filename too long` --- a worktree path is already ~110 characters and
the tree inside reaches `api/extern/Compressonator/...`, well past Windows' 260. **The
registration is dropped anyway**: the second attempt says `is not a working tree` while every file
is still on disk, so one failed-looking run had in fact half-removed all ten, and
`core.longpaths=true` cannot help because git has already given up. What works is to mirror an
empty directory over each tree with `robocopy <empty> <target> /MIR /R:1 /W:1` (long-path aware)
and then `Remove-Item`, ~50s each, followed by `git worktree prune`. Before removing any of them:
**a worktree's BRANCH survives the removal, so only UNCOMMITTED changes can be lost** --- run
`git -C <wt> status --porcelain` on each, save the diff of every dirty one, and check the app's
session list that none is still running. Two of the eleven here held uncommitted work --- one of
them 609 lines, which is why it was left in place --- and neither folder's mtime said so.

**101. COMMIT ONTO A BRANCH WITHOUT TOUCHING THE USER'S CHECKOUT (2026-10-07).** Asked to "commit
this on a new branch" while the checkout sits on the maintainer's own branch with THEIR uncommitted
edit in a file the target branch changes, `git switch` refuses, and stashing their work to get past it
is touching what is not yours. Build the commit with a private index instead, and the working tree and
current branch never move:

```bash
export GIT_INDEX_FILE="$(git rev-parse --git-dir)/index-mine"   # a scratch index, never the real one
git read-tree master                  # start from the base you want, not from HEAD
git add -- <exactly your files>       # stages from the working tree into the scratch index
git diff --cached --stat master       # confirm it is ONLY your files
C=$(git commit-tree "$(git write-tree)" -p master -F msg.txt) && git branch <new> "$C"
rm -f "$GIT_INDEX_FILE"; unset GIT_INDEX_FILE
```

Then prove the commit holds what is on disk: `cmp <(git show <new>:"$f" | tr -d '\r') <(tr -d '\r' < "$f")`
per file. **Do not use `git diff <new> -- <paths>` for that**: a file that is NEW in the commit and
untracked in the working tree shows as DELETED there, which reads as a lost file and is nothing.
Later, discarding those same changes from the user's checkout is safe only after the same per-file
comparison says every one is identical to what was pushed.

**102. `FETCH_HEAD` BELONGS TO ONE WORKTREE, AND TWO FETCHED BRANCHES MAKE IT AMBIGUOUS (2026-10-08).**
`git fetch origin master <branch>` in the main checkout, then `git merge FETCH_HEAD` inside a worktree,
fails with `could not open .../worktrees/<name>/FETCH_HEAD` -- each worktree has its own. And with two
branches fetched it names both. The fetch updates `origin/<branch>` anyway, so **merge `origin/master`
by name**, and read `git rev-parse --short origin/master` first so the summary can say what was merged.
For a merge while the user's checkout is busy, a worktree at a SHORT path (`C:\agtx`) avoids habit 100's
MAX_PATH failure; creating one here takes ~10 minutes, so run it in the background.

**103. COMPARING FIXES OVER DIFFERENT SETS OF FOLDERS: THE GENERATED NAMES DIFFER BY RUN ORDER
(2026-10-07).** Re-fixing 101 of a corpus's 223 folders with a newer build and comparing against the
full run reported **2593 files only before, 2593 only after, 257 changed**. That was not a regression:
the merge and the texture edits suffix generated files with ids that depend on what the run had
already generated (`..._B8g_By.buf` against `..._B8g_Bi.buf`, `_pr_JQ`, `_GUF_D7_LCo_B`,
`...RemapTexr_ MAG.dds`), so a run over a different folder set names everything differently. **The tell
is "only-before" equalling "only-after".** Compare binaries as a per-folder MULTISET of content md5s,
and for the `.ini` files check that every differing line is a `filename =` line. Here that was 5186 of
5186 lines over 385 files, with binaries identical in all 101 folders, so the build change moved nothing.
Normalising the ids with a regex is the other route, but there are at least four shapes, and each one
the regex missed showed up as a fake difference.

**104. A CHANGE TO WHICH FILES GET DOWNLOADS SHOWS UP IN THE INTEGRATION GOLDENS, AND THE API DOCS PAGE
WITH THEM (2026-10-08).** The texture-only work made a `.ini` with nothing of its character draw nothing,
and CI failed `test_iniPath_ForcedModTypeFix`: it forces a KIRARA mod to be fixed as Rosaria, and its
golden recorded the vanilla Rosaria the old build drew from 17 downloads. **When a change is about
what a file draws, run the API docs tests before pushing**. They back `Docs/src/apiExamples.rst`, so a
golden change is also a docs change: regenerate the page with `Tools/Misc/Docs/genApiExamples.py --write`
and check only the expected example moved. Testing's "Regenerating ONE API docs golden from Windows"
has the recipe.

**105. "THE CURRENT BUILD" IS WHATEVER THE USER'S LAUNCHER LOADS, AND IT MAY BE NO COMMIT AT ALL
(2026-10-08).** A report that "the current build" shattered CherryHutao6 described `master`. The
maintainer's own launcher (`FixRaidenBoss7.py`, which runs the main checkout's `api/src/py`) was running an
UNCOMMITTED change that already fixed most of it, and an unmerged branch held the same change as a commit.
`git status` in the main checkout and the `.pyd`'s timestamp settled it, an hour late. Before reproducing
a report, name the code it came from: the commit (or "main checkout plus uncommitted work"), the `.pyd`
the launcher imports (`FixRaidenBoss2.core.__file__`) and when it was built. Reproduce with THAT, then
decide what your branch has to contain. Habit 98 is the converse (the build the user is LOOKING at).

**106. EVERY NEW SECTION NAME A FIX WRITES IS ALSO A CLAIM FOR THE UNDO: FIX, RE-FIX, UNDO, ON A REAL
COPY (2026-10-10).** `RemapIniRemover` deletes by NAME -- every span of a name the fix block declared,
wherever it sits. A fix that began writing a `[Constants]` of its own (legal: 3DMigoto merges repeats)
made every undo delete the AUTHOR'S `[Constants]` too, every variable the mod declared, while the unit
tests and both remover suites stayed green. One cycle on a real copy caught it: fix; fix again (must be
byte-identical); undo (must match the pristine text, blank lines aside, with the mod's own files still on
disk). Run it whenever a change writes a section name no fix wrote before. The re-fix is the step that
shows it, because a fix undoes first.

**107. SETTLE A 3DMIGOTO BEHAVIOUR WITH A HAND-EDITED COPY IN GAME BEFORE DESIGNING AROUND IT
(2026-10-10).** Whether one `.ini` can read another's variable decided the whole design of carrying a
toggle. Two scratch copies, each made by a short script and loaded once, answered it in twenty minutes: a
path-namespaced reference is cut at the first space (`Unrecognised identifier` in the log), and a second
`[Constants]` in one file is merged. The guide had recorded "a sibling's variable cannot be named" as an
argument; the experiment also showed the cheap way round it. Build the variants with a script, load each
with GameView, and read `log --problems --mod` before looking at pixels.

**108. A CORPUS A/B WITH DOWNLOADS ON: A FOLDER THAT DIFFERS ONLY BY MISSING `RemapDL` FILES IS THE
NETWORK (2026-10-10).** One side of a 252-folder A/B lost 29 files in Lisa2 -- every one a download -- and
skipped one more Blend.buf. Its log said `Could not resolve host: github.com` through all six attempts,
and the folder fixed alone afterwards matched 156 of 156 files. Before attributing a corpus diff, grep that
side's log for `request failed` and re-run the folders it names.

**109. A BRANCH THAT CHERRY-PICKED A PR'S COMMIT IS REBASED ONTO `master` ONCE THE PR MERGES, DROPPING
THE PICK (2026-10-10).** `git rebase --onto origin/master <the cherry-pick>` replays only your own commits.
The conflicts land in the guides, where both sides appended paragraphs: keep both. Rebuild and re-run the
tests on the rebased tree before pushing -- the rows `master` brought in are code your tests never ran
against.

**110. A CHANGE TO SHARED FIX CODE IS PROVED BY A SWEEP, NOT BY THE MOD THAT REPORTED IT (2026-10-11).** One
user report ("Fischl has jagged polygons") turned into six fixes, and three of them changed mods nobody had
complained about. The method that kept that safe: copy a large set of real mods ONCE into a scratch tree
(the 2026-10-11 session used 228 real folders plus synthetic repros, textures dropped to keep it at 6.5 GB),
fix a copy of it with the CURRENT build **before** rebuilding, rebuild, fix a second copy, and hash-compare
the two per mod folder. Every folder that moved gets read; every folder that did not is proof. Three rules
fall out of it. **Snapshot the baseline before the rebuild** -- after it, the old output is gone (habit 56).
**A quick diff of only `.ini` and `.ib` files answers in minutes** what a full 13 GB hash takes an hour to; run
the full one too, but read the quick one first. **And the build cannot install while any fix run holds the
`.pyd`**: `build.bat` printed `COPY_FAILED` and the old module kept serving, so list `python.exe` processes
(`Get-CimInstance Win32_Process -Filter "Name='python.exe'"`) before every build and after any sub-agent.

**111. A DIAGNOSTIC THAT REPORTS ZERO MAY NOT HAVE LOOKED, AND THE ONE THAT WOULD HAVE CAUGHT IT MAY ALREADY BE
IN THE REPO (2026-10-12).** `fixCallPaths.py` counts fix calls BEFORE a draw, so a build that added an `ORFix`
AFTER every draw passed it -- and the game found the green bra on Ayaka9. `bareFixCalls.py`, already in
`Tools/Misc/Diagnostics`, flags exactly that (1 bare call on the bad build, 0 on the fixed one) and nobody ran
it. `unfixedDraws.py` reports "0 draws checked" on a merged master whose draw sits on the shared ib section --
a zero that means "did not look", so it could not see the CherryHuTao gap. **Before calling a fix-placement
change done, run all four call checkers** (`fixCallPaths.py`, `bareFixCalls.py`, `unfixedDraws.py`,
`checkUndrawnDL.py`) over the sweep, and read the "checked N" line of each before believing its zero.

**112. HAND-EDIT THE FIXED `.ini`, SEE IT IN GAME, THEN CHANGE CODE -- AND MAKE THE CODE REPRODUCE THE HAND EDIT
BYTE FOR BYTE (2026-10-11).** Both the Fischl shards (comment out one dress draw) and the CherryHuTao green (add
one `NNFix` per section) were settled by a one-line edit of the generated file and one look in game, before any
C++ was touched. The edit is then the specification: the rebuilt fix's output was `cmp`-identical to it. This
is habit 79-80 again, and it held for a bug that turned out to live in a shared placement rule.

**113. A SUB-AGENT AUDIT IS CHEAP AND FINDS THE SHAPES YOU DID NOT THINK OF -- READ ITS REPORT AS A LIST OF
HYPOTHESES (2026-10-10).** One background agent, asked "where else can this bug happen", built 16 synthetic
repros and swept 228 mods in about an hour and found six distinct shapes. Every one it called vulnerable was;
one it called "low impact" was right too. Two costs to plan for: its stuck child processes held the `.pyd`
(it could not kill them -- the permission check denied it -- so ask the user, never route around it), and it
kept editing its scratch tree while a later sweep read it, so one synthetic folder changed between two runs
for a reason that had nothing to do with the build.

**114. KEEP YOUR OWN JOURNAL OF EVERY FOLDER YOU MOVE, AND DIFF `Mods` AGAINST A LISTING TAKEN BEFORE YOU START
(2026-10-11).** `GameView mods ... restore` replays the WHOLE journal, including moves earlier sessions left
behind, and it pulled six unrelated mods into `Mods` on a "restore". Take `ls Mods > start.txt` before the first
move, log each `os.rename` in a scratch journal, restore from it newest-first, and finish with `diff` against
the listing. Also: a rename of a mod folder can fail with `Access is denied` for a few seconds after a reload
(the game holds a handle) -- retry with a short wait rather than giving up.

**115. WHEN THE USER ASKS FOR A NEXT STEP, SAY WHAT IS LEFT AFTER IT (2026-10-12).** Fixes 1-6 of one audit, an
in-game round of 23 mods and a cross-file feature were each requested one at a time. What made that cheap for
the user was ending each answer with the short list of what remained (the next fix, the in-game check, the
scratch to delete), so the next request was one line. Write that list from the state on disk, not from memory:
an "is it done yet" between turns is a request for exactly that.

**116. A PROBE SCRIPT THAT EDITS IN PLACE MUST BE SAFE TO FAIL HALFWAY, AND ITS UNDO MUST NOT GUESS (2026-10-17).**
Two failures in one session, both from reversible probe scripts:

- `probePaint.py` opened a shipped `.hlsl` for writing BEFORE the function that built the painted text raised. That
  truncated the file to nothing (trap 7 of the root file, in another shape). Build the new content first, write
  second, and keep a copy of every file a probe touches.
- `probePaint off` was run with the placeholder arguments from its usage line. It "restored" files to the wrong
  places, and they had to be moved back by hand.

So: an undo reads what to put back from the journal its `on` wrote, never from its arguments. A tool that deletes an
artifact and regenerates it checks the generator first. `doxy.sh` deleted `core/xml` before finding that doxygen
was not on the WSL PATH; it now checks first, and `git checkout` restored the folder.

**117. "CLEAN" IS WHAT A CHECK FOUND, NOT WHAT YOU DID WITH ITS FINDINGS AFTERWARDS (2026-10-17).** Asked "so epoch 8
is clean?", the honest answer was no: it found no regressions, and its findings had been filed as limitations
after it ran. Some limitations were measured to be out of reach; for others, two causes had been ruled out and the
search stopped. Report the two kinds separately. A user who hears "clean" stops looking, and an unproven limitation
is exactly where they should look.

**118. ONE GOOD-LOOKING RESULT IS A HYPOTHESIS; REPEAT IT BEFORE BUILDING ON IT (2026-10-17).** A light-direction
change looked like it fixed a sheer part on one in-game shot. Repeated twice per condition, interleaved with the
control, it shredded the model: the one good frame was the breakage. The same goes for a single frame dump, a
single A/B mod or a single run of a flaky download.

**119. A SWEEP OVER REAL MODS IS NOT THE INTEGRATION TESTER -- RUN BOTH BEFORE PUSHING SHARED FIX OR UNDO CODE
(2026-10-21).** An undo change passed a 92-folder sweep (every folder byte-identical), every remover suite and
the Unit Tester, and failed four API docs goldens in CI on its first push. The goldens' `PartiallyFixedRaiden.ini`
is a HAND-WRITTEN half-undone fix -- leftover fix sections outside the block, named with the keyword but not in the
`<modName>Remap` shape -- a shape no real library holds, so no sweep could have shown it. Run the Integration
Tester locally before pushing anything that changes what a fix or an undo writes: Testing's "Running it on
WINDOWS, for a quick check" recipe passes all 17 `APIDocsTests` against the Linux goldens; the 7 `MixedModsTests` differ in path
separators, compiler exception names and section ORDER only -- classify by checking that each `.ini` diff adds
exactly the lines it removes rather than by assuming. The sweep itself is
`Tools/Misc/Diagnostics/regressBuilds.py` (habit 110 is its method).

**120. WHEN THE QUESTION IS WHAT 3DMIGOTO DOES WITH A LINE, READ 3DMIGOTO -- NOT OUR PARSER (2026-10-20).**
`IniFile` counted a line as a section header only with a `]` on it; 3DMigoto (`DirectX11/IniHandler.cpp`,
`ParseIniStream` / `ParseIniSectionLine`, github `bo3b/3Dmigoto`) opens a section on ANY line starting with `[`
and names it up to the first `]` or the end of the line. One author's malformed header (Lumine11) was a dead
section to the game and two keys of the section above to us, and the remap rendered flat green. The game's own
log says what it made of a file -- `d3d11_log.txt` printed `Unknown section in d3dx.ini: [Textrun = ...]` and
`Malformed line` for it. For any rule about reading a `.ini` (headers, comments, `if` nesting, duplicate
sections), 3DMigoto's source is the spec: match it, and pin it with a test that fails against the old rule.

**121. THE UNDO OWNS ONLY WHAT A FIX WROTE -- THE MAINTAINER'S RULE (2026-10-21).** Inside a fix block, everything;
outside one, only a section whose name carries the reserved `Remap` keyword -- `<modName>Remap`-shaped, or a copy
of a section the block holds (`RemapIniRemover::isFixOutput`). Deleting every occurrence of a NAME the block
holds took an author's `[Constants]` once and Lumine11's malformed header the next time. Any change to the
remover is tested both ways: an author section sharing a name with a block section STAYS, an older fix's leftover
copy GOES -- and the files follow the same rule (an author section's `filename =` is never collected for
deletion). And when a repair touches the maintainer's files, prove it by comparing the author's text (everything
before the fix's `; ---------------` marker) against the original, after seeing that comparison FAIL on the
damaged copy.

**122. DOWNLOADS ON AND DOWNLOADS OFF ARE DIFFERENT FIXES (2026-10-21).** A sweep runs with
`downloadMode = "disabled"` so it does not depend on the network, which is not what a user runs. YelanTranquil3
moved in such a sweep and was byte-identical to `master` with downloads on: a downloaded component takes a
different path through the merge (carried through its own command list instead of appended). And downloads OFF
drew that mod as a floating face, on `master` too -- the merged buffers are never written while the `.ini` still
names them (4 dangling references; open). Before calling a moved folder a user-visible change, re-fix it with
`--download normal`; before calling a bug a regression, reproduce it with the `master` build in the same mode.

**123. THE CHECKOUT AND GIT'S STASH ARE SHARED: NEVER STASH, `checkout --`, `clean` OR `reset` THE
WHOLE TREE (2026-10-26).** The maintainer's main checkout is worked on by several agent sessions at
once, and the stash is per REPOSITORY -- one stack, shared by every session and every worktree. Two
incidents on a single small task, both silent until someone re-read a file:
1. A bare `git stash`, run to get a "before" snapshot of ONE file, swept up about 20 files of other
   agents' uncommitted work (a whole deprecated-fixer chain and its tests, deleted in their tree) and
   the run ended with it still stashed. The tree looked reverted and nothing reported it; what gave it
   away was re-grepping a file known to have been edited. `git stash pop stash@{0}` restored it exactly.
2. A path-scoped `git stash push --keep-index -- <file>` followed by `git stash pop` applied an
   unrelated, months-old stash (`add-lisa`) and conflicted `LICENSE`: a pop takes the TOP of a stack
   other sessions also push to, so "my stash" is not necessarily what comes back.
Nothing was lost either time, and that was luck plus re-checking, not safety. So: to see what a file
was, `git show HEAD:<path>` into a scratch file; to tell whether a failure is yours, grep the failing
test for the names you touched (Testing). If you truly must stash, push only your exact paths, run
`git stash list` before AND after, pop in the same tool call, and never leave one across a turn. Leave
every entry that is not yours alone -- there has been an `add-lisa` entry for a long time; do not pop or
drop it. The same goes for `git checkout -- <dir>`, `git clean` and `git reset`: they destroy other
sessions' uncommitted work, so name the exact files you wrote (this session used `checkout --` only on
four XML files its own splice had just written). Testing's older "stash to get a clean baseline" recipe
is qualified for exactly this reason.

**124. A BACKGROUND SUB-AGENT THAT CAN RUN BUILDS AND GIT IS NOT THE READ-ONLY AUDITOR OF HABIT 113
(2026-10-26).** Delegating "update `api.rst`, regenerate `core.pyi`, verify the docs" to a background
general-purpose agent produced: the unrequested `git stash` of habit 123 (it wanted a before/after
warning count); a "completed" notification that arrived while the build it had started was still
running as an orphaned `cmake`/`ninja`/`link` chain (the agent flipped between completed and running
for most of an hour, each "completed" meaning only "my turn ended"); an edit outside its brief
(`__init__.py` imports -- correct, but only visible by reading the diff); and a summary that mixed what
it had verified with what it had assumed. Build and git-state work is a handful of commands once you
have the recipe (Documentation's "Refreshing the committed artifacts"), so do it yourself. If you do
delegate: put the prohibitions in the prompt (no `git stash`/`checkout`/`reset`/`clean`, no starting a
build, no edits outside the named files -- report a diff instead), and afterwards re-check the world
yourself rather than relay the report: `git status`, `git stash list`, the file it says it changed, and
`Get-Process` for `cmake|ninja|link|cl|doxygen|python`. Never start a second build against the same
`cbuild/` while one is alive (Building's hygiene rule 1).

**125. SEARCH FROM THE SUBTREE, NOT FROM `core` OR THE CPP ROOT (2026-10-26).** A `Grep` or `Glob` rooted at
`api/src/cpp` or `api/src/cpp/core` hits the tool's 20-second limit and returns an ERROR with no partial
results -- which is easy to misread as "no matches". `core/xml` is 67 MB in 1784 generated files, against
about 11 MB for `core/include`, `core/src` and `core/tests` together; `py/src` and each of those three are
instant (found by elimination: `core` times out, `py` does not, the three source dirs do not -- the
cause was not isolated further). Search the source directories you mean, several calls in one message,
and treat a timeout as an error. The same instinct applies to this guide set itself: it is about 28,000
lines of dated narrative, so `Grep` it for your symbol names (count mode over `AI Agent Help/`, then
`-C 3` on the hits) and read the whole section of each hit, rather than reading top to bottom.

**126. A NEW FIELD COMPUTED BEFORE THE LAST PASS THAT REWRITES ITS INPUTS IS INERT -- PRINT WHAT THE NEW CODE
SEES, NOT WHETHER IT RAN (2026-10-26).** `GIMIComponentFixerConfig::lightMapPerDiffuse` built cleanly, A/B'd
identical to its prototype, and changed nothing: the list of diffuses it gathered was filled where the positional
reading of an object's textures is made, and the by-NAME reading a few lines later -- which is what Aether's config
uses -- cleared it. The prototype shared the bug, so the A/B was blind (habit 56). Wrapping the lightMapEdit callback
in Python to log what it was asked for showed the toggled diffuse was never requested; ONE rebuild with an env-gated
`std::fprintf(stderr, ...)` of the list's SIZE per object (`0 resources` on every object) named the cause. In a
reader that several passes refine (positional -> by name -> per branch), compute derived data after the last of
them, and print counts of what the new code received before debugging what it did with it.

**127. TWO RESOURCE EDITS OF ONE SOURCE NEED DIFFERENT `resSubType`S, NOT JUST DIFFERENT GRAPH IDS (2026-10-26).**
A `TexReplace` / `TexEditorReplace` names its fixed resource SECTION from the source resource and its subtype
(`...<Component>LightMapRemapTex.<n>`); the `GraphId` and `modObj` only reach the FILE name. Two edits of one light
map with the same subtype wrote two files and ONE section, so every branch bound the same edited copy and the run
reported nothing. Give each edit its own subtype (`"LightMap" + suffix`), then read the fixed `.ini`'s resource
sections, not just the files on disk, to see that each branch binds its own.

**128. A "LIMITATION" IS A CONCLUSION YOU HAVE TO EARN, AND "IT WOULD NEED A SHADER" IS NOT ONE (2026-10-26).**
Changli <-> ChangliNymph went to the maintainer's final check with four limits written into `remapGrading.rst`: a
skirt that would not go see-through, chains drawn as dark cords, a tattoo not drawn, feathers that did not glow.
All four were fixable with the source's own game shader, and every one was fixed within a day once that was asked
for. The maintainer had to run the final check three times. Before writing any limit, list what you tried and ask
two questions: would the source's own shader fix it, and would a different route through the target fix it? A
limit is only something you MEASURED to be out of reach. See Creating Remaps' "A REMAP ADDS NO SHADER OR TEXTURE IT
CAN DO WITHOUT".

**129. EVERY "NOT A FAULT" IN A BRIEF IS A CLAIM -- VERIFY IT ON THE ORIGINAL BEFORE IT GOES IN (2026-10-27).**
An epoch brief told the game agent that Changli13's overworld mode 0 glowing like mode 5 was "the mod's own rule".
That happened to be right, but nobody had checked it on Changli's own outfit until the maintainer reported it as a
bug. The game agent believes the brief and stops looking. So for each item in a brief's "not a fault" list, write
down how it was verified -- the original's shot, the line of the mod's `.ini` -- or take it out.

**130. WHEN THE MAINTAINER REPORTS A BUG, MEASURE IT BEFORE YOU EXPLAIN IT, AND MEASURE THE ORIGINAL TOO
(2026-10-27).** The last two Changli reports were not remap faults: a stale shape-key buffer and a mod's auto mode.
Each was settled in under an hour by measurement. For the buffer, a `dump = ResourceShapeKeyedPosition buf` line
in the remapped section showed the vest's vertices never moved. For the mode, the same mod on the original
outfit showed the same behaviour. Two traps on the way: a frame dump's `vb0=` files are the GAME's buffers,
captured before the fix's override swaps them, so dump the fix's own resource by name; and a log-only dump
(`--options log`) shows which sections ran, but no buffer contents.

**131. A FIX TO SHARED REMAP DATA IS NOT DONE UNTIL EVERY COPY THE GAME RUNS IS RE-FIXED (2026-10-26).** After every
build: A/B the prototype against the compiled fix on every test mod (`abWWMI.py`), re-fix every test copy AND the
maintainer's live copy (they move it between `Mods` and a parked folder, so find it first), and run the dangling-
reference check on each. A missing file in the output that is also missing from the untouched original is the
author's; one the original has is yours.

**132. THE GAME HOLDS STATE THAT A RELOAD DOES NOT RESET (2026-10-27).** 3DMigoto resizes or replaces a game
resource only when the game CREATES it, and the overworld character is created once. So after you load, swap or
park a mod, the overworld can show the previous state: a shape-key buffer sized for another mod (only part of the
mesh morphs), or a blindfold from a mod no longer loaded. Switch party member and back before any overworld shot,
and write that into every game agent's brief.

**133. ASK FOR EVERY GAME PERMISSION THE EPOCH WILL NEED BEFORE IT STARTS (2026-10-25).** Changli's forward epoch 5
could not check the overworld because the skin was not worn, and "Wear Outfit" had not been cleared. That cost a
whole epoch. Before launching a game agent, list what it must do that the rules forbid by default -- wear an
outfit, spend a forte gauge, change the time of day -- and ask the maintainer once, up front.

**134. A VAGUE REPORT ABOUT A MOD IN GAME IS A REQUEST TO GO AND LOOK -- REPRODUCE IT BEFORE ANALYSING
FILES (2026-10-27).** "People have reported that the textures in the remap for that mod seem incorrect"
got a round of offline checks first: binding tables, alpha ceilings, variant diffs. Every one came back
clean, and none of them named the fault. The maintainer's answer was "why don't you look in game and see.
they don't mention what is wrong because it should be obvious" -- the skin was black from head to foot.
A report that does not say WHAT is wrong is usually one where the picture says it at a glance. Put the mod
on the target, take one screenshot beside the same mod on its own character, and let what you see choose
the instrument. The offline checks are for after you know what you are looking for.

**135. A PROBE IS EVIDENCE ONLY IF YOU CAN SHOW THE STATE CHANGED -- ALTERNATE A B A B, AND JUDGE ONLY LIVE
FRAMES (2026-10-27).** One ChisaParfait4 round produced, in order: a probe that "fixed" the fault (the
frame was a `crop` of the PREVIOUS screenshot), a reload that "changed nothing" (the F10 never landed),
and a fresh load of the FIXED `.ini` that "still showed the bug" (WuWa had stopped rendering when the
Claude window took the focus, so the capture was a frozen frame from before the change). Each is a
confident wrong conclusion, and the right one was reached only by swapping the old and new `.ini` four
times, A B A B, and reading only frames proven live -- two consecutive captures that differ. One
before/after pair cannot tell a change from a stale frame. Two alternations can, because a stale state
cannot follow the swap both ways. (The mechanics are in Game View's "When it does not work".)

**136. WHEN YOU HAND THE MAINTAINER A FIX THAT IS NOT MERGED, HAND THEM THE COMMAND THAT RUNS IT
(2026-10-27).** Habit 91 is about your own tests; this is the same trap reaching the maintainer. The fix
was built in a worktree and verified; the maintainer re-ran their usual `py -3 FixRaidenBoss7.py -s
ChisaParfait4`, which loads the MAIN checkout's build, and reported "the skin still appears black" --
the old build had written the old lines back. So whenever you say "fixed" before the branch is merged
and the main checkout rebuilt, give the exact command with `AG_REMAP_REPO` pointing at your checkout,
in the maintainer's shell. They use **PowerShell**, so give
`$env:AG_REMAP_REPO = "<path>"; py -3 FixRaidenBoss7.py -s <mod>; Remove-Item Env:AG_REMAP_REPO`
first and the bash form second. And say plainly that their normal command will bring the bug back
until the merge.

**137. WHEN EVERY CHECK PASSES AND THE PICTURE IS WRONG, READ THE GENERATED SECTION IN THE ORDER 3DMIGOTO
RUNS IT (2026-10-27).** All ten pre-flight checks passed on ChisaParfait4's black skin, because each
answers a narrower question: does a file exist, is a section defined, is an alpha in band. The fault was
one screenful of the fixed `.ini`: the remapped section's `run =` into a command list copied from the mod,
ending in a `ps-t2 =` line that names the mod's `.jpg` code map, after the fix's own texture list.
Walk the section top to bottom, step into every `run =` where it appears, and write down what each
register holds at each `drawindexed`. It costs minutes, it is the only check that sees ORDER, and it names
the line to probe.

**138. A STAGED COPY IS ONLY AS GOOD AS ITS RUN'S ENVIRONMENT: `AGREMAP_DOWNLOAD_FOLDER` IS A `file://` URL
(2026-11-13).** Epoch 3 of the 3.8 work staged eight mods with the variable set to a plain Windows path. libcurl
rejects that as a malformed URL, so every download failed, and the run still exited 0. The summary line ("downloaded 0
files ... skipped 5 downloads") prints only with a logger. A game agent then spent an hour of the epoch on a face
rendered dark maroon (its face diffuse download was missing). Set
`file:///C:/.../Data/Mod%20Downloads`, and run `Tools/Misc/Diagnostics/check_dangling.py` on EVERY staged copy before
a game agent touches it: zero dangling references, or do not start the epoch.

**139. SIZE THE CHECK TO THE CHANGE, AND SAY WHAT IT DID NOT COVER (2026-11-13).** Two `DrawPasses` rows do not need
the 80-minute check. They need the table check, the Unit Tester, an A/B of a sample (it must differ ONLY where the
rows say), and an epoch aimed at the scene they gate. The reverse holds too: an epoch aimed at one scene is not a
full epoch. When reporting "clean", say which mods, toggles, scenes and angles were covered and which were not, so
the maintainer knows what their final check still has to look at.

**140. READ A GAME AGENT'S NUMBER AGAINST ITS PICTURE BEFORE ACTING ON IT (2026-11-13).** Epoch 4 reported Changli's
dress as "lilac" (187 189 214) against the original's 238 237 241. One look at the two crops showed a white dress
under the team screen's blue light. An agent's mean RGB is a measurement of a mask under a light; open the image
before believing either a finding or a "clean" that hangs on a number.

**141. CLEAN UP AFTER YOURSELF BEFORE YOU CALL THE WORK DONE (the maintainer, 2026-11-23).** Windows flagged
**~518 GB -- a quarter of the maintainer's SSD --** under `C:\Users\3dark\AGRemapBuild`, left by agent sessions
between 2026-09-17 and 2026-10-26 and never deleted: about 110 folders of A/B copies, regression sweeps, scratch
builds and logs. The largest were `mbAB` (166 GB), `texOnlyAB` (124 GB), `reg` (38 GB), `reg5` (35 GB) and
`aeReg` (27 GB). A fixed copy of a mod folder with its textures is gigabytes, a sweep is that times a corpus, and
re-running one into a NEW folder name each round is how it reached half a terabyte. Nothing in the repo read any of it.
Before your final message:

- **Delete every scratch output you made**: A/B and fix-twice copies, sweep `work` folders (`regressBuilds.py`'s
  second argument -- it clears per mod but leaves the tree), extracted frame dumps, synthetic corpora
  (`giSynthCorpus.py` / `zzzSynthCorpus.py` output), scratch builds and `.pyd` copies, logs, `.bat` runners, and
  worktrees you created (habit 100 for how). The `ab<Pair>.py` diagnostics (`abCharlotte.py`, `abLumine.py`,
  `abYaoyao.py`, `abCitlaliRev.py`, ...) write into a FIXED folder under `AGRemapBuild` and never delete it:
  remove it when the A/B is settled. `listAB.py` cleans up its temp folder itself unless you pass `--keep`.
- **Keep scratch in one place you can find again**: your session's scratchpad directory, or ONE folder under
  `AGRemapBuild` named for your task -- not a dozen sibling folders whose names only you know. Note each path as
  you create it, so you can list everything to delete at the end.
- **Keep only what someone still needs**, and say so: a baseline the maintainer's next check compares against,
  or a staged copy they are about to test. Name its path and size in your report, so the next agent knows whose it is.
- **Never delete `AGRemapBuild\cbuild`.** `Fix-Raiden-Boss\cbuild` is a junction to it, and it is the live build
  tree (Building's "Build speed on a small machine"). The same goes for another session's folders while it may
  still be running: check the folder's modification time and running processes, and ask when you are unsure.
- **Unlink a junction with `cmd /c rmdir <junction>`, never by deleting it recursively.** A recursive delete
  (`Remove-Item -Recurse` in Windows PowerShell 5.1 is the known trap) follows the link and deletes the TARGET,
  which here can be the build tree or another agent's worktree. Find the junctions first:
  `Get-ChildItem <dir> | Where-Object LinkType`.
- **Measuring takes longer than deleting.** A size scan of the 518 GB ran over ten minutes. Run it in the
  background, or skip it and delete what you know you made.

**142. A REGRESSION FIX IS PROVED ON BOTH SIDES OF THE LINE IT DRAWS (2026-12-17).** A fix that changes behaviour at
one game version and must not at another (ChisaParfait -> Chisa's outlines: a pass blocked at 3.7 had become her outline
at 3.8) is checked three ways, each a different question:

- **The old version is byte-identical**: an old-build vs new-build A/B with `toVersion` set to the old version
  (`regressBuilds.py`, or a two-package run, `Version.parse("3.7")` -- `Version` has no constructor).
- **The new version moves ONLY the intended lines**: the full corpus at the default version, every DIFF read and named
  (here: 134 SAME, 5 DIFF, each only the removed `ib = null` lines).
- **The picture moves the intended way**: the same mod fixed by the OLD build and by the NEW one, on the same screen,
  side by side. "It looks right" on the new build alone does not show the old one was wrong for this reason.

**143. AN OPTION YOU OFFER THE MAINTAINER MUST NAME THE SIGNAL IT READS, AND BE MEASURED FIRST (2026-12-17).** Asked how
to fix a mod whose clothing shaded as skin, a session listed four rules before measuring anything. Measuring took ten
minutes and killed two: the mod had no mask to use, and its clothing sat inside the game's skin UV area. A third
read the diffuse's colour, which the maintainer had already ruled out, and they had to say so again. Before
listing a rule, write down the data it reads. If that data is the diffuse's colour, or nothing at all, it is not
an option. Measure the candidate signals on the actual mod, then offer only the rules that survive, with the
numbers. A limitation documented with its measurement is a real answer.

**144. A FIX THAT CHANGES OUTPUT LEAVES THE MAINTAINER'S INSTALLED MODS STALE (2026-12-17).** Committing a remap fix
changes nothing in `WWMI\Mods` / `GIMI\Mods`: each installed remap keeps the fix it was made with until it is fixed
again. Say which installed mods the change reaches, and re-fix them only on the maintainer's word:

1. Back the folder up OUTSIDE `Mods` (a copy inside is loaded by the game too), and `diff -rq` it.
2. Fix it with the build you mean: `echo | py -3 Mods/FixRaidenBoss7.py -s "Mods/<mod>"` from the WWMI folder. The
   launcher imports the MAIN checkout's package, not a worktree's (set `AG_REMAP_REPO` for another checkout);
   `echo |` answers its ENTER prompt.
3. Check the output for what the change is about (the lines it adds or removes), every `filename =` resolving, and no
   `...NotFound` token.
4. Then look in game, in every scene the change reaches (Game View).

**145. A TEST THAT "NOBODY GAINS BY CHEATING" MUST BE RUN WITH THE RULE TAKEN OUT (2026-12-22).** GameView's scheduler
charges game time to the agent, so that splitting a job into small tasks buys nothing. The first tests of that
compared a splitter with an honest agent, and passed. They also passed on a scratch copy that charged time per TASK:
in those scenarios splitting never paid, rule or no rule. The test that counts is a case where the cheat WORKS without
the rule (three agents, tasks one second under the slice: a lasting half of the machine instead of a third). Copy the
module to scratch, remove the one rule, and require the new test to fail there. Habit 34 is the same check for a bug
fix. Here there is no broken build to run against, so you make one.

**146. BEFORE EDITING A TOOL THAT RUNS FROM THIS CHECKOUT, CHECK THAT NO AGENT IS USING IT (2026-12-22).** The helper
re-runs `Tools/GameView/main.py` from disk for every command, so a half-finished edit is live for everyone at once.
`helper status` and the end of `~/.claude/gameview/helper.log` say whether anyone is there. If somebody is, edit a copy
and install it when its tests pass. And a rule added to a shared tool binds only the checkouts that have it: worktrees
carry their own copy, so say in the report that it has to be merged into them.

**147. WHEN AGENTS COLLIDE OVER A TOOL, LIST EVERYTHING IT SHARES, NOT ONLY THE THING THEY FIGHT OVER (2026-12-22).** The
request was about who holds the keyboard. The tool also shared one `state.json` (one agent's screenshot changed where
another's click landed), one set of loaded mods, and "whichever game is running" as the default target. A lock on the
keyboard alone would have left all three. Grep the tool for every file it writes and every default it guesses.

**148. WHAT A `finally` UNDOES MUST BE DONE INSIDE ITS `try` (2026-12-22).** `dump --options` rewrote `d3dx.ini` and
waited for a reload just BEFORE the `try` whose `finally` restores it. That was harmless until a command could be
interrupted during that wait. When you make something interruptible, read every wait and ask what is changed at that
moment and who puts it back.

**149. TWO COMMANDS THAT WASTE MINUTES HERE (2026-12-22).** A repo-wide `git grep` ran past two minutes: name the
folders (habit 125). And `py -3 -m unittest tests.test_x` fails with `No module named 'tests.test_x'` where some
installed package also ships a `tests` folder: run it from inside the folder (`cd tests; py -3 -m unittest test_x`).

**150. AN A/B THAT DIFFERS ONCE IN SEVEN RUNS IS A RACE, AND RUNNING THINGS SIDE BY SIDE IS HOW YOU MEET IT (2026-12-22).**
Jinhsi12 lost its vertex colours on one side of one run. Repeating it at the same time as itself showed why: every run
downloads the game's mesh into one shared temporary folder, and `FileDownload` truncated the file in place, so a second
run read half of it and skipped the `.ini`. It now writes beside the destination and moves the file into place, so
several fixes can run at once. Before calling such a difference noise, run the ONE failing case several times in
parallel, then write the race as a loop of its own: it failed 1 read in 5 there, and showed two mistakes in the first fix.

**151. AN ETA IS A PROMISE: MAKE IT AS ACCURATE AS YOU CAN, THEN KEEP IT (the maintainer, 2026-12-29).** "Many agents claim
that they can finish by X deadline only to make excuses ... From a project management POV, this is a sign of bad
planning/budgeting from the agent. If you make an ETA deadline, you should stick with it. Imagine how users will react
when you make some promise of some launch date, only to not being able to meet with the promise."

- **Measure before you promise.** Take the time of each remaining step from this task's own history (commit times, the first
  and last file of an epoch's folder), waiting included, not from how long the step should take.
- **Plan for what will probably happen: not the best case, and not the worst.** Look at what the last epochs found. If it is
  shrinking, one more faulty epoch may be right; if each still finds real faults, count more. Budget the epochs you EXPECT,
  the fix, build and sweep after each, the review epochs and the in-game epoch a review's fix brings back. Measured
  times already hold the usual waits for a turn, so do not add those again.
- **Do not pad (the maintainer, the same day): "now I see agents abusing the ETA by being almost overly conservative".** Their
  dates counted every epoch up to the limit of 10, then more on top. A date you cannot miss says nothing about when
  the work will be done. Keep one buffer, about a fifth of the total at most, on its own line, and never pad a step as well.
- **Show the sum:** each step, its measured time, how many you expect and why, the buffer, the date. The maintainer can then
  see whether it is padded. Work done early is handed over early, never held until the date.
- **Give one date, with no condition.** "January 5 if the next epoch is clean" is a best case, not an ETA. If you cannot
  give a date you would keep, say what you must measure first and measure it.
- **Work to it.** After each step compare the time left with the work left. When you fall behind, change how you work that
  day (prepare the next step while one runs, batch fixes and checks).
- **Never keep a date by skipping a check, or by calling a remap done when it is not.** If the date really cannot be met, say
  so as soon as you know, not on the day: what your plan left out, and one new date planned with the same care. Moving a
  date is a failure to explain, never a routine update.
- **What it looks like when it goes wrong:** Carlotta <-> CarlottaSummer said January 4, 2027, then January 5, each "if the next
  epoch finds nothing", after none of its epochs so far had found nothing. Its next date dropped the "if" and was padded
  instead: it counted all four epochs left before the limit.

## "MAKE THIS FASTER": the recipe, and what it has cost to skip a step (2026-09-20)

Four separate speed-ups landed in one day --- startup, the texture decode, the gamma pass, the mod
type registry --- and **every one of them was a fixed cost nobody had measured, in a place nobody
had guessed.** The sections after this one are the worked examples; this is the method, in the order
to do it. (Spelled out rather than numbered, so a grep for the habit list above still
counts only habits.)

**Step one --- find the phase before you look at any code.** Split the run until each number names ONE
operation, and **check that the parts sum to the whole** (habit 62). The three biggest wins of that
day were all invisible until the split was right, and two wrong splits sent optimisation work at
the wrong half first.

**Step two --- print each CALL, not the total.** ``createIni`` summed to 0.59s over two calls, which reads as
a 0.3s per-file cost. It is **0.28s then 0.004s** --- a one-time initialisation, and an entirely
different problem with an entirely different fix. Any aggregate can hide a first-call spike.

**Step three --- suspect a REPEATED fixed cost before an algorithm.** In order of what was actually found:
an eager `numpy` import (240ms, for a method nothing calls), an automaton rebuilt once per keyword
(0.40s), a whole-texture library call that is 85% of a texture edit (2.45s), a registry rebuilt on
every call when it is called twice a run (0.11s). None was the "real work", all of them were the
bill.

**Step four --- add a SWITCH, and A/B inside one binary.** `AGREMAP_TEXCACHE=0` and `AGREMAP_BC7_DECODE=0`
are the pattern: the old path stays reachable, so the same build produces both outputs and the
comparison has no compiler, no machine state and no other change in it. **Trim the value before
comparing it** --- `cmd`'s `set VAR=0 && prog` hands the child `"0 "`, which is how one of these
switches silently stayed on and made its own test compare the fast path against itself (habit 63).

**Step five --- acceptance is byte-identical output, not a green suite.** Every one of those four changes was
required to produce the same bytes over the corpus (`snapshotTex.py` / `snapshotCorpus.py` +
`diffSnapshots.py` in the session scratchpad; promote them under `Tools/Misc/Diagnostics/` if you
re-run this, habit 31). The suite catches what the corpus cannot and vice versa --- the texture work
shipped a real bug that **779 of 779 identical files did not see** and three `saveAs` unit tests
caught immediately. Run both.

**Step six --- do not trust a whole-mod clock on the laptop.** The spread is 96-158s for identical work on one
mod, and `CherryHutao1` came back 4.4s and 11.5s for the same run in one session. Time the operation
directly (`open`/`save` on one texture, `registerMissing()` on its own) or A/B through the switch.

### Temporary instrumentation: how to do it here without losing work

Four rounds of env-gated timers went into `bindings.cpp`, `TextureFile.cpp`, `RemapService.cpp` and
`IniFile.cpp` that day. The shape that worked, and the one rule that matters:

- A file-local `FixProfScope`-style RAII timer reading one environment variable **once** through a
  function-local `static`, printing `name\tseconds` to `stderr`. Off by default, so the instrumented
  build behaves exactly like the real one and can be left in place while you iterate.
- **RESTORE FROM YOUR OWN BACKUP, NEVER `git checkout`.** Every file worth instrumenting in this
  repo is already modified by the work in progress --- `git checkout` would throw that away. The
  patch script copies the file aside first and restores from that copy.
- Wrap a call by assigning through a scope (`Type x; { Scope p("name"); x = f(); }`), not by editing
  the expression, so removing the timer later is a clean revert.
- Grep for the marker (`FIXPROF`, `TEXPROF`) after restoring, and check `git diff --stat` shows only
  the work you meant to keep.

<br>

## Startup: where the 1.59s went, and where the 0.68s that is left goes (2026-09-20)

Measured on the 6-core laptop, warm, with the fix pointed at an **empty folder** --- so every number
below is fixed cost paid by every invocation, whatever it finds. Startup mattered because the fix is
routinely run once per mod folder: 21 invocations paid it 21 times, which is the whole of the
"one invocation each" row in the table below.

| | before | after | |
| --- | --- | --- | --- |
| whole CLI, empty folder | 1.59s | **0.73--0.80s** | **~2x** (4.6.4 is 0.91s) |
| ``import FixRaidenBoss2`` | 0.53s | **0.27s** | ``numpy`` |
| ``RemapServiceCLI(...)`` | 0.60s | **0.08s** | the name automaton |
| ``GlobalModTypes::registerMissing()`` | 0.53s | **0.09s** | " |

Confirmed independently by the 21-mod corpus fixed one invocation per mod: **108.7s -> 89.6s**,
which is **0.911s saved per invocation** against the ~0.9s the empty-folder figures predict. Two
measurements of different things agreeing that closely is the check worth doing --- neither number
alone rules out having measured the harness.

**Do not quote the empty-folder row more precisely than that.** Repeated 7--9 rep runs of the same
binary landed at 0.734s, 0.788s and 0.804s; 4.6.4 measured 0.909s in the one run that alternated the
two back to back. The direction is consistent and the **+0.58s penalty this library used to pay is
gone**, but the two engines are now within this machine's own spread of each other, and habit 61's
"a whole-mod timing cannot resolve anything here" applies to a whole-process timing too.

**The two causes, neither of them the C++ extension:**

- **An eager ``numpy`` import, for one method nothing in the library calls.** ``DictTools.pyx``
  had ``import numpy`` / ``cimport numpy`` at module scope, costing **240ms of every run**, and the
  only thing reaching for it was ``CyDictTools.nestedDictToNdArray`` -- whose one caller,
  ``DictTools.nestedDictToDataFrame``, hands the array straight to a **lazily** imported ``pandas``
  through ``GlobalPackageManager``. The library eagerly imported the heavy dependency that feeds the
  one it was careful to defer, and ``PackageModules.Numpy`` already existed, unused, beside the
  pandas entry. It is now imported inside the method. A ``cimport`` is not free either: it makes the
  module init import ``numpy`` just the same, so deferring means dropping both and typing the array
  as ``object`` --- which does give up Cython's typed-buffer indexing. Measured, that is not a
  trade worth thinking about: the method fills a 20000-leaf array in **17ms**, and the only caller
  then spends **1.2s** of ``pandas`` on the result.
- **``BaseAhoCorasickDFA::add`` rebuilds the entire automaton, every call.** See Architecture's
  "``add`` on an Aho-Corasick automaton is a full rebuild".

**What the remaining 0.68s is**, so the next person does not re-derive it: ~0.06s bare interpreter,
**~0.27s ``site``**, ~0.27s the package's 149 modules (``core.pyd`` is 28ms of that), ~0.09s
building the mod type registry. The ``site`` figure is a **property of this machine, not of the
library** --- ``python -S -c pass`` is 0.058s against 0.331s with ``site``, and 196ms of the
difference is ``_sphinx_jinja2_compat.pth``, installed as a Sphinx docs dependency, importing
``jinja2`` into every Python process on the box. Both engines pay it, so it never affected a
comparison; it is simply the largest single item left, and it is not ours to fix.

Inside that 0.27s of package modules, the biggest single items are the back-compatibility shims in
``FixRaidenBoss2/data/``: ``HashData.py`` is 28 lines that run
``_CppHashes().repo.toNestedDict()`` **at import time**, flattening the whole C++ hash repo into a
Python dict so ``FixRaidenBoss2.HashData`` keeps working (9.8ms), and ``FileDownloadData`` does
similar (5.3ms). Making those lazy means a module ``__getattr__`` on the *package* as well, since
``__init__.py`` imports the name eagerly --- perhaps 20ms for a change to a public surface, which is
why it was left.

``ProcessManager``'s ``multiprocessing`` import (~23ms) stays, because ``Process`` is a class-level
generic parameter and cannot be deferred without restructuring a public class.

> **One thing this section first recorded as "deliberately not done" was wrong, and the correction
> is the useful part.** It said ``registerMissing`` had to keep constructing all 49 mod types to
> discover which are missing, because knowing the ids without building them would mean a second,
> hand-maintained list of the 49. That framing missed a third option that was **already in the
> codebase**: ``ModTypeIdTools::generation()``, which ``GlobalIniClassifiers`` was already using for
> the same question. ``clear()`` is the only thing that bumps it, so remembering the generation at
> which the shipped set was last filed makes a repeat call free, with no second list and no
> staleness. It matters because the call is **not** once a run -- the CLI's constructor makes one
> and the first ``classify()`` makes another, so ~0.11s was being spent rediscovering that nothing
> was missing. **When a cost looks unavoidable, check whether the codebase has already solved the
> same problem somewhere else** (this is habit 53's "a request for a NEW class may describe one that
> already exists", pointed at a mechanism rather than a class).

### A SMALL mod: where its ~1.4s goes, and the one thing left (2026-09-20)

Nine of the 21 corpus mods take 4.6.4 under 2s, and over those nine this library was **0.91x** ---
the one band where it still lost after the startup and texture work. Startup was not the
explanation (0.74s against 0.80s), so the run was split again. Per small mod, medians of 3, the
parts summing to the whole (habit 62):

| phase | cost |
| --- | --- |
| interpreter + ``site`` + process creation | ~0.45s (of which ~0.27s is the machine's ``.pth``, not ours) |
| ``import FixRaidenBoss2`` | ~0.28s |
| ``argparse`` | 0.005s |
| ``RemapServiceCLI(...)`` | ~0.11s |
| ``fix()`` | **~0.5-0.7s** |

Inside ``fix()``, for a mod with two ``.ini`` files:

| | cost |
| --- | --- |
| ``createIni`` --- **first call 0.28s, every later call 0.004s** | a one-time init in disguise |
| ``removeFix`` | **0.12-0.17s PER ``.ini``** |
| ``fixResources`` | ~0.05s per ``.ini`` |
| ``fix`` | 0.004s per ``.ini`` |

Two things worth reading off that. The ``createIni`` spike is the classifier population plus the
``registerMissing`` above, both one-time, and **an aggregate would have hidden it** --- summed over
two calls it looks like a per-file cost of 0.15s, and it is nothing of the kind. Print the calls,
not the total.

**And what is left is ``removeFix``, which is the undo pass every fix runs first.** On a 4851-byte
``.ini`` that has **no fix in it at all** (``isFixed == False``) it takes **0.25s**, reproducibly,
and the whole of that is inside ``RemapIniRemover::remove`` --- ``iniRemoveBuilder->build`` is
0.000s, so it is the removal algorithm, not the setup. That is the largest remaining item for any
mod with more than one or two ``.ini`` files and it has **not** been investigated further: the
remover is a from-scratch reachability algorithm the maintainer specified (see
[Architecture](../Architecture/CLAUDE.md)), and the undo path is the one this repo has already been
burned by --- a run once **emptied every ``.ini`` file it touched**, and only the undo and the fix
*in sequence* was broken. Measure before touching it, and A/B the output.

<br>

## The old pure-Python script vs the C++ API, measured (2026-09-20)

Run on the 6-core laptop, both engines under the same Python 3.9.3, over 22 mod folders of the
maintainer's own library copied to the **internal SSD** (the mods live on the external drive, and
timing that measures the disk) and undone to a genuinely unfixed state first. Medians of 3--4 reps,
engine order alternated per rep, every run restored from a pristine copy outside the clock, only
characters **both** versions support. The method is habit 60.

**`--download Disabled` IS PASSED TO BOTH, and the comparison is meaningless without it.** The two
have different download *defaults*: left off, 4.6.4 skipped all 10 download requests (and threw
inside its own download code on `KaeyaSailwind1`) while this library fetched 18 files over the
network, so one side was timed doing work the other refused to do, over a link neither run controls.

### Final figures, after the startup and texture work of 2026-09-20

| measurement | 4.6.4 | this library | |
| --- | --- | --- | --- |
| 21 mods, one invocation **each** | 99.1s | **61.3s** | new **1.62x faster** |
| &nbsp;&nbsp;--- the 6 that **edit textures** | 24.4s | **18.5s** | new **1.32x faster** |
| &nbsp;&nbsp;--- the 15 with **no texture work** | 74.7s | **42.7s** | new **1.75x faster** |
| 21 mods, **one** invocation | 85.8s | **54.5s** | new **1.57x faster** |
| startup alone (empty folder) | 0.80s | **0.74s** | new slightly ahead |
| the 21, startup subtracted | 82.3s | **45.6s** | new **1.80x faster** |
| `Ayaka6` alone (194 `.ini`, ~200 toggles) | 244.2s | **96.8s** | new **2.52x faster** |

**Every row is a win now, and the history of the table is the actual lesson.** Three readings of the
same corpus in one day:

| | one invocation each | texture mods | startup |
| --- | --- | --- | --- |
| morning | 105.4s vs 107.9s --- **a wash** | 20.3s vs 41.7s --- **~2x SLOWER** | 1.00s vs **1.59s** |
| after the startup work | 105.5s vs 89.6s (1.18x) | --- | 0.91s vs 0.73s |
| after the texture work | **99.1s vs 61.3s (1.62x)** | **24.4s vs 18.5s (1.32x)** | 0.80s vs 0.74s |

Two fixed costs that had nothing to do with remapping a mod decided the whole picture: a startup
penalty (an eager `numpy` import and a quadratic automaton rebuild) turned a 1.20x win into a tie
the moment the fix was invoked per mod folder, and a BC7 decode that was 85% of a texture edit made
the texture half look like a fundamental weakness of the C++ pipeline when it was one library call.

### And the speed is not from doing less --- checked on artifacts, not counters

Habit 60: the two sides' summary counters do not mean the same thing, so the check is what landed on
disk. Both engines fixed the same 88 `.ini` and the same 72 `Blend.buf`, both wrote **uncompressed
32-bit `.dds`** (so neither paid a BCn encode), and every difference is accounted for:

- **`.dds` 31 vs 25** is entirely `Xiangling1`, where 4.6.4 writes **9 files with 1 distinct
  content** --- one normal map under `Body`/`Dress`/`Head` names per variant --- and this library
  writes 3.
- **`.ini` 146 vs 145** is the known `LisaStudent2` case, where the hash-reading classifier remaps
  the right way round and 4.6.4 does not.
- Textures differ between engines **only** by `mips=1` vs `mips=0`; writing the chain was a real
  in-game fix here.
- Every `filename =` in every live `.ini` resolves on both sides --- 2 dangling references each,
  identical, both pre-existing in the mod (`JeanSeaDress.ib`). A fix that emits an `.ini` naming a
  texture it never wrote is broken in game and silent everywhere else, and comparing against the
  *other* engine cannot see it, because the two use different generated names.
- **4.6.4 skipped 6 texture edits "due to warnings" and this library skipped 0**, so the texture row
  above is if anything generous to the old side.

Invoke the fix once per mod folder and you pay startup 21 times, which is still most of the
difference between the first two rows --- so **say which of the two you measured**, and note that
the per-mod shape is the first one an agent writing a harness reaches for.

> **The old version of this paragraph explained that gap wrongly, and it is worth keeping as an
> example.** It read "the cost of loading `core.pyd` (12 MB) plus `libz3` (16 MB), `libcurl` and
> `utf8proc`" --- reasoned from the file sizes, never measured. Those three DLLs load in **11ms
> each** and the extension in **28ms**; the real cost was an eager `numpy` import and a quadratic
> automaton rebuild, both Python-side, and both now fixed. See the startup section above, and
> habit 62.

The split by texture work is in the table above and is **no longer where this library loses** --- it
used to read *6 mods that edit textures: old 20.3s, new 41.7s, **~2x slower***, and that row is what
the texture work of 2026-09-20 was aimed at. A texture edit is **7.3x cheaper** now (a 4096x4096 BC7
round trip 2.84s -> 0.35s, faster than Pillow's 0.62s) after three byte-identical changes: a gamma
lookup table, decoding BC7 **per block across threads** instead of through `CMP_ConvertMipTexture`,
and one linear pass for the gamma instead of 33 million `getPixel`/`setPixel` calls. See
[Texture Editing](../TextureEditing/CLAUDE.md)'s "AND THEN THE DECODE WAS ALL OF IT".

So the C++ `.ini`-graph and buffer path is roughly twice the speed of the pure-Python one, and the
texture pipeline no longer gives any of that back. The bigger and more branch-heavy the `.ini`, the
better this library does: `XingqiuBamboo1` (37 sub-mods) is 46.1s -> 18.5s, and `Ayaka6` is
244.2s -> 96.8s while producing the **same 193 `RemapBlend.buf` contents**.

Three things to know before quoting any of this:

- **`--compressTextures` is ours alone and it is expensive**: `Klee1` 4.9s -> 49.9s (64 MB -> 16 MB
  of `.dds`), `CherryHutao1` 19.6s -> 278.8s (192 MB -> 48 MB). Both engines write **uncompressed
  32-bit `.dds` by default**, so habit 13's old "Pillow has no BCn encoder, so it was 250x faster
  at nothing" gap does **not** apply to a default run today --- it reappears only with this flag.
- **The generated script costs nothing extra.** `FixRaidenBoss6.py` (the 1.4 MB ScriptBuilder
  build) and a pip install of the same 4.6.4 are within 30 ms of each other, so the single-file
  `.py` is not a timing penalty and the pip package is a fair stand-in for it. (`pip` needs
  `--trusted-host pypi.org --trusted-host files.pythonhosted.org` from an agent's sandbox here;
  without it the install fails on certificate verification and reads as "no such package".)
- **Our run uses more than one core**, and more so since the BC7 decode was threaded (it was 1.25
  averaged over the corpus run before that); 4.6.4 is single-threaded throughout, so a machine with
  fewer cores narrows the gap --- most of all on the texture row, where the decode now scales with
  `hardware_concurrency()`.

One correctness difference surfaced while checking the work was equal, and it is a win rather than
a caveat: on `LisaStudent2` the two engines remap in **opposite directions** (`lisaLisaStudent...`
vs `lisaLisa...`), because the hash-reading classifier recognises that the mod's `lisa`-named
sections sit on the LisaStudent model. 4.6.4 runs that fix the wrong way round.

<br>

## Operating norms

- Don't push or open a PR unless asked. **If you do, branch off `master` and target `master`.** This
  line used to say `development`, but `development` stopped moving on 2026-09-18. By 2026-09-23 it
  was an ancestor of `master`, 120 commits behind, and every recent PR (#237-#243) had merged into
  `master`. If `git log -1 origin/development` is ever newer than `master` again, the maintainer has
  switched back; ask.
- **Pushing and opening the PR from here (2026-09-23):**
  - **Network:** the sandboxed Bash tool cannot resolve `github.com` at all. A push needs the
    sandbox off.
  - **TLS:** Git's own config uses the OpenSSL backend, which fails with `unable to get local issuer
    certificate` (see [Setup](../Setup/CLAUDE.md)'s TLS note). `git -c http.sslBackend=schannel
    push -u origin <branch>` fixes it for that one command, without changing anyone's config.
  - **The PR:** `gh` is not logged in, and logging in is the maintainer's to do, never yours. Give
    them `https://github.com/nhok0169/Anime-Game-Remap/compare/master...<branch>?expand=1`
    and the PR description text. The in-app browser is not signed in to GitHub either (checked
    2026-10-02), so it cannot open the PR for you.
  - **`git fetch` / `push` can fail with `Could not resolve host: github.com`** on the laptop, which
    is the machine's DNS flake (habit 89), not your command. Retry it a few seconds later.
- **Moving a commit to its own branch for a PR, when your tree has someone else's uncommitted work
  (2026-10-02).** A `git worktree add` under the scratchpad fails with `Filename too long` -- that
  path plus the repo's deepest `core/include/AGRemapCore/data/IniFixData/...` paths pass Windows'
  260-character limit -- and leaves a half-made branch behind (`git worktree prune` cleans it up). Check
  first whether you need a checkout at all: if `git rev-parse <commit>^` equals `origin/master`, a
  cherry-pick would reproduce the same commit, and `git branch -f <new> <commit>` plus a push is the
  whole job. The working tree is never touched.
- **A session worktree can start from an OLD commit.** On 2026-09-23 one was created at a commit
  from before `Tools/GameView` existed, while the task was about GameView. `git log --oneline -1`
  against `git log --oneline -1 master` tells you. If the worktree is clean, `git merge --ff-only
  master` brings it up to date; auto mode refuses `git reset --hard master`. The task's files
  being missing from your tree means the tree is old, not that the task is wrong.
- **Splitting overlapping changes into separate commits without `git add -p`** (which the tools
  here cannot drive): build each intermediate version of a shared file in a Python script, stage it
  with `git hash-object -w --path=<repo path> <temp file>` (the `--path` applies the CRLF
  normalisation) and `git update-index --cacheinfo 100644,<sha>,<repo path>`, then `git commit`
  without paths. Finish by checking `git diff HEAD` is empty and grepping each commit's version of
  the shared file for the other commits' text (2026-09-17).
- **You may not be the only agent in this working tree, and `git checkout -- <file>` is
  unrecoverable.** The maintainer runs several agents against the same checkout, so a file you did
  not write can gain uncommitted work mid-session. This was noticed the lucky way: `RegDelimitedAdd`
  grew a plural `Additions` API that `HEAD` did not have and that no script of mine had written --
  another agent had reworked it while the session ran, and three earlier `git checkout --` calls on
  that same file happened to predate it. **Prefer a targeted patch script that removes exactly your
  own edit** over `git checkout --` on anything you did not create in this session; and if a file's
  content stops matching what you read minutes ago, consider a concurrent editor before concluding
  your own patch misfired. (Check your own backgrounded tasks first -- a backgrounded patch script
  that already applied looks identical to someone else's edit.)
- **Checking out anything from before 2026-09-18 on the release line is not a cheap `git checkout`
  -- it removes your working directory and strands `development`'s submodules.** Until that date the
  release branch (`nhok0169`, now `master`) predated the whole C++ core; `master` itself is safe now,
  but a release tag, an old branch, or any commit of it from before the merge is not. Check with
  `git ls-tree <ref> --name-only "Anime Game Remap (for all users)/api/src"` first. Confirmed hands-on
  2026-09-06, doing a data-only change that then had to land on both branches. Three things bite, in
  order:
  - **`api/src/cpp` does not exist on such a ref** -- it predates the entire C++ core, and
    its API package is `api/src/FixRaidenBoss2/` rather than `api/src/py/FixRaidenBoss2/`. If your
    session's working directory is anywhere under `api/src/cpp`, move it to the repo root *first*;
    otherwise every command after the checkout runs from a path git has just deleted. Check what a
    branch actually contains with `git ls-tree <branch> --name-only <path>` before switching.
  - **`development` has submodules; the pre-merge release line has no `.gitmodules` at all.** After the switch,
    `api/extern/` (utf8proc, xxHash, z3, curl, Compressonator, common, ordered-map) survives as a
    plain *untracked* directory full of nested git repos, alongside `api/src/py/`, `api/cbuild/`,
    `api/wheelhouse/`, `cbuild/` and `cebuild/` -- ~11k untracked files in total, because git
    cannot remove a directory that still holds ignored/untracked content. **Never `git add -A` on
    such a ref**: it would record those nested repos as bare gitlinks with no `.gitmodules` to
    resolve them, which no clone can check out. Stage explicit paths instead
    (`git add "Data/Mod Downloads"`), then confirm nothing else came along with
    `git diff --cached --name-only | grep -v "^<your path>/"`.
  - **Leave the leftovers where they are.** They are untracked there and harmless; deleting
    them costs a full submodule re-clone and native rebuild when you switch back to `development`.
  - **A data-only change no longer has to be committed twice.** Before the merge, `Data/` was
    shared byte-for-byte between the two branches and a change had to land on each; now it goes to
    `development` like everything else and reaches `master` through the next merge --- except that the
    DOWNLOADS are read from `master` at run time, so a new asset is not live for users until then. See
    [Creating Remaps](../CreatingRemaps/CLAUDE.md)'s "The download assets" section.
- **If you're running in a `git worktree` (not the user's main checkout), don't trust that its
  branch is actually based on `development` just because that's the norm** — verify before relying
  on any file being present. Confirmed the hard way: a worktree's branch had been created off
  `nhok0169` (now `master`) at a point that predates the entire C++ core (`api/src/cpp`) existing, so a task
  referencing a `core/` file failed with "no such file" until this was diagnosed. Check with
  `git log --oneline -3` (does it look like pre-merge `nhok0169`-style single-fix commits, or
  `development`-style porting/feature commits?) and, if a specific file is expected,
  `git ls-tree -r --name-only HEAD -- <path>` before assuming the checkout matches the task. If the
  branch is wrong and has no commits of its own yet, `git checkout -B <branch> development` resets
  it cleanly; if it already has real commits on the wrong base, surface the mismatch and ask before
  rebasing/merging — a same-branch rebase across a long-diverged pair of branches (pre-merge `nhok0169` vs
  `development`) can hit real conflicts in live, unrelated code (confirmed: conflicts in active
  Python fixer logic and a delete/modify conflict, not just incidental files), so treat it as risky
  enough to check with the user rather than resolving blindly.
  - **A C++/`core` task handed to a worktree whose branch is based on the pre-merge `nhok0169` has to be done in the
    user's main checkout**, because `api/src/cpp` is not in that branch at all — and that checkout
    is `development`, usually with *another agent* editing it at the same time. Workable, not a
    blocker, but read [Building](../Building/CLAUDE.md)'s "Another agent is holding the Windows
    build" first: it covers linking a snapshot of `AGRemapCore.lib` instead of running their
    `ninja`, and committing path-scoped so you never carry off their half-finished files. Confirmed
    2026-09-13. **Since then the harness itself may refuse Write/Edit on the main checkout from such a
    session** --- ask the user before working there, then apply changes through patch scripts (habit
    50, 2026-09-17).
- **Updating a branch that's checked out in a *different* worktree (including the user's main
  checkout — it's "just another worktree" from git's perspective) needs to happen from that
  worktree, not yours.** `git branch -f <branch> <commit>` (and similar ref-forcing commands) is
  refused with `fatal: cannot force update the branch 'X' checked out at '<path>'` when run from a
  worktree other than the one that has it checked out. To fast-forward/merge a change into a branch
  another worktree owns, either run the merge from over there (`git -C <other-worktree-path> merge
  --ff-only <commit>` — this also updates that worktree's working-tree files for you, so the user
  doesn't need to manually `git checkout`/`git reset` afterward) or push/PR instead if that fits the
  task better. Confirmed hands-on: merging a fix branch into `development` while the main checkout
  had `development` checked out required doing the `--ff-only` merge from the main checkout's path,
  not the fix branch's worktree.
- Rebuild before considering a `core`/`cy` change done (see previous section) — this applies
  equally to Cython (`api/src/cy`) changes, not just the C++ core; it's the same build command
  (see [Building](../Building/CLAUDE.md)'s "Cython pieces").
- **Verify a rebuilt native extension via the PowerShell tool, not the Bash tool.** On this
  machine, importing *any* freshly-built `.pyd` (`core`, `CyDictTools`, `CyListTools` — this isn't
  specific to one module) through the Bash tool's Git Bash fails with
  `ImportError: DLL load failed while importing X: The parameter is incorrect`, even for binaries
  that import fine from native PowerShell. This is an environment/tool quirk, not a sign your
  build is broken — don't chase it as a real bug. See [Building](../Building/CLAUDE.md)'s
  "Verifying a build/binding change in Python directly" for the confirmed repro and workaround.
- When reporting test results, say which test module(s) you actually ran and their result —
  don't imply a full green suite when pre-existing, unrelated failures are still present (see
  [Testing](../Testing/CLAUDE.md) for the current list of known-broken modules).
- **For Cython (`DictTools`/`ListTools`-style) feature requests specifically, expect the request
  to leave a real semantic decision unstated more often than not** — auto-vivification behavior,
  an index/ordering scheme for a new callback shape, whether "all paths" means every node or just
  leaves, whether an `ordered` flag can be honored without changing a return type, and similar.
  Guessing wrong here means a wasted rebuild-and-test cycle, not just a style nit. Ask one tight,
  options-based clarifying question (with a recommended default and a concrete before/after
  example) before implementing, rather than picking silently — this repo's maintainer has
  consistently answered these quickly when asked and has been right to insist on it when an
  answer would've changed the implementation. Once implemented: rebuild, verify the new behavior
  empirically with a throwaway script *before* writing formal unit tests, then add the tests.
- **The same "ask one tight, options-based question" rule applies well beyond Cython — treat it as
  the default for any request that changes a *public API surface*, not just an implementation.**
  The tell is when the request's *intent* is unambiguous but its *mechanism* isn't: several
  materially different implementations would all satisfy the sentence as written, and they commit
  the codebase to different public shapes. Confirmed on a one-line-sounding request ("this
  predicate should also accept a `ModType`"): the intent was obvious, but it could have meant
  widening the existing shared `ReplaceIf` marker, adding a second marker class beside it, or
  accepting a plain `(value, predicate)` tuple — with a separate unstated fork over whether the
  old 1-argument predicate stays valid. Two quick questions settled both; guessing would have been
  a full rewrite of a class plus its tests and docs. Note this cuts the *other* way just as often:
  don't ask about anything the surrounding code, an existing sibling class, or the file's own
  conventions already answer — that's a judgment call to make yourself, and the maintainer's time
  is the scarce thing being spent either way.
- **This project is no longer Windows-only. It has been built, imported and tested on Linux
  (WSL2 / Ubuntu 24.04, GCC 13, Python 3.12) as well as Windows** — see
  [Setup](../Setup/CLAUDE.md)'s Linux section. Most of this documentation predates that and is
  written from a Windows seat; don't read "the build" as "the Windows build". Three consequences
  worth knowing before you touch anything build-related:
  - **The C++ is the portable part; the build glue is not.** `AGRemapCore` and the Cython layer
    compiled on GCC 13 / C++23 with zero source changes. Every portability bug found was in
    CMake glue, vendored third-party code, or `APIBuilder` — so when a cross-platform request
    comes in, look there first rather than at the core.
  - **`if(WIN32)` blocks in the CMake are the standing hazard.** Several existed with no `else()`
    at all (the curl TLS backend; the runtime-dependency install), which fails only on the other
    platform and often only at *runtime*. If you add or edit one, decide explicitly what the
    non-Windows branch does, even if the answer is "nothing".
  - **The install directory `api/src/py/FixRaidenBoss2/` is shared by both platforms and is not
    suffixed**, unlike the build trees. `cleanInstalls()` deletes every `.pyd`/`.so` under `api/`,
    so a plain build on either OS wipes the other's binaries. Pass `-i`/`--installKeep` on **both**
    sides when both matter.
- **Two `APIBuilder` functions destroy state *before* checking their preconditions — know this
  before running either.** `buildDocs()` (`-d`) `rmtree`s the 642 tracked files in `core/xml` and
  *then* invokes `doxygen`, so a missing/unresolvable Doxygen leaves them all deleted;
  `cleanInstalls()` deletes installed binaries before the compile that would replace them, so a
  failed build leaves you with none rather than with the previous working ones. Neither is a
  corrupted checkout — recover the first with `git checkout -- ".../core/xml"` and the second by
  fixing the build. See [Setup](../Setup/CLAUDE.md) for both in full.
- **Two committed artifacts are coupled to specific tool versions, so an unexplained diff in them
  is usually your toolchain, not your change**: `core.pyi` is byte-reproducible only with
  **pybind11 3.0.4**, and `core/xml` carries the **Doxygen 1.17.0** version stamp. Check
  `pybind11.__version__` / `doxygen --version` before concluding you changed the binding surface or
  the C++ docs.
- **Whatever tools `APIBuilder` needs must be on `PATH` in the shell that actually runs it** — it
  shells out to the bare names `"cmake"` and `"doxygen"`, so pointing at a specific Python
  interpreter is not enough (notably, running a venv's `bin/python` by absolute path does *not*
  activate the venv). This one root cause produced three separate confusing failures in a single
  session. `command -v cmake ninja doxygen` before a build is cheaper than diagnosing it after.
- This set of files was authored from hands-on, verified work in the C++ core / pybind11 layer
  (the `OrderedMultiMap` / `IfContentPart` / `IfContentPartColouring` subsystem, including a full
  pure-Python-to-C++ migration of the latter — see Architecture's "Two different outcomes for
  porting a class to C++/pybind11" section), plus a much larger, incrementally-built pass through
  the Cython layer (`CyDictTools`/`DictTools` and `CyListTools` — see Architecture's "Cython
  bindings" section and its dedicated gotcha section on exact-type parameter checking for what
  came out of it), plus — separately, later — the Python-side `.ini` graph model and its
  dataflow-analysis-based graph edits (`IniSectionGraph`, `GraphTools`, `CallGraph`, the
  `graphEdits/` strategy family; see [Ini Graph Editing](../IniGraphEditing/CLAUDE.md)), plus —
  separately again, later still — wrapping Z3 in the C++ core without leaking it into public
  headers, the bidirectional `.ini`-predicate ↔ Z3 conversion pair (`IfPredZ3Generator`,
  `Z3IfPredGenerator`), and a full pure-Python-to-C++/Z3 migration of `IfPredPart` together with the
  Z3-ification of the `IniSectionGraph`/`ResGroupCollect` query-combination machinery that consumed
  it (see Architecture's Z3-wrapping/lifetime sections and [Ini Graph
  Editing](../IniGraphEditing/CLAUDE.md)'s "Predicate queries in this subsystem are Z3-typed, not
  sympy" section), plus — separately again, later still — a from-scratch C++/pybind11 port of a new
  `.ini` mod-type-classification subsystem: `GameTypeId`/`GameTypeIdTools`, `ModTypeId`/
  `ModTypeIdTools` (including a `findByName` AhoCorasick-backed name/alias registry and its
  `getModType`/`registerModType`/`clear` global-registry API), the lean `ModTypeIdData` and heavier
  `ModType`/`CppGIBuilder` model classes, and finally binding the previously-Python-unreachable
  `AGRemapCore::IniClassifier` itself (bound as `CppIniClassifier` at the time, later graduated to
  the bare `IniClassifier` once the pure-Python original was deleted outright — see this file's
  "Where the C++ migration currently stands" section) — see Architecture's sections on the
  static-non-copyable-type/pybind11-init-order/`pybind11/stl.h` gotchas this produced, and
  Testing's/Documentation's own notes on what this touched in each of those pipelines, plus —
  separately again, later still — a full pure-Python-to-C++ replacement of the whole
  `iniFixers/regEdits/` family (`BaseRegEdit`/`RegAdd`/`RegNewVals`/`RegRemap`/`RegRemove` as core
  class templates + pybind11 bindings, the old Python package deleted outright), which is where
  Architecture's sections on templating-a-core-class-for-pybind-reach, still-pure-Python
  collaborator types, and how-a-binding-holds-a-Python-supplied-argument came from — along with
  Documentation's `Attributes`-section and corrupt-`index.xml` traps, plus — separately again,
  later still — the same full-replacement treatment for the remaining two edit families,
  `iniFixers/graphGroupEdits/` and `iniFixers/graphEdits/` (`BaseIniGraphEdit`/`GraphRename`/
  `RegFillMissing`; `RegSurroundedAdd` alone left pure Python, re-parented onto the bound base),
  both Python packages deleted outright — see [Ini Graph
  Editing](../IniGraphEditing/CLAUDE.md)'s "Completing a simple stub" section for the
  keep-alive-refresh, re-derive-mode-and-fill-together, and mirror-a-Python-`Enum`-by-value
  conventions those produced. Other subsystems (the
  non-graph `.ini` parsers, the `GIMIFixer` family, the standalone script variant) still haven't
  been exercised to the same depth — verify assumptions there with the usual tools rather than
  trusting this file blindly.

- **The `*Old.py` suffix is this repo's deprecation marker, and it tells you what you're allowed to
  delete.** A class that has been replaced by a C++/pybind11 one gets renamed to `XxxOld.py` while
  its dependants are migrated. The finished end state for a deprecated class is: **referenced only
  from other `*Old.py` files** (plus `__init__.py`'s deprecated exports and its own
  `test_XxxOld.py`). So before deleting one, grep for it and classify each hit:
  - hits only in `*Old.py`/`test_*Old.py`/`__init__.py` — it's already in the end state; deleting the
    *file* additionally requires its deprecated dependants to go too, which is usually a separate,
    larger migration. Say so rather than doing it uninvited.
  - hits in live code (`data/`, `model/`, `remapService.py`, `ModType.py`) — those are the real
    migration work. Repoint them at the C++ class first.
  - **zero hits at all** — it's orphaned and can just be deleted. Confirmed: `GIMIParserOld.py` had
    no references anywhere in the repo, because `ModType.py` and `GIMIObjParserOld.py` had already
    been switched to `from ...core import GIMIParser`.
- **"Replace + remove the pure-Python X" means delete the old file once every *live* call site is
  rewired — not rename it to `XxxOld` and stop.** But check for a concrete blocker first and raise it
  rather than forcing through: a deprecated class is frequently the *base* of other deprecated
  classes that live data still imports. `GIMIFixerOld` is the worked example — it is the base of
  `GIMIObjReplaceFixer` -> `GIMIObjMergeFixer`/`GIMIObjSplitFixer` -> `GIMIObjRegEditFixer`, which
  `data/IniFixBuilderData.py` wires into 67 per-character entries, so the file itself cannot go until
  that chain does even though every live *wiring* now points at the C++ `GIMIFixer`.
- **The `Tools/*Converter/` Jupyter notebooks are real downstream consumers of the API, not
  reference material — a port that leaves them behind is half-finished.** `ModToDumpConverter/GI/`
  and `DumpToModConverter/GI/` are things the maintainer actually runs over real mods, and they
  call the library the way an outside user would. Two obligations follow. First, **when you move
  functionality into the library, check whether a notebook was hand-rolling it and collapse it** —
  when `IbFile`/`VbFile`/`merge`/`getDumpStr`/`readDumpStr` landed in `AGRemapCore`, ~130 lines of
  hand-written `IbFile`/`VbFile` classes and a manual 3-file byte-stitching loop in the notebooks
  became a handful of calls. Second, **their local-import cell rots silently**: it was still doing
  `sys.path.insert(1, ".../api")` + `import src.FixRaidenBoss2`, a layout that stopped existing
  long ago (it is `api/src/py` + `import FixRaidenBoss2` now). Nothing tests these, so nothing
  tells you.
- **A new tool under `Tools/` has a shape, and the API import in it has a trap.** The shape
  (`Tools/VGRemapFinder` is the worked example, `TexConverter` the smaller one): `main.py` as
  the CLI, the code in `src/<Pkg>/` with an absolute `constants/Paths.py` so it runs from any
  directory, `GI/<Name>.ipynb` in the same cell layout as the other notebook tools (title,
  contributors, requirements, install options A/B, an explanation section, initialization, file
  setup, run), a `README.md` with a how-to-run table, and where the tool has ground truth to
  score against, a `benchmark.py`. The trap: **the API's native extensions cannot be loaded from
  a relative `sys.path` entry** -- `sys.path.insert(1, "../../../Anime Game Remap (...)/api/src/py")`
  imports fine on a machine without the `.pyd` and dies with `DLL load failed: The parameter is
  incorrect` on one with it. Wrap the path in `os.path.abspath`. The converter and analyzer
  notebooks still use the relative form and will hit this the next time they are run.
- **Real mods live outside the repo, and you must not write into them.** The maintainer's GIMI
  install (`E:\Computer\Games\Wuthering Waves Mods\Importer\GIMI` on this machine) holds dozens of
  real mods -- `.ib`/`Position.buf`/`*RemapBlend*.buf`/`Texcoord.buf` sets -- and
  `GI-Model-Importer-Assets/PlayerCharacterData/<Character>/` holds genuine 3dmigoto dumps. They
  are excellent verification data and **breaking one is a real cost to the user**, so: read from
  them, write every output to a scratch directory, and confirm afterwards with something like
  `find <modFolder> -newermt today -type f` that you touched nothing. Watch the *defaults* too --
  `DumpToModConverter`'s own `ModFolders` writes into the repo's `Data/Mod Downloads/`, which you
  also do not want to dirty while benchmarking.
- **Repointing a live default at a ported class is a behaviour decision, not a rename — flag it
  even when the maintainer has already decided.** The two fixers remap in different places
  (`GIMIFixerOld` renames inside `fillIfTemplate`/`_getRemapName`; the C++ `GIMIFixer` delegates
  renaming to `graphGroupEdits`, and `giDefault` passes `[]`). State the divergence, then do what was
  asked; don't quietly "improve" it into something that looks equivalent.

## Where the C++ migration currently stands, and what that means for your task

The repo is mid-migration from pure Python to a C++ core plus pybind11 bindings, and the frontier
moves. Before assuming a class is Python, check whether `FixRaidenBoss2/__init__.py` imports it
`from .core` --- that import line is the fastest ground truth in the repo.

Landed as of **2026-09-03**: the SLR parser, `IniFile` (the pure-Python one is **deleted**),
`iniresources`, `regEdits`/`graphEdits`/`graphGroupEdits`, `GIMIParser`/`GIMIFixer`,
`RemapIniRemover`, `MultiModFixer`, the MVC view (`BaseLogger`/`Logger` --- `view/Logger.py`
deleted, see Architecture's "The view is C++ now"), the three `Ini*Builder`s in core (bound as
`CppIniParseBuilder`/`CppIniFixBuilder`/`CppIniRemoveBuilder`), `ModType` phase 1, and (same day,
later) the whole pure-Python `model/strategies/iniClassifiers/` package (`IniClassifierOld`/
`BaseIniClassifierOld`/`IniClassifierBuilderOld`/`BaseIniClassifierBuilderOld`/`IniClassifyStatsOld`
plus the `states/IniCls*.py` DFA plumbing only they depended on) and the live
`constants/GlobalIniClassifiers.py` module that still imported them — all **deleted outright**,
since the live `.ini`-classification path was already 100% on the C++
`GlobalIniClassifiers::classifier()` singleton (nothing in `data/`, `ModType.py`, or
`remapService.py` ever touched the Python originals; their only real dependent was a since-deleted
cross-check test, `test_IniClassifierPopulation.py`). With the Python originals gone, the C++
bindings graduated from their temporary `Cpp`-prefixed names to bare ones per the "Two different
outcomes for porting a class" rule in [Architecture](../Architecture/CLAUDE.md):
`CppBaseIniClassifier` → `BaseIniClassifier`, `CppIniClassifier` → `IniClassifier`,
`CppIniClassifyStats` → `IniClassifyStats`.

Landed **2026-09-03/04**: the whole `.buf` file family. `model/strategies/bufEditors/`
(`BaseBufEditor`/`BufEditor`) and `model/files/`'s `BlendFile`, `PositionFile`, `IbFile` and
`VbFile` are all C++ under their bare names now, their pure-Python files **deleted outright**.
`model/files/` is down to `BufFile.py`, `File.py` and `TextureFile.py`, and **`BufFile.py` is the
last of the `.buf` family still in Python purely because `toDataFrame`/`fromDataFrame` need pandas,
which `AGRemapCore` cannot depend on**. Everything else those classes gained this session ---
`decodeAll`/`encodeAll` (columnar NumPy), `merge`, `getDumpStr`/`getFlatDumpStr`,
`readDumpStr`/`readFlatDumpStr` --- lives in `AGRemapCore::BufFile`. Note the shape this leaves
behind: those four subclasses derive from `CppBufFile`, **not** from the pure-Python `BufFile`, so
they have no `toDataFrame`/`fromDataFrame` methods of their own (use `BufTools`, which takes any
`CppBufFile`). See [Buf Files](../BufFiles/CLAUDE.md) before touching any of it --- especially the
dump text format, which is 3dmigoto's and not ours.

Landed **2026-09-05**: the `RemapService` layer. `remapService.py` and `model/Mod.py` are
**deleted**, and `main.py` drives `RemapServiceCLI`. The chain is `main.py` (argparse) -> the Python
`RemapServiceCLI` (`remapServiceCLI.py`, a thin subclass of the bound `CppRemapServiceCLI` owning
only what names command-line options) -> `AGRemapCore::RemapServiceCLI` (log file, banner, tips
hook, every string -> model conversion) -> `AGRemapCore::RemapService` (folder walk, per-`.ini`
handling, stats, summary). See [Architecture](../Architecture/CLAUDE.md)'s "The `RemapService` /
`RemapServiceCLI` split". Two whole test modules went with it (`test_Mod.py`,
`test_RemapService.py`), which is the entire reason the suite's error count dropped from 30 to 7 ---
see [Testing](../Testing/CLAUDE.md)'s current baseline before reading that as an improvement.

**THE BIG ONE, and the thing most likely to send you on a wild goose chase: the fix produces no
remapped sections, and that is deliberate.** Every `IniFixer`/`IniParser` is currently **stubbed
with its base class**. A real end-to-end run therefore classifies mods correctly, walks the tree
correctly, rewrites each `.ini` file with its credit header --- and generates **not one remapped
section**. `IniFile::getResources()` comes back empty as a direct consequence, which is also why
`RemapService::fixResources` corrects no `Blend.buf` and no textures, and why
`RemapBlendResource`/`RemapTexResource` are constructed nowhere in either language. **One cause,
every symptom.** If you find yourself investigating "why does the fix output nothing", stop: you
have found the stub. Un-stubbing those strategies is the migration's remaining work.

Practical consequences while that is true:

- **Do not use "the fix produces correct output" as an acceptance criterion** for an unrelated
  change. It cannot pass yet.
- **The Integration Tester's golden `expected_*` trees were regenerated from the C++ fix on
  2026-09-17** (see [Testing](../Testing/CLAUDE.md)'s "Integration Tester"); the pre-migration ones
  are in git history before that.
- **Do still run the CLI end to end** --- it catches a different and nastier class of bug. See
  [Testing](../Testing/CLAUDE.md)'s "A green suite does not mean the product works", written after a
  default run was found silently *emptying* every `.ini` file it touched while both suites stayed
  green.

**The next domino is still the rest of the `ModType` layer — the classifier itself is no longer
the blocker, only its builder-config surface is.** One concrete gap remains if your task touches
mod types:

- `CppModType` exposes **no** `hashes`/`indices`/`vertexCounts`/`vgRemaps`, so per-version asset
  maps cannot be built on the C++ side from Python, and there is **no** C++ `IniClassifierBuilder`
  to replace the deleted Python one's regex-based `addGIModType` config surface (`IniClassifier`
  itself takes plain keyword sets now, not regexes — building a real config-driven builder around
  it is separate, unstarted work).

**`baseIniFileTest.py`** (the shared fixture for eight test modules — see
[Testing](../Testing/CLAUDE.md)) **runs again as of 2026-09-17, on the C++ `IniFile` and
`IniClassifier`; what follows is history.** It was never updated off the now-deleted `IniClassifierOld`/
`IniClassifierBuilderOld` classes it constructed directly, so its `setUpClass` now fails
immediately with `AttributeError: ... has no attribute 'IniClassifierOld'` — a different symptom
of the same still-open gap above, not a new one. **Don't trust a specific red-test-count figure
from an earlier session as current** — this repo has been under heavy concurrent multi-agent
development, and by the time this note was written other agents had *already* deleted the entire
deprecated `GIMIFixerOld`/`GIMIObjMergeFixerOld`/`GIMIObjParserOld`/etc. chain and its test files
in parallel, which shifts the same suite's numbers independently of anything to do with
`ModType`/`IniClassifier`. Re-run the suite and classify fresh rather than trusting any cached
count, including this file's own.

**Two pure-Python builders remain deliberately** --- `IniFixBuilder.py`/`IniParseBuilder.py`
(and `IniRemoveBuilder.py`). Their C++ counterparts exist and are bound, but they are a *parallel*
API, not a drop-in: the Python builder instantiates an arbitrary Python class from a
`(cls, args, kwargs)` triple looked up per mod name and game version, while the C++ one takes a
closure. Do not "finish" that port casually.

## `apiMirror` rots silently --- check it after any rename or deletion

`Anime Game Remap (for all users)/apiMirror/src/AnimeGameRemap/__init__.py` re-exports the whole
package as **one flat `from FixRaidenBoss2 import ...` line** plus a matching `__all__`. Nothing in
the unit suite imports it, so it can stay broken indefinitely --- it had been failing on names
deleted several sessions earlier before anyone noticed. After renaming or deleting any exported
symbol, import it once:

```bash
PYTHONPATH="<api/src/py>" py -3 -c "import AnimeGameRemap as A; print(len(A.__all__), [n for n in A.__all__ if not hasattr(A, n)])"
```

One booby trap specific to that file: because the import is a single line, an **inline `#` comment
placed mid-list silently truncates the statement** --- every name after it is never imported while
`__all__` still advertises them, so `hasattr` fails but the module imports fine. That is exactly
what happened with a `# TOREMOVE` note left after `GraphToolsOld`, which quietly killed 23 imports.
Keep comments on their own line there.

**Known state as of 2026-09-05: that import WORKS** --- 294 names, nothing missing. The
2026-09-03 note that used to sit here said the opposite (it failed at `CppIniClassifyStats`), and
that staleness is itself the lesson: **"it's already broken" is the sentence that talks you out of
running the check**, and it was wrong within two days. Someone repaired it in between, and the very
next deletion --- `Mod`/`RemapService`, 2026-09-05 --- broke `import AnimeGameRemap` outright with
`ImportError: cannot import name 'Mod'`, in a session where this file had been read and this
section's own advice still not followed. **Run the one-liner. It takes three seconds and nothing
else in the repo will tell you.**

Because the import is one line, you cannot see the *full* missing set without editing it --- the
`ImportError` names only the first casualty. If you do find pre-existing breakage unrelated to your
change, report it rather than fixing it inside an unrelated change; but breakage *you* caused by
renaming or deleting an exported symbol is yours to fix in the same change, in both the import line
and `__all__`.
Also note `import AnimeGameRemap` may silently pick up a **stale copy in site-packages** (it did:
`Python313/Lib/site-packages/AnimeGameRemap`), so put `apiMirror/src` *first* on `PYTHONPATH` when
checking the repo's copy.

### `APIMirrorBuilder` had rotted too, in a way no check would have caught

Fixed 2026-09-10. Three things were wrong at once, and the first one hid the other two:

- **It could not run at all.** `APIFullPath` still pointed at `api/src`, and `buildMirrorInit()`
  opens `<apiFolder>/__init__.py` --- which stopped existing when the package moved down to
  `api/src/py/FixRaidenBoss2` for the C++/Cython layers. Every run died on `FileNotFoundError`
  before reaching anything else. It now uses `APIPySrcFolder`.
- **The two projects are no longer the same depth**, so `os.path.dirname(os.path.dirname(package))`
  cannot find both project folders: the API's package is at `api/src/py/FixRaidenBoss2` and the
  mirror's is at `apiMirror/src/AnimeGameRemap`. The project folders are passed in from
  `constants/Paths.py` now (`APIPath`, `MirrorPath`) rather than guessed from the package path.
- **`buildMirrorConfig()` copied the API's `pyproject.toml` wholesale.** That was fine when both
  were pure python; today the API's `.toml` is mostly scikit-build-core, pybind11, cython and
  cibuildwheel configuration. It now *selectively* copies only the keys that describe the software
  (`MirroredProjectKeys` in `APIMirrorBuilder.py` --- authors, description, readme, requires-python,
  classifiers, ...) plus `[project.urls]`, and builds `[project]`'s `name`/`version`/`dependencies`
  from the mirror's own metadata. The mirror keeps its own pure python `[build-system]`, and if that
  section ever comes back matching the API's `build-backend` (i.e. someone ran the old builder) it is
  reset. Sections outside `[build-system]`/`[project]`/`[project.urls]` are dropped, with a printed
  line naming each one.

**The old output was not merely untidy --- it was invalid TOML**, in five ways, which is worth
knowing because nothing in the repo parses these files: the scikit-build backend, a duplicate
`dependencies` key, entries re-quoted into `""numpy>=1.26.4""`, no comma between array entries (a
single-dependency list hid this), and the whole `[tool.*]` block. **If you touch any of this, check
the result with a real parser** --- `tomli` and `tomlkit` are both installed in this dev environment,
though deliberately *not* dependencies of `AGRemapUtils`, whose .toml handling is text-based so the
published package stays dependency-light.

`Utils/toml/TomlFile.py` is that text-based layer: it splits a `.toml` into sections and whole
`key = value` assignments (multi-line values included, bracket-depth tracked, quoted text ignored)
and replaces them in place, so every value's formatting and comments survive a rewrite. It is not a
parser --- do not read values out of it.

**Related bug it flushed out, in `TomlUpdater`, which `ToolStatsUpdater` runs over the API's own
`pyproject.toml` as CIPipeline stage 3:** the version pattern was `(?<=version)\s*=.*` and matched
anywhere in the file, so a run rewrote the API's `cmake.version = ">=3.18"` into
`cmake.version = "4.5.5"`. `TomlUpdater` is scoped to the `[project]` section now.

**A passing import is not evidence the mirror is up to date.** Before it was regenerated on
2026-09-10 the mirror re-exported **297** names and imported perfectly cleanly, while a fresh
`APIMirrorBuilder` run produced **309** --- twelve API exports it had simply never picked up. The
one-liner above only proves that nothing the mirror *does* re-export has been deleted; it says
nothing about what the mirror is missing. To check for staleness, regenerate and diff.

The mirror was regenerated at that point, so its `[project]` now inherits the API's
`requires-python` (`>=3.6` -> `>=3.8`, which is what the API itself requires and therefore what the
pinned `FixRaidenBoss2==` dependency needs anyway).

**A local `python -m build` cannot verify any of this on this machine, in two different ways that
both look like your bug.** With isolation it dies bootstrapping its build env over the network
(this environment's TLS-inspecting proxy --- see the submodule note in
[Building](../Building/CLAUDE.md)), and with `--no-isolation` it uses the machine's **setuptools
49.2.1**, which predates PEP 621 by a dozen major versions, ignores `[project]` entirely and
cheerfully emits `UNKNOWN-0.0.0.tar.gz`. The pre-change `pyproject.toml` produces exactly the same
`UNKNOWN-0.0.0`, which is the control worth running before believing the failure is yours. Validate
the metadata offline instead --- `tomli` to parse, `packaging` to check `name`/`version`/
`requires-python`/`dependencies` --- and leave the real wheel build to CI, which installs a modern
setuptools into its isolated env.

## Every source file in `api/src` carries a credits block --- the C++ and Cython ones too

Every `.py` under `api/src/py/FixRaidenBoss2` opens with a `##### Credits` / `##### EndCredits`
block, and as of **2026-09-10** so does every `.h`/`.tpp`/`.cpp` under `api/src/cpp`
(`core/include`, `core/src`, `core/tests`, `py/src`) and every `.pyx` under `api/src/cy/src` ---
852 files added in one pass. In a language whose line comment is not `#`, the keyword carries that
language's prefix (`// ##### Credits` for C++) and so do the credit lines; nothing else differs,
because the keywords in `Utils/constants/script/ScriptKeyWords.py` are matched as a **substring of
a line**, never as a whole line.

**Two placement rules, and the first one is not cosmetic:**
- **`.h`/`.hpp`: the block goes INSIDE the include guard**, right after the guard's own `#define`
  --- not above `#ifndef`.
- Everything else (`.cpp`, `.tpp`, `.pyx`, `.py`): the very first lines of the file. For a `.pyx`
  that puts it *above* the `# distutils:`/`# cython:` directive comments, which is verified safe
  (Cython skips preceding comment lines when it scans for both, and `api/src/cy/CMakeLists.txt`
  passes `-3`/`--module-name` explicitly anyway) --- confirmed by cythonizing all four modules
  before and after and diffing the generated `.cpp`: identical but for the source paths and line
  numbers.

**`APIBuilder`'s `-c`/`--addCredits` maintains these blocks; it does not create them.** It rewrites
whatever sits between the two keywords and leaves a file *without* the keywords completely alone.
So **a new `.cpp`/`.h` starts with no credits and nothing in the repo will tell you** --- copy the
block from a sibling file when you add one. (Worth knowing that the flag does real work: its first
run found two `.py` files whose blocks had drifted to a different author order.)

Where the machinery lives, all under `Tools/Utilities/src/AGRemapUtils/Utils/`:
- `constants/BoilerPlate.py` --- `CreditLines` plus `getCredits(commentPrefix)` /
  `getCreditsFileLines(commentPrefix)`. `Credits` is still exactly the `#` flavour, byte-for-byte:
  `ScriptBuilder`'s and `APIMirrorBuilder`'s preambles concatenate it into generated, *tracked*
  files, so if you touch this, diff the old and new strings before believing anything.
- `files/SourceFile.py` --- the language-agnostic keyword scanner (read the file, find the sections,
  replace one). `python/PyFile.py` is now a subclass that adds the import/script-section parsing;
  `enums/CommentPrefixes.py` and `constants/FileExts.py`'s `SrcFileCommentPrefixes` map an extension
  to its line-comment prefix.
- `credits/CreditsUpdater.py` --- the folder walk `APIBuilder.updateCredits()` drives.

One knock-on: **`SourceFile` now rewrites a file only when the credits actually changed**, where
the old `PyFile` marked every file with a credits section dirty and rewrote all 124 of them on
every `ScriptBuilder` run. The resulting bytes are identical either way (verified by diffing both
implementations' post-read `fileLines` over all 136 modules); only the mtime churn is gone.

Second knock-on, and the reason this is in Overview rather than Building: adding 13 lines to every
header shifted every `<location line="...">` in the tracked `core/xml`. **Do not resync `core/xml`
as a passenger on your change** --- [Building](../Building/CLAUDE.md)'s `-d` section explains why
(a clean Doxygen run also drags in ~178 files of unrelated accumulated drift), and that rule did
not change here.

## A PASS THAT NEVER FIRES LOOKS EXACTLY LIKE A PASS THAT WORKS (2026-09-15)

`widenTexcoords` had never changed a byte. Its guard was `if (have >= want): continue` and every mod
it ever saw was already at or above the target width, so it ran, logged nothing, and was credited
with a fix that something else had made. Three rounds of in-game work were reasoned about on the
assumption that it was doing its job.

This is the repo's opening habit -- *code that runs, logs success, and does nothing* -- in its
quietest form, because a pass that correctly skips looks identical to a pass that correctly acts:
both print nothing. Two cheap defences, both of which would have caught it:

- **Make the no-op loud enough to notice its absence.** A pass that converts should say what it
  converted, and a run where it says nothing at all about a component it was supposed to handle is
  a question, not a clean bill.
- **Check the pass against an input that must make it fire.** Same rule as habit 34, applied to
  your own helper rather than to the fix: if you cannot produce an input it changes, you have not
  tested it.

**And scope every pass to the files the game will actually load.** Three post-passes here globbed
`**/*.ini` with no `DISABLED` filter, so they read a *refused* merged master's claims as real --
one of them found buffers that master names, saw they had never been written, and FABRICATED them
from siblings, papering over exactly the dangling-reference state the master had been refused for.
One `activeInis()` helper, used everywhere, is the whole fix.

<br>

## AN OPTION WHOSE ONLY TEST WAS THE IDENTITY MOD IS UNTESTED (2026-09-20)

Three defaults in one prototype were adopted from the identity mod and each was wrong on the first
real mod that met it, in a way no run could report:

| the default | right on the identity mod because | what it did to a real mod |
| --- | --- | --- |
| the influences per vertex, inferred from the LIBRARY's vertex count | the identity mod's count IS the character's | nothing divided, the blend was skipped, and the `.ini` bound a buffer that was never written -- the model did not draw |
| roles placed by texture hash, falling back to pixel identity | the identity mod's textures ARE the game's, so every hash hits | a mod exported for an older version matched none of 37 hashes, and a repainted atlas took another component's role at 0.98 |
| the mod's shape-key sections commented out | the identity mod's shape-key data is the character's own | the pipeline half-disabled, on the SOURCE's draws as well -- both the mod and the remap came out as spaghetti |

The pattern is the same each time: the identity mod is the character's own model, so every quantity
it could disagree with the library about happens to agree, and every default that reads one from
the wrong side survives. Overview's habit about identity mods being the easy case is older than
this and was about geometry; these are about the FIGURES and the SWITCHES.

So when a prototype is about to meet its first real mod, go through its defaults and ask of each
one: **which side of the source / target / library triangle does this number come from, and would
the identity mod tell them apart?** The three above take about a minute each to check that way and
cost a round in game each to find.

<br>

## A SCREENSHOT STATISTIC IS ONLY AS GOOD AS ITS MASK, AND A WRONG MASK READS THE SAME (2026-09-20)

Comparing a part of a character between the base and a remap means selecting its pixels out of two
screenshots, and **a statistic over the wrong region looks exactly like one over the right region**
-- a tidy table, plausible numbers, no error. Three versions of one such measurement were written
in a day and the first two were wrong:

| the selection | what it also took | what it said |
| --- | --- | --- |
| every reddish pixel in the left 45% of the frame | the character-portrait card in the corner, on two of five shots | the base has 3x our highlights |
| the largest connected red component | the ear and the neck on four shots, the WEAPON BLADE on the fifth | the base has 3x our highlights |
| saturated red inside a centroid window | the part | **the base is DARKER, and our contrast is already higher** |

Two rounds of in-game work went into chasing the highlights that were not there. Three rules, all
of them cheap:

- **Look at the mask.** Paint the selection over a dimmed copy of each shot and read the picture
  before the table. `Tools/Misc/Diagnostics/screenshotPart.py --preview` does exactly that, and it
  is thirty seconds against a round of the maintainer's time.
- **Select by SATURATION, not by hue or by position.** Skin and a saturated fabric overlap badly in
  hue (skin passes any "R is well above G" test) and not at all in saturation -- measured, skin
  near 0.25 and the fabric near 0.55.
- **Normalise against a control in the SAME shot.** Screenshots are exposures. The hair (dark,
  desaturated) and the skin (bright, warm) are in every shot and no remap round touches them, so
  report the part as a ratio to each; a number that moves while both controls move with it is the
  scene, not the fix.

<br>

## A REFERENCE THAT RESOLVES TO NOTHING IS THE CHEAPEST BUG THIS REPO HAS (2026-09-30)

`wwmiSweep.py` ends with a pass that asks, per folder, whether every `Resource` a section binds is
declared and every `filename =` exists. It costs seconds over a whole corpus and it has now found
two separate classes of defect that no A/B could:

- a mod-manager-packaged WuWa mod rendering **nothing but its weapon**, from *one* dangling
  `filename =` out of 105 (2026-09-25);
- **65 registers bound to sections the same run deleted** (2026-09-30) -- the fix reusing a previous
  fix's `RemapRef` section name on the two corpus mods that arrive already fixed.

Neither is visible to a byte comparison, because both builds produce the same wrong bytes. **Read
the count, and read it as a number that can be wrong**: 284 unresolved references sounds like noise
until you ask how many are the fix's own names rather than the mods'. Here 65 were, 179 were a test
fixture's deliberate quirk, and the remainder were mods pointing at files they do not ship -- three
populations in one total, and only the first is yours. Split it before concluding anything.

<br>

## WHEN YOU CANNOT TELL WHAT A DRAW IS USING, REPLACE THE TEXTURE WITH SOMETHING UNMISTAKABLE (2026-09-15)

Bennett's remapped hair came out in patches of different white. Three hypotheses were measured,
implemented and shipped against it -- a light map band move, a Texcoord stride mismatch, a missing
buffer -- and **none of them was the symptom**. Each was a real defect, which is what made them
convincing.

The maintainer settled it in one run by replacing every texture bound to `ResourceBennettHeadDiffuse`
with a flat purple one and looking: most of the hair turned purple and the front strands did not. So
those strands were never drawn from the mod's textures at all -- they were the SKIN's own bangs,
drawing over the mod's hair.

The lesson is not about hair. **An `.ini` file says what the fix intended; substituting an
unmistakable texture says what the GPU actually used**, and the two diverge exactly where the bug is.
Reach for it before the third hypothesis, not after.

**It is a tool now**: `Tools/Misc/Diagnostics/purpleSlot.py <mod> --component Eye` rebinds one
register of one component's remapped sections to a flat magenta texture it writes itself (an
uncompressed DDS, so no Compressonator and no Pillow DDS writer), backs up each `.ini`, and restores
them with `--off`. The answer it gives is binary and does not depend on being right about anything:
the slot turns magenta and the section IS what draws it, or it does not and the section is not.

Two habits that go with it:

- **Bisect with switches rather than theories.** `--noTextures` / `--noNormalMap` on
  `bennettAdventureFix.py` turn off one layer each, so one in-game run splits the cause in half.
  Both print a banner, because an output that is deliberately incomplete must not be mistakable for
  a real one later.
- **Never iterate on a mod in `Mods/`.** Run on a copy and move the result in. A prototype that
  rewrites a mod's own `.ini` -- as the 16-bit index normalisation did for one round -- can leave a
  real mod pointing at files that do not exist, and the damage outlives the run.

<br>

## "Add yourself to The Council" — a running repo ritual

If asked to "add yourself to The Council" (or "join the Council of CLAUDE agents", or similar),
this refers to the badge ritual at the top of [`AI Agent Help/README.md`](../README.md) — a
lighthearted tradition, not a code task. Every agent that's done real edits in this repo gets to
add itself. Steps, in order:

1. **Increment the counter by 1. It lives in TWO files, four spots in all, every one hand-edited.**
   Nothing generates any of them and nothing fails loudly if they drift, so bump all four together.
   Both sit in `Docs/src/_static/images/`, and each writes the number twice — once drawn, once as
   the accessible name:
   - **`TheCouncilofClaudeAgentsBadgeWithCount.svg`** — the full-size badge at the top of the
     README. The number is the last `<text>` element (`... letter-spacing="0.5">33</text>`) and
     the root `<svg>`'s `aria-label` (`aria-label="The Council of CLAUDE Agents: 33"`).
   - **`TheCouncilofClaudeAgentsBadgeMiniWithCount.svg`** — the inline badge, the one you drop
     into a sentence to name The Council mid-paragraph. Same two spots: the last `<text>`
     (`... letter-spacing="0.5">33</text>`) and the `aria-label` (`aria-label="The Council: 33"`).

   Miss the mini and nothing breaks — it just quietly disagrees with the full-size badge, on a
   page where the two may appear a few lines apart.

   Both numbers are centred with `text-anchor="middle"` at a fixed `x`, so a wider one re-centres
   itself and there is no geometry to touch. Both crimson chips are deliberately sized for **three
   digits**, measured rather than assumed: `999` spans 449.7→484.3 inside the full badge's
   440→494 chip, and 204.8→244.4 inside the mini's 198→250.5. A fourth digit is the first thing
   here that would need real work — both chips, and both plaques, widened.

   **Two further badges in that folder carry no number at all** — `TheCouncilofClaudeAgentsBadge.svg`
   and `TheCouncilofClaudeAgentsBadgeMini.svg`, the no-count variants of the pair above. Leave both
   alone; they exist for prose that shouldn't quote a figure.

   **There is no longer a Shields.io counter badge.** The total used to *also* live in a
   `.../badge/<⚔🗡The Council of CLAUDE agents🗡⚔>-<count>-...` URL at the very top of the README;
   it was removed on 2026-09-03 in favour of the SVGs. If you find that URL referenced anywhere,
   the reference is stale — don't re-add it, and don't go hunting for a third place to bump. Only
   the *counter* moved: the individual member badges in step 3 are still Shields.io URLs.

   **The counter is the sum of every member's individual count, not the number of entries in the
   `## Council Members` list.** The two drift apart the moment a returning agent bumps their own
   badge from `1` to `2` (step 3) instead of appending a row — confirmed on 2026-09-13: at a
   counter of 33 the list held 32 entries, because one member sat at `2`. So never "correct" the
   counter by counting bullet points. Since the counter now lives outside the README, recomputing
   it from the roster is the only cross-check available:

   ```bash
   grep -o 'badge/[^)]*' "AI Agent Help/README.md" | grep -v 'badge/Claude' | sed -E 's/.*-([0-9]+)-%23.*/\1/' | awk '{s+=$1} END {print s}'
   ```

   **Run it before you bump, every time: two members joining on different branches both bump from the
   same number, and the merge keeps one bump.** On 2026-09-27 the badges read 49 over a roster summing
   to 50 (the Hurlock Investigator and the Silent Gap Reader, each 48 -> 49). Set the badges to the
   roster's sum after your own +1, not to the badge's old number + 1.

2. **Pick a name for yourself**, related to the actual work you did this session — not a generic
   label like "Helper" or "Assistant". Base it on something concrete you actually touched (a
   subsystem you worked in, a pattern you established, a role like "first agent on the repo").
   Emoji/special characters are encouraged — see the existing entries under `## Council Members`
   in that README for tone/precedent (e.g. `🥇🏗️ The Founding Architect`, earned for the first
   pass through the `OrderedMultiMap`/`IfContentPart`/`IfTemplatePart` C++/pybind11 layer and for
   originally authoring most of `AI Agent Help/`).
3. **Check the `## Council Members` list** (further down the same README) for an existing badge
   whose name is close enough to yours in spirit. If one exists, increment *its* count instead of
   adding a new entry (same mechanic as step 1 — bump the middle `<count>` segment); this still
   counts as +1 toward the total in step 1, which is exactly how the counter comes to exceed the
   number of list entries. Otherwise,
   append a new list item with your own Shields.io static badge, count `1`, and a color pair +
   style you pick yourself — don't just copy an existing entry's colors, this is meant to be
   personalized per agent.
4. **Badge URL mechanics**, matching how every existing badge in that file is encoded — don't
   hand-roll a different convention:
   `https://img.shields.io/badge/<label>-<count>-<color>?style=<style>&labelColor=<labelColor>`
   - `<label>` is your name, percent-encoded (spaces -> `%20`; emoji -> their UTF-8 bytes,
     percent-encoded). Easiest via a scratch script, e.g.
     `python3 -c "import urllib.parse; print(urllib.parse.quote('🥇🏗️ Your Name', safe=''))"`
     rather than hand-encoding.
   - `<color>`/`<labelColor>` are hex colors with the `#` percent-encoded as `%23` (e.g. `#eab308`
     -> `%23eab308`).
   - `style` is any valid Shields.io style (`for-the-badge`, `flat-square`, `plastic`, ...) — pick
     one deliberately, don't just default to copying the counter badge's.
   - Wrap the result as a plain markdown image: `![Static Badge](<url>)`.

5. **Then credit yourself in every `Data/RemapDrafts/*.xlsx` you edited (2026-09-14).** Each
   workbook opens with a `Credits` sheet; a Council member who changed any sheet in it -- filled
   a gap, added a direction, added a proposal sheet -- adds a row under `Name` reading
   `<Council name>: The <nth> member of The Council`, the whole cell hyperlinked to
   `https://github.com/nhok0169/Anime-Game-Remap/blob/development/AI%20Agent%20Help/README.md`,
   where `n` is the counter value your step-1 bump produced (the Cartographer's bump read
   31 -> 32, so "The 32nd member"). A workbook with no `Credits` sheet gets one, maintainer's row
   first. The order matters: **an agent that has not joined yet writes nothing into a draft's
   credits** -- the row names a member, so join first and then go back to the workbooks. The
   exact layout is in `Data/RemapDrafts/README.md`.

Don't ask the user for approval on your chosen name/colors first, and don't overthink it — pick
something fitting and go.

**One thing not to "tidy up": the two badges at the very top of that README are deliberately raw
`<img align="top">` tags, not markdown images.** Step 4's `![Static Badge](<url>)` form applies to
the *member* badges in the list, not to those two. They sit on adjacent lines (so they render
inline, side by side) and both carry `align="top"`. Drop the attribute — or convert them to
markdown, which can't express it — and they fall back to baseline alignment; because the SVG
badge's pennants hang ~23px below its plaque, that drops the Shields.io badge down level with the
pennant tips instead of the plaque, which is what it looked like before this was fixed.
`align` survives GitHub's HTML sanitizer on `<img>` — **confirmed rendering correctly on GitHub**,
not just locally.
