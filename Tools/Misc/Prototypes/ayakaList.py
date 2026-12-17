#
# ===== ayakaList =====
#
# Ayaka -> AyakaSpringbloom at GI 6.1, from the API alone. The parser is a GIMIParser with a classifier and ONE list of
# edits, the fixer a GIMIFixer with ONE list of edits; every rule is a visible step, written out where it runs over what
# the mod writes (GraphCollect rows; LogicTools where a rule reasons over the conditions the rows hold under):
#
#   * replace the hashes and indices -- a texture override's (`hash = <her texture>` / `this = ...`) included
#   * remap the blend
#   * edit three textures for the skin's shaders, and give the head and body the flat normal map the skin reads
#   * move each texture to the register the skin reads it from, and drop the ones it does not read
#   * fix the face's texture swap from GI 6.1, and call ORFix (head, body) or NNFix (dress) once before each draw
#   * fix the draws: keeping the original drawindexed scheme breaks mods
#
#   py -3 ayakaList.py <mod folder>          fixes the folder with this parser and fixer
#   (Tools/Misc/Diagnostics/listAB.py compares it with the compiled fix)
#

import sys

import FixRaidenBoss2 as FRB


K, N, L, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.LogicTools, FRB.GraphCollect
P, F = FRB.GIMIClassicParser, FRB.GIMIClassicFixer
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's (a decision is named after its variable)
ROWS, FACE_ROWS = FRB.IniParseRows.Objs, "faceRows"

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Ayaka", "AyakaSpringBloom"

# her game files, published under GI/Ayaka/4_0 as Ayaka<Name>: the drawn objects' textures and index buffers, the face's
# diffuse, and the blend / position / texcoord buffers (texcoord 20 bytes a vertex)
SOURCE_TABLE = P.Table(modTypeId = FRB.ModTypeId.Ayaka, folder = "Ayaka", version = "4_0", prefix = "Ayaka",
                       drawnObjs = ["head", "body", "dress"], texcoordStride = 20)

# each object stays itself; the skin reads a normal map on the head and body, so each texture there moves up a slot (the
# diffuse also at ps-t1, the light map at ps-t2, the metal map at ps-t3), the registers it does not read go first, and
# those two call ORFix (the dress, NNFix)
TABLE = F.Table(splits = F.oneToOne(["head", "body", "dress"]),
                removeRegs = [("head", ["ps-t2"]), ("body", ["ps-t3"])],
                remapRegs = [("head", [("ps-t1", ["ps-t2"]), ("ps-t0", ["ps-t0", "ps-t1"])]),
                             ("body", [("ps-t2", ["ps-t3"]), ("ps-t1", ["ps-t2"]), ("ps-t0", ["ps-t0", "ps-t1"])])],
                fixCalls = [("head", [K.ORFixPath]), ("body", [K.ORFixPath])],
                # three texture edits, on the registers they sit at before the registers move: the head's diffuse nearly
                # transparent (alpha 1), the body's light map brighter (alpha - 78), the dress's diffuse opaque (alpha 177)
                # -- each set alpha written at gamma 1 / 2.2 (the API has no filter that sets an alpha, so the compiled
                # fix's AyakaFixer.cpp writes these two as functions too); and the same edits on a recolour of those
                # textures (`hash = <her texture>` / `this = ...`)
                texEdits = [F.TexEdit(obj, reg, name, edit) for obj, reg, name, edit in [
                    ("head", "ps-t0", "TransparentDiffuse", lambda tex: (FRB.TexEditor.setTransparency(tex, 1), tex.info.update(gamma = 1 / 2.2))),
                    ("body", "ps-t1", "BrightLightMap", FRB.CppTransparencyAdjustFilter(-78).transform),
                    ("dress", "ps-t0", "OpaqueDiffuse", lambda tex: (FRB.TexEditor.setTransparency(tex, 177), tex.info.update(gamma = 1 / 2.2))),
                    ("tex_head_diffuse", K.This, "TransparentDiffuse", lambda tex: (FRB.TexEditor.setTransparency(tex, 1), tex.info.update(gamma = 1 / 2.2))),
                    ("tex_body_lightmap", K.This, "BrightLightMap", FRB.CppTransparencyAdjustFilter(-78).transform),
                    ("tex_dress_diffuse", K.This, "OpaqueDiffuse", lambda tex: (FRB.TexEditor.setTransparency(tex, 177), tex.info.update(gamma = 1 / 2.2)))]])
