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

import functools
import sys

import FixRaidenBoss2 as FRB


K, N = FRB.IniKeywords, FRB.IniNamingTools
SOURCE, TARGET = "Ayaka", "AyakaSpringBloom"
FRB.CppGlobalModTypes.registerAll()
AYAKA = next(modType for modType in FRB.CppGlobalModTypes.all() if modType.name == SOURCE)

# Ayaka's objects: the drawn ones by ib + match_first_index, the rest by a hash type of their own -- a texture's
# included, so a texture override is an object too
HEAD, BODY, DRESS = DRAWN = [("", "head"), ("", "body"), ("", "dress")]
IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = [("", obj) for obj in ("ib", "blend", "position", "texcoord", "other", "face")]
HASH_OBJECTS = {"ib": IB, "blend_vb": BLEND, "position_vb": POSITION, "texcoord_vb": TEXCOORD, "draw_vb": OTHER,
                "tex_face_diffuse": FACE}
TEXTURES = sorted(obj for key, obj in FRB.GIMISectionClassifier.buildDefaultClassifier(AYAKA).hashKeyOnlyToModObj.items()
                  if key.startswith("tex_") and key not in HASH_OBJECTS)
OBJS = DRAWN + [IB, BLEND, POSITION, TEXCOORD, OTHER, FACE] + TEXTURES
graph = lambda obj: (0, *obj)

# Ayaka's game files, published under GI/Ayaka/4_0: (object, register, the texture hash type it stands for, its name in
# the .ini, file, extension, its resource's keys, keys after a reference to it, referenced once per section)
BUFFER = lambda stride: [("type", "Buffer"), ("stride", str(stride))]
INDEX_BUFFER = [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")]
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
         (FACE, "ps-t0", "tex_face_diffuse", "FaceDiffuse", "FaceDiffuse", ".dds", [], [], False),
         (BLEND, K.Vb1, None, K.Blend, "Blend", ".buf", BUFFER(32), BLEND_DRAW, False),
         (POSITION, K.Vb0, None, K.Position, "Position", ".buf", BUFFER(40), [], False),
         (TEXCOORD, K.Vb1, None, K.Texcoord, "Texcoord", ".buf", BUFFER(20), [], False)]
OBJ, REG, TEX, NAME, FILE, EXT, RES_KEYS, REF_KEYS, PER_SECTION = range(9)
RESOURCE = lambda name: N.getRemapDLResourceName(SOURCE + name)       # Resource<Mod><Name>RemapDL

