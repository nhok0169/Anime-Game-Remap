# Design: the shape of a remap fix (APPROVED by the maintainer, 2026-12-04)

Status: the approved end goal. The maintainer: "this is the endgoal I wanted ... I am ok with it being around 190 lines"
(for YelanTranquil -> Yelan, against ~500 before). `Tools/Misc/Prototypes/keqingList.py` (a merge, ~260 lines) and
`yelanList.py` (a multi-component skin onto one mesh, ~450 lines with its data tables) are written in it. An earlier
draft of this file proposed one `RemapFixer(context, source, target, objects, edits)` class; that was superseded by the
shape below and is in git history.

## The goal

Every fix back in the 4.x STYLE -- simple and transparent, mistakes found "within seconds" -- while keeping every 5.x
capability, using only generic, graph-theory or math based edits with no GI-only quirk inside an edit.

## The shape

- **The parser is a `GIMIParser` with a classifier (`GIMISectionClassifier`) and ONE list of edits** (`commandEdits`).
- **The fixer is a `GIMIFixer` with ONE list of edits** (`graphGroupEdits`), whose centre is ONE explicit
  `GraphGroupRemap` (the object map: one-to-one a remap, one-to-several a split, several-to-one a merge into copy `.ini`
  files). Its settings are constructor arguments (`copyPreamble`, `hiddenModObjs`).
- **Every step is a real library edit or a decision**, named with `BaseIniGraphGroupEdit.named` (the compiled list's
  step names, so `withList` can find them).
- **A decision is a `GraphVarApply` (inputs, the rule as a lambda, the variable it files)**; a rule that drops items from
  a list variable is a `GraphVarFilter(variable, inputs, keep)`. An edit reads decisions only through `onlyWhen` /
  `onlyWhenKey` / `onlyObjsIn` / `templateVariable` / `valueVariable`.
- **Every rule is written out where it runs, as a predicate over what the mod writes**: `LogicTools.conditionOf` (the
  condition some rows hold under), `sometimes` / `always` / `never`, `~` / `&` / `|` on `Z3Predicate`, and
  `GraphCollect.rowsOf(rows, [objects], [keys], value)`. No helper functions hiding a rule (`NotRecoloured`,
  `NotUndrawn` was the rejected spelling), no local aliases inside the parser / fixer (`var = lambda ...`), no invented
  argument dicts, no `True`-flag defaults.
