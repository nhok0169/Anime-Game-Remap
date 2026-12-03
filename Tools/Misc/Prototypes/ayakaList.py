#
# ===== ayakaList =====
#
# Ayaka -> AyakaSpringbloom at GI 6.1, from the API alone. What the remap needs:
#
#   * replace the hashes and indices -- a texture override's (`hash = <her texture>` / `this = ...`) included
#   * remap the blend
#   * edit three textures for the skin's shaders, and give the head and body the flat normal map the skin reads
#   * move each texture to the register the skin reads it from, and drop the ones it does not read
#   * fix the face's texture swap from GI 6.1, and call ORFix (head, body) or NNFix (dress)
#   * fix the draws: keeping the original drawindexed scheme breaks mods
#
# and, so a mod that leaves out one of Ayaka's files still has it, her game files downloaded where it does.
#
#   py -3 ayakaList.py <mod folder>          fixes the folder with this parser and fixer
#   (Tools/Misc/Diagnostics/listAB.py compares it with the compiled fix)
#

import collections
import sys

import FixRaidenBoss2 as FRB


K, N = FRB.IniKeywords, FRB.IniNamingTools
SOURCE, TARGET = "Ayaka", "AyakaSpringBloom"
FRB.CppGlobalModTypes.registerAll()
AYAKA = next(modType for modType in FRB.CppGlobalModTypes.all() if modType.name == SOURCE)

# Ayaka's objects: the drawn ones by ib + match_first_index, the rest by a hash type of their own -- a texture's
# included, so a texture override is an object too
HEAD, BODY, DRESS = DRAWN = [("", "head"), ("", "body"), ("", "dress")]
IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = [("", obj) for obj in FRB.GIMISteps.SharedObjs]
MESH = DRAWN + [IB, BLEND, POSITION, TEXCOORD]  # every object of her mesh a file may bind
HASH_OBJECTS = {"ib": IB, "blend_vb": BLEND, "position_vb": POSITION, "texcoord_vb": TEXCOORD, "draw_vb": OTHER,
                "tex_face_diffuse": FACE}
TEXTURES = sorted(obj for key, obj in FRB.GIMISectionClassifier.buildDefaultClassifier(AYAKA).hashKeyOnlyToModObj.items()
                  if key.startswith("tex_") and key not in HASH_OBJECTS)
OBJS = DRAWN + [IB, BLEND, POSITION, TEXCOORD, OTHER, FACE] + TEXTURES
graph = lambda obj: (0, *obj)

# Ayaka's game files, published under GI/Ayaka/4_0: (object, register, the texture hash type it stands for, its name in
# the .ini, file, extension, its resource's keys, keys after a reference to it, referenced once per section)
FOLDER, VERSION, PREFIX = "Ayaka", "4_0", "Ayaka"
BUFFER, INDEX_BUFFER = FRB.DownloadTools.bufResourceKVPs, FRB.DownloadTools.ibResourceKVPs()
BLEND_DRAW = FRB.DownloadData.blendRefKVPs(AYAKA.getVertexCount(FRB.Version.parse("4.0")))
FILES = [(HEAD, "ps-t0", "tex_head_diffuse", "HeadDiffuse", "HeadDiffuse", ".dds", [], [], True),
         (HEAD, "ps-t1", "tex_head_lightmap", "HeadLightMap", "HeadLightMap", ".dds", [], [], True),
         (HEAD, K.Ib, None, "HeadIb", "Head", ".ib", INDEX_BUFFER, [], True),
         (BODY, "ps-t0", "tex_body_diffuse", "BodyDiffuse", "BodyDiffuse", ".dds", [], [], True),
         (BODY, "ps-t1", "tex_body_lightmap", "BodyLightMap", "BodyLightMap", ".dds", [], [], True),
         (BODY, K.Ib, None, "BodyIb", "Body", ".ib", INDEX_BUFFER, [], True),
         (DRESS, "ps-t0", "tex_dress_diffuse", "DressDiffuse", "DressDiffuse", ".dds", [], [], True),
         (DRESS, "ps-t1", "tex_dress_lightmap", "DressLightMap", "DressLightMap", ".dds", [], [], True),
         (DRESS, K.Ib, None, "DressIb", "Dress", ".ib", INDEX_BUFFER, [], True),
         (FACE, FRB.GIMIFixer.faceLightMapReg(), "tex_face_diffuse", "FaceDiffuse", "FaceDiffuse", ".dds", [], [], False),
         (BLEND, K.Vb1, None, K.Blend, "Blend", ".buf", BUFFER(32), BLEND_DRAW, False),
         (POSITION, K.Vb0, None, K.Position, "Position", ".buf", BUFFER(40), [], False),
         (TEXCOORD, K.Vb1, None, K.Texcoord, "Texcoord", ".buf", BUFFER(20), [], False)]