Z3 = FRB.Z3Context()                                                  # outlives every section a list makes
edits = lambda perObj: FRB.GraphGroupEdit([perObj])
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, groups: make() if group == 0 else [])


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    classifier = FRB.GIMISectionClassifier.buildDefaultClassifier(AYAKA, iniFile.fromVersion)
    classifier.hashKeyOnlyToModObj = {**classifier.hashKeyOnlyToModObj, **HASH_OBJECTS}
    classifier.hashNonVersionVals = {"name": SOURCE}      # a hash lookup only among the source's own rows

    # the variables the steps file, in this parser's own parse data (the parser is made at the end of this function)
    var = lambda name: parser.parseData.variables()[name]

    # what the mod writes for each object, each line with the `if` it sits under
    rows = lambda obj, key = None: [r for r in var(FRB.IniParseRows.Objs) if tuple(r.graphId[1:]) == obj
                                    and (key is None or r.key.strip().lower() == key)]
    hashOf = lambda section: next(iter(AYAKA.hashes.getKeys(section.firstVal(K.Hash).strip().lower(), iniFile.fromVersion,
                                                            [SOURCE, None])), (None, None))[1]
    bindsPosition = lambda f: any(hashOf(s) == "position_vb" and FRB.GraphCollect.rowsOf(f.sectionGraph(n), K.Vb0)
                                  for n, s in f.getIfTemplates().items() if s.firstVal(K.Hash) is not None)

    # ---- AN OBJECT DRAWN FROM A LINKED .INI MOVES TO THE FILE THAT BINDS THE BUFFERS: adopted there, given away here.
    #      An object is found by what its section carries (hash and match_first_index); a section moves only when none
    #      of the sections it reaches is named in the other file too
    identity = lambda obj: dict(classifier.identityOf(obj, SOURCE))
    sectionWith = lambda f, ident: next((n for n, s in f.getIfTemplates().items()
                                         if (s.firstVal(K.Hash) or "").strip().lower() == ident[K.Hash].lower()
                                         and (s.firstVal(K.MatchFirstIndex) or "").strip() == ident[K.MatchFirstIndex]), "")
    reached = lambda f, root: set(f.sectionGraph(root).sections.keys())
    movable = lambda f, root, other: not reached(f, root) & set(other.getIfTemplates().keys())

    def givenAway():
        """this file's objects a linked .ini that binds the buffers adopts -- asked as that file's adoptions() asks it"""
        if iniFile.file is None or bindsPosition(iniFile):
            return []
        own = FRB.IniFile(iniFile.file)
        return [obj for obj in DRAWN if any(bindsPosition(s) and not sectionWith(s, identity(obj)) and sectionWith(own, identity(obj))
                                            and movable(own, sectionWith(own, identity(obj)), s) for s in iniFile.linkedInis())]

    given = []
    def classify(*args):
        if not given:
            given.append(givenAway())
        return [obj for obj in classifier(*args) if tuple(obj) not in given[0]]

    def adoptions():
        """(object, its sections, the resources they bind) for each object this file, which binds the buffers, lacks:
        the sibling's section of it, with every section it reaches, copied out of the linked .ini -- the resources renamed
        <name>RemapRef, for the fix to declare here (IniFile.copyGraph)"""
        if not bindsPosition(iniFile):
            return []
        found, taken = [], set()
        for obj in DRAWN:
            if sectionWith(iniFile, identity(obj)):
                continue
            for s in iniFile.linkedInis():
                root = sectionWith(s, identity(obj))
                if root and s.file is not None and movable(s, root, iniFile) and not reached(s, root) & taken:
                    taken |= reached(s, root)
                    found.append((obj, *s.copyGraph(root)))
                    break
        return found

    adopt = onGroup0(lambda: [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, sections = sections:
                                              [section for _, section in sections] if group == 0 else [])
                              for obj, sections, _ in var("adoptions")])

    # ---- which of Ayaka's game files the mod needs, one rule at a time
    def drawsMesh(files):
        """a file binding none of her mesh (icons, a watcher of her position, a recolour by texture hash) downloads nothing"""
        binds = (K.Vb0, K.Vb1, "vb2", K.Ib, K.DrawIndexed, "draw", "ps-t0", "ps-t1", "ps-t2", "ps-t3")
        return files if any(rows(obj, key) for obj in DRAWN + [IB, BLEND, POSITION, TEXCOORD] for key in binds) else []

    def notRecoloured(files):
        """a texture the mod recolours by hash is left to the game, where the remapped override replaces it"""
        recoloured = {key for key, obj in {**{obj[1]: obj for obj in TEXTURES}, "tex_face_diffuse": FACE}.items() if rows(obj, K.This)}
        return [f for f in files if f[TEX] not in recoloured]

    def notUndrawn(files):
        """an object the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards"""
        skips = [r for r in rows(IB, K.Handling) if r.value.strip().lower() == K.Skip]
        return [f for f in files if not (f[OBJ] in DRAWN and not rows(f[OBJ]) and rows(POSITION) and skips)]

    # the condition any of 'rows' holds under: True when one has no `if`, False when there are none
    anyOf = lambda rs: True if any(r.condition is None for r in rs) else \
        (False if not rs else functools.reduce(lambda a, b: a | b, [r.condition for r in rs]))
    both = lambda a, b: False if a is False or b is False else b if a is True else a if b is True else a & b
    either = lambda a, b: True if a is True or b is True else b if a is False else a if b is False else a | b
    negate = lambda a: (not a) if isinstance(a, bool) else ~a
    holds = lambda a: a if isinstance(a, bool) else a.isSatisfiable()

    def notUnneeded(files):
        """an object's game ib only where some state of the mod draws without the mod's own, and none of its files where
        no state draws it -- drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip)) (a merged master's variant
        that switches the mod off)"""
        if not rows(POSITION):
            return files
        skip = lambda obj: [r for r in rows(obj, K.Handling) if r.value.strip().lower() == K.Skip]
        vb0, sharedSkip = anyOf(rows(POSITION, K.Vb0)), anyOf(skip(IB))
        sharedDraws = either(anyOf(rows(IB, K.DrawIndexed)), anyOf(rows(IB, "draw")))
        drop = set()
        for obj in DRAWN:
            if not rows(obj) or not any(f[OBJ] == obj for f in files):
                continue
            ib = anyOf(rows(obj, K.Ib))
            draws = either(sharedDraws, either(anyOf(rows(obj, K.DrawIndexed)), anyOf(rows(obj, "draw"))))
            gameDraws = both(vb0, negate(either(sharedSkip, anyOf(skip(obj)))))
            if not holds(either(ib, either(draws, gameDraws))):
                drop |= {(obj, f[REG]) for f in files if f[OBJ] == obj}
            elif not holds(both(negate(ib), either(draws, gameDraws))):
                drop.add((obj, K.Ib))
        return [f for f in files if (f[OBJ], f[REG]) not in drop]

    def notSiblingSupplied(files):
        """a file whose buffers a linked .ini binds: only its own objects"""
        if rows(POSITION) or not any(bindsPosition(s) for s in iniFile.linkedInis()):
            return files
        return [f for f in files if f[OBJ] not in (BLEND, POSITION, TEXCOORD) and rows(f[OBJ])]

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
        edit = FRB.RegFillMissing(f[REG], [(f[REG], RESOURCE(f[NAME]))] + ([] if f[PER_SECTION] else list(f[REF_KEYS])), mode, True)
        edit.coverOnlyUncovered = f[PER_SECTION]
        edit.everyMissingPart = not f[PER_SECTION]
        return edit

    fills = onGroup0(lambda: [edits({obj: [fill(f) for f in var("files") if f[OBJ] == obj] for obj in OBJS if rows(obj)})])

    downloads = iniFile.downloadMode != FRB.DownloadMode.Disabled
    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classify], disjointModObjs = False, modTypeId = modTypeId,
        commandEdits = [
            FRB.GraphVarApply([], adoptions, "adoptions"),
            FRB.GraphVarApply(["adoptions"], lambda found: sorted(r for _, _, resources in found or [] for r in resources),
                              "adoptedRefs"),
            adopt,
            FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = FRB.IniParseRows.Objs, withConditions = True),
            FRB.GraphVarApply([], lambda: list(FILES), "files"),
            FRB.GraphVarApply(["files"], drawsMesh, "files"),
            FRB.GraphVarApply(["files"], notRecoloured, "files"),
            FRB.GraphVarApply(["files"], notUndrawn, "files"),
            FRB.GraphVarApply(["files"], notSiblingSupplied, "files"),
            FRB.GraphVarApply(["files"], notUnneeded, "files"),
            *(invent + [fills] if downloads else [])])
    return parser