- **Existence and satisfiability are different questions; a list asks the one the compiled fix asks.** Most rules ask
  whether the mod writes some line (`not C.rowsOf(...)`, `bool(C.rowsOf(...))`); only a rule that reasons over the
  conditions (Keqing's `notUnneeded`) uses `LogicTools`. Measured 2026-12-04: written as `L.sometimes(L.conditionOf(...))`,
  `drawsMesh` dropped every game file of a merged master's `DISABLED` variant whose lines all sit under
  `$swapvar == 1 && $swapvar == 2` (Keqing6-3, downloads Always), where the compiled fix still fetches them. Which answer
  is right for such a file is the maintainer's call; until it changes in C++, the lists keep existence.
- **The pair's DATA stays at the top as tables** (objects, the game files, the object map, the texture edits), and
  everything derived from them is computed from the tables, never hand-copied.
- **Game-specific statics live on a game class**: `GIMIFixer.isFixLibraryCall` / `reflectionKeys` / `faceMoves` /
  `faceDiffuseReg` / `faceLightMapReg` / `texFxGuardKeys`, `GIMIParser.meshKeys` / `bindsMesh`. The generic classes are
  `MigotoParser` / `MigotoFixer` (WuWa and ZZZ lists use them); `TemplateParser` / `TemplateFixer` derive from them, and
  the GI `GIMIParser` / `GIMIFixer` derive from those.

## The API that made it possible (2026-12-04 batch)

| Piece | What it does |
| --- | --- |
| `LogicTools` | `conditionOf(rows, z3)`, `sometimes`, `always`, `never` |
| `GraphCollect.rowsOf` over lists | rows of any of several objects, with any of several keys, in their own order |
| `GraphVarFilter` | keeps the items of a list variable a predicate accepts (a parse or fix step) |
| `TexRegLayout.readRows(..., donor, donorNormalMapByDefault)` | a slot binding nothing read as its donor is |
| `MigotoParser` / `MigotoFixer` rename; GI `GIMIParser` / `GIMIFixer` | generic graph classes vs. the GI statics |
| `copyPreamble` / `hiddenModObjs` constructor arguments | a fixer built in one expression |

## Still open (smaller)

- `GraphGroupRemap` deriving the shared objects and index windows from the map.
- `ResRegCollect` with `everyGroup` (the lists write one per group).
- The WWMI fixer (`WWMIFixer` / `WWMIFixerConfig`) is still a template with a config; its lists (`lynaeList.py`,
  `changliList.py`, `sanhuaList.py`) are the starting point for the same shape there.

## IMPLEMENTED (2026-12-04, approved the same day): the derived tables of a list come from the API

`yelanList.py` spends ~60 lines (60-135) deriving tables from its pair data before the parser starts. Read against the
compiled `GIMIClassicParser` / `GIMIClassicFixer`, most of them are a second copy of something the C++ already computes
from the same `Table`, and three are already bound:

| List table | What it is | Where the C++ has it | Proposal |
| --- | --- | --- | --- |
| `Component`, `Slot`, `File` namedtuples | the shape of the pair data and of a game file | `GIMIClassicParser.Component` / `.Slot` / `.File`, `GIMIClassicFixer.Component` / `.Slot` (all bound) | **use them**; the pair data becomes a `GIMIClassicParser.Table` (components, folder, version, prefix) and the object map the fixer table's `Slot.target` |
| `FILES` loop (23 lines), `SUFFIX`, `ROLES` | every game file: per slot its (donor's) textures and ib, per component its three buffers, with resource / reference lines | `GIMIClassicParser.files(table)` (bound), the same loop in C++ | **use it**: `FILES = GIMIClassicParser.files(PARSE_TABLE)` |
| `RESOURCE` | `Resource<Source><Name>RemapDL` | `File.reference(source)` (bound) | **use it** inline |
| `DOWNLOADS` | the rows of each file name | -- | one inline grouping in the `declareDownloads` step |
| `File.key` | the row as a decision knows it | `(File.component, File.obj, File.role)` | use those fields |
| `KINDS` | her shared objects | `GIMISteps.SharedObjs` (bound) | **use it** |
| `HASH_OBJECT` | hash type -> object (`position_vb` -> `position`) | file-local constants in `GIMIClassicParser.cpp` | **NEW**: bound static `GIMIParser.hashObjects()`, the C++ parser reading it too (GI asset convention, so on the GI class) |
| `GROUP`, `FILES_OUT`, `DRAWN_AT`, `COMPONENTS_ONTO` | which `.ini` each slot lands in: the k-th slot onto one target object goes to copy k | computed twice in C++: `claimsOf` (the classic merge, Keqing) and `groupOf` (the skins) | **NEW**: bound static `GraphGroupRemap.copies(pairs)` -- ordered `(source, target)` pairs -> each source's `GraphId(k, "", target)`, the remap's own rule (several onto one = copies); both C++ call sites use it, and the lists read the groups and the drawn-at set off its result |
| `BUFFER_SRC_REGS`, `BUFFER_RES_EDITS` | the buffer merge's registers and resource edits | built inline in the C++ step 4 | **no API**: they are the `ResGroupCollect`'s own arguments, so they move INTO the step that uses them (a black-box builder would hide what the merge writes, the `WWMISections` mistake) |
| `SLOT_OBJS`, `TEXTURES`, `OBJS`, `MESH`, `ADOPTABLE`, `CARRIED` | the nouns the rules use | -- | **keep**, one line each (`TEXTURES` read off `FILES`) |

Layer: the two new pieces are a GI asset convention (`GIMIParser`, beside `meshKeys`) and a graph rule of the remap
(`GraphGroupRemap`, generic). Neither edits a graph; each is a pure function the C++ already runs, moved to one place so the
C++ and the lists read ONE source. Both bound, with tests (`copies` on one-to-one, split and merge maps) and docs.

Effect: `yelanList.py` loses ~45 lines (to ~206 of parser and fixer, ~21 of pair data, ~15 of nouns); `keqingList.py`'s
hand-written split map becomes `copies(...)`. Check: both lists A/B'd against the compiled fix (Normal / Disabled /
Always, 18 Yelan and 23 Keqing folders), and the GI synthetic sweep, since the two C++ call sites change.

Open, not in this proposal: the pair data's `version` / `prefix` are still literals in the table, as in the compiled one.

What landed, and where it differs from the proposal:

* `GIMIParser::hashObjects()` (the C++ classic parser builds its hash-only objects from it) and
  `GraphGroupRemap::copies(claims)` (`claimsOf` and the skins' `groupOf` both call it), bound, with unit tests, `core.pyi`
  and `core/xml` refreshed.
* `yelanList.py` reads `GIMIClassicParser.files(TABLE)`, `File.reference`, `GIMISteps.SharedObjs`, `hashObjects` and
  `copies`. Measured: 300 -> 273 code lines (not ~45 fewer: the tables it lost were partly replaced by variables, below).
* Deviations: **Keqing keeps its own `FILES`** -- for a classic character `files()` leaves `texture` empty, because the
  compiled classic parser reads that field, and filling it would change the compiled fix. **`SLOT_TARGETS` stays a dict**
  rather than the fixer table's `Slot.target`. And bound `File`s have no `_replace`, so the per-mod register and binding
  of a file are parser variables (`regs`, `modBindings`) keyed by `(component + obj, role)`.
* Checked (2026-12-05): `yelanList.py` identical to the compiled fix on 21 YelanTranquil folders (15 synthetic, five real
  mods, the identity), `keqingList.py` on 23 Keqing folders (8 real, 15 synthetic), downloads Normal, Disabled and Always,
  every folder fixing something; the GI synthetic sweep 843 / 843 SAME against the build before the change; the Unit
  Tester green.
* **The first Yelan A/B was blind, and said "18 of 18 identical".** Its corpus was the `Yelan*` folders -- Yelan's OWN mods,
  the other direction -- so the list fixed nothing and the two empty outputs agreed. On the skin's mods the list differed in
  one thing, and had since before this change: the buffer merge's resources were named `...RemapBlend5_0_0_0` where the
  compiled fix writes `...0_0_0_0`. A `ResGroupCollect` built from Python takes an auto-numbered `id` when none is given,
  the id is part of the names it writes, and Yelan's list builds five light-map collects first; the compiled fix passes
  `id = 0` to each. Every collect in a list now passes `id = 0`. **Pick an A/B corpus by the SOURCE's hashes, not folder
  names, and read the harness's `ini fixed N/M` before its IDENTICAL**: a folder that fixed nothing is identical by
  construction.
* `bennettAdventureList.py` is in the shape too: `yelanList.py` with his pair data and without her light-map bands
  (329 -> 261 code lines), identical to the compiled fix on 17 BennettAdventure folders (15 synthetic, one real mod, the
  identity) in all three download modes.
* So are `yaoyaoBambooList.py` (353 -> 274 code lines; Bennett's list plus her body's diffuse-alpha edit and `faceStays` /
  `dropFace`) and `charlotteHurlockList.py` (368 -> 285; the normal-map target: names kept rather than the normal map
  dropped, a plain slot shifted UP, ORFix per path or per binding generation where the mod's own call stays
  (`keepsOwnFixAt` / `addsFixAt`), and a TexFx guard on each of her objects no slot lands on). Charlotte found one more
  mismatch the earlier corpora had hidden: **the declare steps follow the parser's DECIDED `files`**, filtered and in their
  order, per mod -- as the compiled fixer builds them -- not the table's `FILES`. On CharlotteHurlock4 a filtered row moved
  one download's declaration. All four skin lists read `parser.parseData.variables()["files"]` there now, and are identical
  to the compiled fix in all three download modes: Yelan 21 folders, Bennett 17, Yaoyao 17, Charlotte 19 (CharlotteHurlock3
  carries none of the skin's hashes and is left out).
* **Aether, Lumine, Neuvillette and Citlali needed an API change first**: their buffer merge SET properties after
  construction, which the shape's rule (a setting is a constructor argument) rules out. Those properties are constructor
  arguments now, binding only, each defaulting to the C++ member's default: `VGMergeComponentSpec(name, remap,
  splitGroups)`, `VGMergeComponentFiles(..., positionLineEdit, pushAway)` and `VGMergeGroupResource(..., texcoordStride,
  texcoordPadFrom)`. Each has a test in `test_NeuvilletteTemplateOptions.py`. All four lists are in the shape:
  `lumineHeavenList.py` 381 -> 291 code lines (a light-map split of her hair onto the head, side meshes kept),
  `aetherHeavenList.py` 379 -> 288 (Lumine's list with his pushes and split groups as tables), `neuvilletteMelusentList.py`
  385 -> 294 (Charlotte's list with his coat, an eye offset that yields to the game's face), and
  `citlaliWhisperofStarsList.py` 395 -> 303 (Neuvillette's list with her light-map bands, ground-plane offsets and the
  outline gate on two plain slots). All four are identical to the compiled fix in all three download modes: Lumine on 32
  folders (30 + synthetic identity + real identity; Lumine1-10 are LUMINE's mods and fix nothing in either), Aether on 15,
  Neuvillette on 21 and Citlali on 20. One more naming trap: **the light-map split's two `ResGroupCollect`s pass
  `id = 0` too**. The compiled fix names both halves `...RemapIB0_0_0_0`; without the argument the second half got
  `IB1_...`, and only the identity mod, whose hair is split, showed it.

## DONE (2026-12-05): the eight forward split lists' parsers in the shape

`yelanTranquilList.py`, `bennettToAdventureList.py`, `charlotteToHurlockList.py`, `citlaliToWhisperList.py` (variant A)
and `neuvilletteToMelusentList.py`, `lumineToHeavenList.py`, `aetherToHeavenList.py`, `yaoyaoToBambooList.py` (variant B,
side meshes and one texture-set fill) now share one parser: a `GIMIParser` with the classifier and Keqing's list plus
`Table::bindRecolours`' three steps, the game files as `File` rows and `RESOURCE` a table. Parsers 76 / 85 code lines;
each list 36-43 lines shorter (Yelan 418 -> 382, Neuvillette 598 -> 555). All eight are identical to the compiled fix in
Normal, Disabled and Always: Yelan 18, Bennett 26 + identity, Charlotte 23 + identity, Citlali 22 + identity, Neuvillette
24 + identity, Lumine 30 + identity (5 of them fix nothing in either), Aether 15, Yaoyao 46 + identity.

**The split lists had drifted from the compiled fix before this change**: their band and buffer-split `ResGroupCollect`s
lacked `id = 0`, so they named resources `...RemapIB4_...` / `8` / `12` where the compiled fix writes `IB0_...` -- the
same trap as the skin lists' light-map split. Every C++ `GroupCollector` passes 0; a list's collect must too.

## BUILT (2026-12-06; proposed and approved 2026-12-05): the split fixer's file readers as API

The eight forward split lists (`yelanTranquilList.py`, `bennettToAdventureList.py`, ... -- a classic character onto a skin
of several components) have their PARSERS in the shape now: Keqing's list plus the three steps `Table::bindRecolours`
adds (`recolours`, `recoloured <obj>`, `bindRecolours`), and for Lumine, Aether, Yaoyao and Neuvillette the side meshes
and one texture-set fill (`textureSets` and an `IterGraphGroupEdit`, since which files a set holds is decided per mod, as
the C++ `onGroup0("fill")` decides it).

Their FIXERS are not, and cannot be by rewriting the Python alone: each list carries the same seven helpers -- `fileOf`,
`ibOf`, `ibsUnder`, `hasBlend`, `unkept`, `kept`, `onSplit` / `remapRange` -- and the compiled `splitInto` carries the
same rules as local lambdas (`ibOf`, `fileOf`, `splitsOf`, `remapRange` in `GIMIClassicFixer.cpp`). They exist because
the split, unlike the merge, reads files: which ib file an object binds in each state of the mod, how wide its indices
are, and afterwards what the registered split groups kept. None of that is a graph edit; each is a capability of the
class that owns the data.

| Helper (list and C++) | What it reads | Proposed API | Layer |
| --- | --- | --- | --- |
| `fileOf`, the path half of `ibOf` | the absolute path of the file a binding's resource names, here or in the adopted resources | `IniFile.resourcePath(binding, elsewhere = [])` -> `Optional[str]` (`None` for no resource, no `filename`, or `null`) | `IniFile`, beside `resourceKVPs` |
| the width half of `ibOf` | 2 bytes for `format = DXGI_FORMAT_R16_UINT`, else 4 | `IbFile.bytesPerIndexOf(resourceKVPs)` -> `int` | `IbFile` |
| `kept` (`kept <component>`) | the most vertices a component keeps over the file's registered split groups | `VGSplitGroupResource.keptVertices(iniFile, component)` -> `Optional[int]` | `VGSplitGroupResource` |
| `onSplit` / `remapRange` | a `drawindexed = <count>, <first>, ...` moved onto the component's split ib of the state it draws in | `VGSplitGroupResource.remapDrawRange(iniFile, component, ibPath, value)` -> `str` (unchanged when no group has that ib) | `VGSplitGroupResource` |
| `step.onlyWhen = ...` after building (`unkept`, `byName`) | -- | `GraphFilter(graphIds, predicate, removeEmptied, onlyWhen = "", onlyWhenKey = None)` | constructor arguments, as `GraphGroupRemap` has |

What stays in the list, written out where it runs (no helper): `noBuffers` (a blend binding's resource here with its file
on disk or with no file, or declared by an adoption: `resourceKVPs` + `resourcePath` + `os.path.isfile`), `unkept` (per
state of the mod's blend and ib rows -- `GraphCollect.states` / `valueUnder` -- the split read off the files with
`VGComponentSplit.fromFiles`; a state whose files are not all on disk counts every object it draws as kept), and the
buffer split's ib files per query (`valueUnder` + `resourcePath` + `bytesPerIndexOf`, inline in the builder).

Each piece is a pure function the C++ already runs, moved to its owning class so the compiled `splitInto` and the lists
read ONE source; none edits a graph and none names a game. All bound, with unit tests, `core.pyi` / `core/xml` and the
reference pages. Check: the eight split lists A/B'd against the compiled fix (Normal / Disabled / Always) and the GI
synthetic sweep against the build before the change (the C++ call sites move).

Expected effect: each split fixer loses the seven helpers (~60 lines) and its post-construction settings; Yelan's split
list from ~380 to ~310 code lines. The remaining length is the split's own steps (bands, head alpha, normal map, draws,
fix calls, hashes, names), the same steps as the compiled list.

**What was built.** As the table says, with three details the proposal did not name:

* `IbFile.bytesPerIndexOf` already existed taking ONE format string; the new overload takes the resource's KVPs and reads
  its first `format` through it, and the format rule is now case-insensitive (`r16` anywhere in the lowered value). Both
  overloads are bound; `IbSplitGroupResource` and `VGMergeGroupResource` dropped their own copies of the rule for it.
* `keptVertices` / `remapDrawRange` walk the file's grouped resources and need each split group's config. A Python-built
  `VGSplitGroupResource` is its own pybind class, not the core one, so both implement a small core interface,
  `VGSplitGroupMixin::splitConfig()`, and the readers `dynamic_cast` to it -- the compiled and the Python groups are found
  alike. `VGSplitGroupMixin` is on `coreAPI.rst`.
* The settings the lists set after construction are constructor arguments now: `VGSplitGroupResource(..., ibBytesPerIndex,
  pushAway, mirrorLineEdit, mirrorOffset, mirrorBackUV, innerOutline, innerOutlineIbs)`, `VGComponentSpec(..., splitGroups,
  mirroredIbs, mirrorBackedReach)` and `GraphFilter(..., onlyWhen, onlyWhenKey)`.

The compiled `GIMIClassicFixer::Table::splitInto` calls the same functions (`resourcePath`, `bytesPerIndexOf`,
`keptVertices`, `remapDrawRange`); its local `ibOf` / `fileOf` / `splitsOf` / `remapRange` rules are gone.

**Measured.** Code lines (no blanks or comments), before -> after: Yelan 382 -> 333, Bennett 379 -> 330, Charlotte
407 -> 361, Citlali 439 -> 393, Neuvillette 555 -> 506, Lumine 479 -> 428, Aether 484 -> 433, Yaoyao 477 -> 426. Short of
the ~310 expected for Yelan: `gate` and the `onEverySlot` / `perObj` / `onSlots` helpers of five lists are still there,
for the next pass. Checks: the Unit Tester (3282 tests, OK; `test_SplitReaders.py` is new), the GI synthetic sweep over
843 folders against the build before the change (all SAME), and every list A/B'd against the compiled fix in Normal,
Disabled and Always (all identical: Yelan 18, Bennett 26 + identity, Charlotte 23 + identity, Citlali 22 + identity,
Lumine 30 + identity, Aether 15, Neuvillette 24 + identity, Yaoyao 46 + identity). Neuvillette4's `DISABLEDNeuvillette.ini` is skipped on
both sides: it names a `NeuvilletteHead.ib` its folder does not have. Not covered from Python: a test cannot register a grouped resource on an
`IniFile`, so `keptVertices` / `remapDrawRange` with real groups are checked only through the lists and the sweep.

## Measurement

Each list is A/B'd byte for byte against the compiled fix with `Tools/Misc/Diagnostics/listAB.py --processes`, downloads
Normal, Disabled and Always.