# the flat normal map the skin reads on the head's and body's ps-t0, which Ayaka never had
# (kept out of TABLE: a TexAdd's creator read back from the table is C++-owned, and TexCreate needs a shared one)
TEX_ADDS = [(obj, "ps-t0", "NormalMap", FRB.CppTexCreator(1024, 1024, FRB.Colours.NormalMapPurple1)) for obj in ["head", "body"]]

# ============================================================================================ what the data implies

FRB.CppGlobalModTypes.registerAll()
CHAR = next(modType for modType in FRB.CppGlobalModTypes.all() if modType.modTypeId == SOURCE_TABLE.modTypeId)
TARGET_ID = next(modType for modType in FRB.CppGlobalModTypes.all() if modType.name == TARGET).modTypeId

# the source's objects: the drawn ones by ib + match_first_index, the rest by a hash type of their own -- a texture's
# included, so a texture override is an object too
DRAWN = [("", obj) for obj in SOURCE_TABLE.drawnObjs]
IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = SHARED = [("", obj) for obj in FRB.GIMISteps.SharedObjs]
MESH = DRAWN + [IB, BLEND, POSITION, TEXCOORD]  # every object of her mesh a file may bind
HASH_OBJECTS = {**{key: ("", kind) for key, kind in FRB.GIMIParser.hashObjects()}, FRB.GIMIParser.faceDiffuseHashKey(): FACE}
TEXTURES = sorted(obj for key, obj in FRB.GIMISectionClassifier.buildDefaultClassifier(CHAR).hashKeyOnlyToModObj.items()
                  if key.startswith("tex_") and key not in HASH_OBJECTS)
OBJS = DRAWN + SHARED + TEXTURES
FILES = P.files(SOURCE_TABLE)   # her game files