OBJ, REG, TEX, NAME, FILE, EXT, RES_KEYS, REF_KEYS, PER_SECTION = range(9)
RESOURCE = lambda name: N.getRemapDLResourceName(SOURCE + name)       # Resource<Mod><Name>RemapDL

edits = lambda perObj: FRB.GraphGroupEdit([perObj])
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, groups: make() if group == 0 else [])
# a step's name, the compiled list's (a list of steps, each); a decision is named after the variable it files
named = FRB.BaseIniGraphGroupEdit.named


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    Z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built (the compiled list's)
    classifier = FRB.GIMISectionClassifier.buildDefaultClassifier(AYAKA, iniFile.fromVersion)
    classifier.hashKeyOnlyToModObj = {**classifier.hashKeyOnlyToModObj, **HASH_OBJECTS}
    classifier.hashNonVersionVals = {"name": SOURCE}      # a hash lookup only among the source's own rows

    # the variables the steps file, in this parser's own parse data (the parser is made at the end of this function)
    var = lambda name: parser.parseData.variables()[name]

    # what the mod writes for each object, each line with the `if` it sits under
    rows = lambda obj, key = None, value = None: FRB.GraphCollect.rowsOf(var(FRB.IniParseRows.Objs), obj, key, value)

    # ---- AN OBJECT DRAWN FROM A LINKED .INI MOVES TO THE FILE THAT BINDS THE BUFFERS: adopted there, given away here.
    #      An object is found by what its section carries (hash and match_first_index); a section moves only when none
    #      of the sections it reaches is named in the other file too
    identity = lambda obj: dict(classifier.identityOf(obj, SOURCE))
    # found by hash AND index, so an object with no index row is found by nothing
    identities = lambda: [list(identity(obj).items()) if K.MatchFirstIndex in identity(obj) else [] for obj in DRAWN]

    # this file's objects a linked .ini that binds the buffers adopts (IniFile.givenAway), dropped by the step after it
    givenAway = lambda: [DRAWN[i] for i in iniFile.givenAway(identities(), classifier.bindsPosition)]
    giveAway = onGroup0(lambda: [FRB.GraphGroupRemap({graph(obj): [] for obj in var("givenAway")})] if var("givenAway") else [])

    def adoptions():
        """(object, its sections, the resources they bind) for each object this file, which binds the buffers, lacks:
        the linked .ini's section of it with every section it reaches, copied (IniFile.adoptions) -- the resources renamed
        <name>RemapRef, for the fix to declare here"""
        return [(DRAWN[i], sections, resources) for i, (sections, resources), _source in iniFile.adoptions(identities(), classifier.bindsPosition)]

    adopt = onGroup0(lambda: [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, sections = sections:
                                              [section for _, section in sections] if group == 0 else [])
                              for obj, sections, _ in var("adoptions")])

    # ---- which of Ayaka's game files the mod needs, one rule at a time
    def drawsMesh(files):
        """a file binding none of her mesh (icons, a watcher of her position, a recolour by texture hash) downloads nothing"""
        return files if FRB.GIMIClassicParser.bindsMesh(var(FRB.IniParseRows.Objs), MESH) else []

    def notRecoloured(files):
        """a texture the mod recolours by hash is left to the game, where the remapped override replaces it"""
        recoloured = {key for key, obj in {**{obj[1]: obj for obj in TEXTURES}, "tex_face_diffuse": FACE}.items() if rows(obj, K.This)}
        return [f for f in files if f[TEX] not in recoloured]

    def notUndrawn(files):
        """an object the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards"""
        skips = rows(IB, K.Handling, K.Skip)
        return [f for f in files if not (f[OBJ] in DRAWN and not rows(f[OBJ]) and rows(POSITION) and skips)]

    def anyOf(rs):
        """the condition any of 'rs' holds under, in the file's own context (where every row's condition is built):
        true when one has no `if`, false when there are none"""
        result = FRB.Z3Predicate.falseValue(Z3)
        for r in rs:
            if r.condition is None:
                return FRB.Z3Predicate.trueValue(Z3)
            result = result | r.condition
        return result

    def notUnneeded(files):
        """an object's game ib only where some state of the mod draws without the mod's own, and none of its files where
        no state draws it -- drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip)) (a merged master's variant
        that switches the mod off)"""
        if not rows(POSITION):
            return files
        skip = lambda obj: rows(obj, K.Handling, K.Skip)
        drawsOf = lambda obj: [row for command in K.DrawCommands for row in rows(obj, command)]
        vb0, sharedSkip = anyOf(rows(POSITION, K.Vb0)), anyOf(skip(IB))
        sharedDraws = anyOf(drawsOf(IB))
        drop = set()
        for obj in DRAWN:
            if not rows(obj) or not any(f[OBJ] == obj for f in files):
                continue
            ib = anyOf(rows(obj, K.Ib))
            draws = sharedDraws | anyOf(drawsOf(obj))
            gameDraws = vb0 & ~(sharedSkip | anyOf(skip(obj)))
            if not (ib | draws | gameDraws).isSatisfiable():
                drop |= {(obj, f[REG]) for f in files if f[OBJ] == obj}
            elif not (~ib & (draws | gameDraws)).isSatisfiable():
                drop.add((obj, K.Ib))
        return [f for f in files if (f[OBJ], f[REG]) not in drop]

    def notSiblingSupplied(files):
        """a file whose buffers a linked .ini binds: only its own objects"""
        if rows(POSITION) or not classifier.linkedBindsPosition(iniFile):
            return files
        return [f for f in files if f[OBJ] not in (BLEND, POSITION, TEXCOORD) and rows(f[OBJ])]

    def filledFirst(files):
        """the files of the objects the mod has sections of first, then the ones it has none of -- the order the fix
        declares them in"""
        return sorted(files, key = lambda f: not rows(f[OBJ]))

    # ---- each needed file referenced: an object with no section gets one, carrying its hash (and match_first_index)
    def invented(obj):
        lines = []
        if not identity(obj):
            return lines
        for i, f in enumerate([f for f in var("files") if f[OBJ] == obj]):
            ref = [(f[REG], RESOURCE(f[NAME]))]
            lines = list(classifier.identityOf(obj, SOURCE)) + ref if i == 0 else \
                    (ref + lines if f[PER_SECTION] else lines + ref + list(f[REF_KEYS]))
        return lines

    invent = [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, obj = obj: [
                 FRB.SectionText(Z3, N.getTextureOverrideRemapFix(*obj, SOURCE)).keys(invented(obj)).build()]
                 if group == 0 and not rows(obj) and invented(obj) else []) for obj in OBJS]

    def fill(f):
        """referenced where the mod leaves it out: at the top of each section (a texture, an ib), or on every part (a buffer)"""
        mode = FRB.RegFillMissingMode.TopdownCover if f[PER_SECTION] else FRB.RegFillMissingMode.FillMissing
        edit = FRB.RegFillMissing(f[REG], [(f[REG], RESOURCE(f[NAME]))] + ([] if f[PER_SECTION] else list(f[REF_KEYS])), mode, True,
                                  coverOnlyUncovered = f[PER_SECTION], everyMissingPart = not f[PER_SECTION])
        return edit

    fills = onGroup0(lambda: [edits({obj: [fill(f) for f in var("files") if f[OBJ] == obj] for obj in OBJS if rows(obj)})])

    downloads = iniFile.downloadMode != FRB.DownloadMode.Disabled
    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
        commandEdits = [
            FRB.GraphVarApply([], givenAway, "givenAway"),
            named("giveAway", giveAway),
            FRB.GraphVarApply([], adoptions, "adoptions"),
            FRB.GraphVarApply(["adoptions"], lambda found: sorted(r for _, _, resources in found or [] for r in resources),
                              "adoptedRefs"),
            named("adopt", adopt),
            named("collect", FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, into = FRB.IniParseRows.Objs, withConditions = True)),
            named("everyFile", FRB.GraphVarApply([], lambda: list(FILES), "files")),
            named("drawsMesh", FRB.GraphVarApply(["files"], drawsMesh, "files")),
            named("notRecoloured", FRB.GraphVarApply(["files"], notRecoloured, "files")),
            named("notUndrawn", FRB.GraphVarApply(["files"], notUndrawn, "files")),
            named("notSiblingSupplied", FRB.GraphVarApply(["files"], notSiblingSupplied, "files")),
            named("notUnneeded", FRB.GraphVarApply(["files"], notUnneeded, "files")),
            named("filledFirst", FRB.GraphVarApply(["files"], filledFirst, "files")),
            *(named("invent", invent) + [named("fill", fills)] if downloads else [])])
    return parser