# ========================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    fromVersion, toVersion = parser._iniFile.fromVersion, parser._iniFile.toVersion

    # 0. each game file the parser referenced, declared and fetched
    declare = [FRB.ResRegCollect(
                   srcRegs = {graph(f[OBJ]): f[REG]},
                   resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, f[NAME]), {
                       RESOURCE(f[NAME]): FRB.FileDownloadCreate.File(
                           f[RES_KEYS], FRB.DownloadTools.fixedFileName("Ayaka", f[FILE], f[EXT]),
                           FRB.DownloadTools.url("GI", "Ayaka", "4_0", "Ayaka", f[FILE], f[EXT]))})},
                   resPredicates = {graph(f[OBJ]): lambda reg, value, d, name = f[NAME]: value.strip() == RESOURCE(name)})
               for f in FILES]

    # ... then each resource an adopted section binds, declared here
    declare.append(onGroup0(lambda: [FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                                     sectionsOf = lambda group, name = name, keys = keys: [
                                                         FRB.SectionText(Z3, name).keys(keys).build()])
                                     for name, keys in parser.parseData.variables()["adoptedRefs"]]))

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

    # 3. every hash and index, AyakaSpringbloom's -- a texture AyakaSpringbloom has no counterpart of keeps its hash
    remap = lambda notFound: FRB.RegAssetRemap({K.Hash: (AYAKA.hashes, notFound), K.MatchFirstIndex: (AYAKA.indices, notFound)},
                                               toModName, SOURCE, fromVersion, toVersion)
    remapAssets = edits({**{obj: [remap(K.HashNotFound)] for obj in DRAWN + [IB, BLEND, POSITION, TEXCOORD, OTHER]},
                         **{obj: [remap(None)] for obj in [FACE] + TEXTURES}})

    # 4. the registers the skin does not read
    removeRegs = edits({HEAD: [FRB.RegRemove({"ps-t2": None})], BODY: [FRB.RegRemove({"ps-t3": None})]})

    # 5. every ORFix / NNFix call of the mod goes: step 9 calls them again, once before each draw
    removeFixCalls = edits({obj: [FRB.RegRemove({K.Run: lambda _i, val: val.strip() in (K.ORFixPath, K.NNFixPath)})]
                            for obj in DRAWN})

    # 6. each texture up a slot to meet the skin: the diffuse also at ps-t1, the light map at ps-t2, the metal map at ps-t3
    remapRegs = edits({HEAD: [FRB.RegRemap({"ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})],
                       BODY: [FRB.RegRemap({"ps-t2": ["ps-t3"], "ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})]})

    # 7. every copied section takes its remap name
    rename = lambda name: [FRB.GraphRename(lambda section: name(section, toModName))]
    renames = edits({**{obj: rename(N.getRemapFixName) for obj in DRAWN + [OTHER, FACE] + TEXTURES}, IB: rename(N.getRemapIbName),
                     BLEND: rename(N.getRemapBlendName), POSITION: rename(N.getRemapPositionName),
                     TEXCOORD: rename(N.getRemapTexcoordName)})

    # 8. the draws: the shared drawindexed off the ib section, and one on each drawn object that has none
    fillDraw = FRB.RegFillMissing(K.DrawIndexed, "auto")
    fillDraw.skipWhen = (K.Handling, K.Skip)
    draws = edits({**{obj: [fillDraw] for obj in DRAWN}, IB: [FRB.RegRemove({K.DrawIndexed: None})]})

    # 9. ORFix (head and body, which read a normal map) or NNFix (dress), once on each path before its draw
    fixCall = lambda path: FRB.RegDelimitedAdd([(K.Run, path)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                               mode = FRB.RegDelimitedAddMode.PerPath)
    fixCalls = edits({HEAD: [fixCall(K.ORFixPath)], BODY: [fixCall(K.ORFixPath)], DRESS: [fixCall(K.NNFixPath)]})

    # 10. the face: GI 6.1 reads its diffuse at ps-t1 and its light map at ps-t0
    faceSwap = edits({FACE: [FRB.RegRemap({"ps-t0": ["ps-t1"], "ps-t1": ["ps-t0"]})]})

    # 11. the flat normal map the skin reads on ps-t0, which Ayaka never had
    normalMap = lambda obj: FRB.ResRegCollect(srcRegs = {graph(obj): "ps-t0"}, resEdits = {obj[1]: FRB.TexCreate(
        (0, "", obj[1] + "RemapTexAdd"), "NormalMap", FRB.CppTexCreator(1024, 1024, FRB.Colours.NormalMapPurple1))})

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = declare + [blendRemap, *texEdits, remapAssets, removeRegs, removeFixCalls,
                                                               remapRegs, renames, draws, fixCalls, faceSwap,
                                                               normalMap(HEAD), normalMap(BODY)],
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
