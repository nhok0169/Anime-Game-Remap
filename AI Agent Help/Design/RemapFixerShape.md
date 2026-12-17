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

- (BUILT 2026-12-14, see below) the shared objects use `GraphGroupRemap`'s every-group flag; the index windows are
  per-group data and stay. The lists' per-group collects are one `ResRegCollect(everyGroup, resourcesPerGroup)` each.
- The WWMI fixer (`WWMIFixer` / `WWMIFixerConfig`) is still a template with a config; its lists (`lynaeList.py`,
  `changliList.py`, `sanhuaList.py`) are the starting point for the same shape there.
- **WuWa in this shape, per direction (2026-12-15):** `lynaeListTarget.py` (Lynae -> LynaePeppermint, the approved
  example), `sanhuaListTarget.py` and `sanhuaExorcistListTarget.py` (both Sanhua directions). Each is checked against the
  COMPILED fix with `reachBinds.py` (what every remapped override reaches through `run =`, each resource as the md5 of
  its file -- names and list layout ignored): Sanhua forward 14 of 14 mods equivalent, reverse 6 of 6, the legacy
  SanhuaExorcist3 (lifted, its merged skeleton supplied) included. The list is RIGHT where they differ by design (Lynae's
  3.8 shaders). Sanhua needed four API fixes, none of them Sanhua's: `LineUse::Skip` (a `handling = skip` section never
  lets the game draw, so the shared list's `ib =` is no draw there -- the draw condition of every WWMI component had
  included every state of its toggles), a linked `GraphCollect` with a key predicate matching the keys of the LINKED
  graphs, the Python parser runner handing edits their linked graphs at all (`PyMigotoParser::runStepsFromPy`; a
  Python-built linked collect had always come back empty), and `WWMIBlend::RemapInputs` with no remap files choosing
  `remapThroughVertexVG` / `liftLegacy` (a target under 256 bones). Sanhua's slot layout is a `TextureRegisters` block
  (`KEPT BY HAND: Sanhua 2.5 slots`) -- the compiled reverse plan had it as literals.
  `lynaePeppermintListTarget.py` (LynaePeppermint -> Lynae) matches the compiled fix on all 5 of her mods but for two
  bindings where the list follows the copied shader's code: the compiled fix carries `ps-t9` into the see-through draws
  held back until her upper body has drawn (her sheer shaders read `t0`-`t6`), and at 3.8 it moves her lower body's
  noise / foil to `t8` / `t9` with LYNAE's register rows while her copied 3.7 shader still reads them at `t7` / `t8`. It
  needed no API change: the held-back draws, the stencil marks and the hidden mesh are `WWMISections.ShaderDraw` facts and
  generic edits. Its registers are a `TextureRegisters` block (`KEPT BY HAND: LynaePeppermint -> Lynae`: where her copied
  shaders read noise and foil, and Lynae's own `@other` passes).
  `changliListTarget.py` (Changli -> ChangliNymph, 2026-12-15) matches the compiled fix on every binding of all 18 of her
  mod folders, judged by the file each binding resolves to. The one difference is Changli9's two restored copies, which
  override one hash twice: the list writes every override's line and the last one wins, where the compiled fix writes
  only that one. It needed no API change. What her mods needed beyond Lynae's list, each a visible step:
  * a texture override of a hash no table row names, identified by its file's thumbprint (`TexThumbprint.identifyFile`
    over `TextureThumbprints`), for a role nothing else found;
  * the skeleton latch in a section that runs a merge list without setting `$object_detected` (set there, before the
    first `if`);
  * a component drawn from mesh files of its own (`<shared list>.<name>`), given its own blend through
    `WWMIBlend.componentBlend`, bound after the merge list and kept out of the main blend's collect;
  * a LINKED `.ini` (Changli13's `textures.ini`): its file for a role is the one showing at that file's starting values
    (`IniParseData.startingValues` over a collect of its sections); its glow maps and toggled bindings are carried into a
    glow list (`templateOf`); and its state is copied (`IniFile.varState`), with variables renamed by `GraphVarRename`;
  * a file with component sections and no mesh gives up FIRST: given up at the end, its download steps had already run,
    and the run's download cache then wrote every shared download beside the linked file rather than the mod's.
  Open in all the WWMI lists: the order of one hash's overrides is the file's, where 3DMigoto's is `match_priority` and
  then section name. Every mod measured agrees.
  **ChangliNymph -> Changli (2026-12-16): `Tools/Misc/Prototypes/changliNymphListTarget.py`**, `changliListTarget.py`'s
  list with the pair's tables. Its sheer dress and shawl are drawn by the skin's own game shaders, and each falls back to a
  draw kept off Changli's outline pass (`ShaderDraw.fallback` runs the off-pass list). Its blend is narrowed to Changli's 4.
  It needed six `@other` rows for Changli in `TextureRegisterData.cpp`, read off `ChangliTextureUsage.json`; the WWMI sweep
  stays 139/139 SAME. Seven of eight folders reach the compiled fix's bindings exactly. ChangliNymph3 differs twice:
  (1) a COMPILED gap: the mod's toggled `this` on the sheer / shawl diffuse hashes is not carried (the compiled list binds
  only the game diffuse), where the list carries it; (2) a LIST gap: the mod binds its body textures under
  `if vs == 1718.3`, its own `filter_index` on the skin's 2.4 body pass shader. The compiled toggle copy drops that gate;
  the list wrote the condition as it is, which can never hold on Changli's draw. **The rule (the maintainer, 2026-12-16):
  a mod's own tag on one of the source's pass shaders reads as that pass, which the fix draws as the target's.** Every
  list now has a `passTags` step (each `filter_index` the mod gives a shader any version's `DrawPasses` row files for the
  source, per component) and reads each binding's condition with the stage set to the tag, through the new
  `Z3Predicate::withValue(variable, value)` (bound, tested in `test_PythonParity.py`). After it, ChangliNymph3's body
  reaches the compiled bindings. Of every `.ini` in the WWMI folder only ChangliNymph3 and its two copies tag a source
  pass, so no other list's output moves. The compiled `WWMIFixer` follows the lists next (including the sheer / shawl
  toggle it does not carry).
  **Chisa -> ChisaParfait (2026-12-16): `Tools/Misc/Prototypes/chisaListTarget.py`.** Its blend is byte-identical to the
  compiled fix on all 20 Chisa folders (18 mods, the identity mod, the identity on the skin), the legacy Chisa17 included
  (lifted through `WWMIBlend.RemapInputs`, its merged skeleton supplied as Sanhua's is). It needed, besides the list:
  * **fresh 3.8 frame dumps of ChisaParfait** (studio, overworld, team menu): her face draws with `6742d55f` in all three
    (the table's `04b20649` in none), her eyes add `8aaca93a` / `a8ce23a1`, her front hair and hair have no `other` pass
    at 3.8 (only the `other2` outline, which sets `ps-t0` alone), and slot 5 has a main pass that binds one map and two
    material passes (`DrawPassData` / `TextureRegisterData` 3.8 rows; ChisaFixer's dead 3.7 `extraPassRegs` went);
  * **one version's rows are a slot's whole pass list** (the maintainer's choice, "per pass"): `getDrawPass` groups by
    (character, slot), `getTextureRegister` by (character, slot, pass -- `<role>` and `<role>@rabbitfx` the main one,
    `<role>@<pass>` another), the newest version at or below the one asked that has any row of the group holding the
    whole list, the oldest when every row is newer; `getDrawPassNames` lists a gap (`other2` with no `other`). The rows of
    every other group were restated at 3.8 so no lookup moved (GI 147 / WWMI 139 SAME but the Chisa pair);
  * **`IniFile::variableBounds` read an empty entry as "unconstrained"**: a cycle's blank step (`$haircolor = 0,1,`) or a
    bare `$swapvar_eyes` line left the variable unbounded, so a toggle covering every value it cycles through looked
    partial and got a stand-in first. An empty entry now writes nothing (3DMigoto's reading); test in `test_PythonParity`;
  * **the table rows the compiled config spelled as literals**: Chisa's mask skin code (`MaterialCodes`, 128) and the
    flats the fix invents (`MaterialColours`), read by both the list and `ChisaFixer` now.
  What the list does differently ON PURPOSE (each measured; the compiled fix follows next):
  * it binds only the registers a 3.8 draw of the pass SETS: no `ps-t1` / `ps-t5` on the outline passes, the outline's
    diffuse at `ps-t0` (where the dump shows it), nothing but `ps-t0` on slot 5's main pass -- so the accessory sheen
    download is gone;
  * the body mask: R >= 128 is skin, from the mask alone (the maintainer's "band is skin"); the compiled fix asks the
    diffuse for R 128-229, which on ChisaIdentity leaves 24k lower-body texels at R 203 cloth;
  * one hash's overrides as 3DMigoto runs them all (oldest hash generation first, then `match_priority`, then section
    name; the last `this` stands). On Chisa18 the compiled fix binds a game normal under `$Gloss == 1` where the mod's
    other section of the same hash still binds its own;
  * a toggle through RabbitFX's registers is carried (Chisa3's `$stockings` lower diffuse; the compiled fix binds only
    the first file);
  * the hair masks: a FLAT one the mod ships is left to the game, a mod with none gets her game mask (the compiled
    `flatLeftToGame` / `fallbackTextures` pair, as a parser fact `flatLeft`).
  Left as they are (no game effect): `GraphCollect::lastWord` writes a shadowed first line where two overrides bind under
  one condition (Chisa3, 5, 13), a stand-in first where a toggle is computed (`$eyes = $eyes + 1`, Chisa12), and slot 5's
  flats on a mod that draws nothing through it (Chisa1). Still literal, no table yet: the ribbon grade and its split
  height, the created textures' 16 x 16 size.
  **ChisaParfait -> Chisa (2026-12-16): `Tools/Misc/Prototypes/chisaParfaitListTarget.py`**, the Chisa list's parser and
  texture lists with Changli's skeleton remap and blend remap (Chisa is past 256 bones: the skin's row lands on 186 of her
  bones up to 418). Its blend, blend remap files and zero shape-key stream are byte-identical to the compiled fix on all
  five ChisaParfait folders, and the identity and ChisaParfait1 reach exactly its bindings. It needed Chisa's mask rows in
  `MaterialColours` (2.8 `upperMask` / `lowerMask` `.skin` (255, 26, 0, 255) and `.cloth` (0, 102, 0, 255), off her lower
  mask `3f0e6f21`; her upper mask is in no download folder and takes the same packing): the repack keeps R and G and writes
  Chisa's B and A, and the thighs the skin's skirt hides take her skin red. Four rules the earlier lists did not need:
  * **the mod's own texture lines stay where it wrote them**, moved onto the target's register of their role (`RegRemap`;
    a register of no role the target reads is dropped), because a section may rebind between its draws (ChisaParfait3's
    panel binds its own textures, draws, then the upper body's and the lower body's for later draws). The list still runs
    first with each role's last word; the earlier lists, which leave the mod's lines on the SOURCE's registers, are right
    only where the two layouts agree -- **to check in the other five with `reachBinds.py`** (passBinds cannot see a
    section's own lines);
  * **draws before the first binding take her game textures** (`late`: the registers a component's own sections bind
    after one of them has drawn, read off the rows' part position and line; none when the mod replaces a texture by hash,
    `IniParseData::lateBindings`' rule): a "game" list after the blend remap;
  * **the mod's register layout is the game it was made for**: its own lines are read at its vb0's version (3.5 / 3.7 put
    her panel's normal / mask / diffuse at `ps-t2` / `t1` / `t3`; at 3.8 the panel's main pass reads only `ps-t0`). A mod
    made at 3.8 shares 3.7's vb0, so it is read as 3.7: no other signal says which;
  * **a file known by its pixels**: a texture override of a hash no role is, or a `.dds` the mod declares and no line
    names (ChisaParfait3's eye `Texture6_4`), identified by `TextureThumbprints` (`RoleFileRules.identify`'s rule); and a
    flat mask on the mod's own line is replaced by her game mask (`ReplaceIf`), a flat hair mask's line dropped.
  Differences left, none with an effect in game: the `$xionzhao` (ChisaParfait2 / 4) and `$key2` (ChisaParfait3)
  diffuse toggles the list carries onto slot 3 / 4's outline pass, which skips its draw (`ib = null`, the compiled
  `extraPassNoDraw`), where the compiled fix binds the first variant; and the list's main-pass defaults the mod's own
  moved lines overwrite. Still literal, no table yet: the body diffuse alpha ceiling (119), the thigh hem / margin / growth
  (72, 2, 4), the blend width (8). **To check in game**: `extraPassNoDraw` was measured at 3.7 against the skin's
  `f8c96a27` pass; at 3.8 Chisa's slot 3 / 4 `other` pass is the shared outline `099489fc` / `1103e04c`, so skipping it
  may now remove her body's outline on a remap.

  **The other lists against `reachBinds.py` (2026-12-16)**, 52 mods over the six other directions, read for what
  ChisaParfait4 had (a mod's own `ps-t` line left on the SOURCE's register): none. Every difference is one of these:
  the compiled fix binding a file missing from the folder where the list binds the download (Sanhua2, Changli8); a flat
  mask the list refuses for her game mask (Lynae11's `_original`, `TexThumbprint.channelIsConstant`); Lynae's 3.8
  register shifts; the ChangliNymph3 sheer / shawl toggle the compiled fix does not carry; a toggle the list nests one
  level differently (Changli13's `$break`, the same lines); and a shadowed `lastWord` default (Sanhua6, Lynae3), written
  first and always overwritten by the line after it. **One real list rule came out of it, in all eight lists**: a mod's
  hash override fires from its component's `CommandListTriggerResourceOverrides` (`checktextureoverride`), AFTER the
  section sets `$object_detected = 1`, while the fix's texture list runs at the TOP of the remapped section, before it.
  So the override's usual `if $object_detected` must not be copied as a condition: in the first slot drawn in a frame
  (the latch's `$object_detected == 0`) the list would bind the default in its place (Lynae3's `$Hairs` hair, written
  `if !($object_detected == 0) && $Hairs == 1`). Each binding's condition is now read at `$object_detected` = 1
  (`Z3Predicate::withValue`, before the pass tags). **Open, API**: 3DMigoto variables ignore case and `Z3` names do not,
  so a mod declaring `$SocksColor` and testing `$sockscolor` (Lynae14) gets no `IniFile::variableBounds` for the
  variable its conditions read; the list then thinks the toggle misses states and writes her game texture as a default
  first -- always overwritten, so nothing changes in game, but a condition's variables should be compared without case.
  Left: the compiled `WWMIFixer` follows the lists.

  **The eight lists CONVERGED onto one shared list (2026-12-16; not yet in `Tools/Misc/Prototypes`)**, the step before the
  compiled `WWMIFixer` follows them (the maintainer's "shared list + own steps": one list of the shared steps over a
  small pair table, written out once; each pair adds its own steps by name, and a rule only one pair has is a step in
  that pair's file, never a switch). Built as a shared parser (~170 lines) and fixer (~285) with hooks where a pair's own
  steps go, plus one file per direction (36-233 lines: Sanhua 42 / 36, Changli 57 / 54 plus 206 shared between the two
  Changli directions, Chisa 104 / 123, Lynae 233 / 181). Assembled, each direction is ONE flat list of 554-768 lines,
  longer than the hand-written lists it replaces (297-637), because every direction now carries every shared step.
  Checked: all 72 mods of the eight directions run, and against the hand-written lists every fixed `.ini` is identical
  section by section but for the changes below; `reachBinds.py` against the compiled fix on the mods those changes touch
  (Sanhua6 / 7, Chisa2, Lynae11, ChisaParfait3, Changli13) shows only those changes and the differences already recorded
  above. What each pair had decided differently and now shares, each a change of output ON PURPOSE:
  * **the mod's own texture lines move to the target's register of their role** (ChisaParfait's rule, now shared; a line
    is dropped only where it collides with a register the fix binds on that slot): Chisa2's `ps-t2 = ResourceBase` goes to
    `ps-t3`, where the compiled fix already puts it (the old Chisa list left it on ChisaParfait's detail-code register);
    a mod line on a register of no role (Sanhua2's RabbitFX `ps-t17`) stays, as the compiled fix keeps it;
  * **the cleaned texcoords for the Sanhua pairs** (`ResourceTexcoordNoNaN`): Sanhua1 / 2 / 7 and SanhuaExorcist1 / 4 have
    NaN texcoord columns, and the other six compiled configs already clean them (the Sanhua ones do not set it);
  * **a flat mask is refused wherever a role file is found**, including a texture identified by its pixels: Sanhua6's
    bodice mask is a flat (203, 0, 0, 255), so her game mask is bound instead (Lynae11's flat jacket mask was already
    refused through the other path);
  * the list kinds are named as the compiled fix names them (`...TexturesPass0` / `Pass1`, where the Chisa lists said
    `Other` / `Other2`);
  * the mod's three merged-skeleton overrides are removed on a target under 256 bones, and the whole WWMI runtime's lines
    (`W.removedLines`) only past 256; a file with component sections and no mesh gives up first, for every pair.
  Left as they are: the order of independent lines (Chisa17's merge call against its list calls, ChisaParfait3's game
  and pass lists, which sit behind different `vs` guards). **To check in game**: Sanhua6's refused bodice mask and the
  Sanhua pairs' cleaned texcoords (wrap-equivalent by construction, but not seen).

  **The shared list in C++, with Lynae -> LynaePeppermint as its example (2026-12-16, awaiting approval; nothing
  registered in the builder tables yet).** `WWMIList` (`data/IniFixData/WWMIList.{h,tpp,cpp}`, 324 + 28 + 1665 lines) is
  the shared parser and fixer over a `WWMIList::Table`, with a pair's own steps (`WWMIList::Own`: `derive`, three parser
  places, and per fix its values then `FixerHooks` by place); `LynaeList` (`Lynae/LynaeList.{h,cpp}`, 54 + 828 lines) is
  her table and her own steps, translated from the converged Python. Bound only as `LynaeList.parser()` /
  `LynaeList.fixer()` (now in `PyWWMILists.cpp`). Checked: all 13 Lynae mods fixed through it give the same files as
  her Python list, every `.ini`, buffer, texture and shader identical by md5. Three traps the translation hit, none
  visible until it ran: the mod-type registry is EMPTY when a builder factory is made (name a character with
  `ModTypeIdTools::getName`, never `getModType(...)->name`, at factory time); `run.named(made->into, std::move(made))`
  reads a moved-from pointer under MSVC, which builds the by-value argument first; and `GraphVarApply::of` reads an
  `std::optional` result as "leave the variable as it was", so a step whose VALUE is an optional (a version that may be
  none) returns `std::optional<std::optional<T>>`.

  **All eight directions are C++ lists now (2026-12-16, the maintainer approved the shape), and they ARE the shipped
  rows: the old config path is retired (the maintainer's "Swap and retire it", the same day).** Each is a `<Pair>List` over `WWMIList` (`SanhuaList`, `SanhuaExorcistList`, `ChangliList`,
  `ChangliNymphList`, `LynaeList`, `LynaePeppermintList`, `ChisaList`, `ChisaParfaitList`), bound in
  `py/src/data/PyWWMILists.cpp` (`<Pair>List.parser()` / `.fixer()` / `.table()`). The two Changli directions share
  their own steps through `Changli/ChangliSteps.{h,cpp}` over each direction's data -- the C++ of the Python lists'
  `changliSteps.txt` include. Per-pair sizes (`.cpp`): Sanhua 87, SanhuaExorcist 65, Changli 93 + ChangliNymph 82 + the
  shared ChangliSteps 892, Lynae 828, LynaePeppermint 572, Chisa 250, ChisaParfait 391. Checked against the converged
  Python lists, every file by md5: Sanhua both ways, Lynae 13 / 13, LynaePeppermint 5 / 5, Changli and ChangliNymph
  19 / 19, Chisa and ChisaParfait 23 / 23 -- all identical. The `optional` trap above bit a second time (Chisa's
  ribbon island and ChisaParfait's thighs: with nothing to edit the step filed NO variable, and the texture edit threw
  "the parser filed no 'island'"); a step whose value may be none returns the optional ITSELF. A parallel A/B also
  showed that Lynae's props code map is fetched into one shared temp folder, so two processes fixing at once can read
  each other's half-written download (seen once in a parallel test run, never in a single run).

  **The swap and the retirement (2026-12-16).** `IniFixBuilderData.cpp` / `IniParseBuilderData.cpp` hand every WuWa row
  to `<Source>List::fixer()` / `::parser()` (a character's parse row is the list of the direction she is the source of:
  its fixer reads its own parser's variables). SanhuaExorcist's parse row, a stub until then, is real. Gone:
  `WWMIFixerConfig`, `WWMIParserConfig`, `makeWWMIFixer` / `makeWWMIParser` and their factories, `WWMITextureFacts`, the
  per-pair `<Char>Fixer` / `<Char>Parser` / `<Char>Textures` files, `LynaePropsFilmFlags`, `LynaeData`, and the Python
  bindings of all of them (`PyWWMIBuilders.cpp` -> `PyWWMINames.cpp`, which keeps `WWMINames`). `WWMIFixer` and `WWMIParser`
  are back to facts: `passGuard`, `passOverrides`, `removedLines` (with its `RegRemoval`), `mergedSkeletonSlotsFor`;
  `isWWMICall`, `bypassableBuffers`, `slotWithPrefix` and the thumbprint thresholds (`ThumbprintSize`, `IdentityMin`,
  `IdentityGap`). A captured game shader is a `GameShaderCode` (name, HLSL, constant buffers), the `GameShaders` table's
  input. The data tables are kept by hand (`genWWMIAssetData.py` read them off the filled configs), and every Python
  script built on the configs went with them (`editList.py`, `lynaeList.py`, `sanhuaList.py`, `changliList.py`,
  `sanhuaExorcistEdits.py`, `changliAcceptance.py`, the old `*Fix.py` prototypes of Changli and Lynae and their port
  tables, `listCrossRun.py`, `wwmiFlagMask.py`) -- the `<source>ListTarget.py` lists are the Python side now. Checked: the
  shipped rows through `RemapService` with no override, every output file by md5 against the converged Python lists, 72
  of 72 mods identical (Changli3 fixes to nothing on both); the Unit Tester (3309, OK) after its config tests were
  reworked onto the tables and the lists.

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

## BUILT (2026-12-06; proposed and approved the same day): the split lists' data as the compiled tables, and three small API changes

After the file readers went into the API, a split list (Yaoyao -> YaoyaoBamboo: 642 lines, 426 of code) is still about
twice its merge list (YaoyaoBamboo -> Yaoyao: 431, 274). Most of that difference is the split's own work, which the
compiled `splitInto` does too, and stays. What does NOT need to stay:

1. **Hand-built data where the compiled pair has a table.** Each split list keeps its own `Component` namedtuple (21
   fields, with ~20 lines describing them) and ~10 loose constants (`BANDS`, `DIFFUSE_EDITS`, `DRAW_ONLY_WHEN_UNDRAWN`,
   `FLAT_NORMAL`, `HIDDEN`, `GUARDED`, `SIDES`, `TEXCOORD_LINE`, ...). The compiled pair is exactly two tables: the
   source's `GIMIClassicParser::Table` (her game files) and a `GIMIClassicFixer::Table` with `splitInto =
   [SplitComponent, ...]` (the skin's components and the rest). Both are bound. The list writes those two tables, as the
   merge lists write `GIMIClassicParser.Table`, and reads its game files with `GIMIClassicParser.files(table)` in place of
   the hand-built `FILES` / `RESOURCE` / `FOLDER` / `VERSION` / `PREFIX` (`File.reference`, `File.url`,
   `File.fixedName`). Measured on Yaoyao: the same nine files in the same order, with the same resource names and URLs.
2. **`gate(step, onlyWhen, key)`**, a helper setting two fields after construction (7-9 uses a list). `GraphGroupEdit`,
   `ResRegCollect` and `GraphFilter` take `onlyWhen` / `onlyWhenKey` as constructor arguments; `ResGroupCollect` does
   not, which is the one gate left. **API: `ResGroupCollect(..., onlyWhen = "", onlyWhenKey = None)`.**
3. **`perObj` / `onEverySlot` / `onSlots`**, which build a `GraphGroupEdit` whose edits sit in ONE group (one source
   object's `.ini`): a list of per-group dicts, empty but for that group. The compiled `splitInto` has the same helper
   (`onObj`). **API: `GraphGroupEdit(edits, ..., group = None)`**: with `group`, `edits` is the one dict of that group's
   graphs, as with `everyGroup = True` (C++: an optional group on the step, so `onObj` goes too).
4. **`texture` of a classic table's files.** `GIMIClassicParser.files` names each texture's hash object
   (`tex_<slot>_<role>`) for a skin's table but leaves it empty for a classic one, and the split list needs it to find a
   recolour by texture hash. **API: a classic table's texture files carry `("", "tex_<obj>_<role>")` too.** Nothing of the
   classic parser reads the field (checked: only the skin parser does), so no compiled output can move.

The C++ `splitInto` uses 2 and 3 as well (one source; the list mirrors it). Expected: ~60-80 lines off each of the six
lists with layout steps (Yaoyao, Lumine, Aether, Charlotte, Citlali, Neuvillette), ~30 off Yelan and Bennett (point 1
only). Check: all eight lists A/B'd against the compiled fix in Normal / Disabled / Always, the GI synthetic sweep against
the build before, the Unit Tester, and `core.pyi` / `core/xml` / reference pages for the three bindings.

**What was built.** All four, as proposed:

* Each split list writes `SOURCE_TABLE` (a `GIMIClassicParser.Table`) and `TABLE` (a `GIMIClassicFixer.Table` with
  `splitInto = COMPONENTS = [GIMIClassicFixer.SplitComponent(...), ...]`), and reads `FILES = GIMIClassicParser.files(SOURCE_TABLE)`.
  The namedtuple `Component`, `File` / `RESOURCE` / `FOLDER` / `VERSION` / `PREFIX`, and the loose constants are gone.
  `SplitComponent` takes every field as a constructor argument (`offset`, `standIns`, `overlapRings`, `splitGroups`,
  `pushAway`, `vgComponent`, `mirroredObjs`, `mirrorOffset`, `mirrorBackedReach`, `mirrorBackUV`, `innerOutlineObjs`,
  `dropTexFx`, `seeThrough`), and a table field set to a Python callable (`diffuseEdits`, `splitTexcoordLine`) comes back
  as that callable.
* `ResGroupCollect(..., onlyWhen, onlyWhenKey)`, so the lists have no `gate`. The C++ `splitInto` keeps its own `gate`: it
  sets fields, which is C++'s convention.
* `GraphGroupEdit(..., group = None)` (C++: `std::optional<long long> group`): `edits` is the one dict of that group's
  graphs. `perObj` / `onEverySlot` / `onSlots` are gone from the lists, and so is the C++ `onObj` helper's per-group padding.
* A classic table's texture files carry `("", "tex_<obj>_<role>")`.

**Measured.** Lines, then code lines (no blanks or comments), before -> after: Yaoyao 642 / 426 -> 605 / 407, Lumine
652 / 428 -> 616 / 409, Aether 656 / 433 -> 623 / 416, Charlotte 540 / 361 -> 532 / 353, Citlali 593 / 393 -> 572 / 379,
Neuvillette 737 / 506 -> 710 / 490, Bennett 490 / 330 -> 473 / 318, Yelan 492 / 333 -> 471 / 318. **Far short of the 60-80
predicted:** a gated step is now spelled out where it is used (`GraphGroupEdit([...], group = GROUP[obj], onlyWhen = ...,
onlyWhenKey = obj)`) where a helper used to say it in one word, and the data is about as long as the constants it
replaced. What the change bought is that the list's data IS the compiled row: the same field names, read by the same
steps, with nothing to keep in step by hand. Each list also lost the generic steps its pair does not use (the list keeps
only what its table sets).

Checks: every list A/B'd against the compiled fix in Normal, Disabled and Always (RESULTS); the GI synthetic sweep over
843 folders against the build before the change (all SAME); the Unit Tester (3290 tests, OK: `test_GraphGroupEdit.py`
covers `group`, `test_SplitReaders.py` the constructor and the texture objects); `core.pyi` spliced for the four bound
classes, `core/xml` for `GraphGroupEdit` and `GIMIClassicParser::File` with their headers, and a Sphinx build with no
warning naming any of them.

**Found on the way, a compiled bug not fixed here:** `GIMIClassicParser` looks the source's vertex count up for an invented
blend section at `VertexCountVersion = "4.0"` (`GIMIClassicParser.cpp`), through `DownloadTools::vertexCountOf`, which needs
an exact version. Citlali, CherryHuTao and XianglingCheer have only 5.3 rows in `VertexCountData.cpp`, so such a section is
written `draw = 0,0` (the old Citlali list wrote 27102). No corpus mod reaches it; the list now mirrors the compiled fix.
And the face's file has no texture object (`("", "")`) where the old lists named `("", "face")`: the lists follow the
compiled parser.

## BUILT (2026-12-06; proposed and approved the same day): review epoch 1 -- what the lists can fix alone, and three small API additions they need

What was built, beyond the proposal below:

* **`GIMIClassicFixer.Slot` / `Component` take keyword arguments too**, so a merge list writes its components as one
  expression, as the two tables are now written.
* **In the SPLIT lists, an adopted resource is declared in a graph of its own** (one `(0, Download, <ref>)` graph per
  ref), as the compiled split's `declareDownloads` does. One graph holding every adopted ref leaked all of them into each
  copy `.ini`, which only a linked mod (Yaoyao's) showed. **The MERGE lists keep the one `(0, Download, "adoptedRefs")`
  graph**, because the compiled merge fixer writes them that way, into every copy `.ini`. Changing them to match the
  split made the linked Lumine, Aether and Citlali merges differ from the compiled fix, so that change was reverted.
  Neither layout is "the" rule: each list follows the compiled fix it is A/B'd against.
* **`TARGET_OBJS` is derived** from the table's slots (in slot order, which is the compiled `targetObjs`); the dead
  `head` / `dress` entries are gone with it.
* **The classic lists are generated from ONE text** (`keqingList.py`'s shape) with a flag per feature (split, merge,
  texture edits, register removals and remaps, `moveDrawIndexed`, texture adds), so Keqing, KeqingOpulent, Amber, Mona
  and Ayaka read the same, step for step, and differ only in their data and in the steps a pair leaves out (the steps
  are numbered without gaps).

The proposal as approved:

Epoch 1 (five read-only reviewers over 21 lists: the eight forward splits, the eight merges, Keqing, KeqingOpulent, Amber,
Mona, Ayaka and the three table tests) found the lists short of the approved shape in ways no A/B shows:

* **Old-shape classic lists.** `amberList.py`, `monaList.py`, `ayakaList.py` and `keqingOpulentList.py` are still the shape
  from before 2026-12-04: rule helpers (`drawsMesh`, `notRecoloured`, `anyOf`, ...), local aliases, `hiddenModObjs` /
  `copyPreamble` set after construction, steps built ahead and listed at the end, hand-built `FILES` and `HASH_OBJECTS`.
  `keqingList.py` is the one classic list in the shape. Fix: rewrite the four as `keqingList.py` is written, their files
  from `GIMIClassicParser.files(table)` (possible since the classic files carry their texture objects).
* **Split fixers.** All eight keep `var` / `rows` aliases, nested `def`s (`declareDownloads`, `specOf`, `splitOf`,
  `hideSections`), rule lambdas (`placedRoles`, `ownCalls`, `removeCall`, `addCall`, `remap`, `rename`, `keepName`), and set
  `copyPreamble` after construction; `TABLE.hiddenObjs` is left at its default where every compiled row sets `{}`; the
  position stride is a literal `"40"`; `bandObjs` is read the wrong way round (empty means EVERY object). **Yelan and
  Bennett skip the per-object layout decisions** the compiled split always makes: a mod whose section is already on the
  normal-map layout would be shifted twice by the list and once by the compiled fix -- a real difference no corpus mod
  reaches. Fix: write the split fixer in the merge lists' idiom (decisions take their inputs as `GraphVarApply`
  parameters, callables read `EditScope.parseData()`), with every pair on the compiled decisions.
* **Merge lists.** `TARGET_OBJS` is hand-copied (with dead `head` / `dress` entries in Charlotte, Citlali, Neuvillette and
  Lumine); `TARGET_NORMAL` / `SIDES` / `BANDS` / `OFFSETS` / `NOT_OUTLINED` sit beside the table instead of in it; a
  decision is named `plainLayout` where the compiled one is `otherLayout`; `watcherRows` / `ibDrawRows` are extra steps;
  some decisions run out of the compiled order; `draws` reads the stride off the parser's table. Fix: in the lists.
* Comments: stale headers, wrong step descriptions, pronoun slips.

What the lists cannot fix alone:

1. **The see-through draws.** Neuvillette's split decides which draws its TexFx mask marks see-through with ~45 lines of
   procedural Python (`seeThroughDraws`: read the texcoord and ib, rasterise each draw's UVs over the mask, count), the
   compiled fix with the same in a C++ lambda. Neither is a rule a list can write inline. **API: `DrawUVCoverage.markedDraws(ib,
   ibBytesPerIndex, texcoord, texcoordLayout, mask, draws, low, high)`**: the `drawindexed` values (of `draws`) most of whose
   vertices sit on a mask texel with red in `[low, high]`; none when a file cannot be read. Generic (a mask, a mesh, its
   draw ranges); the compiled decision calls it too, so the two stay one rule.
2. **Keyword constructors for the two tables.** `GIMIClassicParser.Table` and `GIMIClassicFixer.Table` are built empty and
   filled field by field (`SOURCE_TABLE.bindRecolours = True`, `TABLE.splitObjs = ...`), which is the setting-after-construction
   the shape forbids and the C++ rows' own spelling. **API: both take every field as a keyword argument**, as
   `SplitComponent` does since 2026-12-06, so a list writes each table as one expression.
3. **The two hash keys.** A list writes `"ib"` and `"tex_face_diffuse"` where the compiled fixer uses its file-local
   `IbHashKey` / `FaceDiffuseHashKey`. **API: `GIMIParser.ibHashKey()` / `faceDiffuseHashKey()`** (GI statics, beside
   `meshKeys`), used by both.

None changes a compiled output (1 moves a lambda's body into a bound function; 2 and 3 are bindings). Order: the list-only
fixes first (A/B'd), then the three additions in one build with a sweep.

Results: see "Measurement" below.

## BUILT (2026-12-06): review epoch 2 -- list fixes only, no API

A read-only review of all 21 lists and the three table tests against this file. What was fixed:

* **The classic `blendRemap` read every `vb1` of the blend object** (`keqingList.py`, `keqingOpulentList.py`,
  `amberList.py`, `monaList.py`, `ayakaList.py`). The compiled step reads only the lines inside the source's `blend_vb`
  window (`partPredicates` from `GIMIObjPartFilter.hashTypeParts`, the `hash` key tracked). The lists now do the same.
  **This can change output** where a blend section carries several hashes (merged masters, `DISABLED` variants).
* **Lumine's merge computed its unlanded objects at import time, at no version.** It now computes them in the `guards`
  step at the run's target version, as Charlotte, Neuvillette and Citlali do.
* **The classic face collect is a named step, `faceRows`, after `declareDownloads`**, as in the compiled list. A
  `withList` tweak by step name now matches both.
* **The classic texture edits live in `TABLE`** (`F.TexEdit`), beside its `fixCalls`, `removeRegs` and `remapRegs`,
  rather than as a module global. Ayaka's set-alpha-at-gamma edits stay functions, as they are in `AyakaFixer.cpp`: the
  API has no filter that sets an alpha. **Ayaka's texture ADDS stay a module global (`TEX_ADDS`)**: a `TexAdd`'s
  `creator` read back from `TABLE.texAdds` is a C++-owned (non-owning) pointer, and `TexCreate` needs a shared one, so
  every Ayaka `.ini` was skipped with `Non-owning holder (load_as_shared_ptr)` until it was moved back. **API gap:**
  `GIMIClassicFixer.TexAdd.creator` should hold its creator shared (as `TexCreate` does), so a list can read it back.
* `"ib"` / `"tex_face_diffuse"` are written as `GIMIParser.ibHashKey()` / `faceDiffuseHashKey()`.
* Every `faceSwap` reads `TABLE.faceReg` (each merge's default equals `faceDiffuseReg()`).
* Every buffer merge reads `TABLE.components` (vertex counts checked equal to the parser's).
* Housekeeping:
  * dead `import re` removed from seven split lists;
  * the split fixers' decisions unnumbered;
  * a stale Yelan comment fixed;
  * "her" in the comments of the four male characters' lists corrected.

What was NOT taken, and why:

* **`texFxGuards` as a set of objects** (the compiled decision's type). The lists' boolean gate writes the same sections:
  the compiled set is either every unlanded object or none. If one form should go, simplify the C++ to the boolean, then
  mirror it -- not the reverse.
* **Every split list carrying every step, each inert when its table field is empty.** The lists leave out the steps a
  pair does not use, as the classic lists do since epoch 1. A list shows what the pair does.
* **One `VGComponentSpec` list shared by `unkept` and `bufferSplit`.** They are not the same: `bufferSplit`'s specs carry
  the state's `mirroredIbs` / `mirrorBackedReach`. Sharing one would need a copy-with helper, which the shape forbids.
* **`import re` in Neuvillette's split.** The reviewer called it dead in all eight split lists, but Neuvillette's
  see-through shader names use it.

## BUILT (2026-12-07): review epoch 3 -- list fixes only, no API

Five read-only reviewers, one per family (the classic template, the split template, the merge lists in two halves, the
table tests), each told to read the compiled step beside the list step. Every behaviour difference they claimed was
confirmed in the C++ before it was fixed. None changes output on the current corpus: each is a mod, a version or a
download state the corpus does not reach. What was fixed:

* **The merge lists left out steps the compiled list gates on the MOD or the run, not on the pair.** This is not the
  epoch-2 question (a step whose table field is empty): `faceStays` depends on the face hashes at the run's versions,
  `texFxGuards` on whether the mod calls TexFx, the unlanded objects on the target version's index rows. A list without
  them is only right for the mods it was measured on. All eight now carry (Lumine and Aether: see epoch 4) `faceMoves`, `faceStays` /
  `dropFace` (the face kept in the remap, then dropped where it stays, as the compiled step order has it), `texFxGuards`
  and `guards`. Charlotte's and Yaoyao's `faceStays` were rewritten to the compiled rule
  (`!carried || (sameFace && !faceMoves)`).
* **The merge lists hard-coded their table's layout values.** `TexFxLayout.switches`, the `addsFix` library, the
  `byName` normal-map removal and `otherLayout` read `SOURCE_TABLE.targetNormalMap` (all but `otherLayout` undone in
  epoch 4); every `VGMergeGroupResource` reads
  `TABLE.texcoordStride` / `texcoordPadFrom`, and the texcoord `Stride` key is written only when the stride is set.
* **The merge parser keyed `fetched` by object and role, the compiled one by file** (`GIMIClassicParser.fileKey`); the
  `bound` step names and the fetch gates follow it, and `downloads` reads `fetched` alone.
* **The merge `declare` collected at one register per file row.** The compiled step collects at each file's DECIDED
  register (the parser's `regs`), deduplicated in order.
* **`remapHashes` reads each slot's mod type off `TABLE.components`**, not a list-local `MOD_TYPE_OF`, and the fixer
  writes `TABLE.components[0]` where it had a `FIRST` alias.
* **The split template** (all eight split lists regenerated):
  * `normalLayout` takes the FIRST role a resource is placed with, files then recolours (the compiled `emplace`); the list
    let a recolour overwrite a file's role.
  * The secondary bone map reads the reverse vertex-group row first and adds stand-ins only where it has no entry, and a
    missing reverse row is skipped (the compiled `has_value` guard).
  * The texcoord line edit and Neuvillette's see-through stride follow the compiled guards (the identity in place of a
    missing `splitTexcoordLine`; a stride that does not parse is 0).
  * A pair with no texture edit has no texture-edit comment (a new generator flag, `textureEdits`).
* **The classic `declareDownloads` collected over `FILES`** (every game file of the source), where the compiled step
  collects over the parser's DECIDED `files`.
* Housekeeping:
  * the merge headers say what is true now: every merge list runs the same steps, gated, plus its pair's own;
  * `yelanTable.py` names its component mod types through `ModTypeId` and drops `faceReg = "ps-t1"`, the `Table` default;
  * `yaoyaoBambooList.py` writes the face key as `faceDiffuseHashKey()`;
  * three split headers corrected (Charlotte's "split", Yaoyao's "object of hers", Bennett's `Band(0, 177, ...)`).

What was NOT taken, and why:

* **Yaoyao's face comment**: it is right (`IniParseData/Yaoyao`, line 49).
* **Lumine's and Aether's "plain layout" headers**: they describe the SOURCE's own layout, which the list hands to
  `readRows`.
* **The parser's per-object steps against the compiled single step** (give-away / adopt / fill / notUnneeded, the
  recolour interleave, `declareDownloads` as several steps): a list step is one edit; epoch 1's `regs` / `modBindings`
  split is the same choice.
* **The classic template ignoring table fields no current row sets** (`srcObj`, `toReg`, `check`, `compress`,
  `RegRef.check`, `keepIfNoneMatch`, `removeFixCallPaths`, the TexFx `fixCalls` form, `coverRegs`, `bindRecolours`,
  `sideMeshes`): epoch 2's rule, a list shows what its pair does.
* **`TARGETS` from `GIMIClassicFixer.targetsOf`**: the same targets in the same order, as bare names where the list needs
  `(component, object)` keys; the list reads them off its remap.
* **The Ayaka header's spelling**: `AyakaSpringbloom` is the `ModTypeId`'s.
* **Literal parser variable names** (`"fetched"`, ...) where `GIMIClassicParser.FetchedVar` and its siblings exist: each
  equals its string, so this is style; worth doing in one pass over all 24 lists, not piecemeal.
* **Charlotte's and Citlali's hand-built shift `Roles`** and the Aether / Yaoyao mirror expressions: inert on their pairs.

**API proposals from it (not built; for the maintainer):**

* bind `GIMIClassicFixer.without`, so a table test can drop a step by name as the C++ `withList` does;
* hold `GIMIClassicFixer.TexAdd.creator` shared (epoch 2);
* a function for a see-through shader's name: Neuvillette's split re-derives the compiled `seeThroughShader` with a regex;
* `targetNormalMap` as a parser decision, rather than read off the fix table by both lists.

## BUILT (2026-12-07): review epoch 4 -- list fixes only, no API

Scoped to what epoch 3 changed, with the "NOT taken" lists above handed to the two read-only reviewers (the merge lists;
the split template, the classic `declareDownloads` and `yelanTable.py`). Each finding was checked in the C++ first. What
was fixed:

* **Epoch 3 left HALF-BRANCHES in the merge lists.** It made four steps read `targetNormalMap` (`TexFxLayout.switches`,
  the `addsFix` library, the `byName` normal-map removal, `otherLayout`). A normal-map target's other steps (the
  `plainFree` shift, `keepsOwnFixAt` / `addsFixAt`) are in only the three lists whose pairs have one. So a plain list
  read as if it handled both targets, and with the table flipped would have written half of the other target's fix.
  The rule that separates the two kinds of step:
  * what the MOD or the RUN decides (the TexFx guards, the face kept where the face hashes match) is a step in every
    list, gated as the compiled list gates it -- epoch 3 stands for these;
  * what the PAIR's tables settle once (whether the target reads a normal map, whether a face is carried) the list writes
    as its pair's value, and it refuses a table that says otherwise: `assert TARGET_NORMAL` (Charlotte, Citlali,
    Neuvillette) or `assert not TARGET_NORMAL` (the other five), each naming the steps the list does not carry.
  
  `otherLayout`, `readByTarget` and `TARGET_ROLES` keep reading `TARGET_NORMAL`: each is one expression right for
  either target, the same in all eight and in the compiled list (wording corrected in epoch 5).
* **Lumine and Aether kept the face in `split` and then always dropped it.** Their fix tables (written in the lists)
  carry no face (`faceReg = ""`), so `faceStays` was always true, and the compiled face edits (`remapHashes` / `renames`
  on the face, `faceNoFix`, `faceSwap`) are not in those lists. The face goes in `split` again (`(0, *FACE): []`), and
  `faceMoves` / `faceStays` / `dropFace` are gone from these two lists.
* **The classic `declareDownloads` had a gate the compiled step does not** (`downloads`, from `fetched`). The compiled
  step collects every decided file where a section binds its game reference, so with downloads off nothing is
  collected. The decision and the gate are gone. It also took the LAST file of a shared name and the LAST register of an
  object; the compiled one takes the FIRST of each (`sharing.front()`, `srcRegs.emplace`), and so does the list now.
* **The split template's step-4 comment** promised light map bands AND diffuse edits to every pair with either.
  Bennett and Citlali have bands only, Lumine diffuse edits only. The comment now has three forms, one per case.
* **The merge headers named `TABLE.targetNormalMap`**, a field of the parse table (`SOURCE_TABLE`). They are rewritten
  for the rule above.

What was NOT taken, and why:

* **The guards' lookups through the target's tables** (`TARGET_TYPE.hashes` / `indices`), where the C++ asks the run's
  (source) mod type. Each `ModType` holds the full default tables, so the answers agree, and the target's own tables say
  what is meant.
* **The split secondary map skipping groups the forward remap already maps.** The split never reads the secondary map
  for those (`VGComponentSplit::membership`), so the result is the same.
* **Ties in a reverse vertex-group row** (two target bones on one source group). Both sides take the first in an
  `unordered_map`'s order; neither sorts, so there is nothing to mirror.
* **Neuvillette's stride on an overflowing or non-ASCII number** (`stoi` throws where Python's `int` does not). No
  `.ini` writes one.
* **The classic `declareDownloads` skipping files the parser bound itself** (`File::bindings`, filled only on the
  skin parser's path): inert for the classic parser.

## BUILT (2026-12-07): review epoch 5 -- list fixes only, no API

Scoped to what epoch 4 changed (the merge lists' assertions and headers, Lumine's and Aether's face, the classic
`declareDownloads`, the split step-4 comment), each read against the C++. What was found:

* **The split lists' `declareDownloads` kept the LAST register of an object** where the compiled step (the same
  `GIMIClassicFixer` step the classic lists mirror) keeps the first (`srcRegs.emplace`). Epoch 4 fixed this in the
  classic lists only. The split template now reads `files` in reverse for `srcRegs`, and its comment says first-wins;
  all eight split lists are regenerated (five lines each, nothing else moved).
* The epoch-4 note said only `otherLayout` keeps reading `TARGET_NORMAL`; `readByTarget` and `TARGET_ROLES` do too, and
  rightly (corrected above).

Checked and found right: every merge list's assertion matches its pair, and the plain lists' `byName` removal and
`switches(False)` / `NNFix` and the normal-map lists' `switches(True)` / `ORFix` are the compiled values for their
target; Lumine and Aether have no face step left and drop the face in `split`; the classic `declareDownloads` matches
the compiled grouping, order, download and register choice; the split step-4 comment's three forms each render where
their flags say.

What was NOT taken, and why:

* **The classic and split lists group files by NAME, the compiled step by REFERENCE** (`getRemapDLResourceName(
  capitalize(source) + capitalize(name))`). They differ only for two names equal after capitalising their first
  letter, which no parser table holds.
* **The merge lists' download step collects EVERY register of an object** (a list), not the first: it mirrors the
  compiled merge's own step, which takes the first as `srcRegs` and the others as `extraSrcRegs`. The one difference:
  the compiled step can list an extra register twice where the list's `dict.fromkeys` keeps one, and collecting a
  register twice collects the same file.

## REVIEWED (2026-12-07): review epoch 6 -- CLEAN

Scoped to what epoch 5 changed: the split lists' `declareDownloads` (first-wins `srcRegs`). Its text is identical in
all eight split lists, and it matches the compiled step (`GIMIClassicFixer.cpp` `declareDownloads`) on grouping, order,
the download (the first file of a name), the register (an object's first) and the predicate. Every other dictionary a
list builds for `srcRegs` was searched for the same last-wins slip: the classic lists read `files` reversed, the merge
lists keep every register as the compiled merge does, and the split `texEdits` key each slot once. Nothing found, so
nothing changed and nothing was retested. The review epochs end here, at epoch 6 of the budget of 10 (estimated: 5).

## BUILT (2026-12-07; proposed and approved the same day): Raiden -> RaidenBoss in the approved shape -- no API change

After the review epochs, the maintainer chose to finish GI with Raiden (every other GI fix row already runs on
`GIMIClassicParser` / `GIMIClassicFixer`) plus a sweep. Raiden is the last hand-written GI fix: `RaidenFixer.cpp` (437
lines, a `MigotoFixer` with two hand-built group edits and an `applyGraphGroupEdits` override) and `RaidenParser.cpp`
(148 lines, a `MigotoParser` owning its classifier).

**Measured, not argued: Raiden is NOT a classic table row.** A scratch prototype handed
a `GIMIClassicParser.Table` / `GIMIClassicFixer.Table` row (`oneToOne(head, body, dress)`, `hiddenObjs` with the face)
to the convenience classes and A/B'd it against the compiled fix on Raiden's five folders: all differ. The classic list
is built for a remap onto ANOTHER model -- it invents a section and downloads a game file for every object the mod lacks,
and moves every hash to the target's, which for RaidenBoss (a `blend_vb` row only) writes `hash = HashNotFound` on every
drawn object. Raiden is a fix IN PLACE: the boss draws her own model, so only the blend and the face change. Making the
table say so would take new switches in it (keep the source's hashes, invent nothing) -- the hidden-config shape the
maintainer rejected.

**So Raiden is the approved shape written out:** `Tools/Misc/Prototypes/raidenList.py`, a `GIMIParser` with a classifier (her `ib` windows -> head / body / dress, `blend_vb` -> blend,
`tex_face_diffuse` -> face) and an empty list, and a `GIMIFixer` whose ONE list is seven named steps, all existing
edits: `blendRemap` (`ResRegCollect` + `VGRemapBlendReplace` on the parts naming her Blend.buf), `renames`,
`removeFixCalls`, `fixCalls` (NNFix before each draw, `RegDelimitedAdd`'s default mode), `remapHashes` (the blend's
only), `faceSwap` (`ps-t0` <-> `ps-t1` on every face part), with `hiddenModObjs` the drawn objects and the face.
A/B'd against today's compiled fix, downloads Normal: Ei2 (an Acheron port, merged with four `DISABLED` variants) 5 of 5
`.ini`, Ei3 (a multi-toggle mod) 1, the Integration Tester's Raiden fixtures 4 + 1 and its mixed `Ei` folder 4 -- all
five folders IDENTICAL. There is no identity mod and no synthetic Raiden in the GI corpus; Raiden registers no downloads,
so the download mode cannot matter.

**What the A/B found in the compiled fix: its object windows never applied.** `RaidenFixer` gives each drawn object one
`GraphGroupEdit` of [rename (graph edit), remove fix calls (register edit), add NNFix (graph edit)] with key filters
[none, window, window]. `GraphGroupEdit` restarts `keyFilters` at index 0 for each run of same-kind edits (the note in
`GraphGroupEdit.tpp`, a pure-Python behaviour kept on purpose), so both the removal and the addition took filter 0 --
none -- and ran over each object's whole sections. Written with the windows, the list wrote NO NNFix on Ei3 (46 in the
compiled fix); written without them, it is identical. The list writes what the compiled fix DOES; the dead windows go.
No other C++ site is affected: every other `keyFilters` entry is one filter for one edit.

**The proposal:**

1. `raidenList.py` into `Tools/Misc/Prototypes` as Raiden's acceptance list.
2. `RaidenParser.cpp` / `RaidenFixer.cpp` rewritten to the same list in C++ (a `GIMIParser` with the classifier; a
   `GIMIFixer` with the seven named steps and `hiddenModObjs`), the `applyGraphGroupEdits` override and the dead windows
   gone. Output unchanged: A/B'd against a copy of today's package on the five folders, and the list against the rebuild.
3. The check the maintainer asked for: the GI sweep (`regressBuilds.py`, synthetic 843 + real 132, downloads on) of the
   rebuilt package, every difference read and explained, and the Unit Tester. Which build it is compared against is
   the maintainer's call: a mid-refactor package already on disk (`C:\agib1127\pkgA`, 2026-11-27) costs only the sweep
   and shows what moved since then; a build from BEFORE the refactor (`master`, built in a worktree) shows the whole
   refactor's effect, at the cost of a cold build and many expected differences to read.

**Built as proposed (2026-12-07).** `RaidenParser.cpp` is a `GIMIParser` with the classifier above and no command edits
(148 -> 81 lines); `RaidenFixer.cpp` a `GIMIFixer` whose list is the six named steps of `raidenList.py` (`blendRemap`,
`renames`, `removeFixCalls`, `fixCalls`, `remapHashes`, `faceSwap`), with `hiddenModObjs` (437 -> 191 lines). The
`MigotoFixer` subclass, its `applyGraphGroupEdits` override and the dead windows are gone; `raiden6_1`'s docs in
`IniFixBuilderData.h` / `IniParseBuilderData.h` describe the list, and `core/xml` is spliced for the eight compounds.

**Checked:**

* `raidenList.py` against the compiled fix before the rebuild and against the rebuild, downloads Normal: Ei2 5, Ei3 1,
  EiMixed 4, RaidenShogunFixture 4, RaidenSelect 1 `.ini` -- IDENTICAL both times.
* The GI sweep against the mid-refactor package `C:\agib1127\pkgA` (2026-11-27), downloads normal: synthetic 843 --
  672 SAME, 171 DIFF; real 117 (one folder per GI character on this machine, plus every Raiden mod: Ei, Ei2, Ei3 and the
  three EiBlossomPrincess folders; the 132-folder list of earlier sweeps no longer exists) -- 77 SAME, 40 DIFF. Every
  Raiden folder and every classic character is SAME. Every DIFF is one of the 16 multi-component characters, each the
  deliberate change of a round since that package, each measured in its own round: the eight forward splits moved onto
  `GIMIClassicFixer::Table::splitInto` (15 synthetic folders each), LumineHeaven / AetherHeaven's hair split writing
  every triangle in place (15 each; the ib files grow, e.g. 78048 -> 125628 bytes), CitlaliWhisperofStars' outline gate
  (14), the plain slot's normal map on a normal-map target (CharlotteHurlockPlain, NeuvilletteMelusentPlain), and five
  `SplitLinked` folders where only a resource's NAME moved (`...RemapIBRemapRef0_0_10_0` -> `...RemapIB0_0_10_0`), used
  consistently in both files and naming the same `.ib`. The real DIFFs are the same 16 characters' mods.
* The Unit Tester: 3293 tests, OK.

## BUILT (2026-12-12; amendments built 2026-12-13, committed 41611007): a merged master whose branch has no copy of a component -- `RegFillMissingMode::FillMissingElse`

**The regression (in-game epoch, NeuvilletteMelusent -> Neuvillette).** `NeuvilletteMelusentSynthMerged` is a merged
master whose variant 1 (`$swapvar == 1`) ships no Coat: every Coat command list is `if $swapvar == 0 ... endif`, with no
`else`. Master's merge (`GIMIMergeFixer`) enumerated the `$swapvar` states and merged the GAME's coat download into
state 1 (its body draws `12081` + `26532` from `33879`, merged buffers of 35348 vertices), so the coat is drawn on
Neuvillette in both variants. The list (and the compiled `GIMIClassicFixer`) draws variant 1 without a coat. The parser
does fetch the coat's downloads (`fetched` holds `CoatA@ib`, `Coatposition`, ...), but no line binds them: the fill is
`FillMissing`, which fills only the `IfContentPart`s that already exist, and state 1 has no part in those lists.

**Why no existing edit does it.** `TopdownCover` + `coverOnlyUncovered` + `countMissingElse` (WWMI's use) does notice the
uncovered path, but it puts the default at the TOP of the root, unconditionally. `ResGroupCollect` groups references by
satisfiability, and a reference under no condition co-occurs with every other one, so the default joins every
combination as well as the branch it should replace. Tried on the list: the fix of this one mod wrote **88,720 files**.

**Proposal.** One new mode, `RegFillMissingMode::FillMissingElse`: when a section's `if` chain has no `else` and some path
through it does not set the register (the same test as `countMissingElse`), append an `else` part to that chain holding
the register. The default is then written only on the paths that lacked it, under the condition `ResGroupCollect`
reads off the part, so it groups with state 1 alone. Core enum + `RegFillMissing` + binding + a unit test + Sphinx, and
the skin parser's two download fills (the per-section `ib` and the buffers) gain it beside `FillMissing`, in the C++
table and in the eight skin lists' fetch step.

**Checks it would need:** the eight skin lists A/B'd against the compiled fix; the staged skin corpus against master
by draws (SynthMerged's variant 1 must equal master's, every other mod unchanged); the GI/ZZZ sweep; the Unit Tester;
SynthMerged's variant 1 in game.

**As built (2026-12-12).** `RegFillMissing::addMissingElses(graph, reg)` (static, bound) walks each section's parts with a
stack of open chains and inserts an empty `else` (written as the chain's `endif` is, indentation kept) before the `endif`
of every chain that has none and sets the register in a branch -- in the branch's own lines or in a nested chain that
does; then `FillMissingElse` is `fillMissingGraph` as before. A register a branch only reaches through `run =` does not
count: the callee's own chain gets the `else`. `IniSectionGraph::normalize` was not used: it gives an empty `else` to
EVERY chain, shared sections included. The skin parser's fetch (C++ and the eight lists) is now, per file: the `ib`'s
`TopdownCover` as before, then `FillMissingElse` (the `ib` alone; a buffer with its reference's keys, every part).

**What its first check found (2026-12-12): the rule is too wide, NOT shipped.** Lists = compiled on all 149 skin folders,
and SynthMerged's variant 1 now draws master's coat byte for byte (`fa5c0e384a/24405`). But measured list-with against
list-without on the skin corpus (143 SAME, 5 moved), it gives an `else` where master gives none, two ways:

* **An `else` no state reaches**: BennettAdventure1's chains cover `$swapvar` 0-11 and LumineHeavenSynth's 0-1, every value
  the mod's key cycles through; the `else` is a state the game never enters, yet it adds downloads and draws.
* **An `else` that is another mod's**: Lumine11 / Lumine12 are namespace-merged, each member's sections
  `if $\Lumine\Master\swapvar == 0 ... endif`. Their `else` is "another member is shown", and the game's body, bangs and
  position downloads put there would draw the game model over every other member (12 master-equal draws lost, 14 new).

**Amended proposal.** Fill the `else` only where the MOD draws: an option `onlyWhereDrawn` (a condition, the
disjunction of the conditions every `drawindexed` / `draw` of the `.ini` runs under -- read in the parser with
`GraphCollect` rows and `LogicTools.conditionOf`, written as one `if <IfPredPart::getIfPredStr(...)>` inside the `else`),
and no `else` at all when `else AND onlyWhereDrawn` is unsatisfiable (Z3, as `countMissingElse` already asks). SynthMerged:
the body draws under `$swapvar == 1` -> filled. Bennett1 / LumineHeavenSynth: nothing draws outside 0-11 / 0-1 -> none.
Lumine11: the member draws only under its own `== 0` -> none.

**The amendment as built (2026-12-13, the maintainer: "Build the narrower rule").** `RegFillMissing::addMissingElses(graph,
reg, where)` adds the `else` only when `elsePath AND where` is satisfiable (`elsePath`: the chain's own path in the
section AND none of its branch conditions; a chain it cannot decide, such as a graph with no Z3 context, still gets
one), and `RegFillMissing::elseWhereVariable` names the run variable holding `where`. The skin parser and the eight
lists file `modDraws` (the OR of every slot's `drawnWhere`) and pass it. `GraphEditVariables` carries a `Z3Predicate`
to and from Python. Measured: lists = compiled on all 149 skin folders; list-with against list-without, 147 SAME and 2
moved. SynthMerged's variant 1 draws the coat download under `if $swapvar == 1` (the mod's body plus the 26532-index
coat, master's geometry; the blend pass's single `draw = 35348,0` is now right for variant 1 and a harmless overdraw
for variant 0, where master writes one count per branch). Lumine11 / Lumine12 / LumineHeavenSynth: SAME. **Still
wrong: BennettAdventure1**, whose body draws OUTSIDE the `$swapvar` chain, so `modDraws` is true in every state,
`$swapvar == 12` included, and three unreachable `else`s come back (8 extra resource sections and their downloads; no
reachable state draws differently).

## BUILT (2026-12-13; designed with the maintainer): the values a variable can take -- `IniFile::variableBounds`

**The gap.** Z3 treats `$swapvar` as any integer, so "none of 0-11" is satisfiable, while the game can only ever set
the values the `.ini` writes. Nothing in the API knows that: `LogicTools` reasons over conditions, `GraphCollect` files
the lines, and no function turns the lines that ASSIGN a variable into a constraint on it.

**Which layer.** A fact about the FILE, like its `Z3Context` -- no graph edit (it edits nothing), no buffer or texture
capability, no game data. The maintainer: the constraint is "saved at the IniFile, kind of like the z3 context we
have". It is a GETTER a check opts into, not a background assumption of the context, so no other edit's output can
move (the maintainer's choice).

**Proposal.** `std::optional<Z3Predicate> IniFile::variableBounds()`, bound, computed lazily from the file's own lines on
the first ask and dropped by `clear()` with the `Z3Context` it is built in (`getZ3Ctx()`, which every graph and
`IfTemplate` of the file shares, so the bound combines with their conditions). It reads every `$<name> = ...` line of
the file -- `[Constants]`, each `[Key...]`, the overrides and command lists -- and collects, per variable, every value
written to it:

* `[Constants]`' `global [persist] $name = v` (an undeclared initial value is `0`, 3DMigoto's default);
* a `[Key...]` section's cycle list `$name = a, b, c` -> `a`, `b`, `c`;
* any other assignment of a literal number.

A variable with ANY assignment that is not a literal (`$x = $x + 1`, `$x = $y`, a `ref`), or that the file reads from
another namespace (`$\Lumine\Master\swapvar`, set by a file this one does not see), gets no constraint -- so the result
only ever REMOVES states the file can show it never enters, and a file it cannot read keeps today's behaviour (the
`else` is added). The values are taken from every branch, conditions ignored: a superset of the reachable ones is
still sound.

**The fewest comparisons (the maintainer).** A variable's values become the existing `Ranges<long long>` (sorted,
merged runs; `tools/Ranges.h`), and each run is written as the cheapest comparison: a range costs two comparisons and
an equality one per value, so a run of three or more values is `$name >= a && $name <= b`, and a run of one or two
values is its equalities (`$name == a`, `$name == a || $name == a + 1`: two comparisons either way, and the equalities
read plainer); the runs are ORed. The function is `Z3Predicate::valuesOf(ctx, variable, ranges)`, bound. One extra term:
a `.ini` variable is a Z3 REAL (`real_const`, named as the file spells it), so a predicate with a range also says the
variable is a whole number (`z3::is_int`, printed `(= (to_real (to_int $x)) $x)`) -- without it `0.5` passes a
`0 <= $x <= 11` bound and the `else` of a full chain stays reachable. Equalities need no such term. Note that
`Ranges` keeps each run as `[start, end)`: the first build read `end` as the last value, so `{0, 1}` let `2` through,
and four of the five new unit tests caught it. `$swapvar = 0,1,2,3` is one range, `0 <= $swapvar <= 3`; `$swapvar = 0,1,2,5,6,7` is
two, `(0 <= $swapvar <= 2) || (5 <= $swapvar <= 7)`; `$swapvar = 0,2,4,6,8` has no run longer than one value, so it is
equalities only, `$swapvar == 0 || $swapvar == 2 || ... || $swapvar == 8`. A variable whose
values are not all integers gets no constraint (`Ranges` is integral). The result is the AND over the constrained
variables, or none when no variable is constrained.

**Where it is used.** The skin parser's `modDraws` becomes `(drawnWhere OR ...) AND iniFile.variableBounds()`, in C++
and in the eight lists (one `GraphVarApply` reading `EditScope.ini()`), so `FillMissingElse` and the `RegFillMissing`
edit stay as built. Nothing else reads it.

**What it would do.** BennettAdventure1: `$swapvar` is written only by its key (`0, ..., 11`) and `[Constants]` (`0`),
so `else AND variableBounds` is unsatisfiable and no `else` is added -- back to SAME. LumineHeavenSynth: already SAME, and
stays so for the same reason when it no longer depends on where it draws. SynthMerged: `$swapvar` takes `0, 1`;
`$swapvar == 1` stays reachable, so its coat is unchanged.

**Checks it would need** (one batch, after it is built): unit tests for `variableBounds` (a key cycle as one
range, a gapped cycle as two, a single value as `==`, `0,2,4,6,8` as five equalities and
no range, a two-value run as two equalities, a `[Constants]` initial, a literal assignment in a command list,
a non-literal or non-integer assignment -> unconstrained, a namespaced reference -> unconstrained, two variables ANDed,
none -> no bound, recomputed after `clear()`); the eight lists against the compiled fix; list-with against list-without on the
skin corpus (only Bennett1 should move, back to the pre-`FillMissingElse` output); the GI/ZZZ sweep; the Unit Tester;
`core.pyi` and Sphinx.

**As built and measured (2026-12-13).** Every value a variable is written, from every spelling of it in the file (a
regex over keys, values and conditions; 3DMigoto's variable names are case-insensitive), is ANDed per spelling;
namespaced variables are skipped. Cached on the `IniFile`, reset by `clearParse()` (which `clear()` runs before it
replaces the `Z3Context`). Checks: the Unit Tester 3310 tests OK (five new in `test_PythonParity.py`); the eight lists
against the compiled fix 149 of 149 identical, downloads Normal; list-with against list-without-`FillMissingElse` on the
skin corpus: 148 identical, and the one change is NeuvilletteMelusentSynthMerged's variant-1 coat -- the fix this was
for, byte-identical to the narrower rule's output. BennettAdventure1, LumineHeavenSynth, Lumine11 and Lumine12 are
back to the pre-`FillMissingElse` output. Not run: the GI/ZZZ compiled sweep -- no build from before `FillMissingElse`
was kept, and nothing outside the skin parser's fetch calls the new functions, so the skin corpus is where any change
can land.

**In game (2026-12-13), it is only half a fix.** On Neuvillette, SynthMerged's variant 1 has its coat again, but bright
yellow, where the skin card draws it pale blue and white. Variant 0 matches. See the next section.

## BUILT (2026-12-13): an `else` that adds a draw must bind its textures -- `notSelfBound` over the states the fix draws in

**What happens.** In variant 1 the mod draws no coat, so the `else` adds the skin's downloaded coat to the body's copy
`.ini` (`mergedRemapFix1.ini`): `ib = <the downloaded coat>`, then `run = ORFix`. Nothing in that file binds a texture --
neither its `TextureOverride` nor the `else`. So the coat is drawn with whatever `merged.ini`'s body draw left bound, which
that draw's `ORFix` has already re-slotted, and `ORFix` runs over it a second time. `ORFix` is an involution (Creating
Remaps' "The fix libraries are involutions"), so the second call undoes the first and the coat reads the raw register
order: yellow. Master binds `ps-t0`-`ps-t2` again before its second call, which is why it has no such fault. The mod with
no coat at all (`NeuvilletteMelusentMissing`) is right too: its copy `.ini` binds the downloaded textures (`*RemapDL`) at
the top of the section that draws the download.

**Which rule misses it.** The parser's `notSelfBound` drops a slot's texture rows when the slot "binds the role itself
before each of its draws, in every state it draws in" -- `graph.uncoveredWhere(drawUse, <binds the role>)` is
unsatisfiable. That is judged over the states the MOD draws the slot in. The mod binds the coat's textures in variant 0,
the only state it draws the coat in, so the rows are dropped and nothing binds the downloaded textures. The `else`
`fetch` then adds a draw in variant 1, a state that check never saw.

**Which layer.** A parser decision (one rule of `notSelfBound`, in `GIMIClassicParser` and the eight lists). No new edit,
API or game data: every input already exists and is bound -- `modDraws`, `downloadsOn`, `IniSectionGraph::usedWhere`.

**Proposal.** Judge `notSelfBound` over the states the slot draws in AFTER the fix. Those are the states the mod draws it
in, plus the states the `else` adds its game `ib` in: where the mod draws anything (`modDraws`) and the slot's sections
bind no `ib` of the mod's --

    added = downloadsOn && modDraws && !graph.usedWhere(<an ib = line: LineUse::AtEnd>)

A texture row is kept when `uncoveredWhere(drawUse, <binds the role>)` is satisfiable (today's rule) OR `added` is. The
added draw binds no texture of its own, so any role of the slot is unbound there and needs the game file. From there the
existing steps do the rest: `fetched` (the mod's bindings do not always hold) and `bound <row>` put the downloaded texture
at the top of each of the slot's sections, with the mod's own lines after it under their `if`s. In the copy `.ini` that is
the `TextureOverride`'s top, which starts a new binding generation before the `else`'s `ORFix`.

**What it would do.** Only where the `else` fires, which the skin corpus measured: NeuvilletteMelusentSynthMerged alone. Its
copy `.ini` gains the three coat `*RemapDL` bindings at the top of the body section, and the coat is drawn with the skin's
game textures (right: the downloaded coat carries the game's UVs). Variant 0 keeps the mod's own textures, which come later
under `if $swapvar == 0`. Every other folder stays byte-identical. Downloads off: no `else`, no change.

**Checks it would need** (one batch): the Unit Tester; the eight lists against the compiled fix (149 folders, downloads
Normal); list-with against list-without on the skin corpus (only SynthMerged moves, and its new lines are the three
bindings); a pre-flight read of SynthMerged's fixed `.ini` in execution order, checking that each `ORFix` follows a fresh
binding; then SynthMerged in game, both variants, both cards.

**Built and checked, as predicted.** `notSelfBound` in `GIMIClassicParser.cpp` and the eight lists. Unit Tester OK; the
eight lists equal the compiled fix on all 149 folders; against the previous build, 148 skin-corpus folders are unchanged
and SynthMerged's `mergedRemapFix1.ini` gains only `ps-t0`-`ps-t2 = ...Body*RemapDL` at the top of the body section, plus
their three resource sections. Read in execution order, both variants' `ORFix` now follow a fresh binding (variant 0
rebinds the mod's own `.0` textures inside its `if`). In game (shop preview, both cards, both variants) variant 1's coat
renders in the skin's own white and blue where it was yellow, and variant 0 is unchanged; the reload logged the same 60
warnings as before (58 duplicate overrides, 2 `VertexLimitRaise`).

## BUILT (2026-12-14, proposed the same day): the two "still open (smaller)" items -- one list-only change, one small API option

Both items are about the per-group loops (`for group in GROUPS`) the lists write where a merge makes copy `.ini`s. Before
proposing anything, each was tried on the lists with what the API ALREADY has, A/B'd against the compiled fix (downloads
Normal; variants built from `keqingList.py` / `yelanList.py` in the scratchpad, not committed).

### 1. The shared objects in every copy: the API already has it -- a list change, no API

`GraphGroupRemap` already takes a fifth value on a target, `True`: "a copy in EVERY group there is, once every other target
has made the groups it makes" (added for WWMI; `changliList.py` and `editList.py` use it). The GI lists instead spell the
groups out:

    **{(0, *obj): [(group, *obj, lambda name: name) for group in GROUPS] for obj in SHARED}        # keqingList.py
    (0, BODY, POSITION_OBJ): [(group, "", POSITION_OBJ, lambda name: name) for group in sorted({g for g, _ in DRAWN_AT})]   # yelanList.py

and with the flag:

    **{(0, *obj): [(0, *obj, lambda name: name, True)] for obj in SHARED}
    (0, BODY, POSITION_OBJ): [(0, "", POSITION_OBJ, lambda name: name, True)]

**Measured.** Keqing: 22 of 22 folders identical to the compiled fix. Yelan: the same sections in every file, but the
skin's position watcher (`[TextureOverride...BodyPositionYelanRemapFix]`) moves later in each file (the flagged copy is
made after the other targets), so all 20 folders differ -- 40 `.ini` files, every one by ORDER only (sorted lines identical).

**Proposal.** Use the flag in the nine lists that spell the groups out (keqingList and the eight skin lists), and in the
compiled `GIMIClassicFixer`'s matching `split` step, so lists and compiled stay equal. Output change: section order only, in
the skin directions' fixed files. Saves one comprehension a list. The other half of the old note, "deriving the index
windows from the map", is NOT proposed: `firstIndex`'s per-group dicts are per-group DATA (each copy holds different
claims), one visible line off `CLAIMS`, and moving them into `GraphGroupRemap` would hide a `RegNewVals` inside a remap.

### 2. `ResRegCollect` once over every copy: needs one option

`ResRegCollect.everyGroup` exists, but it was built for WWMI's texture edits, which want each edited texture "built and
named once for the mod's file and its copies together" (`WWMIFixer::addTexEditCollects`): it collects in every group and
builds each resource ONCE, into the configured group's resource graph. The GI lists need the other thing -- each copy
declares the resources its own sections name, because 3DMigoto namespaces resources per file -- so they loop:

    *[named("blendRemap", FRB.ResRegCollect(srcRegs = {(group, *BLEND): K.Vb1}, resEdits = {
          K.Blend: FRB.VGRemapBlendReplace((group, "", "blendRemapBlend"), ...)}, ...)) for group in GROUPS]

**Measured** (Keqing, both loops -- blend and texture edits -- replaced by one `everyGroup = True` collect each): 4 of 22
folders differ, every merge with a texture edit (`KeqingSplit`, `SplitKept`, `SplitLinked`, `TexFx`). Every file then
declares EVERY copy's edited textures -- `Keqing.ini` also declares the head's `...RemapTex`, which only
`KeqingRemapFix1.ini` binds -- and 3DMigoto loads a declared texture whether or not anything binds it. Same files written.

**Proposal.** One opt-in setting, `ResRegCollect.resourcesPerGroup` (constructor argument, default `False`, bound): with
`everyGroup`, the collected sections are split by the group of the section that named them, and each part is built into
its own group -- the resource's target (`resModObj` of each `resEdits` entry) keeps its distance from the configured group,
the rule `remaps` already follows under `everyGroup`. Without `everyGroup` it does nothing. WWMI keeps the default, so no
WuWa output moves (this machine has one WuWa mod, so a change to `everyGroup` itself could not be swept here).

**What it would do.** The GI lists' per-group collects become one each: `blendRemap` (keqing, keqingOpulent, amber, mona,
ayaka), `texEdit` (keqing, keqingOpulent, ayaka) and ayaka's `texAdd`. Expected output: identical, since each part is what
one iteration of the loop collects today (to be measured; the resource ORDER inside a file is the one thing that could
move). The compiled fixer's equivalents would use it too. Core (`ResRegCollect.h/.tpp`), binding, `core.pyi` / `core/xml`,
one unit test (two groups, a resource named only in group 1 is declared only there), Sphinx.

**Checks it would need** (one batch): the Unit Tester; the classic lists and the skin lists against the compiled fix
(downloads Normal); the GI synthetic sweep against the build before (only order may move, and only in merge folders);
no WWMI sweep needed, since nothing WWMI sets the new option.

### What landed

* **The flag**: the nine lists use it, and so does the compiled `GIMIClassicFixer` -- the classic split's shared objects
  and the skin merge's position watcher are one `RemapTarget` with `everyGroup = true` each.
* **`ResRegCollect::resourcesPerGroup`** (core, binding, `core.pyi`): with `everyGroup`, the edit runs once per group on the
  settings `everyGroup` copies into that group alone, each resource edit's `resModObj` shifted by the group's distance from
  the configured one (the lowest group `srcRegs` / `extraSrcRegs` / `srcRegMatches` name), then the settings and targets put
  back. Four tests in `test_ResRegCollect.py` (each group declares what it binds; a source only in group 1 builds there;
  without `everyGroup` nothing changes; the targets are left as configured) -- the first two FAIL with the option forced off.
* The lists' `blendRemap` (keqing, keqingOpulent, amber, mona, ayaka), `texEdit` (keqing, keqingOpulent, ayaka) and ayaka's
  `texAdd` are one collect each. The compiled `blendRemap` is one collect too; the compiled `texEdit` stays an `EachGroup`
  (its per-group step gates on the edit's `srcObj`).
* **Checked** (one batch, downloads Normal): the Unit Tester OK; every list identical to the compiled fix on 243 folders
  (the eight skins, Keqing, KeqingOpulent, Amber, Mona, Ayaka); and each list at HEAD against the list now, on the new
  build: 104 folders byte-identical (every classic one -- so `resourcesPerGroup` writes exactly what the per-group loop
  did, resource order included) and 139 differing by line ORDER only (every skin folder: the position watcher moves later).
  No folder differs in content. Not run: the GI synthetic sweep against the build before (no pre-change `.pyd` was kept;
  compiled == lists on the new build plus lists-before == lists-now covers the compiled change). `core/xml` is not refreshed.

## Measurement

Each list is A/B'd byte for byte against the compiled fix with `Tools/Misc/Diagnostics/listAB.py --processes`, downloads
Normal, Disabled and Always.

**After review epoch 1 (2026-12-06):**

* The eight split lists, all three modes: identical in every run (Yelan 18, Bennett 26, Charlotte 23, Citlali 22,
  Neuvillette 24, Lumine 30, Aether 15, Yaoyao 46 folders, plus the identity mods). Lumine's "fixed nothing: 5" is extra
  `.ini` files in folders that were otherwise fixed, the same on both sides.
* The five merge lists the epoch changed, all three modes: 15 of 15 runs identical.
* A synthetic corpus that also holds a real `<Name>Identity` folder makes `listAB` fail on the duplicate name; the real
  identity mods are a corpus file of their own.

**After review epoch 2 (2026-12-06), one retest sized to what the epoch could change:**

* The five classic lists (the `blend_vb` window) and Lumine's merge (the per-run unlanded guards), downloads Normal only
  (neither change depends on downloads): Keqing 22, KeqingOpulent 15 + 1, Amber 15 + 1, Mona 15, Ayaka 15 + 10,
  Lumine 31 -- all identical. Ayaka first failed every `.ini` on the `TexAdd` read-back above; identical after the move.
* The other epoch-2 changes cannot change output and were checked directly: `TABLE.faceReg == faceDiffuseReg()`, the
  table's and the parser's component vertex counts equal, `ibHashKey()` / `faceDiffuseHashKey()` equal the literals, and
  all 24 lists import.
* The GI synthetic sweep (`regressBuilds.py`, 843 folders, downloads on), the build before epoch 1's API additions
  against the current one: SAME 843.
* The Unit Tester: 3293 tests, OK.

**After review epoch 3 (2026-12-07), one retest sized to what the epoch could change:** every list it touched, downloads
Normal only (the `declare` / `fetched` changes act only with downloads on; the rest do not depend on downloads). No C++
changed, so no sweep and no Unit Tester.

* The eight merge lists and `yelanTable.py`: Yelan 20 (and the table 20), Bennett 16, Charlotte 18, Citlali 19,
  Lumine 31, Aether 15, Yaoyao 16, Neuvillette 20 -- all identical.
* The eight split lists: Yelan 18, Bennett 26, Charlotte 23, Citlali 22, Lumine 30, Aether 15, Yaoyao 46, Neuvillette 24,
  plus each identity mod (Aether has none) -- all identical.
* The five classic lists: Keqing 22, KeqingOpulent 15 + 1, Amber 15 + 1, Mona 15, Ayaka 15 + 10 -- all identical.
* The skips are the mods' own and the same on both sides: Lumine `.ini` files naming a `ResourceColumbinaPosition` they
  do not declare, and a `DISABLED` Neuvillette4 variant whose `.ib` is not in the folder.

**After review epoch 4 (2026-12-07), one retest sized to what the epoch could change:** no C++ changed, so no sweep and
no Unit Tester.

* The five classic lists (`declareDownloads` lost its gate and takes the first file and register), downloads Normal AND
  Disabled, since the gate was a downloads question: Keqing 22, KeqingOpulent 15 + 1, Amber 15 + 1, Mona 15,
  Ayaka 15 + 10 -- all identical in both modes. Ayaka's reverse corpus has one "fixed nothing" (`Ayaka7`, a folder with
  no `.ini`), the same on both sides.
* Lumine's and Aether's merges (the face dropped in `split`, the never-firing face steps gone), downloads Normal:
  Lumine 31, Aether 15 -- identical; Lumine's ten skips are its own `ResourceColumbinaPosition`, as before.
* The other epoch-4 changes are comments and assertions: all 24 lists import, so every list's assertion on
  `SOURCE_TABLE.targetNormalMap` holds for its pair.

**After review epoch 5 (2026-12-07): no A/B, a probe instead.** The one change (the split lists' first-wins register)
moves output only where an object holds two files of one name at different registers. A probe wrapped each split
list's `makeFixer`, fixed temporary copies of every split corpus (synthetic, real and identity, downloads Normal) and
counted such objects in the parser's `files`: Yelan 18 folders, Bennett 27, Charlotte 24, Citlali 23, Lumine 31,
Aether 15, Yaoyao 47, Neuvillette 25 -- 373 parses, 0 such objects. So the epoch cannot change output on any corpus,
and all eight regenerated lists import and run. No C++ changed: no sweep, no Unit Tester.
