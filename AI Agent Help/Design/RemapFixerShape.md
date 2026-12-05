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
* Checked: both lists identical to the compiled fix (Yelan 18, Keqing 8 real + 15 synthetic folders; downloads Normal,
  Disabled, Always), the GI synthetic sweep SAME against the build before the change, the Unit Tester green.

## Measurement

Each list is A/B'd byte for byte against the compiled fix with `Tools/Misc/Diagnostics/listAB.py --processes`, downloads
Normal, Disabled and Always.