# ========================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    Z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built (the compiled list's)
    fromVersion, toVersion = iniFile.fromVersion, iniFile.toVersion

    # 0. each game file the parser referenced (its `files`): the filled objects' first, then the ones it invented sections
    #    for -- declared and fetched once over every object naming it -- then each resource an adopted section binds (its
    #    `adoptedRefs`)
    data = parser.parseData
    gameFiles = lambda: data.variables()["files"] or []

    def declareDownloads():
        rowsByName = collections.defaultdict(list)
        for f in gameFiles():
            rowsByName[f[NAME]].append(f)
        return [FRB.ResRegCollect(
                    srcRegs = {graph(f[OBJ]): f[REG] for f in fs},
                    resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name), {
                        RESOURCE(name): FRB.FileDownloadCreate.File(
                            fs[0][RES_KEYS], FRB.DownloadTools.fixedFileName(PREFIX, fs[0][FILE], fs[0][EXT]),
                            FRB.DownloadTools.url("GI", FOLDER, VERSION, PREFIX, fs[0][FILE], fs[0][EXT]))})},
                    resPredicates = {graph(f[OBJ]): lambda reg, value, d, name = name: value.strip() == RESOURCE(name) for f in fs})
                for name, fs in rowsByName.items()] + \
               [FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                sectionsOf = lambda group, name = name, keys = keys: [FRB.SectionText(Z3, name).keys(keys).build()])
                for name, keys in data.variables()["adoptedRefs"] or []]
    declare = [onGroup0(declareDownloads)]

    # 1. the blend, onto AyakaSpringbloom's vertex groups
    blendRemap = FRB.ResRegCollect(srcRegs = {graph(BLEND): K.Vb1},
                                   resEdits = {K.Blend: FRB.VGRemapBlendReplace((0, "", "blendRemapBlend"), AYAKA, fromVersion, toVersion)})

    # 2. three texture edits, on the registers they sit at BEFORE step 6 moves them: the head's diffuse nearly
    #    transparent (alpha 1), the body's light map brighter (alpha - 78), the dress's diffuse opaque (alpha 177)
    def alpha(value):
        def edit(texFile):
            FRB.TexEditor.setTransparency(texFile, value)
            texFile.info["gamma"] = 1 / 2.2
        return edit

    texEdit = lambda obj, reg, name, filter: FRB.ResRegCollect(srcRegs = {graph(obj): reg}, resEdits = {obj[1]: FRB.TexReplace(
        (0, "", obj[1] + "RemapTex" + name), FRB.TexEditor(filters = [filter]), "resourceRemapTexEdit", resSubType = name, modObj = obj[1])})
    texEdits = [texEdit(HEAD, "ps-t0", "TransparentDiffuse", alpha(1)),
                texEdit(BODY, "ps-t1", "BrightLightMap", FRB.CppTransparencyAdjustFilter(-78).transform),
                texEdit(DRESS, "ps-t0", "OpaqueDiffuse", alpha(177))]
    # ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
    texEdits += [texEdit(("", "tex_head_diffuse"), K.This, "TransparentDiffuse", alpha(1)),
                 texEdit(("", "tex_body_lightmap"), K.This, "BrightLightMap", FRB.CppTransparencyAdjustFilter(-78).transform),
                 texEdit(("", "tex_dress_diffuse"), K.This, "OpaqueDiffuse", alpha(177))]

    # 3. every hash and each drawn object's index, AyakaSpringbloom's -- a texture AyakaSpringbloom has no counterpart of keeps its hash
    #    -- the indices (firstIndex) before the other edits and the hashes (remapHashes) after them, as the compiled list
    remap = lambda key, table, notFound: FRB.RegAssetRemap({key: (table, notFound)}, toModName, SOURCE, fromVersion, toVersion)
    assets = lambda key, table: edits({**{obj: [remap(key, table, K.HashNotFound)] for obj in DRAWN + [IB, BLEND, POSITION, TEXCOORD, OTHER]},
                                       **{obj: [remap(key, table, None)] for obj in [FACE] + TEXTURES}})
    # each target's index, written only in the window of the source object it came from (every drawn object is its own
    # target here); the shared objects, the face and the texture overrides keep theirs
    window = FRB.GIMIObjPartFilter(AYAKA.hashes, AYAKA.indices, {"ib"}, fromVersion)
    index = lambda obj: AYAKA.indices.get([toModName, *obj], toVersion, False)
    firstIndex = FRB.GraphGroupEdit(
        [{obj: [FRB.RegNewVals({K.MatchFirstIndex: index(obj)})] for obj in DRAWN if index(obj) is not None}],
        trackKeys = True, keysToTrack = [{obj: window.keysToTrack() for obj in DRAWN}],
        keyFilters = [{obj: window.filter(obj) for obj in DRAWN}])
    remapHashes = assets(K.Hash, AYAKA.hashes)

    # 4. the registers the skin does not read
    removeRegs = edits({HEAD: [FRB.RegRemove({"ps-t2": None})], BODY: [FRB.RegRemove({"ps-t3": None})]})

    # 5. every ORFix / NNFix call of the mod goes: step 9 calls them again, once before each draw
    removeFixCalls = edits({obj: [FRB.RegRemove({K.Run: lambda _i, val: FRB.GIMIFixer.isFixLibraryCall(val)})]
                            for obj in DRAWN})
    #    ...and GIMI's old reflection keys, which name the source's objects
    reflectionKeys = edits({obj: [FRB.RegRemove({key: None for key in FRB.GIMIFixer.reflectionKeys()})] for obj in DRAWN})

    # 6. each texture up a slot to meet the skin: the diffuse also at ps-t1, the light map at ps-t2, the metal map at ps-t3
    remapRegs = edits({HEAD: [FRB.RegRemap({"ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})],
                       BODY: [FRB.RegRemap({"ps-t2": ["ps-t3"], "ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})]})

    # 7. every copied section takes its remap name
    rename = lambda name: [FRB.GraphRename(lambda section: name(section, toModName))]
    renames = edits({**{obj: rename(N.getRemapFixName) for obj in DRAWN + [OTHER, FACE] + TEXTURES}, IB: rename(N.getRemapIbName),
                     BLEND: rename(N.getRemapBlendName), POSITION: rename(N.getRemapPositionName),
                     TEXCOORD: rename(N.getRemapTexcoordName)})

    # 8. the draws: the shared drawindexed off the ib section, and one on each drawn object that has none
    fillDraw = FRB.RegFillMissing(K.DrawIndexed, "auto", skipWhen = (K.Handling, K.Skip))
    draws = edits({**{obj: [fillDraw] for obj in DRAWN}, IB: [FRB.RegRemove({K.DrawIndexed: None})]})

    # 9. ORFix (head and body, which read a normal map) or NNFix (dress), once on each path before its draw
    fixCall = lambda path: FRB.RegDelimitedAdd([(K.Run, path)], {K.DrawIndexed: []},
                                               mode = FRB.RegDelimitedAddMode.PerPath)
    fixCalls = edits({HEAD: [fixCall(K.ORFixPath)], BODY: [fixCall(K.ORFixPath)], DRESS: [fixCall(K.NNFixPath)]})

    # 10. the face: GI 6.1 reads its diffuse at ps-t1 and its light map at ps-t0
    #    -- where the mod's face is in the older order, its diffuse at ps-t0 (GIMIFixer.faceMoves, off what the mod writes
    #    for its face, read before any edit): a face already in the 6.x order stays
    faceRows = FRB.GraphCollect({graph(FACE): lambda key: True}, into = "faceRows", withConditions = True)
    # where the target reads the face diffuse (GI 6.x), and its light map -- an older face's diffuse
    FACE_REG, FACE_LIGHT_MAP = FRB.GIMIFixer.faceDiffuseReg(), FRB.GIMIFixer.faceLightMapReg()
    faceMoves = FRB.GraphVarApply(["faceRows"], lambda rows: FRB.GIMIFixer.faceMoves(rows or [], FACE, FACE_REG), "faceMoves")
    faceSwap = FRB.GraphGroupEdit([{FACE: [FRB.RegRemap({FACE_LIGHT_MAP: [FACE_REG], FACE_REG: [FACE_LIGHT_MAP]})]}], onlyWhen = "faceMoves")

    # 11. the flat normal map the skin reads on ps-t0, which Ayaka never had
    normalMap = lambda obj: FRB.ResRegCollect(srcRegs = {graph(obj): "ps-t0"}, resEdits = {obj[1]: FRB.TexCreate(
        (0, "", obj[1] + "RemapTexAdd"), "NormalMap", FRB.CppTexCreator(1024, 1024, FRB.Colours.NormalMapPurple1))})

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = [*named("declareDownloads", declare), faceRows, faceMoves,
                                                     named("blendRemap", blendRemap), *named("texEdit", texEdits), named("firstIndex", firstIndex),
                                                     named("removeRegs", removeRegs), named("reflectionKeys", reflectionKeys),
                                                     named("removeFixCalls", removeFixCalls), named("remapRegs", remapRegs),
                                                     named("rename", renames), named("moveDrawIndexed", draws), named("fixCalls", fixCalls),
                                                     named("remapHashes", remapHashes), named("faceSwap", faceSwap),
                                                     *named("texAdd", [normalMap(HEAD), normalMap(BODY)])],
                          modsToFix = [toModName])
    fixer.hiddenModObjs = {FACE}      # the mod's own face sections are commented out: the fix's copy replaces them
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from Ayaka to AyakaSpringbloom with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {AYAKA.modTypeId}, toModTypeIds = {FRB.ModTypeId.AyakaSpringbloom})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