# each source object onto its target objects: a target claimed twice takes the first claim in the mod's own file and the
# second in a copy of it (group 1, ...)
SPLIT = FRB.GraphGroupRemap.copies([(("", src), ("", tgt)) for src, tgts in TABLE.splits for tgt in tgts])
CLAIMS = [(src[1:], (component, obj), group) for src, targets in SPLIT.items() for group, component, obj in targets]   # (source, target, which file)
GROUPS = sorted({group for _, _, group in CLAIMS})
TARGETS = list(dict.fromkeys(tgt for _, tgt, _ in CLAIMS))


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built
    classifier = FRB.GIMISectionClassifier.buildDefaultClassifier(CHAR, iniFile.fromVersion)
    classifier.hashKeyOnlyToModObj = {**classifier.hashKeyOnlyToModObj, **HASH_OBJECTS}
    classifier.hashNonVersionVals = {"name": SOURCE}      # a hash lookup only among the source's own rows

    return FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
      commandEdits = [
        # ---- correlated .ini states: an object a linked .ini draws goes to the file that binds the buffers -- given away
        #      here, adopted (with every section it reaches) there; the adopted sections' resources renamed <name>RemapRef
        FRB.GraphVarApply([], lambda: {DRAWN[i] for i in iniFile.givenAway([classifier.identityOf(obj, SOURCE) for obj in DRAWN],
                                                                             classifier.bindsPosition)}, "givenAway"),
        *[named("giveAway", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "givenAway", onlyWhenKey = obj)) for obj in DRAWN],
        FRB.GraphVarApply([], lambda: {DRAWN[i]: found for i, found, _ in iniFile.adoptions(
            [classifier.identityOf(obj, SOURCE) for obj in DRAWN], classifier.bindsPosition)}, "adoptions"),
        FRB.GraphVarApply(["adoptions"], lambda found: set(found or {}), "adopted"),
        FRB.GraphVarApply(["adoptions"], lambda found: sorted(r for _, resources in (found or {}).values() for r in resources), "adoptedRefs"),
        *[named("adopt", FRB.GraphCreate((0, *obj), z3 = z3, sectionsOf = lambda group, obj = obj:
              [s for _, s in FRB.EditScope.parseData().variables()["adoptions"][obj][0]] if group == 0 else [],
              onlyWhen = "adopted", onlyWhenKey = obj)) for obj in DRAWN],

        # ---- what the mod writes for each object, each line with its `if`
        named("collect", C({(0, *obj): lambda key: True for obj in OBJS}, into = ROWS, withConditions = True)),

        # ---- facts off the .ini
        FRB.GraphVarApply([], lambda: iniFile.downloadMode != FRB.DownloadMode.Disabled, "downloadsOn"),
        FRB.GraphVarApply([], lambda: classifier.linkedBindsPosition(iniFile), "linkedBuffers"),   # a linked .ini binds her buffers
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, MESH, FRB.GIMIParser.meshKeys())), "bindsMesh"),

        # ---- her game files, then each rule
        named("everyFile", FRB.GraphVarApply([], lambda: list(FILES), "files")),
        # a file binding none of her mesh (icons, a watcher of her position, a recolour by texture hash) downloads nothing
        named("drawsMesh", FRB.GraphVarFilter("files", ["bindsMesh"], lambda f, mesh: mesh)),
        # a texture the mod recolours by hash is left to the game, where the remapped override replaces it (the face's
        # diffuse is recoloured on the face's own section, which its hash matches)
        named("notRecoloured", FRB.GraphVarFilter("files", [ROWS], lambda f, rows:
            not C.rowsOf(rows, [FACE if (f.component, f.obj) == FACE else f.texture], [K.This]))),
        # an object the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards
        named("notUndrawn", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: not ((f.component, f.obj) in DRAWN
            and not C.rowsOf(rows, [(f.component, f.obj)])
            and bool(C.rowsOf(rows, [POSITION]))
            and bool(C.rowsOf(rows, [IB], [K.Handling], K.Skip))))),
        # a file whose buffers a linked .ini binds: only its own objects
        named("notSiblingSupplied", FRB.GraphVarFilter("files", [ROWS, "linkedBuffers"], lambda f, rows, linked: not linked
            or bool(C.rowsOf(rows, [POSITION]))
            or ((f.component, f.obj) not in (BLEND, POSITION, TEXCOORD) and bool(C.rowsOf(rows, [(f.component, f.obj)]))))),
        # where the mod binds her position, an object of a section no state draws in -- with no ib of its own, no draw, and
        # no game draw (her position bound and the game's draw not skipped) -- needs none of its files
        named("notUnneeded", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: (f.component, f.obj) not in DRAWN
            or not C.rowsOf(rows, [POSITION])
            or not C.rowsOf(rows, [(f.component, f.obj)])
            or L.sometimes(L.conditionOf(C.rowsOf(rows, [(f.component, f.obj)], [K.Ib]), z3)
                           | L.conditionOf(C.rowsOf(rows, [IB, (f.component, f.obj)], list(K.DrawCommands)), z3)
                           | (L.conditionOf(C.rowsOf(rows, [POSITION], [K.Vb0]), z3)
                              & ~L.conditionOf(C.rowsOf(rows, [IB, (f.component, f.obj)], [K.Handling], K.Skip), z3))))),
        # ...and its game ib only where some state draws without the mod's own: !ib && (draws || (vb0 && !skip))
        named("notUnneeded", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: (f.component, f.obj) not in DRAWN or f.reg != K.Ib
            or not C.rowsOf(rows, [POSITION])
            or not C.rowsOf(rows, [(f.component, f.obj)])
            or L.sometimes(~L.conditionOf(C.rowsOf(rows, [(f.component, f.obj)], [K.Ib]), z3)
                           & (L.conditionOf(C.rowsOf(rows, [IB, (f.component, f.obj)], list(K.DrawCommands)), z3)
                              | (L.conditionOf(C.rowsOf(rows, [POSITION], [K.Vb0]), z3)
                                 & ~L.conditionOf(C.rowsOf(rows, [IB, (f.component, f.obj)], [K.Handling], K.Skip), z3)))))),
        # the files of the objects the mod has sections of first, then the ones it has none of
        named("filledFirst", FRB.GraphVarApply(["files", ROWS], lambda files, rows: sorted(
            files, key = lambda f: not C.rowsOf(rows, [(f.component, f.obj)])), "files")),

        # ---- what is fetched: every file kept, downloads on; and the objects given a section carrying their identity
        FRB.GraphVarApply(["files", "downloadsOn"], lambda files, on: {(f.obj, f.reg) for f in files} if on else set(), "fetched"),
        FRB.GraphVarApply(["files", ROWS, "downloadsOn"], lambda files, rows, on: {(f.component, f.obj) for f in files if on
            and not C.rowsOf(rows, [(f.component, f.obj)]) and classifier.identityOf((f.component, f.obj), SOURCE)}, "invented"),

        # ---- the files referenced: an invented section carries its identity and its object's first file, then each file
        #      at the top of each section (a texture, an ib) or on every part missing it (a buffer)
        *[named("invent", FRB.GraphCreate((0, *obj), z3 = z3, plainSections = lambda obj = obj: [(N.getTextureOverrideRemapFix(*obj, SOURCE),
              list(classifier.identityOf(obj, SOURCE)) + [(f.reg, f.reference(SOURCE)) for f in FRB.EditScope.parseData().variables()["files"]
                                                          if (f.component, f.obj) == obj][:1])],
              onlyWhen = "invented", onlyWhenKey = obj)) for obj in OBJS],
        *[named("fill", FRB.GraphGroupEdit([{(f.component, f.obj): [
              FRB.RegFillMissing(f.reg, [(f.reg, f.reference(SOURCE))], FRB.RegFillMissingMode.TopdownCover, True, coverOnlyUncovered = True)
              if f.perSection else
              FRB.RegFillMissing(f.reg, [(f.reg, f.reference(SOURCE))] + list(f.refKVPs), FRB.RegFillMissingMode.FillMissing, True,
                                 everyMissingPart = True)]}], onlyWhen = "fetched", onlyWhenKey = (f.obj, f.reg))) for f in FILES]])


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    z3, fromVersion, toVersion = iniFile.z3Ctx, iniFile.fromVersion, iniFile.toVersion
    window = FRB.GIMIObjPartFilter(CHAR.hashes, CHAR.indices, {FRB.GIMIParser.ibHashKey()}, fromVersion)   # a source object's lines in a shared ib section

    return FRB.GIMIFixer(parser, modsToFix = [toModName], copyPreamble = TABLE.copyPreamble,
      hiddenModObjs = {("", obj) for obj in TABLE.hiddenObjs},     # the mod's own face sections are commented out: the fix's copy replaces them
      graphGroupEdits = [
        # 0. each of the parser's decided `files`, declared and fetched once over every object naming it, where a section
        #    binds it (no binding, nothing collected: no gate on downloads) -- in the order of `files`, as the compiled fix
        #    declares them; the first file of a name gives its download, an object's first file its register. Then each
        #    resource an adopted section binds
        *[named("declareDownloads", FRB.ResRegCollect(
              srcRegs = dict(reversed([((0, f.component, f.obj), f.reg) for f in parser.parseData.variables()["files"] or [] if f.name == name])),
              resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name), {
                  file.reference(SOURCE): FRB.FileDownloadCreate.File(file.resourceKVPs, file.fixedName(), file.url())})},
              resPredicates = {(0, f.component, f.obj): lambda reg, value, d, resource = file.reference(SOURCE): value.strip() == resource
                               for f in parser.parseData.variables()["files"] or [] if f.name == name}))
          for name in dict.fromkeys(f.name for f in parser.parseData.variables()["files"] or [])
          for file in [next(f for f in parser.parseData.variables()["files"] or [] if f.name == name)]],
        *[named("declareDownloads", FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = z3,
                                                    plainSections = lambda name = name, keys = keys: [(name, keys)]))
          for name, keys in (parser.parseData.variables()["adoptedRefs"] if "adoptedRefs" in parser.parseData.variables() else None) or []],

        # what the mod writes for its face, each line with the `if` it sits under; whether its diffuse sits where GI 6.x
        # reads the face's light map (GIMIFixer.faceMoves) -- a face already in the 6.x order is not swapped
        named("faceRows", C({(0, *FACE): lambda key: True}, into = FACE_ROWS, withConditions = True)),
        named("faceMoves", FRB.GraphVarApply([FACE_ROWS], lambda rows: FRB.GIMIFixer.faceMoves(rows or [], FACE, TABLE.faceReg), "faceMoves")),

        # 1. the blend, onto the target's vertex groups -- in each file
        named("blendRemap", FRB.ResRegCollect(srcRegs = {(0, *BLEND): K.Vb1}, resEdits = {
              K.Blend: FRB.VGRemapBlendReplace((0, "", "blendRemapBlend"), CHAR, fromVersion, toVersion)},
              partPredicates = {(0, *BLEND): window.hashTypeParts({obj: key for key, obj in FRB.GIMIParser.hashObjects()}[FRB.GIMISteps.BlendObj])},
              trackKeys = {(0, *BLEND): True}, keysToTrack = {(0, *BLEND): {K.Hash}}, everyGroup = True, resourcesPerGroup = True)),

        # 2. the texture edits, on the registers they sit at before any register edit -- in each file
        *[named("texEdit", FRB.ResRegCollect(srcRegs = {(0, "", obj): reg}, resEdits = {
              obj: FRB.TexReplace((0, "", obj + "RemapTex" + name), FRB.TexEditor(filters = [edit]),
                                  "resourceRemapTexEdit", resSubType = name, modObj = obj)}, everyGroup = True, resourcesPerGroup = True))
          for obj, reg, name, edit in ((e.obj, e.reg, e.name, e.filter) for e in TABLE.texEdits)],

        # 3. each target's index, written only in the window of the source object it came from
        named("firstIndex", FRB.GraphGroupEdit(
            [{tgt: [FRB.RegNewVals({K.MatchFirstIndex: CHAR.indices.get([toModName, *tgt], toVersion, False)})]
              for src, tgt, g in CLAIMS if g == group and CHAR.indices.get([toModName, *tgt], toVersion, False) is not None} for group in GROUPS],
            trackKeys = True,
            keysToTrack = [{tgt: window.keysToTrack() for src, tgt, g in CLAIMS if g == group} for group in GROUPS],
            keyFilters = [{tgt: window.filter(src) for src, tgt, g in CLAIMS if g == group} for group in GROUPS])),

        # 4. the registers the target does not read
        named("removeRegs", FRB.GraphGroupEdit([{("", obj): [FRB.RegRemove({ref.reg: None for ref in regs})] for obj, regs in TABLE.removeRegs}],
                                               everyGroup = True)),

        # 5. GIMI's old reflection keys go (they name the source's objects), and every ORFix / NNFix call of the mod: step 9
        #    calls them again, once before each draw
        named("reflectionKeys", FRB.GraphGroupEdit([{obj: [FRB.RegRemove({key: None for key in FRB.GIMIFixer.reflectionKeys()})]
                                                     for obj in TARGETS}], everyGroup = True)),
        named("removeFixCalls", FRB.GraphGroupEdit([{obj: [FRB.RegRemove({K.Run: lambda _i, val: FRB.GIMIFixer.isFixLibraryCall(val)})]
                                                     for obj in TARGETS}], everyGroup = True)),

        # 6. each texture moved to the register the target reads it at
        named("remapRegs", FRB.GraphGroupEdit([{("", obj): [FRB.RegRemap({rule.from_: [ref.reg for ref in rule.to] for rule in rules})]
                                                for obj, rules in TABLE.remapRegs}], everyGroup = True)),

        # 7. every copied section takes its remap name
        named("rename", FRB.GraphGroupEdit([{
            **{obj: [FRB.GraphRename(lambda section: N.getRemapFixName(section, toModName))] for obj in TARGETS + [OTHER, FACE] + TEXTURES},
            IB: [FRB.GraphRename(lambda section: N.getRemapIbName(section, toModName))],
            BLEND: [FRB.GraphRename(lambda section: N.getRemapBlendName(section, toModName))],
            POSITION: [FRB.GraphRename(lambda section: N.getRemapPositionName(section, toModName))],
            TEXCOORD: [FRB.GraphRename(lambda section: N.getRemapTexcoordName(section, toModName))]}],
            everyGroup = True)),

        # 8. the draws: the shared drawindexed off the ib section, and one on each target object that has none
        named("moveDrawIndexed", FRB.GraphGroupEdit([{**{obj: [FRB.RegFillMissing(K.DrawIndexed, "auto", skipWhen = (K.Handling, K.Skip))]
                                                         for obj in TARGETS},
                                                      IB: [FRB.RegRemove({K.DrawIndexed: None})]}], everyGroup = True)),

        # 9. ORFix (head and body, which read a normal map) or NNFix (dress), once on each path before its draw
        named("fixCalls", FRB.GraphGroupEdit([{obj: [FRB.RegDelimitedAdd([(K.Run, path) for path in dict(TABLE.fixCalls).get(obj[1], [K.NNFixPath])],
                                                                          {K.DrawIndexed: []}, mode = FRB.RegDelimitedAddMode.PerPath)]
                                               for obj in TARGETS}], everyGroup = True)),

        # 10. every hash the target's -- a texture with no counterpart keeps its hash
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, K.HashNotFound)}, toModName, SOURCE, fromVersion, toVersion)]
               for obj in TARGETS + [IB, BLEND, POSITION, TEXCOORD, OTHER]},
            **{obj: [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, None)}, toModName, SOURCE, fromVersion, toVersion)]
               for obj in [FACE] + TEXTURES}}], everyGroup = True)),

        # 11. the face: GI 6.1 reads its diffuse at ps-t1 and its light map at ps-t0 -- swapped where the mod's face is in the
        #     older order
        named("faceSwap", FRB.GraphGroupEdit([{FACE: [FRB.RegRemap({FRB.GIMIFixer.faceLightMapReg(): [TABLE.faceReg],
                                                                    TABLE.faceReg: [FRB.GIMIFixer.faceLightMapReg()]})]}],
                                             everyGroup = True, onlyWhen = "faceMoves")),

        # 12. the textures the target reads that the source never had, made and bound
        *[named("texAdd", FRB.ResRegCollect(srcRegs = {(0, "", obj): reg}, resEdits = {obj: FRB.TexCreate(
              (0, "", obj + "RemapTexAdd"), name, creator)}, everyGroup = True, resourcesPerGroup = True))
          for obj, reg, name, creator in TEX_ADDS],
        ])


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from SOURCE to TARGET with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {CHAR.modTypeId}, toModTypeIds = {TARGET_ID})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
