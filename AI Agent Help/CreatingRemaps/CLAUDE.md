# Creating Remaps

How to add or fix the remap for one character: the `IniParser` that finds the mod's parts, the
`IniFixer` that rewrites them, and the loop that proves the result actually works in game.

Read [Architecture](../Architecture/CLAUDE.md) first if you have never touched
`model/strategies/` — this file assumes the strategy-context seam and the
`GIMIParser`/`GIMIFixer` split, and does not re-explain them.

<br>

## A CLASSIC GI FIXER IS ONE LIST OVER A TABLE: `GIMIClassicFixer` (2026-11-17)

`makeGIMICharFixer` and `GIMICharFixerConfig` went on 2026-11-15, and `GIMISteps`' step functions on 2026-11-17 (the
maintainer: step functions hide rules; "just make it into plain edits"). Every classic-shape GI row (116 row functions
in `core/src/data/IniFixData/<Name>/<Name>Fixer.cpp`) is now its TABLE, and `GIMIClassicFixer::fixer(t)`
(`data/IniFixData/GIMIClassicFixer.{h,cpp}`) runs ONE list written out once over it, the shape `GIMIClassicParser` has:

```cpp
using S = GIMIClassicFixer;
S::Table t{};
t.splits = S::oneToOne({"head", "body", "dress"});
t.texEdits.push_back({"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent});
t.removeRegs = {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}};
t.remapRegs = {{"head", {{"ps-t1", {"ps-t2"}}, {"ps-t0", {"ps-t0", "ps-t1"}}}}};
t.fixCalls = {{"head", {IniKeywords::ORFixPath}}};
t.texAdds.push_back({"head", "ps-t0", "NormalMap", TexCreator(...)});
return S::fixer(t);                                                     // or, leaving steps out:
return TemplateFixer::withList(S::fixer(t), S::without({"moveDrawIndexed", "faceSwap"}));
```

**The list**, each step named and each the library's own edits: `declareDownloads`, `split`, `blendRemap`, `positionEdit`,
`texEdit` (one per entry), `firstIndex`, `removeRegs`, `srcRemoveRegs`, `removeFixCalls`, `remapRegs`, `srcRemapRegs`,
`rename`, `moveDrawIndexed`, `fixCalls`, `remapHashes`, `newVals`, `faceSwap`, `texAdd` (one per entry). Each table field
is what ONE step reads; an empty field makes its step change nothing. **A step a row leaves out** (`removeFixCalls`,
`moveDrawIndexed`, `faceSwap` -- the pre-6.x rows) is the generic `TemplateFixer::withList` with `S::without(...)`, the
same mechanism any user's change to a compiled list uses (`CppIniFixFactory.withList` in Python); no switch field.

**The splits are the ONE source of which target object each source object becomes**, and they decide two steps:
`split` moves the graphs only when some source object becomes another or several targets, and `rename` names the drawn
objects only when nothing was split (a split renames them as it moves them). Measured before choosing that: always
splitting (one-to-one) gives the same section CONTENTS and moves each drawn object's remapped section to the end of the
file, so a sweep of the converted rows could not have said SAME; it is open as a simplification. `firstIndex`,
`srcRemoveRegs`, `srcRemapRegs` and a `texEdit` with a `srcObj` read the same splits.

**`GIMISteps` keeps only the parser -> fixer contract**: the records (`Download`, `Ref`, `Recolour`, `Adoption`), their
variables (`DownloadsVar`, `RefsVar`, `RecoloursVar`, `AdoptedVar`, `GivenAwayVar`), `parsedResource`, and the one step
both fixers share, `declareDownloads(TemplateFixer&)` (the component fixer calls it too). Its `Run`, `fixer` and step
functions are gone, and so are `carryToggles` and `CarriedVar`: nothing filed it any more for a classic row, 0 carried
toggles in 684 swept folders on the build before. (`bindingParser` still renames a SIBLING's toggle condition to
`$<var>RemapRef`, and no component fixer has ever declared those copies -- an old, open gap for a sibling-toggled
recolour on the eight multi-component sources.)

**Reading an older note that names a config field or a step?**

| `GIMICharFixerConfig` field | `GIMISteps` step (2026-11-15) | `GIMIClassicFixer::Table` (2026-11-17) |
| --- | --- | --- |
| `drawnObjs` / `objSplits` | `S::oneToOne(...)` / splits + `S::split` | `splits` |
| `objRegRemovals` / `srcObjRegRemovals` | `S::removeRegs` / `S::srcRemoveRegs` | `removeRegs` / `srcRemoveRegs` |
| `objRegRemaps` / `srcObjRegRemaps` | `S::remapRegs` / `S::srcRemapRegs` | `remapRegs` / `srcRemapRegs` |
| `removeSrcFixCalls` / `removeSrcTexFxCalls` | `S::removeFixCalls(run, objs, true, paths)` or none | `removeFixCallPaths`, or `without({"removeFixCalls"})` |
| `objFixCalls` | `S::fixCalls` | `fixCalls` (NNFix unless named; an empty list is none) |
| `moveDrawIndexed` / `swapFaceRegs` | present or absent | present, or `without({...})` |
| `texEdits` / `texAdds` / `positionEdit` | `S::texEdit` / `S::texAdd` / `S::positionEdit` | `texEdits` / `texAdds` / `positionEdit` |
| `objNewRegVals` | `S::newVals` | `newVals` |
| `copyPreamble`, the hidden face | `S::fixer`'s arguments | `copyPreamble`, `hiddenObjs` (default `{"face"}`) |

The ORDER is the order the old template ran its edits in, and it matters (a `texEdit` names a register where it sits
before `remapRegs` moves it). Every one of the 115 rows' step sequences was already a subsequence of this one order
(checked by a census script before writing the list). The rows were converted mechanically, every comment kept, and
A/B'd against the build before -- see the measurement below.

**The acceptance tests are `Tools/Misc/Prototypes/amberList.py` and `ayakaList.py`** (2026-11-17), the maintainer's
shape, written first for the easiest remap (Amber: no object remapping) and then for Ayaka, from the API ALONE -- it imports `FixRaidenBoss2` and nothing else (an acceptance test that
leans on a helper file of its own proves nothing about the API). What Amber -> AmberCN needs, in the maintainer's words:
replace hashes / indices, remap the blend, fix GI 6.1's face texture swap and call NNFix, and fix the draws.

**A CONVENIENCE CLASS GETS AN ACCEPTANCE TEST THAT USES IT, beside the literal one (the maintainer, 2026-11-18).**
`GIMIClassicParser` / `GIMIClassicFixer` are convenience classes (a table, and one list written out once over it), and the
maintainer kept them on that condition. So there are two shapes per character, compared with each other: the LITERAL list
(`amberList.py`, `monaList.py`, `ayakaList.py`: every edit written out, ~210 lines of code) and the TABLE
(`amberTable.py`, `monaTable.py`: the parse and fix tables handed to the two classes, ~25 lines). Mona's fix is Amber's
without the drawindexed move: one deleted block in `monaList.py`, one `withList` line in `monaTable.py`. All four are
identical to the compiled fix on their ten synthetic folders, downloads on and off (`listAB.py`). What the table version
does NOT show is what the list does by default (move drawindexed, re-issue NNFix, swap the face, download, invent missing
objects) -- say it in a comment, and keep the literal list as the place that shows it.

* **Parser = classification + downloads.** A `GIMIParser` over `GIMISectionClassifier.buildDefaultClassifier` (one line
  names the six objects by their own hash type; the default holds EVERY character's hash types, and a texture hash type
  stays an object). Its `commandEdits`: adopt an object a linked `.ini` draws, collect the rows, then which game files the
  mod needs as five one-rule `GraphVarApply` filters (binds her mesh / not recoloured / not undrawn / not supplied by
  a sibling / not unneeded), a `GraphCreate` per missing object (carrying `classifier.identityOf`) and a
  `RegFillMissing` per file. The two parsers are the same list over different data.
* **Fixer = the maintainer's six steps** (`RegRemove` of ORFix / NNFix, `RegAssetRemap` on hash and
  `match_first_index`, the face `RegRemap`, `ResRegCollect` + `VGRemapBlendReplace`, `RegDelimitedAdd` NNFix PerPath, the
  drawindexed fill / removal), plus declaring the downloads and the renames. Ayaka's adds her three texture edits, the
  register removals and shift, ORFix / NNFix per object and the two invented normal maps -- each a plain edit.
* **A `this =` recolour is CLASSIFIED BY ITS TEXTURE HASH and its hash remapped** like any object (the maintainer: "classify
  by the hash, and remap the this") -- no binding into the object's section, no `RemapRef`, no toggle copy; a sibling
  recolour `.ini` keeps its own toggle because it is fixed on its own, and BOTH branches of a toggled `this` are carried
  (the compiled fix reads only the first). The one recolour rule kept: a texture the mod recolours by hash is not
  downloaded, or the object's section would bind the download and the override would never fire. And a fix that EDITS
  a texture edits its recolour too -- the same `ResRegCollect` + `TexReplace`, collected at the override's `this` key
  instead of a register (Ayaka's transparent head diffuse). This DIFFERS from the compiled fix on the two recolour
  shapes, on purpose.
* **Adoption** (an object drawn from a LINKED `.ini` moves to the file that binds the buffers): the sibling's classifier
  leaves it out, and the buffers file copies it with `IniFile.copyGraph(root)` -- every section the root reaches, deep
  copies, each resource it names renamed `<name>RemapRef` and returned with all its keys to declare (it replaced
  `GIMITemplateParser::adoptedCopies`' body). Siblings are only what `IniFile.linkedInis` links: a shared resource file
  or a namespace reference, never folder layout.
* **Measured, not argued -- and on REAL mods, not only the synthetic ones:** dropping the Z3 "unneeded ib" rule changed
  no synthetic shape, and broke Ayaka9 / Ayaka10 (a merged master's variant that switches the mod off: the dress's game
  ib downloaded); asking only whether a file HAS a mesh section rather than whether it BINDS one downloaded Ayaka's
  whole model for Ayaka11's help overlay (a watcher of her position hash). Both rules are back. Every synthetic Amber /
  Ayaka shape and all 12 real mods, downloads on and off, are byte-identical to the compiled fix except the two recolour
  shapes per character. `Tools/Misc/Diagnostics/listAB.py <list file> <folders>` is the A/B.

**API gaps the list found:** a Python step run by a COMPILED fixer sees no `EditScope` (no `.ini`, no parse data), so the
list uses the Python `GIMIFixer`; and a Python fixer reaches its parser's file only through the property
`GIMIParser._iniFile`. **Python** has the same table: `FixRaidenBoss2.GIMIClassicFixer.fixer(t)` with a
`GIMIClassicFixer.Table`, and `overrideScript.py --ab` (GanyuTwilight) builds its row that way.

**Still a template, still to do:** the two multi-component templates (`makeGIMIComponentFixer`, `makeGIMIMergeFixer`).
The parser is a list since 2026-11-16 -- see the next section.
**Binding gaps this found**: `TexReplace.modObj`; `GIMIObjPartFilter.filter` / `hashTypeParts` return callables that
BORROW the filter (a filter that was a local variable goes away, and the predicate silently matches nothing; call
`fixer.keepAlive(filter)`); the `DownloadTools` helpers (`make`, `bufResourceKVPs`, `ibResourceKVPs`,
`vertexCountOf`); and `RegFillMissing.skipWhen` only as a property, not a constructor argument.

<br>

## THE MERGE FIX AS A LIST: `yelanList.py`, FROM THE RAW API (2026-11-18)

**What the acceptance test is for (the maintainer, 2026-11-18): "build the fix using the raw API without using GIMI/WWMI
specific fixers/parsers."** The first `yelanList.py` wrote only the PARSER out and ran the compiled merge fixer, so it
had to file `GIMISteps` records under `GIMIComponentParser`'s variable names for that fixer to read -- it tested half a
fix, through GIMI-specific contracts. Now the parser AND the fixer of YelanTranquil -> Yelan are lists of generic edits
(`GIMIParser` / `GIMIFixer` only run them), every variable a plain name and a plain Python value, and the compiled
`makeGIMIMergeFixer` row is what it is A/B'd against (`listAB.py --processes`). The order was the maintainer's: the
list first, then the C++ merge fixer reshaped to it, as `GIMIClassicFixer` was to `amberList.py`.

**IT IS KEQING'S MERGE PLUS ONE `ResGroupCollect` (the maintainer, 2026-11-18/19).** Its first two versions were programs,
not lists: the first read the mod into a dict model and computed every draw by hand; the second, rewritten to match the
compiled merge fixer byte for byte, carried every special case that fixer has gathered (a second slot on one object as a
`CommandList` the first calls, per-variant draws, a member's textures bound before its draw, a donor's textures, watcher
files) as ad hoc functions. The maintainer: "the only thing complicated is remapping objects which is something that
should already be handled using GraphGroupRemap if you maybe test a mod like Keqing. Other than that, you just do grouped
resource collection ResGroupCollect. The rest is the same." So `keqingList.py` and `keqingOpulentList.py` came first
(`ayakaList.py`'s parser, and the classic fixer's list for a merge / split: declare, `GraphGroupRemap`, blend remap, texture
edit, each target's index in its source object's window, fix calls out, rename, NNFix, hashes, face swap -- identical to
the compiled fix on all 29 Keqing folders, downloads on and off), and `yelanList.py`'s fixer is that list with:

* ONE decision, `normalLayout`: which register layout each slot's section is in (a slot binding `ps-t2` reads normal map /
  diffuse / light map at `ps-t0` / `ps-t1` / `ps-t2`) -- mods of one slot disagree, the identity mod's Body C among them;
* her band edit, layout move, fix calls out, hashes (under each COMPONENT's mod type name) and Yelan's index, all on the
  slots BEFORE they move;
* `bufferMerge`: one `ResGroupCollect` over the Body's buffer sections and every slot's index buffer, built by
  `mergeGroup(query, isBuilt)` (a plain callable builder) -- run BEFORE the remap, while every slot is still a graph of the
  mod's own file, so the collect reads one file's states;
* `slotRemap`: one `GraphGroupRemap`, Bang onto Yelan's head in the mod's own file, the Eye onto it in a copy `.ini`
  (`RemapFix1.ini`), the Body's buffer sections kept and the Bang's and Eye's dropped (the merge wrote one set);
* the rename, the draws (`drawindexed = auto`, her blend skinning the most vertices any state merges), NNFix, the face.

It is 169 lines of fixer where the compiled-shaped one was 470, and it differs from the compiled fix only as designed: the
Eye draws from its own file over its own shifted index buffer, where the compiled fixer appends it to the Bang's and draws it
from a `CommandList` -- 28 of 28 folders, every other file identical. The compiled merge fixer is to be reshaped to it, as
`GIMIClassicFixer` was to `amberList.py`; until then its cases (`carried`, `memberBindings`, `branchDraws`, `borrow`,
`watchers`, the TexFx restore) are measured, not in the list, and each needs an in-game check before it is cut.

**What it took in the API, all general:**

* **`ResGroupCollect.optionalResTypes`** (core and binding, a constructor argument): a resource type a group may lack. A
  group needs one resource of every type it collected, so a merged master whose Eye is `ib = null` in one variant dropped
  that WHOLE variant, Bang and buffers included. A group that takes an optional member keeps the rest of its states as a
  group of its own (its query AND NOT the member's). Default empty, so no existing collect moves.
* **`GIMIObjPartFilter.filter` / `hashTypeParts` from Python hold their filter**, and `filter` IS the C++ filter: the binding
  had captured the filter by reference (a list builds it in a local, so every window read a destroyed object and the index
  edit wrote nothing), and had re-implemented only `window()`, dropping the namespace-merged fallback (an index inside an
  `if` under a hash written earlier in the section) -- found by a folder holding two copies of a namespace-merged Keqing mod.
* **`VGMergeGroupResource.drawsOf(object)` / `indexCountOf(path)` / `indexCounts`** (the member draw ranges, used by the
  C++ merge fixer), and a `ResGroupCollect` builder may be a plain callable `(query, isBuilt) -> group`.
* **Measured before cutting:** the compiled merge fixer's `preferAuthored` changed nothing on the 95-folder skin corpus with
  downloads on OR off and was cut; `borrow` changed 51 of 95 folders with downloads OFF, so it stays -- measure both modes.

**Five general bindings it needed, none Yelan's:** `ResGroupCollect` hands a Python builder that defines
`beginGroup(query)` each group's query (the C++ builders always had it; the Python wrapper dropped it, so a merged
master's per-variant buffers were unreachable from Python); `ResGroupCollect.combineQueries` (a group's query and a
condition read off the `.ini` live in different `Z3Context`s); `BaseResEdit.extraKVPs` / `filePerSection` (the merge's
buffers write a file per section and force `format = DXGI_FORMAT_R32_UINT` over a 16-bit mod's); `VGMergeGroupResource.
ibBytesPerIndex`; and `TexFxLayout` (`retarget`, and the new `calls(normalMap)`), so the TexFx layout switch is one
`RegNewVals` + `ReplaceIf` per family in the list rather than an opaque C++ vector of edits.

**Four traps, each of which cost a run:**

* **The fixer reads the mod AFTER the parser filled it.** The parser's fills edit the `.ini`'s OWN sections (a graph holds
  the file's section objects), so the compiled fixer's "raw" section walk sees the downloads the parser referenced: the
  Bang slot of the identity mod reads as the normal-map layout with Body A's game textures, NOT as a borrower. Reading the
  parse's own pre-fill rows (`IniParseData.collected(IniParseRows.Objs)`) made it a borrower and bound the mod's Body A
  textures on her head. Read with a `GraphCollect` at the start of the FIXER's list.
* **A `ReplaceIf` predicate takes `(oldValue, modType)`.** `lambda value, call = call: ...` took the mod type as `call`, so
  the TexFx switch could never fire -- and no test mod calls TexFx, so the A/B could not see it. The unit test of
  `TexFxLayout` runs the switch on a part.
* **`GIMIParser.commandGraphs` is a property** (a dict of graph per object), not a method.
* **A file with nothing of the skin is not a mod with nothing drawn.** A recolour sibling (`Recolour.ini`) made the list
  write an empty fix block where the compiled fixer gives up; and because the buffer merge then ran on that file first,
  every merged resource of the REAL file was numbered `1_...` instead of `0_...`. A file drawing none of her slots writes
  nothing (`GraphGroupRemove`), and the merge is gated on the same test -- removing the graphs alone still let the empty
  collect take a merge number.

**What the list does not cover yet, because Yelan's row does not set it** (each is a `GIMIMergeFixerConfig` field another
skin's row sets): `texRegsByName`, `diffuseEdits`, a split slot (`Slot::splitFrom`), a slot drawn outside the outline
pass (`Slot::outline`), a normal-map target (`targetLayout`, and `keepOwnFix` with it), `positionOffset` / `pushAway` /
`splitGroups`, `sideMeshes`, `texFxGuardUnreached`, `faceOnlyWhenMoved`, `texcoordStride` / `texcoordPadFrom`. A list of
another skin adds those as steps of its own. **Still literal in it:** `override_byte_stride` / `override_vertex_count`
and TexFx's `$\texfx\_2` (no `IniKeywords` constant yet), and Yelan's target layout (`ps-t0` / `ps-t1`, NNFix).

**Checked (the compiled-shaped version):** 28 of 28 folders IDENTICAL -- the eight synthetic YelanTranquil
folders (identity, 16-bit, merged master, merged master with `ib = null`, missing component, toggled ranges, sibling
recolour, own recolour) and six real mods, each with downloads on and off. **Downloads OFF is its own run**: two of the
traps (a borrower's bindings, a carried copy's fill) only show there, where no parser fill gives the slot textures.
**Fifth trap, from that run:** `RegFillMissing`'s fourth positional argument is `dependOnDownload`, not "to the front" --
`RegFillMissing(reg, kvps, TopdownCover, True)` filled nothing with downloads off.

## THE SKIN PARSER IS ONE LIST TOO: `GIMIComponentParser` (2026-11-18)

`makeGIMIComponentParser` and `GIMIComponentParserConfig` are gone. The parser of a GI skin of several components (the
eight sources of `makeGIMIMergeFixer`: YelanTranquil, BennettAdventure, CharlotteHurlock, CitlaliWhisperofStars,
NeuvilletteMelusent, YaoyaoBamboo, LumineHeaven, AetherHeaven) is `GIMIComponentParser::parser(table, rewrite)` over a
`GIMIComponentParser::Table` -- the old config's fields, unchanged, so the eight rows changed only their type names. It
classifies as before (one classifier per component, a slot by the component's ib hash and its literal index), then runs
ONE list: `readRecolours`, `readAdoptions`, `adopt`, `everyFile`, `notRecoloured`, `byName` (present only with
`Table::downloadsByName`), `noRecolours`, `remappable`, `noFiles`, `notUndrawn`, with downloads on `invent`, `fill`,
`downloads`, then `bindRecolours`, `declareRefs`, `skipGameDraw`, `raiseVertexLimit`. **The last four come AFTER the
files are referenced, as in `bindingParser`**: the old path added its downloads before it bound recolours, so a recolour
sits ABOVE the download lines and is bound on an invented section too, and the component IB / vertex-limit sections find
their owner among the invented slots (a recolour-only `tex.ini`); put first, the sweep moved 15 skin folders. It files the same contract as the
classic parser (`GIMISteps`' `DownloadsVar`, `RefsVar`, `RecoloursVar`, `AdoptedVar` -- an `Adoption` names its
`component` now) plus `IniParseData::hasRemappableContent` / `isUndrawn`, which the merge reads. The download records are
`GIMIClassicParser::File`s with `component` set. The old `GIMITemplateParser` download machinery (`this->downloads`,
`getDownloads` / `addDownloads`, a parser writing sections INTO the `.ini`) is no longer used by any GI parser of a list.

**What the merge fixer had to learn, and it is the component fixer's shape:** `GIMISteps::declareDownloads` first in its
list (and in the watcher's), a resource looked up through `GIMISteps::parsedResource` when the `.ini` does not declare it,
and its section walk reads every ROOT the parser's graphs hold that the `.ini` does not -- an adopted slot, an invented
section -- after the `.ini`'s own (`graphRoots_`, the component fixer's `adoptedRoots_` generalised). So the parser
invents with `GraphCreate` + `SectionText` like the classic list, and nothing a parser makes is put in the `.ini`.

**ONE RESOURCE, ONE DECLARATION.** A slot with no textures of its own downloads its DONOR's (Bangs A borrows Body A's), and
the donor's download has the donor slot's own name: `...BodyADiffuseRemapDL` is Body A's record AND Bangs A's. Deduped by
name, the record kept was Body A's, which the mod's own Body A texture never references -- nothing was collected and the
borrowing slots' lines dangled (every skin folder of the sweep). `declareDownloads` now makes one collect per RESOURCE over
every object a record names, one `FileDownloadCreate`, declared only where something references it; a classic character
never has two records for one resource, so its output cannot move. **The first version of that grouping kept pointers
into `cond ? std::vector<Download>{} : *downloads` -- a temporary COPY -- and declared nothing for anyone, classic
characters included.** A synthetic classic mod with one texture removed from its own section (so the fill lands in an
existing section, not an invented one) is what caught it; the corpus has no such classic mod, so build one when touching
`declareDownloads`.

**`RegFillMissing::bindBefore` is the old `GIMIParser::ParserConfig::drawKey` as a general cover option**: a binding
counts as covering a root only if it comes before this key (`drawindexed`), so a slot that draws before it binds gets the
download at its top (Citlali's gloves, boots and hat on a CitlaliWhisperofStars mod; CharlotteHurlock2's Body A, which
binds its textures after `drawindexed`). 0 of 2715 sections in the 684-folder sweep corpus do this -- **that corpus holds
no real skin mod**, which is why the skin corpus (the eight skins' synthetic folders plus every real skin mod under
`Importer/GIMI`) has to be swept too. **And a cover re-tested the register itself** (`addCover` / `addBottomCover`
returned early when every root bound it somewhere), so the first version filled nothing; `coverDecided` now passes the
caller's decision through, which without `bindBefore` is never looser than the plain test.

**The acceptance test of the convenience class is `Tools/Misc/Prototypes/yelanTable.py`** (the table through
`GIMIComponentParser.parser`, the compiled merge fixer after it); `yelanList.py` is the whole fix from the raw API since
2026-11-18 -- see "THE MERGE FIX AS A LIST" above. A Python parser feeding the COMPILED merge fixer has to file the
records it reads (`GIMISteps.Download` / `Ref` / `Recolour` / `Adoption`): a non-empty Python list of one of them filed
as a variable crosses as the C++ vector the fixer reads. Three traps the first written-out parser hit: **a `GraphCollect`'s `name` IS the variable its rows are filed in** --
renaming the step (`step.name = "collect"`) filed them under `collect` and every rule saw no rows; read them with
`IniParseData.collected`; **a bound `GIMIParser` takes no new attributes** (`parser._kept = ...` raised inside the factory,
and the fix was skipped with nothing logged -- keep what edits borrow in the closures); and **`listAB.py` needs
`--processes` for a merge**: the merge names its merged buffers uniquely within a process, so the second fix of one mod in
the same process writes `<name>_B.buf` and the compiled fix differs from itself.

## A CLASSIC GI PARSER IS ONE LIST NOW: `GIMIClassicParser` (2026-11-16)

`makeGIMICharParser`, `GIMICharParserConfig`, `GIMICharParser.{h,cpp}` and then `GIMIParseSteps` are gone. Every
classic-shape GI parse row (57 functions in `core/src/data/IniParseData/<Name>/<Name>Parser.cpp`) is its table and
nothing else:

```cpp
GIMIClassicParser::Table config{};
config.modTypeId = ModTypeId::AmberCN;
config.folder = "AmberCN";  config.version = "4_0";  config.prefix = "AmberCN";
config.drawnObjs = {"head", "body"};
config.texcoordStride = 12;
return GIMIClassicParser::parser(config);
```

**`parser` IS THE ACCEPTANCE LISTS' SHAPE SINCE 2026-11-17; THE TWENTY-STEP LIST BELOW IS `bindingParser`.** `parser`
builds a plain `TemplateParser` (no subclass): the default classifier with the character's names for its shared objects
(`ib`, `blend_vb`, `position_vb`, `texcoord_vb`, `draw_vb` -> `other`, `tex_face_diffuse` -> `face`) and a hash lookup
only among her own rows (`setHashNonVersionVals`), each texture hash type an object of its own (`("", "tex_<obj>_<role>")`,
sorted), and ONE list -- `adoptions`, `adoptedRefs`, `adopt`, `collect`, `everyFile`, `drawsMesh`, `notRecoloured`,
`notUndrawn`, `notSiblingSupplied`, `notUnneeded`, then with downloads on an `invent` per object, `fill` and
`downloads` -- step for step `Tools/Misc/Prototypes/amberList.py`'s. It binds NO recolour: a texture override keeps its
`this =`, and the fixer remaps its hash (`GIMIClassicFixer`'s `remapHashes` / `rename` reach the parser's `tex_` objects through
`textureObjsOf`). `TemplateParser`'s `ownClassifier` / `ownStep` / `ownResEdit` / `addCommandEdit` are public for it,
with `keepAlive` for data the steps share.
**`bindingParser` keeps the old list for the EIGHT multi-component sources** (Aether, Bennett, Charlotte, Citlali, Lumine,
Neuvillette, Yaoyao, Yelan): `GIMIComponentFixer` reads `RecolourOnlyVar` / `AdoptedVar` / `DownloadsVar`, and a component
skin has only `tex_a_` / `tex_b_` hash types, so a hash remap cannot carry a recolour there. It goes when the component
fixer carries recolours itself.
**What moved, measured** (552 synthetic + 132 real folders, downloads on, old build against new; everything else SAME):
the recolour shapes of every classic character (the override is no longer also bound at the object's register); a
face whose own section is a `this =` override (HuTao7, Kaeya1, Klee5, Diluc2, Ningguang2, Rosaria2: the `ps-t1 =` copy
of it is gone), and a face toggled in every branch (Fischl2, Kaeya2: no face download, which no branch showed); and
CherryHutao6's `textures.ini`, a position WATCHER with recolours, which the old list drew a second downloaded vanilla
model in -- the watcher rule (`drawsMesh` asks whether a file BINDS a mesh) keeps only its recolours. RosariaSplit
differed once and was SAME re-run: the "before" side's downloads had failed.
**A texture edit edits that texture's recolour too (2026-11-17), as a second visible step, not a rule.** With no recolour
bound at a register, an `S::texEdit` on `("head", "ps-t0")` no longer reaches a mod's `hash = <her head diffuse>` /
`this = ...` override, so each classic row writes the twin after its edits, the shape `ayakaList.py` has:
`S::texEdit(run, objs, {"tex_head_diffuse", IniKeywords::This, "TransparentDiffuse", &makeHeadTransparent})` -- the
texture's own object (`tex_<source object>_<role>`, the role the register holds in the parse table) at `this`, NO
`srcObj` (claims cover drawn objects only, so a guarded twin edits nothing). Fourteen characters carry them; Arlecchino
and AyakaSpringbloom have no texture hash types. Three traps: **a twin named like its edit makes the same graph and
takes over its file** (Kirara's face twin, on the `face` object itself, is `OpaqueFaceRecolour`, or every Kirara mod's
edited face file changed); **two objects sharing one texture hash both classify its override**, so CherryHuTao and
DilucFlamme (dress diffuse = body diffuse) keep only the BODY's twin -- one texture, one recolour, one edit (DilucFlamme's
two edits differ at alpha 125-130); and a register's role is the TABLE's, not the edit's name, though here they agree.
Both lists now match the compiled fix on all 84 folders, downloads on and off.

**Why not `GIMIParseSteps`.** Its eight step functions (`chooseDownloads`, `fillDownloads`, `bindRecolours`, ...) each
hid several rules behind one name, and the maintainer's rule is that a parser IS a list of edits. Every row ran the
same eight, so the list now lives ONCE, written out in `GIMIClassicParser::Parser::list()` (`GIMIClassicParser.cpp`),
one rule per step, each named (`BaseIniGraphGroupEdit::name`):

| step | kind | does |
| --- | --- | --- |
| `readRecolours` | decide | `RecoloursVar`; also files `NeedsModelVar`, `OwnOverridesVar` |
| `readAdoptions` / `adopt` | decide / edit | `AdoptedVar`; each adoption's sections copied into its graph (`GraphCreate`) |
| `everyFile` | decide | `FilesVar` = the table's files (`GIMIClassicParser::files(table)`) |
| `notRecoloured`, `notUndrawn`, `notSiblingSupplied`, `notUnneeded` | decide | `FilesVar` -> `FilesVar`, one drop rule each |
| `noFiles`, `noRecolours` | decide | empty for a file with nothing of the character to remap (`noCarried` went 2026-11-17) |
| `recolourOnly` | decide | `RecolourOnlyVar` (read by the component fixer too) |
| `invent` / `fill` | edit | a section for an object the mod has none for (`InventedVar`); `RegFillMissing` per file; `DownloadsVar` |
| `toggledBound` | decide | `ToggledBoundVar`: each toggled recolour with the download it replaces -- read BEFORE `bindPlain` adds to the section |
| `bindPlain` / `bindToggled` | edit | `RegIfTemplateAdd` at the top of the entry section; `RegRemove` + `RegIfTemplateAdd` under the `if` |
| `declareRefs` | decide | `RefsVar` |
| `skipGameDraw` / `raiseVertexLimit` | edit | for a recolour, the ib skipped and the vertex limit raised |

The records are the contract with the fixer (`GIMISteps::DownloadsVar` / `RefsVar` / `RecoloursVar` /
`AdoptedVar` / `GivenAwayVar`). **The give-away (an object a sibling `.ini` draws) is still a CLASSIFICATION rule**, filed
in `getSectionTargets` before classifying: it decides which graphs exist. The one state left outside the variables is the
base's `siblingRefs_` / `adoptedRefs_` (shared with the component parser's `declareSiblingRefs`). **Changing a rule** is
a rewrite of the list: `GIMIClassicParser::parser(table, rewrite)`, in Python
`FixRaidenBoss2.GIMIClassicParser.parser(table, lambda steps: [s for s in steps if s.name != "notUndrawn"])`.

**The table.** `files(table)` writes one `File` per (object, register): per drawn object its normal map (if `objRegs`
names one), diffuse, light map (unless in `objsWithoutLightMap`) and `ib`; the face diffuse; blend / position / texcoord.
Old config fields, for reading older notes:

| `GIMICharParserConfig` / `GIMIParseSteps::StandardFiles` field | now |
| --- | --- |
| `downloadCharFolder` / `downloadVersionFolder` / `downloadPrefix` | `Table::folder` / `version` / `prefix` |
| `drawnObjs`, `texcoordStride`, `positionStride`, `blendStride`, `objsWithoutLightMap` | same names on `Table` |
| `objDownloadRegs` (`ObjDownloadRegs`, its `coverRegs`) | `Table::objRegs` (`ObjRegs`, its `coverRegs`) |
| `faceDownload` / `faceDownloadVersionFolder` / `faceDownloadPrefix` | `face` / `faceVersion` / `facePrefix` |

**Two traps from the move.** A file-local alias named `Downloads` inside the parser class is shadowed by
`GIMIParser::Downloads` (an `ordered_map`), and MSVC reports it as `push_back is not a member of tsl::ordered_map` -- the
alias is `DownloadList`. And **a lambda nested inside a pybind binding lambda crashed MSVC (C1001) in
`PyGIMICharBuilders.cpp`**: the rewrite is a named function bound with `std::bind`; do the same when adding to that file.

**Checked** with downloads ON (`regressBuilds.py --download normal`, old build against new): 552 synthetic and 132 real
folders SAME; Unit Tester 3007 OK; Integration Tester its 7 baseline `MixedModsTest` failures, no new ones. The Python
lists (`amberList.py`, `ayakaList.py`) no longer use it: they classify in the parser and read in the fixer, the shape
the C++ is moving to.

<br>

## A WUWA REMAP NOW: WHAT THE 2026 REFACTOR LEFT YOU, AND WHAT TO DO WITH IT (2026-11-13)

Read this first for any WuWa remap request: a new pair, a bug in a pair, or a game update. It is the short version
of the sections after it.

**The shape of a compiled WuWa fix.** A `WWMIFixerConfig` holds only the pair's CHOICES (which component goes on
which slot, which source role lands on which target role, which parts the target's own shader draws). Everything
about the game -- passes, shader hashes and tags, registers, texture kinds, thumbprints, colours, skeleton numberings
-- is in versioned asset tables, filled at the RUN's versions by `withGameData`. The fixer is a named list of generic
edits. A user (or you) tweaks it with `CppIniFixFactory.withList(fn)`, and which slot a component goes to has one
source, `config.plan[c].slot`. To prototype a new pair, copy the literal lists (`Tools/Misc/Prototypes/lynaeList.py`,
`sanhuaList.py`, `changliList.py`): the same generic edits in Python, reading the same tables.

**A new pair:**

- Fill the tables FIRST: `HashData`, `DrawPasses`, `TextureRegisters`, `TextureKinds`, `TextureThumbprints`,
  `MaterialColours`, ... (`genWWMIAssetData.py` generates most from frame dumps; `--check` must pass). Then write a
  config of choices.
- A value you want to type into the config is either a choice or a missing table row. If it is not a choice, add
  the row.
- Then the pipeline as written (RemapDraft, prototype, port, audits, in-game epochs).

**A WuWa game update:**

- Diff the SHADERS and the register LAYOUT before anything else. 3.8 moved no model and broke every remap by
  rehashing shaders.
- Take mod-free dumps in all THREE scenes:
  - the character menu: a normal dump;
  - the overworld: log-only, `dump --options "log"`;
  - the team menu: log-only (`esc` -> Team, plus the "Select the Resonator(s)" preview).
- Derive the rows with `wwmiUpdateRows.py`. A menu dump is paired with an old menu dump. An overworld or team dump
  is given with NO old dump (`<Char>=<new>:`): pairing it with a menu dump assigns the wrong tags.
- Every remap a player already installed is stale until it is fixed again.

**Every in-game epoch on WuWa covers three scenes.** The character studio, the overworld, and the TEAM MENU. Since
3.8 the team menu draws the party as 3D models with shaders of its own; a remapped Changli rendered orange there
while the studio and overworld were right.

**Staging copies for an epoch:**

- Fix each copy in its own process with the build you mean to test.
- Set `AGREMAP_DOWNLOAD_FOLDER` as a `file://` URL. A plain path fails every download silently (Overview habit
  138).
- Run `check_dangling.py` on every copy before the game agent starts.
- Brief the game agent with the exact question the build changed, the "not faults", and the hard rules (Game View).
  Ask it for numbers AND crops, and look at the crops yourself (Overview habit 140).

**Before you design anything in the fixer or the API** (a new edit, a new field, a new class), answer Overview's
"DESIGN BEFORE CODE" questions. Every one of them was a correction the maintainer had to make during the refactor.

## A WWMI PAIR'S GAME DATA IS IN VERSIONED TABLES, AND ITS CONFIG HOLDS ONLY CHOICES (2026-11-08)

The maintainer's rule: no hardcoded game data in a fix or a list. "What if the game version changes ... what if a user
wants to apply a fix based on a previous version of the game?" So everything the GAME decides lives in a versioned asset
table on the character's `ModType`. A lookup answers with the newest row at or below the version asked; below the oldest
row it answers the oldest. A `WWMIFixerConfig` / `WWMIParserConfig` keeps only the pair's choices: which component goes
to which slot, which role lands where, reroutes, anchors, texture edits.

| Game data | Table (getter on `ModType`) | Config field it fills |
| --- | --- | --- |
| each slot's passes, their vertex shaders and `filter_index` tags | `DrawPasses` (`main`, `main2`, `other`, ... with `.ps` / `.tags`) | `slotPasses`, `passVertexShaders`, `filterIndices`; the keys of `extraPassRegs` / `extraPassNoDraw` |
| what each draw binds at `ps-t0..t3` | `DrawPasses` (`main.ps-tN`) | (the lists' RabbitFX tags) |
| where a role is bound (`<role>`, `<role>@rabbitfx`, `<role>@other`) | `TextureRegisters` | a `Shader`'s registers left empty (`registers`, `gameRoles`, `stashed`, `refRoles`: its own draw's, `Shader::component`), and `stashRegs` from its `stashed` |
| a game shader's code and constant buffers | `GameShaders` | `Shader::ps` / `constantBuffers` (`Shader::game`, `Shader::ofGame`); a pass's own code (`Shader::passGame`) |
| shape-key dispatch height / key order | `ShapeKeyDispatchSizes` / `ShapeKeyRemaps` | `shapeKeyDispatchSize` / `shapeKeyOrder` |
| a code map's bits / a mask's material colour | `MaterialCodes` / `MaterialColours` | `CreatedTexture::colour` (`CreatedTexture::material`) |
| how the game creates a texture | `TextureDescs` | (the lists' RabbitFX tags) |
| a texture's 16 x 16 thumbprint | `TextureThumbprints` | `WWMITextureFacts::textureThumbprints` (fixer and parser) |
| what a texture role IS (its kind: `upperDiffuse` -> `Diffuse`) | `TextureKinds` (kept by hand; a config role with no row is refused) | `roleKinds` (`kindOf`, `registerOf`) |
| a component's vertex groups in the merged skeleton | `VGRemaps` (component -> `""`), at her OLDEST `vb0` | `sourceVgMaps` |
| a renumbered skeleton | `VGRemaps` self-rows (older -> newest, newest -> itself) + `BoneCentroids` | parser `skeletonNumberings` / `referenceBoneCentroids` |
| her models' versions | `HashData`'s `vb0` rows (`WWMIFixerConfig::vb0VersionsOf`) | `sourceVersionByVb0` (`sourceVersionFromVb0 = true`) |

**`withGameData` fills a config from them.** The compiled `WWMIFixer` calls `WWMIFixerConfig::withGameData(source, target,
fromVersion, toVersion)` once per fix, at the run's versions, as soon as it knows both characters. `WWMIParser` calls
`WWMIParserConfig::withGameData(self)` in its constructor. Both are bound. A table with no row for a field leaves the
config's value. A row the config names but the table lacks is an ERROR, never silence: a `Shader::game` with no
`GameShaders` row, a `CreatedTexture::material` with no colour, a `Shader` role with no register, an `other` pass with
no `.ps`. **Python that reads a config's fields must fill it first.** `ofFactory` hands back the bare config, whose
`slotPasses` is empty. `editList.py`, `sanhuaExorcistEdits.py` and `genWWMIAssetData.py` call `withGameData` at the config's
own versions.

**Moving the eight configs changed no fix.** Filled at their own versions, all eight fix configs and all eight parser
configs equal the literal configs from before the move, field by field. Checked with a JSON dump of each, before and after.
The 174-folder WWMI sweep and the 97-folder GI/ZZZ sweep against the build before the move are all SAME.

**`genWWMIAssetData.py` is a fixed point now.** It reads the FILLED configs, so re-running it rewrites the tables as they
are, and a row added to a data file by hand survives. Proof: a run changed no byte of any table. A new character's
thumbprints are `wwmiTextureThumbs.py <folder> --name X --version V`, which prints her `TextureThumbprintData.cpp` rows.
Her other rows go into the generator's literals (`TARGET_ONLY_ROLES`, `DRAW_BINDINGS`, `TEXTURE_DESCS`, `MATERIAL_*`) or
straight into a data file.

Three traps:

* **An other pass is NAMED in a config.** Write `{1, {{"other", {...}}}}`, and `withGameData` turns `other` into the pass's
  pixel shader. A key that is a shader hash stays as it is, so the bindings follow the shader the table names. Keying the
  same pass both ways throws. `lynaeBangsOnHair.py` was the one user and is updated.
* **`DrawPasses` holds a slot's own passes, not every pass a fix tags.** The shared meshes' passes (Changli, Chisa) and
  the passes of a source's own shaders (ChisaParfait -> Chisa, LynaePeppermint -> Lynae) are still literal
  `passVertexShaders` / `filterIndices` entries in those four configs, under a comment saying so. A first strip removed them
  and the before/after dump caught it.
* **The `extraPassRegs` other-pass rows exist only where they derive.** The `TextureRegisters` `<role>@other` rows are
  missing for four pairs whose other-pass bindings do not derive: Chisa, LynaePeppermint -> Lynae, Changli, and
  ChangliNymph -> Changli. A LIST of those pairs needs them read off a dump first. The compiled fix does not: its
  `extraPassRegs` bindings are the config's choices.

**Still literal, game data with no table yet:**

* `sharedMeshes`, `hiddenMeshes`, `meshCounterparts`
* the register ids in `plan`'s bindings, and `removedRegs`
* `WWMITextureFacts`' role tables and `typeRoles`
* `drawReroutes`, and the texture-edit code tables still in `LynaeData`
* the invented flat textures' colours, all but Sanhua's skin mask

The deleted `<Char>Skeleton.cpp` and `<Char>Thumbprints.cpp` are in git history. `changliPortTables.py` /
`nymphPortTables.py` still write them, and nothing compiles their output.

<br>

## A GAME UPDATE THAT REHASHES SHADERS: WUTHERING WAVES 3.8 (2026-11-12)

The 2026-11-11 maintenance moved no model and no texture of the eight WuWa characters (`vb0`, `ib` and texture hashes are
the same; two Ultra-High "live" texture hashes did change, below), and it broke the texture of every remap: **every pass
shader was rehashed**, so every `if vs == <tag>` gate the fixes write matched nothing. It also changed **register layouts**:
the material shaders of Sanhua, SanhuaExorcist, Chisa, Lynae, Changli and ChangliNymph gained one texture (`99527ecc`, a
256 x 256 global the skins ChisaParfait and LynaePeppermint already read at 3.7), so every register the draw sets after it
moved one on (Lynae's lower-body film foil `ps-t7` -> `ps-t8`, Changli's upper-body detail `ps-t3` -> `ps-t4`, ...).
LynaePeppermint's face shader was re-laid outright.

**What was done, and the rule for the next update:**

* **New rows at the new version, never an overwrite.** `DrawPassData.cpp` and `TextureRegisterData.cpp` carry a block
  `KEPT BY HAND: Wuthering Waves 3.8`, read off mod-free character-menu dumps (`FrameAnalysis-Upd<Char>-2026-11-12`)
  against the 3.7 ones, draw by draw: a draw is paired by (`vb0`, start, count) and the textures it binds, each row's
  shaders mapped to its component's new ones, the tags kept (one per new vertex shader: where two 3.7 eye vertex shaders
  became one, the smaller tag). A role moves only where the draw SETS its texture at a new register; an inherited register
  is assumed unmoved. `genWWMIAssetData.py` keeps such blocks when it rewrites a file (it fills its configs at their own,
  older versions, so it cannot regenerate them). **The pairing is a diagnostic:**
  `Tools/Misc/Diagnostics/wwmiUpdateRows.py --version <new> --pair <Char>=<new dump>:<old dumps> ... --check | --write`
  derives both blocks from the dumps (every character in one run; its header holds the 3.8 command line), and its
  `--check` reproduces the committed 3.8 block row for row -- run it so on the next update before `--write`.
* **A fix reaches the new rows by default: `WWMIFixerConfig::newestVersionOf`.** The run's target version used to default
  to the target's newest `vb0` -- a model version -- and a shader-only update moves no model, so a 3.8 row was never read.
  It now defaults to the newest of that and her newest `DrawPasses` row (`WWMIFixer::toVersion`, the lists' `TO`, the
  mirror's `TARGET_VERSION`). A model table read at 3.8 still answers her newest model's row.
* **The source's draw passes are read at the fix's version** (a pass runs in the game being fixed for), not the mod's.
* **A config's literal registers are the target's layout at her newest model.** `withGameData`, for a fix made for a later
  version, moves each plan / `extraPassRegs` register to where the target's `TextureRegisters` put the role there. A
  register no role of hers names stays -- so a register a config binds on a moved pass needs a role row first.
* **What a copied game shader reads stays at the source's (mod's) version**, matching the 3.7 code `GameShaders` holds.

**The overworld dumps (2026-11-12, `dump --options "log"`: log.txt and `.dsc` files only, ~2 MB, safe in the
overworld).** The menu dumps miss draws the overworld makes, and a 3.8 gate that misses them leaves a remap's part with
the game's textures there. Three findings, all in the 3.8 block now:

* **The face's second vertex shader (`4ce754b5` at 3.7) is `2c08d8bc` at 3.8**, drawn only in the overworld; every
  character's face row carries it (the shared-pass rule: same old and new pixel shaders on any character's draw).
* **The overworld draws the eyes with the MENU's pixel shaders and other vertex shaders** at 3.8 (`8d816b58` with
  `4f13cf6f`, `a12576d4` with `493c4694`), where 3.7's overworld used other pixel shaders -- so no 3.7 draw pairs them.
  `wwmiUpdateRows.py` adds every vertex shader a NEW dump draws a component's pass with; Laurel Nymph's rows have both.
  On 2026-11-13 the other characters' overworld dumps (`Upd38SanhuaOW`, `Upd38ChisaOW`, `Upd38LynaeOW`, each in the
  outfit she WORE: base Sanhua, base Chisa, LynaePeppermint) added Sanhua's eye pass `736d5678` and LynaePeppermint's
  eye (`4f13cf6f`, `493c4694`) and face (`51ead92c`) shaders; Chisa's drew nothing new. A dump with no old dump of
  the same scene is given as `<Char>=<new>:` and only adds vertex shaders -- pairing an OVERWORLD dump with an old MENU
  dump maps the menu's shaders onto the overworld's and gives them the wrong tags. **Open:** the outfits nobody wore
  (SanhuaExorcist, ChisaParfait, Lynae's base, Changli's base) have no overworld dump; Changli's eye pass uses
  `8d816b58` too, so hers very likely matches. Two shaders sharing a tag are tested once (`ShaderFilterTags::condition`
  names each INDEX once).
* **ChisaParfait's `32414b55` / `e499aaad` passes are a SHADOW-MAP pass** (0 render targets, a depth view): drawn in
  33 dumps of 2026-09-19 .. 10-03, in none after, menu or overworld -- most likely a shadow setting changed then. Their
  rows stay 3.7's; a dump with that setting back settles them (the maintainer's setting). `259b766b` / `ced9a47f` are
  in no dump since 3.7 (dead rows, as `hairRibbon`'s were). **The blindfold meshes** (`646aa163`, `baaa6262`) were drawn
  in no 3.8 menu or still-standing overworld dump; at 3.7 only overworld dumps drew them (combat or idle, likely).

The config literals `passVertexShaders` / `filterIndices` of `ChisaFixer` / `ChisaParfaitFixer` / `ChangliFixer` went
(2026-11-12): emptied in Python, all 41 Chisa / ChisaParfait / Changli mods fixed byte-identically at 3.7 and at 3.8 (a
control moving one plan slot changed both identity mods). The copied game shaders' code is
3.7's (`wwmiShaderData.py` needs a hunting-mode HLSL capture -- the material constant buffers of Lynae's and Changli's
draws changed in 25% of their words, so their shaders were rebuilt). Checked in game on 2026-11-12, Changli's tattoo and
feather glow and ChangliNymph's blindfold rendered right on the new build all the same.
The two live hashes that moved -- Sanhua `skinNormalLive` (`7aee2f16` -> `634e2c1d`) and ChangliNymph `bodyNormalLive`
(`4caadf2f` -> `1676c989`, both at `ps-t0` of the body draw in the 3.8 menu dumps) -- have 3.8 `HashData` rows and
texture-facts entries beside the 3.7 ones, and `SanhuaLiveHashes.json` / `ChangliNymphLiveHashes.json` now give the 3.8
twin to `wwmiTextureFix.py --live` (the game no longer binds the 3.7 one).

**After an update, a player's INSTALLED remaps are stale until re-fixed (2026-11-12).** The maintainer's live Changli2
rendered her whole skin and dress orange-pink on Laurel Nymph: it had been fixed in October by the pre-update build, so
its gates and registers were 3.7's. The same mod fixed by the new build matched the original. Two traps came with it.
"Re-fixed" in a report about scratch copies is not what F10 reloads -- say which folder the game reads, and replace the
installed one only on the maintainer's word, with a backup. And an ORIGINAL can be stale in a different way: their
`ChangliRestored\Changli2Restored` is a Changli **1.2** mod (`vb0` `5f8aac45`, 1.2 shape-key hashes, draw ranges and bone
numbering), so it drew her vanilla outfit on its own character after 3.8. The library still remaps it correctly, because
it reads 1.2 mods; to SEE the original, a copy needed its hashes, `match_first_index` / `match_index_count` and
`Blend.buf` (through the "Changli 1.2 -> 1.4" `VGRemapData` self-row) brought to the current model. Judge a remap only
against an original that renders.

<br>

## CHANGLI'S TWO ACCEPTANCE TESTS, AND WHAT A LITERAL LIST HAS TO GET RIGHT (2026-11-08)

`changliAcceptance.py` (the pair's configs built in Python, run through `makeWWMIParser` / `makeWWMIFixer`) and
`changliList.py` (a literal list of generic edits) both match the compiled fix on all 27 Changli / ChangliNymph mods. The
A/B fixes two scratch copies of each mod (`changliAcceptance.py --compiled` for the shipped fix) and compares every file
by md5 -- the `.ini` files of the literal list by `Tools/Misc/Diagnostics/abFixBindings.py` -- with downloads ON and
`AGREMAP_DOWNLOAD_FOLDER` pointed at `Data/Mod Downloads`.
**`abFixBindings.py` compares REGISTER bindings only** -- a carried `Resource\RabbitFX\GlowMap` line or a copied
`[Constants]` is invisible to it, so diff those sections as text too.

What the compiled fix does that a list has to state, each now a visible step of `changliList.py`:

* **A file no hash names is identified by thumbprint** (`TexThumbprint.identifyFile`, `WWMITextureFacts`' default
  thresholds), only for a role nothing else found and no toggle covers.
* **Several overrides of one hash: 3DMigoto applies the last** (highest `match_priority`, then the last section name).
* **Some of her roles are always the game's** (`upperShared`, `upperSubsurface`, `tattooNoise`, `tattooFlow`), and an overlay
  yields to any RabbitFX call (`RabbitFX.names`).
* **Downloads come from her NEWEST texture rows' folder** (`3_7`), not each row's own version.
* **A part drawn from its OWN mesh files** (Changli13's coat and tattoo: a run of `<shared list>.<part>`) gets its own blend
  remapped (`WWMIBlend.componentBlend`), bound after its list in place of the blend remap -- and the shared list's `vb4`
  rebinding must skip those per-part copies.
* **A LINKED `.ini`** (Changli13's `textures.ini`) is read by a second parser (`LINKED_PARSE`, `withConditions`). A role
  `mod.ini` binds nowhere takes the linked file's file, the variant showing at the linked file's starting values
  (`IniParseData.startingValues`), declared as `Resource<Role><Target>RemapRef`. What the target never reaches -- RabbitFX's
  glow map, a role under a condition -- goes into `CommandList<Source>Component<N>Glow`, run after the blend remap, its
  conditions on a renamed copy of the linked file's state (`IniFile.varState`, `GraphVarRename.renameIn`).

Four traps, each cost a run:

1. **A resource collect into a graph that already exists keeps it, EMPTY or not** (`ResIdentity` / `ResRegCollect`:
   first come). Drop the empty role graphs (`GraphFilter(..., removeEmptied = True)`) before a later fallback collect.
2. **A callable a resource runs after the list gets paths RELATIVE to the `.ini`** (`VGRemapBlendReplace`'s `elements`):
   resolve them against the folder (`blendInputs()`).
3. **A second parser's row conditions live in ITS Z3 context**: `row.condition & start` raised `Sort mismatch`. Combine
   them with `GraphCollect.anyUnder([row], query, z3)`.
4. **A file that draws her parts but declares no mesh** (a linked texture file) must write NOTHING, and must not run the
   steps that set a shared `FileAddCreate.files` -- it emptied the meshed file's own-mesh blends and wrote 22 downloads
   into `Textures\`. Remove its graphs at the TOP of the fix (`GraphGroupRemove(onlyWith = NO_MESH)`). **A file that only
   WATCHES her** (`ShadersChangli.ini`, a `$chan = 1` on her hash) draws nothing and is NOT such a file: its watcher goes
   onto the skin's hash. (The per-`.ini` `files` gap is the general fix.)

## THE FIX'S OWN FILES GO WHERE THE MOD KEEPS ITS OWN (2026-09-30)

`WWMIFixer` writes a blend remap, a zero shape-key stream, created textures, fallback downloads and a
texcoord copy. Where they land was `meshFolder_` / `textureFolder_`, each derived from the mod and
each falling back to a literal -- `"Meshes"` / `"Textures"` -- when the derivation found nothing.

Both are now **empty by default, meaning beside the `.ini`**, and `modFile(folder, name)` joins them
so an empty folder produces no leading separator. Beside the `.ini` is the one place certainly inside
the mod and certainly present; a mod that does use folders still gets its own, because that is what
the derivation returns.

**And the tally could not count the root.** `readTextureFolder` counted a declared file only when its
path had a slash, so "beside the `.ini`" was never a candidate however many files were there.
Chisa12's character `.ini` declares **50 files in its root** (37 `.dds` and 13 `.assets`) against
**41 in `res/`**, which holds nothing but its UI art (`Border.png`, `Button.png`, `draw_2d.hlsl`) --
so every texture the fix made went into the UI folder while the mod's own 37 `.dds` sat in the root
the tally could not see.

Over the corpus this moves exactly one `.ini`: 15 files change path with identical bytes and the
`.ini` that references them follows. Predict it before the sweep --
`Tools/Misc/Diagnostics/folderProbe.py` shows what a single mod does, and the sweep's manifest diff
should name only the mods the prediction did.

### The buffer paths had the same shape on the READ side

`indexFile_`, `positionFile_`, `blendSourceFile_` and `texcoordFile_` are taken from the mod's `.ini`
(case-insensitively -- one mod spells it `ResourceTexCoordBuffer`), which is right. Each was
*initialised* to `Meshes/<Name>.buf`, so a mod declaring no such section was read at an invented path.
All four start empty now, which also makes `straddlingVertices`' existing `indexFile_.empty()` test
reachable -- it could never have been true. (Since 2026-11-06 the fixer keeps no copy of them: it asks the
parser, `WWMIFixer::modBuffer` over `IniParseData::resourceFile`; only `blendSourceFile_` is still a member.)

Every one of the 82 WWMI character `.ini` files in the corpus declares all four, so this fires for
none of them. Exercise it with `Tools/Misc/Diagnostics/noPositionProbe.py <mod>`, which deletes the
one section and reads the message; against the old build the same input reported a completely clean
fix.

## A SOURCE CHARACTER'S DOWNLOAD COORDINATES GO ON THE PARSER SIDE (2026-09-30)

GI settled this long ago and WuWa had drifted: `GIMICharParserConfig::downloadCharFolder` /
`downloadVersionFolder` / `downloadPrefix` are on the **parser** config, because they describe the
character a mod was made FOR. `WWMIFixerConfig` carried the same four fields plus the role -> hash
table that uses them, so a second target for one source would repeat all five -- and
`<Name>Fixer.cpp` was already reaching into `<Name>TextureFacts()` for `registerRoles`, splitting one
character's facts across two files with one importing the other.

They are on `WWMITextureFacts` now, and `WWMIFixerConfig` takes that whole object as
**`sourceTextures`** -- one field instead of six, the same object
`WWMIParserConfig::textures` takes, stated once per character in `<Name>Textures.cpp`. That also
closed a gap: the field it replaced, `sourceRegisterRoles`, was bound to `Python` **nowhere**, so the
source's register layout -- which its own doc calls "the primary path for most mods that do more than
swap a mesh" -- could not be set from a prototype at all.

**The MECHANISM did not move, and the reason is worth knowing before trying again.** The framework's
parse-time download machinery (`GIMIParser::getDownloads` / `addDownloads`, `DownloadData`,
`DownloadStore`) decides what is needed by **register coverage in the mod's own sections**, and
references the result from those same sections. A WWMI mod binds its textures by hash override and
frequently binds no `ps-t` at all, so that test reports every register missing and the reference
belongs in the fix's remapped section rather than the mod's. `DownloadData` also takes an
`IniParseContext`, so it cannot be driven from a fix context at all. **The data is the parser's; the
placement is genuinely the plan's.**

### `fallbackTextures` is NOT `facts.roles` inverted, however much it looks it

Every row of it is (measured over all four registered WuWa characters: no row's hash is absent from
that character's `facts.roles`, and none disagrees about the role). Deriving it would still be wrong.
What the table says that `facts.roles` does not is **which generation of the role's hash the download
folder actually holds**:

```
ChisaParfait upperDiffuse:  HashData 3.5 -> f72c0f87     Data/Mod Downloads/.../3_5 has NO such file
                            fallbackTextures -> 4c420ea9  present on disk, and in no HashData row
```

Eight of ChisaParfait's seventeen roles are like that. Derived by "invert `facts.roles` and take the
newest", eight downloads would name a file that does not exist. `Data/Mod Downloads` was built from
one frame dump, and that is not always the generation `HashData` files as current. **Name the hash
the download folder holds**, and check it against the folder.

### Two Chisa rows in it are unreachable, and one of them is a real question

`skinRamp` (`06790f7e`) and `hairTipRamp` (`2b16c5ac`) are in Chisa's `fallbackTextures` and named by
**no** `plan`, `extraPassRegs` or `sharedMeshes` binding -- so no download for them can ever fire, and
`grep -i skinramp` over the whole fixed corpus finds nothing. The skin ramp is the one this guide
already records as the per-character pair behind the red cast on her decollete (hers `06790f7e`
against the skin's redder `6a9ec87e`); identifying it and binding it are different steps, and only
the first happened. **Whether Chisa's skin ramp should be carried onto ChisaParfait is a render
change and the maintainer's call**, so the rows are left in place and written down here rather than
quietly deleted or quietly wired up.

### Do not add a "newer generation wins" tiebreak between two candidates for one role

Chisa5 and Chisa8 each declare two files as `upperDiffuse`, at generations `HashData` files under 3.0
and 3.1, and the fix picks a different one in each mod. That looks like a job for the version -- and
`HashData`'s own comment on those rows says the labels are **placeholders**: *"Nothing records which
version any of them belongs to ... the versions are PLACEHOLDERS inside her life (2.8 .. 3.6) and the
order within a role is arbitrary (sorted)"*. A tiebreak on them would decide by sort order while
looking principled, which is the shape of check this repo keeps having to delete. Both candidates are
superseded by 3.6 anyway, so it could not separate them even if the labels were real.

What the two mods actually are, once asked: Chisa8's two files are **byte-identical**
(`4194452` bytes, same md5), so the choice is cosmetic; Chisa5's are two different pictures, both
declared, neither bound at any register and neither matching a thumbprint, so **nothing in the mod or
the library distinguishes them** -- and the fix already says so:

```
WARNING: ...000134-ps-t2=2970cef1-...dds also has the role upperDiffuse (its own hash 2970cef1),
already taken by ...Components-0-1-2-3-4 t=662f126aFromTga.dds (its own hash 662f126a);
the first one is bound
```

An announced arbitrary choice between two equally-supported files is the right behaviour. An
unannounced one dressed as a version rule is not.

## `ref` IS A KEYWORD, AND IT HAD NO CONSTANT (2026-09-29)

`ps-t0 = ref ResourceFoo` and `ps-t0 = ResourceFoo` name the same `section`_, and every reader in the
library looks the value up as a section name -- so the prefix has to be read through. It was spelled
`"ref "` at **seven sites across three files**, and `GIMIApiNormalizer` carried a file-local
`withoutRef` in an anonymous namespace (including `substr(4)`, the literal's length, as a bare
number) that the WuWa fixer and parser could not reach, so each wrote the strip again inline.

It is `IniKeywords::Ref` plus `IniNamingTools::removeRefPrefix` / `hasRefPrefix` now, beside
`removeResourceName` -- same family, "strip a spelling down to the section name it refers to". The
predicate exists because one caller has to tell the two spellings APART rather than read through
them: a mod that binds the shared-resource override twice means different things by the two lines,
and reading through the prefix there merges them.

**Both spellings are legal 3dmigoto and mods use both**, so a remap that handles only one is a remap
that works on the mods you happened to test.

## THE PARSER IDENTIFIES A MOD'S TEXTURES, AND ONLY THE FILES ITS `.ini` DECLARES (2026-09-29)

**A texture is identified by a HASH and a REGISTER** -- the hash being the texture's own (the section
IS that texture, and `this =` names the file) or the MESH's (the section is a draw
`GIMISectionClassifier` placed, and the register says what it binds). That is section classification,
so **the parser does it** (`IniParseData::roleFilesOf` -> `TextureRoles`, `roleFile`) and the fixer asks through
the parser's `IniParseData` (`BaseIniParser::parseData`, 2026-10-28; every parser owns one, and it
replaced the three per-template `*Facts` interfaces a fixer used to `dynamic_cast` for). The parser
also CHOOSES the file each slot takes per role (refusals for `WWMITextureFacts::regionRoles`, then the per-slot
ranking), so a fixer only names and binds it. It holds for both games;
GI uses the mesh-hash form and WuWa almost always the texture's own -- 609 files against 31 over this
corpus -- and the mesh route is kept because a future mod could be written that way.

**WHICH FILE A ROLE TAKES IS READ OFF WHAT THE .ini STATES, NEVER OFF A FILE NAME (2026-11-04).** The choice is
`IniParseData::roleFilesOf` (a library reader, run by a `GraphVarApply`; `WWMIParser` only hands it WWMI's rules: the register table, HashData's
role and AGE of a hash, the thumbprints, the linked files). It replaced `TextureRoleChooser`, whose ranking ended in
"declared resource, folders up, path length, path text". Measured first (a logging build over the 137 WuWa folders,
2589 (folder, role) choices): the first two NEVER decided anything, and path length / path text decided 19 choices in
8 mods -- each one a question the `.ini` answers. The tiers now, after "declared by its hash as another role" and
"bound here / here and elsewhere / nowhere / only elsewhere": its own hash > a register > its pixels; of two hashes of
one role the NEWEST (Chisa8: 3.1's `662f126a` over 3.0's `2970cef1`); of two sections of ONE hash the one 3DMigoto
applies LAST -- it runs every section of a hash sorted by `match_priority`, then section name (case-sensitive), so
the last `this =` stands (`DirectX11/IniHandler.cpp` `ParseTextureOverrideSections`, `ResourceHash.cpp`
`TextureOverrideLess`); then the resource declared first, reported as a tie. A register bound to several resources
under conditions THROUGH `run =` (ChisaParfait2's `CommandListComponent4`, two `if`s) or in a LINKED `.ini`
(Changli13's `textures.ini`) is a toggle too, and the first is filed as a register toggle so the fixer edits every
variant. What it changed: Chisa13 had its hair DIFFUSE file chosen -- and repacked -- as the hair normal, because two
sections state `d8ed7611` and the old tie-break was alphabetical; Sanhua6, Changli9's restored copy, Chisa8,
ChisaParfait2/4 as above. **A toggle the reader finds itself defaults to the variant that shows at the STARTING VALUES**
(the maintainer's choice, 2026-11-04): `IniParseData::startingValues` is the file's `[Constants]` as one condition
(`$x == <value>`, `0` when declared with none) and `GraphCollect::valueUnder` picks the branch that can hold with it.
It matters most for a LINKED file's toggle, whose lines the fixer never carries, so the list binds that one variant
always: "the first-named" bound Changli13's `C3DBreak` where `$break` starts at 0 and the mod shows `C3D`. A toggle the
file's own texture overrides state (`thisToggleOf` / `registerToggleOf` before the reader) keeps its first-named
variant -- the fixer carries its lines, so the default is overridden in game anyway.

**What it replaced walked the mod's FOLDER**, climbing up to three parents, and guessed each `.dds`
from a hash inside its filename, its pixels, or a `Component 1 Diffuse` naming convention. Three
things were wrong with that, and only the first is obvious:

1. **A file the mod never binds was a candidate.** Chisa7 keeps spare colourways beside the installed
   one, and a spare won `upperDiffuse` -- which is what turned a kimono red. Over ten mods the scan
   offered **51** such files; none of them is a candidate now.
2. **A naming convention is not a rule.** A user is free to call a texture `foo.dds`, or to put a
   hash in the name that is not the texture's. Both routes are gone; neither identified anything in
   the corpus the hash and the pixels did not.
3. **It keyed everything by a LOWERCASED path** and mapped back through a `real()` table that
   answered with its own argument when the key was absent -- so an absolute path came back
   lowercased, `getRelPath` could not relativise it against a real-cased folder, and the fix wrote
   `c:/users/.../textures/...` into someone else's `.ini`. Broken the moment the mod moves.

**Pixel identity stays, scoped to the declared files.** A mod that ships a texture dumped straight
out of the game declares no hash for it and binds it through no slot the character's table lists, so
the hash and the register both say nothing: **13 of 220 placements in the corpus are the pixels and
nothing else**, and dropping them sent ChisaParfait1's `panelMask` and `panelNormal` to downloads.
The thumbprints (`TexThumbprint::identifyFile`, a 16x16 grayscale of each game texture in the config)
were never the folder walk's idea -- they run over the files the `.ini` names, as a third pass after
the hash and the register.

**The measurement that settled the switchover** was dumping both identifications from one run
(`AGREMAP_WWMI_ROLES=1`, `WWMIROLE` and `WWMIROLE2`) over 10 mods across all four characters: 164
agree, **0 regressions**, 17 gained, 51 dropped -- the dropped being exactly the files no `.ini`
names, which is the point. Two files report BOTH roles the mod binds them for where the old rule
reported one, which is the mask/normal aliasing the fixer already handles downstream.

**AND THE PIXEL PASS WAS INERT ON ITS FIRST BUILD, WITH NOTHING SAYING SO.** `WWMITextureFacts`
declares `textureThumbprints`, `thumbprintSize`, `identityMin`, `identityGap` and `identifyTexture`
-- and the four `<Char>Textures.cpp` that fill that struct set only `roles` and `registerRoles`. The
thumbprints were still being set on the **fixer's** config, where identification used to live and
where nothing had read them since. So the new pass ran over an empty table on every mod of every
character, correlated against nothing, and placed nothing. The build was green, the corpus sweep was
clean, and the summary said what it always says.

What found it in two minutes was **asking the mod the feature was FOR**: ChisaParfait1's `panelMask`
and `panelNormal` are the two files that need pixel identity, and `AGREMAP_WWMI_ROLES=1` showed them
still resolving to downloads. They now read `the game's own 2f911db8 by its pixels`. **A new feature's
acceptance test is the case that motivated it, named specifically, not the suite going green** --
"the run was clean" was never evidence here (Overview habit 1).

Two things landed with the fix, and the second is the general one: the thumbprints moved into each
character's `<Char>Textures.cpp` so the parser and the fixer read ONE table, which is what extracting
that file was for -- and the six now-unread fields (`roles`, `identifyTexture`, `textureThumbprints`,
`thumbprintSize`, `identityMin`, `identityGap`) were **deleted from `WWMIFixerConfig`**. A config
field that four character rows dutifully fill and nothing reads is how this happened; leaving it in
place is leaving the next one loaded. `typeRoles` stays, because the fixer still reads it for which
components a role belongs to. The Python side moved with them: `WWMIParserConfig::textures` had never
been bound at all, so the whole identification surface was unreachable from a prototype -- it is
`WWMITextureFacts` now.

**AND THE MOMENT IT WORKED IT ATE ITS OWN OUTPUT.** The corpus sweep came back with two newly
non-idempotent files: `Sanhua2/Sanhua_simplified_A/mod copy.ini` declared **ten fewer `RemapDL`
download sections** on a second fix than on the first. Fixing the mod twice with
`AGREMAP_WWMI_ROLES=1` and diffing what the parser decided each pass named it in one run -- nine
files placed only on the second pass, every one of them the FIRST pass's own download:

```
mod copy.ini / sanhuaexorcistbangsdiffuseremapdl.dds
    bangsDiffuse   [the game's own f8d5c991 by its pixels]
```

**A download is a byte copy of the game's texture, so it correlates perfectly with the thumbprint OF
that texture -- because it is one.** The identification is not wrong; it is answering a question
nobody asked. The fix then bound the previous run's file instead of declaring a fresh download, and
the same mod fixed twice produced two different `.ini`.

Three things worth carrying:

- **Only pixel identity can do this.** The hash and register routes read what the mod's own sections
  SAY, and a mod declares nothing about a file that did not exist when it was written. Any check that
  looks at CONTENT is exposed to content the fix itself produced.
- **The guard is about the fix's output, not about identification.** A file whose name carries
  `RemapDL` or `RemapTex` immediately before its extension was written by a previous run -- the same
  marker `RemapIniRemover` uses to decide what an undo deletes -- and is no evidence about the mod.
- **A fix may not assume the undo was complete.** An undo normally takes those files with it; this
  mod is one of the corpus's 25 incomplete undos, which is exactly the folder a real user has.
  Deliberately NOT done: preferring the existing download. It renders the same and makes the output
  depend on how many times the fix has run, which is the property that broke.

**Run every fix twice** (Neuvillette, 2026-09-26) is what caught it, and `finalSweep.py` does it for
the whole corpus -- the two-line change in its report was the only thing that said so.

## THE MAINTAINER'S REMAP PIPELINE, END TO END (2026-09-23)

A new character pair, `char <-> skin`, goes through these steps (and their audits) in this order -- numbered 1 to 13,
with no 8 or 12 since 2026-10-13: "test the API fix on all the mods" is the in-game audit's job now (7b, 11b), and the
A/B against the prototype is part of the port step it checks (7, 11). The
maintainer wrote them down so they stop having to re-teach them. Everything later in this file is
detail for one step or another, and the table under each step says where. **You run every one of them
yourself** and hand the maintainer one final check at the end (Overview habit 69).

| # | step | where the detail is |
| --- | --- | --- |
| 1 | **Add the downloads** for both characters, **commit them, then STOP and tell the maintainer** so they can merge them into GitHub's `master` before you go on | "The download assets" and "Proving a NEW download folder". GI: `Tools/Misc/Prototypes/giDownloadFolder.py`. WuWa: `wwmiDownloadFolder.py`, or `wwmiExtractDump.py` over a frame dump (`Tools/GameView` takes one) |
| 2 | **Make the RemapDraft** (`Data/RemapDrafts/<Char>RemapDraft.xlsx`, both directions, `Credits` sheet) | [Vertex Group Remaps](../VGRemaps/CLAUDE.md), `Tools/VGRemapFinder` |
| 2a | **AUDIT the draft for how each mapping will BEHAVE in game**, not only how close it is -- capes, tails, flaps, skirts and anything else the target has no counterpart for | "THE VERTEX GROUP BEHAVIOUR AUDIT" below, and [Vertex Group Remaps](../VGRemaps/CLAUDE.md)' recipe step 3a |
| 3 | **Populate the mod data in the API**: the `ModTypeId`s, vertex group remap, hashes, indices, vertex counts (and WuWa's four extra tables) | "Adding a `ModTypeId`: every place it enters", then bump the `core/tests` counts |
| 4 | **Make IDENTITY mods for both the original character and their skin**: each one's own model written out as a mod, every object, vertex group, texture and material band of the real model in one folder | GI: `Tools/Misc/Prototypes/identityMod.py <PlayerCharacterData/Name> <mod folder>` ("The Yelan lessons, for ANY new remap", point 1). WuWa: `Tools/Misc/Prototypes/wwmiIdentityMod.py <asset folder> <mod folder> [--name <Skin>]`, from a frame dump via `wwmiExtractDump.py` when WWMI-Assets lacks the character (the Chisa pair). The source's identity mod is the first mod every prototype is tested on; the target's is the ground truth for its register layout and band legend ("A REMAPPED SECTION MAY BIND ONLY WHAT THE TARGET'S SLOT BINDS"), and the first mod the reverse direction is tested on |
| 5 | **Prototype `char -> skin`** under `Tools/Misc/Prototypes/`, using as much of the library API as possible, with **every gap noted** in a comment where the custom code lives | "The loop changed" and "A prototype is built FROM the library" |
| 5a | **AUDIT the prototype** against every lesson in these files and against every mod a person COULD make -- not only the mods you have | "THE AUDIT GATE" below |
| 6 | **Test the prototype on a variety of mods** so it does not overfit | the identity mod first, then "CHOOSING TEST MODS". In game: [Game View](../GameView/CLAUDE.md)'s every-mod loop (`mods ... only <mod> --from <folder>`) |
| 7 | **Add the `char -> skin` fix to the API**, filling each gap the prototype found by creating or editing modules (`GraphGroupEdit`, `RegEdit`, `GraphEdit`, `IniResource`, `ResEdit`, the tools modules, ...) | the template sections for the character's SHAPE (the `START HERE` table below). A new module ships with its whole surface: core + binding + tests + Sphinx. Grep the family for an existing class to EXTEND first (Overview habit 53). **The port is done when it A/Bs identical to the prototype on every mod** (`--ab`, `abWWMI.py`, `abCitlaliRev.py`-style), the corpus moves only this pair's mods, and the suites pass |
| 7a | **AUDIT the compiled fix** the same way -- the port is new code, and a template option that exists in one template may not exist in the one this direction uses. **Fix what it finds in the prototype and the port, then re-run the A/B** | "THE AUDIT GATE" below |
| 7b | **IN-GAME AUDIT of `char -> skin`**: a game subagent checks every mod, every toggle variant, every angle, original against remap, in the character studio (and the overworld when the skin is owned) -- one EPOCH -- reports every issue, you fix them, and it runs another epoch, until an epoch finds nothing -- **at most 10 epochs**, then stop and hand over | "THE IN-GAME AUDIT" below |
| 9 | **Prototype `skin -> char`**, library first again | as step 5. It is its own prototype, not step 5 run backwards: the reverse direction of every pair so far needed a different template (split vs merge, `makeGIMIComponentFixer` vs `makeGIMIMergeFixer`) |
| 9a | **AUDIT the reverse prototype** -- including everything the FORWARD direction of this pair needed | "THE AUDIT GATE" below |
| 10 | **Test it on a variety of mods** | as step 6 |
| 11 | **Add the `skin -> char` fix to the API**, filling its gaps | as step 7, A/B against the reverse prototype included |
| 11a | **AUDIT the compiled reverse fix**, fix what it finds, re-run the A/B | "THE AUDIT GATE" below |
| 11b | **IN-GAME AUDIT of `skin -> char`**, epochs until one finds nothing -- **at most 10**, then stop and hand over | "THE IN-GAME AUDIT" below |
| 13 | **Document it**: README tables and the Sphinx docs | "Closing out a remap" and `Tools/Misc/Diagnostics/checkModTypeTables.py` (not done until it prints `ALL FOUR AGREE WITH THE LIBRARY`), plus regenerated `core/xml` / `core.pyi` for any new class |

What the order is for:

- **Stop after step 1, once, for the maintainer to merge the downloads (their rule, 2026-09-23).**
  Commit the new `Data/Mod Downloads` folders on their own (nothing else in that commit), tell the
  maintainer they are ready, and wait for them to say `master` has them. The fix fetches downloads
  from `master` at run time (`DownloadTools`' base URL), so every test from step 5 on would
  otherwise hit 404s -- which surface as dangling `...RemapDL` references and a light map band
  output that changes run to run, not as an error.

- **Every testing step (6, 10, and each epoch of 7b / 11b) opens with THE PRE-FLIGHT below, not with the game.**
  The structural checks cost seconds and answer much of what a round would; an in-game round is
  the most expensive unit of work here, and a fix that fails a pre-flight check makes the round
  worthless. Chisa <-> ChisaParfait took two weeks against about a day for a GI pair, and the
  difference was how much each round was made to answer.

- **DO THE FIRST THING RIGHT (the maintainer's rule, 2026-09-27).** A mistake in an early step costs
  exponentially more to fix later: every later step builds on it, is tested against it and has to be redone
  around it. On Neuvillette -> NeuvilletteMelusent the vertex group rows (step 2) put his coat links on the
  skin's nearest bones and split one garment across two components; everything after -- the torn capes, the
  seam options, the swinging hems, the folded and clipping flaps -- was debugging THAT, over two extra days of
  messages that a correct step 2 would not have needed. So do not move on from a step on "good enough, later
  steps will tell": audit it (2a, 5a, 7a, 9a, 11a), predict how it will behave, and fix it where it is.
- **The static A/B (compiled fix against the prototype, on every mod) runs every time the fix changes**: once the
  prototype has been ported (7, 11), and again after finishing the fixes a theoretical audit (7a, 11a) or an in-game
  epoch (7b, 11b) recommended -- before the next epoch starts. An epoch spent on a compiled fix that has drifted from
  its prototype tests the wrong thing, and the game agent cannot tell which of the two a fault is in.
- **Prototype before port, both times.** A rebuild per idea is what the prototype saves (the
  `CppStrategyOverrides` route), and the prototype stays as the ORACLE the compiled fix is A/B'd
  against. Keep it working after the port.
- **A gap is fixed in the LIBRARY, not in the character's config.** Steps 7 and 11 are where the
  shared modules grow, and most of the characters in this file added a template option or a module
  that the next character then used for free. A workaround that lives only in one character's
  folder is a gap left for the next agent.
- **"Every mod" is the mods the maintainer points you at**, not one that happens to work. An
  overfit fix passing one mod is the most common way a remap came back broken (see the Yelan,
  Bennett and Citlali sections).
- **Steps 6 and 10 happen IN GAME, by you,** (7b and 11b by a game subagent) with `Tools/GameView` -- and diligently: every angle
  (drag left / right AND up / down), every distance (scroll a lot), every toggle, a timed series, the overworld
  where the character is unlocked, and always against the mod on its own character. See [Game View](../GameView/CLAUDE.md)'s
  "Observing a remap in game". Most of Neuvillette's reported faults were in the agent's own screenshots.
- **The audits (5a, 7a, 9a, 11a) are not optional and not a skim** -- see "THE AUDIT GATE".
- **Neither are the in-game audits (7b, 11b)** -- epochs by a game subagent until one finds nothing, so the
  maintainer's final check is check-and-approve, not bug finding. See the next section.
- **Test mods the maintainer hands you as downloaded archives** go in with `Tools/ModInstaller`
  (`<archive folder> <mods folder> <Name>` -> `<Name>1`, `<Name>2`, ...; `.zip`, `.rar`, `.7z`),
  into whichever folder they name -- then `mods ... --from` that folder drives the every-mod loop.

<br>

## THE IN-GAME AUDIT: epochs run by a game subagent, until one finds nothing (the maintainer's rule, 2026-10-13)

**HARD LIMIT: 10 EPOCHS (the maintainer, 2026-10-16).** Count the epochs of a direction from its first; if the 10th
does not come out clean, STOP -- do not start an 11th. Write up every open item (what it is, what was tried, what is
left) and hand it to the maintainer, who will check it themselves. The limit exists because Lynae <-> LynaePeppermint
took several days of epochs, each fixing the last round's items and turning up new ones.

**What the maintainer's final check is, so you know what you are being measured against.** They go in game and
look at **every angle of every mod and every toggle variant**, comparing **the original against the remap**, in
**both the character studio (the outfit cards) and the overworld**. That is all. It is simple on purpose: it is a
check-and-approve step. It is NOT the place where the remap's bugs are found -- every bug they find there is one the
remap agent could have found with the same tools, and costs them a round of their time and energy.

**ON WUWA THE TEAM MENU IS A THIRD SCENE, SINCE 3.8 (the maintainer, 2026-11-13).** The 3.8 update turned the team
menu (`esc` -> **Team**) from card images into the characters' **3D models**, and it draws them with shaders of its
own. The maintainer's installed Changli2, refixed with the 3.8 gates and right in the studio, renders **orange** on
the Laurel Nymph in the team menu: her upper and lower body draw there with vertex shaders `db32afc6` / `4dbd830e`,
which the 3.8 rows now carry (team-menu log dumps `Upd38TeamT4` / `Upd38TeamT4b` / `Upd38TeamSanhua`, in
`wwmiUpdateRows.py`'s header; Lynae's, Chisa's and Sanhua's team-menu shaders were already gated; epoch 4 clean on all
eight test mods). So the scenes a WuWa remap is checked in are **the character studio, the
overworld AND the team menu**, every epoch, and the team menu's draws are a third set to gate: take a log-only dump
there (`dump --options "log"`, Game View's dump rules) and derive its rows with
`Tools/Misc/Diagnostics/wwmiUpdateRows.py` exactly as for the overworld (a dump with no old dump: `<Char>=<new>:`).
Changing teams there is free, but restore the team, order and active character afterwards, and the ESC menu shows
the UID (GameView masks it; crop anything else).

**Why this exists (LynaePeppermint -> Lynae, 2026-10-04 .. 10-13).** That pipeline was rammed through in under a
day without thorough in-game checks, and then took days of back-and-forth in which the maintainer found nearly
every bug: a see-through shirt that was opaque, then too see-through, then see-through to the body's back in the
overworld only; a black top that showed only in the overworld; a coat drawn solid; a coat's inside drawn black; a
holographic panel drawn grey. **Every one of them was visible in a screenshot GameView could have taken**, from an
angle, a toggle, a card or a scene nobody had looked at. The audit below is the maintainer's final check, run by
an agent, as many times as it takes.

**When:** after the theoretical audit of the compiled fix -- step 7b after 7a (`char -> skin`) and step 11b after
11a (`skin -> char`) -- and before anything is handed to the maintainer. It replaces the old steps 8 and 12 ("test
the API fix on all the mods"): testing the compiled fix on every mod in game IS the epoch.

**How:**

1. **Spin up a GAME SUBAGENT** (the Agent tool) whose only job is what the maintainer does at the final check. One
   game, one driver: while it runs, the remap agent does not touch the game, `WWMI/Mods` / `GIMI/Mods`, or
   `d3dx.ini`. Hand it: the mod folder, the list of test mods and where each lives, [Game View](../GameView/CLAUDE.md)
   (it reads that first), the rules (never click anything that spends or sends, never press Enter in the
   overworld, never show the UID, move anything out of `ShaderFixes` at once, restore every mod and config it
   moved), and how to select each outfit card (selecting a card only previews it; never "Wear Outfit").
2. **One EPOCH = every available mod, every toggle variant of each, every angle, original against remap.**
   - Every angle: turn the model a full circle in steps (drag), look from above and below, near and far
     (scroll); every toggle the mod's `.ini` declares (`key --vk` for a `vk_...` key), each variant on its own.
   - Original against remap, the same angle and pose: the mod on the source character's card against the same
     mod on the target's card ("Compare a see-through part card against card" in the LYNAE section). Cards replay
     an intro effect, so shoot a TIMED SERIES after every reload or card switch and compare clean frames only.
   - **If the original is broken** -- the mod renders wrong on its own character (stale hashes after a game
     update, a mod the game no longer matches, ...) -- **copy it to `<Mod>Restored`, repair that copy** until it
     renders right on its own character, and compare the remap against the restored original. A broken original
     compared against a remap says nothing about the remap ("THE MOD LOOKS WRONG ON ITS OWN CHARACTER").
   - **If the player owns the skin** (it can be worn), check the OVERWORLD too -- draw order, extra meshes and
     lighting differ there (LynaePeppermint's black top and see-through-to-the-back were overworld-only). If the
     skin is not owned, the character studio is all there is, and the report says so.
3. **The game agent reports back every issue of the epoch**, each with the mod, the toggle variant, the scene, the
   angle and a cropped original / remap pair of screenshots. Not a verdict ("looks fine"): a list, which may be
   empty.
4. **The remap agent fixes them** (prototype, port, then the static A/B of the compiled fix against the prototype on
   every mod, the corpus, the tests -- all before the next epoch) and **the game agent
   runs another epoch**, over every mod again, not only the ones that had issues: a fix for one mod moves others.
   **The remap agent may use the game too, between epochs** (the maintainer's note, 2026-10-14): to settle what an
   issue is and to check a fix before handing it back -- hand-edit the fixed `.ini` and reload, paint a suspect
   shader red, compare the two cards on the issue's mod and angle, take a frame dump. That is what found the
   LynaePeppermint coat's blue (where it was drawn, not what it was drawn with) in four hand edits. Never while the
   game agent is running an epoch (one game, one driver), and with the same rules; leave the mods, `d3dx.ini` and
   the worn outfit as the epoch expects them.
   **Fix EVERY issue an epoch flags before the next one, not the headline ones** (the maintainer, 2026-10-14). An
   epoch is EXPENSIVE: on LynaePeppermint a game agent took 3-4 hours (up to ~8) to verify ~20 mods, during which
   nothing else can use the game -- and each item left for "the next epoch to re-measure" buys another one. On
   LynaePeppermint epochs 2-4 each carried 8-10 small items forward (a tint, a frosting, a pale ornament) while
   the big ones were chased, and two of those "small residuals" turned out to have one real cause (the reverse
   upper body drawn by the target's shader: a flat bikini, a pale starfish and seam lines on bare skin, gone
   together once her own shader drew it). For each item: reproduce it, find its cause, fix it or prove it is
   not the remap's (a third-party mod, the Restored copy, toggle state), and say which in the hand-off. Only a
   cause that is genuinely out of reach is called a limit, with the evidence -- and before the next epoch,
   re-shoot every flagged item yourself on the new build, so the epoch confirms rather than discovers.
   **Nothing is carried forward as "open"** (the maintainer, 2026-10-15): an item left open is simply flagged
   again by the next epoch, which then checks nothing new. An item is either fixed, or -- only after every option
   is exhausted -- a LIMITATION, and a limitation goes in two places: the next epoch's brief (so the game agent
   knows it and stops re-flagging it) and that remap's row in `Docs/src/remapGrading.rst` (so users see it).
   **Set toggle state deterministically**, never by key presses: an original and its `Restored` copy keep
   separate persisted variables, and pressing the same keys on both left them in different states (Lynae14's
   "topless original vs white top on the remap" was that, not a fault). Rewrite each `global persist $x` to the
   value wanted in a scratch copy of both, and compare.
5. **Repeat until an epoch finds nothing.** Only then does the maintainer get the final check.

**Tips the LynaePeppermint rounds paid for**, for the game agent and the remap agent alike:

- **Find which draw a part belongs to by painting, not by reasoning**: put `o3.xyz = float3(1,0,0);` before the
  `return` of a shipped `.hlsl` (or a flat texture on a register) and reload. Four rounds of measurement assumed a
  grey panel was the coat; painting both of the skin's shaders red said in two reloads it was neither.
- **A part that looks wrong from one side only is a rasterizer state** before it is a texture: group each draw's
  `RSSetState` pointer in a frame dump's log by which draws share it (the coat's dark inside, "two-sided").
- **Draw order is per scene**: the character studio and the overworld draw a character's slots in different
  orders, so a layered or see-through part has to be seen in both.
- **A frame dump with textures is huge** (9.4 GB for one card); `--options "dump_rt dds"` is a third of it and
  enough to read the G-buffer.

### RUNNING THE EPOCHS: what eight of them on Lynae taught (2026-10-17)

Lynae <-> LynaePeppermint used eight epochs and was handed over with no regressions and a list of stated limits.
The items it found are in the LYNAE section. These are the lessons about RUNNING epochs, and they apply to any pair:

- **Be confident before you start one** (the maintainer: "be confident in your fix before you start an epoch").
  Keep a REGRESSION LIST of every item any earlier epoch flagged and you fixed. Re-shoot all of it on the new build
  yourself, card against card, before the game agent starts. Build 55 of Lynae moved a draw-routing rule from "any
  share" to "majority" and brought back epoch 6's lime under Lynae9's skirt. The overworld half of epoch 8, already
  run on that build, had to be declared void and run again.
- **Give the game agent the previous epoch's sheets.** The epoch 8 brief carried epoch 7's original / remap twin
  sheets and asked for a regression check against them. That is how "no regressions" became a finding rather than
  an impression.
- **A rule that routes draws by a threshold moves other mods.** `DrawReroute` took a draw when more than half of
  its texels carried a flag. Lynae9 draws legs, tights and shorts in ONE range that is mostly skin, so the majority
  rule left her tights where they did not belong. `DrawSplit::share` (`0.01` there; the split is the parser's,
  `WWMIParserConfig::drawSplits`, since 2026-10-31) is the knob. After changing
  any such rule, re-check every mod an earlier fix of that rule was for.
- **Tell the game agent what is NOT a fault, in the brief.** Otherwise it re-flags these every epoch:
  - Each card plays its OWN idle pose. A sleeve clipping on one card and not the other, or an arm held
    differently, is the pose (Lynae10's clip, Lynae11's arm).
  - Some differences are the mod's design, not the remap (Lynae1's heels).
  - Every stated limitation already in `remapGrading.rst` goes in the brief too.
- **A shot that cannot be judged is re-shot, never classified.** Examples: the head out of frame because the mod
  scales the model (Lynae9's `Size = 1.15`), the wrong scene, or the card's intro effect still playing. Three such
  shots were the last thing done before the hand-over.
- **Check the scene before every scripted run.** Several Lynae runs started while the game was still in the
  overworld, and every studio shot of those runs was useless. Open the studio first and look at a screenshot, then
  start the script.
- **Exactly one mod of the character is installed during a run.** The epoch wrappers parked every other `Lynae*`
  folder, including the maintainer's own LynaePeppermint4. The bare compare script did not, and a stray second
  mod draws over the one under test. Restore each parked folder afterwards and check `d3dx.ini` against its md5.
- **A limitation needs a measured cause.** "The props pass does not exist in the skin's frame" was measured and is
  a limitation. "Two causes ruled out, cause not found" is not: write it in the hand-off as open, with what was
  tried. The small colour shifts Lynae was handed over with (tie, coat panel, bell, sheer bra from below) are this
  second kind, and the hand-off says so.
- **Repeat a promising single shot before building on it.** One frame where Lynae1's sheer bra looked right was
  the start of a light-direction change that, repeated twice per condition, shredded the model. Compare at least
  two frames per condition, interleaved.
- **Ship only the change a fault needs.** Narrowing `flatFallsBackToSource` moved 13 mods' bindings for no visible
  gain on the item it was aimed at, and was reverted. A change that moves many mods and fixes nothing is a
  regression risk with no upside.

**And what Changli <-> ChangliNymph added (2026-10-25/27), after the maintainer had to repeat the final check twice:**

- **A clean epoch is not one whose findings were filed as limits.** Four limits went to the maintainer that the
  source's own shaders fixed in a day (Overview habit 128). Before calling an epoch clean, re-ask every limit in the
  brief and in `remapGrading.rst`: would a game shader fix this?
- **The overworld is half the check, so make sure the epoch can reach it.** Ask the maintainer up front for "Wear
  Outfit" on the character's outfits (habit 133). Forward epoch 5 lost its overworld half without it.
- **Put these checks in every brief.**
  - The camera-near fade: press the camera into the character and take a timed series.
  - Every toggle on BOTH cards and in the overworld.
  - A character swap after every mod load, before any overworld shot (habit 132).
  - Each item that earlier epochs or the maintainer flagged, as a regression list.
- **Every "not a fault" line in a brief carries its evidence**, or it comes out (habit 129). "Mode 0 glows like
  mode 5 in the overworld" was right, but nobody had looked at the original until the maintainer reported it.
- **Re-fix the maintainer's live copy along with the test copies after each build** (habit 131). Their launcher
  runs whatever is in `Mods`, not your scratch output.

### RUNNING THE EPOCHS: what twenty on Aether taught (2026-10-26)

Aether <-> AetherHeaven used all ten epochs in BOTH directions and was handed over open. Most of the budget went on
drape MAGNITUDES (how far a pull, how big a share), one value per epoch. The lessons, for any pair:

- **Ask the game agent for NUMBERS, and the same numbers every epoch.** Its eye said the cape slit was FIXED at a
  5 cm push; the next epoch it measured the gap as a fraction of the cape width at 85% / 95% of the cape's height and
  the same build's numbers were twice his. Put the metric in the brief -- gap / width at fixed heights for drape,
  low-saturation mid-tone RGB of a part for shade, the background showing through a hole (an emblem's circle) for
  position -- with the previous epoch's remap as a third row, so a change is read as a number moving.
- **Bracket a magnitude BETWEEN epochs, yourself, never one value per epoch.** Make the magnitude a prototype option
  (`--capeSlitOpen`, `--drapePull`, `--drapeShare`, `--coolBand`), build two or three variants into fresh folder
  names (`mkvariants`-style), and shoot them on both cards in one sitting (`Tools/Misc/Diagnostics/cardSeries.py`).
  An epoch then confirms a choice instead of probing one. The drape went 7 -> 13 -> 17 cm across three epochs and the
  last overshot; one bracketed sitting would have shown all three.
- **When the last epoch overshoots, hand over the better-tested value, not the latest.** Revert to what an epoch
  measured as closer, say which in-between value is untried, and re-stage fixed copies from the FINAL build (a
  `...Final` staging folder) so what the maintainer looks at matches the code.
- **An epoch spent on a STRUCTURAL fix is worth more than one spent on a number.** The epochs that moved the most were
  the ones that found a mechanism: a gate that skipped neutrals, a light map shared across toggled diffuses, an eye on
  a shader that cannot glow, a merged variant drawing on another variant's ib. Before a tuning epoch, re-read the open
  items for a mechanism you have not ruled out (throw candidate bones aside in the fixed `RemapPosition.buf`, render a
  histogram of the texels a gate moves -- `bandHueStats.py`).
- **Make the agent shoot NEAR FACE of every variant of a synthetic merged master.** The variant-without-eyes bug was in
  the shots of an epoch and went unreported; it was a shared-code bug in the merge, and only the synthetic master had it.
- **A toggle that swaps only one texture is a variant of the FIX, not just of the mod.** Before an epoch, list for each
  object every (diffuse, light map) pair its branches bind: Aether5's hair key bound a grey diffuse with the blonde's
  light map, and the band move -- decided from the blonde -- was wrong for the grey until
  `GIMIComponentFixerConfig::lightMapPerDiffuse`.
- **Before handing over:** restore the maintainer's mods (`mods GIMI load <names>`, then `reload`) and grep the restored
  folders for `RemapFix` to prove they are unfixed; update the memory and the docs; push only when asked.

### A REMAP ADDS NO SHADER OR TEXTURE IT CAN DO WITHOUT (the maintainer, 2026-10-16)

From the maintainer's GI experience: **a game's shaders change with updates far faster than its meshes or
textures**. A fix's custom `.hlsl` is a copy of one game version's shader. When the game rewrites that shader family,
the copy silently stops matching (G-buffer layout, constant buffers, registers), and every mod fixed with it breaks at
once. So GI remaps add no new shaders, and add a texture only to fill a register the target reads and the source lacks
(an invented normal map, say). No TexFx-style extras that push glow or luminosity through a texture's channels.

How to apply it:

1. Prefer the target's OWN shader, reached through registers, texture edits and downloads.
2. Reach for a custom shader only when a MEASURED fault has no other fix. Say so explicitly when you propose one.
3. List every shipped shader in the remap's docs as an update risk.

Lynae <-> LynaePeppermint is the counter-example: it ships ten such shaders (her five on the skin's slots, the skin's
on hers). Whether to make it lighter is the maintainer's call. For the next WuWa pair, try the target's own shaders
first and record why each custom one was unavoidable.

**"No shader" means NOT AS THE FIRST FIX -- never "settle for a limitation instead" (the maintainer, 2026-10-25).**
Asked whether Changli's opaque sheer skirt should stay a documented limitation or take the skin's own see-through
shader: "if you are backed into a corner with no other options, I rather you change in game shaders, than to back
out and document it as a limitation." So step 2 above is a duty, not a last resort to avoid: once registers, texture
edits, downloads and routing are exhausted, a limitation a shader can fix (transparency, a cut-out, a glow the
target's shader has no channel for) is FIXED with the source's own game shader (`WWMIFixerConfig::Shader` on the
plan entry, data from `Tools/Misc/Diagnostics/wwmiShaderData.py`), and listed as an update risk. Only a limitation
no shader can reach (a pose, a mesh the target lacks) stays one. Before closing a pair, re-read its limitations in
`Docs/src/remapGrading.rst` and ask of each: would the source's own shader fix this?

### COPYING A GAME SHADER ONTO THE OTHER CHARACTER: the checklist (Changli <-> ChangliNymph, 2026-10-25/26)

Four Changli limits were fixed this way: the skin's sheer dress and shawl on Changli, and her tattoo and feather glow
on the skin. Each item below cost at least one round when it was missed. Go through all of them before the first
in-game look.

1. **Capture the source's pixel shader** with hunting. Park RabbitFX first. numpad 1/2 step through pixel shaders
   (ascending hash; the overlay shows the selected one), numpad 3 marks one and writes `<hash>-ps_replace.txt` and
   `<hash>-ps.txt` to `ShaderFixes`. Move both out AT ONCE: the second lands a moment later, and a file left there
   replaces the game's shader (the LYNAE section's "Hunting trap"). Turn hunting off when done.
2. **Read how it does its effect before copying a recipe.** The skin's sheer dress is SCREEN-DOOR: it discards
   pixels against a per-frame noise, and the game's TAA smooths the dither. It needs no blend and no stencil, and
   Lynae's blend-over-stencil recipe drew it as shards.
3. **Match the TARGET draw's vertex outputs, register for register.** Compare the input signature of the two slots'
   own pixel shaders (in 3DMigoto's comment block). A missing `COLOR0` shifted every later input one register and
   drew shards along triangle edges; the copy made it a constant. A missing `TEXCOORD4/5` got unused inputs added.
4. **Match its constant-buffer registers.** Changli's tattoo keeps material at `b2` and per-object data at `b1`, and
   the skin's body draw has per-object data at `b2`, so the copy swaps them. Diff the two dumps' `cb` files to see
   which buffer is which.
5. **Bind every texture as a role or a download, never `ref ps-tN`.** A slot's OVERWORLD pass can be a different
   pixel shader with a different register layout from the menu's (her upper body `97ce52bf` in the overworld,
   `9d4c7d96` in the menu, same vertex shader), so a `ref` that is right in the studio is wrong outside it.
6. **If the whole shader is wrong on the target, copy only the effect.** Changli's full upper-body shader drew the
   skin's body dark red, because its G-buffer material outputs mean something else to the skin's lighting.
   `SourceComponent::overlay` keeps the target's shader for the surface and draws the copy again at equal depth,
   writing only the emissive target. Prove an overlay draws at all with a flat-green `o0` before tuning it.
7. **Key the effect on what the source's shader keys it on, read from its math.** Her emissive is a colour times
   `saturate((alpha - 0.9) / 0.1)` of the diffuse alpha, so nothing at or below 230 / 255 glows. A guessed cut-off of
   117 lit two other mods' shirts and stockings white.
8. **Carry the CAMERA-NEAR FADE.** Each character reads it from a different place, so a copy never fades on the
   other one and floats solid while the body dithers out. See "A copied shader's CAMERA-NEAR FADE" in the Changli
   section for how to find it with a constant-buffer dump of the faded frame.
9. **Compile every generated shader with `fxc` before the game sees it** (`fxc /T ps_5_0 /E main`, from the Windows
   Kits). 3DMigoto fails a broken one silently, and the part simply draws the old way.
10. **List each shipped shader as an update risk** in `remapGrading.rst`, and keep the prototype's JSON and the C++
    data generated from one source (`wwmiShaderData.py --from-json` rebuilds both after an HLSL patch).

<br>

## THE VERTEX GROUP BEHAVIOUR AUDIT: after the RemapDraft (step 2a, 2026-09-27)

**The closest vertex group is not necessarily the right one (the maintainer's rule, 2026-09-27).** A
proximity match answers "which target bone is nearest this source bone"; the question the game asks is "how
will this part MOVE on the target's skeleton, in the target's animations". For every part the target has no
counterpart for -- capes, coat tails, flaps, skirts, sleeves, ribbons, loose panels -- predict the motion of
the bone it lands on before the in-game test, and write the reasoning into the draft's Comments column. What
the Neuvillette -> NeuvilletteMelusent rows cost when this was skipped (all in "NEUVILLETTE <->
NEUVILLETTEMELUSENT" in Creating Remaps):
* **a cut between components tears**: his coat links landed on the skin's Coat component and his coat body on
  its main mesh, the two share no bone, and the capes of three mods ripped open along the seam -- one garment
  belongs on ONE component's bones;
* **a bending joint swings what hangs from it**: coat links on the skin's knees and shins (the nearest bones)
  swung the hems with every bend of the idle pose -- panels splayed, a flap folded in, two cape halves crossed;
* **a bone that moves with the legs folds cloth that should not**: the upper links on the back-skirt bones
  folded a front flap back over its lining; on the skin's skirt root it folded too;
* **a bone that never moves lets a limb go through**: every link on the pelvis made the side flap clip the
  stepping thigh (fixed by pushing the cloth clear, `VGPushAway`, and sharing weight, `splitGroups`);
* **the part may not ride the chain you think**: Neuvillette3's clipping flap rides his TAIL chain, not the
  front-panel chain the first fix went on -- tally which groups carry the part in EACH mod before tuning it;
* and before this pair, **hair is simulated**: Chisa's jacket shoulders on ChisaParfait's hair bones swung
  "like jello";
* **and the converse is NOT a rule, which cost two user reports (Citlali -> CitlaliWhisperofStars,
  2026-10-04/05): "never take a HAIR part off hair" sounds right and decided nothing.** Citlali's long front
  locks (groups 25/26 and 31/32, 1112 vertices a side) were moved off the skin's torso bone onto its own front
  hair, then onto a dress chain, and the clip was identical every time -- see "A CLIP IS NOT A BONE PROBLEM"
  below, which measures why.

**"Which bone drives the SKIN here" is a THIRD wrong answer, as wrong as "which bone is nearest".**
`Tools/VGRemapFinder` proposed the shoulder (nearest), the draft's reviewer overrode it to the chest because
the chest owns most of the skin's vertices at that height ("vertices mode 52%"), and the chest is what shipped.
Neither question is about the PART. A statistic over whatever geometry happens to surround a point describes
the SKIN's anatomy, not the source part's job: a hair lock hanging over a chest is surrounded by chest, and is
still hair.

### THREE FAULTS STACKED ON ONE BRAID, AND EACH FIX EXPOSED THE NEXT (2026-10-05)

Citlali's two long front locks are four-link chains -- `23 -> 24 -> 25 -> 26` and the mirror
`29 -> 30 -> 31 -> 32` -- hanging from the temple to the chest. Five user reports came out of them,
and reading the sequence is worth more than any one of the fixes.

**FAULT 1: the chain was CUT ACROSS TWO COMPONENTS.** The rows sent the top two links to the skin's
Bangs and the bottom two to its Body: one braid, two index spaces, two unrelated bones. Both of the
first two reports follow from it. *"Clipped to the arms and not free flowing"* -- the bottom two
links are most of the braid's mass and rode a bone of the BODY, where nothing animates. *"Dislocated
from her hair"* -- a `VGPushAway` added to clear the arm can only move the half that lives in the
component it is configured on, so the braid broke at the seam and its lower half stood forward of
the hair it grows out of. **ONE part belongs on ONE component's bones.** It is the Neuvillette
lesson -- his capes ripped along a component seam for exactly this reason -- and a hair lock tears
the same way. All four links now go to the skin's own front lock. The ROOT link (`23` / `29`) was moved onto the Bangs HEAD bone (`0`) on 2026-10-06, so the chain is `0 -> 5 -> 7`: see "A LOCK'S ROOT BELONGS TO THE HEAD".

**FAULT 2: then it was damped, and the damping was a fix that made things worse.**
`GIMIComponentFixerConfig::Component::splitGroups` shared each lower link's weight with the Bangs'
head bone, on this argument: bone 7 pivots at y 1.279 and the skin's own lock ends at 1.241, a
3.8 cm lever, while Citlali's braid runs on to 1.037, 24 cm below it, so the same few degrees of
hair sim move her tip about six times as far. **The arithmetic is right and the conclusion is
wrong.** If a bone rotates by theta, a 24 cm lock's tip travels 24.theta where a 4 cm lock's travels
4.theta -- a longer lock swinging further at the tip is what hair does, not a defect to correct. The
user's next words were *"stationary, solid with her head"*, which is what 65-80% of the weight on a
head bone looks like. **Before damping a part, ask what it would look like UNDAMPED on the real
rig** -- the amplitude ratio that justified it was never evidence of anything being wrong.

**FAULT 3: and what remained under that was a genuine clip, which a push now fixes because the braid
is whole.** It hangs down the front of the shoulder and the body is drawn through it, so the LOWER
TWO links of each braid go **out and forward** -- about 6.3 cm sideways and 6.4 forward, both
sides. Seven things worth copying:

* **AIM IT BY THE TRUE DISTANCE TO THE BODY, NOT ALONG ONE AXIS -- the two disagree, and the axis
  measure justified a push nearly twice as large as it needed to be for several rounds.** Clearance
  read as "the braid's z against the body's front z at the same x" says a straight-ahead push is
  what clears; the real 3-D distance says the opposite, because straight ahead drives the part
  ACROSS the chest's bulge where it needs the most travel, while round the side it leaves the
  silhouette sooner. Measured on Citlali: 10.2 cm of lean cleared by **6.5 mm**, and 6.4 cm of lean
  angled outward clears everywhere. The user's words were "don't you think the braids are leaned a
  bit too forward" -- they were, and fixing it IMPROVED the margin rather than trading against it.
  **Neither measure alone is enough**: distance-to-nearest-vertex cannot tell inside from outside,
  and the axis measure conflates a nearby protrusion with the surface under the part. Use the axis
  measure per narrow x bin to ask "is it inside", and the 3-D distance to ask "how close".

* **Sideways is worth far more than forward, because a body is much SHALLOWER just outside the bust
  than in front of it.** Measured on the mod's own body at y 1.10-1.14: the front surface sits at
  z 0.124-0.149 inside |x| 0.10 and at z 0.015-0.026 outside it. So the first 3 cm of lateral travel
  carries the braid off the breast entirely and buys about **10 cm** of clearance, where forward
  travel only ever buys its own length. The almost-purely-forward push that shipped first (1.5 cm
  sideways against 9.4 forward) cleared the body by **0.4 cm** at its best band and was still being
  closed by the idle -- three user reports' worth. Angled out, the same push clears by **3.5-10 cm**
  in every band. **When a part clips a torso, ask where the silhouette ENDS before reaching for more
  distance**: what a displacement buys is a property of the surface it crosses, not of its size. And
  the check costs no game time -- bin the mod's own body by height, take the front z per x bin, and
  compare it to where the part will land.
* **And that same edge turns a taste question into a measurement.** Told the braids now stood too far
  out, the answer was not another guess: sweeping `from` and `distance` against the body PER VERTEX
  (not per band -- a band mean hides the one row of vertices that grazes) showed that bringing a
  braid back inside |x| 0.105 puts it in front of the bust again, where it needs ~12 cm of forward
  travel to clear and reads as detached. Her left had room and came in 1.4 cm; her right was already
  at its minimum, losing its margin at x +0.097, y 1.15 the moment it moved. **A sweep like that
  costs seconds and answers "how much closer can it come" with a margin attached** -- and it also
  tells you when the answer is "it cannot", which is worth saying out loud rather than shipping a
  value that clips again.

* **Which groups the push NAMES is what sets how far up it reaches**, and that matters more than the
  distance. `VGPushAway` weighs each vertex by its share of the groups it lists, so listing all four
  links -- including the two at the temple, where the braid's weight blends into the scalp -- gave
  the FRINGE a share of 0.39 on average at y 1.36-1.40 and 0.66 at 1.32-1.36. At 4 cm that is
  1.5-2.6 cm and nobody notices; at 6.5 cm it is 2.5-4.6 cm and a user reports her bangs standing
  off her face. Naming only the lower two moves **nothing above y 1.356**, ramps 0.5 cm at y 1.34 to
  6.6 cm by y 1.10, and bends the braid from where it leaves the head.
* **Print the share profile by height before shipping a push.** One table -- vertices per height band
  against mean and max share, times the distance -- says exactly which parts of the model move and by
  how much. It is three lines of numpy and it is what would have caught the bangs before the user did.
* **Measured in game, against the mod shown on Citlali herself**, and the distance was raised only
  after the direction was right: 2.5 cm and 4 cm of nearly-pure forward each still lost a braid in
  the shoulder, and so did 6.5 and 9.6 -- which is the clue that more of the same was the wrong axis.
* **PER SIDE -- after shipping symmetric twice and being told three times.** Her LEFT braid sank
  into the bodice about 2 cm higher than her right in the same frame, so it takes the larger
  distance of the two (`VGPushAway::side` makes that one line). Everything measurable off the files says
  the two are the same part: the MOD's braids are mirror-exact (mean z agreeing to **0.0000** in
  every height band below y 1.30, share profiles agreeing band for band) and the skin's bones 7 and
  8 are a mirror PAIR (centroids -0.059 / +0.063, same y 1.279, same 1.241-1.379 span). That is
  precisely why the symmetric value shipped twice, and it was never evidence about the picture: the
  asymmetry is in the TARGET's standing idle, which no file here can see. **Mirror-exact inputs do
  not give a mirror-exact picture -- compare the two sides WITHIN one frame rather than arguing from
  the buffers.** The usual objection to a per-side value, that it is tuned to the animation it was
  measured in, is worth stating and then weighing: here it costs nothing, because the skin cannot be
  worn without owning the character, so the shop preview's idle is the only pose it is ever seen in.
* **A live tuner has to weight by the SOURCE groups, not by the target bone.** Editing the fixed
  `*RemapPosition*.buf` and pressing F10 tries a distance in ~20 seconds without a rebuild, but the
  share must come from the groups the config NAMES. Weighting by the target bone instead -- group 7,
  which `25, 26` map onto -- silently swept in a 94-vertex strand that reaches 7 from source `28`,
  and moved 203 vertices the compiled fix does not. Diffing the hand-tuned buffer against the
  rebuilt one is what caught it, and it is the step that turns a tuned number into a shipped one.

**AND THAT GROUP LIST IS THE ONE THE FIRST PUSH USED: wrong then, right now.** On 2026-10-04 the same
`{25, 26}` / `{31, 32}` drew "the braid is dislocated from her hair" -- because the chain was still
cut across two components, so moving the lower links broke the braid at a hard seam. In ONE component
on ONE chain it is a smooth bend, because the share tapers across the 24 -> 25 blend instead of
stopping dead at a component boundary. **A field that was wrong under a broken row can be right once
the row is fixed; re-test it rather than ruling it out from memory.**

**FAULT 6: A LOCK'S ROOT BELONGS TO THE HEAD, AND A THIRD INDEPENDENT MOTION IS WHAT MAKES A
DESIGNED OVERLAP VISIBLE.** The user's last comparison -- the mod on Citlali beside the remap -- was
the thing that settled it: on her own character the braid hangs clear of the loose hair, and on the
skin it is embedded in it. The braid's upper stretch is SANDWICHED, 4 mm from the fringe in front and
TOUCHING the loose hair behind, and that touch is in the mod's own geometry: it is there on Citlali
too. **A static interpenetration a mod ships with cannot be measured away, and no displacement
clears a 4 mm gap from both sides at once** -- every push that cleared the fringe drove the braid
into the hair and vice versa, which is what several rounds of `from` / `distance` / `fade` were
really chasing.

What differs on the skin is how many things MOVE independently there. On Citlali the braid, the
fringe and the loose hair all hang off one skeleton. On the skin the braid rode the lock chain
(`Bangs 3`), the fringe its own bone, and the loose hair the Body back-hair chains (`108-115`) --
three independent motions where the mod only ever expected two, so the designed overlap slid open.
Mapping the root link (`23` / `29`) to the Bangs HEAD bone (`0`) removes the third: the root now
moves with the scalp it grows out of, and the swing starts one link lower at `24 -> 5`. The source
weights blend `23` into `24`, so the handover is a gradient, not a hinge -- confirmed in the output,
where the dominant bone runs `0` at y 1.38-1.42, `0`/`5` at 1.34-1.38, `5` at 1.30-1.34 and `7`
below 1.26.

* **This is NOT the damping that failed.** That shared 65-80% of the LOWER links' weight with the
  head and drew "stationary, solid with her head". Only the root moves; every link that hangs free
  still swings. **Where on the chain a weight change lands decides whether it is right.**
* **A root pin changes no static position** -- a skinning matrix is the identity at the character's
  own rest pose -- so every distance in the output is unchanged by it. The measurements that judge
  it are about WHICH BONE drives each band, not about millimetres.
* **Ask for the base shot early when a part looks wrong against other parts.** One picture of the
  mod on its own character showed the braid hanging clear of the hair, which is what identified the
  relationship that had been broken; no amount of measuring the remap alone would have said what the
  braid was supposed to look like.

**FAULT 5: A PUSH REACHES UPWARDS INTO WHAT THE PART GROWS OUT OF, AND THAT NEEDED A NEW FIELD.**
The last report on this braid was that it now cut into her BANGS. A `VGPushAway` weighs each vertex
by its share of the groups it names, and a share tapers UPWARDS -- so a push sized for the bottom of
a lock still moves its top by a centimetre or two. Where the part runs alongside something else up
there, that is enough: Citlali's braid passes her own fringe with **4 mm** to spare, and an 11 cm
push closed that to **1.0 mm** on her left (her right, on the smaller distance, stayed at 5.4 mm).

* **It is not fixable by `from` or `distance`.** Swept over every candidate that still clears the
  body, the gap stays 1.0-1.6 mm -- including ones with the lateral component taken to zero. The
  problem is the push's REACH, and neither field expresses it. `VGPushAway::fade` does:
  ``{full, none}`` heights, mirroring `positionOffsetFade`, defaulted off so no existing output
  moves. Citlali's is ``{1.22f, 1.32f}`` -- full through the band the clip is in (y 1.06-1.22), zero
  by the band the fringe is in (y 1.30-1.38) -- and it restores the gap to 4.0 mm, exactly the
  no-push baseline, with the body clearance unchanged at 8.1 cm.
* **A push has TWO ends to check, and the second one is easy to forget.** Everything before this
  measured what the push was FOR (does the part clear the body). What it also does is move the
  part's root, into whatever that root sits beside. **Measure both: clearance at the bottom and the
  gap to the neighbours at the top.**
* **Predict the parameters on the OUTPUT before building them.** The no-push control and the shipped
  build share a vertex order, so subtracting gives every vertex's exact displacement, and dividing by
  the distance recovers its share. From share plus the control positions any ``(from, distance,
  fade)`` can be replayed against the real geometry in milliseconds. The prediction here said 4.0 mm
  and 8.1 cm; the build measured 4.0 mm and 8.1 cm. That is worth far more than another in-game round.

**FAULT 4: A SPLIT THAT CUTS THROUGH A BLENDED REGION RIPS, AND ONLY WHEN THE MODEL MOVES.** The
user reported a "slight dislocation/rip" at the temple that was "only more noticeable when Citlali
moves -- when she is standing still, you can barely tell". That last clause is the whole diagnosis:
a static displacement cannot produce a motion-only artifact, so nothing about the push could explain
it.

On the mod's own mesh the hairline blends smoothly from the scalp (source `91`) into the front lock
(`21`/`22`/`23`). A split has to give each vertex to ONE component, and in that component it can only
reference that component's bones -- so the blend is replaced by a hard switch. **104 vertices at
y 1.355-1.453 exist in BOTH buffers at the same point in space**, bound to `Bangs 3/4/5/6/9` on one
side and to `Body 7` -- the skin's HEAD -- on the other. Standing still the two copies coincide
exactly and nothing shows. The moment the hair sim moves the chain bones and the head does not, the
surface opens.

* **The check is cheap and needs no game.** Index one component's vertices on a 1 mm grid, look up
  the other's, and report every coincident pair whose DOMINANT bone differs. A pair list that is
  empty says the seam is safe; 104 pairs all against the head bone names the fault and its height
  band in one run. Do this on any pair whose components meet in the middle of a part.
* **`overlapRings` is the field for it, and it already existed** -- "how many rings of its
  neighbours' triangles it draws as well, so a seam that opens when the skin poses is covered". The
  band is drawn by BOTH components and ownership does not change, so a gap narrower than the band is
  hidden by the other side's copy. `bangs.overlapRings = 1` added 179 triangles and the draw call
  was regenerated to match it (`drawindexed = 6657` against 6657 indices -- check that, because a
  template that grew a buffer and left the count behind draws a hole).
* **AND THE BAND IS USELESS WITHOUT `standIns`, which is the half that is easy to miss.** The band
  is the NEIGHBOUR's triangles, so its vertices carry the neighbour's groups -- here source `91`, the
  scalp, which the Bangs row does not own. **An unowned weight is DROPPED**, and the vertex
  renormalises onto whatever groups the component DOES own: the lock chain. So the band covered the
  gap and then swung with the lock while the hair under it stayed with the head. The user's next
  report was no longer a rip but "slight misalignment whenever Citlali moves ... that shadow line
  not aligning" -- **a band without a stand-in does not read as a hole, it reads as a patch that
  shades or slides against its surroundings**, which is a much harder symptom to attribute.
  `standIns = {{91, 0}}` maps the scalp onto the Bangs' own head-parented bulk (centroid y 1.435,
  against Body 7's y 1.433) and the band then moves with exactly what it covers. The objective check
  is the dominant bone by height: y 1.38-1.42 went from `3:43, 4:31, 9:26` (all lock) to `0:86`.
  **Set `overlapRings` and `standIns` together, always.**
* **The fix that suggests itself is the wrong one.** Pinning the lock's root to the head bone closes
  the same gap by making the root rigid -- the damping mistake of 2026-10-04 wearing a different hat.
  Habit 53 again: grep the config's own fields before hand-rolling a weight edit.
* **Set it AFTER any `Component x = bangs;` copy**, or the other component inherits the band.

**AND THE WAY TO CLEAR A SUSPECT PARAMETER IS A CONTROL BUILD, not an argument.** The report landed
immediately after a push change, so the push was the obvious suspect. Building the fix with
`distance = 0`, re-fixing, and diffing the two outputs vertex by vertex settles it in minutes:
nothing above y 1.36 moved, the highest vertex the push touches is y 1.3564 and it moves 1 mm, and
the Body and Eyes components did not move a single vertex -- while the reported artifact sits at
y 1.45. **Keep the control's buffers**: they are also the baseline for measuring what any later
change really did.

**AND ONE THING A PUSH CANNOT FIX, written down so the next report is not chased.** When she BENDS,
both braids pass through her chest. The skin has no hair bone below y 1.24, so the whole braid hangs
off a chain parented to the HEAD: bending rotates the torso forward about the hips while the braid
stays with the head, and the chest sweeps into it. A static displacement cannot follow a pose -- the
offset a bend needs is not the offset standing needs -- and the Bangs component has no body bone to
share weight with even if sharing were wanted. On Citlali the same motion is absorbed by her own hair
sim. **When a target rig simply lacks a bone where the source part hangs, say so and stop**; the
alternative is a value that fixes one pose and breaks another.

**AND THE MEASUREMENT THAT SENT FOUR ROUNDS IN A CIRCLE WAS TRUE.** The Body carriers tried for the
lower half -- the torso `56`, the clavicle `9/33`, the shoulder cloth `57/58`, the dress chain
`70-73` -- are **pixel-identical** when rebound live and reloaded, because the matrix the game
uploads per bone is `pose * bindInverse`, the IDENTITY at the character's own rest pose. "So the
carrier does not matter" does not follow from it, and shipping that reasoning cost a round: the
carrier decides whether the part MOVES, which is the half a still cannot show. **Judge a carrier on
an idle SERIES, never on a pose-matched still** -- that comparison is built to cancel exactly the
difference being looked for.

Four methods that did work, and one trap:

* **Ask for the base shot.** The same mod on its own character, side by side, settled in one picture
  what four rounds of argument could not -- and for a character the maintainer does not own, the
  outfit shop's default card renders it (`Dawnseer` is Citlali's).
* **Displace and reload.** Shove the vertices you suspect a long way (``+-0.3`` in x is
  unmistakable); if nothing moves, they were innocent, and if the part appears somewhere absurd you
  have found which draw owns it.
* **Iterate on the mod's own fixed ``*Remap*.buf`` and press F10** -- about 20 seconds against
  minutes for edit / rebuild / re-fix. Rewriting blend indices, weights or positions in place tries
  any carrier, damping or push with no build. A/B the compiled fix against it afterwards, and expect
  a small legitimate difference: the split renormalises the weights of groups that went to another
  component, so a share read from the SPLIT blend exceeds the share the fix reads from the SOURCE.
* **Reach for the shared field before inventing a number.** `splitGroups` and `pushAway` both
  already existed, documented for a coat flap; the work here was choosing between them, not building
  anything.
* **The trap: "I cannot see the part" is usually the camera.** The braid is invisible from the front
  and from most of a 360 sweep in the outfit preview, because the loose hair hangs over it -- read
  once as "the change made the braid vanish", which cost a round. Confirm a part is gone by
  displacing it, not by not finding it.

### THE LEVER, AND WHY IT WAS NEVER THE QUESTION HERE (2026-10-04, corrected 2026-10-05)

.. warning::
   Read the section ABOVE first. The three Body bones below were all chosen to answer "which one
   moves the part best", and the part was broken in half the whole time, so none of them could have
   been right and no comparison between them meant anything. Keep the ranking method; do not repeat
   the claim that any of these rows fixed a report.

**Rank a counterpart-less part's candidates by the DISTANCE FROM THE PART TO THE PIVOT, in ALL THREE
AXES, then by whether the carrier moves the same WAY, and only then by material.** The lever is why
the skin's own front lock looks wrong on paper for Citlali's braid -- its last bone sits 24 cm above
her braid's tip -- and it is also why `Body 70 -> 72`, the front dress chain, looked right: its links
sit at y 1.189 and 1.095 against the lock's 1.171 and 1.095. **The depth was never checked, and it is
bad**: those links sit at z 0.126 and 0.152 against the braid's 0.03, a 10 cm lever in the one axis
nobody looked at. Measure all three.

**And before spending any of that, ask whether the part is wrong at REST, or whether it is CUT.** A
part that does not move is a carrier question; a part that breaks, tears or stands off from what it
grows out of is a component question; a part that overlaps a limb while standing still is
`pushAway` or `splitGroups`. Only the first of those is answered by choosing a different bone.

Prefer, for a hanging part, a bone that barely moves over one that bends, the farther the part hangs
from it; keep a garment on one component; and check left against right -- the Citlali lock also
collapsed its LEFT and RIGHT chains onto one centre-line bone at one point, so the two sides could not
move independently even in principle. Then look at it IN MOTION -- a timed series through the idle
animation, not one frame.

<br>

## TWO SKINS OF ONE CHARACTER MAY STAND ON DIFFERENT GROUND PLANES (2026-10-04)

**Reported as "her feet clip into the ground in the overworld", and it is neither the vertex groups nor the
animation.** A mod's vertices are the SOURCE's, the skinning is the identity at the bind pose, so a remapped
mod renders at the SOURCE's coordinates -- while the game plants the character by the TARGET's. If the two
models' soles sit at different heights in model space, the whole remapped model is off by the difference, in
every pose, for every mod of that pair. Citlali's sole is at y `-0.0629` and CitlaliWhisperofStars' at
`-0.0178`, so every Citlali mod on the skin stood **4.5 cm low**.

**It is DIRECTIONAL, and fixing one direction implies the mirror.** The same 4.5 cm makes a mod of the skin
carried back onto Citlali **float**. Neither had been noticed, because a model hovering a few centimetres
reads as normal unless something on the ground gives it away. Measure it once and set both.

**Measure it, in about a minute, from the two download folders** -- no game and no mod needed:

```bash
py -3 Tools/Misc/Diagnostics/boneCentroids.py "Data/Mod Downloads/GI/<Source>/<ver>"              # prints "y <min>..<max>"
py -3 Tools/Misc/Diagnostics/boneCentroids.py "Data/Mod Downloads/GI/<Target>/<ver>" --component Body
```

The offset is `targetSoleY - sourceSoleY`. Two things make it a measurement rather than a guess:

* **Check WHAT the lowest vertices are before differencing them.** Sort by y, take the lowest few hundred, and
  print which vertex group dominates them: both of Citlali's and the skin's came back as the matching toe and
  foot groups (`109/113/133/137` against the skin's `25/29/49/53`), which is what makes the two numbers
  comparable. A long skirt, a cape hem or a trailing ribbon can hang below the sole and would silently make the
  difference mean nothing.
* **Check the sole is a PLANE.** Both of these hold 50+ vertices inside 3 mm of the minimum, so the minimum is
  the contact surface and not one stray vertex. Where it is not flat, the measurement needs a different idea.

**The library already expresses it, in both templates -- do not build anything.** It is
`GIMIComponentFixerConfig::Component::positionOffset` for a split and `GIMIMergeFixerConfig::Component::positionOffset`
for a merge, both added for NeuvilletteMelusent's EYES and both documented in terms of eyes, which is why two
later sessions did not find them (habit 53: the class you want may already exist under another character's
problem). Rules for using them this way:

* **Set it on EVERY component, with the same value**, or the model shears apart at its seams. Where one config
  builds its components by copying (`Component bangs = body;`), set it before the copies and say so in a comment.
* **Leave `offsetOnlyWithGameFace` false.** That flag exists for the eye case, where the offset is about lining
  up with whichever face is drawn. A ground plane is about the ground and always applies.
* **The merge applies it to downloaded geometry too**, which is what you want: a component the mod lacks is
  fetched from the SKIN's downloads and still has to land on the target's ground. Verified -- the 255 downloaded
  Eyes vertices inside the merged buffer came out shifted with the rest.

**The acceptance check is one line and needs no game**: the fixed mod's remapped `Position.buf` must now
bottom out at the TARGET's sole, not the source's. It went `-0.0629 -> -0.0179` forward (target `-0.0178`) and
`-0.0178 -> -0.0628` back (target `-0.0629`), with min and max both moving by exactly the offset, which is what
proves the translation uniform.

<br>

## THE PRE-FLIGHT: what to run over EVERY mod before asking for an in-game round (2026-10-04)

**Chisa <-> ChisaParfait took two weeks. Five GI pairs were finished in that time, and a GI pair now
takes about a day.** The difference is not the domain -- it is how much was learned per in-game
round. An in-game round is the most expensive unit of work in this repo: it needs the game up, a mod
swapped in, a reload, a capture, and often the maintainer. A structural check over the fixed `.ini`
costs **seconds** and answers a large share of the same questions. Most of the rounds that pair
spent were on faults that a check below names without the game running at all.

So: before asking for a round, run all of these. Each one is cheap, each has caught a real defect,
and a failure in any of them makes the round worthless anyway.

| # | Run | Catches | A pass reads |
| --- | --- | --- | --- |
| 1 | `checkModTypeTables.py` | the four doc tables drifting from the library | `ALL FOUR AGREE WITH THE LIBRARY` |
| 2 | `check_dangling.py <mod>` | a `filename =` naming a file that is not there -- **one dangling reference out of 105 made a mod render nothing but its weapon** | every reference resolves |
| 3 | `check_sections.py <mod>` | a register or `run =` naming a section nobody defines (a silent no-op) | 0 undefined |
| 4 | `editedButUnbound.py <mod>` | a texture the fix WROTE that no drawing section binds, while the summary says `editted 4 *.dds files` | 0 orphan, 0 unbound |
| 5 | `wwmiCarriedOverrides.py <mod>` | WuWa: a remapped section keeping the three lines that UNDO the remap | 0 carried, and not `VACUOUS` |
| 6 | `wwmiCheckBlendRemap.py <mod>` (and again with `--blend <Target>RemapBlend.buf` and friends for the fix's own) | WuWa: a blend remap present but wrong | every component round-trips |
| 7 | `fixCallPaths.py` / `unfixedDraws.py` / `bareFixCalls.py` | GI: `NNFix`/`ORFix` called twice on one path (an involution undoing itself), or not at all | 0 violations |
| 8 | `grep -ri "NotFound" <mod>` | any reverse lookup that failed -- `HashNotFound`, `ChecksumNotFound` | no hits |
| 9 | `wwmiFixTwiceSweep.py` / fix the folder a second time | a pass that stops declaring a resource on re-run, and a download that did not land | the second run's output matches the first |
| 10 | `folderProbe.py <mod>` | the fix inventing folders the mod does not have | no new directories |
| 11 | read each remapped section top to bottom, stepping into every `run =` (by hand; no tool yet) | a line the fix COPIED from the mod -- a carried command list -- rebinding a register after the fix's own texture list and outside its shader gate. ChisaParfait4's `.jpg` code map on Chisa's diffuse register drew the whole skin black while checks 1-10 all passed | every `ps-tN` the draw sees is the role the target reads there |
| 11 | the remapped `Position.buf`'s min y | the pair standing on different ground planes -- feet sunk into the ground, or a model floating above it | it bottoms out at the TARGET's sole, not the source's (see "TWO SKINS OF ONE CHARACTER MAY STAND ON DIFFERENT GROUND PLANES") |

Then the two rules that decide whether any of it means anything:

**RUN THEM ON EVERY MOD, AND NEVER LET THE IDENTITY MOD BE THE ANSWER.** The identity mod is the
cheapest input and the one that cannot fail most of these, because it is the game's own model
rebuilt as a mod. On 2026-10-02 to 10-04 it hid *three separate things*: a regression that collapsed
every real Chisa mod's body for two days (it carries no blend-remap line of its own, so it had none
to carry across); a check reading the GAME's index window over the MOD's buffer (its buffer IS the
game's, so the two windows coincide); and, earlier, the texture faults of "THE FOUR-MOD SURVEY"
below. It is the right FIRST mod and never the last one. `AI Agent Help/GameView/CLAUDE.md`'s
`mods <IMP> only <mod> --from <folder>` loop swaps the whole set through in one pass.

**A CHECK THAT FAILS IS A HYPOTHESIS UNTIL YOU HAVE REPRODUCED IT BY HAND** (Overview habit 90).
Three of the tools in the table above reported correct output as broken in one session. Before
changing the fix because a check went red, reproduce the claim on one artifact and run the check on
an input known to be good -- an author-written mod, or the previous build's output. The repair a
false FAIL invites is a change to working code, and it is indistinguishable from real work until
something in game gets worse.

**And carry several questions into each round you do spend.** A round that answers one yes/no is a
round wasted: capture the mod from several angles, with its toggles moved (`key --vk`), against the
mod on its own character, and note everything odd rather than only the thing you went in for. Most
of the faults the maintainer reported on this pair were already visible in an agent's own earlier
screenshots.

### A PRE-FLIGHT REPORT HAS TWO DATES: THE ARTIFACT'S AND THE TOOL'S (2026-10-05)

**A failing pre-flight report handed to you, rather than produced by you, is evidence about a run
--- not about the build.** Check 4 reported four UNBOUND download resources on `BennettAdventure1`,
a twelve-variant merged master whose fix block held no `Eye` member section at all: the Eye geometry
fetched and nothing consuming it, which is exactly the fault that check exists for. It cost no
in-game round and no code change, because **both** halves of the report were out of date:

| what was stale | how it showed |
| --- | --- |
| **the artifact** | every file in the mod folder, `BennettAdventureMerged.ini` included, was stamped `2026-09-16 06:02` --- the fix had not run on it in three weeks. Re-fixed from a genuinely unfixed baseline with the current build, the master carries a `[CommandListBennettAdventureEyeABennettEyeARemapFix]` that the old output does not: called from the tail of the Head-slot section, drawing `drawindexed = 828, 9384, 0`, binding the downloaded `BodyA` diffuse and light map |
| **the tool** | `CONSUMED`, the verdict that makes this exact shape read OK, landed on 2026-10-04 in `385641c6` ("A download the fix READ is not a download the mod binds") and had not reached `master`. The same fresh output reads `FAIL: 4 problem(s)` from `master`'s copy of the checker and `OK: 1 .ini file(s), 0 problem(s)` from that commit's |

So before chasing a report: **`ls -la` the folder it was taken from, and `git log` the tool that
produced it.** A mod folder parked one level up under `GIMI/` rather than `GIMI/Mods/` is outside
the set a no-argument run fixes, so its output is as old as the day it was parked; and a
diagnostic's exemptions are always newer than the diagnostic.

**And re-running the check is not the same as confirming it.** `CONSUMED` asserts that a bound
merged buffer exists and that the member owning the download draws out of it. It does not assert
that the vertices are at the offset that draw reads from --- the checker says so itself, and leaves
the question to the arithmetic of "A mod that is MISSING a whole component" below. On a merged
master that arithmetic is four questions, each asked **per branch**:

| the question | BennettAdventure1, all 12 branches |
| --- | --- |
| merged length / stride == sum of the component counts | `mod + 2495 + 202` matches the merged Position, Blend AND Texcoord on every branch (28785, 26548, 41794, 42274, 28725, 26488, 37440, 36708, 39561, 38779, 36891, 36019) |
| every component's indices lie inside its own slice | body `[0, mod)`, frontHair `[mod, +2495)`, eye `[mod+2495, +202)` |
| the appended component's indices are the download's own, shifted by the sum of the ones before it | each branch's eye slice is byte-for-byte `EyeARemapDL.ib + (mod + 2495)` |
| the downloaded bytes are really in the buffer | the merged Position is the mod's bytes, then the front hair's, then `EyePositionRemapDL`'s, verbatim |

`override_vertex_count = 42274` is the largest of the twelve, as it has to be. And `828, 9384` is
branch-invariant here --- neither the front hair's vertex count nor the eye's varies --- which is
why that appended draw correctly sits at section depth instead of inside each `if`: the
`RegBottomAdd` / `RegBranchAdd` distinction of "FIXING A MERGED MASTER", coming out on the other
side for once.

**There is no tool for that arithmetic.** `drawFits.py` asks that no draw overruns its buffer and
`drawCoverage.py` that every member is drawn once per path; the per-branch length and shift checks
have been written by hand each time this has come up. Forty lines of `.ini`-driven Python would
make it check 11.

<br>

## THE AUDIT GATE: after every prototype and every compiled fix (the maintainer's rule, 2026-09-27)

**The fix has to be right for mods nobody has tested it on.** Some characters have very few mods on the
internet -- NeuvilletteMelusent had ONE -- so the mods in hand cannot exercise every edge case, and an
in-game pass over them proves only that those mods work. What the maintainer wants never to happen is an
external user filing a bug about a remap on GitHub or GameBanana. So after the prototype (steps 5 and 9)
and again after the compiled fix (steps 7 and 11), before calling the step done, **audit what you
implemented** against two things:

1. **Every mistake a previous agent made, and every issue you hit yourself.** Go through THIS file,
   [Overview](../Overview/CLAUDE.md)'s habits and the other guides' sections for the subsystems you touched,
   and for each lesson answer: does it apply to this pair and direction? what field or code handles it?
   does THIS config set it, and to what? how do the comparable configs set it? Mark each COVERED / NOT
   COVERED / UNCLEAR with a reason. A lesson learned in one TEMPLATE is not automatically in the other: the
   2026-09-26 audit of NeuvilletteMelusent -> Neuvillette found the eye offset, the side-mesh hides, the
   texture-name trust rule and the TexFx guard all missing from the merge template, because each had only
   been built into the component template that week -- and the one real mod had shown one of them (the eyes)
   while every A/B passed. **Include everything the OTHER direction of the same pair needed**; the two share
   the models, so they share most of the traps.
2. **Every mod a person could make, not only the ones you have.** For each shape below, say what your fix
   does with it -- and where no real mod has the shape, BUILD one (a synthetic variant of the identity mod,
   as `Tools/Misc/Prototypes/neuvilletteMelusentSynth.py` does) or write a unit test, and run the fix on it:
   * a merged master (`$swapvar` branches, `run =` command lists, `ib = null` in some branches), a
     `namespace_merge.py` merge, `DISABLED*` variants carrying stale hashes;
   * a texture-only recolour in its own `.ini` or beside the mesh file, a help / toggle overlay that only
     watches the character, several `.ini` files in one folder naming the same generated files;
   * a mod missing a whole component or object, a 16-bit index buffer, its own `drawindexed` ranges under
     toggles, its own `NNFix` / `ORFix` / TexFx calls, GIMI's newer API (`CommandList\GIMI\SetTextures`);
   * texture files named one role off, a mod that hides the game's face (`handling = skip`) and brings its
     own, a mod that hides side meshes by hash (`ib = null` on the face / head-upper -- a mask);
   * cloth the target has no bones for (capes, tails, flaps -- does it tear, fold, swing, clip?), single-layer
     cloth whose inside the target's shader lights differently;
   * the fix run TWICE on one folder (every file still there? nothing counted fixed that was not?), undone,
     and a non-Latin folder name;
   * a GLOW (diffuse alpha 255) in a colour the target's shader tints, a two-sided part the target draws
     one-sided, and a texture edit configured on an object a PLAIN component draws (the component template
     applies `diffuseEdits` / `lightMapEdit` only on a normal-map component -- silently none on a plain one).
   * **Re-fixing in place downloads again, and GitHub fails intermittently** ("Could not resolve host"): run
     `Tools/Misc/Diagnostics/check_dangling.py <mod>` after every re-fix and re-run until it is clean. A head
     draw bound to a file that never landed makes the whole remap invisible. (Rarer since 2026-10-02: a
     download now retries for about 23s, not 3s, and a run shares one DNS cache. A failure is still possible,
     so keep the check. See Overview habit 89.)

**How.** A read-only subagent given this file, the configs of both directions and the comparable pairs'
configs, and asked for a numbered COVERED / NOT COVERED checklist, did the first pass of the 2026-09-26
audit well; the judgement on each NOT COVERED is yours. Fix each gap **in the shared library**, with the
default off so no earlier character's output moves, and prove it with the regression runs: the other
characters byte-identical, the pair's own mods A/B-identical to the prototype, and a REVERSE-direction
regression too (a copy of every skin mod of every merge pair -- the forward-only regression set is why a
name-trust change that broke every Citlali skin mod was nearly shipped). **And for any change to SHARED
rendering code, the Integration Tester on Linux** (Testing's "Integration Tester"): its goldens are the only
set with a mod type of TWO targets in one file (Jean) and with generated COPIES (Keqing, Kirara), and the
2026-09-26 week's two `GIMIFixer` changes -- copies declaring their downloads, and a section repeated word
for word dropped -- moved eight goldens that every hand-built regression passed; CI found them. **Your test copies are only as
good as the moment you took them**: NeuvilletteMelusent1's `tex.ini` had already been deleted by an earlier
fix when its pristine copy was taken, so every comparison passed on two equally wrong outputs. Take the
copy from the mod as its AUTHOR shipped it.

**In game, check against the mod on its OWN character** (the skin card beside the base card), feature by
feature -- colours, every part, the face -- not against "does it look plausible": a remap that draws the
target's default outfit looks plausible. Say what you checked and what you did not.

<br>

## AETHER <-> AETHERHEAVEN (2026-10-24/26): the Lumine pair's twin, and six shared-code findings

Downloads `Aether/4_0` and `AetherHeaven/6_3` (built from Dressing Room frame dumps; the skin is not owned, so there
is no overworld test), `Data/RemapDrafts/AetherRemapDraft.xlsx`, prototypes `aetherHeavenFix.py` /
`aetherFromHeavenFix.py` (still the oracles; `Tools/Misc/Diagnostics/abAether.py [--reverse]` A/Bs them), synthetic
mods `aetherSynth.py` / `aetherHeavenSynth.py`, compiled `AetherFixer` / `AetherHeavenFixer`. The shape is Lumine's
with one object fewer (no dress). What it found, in the order it cost:

1. **A slot section that only says `handling = skip` is a HIDDEN slot** (`GIMIComponentParser`, `GIMIMergeFixer`).
   It counted as drawn, so the merge downloaded the game's index buffer for it and drew the skin's own bangs on a mod
   that hides them (AetherHeavenSynthNoBang). Found by a synthetic mod, as most merge gaps are.
2. **Two drawn objects reading ONE diffuse get a file each** (`GIMIComponentFixer`, via `TexReplace::modObj`). Aether9
   draws his head and body from one atlas; the head's alpha-1 edit and the body's glow-keeping edit were written to one
   file and every glow on his body went out. Only when objects share a diffuse, so no other output moved.
3. **A shade is a HUE question on this pair, not a band question.** His shader keeps a surface's own hue in shade; the
   skin's multiplies it by a tinted ramp row (warm on 126 / 255, cool on 0). A single band move fixed a blue-grey mane
   and a lilac cape and broke a cream cape and blonde hair, so the move is gated by the diffuse: a texel that is NOT
   warm (red - blue < 4) moves to 0 (`MaterialBandRemapFilter`'s gate). The first gate took only texels BLUER than red
   and left neutral greys on the warm row -- Aether10's grey-white mane (red - blue 0-3) shaded khaki with peach
   blotches (forward epoch 8). **Histogram red - blue of the texels on the moved bands, split by moved / kept, before
   choosing a gate** (`hueStats.py`-style: it named the mane's 19 000 neutral texels in one run). What remains is the
   RAMP: his card tints a white mane lavender-pink and no skin band does -- swept 0 / 40 / 78 / 100 / 178 / 210 on
   Aether10, the closest within ~8 RGB of his mid-tone, and the skin's ramp ends in a peach transition column on most
   rows, which is where the last peach shows. White trousers stay a little warm; both are measured limitations.
4. **A cape between two wrong answers is a weight SHARE.** On the skin's back-coat chain his cape's panels closed over
   their split (the chain's top links meet at the skin's centre seam); on its torso they kept the gap they are MODELLED
   with, far wider than his card once his own cape chains pull it in. `splitGroups` at 50 / 50 gives his slit near the
   top; 70 / 30 overlapped the panels and closed a cloak's slit. Bracket in game, then interpolate. **And a slit that is
   a V on his card is a share PLUS a push**: the share keeps the slit parallel, so the inner lower links (46 / 47 / 49,
   52 / 53 / 55) are pushed apart at the hem (`VGPushAway`, fade 0.6 -> 1.0) -- which also opens Aether8's coat tails,
   which ride those links. 5 cm left Aether7 and Aether8 narrow; at 8 cm the game agent measured the identity and synth
   capes about 3x his gap at the hem (gap / cape width) while Aether7 and Aether8 matched: the forward direction's last
   open item, handed over.
5. **A part MODELLED splayed out needs a displacement, not a bone.** AetherHeaven's one-sided left back drape (the
   circle emblem, groups 99-104) rests out to his left and the skin's simulated bones swing it to the middle. On his
   outer cape chain, his inner one, or his torso it hung off to his left -- so the merge template has `pushAway` now
   (`GIMIMergeFixerConfig::Component::pushAway`, the component template's `VGPushAway`, one shared
   `VGPushAway::displacement`), and the drape is pulled 13 cm in at its hem. **Try it as a hand edit of the fixed
   `RemapPosition.buf` first**: scaling the drape's vertices by their remapped weight share took minutes and showed the
   idea worked before any C++ was written. Its bones are a SHARE of both his inner cape chains (the merge has
   `splitGroups` now too, `GIMIMergeFixerConfig::Component::splitGroups`): on the left chain alone it twisted with that
   chain in his idle. **The test for "centred" is what shows THROUGH the circle emblem**: on the skin's card the dark
   gap between the legs, on his at 13 cm still the white of his left coat panel -- and at 17 cm it overshot to his
   right and took the crystal pendant onto his right leg, so it stays at 13 with the in-between untried.
6. **A light map toggled against SEVERAL diffuses needs an edit per diffuse** (`GIMIComponentFixerConfig::lightMapPerDiffuse`,
   opt-in). Aether5's hair key binds a grey diffuse beside the SAME light map as the blonde one, and a diffuse-gated band
   move decided from the blonde kept the grey hair on the warm band. Each distinct diffuse an object's section binds now
   gets its own copy of the light map, bound in the branches that bind that diffuse (the variants' own diffuses too).
7. **An eye a shader cannot colour goes on the mesh that can.** The skin's Eye component draws on a plain eye shader
   that turns an elemental eye mod's glowing cyan iris white; his eye groups (0 / 1) on the skin's main HEAD bone glow
   as on his card and ordinary eyes are unchanged. The Eye row is EMPTY, so its fixer still hides the skin's own eye.
8. **In a merged master, a member's textures follow the branch its ib came from** (`GIMIMergeFixer`). A variant without
   eyes borrowed the other variant's eye ib (`pick()` answers with a lone candidate) but read its textures strictly for
   its own branch, found none, and drew the borrowed eyes with the body's atlas -- a garbled iris the game agent missed
   for an epoch. Found only by the synthetic merged master.
9. **When pulling one set of panels changes nothing, throw candidates aside.** The reverse coat's flared hem sat on
   several bone sets at once: side and front pulls each moved their panels 3-7 cm in the buffer and changed nothing the
   agent could see. Moving each candidate set 30 cm sideways in the fixed `RemapPosition.buf` (`dispTest.py`-style)
   showed which sets carry the flare in one reload, and ONE radial pull of every coat group (58-81, 7 cm towards his
   axis) replaced them.

Three things about the in-game loop, all learned the expensive way here:

- **What a part IS decides which bones to try.** Three rounds moved the skin's back-coat chains for a fault that was
  the separate drape beside them; one look at which groups dominate the region (a 5 x 5 grid of the back by dominant
  bone) named it.
- **Judge a drape fix from crops at full size, never a sheet thumbnail**, and put every round's crop in one strip. A
  "narrow slit" read off a small sheet sent the game agent a fix that was not there, and the theory invented for its
  "no change" (a 3DMigoto cache by folder path) was disproved by the agent comparing checksums. Staging each round
  under fresh folder names is still cheap, but it was not the cause.
- **A restored copy of a mod on old hashes needs its hashes updated too** (Aether10 is 4.0: ib `b603af2f` -> 4.3's
  `8ed7c5f0`, draw `609d4578` -> `e9786a5f`); `restore.py` adds the fix calls only, and a copy rebuilt without the hash
  update renders its ORIGINAL shattered on his own card.

Limitations, measured: white cloth and a white mane shade slightly warmer / more neutral, and cream slightly cooler,
than on his card (the ramp, point 3); a mod
drawing an object only through its ib section's `drawindexed = auto` loses that object on the skin. Fixing Aether3 writes
a different number of UNREFERENCED files depending on the folder's name (the `.ini` is identical and undo removes them):
cosmetic, cause not found.

**STOPPED AT THE 10-EPOCH LIMIT IN BOTH DIRECTIONS (2026-10-26) and handed to the maintainer OPEN.** What is open,
and which kind it is:

- *Measured out of reach* (the skin's ramp, point 3): a white mane, white hair and white trousers shade neutral or
  slightly warm where his card tints them lavender-pink; Aether7's cream cape shaded panel slightly cooler.
- *Tuning, not found*: the forward cape slit at 8 cm is about 3x his gap at the hem on the identity and synthetic
  capes and opens high on Aether7 (5 cm was narrow on Aether7 / Aether8); the reverse drape at 13 cm sits a little
  left of his spine (17 cm overshot right).
- *Cause not found*: the reverse coat's back hem -- a navy lining strip down the left panel's outer edge, his trousers
  between the centre and right panels, more ragged tips -- and its front edges' blue lining band; on Aether1 the inner
  face of the back flap behind his left leg shows an orange gradient on the skin card; on HSynthNoBang his bare scalp
  is brown where the skin's is dark red (his own head mesh, probably).

**Read the agent's strips and numbers, not your own single frames**: three times a change that looked right in one
of my shots was measured wrong across the agent's timed series (and once the agent's eye said FIXED where its own
measurement next epoch said 2x).

<br>

## CHANGLI <-> CHANGLINYMPH (WuWa, compiled both ways 2026-10-20/21)

Downloads `Changli/3_7` and `ChangliNymph/3_7` (with `<Name>LiveHashes.json` and `<Name>HashLineage.json`), the reviewed
draft `ChangliRemapDraft.xlsx`, and the registration (Changli at 1.1 / 1.2 / 1.4 -- three mesh generations -- and
ChangliNymph at 2.4). Prototypes: `Tools/Misc/Prototypes/changliNymphFix.py` and `nymphChangliFix.py`, both still the
oracles; port-table generators `changliPortTables.py` and `nymphPortTables.py`. Test folders: `WWMI/ChangliTest`,
`WWMI/ChangliRestored` (the forward's originals repaired to the 3.7 hashes), `WWMI/ChangliNymphTest`,
`WWMI/ChangliNymphRestored`. **In-game audit: forward epoch 7 and reverse epoch 8 (2026-10-26) both found nothing**,
studio and overworld, after the four shader-shaped limits were fixed with game shaders and the camera-near fade was
carried both ways. **Not faults, checked against the original on her own outfit (2026-10-27):** Changli13's mode 0 is
an AUTO mode that lights everything (gold hair, glow, tattoo) whenever her blindfold mesh `baaa6262` is drawn, which
is always in the overworld and never on a studio card -- so overworld mode 0 looks like the last mode and the studio
shows it plain, on Light of Embers exactly as on the skin; and a WuWa shape-key toggle that works only partly in the
overworld is a stale shape-key buffer (START HERE's first row). What this pair taught, every item a field or a finding the next pair can reuse:

* **A slot that draws right in the character menu can cut the part away in the OVERWORLD -- audit there.**
  Both forward epochs passed in the menu; the maintainer then found Changli4's robe missing on the worn skin in the
  overworld, and so was everything of hers the fix drew through the skin's skirt slot (5): her coat, drapes and
  sashes, the identity mod's included. The skin draws that slot with a different pixel shader outside the menu
  (`804a1759` against the menu's `7f639abb`, the same vertex shader), a G-buffer variant patched by RabbitFX, and
  its skirt material discards whatever it is not: a copy of the material's `cb4` with `cb4[84].x = 0` bound for the
  robe's draw brought it back. Textures (`t0`-`t4`, a white `t2`), vertex colours, UVs, the blend, the skeleton,
  the glow and `vb5` were each ruled out by a proven reload first. The fix routes source 5 through the BODY slot
  (`flatClothMask`, Changli's cloth code, at `t1`); the skirt slot is hidden with its bones merged. Two mechanics
  that cost hours: the menu and overworld passes of a slot can share their VERTEX shader, so the template's
  vs-gated passes cannot tell them apart (nor can `o3`: the menu is deferred too), and a pixel-shader tag would
  collide with RabbitFX's `1718.1`. To read a game shader, hunting mode's mark (numpad 3 / 6) writes it to
  `ShaderFixes` -- step in ascending hash order, read each file name, and move every file OUT at once.
* **Prove every reload with a visible change, and give a restored buffer a NEW timestamp.** 3DMigoto kept serving an
  `Index.buf` restored with `cp -p` (the old mtime): two tests in a row read stale geometry. Collapse a small part
  (a wristband's triangles) as the proof, and `touch` every file you put back.
* **A part the character draws as its OWN mesh is outside every remapped section -- her blindfold was.** Changli's
  blindfold is `vb0 baaa6262` and the skin's `646aa163` (597 against 159 vertices, other UVs), so the skin showed its
  white lace under every mod, and Changli6 / 7 / 13's `handling = skip` on `baaa6262` hid nothing. Two config fields:
  `sharedMeshes` binds a recoloured copy of the SKIN's own diffuse (hers cannot be bound: the UVs differ;
  `Tools/Misc/Prototypes/changliNymphBlindfold.py`, a download like any fallback), and the new `meshCounterparts`
  copies every mod section on her mesh's hash onto the skin's (Changli8's `$cover` watcher comes too). Found by a
  log-only overworld dump, an `ib` skip that did NOT hide it (the `ib` changes per frame) and a `vb0` skip that did.
  Two traps: a `this =` texture override never fires on a VANILLA draw under WWMI (only a mod's `CheckTextureOverride`
  runs it) -- bind the register on the mesh's `vb0` section instead; and the game's diffuse is `BC7_UNORM_SRGB`,
  so a preview written as plain RGBA renders washed out -- write through `CppTextureFile`, which pre-corrects the
  gamma. The skin's lace is also semi-transparent (alpha ~150-200), so it stays grey until made opaque.
  The REVERSE is the same two fields the other way (`646aa163 -> baaa6262`; Changli's own diffuse `b53e6c59`
  repainted in the lace's white, folds kept, at `ps-t1` of her pass `7f639abb`). Her texture's alpha tops out at
  127 and is not opacity, so it is left alone. No skin mod hides the blindfold, so the copy was proved on a
  synthetic one (ChangliNymph1 plus a `handling = skip` on `646aa163`).
* **The eyes draw through a SECOND vertex shader in the overworld (`c32a6985`, the menu's is `ceff9a81`), on both
  of Changli's outfits -- and the eye pass listed only the menu's.** Changli6's purple eyes (its alternate-hair
  variant) came out the game's amber outside the menu. Lynae's pair already listed both (tag `3381.615`, shared).
  A red probe at each register on the overworld draw named `ps-t2` the colour; and read the MOD's textures before
  calling a colour wrong -- Changli6's eye for its normal hair IS the game's amber, so only the alternate hair shows it.
* **An outline pass multiplies its `ps-t0` by a per-MATERIAL tint, and the target's tint is not the source's
  (2026-10-24).** Changli9's long hair showed "a second shadow ghost" on the skin: the outline SHELLS of its layered
  strands, showing through the gaps between strands. Changli's own material draws them too, tinted (1, 0.82, 0.83), so
  they read as hair. The skin's hair material tints them (0.55, 0.45, 0.46) and its bangs (0.71, 0.59, 0.59): one ratio
  on every channel. The tint is `vs-cb5` (= `ps-cb2`) rows 23-24, compared between the two characters' outline draws
  of one slot in two menu frame dumps (`--options "dump_cb buf txt"`, ~35 MB). Binding the DIFFUSE there instead
  (the first "fix", a849d576) only turned the ghost dark red. Brightening her outline map by the ratio in linear light
  (×1.829) made the shells pale, and the maintainer still saw the ghost: so her LONG HAIR is kept off the outline
  pass (`plan.at(1).offPasses`), which removes it (`ChangliNymphHairOutlineOff.png`: left column off, right on;
  `ChangliNymphHairFixed.png`). The bangs keep their outline (brightened ×1.4035 until 2026-11-10, when an A/B in game showed
  the gain changed nothing and it went). When a
  user says a ghost is still there after a tint fix, remove the shells; matching the tint is not enough for them. How it was settled, worth reusing: the skeleton reached the outline draw (log), so not geometry; binding
  Changli's own `vs-cb5` / `vs-cb6` there (a hand edit behind a `VK_INSERT` toggle, so both states are shot in ONE
  pose -- the menu camera turns by different amounts after every reload, and the hair sways) cleared it; painting
  rows 23-24 green under BOTH materials showed the same shells at the same width, so only the tint differs
  (`Images/Changli/3_7/ChangliNymphHairOutlineShellGreen.png`, `ChangliNymphHairOutlineTint.png`: left column the
  old build, right the brightened map). Every WuWa pair with an outline pass: compare the two characters' `vs-cb5`
  rows 23-24 per slot. The reverse direction (the skin's diffuse on Changli's brighter tint) is not checked yet.
* **Two characters of one game can have DIFFERENT blend widths.** Changli writes four influences a vertex
  (`R8G8B8A8`), her skin eight; the game reads the blend through the TARGET draw's input layout, so an unconverted
  blend is read across its neighbour's bytes and the whole model draws as giant polygons.
  `WWMIFixerConfig::targetInfluences` widens (forward, 4 -> 8) and NARROWS (reverse, 8 -> 4: each vertex keeps its
  heaviest slots after merging slots that name one bone, weights scaled to the same total; under 1% of the skin's
  vertices use more than four). Check `Blend.buf` size / `Position.buf` count on BOTH identity mods for every pair.
  Since 2026-10-31 the width is a general capability, not WuWa code: `BlendFile::setInfluences` (either direction,
  any weight type, returns the slots kept) and `BlendFile::keepSlots` for an id buffer beside the blend, driven by
  `VGRemapBlendReplace::influences` / `pairedIds` (the edit also writes the new `stride`). `WWMIBlend::widen` /
  `narrow` are gone; a GI or ZZZ pair with different widths sets the same two fields.
* **A mod's older texture hashes are in WWMI-Assets' own git history.** Most Changli mods predate her 2.6 rehash, so
  the fix downloaded the GAME's texture over their art (Changli1: 13 of its roles). WWMI-Assets keeps
  `Components-N t=<hash>.dds`, so a rehash is a git RENAME: `Tools/Misc/Diagnostics/wwmiAssetLineage.py --char <Name>
  [--folder <Skin1>] [--roles <json>]` prints old -> new with the old hash's register usage (the check that the role
  is right), and the rows go into `HashData.cpp` typed by role at an older version. Hash-level evidence, unlike
  pixel correlation; a hash several characters share (`c235c6a7`, 27 of them) is not filed, and an "old" hash whose
  successor is the CURRENT asset hash belongs in the config's roles, not in HashData.
* **A mod may bind its textures from an `.ini` in a SUBFOLDER** (`Textures/textures.ini` on the same draws).
  It is read when it is LINKED to the mesh's (`IniFile::linkedInis`: Changli's `textures.ini` references the mesh's `entei`
  namespace), wherever it is; `WWMITextureFacts::readInisBelow` and the folder searches went on 2026-11-02 (root CLAUDE.md).
* **One texture file, two resource sections: name it by the one a section USES.** Changli1 declares
  `[ResourceTexture19]` on its body diffuse and binds that file only as `[Resource-1]` inside a `$sawpvarA` toggle,
  so taking the first declaration lost the toggle. And the "used" scan must skip this pair's OWN previous fix
  sections, or a re-fix in place reads its last output as the mod's use -- which only a fix-twice comparison
  (pre-flight item 9) catches; the clean A/B undoes first and cannot.
* **A part drawn by a CUT-OUT emissive shader has no counterpart on a lit body shader.** Her 25-vertex chest tattoo
  is cut out of a glow texture's alpha and drawn as a small dark mark; through the skin's body shader the whole quad
  drew as a red rectangle. Proven by commenting out its one draw. It was left out of the plan (`plan` without a row
  drops a component) until 2026-10-25, and is drawn by her own tattoo shader on the skin's body slot now (the
  shader bullet below).
* **Alpha means different things on different shaders.** Measured over both characters' own diffuses: every opaque
  shader keeps diffuse alpha at or below ~120; the skin's two see-through shaders carry it to 255 as opacity. On
  Changli's shaders alpha above her own range LIGHTS the part (a paint test with a flat alpha-255 texture lit the
  dress bright green), so the reverse USED TO clamp the see-through parts' alpha to 117 (ChisaParfait -> Chisa's
  edit). Since 2026-10-25 they are drawn by the skin's own see-through shaders instead (below), which read the alpha
  as opacity, and the clamp is gone.
* **Before calling a part's glow missing, ask whether the TARGET can glow there at all.** Changli's arm feathers
  light from her upper-body detail map's alpha; the skin's body shader showed no input a texture can drive (its
  t3 at alpha 255 everywhere lit nothing) and the skin's own arm has no feathers. That was filed as a limitation and
  is FIXED with her own shader since 2026-10-25 (the shader bullet below) -- the maintainer's rule now is that a
  limitation a game shader can fix is fixed with one.
* **Before calling something a difference, look at the SAME spot on the original.** Changli's base card shows red
  flame streamers by her right hand; four paint tests and four mesh probes showed they are no part of the remapped
  mesh -- and then the skin's own card turned out to show streamers there too. Not a difference; it had been
  written up as a limitation for an hour. (Of the four probes, skipping two scene meshes blanked the whole frame.)
* **What a see-through shader CUTS AWAY, an opaque one draws -- so draw it with the see-through shader
  (2026-10-25).** The skin's fine gold chains are thin quads of a gold line on grey whose alpha is 0; through
  Changli's opaque shaders the grey drew too (dark cords), her sheer dress and shawl drew solid, and ChangliNymph3's
  ALT 6 / ALT 9 opacity steps changed nothing. A texture pad (each cut-away texel takes its neighbour's colour) hid
  the cords for a while and then smeared a mod's 0.2 opacity variant, whose real art sits under the cut-off. Both
  parts now go through the SKIN's own passes (`d5572b1c` dress, `43b49727` shawl, `ChangliNymph{Sheer,Shawl}Shader`
  on `SourceComponent::shader`), with the pad gone. Four things that made that work, all general:
  - **Read how the source's shader makes something see-through before copying a recipe.** Lynae's sheer shirt is an
    alpha BLEND of the base colour over a stencil-marked body; this skin's dress is SCREEN-DOOR: it discards pixels
    whose opacity is under a per-frame noise threshold (the 64 x 64 noise at `t3`) and the game's TAA resolves the
    dither. The Lynae state (blend, stencil split, `after`) drew the dress as shards; the dither pass needs none of it.
  - **A copied pixel shader must match the TARGET draw's vertex shader output signature, register for register.**
    Changli's upper-body vertex shader writes no `COLOR0`, so every input after it landed one register off and the
    dress drew as shards along triangle edges. Compare the input signatures of the two slots' own pixel shaders
    (the comment block 3DMigoto appends) and make the copy fit: the dress's `COLOR0` (0 on every dress vertex) became
    a constant; Changli's tattoo shader got two unused `TEXCOORD4/5` inputs for the skin's body draw.
  - **And its constant buffers' registers.** The tattoo shader keeps its material at `b2` and per-object data at
    `b1`; the skin's body draw has its per-object data at `b2`, so the copy swaps the two registers and the fix binds
    the material at `ps-cb1`. Diff the dumps: the tattoo draw's `cb1` was byte-identical to the body draw's `cb2`.
  - **A whole part drawn by the source's shader can come out wrong when only one effect is missing.** Changli's
    upper body through her own shader on the skin drew dark red: its G-buffer material outputs (a shading-model id
    from per-object data among them) mean something else to the skin's lighting. Her feathers' glow needs only that
    shader's glow, so `SourceComponent::overlay` (new) keeps the skin's shader for the surface and draws hers again at
    equal depth. Three tries to find WHAT to draw: keyed on the detail map's alpha it never fired (the feathers' detail
    alpha is 0); keyed on the DIFFUSE alpha (her emissive is a colour times saturate((alpha - 0.9) / 0.1), so above 230 --
    a first cut-off at 117 lit Changli5's shirt and Changli2's stockings white -- and Changli10's feathers carry 240-255,
    her body 100 -- sample the mod's textures at the part's UVs to find such a key) with all her outputs written, the
    feathers drew BLACK; with only the emissive target written and her base colour there, nothing (it is near black
    on the skin). What matches is the part's own diffuse x2 as emissive -- tuned by counting yellow glow pixels on the
    forearm, card against card (3182 / 4248 against the original's 3176 / 4430). A flat-green `o0` paint test is
    the way to prove such an overlay draws at all before tuning it.
  - **A copied shader's CAMERA-NEAR FADE reads the other character's constants, so it never fades (2026-10-26).** When
    the camera presses into a character in the overworld, the game dithers her out, and each character's shaders take
    that fade from a DIFFERENT place: the skin's from its per-object constants (`cb2[43]`: x > 0 turns it on, y is the
    opacity), Changli's from her draw's MATERIAL constants (upper-body slot `cb4[138].x` flag / `cb4[136].w`
    opacity; the coat's material one component on, `cb4[98].y` / `cb4[97].x`). So on Changli the skin's dress and
    shawl stayed solid and floating while her body faded (her `cb2[43]` is `(0, 1)`), and on the skin her feather glow
    and tattoo did (their material constants come from a menu dump, fade off). The reverse copies now bind the skin's
    material at `b5` and read the fade from her live `b4`; the forward copies take the skin's `cb2[43]` test with the
    skin's own dither, so they discard where its body does. **Find a fade by dumping the constant buffers in the faded
    frame and diffing them against a normal one** (`dump --options "dump_cb buf txt"`, the camera inside her head): the
    rows that move from 1.2 to the fade value and from 0 to 1 name it, and the source shader's discard chain confirms
    which branch reads them. Check every copied shader in the overworld with the camera clipping the character.
  The textures those shaders read beside the mod's (a matcap, the dither noise, a shared detail map) are fallback
  downloads: `ChangliNymphTexture308e6e5e.dds` and `ChangliTexturebb73967a.dds` are NEW files, which 404 from GitHub
  until merged into `master` (test with `AGREMAP_DOWNLOAD_FOLDER` pointed at the checkout). The four shaders are an
  update risk, listed in `remapGrading.rst`. Captured with hunting (RabbitFX parked, `marking_actions` writes
  `<hash>-ps_replace.txt`; the selection steps in ascending hash order and the overlay names the selected hash),
  generated with `Tools/Misc/Diagnostics/wwmiShaderData.py`.
* **Before re-routing a part that "hangs wrong", measure how it is MODELLED.** Two epochs reported her right side
  panel edge-on from the front where the skin's card shows it broad, and three carriers (her right panel, her right
  thigh, her pelvis) changed nothing. The panel's plane normal in the mod's own mesh is along x: both side panels
  are modelled facing SIDEWAYS, and the skin's idle swings the right one to the front while Changli's does not. A
  pose difference, not a row; the mapping went back to the mirror of the left. Two more things it showed: the
  bones the report names may not be the ones that carry the part (the veil's own chain is a fraction of the panel's
  weight -- tally the weights of the vertices in the region first), and a mod that HIDES the component (its
  `drawindexed` commented out) leaves those vertices' ids untouched, which is right, so an unchanged blend there is
  not a missed remap.
* **Some skin mods are WWMI "BETA-2" exports with no merged skeleton** (no `vg_offset` lines): their blend holds
  each component's LOCAL ids. Without `sourceVgMaps` the fixer leaves the `.ini` alone and says so only to a
  logger -- the stats still count it fixed. Set `sourceVgMaps` from the source's `Metadata.json` for every
  direction whose source has mods of that shape.
* **Restored originals for older meshes cannot be made by a hash swap.** Changli 1.1 / 1.2 mods differ from 1.4
  in index windows and bone windows too, so five originals had no reference at 3.7 and were checked for integrity
  only. Say so in the hand-off rather than building an upgrade remap for references.
* **In-game mechanics that cost a round each:** 3DMigoto persists a `global persist` toggle in `d3dx_user.ini` and
  that value OVERRIDES an edit of the `.ini` -- strip the mod's lines there before every reload; GameView's
  `mods <IMP> only` aborts halfway when its journal holds an origin in a deleted scratch folder (use `park` /
  `load` one at a time until it is fixed); and the Claude desktop app steals focus from the game, so every
  reload has to be proven by the picture.

* **A component drawn from the mod's OWN mesh files (2026-10-24).** Changli13 draws its coat from `Meshes/Split`
  through `CommandListOverrideSharedResources.Component5` (its own ib, position and 4-influence blend, ids LOCAL to the
  component's game window, merged into a skeleton of its own at `vg_offset 0`). The remap showed no coat: the blend
  collect paired that blend with the main mesh and skipped it, leaving `vb4` on a resource nothing declared, and every
  addition (merge list, textures) anchors on `run = CommandListOverrideSharedResources`, which that section never
  runs. `WWMIFixer` now finds such a component (`readOwnMeshes`: a `<sharedResourcesList>.<suffix>` list binding an
  ib other than `ResourceIndexBuffer`), anchors the additions on its list too, and binds a blend of its own written in
  the target's LOCAL ids (`writeOwnMeshBlends`: local -> `sourceVgMaps` -> row -> `reverseOfRow`, widened to
  `targetInfluences`; the bytes the BlendRemapper would write, so no compute pass). Only on a target past 256 bones
  (the path with the fix's merge list). Proven by a hand edit first (in game, card against card), then the compiled
  blend byte-identical to the hand-made one. A resource name containing `Blend` gets rewritten by the blend rename,
  hence `ResourceOwnMeshSkin<N>`. The tattoo (`Meshes/Tattoo`, component 7) was dropped by the plan until the
  tattoo got its own shader (2026-10-25); it is carried now like the coat.
* **A RabbitFX glow map another `.ini` sets on the same draw is carried (2026-10-24).** Changli13's
  `Textures/textures.ini` sets `Resource\RabbitFX\GlowMap` per mode (belly flames, arm flames, gold hair) in
  sections on Changli's own draws, which never fire on the skin, so the remap's `run = CommandList\RabbitFX\Run`
  had no glow map: every glow mode drew as mode 0. `readSameDrawInis` now lifts each such line with its `if` /
  `else` chain folded into one condition (`conditionedLines`), into a `CommandList...<N>Glow` list of the fix's
  own run after the texture list; the textures are declared `...RemapRef`. RabbitFX does draw the glow on the
  skin's shaders: all six key-4 modes match Changli's card. A condition naming another file's UNQUALIFIED
  variable would not resolve in the copy; Changli13's are all `$\entei\...` (mod.ini's own namespace).
  **A texture line that file sets under a condition is carried too**, at the register the slot's plan binds that role
  and only on the slot's texture-list pass: Changli13 swaps her body to a break-damaged `C3DBreak.dds` while its
  `$break` is set by a game texture (`c6665890`). That `$break` is textures.ini's own (a file without a namespace
  cannot be named from another), so the fix copies the state behind every unqualified variable a carried condition
  reads (`siblingState`): the [Constants] lines, the [Present] statements and the trigger sections that assign it,
  renamed `$<name><Target>RemapRef`. Proved in game by forcing the flag on in both files and pointing the break
  texture at a colour-rotated copy: both cards switched identically. The mod's OWN coat-hide on break never fires,
  on Changli either (mod.ini's `$break` is never set) -- the mod's bug, left alone.
* **On the refactored fixer (merged from master into `add-miyabi`, 2026-11-06) the three above are API, not fixer
  code.** The own-mesh blend is a fix file whose bytes are `WWMIBlend::componentBlend` (with `WWMIBlend::reverseOf`,
  the same reverse map `writeRemap` writes), bound for Python; the main blend collect skips that blend. The linked
  file's lines are a PARSER answer: `IniParseData::linkedLines` (`RoleFileData::carried`, one `LinkedLine` each: object,
  key or role, condition rendered by `IfPredPart::getIfPredStr`, value, file, linked `.ini`), read in the same
  `roleFilesOf` pass that reads that file's bindings, from a `WWMIParser.carried` collect of `RabbitFX::GlowMapKey`.
  The fixer's `planLinkedLines` builds the `...Glow` lists, and `copyLinkedState` takes the linked file's
  [Constants] / [Present] / key / trigger state from `IniFile::varState` (copies of only the sections that hold it,
  cut to it) and renames its variables with the new graph edit `GraphVarRename` (in the fix's Z3 context) -- where
  master rebuilt them as text. A glow line names the mod.ini's own resource when it declares that file (`ResourceBodyFX`), and
  a renamed variable is lower-cased (`$breakcheck...`; 3DMigoto's names are case-insensitive). The overlay
  (`SourceComponent::overlay`) is a `WWMISections::ShaderDraw` with no fallback and `before` lines binding the mod's
  files, as a mark is.

Open: Changli3 keys its sections on the bone-data buffer only
and is not classified; the overworld was not checked in either direction (the skins were never WORN -- that is the
maintainer's call).

## LYNAE <-> LYNAEPEPPERMINT (WuWa, compiled both ways 2026-10-06)

Downloads `Lynae/3_7` and `LynaePeppermint/3_7` (merged), the reviewed draft `LynaeRemapDraft.xlsx`, and the
registration (Lynae filed at 3.6 with the `vb0` most of her mods carry, `0c33d628`, plus a 3.7 row for the live
`7e400733`; LynaePeppermint at 3.7). Identity mods: `WWMI/LynaeIdentity`, `WWMI/LynaePeppermintIdentity`. What
these steps taught:

* **9 of 14 Lynae mods were exported before 3.7 moved her `vb0`**; every index window, `cb4` and shape-key hash
  of theirs equals the 3.7 dump's, so only `vb0` needs a second row (the ChisaParfait arrangement). Count the
  `vb0`s across the mods on hand before filing a version (`Tools`-less: grep `hash =` in the component sections).
* **A downloaded "Lynae" mod may be built on the skin**: `lynae_klukai_v11` carries LynaePeppermint's `vb0` and
  windows, and is `LynaePeppermint4` now. Classify downloads by hash, not by archive name.
* **The extractor aborted on Lynae herself** (`components CB4 hash mismatch`): one component is also drawn in a
  pass binding the scene's `vs-cb4`. `wwmiExtractDump.py --only <vb0>` drops those draws; see the downloads README.
* **The Lynae identity mod drew three glassy props wrong, and the cause was the SKELETON BINDING, not the props
  (found 2026-10-05).** The ID card on her belt drew opaque white (clear plastic in the game), the chest pin a dark
  ring (silver), the headphone ear cups a flat white dial (an iridescent disc); LynaePeppermint's identity mod and a
  near-vanilla author mod (`Lynae11`) were right. Eliminated first, each by a test: texture bytes, mip chains,
  COLOR1, every other vertex attribute, the props' merged bones, the `vg` windows, shape keys, `vb6`. What found it:
  (1) the dump pair (vanilla vs identity) showed component 6's six passes, of which a special-material layer
  (`b35f6bd4`) lost the pin and most of the card in the modded frame with HOLES in the lining around them -- a
  depth-test failure, not a shading one; (2) a per-pass probe (`ShaderOverride` + `filter_index` on each pass's
  pixel shader, the section stepping aside with `&& ps != N`) broke the props whichever PAIR of passes the mod drew
  while the game drew the rest -- so the mod's draws land at a different depth from the game's; (3) diffing the
  identity `.ini` against `Lynae11`'s found the only relevant difference in `CommandListOverrideSharedResources`.
  `wwmiIdentityMod.py` wrote WWMI Tools 1.3.x's binding (`if vs-cb3 marked -> ExtraMergedSkeleton; if vs-cb4 marked
  -> MergedSkeleton`), and WWMI Tools 1.7.3 writes `if vs-cb4 marked -> main in cb4, extra in cb3; ELIF vs-cb3 marked
  -> MAIN in cb3`. **Lynae has draws whose skeleton is in `vs-cb3` ALONE** (11 in her dump, her early depth passes;
  LynaePeppermint has none, which is the whole asymmetry), and the old form bound the EXTRA skeleton -- the previous
  frame's pose -- there. Those passes wrote depth for last frame's pose, the later passes' equal-depth tests failed
  on every thin layered part, and those parts dropped out. The builder writes the 1.7.3 form now and both identity
  mods are regenerated (only that block changed); the Lynae one is confirmed in game. Count a character's
  cb3-only draws in a dump with
  `ls <dump> | grep -E '^[0-9]{6}-vs-cb[34]=<cb hash>'` grouped by draw. **For step 9 (LynaePeppermint -> Lynae):
  `WWMIFixer`'s `CommandListMergeSlot<N>` has the same two independent `if`s** -- on a cb3-only draw it merges the
  current pose into the EXTRA buffer and binds the extra, so expect this exact symptom on the reverse fix until the
  merge list gains the `elif` (no compiled pair has hit it; check its target's dump for cb3-only draws first).
* **A before/after of a REFLECTIVE part from one frame lies.** The ear cup's look depends on the idle pose's angle
  to the camera, and one turned frame read as "mip chains fix it" -- a conclusion the next series overturned. Take a
  timed series (six shots, two seconds apart, tiled) of the game (`screenshot --original`) and of the mod, and compare
  frames of the same pose.
* **Another session can rebuild the shared `.pyd` under you**: between two turns the installed module went back to
  a `master` build without Lynae (`WWMIBuilder.lynae` missing), and the package stopped importing. Check the `.pyd`'s
  mtime against your last build before trusting a run.

**Steps 5-6 (2026-10-05): `Tools/Misc/Prototypes/lynaePeppermintFix.py`, a pure library config.** Every
`WWMIFixerConfig` field is bound to Python now (`PyWWMIBuilders.cpp`), so a WuWa prototype is a config like the GI
ones. Pairing by geometry (`compGeom.py`-style per-component overlap of the two download folders): 0-4 and 7 one to
one (face and eyes the same mesh), her jacket (5) onto the skin's jacket (6), her props (6) onto the skin's pouch (5).
Tested on all 13 Lynae mods: pre-flight clean against each mod's PRISTINE copy (every dangling / undefined flag was
the author's), and at every vertex a mod keeps at a vanilla position its remapped bone equals the remapped identity
mod's on 98.4-100% (`remapAgree.py` in the session scratchpad: the fix's 16-bit output ids, mod against identity) --
the offline check that caught three of the five faults below before the game did. What the pair found, all in shared
code unless said:
* **A GAME UPDATE CAN RENUMBER A CHARACTER'S SKELETON, AND A MOD'S `vb0` DOES NOT SAY WHICH NUMBERING IT IS IN.**
  Lynae's 3.7 inserted bones: 71 of 360 merged ids moved, mostly by one or two (in component 3 local 26 is 144 at
  3.7 and 145 at 3.6), and 10 of her 13 mods are 3.6-numbered. Reconstructed from Lynae5 (a pre-merged-skeleton mod,
  every component at vanilla positions) against the 3.7 identity mod by WWMI's first-slot rule; nine 3.6 mods agree
  with it on 99.7-99.98%. Lynae11 carries the 3.7 `vb0` over 3.6 ids -- a hash-update tool rewrote the hash and not
  the bones -- so the version is picked by GEOMETRY: `WWMIFixerConfig::skeletonNumberings` +
  `referenceBoneCentroids` score each numbering by the median distance of the mod's vertices to their heaviest
  renumbered bone's centroid (a factor of 1.5-4 on every mod, all right) and read the blend with that version's
  `VGRemapData` row (a 3.6 row now beside the 3.7 one). `sourceVersionByVb0` still picks the hash lookups. This was
  also what the glass-props work had seen as "Lynae11 numbers the pin bones two lower".
* **`writeBlendRemap` (target past 256 bones) took precedence over the legacy lift** and read a pre-merged-skeleton
  mod's LOCAL ids as merged ones: Lynae5's leg drawn as a long stick. It lifts through `sourceVgMaps` first now. No
  pair before had a legacy mod AND a target past 256.
* **`wwmiBlendInfluences` rejected the files' own layout when `$mesh_vertex_count` disagreed with `Position.buf`**
  (Lynae9: 240090 declared, 240078 real) and fell back to 4 influences for an 8-influence mesh -- WWMI's
  `BlendRemapper` got `weights_per_vertex_count = 4` and the body drew as SPIKES on the target while rendering fine on
  her. Found after four wrong guesses (shape-key checksum, dispatch size, shape-keyed positions, custom keys) by
  diffing the fix's generated lists between a working and a broken mod. **Chisa1 has the same mismatch** (108129
  declared, 74835 real, 8 influences), so its Chisa -> ChisaParfait output changed with this and wants a fresh look.
* **Batched shape keys** (newer WWMI Tools: `shapekey_checksum_batch0/1`, `shapekey_dispatch_size_y_original_batch0/1`):
  the checksum keys are remapped like the bare one now, and `shapeKeyDispatchSize` (opt-in; the target's
  `Metadata.json` `dispatch_y`) rewrites the dispatch -- WWMI picks the batch by it and on a mismatch loads too few of
  the mod's offsets. Neither turned out to be Lynae9's spikes, but both are wrong without the fix.
* **A texture the `.ini` declares and the folder lacks is no role candidate** (six Lynae mods name one): the remap
  bound that missing resource on the target. The role takes its fallback download now.
* **The skin has no special-material shader**, so the props' glass / foil passes do not carry: the ID card draws
  opaque, sheer stockings and see-through tops opaque. (This bullet used to call `30ab50e7` her lower-body SHEER pass.
  It is her lower body's OUTLINE: it runs on the outline vertex shader `6a6650a9`, and the white `d63a624a` it reads
  at `ps-t0` is an outline mask -- see the reverse direction below.)
  And looks a mod gets from RabbitFX on Lynae's shaders (Lynae10's suit, Lynae11's lining and stockings) carry only
  partly even with its lines kept (`--keepRabbitFX`): RabbitFX patches the skin's shaders only in part. Both are
  limitations of the pair, not bugs. **...except on her lower body, where it now carries (2026-10-13,
  `SourceComponent::rabbitFX`).** Lynae11's white robotic legs are not her shader's material -- her own lower-body
  shader drawn as a CustomShader on her own draw gives skin-coloured legs, as does parking RabbitFX -- but RabbitFX's
  texture swap: its patched shader takes the mod's `Resource\RabbitFX\*` maps in place of its first texture samples,
  choosing which map replaces which sample from the KIND (`filter_index` 1718.3/.4/.5/.6, by format, squareness and mip
  count) of what is bound at `ps-t0..t3` when `SetTextures` runs. On the skin those registers hold the fix's edits and
  other formats, so the same lines route differently: kept as they were, the legs came out white by ACCIDENT (the mask
  in the normal sample) and the shirt lavender. The fix now keeps the lines on a plan entry with `rabbitFX` and right
  after each `SetTextures` runs a pass-gated list pinning `x187..w187` to what they are on the source's draw -- read off
  what that draw really has at each register: the mod's own `ps-tN` line (unless only a toggle sets it), else its
  `this =` over the game texture there, else the game texture (`gameTags`, read off RabbitFX's own `dump = desc` files).
  **Read the registers, not the roles**: a first version read each role's resource, which for Lynae10 was the map it
  hands RabbitFX (never bound at `t0`), pinned (0,0,0,1) where her draw computes (1,0,0,1), and turned the racing suit
  dark grey. Only her lower body: it lands on the skin's slot 3 with her register order, while her upper body is drawn
  by a different shader on her and its routing does not carry. Written for RabbitFX **8.3.2** (the 1718.6 LOD branch,
  `t3` adjustments); a RabbitFX update can change the rule. In game: Lynae11's legs white (gold seams where hers are
  grey), Lynae10's suit grey with green checks as on her card (closer than without RabbitFX), Lynae8 unchanged.
* **`mods only` parks EVERY other mod, the maintainer's included**, back to wherever the journal says it came from --
  including another session's scratchpad. Load and park one mod at a time (`load` / `park`), and check `mods list`
  after every round: a stale fixed copy left loaded made a whole round of screenshots two Lynae mods at once.

**Steps 9-12, the reverse (`LynaePeppermint -> Lynae`, 2026-10-06): `Tools/Misc/Prototypes/peppermintLynaeFix.py`,
compiled as `data/IniFixData/LynaePeppermint/` + `data/IniParseData/LynaePeppermint/`.** The compiled fix is
A/B-identical to the prototype on all five skin mods (the identity and LynaePeppermint1-4) apart from the copy
preamble, and was checked in game on all five: a full turn, an idle series, a close-up, and every toggle state against
the mod on its own card. What it found:
* **Lynae's props slot is not a cloth slot.** It renders through a special-material (glass / foil) layer, and anything
  drawn there through the ordinary passes barely reaches the G-buffer: in a frame dump, 700 pixels for a whole shirt
  and 137 for her OWN props in the vanilla frame. Six probes aimed elsewhere (`cb3` handling, previous pose, depth
  pre-pass, mask alpha, the glass passes, binding every pass) missed it. So no skin component goes there: her coat (5)
  and her shirt / jacket / shoes (6) both land on Lynae's jacket slot, the second through a generated copy `.ini`.
* **A copy `.ini` on a target past 256 bones needs two template fixes, both behind
  `WWMIFixerConfig::copiesShareSkeleton` (opt-in).** Each `.ini` declares the fix's merged skeleton for itself, and
  only the draws THAT file matches merge into it, so the copy's skeleton was zero for every slot it does not draw. It
  now gets a merge-only section for each such slot (`GIMIFixer::appendedSectionsPerGroup`). And a copy repeating the
  bone-data marker and the shape-key overrides on the game's hashes drew the whole model as giant polygons (found by
  bisecting the copy section by section), so those stay in the mod's own file. Off by default, because
  ChisaParfait -> Chisa makes copies too and its output is confirmed in game: all 36 Chisa / Sanhua regression mods
  are byte-identical with the flag off. **Superseded (2026-11-09):** the pair now draws coat and shirt as further
  sections of the mod's own `.ini` on Lynae's lower-body slot (`sameFileSection`: a copy never fills the shape-keyed
  positions), so no copy is written; the flag and the `copyMerges` step were removed after changing nothing on 107 mods.
* **`Binding.srcComponent` existed in C++ and was never bound to Python**, so no prototype could set it, and the
  audit's first finding -- the coat's outline drawing with the JACKET's diffuse, because the two merged sources' rows
  landed in one list -- was unfixable from Python. Bound now (`Binding(reg, role, srcComponent = -1)`). **When an audit
  item needs a config field, check that the field is bound before deciding the item is a design question.**
* **A pass comment saying "the second inherits" can be wrong.** The eye's second pass `e04f4df8` was listed in the
  slot's passes as inheriting the first's set, but her dump's draw of it SETS `ps-t0`, and to the eye MASK
  (`a506a70d`), not the iris. Only a `-ps-t0=<hash>` file on that draw's own number is evidence.
* **Two black bands down the backs of her thighs were the lower body's OUTLINE.** `30ab50e7` reads an outline mask at
  `ps-t0` (Lynae's own: a flat white, outline everywhere) and the diffuse at `ps-t1`. The skin's thigh carries a thin
  layered overlay (a strip of its lower texture with mask R = 0), and with a full-width outline everywhere the
  overlay's outline shell showed through as solid black. The skin's own outline reads its DIFFUSE at `ps-t0`, so the
  fix binds the diffuse at both registers, and the bands are gone. Ruled out first, each by an in-game variant: the
  mask's R repack, the mask's G code, the normal map, the detail map, and a white `ps-t8`. What settled it was keeping
  the remapped draw off that one pass (`if vs != <its filter_index>` around the `drawindexed`).
* **A back view in the character menu is not repeatable.** The idle pose and the camera's rotation after a reload both
  vary, so one "turn twice" shot lands on a different angle each variant. Take a full turn per variant (eight shots,
  small drags) and compare the frames that show the part. Match the angle on BOTH cards before calling something a
  difference: the skin's own render from behind shows a few tattoo marks where the remap showed the bands.
* **Toggles were driven by editing the variable's `global persist` default in the installed copy**, then a reload.
  LynaePeppermint4's keys are gated on `$ActiveCharacter`, which nothing in the mod sets, and LynaePeppermint3's need
  Ctrl+Numpad1. This reaches every branch whatever the keys do. **The card's intro splash covers the model for about
  30 seconds after a reload**, so wait about 34s before the first shot.
* **`vb6` checked, not changed.** Eight of Lynae's draws read the game's shape-key stream (75828 entries), and two of
  the skin mods have more vertices than that. `zeroShapeKeyStream` stays off, as in the forward direction, because
  the shape keys are retargeted. No planes appeared in any turn or idle series on those two mods.
* **A fixed `.ini` declared its bone-data marker twice** on every target past 256 bones, ChisaParfait -> Chisa included:
  once as the mod's own marker section remapped, and again in the appended skeleton block, under the same name and
  with the same text. 3DMigoto keeps the first and warns about the second, so nothing rendered differently. The WWMI
  template now sets `GIMIFixer::appendedSectionsDropRepeats`, which leaves out an appended section the file already
  declares word for word. Across all 36 Chisa / Sanhua regression mods and the 14 Lynae ones, the only output change
  is that removed repeat (and Lynae5, a pre-merged-skeleton mod with no marker of its own, does not change at all).
* **A SECOND SHADOW BODY, SEEN ONLY WHEN SHE MOVES, WAS THE SKELETON REMAP RUNNING AT THE WRONG TIME (the maintainer's
  report on Lynae1, 2026-10-06).** Running in the overworld, a dark silhouette trailed her legs and back; still, nothing.
  On a target past 256 bones the fix remaps WWMI's merged skeleton itself (`CommandListRemapMergedSkeleton<Fix>`), and
  it ran at the top of EVERY slot's merge list -- before that slot's own window was merged this frame. So a slot's first
  pass skinned its own bones a frame late, its later passes did not, and bones of other slots depended on draw order.
  WWMI's own design binds every draw of a frame one complete skeleton (its `[Present]` snapshot), uniformly a frame
  behind. The fix now runs the remap once a frame, latched on the host's own frame flag: every section sets
  `$object_detected = 1` and the host's `[Present]` resets it with `post`, so the fix's merging sections remap under
  `if $object_detected == 0`, ahead of setting it (`WWMIFixerImpl::latchFrameRemap`, also over the appended hide and
  copy-merge sections, which are rendered outside `groupToStr`). A host whose `[Present]` does not reset the flag keeps
  the per-list remap, since a latch nothing resets would freeze the skeleton. Every changed output line across both
  Lynae directions and ChisaParfait -> Chisa is the latch and nothing else, and `Tools/Misc/Diagnostics/wwmiRemapLatch.py`
  fails on the old output (160 sections) and passes on the new (127). How it was found, in order: the frame dump's
  `vs-cb3` / `vs-cb4` were both ours on every draw (so not the previous-pose ghost of ChisaParfait), vanilla and the
  forward identity mod were clean when TURNED in the menu (turning moves the world matrix, not the bones -- **a ghost of
  bone motion needs the character to RUN**), and a hand edit of the installed `.ini` cleared it in the overworld before
  any code changed. Lynae1 also does not render on Lynae's own outfit at all: it is a 3.6 export whose `vb0` no longer
  matches, so there is no own-character reference for it.
* **THE MOUTH TWITCHES OPEN WHEN THE FACE MOVES (Lynae5, 2026-10-10): THE TWO SKINS NUMBER THEIR SHAPE KEYS
  DIFFERENTLY.** The game drives a character's shape keys -- blinks, mouth shapes, expressions -- by SLOT, and a mod's
  shape-key buffers (`ShapeKeyOffset` = the first entry of each of 128 slots, `ShapeKeyVertexId` uint32 and
  `ShapeKeyVertexOffset` 6 x float16 per entry) are in the SOURCE's numbering. Both skins have 105 game keys, and matched
  by what they move (rest positions of the moved vertices, offsets there) 90 pair one to one -- only 2 at the same index:
  the skin's key 0 is a face-and-eye expression and drove Lynae's eye-only key 0, its blink key 5 drove Lynae's key 5, a
  1188-vertex face expression. Retargeting the checksum and dispatch (already done) only makes WWMI LOAD the mod's
  keys; it says nothing about which is which. `WWMIFixerConfig::shapeKeyOrder` (target slot -> source key, `-1` none)
  writes the three buffers again in the target's order (`<Target>RemapShapeKey*.buf`) and binds the copies in the fix's
  shape-key lists only; slots past the table -- a mod's custom keys, 105+, driven by its own `shapekey_id` lines --
  stay, and a source key no slot takes is kept with zeroed offsets so the `.ini`'s entry counts hold. The tables come
  from `Tools/Misc/Diagnostics/wwmiShapeKeyOrder.py` (both trailing body-key blocks, 91-104, pair by index: their meshes
  differ, so nothing overlaps). A screenshot every 0.7s did not catch the twitch; the data did, and a hand-built
  reorder showed a proper wink where the expression had landed on the mouth. **Any WuWa pair: run the tool before
  trusting the shape keys** -- the skins of one character need not share an order.
* **EYES THAT FLICKER BETWEEN THE MOD'S COLOUR AND THE SKIN'S, FRAME TO FRAME (Lynae5, 2026-10-10): ONE PASS, TWO
  VERTEX SHADERS.** The game draws the eye on the same two pixel shaders (`fa9e4d98`, `e04f4df8`) with EITHER of two
  vertex shaders per pass -- `c32a6985` / `a54621ce` or `ceff9a81` / `5fd6e5bb` -- and which one varies from frame to
  frame (9 of 12 menu frames on one, a few of 16 overworld frames on the other). The texture lists are gated on the
  vertex shader (`passVertexShaders`, so RabbitFX's pixel-shader tags survive), and the forward config listed only the
  first of each: on the other frames both eye lists said `false` and the GAME's eye drew -- violet for red. A menu frame
  dump's log said it in one line (`if vs == 3381.615: false` at the eye draw, `VSSetShader ... hash=ceff9a81`). The
  reverse config already had both; the forward one now does, at the SAME `filter_index` values (`.625` / `.718`: a
  shader holds one across every loaded `.ini`). **Checking a config's shaders against only the TARGET's
  `TextureUsage.json` would not have caught it** -- the second variant was in the SOURCE's; union both skins' and
  every dump's, per pixel shader. A timed series of face crops is the test: one screenshot can land on either variant.
  **The FACE has the same two-shader habit, and the menu never shows it (Lynae4's teardrop tattoo, 2026-10-10):**
  Peppermint's face pass `640fac99` draws with `1c42858c` OR `595d6591`, and every menu dump caught the first -- the
  second appeared in 3 of 7 LOG-ONLY dumps of an overworld close-up (`GameView dump --options "log"`: 3.6 MB, seconds,
  no crash risk, and the draw's `VSSetShader ... hash=` is all the question needs). On those frames the game's face
  drew: Peppermint's blue sparkle in place of the mod's red teardrop. The hand test that settled it before any code:
  replace the face list's `if vs == ...` with `if 1` in the fixed `.ini` (the face's other passes read no `ps-t2`), and
  the teardrop held in every frame. Lynae's own face (`97ce9ee7` on `7c0b4db3`, the reverse's target) now also lists
  `4ce754b5`, the partner Chisa's face pass shows on the same `7c0b4db3` -- inferred, not caught on Lynae; an unused
  entry costs nothing. Every face, eye and hair pass of every WuWa pair should be suspected of this until a series of
  log-only dumps says otherwise.
  **AND THE OTHER WUWA PAIRS (an audit, 2026-10-10).** Chisa <-> ChisaParfait had the same gaps, both ways: the eye
  pass `e04f4df8` also draws on `a54621ce`, the eye pass `275e4ce8` on `2b368968`, ChisaParfait's face `6e25bfc4` on
  `34ba67b2` and Chisa's `ed1c0f8b` on `4ce754b5` -- all added, each at ONE value across every config that tags it
  (`.616`, `.735`, `.736`, `.769`). Proved on Chisa6 with log-only menu dumps: before, one frame of five drew the face on
  `34ba67b2` with every face list `false`; after, the same frame's list said `true` and bound the mod's face. The tool
  for that is a per-draw count over the log: a draw of a component where EVERY one of its lists says `false` is a
  dropped texture (the passes a config leaves alone on purpose are the same in every frame, so compare frames).
  Chisa -> ChisaParfait also never set `shapeKeyDispatchSize` (a batched mod, Chisa14, kept Chisa's 1441 where the
  skin dispatches 1301 -- Lynae9's spikes); set both ways now. **Sanhua kept no shape keys at all** (the defaults:
  `hiddenObjs` hides the overrides, which also comments them out of the mod's OWN text, and `zeroShapeKeyStream`):
  on the target the face never moved, and the mod's own character read the game's offsets by the mod's vertex ids.
  Both Sanhua directions now keep them (`hiddenObjs = {}`, no zero stream, the target's `dispatch_y`: 853 onto the
  Exorcist, 963 onto Sanhua); both skins number their keys identically, so no `shapeKeyOrder`. That needed one
  template change: the shape-key overrides go into ONE file of a multi-file fix whatever the target's bone count
  (they repeated in every copy -- the giant-polygon failure -- and also in ChisaParfait -> Chisa's copies). Seen in
  game for SanhuaExorcist -> Sanhua (SanhuaExorcist1 on her base outfit): the body intact, a blink in a menu series
  where the old fix's face never moved, and the log showing WWMI's ShapeKeyOverrider running on the fix's sections
  with Sanhua's checksum 3175. Sanhua -> SanhuaExorcist is checked offline only (it needs the skin worn).
* **A GREEN SHEER SWEATER ON LYNAE, PINK ON THE SKIN: THE REMAP WAS RIGHT AND THE MOD IS STALE ON ITS OWN
  CHARACTER (Lynae9, 2026-10-11).** Lynae draws her props (6) in four passes, and two of them (`bb718d76`,
  `9a01e7bd`) read the diffuse at `ps-t7` / `ps-t2`, which a mod's `ps-t3` line never reaches; only its `this =`
  on the diffuse's HASH does. Lynae9 overrides `37cdf366`, an OLDER generation of her props diffuse (the game binds
  `c3375aee` at 3.7), so on Lynae today the sweater shows the GAME's green while the mod's own atlas paints it red
  / pink -- which the remap, whose target slot reads one diffuse at `ps-t3`, faithfully shows. Settled in game: the
  UV-gradient probe at `ps-t3` changed nothing on Lynae, and one added `[TextureOverride] hash = c3375aee`,
  `this = ResourceTextureJacket` turned her own sweater red. Two wrong turns first, both worth avoiding: flat-code,
  mask and foil probes on the skin, and an RGB inversion that "fixed" it (the mod's pink is roughly the complement
  of Lynae's green, a coincidence). **Before matching a remap to the original's look, check that the original's
  look is the mod's art** -- the section above on stale texture hashes, and `wwmiTextureFix.py --live`.
  **And with the hashes fixed the two still differed (2026-10-11): rose on Lynae, pale pastel on the skin.**
  Lynae draws her props through a glass layer of FOUR passes, two of which tint by the diffuse; the skin's coat
  slot draws two that mute it under its holographic sheen. Her OWN texture renders alike on both (her identity
  mod's jacket is indistinguishable on the two cards), so a plain grade would break the vanilla look -- the
  difference is in how far a mod STRAYS from her texture. **(`lynaePropsGrade` is DELETED since 2026-10-12 -- see
  "A RAINBOW-RIMMED DRESS" below: the pastel was the hip pouch's foil MATERIAL, and a grade aimed by the diffuse put
  an inverted copy of her foil sweater into Lynae14's new art.)** `lynaePropsGrade` (Lynae -> LynaePeppermint) moved
  every texel of component 6's UV island to `own + 1.5 (mod - own)`, `own` her game texture, downloaded through
  `WWMIFixerConfig::TexEdit::sourceGameRoles` (handed to the filter in `TexEditContext::gameFileOfRole`,
  bound by nothing; both removed 2026-11-10 with nothing left to use them). **1.5, judged on the SLEEVES and over every recolour on hand** -- 2.5, picked on one
  variant, the maintainer called too red. Over the torso the film shows the skin's own warmer skin shading,
  which no strength fixes (the bare belly is warmer too), so judge where the film lies over the black gloves.
  Checked at 1.5 against Lynae on all five of Lynae9's `Ctrl+X` variants (pink, cyan, yellow-green, purple)
  and on Lynae5's GREY recolour, where a push away from her green could overshoot into pink and does not (the
  coat's sheen swamps a low-saturation colour); Lynae5 itself no longer loads on Lynae (pre-3.7 vb0), so it has
  no on-character reference. The violet rim is the skin's shader and stays. Two traps on the way: **a probe `.dds` must keep the source's sRGB-ness** (mine were UNORM,
  so the game read them darker and more saturated -- k = 3 "looked right" for the wrong reason; DX10 header,
  format 29), and **a texture edit can be bound by nothing the mod draws**: Lynae9 binds ONE toggle chain
  (`ResourceTextureJacket`..`D`) in both its jacket (5) and its props (6) sections, the carried-line re-key
  gave each resource ONE role for every component, and the props section's carried chain re-bound the UNEDITED
  file after the fix's list -- the grade would never have shown. The re-key now asks for a role THIS component's
  row binds, through the toggle siblings when the file itself names none; that also moved the jacket's variants
  2-4, which had sat on the skin's DETAIL register since the port. Over 32 WuWa mods of all three pairs the
  re-key changed exactly one file (Lynae9's `.ini`, five lines).
* **"ALL THE CLOTHES BECAME TRANSPARENT" WAS TWO FAULTS, ONE OF THEM DRAW ORDER (Lynae10, 2026-10-11).** Lynae10
  draws a full nude body in her UPPER body (component 3) and a skin-tight suit, helmet, jacket, gloves and legs in her
  LOWER body (4). (1) On LynaePeppermint the skin draws her lower-body slot BEFORE her upper-body slot, with a different
  rasterizer state (a log-only dump's `RSSetState` per draw shows it), and the suit drawn there lost to the body drawn
  after it everywhere -- only raised bits (zipper, straps) poked through, which reads as "transparent". Hiding the body
  draw showed the whole suit; drawing the suit from the UPPER slot's section put it over the skin. So Lynae's lower body
  now goes through the skin's upper-body slot (the two passes read the same four roles at `ps-t0..t3`) and the
  lower-body slot gets the hide section. It is a SECOND SECTION ON THAT DRAW IN THE MOD'S OWN FILE --
  `WWMIFixerConfig::SourceComponent::sameFileSection` -- not a copy `.ini`: the template's copy for a shared slot drew
  nothing, because the shape-key pipeline runs ONCE, in the mod's own file, so a copy's `ResourceShapeKeyedPosition` is
  never filled (any copy of a mod in WWMI's newer shape-key format -- `vb0 = ResourceShapeKeyedPosition`, custom
  shape-key sliders -- has that hole; a mod in the older format draws `ResourcePositionBuffer` and gets its keys from
  the game's stream, which a copy reads too). LynaePeppermint -> Lynae's coat / jacket merge now uses the same flag
  (no copy; its five mods are all older-format, byte-identical but for the moved section), and so do ChisaParfait ->
  Chisa's panel (5) and prop (7) on Chisa's upper / lower body (three mods, the same shape of diff, checked in game on
  the identity and ChisaParfait1). No WWMI pair writes a copy for a shared slot now. 3DMigoto runs two differently named sections that match the same hash and window in one file, which is all
  the copy was for. (2) The suit was then DARK NAVY: the mod's lower mask has `R = 0` on 41% of it, which Lynae's
  lower-body and jacket shaders ignore (her own masks are R = 255 throughout) and the skin's reads as a dark material
  (3% of her own lower mask). `lynaeMaskRedFill` writes R = 255 into both roles; found by changing ONE channel of the
  mod's mask at a time, after flat probes of `ps-t2` and `ps-t4` changed nothing. **Every probe made while the body
  still covered the suit proved nothing** -- three of them; hide the occluder first. Over 34 WuWa mods only the Lynae ->
  LynaePeppermint outputs changed; the identity mod and three others look right through the new slot.
* **BARE LEGS WHERE LYNAE WEARS STOCKINGS: EVERY NON-SKIN MATERIAL CODE (Lynae11, 2026-10-12).** Lynae's lower-body
  shader draws skin-coloured diffuse under EVERY code of the `ps-t2` code map except skin (0) as a stocking, each in its
  own tone (flat probes on her card: 1 sheer grey-white, 2 glossy white, 3 pinkish, 4 bright white); the `ps-t8` "sheer"
  texture is NOT it. LynaePeppermint draws all of them as plain skin. `lynaeSheerBake` (texEdit on `lowerDiffuse`)
  multiplied every flesh-coloured texel under codes 1-4 by that code's MEASURED ratio **(REMOVED 2026-10-12: a
  flesh-colour test is a diffuse classification, which a mod with dark or blue skin defeats -- and nothing but the
  colour separates her stockings from cloth; see "A RAINBOW-RIMMED DRESS")** -- median leg colour on Lynae with
  the code bound flat, over the median on the skin with the code it becomes after `lynaeSkinCodeSwap`, same probe both
  sides. The first version baked code 1 only, tuned by eye (90% desaturation): it left the inner thighs (codes 2-4) bare
  and the rest far too grey-white, and the maintainer called it pale. Even measured, the result is paler than Lynae: her
  shader's view-dependent darkening of the stocking's sides and its gloss cannot be baked. The code map is the mod's own
  `lowerDetail` when it binds one by default, else Lynae's game map -- `TexEditContext::fileOfRole` leaves out a role
  `planToggledRoles` flagged. The see-through skirt panel and the clear ID card stay opaque (an opaque shader cannot
  draw them; the card "pressing into" the skirt was that panel gone solid).
* **LYNAE9 ON PEPPERMINT: BROWN GLOVES, PALE TIGHTS, A GOLD SWEATER -- TWO SHARED-CODE BUGS AND AN sRGB CODE MAP
  (2026-10-12).** (1) **One file, several edited roles.** Lynae9 binds one mask (`TMB`) and one code map (`A.dds`) in
  her lower body (4) AND her jacket (5). `WWMIFixer`'s `editedResourceOf_` / `editedRoleOf_` held ONE edit per
  resource, the last registered, so the jacket's edits overwrote the lower body's: both edited files were written, and
  the lower body's CARRIED lines re-bound the raw mask and code map after the fix's texture list. `editedByRole_` /
  `editedRolesOf_` keep every (resource, role) now. (2) **A toggle chain two roles share.** Her sweater chain
  (`ResourceTextureJacket`..`D`) is her jacket's diffuse and her props' diffuse; the variant loop let the FIRST role
  claim every file, so the props drew four of five variants ungraded. A role of the same KIND (`roleKind`) claims it too
  now; a different kind still does not (the mask-over-diffuse case the rule exists for). (3) **An sRGB code map.**
  `A.dds` is `BC7_UNORM_SRGB`: the shader reads the DECODED value, truncated -- 250 is 243 (material 3), proved on her
  own card (a decoded-and-truncated R8 copy renders identically, 1.4 mean pixel difference; rounding to 244 paled the
  tights, 28.5) -- while the edits wrote the raw bytes to a plain file, material 10. `shaderCodes` decodes first, and
  `lynaeMaskRedFill` decodes an sRGB mask's G / B. Gloves and tights match Lynae after (1) and (3). **What does NOT match,
  and should not be chased:** Lynae's props slot draws four passes in two register layouts, and its two glass passes read
  the diffuse at `ps-t7` (and a holographic foil, `74a761f5`, at `ps-t8`). Lynae9 binds only `ps-t3`, so on Lynae the
  sweater is HER game texture under the foil -- pink in the menu, green in the overworld (the maintainer's "the green
  flashes, then turns red"). A flat colour at `ps-t3` changes nothing there; at `ps-t7` / `ps-t8` it recolours the whole
  sweater. The mod's own art only shows on Peppermint. Found by binding a flat green per register (t0-t8). **The maintainer's
  decision (2026-10-12): the remap keeps the mod's own sweater art; do not bake Lynae's foil pink into it.**
* **A RED SATIN DRESS THAT READS METALLIC ON THE SKIN: LYNAE'S LOWER BODY SHADES BY THE NORMAL MAP'S ALPHA (Lynae14,
  2026-10-12, `Images/Lynae/3_7/Lynae14RedDressShine.png`).** On Lynae the dress is deep satin; on LynaePeppermint it came
  out lighter and flatter, which reads as glossy. Neither the mask (G) nor the material code is it -- flat probes of both
  barely moved it. **Her lower-body shader reads the normal map's ALPHA as a shading band** and the skin's does not: a flat
  grey 120 renders 186 / 173 / 172 / 176 / 185 at alpha 0 / 51 / 72 / 84 / 96, dips to 121 at 102, ramps 148 / 172 / 193
  at 108 / 114 / 120, and from 128 up renders 213 -- exactly what the skin renders at ANY alpha (211). Her own normal maps
  use bands near 48 / 72 / 120 / 176 / 240 (240 most); Lynae14 put its fabric at 102 and its fur at 242. `shadeBandBake`
  (inside `lynaeSheerBake`) scales each lower-diffuse texel, in linear, by the multiplier that lands the skin where she lands
  for its normal alpha (0.88 ... 0.46 at 102 ... 1.0 from 128; the 102 point closed-loop on the dress's own red). Measured on
  the dress: median red 126 before, 113 after, 116 on Lynae; fur stays white. Her extra spec highlights (p99 201 vs 163)
  are the shader's and cannot be baked. **Three wrong turns, in order:** a single ratio from the real dress (confounded by
  shading and box contents), a per-CODE tone curve from flat greys (it greyed the white fur, because the code was the wrong
  key), and the flesh test calling saturated red skin (`G >= 0.55 R` added). What settled it was probing the dress's two
  differing channels (mask G 127 vs 54, normal alpha 102 vs 242) one at a time. **Two copies of one mod loaded at once break
  her card** (both register on the skeleton buffer the skins share) -- load the original-port and the remap one at a time.
  And a 3.6 mod can be seen on her at 3.7 only through a port (`vb0`, the bone renumbering, texture hashes) -- this used a
  scratch `port37.py`; the toggle's saved value in `d3dx_user.ini` overrides an edited default, so make it non-persistent.
* **A RAINBOW-RIMMED DRESS: THE HIP POUCH DRAWS HER PROPS' MATERIALS AS FOIL -- AND NO EDIT MAY BE AIMED BY THE DIFFUSE
  (Lynae14, 2026-10-12).** After the band fix above the maintainer still saw "metallic red", and it was a DIFFERENT
  outfit: their saved toggles (`body = 1`, `skirt = 1`) show a red corset that Lynae14 draws in her PROPS (component 6),
  not the Santa dress in her lower body that had been calibrated. **Compare against the maintainer's saved toggles**
  (`d3dx_user.ini`, and set the port copy's to match -- its key differs by folder), and **find the component first**:
  a flat yellow at the lower diffuse turned the hat and fur yellow and left the corset red. On LynaePeppermint the corset
  was dark red with blue-violet and green rims. Two causes: (1) her props land on the skin's hip pouch, whose shader draws
  material 0-4 of the props code map (`ps-t2`) -- every material her props maps use -- as its holographic foil; its own
  map is flat 0, so the pouch IS that foil. Flat codes 0, 1, 2, 3, 4, 16, 32, 64, 128 and 240 all rimmed; 15 and 255 did
  not, so `lynaePropsPlainCode` moves every material to 15 and keeps the flags. (2) `lynaePropsGrade` pushed the mod's
  props diffuse `1.5x` away from Lynae's own -- her foil sweater -- and Lynae14's corset is new art on those UVs, so
  the extrapolation added an inverted rainbow (the mod's 127/2/14 red came out 28/0/0). It is deleted: **the
  maintainer's rule (2026-10-12) is that no edit is classified or aimed by the diffuse's colour** (a mod may give her
  dark or blue skin), and it was what made Lynae9's sweater "pale pastel" look like a grading problem. Without the
  grade Lynae9's sweater renders paler and peach-pink on the skin (the mod's art through its jacket shader) where the
  graded build drew it deep red-orange; **the maintainer's decision (2026-10-12): keep it as the mod's art.**
  **And its MATERIAL (the maintainer, same day: "cycle the sweaters with X").** X (`$LynaeMD1_THaS`) draws the sweater
  through her props (0, default), her jacket (1) or both (2); Ctrl+X only changes its colour. On Lynae it is a glossy
  see-through holographic film either way; on the skin the props path came out flat and peach, the jacket path matte,
  opaque knit. Lynae marks film with FLAGS in the code map -- her own sweater is props code 16 (flag `0x10`), Lynae14's
  satin corset 0, and Lynae9 paints its jacket sweater 211-226 (flags `0xD`/`0xE`) where her own jacket map uses 0-4.
  So `lynaePropsPlainCode` keeps a code with flag `0x10` (the pouch draws it as its foil) and moves the rest to 15: the
  props path now renders a see-through holographic film, a little olive where hers is pink. **The jacket path has no
  film shader on the skin** -- its film code 49 with its own film mask (A 240, G 96), normal alpha 0 and diffuse alpha
  240 together only turned the knit salmon -- so those draws are ROUTED THROUGH THE POUCH:
  `WWMIFixerConfig::drawReroutes` (new) takes the draws of one source component whose texels, in the MOD's own code
  map under the draw's vertices, mostly carry a flag (`{5, 105, "jacketDetail", 0x10}`), and draws them by a plan entry
  of their own (`105`: slot 5, the jacket's roles on the pouch's registers, `sameFileSection`). Mechanically it is a
  second remap target of component 5's graph with its own rename (`...Reroute105...`), a `drawindexed` filter on each
  copy, and the anchors that find the shared-resource lists by name asking for that name too (`listNames`) -- the
  first build put the additions nowhere because of it, and the carried `ps-t` lines needed the SOURCE component's
  `registerRoles`. A component whose map is the game's, or whose draws carry no flag, is untouched: over the 34-mod
  corpus only Lynae9's `.ini` changed. In game the jacket-path sweater is a glossy see-through film like hers, its rims
  more violet.
  **"The texture looks off" (the maintainer, same day) is the FOIL, not the opacity** -- a pass that made the film
  more see-through (the pouch's own mask values under it) was reverted: on Lynae the sweater's other variants hide the
  bikini. Her jacket and props passes read HER holographic foil, `74a761f5` (oil-slick swirl with sparkles), at
  `ps-t4`; the pouch reads its own pastel one, `00e3f13b`, at `ps-t5` (its passes also inherit `4bee4070`, the same art
  as hers). So `filmFoil` (a fallback download, nothing a mod ships) is bound at the pouch's `ps-t5` for her props and
  the rerouted jacket draws. **What remains is the pouch shader's own violet fresnel** -- every code, mask channel,
  normal alpha and diffuse alpha tried leaves it, so it is not a texture's to fix. `wwmiPassLayout.py` on her and the
  skin's TexDDS dumps (`--starts 274170 301470` / `254433`) is what listed the two foils.
  **And not a constant's either (2026-10-12).** The pouch's pixel shaders (`12fcca8e31aad1f5`, `4470be479e212ca1`) are
  deferred G-buffer writers (`o0`-`o6`); the foil (`t5`) is a MATCAP from the view-space normal, scaled by a strength
  blended between `cb4[119].w` 1 and `cb4[119].z` 4 / `cb4[120].x` 10 and tinted by `cb4[30]` (near white). `cb4` is
  static material data (`a394978d` in dumps a week apart), and a copy bound as `ps-cb4` for her film draws does take
  effect -- `cb4[30]` = red turned the clear ID card red -- yet zeroing the foil strength left the sweater's violet
  exactly as it was, while material 15 removes the violet AND every trace of film (matte knit). So the violet is the
  foil MATERIAL's deferred shading, chosen by the code the shader writes to the G-buffer: nothing this draw binds
  reaches it. The one route left is drawing her film with HER pixel shader (a `[CustomShader]`), whose G-buffer
  output the same lighting pass would then shade as hers. **How the shader code was obtained without restarting the
  game**: hunting on, `marking_mode = skip`; the overlay prints the selected hash at the top left (`PS <hash>:`,
  sorted by hash), so the step was found by tiling that line from every frame, then `num3` wrote the ASM into
  `ShaderFixes` -- moved out at once, since 3DMigoto loads anything there as a replacement on the next reload.
  **AND THE JACKET PATH IS DRAWN WITH HER SHADER NOW (2026-10-12): `DrawReroute::shader`** (since 2026-10-13
  `SourceComponent::shader`, on the reroute's plan entry -- any plan entry may carry one). A reroute may carry a pixel
  shader of its own (HLSL, its constant buffers as 32-bit words, extra lines); the fix writes the `.hlsl` and a
  `R32G32B32A32_FLOAT` `.buf` per buffer beside the mod's buffers, and turns each rerouted `drawindexed` into
  `run = CommandList<Name>Draw<n>`: `if <the plan slot's pass> run = CustomShader<Name>Draw<n> else drawindexed = ...` --
  the slot's OUTLINE pass (`extraPassRegs`) draws it as before, with the slot's own shader. Everything the custom shader
  does not bind is the target draw's (vertex shader, render targets, the plan's textures), so the plan entry `105` is
  HER jacket's register order now (`ps-t0` normal, `t1` mask, `t2` code, `t3` diffuse, `t4` foil) and the shader line
  `ps-t5 = ref ps-t6` hands her shader the character's subsurface ramp (512 x 25), which her pass has at `t5` and the
  pouch's at `t6`. **With a shader the reroute binds the mod's art as the mod wrote it** -- no `texEdits` entry reaches it
  (planTexEdits skips the component, the carried re-key's `editedOf` and `bindLine(..., raw)` keep the raw resource, so
  the mod's `TXX` diffuse toggle still switches). Data: `Lynae/LynaeFilmShader.{h,cpp}` and the prototype's
  `data/lynaeFilmShader.json`, both from `Tools/Misc/Diagnostics/wwmiShaderData.py` (her `cb4` rows 0-135 -- the rows
  her shader declares; rows past those differ dump to dump). **Undo removes the shader file too**: `RemoverConfig::shaderKeys`
  (`vs`/`hs`/`ds`/`gs`/`ps`/`cs`, a value with an extension) are deleted with a fix-block section the way `filename` is,
  and `RemapService::_rememberReferences` counts them so a sibling `.ini`'s undo cannot delete a shader this run just
  wrote. (A `cache_shaders = 1` setup writes a compiled `.bin` beside the `.hlsl`, which no undo knows about.) In game the
  jacket path (X state 1) and "both" (2) match Lynae's sweater; the props path (0) keeps the pouch foil -- her props
  passes are FORWARD translucent (one render target, several glass passes), so a custom shader in the pouch's deferred
  draw cannot be one of them. **Three things that cost a round each**: `[CustomShader]` takes HLSL only (an assembly file,
  or a cached `.bin` beside a stub, renders BLACK); the shader must be captured with every third-party shader mod parked
  (RabbitFX's patched copy decompiles to assembly only, and is not the game's); and her `cb4` must be bound -- the
  pouch's own, which her shader indexes differently, is also black. Every `.ini` of the 34-mod corpus but Lynae9's is
  byte-identical, the prototype matches the compiled fix on Lynae9 / 11 / 14, and a second fix is byte-identical.
  **THE PROPS PATH IS POST-LIGHTING TRANSLUCENCY, AND THE POUCH DRAW CANNOT HOST IT (2026-10-12).** Her props film
  (`ib 27e35645`, first index 301470) is drawn nowhere in the base pass. In `FrameAnalysis-Lynae-2026-10-04-232242` it is
  45/46 (a props-only depth prepass, PS `0f6f8fac` / `2d6d59fe`), 57/58 (film colour into a cleared separate-translucency
  target `b35f6bd4`, PS `bb718d76` / `9a01e7bd`, forward-lit), 59/60 (a partial G-buffer write, `208e7ead` / `0fc42010`)
  and 61 (a fullscreen composite, VS `1bf99472` / PS `282f5808`, film over scene colour where it is in front). Gating
  the MOD's own props draws per pass (`filter_index` on the PS + `if ps != ...` around its `drawindexed`; a
  `ShaderOverride handling = skip` drops only the game's draw and proves nothing) showed that skipping 45/46, 57/58 or
  61 each removes the sweater, while 59/60 barely changes it. **Scene colour is already LIT when 57 runs** (`000056-o0`
  shows the lit character, `000038-o0` a black silhouette), so these are post-lighting passes. Her pass shaders were
  all captured as HLSL with RabbitFX parked (scratchpad `props_orig/`; `e2cb95b2` decompiles to assembly only), and
  her props vertex shaders take the SAME 14 vertex attributes as the pouch's (`fd92e896`), so they run on the pouch
  draw's buffers. A probe replaying 57/58 inside the pouch draw (her VS/PS, her material / light-list buffers from the
  dump, the pouch's view / primitive / bone buffers by slot, the live exposure captured from compute shader `125288e4`'s
  `cs-u0`, and her VS lighting inputs `vs-t0..t4` captured by reference from the menu backdrop's VS `c39a55a1`) drew a
  see-through film without the violet rims, but GREY: it lands before lighting. Doing it properly means drawing after
  lighting, from a per-frame anchor that exists in every scene, with the mesh fetched by vertex ID (no input layout
  there) and the per-object buffers snapshotted with `copy` at the pouch draw. That is where it stopped.
  **So the props path takes HER JACKET's film (the maintainer's choice, 2026-10-12)**: a second reroute,
  `{6, 106, "propsDetail", 0x10}`, drawn with the same `lynaeFilmShader`, plan `106` on her jacket's register order with
  the props roles. Her jacket shader reads the code at `t2.x`, which the props' R8 map has. All three X states now
  render without the violet rims; state 0 is the jacket film, not her pale props glass. Two things it needed, both
  general: **a mod that binds no code map of its own for the role draws with the GAME's** (Lynae9's `A.dds` replaces
  her lower-body and jacket maps, `950acc22` / `6d5f71f9`, and leaves the props on `c49bec43`), so
  `DrawSplit::sourceFlags` (on the PARSER's config since 2026-10-31, `WWMIParserConfig::drawSplits`; the fixer's
  `DrawReroute` only names the split) holds a 256 x 256 block-majority mask of the source's game map, generated by
  `Tools/Misc/Diagnostics/wwmiFlagMask.py` (Lynae9's sweater 75% flagged, every other props draw 0% -- the same
  decision as the full-resolution map). A download cannot be read at parse time, and fetching one there would ignore
  the run's download mode. And **a shader reroute binds the raw DOWNLOAD**, not the texture edit of it
  (`resourceFor` prefers `fallbacks_` for such a component -- the props' `Plain` edit had overwritten
  `resourceOfRole_`). Two reroutes drawn with one shader share its files (keyed by the shader's name), and the
  section names carry the plan id (`CustomShaderLynaeFilm106Draw0`). The corpus found two more mods taking it,
  Lynae8 and Lynae11 (their coat lining): in game both render as before but pink-violet without rims, and on Lynae the
  lining is teal-violet -- that tint is her props pass's, which this option gives up. The same rule
  removed the stocking ratios' flesh test: without it the code-1 ratio turned Lynae14's white fur blue and its gold
  filigree silver (the test had already turned that gold grey-green, `240,216,184` reads as flesh), and her legs share
  code, flags, normal-alpha band and every mask channel with that fur and gold (Lynae14 paints 88% of its atlas code 1),
  so no other texture can aim it either -- the maintainer chose to drop the ratios. Diagnostics, in order: a flat yellow
  per resource to find the slot, then per register (`ps-t2` flat removed the rims), then flat codes.
* **A WAIST THAT SLANTS WHEN SHE SHIFTS HER WEIGHT: SKIRT CHAINS ON THE TARGET'S LEG BONES (Lynae11, 2026-10-12,
  `Images/Lynae/3_7/LynaePepermintHipsSlanted.png`).** The maintainer reported it twice and the first reading (the ID card
  clipping) was the wrong part. Her skirt is chains rooted at the waist (front 229-254, sides 241-263 / 256-301, back
  245-264 / 250-321, centre front 210-212), and the draft had each chain on the skin's nearest bone -- 105 / 107 / 108 / 145
  / 102 / 144, which on the skin's own model carry 0-24% of that spot while her hips (100 / 101) carry 40-73%. So about
  42% of the remapped waistline rode bones that follow the legs. Each link now takes the bone that drives the same spot of
  the skin's own model (nearest skin-identity vertices to the link's own vertices, weight-tallied): 100 / 101 for most,
  the thigh roots 103 / 106 for the lowest front and side links, 104 for 211-212; both rows (3.6 through the renumbering)
  and the draft. **Two checks that did not find it**, both worth knowing: `vgSymmetry.py` (the rows are left/right
  symmetric -- a slant is not always a mirror fault) and a still-frame comparison (her idle cocks the hip either way). The
  table that did: tally a region's bones on the TARGET's own model against the same region of the remapped mod.
  **And her "robotic" legs (code 1, white-grey with silver sides on Lynae) have no counterpart on the skin**: all 14 codes
  the skin's maps use and every mask channel (R 0 / 128, G 0 / 255, B 0, A 255), set on the code-1 texels one at a time,
  left the legs unchanged on LynaePeppermint -- only the diffuse reaches them. The code-1 ratio of `lynaeSheerBake` was
  corrected once by the measured remaining gap (0.788 / 0.872 / 0.949, since removed with the flesh test); the angle-dependent grey sides cannot be baked. **The
  maintainer's decision (2026-10-12): keep the legs as they are -- no baked fake side shading (it would stripe from the side).**
* **A CYAN COAT LINING THAT IS A PINK-RED FILM ON LYNAE: THE CODE IS A MATERIAL ON ONE SKIN AND PLAIN DIFFUSE ON THE
  OTHER (Lynae11, 2026-10-12).** Lynae's coat shader draws material 4 of the jacket's `ps-t2` code map (the lining) as a
  holographic film that renders her cyan lining texture pink-red; LynaePeppermint draws code 4 as plain diffuse, and its
  OWN film is code 49 (material 1, flags 3 -- found by binding Lynae's map with one code rewritten at a time). Two edits:
  `lynaeFilmCode` moves every material-4 code to 49 in `jacketDetail`, and `lynaeFilmBake` multiplies the `jacketDiffuse`
  texels under code 4 by the measured ratio of the two renders, (2.0, 0.89, 0.88). **Code 4 only**: moving code 3 too
  turned the ice charm pink. Code map chosen as for `lynaeSheerBake`. Checked on Lynae11 and the identity mod; over 34
  WuWa mods only Lynae -> LynaePeppermint outputs changed, and the prototype is byte-identical (41 files).
* **A RED-BROWN SKIRT THAT IS BLACK ON LYNAE: A REGISTER THE MOD BINDS ONLY UNDER A TOGGLE (Lynae11, 2026-10-11).**
  Lynae11 binds its own material-code map (`ps-t2 = test1 / test2`) only `if $Pants != 0` and leaves the register to
  the GAME in its default outfit. The texture list bound `test1` unconditionally -- laid out for the pants, it coded the
  default skirt as skin, which LynaePeppermint shades red (a flat cloth code at `ps-t2` turned it black: the probe that
  settled it). `WWMIFixer::planToggledRoles` now finds a role whose resource is bound, in a component's sections, only
  on `if` paths that reach none of that section's draws (and on no register a reaching line binds), and binds the
  SOURCE's own game texture in the list instead, edited like the mod's; the mod's carried conditional lines still bind
  its file in its branches. A resource the mod ALSO binds with `this =` on a hash is exempt -- it is on for every draw
  (Lynae3's body diffuse; the first build without this exemption swapped Lynae3's body to the vanilla texture). Over the
  34-mod corpus it moves Lynae11's code map and Lynae9's hair / bangs (their chain names `$LynaeMD1_TV` 0-3 of a 0-4
  cycle; at 4 Lynae shows her own hair, and now so does the remap). **Lynae11's ID card clipping into the skirt in
  motion is NOT this, and is open**: the card is 100% Lynae bone 247 (its own prop bone, 461 vertices, all fully
  weighted), which the row sends rigidly to LynaePeppermint's pelvis (104) while the skirt rides the skin's swinging
  skirt bones; it predates the routing change (same in the pre-routing build). **Decided (the maintainer, 2026-10-11):
  the card stays on the pelvis.** Mapped to the front skirt bone 105 it slid down and off its belt clip even at rest
  (zoomed A/B on the outfit screen): the skin has NO skirt bone at belt height -- its skirt bones sit at 89-98 cm and the
  card hangs at 106 -- so any skirt bone drags it. A per-vertex blend (clip on the pelvis, lower edge toward the skirt)
  would need machinery the bone-to-bone row cannot express, and was declined. Do not retry the skirt mapping.
* **A WARM FACE ON A COOL, WHITISH BODY: THE TWO SKINS NUMBER SKIN DIFFERENTLY IN THEIR CODE MAPS (Lynae5,
  2026-10-10).** The body's `ps-t2` "detail" texture is not a detail map: it is an 8-bit MATERIAL CODE per texel
  (low four bits a material, high four flags; max 67), the `R8_UNORM` map Chisa's pair met too. Asked by the diffuse
  under each texel, flesh is material **0** on 98% of Lynae's upper and lower body and material **4** on 94% / 82% of
  LynaePeppermint's -- and each uses the other's number for something small (trims, logos). Carried across unchanged,
  the body's skin shaded as cloth: whiter, with grey-lavender shadows, beside a face (a different shader) that stayed
  warm. The original on Lynae and vanilla Peppermint are both warm all over, which is what said "the remap". A hand
  edit (swap 0 and 4, bind the copy) settled it in one round before any code: thigh saturation 0.072 -> 0.110
  (original 0.101). That was `lynaeSkinCodeSwap`, a `texEdit` on `upperDetail` / `lowerDetail` in BOTH directions --
  the swap is its own inverse (gone since 2026-11-09: her own shaders draw those parts on the skin, and an edit
  never reaches a component its own shader draws). NOT on the jacket or props maps: there code 0 is cloth (71% of her
  jacket), so a legend is per SHADER, not per character. **`TextureFile` could not read these at all**: an 8-bit
  single-channel `.dds` (legacy luminance or DX10 `R8_UNORM`) is not something Compressonator loads, so `open()`
  answered "no image" and any edit of such a role did nothing -- it reads them by hand now, as `(v, v, v, 255)`, and
  writes an R8 source back as R8 while the edit leaves it grey. Mods ship these maps in three forms -- R8 `.dds`, a
  `.jpg` (Lynae5, 10, 12, 13; WIC-decoded, lossy but the original renders from the same file) and BC7 (Lynae4's 8192 x
  4096, written back uncompressed at 134 MB, since BCn would move codes). **To render a pre-merged-skeleton 3.6 Lynae
  mod on her own outfit at 3.7** (the A/B this needed), the `vb0` and texture-hash moves are not enough -- it drew as
  giant polygons: each vertex's LOCAL bone id has to go local 3.6 -> merged 3.6 (`lynae36VgMaps`) -> merged 3.7
  (`lynaeRenumbered36To37`) -> local 3.7 (the 3.7 `Metadata.json`'s `vg_map`, a DICT of local -> merged); the
  session's `orig37legacy.py` did it with every influence mapped.
* **LEGS AS POINTY STICKS: A COMPONENT THE MOD HIDES STILL OWNS BONES (Lynae4, 2026-10-10).** Lynae4 draws nothing
  through her components 4-6 -- WWMI Tools writes such a section with `; Draw skipped: No matching custom components
  found` and its shared-resource lists commented out, keeping only `handling = skip` and the window's
  `run = CommandListMergeSkeleton`. Her body's leg vertices are still weighted to bones in those windows. The fix remapped
  the section like any drawing one, but every addition (merge list, blend remap, textures) hangs off the
  `run = CommandListOverrideSharedResources` that is commented out there, so NOTHING was added: the target slot's window
  never reached the fix's skeleton, and every vertex on it skinned against a zero matrix -- both legs tapered to a spike
  at the model's origin, in the menu as much as in the overworld. `readMod` now drops a component whose section skips the
  game's draw and reaches no `draw*` through any `run =` it can resolve (WWMI's own `\WWMIv1\` lists count as not
  drawing, any other unresolved call as drawing), so its slot gets the hide section every undrawn slot gets -- which
  skips the skin's geometry and merges the window. Ten more mods in the corpus have such a section (grep the
  WWMI Tools comment above); across all 55 test mods only those eleven moved. In game, Lynae4 was the broken one;
  Lynae12 (two hidden components) looked the same before and after, its hidden windows' bones apparently unused by the rest. **Tell**: every part of one component (or several) converging on ONE point at her feet.
* **A TOGGLE THAT PUTS A TEXTURE INTO ANOTHER KIND OF SLOT DID NOTHING ON THE REMAP (Lynae3's U, 2026-10-06).** Its
  `$Wish` binds each part's DIFFUSE into `ps-t2`, which Lynae's shaders read as the hair ramp, the body's detail map and
  the bangs' shared texture: on her the gold sheen on the hair goes. The fix carried every mod texture line by the
  TEXTURE's role, so these went to the skin's diffuse register, where the same diffuse already sat -- U changed nothing,
  while the skin reads `ps-t2` exactly as Lynae does on all four parts. `WWMIFixerConfig::carryByRegisterRole` (opt-in,
  on for both Lynae directions) carries a line whose texture KIND differs from its register's role on the source
  (`WWMITextureFacts::registerRoles`) by the REGISTER's role, file unchanged; a register with no role there keeps its
  line. Only Lynae3's four Wish lines moved across all 19 Lynae mods, and in game U now takes the sheen off the remap
  as it does on the original. **To see what an old Lynae mod does on her own outfit**, a 3.6 export has to be made to
  render at 3.7 first: its `vb0`, its bone ids (`lynaeRenumbered36To37`, through Forward / Reverse / VertexVG and the
  `Blend.buf` index bytes) AND its texture override hashes (older -> current per role) -- with only the first two the
  mod's meshes draw with the game's textures and look torn. The session's `orig37.py` / `orig37tex.py` did this and
  are worth lifting into `Tools/` if it is needed again.
* **`wwmiCheckBlendRemap.py` had two gaps, both fixed.** It looked for a file named exactly `Index.buf`, and two
  LynaePeppermint mods name theirs `b41c509e-Component1.buf`, so it now also reads the `.ini`'s `[ResourceIndexBuffer]`.
  And it reported LynaePeppermint3's sheer-cloth `[CustomShader...]` sections as never reaching the blend remapper,
  because it only followed `run =` downward. A custom shader run from inside a remapped section, after that section's
  blend remap, draws on the state it set, so a section now also counts when every section that runs it counts. Proved
  both ways: all five skin mods pass, and a copy with the blend-remap call removed from one section still fails,
  naming that section and the two custom shaders it runs.
* **THE SKIN'S SEE-THROUGH SHIRT IS DRAWN BY THE SKIN'S OWN SHEER PASS, ON LYNAE'S LOWER BODY (LynaePeppermint1,
  2026-10-13).** Her shirt rendered opaque white on Lynae. The skin draws her jacket twice: `efc2690a` (state that,
  in a depth / stencil dump of her preview, draws NOTHING at all) and `0b6e3ef7`, the sheer pass, which writes the
  whole shirt into the G-buffer. Three things make it see-through, each found by a probe that failed without it:
  **(1) it must draw AFTER the body it shows.** It leaves render targets 0, 5 and 6 alone, so they keep the BODY's
  data under the shirt, and the deferred lighting shows that through it. Lynae draws her jacket slot BEFORE her upper
  body (the shirt's depth then rejects the body behind it), and her lower body after both, so component 6 goes
  through her lower-body slot (4), as a second section in the mod's own file (`sameFileSection`). **(2) its stencil
  bit.** It writes ref 14 through write mask `0x8a` (read off the dump: the background's 128 becomes 10, her body's
  14 stays). Every draw of the skin carries the 8 bit (refs 10 / 14) and none of Lynae's does (2 / 6); without it
  the lighting shades the shirt as opaque cloth. **(3) `depth_stencil_state_merge = true`.** Without it, ANY
  depth / stencil line makes 3DMigoto build the state from defaults, and the default `LESS` test under a reversed-Z
  buffer rejects every pixel in front of the body: the shirt vanished. 3DMigoto's `stencil_front` order is
  `<func> <pass op> <depth-fail op> <stencil-fail op>` (probed: `always replace keep keep` works, a replace only in
  the third position does not). It is `SourceComponent::shader` on plan entry 6, with those lines, the skin's
  register order (normal, mask, diffuse, code) plus her noise (`99527ecc`, a NEW download -- nothing of Lynae's
  binds it) and foil (`4bee4070`) as fallback-only roles, and her ramp by `ps-t6 = ref ps-t9` (the same texture,
  data hash `ecfa79d1`). The jacket mask's repack is gone with it (the skin's shader reads the skin's legend), and
  the lower-body outline pass (`30ab50e7`) takes each source's diffuse by `srcComponent`. **A thin line remains at
  the hem over the belly, and the bikini shows a little fainter than on the skin**: the hem line is not the outline
  (suppressing comp 6's outline left it), and the faintness is Lynae's own upper-body shading underneath. Every
  shirt input but the G-buffer under it matches the skin's draw (`cb1` / `cb2` / `cb3` compared). Data:
  `LynaePeppermint/LynaePeppermintSheerShader.{h,cpp}` and the prototype's `data/lynaePeppermintSheerShader.json`
  (`wwmiShaderData.py`, `cb4` rows 0-140). Across the 34-mod corpus only the five LynaePeppermint mods moved;
  prototype and compiled fix are identical on three, and a second fix is byte-identical. **Reading a stencil**:
  `GameView dump --options "dump_rt dump_depth buf txt"` writes each draw's `oD` as `D24_UNORM_S8_UINT`, and the
  top byte of each 32-bit texel (after a 148-byte header) is the stencil.
  **The write masks were read off JPG dumps first, and were wrong (2026-10-13).** `dump_rt_dds` gives every
  target losslessly (`A16B16G16R16F`, `R10G10B10A2`, sRGB `B8G8R8A8`, bitmask, `R16F`, `D24S8`), and the fraction of
  shirt pixels each CHANNEL changes on says the skin's sheer pass writes RT1 and RT2 colour only (2's alpha is the
  shading model, so the BODY's stays), RT3 and RT5 whole, RT0 and RT6 not at all -- `mask[1] = 0x7`,
  `mask[2] = 0x7`, `mask[0] = 0`, `mask[6] = 0` now. **The bikini still shows through fainter than on the skin,
  and that gap is NOT in the G-buffer**: with those masks every target matches the skin's under the shirt, the
  skin's own G-buffer holds no bikini there either (white shirt only, colour after independent of colour before),
  and her deferred lighting pass (`ee3c94cb`, the same shader on both: depth, RT1-3, RT6 and RT5 as inputs, `t5` /
  `t7`-`t9` 1 x 1 placeholders) still renders a plain white shirt over still-unlit skin at draw 63. The see-through
  is composited LATER, in the compute / fullscreen passes that light her skin (draws 66-95 of
  `FrameAnalysis-PepSheerGB`), which a frame dump's `o0` does not show. Ruled out on the way: drawing the upper body
  with her body shader (`ed4fe222`, worse), her `ps-t10` (`308e6e5e`, bound by her lower body and inherited by the
  lighting pass: no change), and stencil bit 2 under the shirt (no change). A probe that counts a slot's passes per
  frame (`$pass = $pass + 1`, reset in `[Present]`) is NOT a way to tell two passes of one vertex shader apart --
  other draws through that shader bump it, and it broke the picture even with Lynae's own shaders.
  **THE SEE-THROUGH IS AN ALPHA BLEND OF THE BASE COLOUR, AND THE DUMPS THAT HID IT WERE SKIPPING HER BODY
  (2026-10-13).** The bikini showed through fainter on Lynae, and every dump of the skin taken after a hunting
  session rendered her skin unlit and her shirt opaque -- vanilla or modded, lossless or not, RabbitFX or not.
  **Cause: hunting's `marking_mode = skip`.** GameView turns hunting ON to take a dump, and the shader still
  selected from the last hunting session -- here her body shader `ed4fe222`, marked to capture it -- is then not
  drawn at all: her body draw wrote no colour and no depth, so the G-buffer under the shirt was empty. **Before
  trusting a dump, check that the draws you study write something** (a draw with zero changed pixels in every
  target is a skipped draw), or take it with `marking_mode = original` for the dump and put `skip` back after.
  With valid dumps her sheer pass's base colour (RT3, the sRGB target) depends on the colour under it while ours
  did not: it ALPHA-BLENDS that target by the opacity it writes in the target's alpha. `blend[3] = ADD SRC_ALPHA
  INV_SRC_ALPHA` and `alpha[3] = ADD ONE ZERO` reproduce it (the same estimate of the factor on her frame and on
  ours, against a known blend), and in game the bikini shows through on LynaePeppermint1 and the identity mod as
  on the skin; LynaePeppermint2 shows it too, a little less, at a different pose; LynaePeppermint4's jacket is
  unchanged. Her other targets are not blended (RT1's correlation with what is under it is geometry -- it is the
  same unblended). The probes on the way that did NOT help, kept for the next one: her body shader on the upper
  body, her `ps-t10` (`308e6e5e`), stencil bit 2 under the shirt, RabbitFX parked.
  **...AND ONLY OVER HER BODY (2026-10-13).** Blended everywhere, the shirt read as too see-through: over the body it
  let through exactly what hers does (the bikini / bare-skin contrast surviving the shirt: 0.249 against 0.244 in the
  base colour, 0.254 against 0.267 lit), but her sheer pass draws NO pixel over the background -- her opaque jacket
  pass draws the shirt there -- while ours made the sleeves and edges a ghostly see-through and showed hair through
  it. Her body marks itself in the stencil; Lynae's does not. Two template fields do it, both default empty:
  `SourceComponent::markLines` redraws a component's draws with `ps = null` under the given lines after each of them
  (Lynae's upper and lower body: `depth_func = equal`, no depth write, stencil bit 1 replaced -- the visible body
  only), and `Shader::passes` draws a shader component once per entry (the shirt: blended with stencil `equal` on
  bit 1, opaque with `not_equal`). **Pick the bit by testing it**: bit 16 blackened the whole body (the lighting
  reads it); bit 1 is set by no draw of either character. Checked in a dump: 28685 shirt pixels over the marked
  body blended, 5856 over background and unmarked surfaces opaque. Every other pair's output is byte-identical
  across the 34-mod corpus.

  **A BLACK COLLAR AND SLEEVES, IN THE OVERWORLD ONLY, WERE A MESH OF LYNAE'S THE MOD DOES NOT REPLACE (2026-10-13).**
  Every check above was in the character menu. In the overworld her neck and upper arms rendered pure black, with
  hard polygon edges, and nothing in the fix caused it: hiding EVERY remapped draw and the stencil marks left a black
  long-sleeved top standing on its own. It is `34c0d81d`, a separate WWMI object of hers (2679 vertices, its own
  skeleton and shape keys) drawn under her shirt, in the overworld and never in the menu. The skin's body is slimmer
  at the neck and arms, so it shows through there. **8 of the 14 Lynae mods skip it themselves** (`FixBlackModel.ini`,
  `[TextureOverrideBlackShirt]`), and a remapped mod was made for another character and does not. The new
  `WWMIFixerConfig::hiddenMeshes` lists such meshes by `vb0` hash and skips each while the mod is enabled (not
  `hiddenObjs`, which comments out the MOD's sections). Found by: per-component hiding in game, then a log-only dump
  (`--options "dump_cb buf"`, 51 MB, with `marking_mode = original`) listing the draws beside hers -- `34c0d81d` sits
  right before her body in both the pre-pass and the G-buffer pass -- then one `handling = skip` by hand. **For any
  WuWa target, collect the hashes her own mods skip** (`handling = skip` with no index window, over every mod of
  hers on disk): that list names her extra meshes before the overworld does. Lynae's also has `957ea5bd` (3 mods; a
  small mesh drawn with her face shaders), not hidden here because nothing showed. Whether LynaePeppermint has such a
  mesh of her own is unchecked: wearing her outfit in the overworld was not done.

  **AND IN THE OVERWORLD YOU COULD SEE THROUGH HER BODY: THE GAME DRAWS HER SLOTS IN A DIFFERENT ORDER THERE
  (2026-10-13).** The maintainer: "you can see through Lynae's body and see her back ponytails; on the original
  you can't". Every check above was in the character menu, where Lynae's upper body (slot 3) draws before her
  jacket slot (slot 4, which carries the shirt). In the overworld slot 4 draws FIRST, so the see-through pass
  blended over whatever was there -- her ponytails, the coat's back panel, the scene -- and her body, drawn after,
  lost the depth test under the shirt. Read off one log-only dump (draw order by vertex shader), then settled by
  dumping `o3` / `oD` at chosen points with 3DMigoto's `dump = dump_rt dds o3` command inside the probe's own
  command lists (75 MB a dump). Three wrong turns worth knowing:
  - **`o0` does not tell passes apart**: the overworld's pre-pass and G-buffer pass bind the SAME `o0`, so a
    "drawn in this pass" record from the pre-pass matched in the G-buffer. `o3` (base colour) is unbound in the
    pre-pass and is the one.
  - **Her upper body is TWO G-buffer draws a pass** (two pixel shaders, different depth-stencil states): where the
    coat already wrote its stencil, the first skips and the second fills. A shirt drawn after the first still had
    the coat's panel under the chest; it has to follow the second.
  - **A mod may draw the upper body as many toggled ranges in ONE section** (LynaePeppermint3: ten), so the count
    goes up once per game draw -- right before the section's cleanup list -- not once per `drawindexed`.
  `WWMIFixerConfig::Shader::after` (`component`, `draws`, `target`, `carried`) does it: on a pass binding the target,
  each side records which drew first; the shirt drawn first is held back (its textures and the game's `ps-t9`
  saved) and made after the upper body's last draw. A pass without the target draws as before, and the records
  reset once a frame on 3DMigoto's `time` (one `[Constants]` of the fix's own). In game: the overworld shows the
  body under the shirt from the front, sides and below, and the menu is unchanged; LynaePeppermint3 / 4 checked
  too. Only the five LynaePeppermint `.ini` files move across the 31-mod corpus. **Lesson for every pair: check a
  see-through or layered part in the OVERWORLD before calling it done** -- draw order is the game's, per scene.

  **AND THE SHIRT WAS STILL TOO SEE-THROUGH: THE SOLID PASS HAD THE SEE-THROUGH PASS'S WRITE MASKS (2026-10-13).**
  The maintainer's two screenshots (`Images/LynaePeppermint/3_7/LynaeShirtBase.png`, `LynaeShirtRemap.png`) show what
  every earlier check missed: on Peppermint the shirt is a white veil with the bikini a faint blue under it, on Lynae
  the bikini came through in full cyan and the shirt's edge past her bust was a translucent band with the sky behind
  it. The solid half of the split drew with the SHARED lines, which carried the see-through pass's render-target
  masks (`mask[0] = 0`, `mask[6] = 0`, RGB only on 1 and 2), so over the background targets 0 and 6 kept the scene
  and the lighting showed it through. The masks now sit in the see-through pass only and the solid pass writes every
  target (`0xf`). An explicit `blend = disable` on both passes, tried first, changed nothing. Measured on the
  Resonator Outfits screen, both cards at the same zoom and a close pose, saturated cyan pixels over the chest:
  Peppermint 4393, before 5989, after 3035 / 3375; the edge band is solid white in the menu and the overworld.
  **The two numbers this note gave earlier (0.249 against 0.244 in the base colour, 0.254 against 0.267 lit) said
  the see-through matched, and it did not**: a contrast over the bikini / skin boundary inside the body cannot see
  pixels that should be opaque. **Compare a see-through part card against card**: select the skin's card and the
  base's on Resonator Outfits (selecting only previews), wait out each card's intro effect (a timed series, keep a
  clean frame) and zoom both the same.

  **AND HER COAT IS SEE-THROUGH TOO: A MOD MAY PAINT A WHOLE GARMENT ONTO IT (2026-10-13).** The maintainer:
  "in LynaePeppermint2, her shirt in the remap is opaque instead of transparent". That mod's shirt is the skin's
  COAT component (5), not her shirt (6) -- hiding component 5 took the shirt with it -- and the coat went through
  Lynae's jacket shader, which draws nothing see-through. The skin draws her coat exactly as her shirt: a solid pass
  (`12fcca8e`), then a see-through one (`4470be47`, vertex shader `fd92e896`) that inherits the shirt's sheer blend
  and depth-stencil state, and the two shaders differ only in the block that computes the blended alpha. Her own
  vanilla frame proves it is used: reading `o3` after each draw (`FrameAnalysis-PepVanilla`, draws 23-26), her solid
  shirt and coat passes leave the body's pixels alone (alpha 255) and the see-through passes then blend over 13450
  (shirt) and 4120 (coat) of them. So the coat now takes the shirt's whole treatment with its own shader
  (`LynaePeppermintSheerCoatShader`, from `wwmiShaderData.py` over `FrameAnalysis-LynaePeppermint-2026-10-04`'s draw
  31, `cb4` rows 0-152): the same two stencil passes, `Shader::after` on the upper body, her noise at `ps-t4` and the
  coat's foil (`00e3f13b`, the new `pouchFoil` fallback) at `ps-t5`; Lynae's jacket slot binds the ramp at `ps-t6`
  already. The coat mask's repack goes with it, as the shirt's did (her shader reads her legend). Card against card,
  LynaePeppermint2's shirt is the skin's veil over the bikini, LynaePeppermint4's jacket turns translucent as on the
  skin, and the identity mod and LynaePeppermint1 / 3 look as before; the overworld front, side and back are right.
  Prototype and compiled identical on all five mods; across the 31-mod corpus only the five LynaePeppermint mods
  move. **Before routing a skin's component through a target shader, list every pass the skin draws that
  component's window with** (`grep -a "^0000NN " log.txt` around the window's `DrawIndexed`): a second pass on the
  same window is a material the target's shader may not have.

  **AND THE COAT'S INSIDE WAS DARK: HER SHIRT AND COAT DRAW TWO-SIDED, LYNAE'S SLOTS CULL (2026-10-13).** The
  maintainer: "the inner texture of the jacket is wrong, there is some black when the original does not". Side-on
  on the outfit cards, the inside of the hanging coat was a dark navy band on Lynae and light cyan on the skin -- in
  the old build too, which an earlier look had written off as the coat's own back panel. Tabulating each draw's
  `RSSetState` pointer in the two vanilla frames says why: three rasterizer states on each skin, and the skin's shirt
  and coat (draws 23-26) share hers with her HAIR and effects, where Lynae's jacket and upper / lower body share hers
  with her FACE and body (Lynae's hair takes the other one). So the skin's garments draw both sides and Lynae's slots
  cull back faces: the coat's inside was never drawn and its far wall showed through. The shaders cannot say this --
  Lynae's jacket shader reads `SV_IsFrontFace` too. Both sheer shaders now carry `rasterizer_state_merge = true` and
  `cull = none`; **without the merge, `cull` alone builds a rasterizer state from defaults** (as
  `depth_stencil_state_merge` does for depth), and the default winding turned every face around -- the whole coat
  came out deep blue. Settled by one hand edit of the fixed `.ini` before any code. **When a part looks wrong from
  one side only, compare the two draws' rasterizer states before the textures** (the log's `RSSetState` pointers,
  grouped by which draws share them).

  **AND A MOD'S HOLOGRAPHIC JACKET PANEL WAS GREY: ITS PART IS THE LOWER BODY, AND ONLY HER LOWER-BODY SHADER HAS
  THE FOIL (2026-10-13).** The maintainer: on LynaePeppermint1 "the top part of the jacket (the shiny part)" had a
  brownish / darkish hue. It was not the coat change it seemed to follow -- the build before it renders it the same
  grey -- and not the coat at all: painting the base colour red in BOTH of the skin's shipped shaders left the panel
  grey, and rendering a frame dump's `o3` after each draw put it in Lynae's lower-body draw. The mod models it on the
  skin's LOWER BODY (component 4). Her lower-body shader (`0a52e215`) reads a holographic foil at `ps-t8`
  (`4bee4070`) and her noise at `ps-t7`; Lynae's has no foil, so every holographic part of that component came out
  flat. Ruled out on the way, each by one test: RabbitFX (parked, the skin's own panel kept its sheen), the
  downloads' formats (identical to the game's), the coat's sheer stencil bit, the shading byte `o2.w` (the shader
  reads it from the game's `cb2[23].w`, 1 on the skin's draws, 0 on Lynae's) and the draw order. **Paint the
  suspect shader before measuring it**: a red `o3` says in one reload which draw a part belongs to, and four rounds
  of measurement had assumed the panel was the coat. The lower body now goes through her own pass, captured with
  hunting (RabbitFX parked) and generated by `wwmiShaderData.py` (`cb4` rows 0-161, the vanilla dump's draw 20):
  her register order, the noise and foil as fallback roles, her body's stencil (ref 14 through `0x8e`) and two-sided
  as her draw is. Its mask repack and skin-code swap are gone with it (her shader reads her legend and codes). Card
  against card the panel has her lilac sheen, and the legs, hips and shorts match her own on the identity mod;
  LynaePeppermint2-4 and the overworld unchanged otherwise.

  **THE FORWARD DIRECTION DRAWS WITH LYNAE'S OWN SHADERS TOO (2026-10-14), AND IT FOUND THAT A CUSTOMSHADER'S
  BINDINGS OUTLIVE IT.** Drawn with the skin's shaders and her textures edited to approximate her, Lynae's parts came
  out as the skin's materials (a pink-violet lining where hers is a teal film, a lime tie, a green sheen on her hair,
  a black skirt gone metallic), so `Lynae -> LynaePeppermint` now reroutes her jacket, hair, bangs, upper and lower body
  through her own pixel shaders (`Lynae{Upper,Lower,Hair,Bangs}Shader`, `LynaeFilmShader` for the jacket), each with
  her draw's culling and nothing blended -- and the STENCIL left as the skin's slot sets it (see the last paragraph). Three things came with it, all in `WWMIFixer`:
  `Shader::registers` (a binding only the shader reads, so a mod that yields to RabbitFX keeps the skin's layout),
  `WWMIFixerConfig::stashRegs` (her lower body reads three game textures the skin's upper-body slot does not hold; they
  are captured off the skin's own lower-body draw, which comes first) and `Shader::yieldToRabbitFX`.
  **`Shader::once` was built and REMOVED the same day**: it drew a slot's second pass as nothing, latched on
  `(frame, o3)`, and at the studio's farthest zoom the game renders the character TWICE into one `o3` -- the visible
  render then showed the skin's own textures (brown hair). A shader with its state spelled out repeats the same pixels
  on a second draw, so nothing needs it.
  **And Lynae8's bare body rendered BLACK on the skin while every texture, constant and vertex input checked out**,
  because 3DMigoto restores a CustomShader's shaders and render state but NOT the resources its section assigns.
  Lynae8's torso skin is component 4 (her lower body, yielding to RabbitFX, so drawn by the skin's own shader) on the
  SAME skin slot as component 3 (her upper body, drawn by her shader); component 3's custom draws left
  `ps-cb4 = <her material constants>` and her `ps-t4` / `ps-t5` bound, and component 4's skin shader shaded with them.
  Every run of a rerouted or marking CustomShader is now wrapped: each `ps-t` / `ps-cb` / `vs-t` / `vs-cb` it assigns
  is saved before (`ResourceShaderBackup<Reg>`) and put back after (`WWMIFixer::restoringRuns`). **The bisect that
  found it, worth reusing**: switch the suspect custom shader off (draw renders right -> it is involved), feed it the
  game's own textures (still wrong -> not the textures), then make it write a LOUD constant (`o3 = 1` there): the black
  parts stayed black, so they were not its pixels at all, and the question became what it leaves behind. Two things
  that cost time first: an `.hlsl` patched for a test needs a positive control (paint everything red) before a negative
  result means anything, and `o2.w` -- the shading byte -- told the two shaders' pixels apart in a frame dump
  (`gbufSplit`-style: group a draw's pixels by their `o2.w` / `o6` values and paint each group).
  **AND 3DMIGOTO'S DECOMPILER WROTE THE WRONG SHADING MODEL INTO EVERY ONE OF THEM (2026-10-15).** An integer bit
  operation on a constant (`bfi ... cb2[23].w`) decompiles as `(uint)cb2[23].w`, a float-to-int CONVERSION of a value
  stored as raw bits -- 1 became 0, and every shader generated from the HLSL wrote G-buffer `o2.w` 12 where her own
  draws write 44. `wwmiShaderData.py` rewrites those casts to `asuint(...)` now; compare `o2.w` of the custom draw
  and of her own in two frame dumps after generating any shader. **Three open items after epoch 4, each bisected and
  none explained:** (1) Lynae14's gold filigree glows brighter on the skin -- the G-buffer it writes now matches her
  own, so the difference is after the draw; (2) Lynae13 with only its pantyhose shows pale blotches at the waist,
  from her jacket shader's matcap FOIL lookup (a constant foil removes them) -- not the texture roles, code map, mip
  chain, normal map, sampler slot, `vb6`, stencil, depth bias or vertex shader (her own `6ffcf365`, captured with
  hunting, changes nothing); (3) LP1's sheer shirt is slightly less frosted. And Lynae11's silver skirt is
  RabbitFX's: with RabbitFX parked both cards match. **Hunting trap that voided two tests:** with
  `marking_actions = ... hlsl asm`, a mark writes TWO files (`-vs_replace.txt` and `-vs.txt`), and the second lands a
  moment later -- watch `ShaderFixes` until it stays empty, or 3DMigoto loads the assembly as a replacement and the
  routes gated on that shader's hash stop firing (the mod falls back to the target's own outfit).
  **AND A CUSTOM SHADER MUST NOT WRITE THE STENCIL OVER BITS ANOTHER PASS ALREADY SET (2026-10-14, epoch 3).** Her own
  shaders were first given "her draw's state": stencil ref 2 through write mask `0xff`, `always replace`. That
  overwrote the bits the SKIN's depth prepass had already written for those pixels, and the deferred lighting reads
  them to decide what is sheer: Lynae9's see-through sweater came out opaque salmon, Lynae14's sheer skirt an opaque
  gown, and Lynae5's headset over the ear vanished. Dropping the stencil lines (the slot's own state stays) fixed all
  three; blend and culling stay. **Two wrong theories came first, and each had config written and built for it
  before the test that refuted it**: "her film is finished by translucent passes the skin's deferred draw cannot host" (a reroute of
  film-coded draws to the skin's shader, `share` thresholds and all -- it helped, because the skin's shader writes
  no stencil), and "her upper body's second pass is a see-through pass" (its shader is the first with a few lines
  changed). Both were reverted. The test that settled it was one hand edit: drop the stencil lines from ONE
  route's custom shader and reload. **When a custom-shader route renders a material wrong and every input matches
  her own draw, try the render state the route ADDS before theorising about passes.** Still open after it: her
  coat's back panel on Lynae5 (dark olive where hers is pale iridescent) and, milder, on the identity mod -- one
  draw, her shader, her foil, her ramp, the mod's textures as the Restored copy binds them, and neither the stencil,
  the blend / cull lines nor the slot's second pass changes it.
  **LYNAE9'S LIME SHORTS WERE THE SLOT'S OUTLINE PASS, NOT ANY SHADER OF HERS (2026-10-15).** Under her skirt the
  shorts rendered lime on the skin's card and dark on hers. Six theories went first, each built on a shot where
  the hair or the camera angle happened to hide the shorts -- most expensively, a per-triangle split of her lower
  body by the `0x80` flag, built, compiled and shot, which "removed" the lime only because the hair covered it,
  and turned her tights pale (the tights carry `0x80` too). It was reverted. What found it: **a low-angle shot
  that shows the part every time** (drag the camera up after turning), then **painting every custom shader a
  different colour** (the lime stayed unpainted, so it was a draw on the slot's own shader), then **one
  `dump_rt jpg` frame dump** (53 MB) and tracking the lime pixels of the dump's FINAL frame back through the
  draws: draw 78 (her body) wrote the shorts dark, and draw 83 -- `f8c96a27`, the skin's upper-body slot's
  OUTLINE pass, where her lower body falls back to the skin's shader -- wrote `o3 = (114, 114, 3)` over them.
  The skin's outline shell of her tights pokes through the shorts, in the outline shader's colour; `t0` does not
  change it, and her own card shows no outline there. `SourceComponent::offPasses` (new) keeps a component's
  draws off the passes it names (`if vs != ...` around each draw, in a list of the fix's own); plan 4 names
  `f8c96a27`. **Probe the pixel where it ends, not where the screenshot was**: the idle pose moves between
  a screenshot and a dump, so map the lime off the dump's own last frame. With the skirt toggled off, the mod's
  tights have gaps where the skirt covers them -- on her card too (holes to the sky): the author cut them away,
  and the remap now shows them exactly as hers does. Drawing that pass with HER outline shaders instead (pixel
  `30ab50e7` and vertex `6a6650a9`, both captured) still filled the gaps olive, so it was dropped. And the
  `0x80` reroute to the skin's shader (plan 104, for the hat brim and shorts) went with it: their lime was this
  pass all along, and the skin's shader drew the satin hat matte.
  **A DOWNLOADED TEXTURE A SHADER READS BY MIP LEVEL MUST CARRY THE GAME'S MIPS -- AND A FRAME DUMP NEVER HAS THEM
  (2026-10-15).** Lynae14's gold filigree glowed on the skin and Lynae13's pantyhose had pale blotches at the waist,
  and both had survived two epochs of bisection: every input matched her own draw. The cause was her holographic
  FOIL (`74a761f5`), a matcap her jacket and lower-body shaders read with `SampleLevel` at a level set by roughness.
  The game's has **10 mips, prefiltered by the game** (a RabbitFX `.dsc` gives the count); 3DMigoto dumps mip 0
  only, so the fix's download had one, and a rough surface got the sharp foil where hers gets a soft pastel -- and the
  mips' ALPHA, which her shader blends toward, is authored per level (168 at mip 0, ~80 at mips 3-5, ~155 at 6-8),
  which no box filter reproduces (a box-filtered chain changed almost nothing). Five such foils are mipped now
  (`74a761f5` for Lynae, and `9934ca23` / `4bee4070` / `00e3f13b`, which the skin's shaders read the same way).
  **How the mips were got**: a temporary mod whose `ShaderOverride` on a draw binding the texture renders each level
  with `Load(int3(xy, level))` into its own `R8G8B8A8_UNORM_SRGB` target and `dump = dds`s it
  (`Tools/Misc/Diagnostics/wwmiMipExtract.py` writes the mod and assembles the DDS; mip 0 came out byte-equal to the
  old download, which is the losslessness check). Three 3DMigoto traps on the way: a resource assigned by `= copy` /
  `= ref` needs its own `[Resource...]` section or the line is silently ignored; a render target with only a
  description is never created (give it a blank `.dds` of the right size and `bind_flags = render_target
  shader_resource`); and `dump = dds <resource>` is what writes DDS, `analyse_options` alone wrote JPG.
  **What found it after everything else had not**: painting intermediates of her shader as flat colour (`o0 = value`,
  `o3 = 0`) on BOTH cards -- on the skin as the route's custom shader, on her card as a `ShaderFixes` replacement of
  her own shader hash -- and walking down the shader until the two pictures differed: the code map and diffuse
  matched, the foil's UV and level matched, the foil SAMPLE did not. That also showed the blotched tights were drawn
  by her JACKET shader (the mod puts them in the jacket component), not the lower-body shader being bisected. The
  replacement trick doubles as the test that the decompiled HLSL itself is right: her own card with it looked as
  with the game's.
  **And her LIGHTING RAMP is hers now.** Her shaders read a 512 x 25 ramp (one row a material) that the game keeps
  in ONE texture (`ecfa79d1`) and refills with the on-screen character's ramp -- `3a40da92` for Lynae, `82550cee` for
  the skin, constant across every dump -- so the `ref ps-t6` / `ref ps-t7` lines that borrowed it off the skin's slot
  handed her shaders the SKIN's ramp (its film row is cream where hers is dark-to-teal). Each direction downloads its
  own (`role ramp` lines, a new `Shader::lines` form resolved like `stash`); LP1's less frosted shirt matched once
  both landed. **And `AGREMAP_DOWNLOAD_FOLDER`** (a `file://` url to a checkout's `Data/Mod Downloads`) runs a fix
  against download files not yet merged into master, so a change to them is verified end to end before the merge.
  Ruled out on the way, each by one in-game A/B, so the next agent need not repeat them: the mod's textures, the
  material cb4, the stashed `t4`-`t6`, the vertex shader, the cleaned texcoords, the stencil (refs 2, 6 and 10 each
  turn the sheer skirt opaque), the samplers, the props veil and the card's lighting. **Lynae14's props component**
  -- its overskirt, a cloth layer, the sleeves, the socks and the hat -- is drawn by her card AFTER lighting as
  translucency (two draws on a separate target, `2d6d59fe` then `0f6f8fac`, then a composite), which the skin's
  frame never runs, so the hat brim's dark grey and the ID card's see-through are not reproduced. Two measurement
  traps: comparing a G-buffer against a dump from an older build, and JPG render targets (linearised, no alpha).
  The Peppermint card replays a paint-splash animation over most captures; take a burst of shots and keep the one
  with the least splash.
  **A RABBITFX MOD, AND WHICH SHADER DRAWS EACH OF ITS PARTS (2026-10-15).** RabbitFX patches the GAME's shaders
  by regex (its `ShaderRegexMain` rewrites the first texture reads to its own slots t60-t65, routed by flags
  `x187`-`w187` it sets from type tags on the textures the draw binds), so it can never patch a custom shader --
  and a precompiled patched shader (`-ps_regex.bin`) does not load as a `CustomShader` either (the part simply
  vanished). Which way each part goes was settled card against card on Lynae8, Lynae10 and Lynae11, the three
  RabbitFX mods: her HAIR and UPPER BODY use her own shaders with the RabbitFX files bound directly (RabbitFX only
  swaps their textures -- Lynae11's tie came out right only this way), and her JACKET and LOWER BODY keep the
  skin's RabbitFX-patched shaders (`Shader::yieldToRabbitFX`), because there RabbitFX changes the material too:
  her jacket's film goes off (Lynae11's lining is pink on her card, and her own film shader drew it teal) and
  Lynae11's robotic legs render as white plastic (her own lower-body shader drew them as skin). Do not try to
  derive RabbitFX's routing from its regex by hand: on her own draws t0, t1 and t3 are unbound and the patch still
  renders colour, which the reading I made could not explain -- test each part in game.
  **SUPERSEDED (2026-10-16): RABBITFX IS CARRIED INSIDE HER SHADERS NOW, AND THE "UNBOUND" REGISTERS WERE THE MOD'S
  OWN FILES.** A `dump = desc` file with no `=hash` in its name is a texture 3DMigoto loaded from a mod, not an empty
  slot -- Lynae11 overrides her t0 / t1 / t3 with its own maps (2048 x 4096, one mip), which RabbitFX does not tag,
  and its log of `SetTextures` in a frame dump of her card says so: `x187 = 0`, `y187 = 0`, `w187 = 1` on her lower
  body. RabbitFX does not route by ROLE: there it reads the mod's LIGHTMAP at her normal-map sample and leaves her
  diffuse alone, which is why "her shader with the files bound by role" drew Lynae11's legs as skin. The yield to
  the skin's shader lost the rest: epoch 6 found Lynae11's waist glow (Skirt=5 / 9), knee bands, thigh film and
  skirts, and Lynae10's belt wrong. Now `Tools/Misc/Diagnostics/wwmiRabbitFXSites.py` runs RabbitFX's own
  `ShaderRegexMain` over a shader's assembly (the game's, or `fxc`'s of the decompiled HLSL -- they agree on her
  lower body except two cut-out reads only the game's has) and prints its sample sites, and
  `wwmiShaderData.py --rabbitfx <sites>` writes the patch's selection into the HLSL: each site samples its own
  texture and the one RabbitFX routes there, and picks by the flags at `IniParams[187]` and which of t60-t65 are
  bound, plus the glow of `CommandList\RabbitFX\Run` (Lynae3's back strips). The fix keeps the mod's RabbitFX
  lines and pins the flags to HER textures' tags on every part her shaders draw (`SourceComponent::rabbitFX`); the
  skin's slot shaders are all RabbitFX-patched, so `SetTextures` binds t60-t65 there. Seen card against card on
  Lynae11 (default, a, s, Skirt=9), Lynae10 (default, b), Lynae3 and Lynae8, 2026-10-16. RabbitFX's menu tweak is gated on its censor key and is not carried.
  **AND A MOD'S OWN TOGGLED `ps-t` LINE ABOVE THE FIX'S TEXTURE LIST IS REPLAYED AFTER IT (2026-10-16).** Lynae3's
  `if $Wish == 1: ps-t2 = <the upper diffuse>` puts a lace pattern on her jacket through her material-code
  register; carried to the top of the remapped section, the fix's texture list rebound `ps-t2` after it.
  `toggledRegLinesBefore` re-emits such lines, with their conditions, at the end of the list.
  **AND THE SKIN'S SHIRT DRAWS ITS OPAQUE PASS WITH HER SOLID SHADER (2026-10-16, `Shader::passPs`).** Away from the
  body the reverse drew the skin's shirt component opaque with its SEE-THROUGH shader, and her lemon earrings,
  necklace and bag strap came out pale and half see-through. Painting the see-through shader's output on both cards
  (a ShaderFixes replacement of `0b6e3ef7` on hers, the fix's `.hlsl` on Lynae's) showed it never touches those
  parts on her card: her solid pass `efc2690a` draws them. `passPs` gives a pass its own HLSL; the opaque pass now
  uses `efc2690a`.
  **EPOCH 7 (2026-10-16) FOUND TWO MORE, BOTH FIXED.** *A one-variant texture toggle*: Lynae3 replaces its hair
  block's textures only `if $Hairs == 1`, in sections named `[TextureOverrideX]` / `[TextureOverrideXX]`, and at
  `$Hairs = 0` her loose hair draws with the GAME's. `readConditionalBindings` only looked at sections named
  `TextureOverrideTexture*` and only at toggles of two or more files, so the fix bound the block's textures always and
  the loose hair's bun came out lime and teal. It now takes any texture override that is not a mesh section, treats one
  `this` under a condition other than `$object_detected` as a toggle (`singleToggled_`), plans the role's game texture
  (`planSingleToggles`) and puts it first in the role's copied list. One trap on the way: `IfPredPart::getTestStr()`
  keeps the line's newline, so the first build compared `"$object_detected\n"` against `"$object_detected"` and turned
  every `if $object_detected` override into a list. *The lower body's outline*: `offPasses` had taken ALL of her lower
  body off the skin's upper-body outline pass (`f8c96a27`) for Lynae9's lime tights -- but Lynae2's torn top is dark on
  her own card only through the outline shell of the fabric under the skin (a per-draw RT diff of her card put the dark
  patches on her lower-body OUTLINE pass `30ab50e7`, not on the body pass), so the remap drew it pale and see-through.
  Only the draws her code map flags `0x80` (Lynae9's tights and shorts) stay off the pass now, rerouted to plan 104 (a
  twin of plan 4 with `offPasses`). Two wrong suspects first, each cleared by an in-game build: stale RabbitFX
  bindings at `t60..t65` (nulled, no change) and the flat-mask fallback (`flatFallsBackToSource` swaps Lynae2's flat
  lower mask for her game mask; binding the mod's flat mask instead changed nothing visible, and since it moved 13
  mods' bindings for no proven gain it was reverted -- ship only the change a fault needs). **When a part regresses between epochs, line up its shots
  from every epoch first** (`*_<tag>R_<column>.png` are all kept): Lynae2 had lightened in two steps, which pointed at
  a pass rather than a shader input.
  **EPOCH 8 (2026-10-17): no regressions, and two dead ends worth not repeating.** *The film foil's mip level*: forcing
  the hip-pouch film draws (plans 105 / 106) to read her foil at mip 0 changed nothing on Lynae11's belt flap, which
  stays dark / red -- her props film is the props limitation, not a sampling fault. *Handing her shaders her own light
  direction*: a `vs-cb6` built from the skin's material buffer with her angle rows moved in looked like it made Lynae1's
  sheer bra see-through on one shot; repeated twice per condition it SHREDDED the cups and broke the arm's shading
  (the skin's vertex shaders read other rows of that buffer too). **Repeat a promising single shot before building on
  it** -- the one good-looking frame was the breakage. Lynae9's top is her props film too (a paint of plan 106 alone
  covers it). What is left after epoch 8 is written as limitations: small colour shifts (tie, a holographic coat panel,
  a metal bell, a sheer bra from below) and her props film parts.
  **Over the BODY it is a stated limit now (2026-10-16, `remapGrading.rst`)**: LPIdentity's
  necklace stones and LP2's strap, bow and starfish stay paler on Lynae's card. On HER card those parts are drawn
  by the see-through passes only (`0b6e3ef7` shirt, `4470be47` coat -- a per-draw RT diff shows her solid passes
  `efc2690a` / `12fcca8e` touch nothing over the body), so the reverse already uses the right shader there. What
  was measured, so nobody repeats it: frame dumps with the pass's output painted into RT3 (`dump_rt jpg`, both
  cards, the fix's `.hlsl` and a ShaderFixes copy of the game's shader edited alike) give the SAME `o3.w` and the
  SAME `o3.rgb` on both cards; `ps-cb0..cb4` agree where the shader reads them; the textures are the same downloads
  (LP2 replaces only the foil). The one input that differs is `TEXCOORD1.xy` / `TEXCOORD4.x`: a LIGHT DIRECTION each
  vertex shader builds from its own material buffer `vs-cb6` -- the skin's VS (`fd92e896`) reads `cb6[86..90]`
  (flag 0, so a default 45 degrees), Lynae's (`343a49bd`) reads `cb6[95..99]` (flag 1, 15 degrees plus
  `cb2[32].z`). Binding the custom draws a `vs-cb6` with the skin's values at Lynae's offsets changed nothing
  visible, and so did the same swap the other way round for the forward direction's tie (item 20). Alpha-blending
  RT1 and RT2 too (the fix overwrites them) was marginal. What is left is how Lynae's frame lights the
  see-through G-buffer. Two traps from this hunt: a lit in-game paint misreads values (a `v5.y` that is identical
  on both cards looked different under the two cards' lighting -- dump the RT instead), and a VS left SELECTED by
  hunting is skipped in every later dump (`SKIPPED DUE TO HUNTING` in the dump's log; see the memory note on
  `marking_mode`).
  The props translucency
  (Lynae14's hat brim, overskirt and sleeves, every mod's ID card) is a stated limit in `remapGrading.rst`: her
  card draws that component in a forward translucency pass (`bb718d76` / `9a01e7bd`, a 3-D light volume and seven
  constant buffers) the skin's frame never schedules, and the skin's own see-through pass blends only over a
  body, so a brim against the sky cannot be reproduced; drawing her props only in that see-through pass made them
  vanish over the background, and stencil-splitting the two pouch passes left them looking as before.

<br>

## A DOWNLOADED INDEX BUFFER OVER THE MOD'S VERTICES: "jagged polygons", "shards", "triangles everywhere" (2026-10-10/12)

**Read this before chasing vertex groups for a report of jagged, torn or stretched triangles.** The first report
("FischlHighness looks slightly jagged") had a clean blend table, and the cause was a whole drawn object coming
from the GAME's index buffer: the parser saw an object the mod does not draw, registered the game's `ib` as a
download, and the fix drew it over the mod's own vertices -- whose order the game's indices do not match. An
audit then found the same bug in six shapes. All are fixed on every GI template (branch
`fix-fischl-undrawn-dress`, 2026-10-10/12), and each has a synthetic repro in the 2026-10-10 audit:

| Mod shape | What went wrong | Where it is handled now |
| --- | --- | --- |
| an object the mod has no section for, ib skipped | game ib downloaded and drawn (Fischl -> FischlHighness: the dress) | `GIMICharParser::dropUndrawnObjDownloads`, `GIMIComponentParser::findUndrawnSlots` |
| the skip sits in `CommandList<Char>IB` (every merged master) | the skip test read only the ib section's own lines | both read `handling` through `run =`, any branch (`GraphCollect::rowsOf` over `IniFile::sectionGraph`) |
| a variant that only says `handling = skip` | `drawindexed = auto` filled into the skip branch (Ayaka9/10: shards in 4 of 7) | the classic draw fill skips a `handling = skip` part |
| a variant that switches the mod off (`$vision`, a vanilla variant) | the target's own model drawn with the source's ib (ShenheFrostFlower, CherryHutao5) | `dropUnneededObjDownloads`: Z3 keeps an ib download only if some state draws without the mod's ib |
| a skin slot drawn in some variants, skipped in others | the merge used the download for EVERY branch | `GIMIMergeFixer` drops downloads from a slot's ib list when the mod has its own |
| a state the component fixer never split | an EMPTY split ib bound before `drawindexed = auto` | bound as `ib = null` (`nullDownloadSplits_`) |
| one object's section in a SIBLING `.ini` | vanilla copies and the game's buffers on the target's hashes | the file that binds the buffers ADOPTS the section (`GIMITemplateParser::adoptSection`) |

**The check that names it without the game:** `Tools/Misc/Diagnostics/checkUndrawnDL.py <fixed folder>` -- every
remapped draw that can use a `Resource...RemapDL` ib in a file whose mod skips its own. It reports the pre-fix
Fischl output and passes the fixed one. Its `GAME` lines are paths it cannot correlate across sections (a
`$swapvar` set in one section and tested in another); read those by hand before believing them.

**And when the report is GREEN instead of shards, check the fix call exists before anything else.** A merged
master whose object section is nothing but `run = CommandList<Obj>`, with the draw left on the shared ib section
(`moveDrawIndexed` off), got NO `NNFix` at all until 2026-10-11 -- `RegDelimitedAdd` placed only at entry nodes,
and that path ends at a call's exit. CherryHutao5 on Hu Tao was neon green in every variant; 24 of 245 sweep mods
had the same gap. The first fix of it then put a SECOND `ORFix` after draws that already had one (Ayaka9's bra),
which `bareFixCalls.py` catches. See "The fix libraries are involutions" below.

**A mod that is green on its OWN outfit card but right on the remap target is not the remap.** Most older mods
never call `NNFix` themselves and predate GI 6.x; the remap only fixes its own copy. Prove it once per round with a
control: undo one mod's fix (`--undo`) and its own card stays green while the target cards go vanilla.

## AN IN-GAME ROUND OVER MANY MODS: the loop that worked for 23 (2026-10-12)

Grouped by remap TARGET outfit, one shop page per group, about two minutes a mod:

1. **Re-fix every live mod with the build under test first** (`FixRaidenBoss7.py -s <folder>`), then `cmp` one
   fixed `.ini` against the verified sweep output -- the game must show the build you measured.
2. **Journal your own folder moves** (Overview habit 114). Park the user's loaded mod of the same character
   while testing, so two mods do not draw over one hash.
3. **Verify the page by its TITLE before every capture**: crop the outfit name (view `1420,720` to `1860,830`)
   after each arrow click. The arrows step one outfit at a time and the order is not alphabetical; three
   captures in this round were taken on the wrong page and looked plausible.
4. **Capture both cards in one script** (reload, wait for the warning overlay to clear, click base card, shoot,
   click skin card, shoot, paste side by side). The overlay with ~30 mods loaded takes up to five minutes to
   clear; a page with three cards (Jean) needs the third card's position.
5. **Judge the remap TARGET card**; the mod's own card is the control and may be green (above).
6. **Use `compare`** (mods vs F9 in the same frame) where the remapped model looks like the vanilla one -- it
   showed LumineHeavenSynth drawing on Lumine when the two cards alone could not.
7. **Finish with a restore and a `diff` of `Mods` against the listing taken before the first move.**

## START HERE: which kind of remap request is this (2026-09-20)

This file is long and its sections were written in the order they were learned, not in the order
you need them. Find your request below, read those sections, and skip the rest until something
surprises you.

| the request | read, in this order |
| --- | --- |
| **WuWa: a SHAPE-KEY toggle (breast size, a body morph) works in the character studio and only PARTLY in the overworld** -- one part grows, the clothing over it does not, and it clips | Not the remap. 3DMigoto sizes the game's shape-key buffer (`override_vertex_count = $mesh_vertex_count` on its hash) only when the game CREATES it; the overworld character keeps a buffer made before the mod was loaded, at the old mod's or the skin's own vertex count, so every mod vertex past it gets no shape-key offset. The studio spawns a fresh preview each time, so it looks right there. Switch party member and back (or move to a new area), then judge. Changli4 on ChangliNymph, 2026-10-27: the buffer held the skin's 64,753 vertices, the open vest (ids 63,722-73,854) stayed unmorphed; after a swap all 85,364 moved. Measured by `dump = ResourceShapeKeyedPosition buf` in the remapped section against `Position.buf`. **After loading or swapping a WuWa mod, swap characters before every overworld shot** |
| **"add the remap for X -> Y"**, and X and Y are ordinary GI characters | "THE MAINTAINER'S REMAP PIPELINE" above for the order of the whole job and "THE AUDIT GATE" after each prototype and port, then "The loop changed" (prototype, then port), then "Start here: adding a character, in order", then "Most characters are two short files". **Pick the shape from the HASH and INDEX tables, never from the character's name** --- Arlecchino remaps onto a boss and is not the Raiden shape |
| the target is a **skin of several components** (every GI character from Bennett on) | "Recipe: a classic-shape mod onto a multi-component skin", then [Vertex Group Remaps](../VGRemaps/CLAUDE.md)'s recipe. The reverse direction (several components onto one mesh) is "The reverse direction is COMPILED TOO" |
| a **WuWa** pair | "The next WuWa pair: what a config needs, and how the loop runs", then "WUWA IS COMPILED". A WuWa character is ONE mesh of draw slots on a merged skeleton --- one fix row for the pair, not one per component |
| **"the model is warped / kinked / stretched in game"** | [Vertex Group Remaps](../VGRemaps/CLAUDE.md): an unmapped source group becomes a NEGATIVE bone index, and `overrideVgRemap.py --dump` names them. Then "When the blend IS remapped and the model still kinks" |
| **a texture symptom** --- a hue over everything, one part wearing another's art, blank white, flat green, a whole skin black | "A CARRIED LINE OF NO KNOWN ROLE ON A REGISTER THE PLAN BINDS" for the last one (read the remapped section in execution order first), "A `TextureOverride` BINDS REGISTERS ONLY FOR THE DRAW ITS HASH MATCHES" (parse the mod's own sections into a per-slot table before reasoning), "A REMAPPED SECTION MAY BIND ONLY WHAT THE TARGET'S SLOT BINDS", "THE FIX LIBRARIES ARE INVOLUTIONS", "WuWa triage: what the in-game symptom says", and "WHEN THE SYMPTOM IS ON A TEXTURE, CROP THE UV ISLAND AND LOOK AT IT" |
| **"it works on one mod and not another"** | "Triage: a merged mod that works on one variant and not the others", "FIXING A MERGED MASTER", "A MERGED MOD'S DISABLED VARIANTS CARRY STALE HASHES", and "CHOOSING TEST MODS: VARY THE STRUCTURE, NOT THE CHARACTER" |
| **"a part is missing / still the skin's own"** | "A TARGET COMPONENT NOTHING IS REMAPPED ONTO STILL DRAWS THE SKIN'S OWN GEOMETRY", "A TARGET OBJECT SEVERAL COMPONENTS MERGE ONTO IS NOT ONE DRAW", "A mod that is MISSING a whole component" |
| **"a part clips / hangs wrong / leans"** --- hair, a cape, a tail, anything that hangs | "THREE FAULTS STACKED ON ONE BRAID" and the FAULT 4-6 sections after it, in order. **First ask whether the part's REST pose is already inside the body**: Citlali's braids are modelled 4-11 cm inside hers and her own bones carry them out, so the remap is not what put them there and a displacement is standing in for a bone. Then: which KIND of fault (carrier / component / weighting / `pushAway`), measure clearance in 3-D *and* per narrow x bin (neither alone is enough), and remember a push has TWO ends --- what it clears at the bottom and what its root is driven into at the top |
| **an undo left something behind** | "Undo is only as complete as what the fix wrote INSIDE its block" |
| **"in game it looks exactly like the target's own model"** -- the fix seems not to have loaded | DUMP A FRAME AND GREP ITS LOG before touching code ([Overview](../Overview/CLAUDE.md)'s habit 73): it says which of your sections fired, whether the skip took and what drew. On CharlotteHurlock it showed a merge whose members never drew -- "CHARLOTTE <-> CHARLOTTEHURLOCK", point 4 |
| a mod with **no mesh sections** (a texture-only recolour, a toggle or help-menu `.ini`), or a **`namespace_merge.py`** merge (`Master<Char>.ini` + every key under `if $\<Char>\Master\swapvar`) | "A RECOLOUR BY TEXTURE HASH ALONE, ON EVERY GI TEMPLATE" (the decision table for which files draw the source's model and which keep only their own sections), "CHARLOTTE <-> CHARLOTTEHURLOCK", point 5, then "A NAMESPACE-MERGED MOD WRITES EVERYTHING INSIDE ONE `if`". A watcher file gets only its own sections on the target's hashes |
| **a toggle does nothing on the target, and its variable lives in ANOTHER `.ini` of the folder** (a sibling recolour's `$color`) | "A RECOLOUR'S TOGGLE IS CARRIED". Check the mod's OWN skin first: a key cycling a variable its file never declares logs `Undeclared variable $x` and is dead there too (HuTaoCherry.ini's own `left`) |
| **3DMigoto logs `Duplicate TextureOverride hash=` for a fixed folder** | Read WHICH files pair up. The mod's own file against its generated copies (the merge mechanism), and two of the author's files that already shared a hash on the source (a watcher beside the mesh), are expected. A texture-only or watcher file duplicating the DRAW hashes (ib / blend / texcoord) is what "A RECOLOUR BY TEXTURE HASH ALONE" fixed -- check the build has it (Overview habit 105) |
| **3DMigoto logs `missing hash= or valid match options` for a generated section** | An invented section with nothing to match on, which `GIMIParser::addDownloads` no longer writes ("The current build shatters CherryHutao6"). If one reappears, a parser's `objIdentityKVPs` answers nothing for an object the fix still draws |
| **an outline or TexFx effect looks wrong** on a merged skin | "CHARLOTTE <-> CHARLOTTEHURLOCK", point 6. A carried member's `ps-t69` / `ps-t70` is cleared after its draw; an effect that still looks different on the target is the AUTHOR's, and the maintainer's call (2026-09-24) is to keep it |
| **black shards / lighting-shaped dark patches** on one object of a component remap, on some mods and not the identity | "CHARLOTTE <-> CHARLOTTEHURLOCK", point 8: the target SLOT decides the pixel shader. Hand-edit that group's `match_first_index` to another slot of the component and reload before theorising; `Component::objSlotIndices` then routes the object for good |
| **stretched triangles** reaching from one part to another (skirt up to the chest) on a MERGE, on one mod and not the identity, with a vertex group table that looks right | "CHARLOTTE <-> CHARLOTTEHURLOCK", point 9: list the slot sections the MOD declares. A slot it leaves out under a component `handling = skip` was being downloaded and drawn over the mod's own vertices. Comment out that slot's `run =` in the fixed `.ini` and reload to confirm in one step |
| **the remapped mod is a DIFFERENT COLOUR from the same mod on its own character** (CharlotteHurlock5: turquoise on the skin, red on Charlotte) | Usually NOT a fix bug ([Overview](../Overview/CLAUDE.md)'s habit 80). Open the mod's own diffuse (Pillow reads the `.dds`) and run `reload --mod` on it. If the texture already has the "wrong" colour and the SOURCE's own sections show `Unrecognised entry: resource\gimi\...` / `run = commandlist\gimi\settextures`, the maintainer's old-loader GIMI never binds the mod's textures on its own character. The fix normalises those lines into `ps-t` bindings, so the remap is the first place the author's real colours show. The maintainer's call (2026-09-24): not our problem |
| **one variant of a merged master shatters** on a COMPONENT remap (the others fine) | "NEUVILLETTE <-> NEUVILLETTEMELUSENT", point 4: a `.ini` group whose object keeps nothing in a state still bound the SOURCE's raw buffers there. List every generated file's per-`$swapvar` `vb0` / `vb1` / `ib` bindings and the vertex counts behind them before touching code |
| **hair, a skirt or another part GLOWS flat green** (or wears the wrong texture) on a mod that leaves that part's textures to the game, the rest of the remap fine | The light map is in the diffuse slot. The source PARSER registered its downloads in the plain layout while the fixer drops `ps-t0` and shifts down for a normal-map layout. Fixed for seven skins (#286 and CherryHuTao); see "Where a downloaded texture hangs off: `objDownloadRegs`". **Prove it with one hand edit before touching code**: put the part's diffuse on the register the shader reads and its light map beside it in the fixed `.ini`, then `reload`. A texture override the mod has (`this =`) binds where the download would have gone, so it inherits the same fault |
| **a part renders flat BLACK, with no detail at all**, after a fix of a mod that had been fixed before | Usually a texture EDIT whose INPUT was gone when the fix ran, so it wrote nothing, and its `filename =` points at a file that does not exist (`check_dangling.py` names it). On CherryHutao6 the input was deleted by the run's own UNDO: the old fix block had declared the mod's sibling textures as plain resources, and an undo deletes every file a resource inside the block names. Put the files back from the user's original and fix again; this build declares such files as `...RemapRef`, which an undo leaves alone |
| the mod's **mesh file binds no textures** and a SEPARATE `.ini` recolours the skin by texture hash | "NEUVILLETTE <-> NEUVILLETTEMELUSENT", point 7: the mesh file imports its siblings' `this =` overrides, the recolour file defers to it |
| a cape or coat **torn / ripped open along a line**, dark lining showing through, on a multi-component skin | "NEUVILLETTE <-> NEUVILLETTEMELUSENT", point 11: one garment cut between two components whose bones differ. Hide one component's draw to see the seam; count the cut pieces with the split from Python; the fix that held is the whole outfit on ONE component (move the groups in `VGRemapData`), not a moved or covered seam |
| the eyes **look down / up** on the target but not on the source, on ONE mod | "NEUVILLETTE <-> NEUVILLETTEMELUSENT", point 10's second half: the mod hides the game's face (`handling = skip` on the face diffuse hash) and brings its own, so the eye offset must not apply -- `Component::offsetOnlyWithGameFace` |
| **white eyes with no pupils** (or eyes gone) on the target, the eye textures and UVs right | "NEUVILLETTE <-> NEUVILLETTEMELUSENT", point 10: the eyes sit in the GAME's face mesh and the source's bind pose puts them behind the lids. Difference the target's own Eye `Position.buf` against the fix's output for the identity mod, vertex for vertex, and set `Component::positionOffset` |
| a **mantle / cape sleeve, a cuff or a loose panel** sticks out or hangs wrong on the target when an arm moves | "NEUVILLETTE <-> NEUVILLETTEMELUSENT", point 8: find the target's REAL forearm by which bone shares vertices with the hand chain, and audit the rows for left / right asymmetry |
| **dark shards or wedges in LAYERED hair** (long hair of two-sided sheets, a fringe over a fringe) that turn with the camera, while the same mod's texture and bones check out | "YAOYAO <-> YAOYAOBAMBOO", point 8. It is the outline shell of the INNER faces, drawn in front of the outer ones. Confirm with `if vs != 037730.0` around the draw (shards gone, so it is the outline), locate it with `Tools/Misc/Diagnostics/outlinePaint.py`, then fix with `Component::innerOutlineObjs`. Lowering the outline width does NOT shrink them, and that is the test that rules out "the shell sits too far out" |
| **white cheeks** on the remap, **and on the BASE outfit too** | "The face diffuse" below (a `ps-t0` <-> `ps-t1` swap). A remap corrects the base as well; the maintainer calls this a GI 6.1 break, not the mod's fault. If the output has **no remapped face section at all**, the swap never ran: see "YAOYAO <-> YAOYAOBAMBOO", point 9 (a face hash two characters share, and the versionless lookup). Check the face in the SHOP PREVIEW at full-resolution crops over several frames, because a single frame can catch a blink |
| **the face washes out / loses its lashes** after a remap onto (or from) a skin, the eyes themselves right | "LUMINE <-> LUMINEHEAVEN", point 2: the two characters draw DIFFERENT face meshes and a face atlas does not move between them. Compare the face-shader draws' ib hashes in both frame dumps; if they differ, carry no face (`Component::face = false`, the merge's `faceReg = ""`) |
| **one slot's texture is wrong only on the TARGET of a merge** (dark eyes, a light map colouring a part), the mod right on its own skin | "LUMINE <-> LUMINEHEAVEN", point 5: the mod binds that slot in the GAME's register order and a per-register download doubled a role. Read the fixed `.ini`'s member block for two textures of one role; `GIMIComponentParser::Table::downloadsByName` |
| a **GLOW looks wrong on the target** -- gold / orange where the source glows blue, or a glowing part DARKER than on the source | "LUMINE <-> LUMINEHEAVEN", point 7. A diffuse alpha of 255 is "glow" on most GI body shaders, and the target's shader may tint every glow its own colour. Paint the glow white on both sides to see the tint, then clear the alpha of the pixels the tint ruins AND bake the lost brightness into their colour, tapered, or bright parts clip to cyan. Then "A FIX LIBRARY DECIDES WHAT A PASS READS" for any TexFx glow, whose variant follows the section's layout |
| the **inside of a skirt / coat** shows the OUTSIDE's texture, or black, where the source shows a pattern | "LUMINE <-> LUMINEHEAVEN", point 7: the source's shader is two-sided and textures back faces through `TEXCOORD1`. `Component::mirrorBackUV` on the mirrored layer |
| **grey / brown polygons poking through** a coat or skirt that models its own lining | "LUMINE <-> LUMINEHEAVEN", point 4: mirrored twins landing in front of the lining. `Component::mirrorBackedReach` |
| **small dark squares / wedges** on layered CLOTHING that change colour with a band edit but never go away | "LUMINE <-> LUMINEHEAVEN", point 11: the outline shells of the under-layer. Zero the vertex colour alpha (the outline width) as the test, then `Component::innerOutlineObjs` |
| **white cloth goes warm, or hair goes two colours, in the overworld's SHADE** only (the Dressing Room looks fine) | "LUMINE <-> LUMINEHEAVEN", point 10: one skin slot carries cloth and hair, and a draw shades everything as one of them. `GIMIMergeFixerConfig::Slot::splitFrom` splits it by light map band. Test in the overworld's shade (`look DX DY`), never only in the preview |
| two configs of one pair **disagree about a slot's layout** (normal map or not) | "A TexFx call follows the TARGET's layout", the YelanTranquil slot C paragraph, and [Overview](../Overview/CLAUDE.md)'s habit 86: trace both through ORFix before "fixing" either |
| the mod **looks wrong on its OWN character**, not only on the remap (WuWa: the game's textures at the mod's UVs, gold smears, a washed-out top) | NOT a remap bug. "THE MOD LOOKS WRONG ON ITS OWN CHARACTER WAS THE LIVE TEXTURE HASHES": dump the BASE outfit in the character menu (check the dump's `vb0` is the right character, since the selected outfit card decides which one draws), compare the hashes it binds with the mod's `[TextureOverrideTextureN]` hashes, then `wwmiTextureFix.py --live` (undo the remap first, fix again after). Prove it with a before/after on a mod whose VISIBLE parts use the changed overrides |
| on the remap, **some parts render in the GAME's textures** while the mod's own `.ini` binds no textures for them, and another `.ini` of the mod does (a namespaced or RabbitFX file, often one folder up, matching the same `vb0` + `match_first_index`) | "THE MOD LOOKS WRONG ON ITS OWN CHARACTER", its last paragraph: `WWMIFixer::readSameDrawInis` reads those, but only the registers `WWMITextureFacts::registerRoles` names. A new character needs its RabbitFX names there. The tell is `<Source><Role>RemapDL.dds` files beside the mod: each is a role the fix found no file for |
| a **namespace-merged skin mod** (`Master<Char>.ini` + per-outfit `if $\<Char>\Master\swapvar`) onto its character: a floating face, a shattered model, or one outfit wearing another's textures | "A NAMESPACE-MERGED SKIN MOD ONTO ITS CHARACTER". First compare its `DISABLED*` copy's fix (no `if`) with the live file's; then check every remap binding sits under its file's guard |
| **one outfit** of a merged mod green / red or drawn wrong, the others right | the same section's Lumine11 paragraph: grep that outfit's `.ini` for a malformed section header (`^\[[^]]*$`); `check_dangling.py` names the outfit |
| **sheer / transparent parts black** (TexFx) on the target of a merge, right on the source | the same section's TexFx paragraph: the transparency is drawn from the diffuse BOUND when the section ends. Take a `txt`-only frame dump and read the `customshader\texfx` line |
| the **original mod itself** draws the game's textures or nothing on its own character | restore it first (same section's last paragraph): GIMI's newer texture API on an old loader, a dangling `vb0`, or a region-check master |
| the remap **works and you are finishing up** | "Verifying", then "Closing out a remap" --- five files and a regenerated `core/xml`, and the vertex-group draft's `Credits` sheet |

Five things hold whichever row you are on, and each has cost a session:

* **The report's own words are the first instrument.** A hue over body and clothes is a mask; one
  part in another's texture is a role with no file; a wrong shape is a vertex group. [Overview](../Overview/CLAUDE.md)'s
  habit 55 is the long version --- and a symptom that survives a fix you verified is a *second* bug,
  not a failed fix.
* **A clean run is not evidence.** A fix that raises is caught per `.ini` and recorded in
  `RemapService.stats.ini.skipped`, printed nowhere without a logger; a config written from the
  remap's shape alone logs success and does none of the character's texture work.
* **Diff against something.** The prototype if the character has one (`abWWMI.py` / `--ab`), the
  old script if it does not, the previous build's output if you are changing shared machinery.
  Byte-identical buffers say nothing about the `.ini`, and the A/B's section check compares section
  NAMES, not their bodies.
* **The maintainer moves mod folders between `Mods/` and its parent between turns.** A mod you
  cannot find is one directory up, not missing.
* **A "still broken" report after a fix you verified: diff the live folder against your verified
  output before reopening code** ([Overview](../Overview/CLAUDE.md)'s habit 93). The maintainer's
  `Mods` holds the released `AGRemap-*.py` beside `FixRaidenBoss7.py`, and the release fixes with
  the pip-installed API. Output byte-identical to the OLD build means the wrong script ran.

<br>

## The loop changed: prototype in Python, then port (2026-09-09)

**A new remap no longer costs a rebuild per idea.** `CppStrategyOverrides` registers a parser or
fixer at runtime, taking precedence over the compiled-in row for that mod, so the loop is now:

1. **prototype from Python** until the fix is right --- edit, run, look at the output, repeat,
   with no build in between
2. **copy the working shape into the C++ tables** (`core/src/data/Ini{Parse,Fix}Data/<Name>/`)
3. **rebuild once**, and A/B the compiled result against the prototype

Step 1 is where a remap is actually figured out, and it used to be the expensive part: every
guess about which register a texture hangs off, or where a fix call belongs, cost a compile.

Two worked examples live in [`Tools/Misc/Prototypes/`](../../Tools/Misc/README.md) (copies; the
live ones the maintainer runs sit next to the mods in `Importer/GIMI/Mods/` on their machine):

| | what it shows |
| --- | --- |
| `overrideScript.py` | the **config route** --- a `GIMICharParserConfig` and a `GIMICharFixerConfig` handed to `makeGIMICharParser`/`makeGIMICharFixer`, which is the same factory every compiled character uses. GanyuTwilight's whole fix in 38 lines, and its `--ab` proves the output byte-identical to the compiled one |
| `overrideScript2.py` | the **hand-built route** --- a `GIMIParser`/`GIMIFixer` assembled from the individual edits, for a fix the config cannot express |
| `identityMod.py` | **not a fix -- the mod to test a fix on first.** Writes a character's own model as a GIMI mod from its `PlayerCharacterData/<Name>` asset folder (dumps -> the three `.buf` files through `VbFile.readDumpStr`, `.ib` files, textures, a GIMI-shaped `.ini`). Every bone and every material band of the real skin in one mod, where any download covers a subset; see the VGRemaps recipe's step 8 |
| `yelanTranquilFix.py` | the hand-built route **at full size** (2026-09-12; a second Yelan mod, the Fontaine outfit with a cape, found two over-fits of the first in one pass each, and the identity mod then corrected the band legend -- see the VGRemaps recipe's step 8) --- a runtime `ModType` whose hash / index / vertex-group rows are added from Python and whose builders are borrowed from a shipped GI type, three pseudo targets with a fixer each, the textures collected with `ResRegCollect` (edited through `TexReplace`, a flat normal map invented through `TexCreate`) and **the buffers collected as one resource group** with `ResGroupCollect` + `BufReplace` + the core's `VGSplitGroupResource`. Yelan -> YelanTranquil, a skin of three components, which no config field expresses yet; see [Vertex Group Remaps](../VGRemaps/CLAUDE.md)'s recipe, step 8, for the traps it hit. `yelanTranquilFixPerBuffer.py` beside it is the earlier per-buffer `ResRegCollect` + `fixFunc` shape |

### A prototype is built FROM the library, not beside it (2026-09-22)

The point of a prototype is to prove the LIBRARY can express the fix, so the port is a transcription.
A prototype that hand-rolls a step the library has proves nothing about the library and ports to
nothing. The maintainer has seen every agent do it; the Chisa one did it for its entire texture half.
Before writing a helper, find the class:

| the prototype needs to... | use |
| --- | --- |
| decide which mod object a section belongs to (slots, texture overrides, anything) | the parser: `GIMISectionClassifier`, or a Python callable in `GIMIParser(objTargetFuncs = [...])` -- `(parser, sectionName, ifTemplate, single, part, colouring) -> [modObj]` |
| duplicate a graph under a new name / onto another object | `GraphGroupRemap` (a 4-tuple target carries a rename function) |
| move, copy or drop keys (`this` -> `ps-t1`, `ps-t0` -> two registers, strip `hash`) | `RegRemap` (a list value COPIES a key into several), `RegRemove`, `RegNewVals` |
| edit, create or rename a texture a register references | `ResRegCollect` + `TexReplace(fixFunc = ...)` / `TexCreate` -- the library names the file, writes the resource section and the undo removes it |
| a set of buffers that depend on each other | `ResGroupCollect` |
| write a file the fix knows the bytes of (a `CustomShader`'s `.hlsl`, its constant buffer) | build the sections into a graph (`GraphCreate`), then `ResRegCollect` + `FileAddCreate` for a register naming a `[Resource...]` (`ps-cb4`) or `FileRefAdd` for one whose VALUE is the file (`ps = x.hlsl` -- 3DMigoto takes only a path there; a resource name made the part vanish, tested 2026-10-15). Both hand the service a `RemapFileAddResource`, so the file is counted in `stats.fileAdd` and the undo removes it. `WWMIFixer`'s `addShaderGraphs` is the worked example (2026-10-16) -- and since only a file a section NAMES is created, a shader no draw uses no longer leaves an orphan the undo cannot find |
| put one graph's roots into another graph (`reg = <root>`, `run = <root>`) | `GraphInherit` |
| a texture the mod does not ship | the parser's `downloads` |
| the mod's `$swapvar` toggles around a binding | nothing -- the section graph keeps the `if` structure, so collect/remap the graph instead of re-parsing text |

What the library genuinely lacks is worth saying in a comment where the custom code sits (as of
2026-09-22: no edit wraps existing content in a NEW `if` block, which is what gating a binding on a
target shader pass needs). Anything not on that list of gaps should not be hand-written.

**Reach for the config route first.** It is the same code path the shipped characters take, so a
prototype written that way ports to C++ as a straight transcription of the config --- which is
exactly what a `Ini{Parse,Fix}Data/<Name>/` row is. The hand-built route is for a character that
is not the standard GIMI shape (a boss remap, say) or an edit no config field covers.

Six things that will cost you an hour each if you learn them the hard way:

* **Attach a logger or read `RemapService.stats`.** A prototype that raises is caught by the
  per-`.ini` guard and recorded in `stats.ini.skipped` --- and with no logger, printed **nowhere**.
  Every defect found while writing those two scripts was diagnosed through that dict.
* **`FRB.IniNamingTools` is the naming the compiled fixes use** (the C++ class, since 2026-10-01).
  An older prototype may say `FRB.CppIniNamingTools`: that name is gone, and so is the buggy
  pure-Python class it was chosen over.
* **A prototype is not proven by running.** Diff it against something --- the compiled fix if the
  character has one (`--ab`), the old script if it does not.
* **A `GIMIObjPartFilter` must outlive the callables `filter()` hands out.** They point back at
  it; built as a local of a fixer factory it is collected, every window is empty, and the index
  edit silently does nothing (`match_first_index` keeps the source's value). Keep it on a list.
* **A runtime target that shares a value with the source blinds the reverse lookups.** A pseudo
  target with its own index `0` sent Yelan's head to the `ib` graph; the fix-side filter reverse-
  looks-up the same way. Give the classifier `hashNonVersionVals` / `indexNonVersionVals =
  {"name": <source>}`, and register no index rows for a target nothing looks up.
* **`RemapBlendReplace(fixFunc = ...)` only runs from `RemapService` on an API built after
  2026-09-12** (the non-copyable-cast fix in `PyRemapBlendResource.cpp`); before it, the loop logged
  `return_value_policy = copy, but type is non-copyable` per resource and wrote nothing, while
  `resource.fix()` from Python worked. And give each resource a `resType` the stats know
  (`blend` / `position` / `texcoord` / `buf`); the default `resourceRemapBlend` was counted nowhere
  until the same day.
* **Port a numpy texture filter in `double`, not `float`.** numpy computes in float64. Lumine's
  tapered glow gain written in C++ `float` moved 40 texels of a 4096 x 4096 diffuse by one, and the
  A/B flagged it as two texture md5s in three sections. Constants, the taper and the multiply all
  have to be `double`, and the rounding has to match too (`+ 0.5`, then truncate, like `astype(uint8)`).
* **Buffers that depend on each other go through `ResGroupCollect`, and a draw call filled
  afterwards wants `RegFillMissingMode.BottomCover`.** A `ResRegCollect` per buffer is the naive
  shape (issue #190): the blend decides which vertices a component keeps, the ib which triangles,
  and the position / texcoord must follow the same vertex set. `BufReplace(resModObj, kind)` names
  each buffer and builds a member typed by kind, and `IniGroupedResBuilder(VGSplitGroupResource,
  args = [name], kwargs = {component, specs, ibPaths, texcoordLineEdit})` builds the group that
  splits them together. The collect splices the collected register into an `if 1 ... endif`
  block, which splits the section into parts -- and `RegFillMissing`'s default `FillMissing` fills
  the FIRST content part that lacks the register (`IfTemplateNode::getKeyMissingPart`), which put
  `drawindexed` ahead of the ib and the textures. `BottomCover` (2026-09-12) adds a fresh LAST part
  at each root, the same way `TopdownCover` adds a first one, so the draw lands after everything
  the section sets up whatever split it. Read the slot section's order back before believing a run.

<br>

## The Yelan lessons, for ANY new remap (2026-09-12)

Four Yelan mods went through the prototype in one day, and each found something the one before
could not. In the order to apply them:

1. **Build and fix the IDENTITY mod first** (`Tools/Misc/Prototypes/identityMod.py <PlayerCharacterData/Name> <folder>`).
   It is the character's own model as a GIMI mod: every object, every vertex group, every material
   band of the real skin. Any downloaded mod is a subset of it (the china dress used none of the
   jacket bones and painted no fur; the Fontaine outfit hid the dress), so a fix that only ever saw
   downloads carries over-fits that surface one mod at a time. The identity mod is also where a
   skin's TRUE band legend is read from (next point).
2. **Tally a mod per OBJECT at its own vertices before believing anything about it:**
   `Tools/Misc/Diagnostics/modTally.py <mod> [--against <other mod>] [--remap From To Comp]`. It
   prints each object's geometry, its vertex groups (`--against` lists the groups one mod uses and
   the other does not -- the cape's chains showed up there in a minute), and its lightmap bands
   with the diffuse colour under each band. **The band legend is the AUTHOR's, not the skin's**: a
   port keeps its source character's bands (the Clorinde port's hair sits on Yelan's skin band and
   its skin on Yelan's metal band), and an author who leaves alpha opaque has painted every cloth
   as whatever 255 means on the source (fur, on Yelan). Never map a band by number alone.
3. **So a band table is diffuse-conditional.** The prototype's `liftBands`: the source's fur band
   (255) onto the target's (0) unconditionally, the source's skin band (115-127) onto the target's
   (255) only where the diffuse under the pixel is skin-coloured (`skinColoured`: warm, R >= G >= B,
   bright enough). Dark hair painted on the skin band stays put, which on Tranquil is her hair
   band. Apply it to EVERY object's lightmap, the head's included -- "leave the head alone" only
   held because one mod's head was hair alone.
4. **Write every texture with its mip chain** (`TexEditor(mipmaps = True)`, `TexCreator(mipmaps =
   True)`). A texture without one is sampled from its top level at every distance, and on hair
   that reads as scattered off-colour pixels that move with the camera -- "like a lossy
   compression". Every texture the game ships carries 11 levels; ours carried one until this.
5. **A part the target LACKS wants a symmetric, rigid anchor for the whole chain, not the
   finder's per-bone nearest.** The finder had put a cape chain's root on the target's upper arm
   and its tail on a hanging ornament; the cape hung crooked. Read the source groups' centroids
   off the mod (`modTally.py --centroids`) and the target's off its frame analysis
   (`Tools/Misc/Diagnostics/boneCentroids.py <FrameAnalysis> --hashes <pos> <blend> <ib>`), and
   take the hand-made draft's anchor (64 / 68 the shoulder pieces, 63 the chest, for Yelan's
   jacket bones 0-13) -- `VGRemapData.cpp` carries the reasoning in a comment.
6. **A remapped draw section needs `override_byte_stride` / `override_vertex_count`** (the
   target's own buffer is sized for its own vertex count; the mod's 17220 through a bang buffer
   sized for a few thousand is garbage). The count is the component's KEPT vertex count after the
   split -- which means the fix must know the split's result while it writes the `.ini`.
7. **Hiding the target's own parts needs no `ib = null` sections**: the remapped `("", "ib")`
   section keeps `handling = skip` and loses its `drawindexed = auto`, and a skipped draw with no
   re-issue draws nothing. Confirmed in game on three mods and the identity (2026-09-12); the
   maintainer's hand-made pair (`Tools/Misc/YelanExperiments/*HandMade.ini`) hides the slots
   explicitly and both work.
8. **The maintainer's hand-made `.ini` pair is the A/B reference when the generated fix misbehaves
   in game.** Diff section by section, not name by name: three omissions (the vertex-limit
   overrides, the lost sRGB pre-correction, a created texture's gamma) were each a line the pair
   had and the generator did not.
9. **Two objects on one draw slot is the API's merge**: the second claimant lands in
   `<Name>RemapFix1.ini` (then `...2`, `...3` -- the identity's head, body, dress and extra all go
   through Tranquil's slot C, so four files). Each extra file carries the mod's own sections too,
   and each `.ini` group gets its own resource group, so identical buffers are written more than
   once under different suffixes. That is the shape, not a bug.
10. **Run it where the core is built.** When the Windows `.pyd` is behind the C++, the prototypes
    run under WSL (`python yelanTranquilFix.py /mnt/e/...`, or `--wsl` from a Windows shell); a
    prototype that refuses to import names the build lacks is the intended failure.

## Yelan is COMPILED now, through a template every later multi-component skin reuses (2026-09-13)

The prototype above was transcribed on 2026-09-13, and the result is not a Yelan one-off: Yelan is
the first of a shape every GI character from Bennett on has, so the port is a **second template
next to `makeGIMICharFixer`** -- `GIMIComponentFixerConfig` + `makeGIMIComponentFixer(config,
component)` in `data/IniFixData/GIMIComponentFixer.{h,cpp}`, with Yelan's own choices in
`data/IniFixData/Yelan/YelanFixer.cpp` (the slot per component, the strategy, the band legend
as a `liftBands(diffusePath)` filter, the head diffuse at alpha 1) and a plain
`makeGIMICharParser` row in `data/IniParseData/Yelan/YelanParser.cpp`. The acceptance was the
prototype itself: on the identity mod, the china dress and the Fontaine outfit, every buffer the
compiled fixer writes is **byte-identical** to the prototype's, the `.ini` text differs only by
the merge preamble the template adds to its generated files, and the textures differ only in
that the service writes them uncompressed unless `--compressTextures` is passed (the prototype's
own `fixFunc` bypassed that flag). `Tools/Misc/Diagnostics/runCompiled.py` is the driver for that
A/B: fix a scratch copy with the prototype and another with it, diff the folders.

**How the shape is encoded, and why -- read this before adding Bennett:**

- **One fixer per target component, each a row keyed by a component id.** The fix table, the
  hash rows and the naming are all keyed by a mod type NAME, so each component of the skin is a
  `ModTypeId` of its own -- `YelanTranquilBody` / `Bang` / `Eye` -- **as a TARGET ONLY**, like the
  boss ids: no `GIBuilder` factory, never registered, no keywords, no remove row. It was tried
  the other way first, and a registered mod type with no keyword crashed the classifier
  population (`keywords[0]` on an empty list in the population test is the visible half).
  `ModTypeIdTools::getHashRemapTargets(Yelan)` lists the three; `YelanTranquil` itself stays the
  id a mod OF the skin classifies as. The component's hash rows live under its name in
  `HashData.cpp` (5.7), and `IniFixBuilderData` has three `(Yelan, <component>)` rows.
- **The slot indices are in the config, NOT in `IndexData`** (`Component::slotIndex`), and the
  reason is a trap worth knowing on its own: `ModMappedAssets::getKey` -- the REVERSE lookup
  every classifier and part filter makes -- buckets every row holding a value by version, takes
  the newest bucket at or below the version asked, and searches only inside it. A slot filed as
  `"0"` at 5.7 made the 5.7 bucket THE bucket for `"0"`, and every classic character's head
  (index 0, filed at 4.0) reverse-resolved to a slot named `A`. Measured on the identity mod's
  own head. The same rule is why the fixer's own file lookup and the shared parser read the index
  row UNFILTERED by name and check the object name instead: at the latest version the `"0"`
  bucket holds a 5.3 character's row and nothing of a 4.0-era one.
- **The shared parser now filters HASH lookups to the character's own rows** (a hash value is
  unique per character, and every name in `HashData` is a `ModTypeId` name, so this can never
  miss a real row). What it stops: a section carrying another character's hash of the same TYPE
  read as one of this character's objects -- the maintainer's hand-made YelanTranquil `.ini`
  (Tranquil's ib hash, index 0) in a Yelan mod's folder classified as Yelan's head, followed its
  `ib = null`, and failed the file.
- **`ResGroupCollect` had the same inert-from-C++ seam `ResRegCollect` had**: it inherited
  `BaseIniGraphGroupEdit::editFromIni`, which drops the `.ini`, so a compiled fixer collected
  every buffer and built nothing, silently -- `blend: fixed 0` was the only tell. It has its own
  `editFromIni` now. The grouped builder a C++ fixer hands it is `VGSplitGroupResBuilder`
  (`graphGroupEdits/VGSplitGroupResBuilder.{h,cpp}`), which COPIES each member the collect built
  into the group (the collect's capture buffer owns the original, and a group owns its members)
  and stores the group on `IniFile::getGroupedResources`.
- **The fixer reads the mod's buffers while fixing the `.ini`** -- the first ini fix that opens
  a binary file. It runs `VGComponentSplit` once, at construction, over the files it finds by
  hash in `IniFile::getIfTemplates` (the fixer is built before the parser parses), to learn which
  objects its component draws and the kept vertex count the `override_vertex_count` / blend
  `draw` lines need. The grouped resource runs the split again when it writes the files.
- **The identity mod is the download set**: `Data/Mod Downloads/GI/Yelan/4_0` is Yelan's own
  buffers and textures out of the asset folder, so a mod naming no lightmap for an object still
  draws with one. It is not on GitHub until committed and pushed, so a download attempt 404s
  until then -- and a 404 for a HEAD texture is the tell that the parser did not find the head.

What is still open: the Windows `.pyd` and `core.pyi` are behind all of this (built and verified
on Linux only), and the per-object A/B of a compiled character against a prototype has no tool
of its own yet beyond `runCompiled.py` plus `diff`. One thing the Linux suite run found on the
way is NOT open any more: `parseIniReplaceVals` iterated `value.cast<PyReplaceList>().values()`,
a reference into a temporary that dies before the loop body -- MSVC tolerated it, GCC 13
segfaulted on every `ReplaceList` (see Architecture's pybind gotchas).

**The compiled port is confirmed in game (maintainer, 2026-09-13).**

## THE IDENTITY MOD IS THE EASY CASE IN FOUR SEPARATE WAYS (Bennett, 2026-09-15)

Bennett -> BennettAdventure passed on the identity mod and then failed on three real mods in a row,
each for a reason the identity mod structurally cannot have. Read this before concluding a remap
works:

| the identity mod | a real mod |
| --- | --- |
| draws through `drawindexed = auto`, so it has no count to go stale | carries its own `drawindexed = <count>, 0, 0` -- its WHOLE object, which after the split is more than that component's `.ib` holds |
| uses every vertex group and every material band | uses a subset, so a band or a bone that is wrong shows only here |
| 32-bit index buffers | may declare `DXGI_FORMAT_R16_UINT` |
| one variant, hashes from today's dump | several variants behind `$swapvar`, and hashes from whatever version its author dumped |

**The draw COUNT must be measured off the split buffer, never inherited.** `RegFillMissing` does not
fire on a register that is not missing, so a mod's own count survives the split. Measured: an Eye
draw asked for 9879 indices from a buffer holding 828 -- 9051 indices of whatever followed it,
rendered as mangled eyes.

**A mod carries whichever version's hashes its author dumped.** Bennett's moved three times inside
the library's window (draw_vb at 4.1, ib at 4.3, position_vb at 4.4); a 4.0-era mod says
`position_vb 993d1661` where today's model says `6cff51b4`. `data/HashData.cpp` holds every version
for exactly this reason -- a prototype that hardcodes the current one finds no position buffer and
skips the whole file.

**The GIMI mod merger writes a master `.ini` that binds nothing directly.** Its override sections
carry `run = CommandListBennettPosition`, with the real `vb0 =` inside a `$swapvar` branch, and that
master is the file the game loads. Resolve it with `IniSectionGraph` -- it builds the call graph
from a root section and follows every `run =` transitively, cycles included -- rather than writing a
second `run =` walker. One thing it cannot decide for you: a branch offers one resource per variant,
so taking the first remaps the mod from its first variant only.

**A 16-bit index buffer only ERRORS when its byte count does not divide by four.** One that does is
read as half as many wrong indices, silently. Read the `format` the Resource section declares; do
not infer the width from the file size.

<br>

## A TARGET COMPONENT NOTHING IS REMAPPED ONTO STILL DRAWS THE SKIN'S OWN GEOMETRY (2026-09-15)

None of Bennett's vertex groups map to BennettAdventure's `Bang`, because he has no hair bone -- his
hair and his face are both on his head bone. The conclusion drawn from that was to leave her Bang
unfixed so "she keeps her own bangs", and **it was wrong**: his hair IS drawn, as part of his head
object, by the Body component. Her bangs were redundant geometry sitting on top of his, two hair
meshes with two different white textures, which in game reads as *parts of the hair having different
shades of white*.

So: **hide every target component nothing was remapped onto** -- a `TextureOverride` on its ib hash
with `handling = skip` and no `drawindexed`, the same shape the fix already leaves on a component it
does remap. The observation (no groups map there) was right; only the conclusion was not.

**And "nothing was remapped onto it" is a RESULT, not a REQUEST.** The pass doing the hiding read
the prototype's `--components` list, which is what was *asked for*. A component can be asked for and
still come out empty, because the split selects by VERTEX GROUP and a mod is free not to use the
bones a component's row names. A HuoHuo-over-Bennett mod (2026-09-15) weights **nothing** to
Bennett's groups 1 and 2 -- which is the whole of the Eye row -- so its Eye cut was empty, no eye
buffer was written, and BennettAdventure's own eyes drew on top of HuoHuo's: a second pair of eyes
inside the first. Her Bang was hidden correctly in that same run, purely because the Bang is
excluded by the CLI, **which is what made the omission look like a working feature**.

Decide it by reading the OUTPUT: a component is drawn only if some `...RemapFix` section carries a
`drawindexed`. Collect that across **every** `.ini` of the mod, never per file -- GIMI merges them
all, so a hide written into one file suppresses a draw issued from another. And guard the whole
thing: if *no* component drew, the fix did not land, and hiding everything would turn a failed run
into an invisible model.

**And `match_first_index` does not land through the windowed pass on a target object that several
components MERGE onto.** Measured on the reverse direction: `body` (2 members, target index 9879)
came out 0, while the same edit with `--components Body` alone wrote 9879. Write it in the object's
own group pass instead. `tranquilToYelanFix.py` has the same defect and **cannot show it** -- its
only multi-member object is `head`, whose target index IS 0, so a write that never happened is
indistinguishable from one that did. Check that before transcribing either direction into C++.

<br>

<br>

## A REMAPPED SECTION MAY BIND ONLY WHAT THE TARGET'S SLOT BINDS (2026-09-15)

A remapped section inherits its `ps-t` lines from the MOD's section, and those describe the SOURCE's
shader. Bennett's body binds four (diffuse, light map, metal map, shadow ramp). BennettAdventure's
Eye slot binds **two** and her Body slot **three**. Carrying the surplus across is not a harmless
extra: the slot means something different to her shader, and **her own mod leaves it unbound on
purpose** so the GAME's textures serve it. Her eyes rendered as blank white until `ps-t2` and
`ps-t3` were dropped.

**The identity mod is the ground truth for this**, and it is the reason to build one before the
first remap: it is the target's own model as a mod, so its sections are the register layout the
target's shaders actually receive, confirmed in game. Read the layout off it; do not infer it from
the source, from a neighbouring component, or from what "ought" to be bound.

**A register bound TWICE in one section is the same bug wearing a disguise.** The later line
silently discards the earlier. On Bennett's Body the fix emitted

```ini
ps-t2 = ResourceBennettHeadLightMapBennettAdventureBodyLightMapRemapTex
ps-t2 = ResourceBennettHeadMetalMap
```

so the remapped light map -- the band move included -- never reached the GPU at all, and the band
work looked like it was shipping for four rounds. Keep the first binding per register and say what
was dropped.

**Buffer STRIDE is a property of the MOD, not of the character, and both directions of conversion
are real.** Vanilla Bennett's Texcoord is 12 bytes a vertex; a mod whose author carries a second UV
set is 20. Her Body is 20 and her Bang and Eye are 12. So one mod needs WIDENING onto her Body and
another needs NARROWING onto her Eye, and a pass guarded with `if (have >= want): continue` does the
first and skips the second in silence -- every UV read 8 bytes late, which renders as blank white
rather than as anything that looks like a stride bug. Measure the source stride off the mod's own
buffer (`size // vertexCount`); never infer it from the character's vanilla dump.

<br>

## A MERGED MOD'S DISABLED VARIANTS CARRY STALE HASHES (2026-09-15)

GIMI's hash-update tools skip any file named `DISABLED*`. In a merged mod that means only the
MASTER is ever brought current -- the per-variant files rot at whatever game version they were
merged at. Enabling one as-is, which is what picking a variant does, hands the game hashes it no
longer emits.

Measured: a Bennett mod's master carried `position_vb 6cff51b4` (4.4) and `ib cdc66323` (4.3) while
all four of its variants still said `993d1661` and `f51209fc` (4.0). The character's own geometry
then never matched, so **the mod rendered broken while the remap drew perfectly** -- the remapped
sections are keyed on the TARGET's hashes and are unaffected. That split symptom is the signature:
skin fine, original broken.

Reconcile the enabled file against the master, by section name, before fixing. **The master is the
authority, not the version table in `HashData`** -- Bennett's `draw_vb` history says `8b2a1582` was
superseded at 4.1, and this mod's working master kept `8b2a1582`. A table-driven refresh would have
"corrected" a hash that was never wrong. The file the game was demonstrably loading beats the table.

This corrects what the `--variant` note used to claim: picking a variant does **not** simply make a
merged mod "an ordinary single-variant one". It makes it an ordinary mod *with stale hashes*, which
is a different and worse thing, because it looks like it worked.

<br>

## BENNETT IS COMPILED NOW, IN BOTH DIRECTIONS -- AND THE PORT NEEDED SIX TEMPLATE CHANGES (2026-09-15)

`Bennett -> BennettAdventure` goes through `makeGIMIComponentFixer` and the reverse through
`makeGIMIMergeFixer`, the same two templates YelanTranquil uses, with the configs in
`data/Ini{Parse,Fix}Data/{Bennett,BennettAdventure}/`. The transcription itself was mechanical.
What was not is everything below: **six things neither template could express**, every one of them
invisible on YelanTranquil because her shapes happen to line up, and every one found by running the
pair on real mods rather than on the identity. Each new field defaults to the previous behaviour, so
no compiled character's output moved.

Two config notes that are Bennett's and not general. The forward fix has **two** components, not
three: he has no hair bone, so his forward `Bang` vertex-group row is empty and a Bang fixer would
draw nothing whatever it was handed. There is no Bang row at all; its draw is suppressed instead
(see the hide section below). And the numbers -- her Body at 26057 vertices, Texcoord stride 20,
slots `A@0` and `B@44334`; her Bang 2492 and Eye 202, both stride 12; his `head@0` / `body@9879` --
were read off the shipped download assets, not copied from a neighbouring character.

The acceptance evidence, since a port has no new behaviour to demonstrate and so needs a different
kind of proof from a new remap:

- the reverse direction's five generated buffers are **byte-identical** to the prototype's -- match
  them by CONTENT, because the two naming schemes differ and a name-keyed diff reports five misses
  on a perfect result;
- the forward direction's file set matches with three explained differences: the preamble, a
  face-diffuse download the prototype does not make, and 2431 bytes of one light map where the band
  gate reuses `whiteFurColoured` instead of a near-duplicate of the prototype's slightly tighter
  test;
- a twelve-variant merged master fixes with **zero skips** (13 `.ini`, blend 24/0, position 24/0,
  texcoord 24/0, buf 45/0, download 6/0), and Yelan's own output is unchanged.

**In-game confirmation covers the compiled pair through the register trim and the component hide,
and not past them.** The per-branch merge and the `ib = null` handling landed after the last in-game
report and rest on the A/B and that zero-skip run alone.

<br>

### A MERGED MASTER IS SEVERAL MODS BEHIND ONE `.ini`, SO THE MERGE RUNS ONCE PER BRANCH

A merged mod's master is a `$swapvar` chain: one `TextureOverride` per object whose `run =` reaches
a `CommandList` that selects a different `vb1` / `ib` per variant. Twelve variants is twelve
complete sets of buffers behind one hash. Two things follow, and the first hides the second.

**The buffers are not bound where the hash is.** The master's `TextureOverride` binds nothing
directly, so reading `vb1` off the section that carries the hash comes back empty for every
component and the merge fails on all of them -- which surfaces as a tidy `skipped` count, not as a
crash. Follow `run =` transitively with `IniSectionGraph` (run config
`{IniKeywords::Run, identity, identity}`, which handles the cycles a real mod contains) and read the
values out of the whole reachable graph; `valsThroughRun` / `firstValThroughRun` in
`GIMIMergeFixer.cpp` are that helper.

**And then there are N merges to do, not one.** `ResGroupCollect` already separates the variants --
it groups referenced resources by **Z3 satisfiability**, so resources that can only co-occur under
one branch's conditions land in one group -- and `VGMergeGroupResBuilder::build()` is already called
once per group. What was missing is that every group was handed the SAME config, so the first
variant's buffers were merged twelve times and eleven variants shipped another variant's geometry
under their own name. The builder now takes a `std::vector<VGMergeGroupConfig>`, one per branch.

**And the pairing ACROSS components is by SATISFIABILITY, not by position.** Which branch of the
Bang's `CommandList` belongs with which branch of the Body's is decided by asking whether the two
conditions can hold at the same time -- `ResGroupCollect::combineQueries` followed by
`Z3Predicate::isSatisfiable`, the same test the collector itself groups resources with.

The mechanism is small, and the piece that was missing was an identity. `ResGroupCollect` already
computes, per group, the query that group's resources co-occur under; it just called `build()` with
nothing, leaving a builder that needs to know which variant it is looking at no choice but to count
its own calls. `GroupedResBuilder::beginGroup` hands that query over (a defaulted no-op, so the
split builder and the Python `IniGroupedResBuilder` are untouched), and `VGMergeGroupResBuilder`
takes a resolver instead of a list: given the group's query, the fixer answers with the buffers
selectable at the same time as it. Every value read through `run =` carries its own condition from
the moment it is read, which is what makes the question askable at all.

**Pairing by position was not merely fragile in theory -- it was already wrong on the ordinary
case.** It survives only while each component's branch LIST lines up with every other's, and
`ib = null` breaks that on its own: a nulled branch was dropped from the list, so a slot nulled in
three of twelve branches had nine entries describing twelve states and every entry after the first
null answered for the wrong one. Measured on that twelve-variant chain -- an `if / else if` chain,
the shape that was supposed to be safe -- four of the twelve merged index buffers were wrong:

| variant | positional merged | satisfiability | correct |
| --- | --- | --- | --- |
| 007 Pantsless Barefoot | head + **branch 8's body** | head alone | head alone (body is `null` here) |
| 008 Nude | head + **branch 10's body** | head + branch 8's body | head + branch 8's body |
| 009 Nude Barefoot | head + **branch 10's body** | head alone | head alone (`null`) |
| 011 Nude BarefootGloveless | head + **branch 10's body** | head alone | head alone (`null`) |

Variant 008 is the one to look at twice: branch 8's body and branch 10's body are **the same size**,
so every size- or count-based check passes while "Nude" is handed the index buffer of "Nude
*Gloveless*". Only the md5 separates them. And branch 10 came out right by accident -- the clamp at
the end of a too-short list happened to land on its own entry -- which is how three of the four
wrong ones sat next to one that looked like proof the scheme worked.

**The test that proves the pairing is real is to reverse the mod, not the code.** Rewriting one
`CommandList`'s chain from `$swapvar == 11` down to `0` is a different `.ini` saying exactly the same
thing, because the tests are mutually exclusive -- so a satisfiability-based merge must produce
byte-identical output, and a positional one cannot. Measured: **0 of 321 generated files move under
satisfiability, 11 under position.** This is habit 34 with nothing invented for it: the perturbation
is a legal mod, and it was run against the old build first to confirm the check was capable of
failing. Yelan's three mods are byte-identical across the change, and the twelve-variant master
still fixes with zero skips.

<br>

### `ib = null` IS A HIDDEN OBJECT, NOT A MISSING COMPONENT

`ib = null` means *this object draws nothing* -- an author's way of removing a piece without
deleting its section. Three variants of one merged Bennett-skin mod use it to take the gloves off.

It matters because the merge's fallback for a component the mod does not carry is to fetch that
component from the character's DOWNLOADS. `resourceOf` flattens "no `ib` line at all" and
"`ib = null`" to the same empty string, so the fallback could not tell them apart and invented a
download for an object the author had deliberately removed -- `BennettAdventureBodyBRemapDL.ib`,
which nothing on the server has any reason to hold. The run then died on a file it could not open,
inside a fix that was otherwise working.

A nulled slot is dropped from the merge instead: it contributes no geometry, which is what the
author asked for. Carry the distinction explicitly (`SlotFiles::nullIb`) rather than re-deriving it
from an empty path. Note that `ResGroupCollect` has known this all along -- its `nullValue` defaults
to `IniKeywords::Null` and skips such references -- so the collector was right while the two fixer
templates reading the graph by hand were not. **If a shared collector already has an option for the
case you just met, the bug is in the hand-rolled read beside it.**

<br>

### A DOWNLOADED COMPONENT CARRIES THE GAME'S UVs, SO ITS TEXTURE HAS TO COME WITH IT

A mod that has no `Eye` sections whatsoever still needs eyes on the target, and the answer is the
one the library already has: take that component from the shipped downloads. The half that is easy
to miss is that **its textures must come from there too.**

Downloaded geometry is the GAME's mesh, so its Texcoords index the GAME's atlas. Bind the mod's own
texture to it and every UV lands somewhere unrelated on the author's art -- Bennett's eyes rendered
as two patches of cheek, which looks like a remap failure and is a mismatch between two halves of
one component that came from different sources. Fetch the atlas beside the geometry, and treat
geometry and texture as a pair whenever either is substituted.

<br>

### A MERGE DEDUPLICATES TEXTURES, WHICH LEAVES EVERY VARIANT'S OWN BINDINGS DEAD

When an author merges several mods into one, the merger moves the shared textures into a single
folder and rewrites **the master** to point there. Each variant `.ini` is left still naming a bare
filename beside itself -- a file that no longer exists. Those references have been dead since the
day the mod was merged, and nothing notices while the master is the file being loaded.

So picking a variant, which is how you get a merged mod down to a testable single mod, produces a
model with **every texture missing -- in the original as well as the remap**. That reads exactly
like a catastrophic remap bug and is a pre-existing property of the mod
(`Images/Bennett/BennettAdventureNoTextures.jpg`). Repair a dead reference from the master's live
one, re-expressed relative to the variant's own folder, and only ever a dead one.

**And a binding naming a file that does not exist is WORSE than no binding**, which is what decides
what to do when the master has nothing to offer. A section binding no `ps-t` renders with the game's
textures and lets `TextureDonor` engage; a section binding a missing file looks textured to every
check, borrows nothing, and still has `ORFix` / `NNFix` re-slotting whatever is bound. Drop the
binding rather than keeping a broken one.

<br>

### WIDENING A BUFFER IS TWO EDITS: THE BYTES, AND THE DECLARED `stride`

`VGSplitGroupResource::filterVertexBuffer` used to throw on any change in size, so a 12-byte
Texcoord could never be written at a target's 20. It now allows a **uniform** stride change and
records the width it wrote. `GIMIComponentFixerConfig::Component::texcoordStride` says which width
to produce, in whichever direction the pair needs -- his 12 onto her Body's 20, her 20 back onto his
12.

Getting the bytes right is only half of it. **A generated resource section is a COPY of the mod's
own**, so it still declared `stride = 12` over a buffer now written at 20, and the game then reads
every vertex at `12i` -- the same blank-white symptom as no conversion at all. `ResEditConfig::
extraKVPs` writes the corrected keys, and is applied only to a part whose filename was actually
rewritten, so it reaches the generated section and nothing else in the graph.

The general rule, which is not about Texcoords: **when a fix changes the shape of a file, find every
place the `.ini` DESCRIBES that shape and change it too.** A copied section is a description of the
old file.

<br>

### THE SECTION THAT HIDES A COMPONENT HAS AN OWNER, AND IT IS THE LAST FIXER

Suppressing a target component nothing is remapped onto (above,
*A TARGET COMPONENT NOTHING IS REMAPPED ONTO STILL DRAWS THE SKIN'S OWN GEOMETRY*) is a
`TextureOverride` on its ib hash with `handling = skip` and no `drawindexed`. In the compiled
templates that text is built by `GIMIFixer::appendedSections` from
`GIMIComponentFixerConfig::hiddenComponents`, and **which component's fixer owns it is load-bearing**.

There is one fixer per target component, and each one's output **replaces** the `.ini` rather than
adding to the previous one's. Built on the first configured component, the 76 bytes were written and
then written straight over by the second component's fixer -- reaching the file never, and reporting
nothing anywhere. Owner is `config_.components.back()`.

**And it has to be written INSIDE the fix's block, or undo leaves it behind (2026-09-16).** It used to
be appended after the block's closing line, as `[TextureOverride<Component>IBHide]` with two comment
lines above it. The default remover takes everything inside a remap block, and outside one only a
section whose name carries `Remap` AND whose hash it can attribute to the mod type -- so an undo
stripped the fix and left this section standing: a `handling = skip` on the skin's own Bang ib hash,
which hid her bangs with NO mod installed. The remover was right and did not change. `GIMIFixer`
now renders `appendedSections` into the block before the boilerplate wraps it, and the section is
named `...IBRemapHide`. A fix -> undo cycle over the original Bennett3 master and BennettIdentity
brings every `.ini` back to the original with no `Remap` text left; the old layout, rebuilt by hand
and undone the same way, leaves the section and a comment behind. **Anything a fix writes outside
its own block is something the undo cannot take back** -- mods fixed before this still carry the old
section, and need it deleted by hand.

**The debugging lesson is worth more than the fix.** Four mechanisms were proposed and tested before
the text was instrumented: a hash-key arity mismatch (real, but a different bug), the version bucket
(disproved -- the lookup resolves at 6.1, 5.7 and 4.0 alike), the remover stripping it (disproved by
running undo), and the assembly path (disproved by grep). Each cost a build. Printing the string at
the point it is built, and again at the point the file is written, settled it in one run. **When a
feature produces no output, find out where its output DIES before theorising about why it was never
made** -- see Overview's habit 38.

<br>

### A BAND LEGEND IS PER OBJECT, NOT PER CHARACTER

`MaterialBandRemapFilter`'s table maps a light map's alpha bands from the source's legend to the
target's, and the same band number means different materials on different objects of one character.
Band 0 is Bennett's silver hair on his **head** and his dark cloth on his **body**, and a colour
gate does not separate them: the gate that correctly takes 84.7% of the head light map (the whole
hair) still takes 6.0% of the BODY's, repainting cloth as hair.

`GIMIComponentFixerConfig::lightMapObjs` restricts the edit to the objects whose legend it describes.
`compressTextures` is the companion: the thing being edited is the alpha, the alpha is a band
SELECTOR, and BC7 re-compression shifts band values -- so a legend edit and lossy compression must
not be switched on together.

<br>

## FIXING A MERGED MASTER: EVERYTHING IS BEHIND `run =`, AND EVERYTHING IS PER BRANCH (2026-09-16)

The first in-game run of the compiled reverse direction on a twelve-variant merged master came back
with two symptoms that look unrelated and are one bug: **every surface pale and flat**, and **the
lower body missing** on the variants that were tested.

**A merged master's `TextureOverride` is only `hash`, `match_first_index` and `run =`.** The buffer
reads had been taught to follow the call; four others had not, and on a master all four came back
empty:

| read | what it concluded | what it did |
| --- | --- | --- |
| `ps-t2` | "the two-register layout" | left the mod's NORMAL map at `ps-t0`, where the target's shader reads the diffuse -- pale, flat, unlit |
| `ps-t0`/`ps-t1` | "this slot has no textures" | no `NNFix`, no per-member re-binding, and `membersDiffer()` saw no disagreement, so a merged object's SECOND member was never drawn |
| `drawindexed` | "the mod draws nothing itself" | added `drawindexed = auto`, which draws the TARGET's original index range rather than the merged buffer's |

**The picked-variant path was right the whole time**, which is exactly why it survived: a single
variant binds all of this on the section itself, and the prototype can only fix a picked variant
(its own `--variant` help says so). Fix the same variant both ways and read the two outputs side by
side -- that is what found it in one pass, after three careful diagnoses of the screenshots had
missed.

**And a merged master is not one mod, so a number measured once is wrong eleven times out of
twelve.** An appended member draw's count and offset come from the index buffers of the branch being
drawn, and those differ per branch -- 44334/39219 in the first variant and 124380/25971 in the
fourth. `RegBottomAdd` lands one block at the section's own depth, outside every `if`, which is
right precisely when the addition does not depend on which branch is taken. `RegBranchAdd` is the
other case: it puts the block INSIDE each branch, with the entries computed from the condition that
branch runs under, so satisfiability picks the buffers and nothing is indexed by variant number.

Two things fall out of putting it in the branch rather than the section:

- **The `.ini` also draws the FIRST member where the mod does not.** Four of that master's twelve
  branches issue no draws of their own -- they leave it to the whole-ib override, which the remap
  takes away. Whether the mod draws for itself is per branch too.
- **The fix call lands correctly again.** A draw added to the section makes a part that both
  `run =`s and draws, and `RegDelimitedAdd` treats a content part as atomic: it takes its call
  before that part's own draw and counts every path covered, leaving the draws inside the callee
  with none. Keeping the branch's additions in the branch never creates that part.

**And the VERTEX COUNT is per branch, which is the one that hides half the model.** `draw =
<count>,0` in the blend override says how many vertices the re-issued vertex pass covers, and a
merged mod already gives a different one per branch because its variants are different meshes --
26088, 23851, 39097, 39577 on the twelve measured here. Replacing all of them with the first
branch's total draws that many vertices of every variant, so anything past it is **not there**: on
the Shirtless variant, 28785 of 41794, which is the legs, the back of the hair and the eyes. It
reads as a model with pieces deleted rather than as a count that is too small.

`override_vertex_count` is the same number and cannot be per branch -- the section it goes in
carries no conditions to vary it by -- so it takes the LARGEST, which is what a buffer has to be big
enough for.

**The general form is worth stating once: on a merged master, ANY number measured from the mod's
files is per branch.** The buffers, the index counts, the vertex counts, whether the mod draws for
itself -- each one differs between variants, and each was measured once from the first. A number
that is right for branch 0 and wrong for eleven others looks exactly like a number that is right,
because the first variant is the one that gets looked at first.

<br>

The check is arithmetic, not a spot check: for every branch, the last appended draw must be
`(|member 2's ib|, |member 1's ib|)` read off that variant's own files, and a branch whose member is
`ib = null` must append nothing. All twelve pass, and variant 003 comes out at `25971, 124380, 0` --
the same numbers the picked-variant oracle produces.

<br>

### And the FORWARD direction, through the same helpers (2026-09-16)

The split (`GIMIComponentFixer`, a classic mod onto a skin of several components) had none of
this. It read each buffer with `firstVal` off the matched section, so on a merged master it found
no blend, no position, no index buffer, and gave up -- and **a fixer that gives up still renders
every graph the parser handed it**, under the SOURCE's names. On the maintainer's Bennett3 master
that appended a raw copy of the author's own sections after the remap header on every run, which the
remover cannot tell from the author's and so never strips: two full copies had accumulated in the
live `merged.ini`, in `Bennett3_pristine` and in `RemapBKUPmerged.txt`. Everything before the first
`; --------------- Bennett Remap ---------------` line is the author's. **An early exit that is not
a deliberate "write nothing" is a polluting exit** -- and since 2026-09-16 there is no other kind in
either multi-component template: every early return goes through `giveUp`, which swaps the fixer's
edits for a `GraphGroupRemove` over every group, withdraws the parser's downloads, and logs why.
The fixtures that proved it null every `ib =` in a real mod, forward and reverse: before, 16 and 21
raw source-named sections after the header, counted as a fixed `.ini`; after, none, no downloads,
and the folder's file count unchanged. The `.ini` is still counted as fixed -- a skip would be more
honest about a real failure, and is not what was asked for.

**The branch machinery is the library's.** A value together with its condition is
`GraphCollect::rowsOf` over `IniFile::sectionGraph` (in the file's own `Z3Context`); which of them holds
under a query is `GraphCollect::valueUnder` / `onlyUnder` / `anyUnder`; the states are
`GraphCollect::states`; and a key SET or removed per branch -- how both directions write a per-branch
`draw` -- is `RegBranchAdd::perBranchReplacements` / `perBranchRemovals`. Until 2026-11-02 all of this was one
class, `ModBranches`, which repeated the graph walk and is gone. None of it knows blends, slots or direction, deliberately:
single <-> multi exists only because Yelan and Bennett are old, simple models, and the thing this
is for is a multi-component -> multi-component fixer (every WuWa character, every future GI one).
`VGSplitGroupResBuilder`
took a per-group resolver to match `VGMergeGroupResBuilder`'s, since the split needs every drawn
object's index buffer OF THAT GROUP'S STATE and one config hands every state the first one's -- which
the group's own `ib` member is then not one of, and the split throws.

**The states are not the blend's branches.** The first forward build enumerated branches from the
blend alone, which is right for a master whose every `CommandList` is one `$swapvar` chain. A real
HuoHuo-over-Bennett mod ships an eleven-frame **animation** master that binds ONE blend for the
whole frame range (`if $swapvar >= $frameStart && $swapvar <= $frameEnd`) and a different index
buffer per frame: by the blend there is one state, by the index buffers there are eleven.
`GraphCollect::states` refines the states by every per-branch list in turn -- a state splits into one
per value satisfiable with it -- so the result is every combination that can actually be selected
(`2 hats x 3 coats` is six). That mod's frames happen to keep identical vertices, so its output
cannot tell the two enumerations apart; `core/tests/GraphCollect_States_test.cpp` can, and asserts the
blend-only enumeration's one state beside the real eleven. The per-branch `draw` of a blend branch
is the LARGEST of the states it is drawn in.

Acceptance: every sample the change could touch is byte-identical to the previous build -- the
twelve-variant reverse master (322 files), three YelanTranquil mods and five forward mods -- except
Bennett5, and Bennett5's difference is two `.ini` files the previous build had written as that raw
source-named pollution while COUNTING them fixed: the animation master is now a real per-frame fix,
and its stale `DISABLEDmerged.ini` (whose ten other variants name `.buf` files the author never
shipped) is now skipped with the missing file named, instead of polluted. On a clean copy of Bennett3
the master comes out with `draw = 10034 / 9932 / 10034 / 9932` per branch (each equal to that
branch's own written blend / 32, a check shown to fail on a copy with the draws equalised),
`override_vertex_count = 10034`, and all 24 generated index buffers valid against their blends and
declared R32.

**Still open, both directions:** the light map band legend's diffuse gate is one filter per object,
built from the FIRST branch's diffuse (Bennett3's diffuses happen to be identical across branches;
its light maps are not).

**The register trim is ported (2026-09-16).** The compiled split never carried the prototype's
`trimSlotRegisters`, so a mod binding `ps-t2`/`ps-t3` -- Bennett3 does, merged or not -- came out with
the Eye binding a metal map and shadow ramp her Eye slot does not read, and the Body binding `ps-t2`
TWICE, the mod's metal map after the shifted light map, band move and all. It is now
`GIMIComponentFixerConfig::Component::slotRegisters` (empty = no trim, which is what Yelan's config
still is) and a `RegRestrict` that runs after the shift -- a general register edit now, with its
binding and tests, rather than the fixer-local class it started as. The rule is **per part, not per section**,
which is where the prototype's line-by-line version would have gone wrong on a master: `ps-t2` is
bound once in EACH branch of a `CommandList`, and a per-section "seen" set drops every branch's but
the first. A checker that tracks parts reported 48 violations on the previous build's Bennett3 output
and none on the new one, with the same 48 Body and 16 Eye bindings kept; only `.ini` files moved,
and every other forward and reverse sample is byte-identical.

<br>

## Undo is only as complete as what the fix wrote INSIDE its block (2026-09-16)

The default remover (`RemapIniRemover`, every mod type uses it) takes **everything between a fix's
boilerplate lines**, and outside them only a section whose name carries `Remap` AND whose hash it
can attribute to the mod type. Anything else a fix writes survives an undo, and a survivor is not
harmless: the component-hide section was appended after the block, so undoing a Bennett ->
BennettAdventure fix left `handling = skip` on her Bang ib hash and hid her bangs with no mod
installed at all. Three rules came out of it:

- **Write inside the block.** `GIMIFixer` renders `appendedSections` there now. Check any new
  template output with a fix -> undo cycle on a scratch copy of an ORIGINAL mod, comparing every
  `.ini` with the original section by section -- `Tools/Misc/Diagnostics/fixUndoCycle.py <original>
  <scratch>` does exactly that -- and rebuild the OLD layout by hand once, to see the check fail.
- **A fixer that gives up must write nothing.** Both multi-component templates route every early
  return through `giveUp`: a `GraphGroupRemove` over every group, the parser's downloads withdrawn,
  and a log line. Before that, a fixer that gave up rendered the parser's graphs under the SOURCE's
  names, after the header -- counted as fixed, invisible to the remover, and appended again on every
  run.
- **An undo over a POLLUTED file removes the author's own sections.** Raw copies carry the author's
  section names, and the remover takes a name everywhere it occurs, so on Bennett3 an undo deleted
  13 of the master's real `TextureOverride`s along with the copies, and deleted `BennettFace.ini`.
  Such a mod cannot be repaired by undoing it; restore it from an original (Overview habit 40).

<br>

## Triage: a merged mod that works on one variant and not the others (2026-09-16)

Check these in order; the first is not a code problem at all, and it is the one that cost a session.

1. **Every `.ini` of the mod must switch variants the same way.** A merge onto one target object
   writes `<name>RemapFix1.ini` beside the master, and the game loads both. If the two files'
   `[KeySwap]` sections differ, the two files sit on different `$swapvar` values, and one draws the
   head of one variant over the vertex buffers of another -- a blob on every variant but `0`, where
   both start. The maintainer hit this by editing one file's keyswap. Diff the `[Constants]` and
   `[KeySwap]` sections of every `.ini` in the folder before reading a line of fixer code.
2. **Is it per BRANCH?** Every number measured from a merged mod's files is per branch: buffers,
   index counts, vertex counts (`draw = N,0`), whether the mod draws for itself. Check each branch's
   `draw` against the blend it binds (blend bytes / 32) and each generated ib's largest index
   against that branch's vertex count; a value right for branch 0 and wrong for the rest is the
   standard shape of this bug.
3. **Are the STATES right?** The mod's states are not any one register's branches: an animated
   master binds one blend over its whole frame range and a different ib per frame
   (`GraphCollect::states`, "And the FORWARD direction" above).
4. **Did a variant name files the author never shipped?** A stale `DISABLED` master whose variants
   reference missing `.buf` files is skipped with the file named; that is correct, not a regression.

<br>

## Closing out a remap: where it is documented (2026-09-16)

A remap is not finished when it works in game. **Five** places carry every character, and a new
pair needs all of them (the list was three until 2026-09-20, and the two additions were each wrong
for months before anyone looked):

| file | what to add |
| --- | --- |
| `Docs/src/commandOpts.rst` | one row per mod type in the mod-type table, alphabetical: the **Game** cell (`GI` / `WuWa`), the aliases one per line, and the identification sentence in the same style as its neighbours --- the classifier regex for a GI character (`(name)((?!skinsuffix).)*` for the base, `(nameskin).*` for the skin), and for a WuWa one the `vb0` hash instead, because a WWMI `.ini` names its sections after the draw slot |
| `Anime Game Remap (for all users)/api/README.md` | the same rows in its markdown table |
| `Anime Game Remap (for all users)/apiMirror/README.md` | **and again here** --- the two READMEs are meant to be identical, and the mirror is the one that gets forgotten (Overview's "`apiMirror` rots silently") |
| `Docs/src/remapGrading.rst` | one entry per DIRECTION, alphabetical, with a grade and the known limits in plain words -- what the fix cannot express, what it approximates, what a mod could do that it would misread. The grade is the maintainer's call; propose one next to the closest existing pair and say so |
| `api/src/py/FixRaidenBoss2/constants/ModTypes.py` | one `Name = (GIBuilder.name, )` (or `WWMIBuilder.name`) line plus its docstring entry. This is the list the CLI's `--help` used to print, and it had been six characters behind since Yelan --- see "Adding a `ModTypeId`" step 9 |

**Generate the rows from the library rather than reading them off `GIBuilder.cpp`.** Import the
built package, walk `GIBuilder`/`WWMIBuilder`, and diff `{name: (game, sorted aliases)}` against
what each table says: the first time that was done (2026-09-20) it found a character the docs had
**misspelled** --- `BarabaraSummertime`, a name no `--types` argument could ever match --- and an
alias the library had and the docs did not. Both had been published for months and neither is
visible by reading. The aliases still come from the maintainer's own list in
`constants/{GI,WWMI}Builder.cpp`; the point is that the *transcription* is what fails.

**And regenerate `core/xml`** (pinned Doxygen 1.17.0, from `api/src/cpp/core`, about a minute) to
keep that committed artifact in step with the headers. **It does NOT put the character on the
published site, whatever this paragraph used to say** (corrected 2026-09-25): `coreAPI.rst` lists
framework classes by hand, names no character fixer at all, and a built site has ZERO pages
mentioning `SanhuaExorcistFixer`, `CitlaliWhisperofStarsFixer` or `BennettAdventureFixer` --- so
grepping the rendered pages for a new character's class finds nothing and means nothing. What the
regeneration is for is the artifact itself, which anyone reading `core/xml` or splicing one class
into it depends on.

Expect the diff to be far bigger than the change and **not** for the reason the note below it gives:
on 2026-09-25 a regeneration changed 430 tracked files and `--ignore-cr-at-eol` shrank that by
nothing, because it is Doxygen emitting each file's include-graph nodes in a different ORDER between
runs, not line endings. 27 files were genuinely new, 6 of them the character's. Then rebuild the docs
(Overview habit 42) and compare the warning COUNT against a build from before --- 163 either side,
in that case. When a later change retires a limitation you wrote here -- 16-bit index
buffers, say -- remove the sentence in the same change.

<br>

## Recipe: a classic-shape mod onto a multi-component skin (Bennett and after)

Every GI character from Bennett on is a skin of several components, so this is the shape the
next remaps take. In order, with what each step needs and where it came from for Yelan:

1. **Hashes and slots of the target, per component.** A frame analysis of the skin in game
   (`FrameAnalysis-<Skin>-<date>`), read with `Tools/VGRemapFinder`'s `DumpMod.fromFrameAnalysis`
   or `Tools/Misc/Diagnostics/boneCentroids.py --hashes`: each component's `position_vb` /
   `blend_vb` / `texcoord_vb` / `ib` / `draw_vb`, and the `match_first_index` of every object
   the game draws through it (its SLOTS -- Tranquil's Body had three, A / B / C). Which slot a
   mod should be drawn through is decided by the slot's shader: read the registers the game binds
   on it (a normal-map layout wants `ORFix`, the plain one `NNFix`). Note the face diffuse hash.
2. **The vertex-group rows, one per (source, component)**, through the finder with the target as
   a multi-component character (its README's "Characters of several components"), into
   `VGRemapData.cpp` as `("Src", "") -> ("Skin", "Comp")` rows plus the reverse rows. Then the
   identity mod of the SOURCE (`Tools/Misc/Prototypes/identityMod.py`) and `modTally.py
   --remap Src Skin Comp` to see every used group has an entry, and `boneCentroids.py` for every
   chain the finder mapped onto a limb (the jacket-flap lesson).
3. **The strategy per component.** Negative index for a component that should draw the whole
   mod trimmed to its own bones (Tranquil's Bang: the hair), graph cut for the rest. The
   prototype's `ComponentSplit.py` / the core's `VGComponentSplit` print the coverage: every
   source triangle drawn by exactly one component, or the strategies are wrong.
4. **The band legend of the target**, read off ITS textures at its vertices (a frame analysis
   dumps them), against the source's read off the source's identity mod. The table goes into
   the character's `liftBands`-style filter; keep the skin lift diffuse-conditional.
5. **Prototype it from Python first** (`Tools/Misc/Prototypes/yelanTranquilFix.py` is the
   template: a runtime `ModType` with pseudo targets, one fixer per component) until four mods
   look right in game -- the identity and three downloads -- then transcribe:
   `IniFixData/<Src>/<Src>Fixer.cpp` building a `GIMIComponentFixerConfig`, three (or however
   many) `ModTypeId`s as targets only, hash rows, `IniFixBuilderData` rows, and `runCompiled.py`
   against the prototype's output until every buffer is byte-identical.
6. **Then do the reverse direction**, which is its own template -- see the next section.

## CITLALI IS COMPILED: the third component remap, and two bugs the template had all along (2026-09-21)

`Citlali -> CitlaliWhisperofStars` is `makeGIMIComponentFixer` with a config in
`IniFixData/Citlali/CitlaliFixer.cpp` (three rows, Body / Bangs / Eyes, at toVersion **6.7** because
the skin's hashes are filed there) and `makeGIMICharParser` in `IniParseData/Citlali/`. The prototype
(`Tools/Misc/Prototypes/citlaliWhisperofStarsFix.py`, confirmed in game on her identity mod and one
real mod) is the oracle: on both, the compiled output is semantically identical `.ini` by `.ini`
(`Tools/Misc/Diagnostics/abIni.py`, which pairs several `.ini` per folder now) and all 17 generated
files match by content. What the port needed, in order of how much it matters:

* **A MOD'S OWN DRAW RANGES HAVE TO GO THROUGH THE SPLIT.** A mod with toggles draws an object as
  several ranges, `drawindexed = <count>, <start>, 0`, one per part a toggle shows -- nine for her
  body on `Citlali1`. The template carried them through unchanged: the head asked for 23439 indices
  of a split buffer holding 20451 (the Bangs took 2988), and because the split also removes triangles
  from the MIDDLE (her eyes sit inside her body), every range after the eyes drew the wrong
  triangles. Bennett's prototype had the opposite bug -- every count replaced with the full split
  size, so a toggled object drew once per range with nothing left to hide. Now each range is mapped
  through `VGComponentBuffers::keptTriangleIds` (the source index of every kept triangle, bound and
  tested): new start = kept triangles before it, new count = kept triangles inside it; `auto` is left
  alone. Only for a mod that does not branch -- a merged master's ranges belong to whichever variant's
  buffer each branch binds, and are left as they were (open).
* **THE COMPONENT TEMPLATE NEVER HAD `PerPath`.** "Both templates pass it" meant the classic and the
  merge; this one used the default, one fix call before every `drawindexed`, and nine ranges on one
  path became nine `ORFix` calls -- which `fixCallPaths.py` reports and which renders flat green on
  every other range. Nothing it had been checked on drew twice on one path.
* **A MOD'S OWN `ORFix` CALLS ARE KEPT when they are already the right ones (2026-09-22).** `PerPath`
  assumes a section never rebinds its `ps-t` registers after drawing -- its own doc said so, measured
  over 33030 sections -- and `Citlali3` does: bind, `ORFix`, draw, bind again, `ORFix`, draw. Dropping
  the mod's calls and re-adding one per path left the second binding un-reslotted: flat green over
  every cloth part in game, while `fixCallPaths.py` reported 0, because it counts a call made TWICE and
  this is a call MISSING (`Tools/Misc/Diagnostics/unfixedDraws.py` is the check that sees it, 32 of 42
  draws on the broken output). The fix is what the pure-Python original always did: an object on the
  normal-map layout (no shift) whose section already calls `ORFix`, drawn through an `ORFix` slot,
  keeps the author's calls where they are. The prototype looked right on this mod only because its
  register trim, deduping across a whole section, had deleted the second binding outright.
* **A MERGED MASTER'S FALL-THROUGH DOWNLOAD ANSWERED FOR EVERY STATE (2026-09-22).** A master binds a
  buffer in an `if $swapvar == 0 / else if == 1` chain with no `else`, so the parser covers the path where
  neither holds with the GAME's buffer as a download, referenced UNCONDITIONALLY at the top of the root
  section -- where the chain, run after it, overrides it on every real path. But a branch list reads root
  first and `GraphCollect::valueUnder` takes the first compatible value, so the download was every state's
  answer. In the default `Normal` mode downloads are fetched in `fixResources`, AFTER the fixer reads
  them, so a first run threw `Unable to open file ...RemapDL.ib` and skipped the master (`Citlali4`);
  with the download on disk (a Bennett master on any later run) the split quietly remapped the game's
  own buffer in place of the mod's. Now a branch list holding any file of the mod's own drops its
  downloads (`preferAuthored` in `GIMIComponentFixer.cpp`), and a state through a download is skipped
  when another state is fully authored, or when the download is not on disk -- so the output cannot
  depend on what an earlier run fetched. Two things that looked like part of it and were not: `Normal`
  mode's dangling `...RemapDL` references are downloads that 404 while `Data/Mod Downloads/GI/Citlali`
  is not on `master` (use `--download Disabled` until it is), and three dangling split files came from
  starting on a folder the PREVIOUS build had fixed -- a variant's undo deleted files named like the ones
  the master had just written. From an undone copy (`--undo`, then fix) it is 0 dangling, twice over.
  Every regression run above uses `downloadMode = "disabled"`, which is why none of this showed there.
  The same download then reaches the RESOURCE pass: the collect hands the unconditional download ib to
  every group beside the mod's own, and `VGSplitGroupResource` threw "is not one of the index buffers the
  split was given" -- skipping that variant's whole group (its Blend and Position). A member that is a
  parser download the split was not given is now written EMPTY: the fall-through path draws nothing and
  its reference resolves. `Tools/Misc/Diagnostics/unfixedDraws.py` follows `run =` into the file's own
  command lists now; before, a master binding and calling `ORFix` inside one read as 4 unfixed draws.
* **TexFx's registers are not the target's slots (2026-09-22).** The slot trim (`Component::slotRegisters`,
  `RegRestrict`) governed every `ps-t<n>`, so a mod's `ps-t69 = ResourceTransparency` was deleted while its
  `run = CommandList\TexFx\TN.0` stayed -- the lace frill of a Citlali skirt, alpha-cut through TexFx,
  vanished in game. `ps-t69` / `ps-t70` (`IniKeywords::PsT69` / `PsT70`) are TexFx's inputs, not a slot any
  target lists, and are exempt now. The check: every TexFx call inside a fix block has its `ps-t69` beside it
  (0 of 4 before, 4 of 4 after on `Citlali4`).
* **A TexFx call is a REQUEST that the next outline draw serves, and on a skin that draw may be a slot
  nothing was remapped onto (2026-09-22).** Keeping `ps-t69` brought the frills back and a "shiny sticky
  web" between the arms and the hair with them. `run = CommandList\TexFx\TN.0` draws nothing: it sets
  `$use_default_shader = 2`, and TexFx's `OutlineTransparency` shader regex serves that on the NEXT
  outline draw it sees, with `drawindexed = auto`. On base Citlali that draw is the mod's own. The
  skin draws Body slot B's outline (first index 60888) BEFORE slot A's, so the request the mod's slot A
  made in the G-buffer pass was served on slot B's skipped draw -- TexFx's custom shader drew the skin's
  whole ib (124851 indices) over the mod's remapped vertex buffers. It was not in the G-buffer at all,
  which is why removing `ps-t69` from the Bangs and Eyes changed nothing. How it was found: a strip of
  one render target (`o1`) cropped at the arms after every draw of the pass (draw 58 is where the
  sleeves turn white), then `logDraw` on that draw showing `[customshader\texfx\transparencynatlan.0]
  drawindexed = auto -> DrawIndexed(124851, 0, 0)` on an ib the fix skips. **The fix:**
  `GIMIComponentFixerConfig::unremappedSlots` -- per remapped component, the skin's other slots' first
  indices -- writes one `TextureOverride` per slot (`hash` + `match_first_index`) setting
  `$\TexFx\use_default_shader = -1`, only when the mod's `.ini` calls TexFx. A slot's `TextureOverride`
  runs before the shader regex on the same draw, and slot A's own outline draw sets the request again
  itself, so nothing the mod asked for is lost. **Any component skin with more than one slot per
  component needs this row filled** -- Bennett's and Yelan's slots should be checked the same way the
  first time a TexFx mod goes onto them.
* **`sourceLayout`** (`Plain` default / `NormalMap` / `Detect`): Bennett's sections are the plain
  two-register layout, so the template always shifted them up and invented a normal map. Citlali's
  are already the normal-map layout, and the shift would have put her normal map where the shader
  reads the diffuse. `Detect` reads it per object (`ps-t2` bound => normal-map layout) -- NOT a safe
  default, because some Bennett mods bind a metal map at `ps-t2`.
* **`faceSwapOnlyFromDiffuseReg`**: the two-way face swap is right for a pre-6.x mod and wrong for one
  built from a 6.x dump (every identity mod). With it on, the swap runs only when the mod binds its face
  diffuse at `ps-t0`, and the face file is also looked for at `ps-t1`.
* **`GIMICharParserConfig::faceDownload = false`**: the face download is registered at `ps-t0` only,
  so a `ps-t1` mod "misses" it -- and a download folder that is not yet on `master` 404s into a
  dangling reference. A face section only exists because the mod overrides the face, so for Citlali
  the download could only ever fire wrongly.

All five default to the old behaviour, and fixing Bennett, Yelan and Klee mods before and after every
step stayed byte-identical (a snapshot taken with the OLD build first, per Overview's habit 56 --
the prototype-vs-compiled A/B cannot see a change that lands on both). And two checks lied on the
way, which is the usual story: `abIni.py` compares by line MEMBERSHIP in its diff printout, so nine
`ORFix` lines against one showed up only as "the section differs", and the prototype's register trim
deduped across a whole section and dropped the mod's own `$six` toggle's `else` binding -- the
compiled `RegRestrict`, per part, was the right one.

<br>

## AND IT IS COMPILED (2026-09-22): the transcription, and what it cost to check

`data/Ini{Fix,Parse}Data/CitlaliWhisperofStars/` plus one row in each builder table. The prototype
stays the ORACLE: `Tools/Misc/Diagnostics/abCitlaliRev.py` fixes two scratch copies of a mod -- one
through the prototype's `CppStrategyOverrides`, one through the compiled tables with no override at
all -- and compares the `.ini` semantically and every generated file by CONTENT. **All six mods are
identical**, so the transcription introduced nothing.

**AN A/B OVER A MOD THAT DOWNLOADS IS NOT DETERMINISTIC, AND THAT COST TWO ROUNDS OF READING IT AS A
CONFIG BUG.** A download that fails to land changes the band output (the open "a downloaded texture
that does not land" bug, which makes the same mod fixed twice give two different light maps), so the
two sides differ over a file NEITHER config chose -- on a different mod each run, and on a different
SIDE each run: once the prototype was missing `...BodyADiffuseRemapDL.dds`, the next run the
compiled side was. What settles it is listing which files differ and seeing one of them `ABSENT`.
**Pass `--noDownload` (the prototype takes `--download disabled` now, which is the same switch the
old-vs-new benchmark had to give BOTH sides) and the comparison is exact**: all six mods, `.ini`
semantically identical and every generated file identical. Compare that way to judge the CONFIG, and
without it to exercise the download path.

**And the runner must judge by the DIFF, not by `abIni.py`'s exit code** -- that also exits non-zero
for "no remap block -- the fix did not run on it", which one of these mods has legitimately (a
shared `Face.ini` carrying none of the skin's hashes). A fact about the MOD, true of both sides, was
reading as a prototype-vs-compiled difference. The relaxed verdict was proved not to blind the
oracle by changing ONE binding on the compiled side and requiring it to be caught.

**Three things specific to this pair**, none of which YelanTranquil's or BennettAdventure's rows need:

* **The parse row is at 6.7, not at Citlali's 5.3.** A skin's assets are filed at the version they
  shipped in, and `downloadVersionFolder` has to agree with the row. It is the first GI parse row
  above 6.1, which is why the version-set assertion in `BuilderData_test.cpp` moved too.
* **`targetLayout` and `texRegsByName`**, the two template options this remap added. Both are
  default-off, so no compiled character moved -- the regression set is byte-identical across every
  step of this work.
* **The Bangs and Eyes set `donorNormalMap`.** Citlali READS a normal map where Yelan and Bennett do
  not, so a slot borrowing another's textures needs the donor's NORMAL map downloaded as well.

**THE TEST COUNTS WERE ALREADY THREE ROWS STALE BEFORE THIS REMAP TOUCHED THEM.** `BuilderData_test`
asserted 63/132/51 against a real 64/135/53, `ModTypeRemaps_test`'s oracle-size check said 51 with 53
rows present, and `VertexCounts_test` said 49 with 50 -- all left behind by the Chisa pair, because
**nothing builds `core/tests`**. Four suites failed the moment this session compiled them, and only
one failure was this session's. **PRINT the size before believing the arithmetic in the message**:
each of these carries a comment deriving its number from a history, and the derivation had drifted
from the table. A one-line `std::printf` of the three sizes settled all of it in one run.

<br>

## CitlaliWhisperofStars -> Citlali: the reverse, PROTOTYPED AS NOTHING BUT A CONFIG (2026-09-22)

`Tools/Misc/Prototypes/citlaliFromWhisperFix.py` is a `GIMIComponentParser.Table` and a
`GIMIMergeFixerConfig` handed to the bound `GIMIComponentParser.parser` / `makeGIMIMergeFixer` and
registered on `CppStrategyOverrides` -- the first prototype with no hand-rolled `.ini` step at all.
Its only custom code is the light map band move, because `MaterialBandRemapFilter` has no binding.
Everything else it needed went into the library, each default-off (1588 files over ten mods, five
through the merge template, byte-identical before and after):

* **`GIMIMergeFixerConfig::targetLayout`.** The merge template assumed a PLAIN target and dropped
  every source normal map under `NNFix`. Citlali reads normal map / diffuse / light map at
  `ps-t0/1/2` under `ORFix`, the skin's own layout: `TargetLayout::NormalMap` passes it through,
  shifts a plain slot UP, and issues `ORFix`. `downloadPrefix` is bound too.
* **`GIMIComponentParser::Slot::donorNormalMap`.** A texture-borrowing slot (the Bangs, the
  Eyes) downloaded its donor's diffuse and light map only, so on a normal-map target it read
  whatever normal map the game had bound.
* **A merged member is compared with what is BOUND before it**, not with the representative's
  textures. The Eyes borrow Body A's set and follow Body D, which binds its own, so the eyes drew
  Body D's atlas. Latent in the template since Yelan; nothing before had that member order.
* **The classifier counts a multi-component skin's COMPONENT hashes for the skin**
  (`GlobalIniClassifiers.cpp`). HashData files them under `<Skin><Component>`, so the skin owned no
  identifying hash, and a mod naming its sections `Citlali_WhisperOfStars...` (no keyword matches the
  underscore) classified as plain Citlali and was fixed as nothing. And do NOT pass
  `forcedModTypeIds` in a prototype: forced, a mod's `Face.ini` -- shared face meshes, none of the
  skin's hashes -- had a whole downloaded body invented for it and drawn over the mod's own.
* **`GIMIMergeFixerConfig::Slot::outline`, on `RegBottomAdd`'s new `condition`.** The first in-game
  run of the identity mod had the skirt's lining BLACK and a dark edge by the hair. A frame dump
  settled it where three hypotheses (two-sided rasterizer, ramp, band) could not: the lining was
  lavender after the G-buffer draw and black after the OUTLINE draw (vs `67fd126e`), which wrote
  4890 pixels outside the silhouette -- an extruded hull. The skin outlines its dress (Body B, C)
  with outline shaders of its own (`077848d1`, `57c73a33`); merged into Citlali's body they go
  through hers, and the far panel's hull covers the lining. `outline = false` puts the member's
  block under `if vs != 037730.0` -- the `filter_index` ORFix gives EVERY outline vertex shader, so
  no shader override of our own is needed. Two in-game tests decided it: gating the whole body
  cleared the black and removed every outline, gating only B and C cleared it and kept the rest.
  **The first test copies were never loaded** -- they were in `GIMI`, not `GIMI/Mods`, and the
  maintainer reported "no change". Check what is in `Mods` before reading a result.

* **Pick the target object by SHADER FAMILY before bones.** The skin's Bangs is 35% head-only bones
  and 0% body-only, so it went to Citlali's head -- and came out a dirty greyish pink with a black
  edge, while her long hair (in Body A, sent to her body) matched the skin. Citlali's head draws with
  its own pixel shader (`ccc17504`); the skin draws ALL of its hair with the normal-map body shader
  (`92544cbc`). A light map channel theory (shadow-threshold green 0 on 56% of the skin's hair
  texels) was tested in game and changed nothing; sending the fringe to her body fixed it. Citlali's
  head then receives no slot and stays hidden by the whole-ib skip. The same lesson the WuWa remaps
  already wrote down: which draw a part goes through is decided by what SHADER renders it on the
  source.

* **GIMI's newer texture API is normalized as sections are read** (`GIMIApiNormalizer`, called at
  the end of `IniFile::readIfTemplates`). `Resource\GIMI\NormalMap / Diffuse / LightMap = ref X` +
  `run = CommandList\GIMI\SetTextures` becomes `ps-t0/1/2 = X` + ORFix -- or, with no normal map set,
  `ps-t0/1` + NNFix, which is what `SetTextures` does then. Only in a section that CALLS `SetTextures`
  (a mod setting the names without the call binds nothing), only the PARSED sections (the file's own
  text is written back as it was), built from `RegRemap` and `RegNewVals`. The maintainer's rule:
  every fix speaks the traditional API, and a mod is brought into it rather than every reader taught a
  second spelling. 1 of 466 active `.ini` files in their library uses it.
* **`if` / `else if` / `endif` in ANY case.** `IniFile::isConditionalLine` compared as written, so a
  mod writing `ELSE if` / `ENDIF` had those lines parsed as KEYS (`ELSE if $AD1` = `= 2`), every toggle
  block left open and every toggled part drawn at once -- the hood that was on without its toggle.
  (`IfPredPartTypeTools::getType` already lowercased; only the line detector did not.)
* **A MERGED MEMBER IS CARRIED, NOT REPLACED, for every merge.** Only an object's FIRST member kept its
  own section; every other one was dropped for one draw of its whole range, losing its toggles (a
  hair drew all three of its variants), its draw ranges and where its fix calls sat. Now each is
  copied by the slot remap under a `CommandList...<Mod><Component><Slot>RemapFix` name (`hash`,
  `match_first_index`, `handling` and `ib` stripped), its draws shifted to its start in the merged ib
  (`DrawOffset`, file-local; `auto` becomes its whole range, and TexFx's `$\texfx\_2` draw START moves
  too), and called with `run =` at the bottom of the object's section -- the outline gate becomes a
  condition on that call. A member whose own layout matches a normal-map target keeps its own fix
  calls (so does the first member now: that fixed a first member binding, calling ORFix, drawing,
  binding and calling again); otherwise they are dropped and one per path added. A copy that binds
  nothing of its own gets the member's textures at its top first, or its fix call undoes the previous
  draw's -- a YelanTranquil mod's Eye sections bind nothing. Not carried, and drawn as before: a member
  the mod has no section for (a downloaded component), and any member of an object whose first
  member's ib branches (a merged master's per-branch offsets). Bennett / Yelan output changed in the
  `.ini` only -- every buffer and texture of the ten regression mods byte-identical -- and
  `fixCallPaths.py`, `unfixedDraws.py` and the new `bareFixCalls.py` are clean on all of it.
  **Open:** the FORWARD template's `DrawRangeRemap` does not move `$\texfx\_1` / `_2` either.

* **THE TARGET'S `handling = skip` COMES FROM WHICHEVER COMPONENT HAS AN ib SECTION, not the
  skeleton's.** It is what hides the target's own draws, and a mod that carries only ONE component --
  a CitlaliWhisperofStars mod of the Bangs alone -- has no ib section for the skeleton: the parser
  invents that component's position, blend and texcoord, but its index buffers are invented per SLOT,
  so there is no component-level ib section to remap. The fix then wrote no skip at all, Citlali's own
  head and body kept drawing, and because the position / blend / texcoord overrides apply BY HASH to
  every draw, they drew her own index buffer against the MERGED buffers: a spray of stretched
  triangles (`Images/CitlaliWhisper/6_7/CitlaliBrokenModel.jpg`, 2026-09-22). The donor's own hash
  remap has to go with it -- each component's hashes are filed under that component's name, and the
  skeleton's filter would write `HashNotFound`.
* **AND SO DOES THE `VertexLimitRaise`** (the `other` kind), for the same reason and found the same
  way one screenshot later (`CitlaliBrokenModel2.jpg`): the merged model carries every component's
  vertices -- 41131 where the target's own model has far fewer -- and `override_vertex_count` is what
  raises the target's limit. Without it everything past the limit reads whatever follows in memory,
  which drew a black sheet hanging off the head. The parser does not invent that section for a
  component the mod lacks, so it too comes from whichever component HAS one.
* **AND THE BLEND SECTION'S `handling = skip` + `draw`**, the third of the same shape and the third
  screenshot: they re-issue the vertex pass over the merged buffer, and without them the game runs
  its own with the TARGET's vertex count, so every vertex past it is never skinned -- a black sheet
  again, this time hanging off the rig. Written now when the remapped blend section has them nowhere,
  as a COVER at the section's own depth: `RegNewVals`' `addNewKVPs` looks right and is not, because it
  adds the pair to every part LACKING it, which puts a second copy inside the `if` block the buffer
  collect splices in (and moved Bennett's and Yelan's output, which is how it was caught).
  **THE LESSON ABOVE THE THREE:** each of those sections is made by REMAPPING that section out of the
  mod, so a mod that does not carry the skeleton component has none of them -- and the parser's
  invented sections stand in for only some. When a merge's output looks wrecked, diff its `.ini`
  section-for-section against the same mod's IDENTITY output before reading anything else; all three
  were one `grep` apart, and each cost a round in game.
  **`Tools/Misc/Diagnostics/mergeSanity.py` is the check** (`--merged` for the vertex limit and the
  blend), proved each time by deleting the section from a good output first. None of the three wrecks
  was visible to `fixCallPaths.py`, `unfixedDraws.py` or `bareFixCalls.py`: every one of them passed
  while the model was in pieces, because all three ask about fix calls and none asks what the fix must
  write about the TARGET.

* **A SLOT THAT DRAWS BEFORE IT BINDS WAS TAKEN FOR COVERED.** The parser adds a section-level
  download where the mod does not cover a register, and "cover" meant "binds it ANYWHERE in the
  section" -- an unordered test over a file that is read top to bottom. A root whose first draw
  comes before the register is bound now counts as uncovered
  (`GIMIParser::ParserConfig::drawKey`), and the download lands at the TOP of the section, where
  the mod's own binding still overrides it for every draw after it.
  **THE TWO MODS THAT LOOKED LIKE THIS WERE DAMAGED FILES, AND THE DAMAGE WAS MINE** -- see "a
  normalizer that rewrites the mod's OWN sections" below. With their `ps-t` lines restored, both
  bind before they draw and neither downloads anything, so **no real mod has yet needed this**. It
  is kept because the ordered test is the correct one and it is a no-op on every mod in the corpus,
  not because it was ever shown to fix something. The reasoning it was built on -- that such a draw
  renders with whatever the TARGET had bound -- was sound; the evidence was not.
* **AND THOSE BINDINGS ARE A BINDING GENERATION OF THE FIX'S OWN MAKING, so they need their own fix
  call** (`FixCallForDownloads`, file-local to `GIMIMergeFixer.cpp`). The mod's own `ORFix` sits
  after the mod's own bindings and belongs to a later generation -- it is left where the author put
  it, and a call for the downloads goes immediately after the last of them. This is the "once per
  path per binding generation" rule for the one generation the fix creates; the general form is
  still not a `RegDelimitedAdd` mode (it has `PerSegment` and `PerPath`).
  **The version of this that keyed off the DRAW instead took two rounds to get right**, and both
  mistakes are about `IfContentPart`, not about Citlali. `getValsWithInds` hands back TRUE
  POSITIONAL indices -- the doc says so, and a debugging session that assumed otherwise wasted a
  build -- but those positions are **per PART**, and a `RegPartEdit` is called once per part. The
  section here is three parts, because its `ib` sits inside an `if 1 ... endif`, so the part holding
  the draw has no binding in it at all and "insert between the binding and the draw" never fired.
  What the call belongs to is the DOWNLOAD (a value carrying `IniKeywords::RemapDL`), which is in
  the same part by construction. **A section-level pre-pass cannot stand in for it either**: by the
  time the fixer reads a section, the parser's downloads are already in it, so "does it draw before
  it binds" is false there however true it was of the mod's own file.

* **THE GAME'S OWN REGISTER ORDER IS NOT ORFIX'S, AND A MOD DUMPED FROM THE GAME IS WRITTEN IN THE
  GAME'S.** `ORFix`'s `CommandListReference` reads a ROLE out of a fixed register -- the normal map
  from `ps-t0`, the diffuse from `ps-t1`, the light map from `ps-t2` -- and every branch of its
  `CommandListFixLogic` differs only in where it writes them BACK, per shader. So that triple is the
  input convention, and a remapped section that carries the mod's own bindings and then calls
  `ORFix` has to be in it. **CitlaliWhisperofStars mods are not**: they bind
  `ps-t0 = light map, ps-t1 = normal map, ps-t2 = diffuse`, which is exactly what the GAME binds on
  that draw -- read off an unmodded Citlali frame dump, whose draw of `ib f81f893c` has
  `ps-t0 = fee43ce6`, `ps-t1 = 6982aefe`, `ps-t2 = 88febfce`, and `HashData` already names those
  three `tex_body_lightmap`, `tex_body_normalmap` and `tex_body_diffuse`. Citlali's OWN mods are
  written in `ORFix`'s order, which is why the forward direction never met this.
  `GIMIMergeFixerConfig::texRegsByName` puts every carried binding on the register its resource NAME
  says, `RegValChecks`-style; a name that claims no role stays put, and a mod already in `ORFix`'s
  order (the identity) is untouched, so it subsumes `targetLayout`'s positional shift rather than
  running beside it. **The in-game tell was that every slot the fix had DOWNLOADED and bound itself
  was right while every slot carried from the mod was wrong** -- shoes, eyes and a sleeping mask.
* **AND IT IS THE ROLE READING, NOT THE BINDINGS, THAT MATTERS MOST.** The first version moved only
  the bindings and left the rest positional, which was worse than doing nothing: the light map band
  edit still COLLECTED `ps-t2`, so it rewrote the mod's DIFFUSE and named the result
  `<obj>Diffuse<target>LightMapRemapTex` -- a name carrying two roles, which the new by-name routing
  then sent to the light map register. **Normalise once, before anything reads a register**
  (`buildTexRegNormalize`, pushed ahead of the collects and the slot remap), and every later stage
  sees one layout. A per-slot "which register is the light map on" field cannot stand in for it: one
  real mod binds TWO layouts in a single section -- its own slot, then Citlali's own body -- and no
  single register answers for both. What still has to be name-aware is `readFiles`, which reads the
  three roles off the mod's raw `.ini` before any graph edit runs, and whose answers decide which
  file the band edit reads and which texture a missing role downloads.
* **ONE FIX CALL PER BINDING GENERATION, which is what the invariant has always said and nothing
  implemented.** Normalising a carried binding makes the call MANDATORY: the author of these mods
  binds in the game's order and deliberately calls nothing, so once the fix rotates those registers
  the section needs an `ORFix` it never had. `FixCallPerBindingGeneration` walks a part in order and
  adds one call after the last binding of any generation no call covers -- after the bindings rather
  than before the draw, because the draw can be in a later part (an `if 1 ... endif` around the `ib`
  splits one) or in a section this one calls, where a `RegPartEdit` cannot see it. One call however
  many draws consume that generation, since a second undoes the first. The mod's own later call over
  its own later bindings is left exactly where the author put it. This is still not a
  `RegDelimitedAdd` mode; it is the rule itself, file-local to the merge template.
* **A NORMALIZER THAT REWRITES THE MOD'S OWN SECTIONS WRITES TO SOMEONE'S FILE FOREVER.** An early
  build of `GIMIApiNormalizer` renamed every `ps-tN` in two of the maintainer's live mods to
  `Resource\GIMI\NormalMap` -- three identical keys, `ref`-less, in sections calling no
  `SetTextures`. A fix's own block is rewritten every run and costs nothing to get wrong; the mod's
  own sections are the only copy, and the API's backups are written per FIX, so by the time anyone
  looks they are backups of the damaged file. It was caught because one folder still held a backup
  from before the session (and a `.ini` whose keys repeat is not something an author writes), and
  the damage was reversible only because the rename kept line ORDER and VALUES -- `ps-t0/1/2` in the
  order the run appears, proved against that backup section by section before touching anything.
  **Two rules out of it**: a normalization that can touch a mod's own text must be gated on the
  thing it normalizes (the `SetTextures` call, as it now is -- `CitlaliWhisper1`, a genuine GIMI-API
  mod, was correctly left alone by all three tests), and when the fix's output looks wrong in a way
  the config cannot explain, **diff the mod's own sections against a backup from before the
  session** before theorising about the fix.

* **A FLAT GREEN OR YELLOW-GREEN PART NOW HAS TWO CAUSES, AND THE SECOND IS NOT IN THE CODE.** The
  first is the documented one: two fix calls over one binding generation, which `fixCallPaths.py`
  finds. The second is the maintainer running **their own copy of the prototype**, which lives in
  `GIMI/Mods` beside the mods and goes stale the moment the repo's version gains a config field --
  a copy without `texRegsByName` carries the mod's raw-order bindings AND adds the call that only
  makes sense once they are rotated, which is the same rotation twice. It looks exactly like a
  template bug, it re-fixes the mod in seconds, and nothing in the output says which script wrote
  it. **Read the mod's mtime against the copy's, and grep the copy for the newest config field,
  before reading anything else** -- the fix's own output is evidence about the SCRIPT that ran, not
  about the build. The same trap is written up for the WuWa prototype ("the prototype's copy beside
  it is LF and must be re-synced after every change"); it is not WuWa-specific, and re-syncing the
  copy is part of finishing any change to a prototype the maintainer runs.

* **A FACE DRAW TAKES NO FIX LIBRARY CALL, and the maintainer's answer after testing is flat:
  "NNFix/ORFix does not work well for face in GI" (2026-09-22).** Every one of Citlali's own mods
  agrees -- her identity mod writes the face as `hash = 9fb78572` + `ps-t1 = <diffuse>` and calls
  nothing, and the compiled FORWARD fix writes one as `hash` + `this = <resource>`, with no register
  and no call at all. The face is the one object whose register the config names outright
  (`GIMIMergeFixerConfig::faceReg`), so there is nothing left for a fix library to re-slot, and
  `NNFix` over a diffuse sitting at `ps-t1` reads it as the LIGHT MAP -- a wrong-textured face.
  The merge's face edits now strip any carried call (`removeFixCalls` ahead of the face asset and
  the register swap); no compiled character's output moves, because a mod only ever HAS such a call
  here by carrying one. This one did: its face section is written in GIMI's newer API, and
  `GIMIApiNormalizer` faithfully turns `run = CommandList\GIMI\SetTextures` into the traditional
  call -- a conversion that is right everywhere except the one object the fix binds by hand.
  **`unfixedDraws.py` now skips a binding set of ONE register** for the same reason (a set of one is
  not a set), which was proved not to blind it: deleting a real call from a multi-register section
  is still caught, and so is the face itself the moment it binds a second register.

How the slots were placed, and the band move, are measured in the prototype's header: which of
Citlali's objects a skin slot lands on is read from its vertices' bones through the REVERSE
vertex-group rows against the bones only her head / only her body use -- and then corrected by
shader family, above. Open, found on four real
skin mods and not yet fixed: a representative that rebinds after drawing loses its second `ORFix`
(fixed since -- see the carried members above); a slot whose section binds its textures only AFTER
a first draw gets no download for that draw (fixed since -- `drawKey`, above); the new GIMI binding
syntax (normalized since); and a merged member's own toggles being lost (carried since).

<br>

## CHARLOTTE <-> CHARLOTTEHURLOCK (2026-09-23/24): the fourth component pair, and nine things none of the earlier pairs could show

The first pair run end to end through the thirteen-step pipeline above, by an agent with `Tools/GameView`
and no round trip through the maintainer. Charlotte is ONE mesh (`head` at 0, `body` at 23271, 17790
vertices, texcoord stride 12); CharlotteHurlock is FOUR components -- `Body` (slots A 0 / B 53529 /
C 99756 / D 103914 / E 104172), `Bangs`, `Eyes`, `Camera` -- read off its `hash.json` and a 6.7 frame
dump through `giDrawTable.py`. Both directions are compiled
(`IniFixData/Charlotte/CharlotteFixer.cpp` + two rows onto `CharlotteHurlockBody` / `Eyes`;
`IniFixData/CharlotteHurlock/CharlotteHurlockFixer.cpp` + one merge row back) and both prototypes stay
the oracles: `Tools/Misc/Prototypes/charlotteHurlockFix.py` / `charlotteFromHurlockFix.py`, A/B'd by
`Tools/Misc/Diagnostics/abCharlotte.py` / `abCharlotteRev.py` (clean on every mod, downloads on and
off). The identity mods are byte-checked against the dumps by
`Tools/Misc/Diagnostics/identityVsDump.py`. Confirmed in game on the identity mods, Charlotte1-8 and
CharlotteHurlock1-5.

**Decisions the maintainer made, not to relitigate:** the skin's `Camera` is an ACCESSORY, not part
of her -- hidden going forward, not carried going back (base Charlotte's own camera is a separate
mesh, ib `deb75778`, that her `hash.json` omits and the game draws anyway). `Body` slot E (504 indices,
drawn only in a special pass on shader `c4a3e42f` -- a lens) is not merged either: through her body's
G-buffer pass it would draw opaque.

**1. A hash two characters share votes for NEITHER.** The skin's Eyes `draw_vb` `61b441bd` is
YelanTranquil's Eye `draw_vb` too (the game gives both the same eye buffer; Jahoda's in the asset repo
as well). A hash vote outweighs a name vote, so a CharlotteHurlock `.ini` classified as YelanTranquil
as well, the YelanTranquil fix ran over it, and its header came out `YelanTranquil Remap`.
`GlobalIniClassifiers::populate` now counts claims per identifying hash across every registered type
(own rows plus component rows -- `identifyingHashesOf`) and drops any hash claimed twice before
registering. The rows stay in `HashData` -- a fix still needs the value; it just identifies nobody.

**2. A fix-library path is matched case-insensitively.** Charlotte4 writes
`run = CommandList\Global\ORFix\ORFix`; 3DMigoto matches command-list paths case-insensitively, the
templates' `isFixCall` did not, so the author's call survived beside the re-issued one -- two calls on
one path, an involution undone (flat colours). All four `isFixCall` lambdas (`GIMICharFixer`,
`GIMIComponentFixer`, `GIMIMergeFixer`, `RaidenFixer`) now use `StringTools::equalsIgnoreCase` on the
stripped value. Only Charlotte4 in the whole corpus spells it that way, which is why nothing earlier saw it.

**3. A plain target slot fed a normal-map source needs the registers shifted DOWN.** The skin's Eyes
draw on a plain (`vs 95aa6cdb`, diffuse / light map at `ps-t0/1`) shader while Charlotte's head is the
normal-map layout, so the forward Eyes slot received `ps-t0` normal / `ps-t1` diffuse / `ps-t2` light
map unchanged. `GIMIComponentFixer::buildPlainSlotShift` (when `Component::normalMap` is false): drop
`ps-t0`, then `ps-t1 -> ps-t0`, `ps-t2 -> ps-t1`, per group whose object is on the normal-map layout.

**4. `isKeyFullyCover` counted an EXTERNAL command as covering everything -- and the reverse's whole
outfit was never drawn.** See [Ini Graph Editing](../IniGraphEditing/CLAUDE.md)'s "An external command
covers nothing". The merge carries a member's own section as a command list and appends its draw only
when the copy does not already draw; the identity mod's Body B and Bangs sections end in
`run = CommandList\GIMI\...ORFix` and the check read that as "draws". Charlotte came out in her OWN
outfit with the skin's hair: Body A was the only member drawn. **Found by a frame dump, not a
screenshot**: `handling = skip` was working, draw 43 ran the fix's `DrawIndexed(53529, 0, 0)` and
then the command lists, and none of them had a `drawindexed` -- the log said so in one grep. The same
fix changed three download decisions on the regression corpus, all corrections (a GanyuTwilight master's
dress, a Citlali mod's disabled variant that binds only a normal map and leaves diffuse / light map to
the game).

**5. A mod with NO mesh sections is two different things, and the merge template now tells them
apart** (`IniParseData::hasRemappableContent`, read by the fixer off its parser's `parseData()`):

- **A texture-only recolour** (`hash = <the skin's texture> / this = Resource...`, CharlotteHurlock3):
  every buffer comes from downloads, and the recolour applies wherever the GAME binds that texture --
  never to a download, a custom resource with its own hash. So the remap drew the plain skin. The skin's
  slot textures are now in `HashData` as `tex_<slot>_<role>` (`tex_a_diffuse`, off `hash.json`'s
  `texture_hashes` -- not identifying, the classifier ignores them), and the component parser reads the
  `this =` overrides BEFORE anything is parsed, drops that slot's download for the role, and binds the
  mod's own resource in its place -- on every slot that draws with that texture, a borrowing slot
  (`textureDonor`) included.
- **A file that only WATCHES the skin** -- CharlotteHurlock4's `ToggleMenu.ini`, a help overlay whose
  one section matches the position hash to set `$active = 1`; a namespace-merged mod's master is the
  same shape. Built like a mod it got every object from downloads and drew a SECOND whole skin over the
  real mod's: the two fixes fought over one set of hashes and the model shattered into triangles. It
  now gets exactly what the old script gave `MasterHuTao.ini`: its own sections, renamed, on the
  TARGET's hashes, nothing drawn and nothing downloaded (`GIMIMergeFixerImpl::buildWatcher`). Test the
  overlay in game after the fix (CharlotteHurlock4: Alt+H, and its number-key toggles) -- the maintainer
  asked for exactly that. **Decided before downloads are registered**: once `setupDownloads` has run, a
  download for a register a real section lacks has been ADDED to that section, and the watcher looks
  like it binds `vb0`. The first version checked afterwards and never fired.

And a third case the same investigation found: **a mod with no COMPONENT-level `ib` section** (again a
texture-only one) got no `handling = skip` for the target, because the merge makes the target's skip
out of a component's own. Charlotte's head then drew through her own index buffer over the merged
vertices -- torn triangles down the legs. The component parser now invents the component `ib` section
(`hash` + `handling = skip`) and the `other` (VertexLimitRaise) one when NO component carries one,
named the way a mod names them, so the fix comes out in the identity mod's shape.

**6. A merged member's TexFx registers LEAK into every later member.** On the skin each slot is its
own draw; merged, the members draw one after another in one section, and a register nothing rebinds
stays bound -- for the rest of the section and the passes after it. CharlotteHurlock5 binds
`ps-t70 = ResourceOutlineMap` (TexFx reads `ps-t70`'s RGB as the outline colour) on Body B, and
Charlotte's hair and eyes came out with blue outlines. A carried member that binds `ps-t69` / `ps-t70`
to a resource now clears it after its draw. Bisected in game in two rounds: the lines commented out
removed every blue edge; `ps-t70 = null` after the draw removed the hair's. **Left as it is, by the
maintainer's decision (2026-09-24)**: Body B's OWN outline still reads blue on Charlotte although the
map is a darkened copy of its diffuse -- TexFx's outline on her outline pass, not a leak. It is the
mod author's intended TexFx effect, so the fix keeps it; do not strip a member's `ps-t70` or its TexFx
call to "fix" it. Removing only the `ps-t70` line was being tried when the decision came.

**7. Hair drawn through another shader family is a colour grade** (the WuWa ribbon lesson, on GI).
The skin draws Body A (hair, skin) on `ps 92544cbc`; Charlotte has only `6546504e`. Measured on the
identity mod with a hair-only mask (blue >= green, which skin fails), same pose: on Charlotte the hair
is (194, 150, 164) against the skin's (200, 138, 145) -- lavender -- while the legs move the OTHER
way, so it is the hair, not the lighting. Left alone (no `ColourGrades` equivalent on GI); graded 4.5.

**8. The slot a source object draws through decides its PIXEL SHADER -- and a component's objects do
not have to share one** (2026-09-24). The forward fix drew Charlotte's head AND body through Body
slot A, because a component had one `slotIndex`. Her identity mod looked right that way; Charlotte8
(a dark cardigan) grew black shards sticking out of it, in lighting-shaped patches. Ruled out first,
each by a check rather than an argument: the old reflection keys (`$CharacterIB`,
`ResourceRef<Obj><Role>` -- stripped by the component template now anyway, correct cleanup that
changed nothing), the vertex limit, the two merged `.ini` files binding different buffers (identical),
a missing normal map (the mod ships one). What settled it was **one hand edit in the live
`RemapFix1.ini`**: the body group's `match_first_index` from `0` to `53529`, reload, shards gone.
Slot A draws on `92544cbc`, the skin's HAIR / skin shader; slot B on `6546504e`, Charlotte's own. The
band legends line up either way (point 7's reasoning for slot A was bands only), so nothing but the
shader tells them apart. `GIMIComponentFixerConfig::Component::objSlotIndices` (bound, default empty)
gives a source object its own slot -- each drawn object is its own `.ini` group already, so it costs
nothing -- and Charlotte's config is head -> A, body -> B, with `unremappedSlots` shrunk to C/D/E (a
slot now drawn must not carry the TexFx guard). **Before picking a slot by band legend, look up which
pixel shader each target slot draws on (`giDrawTable.py`) and prefer the one the SOURCE object's own
draw uses.** The prototype's `--slot split` is the default; `--slot A` / `B` reproduce the old choices
for an A/B.

**9. A slot the mod leaves UNDRAWN must stay undrawn -- a download of it is shards** (2026-09-24,
the reverse direction). CharlotteHurlock1's skirt had polygons stretched up to her chest on base
Charlotte. The vertex group table was the obvious suspect and was innocent: every group mapped, and
the skirt's groups all landed on skirt and thigh bones (a per-group centroid-gap script said so in a
minute). The cause was in the `.ini`: the mod skips the whole Body index buffer
(`[...BodyIB] handling = skip`) and writes sections for slots A and B only -- its slot C geometry is
a range inside its B section, and it has no D. On the skin, C and D are therefore NEVER drawn. The
merge treated them as missing and DOWNLOADED the game's C and D index buffers, then drew them over the
mod's merged vertices. Those indices count in the GAME's vertex order, which a re-exported mod does not
keep, so each triangle joined three arbitrary vertices. Commenting out the two `run =` lines in the
fixed `.ini` cleared it in game before any code changed. The rule is now in
`GIMIComponentParser::findUndrawnSlots`, exposed to the merge as
`IniParseData::isUndrawn`: **a component the mod carries buffers for AND skips gets no
download and no merge member for a slot it declares no section for.** A component the mod does not
carry (texture-only mods, a missing Eye) keeps its downloads, and so does one it does not skip, since
there the game really does draw the slot over the mod's buffers. CharlotteHurlock2 (no D) was the only
other mod it changed; 37 other mods / 3272 files did not move. **The prototype-vs-compiled A/B was
blind to it**, since both share the parser and template (habit 55), so the proof is the
before-and-after `.ini` diff plus the game. **The CLASSIC template had the same bug until 2026-10-10**
(`GIMICharParser::dropUndrawnObjDownloads` now): a Fischl mod with no dress section, merged onto
FischlHighness's body, drew the downloaded dress index buffer as "slightly jagged polygons" -- shards
through her open jacket -- from its second `.ini` (`<Mod>RemapFix1.ini`). Over 17 classic mod folders it
changed that one file and nothing else. **Both checks read the skip through `run =` and in any branch
since 2026-10-11**: a merged master writes `handling = skip` in `CommandList<Char>IB`, and the first
version of each read only the ib section's own lines, so every merged master still downloaded and drew
an undrawn object. Over 228 real mods that moved Lisa2 and ShenheFrostFlower3 only (a no-draw section on a
downloaded ib dropped); a run-skip Bennett mod that used to be remapped as nothing is remapped now.
**And per STATE since 2026-10-11 (classic template only).** A path can lack an ib for a reason that
needs none, so `GIMICharParser::dropUnneededObjDownloads` keeps an object's ib download only when Z3
finds a state with `!ib && (draws || (vb0 && !skip))`, and the classic fixer's draw fill no longer
writes `drawindexed` into a `handling = skip` branch. That cleared a merged master's skipped variants
(Ayaka9/10 JKGyaru: shards in 4 of 7) and a variant that switches the mod off (ShenheFrostFlower
`$vision == 1`, CherryHutao5's vanilla `$swapvar == 0`: the target's own model was drawn with the
source's downloaded ib). **A mod with no position section of its own is exempt** -- a recolour drawn
from the downloaded model needs every download, and the first build of this rule dropped LisaStudent1's.
Z3 knows no toggle's range, so it only ever drops a download no state needs; a leftover on an
unreachable fall-through stays. The audit's `checkUndrawnDL.py` then reports those paths as `GAME`,
because it does not correlate conditions across sections. **The merge fixer read a slot's ibs root-first,
so a download the parser bound at the top of a root answered for every branch** -- CharlotteHurlock1 with
slot B skipped in one variant merged the GAME's BodyB into all of them. Since 2026-10-11 a slot's ib list
drops its downloads when it holds any file of the mod's own (the component fixer's `preferAuthored`),
and the merged ib is byte-identical to the unmodified mod's; nothing else of 245 mods moved. **A mod may
split its draws across `.ini` files of one folder** (buffers, ib skip and some objects in one; another
object's section in a second). The second file has no position section, so it was filled from downloads:
a vanilla copy of every object it does not draw, and the GAME's buffers bound on the target's hashes -- the
same hashes the first file binds the mod's buffers on. Since 2026-10-11, when a sibling binds the
character's position buffer, the classic parser keeps only that file's own objects
(`dropSiblingSuppliedDownloads`), which remaps the split mod whole; the component parser marks such a file
as nothing to remap, because a merge needs every component's buffers in ONE file -- so on the merge and
component templates the part that file carries is still not drawn on the target (no synthetic or real mod
has needed more yet). **Since 2026-10-12 the file that binds the position buffer ADOPTS the sibling's
section** (`GIMITemplateParser::adoptSection`, called by `GIMIComponentParser::adoptSiblingSlots` and
`GIMICharParser::adoptSiblingObjs`): the section, every command list of the sibling it runs, and each
resource it binds -- declared again under a `RemapRef` name with ALL its keys (an ib declared with only
`filename` loses its `format` and is misread; the first build did that). Only for an object this file
has no section of its own for, and only when no name collides. The sibling then classifies that object
as nothing (`givenAway_`, asked with the same `adopt` call) so it is not drawn twice, and keeps any other
section (a toggle watcher). Only the file that binds the buffers adopts: the first build let the sibling
adopt the main file's slots back. All three repros (CharlotteHurlock merge, Fischl classic, Bennett
component) now produce buffers byte-identical to their unsplit mods; no real mod of 245 moved. **And the component template bound an EMPTY index buffer for a state it never split** (one that
runs through a download, beside a state of the mod's own): the collect still wrote that state's split, at
0 bytes, and bound it under the filled `drawindexed = auto`. Since 2026-10-11 such a binding is `ib = null`
(`nullDownloadSplits_`, only when an authored state exists -- a recolour drawn from downloads keeps its real
splits). Across fixes 1-5 the empty bindings in the 245-mod sweep went 58 -> 0. The Charlotte session also found `GameView reload --mod` reporting
"no warnings" over 47 real ones -- see the Game View guide.

**Namespace-merged mods came out of the same session** -- see "A NAMESPACE-MERGED MOD WRITES
EVERYTHING INSIDE ONE `if`" below.

<br>

## A RECOLOUR BY TEXTURE HASH ALONE, ON EVERY GI TEMPLATE (2026-10-07)

"CHARLOTTE <-> CHARLOTTEHURLOCK", point 5, made the MERGE (a skin's mod onto its base) handle a mod that is nothing but
`hash = <a texture> / this = Resource...`. The other two GI templates did not, and a synthetic recolour
per character (`[TextureOverride<Char>BodyDiffuse] hash = <tex_body_diffuse> / this = ...`) lost its
texture on **all 48 directions** checked: the classic template (`makeGIMICharParser` /
`makeGIMICharFixer`) downloaded the source's model and drew it with the GAME's diffuse, and the
component template (base onto a multi-component skin) gave up with "authors no mesh". With the section
named after nothing (`[TextureOverrideBodyDiffuse]`, the usual hand-written shape) the file was not
even FOUND: 0 of 48 classified.

What each piece does now:

- **The classifier votes with texture hashes** that one character alone claims (`GlobalIniClassifiers`,
  GI only). The shared ones are what `populate()` already drops, so `b0e08915` (the metal map forty
  characters list) and a face two skins share still identify nobody. Pinned by
  `IniClassifierPopulation_test`'s `testARecolourClassifiesByItsTextureHash`.
- **Both parsers bind the override in place of the download** for every object the texture is filed
  under (`GIMITemplateParser::textureKeysOf`: Yelan's body and dress share one diffuse, YelanTranquil's Body B
  and C one atlas), at the register that object's download would have used, so every later register
  edit of the fixer treats it exactly like a texture the mod bound itself. A role this parser has no
  download for (a shadow ramp, a metal map) is not carried.
- **Which files draw the SOURCE's model** (the classic parser's `getSectionTargets`; the merge's rule
  was already the same shape):

  | the file | gets |
  | --- | --- |
  | its own sections bind a mesh or a texture register | what it always got |
  | only overrides a head / body / dress / extra texture the target does NOT draw too | the source's whole model from downloads, the mod's textures bound, plus an invented `ib` with `handling = skip` and a `VertexLimitRaise` with the source's vertex count (`inventSection`), so the target's own model stops drawing under it |
  | the same, but a SIBLING `.ini` draws the mesh (CherryHutao6's `textures.ini` beside `HuTaoCherry.ini`) | its own sections only; the mesh file binds the sibling's textures under `...RemapRef` resources |
  | overrides only the FACE, or only textures the target shares (Amber / AmberCN's face) | its own sections only: the face is a draw of its own on both characters and its override is carried onto the target's face hash with the face section |
  | overrides nothing of the character (UI icons: Xingqiu3's `XingqiuIcon.ini`), or only watches the position hash | its own sections only |

  The last three rows each used to get a whole vanilla model drawn over the real mod. **A face-only
  recolour must not bring the outfit** -- Bennett2 ships one face texture per outfit, and drawing
  vanilla Bennett over BennettAdventure to carry a face was the first version of this.
- **The component fixer fetches a recolour's downloads itself**, before its split
  (`GIMIComponentFixerImpl::fetchDownloads`), because the split reads the buffers while the fixer is
  built and `fixResources` fetches them afterwards. The parser says the file is a recolour through
  `IniParseData::isRecolourOnly`, read off the parser's `parseData()` like every other parse answer.
- **Three skins had no slot texture rows**: YelanTranquil (off her `hash.json`), BennettAdventure and
  CitlaliWhisperofStars (off their frame dumps through `giDrawTable.py`, each value seen in two passes of
  different register layouts). A skin without `tex_<slot>_<role>` rows remaps a recolour as the plain skin.

**What is still not carried**, and why:

- ~~A recolour's `if $var == n` around its `this =`~~ -- **carried since 2026-10-10** on the classic
  template; see "A RECOLOUR'S TOGGLE IS CARRIED" below. Still not carried: a condition reading a variable
  that no sibling `[Key...]` sets and the mesh file does not declare (bound unconditionally, as before),
  and a toggle on the component / merge templates.
- (No longer open.) LisaStudent -> Lisa and XianglingCheer -> Xiangling lost the recolour, and every
  downloaded texture with it, because their parse rows registered downloads in the plain layout while
  their fixers drop `ps-t0` and shift the rest down. Fixed on `master` with four more skins (#286):
  see "Where a downloaded texture hangs off: `objDownloadRegs`". A recolour's binding follows the
  download's register, so it was fixed by the same change.
- A face-only recolour on the COMPONENT template (base onto a skin) still writes nothing, as before.

**Seen in game (2026-10-07, GameView, shop / Dressing Room previews)** with recolours whose diffuse had R, G, B rotated
(unmistakable, alpha kept): Amber -> AmberCN (the generic `[TextureOverrideBodyDiffuse]` shape), Yelan -> YelanTranquil
and CitlaliWhisperofStars -> Citlali each drew the source's outfit on the target in the recolour, matching the mod on its
own character part for part, with nothing of the target left under it (`compare`). CherryHutao6 (the sibling
`textures.ini` shape) drew the right geometry where the old build shattered it, but its HEAD and DRESS came out green: the
parser / fixer layout mismatch above, on a third pair. One hand edit putting the head's diffuse on `ps-t0` and its light
map on `ps-t1` fixed the head in game, and **CherryHuTao's parser now registers head and dress at `ps-t1` / `ps-t2`**
(`objDownloadRegs`; every CherryHuTao mod binds normal / diffuse / light map at `ps-t0/1/2` there), after which the remap
matched the mod on its own skin part for part. It also moved the dress transparency edit off the downloaded LIGHT MAP
(CherryHutao5); the other 8 CherryHuTao / HuTao corpus folders are byte-identical. **And that folder's old fix block declares the sibling's textures as
plain resource sections, so the first undo of it deletes them** (the undo rule; the old build does it too) and the texture
edits that read them then write nothing, which renders BLACK. A fix by this build re-declares them as `...RemapRef`.

**To see in game whether a fix carries a mod's TEXTURE, make the texture unmistakable first.** Load the
character's own diffuse from `Data/Mod Downloads`, rotate its channels (R, G, B -> B, R, G), keep the
alpha, and save it with mip maps (`FRB.TextureFile(src, readPillowImg=True).open()`, then `save(img=...,
compress=False, mipmaps=True)`). The recolour is then obvious at any distance, so "carried" vs "the game's
texture" is a yes or no on the first screenshot. A subtle tint would need a pixel statistic, and
Overview warns how easily those mislead. The shop preview gives
both halves without owning either outfit: the skin card shows the mod on its own character, the base
card the remap (or the other way round).

**Test this with the decision table above, not with one mod.** The synthetic set
(`[TextureOverride<Char>BodyDiffuse]` for every character with a `tex_body_diffuse` row, in both naming
styles) found the classic and component gaps, but every row of the table after the second came from a
REAL mod in the maintainer's folder: `findTexOnly`-style, list the `.ini` files with a `this =` and no
`ib` / `vb` line, and the list is icons, face packs, sibling tweaks and watchers far more than recolours.

**"The current build shatters CherryHutao6" was `master`, not this section (2026-10-08).** The commit above
(`Remap texture-only (this =) mods on every GI template`) sat unmerged on `add-texture-only-remap` (merged since, PR #287) while the
maintainer's checkout ran it UNCOMMITTED, so a build of `master` still fixed `textures.ini` as a whole
CherryHuTao mod: downloaded ib / buffers drawn on Hu Tao's hashes over the real fix, the model in shards.
**Before debugging "the current build", find out which commit that is** -- `git status` in the main checkout
and the `.pyd`'s timestamp. Two smaller faults survived even the texture-only build, both in shared code and
both pinned by `core/tests/TextureOnlySibling_test.cpp` (fails on `master` 15 ways, on the texture-only build
6, passes now):

- **A section invented for a download, with nothing to match on, is no longer written**
  (`GIMIParser::addDownloads`). Eight skins have no `tex_face_diffuse` row -- Arlecchino, AyakaSpringbloom,
  CherryHuTao, GanyuTwilight, KleeBlossomingStarlight, ShenheFrostFlower, XianglingCheer, XingqiuBamboo --
  so every mod of theirs without a face section got `[TextureOverride<Mod>Face<Target>RemapFix] ps-t1 =
  ...FaceDiffuseRemapDL` and no `hash`: "missing hash= or valid match options" in 3DMigoto's log and a
  download for nothing. An empty `objIdentityKVPs` answer now means "do not invent".
- **A generated copy that repeats the mod's own file is not written** (`GIMIFixer::fix`). A file that
  draws nothing still gets one group per split object, and group 1 rendered only what group 0 had:
  `texturesRemapFix1.ini` repeated textures.ini's position watcher, and so did copies of CherryHuTao4 /
  Keqing6-3's masters, Keqing5's lone VertexLimitRaise and NuraThings' mod-manager file.

A/B over 252 folders (the 223-folder corpus plus `GIMI\Mods`), texture-only build against this one, both
from the same undone copies: 941 `.ini` files fixed on each side, 0 buffers or textures moved, 0 of 599
RemapBlend files; 218 `.ini` files each lose exactly one hash-less face section and its resource, 108 face
downloads and 6 copies are gone, nothing is added. In game (shop preview, Hu Tao's base card) CherryHutao6
draws whole from every side and matches the mod on its own skin card, except the glasses' lenses: silver on
Hu Tao, red on the skin. Neither build changes that -- the skin draws its lenses in a draw of their own, and
the fixer merges them into Hu Tao's head draw. `up` / `left` reach the game with `key --vk`. **CherryHutao6's
own folder must have the four textures before the fix**: copy them from an UNDONE copy, never one an undo of
the old fix has run over.

**A RECOLOUR'S TOGGLE IS CARRIED (2026-10-10), and the undo bug it exposed.** CherryHutao6's `left` switches
its own skin card between the white outfit and the black recolour (textures.ini's `$color`); after the fix
above, Hu Tao stayed black. Two in-game experiments decided the design before any code:

- **A sibling's variable cannot be named by its path.** 3DMigoto names a file with no `namespace =` after its
  PATH (`d3d11_log.txt`: `Renaming namespace "Mods\BufferValues\ORFix.ini" -> "global\ORFix"` for the
  ones that declare one), and `if $\Mods\CherryHutao6\...\HuTaoCherry Tweaks by Rain_9\textures.ini\color`
  is cut at the first space -- `Unrecognised identifier: $\mods\...\hutaocherry`. It would break on any
  folder move anyway.
- **A second `[Constants]` in one file is merged**, so a fix block can declare variables of its own. The
  author's `[KeySwap3]` in HuTaoCherry.ini, which cycles an undeclared `$color` (`Undeclared variable
  $color` in the log, so dead on its own skin), came alive the moment one was declared.

So `GIMICharParser` keeps the override's condition (its row's `condition`, written back with
`IfPredPart::getIfPredStr` as ONE `if`): a toggled override
keeps the object's download and is bound after it at the top of the section, `ps-tN = <download>` then
`if $colorRemapRef == 0 / ps-tN = <recolour> / endif`, so every later register shift and texture edit sees
both. A SIBLING's variable is carried as `$<name>RemapRef`: declared in a `[Constants]` and cycled by a copy
of the sibling's `[Key...]` (`[KeySwap3RemapRef]`, same key, same `condition` when this file can read its
variables), handed to the fixer through `TextureOverrideFacts::carriedSections` and written as appended
sections into every generated copy too, each a namespace of its own. The two copies of the variable stay in
step because one key under one condition drives both. Seen in game: `left` on Hu Tao's card goes black ->
white -> black.

**The first real-mod test found that an undo then DELETED THE AUTHOR'S `[Constants]`.** `RemapIniRemover`
removes by NAME, every span of a name the fix block declared, wherever it sits -- harmless while a fix only
wrote names of its own, fatal for a section 3DMigoto merges. Outside a boilerplate, `[Constants]` and
`[Present]` are now the author's (`RemapIniRemover::isMergedSection`). Caught by a fix-refix-undo cycle on a
real copy, which the unit test now repeats (`testUndoKeepsTheAuthorsConstants`): **run every fix twice and
undo it once before calling it done** -- the re-fix was where the missing `[Constants]` showed.

<br>

## A NAMESPACE-MERGED MOD WRITES EVERYTHING INSIDE ONE `if` (2026-09-24)

`namespace_merge.py` (a community tool; a copy sits in the maintainer's `GIMI/HuTao4`) merges several
mods of one character into one folder: a `Master<Char>.ini` with `namespace = <Char>\Master`, a
`[KeySwap]` cycling `$swapvar`, and a position WATCHER setting `$active`; and each sub-mod's sections
rewritten as

    [TextureOverrideHutaoBody]
    hash = 3de1efe2
    match_priority = 1
    if $\HuTao\Master\swapvar==1
        match_first_index = 16509
        ib = ...  ps-t0 = ...  ps-t1 = ...
    endif

`match_first_index` INSIDE the `if` is legal (3DMigoto reads it as a section setting whatever the
nesting) and the old script handled these. The API did not, three ways, each in shared code:

1. **Classification** -- the part that writes the `hash` has no index and the part with the index only
   inherits the hash, which `GIMISectionClassifier::classify` deliberately skips (the GanyuTwilight
   rule). Every head and body section classified as the hash-only `("", "ib")` object: no index
   remap, no split, no target objects hidden. Fixed: a hash with no index in its own part takes the
   index from the SAME section's later parts (never a callee's).
2. **The index rewrite's window** -- `GIMIObjPartFilter` opens a window only at a part that writes the
   hash, so the rewrite never reached the `if` part: HuTao's body stayed `16509` on CherryHuTao, where
   it matches nothing. Same rule, same fix (`filter()`).
3. **Where the draw lands** -- `RegFillMissing`'s default fill bubbled `drawindexed = auto` up to the
   section's ROOT part, which here holds only matching settings and sits before the guard: the draw
   ran ahead of its bindings and on every variant. `RegFillMissing::guardedBranchEnd` sends a fill for
   exactly this shape (root of `hash` / `match_first_index` / `match_priority` only, one `if ... endif`,
   no `else`, nothing after) to the end of the guarded branch.

**How it was proved, and the tool to reuse:** `Tools/Misc/Diagnostics/abByHash.py` keys a fix
block by what 3DMigoto MATCHES -- `(hash, match_first_index)` -- because the old script and this
library name draw sections differently (`...HeadHuTaoRemapFix` against `...HeadHuTaoRemapIB`) and
`abIni.py`, which pairs by name, cannot compare them. Against the OLD script it still shows the
deliberate register-layout differences, so the real acceptance test is a CONTROL: the same sub-mod
with the namespace `if` stripped (`Tools/Misc/Diagnostics/unNamespace.py`), fixed by this API, and the namespaced output -- guard stripped the
same way -- required to equal it. 0 differences after the three fixes; 4, 17 and 9-vs-7 keys before.
In game: HuTao4 onto Cherries Snow-Laden cycles swimsuit / Lawson / Galaxy on `H`, one at a time, and
CherryHuTao4 onto Hu Tao shows both its variants. Those CherryHuTao mods are pre-6.x and render green on
their OWN skin in the current game; that is the mods, and the remap is right.

<br>

## NEUVILLETTE <-> NEUVILLETTEMELUSENT (2026-09-24/25): the fifth component pair, compiled both ways

Neuvillette is one mesh (`head` 0 / `body` 33879 / `dress` 79377); NeuvilletteMelusent ("Melusent Gift", 6.3) is an
UNNAMED main mesh (component `""`: Head 0 / Body 46620 / Dress 71025, filed as `NeuvilletteMelusentMain`), a
`Coat`, a `Bang` and an `Eye`. Prototypes `Tools/Misc/Prototypes/neuvilletteMelusentFix.py` and
`neuvilletteFromMelusentFix.py` stay the oracles; the compiled rows (`IniFixData/Neuvillette/`,
`IniFixData/NeuvilletteMelusent/`, and the two parsers) are byte-identical to them on ten forward mods and six
reverse ones. **There is ONE real mod of the skin**, so the reverse was also tested on four synthetic ones
(`Tools/Misc/Prototypes/neuvilletteMelusentSynth.py`: a merged master, a texture-only recolour, a mod without its
Eye, a 16-bit one) -- and two of those four found library bugs. Build synthetic variants for any skin with few
mods. Every point below is in SHARED code unless it says otherwise; the regression over 17 forward and 20
merge-direction mods moved nothing but Bennett5 (point 3).

1. **His mods do not agree on a layout.** His head and dress are plain, his body normal-map -- but one mod writes
   the head normal-map with `ORFix`, and a diffuse download keyed on `ps-t0` fired on it and put the diffuse in the
   NORMAL-MAP slot (a hair ribbon drawn flat green). `GIMICharParserConfig::ObjDownloadRegs::coverRegs`: a section
   binding ANY of its object's texture registers brings its own set.
2. **Names are an author's labels.** `GIMIComponentFixerConfig::texRegsByName` routes bindings by resource NAME
   (one mod writes its dress in the GAME's register order with no fix call). Then Neuvillette7 named its normal map
   "Diffuse", its diffuse "LightMap" and its light map "Shadow" -- one position off -- and by name the whole outfit
   drew flat YELLOW. Names are believed only when the section calls no fix library itself (`NNFix` / `ORFix` read
   fixed registers, so such a section is in GIMI's order) and every `ps-t0..2` file names exactly one role.
   **Look at the textures** (`TextureFile.saveAs` to `.png`) before trusting either reading: a flat
   `(128, 128, 0)` is a normal map whatever it is called. Neuvillette9 is past what names can say (game order,
   game-original fillers, a 3072 "light map" that is a diffuse atlas) and is left to the maintainer.
3. **A component can come out EMPTY for one mod** (a summer outfit with no coat): the component template now hides
   it by what the output DRAWS, owned by the last component's fixer. And when that OWNER (the Eye) drew nothing,
   `GIMIFixer` had no groups, no targets -- and dropped its `appendedSections`, the hides included: the skin's own
   bangs drew over a Yu-Gi-Oh mod's hair. It now renders them into the mod's own file. Bennett5 (HuoHuo over
   Bennett) gained the same hides; flagged for the maintainer's eye.
4. **A merged master splits into one `.ini` per drawn object, and a state is per GROUP, not per component.**
   Neuvillette4's second variant nulls the dress: the dress group's file still carried the component's vertex
   count as its `draw` (fixed to `0,0` per group) AND its unconverted `vb0` / `vb1` -- the SOURCE's raw buffers on
   the skin's Main hashes. Whichever file ran last fed the draw his layout, and the variant shattered.
   `RegBranchAdd::Branch::removals` / `RegBranchAdd::perBranchRemovals` take those bindings out.
   `ResEditConfig::filePerSection` gives two sections naming one source file their own fixed files (a shared
   `.ib` over different blends) -- defensive: here the two splits happened to be identical.
5. **A copy (`<ini>RemapFix<N>.ini`) must DECLARE the downloads it binds.** 3DMigoto resolves a resource per
   `.ini`, and download resources lived in group 0 only: `Unrecognised entry: ps-t1 = Resource...RemapDL`.
   `GIMIFixer::groupToStr` now adds every group-0 download a copy names.
6. **Reverse: a component's hashes, the target's texcoord width, a 16-bit mod.** The merge built a component's
   mod type name as skin + component, which for `""` is the skin itself (no buffer hashes; every buffer fell to a
   download) -- `GIMIMergeFixerConfig::Component::modTypeName`. Every skin component carries a 12-byte Texcoord and
   Neuvillette reads 20; "the widest component's" was 12 -- `GIMIMergeFixerConfig::texcoordStride` (a FLOOR, the
   lines zero-padded at the end). And a 16-bit mod had every `drawindexed` count and offset HALVED: counts were
   bytes / 4 whatever the declared width.
7. **A recolour in a SIBLING `.ini`** (NeuvilletteMelusent1: its mesh binds no textures; `tex.ini` is
   `hash = <skin texture> / this = ...`). The mesh's slots took downloads and the recolour, which on the skin works
   through the game's own bindings, never reached them. The component parser now reads its siblings' overrides too
   (only a file that draws the mesh; its own overrides win) and declares each file under a `...RemapRef` resource
   of its own (an undo keeps the `.dds`). The recolour file, which alone would draw a whole second model from
   downloads, defers to a sibling that draws the mesh. **On a re-run the RemapRef section exists already** (the
   previous fix's, read before its undo): skipping it declared nothing and every binding went `Unrecognised`.
   Test every fix TWICE.
8. **The skin wears its coat as a MANTLE** -- its sleeves hang EMPTY behind the arms on a chain of their own
   (z -0.18..-0.30 against the arm's -0.03). Neuvillette has nothing like it; five mappings were tried in game
   (the draft's cuff piece + shoulder cloth: the cuff jutted out at elbow height; elbow; forearm; shoulder cloth
   alone: swung forward; clavicle: rigid and flared at idle) and the whole chain on his UPPER ARM won. Two methods
   worth reusing: **a bone's role is what it shares vertices with** (his forearm is the one his hand chain shares
   weight with; 84 was the elbow and 58 an isolated cuff piece), and **audit a row for left / right asymmetry**
   by mirroring centroids -- it found the mantle's right shoulder on 65 where the left's mirror is 67. And
   **hide the part to name it**: commenting out one member's `drawindexed` in the fixed `.ini` proved the stuck
   cuff was the Coat's in one reload.
9. **Smaller ones.** An undo of a merge's COPIES never deleted their resources (`RemapService::_removeRemapCopies`),
   so a stale created normal map survived a re-fix. The flat normal map invented for a plain object has B = 0
   (this skin reads normal-map B as a GLITTER mask). No band move: his white mods render right on the skin's legend
   (`CppMaterialBandRemapFilter` is bound to Python now, for the next pair that needs one). A download's first
   request can fail DNS (`Could not resolve host`) three times inside 3 s and leave a slot bald for that run --
   environmental, but it reads exactly like a fix bug. (Since 2026-10-02 it gets six attempts over about 23 s.
   The run logs show only that these outages outlast 3 s, not how long they last, so a skip is still possible;
   Overview habit 89.)

10. **His eyes were WHITE, with no pupils, on the skin -- on every mod, the identity too** (reported on
   Neuvillette3, 2026-09-25). Everything a texture question asks came back clean: the eye region of his head atlas
   is the skin's, the UVs and vertex colours match, both passes of the skin's Eye (`aa207905`, then `d68b526e`)
   got the right diffuse through `NNFix`, and hiding the Eye draw left EMPTY sockets, so the draw was drawing. The
   answer was in the positions: his eye mesh IS the skin's -- same 168 vertices in the same order, same ib, same
   UVs -- and **1.24 cm higher**. Neither mod carries a face: both characters' eyes sit in the sockets of the
   GAME's face mesh, which on the skin is lower, so at his height the irises were behind the upper lids and only
   the white below them showed through. Hair or a coat a centimetre off reads as the same outfit; a part that
   has to sit inside something the game draws cannot be off at all.
   `GIMIComponentFixerConfig::Component::positionOffset` (shared: a translation through the split's
   `positionLineEdit`, all zeros = no edit, so every other character's output is byte-identical -- 1966 of 1966
   files) moves his Eye by the measured `(0, -0.01237, -0.00021)`; the written eye is now within 1.4 mm of the
   skin's own. **To measure one**: build the identity mod, fix it, and difference the target component's
   downloaded `Position.buf` against the fix's `...RemapPosition...` for that component, vertex for vertex --
   check the ib and UVs agree first, and accept a translation only when the residual is small against the part
   (here 0.3 mm against a 19 mm eye). Matching by UV instead is a trap: an eye's UVs repeat (168 vertices, 64
   distinct matches), and the "mismatched normals" it reports are other vertices' normals.

   **And then one mod's eyes LOOKED DOWN with the offset on** (Neuvillette2, its own anime eyes): **a mod can
   hide the game's face and bring its own.** Its `[TextureOverride...FaceHeadDiffuse]` says `hash = 81e80510` /
   `handling = skip` (and the fix carries the skip onto the skin's `6dab6f0e`), its face lives in his HEAD mesh,
   and the head reaches the skin unshifted -- so the 1.24 cm moved its eyes below ITS face. With no shift at all
   they look straight, exactly like on his own outfit. `Component::offsetOnlyWithGameFace` (shared, default off)
   drops the offset for any `.ini` whose face-diffuse section skips the draw; Neuvillette's Eye turns it on.
   **Grep a mod for `handling = skip` on the source's face hash before reasoning about its eyes.**
   The wrong turn is worth knowing: the frame dumps' face draws (UV-matched per side of the face -- face UVs are
   MIRRORED, so a plain UV match pairs left with right) show the skin's eye OPENING is two-thirds as tall as his,
   and scaling the mod's 8.4 mm eye drop by that fit predicted "+3 mm", which even looked right in two of six
   hand-test frames. It was built, and in game it was "still the same" -- the premise (the eyes sit in the game's
   face) was false for this mod. A hand edit to "no shift" settled it in one reload. Two cautions from it: a
   head-bone space's up axis is its `x` here, not `y`; and an outfit-preview idle animation turns the head and
   blinks, so compare several frames against the character's own outfit, never one.

11. **Capes and coat tails tore open on the skin (Neuvillette3, 4 and 5), and the fix is to cut NOTHING.** Kaiba's cape
   showed jagged holes at shoulder-blade and waist height with its dark lining through them. The split had cut one
   surface between the main mesh and the Coat: a cut component keeps only its own bones, so each side of the seam lost
   about half its weight (45% / 55%) and the two copies of every seam point followed different bones. **No two
   components share a bone** (every matrix of the two skinning passes' `vs-t0` palettes compared), so a seam through
   blended cloth cannot close. **Hide one component's draw to see a seam**: commenting out the Coat's `drawindexed`
   removed the cape from the shoulder blades down and left the jagged edge exactly where the rips were.
   What was tried in game, in order, and why each fell short -- keep this list, it is the expensive part:
   * nearest-bone stand-ins (`VGComponentSpec::secondary`, honoured on a cut since `fea074b1`): the waist band closed,
     the shoulder band did not -- the Coat has no spine, its centre back is a chain hanging 10-20 cm off the body;
   * a Coat claim share of 0.9 (`claimShare`): the shoulder band closed, a hip band opened, and Neuvillette3's coat
     edge ZIGZAGGED;
   * an overlap band (`overlapRings`, 1 and 3 rings): most gaps covered, but the main mesh's copy of a SWINGING tail
     poked out (spikes, a flap under the hem), and specks stayed -- shipped in `fea074b1` and reported still ripped;
   * whole connected pieces to one side: no seam inside a piece, but a coat's shell and its LINING are separate pieces
     millimetres apart, and when they went to different sides the lining came through the shell as a flat navy panel.
     Grouping welded and layered pieces fixes that -- and links almost the whole outfit into one group, 92-98% main
     mesh on every mod: **a mod's outfit is one garment**.
   **So the whole outfit goes to the main mesh**: his coat groups (0, 1, 32-47) are in the main mesh's `VGRemapData`
   row and the Coat's row is EMPTY; the template hides a component that draws nothing, so the skin's own mantle stays
   hidden. The cost is swing: the main mesh has no long coat bones, so ALL his coat links ride its PELVIS, and a hem
   hangs with the hips. They first rode the nearest bones -- the upper links the back-skirt bones, the lower ones the
   knees and shins -- and cloth hanging 20-30 cm off a joint that moves swung with every bend of the idle pose:
   Neuvillette2's front panels splayed open over the lining, Neuvillette3's cape folded in (and later, with only the
   lower links moved, its right front flap folded back), Kaiba's cape halves crossed. **For a stand-in, nearest is not
   enough: prefer a bone that barely moves over one that bends, the farther the cloth hangs from it.**
   **And "all his coat links" means ALL of them (2026-09-26).** Neuvillette3's front flap stayed folded after the
   back links moved, because its corner was the one piece of that coat on his FRONT panel chains (48-51, 52-55),
   still riding the skin's front skirt chains (70 / 81 / 83) while its neighbours rode the pelvis. Found in minutes
   by tallying the weights of the coat's connected islands per region (front / back, left / right, by height): one
   region carried groups no other coat region used. Those chains are on the pelvis now too.
12. **Two more, from the same round (2026-09-25).** *A sheer shirt vanished* (Neuvillette8): TexFx transparency
   (`ps-t69` + `run = CommandList\TexFx\T.0`) replaces a draw's pixel shader by PATTERN, and it does not recognise
   the skin's main-mesh shaders -- the shirt was skinned and drawn every frame (a frame dump shows the injected
   `DrawIndexed`), yet invisible, and it came back opaque with the TexFx lines removed.
   `GIMIComponentFixerConfig::Component::dropTexFx` strips them from a component's remapped sections; opaque is a
   texture fault, missing is a geometry one. The way it was found: rule out the geometry first (the split kept all
   3,648 triangles; the skinned `vb0` put them on the body), THEN the bindings, one line at a time. *An inner skirt
   came out flat bright blue* (Neuvillette2): the skin's BODY slot shader lights the inside of cloth as if it faced
   out, where her own outfit shades it navy; a light-map band move changed nothing, and routing his `dress` object
   through the skin's DRESS slot shaded it right. That object is his cravat and lace on his own outfit, which the Dress
   slot had once given dark blotches -- the maintainer chose the Dress slot anyway. And *Neuvillette9's* colours are
   a texture fault: its files are named one role off (the "LightMap" is a 3072 colour atlas), which the maintainer
   chose to leave -- but its CRACKED MASK was not a texture, see point 13.
   *And the body came and went* (Neuvillette2, headless for minutes at a time): a frame dump showed the body's draw
   issuing `DrawIndexed(0, 0, 0)` because the `.ib` its section named did not exist -- the live folder, re-fixed in place
   a dozen times that day (some while the game had it loaded), had lost two files a clean fix writes. Not reproduced
   on scratch copies then -- it ALTERNATES from run to run, see point 13. **Count, per mod, the `filename =` lines that name a missing file**
   (`missingRefs`-style) before debugging a part that is not drawn. The same check found a real bug: every component
   fixer of a skin writes into ONE `.ini`, and each declared the parser's download resources again -- 30 duplicate
   sections per file on Neuvillette2 ("Duplicate section" on every reload). `GIMIFixer` now drops a section the
   accumulated file already declares word for word (trailing comments aside, and kept); its first version looped
   forever on the empty line after a trailing newline, which showed only as a fix that never finished -- cap a
   verification run with `timeout`.
   The maintainer grades geometry faults above texture ones and a hole as the worst of them; all ten mods were checked
   whole front and back in game.
   **Measure before an in-game round**: run the library's own split from Python (`VGComponentSplit` on the mod's
   buffers) and count, per mod, the connected pieces cut between two components and the weight a seam drops. And a
   warning from the checking: a frame taken right after `mods only` + reload can show a HALF-LOADED mod (Neuvillette4
   once came up as a jacket and a head) -- wait, re-take, and cycle a merged mod's variant key (`h` here) in the
   outfit PREVIEW only; on the shop grid it does nothing.
13. **The next round (2026-09-26): three shared-code findings, one of them in `RemapService`.**
   *A cracked mask* (Neuvillette9, "you would still see the mask covering the left face"): the mod hides his own
   FACE meshes by hash (`ib = null` on `24f8b383` face, `8559c8e2` head-upper, `f151ddf7` eyebrows) to put a mask in
   their place. Those are no mod object, so nothing remapped them, and the skin draws its own face and head-upper
   under OTHER hashes (`97cd1620`, `81780578`; the eyebrows are shared) -- its face showed through the mask. Found by
   matching the two frame dumps' draws on shader pair and index count. `GIMIComponentFixerConfig::sideMeshes` names
   such hash types (`ib_face`, `ib_headupper`, rows in `HashData` for both characters, the skin's under
   `targetSkin`), and the owner writes each such section of the mod again on the target's hash, body copied.
   *A see-through shirt WITHOUT TexFx* (Neuvillette8): 3DMigoto can blend a draw through a `CustomShader` that
   names no shaders (the game's stay bound) -- but GI's G-buffer is several targets, and only `o1` carries colour.
   Blending `o0` alone changed nothing, `o1` alone at 0.45 washed navy to white, every target at once likewise, and
   `o1` at 0.9 (others `ADD ZERO ONE`: the body's normals and material ids stay) matched the TexFx original. A mix
   is dominated by the brighter surface, so the factor is not TexFx's opacity. Which draws: the mod's own TexFx
   mask (`ps-t69`, RED 1-254 = see-through) sampled at each `drawindexed` range's UVs -- on Neuvillette8 the shirt
   range is 95% see-through and every other range 100% opaque. `Component::texFxBlend` (the factor, 0 = off).
   *The fix was not idempotent* (Neuvillette2, "headless for minutes"; and Bennett7's ACTIVE merged fix, found by
   the regression): a folder is handled one `.ini` at a time, undo then fix, and `RemapService`'s guard against an
   undo deleting what this run just produced asked only the removal's own stats bucket -- but a split's index buffer
   is FIXED as `buf` and REMOVED as `other`, so no `.ib` was ever protected. Two `.ini` files of one mod whose fixes
   name the same generated file (Neuvillette2's `0.ini` and `DISABLEDmerged.ini`) then lost it on alternate runs.
   `_producedThisRun` asks every bucket -- and, since a mod can bring a file type no bucket knows (the maintainer's
   `.foo`), first asks whether any `.ini` fixed EARLIER IN THIS RUN, or one of its generated copies, names the file
   on a `filename =` line (`_rememberReferences`): type-agnostic, and the rule the bucket check only approximated.
   The proofs are scratch copies with one `.ini`'s old fix pointed at a file the other `.ini` names -- a generated
   `.ib` (one missing reference on the old build, none on the new) and a `shared.foo` the mod names itself (deleted
   by the bucket-only build, kept by this one). **Run every fix twice, and count the missing references after EACH
   run** -- the alternation is invisible to a single run.
   *Neuvillette2's light-blue inner skirt is the INSIDE of single-layer cloth*: drawn with `cull = back` the light
   blue panels stay and the navy outside vanishes, so the two face opposite ways. Neuvillette's shader shades a back
   face as cloth; the skin's lights it like rim light. A light-map band move, the Body slot and the Dress slot all
   gave the same inside. The fix is geometry, and the template builds it now:
   `GIMIComponentFixerConfig::Component::mirroredObjs` (Neuvillette's `dress`) makes `VGComponentSplit` follow each
   triangle of those objects with a twin wound the other way over copied corners (same weights, flagged in
   `VGComponentBuffers::mirrored`), and the writer turns each copy's normal round and moves it `mirrorOffset` (5 mm)
   inside (`VGComponentSplit::mirrorPositionLine`, applied through `VGSplitGroupConfig::mirrorLineEdit`). The twin
   keeps its triangle's SOURCE id, so a mod's own `drawindexed` ranges take both, and the vertex-count split and the
   buffer-writing split build their specs through one function (`specsFor`), so the `.ini`'s skinning `draw = N`
   always matches the written buffers (Neuvillette2: 50492 -> 65329). In game the inner skirt renders dark navy like
   his own outfit. Cut components only: a negative-index component's vertex buffers are not rewritten.
   **The offset has to beat the depth buffer, not the geometry**: shipped at 1 mm, every mirrored garment came back
   "metallic" -- dark, speckled, Neuvillette1's white apron navy -- because at the preview's distance the twins
   z-fought the surface from outside, and their turned-round normals shaded the losing pixels dark. Bisected in game
   on the written buffer: twins collapsed away = clean (so not the vertex count), normals kept = nearly clean (so the
   twins WERE showing), 0.1 mm = worse, 4 and 8 mm = clean. 5 mm now.

14. **A flap between two bones, and the reverse direction audited against everything above (2026-09-26).**
   *The front flap clipped the leg* once every coat link rode the pelvis (Neuvillette3). Tried in game, each as a
   TIMED SERIES (five shots 2.5 s apart, one camera -- the idle animation moves the leg, and single shots of two
   variants taken at different moments compare different poses): the pelvis clips, the thigh (23 / 43) follows the
   leg but swings the panel's face round and shows the lining, the skin's skirt root (70 / 71) folds it back as
   its skirt chain did. What neither bone can do, a SHARE can: `VGComponentSpec::splitGroups` /
   `GIMIComponentFixerConfig::Component::splitGroups` give a source group's weight to several bones (after the
   remap, over the final weights, the 4 largest kept), and the panel links now go pelvis / thigh 75/25, 50/50,
   25/75 down the chain -- neither fault in the frames where the others broke. **When a part has no counterpart
   and both nearest candidates are wrong in opposite directions, split the weight before trading anything off.**
   *The reverse direction had none of this week's lessons* -- an audit of the merge template against every
   section of this file found the eye offset, the side-mesh hides, the name-trust rule and the TexFx guard all
   missing, because each had been built into the COMPONENT template only. NeuvilletteMelusent1's eyes looked down:
   the skin's Eye is his eyes 1.24 cm lower, merged as it was (measured: the merged eye vertices sat 4.4 mm below
   his on average, up to 12 mm; now 0.0). The merge template has `Component::positionOffset` /
   `offsetOnlyWithGameFace`, `sideMeshes` (the component template's code moved into a shared `SideMeshes`),
   `texFxGuardUnreached` (opt-in), and the name trust -- with ONE condition, not two: a skin mod on GIMI's newer
   API is normalized into bindings PLUS an `ORFix` its author never wrote, so "the section makes no fix call"
   rejected every Citlali skin mod's (correct) names and the band edit rewrote their diffuse. **The regression
   set had no reverse-direction mod at all**, which is how that would have shipped: `revRun.py` (scratchpad
   pattern) copies every skin mod of the five merge pairs, fixes them downloads-disabled and hashes the output --
   caught it on the first run. Note what downloads-disabled cannot see: a mod missing a component (NeuvilletteMelusent1
   ships no Coat) writes no merged buffers at all then, so check such a mod with downloads on.
   *A GameView trap that cost two rounds*: the outfit preview closes back to the shop GRID now and then, and a card
   click aimed at the preview then lands on a grid card -- Nilou's, twice, with every screenshot of the "variant"
   showing her. Prove the page before every series: compare the bright TEXT pixels of the outfit-name area with a
   crop from a known shot (a plain pixel difference cannot tell -- sparkles and backgrounds swamp it; the text
   mask separates Melusent Gift at 5-12 from every other page at 78-100), and accept the base card's name too
   ("Clear Adjudication" is his page), or the check pages away from the right one.

15. **A fix that writes nothing used to DELETE the .ini (2026-09-26).** `GIMIFixer` moved the file aside to its
   backup before building the fix and put a file back only per fix target -- so a fixer with none (a texture-only
   recolour deferring to its mesh sibling, a multi-component fixer that gave up) left the mod without that `.ini`.
   NeuvilletteMelusent1's `tex.ini` went on the first fix; every later run drew the game's textures ("all the
   textures are wrong"), the run still counted it fixed, and every A/B and regression passed, because each started
   from a copy taken AFTER the file was gone. The backup now happens only once there is something to write.
   **In game, compare against the mod on its OWN character** (the skin card beside the base card), not against
   "does it look plausible": a remap drawing the default outfit looks plausible.

16. **The flap that clipped was never the one being fixed (2026-09-27).** The graded share (point 14) went on his
   FRONT panel chains 48-55, and Neuvillette3 carries no weight at all on 52-55: its clipping flap is the side
   panel on his TAIL chain 40-42 (and 32-34 opposite), which the pelvis carries. Found by tallying weights over
   the coat's own connected islands only -- a box over the region caught the trouser leg instead (his 105 / 88).
   **Before tuning a part's weights, confirm WHICH groups carry the part in THAT mod** (`chainUse`-style tally
   per mod; one mod's front panel is another's tail). The fix is `VGPushAway` (`VGSplitGroupConfig::pushAway`,
   `GIMIComponentFixerConfig::Component::pushAway`): a vertex on the push's groups moves horizontally away from a
   point by its weight share times a distance -- 4 cm from the skin's thigh, both sides; in game it hangs clear
   in every frame of a timed series, and Neuvillette1 / 4 / 5 still look right. **Its first compiled version
   moved nothing** -- the split takes the blend by move, and the push read the moved-from vectors -- while the
   in-game series LOOKED fixed (the idle pose happened not to step into the flap). The unit test caught it; the
   written buffer confirms it (count the lines not at a source position). A screenshot is not evidence a buffer
   changed.

**Open for the maintainer**: Neuvillette2's inner skirt (point 13: the mirrored layer, to be confirmed by eye);
Neuvillette3's flap: pushed clear (point 16), confirmed only in the preview's idle loop, not walking;
Neuvillette9's colours (point 2); the cravat's faint cyan cast (his 126-128 is the skin's cyan band; moving it to 255 hardened the
shadows); a zero-byte fall-through `.ib` logs `Failed to substantiate` (harmless, pre-existing).

## YAOYAO <-> YAOYAOBAMBOO (2026-09-27): the sixth component pair, compiled both ways

Yaoyao is one mesh (`head`, `body`, both on the PLAIN shader, no normal map -- the `0fa35364` her asset
`hash.json` calls one is a global bound on every draw of the frame); YaoyaoBamboo is an unnamed main mesh
(Head / Body), a `Bang` and an `Eye`, like NeuvilletteMelusent without the Coat. Both share the face meshes AND the
face diffuse hash (`c70ae897`). Prototypes: `Tools/Misc/Prototypes/yaoyaoBambooFix.py` and
`yaoyaoFromBambooFix.py` (the oracles), synthetic skin mods `yaoyaoBambooSynth.py`, A/Bs
`Tools/Misc/Diagnostics/abYaoyao.py` / `abYaoyaoRev.py` (both take `--src` for unfixed copies).

1. **A diffuse ALPHA is read by the target's shader, and the two characters swap theirs.** Hers: head 255, body
   ~0; the skin's: head ~0, body 255. Forward, the skin's head read her 255 and her hair and bells came out pale
   (a blonde mod grey-green), which needed her head alpha AND her head light map's band moved (her 255 = hair, the
   skin's 255 = its puffball cloth). Reverse, her BODY shader reads alpha 255 as a glow and the skin's identity came
   out lit up white from the collar down -- `GIMIMergeFixerConfig::diffuseEdits` (new, per TARGET object) sets
   it to 0. Her head's alpha changed nothing measurable reverse (fringe 171.3/136.6/91.0 against 171.5/136.8/90.6),
   so it is left. Each settled by ONE hand edit of a fixed copy before any code (Overview habits 79-80).
2. **A toggle chain with no `else` drew every variant at once** (Yaoyao2's three hairstyles): the component
   template's unconditional `drawindexed = auto` -- `fillDrawOnlyWhenUndrawn` /
   `RegFillMissing::onlyWhenAbsent`, asked PER ROOT and of the parts the edit's filter accepts (the audit: asked of
   the whole graph, one root's draw suppressed another's cover).
3. **A section rendering through its own `NNFix` is plain whatever it binds at `ps-t2`** (Yaoyao3 / 10 bind a
   third texture called a normal map; read by `ps-t2` their light maps became the skin's diffuse, vivid green) --
   `layoutFromOwnFixCall`, which also DROPS that `ps-t2` before the shift puts the light map there (written
   ahead of the light map, it won).
4. **The merge template had three merged-master faults, all general** (found on synthetic masters; none visible on
   an unmerged mod):
   - an APPENDED member re-issued one set of bindings for every branch -- the first branch's -- so branch 1's eyes
     drew on branch 0's head light map. Now per branch (`SlotFiles::texRegVals` / `rolesInBranch`), and a
     BORROWER takes its donor's per-branch values (the audit caught the first version re-binding a borrower to the
     donor's first variant in every other one);
   - a target object only ONE slot lands on got no draw in a branch that left it to the game's draw, because the
     mod draws it in another branch (the identity variant had no body);
   - with `texRegsByName`, a slot whose names were NOT believed was neither normalised by name nor shifted by
     position (`byNameOf`): a body named `ResourceTexture1/2/3` bound its normal map as her diffuse. It only
     shows where source and target layouts differ -- normal-map onto plain here.
5. **Two skins on one face hash: copy the face only when it has to move** (`faceOnlyWhenMoved`). A copy is a
   second override on `c70ae897` and 3DMigoto reports "Possible Mod Conflict" on every reload. The move test is
   the DIFFUSE on the wrong register (by name, or the only face binding) -- a correct 6.x face binds its light map
   there.
6. **A mod on GIMI's newer `SetTextures` API can look wrong on its OWN character** under the maintainer's
   old-loader GIMI (YaoyaoBamboo1: blonde-white hair, a pale dress) while the remap, which normalises the bindings,
   renders the mod's real textures. Check the mod's textures before calling either side wrong (Charlotte point 9).
7. **The white eyes in two toggle pairs were an animation frame**, not the fix: a 30-frame face series in the same
   state showed normal and closed eyes only. One frame is not a symptom.
8. **Dark shards in LAYERED hair are the outline of the INNER faces** (Yaoyao5), and
   `GIMIComponentFixerConfig::Component::innerOutlineObjs` removes them while keeping the outline. Her long hair is
   two-sided sheets in close layers; the inner face's outline shell came out in front of the outer face. The rule
   (`InnerLayerOutline`, run on the SOURCE mesh inside the split so every object covers every other): a target
   triangle facing in towards the head's vertical axis, or with two corners whose normal runs into the mod's own mesh
   within 0.1, gets vertex colour alpha 0 on ALL THREE corners -- decided per vertex, a triangle with corners at
   different widths stretched its shell into a wedge, a dark rectangle on a front lock. The outer faces keep theirs,
   so the silhouette is unchanged; all ten mods and the identity checked in game round 360 degrees.
   **How it was found is the part to reuse.** Eliminating first settled WHAT: the shards stayed with the back hair
   rigid on the head bone (not the rig), stayed dark with the head painted in flat ID colours (not a texture), and
   went with `if vs != 037730.0` round the head's draw (the outline). Then round after round of "with and without"
   frames, each a guess at WHY, went nowhere -- the pose, the camera and the idle all move between shots. What located them
   was painting the outline pass of ONE index slice at a time with a flat texture (the outline takes its colour
   from the bound textures, so that slice's outline comes out grey-teal from any angle):
   `Tools/Misc/Diagnostics/outlinePaint.py`, four rounds. Wrong on the way, each tried in game: hair routed through
   the Body slot or into the Bang (the Kirara-style remapping), smoothing the outline normals (fewer, not gone), the
   outline width lowered everywhere (**the shards do not shrink with it**, which is what killed "the shell sits
   further out") or by clearance, and a uniform tangent `w` (both signs add stripes). And the first guess, the basket
   riding the crate bone, was wrong; **eliminate before fixing.** Still open: Yaoyao8's tassel hangs lower; a see-through `TexFx\T.0` mod
   has not been seen on the skin (none of the ten uses it).
9. **White cheeks: a SHARED face hash made the face swap silently never run** (2026-09-29). Most of her mods bind the
   face diffuse at `ps-t0` (pre-6.x), which GI 6.x reads as the face light map -- white cheeks, on her own outfit too
   (the maintainer: "the correct remap should correct the base"). The template's `ps-t0` <-> `ps-t1` face swap existed
   and was never applied, because the face section was never CLASSIFIED: her face diffuse `c70ae897` is also
   YaoyaoBamboo's, and `ModMappedAssets::getKey` with no version looked only in the NEWEST bucket holding the value --
   the skin's 6.3 row -- so a lookup filtered to "Yaoyao" found nothing, in the parser and the fixer alike. No error,
   no log line, no face section in the output: the same shape as `ChecksumNotFound` on Chisa (a versionless reverse
   lookup of a shared value). `getKey` now walks down to older buckets when the chosen one has no candidate passing the
   filter -- only a not-found can change -- and the component template hides the ORIGINAL face section whenever the
   remapped face keeps its hash (`GIMICharFixer`'s rule: left in, it binds the diffuse at `ps-t0` beside the copy's
   `ps-t1`). The hide is asked by EVERY component's fixer, not only the one copying the face: each fixer's output
   replaces the .ini text, so the file ends as the last one (the Eye) wrote it, and checked on the Main alone the
   original stayed live in the main .ini. **Charlotte -> CharlotteHurlock had the identical gap** (face `58d9859b`) and
   its output moves with this. `Amber`/`AmberCN` never showed it only because both rows sit in the same version bucket.
   **And the face copy carries NO fix-library call** (`GIMIMergeFixer`'s rule, now the component template's too):
   Yaoyao10 binds diffuse / light map at `ps-t0` / `ps-t1` and runs `NNFix`, which re-slots them itself -- swapped AND
   kept, they moved twice and put a yellow light-map patch and blue streaks on the face. The call is stripped before
   the swap, so the face is bound by hand.
   To find the next one: `py -3` over `HashData.cpp` for any `tex_face_diffuse` value filed under two names, then
   `Hashes().getKey(value, None, [base, None], False)` -- `None` is this bug.

## A FIX LIBRARY DECIDES WHAT A PASS READS: LOOK IT UP, DO NOT REASON ABOUT IT (2026-09-30)

ORFix and NNFix do not "fix" a section in general. They read the section's bindings into `ResourceDiffuse` /
`ResourceLightmap` / `ResourceNormalMap` (`CommandListReference` for ORFix's normal-map layout,
`CommandListReferenceNoNormal` for NNFix's plain one), then `CommandListFixLogic` writes them back per PASS,
choosing a branch by the `filter_index` of the vertex / pixel shader being drawn. So "what does the target's
draw actually read" has a definite answer, in four greps:

1. the pass's 16-hex shader hashes: a frame dump's filenames (`000046-...-vs=d4c01363144d79d6-ps=93dcb43f769ee6da...`);
2. their `filter_index` in `Core/GIMI/Libraries/ORFix.ini` (`hash = d4c01363144d79d6` -> `filter_index = 037731.1`);
3. the `CommandListFixLogic` branch that index takes (`037731.1` -> `CommandListLDX`; an outline vs at `037730.0`
   -> `CommandListFixReflection`; an AA pass at `037738` -> `CommandListDiffuseSlot0`; no match -> `LDX`);
4. what that branch writes (`LDX`: light map at `ps-t0`, diffuse at `ps-t1`, normal map DROPPED).

A slot's layout in the config can differ from the game's draw and still render identically when every branch
discards the difference (YelanTranquil slot C, below). **TexFx is a different mechanism, so do not extend this
reasoning to it**: a `run = CommandList\TexFx\...` draws nothing on its line -- it sets `$use_default_shader`, and
TexFx's shader serves that request on the next OUTLINE draw (Citlali's "A TexFx call is a REQUEST" note, found with
a frame dump's `logDraw`). Its two shaders differ only in where they read the diffuse (`OutlineWithDiffuseColor0`
from `t0`, `...1` from `t1`, in `Mods/TexFx-main/hic_sunt_dracones/`), and which one is right was settled in game,
not by tracing: see the next section.

## A TexFx call follows the TARGET's layout (2026-09-30)

TexFx has one entry point per shader layout: `.0` for a part with no normal map, `.1` for one with it at `ps-t0`
(`T.0` / `T.1`, `Transparency`, `TN`, `TNat`, `TransparencyNatlan`, `C`, `Component`, `CN`, `CNat`, `ComponentNatlan`;
the unsuffixed `T`, `Transparency`, `C`, `Component` mean `.0` and the Natlan families mean `.1`, per TexFx's own
`Main.ini`). A mod's call names ITS character's layout, so a part moved between layouts must move its call: Lumine10's
`T.0` on LumineHeaven's normal-map slots barely glowed. An audit of the agent-built pairs (the maintainer asked for it)
found only Lumine -> LumineHeaven switching, and eleven directions missing it -- Yelan, Bennett and Yaoyao both ways,
LumineHeaven -> Lumine, Charlotte's eyes, CharlotteHurlock's slot C and eyes, CitlaliWhisperofStars' slot D,
Neuvillette's bangs, NeuvilletteMelusent's eye.

`TexFxLayout` (`data/IniFixData/TexFxLayout.{h,cpp}`, `core/tests/TexFxLayout_test.cpp`) maps a call onto a layout;
`GIMIComponentFixerConfig::texFxLayoutSwitch` and `GIMIMergeFixerConfig::texFxLayoutSwitch` (both ON by default) apply
it: the component template per drawn object, from the object's detected source layout against the component's
`normalMap`; the merge template per source slot, from the layout read off the mod (`normalMap_`) against
`targetLayout`, on the slot's own graph before the remap. **A call already naming the target's layout is never
touched**, so an author's deliberate choice (a Citlali mod's `TN.0` on a normal-map body) survives wherever the layout
does not change. Verified by injecting each source's own variant into every slot section of one real mod per direction
(`texfxSynth.py` in the session scratchpad: copy, add `run = CommandList\TexFx\T.n` after every `match_first_index`,
fix, list each remapped section's calls) -- the corpus has TexFx mods for only Citlali, CitlaliWhisper, Neuvillette,
Yaoyao, Charlotte, CharlotteHurlock and Lumine, and of those only two Yaoyao mods' output moved (their eye, `T.1` ->
`T.0` on YaoyaoBamboo's plain eye slot).

**"The target's layout" means the layout the remapped SECTION binds in (with its fix call), not the game's own
draw.** That is the in-game evidence: Lumine10's call on LumineHeaven's normal-map sections (ORFix) glowed like her
own outfit only as `.1`. The mechanism is NOT that TexFx draws at its line (an earlier version of this paragraph said
so, and it is wrong: the call is a request served on the next outline draw, see Citlali's note). How the registers
stand when that draw serves it -- after the section's bindings and ORFix's outline branch -- has not been traced
through a frame dump, so if a TexFx part looks wrong on a slot whose config layout differs from the game's draw,
dump a frame and `logDraw` the outline draw before trusting this rule. The section and the game's draw usually agree
anyway. YelanTranquil's Body slot C is where they do not (looked at 2026-09-30). Her own draw of it (`ib 611d6168`, first index 67374, the dump
`FrameAnalysis-YelanTranquil-2026-09-12-060339`, draw 46) runs the two-sided cloth shader `vs d4c01363` / `ps
93dcb43f`. It binds light map / diffuse / `b0e08915` with NO normal map, which is why the REVERSE config
(`YelanTranquilFixer.cpp`) reads her mods' slot C as plain. The FORWARD config (`YelanFixer.cpp`) writes it in the
normal-map layout under ORFix, and that is NOT a bug:
- ORFix sends every pass of that shader through branches that read only the diffuse and the light map: `LDX` for the
  draw (`vs d4c01363` is filter `037731.1`), `FixReflection` for the outline, `DiffuseSlot0` for the AA passes. The
  flat normal map is thrown away, so the two layouts render alike.
- The section binds the normal-map layout under ORFix, Lumine10's proven case, so the switch picks `T.1` there. No
  Yelan mod in the corpus calls TexFx, so that is untested in game on this slot.
- Switching the forward config to plain was built and thrown away: the component template's `buildTexEdits` applies
  `diffuseEdits` / `lightMapEdit` ONLY on a normal-map component. The plain slot C bound the mod's raw head diffuse and
  light map, losing the band legend and the alpha-1 head that were confirmed in game.
- **That gap is real for the next pair**: a plain component whose objects need a texture edit gets none, silently.

## A NAMESPACE-MERGED SKIN MOD ONTO ITS CHARACTER: THE MERGE TEMPLATE'S FOUR GAPS, AND WHY TEXFX WENT BLACK (Lumine12, 2026-10-20)

The section above fixed the namespace shape for the CLASSIC template. The MERGE template (a multi-component skin onto
its one-mesh character: LumineHeaven -> Lumine, YelanTranquil -> Yelan, ...) had never seen one, and Lumine12 -- 18
LumineHeaven outfits behind one `namespace_merge.py` master -- found every gap at once. In game, in order: a floating
face and no body; then a shattered model; then the right outfit with another outfit's textures; then black sheer parts.

1. **The slot was never found.** `GIMIComponentParser`'s slot lookup read `match_first_index` only from the part that
   holds the `hash`, which in this shape has none, so every slot fell back to the component's hash-only object and the
   merge carried the skin's raw buffers onto the target. The author's `DISABLED*` copies (same mod, no `if`) merged
   correctly in the same run -- that is how the shape was confirmed as the cause. Now: the classifier's rule, the index
   from the same section's other parts.
2. **Appended draws landed outside the guard.** A member block (`RegBottomAdd`) and a missing-draw fill
   (`RegFillMissing` BottomCover) are added at the section's own depth -- which here is AFTER the outfit's `endif`, so
   all 18 outfits drew their members every frame. Four outfits that draw nothing in their own body section (they rely on
   `drawindexed = auto` in the whole-ib section) took the fill first, which also hid the guard from the member blocks.
   Both now go before the guard's `endif` (`RegFillMissing::guardEndIndex`); a guard must test a VARIABLE, because a
   collect's `if 1 ... endif` has the same shape and moving parts into it only changed output (Lumine10's `DISABLED`
   copy, caught by the regression).
3. **A part with an external call AND a draw got a second fix call after it.** `RegDelimitedAdd`'s per-path analysis
   splits such a part into an entry and an exit node, and an EXTERNAL callee (TexFx) gave the exit no predecessor, so it
   stayed "clean" and the next draw took another NNFix -- an involution. The exit now inherits its own entry's state.
4. **A face recolour written with `ps-t` lines counted as a mesh mod**, so the face file downloaded and drew the whole
   skin, unguarded, over every outfit. `targetsBindSomething` now skips the face object's sections, as it already
   skipped a face `this =`.

**Then the sheer parts were black, and it was TexFx being served the wrong texture.** TexFx transparency colours the
sheer pixels in the OUTLINE pass: the request (`$use_default_shader = 0`) is served by `CustomShaderTransparencyDefault`
drawing `drawindexed = auto` -- the whole merged ib -- out of whatever diffuse the section left BOUND. After a member
that brings its own textures, that is the member's: Beach's ribbons and Fontaine's lace sampled the Head atlas. The
merge now binds the object's own set again after the member blocks when the file calls TexFx (no draw, no fix call).
Only after APPENDED members: after a CARRIED one (a `run =` of the member's own command list) what is bound is that
list's business, and the per-path fix-call pass then also added an `ORFix` after the rebind, which changes what a
normal-map target serves TexFx with -- CharlotteHurlock5 and CitlaliWhisper1 are that shape and stay as master writes
them. OPEN: whether TexFx is served right after a carried member has not been looked at in game. YelanTranquil3 (an
appended Body member in its Bang section) does take the rebind; that one is the verified shape but was not seen in game.
How it was found, in the order that worked: a hand edit removing the TexFx line made the parts opaque (so TexFx);
switching `T.0` to `T.1` changed nothing (so not the layout); a `txt`-only frame dump (5.5 MB) showed the request set on
the body's outline draw and the custom shader drawing 66633 indices with `ps-t0` = the Head diffuse; one more hand edit
rebinding the body's diffuse made them white. **For any TexFx fault on a merge, read the frame log for the
`customshader\texfx\...` line and the bindings in force at it before touching the layout.**

Two more for this pair: Lumine's two-sided dress shader textures back faces through `TEXCOORD1`, which the merge used to
pad with zeros (the atlas corner) -- `GIMIMergeFixerConfig::texcoordPadFrom = 4` copies `TEXCOORD0` instead; and the
skin's merged-master VertexLimitRaise sections got their `override_*` keys both at the root (unguarded) and inside the
guard. Harmless on the maintainer's old loader, which rejects those keys (the vertex-limit raise is a GI 4.4-era fix
and stale now, the maintainer's words), but on a newer loader 18 outfits put 18 counts on one hash. FIXED 2026-10-21 in
BOTH multi-component templates: the overrides were a `RegNewVals` with `addNewKVPs`, which adds a key to EVERY part
lacking it -- the bare root included. They are rewritten where the section has them and FILLED only where it has them
nowhere (`RegFillMissing` `BottomCover`, guard-aware, the blend `draw` line's pattern), so one copy, inside the guard.
The component template had the same duplicate on a 48-variant Yelan -> YelanTranquil master. Not the hide-original
comment (`;RemapFixHideOrig -->`): that switches off the AUTHOR's lines; both copies here were the fix's own.

**Acceptance, all reusable:** the de-namespaced control above (`unNamespace.py` + `abByHash.py`): identical but for the
`if 1` wrapper and that VertexLimitRaise duplicate (`abNorm.py` in that session's scratchpad normalised the wrapper away);
`Tools/Misc/Diagnostics/fixCallPaths.py` and `bareFixCalls.py` (0 and 0; the first proved to catch the double call by
injecting it by hand); a guard check -- every binding and draw of a remap block under its file's `swapvar` guard; three
`core/tests` (`RegBottomAdd_Guarded_test`, `RegDelimitedAdd_PerPath_test`'s case 7, `VGComponentMerge_test`'s
`fillFrom`), each seen to FAIL against a library built from the old headers; a regression of 91 mod folders -- every
merge-direction skin mod, every TexFx mod and every namespace-merged mod -- fixed with master and with the new build and
compared file by file; and all 19 outfit states swept in the Dressing Room on both cards.

**And restore the original before judging the remap.** Lumine12's author bound 14 outfits' textures through GIMI's
newer API (`Resource\GIMI\... = ref`, `run = CommandList\GIMI\SetTextures`), which the maintainer's old-loader GIMI
rejects -- those outfits drew the GAME's textures on the skin card, so every remap comparison was against a broken
reference. The maintainer's ask: make the original work first, then remap. `GIMIApiNormalizer`'s own rule converts it
(normal map present: `ps-t0/1/2` + ORFix, else `ps-t0/1` + NNFix), written to the files of a COPY; it also commented out
a `vb0 = ResourceColumbinaPosition` that named no resource. And the master hid every outfit outside the regions
`Core/GIMI/Libraries/Region.ini` recognises (`regioncheck = 0` maps to option 18, "off"); the maintainer's copy swaps by
key (`Alt+9` / `Shift+Alt+9`) instead.

**Then Lumine11 (the long-hair version, same author) came out green and red on ONE outfit -- a malformed SECTION
HEADER, not a fix library (2026-10-20).** Its Nod Krai outfit carries an editing accident:

```ini
[Textrun = CommandList\global\ORFix\ORFix
ureOverrideLumineSkinBangsIB]
```

3DMigoto opens a section on ANY line starting with `[` and names it up to the first `]` or the end of the line
(`IniHandler.cpp`, `ParseIniStream`), so it reads a section called `Textrun = ...ORFix` that applies to nothing, and
the second line is a key of that section. `IniFile` asked for a `]` on the same line too, so both lines were KEYS of
the Body section above, which then also held the BangsIB section's hash, skip and draw: the remapped Body lost its draw
into a section with `hash = HashNotFound`, kept bindings outside its guard, and the game drew the body with the
downloaded normal map where NNFix reads the diffuse -- flat green with red patches, which reads exactly like a doubled
fix call. `IniFile::isSectionHeaderLine` / `getSectionNameFromLine` follow 3DMigoto's rule now (and `IniScan`, the flat
reader that also did, was retired on 2026-11-01: a file beside the one being fixed is read with `IniFile`)
(`core/tests/IniFile_SectionHeader_test.cpp`, seen to fail 8 ways against the old rule). Two things that made it quick:
`check_dangling.py` named the one outfit (two references into files the fix never wrote), and **the region-check
master shows only the outfit for the region you stand in** -- the screenshot was in Nod-Krai, so it was that outfit,
and after an F10 reload the region reads 0 until the game re-detects it (to see one outfit there, add its number to
`$swap_unidentified`'s cycle for the test and put the line back). **When ONE variant of a merged mod is wrong, grep
its `.ini` for a line starting with `[` that is not a whole header (`^\[[^]]*$`) before reading the fix.**
**And the undo took the author's line with it, once -- fixed the same day.** A file fixed by an OLDER build carries
that build's copy of the malformed section inside its fix block, under the same broken name, and `RemapIniRemover`
deleted every OCCURRENCE of a name it had chosen -- so the first re-fix with the new build removed the author's copy
too, and with backups kept it overwrote the backup. The maintainer's rule: **the undo deletes only what a fix made** --
anything inside a fix block, and outside one only a section whose OWN name looks remapped, or a COPY of a section the
block holds whose name contains the reserved `Remap` keyword -- an older fix's leftover, like the Integration Tester's
`ResourceEiBlendsHerRemapBlender...` in `PartiallyFixedRaiden.ini`, which the first version of this rule kept and four
API docs goldens caught in CI (`RemapIniRemover::isFixOutput`; it replaces the `[Constants]` / `[Present]` special
case, which was the same bug in 2026-10-08). Nor is a file collected for deletion when the parsed section behind a name is the author's (the FIRST
occurrence wins in `sectionIfTemplates`). `RemapIniRemover_test`'s `testAuthorSectionSharingAFixNameIsKept` fails both
ways against the old remover. The maintainer's files were put back from a scratch copy undone with the OLD build;
prove any such repair with an author-text comparison (everything before the fix's `; ---------------` marker against
the original), and see that it FAILS on the damaged copy first.

<br>

## LUMINE <-> LUMINEHEAVEN (2026-09-29): the seventh component pair, compiled both ways

Lumine is one mesh (`head`, `body`, `dress`, all PLAIN; the assets repo files her as `TravelerGirl`, and so do half her
mods' section names -- both are keywords); LumineHeaven ("As Heaven and Earth Are Made Anew", 6.3) is an unnamed main mesh
(Head / Body), a `Bang` and an `Eye`, the YaoyaoBamboo shape. **The skin is not in the outfit shop**: its preview is the
character menu's Dressing Room (`c`, then `r`, then its card), which previews it without owning it -- so there is no
overworld test of the skin on this account. **No asset repo has the skin**: its download folder and hash rows came from a
frame dump of that preview (`genshin_3dmigoto_collect.py`, the 6.x role relabel, `giDownloadFolder.py`), and Lumine's own
folder needed today's dump too -- the repo's dump files still carry her pre-4.3 ib hash, and her body light map had been
redrawn since (`d298f0bc`, filed at 6.3). Prototypes: `Tools/Misc/Prototypes/lumineHeavenFix.py` and
`lumineFromHeavenFix.py` (the oracles), synthetic skin mods `lumineHeavenSynth.py`, A/Bs
`Tools/Misc/Diagnostics/abLumine.py` / `abLumineRev.py`.

1. **Yaoyao's head fix was HALF right for this pair -- test each half.** Her head diffuse is alpha 255 and the skin's head
   shader reads alpha, so her hair glowed ORANGE until it was set to 1 (as Yaoyao's). But the light map band move Yaoyao
   needed (her 255 onto the skin's hair band 127) GILDED Lumine's hair next to her own pale cream; left on 255 it matched.
   The two edits were separated by building four variants (band / alpha on and off) and shooting the same frame of each --
   a template decision copied from the neighbouring pair is a hypothesis.
2. **A skin with its OWN face meshes cannot take a mod's face texture.** The two characters draw different face meshes
   (hers `3049e662` / `92af2d49`, the skin's `15825079` / `82d9b411`) and their face atlases paint the eyes differently
   (hers open eye-whites, the skin's closed lid-lines). A face section remapped by hash put her atlas on the skin's mesh:
   lashes gone, the face washed out, while the skin's own face with her eyes (the Eye component) looked like her. So
   neither direction carries the face (`Component::face = false`; the merge's `faceReg = ""`), and a mod repainting the face
   keeps the target's face. Compare Neuvillette, where the skin's face texture differs but the meshes are SHARED, and the
   face does carry. **Check whether the face MESHES are shared (the face-shader draws' ib hashes in both dumps) before
   carrying a face.** `sideMeshes` still translates a mod hiding the face by hash.
3. **`SourceLayout::Detect` misreads an older mod's metal map.** Two of her mods are the older GIMI shape: diffuse, light
   map, then a `MetalMap` / `ShadowRamp` at `ps-t2` / `ps-t3` and no fix call. Detect took the `ps-t2` for a normal-map
   layout and put the kimono's light map in the diffuse slot (vivid green). She has no normal map on any object and none of
   her mods binds one, so the forward is `Plain` -- Bennett's reason, and the warning `SourceLayout` already carries.
4. **Single-layer cloth on her DRESS needs a mirrored inner layer on the skin's Body shader** (Neuvillette's
   `mirroredObjs`): a coat's lining came out bright blue, the long drapes dark, where on her own outfit they are pale.
   **But not where the mod models its own lining** (2026-09-30): a twin moved `mirrorOffset` (5 mm) inward from a coat
   lands IN FRONT of a lining a few millimetres behind it, and showed as flat grey polygons over Lumine2's coat flaps
   and brown ones on Lumine7's dress. Ray-cast over every Lumine mod's dress, 13-70% of the twins crossed a layer facing
   the other way within 5 mm (Lumine9: 28176 of 40793). `Component::mirrorBackedReach` (new, 0 = off; Lumine 0.01)
   gives no twin to a triangle WHOLLY backed like that -- its centroid AND a point near each corner all reach the lining
   (`InnerLayerOutline::backed`) -- and keeps every other twin SHORT of the lining: each copied vertex moves inward at most
   half way to the layer behind it (`InnerLayerOutline::behind`, `VGComponentBuffers::mirrorLimits`). The first version
   dropped a twin when ANY of the four points reached a lining, and the part of the triangle the lining did not cover
   showed its back face: brown patches inside Lumine7's skirt at the front opening, still there in the maintainer's
   second check (2026-09-30). **A twin either pokes through a lining or leaves a hole beside it; the answer is neither --
   keep it, and keep it behind the lining.** Two traps it hit, both general: the FIXER's own split (the one the `.ini`'s vertex count and draw ranges come from) has
   to read the same geometry as the buffers' writer (`VGComponentSplit::readGeometry`), or the `.ini` kept drawing
   67224 indices out of a 50763-index buffer; `Tools/Misc/Diagnostics/drawFits.py <folder>` is the check: every explicit `drawindexed`
   of a remapped section must fit the index buffer it binds (it failed against that build and passes now). Neuvillette keeps 0 (verified
   output, byte-identical); it may want the same, untested.
5. **A skin mod may write a slot in the GAME's register order, and a per-register download then doubles a role.**
   LumineHeaven1's Eye binds only `ps-t1 = ...Diffuse` -- right on the skin's own 6.x eye shader, which reads the diffuse
   there. The parser saw `ps-t0` empty and downloaded the game's eye diffuse into it, so the Eye member carried TWO textures
   named a diffuse; the merge's `texRegsByName` rightly believed neither, read by position, and the mod's diffuse became the
   light map: dark brown eyes on Lumine. `GIMIComponentParser::Table::downloadsByName` (new, off by default): when a slot's
   own section binds under names that are believed, a role it binds gets no download and a missing role whose register is
   taken is downloaded onto a free one -- the Eye now carries the mod's diffuse and the GAME's eye light map, amber again.
   Decided before `Parser::getSectionTargets` applies the downloads, off the slot's own section only (not through `run =`).
   Three other characters' mods fix byte-identically with it built in.
6. **Her centre front panel has no centre counterpart** (the skin's front skirt is a left and a right chain); it rides the
   right chain, flagged for a walking check the account cannot do on this skin.
7. **A mod's COOL glow is cleared, not carried** (2026-09-30). Lumine10's arm guards, gems and boots are blue on her and
   came out green / orange on the skin -- with TexFx off on both sides too (the maintainer's test), so not TexFx. Her
   body diffuse marks those pixels with alpha 255, which the skin's body shader reads as "glow" and multiplies by its own
   warm gold (a glow painted white: white on her, red-orange on the skin). `diffuseEdits` on body and dress now clear the
   alpha of a pixel that is bright (max RGB > 60) and bluer than red; the skin then lights it in its own colour: blue.
   Clearing ALL alpha-255 pixels was wrong -- the skin reads that alpha on dark cloth too, and her black dress went grey.
   A warm glow keeps its alpha (the tint barely moves it). Only Lumine10 has much of it (1.4M pixels; others 0-14k).
   **And the GLOW itself comes from TexFx's normal-map variant** (the maintainer's point): TexFx has one sub-command per
   shader layout, `.0` for a part with no normal map and `.1` for one with it at `ps-t0`, and a mod's call names ITS
   character's layout. Lumine has none, the skin's slots have one, and `T.0` there glowed faintly where `T.1` glows like
   her own outfit. That became a rule for EVERY agent-built pair -- see "A TexFx call follows the TARGET's layout". **And her starry
   skirt LINING was not TexFx at all**: her dress shader is TWO-SIDED (`is_front_face`) and textures a back face through
   `TEXCOORD1` -- Lumine10 maps 1101 back faces into a galaxy quadrant of its atlas, and even her vanilla model carries a
   second UV set on 865 vertices. The skin's shader is one-sided, the mirrored layer stands in for those back faces, and
   it copied the FRONT UVs, so the inside showed the outside's black. `Component::mirrorBackUV` (core
   `VGSplitGroupConfig::mirrorBackUV`, new, off by default) gives each mirrored copy the source's second UV set wherever
   it is non-zero. Found by removing TexFx from her OWN outfit: the galaxy stayed.
   **Then the lining was too DARK** (the maintainer: lighter on her). The galaxy quadrant is dark navy at alpha 255, so on
   her it GLOWS a light blue, and on the skin it is either cleared (unlit, nearly black) or kept (a faint gold glow --
   left on with the clear off, the whole lining went gold). What a cleared pixel loses is the glow's brightness, so it
   is now baked into its colour: x2.2 on a dark texel, tapering to none at max RGB 192, because a bright blue times a
   flat gain clips to CYAN (her emblem and boots went cyan-white at a flat 2.2). Dark texels are cleared only when
   DISTINCTLY blue (blue at least 12 over red and green): Lumine1 and Lumine7 hold near-greys at alpha 255 that the plain
   "bluer than red" test would have caught. Measured on the lining crop, mean blue of its blue pixels: 128 on her, 102
   before, 136 after; the other mods' cleared pixels are near-white glow (max RGB >= 179), where the taper gives x1.00
   to x1.12.
   And a re-fix in place can lose its DOWNLOADS to the intermittent GitHub failure, leaving the head draw bound to
   nothing and the whole remap invisible: check every `filename =` resolves after a re-fix.
8. **Mods whose own outfit is broken on the maintainer's old-loader GIMI** -- four shattered by a stale 4.0 ib
   (`dfb54407`), four drawn green -- render right on the skin, where the remap resolves the old hash and normalises the
   bindings.
9. **Every re-run of a fix renames its generated files** (new `_B` / `_C` suffixes) while removing the old ones, for this
   pair and for Yaoyao alike: the file COUNT and the generated CONTENTS are what the run-twice rule checks, not the names.
   And an undo returns the author's `.ini` with one trailing newline added -- compare modulo trailing whitespace.
10. **A skin slot whose atlas holds CLOTH and HAIR belongs on TWO target draws** (2026-09-30, fixed the same day). The skin's main
   `Head` slot carries the sleeves, neck scarf and bow (light map band 0) beside the back hair (bands 126-128), all on the
   Head textures. On Lumine's HEAD draw everything shades as hair: in the overworld's shade the white cloth took her
   hair's warm shadow. Moved to her BODY draw (a member binds its own textures, so the Head set goes with it), the cloth
   shades as cloth -- and the back hair goes GREY in shade beside the blonde bangs still on her head (LumineHeaven1,
   the maintainer's second check). Measured in one shaded spot: no band of her head shader shades the cloth neutral
   (0 / 77 / 128 / 178 / 255 all cream), and the bangs moved to her body go grey too. So the slot has to be split per
   triangle -- hair to her head, cloth to her body -- by the band under each triangle: over the skin's own head slot
   4478 of 19047 triangles are hair and only 138 have corners that disagree. **`GIMIMergeFixerConfig::Slot::splitFrom`
   / `splitBands`** (new): a config slot (`Head#hair`) takes the triangles of another slot of its component whose
   centroid's light map band is in the ranges, onto its own `to`. It is done where the fixer READS the mod: both halves
   are written as filtered 32-bit index buffers per branch into a scratch folder, so every count the `.ini` carries is
   measured off the buffer the merge will read, and a split slot then behaves like a downloaded member (an appended draw
   with its own bindings; never carried, since its section's draw ranges address the unsplit buffer; never an object's
   representative -- the first non-split member is rotated to the front). That design avoided threading a virtual member
   through a dozen `(component, slot)` lookups. Byte-identical on every other merge-template character; the split lands
   exactly 4478 of 19047; run twice and undo clean on the skin's mods and four synthetic ones (a merged master in both
   variants, 16-bit, no Eye, recolour); in the overworld's shade the hair is one blonde and the cloth white. The
   Dressing Room's soft light shows none of this; the overworld's shade does, and `look DX DY` is how to turn the camera
   there. **Pressing a mod's toggle key in the overworld also presses the GAME's key**: `j` opened the quest journal
   (one Esc closes it, and the toggle still registered).
11. **Small dark red squares on a layered jacket were the skin's OUTLINE shells, not shading** (2026-09-30). Lumine1's
   jacket showed them on the sleeve, the waist and the chest. My first answer -- the skin's warm band-0 shadow, "fixed" by
   moving her dark cloth onto band 78 -- only darkened them: the maintainer's words, "you made those polygons dark red,
   almost camouflaging with her coat". Ruled out one variable at a time: the dress draw, the light map bands and RGB,
   the diffuse (painted flat green, the squares stayed, darker), drawing the body through the skin's HEAD draw instead
   (the maintainer's Kirara fix; the squares stayed). Then the vertex colour ALPHA -- the outline's width -- zeroed on
   the whole mesh: every square gone, and her silhouette line with them. So it is the Yaoyao hair lesson on clothes:
   the skin's outline sits further out than hers, and the shell of an UNDER-layer comes out through the layer over it.
   `Component::innerOutlineObjs = {"body", "dress"}` (core `InnerLayerOutline`) zeroes the outline of inner triangles
   only, and the facing-the-axis rule stays ON: without it one red triangle stayed at her chest. The band move is
   reverted. **A mark that changes COLOUR with a band edit but never goes away is not the band; zero the outline width
   before theorising about shading** -- and an outline takes its colour from the band, which is why the band edit
   "worked" enough to hide it.

## The reverse direction is COMPILED TOO: a multi-component SOURCE onto a classic target (2026-09-14)

`YelanTranquil -> Yelan` is the **third fixer template**: `GIMIMergeFixerConfig` +
`makeGIMIMergeFixer(config)` in `data/IniFixData/GIMIMergeFixer.{h,cpp}`, with YelanTranquil's own
choices in `data/IniFixData/YelanTranquil/YelanTranquilFixer.cpp` and a
`GIMIComponentParser::parser` row in `data/IniParseData/YelanTranquil/YelanTranquilParser.cpp`. One
`.ini` group out, always -- the target draws through ONE set of buffer hashes, so unlike the
split there is nothing to write a second file for.

Under it, in `core/`: `model/buffers/VGComponentMerge` (the inverse of `VGComponentSplit`),
`model/iniresources/VGMergeGroupResource` and `.../graphGroupEdits/VGMergeGroupResBuilder`, each
mirroring its split counterpart and reusing `VGComponentSplit`'s static codecs rather than
restating them. Everything the forward direction learned still applies -- read "Yelan is COMPILED
now" above first; what follows is only what the MERGE direction adds.

**Acceptance, on three real mods** (the identity mod, YelanOutfitRecolor, an NSFW edit): every
`TextureOverride` section of the compiled output equals the prototype's, with each bound resource
reduced to the md5 of the file it names, and on the third -- which the prototype cannot fix at all
-- the merged buffers are the three components laid end to end with the Eye's downloaded ones in
place. The A/B driver is in the session scratchpad rather than the repo; it is thirty lines and the
shape is in "Byte-identical buffers say nothing about the `.ini`" below.

### The remap graph needs the COMPONENT names as SOURCES, not only as targets

The first compiled run wrote **`hash = HashNotFound` into every section** while the buffers were
byte-identical. The cause is one line of the remap graph, and it will hit every later
multi-component skin the same way.

`ModMappedAssets::replace` is reverse-then-forward. It resolves the source hash back to the row
that owns it -- `("YelanTranquilBody", "ib")`, because a multi-component skin's rows are filed
under the COMPONENT names -- and then asks the mod type's own map what *that* name remaps onto.
`GIBuilder::makeRemapMap` built `{name: targets}` with the skin's name only, so the forward half
found no key at all and the whole remap returned nothing.

`ModTypeIdTools::getComponentIds(id)` now names a skin's components, and `makeRemapMap` files each
of them as a source alongside the skin. The forward direction needed no such thing, because there
the component ids are the *targets* and a target is named explicitly. **A remap graph is
directional and a multi-component skin needs BOTH halves spelled out.**

### Byte-identical buffers say nothing about the `.ini`

Worth stating flatly, because it cost most of a session: the first compiled run produced buffers
that were byte-for-byte the prototype's, and an `.ini` file with `HashNotFound` in all ten sections
AND the SOURCE's `match_first_index` in four of them. A mod like that is well-formed, loads
without a warning, and draws nothing.

The `.ini` needs its own comparison, and it cannot be a text diff: the compiled fix suffixes a
graph id onto every resource it generates (`...RemapBlend0_0_0_0` -> `..._B8g.buf`) where a
prototype names them by hand, and it wraps a collected register in `if 1 ... endif`. What works, in
about thirty lines: parse both remap blocks into `section -> [(key, value)]`, drop `if`/`endif`
lines, and **replace every value naming a `Resource` section with the md5 of the file that resource
names**. Two differently-named resources pointing at identical bytes then compare equal, and
everything that actually reaches the game -- the hashes, the indices, the registers, their ORDER
(the last binding of a register wins) and the bytes behind each one -- is compared exactly.

### A per-register download is wrong when the register is not fixed across mods

A download is keyed by `(mod object, REGISTER)` and fires when that ONE register is uncovered. That
works for the classic shape because every mod of a pre-6.x character binds its face diffuse to
`ps-t0`. A 6.x skin's mods split: of the three test mods, two bind `ps-t1` (the 6.x convention) and
one binds `ps-t0` (a port that kept the old one). Whichever register the parser registered, the
other half of the mods looked like they were MISSING a face -- and because the fixer then renames
the face diffuse onto the target's register, the download and the mod's own texture ended up as two
bindings of the same register, the download last. **The modder's face was silently replaced by a
stock one.**

There is no "either register" form of a download need (`GIMIParser::getDownloads` checks one at a
time), so `GIMIComponentParser::parser` registers **no** face download at all, with a comment saying
why. Before adding a download, ask whether the register it keys on is the same in every mod of that
character.

### THE FIX LIBRARIES ARE INVOLUTIONS, SO THE RULE IS ONCE PER **PATH** (2026-09-14)

Read this before touching `NNFix`, `ORFix` or `RegDelimitedAdd` anywhere. It is not a
multi-component fact -- it moved both templates, and it had been wrong for every mod of a shape
nobody had tested.

**And "once" had a hole: a path can END where a `run =` returns (fixed 2026-10-11).** `editPerPath`
inserted only at a part's ENTRY node, so a merged master whose section is nothing but
`run = CommandList<Obj>` -- the list binding `ib`s and textures, the draw left on the shared ib section
(`moveDrawIndexed` off) -- had its only path end at the call's EXIT node and got NO fix call at all.
CherryHuTao onto HuTao rendered neon green in every variant; 24 of 245 sweep mods (Jean, Keqing,
Nilou, Xiangling, Xingqiu, Ningguang, Shenhe, Klee...) gained 85 `NNFix` / 18 `ORFix` lines when an
exit node was allowed to take the addition at the end of its part. **The first build of that doubled
16 sections**: after a call to an EXTERNAL list (TexFx) the return edge is invisible to `covered`, so
the exit added a second call right after the entry's -- `fixCallPaths.py` went 5 -> 21 and back to 5
once an exit skips a part whose entry inserted or was covered. **And the game found one the checker
could not**: a merged master that DRAWS in every branch of its CommandList (bind, TexFx, ORFix,
`drawindexed`) still got a trailing ORFix after the call, because the continuation after an external
call reads as clean -- Ayaka9's bra turned green on Springbloom Missive. An exit now also requires that
nothing between the part's entry and its exit draws or took the addition (`regionIsBare`); that changed
only Ayaka9 and LumineHeavenSynth in the sweep and was confirmed in game. `fixCallPaths.py` counts calls
BEFORE a draw, so a call placed after every draw is invisible to it. Run it over a sweep
before and after ANY change to this edit; a count that moves is a finding -- and so is a picture.

The rule used to be "immediately before every `drawindexed`, and once at the end of a path that
draws nothing". That is right only while **no path draws more than once**, and silently wrong
otherwise, because these command lists do not *set* the registers -- they **re-slot the ones already
bound**:

```ini
[CommandListNNFix]                     [CommandListReferenceNoNormal]    [CommandListLDX]
run = CommandListReferenceNoNormal       ResourceDiffuse  = ref ps-t0      ps-t0 = ref ResourceLightmap
run = CommandListFixLogic                ResourceLightmap = ref ps-t1      ps-t1 = ref ResourceDiffuse
run = CommandListClear                   ResourceNormalMap = null          ps-t2 = ref ResourcePST2
```

It **swaps `ps-t0` and `ps-t1`**, and `CommandListClear` only nulls the `Resource*` refs -- the swap
stays. Call it twice over one set of bindings and you are back where you started, with the LIGHT MAP
sampled as the albedo: **the model renders flat green**.

Three independent sources agree on the placement that avoids it. Mod authors write one `run =` at
the top of a section, after the texture registers and before anything conditional, however many
draws follow. The pure-Python original never inserts one at all -- it renames the modder's own to
`tempNNFix` and back, which preserves wherever they put it. And measured over **33030** real
`TextureOverride` sections, **none** rebind a `ps-t` register after drawing, so the draw is the only
thing that can invalidate the call and no dataflow is needed.

`RegDelimitedAddMode::PerPath` is that rule, and `makeGIMICharFixer` / `makeGIMIMergeFixer` both pass
it now. Its four placement rules are in `RegDelimitedAdd`'s own description; the two non-obvious
ones:

- a section whose draws are **all** inside independent `if` blocks has no position inside any block
  that serves the paths through the others, so the call moves up to the end of the header content;
- and it must then NOT also land inside each block, which is what "once a part takes it, everything
  downstream is covered" is for.

**Why it never showed until now.** The shape that breaks it is `if` blocks that are INDEPENDENT --
`$feet`, `$ears`, `$scarf`, `$top` all on at once -- rather than an exclusive chain. Ganyu's
`$swapvar` branches are exclusive, and every compiled character's own test mod draws once per
section. Over one real mod library, **66 sections across 14 mod folders** draw several times in a
single pass.

**Two counting mistakes to avoid, both made here first.** GIMI spells an exclusive chain `if` /
`else if` / `endif` -- **two words, no `elif`** -- so a tally looking for `elif` reports every chain
as a single branch. And a checker that counts calls per SECTION rather than per PATH then reports an
exclusive chain's two calls as a violation. Only the per-path count means anything.

**The invariant is per path per BINDING GENERATION, not simply per path (2026-09-15).** Re-stated
after this library's own output tripped the coarse version: a call is undone by the next one only
while the registers underneath it have not moved, so **re-binding a `ps-t` resets the count**. The
merged head below emits one `ps-t0` / `ps-t1` / `run = NNFix` / `drawindexed` block PER MEMBER where
the members need different textures -- two calls on one path, both correct, because the second acts
on registers the first never saw. Three units, in order of increasing correctness:

| unit | verdict on an exclusive `if`/`else if` chain | verdict on per-member binding blocks |
| --- | --- | --- |
| per section | **wrong** -- reports it (two calls, one runs) | wrong -- reports it |
| per path | right | **wrong** -- reports it |
| per path per binding generation | right | right |

**Verification, if you touch this again**: fix a whole mod library into scratch copies and run
`Tools/Misc/Diagnostics/fixCallPaths.py` over the output -- 157 mod folders, **7851 remapped
sections across 867 fixed `.ini` files, 0 violations**. A unit test cannot see this one; it needs
real mods with real toggles. `core/tests/RegDelimitedAdd_PerPath_test.cpp` pins the six placement
shapes underneath it. That checker carries four synthetic cases it is proved against first (two
that must fail, two that must pass); the one that must NOT be reported is the per-member shape, and
an earlier draft of it reported three of five real mods until the distinction above was drawn.

### A TARGET OBJECT SEVERAL COMPONENTS MERGE ONTO IS NOT ONE DRAW (2026-09-14)

Yelan's head is Tranquil's `Bang` **followed by** her `Eye` in one merged index buffer. The merge
gets that right and the `.ini` file then throws the second half away, because a mod's own
`drawindexed` lines address ITS OWN buffer -- which is the first member's. They cover the `Bang`
exactly and stop where the `Eye` begins. In game the fringe renders and **the character has no
eyes**, with every buffer byte-perfect and every log line clean.

The fix appends one draw per member after the first -- `drawindexed = <count>, <offset>, 0`, the
offset being the running sum of the preceding members' index counts. Two things have to be true of
it, and **the second is the one that bit, twice**:

**(1) It must happen only when the mod DREW for itself.** A section the fix left with
`drawindexed = auto` already draws the whole merged buffer, members and all, and a second draw of
the later members would be a duplicate. The gate is read off the SOURCE section (`SlotFiles::draws`)
rather than expressed as an edit, because it is a fact about the mod and is known before any edit
runs -- every way of asking the graph instead has to run either before the fill, and so cannot see
it, or after, and so cannot tell `auto` from a real draw.

**(2) It must land where EVERY path reaches it, which is not "as late as possible".** The obvious
edit is a `RegSurroundedAdd` keyed on `drawindexed` with `latest = true`. That puts it at the latest
valid position -- which in a section full of toggles is **inside the last `if` block**. Yelan then
had eyes only while `$pubic == 1`: the same bug one layer down, shipped, and confirmed in game as
still-missing eyes. `RegFillMissingMode::BottomCover` is the placement that is right --
`addBottomContentPart` appends a fresh part at the section's own depth, outside every block. Since
BottomCover will not fire on `drawindexed` once the mod has drawn (its gate is "some root path lacks
the register", and none do), the draw is filled onto a register nothing reads and renamed to
`drawindexed` immediately after. That is the pure-Python original's own trick; it carries a
`tempDrawIndexed` for the same reason.

Two smaller things:

- **The counts are measured, not configured.** One YelanTranquil edit draws 10782 indices out of a
  `Bang` the game draws 7692 from. `Slot::indexCount` is only the fallback for a slot whose `ib` is
  a DOWNLOAD, and so is not on disk while the `.ini` file is being written -- same cause and same
  shape as the vertex count below.
- **It needs no fix call of its own**, now that the rule above issues exactly one per path.

**And a check that reads a `.ini` file must not `.strip()` before it decides.** The first version of
this fix's own checker asserted the appended range existed, was the Eye's, and came last -- all
true, all passing, with the draw sitting inside an `if` block the whole time. Nesting was the entire
question and stripping threw it away. The check that means something is the **depth** of the line,
tracked by counting `if` / `endif`.

### A mod that is MISSING a whole component

This is the shape's own failure mode, and it does not exist for a single-mesh character. The NSFW
edit has no `Eye` sections whatsoever. Two separate things had to be true before it worked, and
each looked like success on its own:

1. **The invented sections must carry a `hash`.** `GIMIParser` hangs a missing object's downloads
   off a `TextureOverride` it invents, and `objIdentityKVPs` is the hook that seeds it -- without
   it the section has no `hash`, which means no draw call matches it AND the merge's own file
   discovery (which walks the sections looking each one's `hash` up) cannot find it either. The
   measured symptom was four `RemapDL` resources fetched, written, referenced by nothing, and paid
   for. `GIMIComponentParser::parser` answers it from the same tables its classifiers use, exactly as
   `makeGIMICharParser` does.
2. **`IniFile::fix` runs BEFORE `RemapService::fixResources`,** so nothing that needs a downloaded
   file's BYTES can measure it while the `.ini` is being written -- and the vertex count of every
   component is needed there, for `draw`, for `override_vertex_count`, and for the offsets every
   later component's index buffers are shifted by. A download is by definition the game's own
   buffer, so its length is a static fact: `GIMIMergeFixerConfig::Component::vertexCount` carries
   it, used ONLY when the file is not on disk. Without it the component is dropped and the merge
   comes out short by exactly its vertices -- 203269 where 203389 was right, a number that looks
   entirely plausible on its own.

The `RemapDL` sections being present in the output is NOT evidence the component was used. Check
the arithmetic: the merged buffer's length divided by its stride has to equal the sum of the
components' counts, and the last component's indices have to be shifted by the sum of the ones
before it.

### A `TextureOverride` BINDS REGISTERS ONLY FOR THE DRAW ITS HASH MATCHES (2026-09-14)

**The single most useful GIMI fact for debugging a remap, and it is not written anywhere in the
tool.** A `TextureOverride` section's `ps-t` lines apply to the draw call its `hash` matches and to
nothing else. So a mesh slot whose section binds no `ps-t` at all is not "unbound" or "black" --
**it renders with the GAME's own textures**, because the game's own binding is what the shader
still has. Whether a slot uses the mod's art or the game's art is decided by whether the mod
bothered to write a register line, and mods disagree about it constantly:

| mod | what it binds for the slot that lands on the target's head |
| --- | --- |
| the identity mod | every register, because it is the game's model as a mod |
| a recolour | every register, repainted |
| an NSFW edit | none for the `Eye` -- it has no `Eye` sections at all |
| a hair mod | `ps-t0`/`ps-t1` for the `Bang`, none for the `Eye` |
| a costume port | `ps-t0` only, on the 5.x convention, for a slot whose sibling binds `ps-t1` |

Two consequences, each of which was shipped as a bug first:

- **A textureless slot must be given the GAME's textures, not a sibling slot's.** The first fix
  "borrowed" the mod's own body texture for a textureless eye, which is right for exactly one mod
  and wrong for the four others -- their eye UVs address the game's eye atlas, not the mod's body
  one. `Slot::textureDonor` in `GIMIComponentParser` names where a textureless slot's
  textures come from, and the answer is a download of the game's, not a peer.
- **A GATE on "the mod is missing the whole component" is an over-fit.** It was built, it made the
  NSFW mod correct, and the maintainer's next two downloads broke on it anyway: a mod can HAVE the
  component, draw it, and still bind nothing for it. The rule is per SLOT and has nothing to do
  with whether the component exists.

**How to find this out in two minutes, for any character**: do not reason about which textures a
slot "should" use -- read the mod's own `.ini` and tabulate it. Parse every `TextureOverride`, key
it by the slot its `hash` + `match_first_index` identify, and print which `ps-t` registers it
declares and whether it draws. One such table over five mods explained every failure that had been
reported, contradicted three of this session's diagnoses, and predicted a fourth bug nobody had
sent in yet. **The mod is the ground truth; this repo's model of it is not.**

### WHEN THE SYMPTOM IS ON A TEXTURE, CROP THE UV ISLAND AND LOOK AT IT (2026-09-14)

Eyes that drew but looked wrong produced three confident, mechanical, mutually exclusive
diagnoses -- the texture binding, then the material band remap, then the geometry -- each refuted
by a measurement within minutes of being written down. The maintainer's own hypothesis ("a scaling
factor, the texture is extra long") was also not a global transform, and that was measurable too:
the mod's own meshes span the same UV range as the game's.

What ended it was reading the mesh's `Texcoord.buf`, taking the min/max of the UV island for that
slot, cropping exactly that rectangle out of the `.dds`, and **looking at the image**. The iris is a
circle in PIXELS on an atlas that is twice as wide as it is tall, so the crop is a 2:1 rectangle
holding a circle -- which is correct, and which every numeric check had said nothing about.

Generalise it: `Images/` in this folder exists because a screenshot decides things arithmetic
cannot. **A texture bug is a picture; get a picture.** Read the Texture Editing guide's first
section for how to view a `.dds` at all (the Read tool cannot open one), and prefer a crop of the
island in question to a look at the whole atlas -- a 2048x1024 atlas tells you nothing and a
64x64 crop tells you everything.

### CHOOSING TEST MODS: VARY THE STRUCTURE, NOT THE CHARACTER (2026-09-14)

Four mods of the same skin can exercise one code path between them. What distinguishes a useful
set is the **structural axes of the `.ini` file**, and for a merge there are four that each broke
something:

| axis | the two sides | what only one side reaches |
| --- | --- | --- |
| has the component / does not | `Eye` sections present vs absent | the invented section, `objIdentityKVPs`, the configured vertex count |
| binds textures / does not | any `ps-t` for the slot vs none | the game-texture donor above |
| draws for itself / leaves `auto` | a `drawindexed` in the section vs none | the appended per-member draw, and its gate |
| repaints the atlas / keeps the game's | moved UV islands vs original | whether the download's coordinates agree with the mod's art |

Five mods covering those (the identity mod, a recolour, an NSFW edit with no `Eye`, a hair mod,
a costume port) is a better suite than twenty of one shape -- and the identity mod is the one to
ask for first, because it fixes every axis to "the game's own answer" and so gives every other mod
a baseline to differ from. **When the maintainer reports a regression, the first question is which
axis the new mod sits on the other side of**; twice this session the answer named the bug before
any code was read.

**And the axes of the FOLDER, not just of one section (the Charlotte pair, 2026-09-24).** Five
CharlotteHurlock mods turned out to be five different file shapes, and four of them broke something
the identity mod could not show. Sort a character's mods by these before the first run, and make
sure the set covers each shape the folder has:

| shape | how to spot it | what it exercises |
| --- | --- | --- |
| GIMI's newer binding API | `Resource\GIMI\Diffuse = ref ...` + `run = CommandList\GIMI\SetTextures` | `GIMIApiNormalizer`. The old-loader GIMI here cannot run it, so such a mod looks broken on its OWN skin and right after the remap -- do not chase the skin side |
| texture-only recolour | sections with only `hash = <a game texture>` + `this = Resource...`, no `ib` / `vb` | texture overrides by `tex_<slot>_<role>` rows. A skin without those rows in `HashData` shows the plain skin |
| a watcher / toggle / help menu `.ini` | a section matching the position hash that only sets `$active`, a `[Key...]` block, a `Toggles.txt` | the watcher path. **Press the keys in game after the fix** (the maintainer asked for it) |
| a merged master or namespace merge | `$swapvar` branches, or `namespace = <Char>\Master` + `if $\<Char>\Master\swapvar` | per-branch draws; cycle every variant in game and return the key to where it was |
| TexFx user | `ps-t69` / `ps-t70` bound, `run = CommandList\TexFx\...` | the register leak between merged members |
| pre-6.x mod | textures at the old registers; renders flat green / yellow on BOTH the base and the skin | nothing of ours. Recognise it and move on |
| writes the fix library with odd capitals | `CommandList\Global\ORFix\ORFix` | case-insensitive fix-call matching |

### THE BAND LEGEND IS A TABLE NOW, NOT A CLOSURE PER DIRECTION (2026-09-15)

`MaterialBandRemapFilter` (`model/strategies/texEditors/texFilters/`) is the light map band move for
ANY character pair: a list of `{source band (or range), target band, optional diffuse gate,
negate}`, handed to `MaterialBandRemapFilter::lightMapEdit(bands)`, which is exactly the
`std::function<TexEditor::Filter(const std::string&)>` that both fixer templates' `lightMapEdit`
field wants. So a character's legend is a table beside its config:

```cpp
const std::vector<MaterialBandRemapFilter::Band> Bands = {
    {255, 121, &MaterialBandRemapFilter::skinColoured},              // skin
    {0, 255, &MaterialBandRemapFilter::whiteFurColoured},            // white fur
    {115, 128, 0, &MaterialBandRemapFilter::skinColoured, true},     // hair: where NOT skin
};
config.lightMapEdit = MaterialBandRemapFilter::lightMapEdit(Bands);
```

It replaced two hand-written closures that were ~90% identical -- same diffuse nearest-neighbour
sampling, same pixel loop, `skinColoured` duplicated verbatim -- and **copies three and four were
already written**, stubbed in `Tools/Misc/Prototypes/bennettAdventureFix.py` and
`adventureToBennettFix.py` waiting for Bennett's two legends to be measured. Every GI character from
Bennett on is the multi-component shape and each needs a legend both ways, so this is the N=4 case,
not speculative generality.

**Three semantics it pins, each learned the expensive way:**

- **The moves are SIMULTANEOUS** -- every decision read from the ORIGINAL alpha. A real legend is a
  *permutation* of the bands, and applied in sequence a permutation chases itself: `0 -> 255`, then
  `255 -> 121`, and band 0 has landed on 121 through a band it was never meant to occupy. The
  first band whose range contains a pixel decides, and nothing downstream sees the value it wrote.
- **A diffuse that cannot be read makes every gate PASS.** The legend is the better of the two
  guesses when there is nothing to check against. See the drift warning below for why this is not
  as harmless as it sounds.
- **The gate exists because a mod that is a PORT carries a THIRD character's legend.** A move off a
  band that cannot be mistaken for anything else needs no gate; a move off band `0` -- the DEFAULT a
  lazy or ported mod leaves everything on -- always does.

`core/tests/MaterialBandRemapFilter_test.cpp` pins all of it, and its permutation case was **proved
to fail** against a deliberately sequential build before being trusted (habit 34). Acceptance: the
five test mods re-fixed and compared file by file against the previous build -- 183 files, all
byte-identical.

### A DOWNLOADED TEXTURE THAT DOES NOT LAND CHANGES THE BAND OUTPUT (2026-09-15, OPEN)

Found while A/B-ing the above, and it is **not** caused by it: **fixing one mod twice, with the same
build, produces two different light maps.** Measured on two of the five test mods, alternating run
to run:

```
run 1   YelanTranquilBodyADiffuseRemapDL.dds on disk: yes
run 2   YelanTranquilBodyADiffuseRemapDL.dds on disk: NO
        33312 of 1048576 pixels differ, and every one is a gate that would have REJECTED:
          band   0 -> 255 (fur)   29113 extra pixels moved
          band 255 -> 121 (skin)   4122 extra
          band 115-128 -> 0 (hair)   59 extra
```

The mechanism is exactly the second semantic above. The band gates read the object's diffuse; for a
component the mod does not supply, that diffuse is a DOWNLOAD; when the download does not land, the
gates all pass and the whole legend is applied unconditionally. In game that is a body shaded partly
as fur where it should be cloth -- and it depends on nothing but whether the fetch happened.

Two things follow. **(1)** Any A/B over a fix that edits textures must check whether the downloaded
inputs are present on both sides, or it will report a diff that is not the change under test -- the
clean comparison here was between two runs that both had the download. **(2)** The gate's
"unreadable diffuse passes" rule is right for a mod that genuinely has no such texture and wrong for
a download that merely failed, and the code cannot currently tell those apart. The download side is
where this wants fixing, not the filter.

### `drawindexed = auto` IS ONE DRAW WITH ONE BINDING (2026-09-14)

Stated separately because it is the trap under three of the above. `auto` draws the WHOLE buffer,
which after a merge is every component -- with whatever single set of registers the section binds.
So it is the right output only when the members agree on their textures **and** the mod drew
nothing of its own. Stack it on top of a mod's own draws and the mod renders both variants of
something it meant to toggle between; use it where members need different textures and the later
members get the earlier one's art.

The fix's own shape follows from that: fill `auto` only when the section draws nothing, and where
the members differ, emit one explicit `ps-t*` + `drawindexed <count>, <offset>, 0` block per member
instead. An `.ini` file in that state is correct and also unreadable at a glance -- check it with a
script, not by eye.

<br>

## What the reverse direction needed, for the next skin

Kept from when this section said the work was open, because it is still the checklist:

- **Exists.** `ModTypeId::YelanTranquil` with the `yelantranquil` keyword and a `GIBuilder`
  factory; the reverse vertex-group rows `("YelanTranquil", "Body"/"Bang"/"Eye") -> ("Yelan",
  "")` in `VGRemapData.cpp` (finder-made, half-checked); Yelan's hash / index / vertex-count
  rows and her download folder; the component hashes under `YelanTranquilBody` / `Bang` /
  `Eye`; the frame analysis of the skin on the maintainer's machine; the band legend of both
  skins (Creating Remaps' "The Yelan lessons", point 2).
- **Does not exist, and is the work.** (1) A PARSER for a multi-component mod: three sets of
  buffers, three ib hashes, objects keyed `(component, object)` -- `GIMICharParser` assumes one
  set, and the classifier's `IndexKey` already carries a component column for exactly this.
  Register the skin's hashes under `YelanTranquil` (with a component column, or three
  `HashData` name variants) so a Tranquil mod classifies as her. (2) The inverse of the split:
  MERGING three components' blends / positions / texcoords / ibs into Yelan's single set -- a
  grouped resource that is the mirror of `VGSplitGroupResource` (concatenate the vertex buffers,
  offset each component's ibs by the running vertex count, remap each component's bones through
  its own reverse row into Yelan's numbering), collected the same way through `ResGroupCollect`
  + `BufReplace`. Sentinel `-1` bones from the negative-index side must not appear on this side:
  a Tranquil mod's vertices are already skinned per component. (3) The register layout the
  other way: Tranquil's Body slot C and Bang carry a normal map on `ps-t0` that Yelan has no
  slot for -- drop it and shift down, exactly GanyuTwilight -> Ganyu (`objRegRemovals` +
  `objRegRemaps`), and re-issue `NNFix`. (4) The band table inverted (Tranquil 255 skin ->
  Yelan 115-127, Tranquil 0 fur -> Yelan 255, Tranquil 115-128 hair -> Yelan 0), still
  diffuse-conditional. (5) An identity mod of the skin to test on first -- `identityMod.py`
  refuses a multi-component `hash.json` today; extending it is the first task, and the
  YelanTranquil frame analysis plus its `hash.json` (copied to
  `Tools/Misc/YelanExperiments/YelanTranquil_hash.json`) are the inputs.
- **Reuse, do not re-derive**: the vertex-limit overrides, the skip-only ib section, the
  mipmapped texture writes, `BottomCover` for the draw call, the merge naming -- all in
  `GIMIComponentFixer.cpp`, and most of it wants lifting into a shared base with the classic
  template once a second config exists.

## WUWA IS COMPILED: the fourth fixer template, and four things the port found in shared code (2026-09-19)

`makeWWMIFixer(config)` (`data/IniFixData/WWMIFixer.{h,cpp}`) and `makeWWMIParser(config)`
(`data/IniParseData/WWMIParser.{h,cpp}`) are to a WuWa pair what `makeGIMICharFixer` is to the classic
GI shape: ONE fixer row for the pair, because a WWMI character's components are draw slots of one mesh
(matched by the `vb0` hash plus a `match_first_index`) skinned in one merged skeleton, not mod types of
their own. Per `.ini` the fixer retargets every slot section the mod has onto the target slot the
config's `plan` names (hash, `match_first_index`, `match_index_count`, `vg_offset`, `vg_count`, the
shape-key checksum), binds the mod's textures BY REGISTER on the target's passes (a command list per
source component gated on `ps == <filter>`, one `[ShaderOverride]` per distinct pass), binds a zero
shape-key offset stream at `vb6`, remaps the blend through the library's row over the 8-byte WWMI layout
(`WWMIBlendReplace`, a `RemapBlendReplace` handing `RemapBlendResource` the WuWa elements), hides the
shape-key sections (`hiddenModObjs`, the whole called graph -- which also takes the cloak mod's
`*Batch` shape-key lists the prototype's by-name list missed), skips the target slots nothing is drawn
through, and writes one remapped section per target draw per file. That last one is the GI merge's own
mechanism: the sources are `GraphGroupRemap`ped onto target objects named `(toMod, component<slot>)`,
and colliding claimants of a slot land in further groups -- the copies -- in the sources' numeric order.
Sanhua's config is `IniFixData/Sanhua/SanhuaFixer.cpp`, her texture thumbprints
`Sanhua/SanhuaThumbprints.cpp`. Both configs are bound (`WWMIFixerConfig` / `WWMIParserConfig`,
`makeWWMIFixer` / `makeWWMIParser`), so the next WuWa pair is prototyped as a config on
`CppStrategyOverrides` and transcribed, like a GI character.

**The acceptance is the prototype, on four mods.** `Tools/Misc/Diagnostics/abWWMI.py <mod>` undoes
whatever fix a scratch copy carries, fixes one copy with the prototype and one through the compiled
tables, and diffs: on the identity mod, a succubus mod, the frost mod (toggled draws, textures named
`Component3-NM.dds`) and the RabbitFX cloak (LOD folders, textures declared in a parent's namespaced
`.ini`), every remapped section is identical, every `RemapBlend.buf` byte-identical, the created mask
the same colour in a different DDS container. The copies were the one thing that did NOT match at
first, and it showed in game: the API's `<stem>RemapFix<n>.ini` carried the mod's own text plus that
group's sections, as a GIMI merge's does, and referenced the texture command lists and resources
living in the mod's own file -- and the first in-game run of the compiled cloak mod drew EVERY body
part with the first claimant's textures (the arm skin's, `Images/Sanhua/2_5/
SanhuExorcistBodyWrongTexture.png`), where the prototype's copies, each a whole copy of the fixed
file with the originals commented out, drew it right. So `GIMIFixer` grew two knobs the WWMI fixer
sets: `appendedSectionsInCopies` (the fix's own sections into every copy) and
`copyHiddenSectionNames` (the mod's own `TextureOverride` sections commented out in the copies and
left live in the mod's own file), which is the prototype's shape. The GIMI templates leave both at
their defaults and their output is unchanged. The prototype names its copies the API's way now, so
either undo removes both. **Whether that closes the in-game gap is the pending check.**

Four findings, none of them about Sanhua:

- **A builder-table factory that reads the mod type REGISTRY at table-build time reads nothing.**
  The first parser counted the character's draw slots with `ModTypeIdTools::getModType` when
  `makeWWMIParser` ran -- during the builder table's construction, when the registry is still empty
  -- so it had NO slot objects, and every slot section classified as nothing while the hash-only ones
  (the bone-data override) classified fine: a fix that logged success, hid the shape keys, wrote the
  mask and the zero stream, and drew no component. The slots are read off the parse context's own
  `ModType` at parse time now. Read anything you need from a ModType inside the factory's returned
  lambda, never around it.
- **`GraphGroupRemap` renames as it copies, before any later edit runs.** The texture run and the
  `vb6` line are added right after `run = CommandListOverrideSharedResources` -- and by the time the
  `RegSurroundedAdd` ran, the remap had already renamed that value with the fix suffix, so the anchor
  never matched and nothing was added (the prototype's `GraphRename` ran AFTER its add). The add matches
  the list under both names. The GI templates' index and register edits key on values the remap does
  not touch, which is why none of them ever met this.
- **AN UNDO DELETES EVERY FILE A RESOURCE SECTION INSIDE THE FIX BLOCK NAMES.** `RemapIniRemover`
  collects the `filename` of every section it takes out and the service removes the file, which is
  right for a `RemapBlend` / `RemapTex` / `RemapDL` file the fix produced and destroys the mod for a
  texture the fix merely BOUND: the WWMI fixer declares `[Resource<Role>...] filename =
  ..\Textures\Component0_Diffuse.dds` for a file no resource of the fixed `.ini` names, and one undo
  of the cloak mod took 17 of its 19 textures. `IniKeywords::RemapRef` marks such a section now: the
  remover drops the section and skips its file (`RemapIniRemover::refKeyword`), and both the fixer and
  the prototype name declared resources `Resource<Role><Target>RemapRef`. A folder fixed BEFORE the
  keyword existed still carries deletable names -- rename them in place before running anything over
  it (the cloak folder was migrated that way).
- **Pixel identity needs no download.** The prototype places a hash-less file by correlating it
  against the download folder's textures, which the library cannot do at runtime (`DownloadTools::
  urlPath` is GI-only, and 17 textures of up to 4k is a lot to fetch to answer one question).
  `WWMIFixerConfig::textureThumbprints` holds each game texture as a 16 x 16 grayscale box average
  (256 bytes; `Tools/Misc/Diagnostics/wwmiTextureThumbs.py` generates the table from a download
  folder through the API's own `TextureFile`, so the arithmetic matches the fixer's `thumbprintOf`),
  and a file correlating >= 0.97 with one entry and < 0.90 with every other IS that texture. Measured
  on the cloak's 19 files against the 128 x 128 colour correlation: the same decision on every one.
- **A texture FILE plays EVERY role its hashes name, not the first one (2026-09-19, the red-camellia
  mod).** A WWMI mod declares one `.dds` under two hashes whenever one atlas serves two components:
  `Upper_D.dds` as both the arm skin's diffuse (`4b6d52b9`) and the bodice's (`ebeeda8c`), and the
  frost mod's `Component3.dds` as both the skin's and the skirt's. The index used to give a file the
  role of the FIRST matching hash and stop, so the bodice had no diffuse, no normal and no mask, its
  texture list was never written, and the mod's bodice drew on the Exorcist's slot 3 with the
  EXORCIST'S own textures -- which on that skin's atlas reads as a body that is all red
  (`Images/Sanhua/2_5/SanhuaExorcistBodyRed.png`), with every other part correct. The prototype had
  the same rule, so the A/B was identical and could not see it; what found it was the prototype's
  own per-slot table, which printed `ps-t0=GAME (mod has none)` for a component whose textures were
  plainly in the folder. On the frost mod the same change moves two bindings off leftover VANILLA
  files the folder happened to hold (`Components-3 t=4b6d52b9.dds`, `Components-5 t=16695017.dds`,
  bound through `RemapRef` sections) onto the files the author binds under those hashes, which is
  the mod's own answer. **When the table says a component has no texture, grep the mod's
  `TextureOverrideTexture` sections for its hashes before believing it.**
- **AND A ROLE THE MOD HAS NO FILE FOR AT ALL IS BOUND TO THE SOURCE'S OWN GAME TEXTURE, AS THE
  FIRST WUWA DOWNLOAD (2026-09-19).** Rebinding the bodice's diffuse did not clear the red: the
  hue was the MASK. The red-camellia mod ships no bodice mask and no skirt mask (on Sanhua that
  costs nothing -- her vanilla bodice mask is 95% black), so on the Exorcist's draw those registers
  kept the EXORCIST's mask, sampled at the mod's UVs, and her mask is 19% skin code `(255, 77, 0)`
  laid out for her atlas: skin shading over random patches of cloth, a reddish hue over the whole
  body with every diffuse right. Every earlier test mod shipped its masks, so this is a new
  structural axis ("binds a mask / does not"), not a regression. The rule is the GI texture donor's:
  **the mod's UVs are the source's, so the source's vanilla texture is the right default and the
  target's is wrong by construction.** `WWMIFixerConfig::fallbackTextures` (role -> the source's
  hash) plus `downloadCharFolder` / `downloadVersionFolder` / `downloadPrefix` bind such a register
  to `[Resource<Prefix><Role>RemapDL]`, fetched from `Data/Mod Downloads/WuWa/<Char>/<ver>/
  <Prefix>Texture<hash>.dds` through the same `RemapIniDownload` the GI parsers register --
  `DownloadTools::urlPath` takes a game folder now, and the fixer pushes the download onto the
  `.ini`'s own list at fix time, which `RemapService::fixResources` fetches after the file is
  written. Roles whose hash both skins bind (`eyeMask`, `faceMask`) need no entry. The two mask
  legends are NOT the same, by measurement: Sanhua's masks are `(0,0,0)` / `(203,0,0)` and the
  Exorcist's `(0,51,0)` / `(203,51,0)` / `(255,77,0)`, and mods shipping Sanhua-legend masks have
  drawn correctly on the Exorcist in game, so the green channel is not what the hue was.
  The prototype copies the same file out of the download folder under the same name, so the A/B
  stays exact. RabbitFX, which this mod also calls, was ruled out by reading its shader patch:
  without a glow map bound through `Resource\RabbitFX\GlowMap` it changes no pixel.
- **RabbitFX is a library the MOD calls, and the fix carries the call across untouched.** The
  red-camellia mod's bodice section sets `$\rabbitfx\brightness`, binds `ps-t17` and runs
  `CommandList\RabbitFX\Run`; those lines land in the remapped section unchanged, and a correctly
  installed RabbitFX (`Mods/RabbitFX/RabbitFX.ini` with `namespace = RabbitFX`, one copy, not
  `DISABLED`) accepts them there exactly as on Sanhua. So the red body was NOT RabbitFX -- and
  neither would RabbitFX 8.2 read that mod's `ps-t17` on Sanhua herself: its shader patch declares
  `t50`/`t51`/`t60`-`t65` and takes its maps through `Resource\RabbitFX\GlowMap` / `FXMap`, never
  `t17`. A mod's effect layer working or not is the mod's business; the fix only has to carry it.
- **...but carrying the call is not enough if the fix TAGS the shader RabbitFX tagged (2026-09-22).**
  Every RabbitFX regex marks the pixel shader it patches `filter_index = 1718.1`, and `Run` /
  `SetTextures` act only `if ps == 1718.1`. A shader holds ONE filter index, so a fix that tags a
  pixel shader with its own index for pass gating switches RabbitFX off on that pass -- globally,
  since a `[ShaderOverride]` is keyed by hash. Chisa6's backless sweater cuts its see-through panels
  out with an FX map; on ChisaParfait they rendered RED, because the mod paints them with the skin
  mask code over a near-black diffuse (harmless while every pass discards them) and the fix's tag on
  one of the upper body's passes had switched that pass's discard off. **You cannot tell from a dump
  which shaders are RabbitFX's**: only `[ShaderRegexMain]` has its `dump = desc` lines switched on,
  and six more regexes (Outline, SingleOutput, Eye, ...) patch shaders without a trace. So the rule
  is **never tag a pixel shader; gate passes through their VERTEX shaders**, as an OR over every
  vertex shader a pass is drawn with -- one pass can have several (the Parfait face pass runs on two
  across dumps, `32414b55` on a different one per component). `chisaParfaitFix.py`'s
  `PassVertexShaders` is the table, and a WWMI fixer config with pass gates needs the same.

Open: WuWa BUFFER downloads (a mod missing a whole component draws nothing there -- the texture
fallback above is the only WuWa download so far); the reverse direction; the `disabled/` folder of
a mod is still fixed (harmlessly); the LOD hashes of the skin.

### CHISAPARFAIT -> CHISA DRAWS NOTHING, AND THE .INI IS NOT WHY (2026-10-01)

The first in-game check of that direction -- the guides had said "the reverse direction is unseen"
and it is now seen. **The character disappears entirely.** Not wrong textures, not a warped mesh:
base Chisa renders normally with the mod parked, and with any ChisaParfait mod loaded only her
weapon is left on screen.

Reproduced on **ChisaParfait1, ChisaParfait2 and ChisaParfaitIdentity** -- the identity mod is the
cleanest repro, and the one to debug against.

**It is not the .ini, and the log proves it rather than suggesting it.** With `calls = 1` for one
reload (see Game View's "ASK THE LOG..."), every gate the remapped sections carry comes back true:

```
[...ComponentNChisaRemapFix] if $mod_enabled: true {
[...ComponentNChisaRemapFix] if resourcemergedskeleton !== null: true {
[...ComponentNChisaRemapFix] handling = skip
[...ComponentNChisaRemapFix] DrawIndexed(N, N, N)          x37230
```

So the sections match Chisa's `afa1587c`, the mod registers, the merged skeleton exists, the
original is skipped and **the draws are issued**. The geometry is being drawn and is not visible,
which puts the defect downstream of everything the fix writes into the `.ini` -- in the skinning:
the merged skeleton, the blend remap, or the vertex buffers the draw reads.

Everything the static checks can see is clean: 0 dangling references on three of the four mods (the
fourth's four are its author's own, in a Chinese-named `ButtonUI` overlay the fix never touches), no
`NotFound`, every texture binding either the mod's own file or a deliberate download, and the
generated `ChisaRemapBlendRemap{Forward,Reverse}.buf` are structurally sane (512 entries, forward max
418 which is Chisa's range, 181 nonzero).

**It is not the hand-mapping fix of the same day.** Reverting that edit, rebuilding and re-fixing
left the character exactly as invisible, which is the A/B worth doing before blaming your own change
(Overview habit 56).

**WHAT THE BISECT RULED OUT, AND THE ONE DEFECT IT PROVED (2026-10-01).** Four probes, each one
line in the fixed `.ini` and no rebuild -- the cheapest instrument available here, and worth reaching
for before any code:

| probe | result |
| --- | --- |
| bind the UN-remapped blend buffer (`vb4`) | still invisible -- **not** the `BlendRemapper` |
| bind the MERGED skeleton instead of the remapped one (`vs-cb4` / `vs-cb3`) | still invisible -- **not** the `SkeletonRemapper` |
| revert the same day's hand mapping, rebuild, re-fix | still invisible -- **not** the vertex groups |
| let WWMI's skeleton MARKER survive (below) | still invisible -- necessary, not sufficient |

**The proved defect: two of the fix's own command lists race for WWMI's skeleton marker, and the
wrong one wins.** Every remapped section runs `CommandListOverrideSharedResources...` before
`CommandListMergeSlot<N>...`, and the first of those does

```
if vs-cb4 == 3381.7777
	vs-cb4 = ResourceMergedSkeleton        ; the SOURCE's skeleton
endif
```

`3381.7777` is WWMI's marker meaning "this constant buffer is still the raw skeleton". Binding a real
buffer there CONSUMES it, so the fix's own merge, guarded by the same test, can never fire: measured
in the log, `[...MergeSlot0ChisaRemapFix] if vs-cb4 == 3381.7777` is **false 2565 times and true
zero times**. Its `SkeletonMerger` and `SkeletonRemapper` never run, `ResourceRemappedSkeleton...` is
never produced, and the draw skins blend indices in CHISA's space (up to 418) against ChisaParfait's
264-bone skeleton. That collapses the mesh, which is why the draws issue and nothing is visible.

**There are TWO consumers, and the first one is why removing the binding alone did nothing.**
`CommandListTriggerResourceOverrides...` runs before everything else in each remapped section and
does `CheckTextureOverride = vs-cb3` / `= vs-cb4`. `CheckTextureOverride` makes 3dmigoto run
whatever section matches the buffer currently bound there -- the mod's OWN, SOURCE-space skeleton
merge -- and that consumes the marker before the binding in (2) is even reached.

Removing BOTH does make the fix's own pipeline run: the guard goes from false 2565 / true 0 to
**true 2630**, and its `SkeletonMerger` and `SkeletonRemapper` each run 4734 times. The model is
still invisible, so a further layer remains -- but the generator now has a precise target, because
the direction that WORKS does not emit either construct:

| in the fix's generated lists | forward (works) | reverse (broken) |
| --- | --- | --- |
| `CheckTextureOverride = vs-cb4` | **0** | present |
| `vs-cb4 = ResourceMergedSkeleton` | 8, and no `vs-cb3`/`vs-cb4` touched in `OverrideSharedResources` at all | present, inside `OverrideSharedResources` |
| `SkeletonMerger` / `SkeletonRemapper` / `MergeSlot` | 32 | present |

The forward direction leaves the skeleton slots completely alone in its trigger and shared-resource
lists, so its own merge sees the marker.

**Neither line is generated -- both are the MOD's own, copied.** `CheckTextureOverride` appears
nowhere in the C++ core. ChisaParfait's mods carry `CheckTextureOverride = vs-cb3` / `= vs-cb4` in
their own `CommandListTriggerResourceOverrides` and Chisa's mods do not, which is the whole of the
direction asymmetry: the fix copies the list verbatim into the remapped sections, where it reaches
the mod's own source-space skeleton merge.

**FIXED IN THE GENERATOR (2026-10-01), and it is the same idea the surrounding code already had.**
`WWMIFixer`'s `buildRegRemovals` already drops `run = CommandListMergeSkeleton...` when
`targetPast256_`, for exactly this reason -- that list writes the TARGET's bone indices into a
skeleton the mod declares for 256. It just did not drop the other two routes to the same place. It
now also removes, under the same condition:

```
CheckTextureOverride = vs-cb3 / vs-cb4
vs-cb3 = ResourceExtraMergedSkeleton
vs-cb4 = ResourceMergedSkeleton
```

Measured before and after, in the shipped build: `[...MergeSlot0...] if vs-cb4 == 3381.7777` goes
from **false 2565 / true 0** to **true 2685**, and the fix's own `SkeletonMerger` and
`SkeletonRemapper` from never running to **4833 times each**. The forward direction's output is
byte-for-byte unaffected (`targetPast256_` is false there, and its mods carry neither line anyway).

**AND THE DUMP FOUND THE REST OF IT (2026-10-02).** One narrowed frame dump --
`--options "dump_cb dump_vb dump_ib buf txt"`, taken from the character menu with XXMI's logging
off, 7406 files and no watchdog kill -- settled in minutes what reasoning had not.

**The remapped draw had no `vs-cb3` and no `vs-cb4` at all.** Every normal character draw in the
same frame dumped both; ours dumped neither. No skeleton means no valid transform, and that renders
as NOTHING rather than as something wrong -- which is why four probes aimed at the skinning all came
back identical.

3dmigoto names the cause in the dump's own `log.txt`:

```
[mergeslot0chisaremapfix] resourceextraremappedskeletonchisaremapfix = copy resourceextra...
  Copy source was NULL
[mergeslot0chisaremapfix] vs-cb3 = resourceextraremappedskeletonchisaremapfix
  Copy source was NULL
```

`[Resource...RemappedSkeletonRW]` was declared EMPTY -- no type, format or size -- and bound
straight to `cs-u5` as the compute shader's UAV. An empty resource has no backing buffer: the
dispatch writes nowhere, the `copy` after it has no source, and **binding a null resource UNBINDS
the slot**. Chisa's own identity mod seeds the pair from the merged RW before its dispatch
(`ResourceRemappedSkeletonRW = copy ResourceMergedSkeletonRW`); the fix now does the same, and the
merged RW is the right source because it is declared with a size and has just been written by
SkeletonMerger.

**With that, the model draws.** Not correctly -- it comes in enormous, with the camera inside it --
but drawing and mis-skinned is a different and far more tractable failure than invisible.

**AND THE ENORMOUS MESH IS `vb0` (2026-10-02).** A second dump, with the skeleton now bound,
measured every part of the skinning and found it correct:

* the skeleton matrices are SANE -- 512 bones, 25% all-zero, rotation rows of median length 1.000,
  translations median 25.4, every figure matching a working character draw's
* the skeleton is correctly LOCAL-indexed. The test needs no external reference: if the remapper
  ran, `ours[i] == merged[ForwardMap[i]]`, and for any `ForwardMap[i] >= 186` that slot still holds
  its seeded merged value, so `ours[i] == ours[ForwardMap[i]]` must hold. **108 of 108 witnesses
  agree**, so `SkeletonRemapper` ran and its output is right
* the blend indices are correctly local: max 185, exactly 186 distinct

**A WRONG TURN WORTH KEEPING, BECAUSE THE EVIDENCE LOOKED SO GOOD.** The draw's stream list shows
`vb1`-`vb4` with no hash -- the mod's -- while `vb0` is named `vb0=afa1587c`, is 775056 bytes where
the mod's `Position.buf` is 832932, and is **byte-identical by md5 to CHISA's own** position buffer.
That reads as proof that `vb0` never took and the draw was running the mod's indices against the
target's vertices. It was written up as the answer.

**It is not true. `vb0` does take.** Halving every position in the mod's own `Position.buf` visibly
changed the render; restoring it changed it back. The draw reads the mod's vertices.

What the dump shows is **frame analysis naming a stream by the hash it TRACKS for that slot and
dumping that original**, not the custom buffer bound over it. A mod-supplied buffer has no tracked
hash, so it dumps as `vb1` with no `=hash` and with the mod's contents; an overridden slot that the
game had already given a hash still dumps under the game's name and the GAME's bytes. Both the name
and the md5 are then consistent with a conclusion that is wrong.

**The rule: a frame dump tells you what 3dmigoto KNOWS about a slot, not what the draw reads.** When
the question is whether an override reached the draw, change the file and look -- one behavioural
probe outranks any amount of agreement between a filename, a size and a checksum.

With `vb0` cleared, every input to the draw has now been measured and is correct: positions the
mod's, blend indices local 0..185, weights summing to exactly 1.00, the skeleton sane and correctly
local-indexed. Skinning slot 0's vertices offline with the dumped blend and skeleton puts them at
**median 111.6 against 112.2 before skinning, max 150** -- exact character scale. So the data that
reaches the draw is right, and the model still renders enormous, which is where this stands.

**The next lead, probed and real: the remapper's `vg_count`.** The fix overrides it to a global 186
(`blendRemapBones_`) for every slot, where Chisa's own mod passes each component's own count
(128 / 121 / 28). Deleting the override so the slot's own count stands brings at least one slot back
to roughly the right size -- a recognisable piece of the outfit at normal scale -- while others still
explode. So the value is substantive and per-slot, and a blanket removal is not the answer either.
That is where to pick this up.

**Two general lessons from the shape of this hunt.** A resource that is empty rather than wrong
fails SILENTLY in both directions -- nothing is drawn and nothing is logged as an error, only a
quiet "Copy source was NULL" inside a frame dump nobody takes by default. And four one-line probes
that all come back identical are not four dead ends: they were bisecting the SKINNING while the
defect was that no skeleton reached the draw at all, which no amount of swapping one skeleton for
another could reveal. When every probe inside a subsystem says "no change", suspect that the
subsystem is not running.

**The model is still invisible.** So the dead skeleton pipeline was real and is not the whole story;
at least one more layer sits behind it. What is now known good: the sections match, the mod
registers, the draws issue, the fix's own skeleton merge and remap run, and the blend buffers are
structurally what Chisa's own working identity mod has (`ChisaRemapBlend.buf` saturating at 255 is
NORMAL for a character past 256 -- her own mod does the same -- because the uint8 indices are
window-local and `BlendRemapVertexVG.buf` carries the real ones, 189 distinct, max 418). The next
thing to measure is what the skinning actually produces: a frame dump of one remapped draw would
show whether the vertices collapse to a point, fly off, or go NaN, and each of those points
somewhere different.

**The general lesson is the marker, not Chisa.** WWMI signals state through sentinel VALUES in
constant-buffer slots, so any generated command list that writes such a slot changes what every
LATER list sees. Two generated lists guarded by the same sentinel are order-dependent by
construction, and the one that runs first silently disables the other -- with no error, no warning,
and a log that shows every gate it does reach coming back true.

One structural difference worth starting from: in this direction the TARGET is past 256 bones
(Chisa, 419), so WWMI's blend remap has to carry the target side. The forward direction's target,
ChisaParfait, is 264 -- over 256 as well and working -- so "target over 256" is not by itself the
answer, but the 419-bone case is the one that fails.

### THE WWMI BLEND-REMAP CONTRACT, READ OUT OF WWMI'S OWN SHADERS (2026-10-02)

"Check the bone stride against the game's vertex shader" has no answer, because **WWMI never patches
the game's vertex shader.** Nothing in `WuWa-Model-Importer.ini` touches bone indexing:
`[ShaderRegexEnableTextureOverrides]` hooks every vertex shader only to fire `CheckTextureOverride`
callbacks. The game's shader is stock, and the whole remap happens by swapping the constant buffer
bound at `vs-cb3` / `vs-cb4` and the blend buffer at `vb4`. So the contract is not in the game's
disassembly, and frame analysis cannot dump a shader anyway (`analyse_options` has no such option) --
it is in WWMI's three compute shaders under `Core/WWMI/Shaders/`, which are plain readable HLSL.
Reading them is minutes; a hunting-mode shader dump is a `d3dx.ini` change and the maintainer's call.

What they say, all of it load-bearing:

* **A bone is 3 x `float4`, 48 bytes**, bone `i` at float4 index `i * 3` (`SkeletonMerger.hlsl`).
* **The game's per-draw skeleton is `cbuffer Skeleton : register(b8) { float4 Skeleton[768]; }` --
  256 bones, component-LOCAL and 0-based.** That 256 is where the whole blend-remap machinery comes
  from: a character past 256 merged bones cannot be addressed by one draw, and an 8-bit blend index
  could not name it anyway.
* **`vg_offset` is a MERGE-time parameter only.** `MergedSkeleton[VertexGroupOffset * 3 + vg_id * 3]`
  -- it says where a component's window sits in the merged array, and it is never added at draw time.
  A plan that "corrects" `vg_offset` at the draw is aimed at nothing.
* **`vg_count` means two different things** depending on which shader is being dispatched: for the
  merger, how many bones of the game's cb to copy; for the remapper, how many LOCAL ids to fill. The
  same variable, set twice per block, and the second value is the one the remap uses.
* **Both remap maps are 512 entries PER REMAP ID** (`RemapId * 512`, in both `BlendRemapper.hlsl` and
  `SkeletonRemapper.hlsl`), so a one-remap mod's map file is 1024 bytes and a three-remap mod's 3072.
* **`BlendRemapper` writes only the 8 INDEX bytes** of each 16-byte vertex
  (`RemappedBlend[v * 16 + i] = ReverseMap[FullRangeVG[v * 8 + i]]` for `i < 8`), never the weights --
  so its output buffer must be seeded by copying the blend buffer, bound `R8_UINT` with no stride for
  the pass, and handed its stride back with `copy_desc` before `vb4` reads it.
* **The remap is meant to run ONCE PER FRAME at `[Present]`, from the COMPLETE merged skeleton** --
  merge per draw into a persistent RW buffer, then `[CommandListUpdateMergedSkeleton]` snapshots it
  and remaps. WWMI Tools' own output does it that way; the generated fix does merge-then-remap inside
  every slot's draw, from a skeleton only partly filled at that moment. Not shown to cause a symptom,
  but it is a divergence from the design and the first thing to align if one appears.

Checked against the generated ChisaParfait -> Chisa fix, **every one of those is satisfied**: 180
distinct merged ids map to 180 distinct locals with 0 round-trip failures, 0 collisions, and every
local inside all three ceilings (`vg_count`, the 256-bone cb, the 8-bit index); the forward and
reverse map files are 1024 bytes each; the formats and the `copy_desc` match `ChisaIdentity`'s
working ones exactly. **`ChisaIdentity` is the reference to diff against** -- it is a >256-bone Chisa
mod that works, so its `mod.ini` is what the generated one is supposed to look like.

### A PLACEHOLDER A LATER PASS OVERWRITES IS STILL WHAT RENDERS WHEN THE PASS DOES NOT LAND (2026-10-02)

Which left one thing, and it is in none of those checks. `WWMIFixer` wrote the remapped `Blend.buf`'s
index bytes as **`mapped & 0xFF`** -- the merged id truncated to the byte the format holds -- on the
reasoning, written into the comment as "Truncated on purpose", that WWMI's `BlendRemapper` overwrites
those bytes at run time from the 16-bit ids in `BlendRemapVertexVG.buf`.

The reasoning is true and the value is still wrong, because **`mapped & 0xFF` is correct under no
circumstances at all.** Chisa's bone 409 truncates to 153 -- not an invalid index that fails loudly,
a live bone somewhere else on the body. Measured on the generated ChisaParfaitIdentity: **29606 of
69411 vertices, 42%, named a bone they are not weighted to.** Any frame the compute pass does not land
draws a scrambled mesh rather than nothing, which is the reported "a lot of polygons surrounding it".

**And it is invisible to every instrument used on this bug for two days.** The maps round-trip, the
weights are untouched, the positions are the mod's, the dumped `vs-cb4` skeletons skin offline to
correct character scale -- because the wrong ids are exactly the ones the pass was going to replace,
so nothing that measures the *inputs* can see them. It is the `vb0` lesson again (a frame dump shows
the resource the hash TRACKS, not the override): the artifact on disk and the data the GPU consumes
are different things, and only the first is checkable offline.

The fix is to write **`reverse[mapped]`, the local id** -- precisely what the compute pass computes,
so it is idempotent with the pass and correct without it. That needs the reverse map, which the
function used to build *after* writing the blend, so the construction moves ahead of it. After the
change all 69411 vertices carry the local id and none a truncated one
(`Tools/Misc/Diagnostics/wwmiBlendPlaceholder.py`).

Scope: only the >256-bone TARGET path writes those map files, so only ChisaParfait -> Chisa goes
through it. The forward direction's blend goes through `remapFromVertexVG` and is untouched -- worth
proving rather than asserting, and the proof is that the patched function writes `out.forward` /
`out.reverse` unconditionally at its end while the forward direction produces neither file. (Its
`.buf` md5 *does* move across the rebuild, which reads like a regression and is not: that is the
forward row's hand-corrected hands from `0ea03da1`, and the `.ini` staying byte-identical is the
corroboration, since a vertex group row change moves blend bytes and nothing else.)

**A general rule out of it:** when a generated artifact is a placeholder for something a later pass
writes, write the value that pass would write. A placeholder that is wrong on purpose turns "the pass
did not run" from a blank screen into a plausible-looking wrong picture -- and the days between those
two diagnoses are the cost.

**AND THE IN-GAME A/B DID NOT SETTLE IT -- BUT NOT FOR THE REASON FIRST WRITTEN HERE
(2026-10-02).** The first version of this section said the render was *unstable across reloads*: four
reloads of ChisaParfaitIdentity, same files and same build, gave four different pictures, one of them
showing a correctly scaled and placed garment. That was wrong, and the control that settles it is the
one not taken -- **three screenshots with NO reload at all move MORE than the reloads do** (86 against
48 mean absolute difference over the model region, `Tools/Misc/Diagnostics` style probe). The
character in the Overview menu is ANIMATED, and stray planes swing with it, so any two frames differ
enormously whatever was changed in between.

So there is no race, the one good-looking frame was a pose rather than a lucky outcome, and the
placeholder defect remains proved by MEASUREMENT (deterministic, 42% of vertices, a check that fails
against a reconstruction of the old output and passes against the new) and **not** by any picture.

**The rule, which the repo already half carries** (Overview's "A screenshot statistic is only as good
as its mask"): a screenshot statistic needs a CONTROL as much as it needs a mask. Before attributing
a difference between two frames to a change, take two frames with the change held constant and
measure the same thing. In a menu with an idle animation that control is seconds of work and it
invalidates the whole comparison. For this pair, prefer a still pose -- or compare a measured
quantity rather than a picture.

### A HIDDEN TARGET SLOT'S BONES STILL HAVE TO REACH THE FIX'S OWN SKELETON (2026-10-02)

A target slot nothing is remapped onto gets a `...RemapHide` section: the skin's own geometry is
skipped and its bones are still merged. They were merged into the wrong buffer. That section ran the
host's copied `CommandListMergeSkeleton<fix>`, which writes `ResourceMergedSkeletonRW` -- **the MOD's**
merged skeleton, sized for the source -- while the blend remap reads the fix's own
`ResourceMergedSkeletonRW<fix>`.

So every bone in a hidden slot's window stayed zero in the buffer that matters. On
ChisaParfaitIdentity that is Chisa's `[391, 419)`, carrying bone **409**, which **1185 weighted
influence slots** name: every one of those vertices skinned against a zero matrix and collapsed to
the origin, and a triangle with one corner at the origin is a plane straight across the scene.

It also means an earlier "dead bone" repair was aimed at the wrong thing: ten source bones had been
remapped ONTO 409 precisely because a frame dump showed it live and its neighbours dead -- a dump of
the fix's own incomplete skeleton, which is the circular-oracle trap again.

The fix emits `CommandListMergeWindow<fix>`, a merge-only list writing the fix's buffers, and points
the hide sections at it. `Tools/Misc/Diagnostics` territory: the check is to list every window, say
which section merges it and into whose buffer, and sum the weighted slots riding on windows nobody
merges -- 1185 before, 0 after.

### THE REMAP RUNS ONCE A FRAME NOW, WHICH IS WWMI'S DESIGN AND NOT A FIX FOR ANY KNOWN SYMPTOM (2026-10-02)

The generated fix merged, remapped and bound inside every slot's draw, so the remap read a merged
skeleton holding only the windows merged so far that frame. WWMI's own design, and every working
mod's, is: merge per draw into a persistent RW buffer, and snapshot-plus-remap **once per frame** at
`[Present]`, so the next frame's draws all bind one complete skeleton.

That is now what the fix emits -- `CommandListRemapMergedSkeleton<fix>`, latched on `$state_id` (the
host's frame counter) and called from the top of each slot's merge list, which is equivalent to
`[Present]`: nothing but those merge lists writes the RW buffer, so at the frame's first remapped
draw it still holds exactly the previous frame's complete merge. Anchoring it there rather than
appending a `[Present]` keeps the hook in the fix's own sections; **no `.ini` in the corpus carries
two `[Present]` sections**, so appending one would bet on 3dmigoto merging duplicate sections within
a file, which nothing here establishes.

**Be clear about what this bought: nothing demonstrated.** It was motivated by an unstable render
that turned out to be the Overview menu's idle animation (see the correction above), and after it the
model still draws the planes. It is a correctness alignment with the importer's design, worth having
and worth not mistaking for a repair.

### CHISAPARFAIT -> CHISA RENDERS: IT WAS `vb6`, THE STREAM NOTHING IN THE FILES CAN SHOW (2026-10-02)

**The planes were the game's live shape-key stream.** Chisa's component 2 and 3 draws read a SIXTH
vertex stream, `vb6` -- stride 24, first element an `R32G32B32_FLOAT` position offset, addressed by
vertex id and sized for HER draw's vertex count. The fix bound `vb0` through `vb4` and left `vb6`
alone, so every remapped vertex took whatever offset Chisa's buffer held at the same index. Measured
against a frame dump of Chisa herself: of the vertices the body draw's range reaches, **4213 index
past the end of her 38964-entry buffer** -- undefined reads, which is what stretched across the
scene -- with 470 more on another slot and ~960 taking a real displacement computed for one of her
vertices.

**Binding a zero `vb6` on the remapped draws fixes it, and the model renders.** The template already
had `zeroShapeKeyStream` / `shapeKeyStreamReg` / `shapeKeyStride` for exactly this, built for Sanhua,
whose arms had the same fault. Chisa's config turned it off together with `hiddenObjs`, and **only
the hiding deserved it**: hiding the shape-key overrides comments sections out of the MOD'S OWN text,
so a mod that really uses its keys breaks on ChisaParfait too, while the zero stream is an addition
to the REMAPPED sections only. Retargeting does not substitute for it -- it makes WWMI's own
shape-key pipeline run against the target's checksum, and never rebinds the game's `vb6`, which is
the buffer the draw actually reads.

**Why the forward direction was never exposed**: ChisaParfait's own draws carry no `vb6` at all. The
asymmetry is the whole reason one direction worked while the other filled the screen, and it is a
property of the TARGET, so it is the first thing to check for any new WuWa pair -- `ls <dump>/*-vb6=*`
and see which of the target's draws have one.

#### The method, which is worth more than the finding

Four rounds of real, measured defects were fixed before this one and none of them was the cause: a
truncated blend placeholder (42% of vertices), a hidden slot's window merged into the wrong skeleton
(1185 weighted slots), the per-draw remap ordering, ten dead vertex-group targets. Each was genuine.
None was it.

What finally worked was refusing to fix anything until the question was answered:

1. **Skin the mesh offline, from the TARGET's own frame dump.** Rebuild the merged skeleton from the
   game's per-component bone data (each component draw's ib `.txt` sidecar gives `first index` and
   `index count`, which names the window), apply the fix's forward map, skin the mod's positions with
   the remapped blend. Result: **all 69411 vertices landed 113-153 units from the origin and every
   bone they used had a matrix.** The data was perfect. That is what said the fault was not in any
   file -- and it is independent of the fix's own output, unlike the three earlier diagnoses that
   were taken from dumps of the fix's own skeleton and could only confirm themselves.
2. **Turn the fix's draws off entirely.** Chisa rendered perfectly, so the planes were the fix's
   draws and not something else on screen.
3. **Draw 1/256 of each range.** Clean -- so it was particular triangles, not a global bad skeleton,
   which is what ruled out everything upstream.
4. **Diff what the target's draws READ against what the fix BINDS.** `ls <dump>/*-vbN=*` per draw
   against `grep 'vb[0-9] = '` in the generated `.ini`. One line of output, and the answer was in it.

Step 4 is the cheap one and it should have been step 1. **A remapped draw inherits every stream the
target's draw reads, not just the ones the fix knows about** -- so enumerate them from a dump before
reasoning about any of them.

### A REAL MOD WAS INVISIBLE WHILE THE IDENTITY MOD RENDERED, AND BOTH CAUSES WERE THE SAME MISTAKE (2026-10-02)

With the `vb6` fix in, ChisaParfaitIdentity rendered and **ChisaParfait1 -- a real downloaded mod --
was still invisible, only the weapon left on screen**. Two separate defects, and both are the fix
reading a real WWMI Tools mod as if it were an identity mod.

**1. A removal matched by value prefix missed `ref`.** `removedRegs` names the resource a binding
must not keep. An identity mod built by `wwmiIdentityMod.py` writes
`vs-cb4 = ResourceMergedSkeleton`; WWMI Tools -- which every downloadable mod is built with -- writes
`vs-cb4 = ref ResourceMergedSkeleton`. The check lowercased and lstripped the value and compared it to
the prefix, so it matched the first and missed the second. The surviving line binds the MOD's merged
skeleton and consumes the `3381.7777` marker, so the fix's own merge never runs. The check steps over
`ref` now. (A real mod's block has a third branch the pairs still do not cover --
`elif vs-cb3 == marker` / `vs-cb3 = ref ResourceMergedSkeleton` -- which no (register, prefix) pair
names, so it survives. Removing it by hand changed nothing in game, so it is noted rather than
chased.)

**2. THE FRAME LATCH, which was mine, from the ordering change earlier the same day.** The
once-a-frame remap latched on `$state_id`, the mod's frame counter. The identity mod maintains it. A
real WWMI Tools mod of the current generation declares `global $state_id = 0`, **never assigns it**,
and keeps its own `$merge_status_id` instead -- so the latch read `0 != 0` forever. 3dmigoto's own log,
with `[Logging] calls = 1` and `debug = 1` for one reload:

```
if $remapped_state != $state_id: false      x 118841
                           true:            ZERO
```

The remap never ran, `ResourceRemappedSkeleton` was never created, and **binding a null UNBINDS the
slot**, so the draw had no skeleton at all -- invisible rather than wrong, which is the same null-bind
trap recorded above for `cs-u5`.

It runs unconditionally now, and needs no frame counter, because the property that mattered never came
from the latch: the merged RW buffer is PERSISTENT and accumulates, so at any draw it holds every
window from this frame or the last, and a remap taken at any point reads a COMPLETE skeleton. The
hide sections carried the same `$state_id` guard and failed the same way -- a hidden slot's window
never reached the fix's skeleton -- so on the >256-bone path that is unconditional too.

**The rule: a mod's own bookkeeping is not the fix's to depend on.** `$state_id`, `$merge_status_id`
and whatever the next WWMI generation uses are the MOD's, and they differ between an identity mod and
a real one. A fix may read the marker the IMPORTER sets and the resources it declares; anything the
mod maintains for itself can be absent, stale, or renamed.

**And the corollary that cost the most here: the identity mod is not a sample of one, it is a sample
of none.** It is generated by this repo, so it agrees with the fix's assumptions by construction.
Every defect in this round was invisible on it and obvious on the first real mod. Fix on the identity
mod; CONFIRM on a downloaded one, before believing any of it.

#### Reading the log, which is how both were settled

`[Logging] calls = 1` alone gives API calls and no command-list tracing -- the `if ... : true {` lines
need `debug = 1` as well, and that pair wrote **3.1 GB for one reload**. Worth it, and worth these:

* **Read before restoring.** The first attempt restored `d3dx.ini` and truncated the log in the same
  command as the reload, destroying the trace that had just been collected.
* **The log lowercases a `run` target**, so `grep MergeSlot` finds nothing while
  `grep -i mergeslot` finds 22075 hits, and section names appear namespaced by path
  (`[commandlist\mods\<mod>\...\mod.ini\mergeslot3chisaremapfix]`) -- a literal
  `TextureOverrideComponent3ChisaRemapFix` matches nothing.
* **Truncating a file the game holds open does not free it.** The handle keeps its offset, so the
  size comes back. It took ending the game to clear 23 GB.
* **And it can kill the game**: Unreal's watchdog ended this session with "Application Hang Detected"
  a few minutes after the 3.1 GB reload, which is the risk Game View already warns about for frame
  dumps.

### THE FOUR-MOD SURVEY: GEOMETRY IS FIXED, TEXTURES ARE NOT, AND THE IDENTITY MOD COULD NOT HAVE TOLD YOU (2026-10-02)

With the `vb6`, `ref`-prefix and frame-latch fixes in, **all four ChisaParfait mods draw their own
geometry on Chisa** -- no planes, nothing invisible. The remaining faults are all texture or material,
and they line up with one number:

| mod | roles the fix DOWNLOADS | in game |
| --- | --- | --- |
| ChisaParfaitIdentity | **0** | correct |
| ChisaParfait1 | 6 (Face diffuse+mask, Hair mask, Prop x3) | one jagged outlined patch on a thigh |
| ChisaParfait2 | 14 (adds **Upper** diffuse+mask+normal, Panel, Hair) | black fingers on ONE hand, a grey band down the centre of the face |
| ChisaParfait3 | 7 (**Upper mask**, **Lower mask+normal**, Hair, Face mask) | geometry right, whole body RED, skirt YELLOW |

**The identity mod downloads nothing**, because it ships every one of the character's textures by
construction. So it exercises **none** of the download-fallback path, and every fault above is
invisible on it. That is the same lesson as the `$state_id` latch, in a second subsystem on the same
day: it is not a sample of one, it is a sample of none.

A role the mod ships no file for is bound to the SOURCE's own game texture, downloaded -- which is
deliberate and documented (`WWMIFixerConfig::fallbackTextures`), because the mod's UVs are the
source's. What that does NOT account for is the MASK: a downloaded ChisaParfait mask carries
ChisaParfait's material packing and is being read by CHISA's shader, and "a hue over body and clothes
is the MASK" is already the first row of the WuWa triage table. ChisaParfait3 downloads both the Upper
and the Lower mask and is red over its whole body; ChisaParfait1 downloads neither and has one small
patch.

**Not yet established**, and the next things to check rather than assume:

* whether a downloaded mask is repacked at all. The hair NORMAL is
  (`ChisaParfaitHairNormalRepackRemapTex.dds` appears in every mod's table), so the machinery runs for
  one role on one component -- but every `...MaskRemapDL.dds` is bound raw.
* whether mod 1's face, which is fully downloaded and looks RIGHT, breaks that story. It is the case
  that does not fit, so it is the one worth reading first.
* ChisaParfait2 and 3 carry 32 and 16 `[Key]` toggles. None was pressed. A default toggle state is a
  cheaper explanation than a texture bug and has not been ruled out.

`Tools/Misc/Diagnostics` has no tool for this yet; the table above was built by parsing each
`CommandList...ComponentNTextures...RemapFix` section's `ps-t` bindings and resolving each resource to
the file it names. That is the prototype's per-slot table, and it remains the instrument for any WuWa
texture report.

### A GHOST BODY SEEN ONLY IN MOTION IS THE SECOND SKELETON, `vs-cb3` (2026-10-02)

Reported on ChisaParfait1 after the geometry was fixed: "a second body like a shadow, very close to
the main body, almost like an outline of the body, only seen whenever Chisa moves". Nothing in any
still shows it -- the silhouette edges are clean at every angle -- and that is the clue, because a
fault visible only while moving is TEMPORAL.

`vs-cb3` is the second skeleton: the PREVIOUS frame's pose, which the shader turns into motion
vectors for TAA. The fix merges and binds it exactly as it does `vs-cb4`, each gated on the
`3381.7777` marker -- and a real WWMI Tools mod's shared-resource list has a THIRD branch that the
removal pairs did not name:

    if vs-cb4 == marker
        vs-cb4 = ref ResourceMergedSkeleton          <- {"vs-cb4", "resourcemergedskeleton"}
        if vs-cb3 == marker
            vs-cb3 = ref ResourceExtraMergedSkeleton <- {"vs-cb3", "resourceextramergedskeleton"}
    elif vs-cb3 == marker
        vs-cb3 = ref ResourceMergedSkeleton          <- cb3 with the NON-extra resource: neither pair

That survivor consumes cb3's marker, so the fix's merge list skips cb3 on those draws and they keep
the GAME's: **the current pose from our remapped skeleton and the previous pose from the target's
own.** The motion vectors are then wrong and TAA smears a second body. In 3dmigoto's log, inside the
fix's own merge list on ChisaParfait1:

```
if vs-cb3 == 3381.7777: true   8827
if vs-cb3 == 3381.7777: false  4418     <- a third of the draws
```

cb4's marker survives on all of them, because the branch that consumed it was already removed -- which
is why the geometry is right and only the ghost is left. The third pair is added and all three
branches now come out empty.

**The general shape**: a (register, value prefix) removal is a rule about a text the MOD wrote, and a
mod generator will write the same intent three ways. Enumerate the branches from a real mod's file,
not from the one the repo generates -- and when a removal is meant to clear a register, assert the
register is clear afterwards rather than that the pairs matched.

**Not confirmed in game**: the ghost is invisible in stills, so the fix is reasoned from the log and
the structure. It needs a look in motion.

### CHISAPARFAIT3'S RED BODY IS NOT THE MASK, THE DIFFUSE, OR THE ROLE ASSIGNMENT (2026-10-02)

Four hypotheses excluded by measurement, so the next agent does not spend the same hours:

**It is not a toggle.** The mod has five keyboard toggles. `p` swaps an outfit piece (the top appears);
the four arrows change nothing visible. The body stays red in every state.

**It is not the mask**, which is where the WuWa triage table points ("a hue over body and clothes is
the MASK") and where this went first. The fix DOES discard the mod's own upper mask -- its log says so
outright, `Textures_1.dds is a flat upperMask, which marks no regions; the source's own is used
instead` -- and that is a real behaviour worth knowing. But it is not the cause here, because the two
masks say almost the same thing: over a 64 x 64 grid the mod's is **100%** `R = 255` and the download
is **94%**, and `R = 255` is bare skin in this pair's legend. Swapping them back changes 6% of one
channel.

**It is not the mod's art.** Mean colour over the diffuses the fix bound: `3_3.dds` (251, 213, 208),
`4_3.dds` (212, 165, 168) -- flesh and pink, not red and not yellow. The body renders red and the
skirt yellow from textures that are neither.

**It is not the role assignment.** Compared register for register against ChisaParfaitIdentity, which
renders CORRECTLY, the kinds match exactly:

| register | identity (works) | ChisaParfait3 |
| --- | --- | --- |
| `ps-t0` | `3c4279a9` mean (126, 128, 0) -- a normal map | `3_0.dds` mean (126, 127, 0) -- a normal map |
| `ps-t1` | `6b7ae743` mean (239, 15, 125) -- a mask | the downloaded mask |
| `ps-t2` | `4c420ea9` mean (216, 186, 187) -- a diffuse | `3_3.dds` mean (251, 213, 208) -- a diffuse |

So the red is a SHADING result, not a texture: correct art, in the right roles, at the right
registers, coming out the wrong colour. The identity mod leaves `ps-t3`-`ps-t9` to the game exactly as
this one does and is fine, so the uncovered ramp registers are not it either on their own.

**What is left, and the method for it** is the one the guides already carry and nothing here replaces:
bisect with a flat unmistakable colour per register over a few in-game rounds
(`Tools/Misc/Diagnostics/purpleSlot.py`'s idea). Two earlier Chisa colour faults -- the translucent
red body and the yellow kimono -- were each found that way and the two strongest prior hypotheses were
wrong both times. A fifth excluded guess is worth less than one round of that.

**One real defect found on the way**, not the cause and worth fixing on its own terms: the mod binds
component 4's mask and normal inside its **component 5** section (its toggle system puts several
components' variants in one section), so the register-role path offers `4_1.dds` for component 5's
roles and never for component 4's. `lowerMask` then has no candidate at all -- no "flat" or "aliased"
message, it simply never entered the running -- and downloads. `AGREMAP_WWMI_PICK=1` prints every
(role, component) choice and is how that was seen.

### THE FLAT-COLOUR BISECT ON CHISAPARFAIT3, AND WHAT IT EXONERATED (2026-10-02)

Four in-game rounds, one register at a time, binding a 4 x 4 flat texture immediately before each
remapped `drawindexed` so it wins over every texture list that ran before it
(`Tools/Misc/Diagnostics/wwmiFlatProbe.py`):

| round | bound | result |
| --- | --- | --- |
| 1 | `ps-t3`-`ps-t9` magenta | the HAIR turned magenta; **the red body and yellow skirt did not move** |
| 2 | `ps-t1` flat black | no change -- not the mask, which is where the triage table points |
| 3 | `ps-t2` flat green | **the whole body, outfit and cap went flat green, and the red glow vanished with it** |
| 4 | `ps-t0` flat blue | no change -- not the normal map |

So `ps-t2` is the sole driver. Then the decisive substitution: bind ChisaParfaitIdentity's **stock**
upper atlas there instead of the mod's own file, changing nothing else. **The model rendered
correctly** -- pink gingham, white skirt, no red, no yellow, no glow.

**That exonerates the fix.** Same register, same role, same pass gate (`if vs == 3381.761`), same
`ShaderOverridePass` hashes and filter values as the mod that renders right -- diffed and identical --
and the same DXGI format on both sides (`BC7_UNORM_SRGB` for the diffuses, `BC7_UNORM` for the
normals). The only thing that differs is the bytes the mod ships, and swapping those alone fixes the
picture.

What remains unexplained is the mod's own art: its atlases render pale pink and gingham when
decoded (`3_3.dds` is a nude body atlas, `4_3.dds` the pink lower outfit) and red and yellow in game.
Its upper diffuse is also the one file in the corpus whose ALPHA is out of range -- 254-255 where
every other diffuse here, the mod's own lower, panel and face included, is 0-112 -- but the face has
a normal alpha and renders red too, so that is a loose end rather than the cause.

**The check that is missing is the one the guides already require and that cannot be run here: the
mod on its OWN character.** Every conclusion above is about a ChisaParfait mod rendered on Chisa.
Until it is seen on ChisaParfait, "the mod is broken or stylised this way anyway" and "the remap
cannot carry this mod's art" are not distinguished -- and the first is likelier than a fix defect
that spares every other mod and every other register.

**The method's own lesson**, which cost four careful hypotheses before it: a flat colour per register
settles in four rounds what measuring the files argued about for hours. The mask was excluded by
measurement (100% vs 94% `R = 255`), the diffuse by its mean colour, the roles by a register-for-
register diff -- all correct, all beside the point, because none of them could say which register the
symptom actually rode on. Bisect FIRST, measure the survivor.

### THE "BLACK SECOND ARM" IS THE HAIR, AND THE `vs-cb3` STORY WAS WRONG (2026-10-02)

Reported on ChisaParfait1: a black second arm behind Chisa's arm, seen when she moves. Identified in
three rounds, and the first reading of it -- that a motion-only fault must be temporal, so wrong
motion vectors from the second skeleton -- was **wrong**, built on a search of my own screenshots that
had looked at the WEAPON arm and the background edge. The maintainer's screenshot
(`Images/ChisaParfait/3_7/ChisaGhost.png`) shows it plainly in a STILL, on the free arm.

The rounds, each one question:

1. **Is it ours at all?** Flat magenta at `ps-t0`/`t1`/`t2` of every remapped draw -- the ghost went
   magenta with everything else, so it is one of the fix's draws, not Chisa's own unhidden geometry
   and not a pass the fix never touches.
2. **Is it mis-skinned?** No. Skinned offline under both merged skeletons, **edge stretch median
   1.000, p90 1.036, and ONE edge of 146056 past 3x** -- the "bones have real counterparts"
   signature. (The first attempt compared skinned POSITIONS and was useless: the two dumps are
   different poses, so a centroid alignment leaves a 4.6-unit median and drowns the signal. Edge
   length does not care about pose, which is why the guides already recommend it.)
3. **Which draw, then?** Silencing component 1's `drawindexed` removed the hair **and the dark band
   together**. It is the HAIR -- a twin tail hanging along the arm, dark, arm-shaped in that pose, and
   physics-simulated, which is exactly why it is "seen when she moves".

**And the mapping behind it is essentially right**: 42 of ChisaParfait's 44 hair bones (27-70) land on
Chisa's own hair component (27-140). Two do not -- **46 -> 0** and **62 -> 13**, both onto her
component 0 -- and `0` is the placeholder value this file already warns about elsewhere, so those two
rows are the thing to look at first. Two bones of 44 cannot by themselves produce a whole second tail.

**What is NOT established, and is the next step**: whether the tail hangs where it hangs on
ChisaParfait herself. The guides' own rule covers it -- check against the mod on its OWN character --
and that check cannot be run from here. A correct remap of a long twin tail onto another long twin
tail will put dark hair beside the arm; the question is only whether its angle and swing match.

**The method note**: three readings of this were wrong before the right one, and all three were
instrument failures rather than domain mistakes. A statistic over guessed pixel COORDINATES sampled
the background and the UID box. A hue classifier over a painted frame conflated yellow with orange
and was not trusted. What worked every time was turning one draw off and looking.

### A BODY DIFFUSE'S ALPHA IS A SCALAR THE SHADER READS, AND A MOD SAVED OPAQUE BLOOMS (2026-10-03)

ChisaParfait3 rendered with a bright red aura around the whole character -- one mod out of four.
**It is the diffuse's alpha.** On Chisa's body pass that channel is not opacity: every body diffuse
either character actually ships sits at a mode of **102** with a ceiling of **134** (Chisa's own
reach 112, 114, 119; the skin's 112, 113, 113, 125, 134). That mod's carries **255 over 100% of the
texture** -- its author saved it fully opaque -- which reads as that term at full and blows the
surface out far enough to bloom. `ChisaParfaitFixer`'s `diffuseAlphaClampFilter` clamps the four
body diffuse roles into the target's band, which is a no-op for a texture already inside it.

**The deciding measurement is one file written twice through the same encoder**, same RGB, same
format, alpha 102 against alpha 255: clean, then glowing. Everything before that had a confound in
it, so make this A/B the first thing you reach for, not the last.

**How it was narrowed, in the order that worked:**

1. Remove **every** texture line from the section (both lists' `run =` and the carried `ps-t`) so
   the draw takes the game's own art -- **no glow**. That is what said it was a texture at all;
   removing them one at a time never did, because each removal left the others and `ps-t2` alone is
   enough.
2. Put exactly one back. `ps-t1` only: **clean**. `ps-t2` only: **glows**. One round each, and it
   named the register.
3. Vary that texture's content. Flat magenta glows the same, at 4096 and at 2048, with and without
   the pass gate -- so not the content, not the size. Alpha was the one property left.

**Two probe bugs are why this took a night, and both are the kind that report success.**

* **`setPixels` + `saveAs` does not write the edited pixels.** `saveAs` re-encodes from `src`, so a
  `.dds` -> `.dds` probe is a byte copy of the original however the pixels were changed. Six probes
  -- an alpha clamp, a half-brightness copy, a painted UV band, two flat colours and a resize --
  were all no-ops that looked like results, and one of them ("the painted band does not appear on
  the body") was read as evidence. **Use `save(img)`**, and read the file back and assert the
  channel actually moved before believing anything the probe says.
* **`ps-t<n> = null` is not "remove this binding".** A null UNBINDS, so the shader samples zero and
  the body goes black -- every albedo-modulated term disappears with it, which reads exactly like
  having found the cause. Delete the line instead, so the register keeps the game's own. This file
  already said that for "what is this register for"; it holds just as hard for "is this register the
  cause".

**And `getPixels()` is destructive** -- the second call on the same `TextureFile` returns an empty
buffer. Read it once into a variable.

**What it was NOT**, each closed by its own round, so none of it needs re-running: the material mask
(deleted, and bound as flat cloth), the normal map (deleted), the diffuse's brightness, the atlas's
saturated-red `U` band, the carried `ps-t` lines, the pass gate, the extra pass, the fifteen toggled
draws (one draw glows as readily as fifteen), the vertex colour stream, the buffer strides (every
resource the fix writes for this mod divides exactly, at 90193 vertices), and the mod's own UI
`.ini`.

**One structural fact found on the way, which is the merge working as designed:**
`TextureOverrideComponent3<Fix>` and `TextureOverrideComponent5<Fix>` carry the same `hash`, the
same `match_first_index` and the same `match_index_count` -- as do 4 and 7 -- because each pair
merges onto one target slot, and they live in different `.ini` files. Both run and both draw:
suppressing one takes away the body, the other the skirt. A pair that reads like an accidental
duplicate here is not one.

<br>

### REGISTERING A TEXTURE EDIT HID THAT ROLE'S FILE FROM THE CARRIED-REGISTER RE-KEY (2026-10-03)

The alpha clamp above is the first `texEdit` this pair has on a role whose register DIFFERS between
the two skins, and it broke the mod on sight: the body came back flat red and the skirt drew with
the downloaded game atlas. The clamp was innocent.

`addTexEdits` rewrites every `resourceOfSlotRole_` entry of the edited role to the fix's own copy
("every binding of the role follows the edited file"), and `CarriedTexRegs` builds its resource ->
role index from that same map. So a carried line naming the MOD's own file resolved to no role, and
an unknown role is **left alone** -- on the register the SOURCE used. ChisaParfait binds her body
diffuse at `ps-t3` and Chisa reads it at `ps-t2`, so the mod's art landed on `ps-t3` while `ps-t2`
kept `ResourceTexture3_2`, a file that mod does not even ship.

**It had been latent since `CarriedTexRegs` landed**, invisible only because every edited role until
now -- all four masks -- happens to sit at the same register on both skins, where leaving the line
alone and re-keying it are the same thing. The fix keeps the pre-edit names
(`preEditResourceOfSlotRole_`) and indexes them alongside the current ones. **A role whose register
moves between the skins is the case to check whenever you add a `texEdit`.**

**Shared code, so it was A/B'd against the other pair**: 11 Sanhua and SanhuaExorcist mods re-fixed
and compared file by file, **598 of 598 byte-identical**. One of them read as two changed `.ini`
files at first and was not -- it was the only mod of the eleven still LOADED, so its previous fix
had come from a different build. Building the pre-change code and re-fixing just that mod settled
it at zero. **A mod the maintainer has installed is not a controlled input**; park it, or re-fix it
with both builds before believing its diff.

### A TEXTURE TOGGLE HAS TWO SHAPES, AND ONLY ONE OF THEM WAS BEING READ (2026-10-03)

The alpha clamp above was verified in game and then the maintainer pressed the **down key** and the
red aura came straight back. `VK_DOWN` cycles `$key2`, and `$key2` is what picks between the upper
body's two diffuse variants -- so the clamp had been built from whichever one the role resolved to
while the other branch kept the mod's raw file.

**`readConditionalBindings` only knew the `this` shape.** A toggle mod usually writes

```
[TextureOverrideTexture7]
if $hair == 0
    this = ResourceTexture7
else
    this = ResourceTexture7a
endif
```

and that is what it reads. ChisaParfait3 writes the same toggle as a **register binding inside the
component's own section**, which the scan never looked at:

```
[TextureOverrideComponent3]
if $key2 == 1
    ps-t3 = ResourceTexture3_3
else
    ps-t3 = ResourceTexture3_3_0
endif
```

`readRegisterVariants` reads it now. Two rules in it are worth keeping:

* **Group per (section, register), never per section.** Two registers of one section are two
  different roles, and merging them would run a mask's filter over a diffuse.
* **A register bound to several resources in a MERGED section is still one group.** Component 5 of
  that mod puts the panel's, the upper body's and the lower body's art through one `ps-t3` on its
  toggles, and each of the three is that slot's diffuse while its branch is live. A file another
  role's edit has already claimed is left to that role, so one file in two groups is not edited
  twice.

**The check that does not need the game, and would have caught both rounds:**
`Tools/Misc/Diagnostics/wwmiBindingAlpha.py` resolves every `ps-t` binding the fix writes to its
file and prints the file's alpha ceiling. Anything above the target's band on the diffuse register
and still live at a draw is a glow waiting for a toggle; `--strict` exits 1 on one.

**Its first version passed against the very bug it was written for**, which is habit 34 arriving on
schedule. It took the LAST write to a register in a section as the one a draw sees -- and the raw
file sat in `if $key2 == 1` with the clamped copy in the `else`, so the later line looked like it
overwrote the earlier when the two are alternatives and only ever one of them runs. A later write
kills an earlier one only if its branch PATH is a prefix of the earlier's; a sibling branch kills
nothing, and a write nested deeper is itself conditional and kills nothing either. With that rule
it fails on the broken `.ini` and passes on the fixed one, which is the pair of runs that makes it
worth keeping.

**And the band is PER CHARACTER.** Chisa's own body diffuses top out at 119 and ChisaParfait's at
134, but **Sanhua's own textures carry alpha 255 with a mode of 255** -- 14 of her 18 large ones sit
above Chisa's band. Run with Chisa's defaults against a Sanhua mod and it reports four defects that
do not exist. Measure the ceiling from the target's own download folder first, and set `--reg` to
the register the TARGET reads its diffuse at, which is not the one the source binds it at.

**Which is the next thing to look at.** Those two are ChisaParfait's DETAIL map, a role the fix
deliberately drops; `CarriedTexRegs` leaves an unknown role alone, and on Chisa `ps-t2` is the
**diffuse**. This author happens to write detail before diffuse, so the diffuse always lands last.
A mod that writes them the other way round would put a detail map on the diffuse register. Leaving
an unknown role alone is right where the register collides with nothing -- `ps-t17 = ResourceClothFX`
on a Sanhua mod -- and wrong where it is a register the slot's own plan uses.

<br>

### TWO BINDING GENERATIONS IN ONE SECTION, AND THE FIX GAVE BOTH OF THEM THE MOD'S ART (2026-10-03)

The maintainer: *"the hat texture is not rendering"*, and then *"the texture of the bandages on
Chisa's breast are not rendering / wrong texture"*. Both are ChisaParfait3, both are component 3,
and neither is a texture problem in the sense the words suggest -- **the fix bound the wrong atlas
to them**, and it did so for a reason that is a property of the SECTION rather than of the texture.

A WWMI component section may **draw before it binds anything**:

```
[TextureOverrideComponent3]
    run = CommandListOverrideSharedResources
    if $key_4 == 1
        drawindexed = 6009, 122481, 0      ; the hat
    endif
    if $key_1 == 1
        drawindexed = 1500, 105372, 0      ; the chest bandages
    endif
    ... eleven more toggled accessories ...
    ps-t0 = ResourceTexture3_0             ; GENERATION 1 STARTS HERE
    ps-t1 = ResourceTexture3_1
    ps-t2 = ResourceTexture3_2
    ps-t3 = ResourceTexture3_3
    drawindexed = 140979, 142263, 0        ; the custom body, on the MOD's art
```

Everything above the `ps-t` lines renders with **whatever the game had bound when it matched the
draw** -- the SOURCE character's own atlas. The author wrote it that way on purpose: those parts are
the game's art, and only the custom body is repainted. After a remap the register holds the
**TARGET's** texture at the source's UVs, so the fix has to bind the source's own, downloaded.

It was binding one list at the top of the section instead, which gave every draw the mod's body
atlas. The hat's UV island sits on a pale, near-featureless part of that atlas, so the hat rendered
as flat skin -- "not rendering". The bandages likewise. Component 4 had the same shape and six of
its seven draws, the skirt and the boots among them, were wrong the same way.

**The thing that decides which shape a mod is, is not in the section at all.** `CheckTextureOverride
= ps-tN` fires a `TextureOverride` keyed on the hash of whatever is bound at that register, and that
section's `this =` swaps in the mod's file -- so a mod declaring those gets its own art on every
draw whether its section binds the register or not. Measured over this repo's WuWa corpus: every
Sanhua mod declares between 20 and 72 of them, 22 of the 25 Chisa mods do, and **ChisaParfait3
declares none**. That is the whole difference between the mod that broke and the mods that did not,
and reading the component sections alone cannot see it. `WWMIFixer` now gates on it.

Of 544 component sections in the corpus, **508 bind nothing** (every draw on the game's art, which
`fallbackTextures` already handled), **33 bind before they draw** (every draw on the mod's art,
which the list at the top was written for), and **3 are this shape**. Two of the three are
ChisaParfait3; the third is Sanhua2's component 5, which declares 44 hash overrides and so is
correctly left alone.

**A generation the mod does not rebind keeps what generation 0 left, and that is right.** The first
version of this fix re-ran the mod-art list at the point generation 1 begins, and that is wrong
twice over: the carried `ps-t` lines overwrite it immediately, and where they do not, it would
replace a game texture the mod deliberately kept. Component 4 binds only `ps-t3`; its normal and its
mask are meant to stay the game's.

**The check for this is structural, because the pixel check does not work.** The obvious test --
sample the bound texture at the draw's UV island and call a low standard deviation "blank" -- was
written first, run against the broken build, and **passed it**: a texture edit is written
uncompressed and the gamma round trip moves every pixel (mean |diff| **26 of 255** on this mod's
body atlas), so the same island measured through two different edits is not comparable, and the hat
scored 0.86 against the right atlas's 0.95. `Tools/Misc/Diagnostics/wwmiDrawArt.py` asks the
structural question instead -- which generation each draw belongs to, and whether a generation-0
draw was left on a file the fix derived from the mod rather than from the download. Against the
build this was found on it reports **21 such draws**; after the fix, none.

**AND THE SAME DEFECT HAS A SECOND SHAPE, WHICH WAS MEASURED AND IS BENIGN (2026-10-03).** A section
that binds *nothing* leaves every draw to the game too, and `fallbackTextures` only covers a role the
mod has no file for -- so in principle a mod shipping a repainted file for a role it never binds
still gets it. ChisaParfait2 is that shape: zero texture overrides by hash, zero `ps-t` lines in any
component section. The audit counted what is actually at stake instead of fixing it: of its **51**
textures, **24 are the game's own pixel for pixel and all 24 are undeclared; 3 differ from vanilla
and all 3 are DECLARED and correctly resolved to the mod's own files; ZERO are
undeclared-and-different**. Falling back to the downloaded game texture reproduces exactly what the
game binds on her, so nothing is lost. Left alone deliberately.

**And the "37 draws" that number came from was my own tool over-reporting.**
`wwmiDrawArt.py` decides "this is the source's art" from the fix's own file NAMES (`RemapDL`,
`Game...RemapTex`), and an edit derived from a download carries neither -- so it counts a correctly
bound download as a defect. The genuine case in that corpus is ChisaParfait3's component 7: **one**
draw, on a texture that is itself vanilla. A naming test over the fix's own boilerplate is the safe
kind, and it was still wrong; the header now says so.

<br>

### A CARRIED LINE PUT BACK A FILE THE SCAN HAD REFUSED (2026-10-03)

ChisaParfait3's `3_1.dds` is a single colour -- one distinct RGBA over 2048x2048 -- so
`flatFallsBackToSource` refuses it and the fix downloads and repacks ChisaParfait's own upper mask.
Then the mod's own carried `ps-t1 = ResourceTexture3_1` re-bound the flat file over it, **after the
fix's list and OUTSIDE the `if vs == ...` guard that list sits behind**, so unconditionally, at the
140979-index draw that is the mod's whole custom body -- whose shader reads `R = 255` as bare skin.

The cause is that a refused file resolves to NO role, and `CarriedTexRegs` deliberately leaves alone
a line it has no opinion about. That rule is right -- `ps-t17 = ResourceClothFX` must survive -- and
the gap is that **a file the fix looked at and refused for this very role is not the same as an
unknown one**.

`reject()` now records `(resource, the role it was refused for)` at both rejection sites, `roleOf`
consults it so the line resolves to a role instead of being skipped, and `editedOf` re-points it at
whatever the role did resolve to. Where nothing stands in at all (`flatLeftToGame`) it answers
EMPTY and the line is dropped rather than replaced, which leaves the game's own texture bound --
what the mod renders with on its own character, and strictly better than binding a file the fix
refused. Nothing returned empty before, so that branch is inert for every other caller.

Over the 22-mod corpus this moves **one file, by one line**.

<br>

### A CARRIED LINE OF NO KNOWN ROLE ON A REGISTER THE PLAN BINDS: THE BLACK SKIN (2026-10-27)

ChisaParfait4 (a swimsuit) remapped onto Chisa with **every patch of bare skin black** -- arms,
torso, legs -- while the face, the swimsuit and the skirt were right. The report said only "the
textures seem incorrect", because on screen it was obvious. Every pre-flight check passed, and so
did `wwmiBindingAlpha.py`, because none of them asks the question that mattered here.

The mod binds its lower body's textures in its own `[CommandListComponent4]`, which the fix copies
into the remapped section, where it runs **after** the fix's texture list and **outside** its
shader gate:

```ini
if $xionzhao == 1
    ps-t3 = ResourceTexture40          ; the diffuse, one toggle variant
endif
if $xionzhao != 1
    ps-t3 = ResourceTexturebody2       ; the other
endif
ps-t0 = ResourceTexture43              ; normal
ps-t2 = ResourceTexture39              ; t=15ce7b3b.jpg -- her R8 DETAIL code map
ps-t1 = ResourceTexture41              ; mask
```

`15ce7b3b` is ChisaParfait's detail map, the role Chisa's shader has no input for and the config
deliberately does not name. So `CarriedTexRegs` found no role for it and **left it alone** -- the
rule written for `ps-t17 = ResourceClothFX` -- on `ps-t2`, which on Chisa's lower pass is the
DIFFUSE. A near-black code map as the skin's albedo. This file had predicted it two sections up
("a mod that writes them the other way round would put a detail map on the diffuse register");
this author writes the detail map after the diffuse.

**The rule now:** a carried line whose file has no known role, on a register the TARGET's plan
binds for that component, is dropped -- unless the SOURCE's own register table reads the same KIND
of texture there (then it is most likely the mod's own art the scan could not place, such as a
hashless normal map at `ps-t0` on both skins). A register the plan does not bind keeps every such
line, so `ps-t17` survives, and a component with no source register table keeps them all, which
is the old behaviour. `CarriedTexRegs::KeepUnknown`.

**And the same list hid a second fault: a toggle written inside a COMMAND LIST was not a
toggle.** `readRegisterVariants` read only `TextureOverride` sections, so `ResourceTexture40` was
never grouped with `ResourceTexturebody2`. It resolved to no role and stayed on the source's
`ps-t3` -- on Chisa a shared lighting ramp register -- while the fix's list always drew the other
variant. Command lists are read now too, so each variant gets its own edit and lands on `ps-t2`.

**What the black actually was:** the WHOLE of component 4 -- her skin, and the belt and arm
frills drawn with it -- shaded with the code map as its albedo. Hide component 4's draws and a
black figure is still there underneath, which reads like a second, black bodysuit and is a good way
to be misled; it is the same black, from the other components' draws of skin under the swimsuit.

**How it was found, which is the reusable part:** the fixed `.ini`'s copied list, read top to
bottom, named a `.jpg` on the diffuse register. Proving it took far longer than finding it, because
of two GameView traps (both in [Game View](../GameView/CLAUDE.md) now): `crop` cuts from the LAST
screenshot and takes no new one, so three "unchanged" probe frames were one stale frame; and **WuWa
stops rendering while the Claude window has focus**, so a screenshot after a reload can be a frozen
frame from before it -- a fresh load once "reproduced" the black with the FIXED `.ini` that way. The
A/B that settled it alternated old and new `.ini` four times and judged only frames proven live
(two consecutive captures that differ): old black both times, new right both times.

Blast radius, `regressBuilds.py` over the 76-folder WuWa corpus (Chisa, ChisaParfait, Sanhua,
SanhuaExorcist, Lynae, LynaePeppermint, Changli, ChangliNymph and their identities): **73
byte-identical**. The three that move are ChisaParfait2 and ChisaParfait4 (the same swimsuit mod,
each by exactly the two lines above and one new resource section) and ChisaParfait3, which loses
four carried `.jpg` detail-map lines that a correct binding of the same register overrode on the
very next line -- so it renders as before.

### THE TWO DIRECTIONS OF A PAIR MUST AGREE ABOUT EVERY SHADER THEY BOTH TAG (2026-10-03)

The worst defect the audit found, because no single-direction test can see it and it needs two mods
to appear. A `[ShaderOverride]` is keyed by shader hash **across every loaded `.ini`**, and a shader
holds ONE filter index. Seven of Chisa's vertex shaders are also ChisaParfait's, so a user with one
mod of each installed -- the ordinary case, with eighteen Chisa mods against three ChisaParfait ones
-- has two files claiming the same shader. Whichever 3dmigoto loaded last wins, and the other mod's
`if vs == ...` never matches: its textures are silently unbound.

`ChisaParfaitFixer.cpp` already knew this and pinned its table. It was still wrong, because it had
**transcribed** the shared values off a forward-fixed `.ini` while `ChisaFixer.cpp` DERIVES its own
from `filterBase`/`filterStep` in map-iteration order -- so adding a pass to the forward renumbered
everything after it and the transcription went stale:

| shader | the reverse declared | the forward actually emits |
| --- | --- | --- |
| `6a6650a9db8983ce` | 3381.722 | **3381.73** |
| `e4a3da6d1d1068b9` | 3381.723 | **3381.731** |
| `fd12d3374ac7a7dd` | 3381.73 | **3381.732** |
| `5fd6e5bb6ff81c53` | *not declared at all* -> `filterBase` 3381.91 | **3381.718** |

Two of the wrong values are live hashes of the forward's own table, so the reverse's lists could
also fire on the **wrong** shader, not merely miss their own. `5fd6e5bb6ff81c53` is the vertex
shader ChisaParfait's eye pass runs on.

**A transcribed value is a snapshot; name them on both sides.** The forward now declares every value
it already emits -- so nothing of its output moves and they stop drifting -- and the reverse's four
are corrected. `Tools/Misc/Diagnostics/wwmiShaderTags.py` is the check, and the honest form of it
reads the fixed `.ini` of every installed mod of BOTH directions and reports any shader carrying two
values: 3 conflicts before, 0 after, over all 29 shaders the pair tags.

The ranges in use, for a pair that needs new ones: the Chisa forward occupies 3381.710..3381.734,
the reverse 3381.76..3381.768, and the Sanhua pair .81-.84 and .91-.96. **`filterBase` is a trap for
the unwary** -- its default is 3381.91, which is also Sanhua's hair shader, so a shader left out of
`filterIndices` lands in another pair's range.

<br>

### A RECOLOUR IN A SIBLING `.ini` WAS THROWN AWAY (2026-10-03)

One of the commonest GameBanana shapes, and `makeWWMIFixer` discarded it entirely. The mod is its
mesh in one `.ini` and, beside it, another holding nothing but

```
[TextureOverrideFoo]
hash = <the GAME texture it replaces>
this = ResourceFoo
```

On the mod's own character the game binds that texture, so the override reaches the mesh and the
recolour shows. Remapped, the slots take the TARGET's textures and those hashes never appear, so the
character rendered **vanilla**. Measured on a synthetic built from the identity mod: 27 files
declared, **0 bound**, and 16 of the target's own downloaded in their place.

The GI component template has read its siblings for this since NeuvilletteMelusent1's `tex.ini`;
the WuWa one did not. `readSiblingRecolours` adds the sibling's files as role candidates, and three
things make it safe: the role is **stated rather than guessed** (the section's `hash` is the game
texture it replaces, and `WWMITextureFacts::roles` is already `hash -> role`); only an `.ini` that
draws a component reads its siblings; and the mod's own candidates are collected first, so where
both name a file for one role the mod's own still ranks ahead. The file keeps its declaration in the
sibling, which this `.ini` cannot name across files, so the existing `declared_` path gives it a
resource of the fix's own named with `RemapRef` -- which an undo leaves alone.

**It found the same defect in a Sanhua mod.** Sanhua2 ships three mesh variants as sibling `.ini`
files and only `mod.ini` declares the face mask `46177147` and the iris diffuse `3cd03f60`; in game
its hash override reaches the copies' draws too, and remapped it stopped. The copies now bind the
same two files `mod.ini` binds, and `mod.ini` itself does not move. **Before accepting that, check
no sibling names a DIFFERENT file for the same hash** -- several variants in one folder is also the
shape where reading siblings would be cross-contamination.

<br>

### CHISA -> CHISAPARFAIT DEFORMS A REAL MOD'S UPPER BODY, AND IT IS NOT `vb6` (2026-10-03, OPEN)

Found in the in-game round after the three audit fixes, and **not fixed**. `Chisa1` remapped onto
ChisaParfait has its torso stretched and folded while the head, hair and weapon are correct.
`ChisaIdentity` through the same fix is perfect, which is what made it findable.

**The frame is how to look, and `vb6` is what it rules OUT.** 3DMigoto only opens `d3d11_log.txt`
at startup, so turning `[Logging] calls = 1` on does nothing until the game restarts -- but a FRAME
DUMP needs no restart. Of the character's ten remapped draws exactly one binds `vb6`, and it is the
component-3 upper body, the only part that is wrong -- which looks like a lead and is not:

* the buffer is **2595096 bytes = 108129 x 24**, exactly the mod's own declared
  `$mesh_vertex_count`. It is NOT sized for the target; `override_vertex_count` on the retargeted
  override is doing its job.
* WWMI's loader runs with the MOD's data -- `$shapekey_vertex_count = 46503`, the mod's own vertex
  id and offset buffers, `Dispatch(1, 1454, 1)` = ceil(46503/32).
* and it WRITES: the buffer is all zero before the loader (draw 000001) and has **5001 non-zero
  entries spanning ids 23822..74834** after it (draw 000003), where 74834 is the mod's last vertex.
  The draw reads that same buffer.

So the shape-key stream is correctly sized, correctly filled, and covers the mod's whole vertex
range. **The deformation is not the shape keys.** Zeroing the stream by hand changes the symptom --
the body collapses into thin spikes instead of stretching -- only because a Chisa mod's body shape
IS a shape key, so removing the morph is its own kind of wrong. Two other hand probes (`vb6 = null`,
and substituting a mod-sized buffer with `this =`) produce that same collapse and prove nothing
either.

**AND A DUMP'S REBOUND SLOTS ARE NOT EVIDENCE ABOUT WHAT THE FIX BOUND.** This is the trap that
made the rest of the round go in circles, and it is general. For draw 000028, measured by md5
against the files on disk:

| slot | what the dump holds |
| --- | --- |
| `vb0` | ChisaParfait's 3.7 download `Position.buf`, byte for byte -- **not** the mod's |
| `ib` | ChisaParfait's download `Index.buf`, byte for byte -- **not** the fix's merged one |
| `vb4` | the game's SIZE (69411 x 16) with content matching no file on disk |
| `vb6` | the mod's size (108129 x 24), zero before WWMI's loader and written after |

The fix's own section demonstrably fires on that draw -- the log shows
`Component3ChisaParfaitRemapFix`, its texture lists, and `overridesharedresources...` binding
`vb4 = resourcechisaparfaitremapblendbuffer` -- and then its cleanup and restore lists put the
game's buffers back. So a slot the fix REBINDS reads back as the game's resource, while one written
in place by a compute pass (`vb6`, the UAVs) shows the written content. **Reading "the draw used
ChisaParfait's geometry" out of that dump is wrong**, and it is an easy mistake because the numbers
are exact.

What this means in practice: use a dump for what a pass WROTE and for which sections fired, not for
which resource a draw was given. For the latter, read the fixed `.ini` and the log's own
`overridesharedresources` lines.

**An earlier revision of this section said the buffer was target-sized at 69271 entries and that 14
of the 19 Chisa mods overran it.** That was wrong: 69271 came from a DIFFERENT draw's layout
descriptor (000017's `vb6`), read as though it described draw 000028's buffer, and the whole
mod-size table was built on it. A dump names a file per draw for a reason -- take the number from
the draw you are actually looking at.

Still open, and the leads that are left after this round:

* the forward direction writes only `ChisaParfaitRemapBlend.buf`, while the reverse writes
  `ChisaRemapBlend.buf` AND `ChisaRemapBlendRemapVertexVG.buf` plus its two remap tables. Chisa is
  past 256 bones, so a mod of hers carries `BlendRemapVertexVG.buf` (uint16 ids up to 418) and the
  guides' own rule is that remapping `Blend.buf` is a no-op for such a character. The asymmetry is
  real; what it does NOT explain is why `ChisaIdentity`, which has the same buffers and the same
  maximum bone id, renders correctly.
* the documented 8-bit fallback ("every bone past 255 will land on bone 0") does NOT fire here --
  checked, the run logs no such note -- because it is guarded on `targetPast256_`, which is false in
  this direction since ChisaParfait's skeleton stops at 250.

Whatever the cause is, it has to account for the identity mod being fine. Four candidate causes have
now been ruled out by measurement, and each time the thing that settled it was a number, not an
argument.

**Zeroing the stream is NOT the fix, measured.** `zeroShapeKeyStream` is `false` here on purpose --
this direction RETARGETS the keys instead, so WWMI's own pipeline is meant to refill `vb6` for the
mod's mesh, and the config's comment says zeroing "BREAKS a mod that really uses its keys". Binding
a correctly sized zero-filled buffer by hand removes the deformation and **collapses the body into
thin spikes**, so the mod really does depend on its own keys. The fix has to make `vb6` carry the
MOD's shape-key output at the MOD's size; the retarget's setup list does run (it is in the log as
`setupshapekeyschisaparfaitremapfix`), and the buffer the draw gets is still the target's.

**Ruled out on the way, each by measurement, so nobody re-chases them:**

* *The shape-key retarget being misconfigured.* The hashes ARE rewritten (`e9b69bed` -> `57bb099f`,
  `a01e7b59` -> `9c738856`), and `shapekey_checksum = 2610` is correct left alone because the two
  characters share it.
* *The three `Resource{BlendBuffer,MergedSkeleton,ExtraMergedSkeleton}Override = ref` lines.*
  Identical in both mods -- 18 each, 9 each inside remapped sections.
* *`mergedSkeletonSlots`.* Both mods weight the same maximum bone id (418), so it cannot separate
  them.

**And two counts of mine were wrong first**, which is the method note. I reported "16 surviving
override lines in Chisa1 against 0 in the identity" and nearly filed it as the cause: the 16 were
the `= null` lines the fix writes to CLEAR those overrides, counted by a pattern that did not
separate `= ref` from `= null`. The shell loop that produced the comparison also shattered on the
spaces in `Chisa - Taihou red bunnygirl` and reported a tidy zero for the other half. Count the
thing that is harmful, not the thing whose name matches, and do path work in Python.

<br>

### WHAT THE TWO-DIRECTION AUDIT ITSELF TAUGHT (2026-10-03)

The maintainer asked for one read-only audit per direction, run in parallel, each working the AUDIT
GATE above. Worth repeating, and worth knowing about:

* **Run one per DIRECTION, not one per pair.** All three defects above were found by BOTH audits
  independently, which is what made them worth acting on before any in-game round. A defect only one
  audit sees is a hypothesis; a defect both see from different configs is a fact.
* **Give them the open items you already know about**, so they quantify rather than rediscover --
  and be ready for the answer to be "that one is benign", which is what happened to the 37 draws.
* **Tell them not to rebuild and not to drive the game.** Two agents sharing one `cbuild`, one
  installed `.pyd` and one running game will clobber each other and the maintainer's own script.
  Read-only on the repo, each with its own scratch directory.
* **EVERY mod under `WWMI/` is the maintainer's already-FIXED copy**; the authored `.ini` is the
  `RemapBKUP<stem>.txt` beside it. An audit that measures those folders as they sit is measuring
  second-run behaviour. One audit's first survey grepped twenty mods for a fix marker, got zero, and
  concluded "all pristine" -- a counter that could only be zero.
* **A brief can be wrong, and the agent should say so.** Mine named
  `Tools/Misc/Prototypes/chisaParfaitFix.py` as the oracle for `ChisaParfait -> Chisa`. Its line 125
  is `SourceName, TargetName = "Chisa", "ChisaParfait"` -- it is the FORWARD prototype. There is no
  prototype for the reverse direction, pipeline steps 9/9a were skipped, and **`abWWMI.py` on that
  direction runs the compiled fix in both arms and can only ever report "identical"**. Any
  confidence resting on that A/B was unfounded.

<br>

### AND AN EDIT IS WRITTEN UNCOMPRESSED AND UNFLAGGED, SO A COLOUR EDIT KEEPS ITS GAMMA

`maskRepackFilter` and `hairNormalFilter` both open with `tex.setGamma(std::nullopt)` because they
edit DATA, and copying that line into a diffuse edit is the obvious-looking mistake: it makes the
written copy byte-identical in RGB to the source, which sounds like exactly what an alpha-only edit
wants, and the character renders visibly **washed out** -- paler skin, the red bikini pink.

The reason is that an edit is saved as a plain uncompressed `.dds` (4096x4096 comes out at 67 MB)
and does **not** carry the source's `BC7_UNORM_SRGB` flag, so the game samples it linearly. `save`'s
gamma is the compensation that keeps it looking like the file it replaced. So: **gamma off for a
mask or a normal map, gamma on for anything the shader reads as colour** -- and confirm it in game
rather than from the channel values, which read "correct" exactly when the render is wrong.

An identity round trip through `save(img)` with the gamma on turns `(27, 28, 30)` into `(2, 2, 2)`,
which looks alarming in isolation and is the intended compensation.

<br>

### THE GHOST BODY WAS THE PREVIOUS-POSE SKELETON, AND THE IDENTITY MOD IS WHAT NAMED IT (2026-10-03)

**`vs-cb4` is the pose a draw is skinned with; `vs-cb3` is the PREVIOUS frame's, which the shader
turns into motion vectors.** The WuWa merge list replaced each only inside
`if <reg> == boneDataFilter`, and the game does not set that marker on cb3 for every pass. Measured
in a frame dump of a remapped mod, **five draws -- one for EVERY main body slot** -- came out with
cb4 ours and cb3 still holding the TARGET's own skeleton. The shader then reprojects our pose from
hers, which is a large bogus motion, and TAA smears a second body across the whole character.

Reported as *"a double ghost body"* on three mods: thin dark strokes down the arms and across the
belly and thighs, and a darkened patch on one skirt. `WWMIFixerConfig::bindPrevPoseAlways` (default
on) binds the remapped previous pose outside the guard as well. Evidence: **20 draws skinned with
our pose and 0 reprojected from the target's**, against 5 mismatched before; in game the skirt hem's
doubled outline is gone and so are the arm and belly strokes.

**THE MAINTAINER'S OWN SANITY TEST IS WHAT CRACKED IT, AFTER A DAY OF PROBES DID NOT.** Three
sentences did more than every measurement before them:

> the ghost even appears when I remap the identity, so even a sanity test fails. I checked the
> identity mod of the original character and they don't have the ghost, so it is an issue with the
> remap.

The identity mod is the target skin's own model, so a defect that survives it is a defect of the
REMAP, and every hypothesis about a mod's content -- its mask, its shape keys, its garment
geometry, its vertex groups -- is dead on arrival. **Run the identity mod on the FIRST report of a
defect seen on several mods**, not after exhausting the mods; its whole purpose is to separate the
pipeline from the content, and it is listed in this file's own test-mod table for exactly that.

**The check is one pass over a dump and belongs in the acceptance set.** For every draw of the
character, read `vs-cb3` and `vs-cb4` out of the dumped FILE NAMES -- a resource the fix bound has
no hash in its name -- and require that a draw with cb4 ours does not have the target's cb3:

```
000014  vs-cb3 = OURS       vs-cb4 = OURS       <- right
000039  vs-cb3 = 4785ce09   vs-cb4 = OURS       <- the ghost: our pose, her previous pose
```

**And what the ghost was NOT, each closed by its own probe, in the order they cost time:** an
uncovered target slot (all seven tile the index buffer), the back-face twin (neither affected mod
has one), the vertex COLOUR stream, the cleaned texcoord copy, the zero shape-key stream (required
-- dropping it explodes the model), the vertex group rows (no unmapped groups; p99 edge jump 0.86
over 161005 edges, max 2.98, all at the shoulders), the shape keys (ChisaParfait1's sit entirely at
z 110..150, nothing below), and the material mask -- which DOES remove the thigh line when nulled
and is a separate, real finding: see the mask repack below. Two draws of the target's own slot 5
survive every `handling = skip` written six ways and are still open; they are behind the body
(`y -19.7 .. -3.9`) and not the reported strokes.

<br>

### A GHOST BODY ON EVERY MOD OF A PAIR, AND HOW TO ATTRIBUTE A DRAW (2026-10-02, OPEN)

Reported on all three ChisaParfait mods at once: *"a double ghost body"* -- thin dark strokes
tracing a body that is not the one being drawn, over the arms, the belly and the thighs, plus a
darkened patch on ChisaParfait2's skirt (`Images/ChisaParfait/3_7/ChisaGhost.png`, `ChisaGhost2.png`).
It survived a whole session in which the same mods were called clean, because **at the zoom a
full-body screenshot gives, the strokes read as ordinary cel-shading outlines.** Crop to one limb at
native resolution before judging a remap: the thigh crop is where it is unmistakable.

**What is established, each by a measurement rather than an argument:**

* **`handling = skip` works, and the whole character is drawn by the fix.** Commenting out the
  fix's own `drawindexed` lines leaves the character **completely invisible** -- only the weapon
  renders. Nothing of the target's own body survives the skip.
* **The fix's draw ranges are disjoint and cover the mod exactly once**: 0 -> 252300 over seven
  sections, no overlap, so there is no double draw of the mod's own geometry.
* **Two draws of the TARGET's own geometry survive anyway.** In a frame dump with the mod
  installed, 21 of the 23 character draws carry no ib hash and no blend hash -- those are the fix's,
  drawing buffers it bound. The other two (`000071`, `000075`) carry **the game's own ib
  (`aa4a0e72`) and blend (`51d3eb39`)**, at `first 278394, count 7602` -- which is exactly the
  window the fix's own `[TextureOverride<Target>Component5RemapHide]` names. That section does not
  suppress them, **and neither does an unconditional `handling = skip` written ahead of every guard
  in it**, so the section is not matching those draws at all. Open: why.

**THE TECHNIQUE IS WORTH MORE THAN THE FINDING -- attribute a draw by the hashes in its dumped FILE
NAMES, not by the log.** Frame analysis writes one file per bound resource per draw,
`<draw>-<slot>=<hash>-vs=...-ps=....txt`, and a resource the fix bound has **no hash in the name**
at all. So "whose draw is this" is one listing:

```
000014  ib=(no hash)  vb4=(no hash)   first 63894   count 108702     <- the fix's
000071  ib=aa4a0e72   vb4=(no hash)   first 278394  count 7602       <- the GAME's
```

**And `log.txt` cannot answer it.** In this configuration it names **no section at all** (`grep -c
"3DMigoto \["` is 0), so a `drawindexed` the fix injects is not logged and an injected draw's
absence from the log is not evidence. That retires an earlier reading in this file -- *"the log
settles it: the draws never fire"* -- for the second time, and the first correction (that those
numbers came off commented-out `;RemapFixHideOrig` lines) was only half of why it was wrong.

**AND THOSE TWO DRAWS ARE NOT THE GHOST -- IT IS ONE OF THE FIX'S OWN (2026-10-03).** Two separate
measurements say so, and both are cheap enough to make first next time:

* **Where the target's slot is on its body.** Its vertices, read straight out of the download
  folder's `Index.buf` + `Position.buf`, span `y -19.7 .. -3.9` -- entirely BEHIND the body -- from
  hip to head. The reported strokes are on the front of the thighs. The whole slot table takes one
  pass over those two files, and it also proves the seven windows tile the buffer exactly.
* **Bisecting the fix's own draws.** Commenting out the `drawindexed` of the two sections that draw
  the lower body takes the strokes away with them; dropping only the small one (540 indices) leaves
  them. So the ghost is drawn by the section carrying the mod's own lower body, **inside one draw of
  our own geometry** -- a crease or seam within one mesh, not a second body.

**Five more candidates closed, each by its own probe:** the vertex COLOUR stream (`vb3 = null`:
unchanged), the cleaned texcoord copy (this mod binds none, so the UV fold cannot be it), the two
unreachable draws above, the back-face twin, and the zero shape-key stream -- which is **required**:
dropping `vb6 = Resource<Target>ShapeKeyZero` explodes the model into stretched triangles, which is
the documented `vb6` bug arriving from the other side.

**What is left, and it is the strongest of the three:** the mod ships real shape-key data
(ChisaParfait2: **37598** shape-key vertices, a 451 KB vertex-offset buffer) and the fix replaces it
with zeros, so the body never morphs -- the Chisa13 mechanism ("a mod's body shape may be a shape
key, and its clothing sized for shapes the body never takes") in the REVERSE direction. The forward
prototype defaults to `--shapeKeys retarget`; the compiled fixer has only `zeroShapeKeyStream`, and
this direction has no prototype to A/B a retarget against. The other two are the vertex-group rows,
which for this pair are the finder's proposal and **unreviewed** (a crease along a group boundary
looks exactly like this, and would appear on every mod, which matches the report), and the
possibility that the mod's own geometry simply has a coincident garment there.

**THE TWO DRAWS ARE UNREACHABLE BY `handling = skip`, which is the open question.** Six ways of
writing it were tried, each confirmed by its own dump, and every one leaves them exactly as they
were -- while the other 21 draws stay correctly overridden throughout:

| what was tried on the hide section | result |
| --- | --- |
| as shipped (`hash` + window, skip inside both guards) | both draws survive |
| `handling = skip` written ahead of every guard | both survive |
| the duplicate copy of the section deleted from the generated `.ini` | both survive |
| the window filters removed, so it matches the hash alone | both survive, **and nothing else changes** |
| a second section keyed on the INDEX buffer's hash, windowed | both survive |
| `match_priority = 1` | both survive |

The fourth row is the informative one: a section matching `hash = <the target's vb0>` with an
unconditional skip and no window suppresses **nothing**, although the same hash with a window is
what every working section uses. So at those two draws the target's vertex buffer is not what
3dmigoto is matching on, and the fix has no handle on them at all. They write to the main
1708 x 964 render targets, so they are not a shadow or depth pass.

**AND THE FIX'S CLEANUP LIST IS ASYMMETRIC WITH ITS OVERRIDE LIST, which is a real defect whether
or not it is this one.** `CommandListOverrideSharedResources<Fix>` binds **six** buffers:

```ini
ib = ResourceIndexBuffer     vb0 = ResourcePositionBuffer   vb1 = ResourceVectorBuffer
vb2 = ResourceTexcoordBuffer vb3 = ResourceColorBuffer      vb4 = Resource<Target>RemapBlendBuffer
```

and `CommandListCleanupSharedResources<Fix>` restores exactly one of them -- `vb0 = ref
ResourceBypassVB0`. So from the first remapped section onward, the MOD's index buffer stays bound
for the rest of the frame, and any later draw of the character the fix does not match inherits it.
That is what draw `000028` is: the target's own slot-5 draw call, at `first 278394, count 7602`,
reading a buffer that ends at **252300** -- entirely out of range.

WWMI's own cleanup list is the same single line, and on the mod's OWN character that is harmless,
because there every draw of that character is matched by the mod's own sections. **A remap breaks
that assumption: the target has slots the source does not cover.** Restoring `ib` and `vb1`..`vb4`
the way `vb0` is restored is the shape of the fix; nulling them instead is NOT (tried: the ghost
stays and other draws lose bindings they needed).

**Four other readings that were wrong, each of which looked settled:**

1. **"An uncovered target slot."** Every one of the target's seven slots is accounted for -- six
   remapped and one hidden -- and the windows tile her index buffer exactly
   (`0 / 13566 / 50400 / 63894 / 172596 / 278394 / 285996`, summing to 287358). Derive that sum
   before suspecting a gap.
2. **"The back-face twin."** Neither mod showing the defect has one (`grep -c ResourceMirrorIndex`
   is 0 on both); only the identity mod does.
3. **"The second skeleton, so TAA smears the previous pose."** The fix binds BOTH
   (`vs-cb4 = ResourceRemappedSkeleton`, `vs-cb3 = ResourceExtraRemappedSkeleton`) in every
   `CommandListMergeSlot<N>`.
4. **"Paint everything the fix draws and see what stays unpainted."** It all comes back magenta,
   including the ghost strokes -- and that proves nothing, because **a `ps-t` binding persists until
   something rebinds it**, and the two unskipped draws happen AFTER the fix's twenty-one, so they
   inherit the fix's magenta. A paint test can only attribute a draw that precedes the painted
   bindings or rebinds its own.

<br>

### WuWa triage: what the in-game symptom says (2026-09-19)

Every in-game report on the compiled WuWa path so far, what it turned out to be, and where to look
first. Read the report's WORDS against the left column before opening any code (Overview habit 55):

| the report says | what it was | look first at |
| --- | --- | --- |
| a mod's toggle does nothing on the remap, and works on its own character | a texture bound into a different KIND of slot on purpose, carried by the texture's role | `carryByRegisterRole`; read the toggle's `ps-t` lines against `registerRoles` |
| the face does the wrong expression -- the mouth twitches open on a blink -- only on the remap | the two skins number their shape keys differently; the mod's keys stay in the source's order and the game drives them by slot | `Tools/Misc/Diagnostics/wwmiShapeKeyOrder.py <Source> <Target>`: if few keys pair at the same index, set `shapeKeyOrder` |
| a part's colour flips between the mod's and the skin's from FRAME to frame (eyes) | the pass is drawn with a second vertex shader the config's `passVertexShaders` does not list, so the gated list is `false` on those frames | a menu frame dump: the log's `if vs == ...: false` at that draw and its `VSSetShader ... hash=`; add the shader at the value the other direction gives it |
| bare skin on the body whiter / cooler than the face, lavender-grey in shadow; the original is warm all over | a material-CODE map (`ps-t2` on WuWa bodies) whose skin code differs between the two skins | tally the codes under flesh-coloured diffuse texels on BOTH skins' game textures; swap them with a `texEdit` (Lynae: 0 <-> 4) |
| a whole part (both legs) tapering to a spike at the model's origin, in the menu too | a component the MOD hides (draws nothing) still owns bones the rest of the body uses, and its window was never merged | the section must reduce to the hide section (`TextureOverride<Target>Component<N>RemapHide`, with `CommandListMergeWindow`); grep the fixed `.ini` for it |
| "a second shadow body", only while she MOVES (target past 256 bones) | the fix's skeleton remap run per merge list, so parts of one body drawn a frame apart | `wwmiRemapLatch.py`; run her in the overworld -- turning her in a menu moves no bones |
| "body all wavy", every part | the game's shape-key offset stream (`vb6`) read by vertex id, then several remapped sections on one draw window | `--shapeKeys`; one remapped section per Exorcist draw per file (the copies) |
| the bangs wrong, the rest right | component 0 is the BANGS, on hair passes that differ per skin | `slotPasses` -- a LIST of passes per slot |
| a chain (ribbons, tassel) curled or floating | a chain the target has no bones for, mapped per bone by the finder | `--anchor`; `wwmiBoneTally.py` |
| one part "floating like jello" while everything around it is fine | the part is skinned to a target bone that is PHYSICS -- the target's HAIR component, or a jiggle pair a centre chain got split across | `vgSymmetry.py --hair <N>`; NOT a distance check, which passes |
| a part wobbles AND leans to one side at rest | same thing: it is following a simulated bone's swing and its settled offset | the target component of every bone the part weights |
| the whole `.ini` is SKIPPED naming a key it says is missing | the key is there, in a SECOND block of a section declared more than once | `ConcatenatedSections`; grep the file for the key before believing the message |
| ONE SIDE of the body flat and pale where the other has its detail -- a nipple, a fishnet, a tonal step at the midline | the mod UV'd that half into the [1, 2) TILE and relies on the sampler wrapping; the target's pass does not | the texcoord fold -- and check both characters' own U range first |
| a toggle REMOVES clothing instead of changing what it should | the mod's body shape is a SHAPE KEY, the shape keys are not being applied, and the clothing variant sized for the un-taken shape is buried inside the skin | `--shapeKeys retarget`, then that the checksum it writes is a NUMBER |
| a retarget / remap writes `<Something>NotFound` | the reverse lookup ran versionless and resolved a SHARED value to the wrong character | pass the source's version; `getKey(value, None)` against `getKey(value, <srcVer>)` |
| the body a smeared DRAPE under an intact head, on a source past 256 bones | the mod's own `Resource*Override = ref ...Component<N>` lines survived into the remapped sections | strip them: `RegRemove` per slot section, `ref` form only |
| every body part drawn with ONE part's textures | the copies referenced the texture lists in another file | `appendedSectionsInCopies` / `copyHiddenSectionNames` (self-contained copies) |
| one part's textures wrong, the picture is a different texture | that component got no texture list -- a role with no file | the prototype's per-slot table: `ps-tN=GAME (mod has none)`; then whether the file is declared under TWO hashes |
| a HUE over the body AND the clothes, every picture right | the material MASK: the mod ships none for that component, so the TARGET's mask is sampled at the mod's UVs | `fallbackTextures` -- the source's own mask, downloaded |
| a translucent RED over the clothes AND the skin, the pictures showing through | the material mask the mod DOES ship, in the SOURCE's packing: the target's shader reads it as bare skin | repack it -- ask the diffuse which value means skin on each side |
| a translucent hue that SURVIVES a correct mask, over the parts one shader has an extra input for | a register the TARGET's pass reads and the source's does not: the skin's own map stays bound and its codes land at the mod's UVs | bind a flat neutral there; bisect which register rather than guessing |
| a HARD-EDGED shadow wedge across one cheek and jaw, the rest of the face (blush, lashes, eyes, colour) right | the FACE mask: the two skins' are different FORMATS and near complements, so the source's drives the target's face self-shadow the wrong way | do not bind it at all -- the two faces are the same mesh, so the target's own is already at the right UVs |
| eyes wrong on one mod only | the eye pass reads the iris at `ps-t2`, mask at `ps-t1`; or two hashes on one role | the plan's eye bindings; the duplicate-role WARNING |
| a RabbitFX cut-out (a tattoo's background, a see-through panel) drawn solid, though the fix carries `Resource\RabbitFX\FXMap` and `run = CommandList\RabbitFX\Run` | **a shader dump left in `WWMI/ShaderFixes`** (2026-09-22). A `<hash>-ps.txt` there is loaded as that shader's replacement, which skips RabbitFX's ShaderRegex -- so the shader never gets `filter_index = 1718.1`, and `Run` binds the FX map only `if ps == 1718.1`. The dumped text still contains the discard, so reading it proves nothing | move every dump out of `ShaderFixes` once it has been read, and before judging anything in game |
| a mod's dress / panel drawn through an ACCESSORY slot comes out tinted (Chisa6's sweater: maroon) | the target pass reads a MATERIAL CODE map, and the code the fix feeds it selects the skin's own panel material (ChisaParfait's side-panel pass `87825a9a`: code 0 overlays the diffuse with a pink shade colour) -- and RabbitFX's `SetTextures`, if the mod calls it, swaps a map into that site by the order the SOURCE samples in, not the target's | read the pass's code decode against its `cb4`; `chisaParfaitFix.py`'s `AccessoryCode` and `RabbitFXSetTexturesRegs` |
| **the ORIGINAL mod is broken too**, not only the remap | the fix edited the mod's OWN half of the `.ini` -- the remapped sections are on the target's hashes and cannot reach the source's draws | whatever the run says it commented out; `--shapeKeys leave` |
| ONE part wearing the source's own art in patches, everything else right | that part's texture went unplaced and fell back to a download, which is the GAME's atlas at the MOD's UVs | the run's `with no role` count, and whether the file's name lists more than one component |
| the model does not draw AT ALL, and the run said `skipped` for a resource | the `.ini` was written before that resource failed, so it binds a file that is not there -- and a buffer 3dmigoto cannot create means no vertex data | the run's own dangling-reference line at the end; then why the resource raised |
| one part's colour right and its surface flat -- no relief, no sheen | the plan mirrors a layout read off a draw that INHERITED its registers, or off a sibling pass that orders them differently | `wwmiPassLayout.py`: which draw sets the whole set, and what each bound texture IS by its pixels |
| a part reads matte where the source is satin | the flat mask invented for it carries the cloth code, G = 0, which is "not shiny at all" | the medians of the TARGET's own pixels of that kind (`G > 64`) |
| a part is the right colour and too BRIGHT or too PALE, and no register changes it | the source draws it on a different shader FAMILY, which is a colour grade | `ColourGrades` -- and measure the ambient floor before promising to reach the base |
| a whole garment turns a NEW wrong colour right after a texture fix | the fix bound a texture that is not the source character's -- read off a register her draw INHERITED, from an NPC's draw | `wwmiPassLayout.py --against <the other dump>`: a `!` marks exactly that |
| a warm or red cast on BARE SKIN only, the clothes right | the 512 x 25 subsurface lookup: the two skins' differ and the target's is the redder | the register the target's clothing pass reads it at -- `ps-t10` upper, `ps-t6` lower, `ps-t7` on the hair pass |
| a warm cast that survives a corrected ramp and sits on the hair ENDS only | a SECOND per-character ramp that pass reads (a 512 x 4 gradient), plus the subsurface one -- the tips are where the hair catches light, so a warm term shows there first | every register of that pass, not just the ones the plan names |
| irregular BLOTCHES on a part, following no shape the mod has, plus bands of wrong shadow | a UV-MAPPED register the plan leaves to the game: the TARGET's own texture sampled at the SOURCE's UVs | bind the mod's own there, repacked into the target's channel layout; blotches rather than a gradient is the tell |
| a texture EDIT looks ignored -- the file is written, referenced and still not what renders -- on some mods only | its role is DOWNLOADED on those mods, and the download declared the edit's own resource section name | grep the fixed `.ini` for a `[Resource...]` name declared twice |
| one part is a FLAT primary colour -- green, red -- rather than merely wrong | a texture EDIT ran on a file that is not the role it was assigned: an edit that keeps one channel turns a diffuse into that channel | the run's `also has the role` warning, then whether the losing file's NAME carries the hash |
| ONE mod of a character shades a part harshly or blotchily while its siblings are fine | that mod aliases RabbitFX's Lightmap and Normalmap onto one resource, so the MASK role resolved to a normal map and the shader reads slope as material codes | count the `MaskPst` command lists per mod -- the odd one out is the bug |
| a mod's TOGGLES do nothing on the remapped character, while the mod itself draws correctly | the mod keeps its `[Key...]` sections in a COMPANION `.ini` whose `TextureOverride`s match the SOURCE's hashes and which declares no mesh of its own. Those sections never fire on the target, so the `$object_detected` their `condition` reads stays 0 and every toggle is inert. The fix writes no remapped sections for such a file -- with `--all` it processes it and still writes none | grep the companion file for `RemapFix`; this is the GI merge template's "watcher file" case, which the WWMI template does not yet have |
| a remapped mod renders as a MIXTURE of two outfits, and re-fixing does not change it | two fixes are drawing at once: a prototype's generated copies (`<stem><Target>RemapFix<N>.ini`) left beside the compiled fix's (`<stem>RemapFix<N>.ini`). An undo only removes the names it would itself write, so the prototype's survive every later run -- and 3dmigoto loads EVERY `.ini` in a mod folder. The stale ones carry the shader hashes of whatever game version they were written for | `find <mods> -name "*RemapFix*.ini"` and compare dates; rename the strays `DISABLED...` |
| a RabbitFX effect (a glow, a hue, a cut-out, a censor) is GONE after a game update, with the mod and the fix both unchanged | RabbitFX chooses its shaders with a bytecode REGEX, not hashes, so an update that rewrites a shader family silently drops every effect riding on it -- and the families fail INDEPENDENTLY, so "RabbitFX still works" is not an answer about the part in front of you. Nothing in a remap can restore it | 3dmigoto's own log, which names each regex and what it matched: Game View's "ASK THE LOG WHICH SHADERS A THIRD-PARTY MOD IS PATCHING" |
| a REGULAR CHECKERBOARD of the surrounding colour punched through one painted region, on the remap and not on the same mod's own character | the texcoord fold sent that island's edge BLEED (U just below 0) to the far side of the atlas | count the mod's vertices with `-1 < U < 0` per component |
| a part wears the SOURCE CHARACTER's own art where the mod has its own print | that component names its texture in its OWN section (`ps-tN =`, or `Resource\RabbitFX\Diffuse`), and the fix took a vanilla fallback -- or the mod's hash overrides are dead on this game version | `--paint` for WHICH component, then read that component's section; `declaredBindings()` |
| the remap shows the MOD's art (pink hair, a white shirt) where the maintainer's base screenshot shows the source character's own | the base is the broken one: every one of the mod's texture hashes is from an older game version, so on the source the mod's geometry draws with the GAME's textures, while the remap binds by register and shows what the author painted | grep a frame dump of today's game for each `TextureOverrideTexture` hash; then the mod's own preview image |
| a garment PEARLY / iridescent -- pink-lavender highlights -- where the source's is matte | the SHEEN texture: the source's is packed grayscale sheen profiles, the target's slot is a holographic FOIL read as colour | translate it (`SheenTranslations`), never bind it raw -- see "THE SAME SHEEN SLOT HOLDS DIFFERENT KINDS OF DATA" |
| a garment shiny or skin-shaded while the source's is matte, and bare skin fine | the mask repack's skin/cloth split: a code in the source's MATTE band read as skin, or rewritten to a target code that means something else | the source shader's R bands (a hunting-mode dump); `SourceMaskSkinAbove` / `SourceMaskFleshBand` |
| an accessory (mask, pins, a charm) is simply ABSENT, and its draw IS re-emitted | its bones were matched one at a time and it is smeared through the body -- or it is not a placement problem at all (a floating-bone probe shows nothing ANYWHERE) | `--standIn` a far bone to test placement first; then `--anchor`; the game's per-slot `vs-cb4` is NOT what a WWMI remap skins with |
| ONE part wearing ANOTHER part's art, on one mod, right after a hash row was filed | the mod aliases one file under every hash it knows, and the new row aimed it at a role it does not serve. The row is right and the aliasing is not | the file's own `Components-<list>` name against the ROLE's component; the guard and its three conditions are below |
| the remap's WHOLE SKIN (and whatever shares its component) black or near-black, the clothes and face right, on one mod | a command list copied from the mod binds a texture of NO known role -- a detail / code map the target has no input for -- on a register the target reads as the DIFFUSE, after the fix's own list. `CarriedTexRegs` drops such a line now; a black that survives it is the next such register | read the remapped section in execution order; then "A CARRIED LINE OF NO KNOWN ROLE ON A REGISTER THE PLAN BINDS" |

Two things that were suspected and were NOT the cause, each ruled out by reading rather than by
argument: RabbitFX (its shader patch changes no pixel without a glow map bound through its own
resource; the fix carries a mod's RabbitFX lines across untouched and they work there), and the
green channel of the mask legend (Sanhua's masks are `G = 0`, the Exorcist's `G = 51`, and
Sanhua-legend masks draw correctly on the Exorcist in game).

**The instrument that found the last three is the prototype's per-slot table** -- printed on every
run, one line per source component: the target slot, the draw count, and every planned register with
what it resolved to. `GAME (mod has none)` on a component whose textures are plainly in the folder is
the tell for the file-declared-twice bug; `GAME (mod has none)` on a MASK register is the tell for the
hue. The compiled fixer prints nothing (the maintainer asked for the GI fixers' silence), so run the
prototype on a scratch copy when you need the table: `abWWMI.py` does, and its log keeps it.

### A MOD WITH EVERY HASH STALE, AND WHAT READING THE SOURCE'S SHADER SETTLED (2026-09-21)

A Chisa shirt mod (`WWMI/Chisa5`) was the first test mod whose texture hashes are ALL dead: 25
`TextureOverrideTexture` hashes, none in any dump of today's game. Four things came out of it.

**The in-game base screenshot was not the reference.** With dead hashes the mod's geometry draws
with the SOURCE's own game textures (black hair, a dark grey shirt), while the remap binds by
register and shows the author's art (pink hair, a white satin shirt -- the mod's own `4.png` preview
agreed). Report that before "fixing" the remap towards the base.

**Three more ways to place a texture no hash names** (`TextureIndex`, each only for files nothing
else placed): a **byte-identical copy** plays its twin's roles; files named like a frame analysis
(`<draw>-ps-t<N>=<hash>-vs=...-ps=....dds`) from ONE draw belong to ONE component, decided by any
member already placed, and each takes that component's role at ITS register
(`SourceRegisterRoles`) -- which is how the shirt atlas `662f126a`, whose name lists five components,
was found; and a **recolour** is placed by LUMINANCE correlation at 128 x 128 (>= 0.60 with one of
the source's diffuses, < 0.30 with every other): the pink bangs scored 0.74 against -0.04, while a
repaint that changes the art (the shirt over her upper atlas, 0.47 against 0.27) clears neither
threshold and is left alone. On the other Chisa mods none of the three moved a binding.

**Chisa's mask R is five BANDS, and the repack had it as two.** A hunting-mode dump of her
upper-body pixel shader (`42721e1d0c282918`; `mark_pixelshader` writes `ShaderFixes/<hash>-ps.txt` --
move it out afterwards, 3dmigoto loads it as a replacement) compares R against 0.05 / 0.3 / 0.5 / 0.9:
**only R >= 0.9 is skin**, and the 0.5-0.9 band joins skin only in switching the specular highlight
OFF (`r3.w = 1 - max(band, skin)` multiplies the highlight term) -- matte cloth. The shirt's author
painted 60% of the shirt R = 183 and ALSO the bare chest R = 183, so no threshold separates them;
the diffuse under the texel does. The rule now: R >= 230 is skin; the band is skin only where the
diffuse is flesh-coloured (`fleshColoured`: R >= 150, R - G >= 15, G >= B); every other texel
**keeps the source's own R**. Rewriting non-skin to the target's `R = 0` was the second half of the
bug: on her shader R = 0 is her pearlescent swimsuit code, and moving Chisa's own vanilla tights
(R = 203) from skin to R = 0 turned the legs shiny in the same round. Both skins agree on skin at
0.9 and her side-panel mask carries R = 216-232, so the R legend is read as shared. Chisa1 and the
identity mod's lower masks moved (53.9% -> 68.1%, 58.9% -> 70.5% non-skin) and are confirmed only
on Chisa5.

<br>

### THE SAME SHEEN SLOT HOLDS DIFFERENT KINDS OF DATA ON THE TWO SKINS (2026-09-21)

Chisa's `bb73967a` (her upper pass's `ps-t3`) is a matcap whose FOUR channels are four grayscale
sheen profiles: her shader samples it by view-space normal and blends R -> G -> B -> A by the normal
map's alpha x 3, ending in one scalar. It looks pink and purple only when viewed as RGB. The skin's
own `ps-t8` (`4bee4070`) is a **holographic foil** -- rainbow RGB, a matcap ring in alpha -- the pearl
of her outfit. Bound raw, Chisa's packed channels became the foil's COLOUR: a white shirt came out
pink-lavender pearly, and the Hanabi kimono carried a slight tint the maintainer had put down to the
original. `SheenTranslations` writes her first profile (the one a low normal alpha selects) into
all four channels -- a neutral foil -- for both the upper `ps-t8` and the lower `ps-t5`. **Confirmed
in game on the shirt mod and the kimono.**

Two process notes. A flat BLACK at the register was tried first and read as "still pearly", which
misdirected two rounds onto the mask and the normal map -- a flat value is not neutral for a foil,
and the maintainer's suspicion of `ps-t8` was right. And **look at a texture's channels before
binding one skin's map into the other's slot**: the side-by-side (`scratchpad/sheens.py`-style: RGB
plus each channel as grayscale) settled in one image what three rounds of reasoning had not.

**Open:** a remapped section still carries a mod's OWN `ps-tN = ...` lines after the texture lists
(the Hanabi upper body: `ps-t2 = ResourceBase`, `ps-t0 = ResourceNormal`, `ps-t1 = ResourceSub`), and
they override the lists on every pass -- the repacked mask and the neutral `ps-t2` never reach that
kimono. Dropping a binding the list sets is the fix; it waits on the maintainer because the kimono
looks right as it is.

<br>

### A REGISTER A DRAW INHERITED MAY BELONG TO A DIFFERENT CHARACTER (2026-09-20)

`wwmiPassLayout.py` was built because a carried-forward binding table reads as though every draw set
every register, and mirroring one of those onto the target mirrors another *component's* leftover
state. The round that added `--against` found the larger version of the same mistake: the leftover
does not have to come from this character at all.

A frame dump holds **everything on screen**. Chisa's upper-body draw sets `ps-t0..t4` and inherits
`ps-t5 = 4848ae14`, a 512 x 25 ramp — and the draw that set it is `start 0, count 47037,
ps 0136ff2c`, which appears **byte-identically in the other character's dump too**. It is an NPC
standing in both scenes. That ramp was transcribed into the fix as "Chisa's upper-body ps-t5", bound
over a grey one the target reads there, and **the kimono came back yellow** — a fresh, worse symptom
in place of the one being fixed.

The rule: **only a `sets` line is evidence about a character.** `--against <the other dump>` marks an
inherited register `!` instead of `~` when the draw that set it appears in both dumps, and prints how
many such draws there are (50, in this pair). Two corollaries worth having in hand:

- **A texture BOTH characters' own draws set is a shared global — leave it alone.** Chisa sets
  `742c5c7b` / `7a9915c5` / `30bf03f4` on her lower body and the skin sets the same three on her
  upper body, one register along. Three of the registers the plan was about to "fix" needed nothing.
- **The pair that IS per-character is found the same way**, by asking which draws set each candidate:
  Chisa's `06790f7e` (512 x 25, mean 143.1, 106.7, **141.2**) against the skin's `6a9ec87e`
  (155.5, 121.8, **121.6**). That is the subsurface lookup, the skin's is the redder of the two, and
  it is why her decollete carried a red cast. `whoBinds.py` in the session scratchpad is fifteen
  lines over two of this tool's reports; `--against` now does the marking inline.

### THE FIX'S OWN PASS FILTERS SWITCH RABBITFX OFF --- TAG THE VERTEX SHADER INSTEAD (2026-09-21)

Carrying a mod's RabbitFX lines into the remapped section (`Resource\RabbitFX\Diffuse = ref ...`,
`run = CommandList\RabbitFX\SetTextures`) is necessary and **not sufficient**. RabbitFX patches pixel
shaders through its `[ShaderRegexMain]`, marks each one `filter_index = 1718.1`, and its
`SetTextures` acts only `if ps == 1718.1`. The WWMI fix tags the target's passes with its own
`filter_index` (3381.7x) so its texture command lists can tell them apart. A shader holds ONE
`filter_index`, so every pass the fix tagged lost RabbitFX's. In a dump taken with the remap
installed, every remapped `SetTextures` read `if ps == 1718.1: false`, on all seven of the skin's
passes RabbitFX patches.

It is also not local to one mod: a `[ShaderOverride]` is keyed by shader hash globally, so the remap
silenced RabbitFX for **anything** drawn with those shaders.

RabbitFX patches pixel shaders only, so the prototype tags the **vertex** shader on those passes and
asks `vs == ...` (`PassVertexShaders`, read off the target's dump: RabbitFX's regex files name the
ps, the draw's file names pair it with its vs). Two passes sharing one vertex shader is fine exactly
when their binding lists agree or never meet in one section. Check that, and grep the other installed
mods for the vertex-shader hashes, before adding a pair.

**The compiled `makeWWMIFixer` writes "one `[ShaderOverride]` per distinct pass" on pixel-shader
hashes too, so it very likely has the same bug**, and Sanhua ships through it.

### A `NaN` IN A VERTEX ATTRIBUTE THE SOURCE'S SHADER NEVER READS CAN ERASE A PART ON THE TARGET (2026-09-21)

The kimono mod's fox mask, hairpins and bells were drawn, positioned and textured correctly on the
skin, and invisible. What found it was **a frame dump taken with the remap installed**. Every earlier
dump was of the unmodded characters, and none of them contains the merged skeleton or the remapped
draws. It showed:

- every accessory draw issued inside the upper-body section each frame (the log lowercases
  everything and writes an `.ini`-issued draw as `3DMigoto [section] DrawIndexed(count, start, 0)`,
  so a case-sensitive search for the offsets finds nothing);
- the draw's own `vs-cb4` (the merged skeleton) and `vb4` (our blend) as hashless buffers, which
  skinned the accessories onto her head at the right size;
- so the fault was per-pixel, and per-vertex attributes were the place left to look.

The 16-byte WWMI texcoord is UV0 plus six more halves. On the fox mask and bells, halves 2..3 are
**`NaN` on every vertex**, and on 41% of the pins'. The red ribbon drawn in the same section has none,
and it renders. Every other vertex carries ~(0, 0) there. The skin's upper-body shader reads that
second UV and Chisa's does not, so bytes that are harmless on the source poison the pixel on the
target. The prototype writes a remap-only `<Target>RemapTexcoord.buf` with every `NaN` set to 0, and
binds it at `vb2` right after the shared list, beside the zero `vb6`.

**The general check, for any WuWa pair:** a part that is drawn and placed right and still does not
show wants its vertex attributes compared against a part that renders in the SAME draw section.
`NaN`s are the first thing to count.

### A WWMI REMAP IS SKINNED WITH THE MERGED SKELETON --- MEASURE AGAINST THAT, NOT THE GAME'S PER-SLOT ONE (2026-09-21)

A costly wrong turn, written up so it is not taken again. A kimono mod's fox mask, pins and bells were
missing, and the vanilla skin's frame dump showed something true and striking: its `vs-cb4` is
rebuilt per DRAW SLOT, so bone 3 is her head on the face slot and something near the root on the
upper-body slot, and her head's matrix appears at no index of the upper-body slot. The accessories
are in the mod's upper-body component, on bone 3 -- so the conclusion was that they were being
skinned to the wrong bone, and a per-slot "stand-in" (bone 8, measured to land them 1.9 units from
the head) went in.

**None of that applies to the remap.** `CommandListOverrideSharedResources` binds our blend AND, when
no blend override is active -- always, on the skin, since only the mod's own sections set one --
replaces `vs-cb4` with `ResourceMergedSkeleton`. That is WWMI's merged skeleton, one index space for
every slot, built each frame by `CommandListMergeSkeleton`, and in it bone 3 IS her head. The per-slot
matrices were read off a skeleton the remapped draws are never handed.

In game the stand-in changed nothing about the accessories and made her **neck wobble "like jello,
disconnected from the head"**: merged bone 8 is not her neck, and 9595 head-attached vertices -- the
collar and choker among them -- rode it. A floating-bone probe (all of them on merged 87) confirmed
the accessories are not a placement problem at all: nothing appeared anywhere, and the choker did not
visibly change.

**The rule: measure a remap against the skeleton the REMAPPED draw is handed.** For a WWMI remap that
is the merged one, which no vanilla dump contains; it takes a dump with the remap installed.
`SlotBoneStandIns` stays in the prototype, empty, with this history beside it.

### WHAT A COMPONENT IS TEXTURED WITH IS WRITTEN IN ITS OWN SECTION --- READ IT, DON'T INFER IT (2026-09-21)

A kimono's sheer side panels came out wearing Chisa's own vanilla art where the mod prints sakura,
and two rounds went on the wrong component before `--paint` said the panels were component **5**,
not 4. The diagnosis on the way was a table of "sibling" roles -- a component with no file borrows
another's atlas -- and it was wrong for component 4, which the mod really does leave vanilla.

**The mod states each component's textures in that component's own section, and nowhere else is
reliable:**

| component | its section binds | so on the source it draws with |
| --- | --- | --- |
| 1 hair | `Resource\RabbitFX\Diffuse = ref ResourceTexture5` | the mod's hair atlas |
| 3 upper | `ps-t0 = ResourceNormal`, `ps-t1 = ResourceSub`, `ps-t2 = ResourceBase` | the body atlas set |
| 5 side panels | `Resource\RabbitFX\Diffuse = ref ResourceTexture15` | the body atlas -- the sakura |
| 0, 2, 4, 6 | nothing | the character's VANILLA textures |

**Its `[TextureOverrideTexture]` hashes are dead on the current game version.** Not one of them
appears in any of eight Chisa dumps, nor in a max-LOD dump taken for exactly this question (which
binds the same hashes the 512 px dumps do, so LOD is not what differs). They are left over from the
version the mod was exported on. Classifying textures by hash, and collecting their resource off the
`this` register, is the right mechanism for a mod whose hashes are current; for this one it finds
nothing, and a fix that relied on it would bind vanilla textures everywhere the mod did not name one
directly.

So the prototype's `declaredBindings()` reads each component section's own `ps-tN =` lines (mapped
through `SourceRegisterRoles`, the source's register layout off its own max-LOD draws) and its
`Resource\RabbitFX\Diffuse` (through `RabbitFXDiffuseRoles`), and those win over the hash and
shape placement. **RabbitFX's `Normalmap` is deliberately not taken**: RabbitFX binds its maps at
`ps-t60`..`t65` for its own patched shaders, so a RabbitFX normal is not in the game's normal
packing -- the hair's was one, and binding it at the game's `ps-t5` was the orange-hair bug. A file
that serves several roles is a shared atlas, and the colour grade (measured for one role's own art)
skips it.

In the compiled template this is a `ResRegCollect` over those registers of the slot sections, with the
collected resource graph inserted into the target's texture list by a `GraphInherit` -- the
maintainer's design; the prototype does the same thing on text.

Two tools that got here, both worth reaching for first next time: **`--paint`** to learn which
COMPONENT a surface belongs to before reasoning about it, and **plotting the component's UV0 over each
candidate texture** (the first half2 of a 16-byte WWMI texcoord; the other three are not UVs). And
look at the full-resolution crop before ruling a region out -- the sakura block was dismissed at
512 px as "navy floral fabric".

### NULL A REGISTER IN THE GENERATED `.ini` --- IT IS FASTER THAN EVERY PROBE IN THIS FILE (2026-09-20)

The fix writes one command list per source component, so every register it binds is one editable
line in the mod's own `.ini`:

```ini
[CommandListChisa<Component>TexturesChisaParfaitRemapFix]
    ps-t5 = null            ; <- edit this, reload, look
```

The maintainer found a three-round hair bug in a single test that way. **This beats `--probe` and
`--paint` on the registers the plan DOES bind**, which is precisely where those two are blind:
`--probe` flattens the *unbound* registers and `--paint` replaces diffuses, so a wrong texture on a
bound register is invisible to both, and four rounds went past it. It needs no rebuild, no re-run,
and no scratch copy --- and a `null` is honest about what it proves, because a register that changes
nothing when nulled is not the one painting the surface.

Reach for it FIRST when a surface is the wrong colour and the roles all look right. The bisect tools
are for narrowing many registers at once; nulling is for answering "is it this one".

### THE SAME MAP CAN BE PACKED DIFFERENTLY BY THE TWO SKINS, NOT JUST THE MATERIAL MASK (2026-09-20)

The register that test found was the hair's `ps-t5`, and the role assignment was **correct** --- the
mod's file carries Chisa's own channel structure for it. What differs is the packing, and the means
say so outright:

| | R | G | B | A |
| --- | --- | --- | --- | --- |
| the target's own `d547f3c6` | 0.0 | 86.6 | **9.3** | **255** |
| Chisa's own `e921181d` | 8.6 | 52.7 | **41.1** | **0** |
| the mod's file, bound there | 2.8 | 117.1 | **114.0** | **0** |

B and A are structurally different between the two skins --- the same shape of difference as the
material mask, on a map nobody had thought to check. So the mod's texture hands the target's shader
a large B where it wants ~0 and A 0 where it wants 255, and the surface takes a warm cast.

**So "the role is right" does not finish the question; ask whether the two skins PACK that role the
same way.** Compare the three means (the target's own, the source's own, the mod's) for every planned
register --- `wwmiPassLayout.py` prints the first two. Where they disagree structurally, either
repack (as the material mask does) or leave the register to the game.

Leaving it unbound means the target's own map is sampled at the mod's UVs, which is the wrong-UVs
error this guide warns about elsewhere; on this map it is plainly the lesser of the two, and the
in-game test is what says so.

### A MASK LEGEND MEASURED BY "HOW FLESH-LIKE" CAN COME OUT EXACTLY BACKWARDS (2026-09-20)

Chisa -> ChisaParfait carried, for days, the finding that the two skins pack their material mask
**inversely**: Chisa marking bare skin with `R = 255` and the Parfait skin with `R = 0`. It was
written up here, encoded as `TargetMaskSkinR = 0`, and it is **wrong**. Both mark bare skin with
`R = 255`.

The measurement that produced it asked, of each side, what share of the pixels under `R >= 128`
were "flesh-like" (warm, `R >= G >= B`, bright enough) and got 88% against 52% --- a clear-looking
result. It is defeated by the thing no percentage can see: **her atlas is pale cream from edge to
edge**, so the test fires on her clothes exactly as readily as on her skin, and the two figures were
noise wearing the shape of a measurement.

**One glance at the two R channels settles it**, which is this guide's "crop the island and LOOK at
it" with nothing cropped: Chisa's is black with a single white patch, and that patch is precisely
where her diffuse shows flesh; the skin's is white almost everywhere, and her diffuse there is a bare
torso, with the only black being two small garment pieces. Render the mask's channels beside the
diffuse at 384px and the legend reads itself in seconds.

The cost of having it backwards is the symptom this file's own triage table already lists from the
other direction: **the garment shaded as bare skin**, i.e. a translucent red over the clothes. It
outlived four fixes aimed at the registers because it was not in a register at all.

Two corollaries worth carrying to the next pair:

- **A repack that rewrites ONE channel leaves the rest in the source's packing.** Every code in the
  Parfait skin's masks carries `B ~126, A 0`; every code in Chisa's carries `B 0, A 255`. Rewriting R
  alone handed the target's shader an alpha of 255 on exactly the skin region. Write the target's
  whole code per class.
- **Except G, which is the MOD's property and is kept.** Green is how shiny a surface is, so
  flattening it tells every ribbon and pleat it is the mattest cloth on the model --- a bug this same
  config had one round earlier, in the other direction.

### A FLAT MASK IS NOT A NEUTRAL MASK (2026-09-20)

Chisa's hair mask `a842d51f` is a flat `(255, 0, 126, 0)` --- one distinct value per channel across
the whole 1024 x 1024. That reads as "carries no information, so binding it is harmless", and it is
the opposite: `R = 255` is what both skins mean by bare skin, so binding it told the target's hair
shader that **every pixel of the head is skin**, which shades the crown --- where light scatters most
--- with subsurface red.

The usual rule for a role the mod ships no file for is to bind the SOURCE's own texture, because the
mod's UVs are the source's. **A flat texture has no UV dependence, so that argument does not apply to
it**, and the reason to prefer the source's is gone. Leave the register unbound and let the target's
own mask stand; hers varies over 129 distinct values of R where Chisa's carries a single one.

Worth knowing for the triage: this stain had been there the whole time, underneath the orange the
hair ramp was adding. It only became reportable once the orange was fixed --- habit 35, a symptom
that appears after a successful fix is usually the second defect becoming visible, not the fix
misfiring.

### THE FACE MASK IS THE ONE REGISTER THAT MUST NOT BE BOUND AT ALL (2026-10-02)

A `ChisaParfait -> Chisa` remap drew a **hard-edged shadow wedge** across one cheek and jaw that
ChisaParfait's own model does not have -- everything else about the face (the diffuse, the blush,
the lashes, the eyes) correct. It was found by putting the mod on Chisa and the SKIN on her own
character one outfit card apart, on the same screen at the same camera, and looking at the two
faces side by side; it is invisible in any single screenshot, because the face carries a soft hat
shadow in that scene either way and only the BOUNDARY differs.

**The cause is the face mask, and the two characters' are not the same kind of map:**

| | Chisa `6ae8dd10` | ChisaParfait `226d9bc4` |
| --- | --- | --- |
| format | **BC1**, 1024x1024 | **BC3**, 512x512 |
| R over the face | **255** (dark only on the lash band) | **0** (white only at the edge) |
| B over the face | 0 | ~126 |

A different DXGI format is this guide's own tell that the shader underneath is not the same one,
and rendered channel by channel the two are near complements -- so the skin's mask drives Chisa's
face self-shadow term the wrong way. The wedge is the SDF-style face shadow, not a cast one.

**The fix is to bind nothing there**, which is the one case where leaving a UV-mapped register to
the game is safe: the two faces are the **same mesh** -- both draws are 13494 indices, and the
skin's face DIFFUSE lands correctly on Chisa in game -- so the target's own mask is sampled at the
UVs it was authored for. `plan[2]` is `{{"ps-t1", "faceDiffuse"}}` and `faceMask` is in no list at
all; the role then stops being resolved, so its `fallbackTextures` download stops being fetched
too (6 downloads -> 5).

**It fired on every mod, not on one that ships a face mask.** The test mod ships none, so the
fallback downloaded the SKIN's own and bound that -- which is why "does this mod ship a face mask"
is not the axis to sort by here.

**And the probe that decides it is a DELETION, not a `null`.** Appending `ps-t0 = null` to the
slot's texture list clears the wedge too, and it is a different experiment: a null UNBINDS the
slot, so the shader samples zero, where removing the role from the plan leaves the GAME's own
texture bound. Only the second is what the code change does, so only the second proves it. Both
were run; the deletion is the one the change rests on.

**Confirmed on the IDENTITY mod, which is the check this change deserved.** ChisaParfait's own
model written as a mod and remapped onto Chisa renders as her, head to hem -- hat, hairband, braid,
choker, bikini, belt, skirt, sash and the arm lacing all in place, back view included -- and its
face carries the same soft hat shadow as her own model with no wedge
(`Images/ChisaParfait/3_7/IdentityVsOwnModel.jpg`, `IdentityFaceThreeStates.png`). Reach for the
identity mod on any change to a slot's bindings: it fixes every structural axis to "the game's own
answer", so anything that differs is the remap.

**AND THE SAME BUG IS ONE SLOT OVER, ON THE BODY (2026-10-02).** Chasing the second thing the
identity mod showed -- a thin crenellated outline traced across the bare THIGH, which her own model
does not have -- ended at `lowerMask`: ChisaParfait's lower-body mask, bound raw on Chisa's
lower-body shader, exactly as the face mask was. Appending `ps-t1 = null` to the component 4
texture list and reloading removes the outline completely, on ChisaParfait1 AND on the identity mod
(`Images/ChisaParfait/3_7/ThighOutlineIsTheMask.png`). The shape is the cut edge of the body mesh
where it is hidden under clothing on her own model -- a mask-driven outline term is lighting it up.

**The face's answer does NOT transfer here.** Not binding it is safe on the face because the two
faces are the same mesh; the two BODIES are not (component 4 is IoU 0.35 between them), so leaving
the register to the game would sample Chisa's own mask at ChisaParfait's UVs -- the wrong-UVs bug.
The fix this wants is a REPACK, and **this direction has no mask repack at all**: `texEdits` is
empty (its `hairNormalFilter` repack went on 2026-11-10: it changed nothing in game), so `upperMask`, `lowerMask`, `panelMask` and `propMask` all reach Chisa's
shaders in ChisaParfait's packing. The forward direction's `MaskTranslations` is the model; its
inverse has to be measured (render both skins' masks' channels beside their diffuses, and ask the
diffuse which value means skin) and then checked in game, so it is its own piece of work.

**AND THE REPACK WAS BUILT, MEASURED AND THROWN AWAY -- THERE IS NOTHING TO REPACK ON THIS PAIR
(2026-10-02).** Written, compiled, run and checked in game, channel by channel, and the answer is
that the config's original comment was right for a better reason than it gave:

| channel | Chisa (target) | ChisaParfait (source) | verdict |
| --- | --- | --- | --- |
| R | 255 skin / 0 cloth | 255 skin / 0 cloth | the same LEGEND -- nothing to translate |
| G | 26 on skin, 102 on cloth, constant | a real gloss map, median 0, p90 97 | CONTENT on the source; flattening it to the target's constants is what the forward direction found rendering as metallic skin, pointing the other way |
| B | 0 over 100.0% of texels | 126 | packing, and rewriting it is **inert** in game |
| A | 255 over 100.0% of texels | 0 | **rewriting it is HARMFUL**: the choker cords, the straps, the belt and the shoulder flower all turn BLACK |

So the only channel that is packing on both sides AND safe to rewrite is B, and B changes nothing
visible. The edit was reverted rather than shipped: it rewrites four textures on every mod to buy
nothing, and it carries a channel that makes the model worse.

**The A result is the one worth keeping.** Chisa's own masks are A = 255 everywhere and her own
model has no black straps, so "both are constants, therefore both are packing" is not a safe
inference -- her shader reads A in a way her own art never exercises on a thin accessory. Per
channel, one reload each, is what separated it: B alone reproduces the shipped look exactly, both
together blackens the straps (`Images/ChisaParfait/3_7/MaskChannelProbe.png`).

**And the diffuse gate the forward filter uses does not invert either.** Tried as a cure for the
thigh outline -- promote a non-skin texel to skin where the diffuse under it is flesh-coloured --
it marks **99.1%** of her upper mask as skin, because her art is pale cream and pink, and in game it
blackens the same straps. The forward filter restricts that gate to a middle BAND for exactly this
reason, and her masks are near binary, so there is no band to restrict it to.

**THE DARK PATCHES ARE STILL OPEN, AND NOT FOR WANT OF ELIMINATING THINGS (2026-10-02).** Small
dark grey-olive quadrilaterals in the scalloped gaps of the skirt's hem, on the identity mod, where
ChisaParfait's own model's hem is clean. One probe per candidate, one reload each, every one of them
NEGATIVE:

| probed | result |
| --- | --- |
| `ps-t0` (normal map) nulled on components 4 and 5 | patches stay |
| `ps-t1` (mask) nulled on both | patches stay (this is what cleared the thigh OUTLINE) |
| `ps-t2` (diffuse) flat per component | patches stay -- and this corrects an earlier reading of a flat `--paint` of t0/1/2 as having removed them |
| `ps-t6` nulled -- Chisa's own `d02cdbaa`, a 1024x1024 near-black code map her lower pass reads and the plan leaves to the game | patches stay |
| a full MIP CHAIN on the diffuse | **worse** -- more and larger patches |
| the texcoord fold | not involved: `cleanTexcoords` writes no copy for this mod, `vb2` binds its own `TexCoord.buf` |
| texture resolution | not involved: its lower-body diffuse, mask and normal are all 2048 |

So they are not any register the plan binds, and not the one unplanned UV-mapped register Chisa's
lower pass reads.

**THEY ARE BACK FACES, CONFIRMED BY A PROTOTYPE (2026-10-02).** The Neuvillette finding arriving on
WuWa -- single-layer cloth whose inside the target's shader lights differently -- and the GI side's
answer, `Component::mirroredObjs`, has no WuWa equivalent yet.

Two measurements and one in-game test settle it:

* **The mesh is a single sheet.** `Tools/Misc/Diagnostics/wwmiDoubleSided.py` counts triangles that
  share three positions with opposite winding: **0 of 69411 vertices' worth, in all 8 components**.
  So the skirt's inside is the back of its only sheet, visible in the gaps between the hem's
  scallops -- which is exactly where the patches are.
* **A reversed-winding twin with flipped normals removes them.**
  `Tools/Misc/Diagnostics/wwmiMirrorProbe.py` writes the component's index window wound the other
  way and a copy of `Vector.buf` with every normal negated, binds them as a second draw inside the
  remapped section, and changes nothing else. The scallop gaps come out clean and the rest of the
  skirt is untouched (`Images/ChisaParfait/3_7/BackFaceTwinFixesThePatches.png`). No rebuild: it is
  an `.ini` edit, so it is a prototype of the fix rather than a guess about it.

**`cull` cannot be used to test this, and the way that was established is worth copying.** A
`[CustomShader]` with `cull = front` left the skirt complete, which reads as "the geometry is
double-sided" -- and is not what happened. Adding `blend = ADD ZERO ZERO` to the same block turned
the WHOLE skirt black, so the block's render state does reach the draw and `cull` alone is being
ignored. **When a render-state probe reports no effect, put a second piece of state in the same
block that you know is visible**; otherwise "no effect" and "not applied" are the same picture.

**(The twin was taken out on 2026-10-03 -- see below -- and its machinery, `mirroredComponents` / `vectorReg`, deleted on
2026-11-09. A pair that needs one builds it as a step of its list from `IbFile::windingReversed` and `BufFile`.)**

**AND IT IS COMPILED (2026-10-02).** `WWMIFixerConfig::mirroredComponents` names the source
components drawn a second time; ChisaParfait sets `{5}`, her frilled panel. The fixer resolves the
mod's `[ResourceVectorBuffer]` beside the `[ResourceIndexBuffer]` it already kept in `indexFile_`,
writes `<Target>RemapMirrorIndex<N>.buf` (the component's window with two corners of every triangle
swapped) and one `<Target>RemapMirrorVector.buf` (the mod's own normals negated, SNORM, clamped at
-127 because -128 has no positive counterpart), declares both, and appends `ib` / `vectorReg` /
`drawindexed` AFTER the component's own draw. Default empty, so no other character's output moves.

A/B against the prototype: both generated buffers are **byte-identical** to the probe's arithmetic,
the emitted lines are the same three in the same place, and in game the compiled twin and the
prototype's are the same picture
(`Images/ChisaParfait/3_7/BackFaceTwinCompiled.png`, before / prototype / compiled).

Four things the port had to get right, none of them obvious from the prototype:

* **The twin goes after EVERY draw, in that draw's own part, and once per path is not enough.**
  The first cut placed it with a `RegSurroundedAdd` anchored on `drawindexed`, which adds once per
  path, and guarded it to components with a single draw range. ChisaParfait2's skirt is **five**
  draws, each inside its own `if $VariableXXXX == 1` -- so the mod that most obviously shows the
  defect got no twin, and a twin at the end of the section would have been drawn whatever the
  toggles say. `MirrorTwin`, a file-local `BaseRegEdit`, walks the part's draws through
  `getValsWithInds` and splices after each one; it inserts BACKWARDS, so an insertion does not move
  the index of a draw not yet reached. Each twin draw is `count, first - base, 0`, where `base` is
  the first index of the span the component's draws cover -- measured, ChisaParfait2's five tile
  that span exactly: 0, 7188, 20388, 22152, 28080 over 28176 indices.
* **And it restores `ib` and the vector register after itself.** The next toggle's draw would
  otherwise read the mirrored buffers. The names to restore to are the mod's own
  (`ResourceIndexBuffer`, `ResourceVectorBuffer`) -- what `CommandListOverrideSharedResources` binds,
  and what the graph remap does not rename.
* **The set is computed, not stored.** It is read while the edits are built, while the files are
  written and while the `.ini` is rendered -- three entry points -- and a member filled in one of
  them is a member read empty in another.
* **The twin's `vb1` needs no restoring.** Every remapped section runs
  `CommandListOverrideSharedResources`, which binds `vb0`..`vb4` including `vb1`, so the next
  component's draw gets the mod's own normals back without the fix saying anything.

**EVERY SKIRTED MOD OF HERS NEEDS IT, AND TWO OF THEM ARE TOGGLED (2026-10-02).** The identity, the
swimsuit (ChisaParfait2) and the kimono (ChisaParfait3) all draw component 5 and all showed the dark
gaps; ChisaParfait1 is a bikini whose own section says `Draw skipped: No matching custom components
found`, so it has no skirt and correctly gets no twin. Checked in game after: the gaps are clean on
the identity and on ChisaParfait2, and the rest of each skirt is untouched.

**AND THE RED BODY ON ChisaParfait3 IS NOT WHAT THIS FILE PREVIOUSLY SAID (2026-10-02).** It was
written up as "the fault is the mod's own bytes" after a bisect to `ps-t2`. Its three body diffuses
are **pale**: `3_3.dds` means (252, 213, 207), `4_3.dds` (212, 162, 167), `5_3.dds` (194, 148, 154).
Nothing about the art is red, so the red comes from the pipeline. Nor is it the MASK, which was the
next suspect because that mod ships none and takes ChisaParfait's own as a download: nulling `ps-t1`
on components 3, 4 and 5 changes the picture not at all. What it looks like, at a zoom where the parts
separate, is channel-isolated -- the top and sleeves flat RED, the skirt flat YELLOW, while the hat,
the bikini, the belt, the sash and the garter are correct.

**Six things it is NOT, each by a probe rather than an argument:**

* **the mod's art** -- its three body diffuses are pale, (252, 213, 207), (212, 162, 167) and
  (194, 148, 154);
* **the mask** -- nulling `ps-t1` on components 3, 4 and 5 changes the picture not at all, which on
  another mod visibly moves the thigh outline, so the probe works;
* **the fix's texture lists not running** -- a flat MAGENTA on their `ps-t2` turns the bikini, the
  belt, the sash, the garter and the hat trim magenta, so the lists run and the mod does draw
  through the fix, while the red top and the yellow skirt are untouched;
* **the extra-pass lists** -- the same magenta on the `...TexturesPass0` lists likewise;
* **Chisa's own geometry showing through** -- with every Chisa mod parked, her own outfit is a dark
  school uniform with a red neckerchief, nothing like a red top and a yellow skirt;
* **a pass the config does not name** -- a frame dump taken WITH the mod installed
  (`FrameAnalysis-ChisaParfait3Remap-2026-10-02-204847`, 194 draws) says every pass that draws the
  UPPER or LOWER body is already named: `c9cdf1b99fb01750`, `3bbc20374cc3d229`,
  `f8c96a270bf847dd` and `50f2ed8061f3d351` (that last one in `passVertexShaders`, with a comment
  saying it sets nothing and inherits). The passes the config names nowhere draw the front hair,
  the face and the panel/prop -- not the top and not the skirt.

**And `ps-t0` is not it either, though it is not nothing.** The same flat magenta there turns the
HAT white, the bikini cream and the belt pale -- so that register really is feeding those surfaces'
colour, which on Chisa's upper pass is supposed to be the NORMAL map -- while the red top and the
yellow skirt do not move. Every register the plan binds on that pass has now been probed.

**The two UNBOUND registers are not it either.** Flat magenta on `ps-t3` and `ps-t4` together --
every register Chisa's upper pass sets that the plan leaves to the game -- turns the hat white and
the bikini cream, exactly as `ps-t0` does, and the red top and yellow skirt do not move. Every
register of that pass has now been probed, bound and unbound alike.

**And the thing that DOES move them says where to look next.** `wwmiPaintComponents.py`, which
inserts a flat colour immediately before each `drawindexed` INSIDE the remapped section rather than
into the texture command list, turns the top yellow -- its component's colour -- and the skirt pale
(`Images/ChisaParfait/3_7/RedBodyTakesThePaint.png`). So the top's colour does come from
`ps-t0`/`ps-t1`/`ps-t2` after all, and the fix's own list is not what is supplying them by the time
those draws run.

**AND IT WAS THE MOD'S OWN `ps-t` LINES, CARRIED INTO THE REMAPPED SECTION AND LANDING AFTER THE
FIX'S TEXTURE LIST (2026-10-02). FIXED.** A mod may bind its textures **per draw** rather than once
per section, to give different parts different art. The fixer copies the section's content and then
adds `run = CommandList<Char>Component<N>Textures` through `RegSurroundedAdd`, which anchors BEFORE
the draw -- so the mod's own `ps-t0..ps-t3` groups sit after the list and override every binding the
fix made, in the SOURCE's register layout. ChisaParfait3 carries three such groups; its slot 5 set
is `(t0, t1, t2, t3) = (5_0, 5_1_1, 5_2, 5_3)` where the scan has `5_2` as the panel NORMAL and
`5_3` as its DIFFUSE, so the target read a normal map where it reads the diffuse. Flat red top, flat
yellow skirt.

**The same file was its own control the whole time.** Its lower-body section (`Component7`) carries
no such lines, so the fix's list stands there -- and the belt, sash, garter and hat that section
draws were correct in game through every round, beside an upper body that was not.

`WWMIFixer`'s `CarriedTexRegs` re-keys each such line by ROLE -- the role of the RESOURCE, which the
texture scan has already decided -- to the register the target reads for it, applying the fix's
edited copy where one was written, and inserting it at the position the old line held. Slot 5's
group comes out binding exactly what the fix's own list binds. A role belonging to another component
falls back to its KIND (`lowerDiffuse` -> `Diffuse` -> this row's `panelDiffuse` register), which is
legitimate only because the role NAMES are the config's own, and only where the kind is unambiguous
in the row -- `irisDiffuse` at `ps-t1` and `eyeDiffuse` at `ps-t4` share one.

**A LINE WHOSE ROLE IS UNKNOWN IS LEFT WHERE IT IS, AND THE FIRST CUT DROPPING IT WAS A REGRESSION
ON THREE OTHER MODS.** The reasoning for dropping sounded airtight -- the fix's list has already
bound every role the target's draw reads, so a leftover can only be a texture of unknown meaning at
a register the target reads for something else. It took `ps-t17 = ResourceClothFX` out of
Sanhua2's frost mod and `ps-t17 = ResourceUpper_FX` out of Sanhua5, which are **not registers any
plan row names**: the target's shader reads them independently of this fix, and no list was ever
going to put them back. Keeping them costs nothing, because the re-key is in PLACE and a mod writes
its group in its own layout order -- on slot 5 the unknown `5_0` sits at `ps-t0` BEFORE the re-keyed
`5_2` arrives there, so the right one still wins, and the generated `.ini` shows both lines.

**And the measurement that licensed the drop was itself wrong, which is the lesson worth keeping.**
The corpus count said "13 carried lines in that one mod and ZERO in the other 40 fixed `.ini`
files". It was an `awk '/^\[TextureOverride.*ChisaRemapFix\]/,/^\[[^T]/'` range piped to `grep -c`
-- a range that ENDS at the first section whose name does not start with `T`, and a pattern that
only matches the Chisa direction, so it never looked at a `SanhuaExorcistRemapFix` section at all.
It did not report an error; it reported a zero (**habit 34** again, in the shape the guide warns
about: a check that cannot say "nothing was checked"). What found the three regressions was the
blunt instrument instead -- snapshot every `*RemapFix*.ini` in the corpus, re-fix all 24 mod folders,
`filecmp` the lot. **49 of 52 identical now**, the three that move being archived `_before<X>Fix`
copies whose `.ini` were last written by a much older build (proved by re-fixing each twice: stable).

**TWO WRONG TURNS ON THE WAY, BOTH WORTH MORE THAN THE FINDING.**

*Grepping the dump's `log.txt` for the draws that "never fire"* returned 0 for all fifteen of
component 3's `StartIndexLocation`s -- 91344, 96474, 103332 and the rest -- and that was written up
here as settling it. Those numbers came out of the FIXED `.ini`, off the lines reading
`;RemapFixHideOrig -->        drawindexed = 5130, 91344, 0`. They are the originals the fix **hid**,
and a commented-out draw can never appear in a log. The fix's real draws are at the mod's own
offsets (364689, 340005, 332817, ...) and fire exactly as they should. **A number you grepped out of
generated output may be from a line that output exists to disable** -- read the whole line, not the
match.

*Forcing the toggles* (rewriting every `if $key...` inside the fix's sections to `if 1`) did add
geometry, which read as "so the toggles WERE the problem". It was a second mod variant being drawn,
in the same wrong colours. The experiment that actually decided it was the magenta probe: a flat
magenta on the fix's texture lists turned the hat, bikini trim, belt, sash and garter magenta and
left the red top and yellow skirt untouched -- **the lists run, and something later in the same
section beats them**. That narrowed it to one screenful of the generated `.ini`, which named the
cause outright. The dump (`FrameAnalysis-ChisaParfait3Remap-2026-10-02-204847`) is kept.

**WHICH components it belongs on is a geometry question, and `Tools/Misc/Diagnostics/
wwmiOpenSheets.py` answers it without the game.** A twin only matters where the INSIDE can be seen,
and a closed solid never shows one: every edge of it is shared by two triangles. Keyed by POSITION
rather than by vertex index -- a UV or normal seam splits a vertex and would read as a border that
is not one -- ChisaParfait's eight components come out:

| component | triangles | border edges | |
| --- | --- | --- | --- |
| 0 front hair | 4534 | 0.5% | closed |
| 1 hair | 21408 | 1.9% | closed |
| 2 face | 4498 | 5.6% | open at the neck, inside never visible |
| 3 upper body | 29145 | 0.3% | closed |
| 4 lower body | 23881 | 0.7% | closed |
| **5 frilled panel** | 9392 | **8.0%** | **the skirt -- the one that showed it** |
| 6 eyes | 454 | 14.4% | open, and inside the head |
| 7 right-hip prop | 180 | 28.0% | the hanging SASH -- the only other real candidate |

So the screen leaves exactly one component to look at by eye, and the sash is clean: its curled
tail shows its inside and renders the same pink as on ChisaParfait's own model. `mirroredComponents`
stays `{5}`.

**And the diff that was supposed to settle the sash measured the weather.** A whole-figure pixel
diff between the twin on and off reported **30.27%** of pixels changed -- for a 180-triangle prop --
because the Overview screen re-frames the model between captures and the background clouds move.
Painted (`Tools/Misc/Diagnostics/whereDiff.py`), the changed pixels are every edge in the picture,
the sky included. On that screen, compare CROPS of the part by eye; a diff needs a camera that does
not drift.

**Two things the chase established that are worth having anyway.** Chisa's lower-body pass sets
**TEN** registers (`ps-t0..t9`) where the plan binds three, so enumerating a pass and accounting for
every register is still the right first move -- three of the seven unbound ones (`742c5c7b`,
`7a9915c5`, `30bf03f4`) are the shared globals both characters set and are correctly left alone. And
**no WWMI mod in this corpus has mip chains at all**: 28 of 28 textures in the identity mod, 28 of 28
in ChisaParfait1 and 27 of 27 in the download folder declare `mipMapCount 1`, where the game's own
streamed textures carry a full chain. Any comparison of a mod against the character's own model is
confounded by that, and generating a chain naively makes things worse rather than better, because an
atlas without padding bleeds between islands as it is minified.

**The original note on them:** dark, roughly rectangular patches
on the inner surface of the SKIRT, with a stepped edge where it meets the thigh -- her own model's
hem is smooth there. Not from this change (the skirt is components 4 / 5 and the face slot's plan is
the only thing that moved), not the U fold (restricted to `U >= 1` since 2026-09-27), and not low
texture resolution (its lower-body diffuse, mask and normal are all 2048). Open, and only reachable
on a mod that HAS a skirt -- which of this pair's four is the identity alone.

**One measurement attempt is worth recording as a failure.** "Share of face pixels on a strong
luminance edge" over the face window gave **10.12% / 10.14% / 9.99%** across the three states --
no discrimination, because the window is mostly hair, lashes and eyes, which carry every strong
edge there is whatever the shadow does. Painting the counted pixels showed them lying along hair
strands and never along the shadow boundary. The three-state picture
(`Images/ChisaParfait/3_7/FaceShadowThreeStates.png`, own model / bound / not bound, same crop) is
what settles it, and a statistic that cannot fail is habit 34 in its other form.

### ...AND EXTENDING THAT RULE TO THE DOWNLOAD WAS WRONG (2026-09-26, RETRACTED SAME DAY)

(2026-10-28: `flatFallsBackToSource` is now the source's `WWMITextureFacts::regionRoles`, together with the
`flatLeftToGame` roles, and the refusals run in the PARSER's role reader (`IniParseData::roleFilesOf` since 2026-11-04); the fixer keeps only
`flatLeftToGame`, to decide that a refused role is left to the game. The mechanism below is unchanged.)

The mechanism written up here is real: `flatLeftToGame` and `flatFallsBackToSource` run over
`byRole`, which only ever holds the MOD's own candidates, so a role the mod ships no file for takes
the `fallbackTextures` route with no flatness test anywhere on it. `hairMask` was declared in both
tables and the download won on the 11 of 18 Chisa mods shipping no hair mask of their own.

**Dropping the `fallbackTextures` row on the strength of that was wrong, and it shipped for three
hours.** The flat test is a proxy for "this texture cannot tell the shader anything", and that is
a claim about a texture AND a pass, not about a texture:

```
    Chisa's a842d51f          (255, 0, 126, 0) over 100% of its texels
    ChisaParfait's 3f433212   (255, 0, 126, 0) over  49.2% of its texels -- her DOMINANT hair code
```

They are the same value. The "flat" download is the target's own ordinary-hair code, repeated, and
binding it gives every texel of the mod's hair that code. Dropping it leaves the register to the
game, which binds the target's **structured** mask -- 129 distinct R values, 16.3% of them `R = 0`
-- sampled at **Chisa's** UVs, so the codes land in patches laid out for a different head. Patchy
codes shade in patches, and irregular blotches are exactly what the maintainer's screenshot shows
(`Images/Chisa/3_5/ChisaHairDistortions.png`).

**Two lessons, and the second is the one that cost the round:**

* **A config can declare a rule twice, in two tables consulted by different code paths.** Grep the
  role name across the whole config when a rule looks like it is not firing.
* **Before acting on "this input is degenerate", check what the CONSUMER does with it.** A constant
  is uninformative only relative to something; here it happened to equal the answer the target's own
  art gives almost half the time, and no amount of reasoning about the texture alone could see that.
  One `np.unique` over the target's own mask settled it.

### TWO THINGS THAT WERE NEARLY WRITTEN DOWN AS THE EXPLANATION, AND ARE NOT (2026-09-26)

Both were checked only because the artifact was to hand, and both are the kind of claim that reads
as authoritative:

**A register's coding is per SHADER, not per character.** `R = 255` means bare skin on the *body*
mask --- that is measured, and the mask repack rests on it. It does not carry over to the hair:
ChisaParfait's own hair mask is `R = 255` over **60.4%** of its texels, so "the flat mask tells the
hair shader everything is skin, and the skin path reads the redder subsurface ramp, which is why the
ends are pink" is a tidy mechanism for a premise that is false. Ask the TARGET's own texture at that
register what the values mean before reasoning from a neighbouring pass.

**The flat mask does not flatten the specular.** `G` is how shiny, and Chisa's flat mask carries
`G = 0` --- but ChisaParfait's own hair mask is `G = 0` over every one of its texels too, and so is
`A`. Channel by channel, the only thing the download actually erases is **R**, 129 distinct values
down to one (and `B`, 62 down to one). That is enough, and it is the whole of it; "it also kills the
highlights" would have been invented.

### THE HAIR'S `ps-t5` IS LEFT UNBOUND ON PURPOSE, AND THE COMMENT SAYING SO IS RIGHT (2026-09-26)

`plan[0]` (the front hair) binds `ps-t5` to `frontHairNormal`; `plan[1]` (the hair) names
`ps-t0`/`t1`/`t2` and stops, while `sourceRegisterRoles[1]` *does* resolve the mod's hair normal map
to a role. So the mod's file is read, written out and referenced by nothing, on **24 of 24** mods ---
which reads exactly like an omission, especially next to a component that does bind it.

It is not. `ChisaFixer.cpp` carries "if orange hair comes back, component 1's normalmap row goes
first", and binding the mod's own hair normal map there turns the hair **copper-orange in streaks**.
The two characters' `ps-t5` on their hair passes are not the same role: Chisa's `e921181d` is
`(8.6, 52.8, 41.0, A0)` and the target's `d547f3c6` is `(0, 86.6, 9.3, A255)`.

Cost of finding out: one `.ini` probe, no rebuild. **When a config comment predicts a symptom, the
cheapest thing you can do is reproduce it** --- see the probe recipe below.

### PROBE A BINDING BY EDITING THE FIXED `.ini`, NOT BY REBUILDING (2026-09-26)

A build-to-build A/B changes the whole output and costs two compiles and two re-fixes per round. To
ask "what does this one binding do", copy the fixed `.ini` aside, insert (or delete) the two lines
the other build would have written --- the resource declaration and the `ps-t<N> =` --- reload, and
restore from the copy. The two game states then differ by that binding **and nothing else**, which a
rebuild cannot promise.

Three WuWa-specific traps made this the only instrument that worked on the hair round:

* **The overworld's time of day moves.** Two shots twenty seconds apart went from a night scene to
  full daylight, and a third from sunlit ground to overcast. Any colour statistic compared across
  two reloads is measuring the weather.
* **The character menu re-frames itself between captures.** Successive screenshots came back at
  different zoom with the weapon entering frame, so same-rectangle crops covered different content
  and the pixel counts differed by 22%.
* **`compare`'s F9 did not disable this mod.** Both halves showed the remapped character, so the
  "unmodded control" was the mod --- and the normalised numbers it produced were near-identical by
  construction, which reads exactly like "no difference found".

Each of those produced a clean-looking table. Habit 34's form here: a control that is not controlling
anything reports agreement.

### INTERLEAVE THE TWO STATES, OR THE SCENE WILL HAND YOU AN EFFECT (2026-09-26)

WuWa's overworld runs its own clock, and it moves fast enough to ruin a two-shot A/B: over one
round the scene went night -> dawn -> daylight -> dusk, and two shots twenty seconds apart differ
more than most fixes do. The remedy is not a better statistic, it is the ORDER of capture ---
alternate the states, `A B A B`, and measure the SAME-state pair as the drift.

The hair's `ps-t2` probe, over one window entirely inside the hair (preview-checked):

```
    shipped #1  -> unbound #1   dlum +5.6   dsd +2.9     <- reads as a large effect
    shipped #1  -> shipped #2   dlum +5.9   dsd +3.2     <- ...and is exactly the drift
    shipped #2  -> unbound #2   dlum -0.3   dsd +0.1     <- the actual effect: none
```

The first pair alone would have been written up as "unbinding `ps-t2` brightens the hair". With the
second shipped shot in hand it is obviously the dusk. **Two shots can only ever give you a
difference; three give you a difference and a scale to read it against.**

### A NEGATIVE RESULT NEEDS THE MAGENTA TEST BEFORE YOU BELIEVE IT (2026-09-26)

"I changed the binding and nothing happened" has two causes that look identical: the register does
not matter, or **the block you edited is not the one that draws**. Chisa's hair has a
`CommandListChisaComponent1Textures...` gated `if vs == 3381.71` with `Pass0` and `Pass1` variants
beside it, so "I edited the wrong one" was entirely live.

Bind flat magenta there and look. The hair came back **teal** --- not magenta, because that draw
consumes `ps-t2` as a normal-style input rather than as a colour, which is itself the answer to what
the register is --- so the block runs and the register is sampled.

**And then the "null result" turned out to be the statistic, not the register.** Re-read as a
per-pixel difference rather than a mean, the same two shots differ on **13.0% of the hair's pixels**,
in strand-shaped streaks, with a p99 of 253 --- `ps-t2` moves the shading a great deal. A mean over a
window cannot see a pattern that MOVES: every strand that brightens is paid for by one that darkens,
and the average is unchanged. The register is left as shipped because the shipped binding is visibly
the better of the two (the target's own leaves violet patches on the strands), which is a different
conclusion reached for a different reason.

**When a probe reports no effect, diff the pixels before believing it.** A colour shift shows up in
a mean; a pattern shift shows up only in `|a - b|`, and half the things a texture register does are
pattern.

It also corroborated the round's actual fix for free: the flat-mask change removes a `ps-t0` line
from *that same block*, now demonstrated to be live.

### THE HAIR'S REMAINING DEFECT, MEASURED FROM THE MAINTAINER'S OWN SCREENSHOT (2026-09-26)

Reproducing a colour defect in the WuWa overworld failed four times in one session -- the day/night
clock moved between every pair of reloads -- so the report's own image became the instrument. Ellipse
out each circled region, exclude the annotation strokes by their saturation, and compare against the
SAME MOD's hair elsewhere in the SAME frame, which is a control no scene change can spoil:

```
    the circled tips       R-B  +4.7     45.8% of pixels warm      warm mean  R 60.8  G 36.5  B 42.3
    its own hair elsewhere R-B  -4.3     24.4% warm
```

**+9.0 in R-B against its own control, and `G` is the LOWEST channel** -- magenta, not orange, which
matters because the two have different suspects. Magnified and brightened, the defect is **irregular
blotches on the strands, not a gradient along them** -- and that alone rules out the ramps: a LUT
indexed by a root-to-tip parameter cannot produce patches. It points at a UV-sampled texture read at
UVs it was not authored for.

Three candidates were then closed, each by measurement rather than argument:

* **`ps-t4`, the 512 x 4 tip ramp.** The two ARE different, against both this file's earlier note and
  an end-sampled check of mine: identical at both ends, and up to **+21 R apart** through the middle
  (max per-column |dR| 74). An end sample lands exactly where they agree. Probed in game and left
  alone -- the effect was within the scene's own drift.
* **`ps-t5` repacked.** The prototype's note sets up an untested third option: the mod's own map, at
  the mod's UVs, with `B` and `A` rewritten to the target's packing. Built and probed --- the hair
  comes back **copper-orange in streaks**, the same symptom as binding it raw. The channel repack is
  not what the difference between those two maps is, and that avenue is closed.
* **`ps-t0`, the mask.** See the retraction above: this one was mine, and putting it back is the
  change this round actually made.

### A REGISTER LEFT TO THE GAME IS ONLY SAFE IF IT IS NOT UV-INDEXED (2026-09-26)

`WWMIFixerConfig::Binding` could say two things -- bind this role here, or say nothing so the GAME's
texture serves the register -- and the second was the silent default for every role the plan did not
name. It is harmless only for a LOOKUP: a ramp, a matcap, a subsurface table, anything indexed by a
scalar. **For a UV-mapped texture it is wrong by construction**, because the geometry drawn through
that slot is the SOURCE's, so the target's art is sampled at UVs it was never authored for.

Chisa's hair `ps-t5` is a 2048 x 2048 map and was exactly that. It painted irregular magenta
blotches on the strands and a band of wrong shadow through the middle of the hair; it was reported
twice, survived a revert, and outlived every hypothesis aimed at the ramps and the mask.

**The SHAPE of the symptom is the tell, and it is worth more than the diagnosis.** A lookup indexed
along a strand can only make a GRADIENT; a texture read at wrong UVs makes BLOTCHES that follow the
*target's* atlas and no shape the mod has. Measured off the maintainer's own screenshot: `+9.0` in
R-B against the same mod's hair elsewhere in the same frame, 45.8% of the tips' pixels warm against
24.4%, `G` the lowest channel. Magenta, patchy, not a gradient.

**Bind the mod's own file there, repacked -- do not null it and do not invent a flat.** Only ONE
channel of that map carries signal, and which one is a measurement rather than a guess:

```
    the target's own d547f3c6    R = 0 over 99.4% of texels    B = 0 over 93.7%    A = 255 over 98.3%
                                 G: 170 distinct values        <- the strand term, and all of it
```

So the edit keeps the mod's `G` -- its own strand detail, at its own UVs -- and forces `R`, `B` and
`A` to the target's packing (`hairNormalFilter` in `ChisaFixer.cpp`). Two things about getting there:

* **Binding the file RAW renders the hair copper-orange**, and so does repacking only `B` and `A`.
  That near miss is the lesson: the first attempt fixed the two channels whose difference was
  *obvious from the means* and left `R` at the source's 8.6, where the target's is 0 over 99.4% of
  its texels. **A repack is not done until every channel is accounted for**, including the ones that
  look close enough.
* **Nulling the register and binding a flat `(0, 75, 0, 255)` also clear the blotches, and all three
  are indistinguishable in game** (the maintainer, 2026-09-26). The tie-break is what each one
  DESTROYS: null throws the strand term away entirely, the flat replaces it with a constant, and the
  repack keeps all 211 of the mod's own values. **When candidates look the same, ship the one that
  discards the least** -- it is the only one of the three that cannot be hiding a second defect.

`"null"` (`IniKeywords::Null`) is a reserved role now and writes `<reg> = null`, which is the right
answer for a UV-mapped register the mod has no file for at all. Chisa does not use it.

**Enumerate the registers a pass SETS and account for every one as UV-indexed or not.** That is the
bisect rule one step on: knowing which registers the plan leaves alone is not enough, you have to
know what KIND of texture each holds, because the safe default differs.

### AND THE NULL TEST IS WHAT SETTLED IT, AFTER A DAY OF MEASUREMENT DID NOT (2026-09-26)

Worth recording as a process failure, because the instrument was written down in this file the whole
time ("NULL A REGISTER IN THE GENERATED .INI -- IT IS FASTER THAN EVERY PROBE IN THIS FILE") and was
reached for last.

A whole session went into trying to A/B this defect in game and **not one round produced a usable
number.** Three confounds, each of which produced a clean-looking table:

* **WuWa's overworld clock runs a full day in about twenty minutes.** Two shots twenty seconds apart
  differ more than most fixes do. Setting the time from the Terminal's clock works -- and does not
  hold: it was dark again four minutes after being set to noon.
* **The character moves between captures**, so a fixed measurement box lands on different things.
* **The character screen, which has fixed light and a fixed pose, washes the defect out** -- 0.36%
  magenta at a mean of (86, 74, 80), barely tinted.

Every statistic built on those selected the wrong pixels, and each was caught only by painting the
selection back over the image: one measured the character's own costume (the red ears and leotard,
magenta by any R-over-G test), one the yellow leaf litter behind her, one the sky. The rule from
`screenshotPart.py`'s header held every time: **a statistic over the wrong region reads exactly like
one over the right region.**

What settled it was the maintainer nulling one register at a time and looking -- minutes, no
rebuild, no measurement. **When a defect is reported that you cannot reproduce, do not build an
instrument for it; hand back the one-line test.** The shape to hand over appends `<reg> = null` last
in the slot's own texture list (so it wins over whatever is bound), covers the registers the plan
LEAVES ALONE as well as the ones it binds, and restores the file byte for byte.

### A DOWNLOADED ROLE THAT ALSO HAS A TEXTURE EDIT DECLARED ITS SECTION TWICE (2026-09-27)

One line, shipped for weeks, and it silently threw away **every texture edit on a role the mod does
not supply**:

```ini
[ResourceHairNormalRepackRemapTexChisaParfaitRemapFix]
filename = Textures/ChisaHairNormalRemapDL.dds          ; the RAW download
...
[ResourceHairNormalRepackRemapTexChisaParfaitRemapFix]
filename = Textures/ChisaHairNormalRepackRemapTex.dds   ; the EDITED file
```

The fallback download emitted its section under `resourceOfRole_[role]` -- which a texture edit of
that role has deliberately overwritten with its OWN resource, so that every BINDING follows the
edited file. The overwrite is right; re-reading it as the section NAME is not. `Fallback::resource`
remembers the download's own name now.

**The raw file wins**, so the edit is computed, written to disk, counted in the summary and then
overridden. Measured over one corpus: **21 such pairs in 10 mods**, on every role that both
downloads and is edited -- `bodySheen` (the sheen foil), `upperMask` and `lowerMask` (the mask
repacks), `accessoryDiffuse` (the colour grade) and `hairNormal`. So on those mods the mask repack
and the foil translation were never reaching the GPU, which is a defect in four fixes that were all
verified in game on mods that happened to SHIP those textures.

**Nothing in the existing checks could see it**, and that is the part worth keeping:

* the edit's section IS emitted, so a per-section check finds it;
* both files exist, so `check_dangling.py` passes;
* the file is written, so the summary's `editted N *.dds files` is honest;
* both names resolve, so `check_sections.py` passes;
* and the A/B against the prototype is blind, because the prototype names its generated resources
  differently and so does not collide.

**The check is one grep, and it belongs in the acceptance set**: parse the fixed `.ini` into
`[Resource...] -> {filename}` and report any name mapping to more than one file. This is the same
shape as the GI merge's "the same section defined twice, naming two different files" (see *"One
texture FILE per edit"*), which survived there only because the two files happened to hold identical
bytes. Here they never do -- that is the whole point of an edit.

**And the symptom is mod-dependent, which is what made it look like a config problem.** Only two
mods of eighteen download the hair normal rather than shipping one, so seventeen looked right and
Chisa11 came back orange; the report was "those orange spots on the hair now reappear". When a fix
works on most mods and not one, ask what is STRUCTURALLY different about that mod before touching
the character's config -- here it is "ships the texture" versus "falls back to the download", which
is the axis the test-mod table already tells you to vary.

### A MOD MAY DECLARE A TEXTURE UNDER A HASH ITS OWN NAME DISAGREES WITH (2026-09-27)

Chisa13 declares the hair normal's hash `d8ed7611` in **two** `TextureOverride` sections:

```ini
[TextureOverrideTexture7]   hash = d8ed7611   ->  Components-1 t=d8ed7611.dds    ; the real normal map
[TextureOverrideTexture31]  hash = d8ed7611   ->  Components-1 t=23b680fe.dds    ; the hair DIFFUSE
```

Both then rank identically for the `hairNormal` role -- same component tag, both already carrying a
resource, same folder, and **the same filename LENGTH** -- so the winner fell through to the last
tiebreak in the ordering, which is alphabetical. `23b680fe` sorts first, so **the diffuse was bound
as the normal map**, decided by nothing but its name.

That had been true and harmless for as long as the hair's `ps-t5` went unbound. The moment it was
bound AND repacked -- the repack keeps `G` and zeroes `R` and `B` -- a diffuse became **flat green**.

The tie-break now asks whether a file's own name agrees with the hash it was matched under, and
demotes it if not. Deliberately narrow: a candidate not matched by hash, or matched by a hash its
name contains, keeps exactly the previous ordering, so the only behaviour that can move is this one
contradiction. Each candidate already carries WHY it matched (`"hash <h> (...)"`), which is where the
hash to compare against comes from -- **not** `config_.roles`, whose hashes are one generation of the
character's textures while a mod carries whatever its author dumped. Written that way first, it
matched nothing and changed nothing.

Measured: **six** ambiguities resolved over the corpus, across four Chisa mods, a GUID-named
mod-manager mod and the Sanhua pair. Every folder that moved lost warnings and none gained any
(Chisa12 3 -> 0, Chisa13 1 -> 0, Chisa15 1 -> 0, Chisa10 2 -> 1, both identities 11 -> 10). One is a
behaviour change on a remap confirmed in game rather than a fix: SanhuaExorcist4's component 3
`ps-t2`, previously left to the game, now binds a torso diffuse the mod ships -- the maintainer's
call to keep, on the reasoning that the old winner was chosen alphabetically.

**The lesson under all three of this round's bugs is the same.** A role resolved but never bound, a
register left to the game, an edit written but overridden -- each was inert, and each became a
visible defect the moment something downstream actually reached the GPU. **Making a value REACH the
shader is what tests everything upstream of it**, so expect a change that binds something new to
surface bugs that have nothing to do with the change.

### A MOD MAY ALIAS ONE FILE UNDER EVERY HASH IT KNOWS, AND A NEW HASH ROW THEN AIMS IT SOMEWHERE (2026-09-28)

Filing Chisa's 26 older texture hashes fixed two mods and broke a third: **"Chisa2's kimono became
all red"**. It is the sharpest example yet of a correct change surfacing a defect elsewhere, and the
two obvious readings of it are both wrong.

Chisa2 declares **one** `.dds` -- its component-3 kimono atlas, `Components-3 t=4c7e5ddf.dds`, an
8192 x 8192 red-dominated file -- under **seven** `TextureOverrideTexture` hashes, a shotgun so the
mod keeps working across game versions. One of the seven, `6616fe2c`, is genuinely a `lowerDiffuse`
generation (`Components-4 t=6616fe2c.dds` and `Components-2-4 t=6616fe2c.dds` exist in other mods),
so once it was filed the kimono resolved as the lower body's diffuse and was bound at that slot's
`ps-t3`, in place of the download of Chisa's own. The garment is what rendered.

**The first fix was to delete the row, and it was wrong.** The row is right -- a hash the library
files is a fact about the GAME's textures, and this mod's aliasing is a fact about the mod. Deleting
it would have put back the 2026-09-25 defect (a painted outfit rendering vanilla) for every mod
carrying that generation honestly. **Check what a value IS before removing it because one consumer
misused it.**

The guard is in `WWMIFixer`'s role resolution: **a candidate the exporter TAGGED for other
components is not this role's texture, when a HASH is all that put it there.** "A file plays every
role its hashes name" is untouched -- that is how one atlas serves two components, and such a file's
name LISTS both. Dropping every candidate is a real answer: the mod ships nothing for that role,
which is what the fallback download is for.

**Three conditions, and each was added because the version before it broke something measured.**
They are worth reading as a set, because each is a different way the tag can fail to mean what it
looks like:

| condition | what it costs to leave out |
| --- | --- |
| compare against the ROLE's own component, not the component ASKING | Chisa's accessory slot and four extra passes bind `frontHairDiffuse`, so comparing against the asker refused the front hair's own `Components-0` file on every one of them -- **13 mods gained a download** of the game's front hair, and Sanhua moved too. Role -> component comes from `sourceRegisterRoles` / `typeRoles`, which are written per component |
| only when the tags are in the SOURCE's numbering | the tag is written by the exporter in the numbering of the character the mod was made FOR. Sanhua has seven components and SanhuaExorcist six, so a Sanhua mod fixed as the Exorcist carries a `Components-6` her plan has no component for -- **her eyes lost both their textures**. A tag naming a component the source does not have says the whole numbering is somebody else's, so the guard switches off for that `.ini` |
| never over a role the mod's OWN section names | Chisa2's component 5 binds the kimono atlas itself (`Resource\RabbitFX\Diffuse = ref ResourceTexture15`), deliberately -- a component's own section is the strongest statement there is about what it is textured with, stronger than a file name. **And this is not readable off the candidate's `how` string**: `byRole` is built hash-first and deduplicated to one entry per file keeping the FIRST way it was decided, so a file found both ways carries the hash's. Ask `regRolesOfFile`, which is that route's own map |

`rank()` reads the same tag two screens above and can only mis-PREFER; a refusal deletes, which is
why it needs conditions a preference does not.

**Blast radius, measured over 60 mod folders / 710 written files**: against the build that shipped
the defect, **one** mod moves and only its lower body -- `lowerDiffuse` and `lowerMask` back to
downloads, and the lower mask repack that follows from it. Against the build BEFORE the hash rows,
Chisa2 is byte-identical and Chisa7's and Chisa10's genuine gains are kept. Every GI folder, every
Sanhua folder and both directions of the Chisa pair are byte-identical. Chisa2 fixed TWICE is
idempotent with 0 dangling references.

### A FILE THE .INI DECLARES IS IN USE; ONE NOTHING NAMES IS A SPARE (2026-09-28)

**And this, not the section above it, is what "Chisa2's kimono became all red" actually was.** The
component guard was a real bug and the wrong suspect -- it moves only component 4, whose whole draw
is 18516 indices, while the kimono is component 3 at ~400k. Two probes in game changed nothing, and
that is what said so.

Chisa2 ships its active upper atlas as `Textures/Components-3 t=4c7e5ddf.dds` -- its
`[ResourceBase]` -- with three spare colourways beside it under `2Color Variation/{Black,Red,White}/`
for the user to copy in by hand. **The installed file is byte-identical to the Black one.** Filing
Chisa's older hashes made all four candidates for `upperDiffuse`, and the mod's OWN file lost:

* it takes the role from `2970cef1`, one of SEVEN hashes the mod aliases onto `ResourceBase`, and
  its name carries `4c7e5ddf` instead -- so the 2026-09-27 `contradictsItsHash` tie-break demoted
  it;
* the untouched **Red** spare is named `t=4c7e5ddf`, the hash that placed it, so it was
  self-consistent and won.

The fix bound the Red spare over the mod's own atlas. Literally: the kimono went red
(`Images/Chisa/2_8/Chisa2KimonoRed.jpg`).

**`rank()` already ranked a declared file above a spare** -- it is its SECOND element, under
specificity. The only thing out of place was the 2026-09-27 demotion, which sat above all of it. Put
back between `rank()`'s first two elements and the rest, every case falls out:

| both candidates | decided by | on |
| --- | --- | --- |
| differ in specificity | the component tag, first as always | `sanhua_qiming`'s per-component bangs mask beats the shared one -- unchanged |
| tagged alike, one declared | declared beats spare | **Chisa2's own atlas beats the Red spare** -- the red kimono |
| tagged alike, both declared | the demotion, as before | Chisa13's hair normal -- unchanged |

**Hoisting the declared test ABOVE specificity instead was wrong, and the sweep is what said so**:
it overrode the 2026-09-19 per-component rule and moved **56 bindings onto different bytes** across
Sanhua, SanhuaExorcist and Chisa -- including binding `sanhua_qiming`'s bangs DIFFUSE and bangs MASK
to one file. Ordered properly it is 6, all on Chisa7, all the same shape as Chisa2's. Role warnings
23 -> 22.

**Then one of those corrections exposed an author typo, which is its own rule.**
SanhuaExorcist4's `[TextureOverrideTexture7_injured]` says `this = ResourceTexture7.1` / `.2` where
the mod declares `ResourceTexture7a` / `7b`, so two of three branches name nothing. Copied into the
fix's texture list -- which runs AFTER the mod's own component section, whose own `$yifu` toggle
binds all three correctly -- a dead branch replaces a good binding with nothing. **A copied branch
naming a resource the mod never declares is dropped**, so the mod's own binding stands for those
values; with every branch dead the copy falls back to the direct binding, so it can only ever
narrow what the copy overrides.

**Three process notes, and the first is the one that cost the round.**

* **A `.ini` the fix edits IN PLACE is not in a "fix-written files" manifest.** The corpus
  regression compares what the fix generates, so the whole `mod.ini` change -- which is where this
  defect lived -- was invisible to it. `Tools/Misc/Diagnostics/wwmiSweep.py` compares two fixed
  corpora three ways instead: every file of every folder, every binding **per toggle BRANCH**, and
  whether every reference resolves. Proved against the build that shipped this defect first, where
  it names the binding outright.
* **A binding diff is not enough either: resolve both sides to BYTES.** A move from
  `ResourceFooRemapRef` to `ResourceTexture7` is cosmetic when the two name the same file and a
  real change when they do not, and nothing in the text says which -- `wwmiResolveDiff.py` md5s
  both. It is what caught the 56. And it has its own blind spot, so read the file list too: a
  resource that keeps its NAME and points somewhere new (Chisa14's accessory diffuse) shows up only
  as a changed `mod.ini`.
* **Prove the reload lands before reading a null result.** `reload --mod` can only say
  `NOTHING WAS CHECKED` here, because WWMI's `d3d11_log.txt` is off. Parking the mod and reloading
  reverted her to the vanilla outfit in one command, which is what made the two unchanged probes
  evidence instead of a doubt.
* **A one-line swap in the live `.ini`, reloaded, is the instrument** (the section above on nulling
  a register). Back the file up byte for byte first and restore from that backup, and check what the
  binding is WORTH probing: `md5sum` said the installed atlas is the Black variant and the fix bound
  the Red one, which settled the diagnosis before the game was touched at all.

### A RESOURCE THE FIX DECLARES IS NOT A DEAD BRANCH, AND FIX-TWICE IS HOW IT SHOWED (2026-09-28)

A rule that drops a copied toggle branch naming a resource the mod never declares has to know that
by the time a branch reaches it, its value may already have been swapped for one of the **fix's
own** edited resources. Those are in none of the MOD's maps, so a test written against
`fileOfResource_` and the parsed sections alone drops **every** branch of a toggled role that
carries an edit, `anyBinding` stays false, and the list collapses to the resolved variant's single
direct binding. `sourceOfEdited_` is keyed by exactly those names.

What it cost: Chisa7 toggles its hair normal map between two files, which its author states
outright --

    [TextureOverrideTexture6]  hash = d8ed7611  ->  ResourceTexture6 / ResourceTexture6A

-- and on a CLEAN fix both repacks were written, both resource sections declared, and the second
bound by **nothing**, so at `$Char != 0` the hair took variant 0's normal map. Fix the folder a
second time and it came out right.

**That asymmetry is the lesson, not the bug.** A defect that only appears on the FIRST fix is
invisible to every check that runs over a folder you have already fixed -- which, once you have been
testing in game, is most of them. `Tools/Misc/Diagnostics/wwmiFixTwiceSweep.py` undoes each copy
before it snapshots for exactly this reason: it fixes, fixes again and undoes, so "the first run
differs from the second" is a reportable result rather than something you never see.

**And the same contamination will lie to you about WHOSE bug it is.** I called this one pre-existing
because the corpus said the mod was byte-identical to the last known-good build -- but I had fixed
that mod live during an in-game round, so the harness copied an already-fixed folder and measured
the second-run path. The same thing made 25 folders look like undo failures. **Undo the folders you
touched before measuring**, and prefer a harness that undoes for you.

**How it was found**, after reasoning about the code had already produced two wrong answers: an
env-gated trace of the decision chain (`AGREMAP_WWMI_TRACE`), clean run against re-run. They were
identical up to the owner lookup and then diverged at `bail: no binding survived`, which named the
drop; making the drop switchable (`AGREMAP_WWMI_NODROP`) put the toggled list back on a clean run
and settled it inside ONE binary, with no rebuild between the two states. That is Overview's
"MAKE THIS FASTER" recipe used for a correctness bug, and it is worth reaching for the moment two
runs of the same input disagree.

**What a clean bill of health looks like on that sweep** (58 folders, 3147 fixed files, 2026-09-28):
0 new broken references, 0 files lost, and the only rows left are cosmetic -- `RemapBKUP*` backups
left behind (what `--deleteBackup` is for) and a single trailing blank line after a mod's own
`; SHA256 CHECKSUM:` line. Both converge by the second pass.

### THE U FOLD MUST NOT TOUCH U BELOW ZERO -- THAT IS ISLAND BLEED, NOT A TILE (2026-09-27)

The fold exists for a mod that UVs half a part into the `[1, 2)` **tile** and relies on the sampler
wrapping -- a large, coherent, deliberate region (47% of one mod's component 3). Its condition was
`(u >= 1.0f) || (u < 0.0f)`, and the second clause is a different thing entirely: a U just BELOW
zero is the **edge bleed** an authoring tool leaves around a UV island, a fringe a few hundredths
wide that a clamping sampler is meant to extend. Folding it sends those texels to the FAR SIDE of
the atlas -- `-0.054` became `0.945` -- so the fringe of every island sampled unrelated art.

On Chisa13's black hair dye that drew a **regular checkerboard of blonde blocks** through the lock.
The distribution is why exactly one part of one mod showed it: **905** such vertices on the bangs
and **2** in the rest of the mesh.

**The wrap-equivalence the fold was justified on is a per-VERTEX claim** ("100.000% of vertices
select the same texel under wrap") and holds only while the pass wraps. This pass demonstrably does
not: the mod's own UVs, and a fold restricted to `>= 1`, both render the dye as one solid sweep;
the full fold does not. Leaving the fringe alone is also the pre-fold behaviour for it, so it cannot
regress a mod that was right before the fold existed. Blast radius over the corpus: two mods'
texcoord buffers.

### AND THE FIRST FOUR READINGS OF THAT SCREENSHOT WERE ALL WRONG

None of the four is about WuWa, and the order they failed in is the useful part:

1. **"The teeth are painted into the mod's own atlas."** The atlas was decoded and its island
   boundary really is stair-stepped -- but only its RGB was looked at, and boundary stair-stepping
   is what EVERY bitmap edge looks like. The maintainer's two screenshots settle it in one glance:
   same file, smooth on the base, checkered on the remap. **A defect that appears on the remap and
   not on the same mod's own character cannot be in a file both of them read.**
2. **"Only 2 triangles are affected by the fold."** This is what let the fold be dismissed early,
   and it was measured against an incomplete set: the check classified a fold as `U - 1`, so it
   never saw the 905 **upward** folds (`-0.05 -> 0.95`) at all. **A set built by one arm of a
   two-armed condition will answer confidently about the half it can see.**
3. **"Two probes changed the shading and left the pattern identical, so it is not a texture."**
   True of both probes and the wrong conclusion. `--paint`-style **flat magenta** on that register
   -- the instrument this guide already says to reach for FIRST -- gave solid magenta with no
   blocks, i.e. the diffuse's *sampling* all along. A probe that alters a texture's CONTENT cannot
   distinguish "not this texture" from "not this texture's content".
4. **A probe run against a `.ini` still carrying the previous probe.** One reload tested nothing,
   because `vb2` was still pointed at the mod's own buffer from the experiment before it. Restore
   between probes, and print what the binding is rather than assuming.

### A MASK ROLE SATISFIED BY THE SLOT'S NORMAL MAP IS NOT A MASK (2026-09-27)

RabbitFX's **Lightmap** is what this fix calls the material mask. A mod may point its Lightmap and
its Normalmap at **one resource** -- Chisa13 does, for both hair slots -- and the mask role then
resolves to a real file, so the flat test never fires and the target's shader is handed **slope
data where it expects material codes**.

It is measurable in one table, which is how it was settled rather than argued:

| file | R | G | B | A |
| --- | --- | --- | --- | --- |
| a real mask of Chisa's (`a842d51f`, `d3b9ba76`) | 255 / ~247 | 0 | flat 126 | 0 |
| bound at Chisa13's hair `ps-t0` (`d8ed7611`) | mean 8.6 | 52.8 | 41.1 | 0 |
| Chisa's own hair **normal** (`e921181d`) | mean 8.6 | 52.8 | 41.0 | 0 |
| bound at its bangs `ps-t0` (`d0d2cc80`) | 26.7 | 49.9 | 101.4 | 0 |
| Chisa's own bangs **normal** (`9ccd7ea7`) | 26.7 | 49.9 | 101.3 | 0 |

**The corpus is what names the culprit, not the symptom.** Chisa13 was the only one of 50 fixed mods
that bound a hair mask at all -- the other 17 Chisa mods emit no `HairMaskPst0` section and leave the
register to the game, and they are confirmed in game. A per-mod count of one command list is a
sharper instrument here than any amount of looking at the pixels.

The rule is in `WWMIFixer`, beside the flat drop it is modelled on and deliberately as narrow: only a
region-marking role (`flatLeftToGame` / `flatFallsBackToSource`) can be dropped, and only when the
**same source component** offers that same file for another role too. A file legitimately plays every
role its HASHES name, across components -- that is a separate, older finding and it is untouched.

### AND THE FIRST THREE READINGS OF THAT MOD WERE ALL WRONG, EACH FOR A DIFFERENT REASON

Worth more than the finding, because none of the three is about WuWa:

- **A screenshot diff over a whole crop measures the weather.** Two shots said 19.1% of the head
  region differed and the obvious reading was "the toggle switched the hair". Painting the changed
  pixels red showed every one of them was **leaves, tree canopy and a sub-pixel outline** -- the hair
  interior had not moved at all. This is the fifth time in this pair's history that a statistic over
  an unverified mask has pointed the opposite way to the truth; `whereDiff.py`-style "show me WHICH
  pixels" costs one command and settles it.
- **An injected keypress is not a toggle.** `ctrl+left`, `lctrl+left` and even a plain `left` all
  failed to reach this mod's hotkeys, so the two "states" compared were one state twice. What proved
  it was **painting the two branch files different flat colours**: the `$hair == 0` files never
  appeared, which no amount of staring at hair could have established.
- **A defect in the art reads exactly like a defect in the fix.** The reported "orange splotches in
  the black dye" are hard rectangular teeth **painted into the mod's own gyaru atlas**, visible at
  native resolution and unchanged whether the mask is bound or not. The fix can change how strongly
  such a boundary reads -- it cannot invent it. Crop the UV island and LOOK before attributing a
  pattern to the pipeline.

### A BISECT IS ONLY AS COMPLETE AS THE REGISTER LIST IT ENUMERATES (2026-09-20)

`--probe`'s `ProbeColours` ran `ps-t2` through `ps-t8`, because the pass being bisected when it was
written had eight registers. The skin's upper-body pass (`3311e8a5`) sets **eleven**. So `ps-t9` and
`ps-t10` were never probed, and the round that concluded "`ps-t2` alone was the culprit" had in fact
only cleared the registers the list happened to reach --- while reading as though it had cleared the
set. The red on the decollete survived every fix aimed at it for that reason.

**Build the probe list from the pass, not from memory.** `wwmiPassLayout.py` prints exactly how many
registers a draw sets; the probe must cover all of them minus the ones the plan binds. This is habit
34 in its other form: the check passed, and it passed because it could not fail on the registers that
mattered.

### CHANGE ONE REGISTER PER ROUND, EVEN WHEN TWO LOOK EQUALLY WELL-FOUNDED (2026-09-20)

Two per-character textures were found on the hair pass in one sweep --- a 512 x 4 gradient at `ps-t4`
and the 512 x 25 subsurface ramp at `ps-t7` --- and both were bound in the same build, having been
derived the same way (size-matched against what the source's pass receives). The round came back
"the ends are no longer orange, and the TOP of the hair is now red": one fixed the reported defect
and the other introduced a new one. Only the fact that they act on *visibly different parts of the
same object* made the round readable at all; on one surface it would have been uninterpretable, and
the honest reading would have been to revert both.

Size-matching is a hypothesis, not a derivation. `ps-t4` was right and `ps-t7` was wrong, and nothing
available before the round distinguished them --- which is the argument for one at a time, not for a
better rule.

### ONE SHARED RAMP IS READ BY SEVERAL PASSES AT DIFFERENT REGISTERS (2026-09-20)

The `--against` sweep above is worth running **per pass, not once per character**. Chisa's 512 x 25
subsurface lookup `06790f7e` is read by her clothing passes and her hair pass alike, and the target
reads its own `6a9ec87e` at **three different registers**: `ps-t10` on the upper body, `ps-t6` on the
lower, `ps-t7` on the hair. A plan that binds it on the body and not the hair leaves the hair warm.

That is what "the orange decreased but is still there, only at the ends" was. The big `ps-t2` hair
ramp (256 x 256 blue against the skin's 512 x 512 orange) was the bulk of it; what remained came from
two registers the plan still did not name -- the subsurface ramp, and a **512 x 4 gradient**
(`2b16c5ac` against the skin's `57aa5a71`). The tips are where hair catches the light, so a warm term
in a shading ramp shows there first and nowhere else, which reads as a localised texture fault and is
not one.

**So enumerate a pass's registers from the draw that sets the whole set, and account for every one**
as shared-global, per-character-with-a-counterpart, or an input the source's shader does not have.
Three outcomes, three actions: leave it, bind the source's, bind a flat neutral. A register left out
of that reckoning is the target's own texture on the mod's geometry, silently.

### PICK A RIGID ANCHOR BY SKINNING THE PART, NOT OFF A BONE'S POSITION (2026-09-20)

`--anchor` exists because a chain the target has no counterpart for wants ONE rigid anchor rather
than the finder's per-bone nearest (the Yelan lesson). Choosing *which* bone cost two rounds here,
both from instruments that looked reasonable:

1. **A `vs-cb4` entry's translation column is not the bone's position.** It is a skinning matrix —
   the bone's world transform times its inverse bind pose — so its translation is where the ORIGIN
   would land, not where the bone is. Reading it named "the bone nearest head height on the mid-line"
   for Chisa's fox mask and hairpins; skinning the prop with it put the prop **90 units away, at her
   hip**.
2. **An axis-aligned bounding box is not rotation invariant.** Scoring candidates by whether the
   prop kept its extents called 267 of 272 bones "stretched" when they had merely turned it, and
   threw away the right answer. Score by the **RMS radius from the centroid**, which a rigid
   transform preserves; then 128 of 272 pass and the question becomes purely where the centroid
   lands.

The instrument that works, in three lines: apply each candidate bone's matrix to the part's rest
vertices, keep the ones whose RMS radius is unchanged, and take the one whose centroid lands where
the part is modelled. For these props that is **target 3** — the bone the head itself leans 83% of
its weight on, and which 27% of the prop's own weight already went to — landing it at
`(-9.5, -7.9, 137.0)` against a rest position of `(-10, -6, 139.9)`.

Two mechanics to know before you write the entry:

- **`AnchorChains`' key is a SOURCE bone, and the chain takes whatever IT maps to.** Writing the
  target bone id there is a silent no-op-shaped error: it anchors the chain to some unrelated bone
  and the run still reports `N rows, M differ from the library row`.
- **Check the part's OTHER bones before anchoring.** These props put 27% of their weight on source
  bone 3 and 73% on ten accessory bones; anchoring only the ten still left the prop torn between two
  places. The finished anchor has every bone of the part on one target, which the skinning check
  shows as a cloud the size of the rest shape.

### A MOD MAY UV A PART INTO THE [1, 2) TILE AND RELY ON THE SAMPLER WRAPPING (2026-09-22)

Chisa13 was reported three ways -- one nipple pink and the other "all pale with the same colour of
her skin", the fishnet on one thigh and not the other, and a tonal step down the torso -- and all
three are one half of the body rendering WITHOUT its texture detail. That is texture ADDRESSING, not
shading, which is why nulling the material mask changed nothing.

Half of the mod's component 3 sits at **U >= 1**: 47.04% of that component's vertices, and no other
component has any. Under a wrapping sampler [1, 2) selects the same texels as [0, 1), which is why
the mod is correct on the source.

**The fact that makes this invisible until it bites: NEITHER CHARACTER'S OWN MODEL EVER LEAVES
[0, 1).** Both are 0.002..0.996, so the game never exercises its own address mode out there and the
two passes are free to differ. Rather than determine which wraps and which clamps, take the question
away -- the fix folds U back into [0, 1) in the texcoord copy it already writes.

**The property that makes that safe is exact, and worth reaching for whenever a fix can be made
wrap-equivalent:** U and U - 1 are the same texel under wrap, so on a pass that wraps the change
does nothing at all, and it can only matter on one that clamps. Measured rather than argued -- the
written buffer selects the same texel under wrap as the mod's on **100.000%** of vertices.

The one hazard is a triangle straddling a tile boundary: folding would widen its U span from a few
hundredths to nearly 1 and interpolate it backwards across the atlas. A vertex is left alone if ANY
triangle it belongs to straddles, which also protects deliberate TILING -- Chisa5 runs U -6.5..6.5
and 5302 of its 5882 out-of-range vertices are protected. Over every Chisa mod: three move ZERO
vertices, Chisa5 moves 0.84%, Chisa13 moves 10531.

<br>

### A MOD'S BODY SHAPE MAY BE A SHAPE KEY, AND ITS CLOTHING SIZED FOR SHAPES THE BODY NEVER TAKES (2026-09-22)

Chisa13's LEFT key is `$body`, which on the mod changes body thickness and on the remap "removes her
bra and stockings". It does neither of those things directly: `$body` sets `$thighShape` /
`$legShape` / `$boobsShape`, which drive CUSTOM SHAPE KEYS, and separately picks between two
complete sets of clothing geometry sized for the two shapes.

So when the shape keys are not applied, the body never morphs, and the variant sized for the
un-taken shape is NARROWER than the skin it sits on -- measured, the body is +-16.9 at the leg band
and the two clothing variants are +-16.9 and +-14.1. It is drawn, and buried inside the body.

**It vanishes in a `--paint` build too, and that is the measurement that splits it**: if the flat
colour is absent the geometry is genuinely not visible, so it is not a texture or alpha problem. Ask
for a paint screenshot WITH the toggle pressed; it costs one round and eliminates half the tree.

**`--shapeKeys retarget` IS THE DEFAULT since 2026-09-22**, the maintainer's call after testing.
`leave`, which was the default, keeps the shape-key sections on the SOURCE's hashes where the target
never emits them, so on the remap they never fire at all. Retargeting fills `vb6` from WWMI's own
pipeline instead of binding the zero stream, so it subsumes what that binding was for.

Two things to know about that default. It moves **every** mod, not only the ones that need it --
nearly every Chisa mod declares shape-key sections (4 each, all at checksum 2610) -- so a mod that
looks different after a re-fix is expected rather than surprising. And it is only safe to default
because of the version-bucket fix below: before it, `retarget` wrote `ChecksumNotFound` and silently
disabled every shape key while printing success, so defaulting to it would have broken every mod at
once. **A switch is only worth defaulting once you have checked that it does what it says**, which
in this case took reading the generated `.ini` rather than the run's own summary.

<br>

### A REVERSE LOOKUP RUN VERSIONLESS RESOLVES A SHARED VALUE TO THE WRONG CHARACTER (2026-09-22)

And `--shapeKeys retarget` was INERT when it was first reached for, while printing "shape keys:
retargeted to ChisaParfait". It wrote `$\WWMIv1\shapekey_checksum = ChecksumNotFound` into the
retargeted setup list, so `ShapeKeyOverrider` could not set up and every shape key silently stopped
being applied.

`RegAssetRemap` is reverse-then-forward, and `ModMappedAssets::getKey` buckets every row holding a
value BY VERSION and searches only the newest bucket at or below the version asked. **Chisa and
ChisaParfait have the SAME shape-key checksum, 2610**, so versionless it resolves through the 3.5
bucket to ChisaParfait, and the forward half then asks what ChisaParfait remaps to in a
Chisa -> ChisaParfait fix and finds nothing:

```
getKey('2610', None)  -> ChisaParfait      getKey('2610', '2.8') -> Chisa
```

Pass the source's version when the `.ini` does not name one. This is the same version-bucket rule
the GI side hit on index `0`, and it only bites a pair whose two halves SHARE a value -- Sanhua's
checksums are 3175 and 2376, so hers never could. **Any `<Something>NotFound` in generated output is
this shape of bug**, and it is worth grepping for as an acceptance check: the fixed file has zero.

<br>

### A SECTION NAME CAN BE DECLARED MORE THAN ONCE, AND A MOD MANAGER DOES IT FREELY (2026-09-22)

A mod-manager-packaged mod (Chisa12: GUID filenames, buffers under a **`.assets`** extension, a
`res/` folder of UI art and a `draw_2d.hlsl`) declares `[Constants]` **three times in one file** --
the author's toggles, then the WWMI block, then the menu's own constants -- and `[Present]` three
times as well. A `{section name: lines}` dict keeps one of them, so `global $mesh_vertex_count`
sat at line 208 and the fix skipped the whole `.ini` saying it was missing.

**The failure was well-named and still pointed at the wrong thing**, which is the part worth
keeping: the message said "no `global $mesh_vertex_count` in [Constants]", and the key was in
[Constants]. When a run names a key it cannot find, grep the file for that key before believing
it; if it is there, the reader is what is wrong.

**What a repeat MEANS is per section, so do not concatenate blindly.** For a declaration block it
is plainly a concatenation. For a `TextureOverride` it is a mod-authoring error whose runtime
meaning is not ours to guess -- 3dmigoto reads only the first `hash` of a section and applies it to
the whole body -- and Chisa6 has two `[TextureOverrideTexture202]` blocks naming DIFFERENT hashes
and different resources (`d01fdd4f -> ResourceTexture16`, `35b4ef7f -> ResourceTexture20`). That
mod is confirmed in game, so concatenating there would have changed a working texture binding on a
guess. `ConcatenatedSections` is the explicit set (today: `Constants`), and everything else keeps
the previous reading until a case proves the semantics.

**THE CASE IS PROVED NOW, BY 3DMIGOTO'S OWN SOURCE, AND `IniFile` FOLLOWS IT (2026-10-29).** Every mod
`.ini` is an INCLUDED file with a namespace (`DirectX11/IniHandler.cpp`, `ParseIniSectionLine`). A section
whose name starts with one of 3DMigoto's prefixes (`ShaderOverride`, `ShaderRegex`, `TextureOverride`,
`CustomShader`, `CommandList`, `BuiltIn...`, `Resource`, `Key`, `Preset`, `Include`) is namespaced and a
repeat is REJECTED (`Duplicate section found`) -- the first runs, which is why Chisa6's second
`[TextureOverrideTexture202]` never mattered. Any other name (`[Constants]`, `[Present]`, `[Clear...]`) cannot
be namespaced, and a repeat is APPENDED to the first. Both compare names without regard to case.
`IniFile::mergesRepeatedSection` is the rule and `getIfTemplates` applies it, so a fixer reads one merged
`[Present]` or `[Constants]` rather than re-scanning the text (`WWMIFixer` did, for Changli4's three
`[Present]`). `chisaParfaitFix.py`'s `ConcatenatedSections` is the prototype's older, narrower copy.

The blast radius was measured before the change rather than after: of the Chisa mods, five repeat a
name, and comparing the two readings on exactly the lookups the fix performs showed **only**
Chisa12's vertex count moving (`None -> 1017868`), with Chisa2's repeat being two IDENTICAL blocks
and Chisa6's untouched by the narrowed rule. Output afterwards: `.ini fixed: 1`, blend 1, five
textures, 107 filename references with 0 dangling and 228 resource references with 0 undefined.

<br>

### A PART SKINNED TO A PHYSICS BONE WOBBLES, AND NO DISTANCE CHECK SEES IT (2026-09-22)

Chisa's necktie and her jacket's shoulders were both reported as "floating like jello" on one mod.
This is a third way for a vertex group row to be wrong, after "unmapped" (a negative bone index)
and "far away" (a kink), and it is invisible to both: every bone involved landed **within a few
units of where it belongs**, so the centroid-distance check that had found three hair tips a day
earlier reported nothing.

**The cause is the KIND of bone, not its position.** A WWMI character's components are draw slots
of one merged skeleton and they are not interchangeable: component 1 is the long HAIR on both Chisa
and ChisaParfait (z 85-151, centroid 11-12 units BEHIND the body, 14288 vertices on the skin), and
hair bones are physics-simulated. Every one of Chisa's jacket-shoulder bones is contributed by her
component 3, the BODY -- so a body -> hair edge is wrong by construction, and thirteen of them
existed. About 13% of the jacket's shoulder band rode her hair, which is why it swung (the wobble)
and sat leaning (reported as "skewed to the right": a simulated bone's settled rest offset).

**Do not read every cross-component edge as a fault.** The two characters split the TORSO at
different heights -- her component 3 is z 80-154 against Chisa's 69-138 -- so component 3 <-> 4
edges are ordinary: 29% of the BODY crosses that way and renders correctly. Only components that
are different KINDS of thing matter, and which those are is something the tool cannot know:
`vgSymmetry.py --hair <N>` takes the index from you and prints the full edge grid so you can see
which pairs to name.

**Two rounds went on the symmetry story first, and it was only half the answer.** The remap really
was not left/right symmetric, that really does matter, and fixing it really did help -- but on its
own it does not stop a wobble, it only makes the wobble symmetric. The report said so plainly the
second time ("it still wobbles"), and the lesson is the ordinary one: a partial improvement is
evidence that the change touched the right area, NOT that the diagnosis was complete. What
eventually settled it was asking what each target bone *is* rather than where it is.

The mechanism is motion, not position. A part whose two halves ride bones that move independently
moves with the DIFFERENCE between them, and physics bones move a lot:

* **the tie** is a three-link chain -- 225 -> 226 -> 227 -- hanging down the CENTRE of Chisa's
  chest, and ChisaParfait has no centre chest chain at all: her only mid-line bones there are 72
  (chest) and 56 (neck). `Tools/VGRemapFinder` matched each link to its nearest bone, which are 73
  and 74 -- her **breast pair** at `(-+3.7, 7.0, 116.5)` -- putting two links on the left one and
  the third on the right;
* **the shoulders** are the same rule on a pair rather than on the mid-line. Chisa's shoulder bones
  are exact mirror pairs, and the table sent the LEFT of every pair to 119 while the RIGHT ones
  scattered to 111, 33, 59, 60 and 32.

**The finder optimises each bone ALONE, so nothing in it keeps a pair together.** That is the
general statement, and it will hold for every pair it proposes: expect this class of error in any
unreviewed row, and check for it before the first in-game round rather than after.

The repair is the Yelan lesson arriving from a new direction -- *a part the target has no
counterpart for wants ONE rigid anchor, not the finder's per-bone nearest*. For a centre chain that
means a centre bone (the tie's four rows go to 72, which puts 94% of its weight on one bone: rigid
beats wobbling); for a pair it means making one side the mirror of the other.

`Tools/Misc/Diagnostics/vgSymmetry.py` is the check. Three things about using it:

* **Report the skew GRADED, in units, never as a yes/no.** The binary "are the two targets each
  other's exact twin" form calls a pair broken when they are 1.9 apart, which is noise, and it
  reported **95.6%** of a part that renders perfectly. The graded form -- `|| reflect(target of b) -
  target of b's twin ||` -- separates the real cases immediately: tie 7.89 units, shirt 1.04, body
  0.67. Zero is perfect, a bone is about two units wide, ten units is two halves in different places.
* **Read its `--propose` output; do not apply it wholesale.** It prints the placement error before
  and after and flags its own suggestions that make placement WORSE -- on several of Chisa's pairs
  symmetrising costs more than it buys, which means that pair needs a hand-picked target. Of 56
  flagged pairs only the 12 rows behind the two reported symptoms were changed.
* **It needs the two IDENTITY mods**, because a bone's position is taken as the centroid of the
  vertices weighted to it. Do not substitute a `vs-cb4` translation column: that is a skinning
  matrix, not a pose (see "Pick a rigid anchor by skinning the part").

Measured on the Chisa9 mod, shipped -> patched: the tie **7.89 -> 0.05** units, the coat's shoulders
(z 122-140) **3.84 -> 0.63** and **3.69 -> 0.62** over its two draws, with the share of weight skewed
past 6 units going **22.8% -> 1.2%** and **22.1% -> 1.1%**. Shirt, body and tacet mark are unchanged
and were already symmetric. **Still open and deliberately untouched:** the LOWER coat (z 70-112) is
skewed just as badly -- mean 3.84, 20.5% of its weight past 6 units -- and nothing in game has
complained about the skirt panels yet.

**One trap in measuring any of this, which cost the first two runs.** Chisa is past 256 merged
bones, so her true ids live in `BlendRemapVertexVG.buf` and `Blend.buf` holds **component-local**
8-bit indices. A tally that reads `Blend.buf` for such a character measures nothing -- it made the
coat appear to ride bones 0-11, which are component 0's window at her head -- while looking like a
perfectly ordinary result. `vgSymmetry.py` prefers the remap buffer and falls back to `Blend.buf`
only when there is none.

### A SOURCE PAST 256 BONES CARRIES THREE LINES THAT UNDO THE REMAP (2026-09-20)

WWMI gives a character whose merged skeleton is over 256 slots a **blend remap**: `Blend.buf`'s ids
are 8-bit and cannot address her bones, so the true 16-bit ids live in `BlendRemapVertexVG.buf`, and
at load `BlendRemapper.hlsl` writes a private per-component blend buffer while `SkeletonRemapper.hlsl`
gathers a private per-component skeleton. The mod's component section points its draw at that pair:

```
ResourceBlendBufferOverride = ref ResourceRemappedBlendBufferComponent3
ResourceMergedSkeletonOverride = ref ResourceRemappedSkeletonComponent3
ResourceExtraMergedSkeletonOverride = ref ResourceExtraRemappedSkeletonComponent3
```

Copied into a remapped section those three are not a stale binding, they are **an inverse of the
whole fix**. Read the two shaders rather than their names: `BlendRemapper` writes
`vb4 = reverse[trueId]` and `SkeletonRemapper` gathers `skeleton[j] = merged[forward[j]]`, and the
two maps are exact inverses -- so the pair hands the draw `merged[trueId]`, the **source's own**
merged index, against the TARGET's merged skeleton. Everything below the target's bone count lands on
an unrelated bone; everything above reads a slot no draw ever writes, which is zeros. And the
shared override list only takes the fix's own blend in its other branch:

```
if ResourceBlendBufferOverride === null
    vb4 = ResourceChisaParfaitRemapBlendBuffer      <- the fix's remapped blend
else
    vb4 = ref ResourceBlendBufferOverride           <- what the three lines select
```

In game (ChisaIdentity on ChisaParfait, 2026-09-20) that is a body smeared into a **downward drape**
under a perfectly correct head -- because a blend remap covers only the components that need one
(hers: 3, 4, 5), and the components without one take the correct path. The maintainer read it as
"a secondary jello body on top of ChisaParfait", and the parts that looked *intact* were the head,
face, hair and eyes rather than anything of the body.

**Two hours went into the wrong half of that report.** The smear is maroon, Chisa's accessory is the
only maroon thing she wears, so the accessory's vertex groups looked guilty -- 17 of its 28 map to
target `0` in the draft. They are inert: the draft's own comment says no vertex uses those bones
(`no vertex of Chisa uses this bone ... 0 is a placeholder`), and a tally of the written blend agrees
(`influences on target bone 0: 0 of 5790`). What settled it was **rendering the three predictions**
and comparing them to the screenshot, not reading the screenshot again:

| what to skin the mod's mesh with | what it predicts |
| --- | --- |
| the source's own merged skeleton, from her dump | the reference silhouette |
| the target's, through the remap | what the fix intends -- a clean figure, which is what proved the VG rows innocent |
| the target's at the SOURCE's raw indices, zeros past its bone count | what the three lines feed the draw |

Both skeletons can be rebuilt on disk: every draw's `vs-cb4` in a frame dump holds that component's
bones as 3 float4 rows, and WWMI's `SkeletonMerger` writes them into the merged skeleton at the
component's `vg_offset`, so `merged[vg_offset + i] = cb4[i]`. `wwmiDrawTable.py --json` says which
draw is which component. Skinning the same mesh under two skeletons and comparing **edge lengths**
is the cheap form of this and needs no picture: a component whose bones have real counterparts keeps
its edges (median stretch 1.00, p90 1.15 over every one of Chisa's), and one that does not, does not.

The fix is a `RegRemove` per slot section, matching the **`ref` form only** -- an object's graph
follows its `run =` lines, so an unfiltered edit also deletes the `= null` lines in the shared
cleanup list, which are worth keeping. `RegRemove` takes `{register: predicate or None}`; its
constructor accepts a bare list or set as well, and the fixer then reads that as a mapping and skips
the whole `.ini` with `dictionary update sequence element #0 has length 27` -- the length of the
first register NAME -- as its only explanation.

The check, which **fails against the build that shipped the bug** and passes after (Overview habit 34),
is `Tools/Misc/Diagnostics/wwmiCarriedOverrides.py <fixed folder>...`. Its quick form is

```bash
grep -n "Override = ref Resource" <mod>/mod.ini
```

but count it per SECTION, not per file: three of seven sections carried it, and a file-level
"contains it" reads the same before and after a fix that only got one of them. The script does that,
and three more things the grep cannot:

* **`= null` is the correct output, not a survivor.** The fix clears these lines by writing `null`,
  so a correct run has three of them per mod. Counting them reported *16 surviving override lines*
  over output that was entirely right.
* **the fix's own `if ResourceBlendBufferOverride === null` is a CONDITION.** Any pattern loose
  enough to catch `Override\s*=` reads its `==` as a value and fires on nearly every mod -- which
  reported 18 of 19 mods regressed when the real number was 4. The script matches the key exactly,
  after splitting on the first `=`, so the condition's key is `if ResourceBlendBufferOverride` and
  never collides.
* **a mod that binds no blend remap of its own answers nothing**, and says so rather than passing.

**Run it on every mod of the character, not on the identity mod.** The identity mod is the one mod
whose own sections carry no such line, so it has none to carry across and renders perfectly while
every real mod is broken -- which is how the regression of 2026-10-02 (`0682a3dc`, stepping over a
leading `ref` in a `removedRegs` prefix) survived its whole life. Re-checked afterwards, **4 of 19
real Chisa mods were still sitting on it**, decided purely by when each had last been fixed.

### ...AND REMAPPING **ONTO** ONE MEANS THE FIX HAS TO WRITE THAT PAIR ITSELF (2026-09-28)

The section above is the forward direction: the SOURCE is past 256 bones, and the cure is to strip
what the mod carried. `ChisaParfait -> Chisa` is the other way round, and it is not the mirror image
of it -- the TARGET is past 256 bones, so the fix's remapped `Blend.buf` cannot address the bones it
has just remapped onto. Chisa's merged skeleton is 420 slots; an 8-bit id silently wraps, and a bone
at 418 lands on 162.

So the fix writes all three buffers, beside its own blend:

| File | Holds |
| --- | --- |
| `<mod>RemapBlendRemapVertexVG.buf` | every vertex's FULL 16-bit target ids |
| `<mod>RemapBlendRemapForward.buf` | 512 `uint16`, local -> merged (`SkeletonRemapper` gathers through it) |
| `<mod>RemapBlendRemapReverse.buf` | 512 `uint16`, merged -> local (`BlendRemapper` rewrites the blend through it) |

**It does NOT bind them through the three `Resource*Override` lines the forward direction strips.**
An earlier revision of this section said it did; there is not one of those lines in any fixed
ChisaParfait mod (measured 2026-10-04). The fix wires the remapper itself, in a command list every
remapped section `run =`s:

```
[CommandListBlendRemapChisaRemapFix]
local $blendRemapReady
if !$blendRemapReady
    $\WWMIv1\custom_vertex_count = $mesh_vertex_count
    $\WWMIv1\weights_per_vertex_count = 8
    $\WWMIv1\blend_remap_id = 0
    cs-t34 = ref ResourceBlendRemapReverseBufferChisaRemapFix
    cs-t35 = ref ResourceBlendRemapVertexVGBufferChisaRemapFix
    ResourceRemappedBlendBufferRWChisaRemapFix = copy ResourceBlendNoStrideChisaRemapFix
    cs-u4 = ref ResourceRemappedBlendBufferRWChisaRemapFix
    run = CustomShader\WWMIv1\BlendRemapper
    ...
    $blendRemapReady = 1
endif
vb4 = ResourceRemappedBlendBufferChisaRemapFix
```

One remap over the whole mesh, built once per frame behind the `$blendRemapReady` guard. So the two
directions are not mirror images in their output either: the forward one REMOVES lines a mod wrote,
and this one ADDS a command list and calls it, leaving `Resource*Override` out of the picture
entirely.

**And the blend it writes holds LOCAL ids, not truncated merged ones.** WWMI Tools writes
`Blend.buf` as the merged id truncated to 8 bits; this fix writes `reverse[trueId]` -- the local id,
which is precisely what `BlendRemapper` recomputes into the private buffer, so the shader's write is
idempotent over it. Both forms are legal and the game cannot tell them apart *here*, but they are
not interchangeable in general: the truncated form is what a component with NO remap reads, so it is
safe unconditionally, while the local form is safe only while **every** remapped draw goes through
the remapper. All of them do, in every fixed ChisaParfait mod -- 8 of 8 drawing sections reach it.

`Tools/Misc/Diagnostics/wwmiCheckBlendRemap.py` used to assert the truncated form alone and so
**failed all four mods of a direction that is correct and confirmed in game** (100.0% of weighted
slots are the local id; 2.5-11.3% coincidentally match the truncated one as well, which is the kind
of partial agreement that reads like corruption). It accepts either now, names which it found, and
for the local form checks the coverage condition rather than taking it on trust. The fix that the
old message invited -- rewriting the blend as truncated ids -- would have been wrong.

### A COMPONENT'S `match_*` WINDOW IS THE GAME'S, AND ITS `drawindexed` IS THE MOD'S (2026-10-04)

The same tool's per-component branch failed `Chisa1` and `Chisa13` while passing `ChisaIdentity`,
and the cause is a distinction worth holding on to for any WWMI mod:

| line | addresses | identical across mods of a character? |
| --- | --- | --- |
| `match_first_index` / `match_index_count` | the **GAME's** index buffer -- which draw call 3DMigoto is matching | **yes** |
| `drawindexed = <count>, <first>, 0` | the **MOD's** own index buffer | no |

So slicing a mod's `Index.buf` with its `match_*` window reads an arbitrary set of vertices. The
game's component windows run to 287358 indices; `Chisa1` has 328074 and draws its component 3 at
offset **217983**, `Chisa13` has 845550 and draws it at **153387** and **254379**. All three
declare `match_first_index = 63894`.

**And `ChisaIdentity` could not have caught it**, for the same reason it could not catch the carried
overrides: the identity mod IS the game's model, so the game's windows happen to address its own
buffer, and its single `drawindexed = 108702, 63894, 0` is the match window exactly. Two separate
checks were blind in one session because the input they were exercised on is the one input where
the distinction collapses. **When a check reads a mod's buffers, run it on a real mod before
believing it.**

Two details that follow, both of which the fixed tool now handles: a component may carry **several**
draws, because an author splits it into toggled parts (`if $part_0 == 0`), and every toggle state
has to be right -- so take the union, not the first. And a draw the author **commented out** is not
a draw: `Chisa1`'s component 5 has only `;drawindexed = 7602, 319110, 0`, so it draws nothing, which
is reported rather than silently dropped -- a remap slot is the section's POSITION among those
selecting a resource, so omitting one shifts every slot after it.

The skeleton buffers have to be big enough too. A mod declares `array = 768` (256 bones x 3 rows),
sized for its OWN character; `WWMIFixerConfig::mergedSkeletonSlots` is what the fix declares instead,
and ChisaParfait -> Chisa sets it to `1536`. **The fix supplies its own skeleton sections at that
size rather than editing the mod's declaration** -- the same rule as everywhere else here, so the mod
installed on its own character is untouched and the undo has nothing outside the fix block to take
back. `legacySkeletonSections()` already did this for legacy mods and now runs for a past-256 target
as well, which is why the whole `.ini` half cost one condition rather than a new writer.

**Three things this got wrong before it was right, and the first is the general one.**

**ONE remap for the whole mesh, not one per component.** WWMI Tools writes a remap per component,
which is what the scheme exists for: it lets a mesh using more than 256 bones give each component a
set that fits. Copying that needs each component's VERTEX SET, and the two answers available at fix
time DISAGREE on a real mod -- the section's declared window (`match_first_index` /
`match_index_count`) against the mod's own toggled `drawindexed` ranges. Measured: **16433 of one
component's 83582 weighted slots landed on the wrong bone**, and a mod with a component it never
draws shifted every later remap index past the end. The union over the whole mesh has no such
ambiguity and is bounded by the ROW rather than hoped about -- this pair's names 182 distinct
targets against a remap's 256 entries, and 173-182 are used across the four mods in hand. A union
that does not fit is REFUSED, never truncated: a short remap sends every bone past the cut to local
0, which is a limb pinned to the root with nothing in the output to say so.

**The `.ini` is written BEFORE the buffers are**, so anything both of them name has to come from
something neither can change. Deriving the bone count from the mod's used bones and the `.ini`'s
from anything else is two answers to one question. Both read the vertex group ROW's distinct
targets; an entry no vertex reaches costs two bytes and is never gathered. It also makes the remap
identical across every mod of a pair, which is one fewer thing to be mod-dependent and wrong on the
mod nobody tested.

**And the decision has to be made before the per-section additions run.** `targetPast256_` was being
computed after them, so the sections were written and nothing ran them -- a fix that produces every
file, logs success, and has no effect. Found by reading the generated `.ini`, not by any counter. A
second one of the same shape: the remapped section still ran the MOD's own merge list, writing
Chisa's bone 269 into a 256-bone buffer, so the fix now removes `run = CommandListMergeSkeleton`
from it.

**The acceptance check is `Tools/Misc/Diagnostics/wwmiCheckBlendRemap.py`**, pointed at the fix's
own file names:

```bash
py -3 Tools/Misc/Diagnostics/wwmiCheckBlendRemap.py <fixed mod>... \
    --blend ChisaRemapBlend.buf --vertexVg ChisaRemapBlendRemapVertexVG.buf \
    --forward ChisaRemapBlendRemapForward.buf --reverse ChisaRemapBlendRemapReverse.buf
```

It runs both shaders' arithmetic over the written files and requires every weighted slot of every
vertex to round-trip. **Nothing weaker distinguishes a remap that is present from one that is
right**: all three buffers are the correct size whatever is in them, and a swapped reverse entry
moves one limb in game and changes nothing else. It is what caught the per-component version, which
passed on the identity mod -- the identity mod being the easy case again -- and failed on all three
real ones.

One trap in the checker itself, worth knowing before writing any tool that reads a mod's component
windows: keying them by component NUMBER lets a fixed mod's remapped section overwrite the
original's entry, so the tool reports the OTHER character's windows. Key on the section NAME.

**Its texture half is ONE edit where the forward direction needs five, and each of the other four
is absent for a measured reason (2026-09-28).** The reverse of a texture edit is not a texture edit:

| Forward (Chisa -> the skin) | Reverse | Why |
| --- | --- | --- |
| hair `ps-t5` repack | **repacked, with different constants** | both pack the map differently; her A is 0 over 99.4% of her islands where the skin's is 255 |
| sheen foil translation | **no edit, and no binding** | measured — see below |
| material mask repack | none | a mod of the skin already ships the skin's art, and Chisa reads the same band legend |
| accessory colour grade | none | that is Chisa's ribbon on a CLOTH shader; the skin's ribbon is her component 5, which lands on Chisa's slot 3, cloth to cloth |
| (the detail map) | none | her `R8_UNORM` `ps-t2` has no input on Chisa's shader — dropped by the absence of a plan row, not by an edit |

**The sheen is the one worth reading**, because "no edit" came out of a measurement rather than out
of not looking. Chisa's sheen is one matcap at four sharpnesses in RGBA; the skin's is holographic
foil in RGB with a matcap in ALPHA. Both are matcaps, so they are indexed the same way whatever
mesh they sit on — the one case where correlating two characters' textures per texel means
anything. The skin's LOWER sheen alpha **is** Chisa's own matcap (r = +0.984 against her sharpest,
falling monotonically to +0.757 against her blurriest), so binding it hands her back one profile and
destroys three; her BODY sheen alpha is a different matcap (r = +0.109), so binding that is the
"pearly white shirt" bug pointing the other way; and every foil RGB channel correlates |r| <= 0.21
with everything of Chisa's, being colour her shader cannot read. A matcap is view-indexed, so
leaving the register to the game is safe — the one condition under which leaving a register alone is
safe at all.

The method, and the two mistakes it is built to avoid, are in
[Texture Editing](../TextureEditing/CLAUDE.md)'s "DESIGNING A REPACK: three measurements, in this
order". And `frontHairNormal` needs nothing: the two download folders hold it byte-identically, as
they do `frontHairMask` — the same asset on both characters is the one case that is free.

### Its AUDIT GATE found five things, and the two worst were in what the config did NOT say (2026-09-28)

Both halves of the gate earned their keep, and in different ways.

**Half one — every lesson, against this config.** A read-only subagent given this file, the Overview
habits, both directions' configs and the template's doc comments produced a numbered COVERED / NOT
COVERED list. **The highest-value question it asked was simply "which fields does the FORWARD
direction set that this one does not"** — a one-line grep, and seven of the eight it returned were
real:

| field | what taking the default meant |
| --- | --- |
| `hiddenObjs`, `zeroShapeKeyStream` | **the fix commented out 53 lines of the mod's OWN text**, its shape-key overrides among them — so a ChisaParfait mod fixed for Chisa was broken on ChisaParfait too. The forward direction turns both off with a nine-line comment saying exactly this; the reverse had never been given it. Now 0 lines. |
| `flatLeftToGame` | the hair masks were in neither flat set, switching off two protections. The comment justifying that reasoned about the DOWNLOAD's structure, and both rules operate on the MOD's candidate file. |
| `extraPassRegs` | **the config's own comment promised it and no assignment existed.** Fixed, and the measurement is its own section below. |
| `sharedMeshes`, `anchorChains` | both measured, and both correctly absent — the section after next. |
| `sourceVgMaps`, `createdTextures` | safe-by-design: the template REFUSES a pre-merged-skeleton mod rather than mis-remapping one, and Chisa's shader reads one input fewer than the skin's, so there is no register to invent a neutral for. |

Two lessons about the method itself. **"Does a comment say it is handled" is not the question; "is
the field assigned" is** — `extraPassRegs` had a paragraph describing what goes in it and no
`config.extraPassRegs =` anywhere in the file. And a subagent's report is a first pass: every claim
was re-checked by grep or by measurement before anything changed, and the hair-mask one turned out
to be right for a reason different from the one given.

**Half two — every mod a person COULD make.** ChisaParfait has three mods on the internet, so most
shapes had to be built: `Tools/Misc/Prototypes/chisaParfaitSynth.py` makes six from the identity —
a missing component, `ib = null`, a texture-only `tex.ini`, a `DISABLED*` variant with a stale hash,
a mod-manager-packaged mod, and one binding through RabbitFX. **Measure what the real mods already
cover before building anything** (`modAxes.py`'s shape), or the synthetic ones duplicate what is
tested and miss what is not. A 16-bit index buffer is the one axis deliberately skipped: a WWMI
index buffer is `R32_UINT` and this mesh is 280k+ indices, so the shape is unreachable rather than
untested.

**The packaged one found a bug, and it was mine.** `blendFixedFile()` built the generated blend's
name from the CHARACTER (`Meshes/<Mod>RemapBlend.buf`) while the resource machinery names it from
the MOD's own file. For an ordinary mod those agree; for a mod whose buffers are GUIDs under an
`.assets` extension they do not, so the `.ini` named a file that was not there — 2 of 88 references
dangling, both of them the blend, which every draw needs. In game that is the 2026-09-25 symptom: a
packaged mod rendering nothing but its weapon. **Ask for a generated name, never reconstruct it.**

Two things the synthetic mods proved RIGHT, which is also worth recording: a texture-only `tex.ini`
carries its recolour over (the mesh file reads its siblings' `this =`, and the tinted diffuse is
what the fix binds — md5-checked against the download, so it is not the fallback), and `ib = null`
is treated as a hidden object rather than a missing one, so it triggers no download.

The runner is `synthRun.py`'s shape: fix, fix AGAIN, undo, and compare the file set after each pass
— three of the gate's checks that only mean something together.

### FILLING `extraPassRegs`: only a `sets` line is evidence, and a MERGED slot needs a third column (2026-09-28)

The gap the audit found, closed. Worth reading as the worked example of the field, because the
answer is not "every pass the target draws the slot on" — it is a three-way split, and two of the
three kinds need **no** row.

**Do not build this from a draw table.** The first attempt did, picking each slot's main pass as
"the one binding the most registers" — which is the inherited-vs-set trap that cost a yellow kimono,
in a new costume. `wwmiPassLayout.py --against <the other character's dump>` is the tool: it marks a
register the draw SETS, one it INHERITED (`~`), and one left standing by a draw that appears in BOTH
dumps (`!`, something in the scene that is neither character). Two practical notes: leave slot 0's
`--starts 0` out of the argument list or every UI quad in the frame comes back, and take that slot
by its index COUNT instead.

Chisa's extra passes, measured:

| kind | passes | row? |
| --- | --- | --- |
| **sets one register, to that slot's own ART** | `21176cf68a65ab7a` sets `ps-t0` to the slot's DIFFUSE on slots 0, 1, 3 and 4 | **yes** — the main pass takes the diffuse at `ps-t1` (hair) or `ps-t2` (clothing), so without a row this pass draws the mod's mesh with the target's diffuse |
| **sets one register, to a GLOBAL** | `320a753b019eff67` (slot 2, `ps-t1`), `92ca4bd985fe6887` (slot 6, `ps-t0`/`ps-t1`) — a flat grey and a green ramp, in no role of either character | no: an outline pass reading a lookup. Binding the mod's art there would be wrong, not missing |
| **sets nothing** | `94d9d5e981938d52`, `32414b557630d98d`, `259b766b59f72419`, `50f2ed8061f3d351`, `f1ba4fec4b21dd8b` | no: every register inherited, so whatever the preceding draw left stands — which for a fixed mod is the fix's own binding |

**And a merged target slot needed a template change.** `extraPassRegs` is keyed by TARGET slot,
which is right until two sources merge onto one: "the diffuse at `ps-t0`" is then a different file
per source, and the role lookup falls back to a component-agnostic one, so either role resolves for
either section. Two bindings on one register in one list means the last wins, silently, for the
source it does not belong to. `Binding::srcComponent` (default `-1`, every source — so no config
written before this moves) limits a binding to one source, the same shape as GI's `TexEdit::srcObj`
and for the same reason: **a merge is the one case a target-keyed table cannot express.** Chisa has
two such slots, her upper body sharing with the skin's frilled panel and her lower with the hip prop.

Acceptance: 706 files byte-identical across the corpus with only the four ChisaParfait `.ini`
changed; every Chisa and Sanhua folder identical, proving the new field's default; 8 `TexturesPass`
lists where the previous build had **0**; and each one resolved to the right file — component 5
bound the panel's own diffuse and component 7 the prop's, not their slot-mates'.

### SEEN IN GAME (2026-09-28): three mods, and every part this session touched renders right

The first in-game round for `ChisaParfait -> Chisa`, on the identity mod, `ChisaParfait1` and
`ChisaParfait3`. **No defect found** — which after seven rounds on the forward direction is worth
saying plainly rather than hedging.

What was checked, and what each answers:

| looked at | what it would have shown |
| --- | --- |
| the whole figure at rest, front / side / back | a drape or "jello" body — the blend remap onto a past-256-bone target |
| running (WASD), mid-stride | a part left behind, or swinging on the wrong bones |
| skin, close | the red translucent stain — the material mask packed wrong |
| hair and beret, close | magenta blotches — the `ps-t5` repack, and the register left to the game |
| the face, front | white cheek spots, a blank face, or a mask bound as a diffuse |
| the frilled skirt and the belt pouch | the two parts Chisa has no counterpart for |

All clean. The braids hang and swing symmetrically, the skirt and pouch stay where their author put
them, the skin is the right colour, and the face is correct on the mod whose face the fix
**downloads**.

**That last one settles an open question the right way round.** `ChisaParfait1` is the older export
whose `090e5fe5` could not be identified on hash-level evidence, so the fix falls back to
downloading the game's face for it. The guess-from-appearance answer was refused; in game the
downloaded face renders correctly, so refusing cost nothing and a wrong guess would have put a
coded mask where a face goes.

**And the non-Latin mod closed the loop on the session's first bug.** `ChisaParfait3`'s `.ini` is
`mod-自动生成.ini`; its generated copy came out as `mod-自动生成RemapFix1.ini` — the real name, not
the mojibake one — and the undo removed it completely, in the maintainer's own folder rather than a
scratch copy.

Two mechanics worth knowing for the next WuWa round. WWMI's `d3d11_log.txt` is **off** here (0.0 MB),
so `reload --mod` can report nothing and says so (`NOTHING WAS CHECKED`) rather than passing — the
picture is the instrument, not the log. And `crop` takes **view** coordinates, not the full-res ones
the screenshot line prints; a crop in full-res numbers lands somewhere else entirely and looks like
a rendering fault.

Not done: `ChisaParfait2`, and a timed series over a longer animation. `mods WWMI restore` was run
and all four folders are leftover-free.

### A CHARACTER'S OLDER TEXTURE HASHES, and the mod that has none of today's (2026-09-28)

`WWMIFixerConfig::roles` is written from ONE generation of a character's textures, and WuWa rehashes
a texture between game versions, so **a mod exported at an older patch names hashes the config does
not know** — every role of it falls through to the register map, and failing that downloads the
GAME's texture over the mod's own art. That is the first of the seven 2026-09-25 findings, and
`WWMIFixer`'s `roleOfHash` asks the LIBRARY first for exactly this reason.

The library only helps if the rows are there. ChisaParfait had four rows in `HashData` (`vb0`, `cb4`
and the two shape keys) and no texture rows at all, so that lookup was inert in this direction.
Measured: of her three mods on the internet, **ChisaParfait1 is such an export — 19 of its 19
texture hashes were unknown to the config.**

`Tools/Misc/Diagnostics/wwmiHashHistory.py` (was `chisaHashHistory.py`, generalised) derives the
history from the mods, on hash-level evidence only. Ten of the nineteen came back, each a file the
mod ships UNMODIFIED whose pixels correlate ≥ 0.998 with the current texture of that role, with the
role's component named in the file's own `Components-<list>`. They are filed.

**Three things worth carrying to the next pair.**

*Filing them changed no output, and that is not a reason to skip it.* The corpus regression is
byte-identical: those ten were already being resolved by `textureThumbprints`, the 16x16 pixel
identity. The hash path matters for what a thumbprint cannot catch — a **repainted** texture under
an old hash, which correlates with nothing. It is a second, cheaper, independent route to the same
answer, and the mod that needs it is the one nobody has yet.

*What the rule refuses to identify is as important as what it takes.* Eight hashes remain unknown,
and the one that matters is `090e5fe5` — ChisaParfait1's only component-2 file, so it is her face,
and the fix downloads BOTH face roles over it today. Its channel structure says picture rather than
coded mask, which would make it the diffuse; its correlation against the current faceDiffuse is
**0.211, against the faceMask 0.184**, so the measurement does not discriminate at all. It is a
heavy repaint. **Not filed** — guessing from the picture is what the tool's own header warns
against, and a wrong guess puts a mask where a face goes, which is worse than today's vanilla face.
A frame dump of that mod settles it, and the in-game step produces one anyway.

*Her CURRENT hashes are deliberately not filed either.* They already resolve through `config.roles`,
and putting a character's live texture hashes in `HashData` also makes them REMAPPABLE, which is a
behaviour change this pair has no need of.

**And check the other direction's evidence file for staleness while you are there.** Regenerating
Chisa's to prove the refactor faithful found her committed lineage **26 hashes behind** — nothing
missing and no role changed, purely new ones, because her mod corpus grew after it was written. Her
`HashData` rows are that far behind too. Not filed here: that is the forward direction's data, it is
confirmed in game, and the command to reproduce it is in the tool's own help.

### `sharedMeshes` and `anchorChains`: both measured, both correctly EMPTY (2026-09-28)

The other two fields the forward direction sets and the reverse does not. Neither is an omission,
and the reasons are different — and the second is a limit of the template rather than of the config,
which is worth knowing before the next pair.

**`sharedMeshes` — nothing to rebind.** Both characters draw `b00403dc`, the hair ribbon, and the
forward gives it three passes. Measured on both dumps with `wwmiPassLayout.py`, the pass that SETS
that mesh's whole register set (`9e7d8aea36ff99e6`) binds **byte-identical textures on the two
characters**, and so do the registers the other three passes set (`c7c8e963`, `90adf0cf`). Every
difference between the two characters on that mesh is in a register the pass INHERITED from the
preceding hair or panel draw — which the fix already controls through the slot lists. So there is
nothing for a `sharedMeshes` row to correct. (The forward's rows bind at registers those passes
inherit rather than set; that direction is confirmed in game and was not touched, but it is the
first thing to re-read if its ribbon ever misbehaves again.)

**`anchorChains` — the field's precondition does not hold, and using it anyway would weld the
torso.** `wwmiAnchorSearch.py` names target bone 3 for both of the skin's extra parts.

*(Its `TODAY` line also reported the hip prop 67 units out at x0.56 and the frilled panel 70 out at
x2.17, and those numbers were briefly written up here and in `remapGrading.rst` as a defect. They
are not: the control — the same search on her UPPER BODY, which renders correctly — reports x2.37
and 54.1 away, worse on the part that is right. The line compares rest vertices against a POSED
skeleton, so everything "stretches"; it is a comparison between candidates, never a verdict. Run it
on a part you know is fine before reading any absolute figure as a defect.)*

But `AnchorChains` remaps every member to whatever the ROOT maps to, and **its key space is the
source skeleton globally, not per component.** The field's two worked examples are parts with bones
of their OWN — Chisa's fox mask, her back skirt panel. These are not: measured by
`Tools/Misc/Diagnostics/anchorSafety.py`, **100% of the hip prop's weight and 81.3% of the panel's
sits on bones the upper or lower body also uses.** A chain over them pins those bones in the BODY
too, which is a welded torso and legs — silently, and totally.

So the honest verdict is no row: both parts ride the body's own bones, so they follow the body, and
an anchor is not available to them. **Check the precondition before reaching for this field** —
nothing in the template does, and the failure mode is not subtle.

### TWO SKINS OF ONE CHARACTER CAN PACK THEIR MATERIAL MASK DIFFERENTLY (2026-09-20)

Binding the mod's own mask on the target's draw is not automatically right, even when the mod ships
one and the role is correct. Chisa's clothing shader takes a **BC1** mask of flat material codes and
marks bare skin with **R = 255**; ChisaParfait's takes a **BC3** one and marks bare skin with
**R = 0**, cloth with R = 255. Her mask therefore tells the skin's shader that 97% of her jacket,
blouse and skirt is flesh, and the whole body renders under a translucent subsurface red with the
right pictures showing through it -- the Sanhua "cloth shaded as skin" symptom arriving from the
opposite direction, and the reason that triage row needs a second half.

**Ask the diffuse which value means skin; do not read it off the mask.** For each candidate region
of a mask, take the mean colour of the diffuse underneath and how flesh-like it is. It is decisive
in one run and it needs no game:

| | R >= 128 | R < 128 |
| --- | --- | --- |
| Chisa upper | 2.7% of the atlas, **99.2% flesh** | 97.3%, 0.4% |
| Chisa lower | 41.1% (her bare legs), **79.7% flesh** | 58.9%, 0.6% |
| ChisaParfait upper | 93.9%, 52% | 6.1%, **87.8% flesh** |
| ChisaParfait lower | 75.9%, 43% | 24.1%, **68.8% flesh** |

A skin whose outfit is pale pink scores "flesh-like" on cloth too, so read the two columns against
each other rather than against a threshold. The channel histograms say the same thing faster: a
channel that is one value over 85-97% of an atlas is that shader's DEFAULT, and the two defaults
here disagree on every channel (Chisa `R 0 / G 102 / B 0 / A 255`, the skin `R 255 / G 0 / B 126 /
A 0` -- and her A is thin outlines, which BC1 cannot carry at all, so the mod hands it 255
everywhere).

The fix writes a repacked file (`<Role><Target>RemapTex.dds`, `RemapTex` so the undo deletes it) and
binds that instead of the mod's: the target's own cloth code everywhere, her skin value in R where
the source's mask marks skin, and her defaults in the other three channels -- the source's are a
different shader's and mean nothing on this draw. `MaskTranslations` in the prototype names the
roles this happens to; only the two clothing slots need it here, because the hair, face, eye and
accessory passes are the SAME pixel shader on both skins.

**Read the DXGI format of every planned role on both sides before writing the plan.** The formats
are in a dump's `deduped/<hash>-<FORMAT>.dds` names, and they carry two different facts: which role
a texture is (`BC7_UNORM` normal, `BC1`/`BC3` mask, `BC7_UNORM_SRGB` diffuse), and -- when the two
sides differ, as BC1 against BC3 does -- that the shader underneath is not the same one. The skin's
clothing pass also takes an **extra `R8_UNORM` outline map at `ps-t2`** that Chisa's has no input
for, which is what shifts her `742c5c7b / 7a9915c5 / 30bf03f4` triple from t3-t5 to the skin's
t4-t6. It is left bound to the skin's own, and is the next suspect if outlines look wrong.

### A REGISTER THE TARGET'S SHADER READS AND THE SOURCE'S DOES NOT (2026-09-20)

The two skins' clothing passes are different pixel shaders, and the skin's takes one input more:
Chisa binds normal / mask / diffuse at `ps-t0` / `t1` / `t2`, and ChisaParfait inserts an
`R8_UNORM` map at **`ps-t2`** and shifts the rest down one -- the same shift that moves the diffuse
to `ps-t3`, which the plan already knew about. A remapped section binds what the plan names and
leaves the rest to the game, so the skin's own map stayed bound at a register the mod has nothing
for, and its values landed at the mod's UVs. In game: a translucent hue over the clothing slots
that survives a mask repack, a geometry fix and everything else, because none of those is what
paints it.

**It reads like a near-black texture and is not one.** Measured over her two:

```
b8ea376b (slot 3): mean 3.20  median 4.0  p90 4.0  max 82  share > 8: 1.33%
15ce7b3b (slot 4): mean 3.11  median 2.0  p90 4.0  max 82  share > 8: 1.53%
```

Values of 2, 4 and 82 out of 255 are a small-integer **code** per pixel, not a brightness. That is
the whole reason it matters: 4 where 0 belongs is a different material, not a slightly darker one.
The measurement was made to rule the register OUT -- if the map were as black as it looks, binding
a flat `0` could not have changed anything -- and it ruled it in instead.

The fix binds a flat neutral there (`NeutralBindings` in the prototype, a solid `.dds` the fix
writes as `<Name><Target>RemapTex.dds` so the undo takes it back). `0` is the neutral code, which
is what the bisect's flat green supplied in `.r`.

**What is worth copying is the bisect, not the answer.** Four in-game rounds, and the reasoning
that felt strongest was wrong twice:

| round | bound flat | result | learned |
| --- | --- | --- | --- |
| 1 | every unplanned register, both slots | clean | some register of the set paints it |
| 2 | `3:ps-t4`, `4:ps-t5` | both red | NOT the bright red 742c5c7b, the obvious suspect |
| 3 | `3:{t2,t5,t6}`, `4:{t2,t4,t6}` | both clean | every culprit is in those three |
| 4 | `3:ps-t2`, `4:ps-t2` | both clean | `ps-t2` alone, on both |

Two things make that sound. **Binding more can only help**, so a subset that comes back clean
contains every culprit and one that comes back red means at least one sits outside it -- which is
what lets a subset test halve the search even when several registers might contribute. And **the
two slots are independent**, so each round tests a different hypothesis on each and gets two
answers per launch; they bind different textures at the same register, so the culprit genuinely
could have differed between them.

`--probe [SPEC]` is that instrument: with no argument it flattens every unplanned register of the
clothing slots, and `--probe 3:ps-t4,4:ps-t5` narrows it. A probe build is also **gaudy on sight**,
which is worth as much as the bisect -- twice in this session a build never reached the mod folder
and the screenshot that came back was of the previous one. See Overview's habit 34's neighbour:
**a diagnostic that cannot be confused with the thing it is diagnosing is the first thing to
build.**

### ANYTHING A FIX HIDES IN THE MOD'S OWN TEXT CHANGES THE MOD ON ITS OWN CHARACTER (2026-09-20)

The report was **"both the original mod and the remap became spaghetti"**, which is worth reading
twice: the remapped sections are keyed on the TARGET's hashes and cannot touch the source's draws,
so anything wrong with BOTH is something the fix did to the mod's own half of the `.ini`.

There was exactly one such thing, and it was the default. `--shapeKeys hide` comments out the mod's
own shape-key sections, which was adopted from the maintainer's working hand remap (shape keys off)
and had only ever been run on identity mods, whose shape-key data is the character's own. A real
mod's pipeline is not decoration -- this one carries 60791 shape-key vertices of 114213 -- and it
is the source's as much as the target's.

**And it hid HALF the pipeline, which is worse than hiding all of it.** The list named the loader,
the multiplier and their two callbacks -- everything that FILLS the shape-key buffers -- and not
`CommandListApplyShapeKeys`, which ADDS those buffers to every vertex position and stayed wired
into the mod's own draw. So the applier ran over buffers nothing had filled, on the original and
the remap alike.

Two rules out of it:

- **A list of sections to disable is a list of a PIPELINE, and a pipeline has to be cut at its
  ends.** Grep what the sections you are hiding are called BY, and what they call.
- **The remapped draws answer the shape-key problem their own way** -- each binds a zero offset
  stream at `vb6` (see the Sanhua notes) -- so hiding the mod's pipeline buys the remap nothing and
  costs the original everything. `leave` is the default now. The acceptance is that it changes the
  output in exactly one way: `hide` and `leave` differ on 100 lines of that mod's file, every one
  of them a `RemapFixHideOrig` marker on the mod's own text, and nothing inside the remap block
  moves.

<br>

### A PASS IS A REGISTER LAYOUT, AND ONLY THE DRAW THAT SETS IT SAYS WHAT IT IS (2026-09-20)

`wwmiDrawTable.py` carries bindings forward the way the device does, which is right for "what was
bound when this drew" and wrong for "what this shader reads". A slot is drawn several times a
frame, and usually **one** of those draws issues a full `PSSetShaderResources` while the others set
`ps-t0` and inherit the rest. In the carried-forward table all of them look fully bound, so one
slot reads as several different layouts -- and mirroring one of the inherited ones onto the target
mirrors *another component's leftover state*.

Measured on ChisaParfait's slot 5: of its four draws, `87825a9a` sets `ps-t0`..`ps-t7`, `3df800c3`
sets `ps-t0` (a 1x1 black), and the other two set nothing at all. And on Chisa herself that whole
slot is drawn ONCE, by a hair shader that sets her diffuse at `ps-t0` and inherits the front hair's
mask, normal, sheen ramp and matcap for everything else -- so "the bindings the source makes" for
her ribbon are, literally, another object's.

**And two shaders of one game need not agree about the order.** Classify each bound texture by its
PIXELS -- a normal map is `(R, G, B = 0)` around 127, a material mask is coded (R high, G low,
B ~126, A 0), a detail map is near black, a matcap is small -- and the layouts fall out:

| pass | ps-t0 | ps-t1 | ps-t2 | ps-t3 | ps-t5 |
| --- | --- | --- | --- | --- | --- |
| `a99f09b6` lower body | **normal** | mask | detail | diffuse | matcap |
| `3311e8a5` upper body | **normal** | mask | detail | diffuse | matcap |
| `87825a9a` slot 5 | **detail** | mask | **normal** | diffuse | matcap |

The slot 5 pass is the clothing layout with `ps-t0` and `ps-t2` **exchanged**. A config written
from its neighbours put the ribbon's diffuse on the detail slot, the front hair's diffuse on the
mask slot and the ribbon's own normal map on the MATCAP slot, and the symptom -- right colour,
no relief, no sheen -- is not one any of those three would suggest on its own.
`Tools/Misc/Diagnostics/wwmiPassLayout.py` prints both halves.

<br>

### A TEXTURE'S NAME MAY LIST SEVERAL COMPONENTS, AND CHROMA BREAKS THE TIE (2026-09-20)

WWMI's `Components-<N> t=<hash>.dds` is usually one number and is sometimes a list --
`Components-1-2 t=23b680fe.dds`, a file serving both the hair and the face. Skipping a name that is
not a single number cost a round in game: a Hanabi mod's own hair diffuse is called exactly that,
went unplaced, and the hair drew with Chisa's downloaded atlas at the mod's UVs -- warm patches
over black hair, with every other part right.

A list leaves a choice between that many roles of the same kind, and **brightness cannot make it,
because a repaint is exactly what changes brightness.** The differences BETWEEN the channels
survive a recolour much better than their level, and the source's own texture for each candidate is
sitting in the download folder to compare against:

```
the unplaced file             chroma  R-G   1.1   G-B  -0.6
  against Chisa's hairDiffuse         R-G   1.8   G-B  -1.5     distance   1.6
  against Chisa's faceDiffuse         R-G  37.9   G-B   6.6     distance  44.0
```

Take the nearest only when it is a CLEAR winner -- nearer than half the runner-up and near in
absolute terms -- and otherwise leave the file unplaced. A role guessed onto the wrong body part is
worse than a download: the download is at least the right art in the right place.

<br>

### THE MASK'S GREEN CHANNEL IS HOW SHINY THE SURFACE IS (2026-09-20)

The WuWa material mask is not a small set of material ids: R and G both vary continuously (its
dominant buckets on one atlas are `(224, 0, 120, 0)` at 13%, `(248, 0, 120, 0)` at 5%, and a long
tail). Plotting G over each atlas says what G is -- **zero across flat fabric and high along every
lace edge, ribbon trim and pleat highlight**. ChisaParfait's two body atlases are 3.2% and 6.1%
above G 64; her slot 5, the frilled and beribboned one, is 29.4%.

So the flat mask a fix invents for a role the source has no file for must not be the plain cloth
code: `TargetMaskCloth`, with G = 0, tells the shader the part is the mattest cloth on the model.
Take the medians of the target's OWN pixels of that kind instead -- for Chisa's ribbon, the 1.2M
pixels of the skin's slot 5 mask with G > 64, which give `(222, 90, 126, 0)`.

<br>

### A SHADER FAMILY IS A COLOUR GRADE, AND ITS AMBIENT IS THE FLOOR A GRADE CANNOT REACH (2026-09-20)

When the source draws a part on one shader family and the target has nowhere to draw it but
another, the two render the same texture differently and **no binding can change that**. Measure it
by reading both sides against the SAME texture -- the diffuse sampled at that component's own
vertices -- rather than against each other:

```
the accessory diffuse at the ribbon's vertices   (148, 65, 68)
Chisa's HAIR shader renders it                   (132, 45, 45)  = the texture x (0.89, 0.69, 0.66)
the skin's CLOTH shader renders it               (171, 73, 78)  = the texture x (1.16, 1.12, 1.15)
```

Hers darkens and deepens; the cloth one is a near-flat brightness gain. That difference is what a
report of "less metallic and dark red" is about, and it does not move when registers do.

**Put it back in the texture.** `ColourGrades` in the Chisa prototype is a role-keyed per-channel
gain -- the ratio of the two responses -- written as `<Role><Target>RemapTex.dds` beside the mask
repacks and bound in its place; the GI side has been doing this since `DarkDiffuse`. Two things
about writing one:

- **the corrected copy must carry the sRGB bit.** The accessory diffuse is `BC7_UNORM_SRGB`, and an
  untagged copy is sampled as linear -- brighter and flatter, undoing the correction and then some.
- **check a statistic you did NOT fit.** The gain was fitted on the median RGB; the graded
  texture's SATURATION then came out 0.658 against the base render's 0.659, which is what says the
  model is a shader response rather than a curve through two points.

**And know where it stops.** With two texture points -- the same mod fixed with the plain diffuse
and with the graded one -- the cloth shader's response splits in linear light into a gain and an
**additive ambient**, and that ambient is a floor no texture edit can go under:

```
          gain   ambient        the base's ribbon    a texture that would reach it
   R      1.28   sRGB 51.6      132                  111
   G      0.87   sRGB 43.9       45                   13
   B      0.84   sRGB 50.2       45                  BLACK, and still too bright
```

The base's ribbon renders at or below that floor, so the last 11 of green and 15 of blue are not
available. Measured after grading: `part / hair` **1.56** against the base's **1.56**, R 135
against 132, and saturation 0.585 against 0.659. That is the ceiling of drawing a hair-shaded part
through a cloth shader, and the only way past it is routing the component through one of the
target's HAIR slots, which merges it into a hair draw.

<br>

### WuWa: choosing test mods by structural axis (2026-09-19)

Five Sanhua mods cover every axis the fix has met, and each axis was a bug before it was a row here.
Test a change against all five (`abWWMI.py` per mod, before and after -- Overview habit 56), and when
the maintainer reports a new mod, ask first which axis it sits on the other side of:

| mod (where it was on 2026-09-19) | what only it exercises |
| --- | --- |
| the identity mod (`WWMI/SanhuaIdentity`) | every texture bound, every bone used, every band -- the baseline every other mod differs from |
| the succubus mod (`WWMI/Sanhua4`) | a plain export: `t=<hash>` file names, one file per hash, own masks |
| the frost mod (`WWMI/Sanhua2/sanhua-frost-final`) | draws inside `if` toggles; files named `Component3.dds` with no hash (roles from the `TextureOverrideTexture` sections); ONE file declared under TWO hashes; leftover vanilla textures in the folder that a wrong rule falls back to |
| the RabbitFX cloak (`WWMI/Sanhua3/...`) | LOD0/1/2 folders; textures declared in a PARENT's namespaced `.ini`; 19 files the thumbprints place; RabbitFX resources by name |
| the red camellia (`WWMI/Mods/Sanhua5/sanhua_redcamellia`) | one atlas serving two components (two hashes per file, different roles); NO bodice or skirt mask; a RabbitFX call inside the draw section; `ps-t17` the library never reads |

The maintainer moves these between `WWMI/Mods` (the live folder) and its parent all the time --
three of the five changed folders during one session. `find <WWMI> -maxdepth 3 -iname "<name>*"`
before trusting any path written down, this table included.

### The next WuWa pair: what a config needs, and how the loop runs (2026-09-19)

A new WuWa character is a `WWMIFixerConfig` in `IniFixData/<Name>/<Name>Fixer.cpp` plus a
`WWMIParserConfig`, and every field below was learned from a mod that lacked it. In the order to
fill them, with where each comes from:

1. **The target's passes per slot** (`slotPasses`) from a frame analysis of the SKIN in game, read
   with `Tools/Misc/Diagnostics/wwmiDrawTable.py`: a LIST per slot, because the hair slots draw on
   several shaders and the bangs are one of them.
2. **The plan** (source component -> target slot + registers) by SHADER FAMILY of the passes, never by
   bones: under a merged skeleton the bones say nothing. The registers per slot come from the same
   dump; the eye pass has its own layout.
3. **The roles by hash** (`roles`) for the CURRENT hashes off the dump AND every older hash the
   community maps and `Data/Mod Downloads/WuWa/<Name>/<Name>HashLineage.json` know -- mods carry
   whatever version their author exported from. **And the LIVE ones** (2026-10-05): the hashes the
   game binds with texture quality on Ultra High, which differ from the asset repo's. Read them off a
   frame dump of the character menu, put them in `roles` too, and write
   `<Name>LiveHashes.json` (asset -> live) for `wwmiTextureFix.py --live`. File the OLDER generations
   in `HashData` (ChisaParfait's and Sanhua's shape: older only, never current or live, which would
   make them remappable).
4. **The thumbprints** (`textureThumbprints`, `Tools/Misc/Diagnostics/wwmiTextureThumbs.py` over the
   download folder) for files no hash names, and **`registerRoles`** for files a mod binds by
   register or by RabbitFX name (`Resource\RabbitFX\Diffuse` / `Lightmap` / `Normalmap`; Lightmap
   is the mask on both characters so far). `typeRoles` (`Component<N>_<Type>.dds`) **no longer
   assigns a role** since 2026-09-29: a mod whose only evidence was the file NAME lost those
   textures to game downloads (Sanhua3's hair, 2026-10-05). It only says which component a role
   belongs to.
5. **The created textures** (`createdTextures`: the skin mask code measured off the TARGET's mask,
   `(255, 77, 0)` for the Exorcist -- measure it, the legends differ per skin).
6. **The fallbacks** (`fallbackTextures` + `downloadCharFolder` / `downloadVersionFolder` /
   `downloadPrefix`): one entry per planned role, the SOURCE's hash, minus the roles whose hash both
   skins bind. This needs the source's download folder committed and on `master`, since the files are
   fetched from there at run time.
7. **The labels** (`sourceLabels` / `targetLabels`) -- they are what the per-slot table and the hide
   sections say, so a wrong one misleads the next reader.

Then the loop, which differs from the GI one in three mechanics:

- **The launcher is `WWMI/Mods/FixRaidenBoss7.py`** (the maintainer moved it there), run from that
  folder as `py -3 FixRaidenBoss7.py -s <folder under Mods>`; it exits 255 from the ENTER prompt when
  stdin is closed, which is not a failure. `-u` undoes.
- **AND IT LOADS `AG_REMAP_REPO` OR THE MAIN CHECKOUT -- NEVER YOUR WORKTREE (2026-09-26).** Its
  fallback is hard-coded to `Repos\Anime-Game-Remap`, and `Tools/APIBuilder`'s build copies the
  `core.*.pyd` into the package of **whichever checkout it was run from**. So an agent working in a
  worktree builds there, sets `AG_REMAP_REPO` to point at it "for convenience", and from that moment
  every check it runs is about a binary the maintainer's own command cannot load. Measured the day it
  happened: the worktree's `.pyd` was 21:48 and the main checkout's was **13:44** -- eight hours and
  three fixes stale -- while a full corpus regression, a 24-folder sweep and a prototype A/B all
  passed, because all three had the override set. The maintainer's report was simply *"I ran
  `py -3 FixRaidenBoss7.py -s Chisa1` and still see the issue"*, and they were right.

  Both checkouts sat at the same COMMIT throughout, so nothing in `git status` or a diff could show
  it; only the compiled artifact was behind. **The check is the file's mtime, not the branch.**

  Two rules out of it. **Verify with the command the maintainer actually types**, not a
  parameterised variant of it -- in a harness that means `env = {k: v for k, v in os.environ.items()
  if k != "AG_REMAP_REPO"}` rather than setting it. And when a remap is ready to be looked at,
  **install the build into the checkout the launcher defaults to** (copy the `.pyd` across and stamp
  its mtime, or build there); a worktree build is for your own loop, not for theirs. This is habit
  64's "the fixed mod tells you which SCRIPT ran" arriving from the other direction: not their stale
  copy, but your own convenience flag.
- **The prototype's copy beside the mods, `WWMI/Mods/sanhuaExorcistFix.py`, is what the maintainer
  runs, and it is LF where the repo's is CRLF.** Every change to `Tools/Misc/Prototypes/
  sanhuaExorcistFix.py` is re-copied there with the line endings converted, or the two drift and the
  oracle they run is not the one you A/B'd against.
- **The A/B is `abWWMI.py <mod> --scratch <folder>` per mod, before the rebuild and after** -- the
  before folders are the only way to attribute a change when the prototype moved too (Overview
  habit 56). A fix-then-undo cycle on the after copy (`FixRaidenBoss7.py -s <copy> -u`) must leave
  no `Remap` text and no `Remap*` file, downloads included.

### The SECOND WuWa pair, Chisa <-> ChisaParfait (2026-09-20): what the checklist above did not cover

Everything in "The next WuWa pair" held. These are the four things it does not say, each found by
running `Tools/Misc/Prototypes/chisaParfaitFix.py` on the identity mod -- and none of them is about
Chisa in particular, so expect them again on the pair after her.

1. **PAIR THE SLOTS BY GEOMETRY, NOT BY SHADER FAMILY, WHEN THE PAIR IS A SKIN OF THE SAME
   CHARACTER.** The shader-family rule exists because a merged skeleton makes bones useless for it;
   it does not mean geometry is useless too. Both meshes are in the same rest pose, so the honest
   measurement is per-component centroid and bounding-box overlap between the two download folders'
   `Position.buf`s (`componentGeometry.py`, ~40 lines, in the session scratchpad): Chisa's 0, 2 and 6
   came out at **IoU 1.00** against the skin's -- literally the same mesh, the skin keeping her head,
   face and eyes -- and 1 / 3 / 4 at 0.72 / 0.61 / 0.35. One to one, with the skin's slots 5 and 7
   left over. That took minutes and settled what reading shader names could not; the shader families
   then only had to confirm it.
2. **A SLOT'S REGISTER LAYOUT IS PER SHADER, SO THE SAME ROLE CAN SIT AT DIFFERENT REGISTERS ON THE
   TWO SKINS.** Chisa's upper- and lower-body passes bind normal / mask / diffuse at
   `ps-t0` / `t1` / `t2`; the skin's bind them at `ps-t0` / `t1` / **`t3`**. Bind the source's
   texture at the source's register and the diffuse is simply never read. The cheap cross-check on
   any such reading is the DXGI FORMAT of what each register holds in the dump: `BC7_UNORM` is the
   normal map, `DXT1` / `DXT5` the material mask, `BC7_SRGB` the diffuse (`roleFormats.py`).
3. **A CHARACTER PAST 256 BONES DOES NOT KEEP HER BONE IDS IN `Blend.buf`, AND REMAPPING IT IS A
   NO-OP FOR THE COMPONENTS THAT MATTER.** Chisa's mods carry WWMI's blend remap (see the VGRemaps
   guide): for every component that has one -- hers are 3, 4 and 5 -- the 8-bit ids in `Blend.buf`
   are the merged ones TRUNCATED, and `BlendRemapper.hlsl` overwrites a private copy of them at load
   from the 16-bit `BlendRemapVertexVG.buf`. So the fix builds the remapped blend from **VertexVG's**
   ids, and the result fits 8 bits again only because the TARGET's merged skeleton is small (the
   Parfait skin reaches bone 250). A target past 256 would need the fix to write blend remap buffers
   of its own, which nothing does yet -- `ChisaParfait -> Chisa` is that direction.
4. **SUCH A MOD ALSO BINDS `vb4` TWICE** -- `vb4 = ResourceBlendBuffer` when no remap is active and
   `vb4 = ref ResourceBlendBufferOverride` when one is. `ResRegCollect` took the second, which names
   a buffer WWMI fills at load rather than a file, and the run died looking for a section called
   `Resourceref Resource...`. Its `resPredicates` is the hook: take the reference that names a file.

**And fixing her identity mod deleted three of its own buffers before any of this** -- the undo's
`Remap` substring test matching WWMI's own `ResourceBlendRemap*` sections. That is fixed in core
(see "An undo recognises a fix by `<modName>Remap`" below) and is the reason to run a fix on a
scratch COPY of a mod, never on the folder you would miss.

<br>

## WHAT THE COMPILED WUWA FIX BOUND OVER THE MOD'S OWN ART (2026-09-25)

Seven bugs, found by running the A/B on a SECOND mod and then by putting the fix in game. None is
about Chisa; every one of them is in the shared `makeWWMIFixer` template. The order matters: the
A/B on one mod said "clean", the A/B on a second mod said four things, and only the game said the
last three.

**A ROLE WAS ONLY EVER MATCHED AGAINST THE CURRENT VERSION'S HASHES.** `config.roles` is written
from one generation of the character's textures and **a mod carries whatever hash its author
dumped**, so a mod a version or two old matched almost nothing: the fix downloaded the GAME's
texture for ELEVEN roles and someone's painted outfit rendered as the vanilla one, with
`downloaded 13 files` in the summary reading exactly like the plan. The library already knows ---
`HashData` files a source's textures typed by role at every generation --- so ask it first and keep
`config.roles` as the fallback. **One call with no version is enough**: `ModMappedAssets` keys its
buckets by the ASSET, so a hash's buckets are its own generations and a hash that only ever existed
at 3.0 has exactly one. (The prototype sweeps a version list for this; that is belt-and-braces, and
it is why the prototype had it right and the compiled fix did not.)

**A MOD MAY NAME ITS TEXTURES THROUGH RabbitFX AND BIND NO `ps-t` AT ALL.** It sets
`Resource\RabbitFX\{Diffuse,Lightmap,Normalmap}` and runs RabbitFX's own `SetTextures`, so a
`ps-t`-keyed `sourceRegisterRoles` finds nothing. Those three lines are just more keys for the same
table, so it is a config row; what the TEMPLATE needed is that the key match **without regard to
case or slash**, because an exact-key lookup that misses is indistinguishable from a mod that really
binds nothing. RabbitFX's "lightmap" is what this fix calls the mask.

**A ROLE THE PLAN DOES NOT NAME WAS NEVER RESOLVED TO THE MOD'S OWN FILE.** The resolution loop
walked `config_.plan`, so a role bound only by a slot's other passes (`extraPassRegs`) or by a
shared mesh could only ever come from the fallback DOWNLOAD --- the fix fetched Chisa's own normal
map and bound it over the one the mod ships, at the mod's UVs. Adding the download fallback for
those roles first is what made it look handled.

**EVERY TEXTURE EDIT WAS WRITTEN AND BOUND NOWHERE.** `addTexEdits()` runs from
`applyGraphGroupEdits`, by which point `buildEdits()` has already turned every role into a register
addition --- so `resourceOfRole_[edit.role] = resource` updated a map nothing read again. All four
edits reached disk and were referenced by no section, while the summary said *editted 4 \*.dds files
and skipped 0*. Split it the way the fallback DOWNLOADS already are: plan the name at read time,
register the resource at fix time, so a parse alone still writes nothing.

**THE MOD'S DRAW RANGES WERE READ ONLY FOR A LEGACY MOD.** `drawRanges_` began as the per-component
lift of a legacy blend and sat inside `if (legacy_)`. Two later readers want the same ranges for
reasons that have nothing to do with the blend layout --- the remap of a toggled draw through the
split, and `TexEditContext::drawRanges`, which is how a texture edit knows what a component covers.
On every mod past 256 bones the map was EMPTY, so the ribbon's colour-grade island found no
geometry and graded nothing, while still writing its output file.

**A MOD-MANAGER-PACKAGED MOD HAD NO CHARACTER AT ALL, ONLY ITS WEAPON.** This one the A/B could not
see, because both sides read the same wrong path and produced the same nothing. Such a mod ships
every buffer as a GUID with a `.assets` extension, named only by its `.ini`, and there is no
`Position.buf` anywhere under the folder --- but the POSITION and TEXCOORD paths were still built as
SIBLINGS of the index file. So the blend could not be sized, none was written, and the fixed `.ini`
still bound `vb4` to it; a resource whose file does not exist makes the draw fail. **Read every mesh
buffer's path off the `.ini`, never off a sibling filename** --- the index buffer and the 16-bit
blend ids already were, which is why only these two were left. What named it in two minutes:
checking every `filename =` in the fixed `.ini` against the disk, **one dangling reference out of
105**. Make that check part of looking at a mod that renders wrong.

**A TEXTURE EDIT REACHED ONE VARIANT OF A ROLE THE MOD BINDS IN SEVERAL.** An edit reads
`fileOfRole_`, which is one file, and a mod may bind its mask two ways on a toggle --- one did, on
`$sockscolor`. The repack landed on the first and the second was carried through unrepacked, so
those socks shaded as the wrong material. It was only a warning until the toggle chains below made
that variant reachable at all. The prototype does not have it, because it names an edit after the
RESOURCE and so makes one per variant, and that is exactly what the A/B reported: **4 edits against
its 5**.

<br>

## A MOD'S TEXTURE TOGGLE STOPPED WORKING WHILE ITS GEOMETRY KEPT SWITCHING (2026-09-25)

A mod may bind a role's texture behind its own toggle:

```ini
[TextureOverrideTexture0]
hash = d0d2cc80
match_priority = 0
if $object_detected
if $hair == 0
    this = ResourceTexture0
else
    this = ResourceTexture0A
endif
endif
```

The fix wrote `ps-t0 = ResourceTexture0` --- the first variant --- and **one register line can carry
no more than one of them**, while the toggled `drawindexed` in the mod's own section kept switching
the geometry. In game that is the gyaru twin-tail hair drawn with the OG hair's dark texture: right
shape, wrong art (`Images/Chisa/2_8/ChisaParfaitHairToggle.jpg`, the same mod and the same toggle
through the two builds). Ten of eighteen of one character's mods have at least one toggled role, and a
Sanhua mod has one on `$clothes`, so this was never specific to a character.

Such a role binds `run = <list>`, and the list is **a COPY of the mod's own
`[TextureOverrideTexture*]` with 3dmigoto's matching keys dropped and `this` renamed to the
register**, so the toggle comes across untouched. That is the prototype's design and its comment is
the one to read. Three things the copy needs:

- **`renderIfTemplate` writes the section's OWN header first.** Left in, it closes the list and
  REDEFINES `[TextureOverrideTexture1]` inside the fix block.
- **The lists need their own vector.** `buildAppended` writes `textureLists_` out BEFORE the
  shared-mesh loop runs, so a list created there is silently dropped.
- **Scope it to a role bound in SEVERAL variants.** One `this` under an `if` keeps its direct
  register line: mods wrap a single binding in `if $object_detected`, which the remapped section has
  already set to 1 by the time the list runs, so copying it says the same thing in more lines and
  moves output that has been verified in game. What that leaves is one variant under a real
  condition with no `else`, which still binds unconditionally --- as it did before, so nothing
  regresses, but it is where to look when a mod renders wrong on exactly one toggle.

**Proving it needs the counterfactual, and a pixel diff will not give it to you.** The character
screen animates (idle breathing, drifting particles), so a whole-frame diff between two captures is
900k pixels of nothing --- see Overview's "A screenshot statistic is only as good as its mask". What
works: set the toggle's default in the mod's `[Constants]`, reload, and put the two builds' output
for the SAME mod side by side. The pre-fix `.ini` from the A/B scratch folder is a ready-made broken
build; drop it into the live mod and reload. `Tools/GameView`'s `pair A.png B.png --labels ... --crop
fx fy fw fh --keep Chisa/2_8/<Name>` is what made the image above out of the two captures.

## An undo recognises a fix by `<modName>Remap`, not by `Remap` anywhere (2026-09-20)

`RemapIniRemover::collectCandidates` used to treat any section OUTSIDE the fix's boilerplate whose
name merely CONTAINED `Remap` as a previous fix's leftover; the removal closure then took everything
those reached, and `collectRemovedResources` deleted the files they named. A mod of its own can hold
that substring: WWMI's blend remap declares `ResourceBlendRemapVertexVGBuffer`,
`...BlendRemapForwardBuffer` and `...BlendRemapReverseBuffer`, and an undo deleted all three `.buf`
files **on a mod that had never been fixed** -- every fix undoing first, so the first fix of Chisa's
identity mod destroyed it, and the blend the run then wrote was built from the truncated ids the
game does not read. The proof it was the NAME and nothing else: rename them to `BlendRmp*` and all
three survive.

The rule now asks for `<modName>Remap` (`IniNamingTools::getRemapName`'s own shape), with the names
coming from a new `IniRemoveContext::modTypeNames()` -- each `ModType` the `.ini` was classified as
plus every mod type it remaps onto, since a fix's sections are named after the mod remapped TO. It is
a virtual with a default of empty, which keeps the old behaviour for a hand-built remover, and
nothing changes INSIDE the boilerplate, where everything is the fix's by definition. Two things worth
keeping in mind:

* **The suites' fixtures named their synthetic leftovers `<object>Remap<element>`** while their own
  mod types are called `TestMod` and `Amber` -- fine under the old rule, meaningless under this one.
  They now read `FooTestModRemapBlend` / `FooAmberRemapBlend`: same sections, same assertions, named
  the way a real fix names them. When a rule tightens, a fixture that no longer satisfies it is
  usually the thing to update -- but only after checking it is not the rule that is wrong.
* **The first version of this kept a second clause** ("...or the keyword alone, when the section
  declares a `hash`") purely so those suites stayed green without touching them. That is bending a
  rule to fit its tests; it is not what shipped.

<br>

## ...and it recognises it by NAME, so a mis-named copy is invisible to it (2026-09-28)

The rule above is about which sections an undo takes. This is the other half: **which FILES it can
find at all.** A merge writes `<stem>RemapFix<N>.ini` beside the mod's own, and the undo walks the
folder, spots each `*RemapFix*.ini` and asks `RemapService::_origIniPath` which `.ini` it belongs to.
Both halves derive that name from the `.ini`'s stem, so they agree — unless one of them mangles it.

A ChisaParfait mod ships `mod-自动生成.ini`. Its copy was being WRITTEN as
`mod-è‡ªåŠ¨ç”ŸæˆRemapFix1.ini` (`IniFileFixContext::fixedFilePath` joined the assembled name onto the
folder as a narrow `std::string`, which Windows reads as the active code page), so the undo's
question came back with a stem that matches no file and **the copy survived every undo** — still
carrying remapped sections, so the mod went on drawing on Chisa with no fix installed. Two sibling
sites named the backup the same wrong way and cancelled out, so nothing there looked broken. The
full account, the other four sites and the two tools are in
[Architecture](../Architecture/CLAUDE.md)'s "And the JOIN form has no keyword in it".

Three things to carry out of it, none of them about encodings:

* **A symptom in the undo can be a defect in the fix.** Every hypothesis for a day was about the
  remover, because that is where the leftover file was noticed. The undo was correct throughout.
* **The control was to change ONE variable.** Renaming that `.ini` to ASCII while keeping its
  non-Latin FOLDER undid cleanly, which named the file's own name as the variable in a single run —
  after measurements of the remover had said nothing. `Tools/Misc/Diagnostics/nonLatinNames.py` is
  that control as a tool.
* **Do not look for a generated file with a glob.** A mojibake `mod-<mojibake>RemapFix1.ini` still
  matches `*RemapFix*.ini`, and a `find` for it reports a tidy success. Compare the NAME to the one
  the stem should have produced, byte for byte. `fixUndoCycle.py` compares sections and could not
  have seen this.

Acceptance, over the whole GI + WuWa corpus: **708 files byte-identical, 0 changed**, and the only
difference is that one file's name. Plus six new assertions in `core/tests/IniNamingTools_test.cpp`,
proved to fail against the broken build before being trusted on the fixed one.

## Compiling a DIRECTION for a type that already exists (2026-09-22)

The checklist below is for a type that does not exist yet. A remap's SECOND direction is a much
smaller surface, and it is worth knowing which of those nine steps you can skip: the id, its
`ModTypeId.cpp` entries, the `GIBuilder` factory, the hash / index / vertex-count rows and both
oracles are already there, and so are the remap-graph edges --- `makeRemapMap` synthesizes a
multi-component skin's component-name sources from `getComponentIds`, so nothing has to be added by
hand for the `HashNotFound` case the Yelan section warns about.

What is left is **four files and six edits**, and `CitlaliWhisperofStars -> Citlali` needed exactly
these:

1. `core/{include/AGRemapCore,src}/data/IniFixData/<Skin>/<Skin>Fixer.{h,cpp}` --- the config, plus
   BOTH entry points each existing pair defines: the `IniFixBuilderFuncs::<skin>To<target><ver>()`
   the table row calls, and the thin `<Skin>Fixer::to<Target><ver>()` wrapper;
2. `core/{include/AGRemapCore,src}/data/IniParseData/<Skin>/<Skin>Parser.{h,cpp}` --- the same
   shape, `IniParseBuilderFuncs::<skin><ver>()` plus `<Skin>Parser::v<ver>()`;
3. a declaration in `data/IniFixBuilderData.h` and one in `data/IniParseBuilderData.h` --- separate
   edits from the tables, and the easiest pair to miss;
4. the two rows, in `data/IniFixBuilderData.cpp` (keyed `{fromVersion, fromMod, toVersion, toMod}`
   --- ONE row for a merge, where the forward direction needs one per target component) and
   `data/IniParseBuilderData.cpp` (keyed `{version, modName}`);
5. two lines in `core/CMakeLists.txt`, which lists every source explicitly and globs nothing;
6. the counts in `core/tests/BuilderData_test.cpp` --- and **print them rather than deriving them**,
   see Testing.

**The parse row's version is the SKIN's, not the base character's.** A skin's assets are filed at
the version it shipped in, `downloadVersionFolder` has to agree with it, and a version that is new
to the parse table also moves that test's version-set assertion --- CitlaliWhisperofStars' `6.7` was
the first GI parse row above `6.1`.

**Then A/B against the prototype, which stays the oracle.** `Tools/Misc/Diagnostics/abCitlaliRev.py`
is the pattern: fix two scratch copies of each mod, one through the prototype's
`CppStrategyOverrides` and one through the compiled tables with none, and compare the `.ini`
semantically and every generated file by CONTENT. Pass `--noDownload` --- see habit 68.

<br>

## A PAIR THAT TAGS PIXEL SHADERS SWITCHES RABBITFX OFF FOR EVERYONE (2026-10-13)

A WuWa fix tags the shaders of the passes it binds on, so its texture lists can ask `if <reg> ==
<filter>`. Tag the **pixel** shader and RabbitFX loses the `filter_index = 1718.1` its own
`[ShaderRegexMain]` set on it -- 3dmigoto keys a `[ShaderOverride]` by shader hash across every
loaded `.ini` and a shader holds one index -- so `CommandList\RabbitFX\Run` and `SetTextures`,
both gated `if ps == 1718.1`, stop firing **for every mod drawing with that shader**, not only the
remapped one. `WWMIFixerConfig::passVertexShaders` is the answer and all four Chisa / Lynae configs
use it; the Sanhua pair did not, and nine of the ten pixel shaders it tagged turned out to be
RabbitFX's.

**The question "does RabbitFX patch this pass" is answered off the dumps already on disk, not in
game.** A frame dump names every resource a command list bound after that list, so a file
`000057.0-[ShaderRegex_RabbitFX_Main]-ps-t0.dsc` says draw 57 ran RabbitFX's regex command list,
and the draw's own files carry `-vs=<hash>-ps=<hash>`.
`Tools/Misc/Diagnostics/wwmiRabbitPatched.py` reads both out of every dump and reports which of a
config's tagged shaders are RabbitFX's, plus the vertex shaders each pass is drawn with -- which is
the `passVertexShaders` map itself. **Presence is proof, absence is not**: all but one of RabbitFX's
regexes have their dump lines commented out, so a patched pass can leave no trace (the eye pass is
exactly that case, and is gated by vertex shader anyway now).

Three things to get right when moving a pair over:

* **A value shared with another character must match it.** The face vertex shaders
  `7c0b4db32cee62d3` / `4ce754b5b9574b1a` are ChisaParfait's and LynaePeppermint's as well as the
  Sanhua pair's, and they carry `3381.76` / `3381.769` there. `Tools/Misc/Diagnostics/wwmiShaderTags.py`
  over the fixed mods is the check.
* **Name every value rather than deriving it.** `filterBase`/`filterStep` number the shaders in
  map-iteration order, so adding a pass renumbers every shader after it and breaks the agreement
  between the two directions silently.
* **Several passes may share one vertex shader** -- Sanhua's hair slot and both her bangs passes do
  -- and their conditions then collapse into one. That is only safe while those passes bind the same
  roles, which is why the template dedupes the OR rather than hiding the collision.

And the fixed mods on disk keep whatever they were fixed with: after a change like this, every mod
in the maintainer's library still carries the old tags until it is fixed again. `grep -rl "ps ==
3381"` over the WWMI folder is the list.

<br>

## Adding a `ModTypeId`: every place it enters (2026-09-13)

Missed one and the build is fine, the tests are fine, and the type quietly does not exist. In
order, for a type that is BUILT (a character a `.ini` can classify as):

1. `constants/ModTypeId.h` -- the enumerator, with a doc comment;
2. `constants/ModTypeId.cpp` -- `getEnum` (int -> id), `getName`, `getHashRemapTargets` (the
   fix-to graph; `getIndexRemapTargets` follows it), `getKeywords` (what a section name
   classifies by -- lowercase);
3. `py/src/constants/PyModTypeId.cpp` -- the `.value(...)`;
4. `constants/GIBuilder.{h,cpp}` -- a factory with the aliases, and the entry in `all()`; and
   `py/src/constants/PyGIBuilder.cpp` -- its `.def_static`;
5. the three builder tables -- a parse row (`IniParseBuilderData.{h,cpp}`), fix rows per target
   (`IniFixBuilderData.{h,cpp}`), a remove stub (`IniRemoveBuilderData.{h,cpp}`) -- and the
   counts in `core/tests/BuilderData_test.cpp`;
6. `data/HashData.cpp`, `data/IndexData.cpp`, `data/VertexCountData.cpp` rows (read the
   reverse-lookup note in "Yelan is COMPILED now" before filing an index row at a new version);
7. the oracles in `core/tests/ModTypeRemaps_test.cpp` and `core/tests/IniClassifierPopulation_test.cpp`
   (both list every built type; a row with NO keyword crashes the second test, and the
   population does not hold a keyword-less type either);
8. `core/CMakeLists.txt` for the new `.cpp` files;
9. `api/src/py/FixRaidenBoss2/constants/ModTypes.py` -- the Python `ModTypes` enum, one
   `Name = (GIBuilder.name, )` (or `WWMIBuilder.name`) line plus its entry in the class docstring's
   attribute list. It is a Python-side *view* over the C++ builders, so it needs no data of its own
   -- and it had been **six characters behind** since Yelan (2026-09-13) until 2026-09-20: Bennett,
   BennettAdventure, Yelan, YelanTranquil, Sanhua and SanhuaExorcist. Nothing failed, because
   nothing in the library resolves a `--types` name through it; what it fed was the CLI's `--help`
   list, which therefore named 43 of 49 characters. `ModTypes.getAll()` / `ModTypes.search()` are
   public API, so an API user saw the same gap. **The enum is one of FOUR hand-written copies of the
character list** --- the other three are `api/README.md`, `apiMirror/README.md` (which must stay
identical to each other) and `Docs/src/commandOpts.rst`. Do not check them by reading:
`Tools/Misc/Diagnostics/checkModTypeTables.py` asks the builders and diffs all four, and on
2026-09-22 it found every one of them missing the Citlali AND Chisa pairs --- two remaps' worth that
had been committed without them.

**Four suites hardcode a count that steps 4-7 move, and nothing builds them**, so budget a pass over
all four rather than only the one you remember (all measured 2026-09-13):
`BuilderData_test.cpp` (rows per builder table), `VertexCounts_test.cpp` (**44** rows -- one per
step 6's `VertexCountData.cpp` entry; **48** since Citlali, 2026-09-21), `VGRemaps_test.cpp` (**58** rows then, **71** since Citlali, one per *direction* per
*component*) and `ModTypeRemaps_test.cpp` (a **45**-row oracle). Step 4 also moves the GI mod type
count itself, which several doc comments restate --- see the next note. Yelan moved all of these and
nobody noticed for a day.

**The C++ tables are AHEAD of the pure-Python ones now, deliberately -- do not "resync" them.**
`data/VertexCountData.cpp` has 44 rows against `VertexCountData.py`'s 43 and `data/VGRemapData.cpp`
has 58 against `vgRemapDataBuilder.build()`'s 52, because those pure-Python tables are frozen
pre-migration data. **The `ModTypes` enum is NOT one of them**: it wraps the C++ builders rather
than holding data, so it is kept in step and has been since 2026-09-20 --- `ModTypes.getAll()` and
`GlobalModTypes::all()` both answer **49**. A gap there is a bug (step 9 above), not a deliberate
lag.
So when a comment or docstring says "43", read *which side it is talking about* before touching it:
three of the four "all 43"s in `core/src/constants/GIBuilder.cpp` describe the *pure-Python*
`GIBuilder` and are still correct. A number "corrected" by regenerating from the Python side
silently deletes a character.

A type that is a TARGET ONLY (a boss, a skin's component) takes steps 1-3 and 6 only: no
factory, no `all()` entry, no keyword, no remove row, no oracle row.

**A WuWa type (2026-09-19: Sanhua, SanhuaExorcist) takes every step but with four differences.**
Its factory is `constants/WWMIBuilder.{h,cpp}` (and `py/src/constants/PyWWMIBuilder.cpp`), which
`GlobalModTypes::all()` appends after `GIBuilder::all()`. It has **no section keyword, on purpose**:
a WWMI `.ini` names its sections `[TextureOverrideComponentN]`, never after the character, so
`getSectionKeywords` returns `{}` and `GlobalIniClassifiers` registers it through `addWuWaModType`
by its `vb0` hash alone (that type is in `identifyingHashTypes`); `IniClassifierPopulation_test`
has no keyword oracle row for it and `testWuWaTypesClassifyByVb0Hash` instead. Its hash rows are
typed `vb0` / `cb4` / `shapekey_offsets` / `shapekey_scale`, and its `IndexData` rows are typed by
draw slot (`component0`, `component1`, ...) under the EMPTY component column, because a WWMI
character's slots share one merged skeleton (see Vertex Group Remaps' WuWa section). And step 6
has **four more tables**, each an `Indices` sibling keyed `(version, name, component, type)`:
`data/IndexCountData.cpp` (`match_index_count`), `VGOffsetData.cpp` (`vg_offset`),
`VGCountData.cpp` (`vg_count`) and `ShapeKeyChecksumData.cpp` (the shape-key `checksum`, type
`shapekeys`). They back `ModType::indexCounts` / `vgOffsets` / `vgCounts` / `shapeKeyChecksums`
with `getIndexCount(type)` and friends, all remappable by the same reverse-then-forward
`ModMappedAssets::replace` a fixer uses for `match_first_index` -- which is the point: a WWMI slot
section carries all four beside its hash, and a WWMI fixer will rewrite them the way a GIMI one
rewrites the index. The rows were generated by script from WWMI-Assets' `Metadata.json`
(`export_format`, `components`, `shapekeys`), not typed. The parse / fix / remove rows are
`wwmiStub()` (`defaultFactory`) until the WWMI strategies exist -- and since 2026-09-19 Sanhua's parse
row is `IniParseBuilderFuncs::sanhua2_5()` (`makeWWMIParser`) and the `Sanhua -> SanhuaExorcist` fix
row `IniFixBuilderFuncs::sanhuaExorcist2_5()` (`makeWWMIFixer`), transcribed from
`Tools/Misc/Prototypes/sanhuaExorcistFix.py`; the reverse direction, SanhuaExorcist's parser and both
remove rows stay stubs (the default remover handles the fix block). See "WUWA IS COMPILED" above.

**And registering the first WuWa type found a latent bug in the CLASSIFIER, in the shared reader
rather than in anything WuWa.** A WuWa `.ini` parks `IniClassifier`'s state DFA on `isWuwa` for the
rest of that file (every WuWa accept resets there, deliberately -- the WWMIv1 marker holds for the
whole file), and no entry point ever moved it back to `start`: `classify()`, `checkIsMod()` and
`checkIsFixedMod()` cleared the tally and the saved hashes but not the DFA, so the file AFTER a WuWa
one started in a state with no GI edges and classified as nothing at all -- 105 failures in
`IniClassifierPopulation_test` the moment its new WuWa test ran ahead of the GI ones, and in a real
run every GI mod walked after a WuWa mod. Invisible for the whole life of the C++ classifier because
no WuWa type had ever been registered. All three entry points now `setCurrentStateId("start")`. The
lesson is the one habit 1 keeps teaching: a code path that has never had data is untested, whatever
its test suite says.

**A NEW GAME COMES BEFORE ITS FIRST `ModTypeId` (2026-10-26, ZZZ -- the third, after `GI` and
`WuWa`).** `IniClassifier::addZZZModType` needed a `GameTypeId::ZZZ` to check a mod type against, and
a game is entered in eight places. In order:

1. `constants/GameTypeId.h` -- **append** the enumerator. The classifier files a game by its int in
   its `game:<value>` DFA edges (`GI` = 0, `WuWa` = 1, `ZZZ` = 2), so inserting one earlier renumbers
   the others. `test_GameTypeId.py` pins the three values;
2. `constants/GameTypeId.cpp` -- `getEnum`'s switch (a value with no case answers `nullopt`, so a game
   missing here round-trips through an int as "no game at all");
3. `constants/GameType.cpp` -- the ONE name/alias table. `getName`, `getAliases`, `getAll()`'s order
   and the search DFA are all derived from it, so there is nothing else to keep in step. The first
   name is the game's name, the rest are aliases (`ZZZ`: `ZenlessZoneZero`);
4. `py/src/constants/PyGameTypeId.cpp` -- the `.value(...)`;
5. the classifier's `addXxxModType`. A game identified the way GI is (hashes and section keywords)
   is a one-line wrapper over `IniClassifier::addHashAndSectionModType(gameTypeId, ...)`, which
   `addGIModType` and `addZZZModType` both call -- the whole DFA wiring, including the collision
   handling for two types sharing a hash or keyword, is written once and parameterised on the game.
   A game with a marker of its own (WuWa's `$\WWMIv1`) needs state wiring of its own instead;
6. **`GlobalIniClassifiers.cpp`'s `populate()`, which is NOT done for ZZZ yet and will bite the first
   ZZZ `ModType`**: it sends every non-WuWa mod type to `addGIModType` with a hard-coded
   `ModTypeIdData(GameTypeId::GI, ...)`, so a ZZZ type registered in `GlobalModTypes` would be filed
   as a GI one and classify without complaint. Add a branch that calls `addZZZModType` with the type's
   own game before registering one. Nothing today can exercise it -- there is no ZZZ `ModTypeId` --
   which is why it is a note and not code;
7. the three hand-kept **Game Types** tables -- `api/README.md`, `apiMirror/README.md` (identical to
   each other) and `Docs/src/commandOpts.rst`. `--game ZZZ` parses the moment step 3 lands, and
   `GameTypes.getHelpStr()` (the CLI's `--help`) prints from `getAll()`, so only these three can go
   stale;
8. the suites that pin the list: `test_GameTypeId.py` and `core/tests/GameTypeId_test.cpp` assert
   `getAll()`'s exact contents (the second hard-codes a count -- and nothing builds it).

**Two things the game filter does not do, both found by actually running them rather than by
reading, and both older than ZZZ -- ZZZ only made the second one reachable.** `classify(text,
gameTypeIds)` filters SECTION KEYWORDS only: `readHash` is never handed the filter, so a hash
registered for GI still classifies a file under `{ZZZ}`. And for a keyword filed under more than one
game, the filter decides whether the keyword is *eligible* but then every game it is filed under is
counted, so `{ZZZ}` on a keyword both GI and ZZZ registered returns the GI type as well. Until ZZZ
nothing but GI had keywords, so the second could not happen. Neither is pinned by a test, on purpose:
whether a filtered classify may return a mod type of a game that was not asked for is a decision for
the maintainer, not something to fix in passing.

**AND THE COUNTS ARE NOT THE ONLY HARDCODED THING: THREE SUITES PIN THE EXACT SET OF VERSIONS A
TABLE COVERS** (2026-09-20, registering Chisa at 2.8 and ChisaParfait at 3.5 -- the first pair whose
two halves sit at DIFFERENT versions, since the maintainer files each character at the version it was
introduced). `VertexCounts_test`'s `testVersionCoverage` compares the table's versions against a
literal set, and `BuilderData_test` does it twice (the parse table's, and the remove table's "4.0
baseline"). A new version breaks them however carefully the row counts were updated, and only
`VertexCounts_test` said so first. Chisa's own counts: parse **61 -> 63**, fix **130 -> 132**, remove
**49 -> 51**, `VertexCountData` **47 -> 49**, the `ModTypeRemaps_test` oracle **49 -> 51**,
`VGRemapData` **65 -> 67**, and the version sets gained `2.8` and `3.5` in all three places.

The counts moved with it: parse table **59 -> 61**, fix **128 -> 130**, remove **47 -> 49**,
`VertexCountData` **45 -> 47**, `VGRemapData` **63 -> 65** (one row each way in the merged
skeleton), the `ModTypeRemaps_test` oracle **47 -> 49**; the keyword oracle stays at 47.

**Citlali / CitlaliWhisperofStars (2026-09-21, data only -- no parse or fix row yet)** moved them
again, the Bennett way (two built types, three target-only component ids): GI mod types **47 ->
49**, remove **49 -> 51**, `VertexCountData` **47 -> 48**, `VGRemapData` **65 -> 71**, the
`ModTypeRemaps_test` oracle **49 -> 51**, the keyword oracle **47 -> 49**; the parse and fix tables
are unchanged. The classifier's identifying-hash uniqueness was re-measured with them in: **377**
rows, not one value claimed twice -- which holds only because the skin's unskinned face meshes,
drawn by BOTH characters under the same hashes, are filed under neither.

<br>

## Start here: adding a character, in order

*This is the detail of ONE direction's steps 3 and 5-8 of "THE MAINTAINER'S REMAP PIPELINE" at the top
of this file. It predates the prototype-first loop; follow the pipeline for the order of the whole
job, and this list for what one direction's fix involves.*

Forty-four characters are done, in five *shapes*. **Work out which one you have first, because
several decisions follow from it** (see "Two shapes of remap" below, "A character with TWO
targets" for the third, and "The merge" for the one that writes more than one .ini file):

| | Share geometry | Different model | Target draws MORE objects | Target draws FEWER objects | Stresses the fix libraries |
| --- | --- | --- | --- | --- | --- |
| Worked example | **Raiden -> RaidenBoss** (`raiden6_1`) | **Amber -> AmberCN**, Mona, Rosaria, Ningguang | **Jean -> JeanSea** (`jean6_1ToJeanSea`) | **Keqing -> KeqingOpulent** (`keqing6_1`) | **GanyuTwilight -> Ganyu** |
| Hashes | kept | replaced | replaced | replaced | replaced |
| Originals | **hidden** | left alone | left alone | left alone | left alone |
| Objects | one-to-one | one-to-one | **split** via `objSplits` | **merge** via `objSplits` | one-to-one |
| `.ini` files out | one | one | one | **more than one** | one |

The split and the merge are the same field read in opposite directions, and every pair here has
both halves: Keqing merges onto KeqingOpulent and KeqingOpulent splits back, Shenhe splits onto
ShenheFrostFlower and ShenheFrostFlower merges back. **ShenheFrostFlower -> Shenhe is the widest
one** -- three of the skin's objects through Shenhe's single `body` draw call, so three `.ini`
files.

**A sixth column would be "edits textures", and it cuts across the others rather than being a
shape of its own.** The lantern-rite pairs are where to look for it: HuTao -> CherryHuTao is a
two-into-four split that also invents a normal map and makes a diffuse transparent;
CherryHuTao -> HuTao is a four-into-two merge that edits three textures and needs two of them
keyed by SOURCE rather than by target; Xiangling -> XianglingCheer darkens a diffuse and shifts
the whole model with a `positionEdit`. See "Editing a texture" below -- it is no longer the
hypothetical section it used to be.

The last column is the one to read if your character re-issues anything: the Ganyu pair has a
`$swapvar`-branching `CommandList`, a moved `drawindexed`, `ORFix`, the only re-issued
`TexFx` so far --- whose placement rule is genuinely different from `NNFix`/`ORFix`'s --- and, in
the Ganyu direction, the only fix that **invents** a texture instead of dropping or editing one.

A character may need **more than one fixer** -- one row per target in `IniFixBuilderData`, not a
`MultiModFixer`. Jean is the worked example: she remaps onto JeanCN (ordinary) and JeanSea (split).

Then, in this order -- each step is verifiable before the next, and skipping ahead is how sessions
get lost:

1. **Ask which game version** the parser and fixer rows are for. They are version-keyed and are not
   necessarily the same version (Amber is `amber4_0` + `amber6_1`).
2. **Get the hashes and indices in** (`data/HashData.cpp`, `data/IndexData.cpp`) from the
   GI-Model-Importer-Assets checkout -- see "Before writing anything" below. Nothing downstream can
   be right until these are.
3. **Find the vertex group remap, both directions**, and get it checked in game before any
   `.ini` work -- it is what `RemapBlend.buf` is built from, and no `.ini` check can see it.
   `Tools/VGRemapFinder` proposes it from the geometry in `Data/Mod Downloads/GI/`; every source
   group must map to something, and each direction is its own row in `VGRemapData.cpp`. The
   whole step, the tool, and the "model is kinked in game" recipe are in
   [Vertex Group Remaps](../VGRemaps/CLAUDE.md).
4. **Write the parser**: one mod object per thing the fix has something to say about. Verify by
   running the CLI and reading which sections got classified, before writing any fixer.
5. **Write the fixer**, using the table above to decide hiding/hashes/indices.
6. **Wire downloads** if the character needs them -- one line each via `tools/DownloadTools.h`.
7. **A/B against the old script**, then **check it in game yourself** with
   [`Tools/GameView`](../GameView/CLAUDE.md): `reload --mod <folder>` (no new warnings), then
   `compare` and `crop` on the character. Both, always. Ask the maintainer only to start the
   helper (one UAC prompt) and for the verdict on what you show them.
8. **Update the hardcoded counts in `core/tests/`** -- `BuilderData_test.cpp` (rows per builder
   table), `VertexCounts_test.cpp`, `VGRemaps_test.cpp` and `ModTypeRemaps_test.cpp`. Nothing builds
   any of them, so adding a character silently breaks all four; see the count/divergence notes under
   "Adding a `ModTypeId`" above before you edit a number.

**Before writing anything, find out what already exists for this character.** Four places, and
each can save an afternoon:

| where | what you get |
| --- | --- |
| `Testing/Integration Tester/.../APIDocsTests/expected_*/` | **a full golden `.ini` for some characters** -- Raiden, Amber, AmberCN, Jean and Keqing all have one. Since 2026-09-17 these are the CURRENT C++ output, so they pin what the fix does now rather than specify it; the pre-migration script's goldens (the old specification) are at `git show 87e9e5e9:<path>` |
| `api/src/py/FixRaidenBoss2/data/Ini{Parse,Fix}BuilderData.py.txt` | the character's pre-migration row -- reference only, but it says what the fix *used* to do |
| `data/HashData.cpp`, `IndexData.cpp`, `VGRemapData.cpp` | whether the asset data is already in (it usually is, across several game versions) |
| `Data/RemapDrafts/<Name>RemapDraft.xlsx` | the maintainer's hand-made vertex group remap, with the reasoning per row in its Comments column. Some early workbooks have one direction only; the CN skins, Kirara, Raiden and Arlecchino have none. Every workbook opens with a `Credits` sheet: edit one and, once you have joined The Council, credit yourself there (the drafts' `README.md` has the row format). See [Vertex Group Remaps](../VGRemaps/CLAUDE.md) |
| `Importer/GIMI/Mods/` **and its parent** | real mods to test with. The maintainer swaps folders in and out of `Mods/`, so check the parent directory too |

**Ask rather than guess about these three**, every time. They are not derivable and a wrong guess is
silent: the game version(s), the `CommandList` path of any external library the fix re-issues (eg.
`NNFix` lives under `CommandList\global\ORFix\`, *not* an `NNFix` folder), and which `ps-tN` a
given texture hangs off.

**A PART THAT ALREADY CALLED `ORFix` NEEDS NO 6.1 ROW, and this is the maintainer's rule rather
than anything readable from the tables (2026-09-10).** GI 6.1 swapped the registers many
characters read their diffuse and lightmap out of -- the same swap behind the white cheek spots
below. `NNFix` was written to answer it, but its authors also **baked the swap into `ORFix`**, so
a mod part that was already re-issuing `ORFix` before 6.1 gets the correction for free. Xiangling
is the worked example: her `4_0` row is registered at `toVersion` 4.0 with **no 6.1 row at all**,
because every part of her fix already calls `ORFix`. Do not add one "for completeness" -- ask.

**And know what "done" means here.** A remap is not done when the run is clean, nor when the tests
pass. It is done when the A/B diff against the old script is explained line by line -- every
remaining difference either intended or a bug you have named -- and the maintainer has confirmed it
in game.

**A SCREENSHOT IS EVIDENCE ABOUT THE GAME'S STATE, AND THE GAME'S STATE INCLUDES ITS CACHES
(2026-09-10).** 3dmigoto serves a texture it has already loaded, so a fix that writes a new `.dds`
can be looked at in game and judged on the *previous* run's output. HuTao's face diffuse got an
alpha edit on the strength of one such look, and the edit came back out a day later once it was
clear what had been seen. When a screenshot disagrees with the file on disk, the file on disk is
the one to check first -- open the written `.dds` (see [Texture Editing](../TextureEditing/CLAUDE.md))
rather than reasoning from the picture.

<br>

## Most characters are two short files, not two long ones

Forty-four characters are done (`data/IniParseData/<Name>/` + `data/IniFixData/<Name>/`, one
directory each -- counted 2026-09-13), and FORTY-THREE of them go through a template rather than
being copied -- everything from the plainest CN skin (Amber, Mona, Rosaria) through the three-way
merge (ShenheFrostFlower) to the ones that edit textures conditionally and shift a `Position.buf`
(AyakaSpringbloom, CherryHuTao, XianglingCheer). Only Raiden, whose remap keeps the source
geometry and hides the originals, is written by hand:

- `data/IniParseData/GIMICharParser.h` — `makeGIMICharParser(GIMICharParserConfig)`
- `data/IniFixData/GIMICharFixer.h` — `makeGIMICharFixer(GIMICharFixerConfig)`

(**Both are gone** -- the parser is `GIMIClassicParser` since 2026-11-16 and the fixer `GIMIClassicFixer` since 2026-11-17; see
the first two sections of this file. The config below is the old shape; its fields map one to one onto
`GIMIClassicParser::Table`.)

All 43 use `makeGIMICharParser`; 42 of them use `makeGIMICharFixer`, and the forty-third (Yelan)
uses its multi-component sibling `makeGIMIComponentFixer` on the fix side while still taking the
classic parser -- see "Yelan is COMPILED now" above. So "one template" is one *parser* template and
two *fixer* templates, and a new multi-component skin picks the fixer, not the whole shape.

A whole character is then this much:

```cpp
GIMICharParserConfig config{};
config.modTypeId = ModTypeId::Mona;
config.downloadCharFolder = "Mona";
config.downloadVersionFolder = "4_0";
config.downloadPrefix = "Mona";
config.drawnObjs = {"head", "body"};
config.texcoordStride = 12;
return makeGIMICharParser(std::move(config));
```

**Check these four per character; none is guessable, and three have already differed:**

| | Amber / AmberCN | Mona / MonaCN | Rosaria / RosariaCN |
| --- | --- | --- | --- |
| `drawnObjs` | head, body | head, body | head, body, **dress, extra** |
| `texcoordStride` | 12 | 12 | **20** |
| `moveDrawIndexed` | **true** | false | false |
| download prefix | = folder | = folder | = folder (**not always**) |
| `objFixCalls` | default (`NNFix`) | default | default |

A fifth followed with GanyuTwilight: **`objFixCalls`**, which names the external libraries an object
re-issues. It defaults to `NNFix` alone; GanyuTwilight's head is
`{NNFixPath, TexFxTransparency0}`. Only characters whose row names a `TexFx` sub-command exercise
the `TexFx` path at all -- see "The three external libraries" below.

`moveDrawIndexed` is the nasty one. Amber and Mona ship *identically shaped*
`[TextureOverride<Char>IB]` sections — `handling = skip` plus `drawindexed = auto` — and Amber's fix
moves that draw call onto the drawn objects while Mona's leaves it exactly where it is. You cannot
read it off the `.ini` file. Read the character's pure-Python `IniFixBuilderData` row (the `Ib*`
entries are the tell) **and** confirm against a mod the old script has already fixed.

Raiden is the exception and stays hand-written: a boss remap is the other shape entirely (see "Two
shapes of remap"), not a variation on this one.

<br>

### The SHAPE tells you `objSplits` and nothing else -- transcribe the old row (2026-09-12)

The temptation, once you can recognise a split from a merge, is to write the config from the shape:
`drawnObjs`, `objSplits`, the download folder, done. **A config with only those is not wrong, it is
EMPTY** -- it compiles, runs, remaps the blend, writes an `.ini` whose every section name matches the
old script's, and silently does none of the character's actual work. Three of the six characters in
the Lisa/Klee/Barbara batch were written that way first, and the A/B reported 0 differ on all of
them, because the A/B compares section NAMES (see "What the A/B's section check does not compare").
What gave it away was counting side effects rather than reading the summary: the old script edited
two `.dds` files for Klee and ours edited **zero**.

**So the step is not optional and it is not a skim: open the character's pure-Python
`IniFixBuilderData.py.txt` row and account for every entry in it.** The mapping is mechanical:

| Old row entry | Config field |
| --- | --- |
| `RegRemove` | `objRegRemovals` / `srcObjRegRemovals` |
| `RegRemap` | `objRegRemaps` / `srcObjRegRemaps` |
| `RegTexEdit` | `texEdits` |
| `RegNewVals` | `objNewRegVals` |
| `Ib*` entries | `moveDrawIndexed = true` |
| `preRegEditOldObj = True` | the edit applies PRE-split, so BOTH halves inherit it |

Three ways that reading goes wrong, all of them found the expensive way in one batch:

**`preRegEditOldObj` decides whether a split's second half inherits an edit, and the two splits
in the repo disagree.** `klee4_0` sets it, so the texture edit written against `body` lands on the
dress copy too and the config needs a SECOND `texEdits` entry with `srcObj = "body"` to say so.
Jean, the other split, does not set it. Copying Jean's arrangement into Klee produced a dress with
no lightmap edit -- visible in game, invisible in the diff.

**"The nearest preceding mention" is not attribution.** The `.py.txt` tables interleave helper
functions with the rows that use them, so a `TexEditor` defined a few lines above a character's row
very often belongs to a different character. A block of texture edits was attributed to
BarbaraSummertime on exactly that reasoning and turned out to be `cherryHutao5_3`'s. **Match on the
function NAME** (`klee4_0`, `lisaStudent4_0`), never on proximity.

**A field a neighbouring character carries is not a field yours carries.** Jean's `objNewRegVals`
nulls her `ib` register; that was copied into Klee and LisaStudent because their configs looked
like hers. Neither pure-Python row has it. If you cannot point at the entry in the old row, it does
not go in the config.

**When you change the template, prove it by byte-identical output.** Porting Amber onto it produced
an `.ini` byte-for-byte identical to her hand-written version, which is the only reason the port was
trustworthy. The suites do not cover this layer well enough to catch a behaviour change.

<br>

## The one thing to internalise: **almost every failure here is silent**

A remap can be wrong in five different ways and *every observable signal still says it worked* —
the section names look right, the `.buf` file is on disk, the summary prints a success line, no
exception is raised. That is not bad luck; it is the shape of the domain. The `.ini` file is data,
the game is the only interpreter, and this software has no way to ask it anything.

Concretely, all five of these happened while building Raiden's 6.1 remap, and none of them raised:

- the fix generated **no remapped sections at all** and hid the originals on top of it, so the mod
  rendered nothing
- the `Blend.buf` was written as an **unremapped copy**, which explodes the mesh in game
  (`Images/Raiden/6_1/RaidenBlendBroken.jpg`) while looking perfect on disk
- the resource was built correctly and **counted nowhere**, so the summary said `0 Blend.buf files`
- `--undo` computed a perfect removal and **threw it away**, while printing
  `Removed fix from up to 3 .ini files`
- the fix reflowed **every line of every `.ini` file** from CRLF to LF

So: **never conclude a remap works because a run was clean.** The two things that actually decide it
are the A/B diff against the old script (below) and a screenshot from the game, which you take
yourself with [`Tools/GameView`](../GameView/CLAUDE.md).

<br>

## Where the data lives — **not** in the `.py.txt` files

`data/IniParseBuilderData.py.txt` and `data/IniFixBuilderData.py.txt` are **reference only**. They
are the pre-migration pure-Python tables, kept so you can read what a character's fix used to do.
They are not loaded, and porting them by editing Python will not work: `CppIniParseBuilderArgs` is
bound opaque (*"there is no way to build one from Python yet"* — only the fixed-factory flavour is
constructible), so the version-keyed tables cannot be fed from `ModData.IniParseBuilderArgs` at all.

The live tables are C++:

| | |
| --- | --- |
| Parse table | `api/src/cpp/core/src/data/IniParseBuilderData.cpp` |
| Fix table | `api/src/cpp/core/src/data/IniFixBuilderData.cpp` |
| One character's parser | `core/{include/AGRemapCore,src}/data/IniParseData/<Name>/<Name>Parser.*` |
| One character's fixer | `core/{include/AGRemapCore,src}/data/IniFixData/<Name>/<Name>Fixer.*` |

Most generators in those two tables are still stubs returning `defaultFactory()`, but **nine
characters are real as of 2026-09-07** -- Amber, AmberCN, Jean, JeanCN, Mona, MonaCN, Raiden,
Rosaria, RosariaCN. `ls core/src/data/IniFixData/` is the current answer; this sentence will go

### Each character owns a folder (2026-09-08)

`IniFixData/` and `IniParseData/` are one directory per character, on both the `src` and the
`include` side:

```
core/src/data/IniFixData/
    GIMICharFixer.cpp      <- shared by 13 characters, stays at the top level
    DarkDiffuse.cpp        <- shared by Ningguang AND NingguangOrchid
    JeanShading.cpp        <- shared by Jean AND JeanCN
    Jean/JeanFixer.cpp
    JeanCN/JeanCNFixer.cpp
    GanyuTwilight/GanyuTwilightFixer.cpp
    ...
```

**The rule: a character's own files live in its folder; a file used by MORE THAN ONE character stays
at the top level of `IniFixData/`/`IniParseData/`.** That is what keeps `GIMICharFixer`,
`GIMICharParser`, `DarkDiffuse` and `JeanShading` where they are -- each is shared. A helper used by
exactly one character belongs inside that character's folder.

So the include is `AGRemapCore/data/IniFixData/<Name>/<Name>Fixer.h`, and a new character means a
new folder in four places (`src`/`include` x `IniFixData`/`IniParseData`) plus its `.cpp` paths in
`core/CMakeLists.txt`, which lists sources explicitly rather than globbing.

The character folders are keyed by **mod type**, not by family: `Jean`, `JeanCN` and `JeanSea` are
three folders, because they are three characters. `Ganyu` has a parser folder and no fixer folder --
its remap is not built yet.
stale. Copy whichever existing one matches your character's *shape* (see the two shapes below), and
note **Jean/JeanCN are the only pair carrying a `texEdits` row**, so they are the ones to read if
your character needs a texture rewritten. A real generator is roughly an order of magnitude
larger than the stub it replaces, which is why each character gets its own file rather than living
in the table's own translation unit. Keep the `Ini*BuilderFuncs::<name><version>` declaration in the
table header (the table refers to it by that name) and put only the *definition* in the new file;
expose it as `<Name>Parser::vX_Y()` / `<Name>Fixer::vX_Y()` for discoverability. **A new `.cpp` needs
a `core/CMakeLists.txt` entry** — the source list is explicit, not a glob.

Adding a row breaks `core/tests/BuilderData_test.cpp`'s hardcoded row/version counts. Nothing builds
`core/tests/*.cpp`, so it fails silently — see [Testing](../Testing/CLAUDE.md).

<br>

## Before writing anything: get the hashes and indices

A remap cannot work without them, and they are the one input this repo does not derive.

They come from the **GI-Model-Importer-Assets** checkout (ask the user for its path;
`PlayerCharacterData/<Character>/hash.json` is the file). Populate
`core/src/data/HashData.cpp` and `core/src/data/IndexData.cpp`.

**`hash.json` is a moving snapshot, not a per-version record.** Its `draw_vb`/`ib` are whatever the
*latest* game version uses, while `HashData.cpp` is keyed by version. Do not file everything under
the character's base version and hope. **Use that repo's own git history** to see what each bump
actually changed:

```bash
git log --oneline -- "PlayerCharacterData/<Character>/hash.json"
git diff <older> <newer> -- "PlayerCharacterData/<Character>/hash.json"
```

For Raiden this showed the 4.1 commit changed *only* `draw_vb` and the 4.3 commit *only* `ib`, with
`texture_hashes` and `object_indexes` untouched across the entire history — so those belong at the
4.0 baseline, and only two rows belong at the later versions. Guessing would have mis-filed 20 rows.

`object_indexes` maps positionally onto `object_classifications`. Cross-check against the
`<Character><Obj>-ib=*.txt` dumps' `first index:` headers, which are independent of `hash.json`.

<br>

## The download assets (`Data/Mod Downloads`)

Step 3 of `Docs/src/createRemap.rst` -- the textures and binaries a fix can *download* for the
character it is remapping onto. The layout is `Data/Mod Downloads/GI/<CharFolder>/<X_Y>/`: one
folder per download character, one subfolder per game version. The sources are the same
**GI-Model-Importer-Assets** checkout the hashes come from (`PlayerCharacterData/<AssetFolder>/`).

**Three separate name spaces collide here and none of them can be composed from another**, so
copying one asset in means resolving all three rather than string-formatting the character's name:

- **Derive the destination file prefix from the files already in that version subfolder**, never
  from the folder name. `AyakaSpringbloom/4_0` uses `AyakaSpringBloom` (capital B) while
  `AyakaSpringbloom/5_4` uses `AyakaSpringbloom`; the `Raiden/` download folder holds
  `RaidenShogun`-prefixed files (its `4_0` is byte-identical to `RaidenShogun/4_0`). Anchor on
  `*Position.buf` / `*Blend.buf` / `*Head.ib`, and fall back to `*HeadDiffuse.dds` -- `Nilou/5_4`
  is a `.dds`-only folder with no buf/ib to anchor on.
- **Glob the asset-side file, don't compose its name either.**
  `GaMing/GamingFaceHeadDiffuse.dds` and `RosariaCN/RosariaFaceHeadDiffuse.dds` are each named for
  something other than their own folder.
- **Asset folder names differ from download folder names**: `Ayaka` -> `KamisatoAyaka`,
  `Raiden` -> `RaidenShogun`. Every other character matched 1:1 as of 2026-09-06.

Two more things that look like mistakes and are not:

- **CN variants legitimately share the base character's texture.** Amber/AmberCN and
  Rosaria/RosariaCN faces are md5-identical *in the asset repo itself*, so writing the same bytes
  under both prefixes is correct -- don't "deduplicate" it.
- **Nine skins have no face texture of their own**: five with no asset folder at all (CherryHuTao,
  JeanSea, KiraraBoots, NilouBreeze, XianglingCheer) and four whose asset folder ships no
  `*FaceHeadDiffuse.dds` (GanyuTwilight, KleeBlossomingStarlight, ShenheFrostFlower,
  XingqiuBamboo). The maintainer's ruling (2026-09-06) is to fall back to the base character's
  texture, renamed to the skin's own prefix. Where a character has several version subfolders the
  **newest** is the target -- the asset repo only ever holds the current game version.

**Putting a file here does not wire it up.** Downloads are registered per character in
`core/src/data/IniParseData/<Name>/<Name>Parser.cpp` -- but the boilerplate lives in
**`tools/DownloadTools.h`** as of 2026-09-06, so a new character writes only its own choices:

```cpp
add({"", "head"}, "ps-t0", "Diffuse", "HeadDiffuse", ".dds");
add({"", "blend"}, IniKeywords::Vb1, IniKeywords::Blend, "Blend", ".buf",
     DownloadTools::bufResourceKVPs(32), DownloadTools::blendRefKVPs(vertexCount));
```

`DownloadTools` owns the GitHub base URL, the `DownloadConfig`, the `RemapDL` naming
(`fixedFileName`), the URL layout (`urlPath`), the common resource `KVPs`, and `vertexCountOf`;
`DownloadStore` owns the `unique_ptr`s, because `GIMIParser::downloads` holds **borrowed** pointers.
Two things it deliberately will not do for you: `urlPath` takes the character folder and the file
prefix **separately** (`Raiden/` holds `RaidenShogun`-prefixed files), and it does not guess which
`ps-tN` anything hangs off.

Do **not** alias it as `Downloads` inside a parser class -- `GIMIParser` already inherits that name
for the borrowed-pointer map, and the inherited one wins. Spell out `DownloadTools::`.

The legacy pure-Python table is `api/src/py/FixRaidenBoss2/data/FileDownloadData.py`, keyed modType -> part
(`"head"`/`"body"`/`"dress"`) -> texture register (`ps-t0`, `ps-t1`, ...). As of 2026-09-06 neither
carries a `"face"` row anywhere, even though `AmberParser.cpp` already treats `tex_face_diffuse` as
a hash swap -- so the `<Prefix>FaceDiffuse.dds` files committed on both branches are present but
referenced by nothing. Which `ps-tN` a given character's face sits on is not derivable from the
folder contents; ask rather than guess. (Coverage is complete as of 2026-09-06: all **44** GI
character folders now ship a `*FaceDiffuse.dds`. They were added deliberately -- the repo used to
omit face textures to save space, and the fix now needs them -- so wiring them up is pending work,
not a mistake to undo.)

**The pure-Python `FileDownloadData.py` has no face rows and never will.** The face textures did not
exist in the downloads back then and fixing faces was not necessary, so its absence there is not a
gap to mirror -- it is simply older than the problem. Add the row to the character's C++ parser:

```cpp
add({"", "face"}, "ps-t0", "FaceDiffuse", "FaceDiffuse", ".dds");   // GI/<Char>/<X_Y>/<Prefix>FaceDiffuse.dds
```

Amber has one. **Raiden deliberately does not** -- the maintainer's call, and her parser has no
downloads at all.

**Before you eyeball a face diffuse, read
[Texture Editing](../TextureEditing/CLAUDE.md)'s first section.** These files put a *blush mask*
in their alpha channel rather than transparency (alpha averages ~3/255 on
`Amber/4_0/AmberFaceDiffuse.dds`, with zero fully-opaque pixels), so a straight `.dds` -> `.png`
conversion renders the face **blank** and looks exactly like an empty or broken texture. Use
`Tools/TexConverter` (its `--alpha` defaults to `drop` for precisely this reason) rather than
concluding the asset is bad.

**Downloads were inert on the C++ path until 2026-09-06, and the symptom was silence.** A
parser recorded them onto `IniFile::getFileDownloads()`, but `RemapService::fixResources` walked
only `getResources()` -- so a download was written into the `.ini` file as a
`[Resource<Mod><Name>RemapDL]` section and the file was never fetched. `_fixResource` had always
known how to run one; nothing ever handed it one. `fixResources` now screens both lists, and
**downloads go first**, because a resource can be built *from* a downloaded file --- in the other
order the edit finds no file and silently writes nothing. If you add a download and see its
`RemapDL` section but no file on disk, check that ordering first.

<br>

**The first WuWa download folders exist (2026-09-19): `Data/Mod Downloads/WuWa/Sanhua/2_5` and
`.../SanhuaExorcist/2_5`**, and they are a different shape from a GI folder because a WWMI character
is ONE mesh with per-component draw ranges: nine whole-mesh buffers (`<Name>Index.buf`, `Position`,
`Blend` at 8 bytes a vertex in the merged skeleton, `Vector`, `Color`, `Texcoord`, the three
shape-key buffers), every texture the asset ships as `<Name>Texture<hash>.dds` -- named by the hash
the game binds it under, which is how a WWMI mod names them and how the prototype's role table keys
them, rather than by a role somebody judged -- and the asset's own `Metadata.json` and
`TextureUsage.json` as the manifest. The buffers are the identity mod's, byte for byte, which is the
proof a WuWa folder has: no golden to rebuild, but the same files rendered clean on Sanhua. See
`Data/Mod Downloads/WuWa/README.md`. **Nothing fetches them yet**: `DownloadTools::urlPath`
composes `GI/<char>/<version>/...` and needs a game folder first.

**`Data/Mod Downloads` is what users download from `master` at run time** (`DownloadTools`' base URL,
`github.com/.../raw/master/Data/Mod%20Downloads`). Until 2026-09-18 the release branch was the
pure-Python `nhok0169` and a data-only change had to be committed on both branches; since
`development` was merged into it and it was renamed `master`, an asset change goes to `development` like
anything else --- but it is not live for users until the next merge to `master`, so a remap that needs a
NEW download is not usable from a release until then.

<br>

### A GAME UPDATE REHASHES THE SHADERS TOO, AND THAT IS WHERE A WUWA FIX LIVES (3.7, 2026-10-01)

Every WuWa fix binds the mod's textures through the TARGET's shaders:
`[ShaderOverridePassN] hash = <vertex shader>` sets a `filter_index`, and each texture command list
is `if vs == <that index>`. WuWa 3.7 rehashed the shaders along with ChisaParfait's vertex buffer,
and of the hashes in the four configs **2 of 46, 2 of 30, 0 of 6 and 0 of 7** still existed. So `vs`
never took a filter_index, every texture list was skipped, and each remapped mod drew the mod's
GEOMETRY with the TARGET's own art -- Chisa's school uniform in ChisaParfait's pink, with the vertex
groups perfect throughout. **It reads as a texture bug and it is a shader bug.**

**Do not re-derive the configs to repair this.** Which pass of a slot sets which register, which role
sits where, which passes bind only globals -- none of that moves when the hashes do, and redoing it
by hand is how the kimono came back yellow. Substitute the hashes, and pair the passes with
`Tools/Misc/Diagnostics/` + the scratch tools this used:

| key | what happened |
| --- | --- |
| every `ps-t` the draw has bound | 8 of 30 unmatched -- the columns include registers the draw INHERITED, and the old dumps are of the overworld while a 3.7 overworld dump kills the game |
| the component's draw ORDER | 1 conflict, and 4 draws whose `ps-t0` is a different texture before and after |
| the character's own textures | 9 refused -- shared ramps and sheens are "its own" too |
| **what the draw SETS, as ROLES** | **this one.** `wwmiPassLayout` says which registers a draw set rather than inherited, and a role is a property of the character, not of the scene |

Validate the derivation the way habit 34 asks: **run it on the OLD dump and require it to reproduce
the config already in the tree.** It did -- same slots, same passes, same role layouts -- and the old
and new tables then came out structurally identical for every character, so the pairing is exact.
For a pair whose download folder came from WWMI-Assets (Sanhua's), a texture hash names no role at
all, and the SIZES of the textures a pass sets are the version-proof key instead.

Two cross-checks that cost nothing and are worth taking: a shader several characters draw with must
come out the same in two unrelated derivations (`21176cf68a65ab7a -> f8c96a270bf847dd` and the face
pass `374a4f8fc9a5ea6a -> ed1c0f8b2ba08ac4` did), and a MERGE substitutes cleanly while a SPLIT
cannot -- 3.7 merged ChisaParfait's front-hair and hair shaders into one and split Chisa's into two,
and the split needs the second slot corrected by hand because one old hash has to become two.

### AND A MOD MADE BEFORE THE UPDATE IS DEAD WHATEVER THE FIX DOES (2026-10-01)

`ChisaParfait -> Chisa` drew **nothing at all** after the shader repair -- no body, just the weapon.
It is not a remap bug. A WWMI mod registers itself in `[Present]`:

    if $object_detected
        if $mod_enabled ... else ... run = CommandListRegisterMod   <- sets $mod_enabled = 1

and `$object_detected` is set by the mod's OWN `[TextureOverrideComponentN]` sections, which carry
the hash its author exported with. ChisaParfait's `vb0` moved at 3.7, so those sections match
nothing, the mod never registers, `$mod_enabled` stays 0 -- and every remapped section the fix wrote
begins `if $mod_enabled`. **The remap inherits the mod's own staleness.**

Proved in one step rather than argued: with the mod loaded, the character's own outfit renders
VANILLA. The mod is dead on its own character first.

So a "renders nothing" report on a direction whose SOURCE was rehashed is a question about the mod,
not the fix, and the first thing to do is equip the source's own outfit and look. The three
ChisaParfait mods that exist are all 3.5-era, which is why that direction cannot be checked in game
until one is re-exported -- or until the fix updates the mod's own sections to the source's current
hash, which is what the maintainer's `25fix` / `wwmi_fix_23` tools do and is a decision rather than a
bug.

<br>

### "THE MOD LOOKS WRONG ON ITS OWN CHARACTER" WAS THE LIVE TEXTURE HASHES, AND A DUMP SAYS SO IN MINUTES (2026-10-05)

Every Sanhua mod rendered the GAME's textures at the mod's UVs on Sanhua herself at WuWa 3.7: gold
smears on a skirt, a washed-out blouse. A WWMI-Tools mod binds its textures through
`[TextureOverrideTextureN] hash = <game texture>` sections that `CheckTextureOverride` fires, so a
hash the game no longer binds is a texture that silently never arrives. Four mods carried pre-2.5
hashes and two had been moved to WWMI-Assets' 2.5 hashes by `wwmiTextureFix.py` in September, and
**all six were wrong**: with texture quality on Ultra High the game binds the "live" hashes, the ones
3DMigoto computes after a texture's mips have streamed in (`b0828323` where the asset repo says
`ae6e9014`). They had been measured on 2026-09-20 and filed only as `live -> asset` entries in the
lineage table, which a tool moving mods TO the asset hashes cannot use.

`Data/Mod Downloads/WuWa/Sanhua/SanhuaLiveHashes.json` is the `asset -> live` table, re-confirmed
off a character-menu dump of the base outfit (`FrameAnalysis-Sanhua37Base-2026-10-05-012744`), and
`wwmiTextureFix.py --live <it>` adds a `[<section>Live]` twin to each override, so a mod works at
either texture setting. The live hashes went into `SanhuaTextures.cpp`'s role table too: without
that, the remap fix would no longer recognise an updated mod's textures. The order for a mod that is
already remapped is undo, then the tool, then the fix again. All eight Sanhua mods came out with
remapped bindings and blends identical to before.
SanhuaExorcist's five mods had the same fault and got the same treatment
(`SanhuaExorcistLiveHashes.json`; her live hashes were already in her role table). In game, qiming
went from pale hair and smeared pink arms to its own art. One of them, `SanhuaExorcist3`, looked the same
before and after, because none of the parts on screen used the overrides that changed. **A single
before/after that matches proves nothing; pick a mod whose visible parts are bound by the overrides
the tool moved.** Both characters' OLDER generations are filed in `HashData` now, ChisaParfait's
shape. (Their current and live hashes were kept out at first, "which would make them remappable"; since
2026-10-28 every role-table hash is filed -- current as `<role>`, live as `<role>Live`, undated older ones as
`<role>Old` -- so `WWMIParser` classifies a texture override into the `("texture", <role>)` graph by its
hash, and an override of a hash nobody filed into the catch-all `("texture", "")`. Nothing remaps them: the
fix's `hash` remap runs over the slot sections only.) Over the
13 mods' pristine copies the remap output did not move, because the configs' role tables already
held every one of them.
**Check the dump's `vb0` before reading it**: the first attempt was taken with the outfit menu
showing the SKIN's card and caught SanhuaExorcist (`b101dcf3`), so none of Sanhua's hashes were in it.

And the RabbitFX cloak mod (`Sanhua3`) found the second half the same day. Its mesh `.ini` binds
no textures. A namespaced `SanhuaCloak.ini` one folder up overrides the SAME draws (source `vb0`
hash plus `match_first_index`) and hands its bangs, hair and bodice art to RabbitFX by name. The
parser has only read the `.ini`'s own files since 2026-09-29, so those roles fell back to
downloading Sanhua's GAME textures. The parser now reads the `.ini` files LINKED to the mesh's (since 2026-11-02:
the LOD files reference the cloak's `sanhuacloak` namespace; until then, the files beside it and two folders up),
takes only sections on one of this file's own draws, and
only the registers `WWMITextureFacts::registerRoles` names. Sanhua's facts gained the RabbitFX
names (her `Lightmap` is the mask; component 6 is left out, its "Diffuse" is the ramp). Only Sanhua3
moved among the eight Sanhua mods.

<br>

### A MOD THAT ARRIVES ALREADY FIXED IS A DIFFERENT INPUT, AND IT IS THE ONE THE MAINTAINER HAS (2026-09-30)

A fix undoes first, and the undo removes **every section a previous fix named**. So anything the
parser reports out of an already-fixed `.ini` may be about to disappear, and a fixer that reuses it
writes a reference to something the same run deletes.

That is not hypothetical. `wwmiSweep.py`'s reference check over the two corpora found **65
registers bound to sections nothing declares** -- `ps-tN = Resource<Role><Target>RemapRef`, in two
mods, and the two are exactly the ones whose folders arrive already fixed (`Chisa9`, `Sanhua3`).
In game that register keeps whatever was last bound to it, so the part renders with another part's
art and the log says nothing. **Every mod in the maintainer's live folders is in that state**, which
is why a corpus of freshly-downloaded mods will never show it.

The rule: **the fixer may not REUSE a previous fix's section name, and must not drop the FILE
either.** A `RemapRef` section exists precisely to point at one of the MOD'S OWN textures, so the
first version of this fix -- which filtered those sections out in the PARSER -- lost the texture
with the section, and every role so served fell back to downloading the GAME's over the mod's art.
The corpus said so at once: the mod came back with zero declarations and zero references, which is
the shape of textures quietly becoming downloads. The test belongs where the file can fall through
to a fresh declaration, in `WWMIFixer`'s `assignRole`.

`IniNamingTools::looksRemapped(name, modNames)` is that test, and it is the **undo's own**, moved out
of `RemapIniRemover` so both can ask it -- the two cannot disagree about what is about to be removed.
A bare `Remap` anywhere in the name is deliberately NOT the test; see the 2026-09-20 note on WWMI's
blend remap.

**And fixing it exposed a second one: the texture folder was being voted on by BUFFERS.**
`readTextureFolder` counted every resource the `.ini` declares, a mod's `Meshes/*.buf` included, and
was only ever right because an already-fixed mod's previous `RemapDL` / `RemapTex` sections were
being counted as the mod's own -- many of them, all textures, outvoting the buffers by accident.
The moment those stopped counting, five mods wrote every texture they own into `Meshes/`. Two of
them (`Chisa2`, `ChisaParfait2`) had been doing it all along. **A vote has to be taken among the
things the question is about.**

<br>

### Proving a NEW download folder, without a golden to compare against (2026-09-14)

The conversion from a character's asset dump to its `Data/Mod Downloads` folder is
`Tools/Misc/Prototypes/identityMod.py`'s, minus the `.ini`: the vb0 dump's vertex splits into
`Position.buf` (40 bytes) + `Blend.buf` (32) + `Texcoord.buf` (measured, 12 or 20), and each
object's ib is written as R32_UINT whatever the game's own format was. A skin of several components
gets one buffer set per `hash.json` entry with a `position_vb`, named `<Prefix><Component><Part>`;
a classic character's component name is the empty string, so one loop writes both shapes.

**A new character has no golden, so prove the pipeline on the characters that do.** Rebuilding six
shipped folders from their sources reproduced them byte-identically -- Diluc, Amber, Klee (10 files
each), Ganyu (13), Yelan (16) and, for the multi-component path, YelanTranquil (23). That is the
check that makes the seventh folder trustworthy, and it costs one `--check` run per character.

**Then verify the new folder a second way, not the same way twice.** Re-running the same reader
proves nothing. Parse the dump text by hand -- no `VbFile`/`IbFile` -- rebuild the bytes and compare:
that caught nothing on Bennett (all 18 binaries matched, including the R16 -> R32 index conversion)
but it is the only check that could have. The `.dds` files are straight copies, so md5 them against
the asset folder.

**On WuWa that second way is a tool now: `Tools/Misc/Diagnostics/wwmiCheckDownload.py` (2026-09-30).**
3DMigoto writes each bound vertex and index buffer WHOLE, once per draw call, so a download folder's
`Position`, `Vector`, `Color`, `Texcoord` and `Index` must be byte-identical to a slot the
character's own draws bound -- nothing in that path goes through WWMI Tools, which is the point.
`Blend.buf` deliberately is not one of them (the extractor rewrites each component's local bone ids
into the merged skeleton: 47.7% of ChisaParfait's bytes differ from the raw `vb4`), nor are the three
shape key buffers, which are rebuilt sparse; the tool names those as derived and exits 1 on anything
else. It also prints each buffer's SLOT HASH, which is what a `HashData` row needs. It was proved the
way habit 34 asks: it FAILS on `ChisaParfait/3_5` against the same 3.7 dump that `3_7` passes.

**AND A GAME VERSION THAT "REHASHES EVERYTHING" MAY HAVE MOVED ONE CHARACTER (WuWa 3.7,
2026-09-30).** The 3.7 update changed WuWa's model system and every WuWa mod stopped matching, which
reads as a rehash of the lot. Re-dumped and rebuilt: `Chisa`, `Sanhua` and `SanhuaExorcist` are
**byte-identical** to their shipped folders, hashes included, and only `ChisaParfait` moved -- `vb0`
`e611d493` -> `95ecef77`, with small edits to `Position` / `Texcoord` / `Color` /
`ShapeKeyVertexOffset` and every count, offset, texture and other hash (`cb4`, `shapekey_offsets`,
`shapekey_scale`) unchanged. **A mod not matching says nothing about which asset moved**: what said
it was re-dumping each character and running `--check` against its own folder, four dumps and about
twenty minutes. The trap that nearly hid it: an earlier narrow dump taken in the OVERWORLD with the
skin equipped reported "Chisa 4 of 56 hashes present, Sanhua 0 of 4" -- those characters were simply
never drawn in that frame, and absence from a dump is not evidence about a hash. The three unchanged
folders rebuilt from fresh dumps are also the pipeline proof the new folder needs, in place of the
six GI folders.

Two things measured on Bennett that are not guessable:

- **The Texcoord stride is per COMPONENT, and differs inside one skin.** BennettAdventure's `Body`
  is 20 and its `Bang` is 12; YelanTranquil's Bang is 20. Carrying a neighbour's number over is
  wrong.
- **A component with an empty `texture_hashes` list borrows another's**, and gets no texture files
  of its own. BennettAdventure's Bang and Eye both do, exactly as YelanTranquil's do.

And the version folder is the one thing here that the data cannot tell you: base characters are all
filed under `4_0` (verified -- `4_0` holds the CURRENT dump even for characters whose geometry
hashes moved later, as Bennett's did at 4.1 / 4.3 / 4.4), while a skin takes its own release
version. **Ask which one.** The dump files' dates are suggestive and not decisive.

<br>

## The parser

One `GIMIParser` per (character, version). Its whole job is to say **which sections belong to which
mod object**, using one `GIMISectionClassifier` that works two ways at once:

- **`hashKeyOnlyToModObj`** — for objects a hash names outright. `blend` is the usual case: its
  `blend_vb` hash identifies it and nothing else.
- **`indexKeyToModObj`** — for objects that *share* a hash and need a `match_first_index` to tell
  them apart. `head`/`body`/`dress` all draw from one `ib`, so they go here, keyed by the last two
  index columns of their own `Indices` row — `(component, object)`, which *is* the mod object.

**Set `disjointModObjs = false`.** 3dmigoto reads only the first `hash`/`match_first_index` pair in
a section and applies it to every branch, ignoring its own `if`/`else` grammar — so a section that
spells out a different pair per branch does not actually cycle mod objects the way its author
intended. Attributing such a section to every object it names is what a reader expects, and costs
nothing in practice because nobody writes that structure (anyone who tries hits the same 3dmigoto
bug and stops).

A parser subclass has to **own its `IniFileParseContext` and its classifier** — `GIMIParser` holds a
bare `Context*` and stores obj-target funcs as `std::function`s, and a `Factory` hands back only the
parser. Declare the context before the constructor body so `setCtx` can take its address.

**On `("", "other")`** — a catch-all mod object for sections carrying one of the character's hashes
that no other mod object claims (Position/Texcoord/IB/VertexLimitRaise and friends). Add it *only
when those sections genuinely need their hash or index remapped.* Raiden does not: the 6.1 change
was the NNFix handling, the fix historically only touched the blend, and an `("", "other")` there
emitted sections byte-identical to the originals — pure `.ini` bloat. Other characters do need it.
Ask rather than assume.

<br>

## The fixer

One `GIMIFixer` subclass per (character, version), owning **everything it hands over by pointer**:
its `IniFileFixContext`, every edit, and every group edit. Declaration order is load-bearing twice
over — the context before the constructor body, and every edit before whatever points at it.

A fix is built out of these pieces:

| Piece | What it does |
| --- | --- |
| `GraphRename` | **Turns the copy into the remap.** Without it nothing is generated at all |
| `RegAssetRemap` | Rewrites `hash`/`match_first_index` onto the target mod's equivalents |
| `ResRegCollect` + `VGRemapBlendReplace` | Collects `vb1` and builds the remapped `Blend.buf` |
| `RegRemove` / `RegDelimitedAdd` | The per-character register surgery (eg. NNFix placement) |
| `hiddenModObjs` | Comments out originals the fix *replaces* rather than adds beside |

### Two shapes of remap, and almost everything follows from which one you have

Raiden and Amber are the two worked examples, and they differ in one fact that then decides four
separate design questions. **Ask it first:**

> Does the remap keep the source's `hash` and `match_first_index`, or replace them?

- **Keeps them** (Raiden -> RaidenBoss). The target shares the source's geometry and only the blend
  weights differ, so the original and the remapped section trigger on *the same draw*.
- **Replaces them** (Amber -> AmberCN, and every CN-skin character). The target is a genuinely
  different model with its own hashes.

| | Keeps hash/index | Replaces hash/index |
| --- | --- | --- |
| `hiddenModObjs` | **Required.** Both sections fire on the same draw; hiding the original is what stops the double draw | **Must not.** They can never both fire, and hiding the originals breaks the mod on the character it was built for |
| `RegAssetRemap` | Usually just the blend's `hash` | The `hash` of every object -- but see below, **never** the index |
| `match_first_index` | Left alone | Rewritten per mod object, with a **forward** lookup |
| `("", "other")` | Skip it -- an empty remap is wasted `.ini` space | Usually needed; those sections have hashes too |

### `RegAssetRemap` is right for a hash and wrong for an index

`ModMappedAssets::replace` is *reverse-then-forward*: look the old value up to find which row owns
it, then forward that row's key onto the target.

- For a **hash** the reverse step is the point. The value is what tells you which *kind* of hash it
  is (`ib` / `blend_vb` / `position_vb`), which a mod object cannot tell you, and hashes are unique
  so the lookup is unambiguous.
- For an **index** it is both ambiguous and unnecessary. `0` is *every* character's head index, so
  the reverse lookup fails and writes the literal `IndexNotFound` into a numeric field. And an
  index's meaning **is** its mod object, which the fixer already knows.

So do the index with a forward lookup and `RegNewVals`, per mod object:

```cpp
std::optional<std::string> target = indices->get({toModName_, modObj.first, modObj.second}, toVersion, false);
if (!target.has_value()) { continue; }   // no row on the target is a real answer -- leave it alone
```

`RegNewVals`' `addNewKVPs = false` default is what stops a section with no `match_first_index` of
its own from sprouting one.

### One `GraphRename` per resource kind

`IniNamingTools` has `getRemapFixName`, `getRemapBlendName`, `getRemapPositionName`,
`getRemapTexcoordName` and `getRemapIbName`. Using the generic `getRemapFixName` everywhere compiles,
runs, reports success and produces `…AmberIBAmberCNRemapFix` where every other tool expects
`…AmberAmberCNRemapIB`. `("", "other")` is the one object that genuinely wants the generic name.

### `("", "other")` is many hash types to ONE mod object

It is not a catch-all in the classifier -- there is no fallback. It is several entries in
`hashKeyOnlyToModObj` pointing at the same `ModObj`:

```cpp
{DrawHashKey,        otherObj},   // draw_vb          -- VertexLimitRaise
{FaceDiffuseHashKey, otherObj},   // tex_face_diffuse -- the face's diffuse override
```

**Deduplicate when building `modObjs` from that list**, or the parser is handed the same graph twice.
These sections are a hash swap with no geometry, no index and no resource behind them, which is why
one shared graph is enough.

### The trailing fix call after the last `drawindexed` -- harmless for `NNFix`, NOT for `ORFix`

**This section reversed on 2026-09-08. An earlier revision said the trailing call was correct and
must not be "fixed"; that was true of `NNFix` and false of `ORFix`, and the rule has changed.**

`RegDelimitedAdd` adds its `KVP` before every delimiter **and once at the end of every path-terminal
part** -- including when the delimiter is that part's last `KVP` and the stretch after it is empty.
A section ending in `drawindexed` therefore renders as:

```ini
run = CommandList\global\ORFix\NNFix
drawindexed = auto
run = CommandList\global\ORFix\NNFix
```

That extra call really is a no-op for `NNFix` (confirmed in game 2026-09-06). **`ORFix` is not the
same**: it swaps the diffuse and lightmap registers on *every* call, so a surplus call leaves them
swapped, and the model renders green and yellow. GanyuTwilight re-issues `ORFix`, and that is how
this surfaced.

So `RegDelimitedAdd` now takes **`pathEndOnlyWhenUndelimited`**, and `GIMICharFixer` passes `true`
for the mandatory libraries:

- **`false` (the default)** -- every delimiter-free segment holds the addition, the last one
  included. This is what the ~14 tests in `test_RegDelimitedAdd.py` pin, and it is what the bound
  Python class still does for every external caller. Unchanged.
- **`true`** -- before every delimiter, and at the end **only for a path that never delimits at
  all**. That last clause is load-bearing: Mona and Rosaria have no `drawindexed` anywhere, so the
  end-of-path addition is the *only* thing that places `NNFix` for them. "Never add at a path end"
  would silently drop it.

The condition has to consult the callee, not just the part: a `TextureOverride` that draws nothing
itself has still drawn by the time control returns from the `CommandList` it ran.

`RaidenFixer` builds its own `RegDelimitedAdd` and was deliberately left on the default -- it has no
A/B fixture to prove a change against, and it documents the same rule in a comment. Worth revisiting
if you touch it.

**Do not read a line-count difference here as a behaviour difference.** Old writes the call in the
two `$Tight` branches; we write it in the six `ib` branches. A path executes exactly one of each, so
`6 vs 2` in the `.ini` is `1 vs 1` at runtime. Trace the execution order along one path before
concluding anything -- see "Count per path, not per line" below.

### The three external libraries are NOT one rule: two are mandatory, one is opt-in

`NNFix`, `ORFix` and `TexFx` all live under `CommandList\global\...` / `CommandList\TexFx\`, and it
is tempting to place all three the same way. That is wrong, and it shipped wrong.

| | Mandatory? | Placed by | Keyed on |
| --- | --- | --- | --- |
| `NNFix`, `ORFix` | **yes** -- re-issued for every drawn object | `RegDelimitedAdd` | the draw call |
| `TexFx` | **no** -- the modder opts in | `RegSurroundedAdd` | its own registers |

`TexFx` owns two dedicated registers, `ps-t69` and `ps-t70` (`IniKeywords::PsT69` / `PsT70`). A
modder opts into the library **by binding them**, so a `TexFx` sub-command belongs only after one of
them is bound, and nowhere at all when neither is. It does not have to be the last thing on the
path. That is exactly an any-of "must come before" group:

```cpp
RegSurroundedAdd<>(
    RegSurroundedAdd<>::Additions{{IniKeywords::Run, path}},
    RegSurroundedAdd<>::RegMap{},   // beforeRegs
    RegSurroundedAdd<>::RegMap{},   // afterRegs
    false,                          // latest
    RegSurroundedAdd<>::RegMap{{IniKeywords::PsT69, {}}, {IniKeywords::PsT70, {}}});  // optBeforeRegs
```

Placing `TexFx` like `NNFix` put six `TN.0` calls on GanyuTwilight's head where one belongs.

**And never delete a mod's own `TexFx` call.** `removeFixCalls_` strips the source's fix-library
calls so the fixer can re-issue its own, which is right for the two mandatory ones. Matching `TexFx`
by folder also deleted `run = CommandList\TexFx\Transparency.0` -- a feature of somebody's mod, that
this fixer never re-issues and therefore cannot duplicate. The predicate strips ORFix/NNFix plus
**only the `TexFx` sub-commands this character's `objFixCalls` names**, and leaves the rest alone.

### Where `drawindexed` goes decides whether the mod's own effects work

The single most expensive lesson of the GanyuTwilight session. A mod's `CommandList` often sets
things up *after* its geometry bindings:

```ini
[CommandList<Mod>Dress]
if $top == 0 ...
    ib = ResourceDressIB.0
    ps-t0 = ...
endif
if $DressTransparency == 1
    ps-t69 = ResourceDressTransparency
    run = CommandList\TexFx\Transparency.0
endif
```

Unfixed, nothing in this section draws -- the draw lives in the shared `[CommandList<Mod>IB]`, which
runs once this section has **returned**. So `ps-t69` and `TexFx` are in place before any geometry is
rendered.

Re-issuing the draw **inside the `ib` branches** puts it ahead of that block, and the dress is drawn
before its transparency exists. The mod looks right and the transparency silently does nothing.

So the draw is re-issued with **`RegFillMissing`**, which places it after everything the section
sets up -- see [Ini Graph Editing](../IniGraphEditing/CLAUDE.md)'s "one placement per graph" section
for the bubble-up that makes that work.

**The old script derives the draw from `ib` and has this bug.** Its `IbRemapData` /
`IbDrawIndexedRename` chain was simulating `RegFillMissing` with the filter tools it had -- it had no
`RegFillMissing` and no complex graph filters. Reproducing its topology (which an A/B rewards) also
reproduces the bug. **The old script is a reference, not a specification**; see
[Overview](../Overview/CLAUDE.md)'s habit on agreement not being correctness.

### Count per path, not per line

Every count in this domain is a count along one **execution path**, and the `.ini` is not laid out
per path. Two arrangements that differ wildly by `grep -c` can be identical at runtime:

```
old:  TO[ORFix] -> CL[draw, ORFix($Tight)] -> TO[draw]      = ORFix, draw, ORFix, draw
new:  TO[     ] -> CL[ORFix(ib), draw]     -> TO[ORFix, draw] = ORFix, draw, ORFix, draw
```

`grep -c ORFix` says 16 vs 20; the runtime says one call before each draw, both ways. Before
reporting a divergence, write out the order in which 3dmigoto executes one path -- `TextureOverride`
KVPs in order, stepping into each `run =` where it appears and continuing after it returns.

### The face diffuse: white cheek spots are a REGISTER SWAP, not a bad texture

A problem that is **not** in the pure-Python original: character faces show white shiny spots on
the cheeks.

**Read this before you touch it, because the obvious diagnosis is wrong and was built, shipped and
thrown away once already (2026-09-06, replaced 2026-09-07).** The blush mask really does live in
the face diffuse's alpha channel and really is opaque, so "erase the mask -- set alpha to 1" is a
fix that *sounds* right, produces a plausible edited `.dds`, and is not what is wrong. What is
wrong is that **GI 6.x swapped which register the shader reads the face diffuse and the face
lightmap out of.** A section still binding its diffuse to `ps-t0` is handing it to the slot the
shader now treats as the lightmap, and the mask in its alpha channel is what comes back as the
spots.

So the fix is a **two-way `RegRemap` over the face graph** -- `ps-t0` -> `ps-t1` and `ps-t1` ->
`ps-t0` -- and nothing else. It is one of the things the external `NNFix` library does under the
hood ("an overglorified RegEdit", in the maintainer's words), which is also why a mod that calls
NNFix for itself was never showing the bug.

Two pieces:

1. **Parser** -- give the face a mod object of its own, keyed by the `tex_face_diffuse` hash:
   `hashKeyOnlyToModObj = {..., {FaceDiffuseHashKey, faceObj}}`. It draws nothing; the object exists
   only so the fix can reach the registers its graph binds.
2. **Fixer** -- a `RegRemap` in that mod object's edit list, alongside its `GraphRename`:

   ```cpp
   using RemapTo = RemapList<std::string, std::string>;
   faceRegSwap_ = std::make_unique<RegRemap<>>(
       std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
           {"ps-t0", RegRemap<>::KeyRemapValue(RemapTo{"ps-t1"})},
           {"ps-t1", RegRemap<>::KeyRemapValue(RemapTo{"ps-t0"})}});

   iniEdits.edits[FaceObj] = {renameAdapter_.get(), faceSwapAdapter_.get()};
   ```

Four things worth knowing (plus a fifth, 2026-09-29: **the swap is only as good as the face
section's CLASSIFICATION**. When the two characters of a pair share a face diffuse hash, and their rows
sit in different version buckets, the face was never recognised as the source's and the swap silently
did nothing. `getKey` is fixed for it, but on a new pair, grep the output for the remapped face section
before believing the swap ran. And a face copy that keeps its hash needs the ORIGINAL hidden, and must
not carry a fix-library call. See "YAOYAO <-> YAOYAOBAMBOO", point 9):

- **Both directions must be in ONE `RegRemap`.** `IfContentPart::remapKeys` rebuilds the part in a
  single pass, consulting the rules once per *original* key, so one edit gives a true swap. Two
  edits in sequence collapse both registers onto one.
- **A mod binding only `ps-t0` is the common case, and needs nothing extra.** Every CN mod checked
  has a three-line face section. It ends up binding only `ps-t1`, which is right -- the game
  supplies the slot the mod says nothing about.
- **It reaches every part of the graph.** That matters for Raiden, whose face is a `TextureOverride`
  running a `CommandList` that binds a different texture per `$swapvar` branch: each branch is a
  part of its own and each one gets the swap.
- **Which `ps-tN` is per character.** Read it off the mod's `.ini` file; it is not derivable, though
  every character so far uses `ps-t0`/`ps-t1`. `GIMICharFixerConfig` carries both.

**Hide the original face section.** Every remap here keeps the source's face hash (RaidenBoss has no
`tex_face_diffuse` row because it does not need one; each CN pair shares one outright -- Amber
`1d064079`, Mona `8e116301`, Rosaria `2abd61ee`), so the original and the remap fire on the same
draw. Left visible the original binds the diffuse to `ps-t0` while the remap binds it to `ps-t1`,
and the face gets a diffuse in **both** slots -- worse than the bug being fixed.

**The face diffuse downloads stay** even though nothing edits the texture any more: a mod missing
its face diffuse entirely still wants one, and the download's KVP is added straight into the part
during *parsing* (`GIMIParser::addDownloads`), so the fixer's swap moves it to `ps-t1` along with
everything else. The ordering works out only because of that -- a download applied after the fix
would land on the wrong register.

### Editing a texture

**SIXTEEN of the forty-two classic-template fixers carry a `texEdits` now** -- Arlecchino, Ayaka, AyakaSpringbloom,
CherryHuTao, DilucFlamme, Ganyu, HuTao, Jean, JeanCN, Keqing, KeqingOpulent, Kirara, Klee,
KleeBlossomingStarlight, Ningguang, Xiangling -- so the config route below is the one to reach for;
the hand-built collector after it is for a fix the config cannot express. SEVEN of them also
`texAdds` a texture the mod does not have at all (Ayaka, Ganyu, HuTao, Kaeya, KiraraBoots, Lisa,
Xiangling), and two carry a `positionEdit` (Xiangling, XianglingCheer).

*(Those three lists are worth re-deriving rather than trusting: this paragraph previously said
thirteen and named JeanSea and NingguangOrchid, neither of which has ever carried a `texEdits`.
`grep -rln "config.texEdits" core/src/data/IniFixData/` settles it in one line.)*

```cpp
// {target object, register, edit name, the edit, [compress], [source object]}
config.texEdits = {{"head", "ps-t0", "TransparentHeadDiffuse", &makeHeadTransparent}};
```

Four things about that line, each of which was a bug first:

- **THE REGISTER IS THE ONE THE COLLECTORS SEE, NOT THE ONE THE TEXTURE ENDS UP ON.** Texture
  edits run before the register edits, so a diffuse that this fix later duplicates into `ps-t2`
  or swaps with `ps-t1` is still named `ps-t0` here. Naming the final register collects nothing
  and writes no file.
- **THE EDIT NAME IS PART OF THE RESOURCE GRAPH'S IDENTITY.** Two edits on one object used to
  share a graph named after the object alone, so only the first survived and the `.ini` came out
  with `ps-t1 = Resource...OpaqueBodyLightMap...RemapTex` **referenced and never defined**. In
  game CherryHuTao's body drew with no lightmap, which reads as washed out -- and was reported as
  the sRGB bug below, which it was not. See "the A/B diff cannot see a missing file".
- **`srcObj` (the sixth field) is for a MERGE.** Everything else in this config is keyed by the
  TARGET object, which is exactly right when one source becomes one target and wrong when several
  sources land on one. CherryHuTao -> HuTao edits her body diffuse, her body lightmap and her
  *dress* diffuse, and all three targets are HuTao's `body`; without `srcObj` all three edits fire
  over all three sources. `srcObjRegRemovals` and `srcObjRegRemaps` are the same idea for
  registers.
- **The edit runs on the SOURCE's texture and writes a new file**; it never modifies the mod's own.

#### `obj` is the TARGET, and on a merge that is almost certainly not what you mean

**The single most expensive mistake of the 2026-09-11 batch, and it looks right in every check.**

A `TexEdit`'s `obj` names the object the edited copy ENDS UP on. The edit *names*, though, come
from the pure-Python **parser** row, where they are declared against the object the texture
BELONGS to -- before any merge has happened. On a one-to-one remap or a split those are the same
object and nothing goes wrong. On a merge they can be different objects entirely:

```
AyakaSpringbloom -> Ayaka   objSplits = {{"head", {"body"}}, {"body", {"head","head","body"}}, ...}
```

-- the skin's head is drawn through Ayaka's BODY, and its body through her HEAD. So
`{"head", "ps-t2", "HeadShadeLightMap", ...}` reads perfectly and collects the wrong texture:
the head's shade lightmap edit lands on the BODY's shadow map. In game her neck rendered pale
and flat (`Images/AyakaSpringBloom/6_1/AyakaNeckPale.jpg`), because that lightmap is what shades
it.

**So on a merge, name both: `obj` for where the copy goes, `srcObj` for whose texture it is** --
and expect more entries than the pure-Python row has, because one source landing on two targets
needs one entry per target:

```cpp
// the skin's HEAD -> Ayaka's body
{"body", "ps-t2", "HeadShadeLightMap", &editHeadShadeLightMap, true, "head", "", &RegValChecks::isShadow},
// the skin's BODY -> Ayaka's head AND her body
{"head", "ps-t1", "BodyTransparentDiffuse", &makeTransparent, true, "body", "", &RegValChecks::isLightMap},
{"body", "ps-t1", "BodyTransparentDiffuse", &makeTransparent, true, "body", "", &RegValChecks::isLightMap},
```

**Nothing catches this.** The `.ini` file is internally consistent either way -- every register
resolves, every resource section is defined, every file exists -- so `check_sections`,
`check_dangling` and the section diff all pass. What catches it is comparing the edited TEXTURES
against the old script's, which needs the two harness repairs described under "Verifying".

#### sRGB: the pale-hair bug, and why it is not about compression

**A texture whose DX10 header says sRGB must be pre-corrected on the way out, whatever its
compression (2026-09-10).** `TextureFile::open` reads the DXGI format for every texture and sets
`gamma_ = 1/2.2` whenever the sRGB bit is set -- `BC1/2/3/7_UNORM_SRGB` and
`R8G8B8A8/B8G8R8A8_UNORM_SRGB` alike.

The reason is a Compressonator limitation, not a choice: **it has no sRGB BCn format**. Only ETC2
has sRGB entries in its table, so one `CMP_FORMAT_BC7` covers DXGI 98 *and* 99 and the sRGB bit is
lost the moment the file is loaded. Writing the value back untouched therefore brightens it.

This was got wrong once in the obvious way: the first version gated the correction on
*uncompressed* DX10 textures, on the inference that BCn was already handled because Ganyu's
edited textures A/B'd identical. They did -- because Ganyu's `DarkDiffuse` **declares
`setGamma(1/2.2)` by hand**. Xiangling's and HuTao's head diffuses are `BC7_UNORM_SRGB` with no
such declaration, and came out visibly pale in game
(`Images/Xiangling/6_1/XianglingCheerPaleHair.jpg`). **An A/B that passes because of a per-character
override is not evidence about the general path.**

**And a save driven from PYTHON used to throw the correction away (fixed 2026-09-12).** The
pure-Python `TextureFile.save` re-applied `info["gamma"]` unconditionally, and that key is set by
nobody -- so `self.gamma = None` erased what the C++ `open` had just read off the DX10 header,
and a `BC7_UNORM_SRGB` diffuse edited through a Python `TexEditor` came back out untagged AND
uncorrected: measured 161.9 -> 161.9 mean on Yelan's head diffuse where the correction gives 117.4.
Every compiled character goes through the C++ `TexEditorReplace`, which never touches that
method, so no A/B saw it; the Yelan prototype did, as a visibly wrong head in game. It now only
overrides when the metadata names a gamma. Two corollaries from the same afternoon: **the Pillow
engine cannot do this at all** (it reads no DX10 header, so it neither knows the source is sRGB
nor corrects -- fine for a lightmap, wrong for a diffuse; use the Compressonator engine for
anything that was sRGB), and **a texture the fix CREATES to stand in for an sRGB one has to be
authored pre-corrected**, because `TexCreator` writes it untagged: Tranquil's flat normal map is
127/127/255 under an sRGB header, so the created one holds `round(255 * (127 / 255) ** 2.2) = 55`.

**And a written texture carries no mip chain unless asked (2026-09-12).** Every texture the game
ships has its full chain; ours shipped one level, which on hair reads in game as scattered
off-colour pixels. `TextureFile.save(mipmaps = True)` / `TexEditor(mipmaps = True)` /
`TexCreator(mipmaps = True)` write the chain; the default is unchanged. See
[Texture Editing](../TextureEditing/CLAUDE.md)'s mip section.

**`--compressTextures` is not the answer to this, and it does not do what its name suggests.**
Measured: `save(compress=true)` writes DXGI 98 and `save(compress=false)` writes a legacy header,
and **both are linear** -- the flag changes the file's size, not its colour space. (It also only
*permits* compression: `_applyCompressTextures` forces it **off** when the flag is absent, so a
character asking for it in its `TexEdit` does not get it unless the run does too.)

Flagged and not done: writing the sRGB header ourselves instead of baking a 2.2 power into 8-bit
values, which currently crushes the low end (52 -> 8). It needs its own in-game check.

#### Where a hash row's authority comes from, in order

Three face-diffuse rows were added in one batch, on three different strengths of evidence, and the
difference is worth keeping straight because this table's standing policy is to FOLLOW the assets
repo rather than reason a value into existence:

1. **An asset dump says so.** `AyakaSpringbloom`'s `146097c4` is in
   `GI-Model-Importer-Assets/PlayerCharacterData/AyakaSpringbloom/hash.json`. Strongest, and the
   only kind that needs no argument. Note the repo carries only ~10 skins -- `NilouBreeze`,
   `KiraraBoots`, `JeanSea`, `XianglingCheer` and `CherryHuTao` are not among them.
2. **A real mod DECLARES it.** `KiraraBoots` has no asset folder, but a shipped mod binds
   `[TextureOverrideKiraraBootsFaceHeadNormalMap] / hash = 6eb20522` itself. That is an author
   stating the hash, not us inferring it -- a source, not a pattern.
3. **The base/skin pattern.** Seven of the eight pairs that carry both rows share a face diffuse.
   **This is a hint and not a source**: `Keqing`/`KeqingOpulent` do not (`d8c9c399` vs `c2b17f84`).

Only `NilouBreeze` rests on (3), and it was allowed only after measuring that her value does not
reach the output in the direction that can be tested -- see the probe in her row's comment, and
**Overview**'s habit 25. **A hash that is wrong fails exactly as silently as a hash that is
missing**, so when you cannot get to (1) or (2), find out what the value actually affects before
guessing it.

#### A missing row is not a missing feature: it silently disables the section built for it

Worth knowing what the absence costs, because nothing reports it. When a mod lacks an object, the
parser INVENTS a `TextureOverride` to hang the download off, and seeds it with the SOURCE's hash so
the ordinary `RegAssetRemap` can rewrite it to the target's. With no source row there is nothing to
seed and nothing to replace, so the section goes out carrying a register and **no hash** --

```
[TextureOverrideNilouBreezeFaceNilouRemapFix]
ps-t1 = ResourceNilouBreezeFaceDiffuseRemapDL
```

-- which matches no draw call. The file is downloaded, written, referenced, and never sampled.
`check_sections` and `check_dangling` both pass, because every reference resolves. **Grep the
generated `.ini` for a `RemapFix` section with no `hash =` line** after adding any character whose
fix can download.

#### Asking what a register is bound TO (2026-09-11)

`RegRef` and `TexEdit::check` both take a `RegValCheck` -- a test over the register's VALUE --
and `RegValChecks` supplies the five ready-made ones (`isDiffuse`, `isLightMap`, `isNormalMap`,
`isMetalMap`, `isShadow`).

**What they are actually for is not what it looks like.** They are not disambiguating a mod that
binds different things to one slot; they are a guard for a mod that has ALREADY been fixed by
hand. GI swapped which registers the shader reads the diffuse and lightmap out of, and a mod
author can answer that either by re-issuing NNFix/ORFix (better -- the library carries the
correction forward) or by swapping the registers themselves, which is the same thing these
`regEdits` do. A mod that took the second route arrives with its registers already where the fix
was going to move them, and shifting again undoes the author's work. Hence
`RegRemapRule::keepIfNoneMatch`: an occurrence no rule matched has already been moved, so leaving
it alone is the ANSWER rather than a fallback.

**It is a heuristic on purpose and cannot be made exact.** Nothing in a `.dds` says whether it is
a lightmap or a diffuse, so the test is a substring of the resource NAME, mirroring the
pure-Python `_isLightMap` family. Reading the texture's CONTENT instead was considered and
rejected: it would misjudge any mod that recolours a character deliberately -- paint someone in
green goo and their diffuse starts looking like a lightmap. A name is weaker evidence than
pixels, but it is the author's own statement of intent. Someone naming a lightmap "diffuse" is
breaking their own fix, and no heuristic survives an author working against it.

#### One texture FILE per edit, not one per target object

On a merge the same source texture is edited once per target it lands on -- AyakaSpringbloom's body
reaches Ayaka's head AND her body -- and those are two collections of two different registers, so
each ran its own edit and asked for its own file name. That produced 7 `.dds` holding 3 distinct
textures (32 MB for 16 MB of content), and, worse:

```ini
[ResourceAyakaSpringBloomBodyLightMapAyakaBodyAltTransparentDiffuseRemapTex]
filename = AyakaHeadRemapTexHfW_B MQC_B.dds

[ResourceAyakaSpringBloomBodyLightMapAyakaBodyAltTransparentDiffuseRemapTex]
filename = AyakaBodyRemapTexHfW_C MQC_C.dds
```

**The same section defined twice, naming two different files.** The section name is built from the
source resource plus the edit, so it was already identical while the file names were not -- and it
only worked because the two files happened to hold the same bytes. No `.ini`-level check sees this:
both sections exist and both files exist.

Two changes fix it. `GIMICharFixer` names the file after the **source** object when the edit has
one (`texEdit.srcObj.empty() ? texEdit.obj : texEdit.srcObj`), which is also what the pure-Python
original does; and `HashTools::getStableShortHashStr` is used for the name's two hashes.

**That second one matters more than it looks.** `getShortDeterministicHashStr` hands out a FRESH
token on every call -- ask it three times for the same string and you get `HfW`, `HfW_B`, `HfW_C` --
because its job is naming a series of distinct things that might collide. It is the wrong function
for "what is the name for THIS texture", which has one answer. The stable variant memoises by input
while still disambiguating genuinely different strings.

**What is left, deliberately.** `AyakaSpringBloom3` still writes 6 `.dds` for 3 distinct textures in
one folder: two DIFFERENT edit names over one source that happen to produce identical bytes. The old
script writes 6 there too, so we match it file for file; collapsing that would need content
addressing and would DIVERGE. Check the old side before assuming a remaining duplicate is your gap.

And count duplication **per folder**. Across folders it is not duplication at all -- each mod
subfolder is self-contained and needs its own copy, which is why one mod legitimately writes the
same 3 textures 6 times. (This is the third time that distinction has cost this repo time; see
**Overview**'s habit 1c.)

#### A texture edit that COPIES rather than moves: `TexEdit::toReg`

A plain texture edit is a MOVE -- `ResRegCollect` rewrites the register it collected from, so the
original file ends up referenced by nothing. Naming a `toReg` makes it a copy instead: the edited
result is bound to that register and the source register keeps the original.

**`toReg` is a PRE-edit register, exactly like `reg`, and for the face that inverts what you
write.** The face's edit chain ends in the diffuse <-> lightmap swap, and texture edits run
before the register edits -- so a copy that should finish on `ps-t0` is written as `ps-t1`:

```cpp
// Kirara: read the diffuse from ps-t0, put an alpha-1 copy on ps-t1...
// ...which the face swap then lands on ps-t0, with the original on ps-t1.
config.texEdits = {{"face", "ps-t0", "OpaqueFaceDiffuse", &makeFaceOpaque, true, "", "ps-t1"}};
```

#### Where a downloaded texture hangs off: `objDownloadRegs`

`makeGIMICharParser` puts a downloaded diffuse on `ps-t0` and a lightmap on `ps-t1`, which is the
modern layout and right for most characters. **A 4.0-era character reads its diffuse from
`ps-t1` and its lightmap from `ps-t2`, leaving `ps-t0` for a normal map** -- and it varies per
OBJECT as well as per version. Kirara at 4.0 has three different layouts at once (head and body
carry a normal map and sit a slot higher, the dress sits a slot higher without one), and by 5.7
her body and dress have moved down while her head has not. KiraraBoots is the exact mirror. Put
a download on the wrong slot and the shader samples a lightmap as a diffuse; nothing reports it.

**The download registers must be in the layout the FIXER's register edits assume (2026-10-07).**
A download is inserted in the SOURCE's layout, before the fixer's `objRegRemovals` / `objRegRemaps`
run. So a parser that puts a downloaded diffuse on `ps-t0`, feeding a fixer that drops `ps-t0` as the
source's normal map and shifts `ps-t1` / `ps-t2` down, deletes the diffuse and binds the light map
as the target's diffuse. `lisaStudent5_7` (an anomaly in the pure-Python table, where every other
LisaStudent row is shifted) and `xianglingCheer5_3` (its pure-Python row WAS shifted, and the port
dropped it) both did this. **Only a mod missing a whole object reaches this path**, so an A/B over
complete mods is blind to it: of six real mods only one sub-mod (LisaStudent1's book, which draws
none of her objects) moved. Test it with a one-section mod, `[TextureOverride<Char><Obj>Diffuse]` +
`hash =` one texture hash. When deciding which side is wrong, the evidence that settled these two:
GI-Model-Importer-Assets' `hash.json` (its `texture_hashes` are in register order; LisaStudent's
4.x labels Diffuse / LightMap / Shadow are the SAME hashes 5.4 relabels NormalMap / Diffuse /
LightMap), a mod dumped from the game (XianglingCheer3 names each texture's hash), and a normal map's
mean colour (~(128, 128, 255), or (128, 128, ~5) for a two-channel one) on `ps-t0`. **Four more
directions had the same mismatch and were fixed the same day, all on the parser side**:
GanyuTwilight (head only -- her body and dress are modern), CherryHuTao (head and dress),
KaeyaSailwind (body only) and KiraraBoots (dress: its parser was the one SHIFTED, and every
KiraraBoots fix row wants it modern). **A dumped `hash.json`'s labels can be one slot off, so read
the HASHES, not the names**: the dumper assumes a normal map on `ps-t0`, so an object without one
comes out labelled NormalMap / Diffuse / LightMap over what is really diffuse / lightmap / ramp
(KiraraBoots' dress: the "NormalMap" is her body's diffuse hash, the "LightMap" a shared ramp), and
an older dump labels a real normal-map layout Diffuse / LightMap / Shadow (LisaStudent,
KaeyaSailwind's body). A slot list ending in the shared metal map `b0e08915` at the 4th slot has a
real normal map; one with `b0e08915` in the 3rd has none. A download FILE named after such a label
can be mislabelled too -- find a mod that ships the same bytes (md5) and read which register that
mod binds it on. And a format check settles a name: a diffuse is an sRGB
BC7 (DXGI 99), a normal map / lightmap linear (98). **Still open**: KiraraBoots' 5.7 parser row
puts her HEAD and BODY downloads on the modern slots (the pure-Python 5.7 block), while her one
real mod and the assets repo give both a normal map on `ps-t0`; with no post-5.7 dump to say who
is right it was left alone.

`faceDownloadVersionFolder` / `faceDownloadPrefix` are the same idea for the face, and exist
because THREE characters file their face diffuse away from the rest of their assets
(AyakaSpringbloom, Nilou, LisaStudent all keep it under `5_4`), and one of them spells it
differently too -- `AyakaSpringBloomBodyDiffuse.dds` but `AyakaSpringbloomFaceDiffuse.dds`. A raw
GitHub URL is case-sensitive, so that is a 404 rather than a near miss.

#### Shifting the model: `positionEdit`

XianglingCheer stands at a different height from Xiangling, so the fix adds an offset to every
vertex as the `Position.buf` is copied:

```cpp
config.positionEdit = [OffsetY, OffsetZ](const BufLineData& line, long long, double, long long) {...};
```

This is one `BufFile::Filter`, and it is rare -- **46 of the 47 pairs in the pure-Python
`PositionEditorData` are `None`**. It brought a whole subsystem with it
(`RemapPositionResource`, `resEdits/PositionEdit.h`), and one trap worth carrying into any other
new resource kind: see [Architecture](../Architecture/CLAUDE.md)'s note on
`RemapService::_fixResource`, which dispatches on the concrete type and therefore **cannot see a
resource kind nobody added a branch for**. The `.ini` named the file, the summary counted it, and
nothing was ever written.

#### Hand-built, for what the config cannot express

A `ResRegCollect` over the graph, collecting the register, with a **`TexReplace`**
(`resEdits/TexEdit.h`; this was `TexEditorReplace` until 2026-11-01, when it was merged into its base):

```cpp
faceReplace_ = std::make_unique<TexReplace<>>(
    faceResGraph,
    std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{[](TextureFile& tf) { TexEditor::setTransparency(tf, 1); }}),
    makeResEditConfig(), "resourceRemapTexEdit", std::string("FaceDiffuse"));

faceCollect_.srcRegs  = {{faceGraph, "ps-t0"}};
faceCollect_.resEdits = {{"face", faceReplace_.get()}};
```

- **`TexReplace` used to write nothing from C++.** Exactly like `RemapBlendReplace`, it named
  everything correctly and did not override `buildResModel`, because the editor that did the work
  reached it from Python; `TexEditorReplace` was written for that, and using the base gave a correct
  `.ini` file naming a texture that was never created. Since 2026-11-01 the base holds the editor and
  builds the resource itself (`TexReplace::makeResModel`), and `TexEditorReplace` is gone. From Python it does write: `TexReplace(
  resModObj, editor, fixFunc = f)` where `f` runs a Pillow-engine `TexEditor` over
  `resource.srcPath` into `resource.fixedPath` is how `yelanTranquilFix.py` edits its textures.
  The file is named per SOURCE texture (`YelanHeadDiffuseRemapTex.dds`, no target in it), so one
  edit of one texture shared by several targets is written once and referenced by all.
- **`resModObj` must differ from the source graph** (`("", "face")` -> `("", "faceRemapTex")`), or
  the resource overwrites the graph it was collected from.
- **The collecting graph still needs its own `GraphRename`**, like everything else -- see below.
- `TexEditor::setTransparency(texFile, alpha)` mirrors the pure-Python helper of the same name
  (`putalpha`) and **overwrites** alpha rather than adjusting it -- which is what separates it from
  the `Transparency` pixel transform, and the right operation when alpha is a mask rather than
  opacity. Expect the written `.dds` to come back with alpha in 0..4 rather than exactly 1: that is
  BC7 re-encoding a uniform value, not a bug.

### A character with TWO targets, and a target that draws different objects

Jean is the first of both, and the two things go together. She remaps onto **JeanCN** (an ordinary CN
skin) and onto **JeanSea** (Sea Breeze Dandelion), and JeanSea draws a `dress` -- her cape -- that
Jean has no geometry for at all.

**Two targets means two rows, not a `MultiModFixer`.** The pure-Python original wrapped both fixers
in one because its table was keyed only by the source; `IniFixBuilderData` is keyed by
`(fromVersion, fromMod, toVersion, toMod)`, so they are simply two rows pointing at two factories.
(`MultiModFixer` still exists, for the different job of one `.ini` classified as several *mod types*.)

**A different object set means a split**, and `GIMICharFixerConfig::objSplits` expresses it:

```cpp
config.objSplits    = {{"head", {"head"}}, {"body", {"body", "dress"}}};
config.objNewRegVals = {{"dress", {{IniKeywords::Ib, "null"}}}};
```

Jean's `body` graph is emitted twice, once carrying JeanSea's body index and once her dress index,
both under JeanSea's `ib` hash. Underneath it is `GraphGroupRemap`, which needed no changes: distinct
targets share the `.ini` group, and a **colliding** target lands in an extra group -- which is how the
opposite direction (JeanSea's body+dress *merging* onto Jean's body) produces `<name>RemapFix1.ini`.

Three things to know:

- **The split runs FIRST in `graphGroupEdits`.** After it, every later edit is keyed by the *target's*
  object names, so the index rewrite and asset remap need not know a split happened.
- **`GIMIObjPartFilter` is the exception** -- it reads the *source's* own hash and index, so the dress
  copy has to ask about `body`. Ask about a "dress" the source never had and the window comes back
  empty and the edit silently does nothing.
- **`Testing/Integration Tester/.../expected_fullFix_someFix/multiFix/select/Jean/` is a full golden
  for this character** (the pre-migration one is at commit `87e9e5e9`; the current one is C++ output). Read it before guessing: it pins the indices, the `ib = null`, and the fact
  that the `ShadeLightMap` texture edit lands on the body and *not* the dress.

<br>

### The merge, and why "per group" has to be asked twice

The reverse of the split: several of the source's objects becoming one of the target's, which is
`objSplits = {{"head", {"head"}}, {"body", {"body"}}, {"dress", {"body"}}}`. Two targets collide, so
`GraphGroupRemap` puts the loser in an additional `IniGraphGroup` and the fixer writes it as
`<name>RemapFix1.ini` -- the importer overlaps the two files and both halves draw. Set
`copyPreamble = IniComments::GIMIObjMergerPreamble` so the generated file says why it exists.

**Everything addressed by group has to be built per group, and there are three such things.** Each
was a separate bug on the way in:

1. **`GraphGroupEdit`'s edits vector is indexed by group**, and a group past its end gets *nothing*.
   One `IniEdits` means the second file comes out an unrenamed verbatim copy.
2. **The index window differs per group.** `GIMIObjPartFilter` reads the *source's* hash and index,
   and group 1's `body` was copied from `dress` -- ask about `body` and the window comes back empty
   and the rewrite silently does nothing.
3. **A `ResRegCollect` is addressed by `GraphId`, whose `iniIndex` is the GROUP.** A blend collector
   built for group 0 never sees group 1, so the second file keeps `vb1 = Resource<Mod>Blend` -- the
   original -- and never gets a `[Resource<Mod><Target>RemapBlend]` section. **Every text-level check
   passes**: the names match, the reference resolves (the original blend is right there), and the
   binaries are byte-identical because the missing file is one nothing referenced.

Also: the graphs the merge does **not** touch -- blend, position, texcoord, ib, VertexLimitRaise,
face -- must be duplicated into every group, or the second file names buffers it does not contain.
Ask for that by listing the same target twice, and give those targets an **identity rename function**
-- `copyGraph` renames as it copies, and these already have a rename of their own, so letting both
run yields `...JeanRemapBlendJeanRemapFix`.

Read the old script's own `JeanSeaRemapFix1.ini` before building one of these. It settles every one
of the questions above in about a minute.

**Transcribing a merge from the pure-Python row is a TRANSPOSE, and the order inside the lists is
the part that carries meaning.** The old table is written `{target: [sources]}` and the config is
`{source: [targets]}`, so Keqing's `{"head": ["dress", "head"], "body": ["body"]}` becomes
`{{"dress", {"head"}}, {"head", {"head"}}, {"body", {"body"}}}`. Reading the old list left to
right gives the **claim order**: first claimant keeps the mod's own `.ini` file, so `dress` first
is what puts the dress in the file a reader opens and the head in `RemapFix1.ini`. Get it
backwards and the fix still works -- it just hides the main object in a generated file.

**A merge can be wider than two, and the same source/target pair may repeat.** ShenheFrostFlower
-> Shenhe puts the skin's `head`, `body` and `extra` all through Shenhe's one `body` draw call,
which is **three** `.ini` files, and her `head` and `dress` have to appear in all three:

```cpp
config.objSplits = {{"head", {"head", "body", "head", "head"}},   // head: groups 0,1,2 + body group 0
                    {"body", {"body"}},                            // body group 1
                    {"extra", {"body"}},                           // body group 2
                    {"dress", {"dress", "dress", "dress"}}};      // dress: groups 0,1,2
```

Repeating a pair is the same mechanism `makeGIMICharFixer` uses internally to put the blend,
position, texcoord and face in every group -- there is nothing special about doing it for a drawn
object. An object that must not draw in the copies gets
`objNewRegVals = {{"head", {{IniKeywords::Ib, "null"}}}}` -- which is what stops Shenhe's head
index range drawing the skin's head mesh a second time, on top of the copy the body call already
put there.

**`texEdits` name the TARGET object, and a merge gives one target several sources -- so a
per-source edit needs `srcObj` (2026-09-10).** Keqing was the easy case: her pure-Python row has
two edits (`OpaqueDressDiffuse`, `OpaqueHeadDiffuse`) whose bodies are byte-identical, so one
entry firing once over each source is the same answer. CherryHuTao is not: she edits her body
diffuse, her body lightmap and her **dress** diffuse, all three landing on HuTao's `body`, and
the three edits genuinely differ.

So `TexEdit` carries an optional sixth field naming the SOURCE object, and there are two more
source-keyed fields beside it:

```cpp
config.srcObjRegRemovals = {{"head", {"ps-t0"}}, {"dress", {"ps-t0"}}};
config.srcObjRegRemaps   = {{"head", shift}, {"dress", shift}};
config.texEdits = {{"body", "ps-t0", "TransparentBodyDiffuse", &invertAlpha, true, "body"},
                   {"body", "ps-t1", "OpaqueBodyLightMap", &flattenEmission, true, "body"},
                   {"body", "ps-t1", "TransparentyDressDiffuse", &invertAlpha, true, "dress"}};
```

**The target-keyed field is the one to reach for by default** -- it is right for every one-to-one
remap and every split. Reach for the source-keyed one only when a merge makes the answer differ
per source, and remember that the two are not alternatives: a fix can use both, and
`groupHasSrc(group, targetObj, srcObj)` in `GIMICharFixer.cpp` is what decides whether a given
group carries a given source at all.

<br>

### A fix must never mutate the parse of the file it is reading

The rule, and the bug that produced it (2026-09-07). `ResRegCollect` built its resource graph with
`copySections = resEdits.size() > 1`, while `createGraph` is handed `ctx.sectionIfTemplates()` -- the
**`IniFile`'s own parsed sections**. With one resource edit the graph pointed straight at them, and
`ResReplace::buildResModels`' `part->setValByInd(ind, newVal)` rewrote the mod's real `filename =`
line.

With one fixer per `.ini` file nobody noticed. With two, the JeanCN fixer left `[ResourceJeanBlend]`
saying `filename = JeanJeanCNRemapBlend.buf`, and the JeanSea fixer took *that* as its source and
produced a `Blend.buf` remapped **twice**.

**Every text-level check passed the whole time** -- correct section names, correct `vb1`, zero dangling
references -- because the `.ini` is rendered from the raw source text plus the fixer's own graph
copies. Only the resource *model* carried the wrong path. The visible symptom was in game: JeanSea
warped, vertices stretched into spikes (`Images/Jean/6_1/JeanSeaWarped.jpg`), which is what wrong
vertex-group weights look like.

**So diff the generated `Blend.buf` byte for byte against the old script's, per sub-mod.** A section
diff cannot see this, and neither can `check_dangling.py`:

```bash
cmp old/<sub>/<Mod><Target>RemapBlend.buf new/<sub>/<Mod><Target>RemapBlend.buf
```

`copySections` is now unconditionally true. If you add a resource edit of any kind, keep it that way.

<br>

### `GraphRename` is not optional

`GIMIFixer` edits a deep **copy** of what the parser found; renaming that copy is what makes it the
remapped mod, and `IniSectionGraph::rename` rewrites every `run =` pointing at a renamed section so
the copy's internal wiring follows. Forget it and the fix emits **zero** remapped sections while
still hiding the originals — strictly worse than doing nothing.

Use `IniNamingTools::getRemapFixName` for drawn objects and `getRemapBlendName` for blend; they are
different conventions and mixing them produces names the remover will not recognise later. Rename
goes **first** in the edit list and **unfiltered** (an empty `PartFilter` = the whole part), since
it renames whole sections.

### `keyFilters` are load-bearing, not polish

Because the parser runs with `disjointModObjs = false`, one section is routinely classified into
several mod objects, and only the stretch governed by a given object's own `hash`/`match_first_index`
pair belongs to it. Without a filter every edit runs over the *whole* section for *each* of its
objects — so "fixing" `body` rewrites `head`'s registers. Wrong output, not merely broad.

`AGRemapCore::GIMIObjPartFilter` is that logic, generalized — the fix-side counterpart of
`GIMISectionClassifier`:

```cpp
GIMIObjPartFilter<> objFilter(ctx.modTypeHashes(), ctx.modTypeIndices(), {"ib"}, ctx.version());

iniEdits.edits[modObj]       = {renameAdapter, removeAdapter, addAdapter};
iniEdits.keyFilters[modObj]  = {PartFilter{}, objFilter.filter(modObj), objFilter.filter(modObj)};
iniEdits.keysToTrack[modObj] = objFilter.keysToTrack();
iniEdits.trackKeys[modObj]   = true;
```

`keyFilters` is a list **parallel to `edits`** — one entry per edit, same order.

**`keysToTrack` is about what the *filters* read, never what the edits act on.** The natural mistake
is `{run, drawindexed}` (the keys the edits touch); the answer is `{hash, match_first_index}`. Get it
wrong and the filter sees an empty colouring, reads it as "this object owns nothing", and skips every
edit while everything still reports success. **Call `objFilter.keysToTrack()` and never restate it.**

### The blend

Use **`AGRemapCore::VGRemapBlendReplace`**, never the plain `RemapBlendReplace`. The base inherits
`ResReplace::buildResModel`, which builds a plain `IniFixResource` — a straight *copy* of the
`Blend.buf` with the vertex-group weights untouched. Only the pybind11 layer overrides it. That
inherited behaviour is the exploded-mesh bug, and a remapped `.ini` pointing at an unremapped `.buf`
is worse than emitting nothing, because everything observable says it worked.

Three more things that each silently produce nothing:

- **`resModObj` must be a distinct mod object** from the source graph — it is where the resource's
  *newly created* graph goes. Pointing it at the source makes the resource overwrite what it was
  collected from. Use `("", "<obj>RemapBlend")`.
- **A blend `partPredicate` must be a whole-part accept/reject**, not the sub-part windowing
  `GIMISectionClassifier` does. The qualifying `hash` is on the `TextureOverride` root while the
  `vb1` is down in the `CommandList` it runs — different sections, so there is no span within one
  part, and windowing by the hash's own order index selects nothing.
- **`resType` must be `"blend"`**, not the base's `"resourceRemapBlend"`. It becomes
  `IniResource::type`, which `RemapStats::get` looks up, and that only knows the short kind names.

### When the blend IS remapped and the model still kinks: a source group with no row (2026-09-09)

Issue #213: a KeqingOpulent mod remapped onto Keqing loaded fine, every check above passed, and
in game the elbows had a kink (`Images/KeqingOpulent/6_1/KeqingCrookedArms.jpg`). The `RemapBlend.buf` was being written, the `.ini` referenced it,
the bytes were remapped -- and the vertex group remap was *correct on every row it had*. What it
did not have was a row at all for KeqingOpulent's groups 75 and 99, two 57-vertex elbow helper
bones. Neither the C++ table nor the pure-Python one before it ever had them.

**An unmapped source group is not dropped.** `BlendFile::remapIndices` writes it as the negative
bone index `-index-1` and keeps its weight, so the game reads a garbage bone matrix for that
share of the vertex. Up to a third of an elbow vertex's weight pointing at bone `-76` is exactly
a kink, and nothing in the fix logs it. So when a remap looks wrong in game:

1. **Read the "unmapped source groups" line first.** `Tools/Misc/Prototypes/overrideVgRemap.py
   --dump` prints it for the pair it is set to (the compiled remap has 1 row per source group
   it maps, and a source has one past its largest `BLENDINDICES` value). A gap there is the whole
   diagnosis; a run over the mod's own `Blend.buf` shows how many vertices use the gap.
2. **Let `Tools/VGRemapFinder` propose the pair from fresh geometry and score it against the
   shipped table** (`-C`). It reads the game's raw frame analysis directly
   (`--fromHashes POSITION BLEND IB`, the `hash.json` values; run without hashes to be shown the
   inventory), so "did this bone move in the update" is one run: remap the fresh dump onto the
   old asset-repo dump of the *same* character, and an unchanged skeleton comes out as an exact
   identity (it did, for both Keqing skins). The proposal agreeing with all 101 shipped rows and
   then mapping 75/99 anyway is what said "nothing moved, two rows are missing".
3. **For the one bone in doubt, tally nearest vertices rather than trusting a tied centre.** The
   finder had 75 tied between Keqing's 45 and 46; the vertices it drives sit within 0.006 of
   Keqing's skin, which is driven 69% by her upper arm (40) and 28% by her forearm (22), with the
   two helpers at 1% -- so it went to the upper arm (`{75: 40, 99: 66}`). See the tool's README.
4. **Prove it at the byte level before calling it fixed.** Fix a scratch copy with and without the
   override, decode both `RemapBlend.buf` with `BlendFile.decodeAll`, and confirm the only
   difference is `-76 -> 40` / `-100 -> 66` on exactly the vertices that used those groups
   (266 per sub-mod here), with every weight unchanged. `overrideVgRemap.py --ab` does the copy
   and diff, but only on a mod that has *not* been fixed before -- it skips a `RemapBlend.buf`
   the source already carries, and this one had been.

**Every such gap in the table was then filled (2026-09-09).** The sweep found six directions
with a source group and no row -- Fischl -> FischlHighness (0; the draft had it, the port dropped
it), Jean -> JeanSea and JeanCN -> JeanSea (22 each: the cape and collar JeanSea has no bones for),
Keqing -> KeqingOpulent (96-100: thigh decorations), KeqingOpulent -> Keqing (75, 99) and
Ningguang -> NingguangOrchid (28, 49-51: a feather and the front-dress tips) -- and the maintainer
confirmed the rule: **every source group must map somewhere**, and the early hand-made drafts
left "no counterpart" rows blank before that was known. Three things about how they were filled:

- The geometry that matches the library's versions is `Data/Mod Downloads/GI/<Name>/<ver>`, read
  as a mod folder -- the asset repo's dumps are newer re-dumps and Xingqiu's no longer matches the
  table (74 groups vs the row's 92; that pair needs a fresh dump before anyone judges it).
- For a part the target lacks, the finder's `--mode vertices` (what drives the nearest skin) is
  the primary signal and the chain alignment the second opinion, but both were **overruled by
  hand where the winner was hair or a jiggling bone and the part is not**: a collar goes to the
  neck, a belt charm to the hip, a cape to the upper spine or the arm it drapes over.
- The drafts were filled in the same pass, each filled cell's comment carrying the reasoning, and
  the two directions the drafts never had (KeqingOpulent -> Keqing, Orchid -> Ningguang) were
  written as sheets **from the library's shipped rows**, marked in `E1` as proposals so the
  finder's benchmark does not score the tool against itself.

The sweep also turned up two rows where a hand-made draft and the library disagree and neither is
a gap -- CherryHuTao 60 -> HuTao (draft 59, library 58; the finder says 60) and Nilou 67 ->
NilouBreeze (draft 15, library 61; the finder says 15 at a 95% share). Both left as shipped; the
maintainer decides those.

### Registers: `RegAssetRemap` vs `RegNewVals`

Both write register values; they answer different questions.

- **`RegAssetRemap`** maps whatever value is *actually there* onto the target mod's equivalent
  (reverse-lookup then forward), the way the pure-Python `_getHashReplacement`/`_getIndexReplacement`
  pair did. It takes the asset table **per register**, so in principle hashes and indices are two
  entries rather than two classes. An unmapped value gets `HashNotFound`/`IndexNotFound` rather than
  being left in place — a silently-unmapped hash is indistinguishable from one correctly mapped to
  itself.
- **`RegNewVals`** writes a value that does not depend on the old one. Its values may be a callable
  taking the `ModType`, which is the right tool when the new value is derived from the target mod
  but not from what was there.

**In practice `RegAssetRemap` should only ever be given the `hash`.** Handing it the
`match_first_index` as a second entry is the obvious thing to do and it is wrong — see
"`RegAssetRemap` is right for a hash and wrong for an index" above for why the reverse lookup cannot
work on an index, and what to use instead. Which registers need remapping at all is per-character:
Raiden needs only the blend's `hash`, a CN-skin character needs every object's `hash` **and** a
forward-looked-up index.

<br>

## Seams that work from Python and do nothing from C++

Whole halves of the fixer layer were only ever reached through pybind11. Each fails silently. If a
fix builds nothing, check these before anything else:

- **`ResRegCollect` never builds from C++ unless it is given a context.** It collects *and* builds,
  and the build half is gated on `ctx != nullptr && ctx->hasIni()`. `edit()` passes `nullptr`, and
  it inherited `BaseIniGraphGroupEdit::editFromIni`, which **deliberately discards its `ini`**.
  Fixed in core now (`ResRegCollect::editFromIni` builds an `IniFileResEditContext`), but the
  pattern recurs.
- **`ResGroupCollect` had exactly that seam until 2026-09-13** -- the first grouped fix driven
  from C++ (Yelan's) collected every buffer and built nothing, and the only tell was `blend:
  fixed 0` in the stats. It has its own `editFromIni` now, and a C++ caller hands it a
  `VGSplitGroupResBuilder` (the core-side `GroupedResBuilder`; the binding's is `PyGroupedResBuilder`).
- **`GIMIFixer::applyGraphGroupEdits` hands every group edit a `nullptr` ini.** A fixer that owns
  its own `IniFileFixContext` must override it and pass `ctx_.getIniFile()`.
- **`GraphGroupEdit` had no core-side `PartEdit` adapters** — only `PyPartEdit`. Use
  `GraphPartEdit`/`RegPartEdit` from `graphGroupEdits/GraphGroupPartEdits.h`.
- **`RemapBlendReplace` copies a `Blend.buf` without remapping it**, and **`TexReplace` writes no
  texture at all** — both name everything correctly and leave `buildResModel` to the binding layer.
  Use `VGRemapBlendReplace` and `TexEditorReplace`. Two instances of one pattern: if you find a
  third, it will look exactly like these.
- **Downloads were recorded and never fetched** until `RemapService::fixResources` was taught to
  walk `getFileDownloads()` as well as `getResources()`. Not a seam you have to fix any more, but
  the same shape: a model built by one half and read by nobody.

General rule: when a `graphGroupEdits/` or `resEdits/` class has a `Py*` counterpart that overrides
something, **check whether core overrides it too**. If only the binding does, the plain-C++ path is
almost certainly inert.

<br>

## Verifying — the only thing that actually decides it

The Python suite cannot see `AGRemapCore` work with no binding, and the standalone C++ tests only
assert on a strategy's *shape*. Neither would have caught any of the five silent failures above.

Two launchers live in the user's mods folder (ask for the path — Raiden's was
`E:\Computer\Games\Wuthering Waves Mods\Importer\GIMI\Mods`):

- **`FixRaidenBoss6.py`** — the old pure-Python script. Still works. **This is the reference.**
- **`FixRaidenBoss7.py`** — a thin launcher onto the development checkout's live `main.py`.

Both take `-s <abs path>`. **Always run them against scratch copies**, never the user's real mods.

### The A/B diff cannot see a missing file — check the references too

A section diff compares `.ini` **text**. An `.ini` that names a resource the run never produced --
or produced and then deleted -- diffs perfectly and is broken in game. Add this to every
verification:

```bash
# every "filename = ..." in a fixed .ini must exist on disk
python "Tools/Misc/Diagnostics/check_dangling.py" <fixed mod folder>

# ...and every "<register> = Resource..." must name a section the folder DEFINES
python "Tools/Misc/Diagnostics/check_sections.py" <fixed mod folder>
```

**The second check exists because the first one cannot see its own blind spot (2026-09-10).**
`check_dangling` follows a `filename =` to the disk; a register naming a resource section
*nobody declares* has no filename to follow, so it passes with nothing to say. CherryHuTao
shipped exactly that -- `ps-t1 = ResourceHuTaoCherryBodyLightMap...RemapTex`, referenced and
never defined, so the body drew with no lightmap and looked flat. It was reported in game as
the same paleness as the sRGB bug and was a completely different defect. Pool the defined names
**per folder, not per file**: a merge splits its resources across `<name>.ini` and
`<name>RemapFix1.ini` and the importer loads both together.

**And run it on a tree that was NOT undone first.** This is the trap that cost a full in-game
debugging round: undoing to get a pristine baseline is exactly what hides the bug, because the bug
only appears when a folder still carries an old fix.

The real case: a mod folder with three `.ini` files, two of them `DISABLED_` copies still holding
stale remap sections. A folder is handled one `.ini` at a time, **removal then fix**, so the second
file's *removal* deleted the `Blend.buf` the first file's *fix* had just written, and the fix then
skipped rebuilding it as "already done on an earlier .ini". The run logged
`Fixing blend for ...RemapBlend.buf...`, summarised `fixed 1 Blend.buf files`, and left no such file
on disk. In game the body collapsed and left a floating head
(`Images/Amber/6_1/AmberFloatingHead.jpg`).

Guarded twice now: the removal **skips any path already in `resourceStats->fixed`** (never delete
what this run just produced -- the real fix), and `fixResources` treats "already fixed" as true only
when the file is **still there** (a safety net). But the general lesson is the check: **the summary
counting a file as fixed is not evidence that it exists.**

And do not test that guard with the summary's `Removed N old ...` line: `addRemoved` is recorded
even when the file was never on disk, so a phantom removal makes the line appear either way.

**Run the dangling check on the OLD tree too -- sometimes the old side is the wrong one
(2026-09-10).** ShenheFrostFlower -> Shenhe produced fifteen files the old script did not, which
reads like a divergence to explain away until you check: the old output carries **33 dangling
references**, writing `RemapDL` sections and downloading nothing, while the new one fetches all
of them and has zero. The old script is the reference for what the fix should *say*, not a
ceiling on what it should *do*.

**And the pure-Python row is a reference for the FIX, not for the downloads.** KeqingOpulent's
`keqingOpulent4_0` parse row wires no `bufDownloads` or `objFileDownloads` at all, though her
assets have been sitting in `Data/Mod Downloads/GI/KeqingOpulent/4_0/` the whole time. Wiring
them -- which every compiled character does -- changes the **section naming**: the position and
texcoord are then classified as the buf objects they are and come out
`...KeqingRemapPosition` rather than the generic `...PositionKeqingRemapFix`. In the A/B that is
four renamed sections out of nowhere, and it is an improvement rather than a regression -- but
only if you know why it happened.

### Getting a genuinely unfixed baseline — four traps

1. **A `RemapBKUP*.txt` backup is not necessarily pristine.** The ones in the test mod were
   themselves taken from an already-fixed `.ini`. Restore from them and the old script correctly
   no-ops, which looks like the old script doing nothing.
2. **`--undo` does not delete the `.ini` files a previous fix WROTE.** It strips the fix out of
   the mod's own `.ini` and leaves every generated `<name>RemapFix<N>.ini` sitting there, still
   naming textures from that older run. Left in place they fool an A/B in **both** directions:
   the old script looks clean because it regenerates those textures under the same names it used
   last time, while the new one shows dangling references to files that were never its to write.
   `find <baseline> -iname "*RemapFix[0-9]*.ini" -delete` after the undo.
3. **`--undo` does not delete the generated BINARIES either** -- every `RemapTex`, `RemapBlend`,
   `RemapDL` and `RemapPosition` file a previous run wrote is still sitting there. The maintainer
   runs the fix on the folders in `Mods/` directly, so a copy taken from there arrives carrying
   the last run's output, which is then copied into **both** sides and compared against itself.
   The failure is genuinely confusing: files written by an earlier run of the NEW script turn up
   on the OLD side, looking exactly like the reference you are diffing against. Cost an afternoon
   on 2026-09-11. `find <baseline> \( -iname "*RemapTex*" -o -iname "*RemapBlend*" -o -iname
   "*RemapDL*" -o -iname "*RemapPosition*" \) -delete` after the undo.
4. So instead: copy the folder, run `FixRaidenBoss6.py -s <copy> -u`, delete leftover `RemapBKUP*`,
   the generated `RemapFix<N>.ini` files **and every generated binary**, and **verify**
   `grep -c "RemapBlend\|RemapFix"` returns **0** before branching into `old/`/`new/`.

The `EOFError: EOF when reading a line` ending every run is `logger.waitExit()` with no stdin.
Harmless. A run left sitting at `== Press ENTER to exit ==` **holds the `core.*.pyd` open**, which
makes the next build's install step fail — see [Building](../Building/CLAUDE.md).

### The edited TEXTURES need their own comparison, by CONTENT

**A texture edit's output file is named with two hashes, so a name-based diff cannot pair the
two sides at all** -- and one written as an `endswith` test will not even see the files:

```
AyakaBodyRemapTexMzY IMY.dds      <- old script
AyakaBodyRemapTexIV8 LEY.dds      <- ours, same content, different hash function
```

`cmp_binaries.py` used to match names ENDING in `remaptex.dds`; an edited texture ends in its
hash, so every one of them was skipped silently. Several "0 differ" runs were reported over a
live texture bug because of it. It now matches the marker anywhere in the name -- but even so,
**names cannot be paired across the two scripts**, so compare by content instead: read every
`*RemapTex*.dds` on each side, reduce each to a signature (alpha range plus mean R and G is
enough to tell these edits apart), and check that every signature the OLD script produced is
also produced by the new one.

That is what finally distinguished "the same edits, renamed" from "the wrong texture edited" on
AyakaSpringbloom: three of three old signatures reproduced, versus two of five while the bug was
live. Extra copies on the new side are usually harmless -- our file name keys on the TARGET
object where the old script keys on the SOURCE, so one edit can land under two names with
identical bytes.

**The two hashes are not redundant.** The pure-Python name is
`<target><Obj>RemapTex<hash of the source file> <hash of the edit name>.dds`: the first
separates edits of different sources, the second separates DIFFERENT EDITS OF THE SAME SOURCE.
Ours had neither, so CherryHuTao-style double edits wrote to one path and the second landed on
top of the first -- a lightmap given both a colour replacement and an alpha of 1, which the
pixels show plainly (`18a100ff -> 015d0001`) and no `.ini` check can.

### What the A/B's section check does not compare: anything INSIDE a section (2026-09-12)

`--ab`'s section check compares the **set of remapped section names**. That is the right check for
"did we generate the same sections" and it is blind to everything that lives inside one: which
registers a section binds, which resource each points at, whether `drawindexed` is there at all.
An empty config generates every section the old script does and fills none of them in, so it comes
back **0 differ** -- which is how three bare configs passed a full A/B sweep.

**Compare the section BODIES as well.** Names cannot be paired across the two scripts (they hash
generated filenames differently), so compare each section's key ORDER plus the values of the keys
whose value is not a generated filename:

```python
# for every key = value line in a generated section, keep 'key = value' unless the value
# matches Remap(Tex|Blend|DL|Position|Fix) -- for those keep the bare key.
# Then diff the resulting per-section lists between old/ and new/.
```

A full version is `cmp_ini.py` in the session scratchpad; it is ~80 lines and worth rewriting
rather than copying a stale path. Run it on every A/B pair before believing a "0 differ".

<br>

### A before/after snapshot proves nothing if you diff the wrong two snapshots (2026-09-12)

The way to show a config field is load-bearing is to snapshot the output with it off, turn it on,
and diff. Barbara's `moveDrawIndexed` was checked that way and came back **9 of 9 files
byte-identical** -- so it was reported as a flag that did nothing, in a fix that had just been
called done. It was not: the two snapshot directories being compared (`c6_` and `f6_`) were both
taken AFTER the flag was already on. Against the genuine pre-flag snapshot (`b6_`), 9 of 9 files
differ, by exactly the four lines the flag is specified to move.

An A/B run leaves a directory per generation, and a wrong pair of them is indistinguishable from a
true no-op: both print zero. **Name the snapshot after the change, not after the run** (`mdi_off`,
not `c6`), and before trusting a zero, confirm the two inputs actually straddle the change --
`grep` the thing you expect to have moved out of one side and into the other. A no-op result is a
claim about two directories, and it is only as good as knowing which two.

<br>

### A REGISTER SHIFT IS UNCONDITIONAL --- `RegValChecks` reads a NAME, not a texture (2026-09-12)

A row that shifts registers down a slot removes one at the top and renames the rest. It is
tempting to guard each rule on what is bound, so that a mod "already in the target's layout" is
not shifted twice:

```cpp
// DON'T. Every check here is reading a string the modder chose.
config.objRegRemovals = {{"head", {{"ps-t0", &RegValChecks::isNormalMap}, "ps-t3"}}};
config.objRegRemaps   = {{"head", {{"ps-t1", {{"ps-t0", &RegValChecks::isDiffuse}}, true},
                                   {"ps-t2", {{"ps-t1", &RegValChecks::isLightMap}}, true}}}};
```

**`RegValChecks` tests the RESOURCE NAME** --- `isDiffuse` is `containsIgnoreCase(val,
"diffuse")` and nothing more. A name is a label the modder picks, and a mod ported forward
keeps its old labels long after the content behind them has moved. LisaStudent1 binds `ps-t0`
to a section called `ResourceLisaStudentHeadDiffuse` that holds her **normal map**. Guarding on
that name does not detect "already shifted"; it detects what somebody typed.

This cost a full cycle and a wrong bug report. The guarded row left `ps-t0` in place on every
LisaStudent mod, the output was read as "the fix is deleting the diffuse", and a second guard
was added to "fix" it --- when the unguarded shift had been right all along and the resource
names were the only thing saying otherwise.

**The register POSITION is the contract.** A character's row says what slot the source binds
each map to; shift on that, unconditionally, the way the pure-Python rows always did. Reach for
a `RegValChecks` guard only where the *value* genuinely decides something the position cannot ---
a texture edit that should only run on one of two things a slot may hold --- and never to infer
what a texture IS.

<br>

### Three things the merge and the split can do that most characters never need (2026-09-12)

**1. A merge can put one source object in BOTH generated `.ini` files.** The pure-Python rows
spell it by listing the source twice --- `{"head": ["head", "head"]}` --- and here it is
`{"head", {"head", "head"}}`: the first target claims the main group, the second collides into
the next, which is exactly `objSplits`' documented first-claim rule doing the work. Diluc and
Fischl both need it; Lisa and Keqing do not, and their head appears only in the first file. The
symptom of getting it wrong is the second overlapping `.ini` drawing a body with no head --- and
**no section-name diff can see it**, because the head section exists either way, just in one
file instead of two. Count the sections PER FILE.

**2. A split can name a target object that neither character's parser lists.** Kaeya draws
three objects and has FOUR indices: `IndexData` gives him an `extra` at 47727 that no Kaeya
`.ini` file declares. It exists only as the far half of KaeyaSailwind's dress split
(`{"dress", {"dress", "extra"}}`). So when a split's target list looks longer than the target's
`drawnObjs`, check `IndexData` before assuming it is a typo --- the index table is the authority
on what a model draws, not the parser config.

**3. `objRegRemovals` takes keys that are not registers.** KaeyaSailwind -> Kaeya strips
`ResourceRefHeadDiffuse`, `ResourceRefHeadLightMap` and `$CharacterIB` --- 3dmigoto's
reflection-support keys, which a mod writes beside its bindings and which name the SOURCE's
slots. Carried across unchanged they point the reflection pass at the wrong textures. They go
through the same `objRegRemovals` as a `ps-t0`; the field removes by KEY and does not care that
the key looks like a register.

One asymmetry worth knowing because it looks like a bug and is not: that row strips those keys
from head, body and dress but **not** from `extra`, and the pure-Python table defines a
`ReflectionExtraRemove` it then never uses. Transcribed as-is rather than corrected.

<br>

### A SPLIT's second copy is a separate target, and the register edits are keyed by target

`objRegRemovals` and `objRegRemaps` are keyed by TARGET object. A split makes a second copy of
one source graph under a different target name --- LisaStudent's `body` becomes Lisa's `body`
**and** `dress` --- and that copy arrives with the same registers bound the same way. Name only
the first and the shift applies to half the model:

```cpp
config.objSplits      = {{"head", {"head"}}, {"body", {"body", "dress"}}};
config.objRegRemaps   = {{"head", ...}, {"body", ...}, {"dress", ...}};   // all THREE
```

The pure-Python rows do not need the third entry because `preRegEditOldObj` makes the edit run
before the split, so both copies inherit it --- which is the same flag that makes Klee's texture
edit land on her dress. Transcribing such a row into this template means writing the copy out
explicitly. Nothing catches it: the section NAMES are all present, the references all resolve,
and only reading the two copies' bodies side by side shows one shifted and one not.

<br>

### Widening what CLASSIFIES runs fixer rows that have never run (2026-09-12)

The bug above had been in the tree since the morning and no A/B could see it, because the only
mod that would have exposed it was classifying as the wrong character and never reached that row
at all. Teaching the classifier to read hashes fixed the classification, and the very first run
afterwards produced the broken head.

So: **a classification change is a fixer change.** Every mod that starts classifying differently
is now being run through a row that no test, no A/B and no in-game session has ever exercised on
it. Re-A/B each one individually, read the section bodies rather than the section names, and
expect to find something --- these are by definition the inputs the row was never written
against. The old script is no help here either: it classifies by name, so on exactly these mods
there is no reference output to compare to.

<br>

### KNOW WHICH CHECK YOUR SUMMARY LINE IS (2026-09-13)

`--ab`'s run prints two comparisons that are easy to conflate, and one of them is the line that
looks like a score:

```
--- remapped section names, old vs new ---     <- a diff of the section NAME lists
--- generated binaries, old vs new ---
  4 identical, 0 differ, 8 only-old, 10 only-new   <- cmp_binaries.py: the .dds and .buf FILES
```

That `N identical, N differ` line is about the **files a fix writes**, not about sections. It is
the stronger check of the two --- a texture that comes out with different pixels shows up here
and nowhere else --- but reporting it as "the sections match" claims something it never tested,
and hides that the section diff is printed separately just above. Read both, and name the one
you mean.

<br>

### THE OLD SCRIPT'S `--version` IS THE VERSION FIXED **TO**, AND IT DRIVES FOUR THINGS (2026-09-13)

`FixRaidenBoss6.py`'s `--version` becomes `IniFile.version`, and one value then selects **all**
of: the parser row, the fixer row, the version-keyed hashes, and the indices. This checkout
splits that in two, because they are genuinely independent -- the ordinary case is a mod written
for an old game version being fixed with the newest fix, which one option cannot express:

| knob | option | selects |
| --- | --- | --- |
| `RemapService::toVersion` | `--version` / `-v` | the FIXER row. `IniFixBuilderData::repo` is keyed `{fromVersion, fromMod, toVersion, toMod}` and every shipped row is keyed from `1.0`, so this half alone picks it. **This is the pure-Python API's `version`** |
| `RemapService::fromVersion` | `--fromVersion` / `-fv` | the PARSER row, the remover, and the hashes/indices the mod is read with |

So **reproducing the old script at version X means passing BOTH**: `--version X --fromVersion X`.
Passing one alone compares a fix built for X against hashes looked up for the latest version, and
the resulting divergence is a bug in neither script. `scratchpad/ab_ver.sh` does this for you.

Two notes for anyone reading an older comment in this tree. Until 2026-09-13 `RemapService` had no
`toVersion` at all and `createIni` handed `IniFile` a hardcoded `std::nullopt`, so `--version`
could select a parser row and *never* a fixer one -- every run got the newest fix whatever was
asked for. The first repair, one option setting both halves, was no better: it made every A/B at a
historical version uninterpretable, since a divergence could be coming from either selection.

<br>

### TRANSCRIBING A ROW: THE FOUR WAYS IT GOES WRONG AND STILL BUILDS (2026-09-13)

All 59 historical rows are implemented now -- every `4_0` through `5_7` entry, and the two
`giDefault`s. They produced four distinct classes of mistake between them, and **not one of them
was a compile error or a crash**. Each built, ran, reported success, and wrote output that was
wrong in a way only the A/B could see. In the order you are likely to hit them:

**1. The FIXER CLASS decides how to read the object map, not the map's shape.** The identical
literal `{"body": ["body", "dress"]}` means opposite things:

| fixer class | reading | means |
| --- | --- | --- |
| `GIMIObjSplitFixer` | SOURCE -> targets | this source's body becomes the target's body and dress |
| `GIMIObjMergeFixer` | TARGET <- sources | the target's body is fed by this source's body and dress |

`lisa4_0` and `lisaStudent4_0` have near-identical maps and opposite classes. Reading Lisa's
merge as a split inverted her whole remap and emitted a dress apparatus the old script never
writes -- 35 only-new sections, and it ran perfectly.

**2. An object OMITTED from a merge map goes into EVERY generated file.** Naming it explicitly
once is what restricts it to the first. `jeanSea6_1` names its head; `jeanSea4_0` does not mention
it at all. Since `objSplits` here is all-or-nothing, "in both files" has to be spelled out as two
entries: `{"head", {"head", "head"}}`.

**3. An EXPLICIT repeat is lost the same way, in the inversion.** `ayakaSpringbloom5_6`'s
`{"head": ["body", "body"], ...}` feeds target head from source body TWICE, so inverting to the
source-keyed form gives source body THREE targets. `shenheFrostFlower5_7` takes it further --
`{"head": ["head", "head", "head"], "body": ["head", ...]}` gives its head FOUR.

(2) and (3) are the same rule reached from opposite directions, and both produce **exactly one
missing section in the second generated file**. That is invisible to `cmp_binaries` -- 0 differ
throughout -- and invisible to the section-NAME check, because the section still exists globally,
just in the wrong file. Only the per-file body comparison sees it.

**4. The FIXER row says what is EDITED; the PARSER row says what EXISTS.** This one bit twice on
the same character:

- `ayaka4_0`'s `RegTexEdit` names only REGISTERS (`{"BrightLightMap": ["ps-t1"], ...}`). Which
  object owns each edit is in her parse row -- head/ps-t0, body/ps-t1, dress/ps-t0. Reading the
  fixer row alone put all three on the head: three edits of one texture, body and dress untouched.
- `drawnObjs` is the parse row's object set, `[{"head", "body", "dress"}]` -- **not** the objects
  the fixer row happens to name in its removals, which for all four of her historical rows is just
  head and body. Getting it wrong dropped her dress remap entirely.

The first of those failed to compile only by luck, because the helper names happened to differ.
With matching names it would have built clean. **A character's fix is the PAIR of rows; reading
one of them is not transcription.**

<br>

### A ROW CAN GET SIMPLER WITH THE VERSION, SO DO NOT INTERPOLATE (2026-09-13)

The tempting shortcut across 59 rows is to derive one from its neighbour. It works exactly where
the pure-Python rows say it does and nowhere else:

- **`5_0` really is `4_0` with one thing changed** -- `TexFx` renamed its transparency
  sub-commands at 5.0, `T.0`/`T.1` becoming the Natlan `TN.0`/`TN.1`. That rename is the entire
  difference between the `...4_0` and `...5_0` value-rename constants.
- **`5_7` really is "the draw call moved"** for eight characters -- `IbRemapData` +
  `IbDrawIndexedRename` + `IbTempToDrawIndexed` + a postModel `drawindexed` removal, which is one
  `moveDrawIndexed` here. Those eight were GENERATED from their `4_0` rows rather than retyped,
  because the bodies are register lists and retyping one is how a register goes missing.

And then it stops. `lisa5_7` is three removals and a merge -- the register shift, the invented
normal map and the `TexFx` re-issue that `lisa5_4` carries are **gone** by 5.7. `nilouBreeze5_7` is
three removals, full stop. `ayaka5_7` drops the `ps-t0 -> ps-t1` duplication that `ayaka5_6` has,
and then **`ayaka6_1` puts it back**. A row is not a monotonic accretion of its predecessors, so
reading either neighbour and interpolating gives a wrong row that builds.

<br>

### THE OLD SCRIPT CRASHES ON ONE ROW, AND THE A/B READS THAT AS OUR BUG (2026-09-13)

`FixRaidenBoss6.py` raises on `kiraraBoots5_7`:

```
TypeError: _regValIsOrFixWrapper() missing 1 required positional argument: 'part'
```

It fixes **0 of 1 mods** and writes no remapped sections at all. The A/B then reports every
section our row produces as `only new`, which reads exactly like over-production. `kirara5_7` uses
the same guarded-remap machinery and runs fine on both sides, so there is nothing structural to
infer from it either.

**A one-sided A/B is not a pass and not a fail -- it is no measurement.** Read the old side's log
before interpreting a lopsided only-new count; `fixed 0 mods and skipped 1` is right there in the
summary. That row is marked transcription-reviewed-only in the code, which is the honest status
and the one the next reader needs.

<br>

### `defaultFactory()` IS SOMETIMES THE ANSWER, NOT A STUB (2026-09-13)

Both tables' `giDefault` returned `IniFixBuilder::defaultFactory()` / 
`IniParseBuilder::defaultFactory()` and sat on the to-do list for months because that is what every
genuine stub looked like too. Their pure-Python bodies are `(GIMIFixer, [], {})` and
`(GIMIParser, [], {})`, and those factories build exactly that -- a real `GIMIFixer`/`GIMIParser`,
not a bare base. **They were the implementation.** `giDefault` is what Raiden falls back to at 4.0
and ArlecchinoBoss at 4.6.

The lesson generalises past this one function: a line that is indistinguishable from a placeholder
will be read as one indefinitely. Both now carry a comment saying why they are correct.

<br>

### A HISTORICAL ROW HAS TO SWITCH OFF WHAT THE TEMPLATE DOES BY DEFAULT (2026-09-13)

`makeGIMICharFixer`'s defaults are **6.1-era**. Three of them are things the pure-Python 4.0 rows
do not do, and none of them shows up in a section-name diff or a binary comparison:

| default | what a pre-6.x row sets | why |
| --- | --- | --- |
| re-issues `NNFix` for every drawn object | `objFixCalls` with an **empty list per target** | the whole NNFix/ORFix layer postdates these rows |
| `swapFaceRegs = true` | `false` | the swap corrects something GI 6.x did to the shader; at 4.0 the diffuse still belongs on `ps-t0` |
| `removeSrcFixCalls = true` | `false` | the strip exists because the fix re-issues those calls; a row that re-issues nothing just **deletes the modder's line** |

The third is the subtle one, and it is a **framework-versus-row** mistake worth recognising
generally. In the pure-Python original, dropping the mod's own `ORFix`/`NNFix` calls is *per-row
configuration*: every 6.1 row carries its own `RegRemove(*cls.ORFixCompleteRemoval)` and no 4.0
row does. This template folded it into the framework as an unconditional step -- correct for every
character currently on it, and silently wrong for any row that does not re-issue. It showed
as `run = CommandList\global\ORFix\NNFix` present in the old script's `--version 4.0` output
for RosariaCN's head and absent from ours.

**When the template does unconditionally what the source table did per row, the fix is a flag,
not a smarter rule.** The tempting repair here was to derive the strip set from `objFixCalls` --
"strip exactly what you re-issue", which is more principled, matches the rule already used for
`TexFx`, and is what the surrounding comment says. It is also not equivalent, and the difference
is invisible unless you measure it: see the next section.

<br>

### MEASURING A CHANGE TO SHARED FIXER CODE: THE A/B CANNOT DO IT (2026-09-13)

`GIMICharFixer` is shared by **forty-two** characters -- every one that is not a multi-component
skin, which have their own two templates -- so any edit to it needs a regression
check -- and **the A/B against the old script is the wrong instrument**. Several divergences from
that script are deliberate and permanent (the face register swap, the reworked placement of the
re-issued draw call and libraries), so `0 of 5 shared .ini files identical in shape` is the
*expected* reading both before and after your change. It cannot tell you which differences you
just caused.

Run **this checkout against itself**, across a spread of mods, with and without the edit:
`scratchpad/batch9/newside.sh <tag>` fixes a fixed list of twelve, concatenates every `.ini` it
writes into one blob per mod, and a plain `diff` of the two tags then attributes every changed
line to the edit and nothing else. Budget two rebuilds (`git checkout --` the one file, build,
capture, restore, build, capture); the link alone is about five minutes here.

That check is what caught the "principled" version of the fix above. Twelve mods, and it moved
two of them:

```
SAME    Arlecchino, AyakaSpringbloom, Ganyu, Jean, JeanSea, Kaeya,
        KaeyaSailwind, Keqing, KiraraBoots, Xiangling
CHANGED CherryHuTao:    0 removed, 2 added   (+2 run = ...ORFix\ORFix, where the old script writes 4 and we now wrote 6)
CHANGED GanyuTwilight:  1 removed, 2 added   (+1 ORFix, and TexFx\TN.0 MOVED as a knock-on)
```

Ten of twelve unchanged is exactly what a wrong-but-plausible change looks like here. The flag
version leaves all twelve byte-identical.

<br>

### A COUNT OF `NNFix` IN THE OUTPUT IS NOT EVIDENCE ABOUT THE FIXER (2026-09-13)

**The fix copies a section's body verbatim into the remapped section.** So a mod whose own `.ini`
already calls `NNFix` has those lines in the output at every version, from every fixer row,
including a row that does nothing at all.

This cost most of a day. Checking the historical `4_0` rows, `RosariaCN` appeared to prove the old
script *ignored* `--version`: 10 `run =` lines at `--version 4.0` and 10 at its default, where
`rosariaCN4_0` is `(GIMIObjRegEditFixer, [], {})` and should have emitted none. The conclusion
written down was "the A/B oracle is unreliable" and the next 59 rows were held back on it.

The oracle was fine. `RosariaCN1`'s **unfixed baseline** already contained 8 `NNFix` and 8 `ORFix`
calls. Old-script-against-itself, 4.0 vs default:

| | Amber | Barbara | Diluc | MonaCN | RosariaCN |
| --- | --- | --- | --- | --- | --- |
| `NNFix` @4.0 / @default | 0 / 8 | 0 / 24 | 0 / 3 | 0 / 2 | **8 / 8** |
| in the unfixed baseline | 0 | 0 | 0 | 0 | **8** |

The flag worked on `RosariaCN` too: its real 4.0-vs-default difference was two hashes and one
`run` line **moved** -- which a count cannot see in either direction.

Three rules out of it:

- **Diff, never count.** `ab_ver.sh` prints the baseline's own `NNFix`/`ORFix` totals next to the
  run's for exactly this reason, and the whole-text diff is the line to read.
- **Ask the source directly when you can.** Whether the old script honours a flag is answerable
  from its own tables in seconds -- `scratchpad/batch9/probe_oldver2.py` imports
  `FixRaidenBoss6.py` and prints, per mod type, which row each version resolves to. That is a fact
  about the selection; a run's output is that fact plus everything else the fix did.
- **Compare the old script to ITSELF before comparing it to ours.** `old_ver_ab.sh` runs it at two
  versions with no new-side involved, which separates "the flag did nothing" from "the flag worked
  and the two rows agree" -- indistinguishable in a three-way comparison.

<br>

### `skipped` in the download summary means two different things (2026-09-13)

The run's last line reads like a tally of work done:

```
downloaded 1 files, copied 1 files from existing downloads and skipped 3 downloads
```

**`skipped` counts both "already had it / did not need it" and "could not fetch it".** A github
DNS outage produces `skipped 1` and so does a redundant request that was correctly elided; the
same Arlecchino mod printed `copied 4, skipped 0` on one run and `copied 1, skipped 3` on the
next, both self-consistent and both with zero dangling references. So a clean-looking `skipped N`
is **not** evidence the downloads succeeded. Check `check_dangling.py` for whether the files a
fix references actually exist, and grep the log for `Attempt .* failed` if you need to know
whether the network was the reason --- this is the counter-that-cannot-be-wrong trap from the
root `CLAUDE.md`, still live in this one line.

<br>

### What an A/B structurally CANNOT see: the data both scripts share

The A/B compares this library against `FixRaidenBoss6.py`. Where the two **share a defect**, it
reports agreement, which reads as a pass. That is not hypothetical --- it hid two dead hash rows
for the whole life of the C++ table (see Overview's habit 16): `"29cf09   14"` and
`"b0e089    15"`, spaces and all, matching nothing in either script.

**So for anything that comes out of a DATA table, add a check on the data's own shape**, separate
from any comparison:

```bash
# every hash must be 8 lowercase hex digits; the only intended exceptions are
# ShenheFrostFlower's two '000050-ps-t3' shadow ramps
py -3 -c "import io,re; t=io.open('src/data/HashData.cpp',encoding='utf-8').read(); \
  rows=re.findall(r'\{\{\"([^\"]*)\",\s*\"([^\"]*)\",\s*\"([^\"]*)\"\},\s*\"([^\"]*)\"\}',t); \
  print([r for r in rows if not re.fullmatch(r'[0-9a-f]{8}', r[3])])"
```

**And note what the repair did NOT prove.** No mod in `Importer/GIMI/Mods/` binds either hash, so
re-running the A/Bs afterwards showed no change at all --- Nilou and Ganyu both came back 0 differ,
0 undefined, 0 dangling, exactly as before. The rows are correct now and currently unexercised;
they take effect for a mod that binds a dress lightmap by hash. Saying "verified by A/B" of a
latent repair like this one would be false, and the distinction is worth keeping: a green A/B after
a data fix means *nothing regressed*, not *the fix works*.

### What to check

```bash
# 1. Was it remapped at all? An unremapped .buf is byte-identical to its source,
#    produces a correct-looking .ini, and reports success.
cmp -s "$d/<Folder>/<Char>Blend.buf" "$d/<Folder>/<Char><Target>RemapBlend.buf" \
  && echo "NOT remapped" || echo "remapped"

# 2. Was it remapped CORRECTLY? Check 1 cannot tell you -- a file remapped twice
#    passes it. Diff against the old script's output instead, for every sub-mod
#    and every target.
cmp "$old/<Folder>/<Char><Target>RemapBlend.buf" "$new/<Folder>/<Char><Target>RemapBlend.buf"
```

**Check 2 is not optional on a character with more than one target.** It is the only thing that
caught Jean -> JeanSea being remapped through JeanCN first: the `.ini` was perfect, references all
resolved, and the model came out warped in game. If you write that comparison yourself, read
[Overview](../Overview/CLAUDE.md)'s habit 10 first -- a mistyped filename makes `cmp` report a
mismatch that is really your harness.

Then: the set of generated sections vs the old script's, each section's content diffed, and
**repeat-run stability** — run the fix 3-4 times and confirm `merged.ini` comes out byte-identical
every time, then `-u` and confirm it lands back on the pristine file. Repeat runs are where
re-fixing your own output, unbounded trailing newlines, and line-ending reflow all show up, and none
of them appear on a single run.

Finally, **ask the user to check in game and send a screenshot.** That is the only test for whether
the vertex groups are right.

### Reading a screenshot: shape vs colour

Two independent things can be wrong, and the screenshot says which:

- **Shape wrong** -- spikes, stretched geometry, the model torn across the screen. That is the
  **vertex** side: the blend weights (`Blend.buf` / the VG remap), or a `match_first_index` putting
  one object's vertex range onto another. `Images/Raiden/6_1/RaidenBlendBroken.jpg` is this failure
  and `RaidenWorking.jpg` is the same mod fixed.
- **Shape right, colours wrong** -- the silhouette is perfect and the character is flat green,
  yellow or pink. That is the **texture** side: a register that should hold a diffuse is being
  handed a `LightMap.dds` or similar. Either the texture-to-register mapping is wrong, or the
  texture itself needs modifying.

`Images/Amber/6_1/AmberLightMapInDiffuse.jpg` is the second kind -- **and it is worth knowing why,
because it is a fixer bug wearing a texture bug's clothes.** It is what Amber looks like on game
version 6.x when **`NNFix` was never applied**. ORFix/NNFix do some genuinely useful texture
copying, but much of that external library is an overglorified `regEdits/`, and from 6.x on a mod
that does not re-issue `NNFix` loses the copy that puts the right texture into the right register.

So on 6.x, "all green" is the expected symptom of the `RegDelimitedAdd` step silently not firing.
**Check `grep -c NNFix` on the output before concluding anything about textures.** The Amber mod
used for testing is genuinely broken in the texture department, and the old pure-Python library
still remapped it back to its correct colours -- so anything less than that is this library's
regression, not the mod's fault.

<br>

## Things this repo's writers must not do to a user's mod

Learned by doing them:

- **Do not change line endings.** `IniFile::readFromDisk` normalizes CRLF to LF; both writers
  (`IniFile::write` and `IniFileFixContext::writeFixedFile`) restore the file's own ending via
  `IniFile::lineEnding()`. There are exactly two writers — fixing one and not the other looks fixed
  and is not.
- **Do not let output grow across runs.** The fix appends a `\n\n` separator every run and the
  removal does not take the previous one back out, so `srcTxt` is `rstrip`'d first.
- **Do not leave a mod without its `.ini` file when something throws.** A fix *moves the file
  aside before it writes* (`disableIni` renames `X.ini` to `RemapBKUP<name>.txt` and does not copy
  it back), so every exception between those two points used to destroy the user's mod.
  `IniFile::fix` now carries a scope guard that restores from `fileTxt_` on unwind. **Restore from
  memory, never from the backup** -- a run with `keepBackups` off deletes the backup, and the
  rename may have overwritten an older one the modder was keeping.
- **Do not re-classify this software's own output.** `GIMISectionClassifier::classify` refuses
  sections whose name carries `Remap` (as `classifyByTextureOverrideName` always has). A leftover
  remapped section keeps a perfectly valid hash and classifies just as convincingly as the original,
  which is how a second run comes to remap an already-remapped name into
  `…RaidenBossRemapRaidenBossRemapBlend`.
