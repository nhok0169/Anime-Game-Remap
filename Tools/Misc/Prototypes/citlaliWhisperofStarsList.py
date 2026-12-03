#
# ===== citlaliWhisperofStarsList =====
#
# CitlaliWhisperofStars -> Citlali from the API alone: a skin of three components (Body, Bangs, Eyes) onto a character
# of one mesh. The parser and the fixer are lists of the library's generic edits (GIMIParser / GIMIFixer only run
# them). The fixer is keqingList.py's merge -- objects moved by ONE GraphGroupRemap, a second slot on an object going
# to a copy .ini -- plus one ResGroupCollect that merges the components' buffers.
#
#   py -3 citlaliWhisperofStarsList.py <mod folder>          fixes the folder with this parser and fixer
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/citlaliWhisperofStarsList.py <mod folder> ... --processes
#                                            compares it with the compiled fix (GIMIClassicFixer's componentList)
#
# Each skin list carries only the steps its pair's MODELS need. Citlali READS A NORMAL MAP (normal map / diffuse / light map
# at ps-t0 / ps-t1 / ps-t2, ORFix), and the skin's mods bind light map / normal map / diffuse at ps-t0 / ps-t1 / ps-t2 (the
# GAME's order), so a slot's bindings go where their NAMES say. Her head gets no slot (a TexFx guard); and this list alone
# has her light map bands, the ground-plane OFFSETS and the dress drawn outside her outline pass (NOT_OUTLINED).
#

import collections
import functools
import sys

import FixRaidenBoss2 as FRB


K, N = FRB.IniKeywords, FRB.IniNamingTools
# the objects every GI character shares: her buffers, her VertexLimitRaise section
IB_OBJ, BLEND_OBJ, POSITION_OBJ, TEXCOORD_OBJ, OTHER_OBJ = [FRB.GIMISteps.IbObj, FRB.GIMISteps.BlendObj,
    FRB.GIMISteps.PositionObj, FRB.GIMISteps.TexcoordObj, FRB.GIMISteps.OtherObj]
Component = collections.namedtuple("Component", "name modTypeName texcoordStride vertexCount slots")
# a slot: one draw of its component's ib, told apart by its match_first_index; normalMap: its shader reads one (the
# normal-map layout, normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2); donor: the slot whose textures it draws
# with (every one of them, its normal map too)
Slot = collections.namedtuple("Slot", "name index normalMap donor", defaults = (None,))
# a component moved to the target's height: by `offset` (x, y, z), faded out with height (`fade`: whole at or below its first
# height, nothing at or above its second; (0, 0), no fade -- VGComponentSplit.offsetPositionLine), and with onlyWithGameFace
# only where the mod draws the game's face (a mod hiding it brings its own face, and its eyes sit where that face has them)
Offset = collections.namedtuple("Offset", "offset fade onlyWithGameFace", defaults = ((0.0, 0.0), False))

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "CitlaliWhisperofStars", "Citlali"

# her 6.7 frame analysis: a Body of four slots (A, B and C read a normal map, D does not), and Bangs and Eyes the game
# draws with Body A's set
COMPONENTS = [
    Component("Body", "CitlaliWhisperofStarsBody", 20, 37631, [Slot("A", "0", True), Slot("B", "60888", True),
                                                               Slot("C", "111096", True), Slot("D", "122916", False)]),
    Component("Bangs", "CitlaliWhisperofStarsBangs", 12, 3210, [Slot("A", "0", True, ("Body", "A"))]),
    Component("Eyes", "CitlaliWhisperofStarsEyes", 12, 255, [Slot("A", "0", True, ("Body", "A"))])]
POSITION_STRIDE, BLEND_STRIDE = 40, 32

# the target object each slot is drawn through: all six her BODY, placed by SHADER FAMILY (the skin draws its Bangs on the
# body's pass; sent to her head they drew with the head's registers). Her head receives nothing
SLOT_TARGETS = {("Body", "A"): "body", ("Body", "B"): "body", ("Body", "C"): "body", ("Body", "D"): "body",
                ("Bangs", "A"): "body", ("Eyes", "A"): "body"}
TARGET_OBJS = ["head", "body"]
FACE_REG = FRB.GIMIFixer.faceDiffuseReg()   # where Citlali reads the face diffuse (GI 6.x)

# her light map bands onto Citlali's, each from the ORIGINAL alpha: both her skin bands (126-127, 177-178) onto Citlali's
# skin (255) where the diffuse is skin
B = FRB.CppMaterialBandRemapFilter
BANDS = [B.Band(177, 178, 255, B.skinColoured), B.Band(126, 127, 255, B.skinColoured)]

# her sole sits 4.5 cm above Citlali's: every component lowered, faded out by her face (the GAME draws Citlali's face here)
# -- and the eyes RAISED 4.2 mm into that face, with no fade, only where the mod draws the game's face
GROUND = Offset((0.0, -0.0450, 0.0), (-0.0178, 1.400))
OFFSETS = {"Body": GROUND, "Bangs": GROUND, "Eyes": Offset((0.0, 0.00419, 0.0), onlyWithGameFace = True)}
# her dress (Body B and C) is outlined by shaders of her own; Citlali's outline shader covered the skirt's lining in black,
# so those slots draw only outside the outline pass (`vs` is ORFix's outline filter_index there)
NOT_OUTLINED = [("Body", "B"), ("Body", "C")]


# ============================================================================================ what the data implies

FRB.CppGlobalModTypes.registerAll()
MOD_TYPES = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
SKIN, TARGET_TYPE = MOD_TYPES[SOURCE], MOD_TYPES[TARGET]
GAME = FRB.GameTypeIdTools.getName(FRB.GameTypeId(SKIN.gameTypeId))
FIRST = COMPONENTS[0]

KINDS = [IB_OBJ, BLEND_OBJ, POSITION_OBJ, TEXCOORD_OBJ, OTHER_OBJ]
DRAW_KINDS = [IB_OBJ, OTHER_OBJ]          # her game's draw: its ib (skipped) and its vertex limit, one section each on the target
FACE = ("", FRB.GIMISteps.FaceObj)
FACE_LIGHT_MAP = FRB.GIMIFixer.faceLightMapReg()      # where GI 6.x reads the face's light map, an older face its diffuse
TEX_REGS = FRB.TexRegLayout.registers()
TARGET_NORMAL = True                   # whether the target reads a normal map
TARGET_ROLES = FRB.TexRegLayout.fixLibraryRoles(TARGET_NORMAL)       # where the target's fix library reads each role
graph = lambda obj: (0, *obj)

GROUP, claims = {}, collections.Counter()           # the .ini each slot lands in: an object's first slot 0, each later a copy
for slot, obj in SLOT_TARGETS.items():
    GROUP[slot], claims[obj] = claims[obj], claims[obj] + 1
FILES_OUT = sorted(set(GROUP.values()))

SLOT_TABLE = {(c.name, s.name): s for c in COMPONENTS for s in c.slots}
SLOT_OBJS = list(SLOT_TABLE)
MOD_TYPE_OF = {c.name: c.modTypeName for c in COMPONENTS}
ROLES = lambda s: ([FRB.TexRegLayout.NormalMap] if s.normalMap else []) + [FRB.TexRegLayout.Diffuse, FRB.TexRegLayout.LightMap]
TEX = lambda component, slot, role: (component, f"tex_{slot.lower()}_{role}")       # a texture of a slot is an object
TEXTURES = [TEX(*obj, role) for obj, s in SLOT_TABLE.items() if not s.donor for role in ROLES(s)]
OBJS = SLOT_OBJS + [(c.name, k) for c in COMPONENTS for k in KINDS] + TEXTURES + [FACE]
HASH_OBJECT = {"position_vb": POSITION_OBJ, "blend_vb": BLEND_OBJ, "texcoord_vb": TEXCOORD_OBJ, "draw_vb": OTHER_OBJ, "ib": IB_OBJ}

# her game files, GI/<SOURCE>/<version>/<SOURCE><Component><Slot><Role> (a buffer: <SOURCE><Component><Kind>): per slot
# its textures (its donor's, for a slot with none of its own; their register given per mod by the parser) and its ib,
# then each component's buffers. `bindings`: the mod's rows that bind a texture instead (a recolour's `this`, a donor's)
File = collections.namedtuple("File", "obj reg role texture name file ext resKeys refKeys perSection bindings", defaults = ((),))
SUFFIX = {FRB.TexRegLayout.NormalMap: "NormalMap", FRB.TexRegLayout.Diffuse: "Diffuse", FRB.TexRegLayout.LightMap: "LightMap"}
# a normal map in the plain layout sits at PLAIN_FREE, the register it leaves free, which the shift up turns onto ps-t0
PLAIN_FREE = FRB.TexRegLayout.plainFree()
FILES = []
for c in COMPONENTS:
    for s in c.slots:
        obj, owner = (c.name, s.name), s.donor or (c.name, s.name)
        for role in ROLES(SLOT_TABLE[owner]):
            name = owner[0] + owner[1] + SUFFIX[role]
            FILES.append(File(obj, None, role, TEX(*owner, role), name, name, ".dds", [], [], True))
        FILES.append(File(obj, K.Ib, "ib", None, c.name + s.name + "Ib", c.name + s.name, ".ib", FRB.DownloadTools.ibResourceKVPs(), [], True))
    for kind, reg, stride in [(BLEND_OBJ, K.Vb1, BLEND_STRIDE), (POSITION_OBJ, K.Vb0, POSITION_STRIDE), (TEXCOORD_OBJ, K.Vb1, c.texcoordStride)]:
        name = c.name + kind.capitalize()
        FILES.append(File((c.name, kind), reg, kind, None, name, name, ".buf", FRB.DownloadTools.bufResourceKVPs(stride),
                          FRB.DownloadData.blendRefKVPs(c.vertexCount) if kind == BLEND_OBJ else [], False))
RESOURCE = lambda name: N.getRemapDLResourceName(SOURCE + name)           # Resource<SOURCE><Name>RemapDL
DOWNLOADS = collections.defaultdict(list)                                   # each game file, and every row naming it
for f in FILES:
    DOWNLOADS[f.name].append(f)

rowsOf, useOf, ROW = FRB.GraphCollect.rowsOf, FRB.IniSectionGraph.drawUse, FRB.GraphCollect.Row.conditioned
edits = lambda perObj, onlyObjsIn = "": FRB.GraphGroupEdit([perObj], onlyObjsIn = onlyObjsIn)
everyGroup = lambda perObj, onlyObjsIn = "": FRB.GraphGroupEdit([perObj], everyGroup = True, onlyObjsIn = onlyObjsIn)
apply = FRB.GraphVarApply                             # a decision: (its inputs, the rule, the variable it files)
# a step's name, the compiled list's (a list of steps, each); a decision is named after the variable it files
named = FRB.BaseIniGraphGroupEdit.named


def readingOf(rows, slot):
    """how `slot` is bound (TexRegLayout.readRows), off its own lines, its table's layout where they do not say -- and,
    binding none, as its donor is"""
    reading = FRB.TexRegLayout.readRows(rows or [], slot, TEX_REGS, SLOT_TABLE[slot].normalMap)
    return readingOf(rows, SLOT_TABLE[slot].donor) if not reading.regs and SLOT_TABLE[slot].donor else reading


# whether a line (key, value) of `slot` binds `role`: by name where the names can be believed, else at its layout's
# register (TexRegLayout.Reading.bindsRole)
bindsRole = lambda rows, slot, role: functools.partial(readingOf(rows, slot).bindsRole, role)


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    Z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built (the compiled list's)
    version = iniFile.fromVersion
    var = lambda name: parser.parseData.variables()[name]
    ROWS = FRB.IniParseRows.Objs                          # what the mod writes for each object

    # THE CLASSIFIER: each component's buffers and textures by their hashes among its own rows (the face among the
    # first's), a slot by its component's ib and its literal match_first_index
    hashKeys = {c.modTypeName: {**{key: (c.name, kind) for key, kind in HASH_OBJECT.items()},
                                **{obj[1]: obj for obj in TEXTURES if obj[0] == c.name},
                                **({"tex_face_diffuse": FACE} if c == FIRST else {})} for c in COMPONENTS}
    classifier = FRB.GIMISectionClassifier({}, SKIN.hashes, version = version, modTypeHashKeyToModObj = hashKeys,
        literalIndexToModObj = {(c.name, IB_OBJ): {s.index: (c.name, s.name) for s in c.slots} for c in COMPONENTS})
    identity = classifier.identityOf

    # ---- an object a linked .ini draws moves to the file that binds the buffers: given away here, adopted there
    ADOPTABLE = SLOT_OBJS + TEXTURES
    identities = lambda: [identity(obj) for obj in ADOPTABLE]
    givenAway = apply([], lambda: {ADOPTABLE[i] for i in iniFile.givenAway(identities(), classifier.bindsPosition)}, "givenAway")
    adoptions = apply([], lambda: {ADOPTABLE[i]: (sections, resources) for i, (sections, resources), _ in iniFile.adoptions(identities(), classifier.bindsPosition)}, "adoptions")
    adopted = apply(["adoptions"], lambda found: set(found or {}), "adopted")

    def adoptedRefs(found):
        """the resources the adopted sections bind -- of a recolour only the one its first `this =` binds"""
        refs = []
        for obj, (sections, resources) in (found or {}).items():
            this = [s.firstVal(K.This) for _, s in sections if s.firstVal(K.This) is not None]
            refs += [r for r in resources if obj not in TEXTURES or (this and r[0] == N.boundResource(this[0]))]
        return sorted(refs)

    giveAway = [named("giveAway", FRB.GraphGroupRemap({graph(obj): []}, onlyWhen = "givenAway", onlyWhenKey = obj)) for obj in ADOPTABLE]
    adopt = [named("adopt", FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, obj = obj:
                             [s for _, s in var("adoptions")[obj][0]] if group == 0 else [], onlyWhen = "adopted", onlyWhenKey = obj))
             for obj in ADOPTABLE]

    # ---- facts off the .ini
    MESH = SLOT_OBJS + [(c.name, k) for c in COMPONENTS for k in FRB.GIMISteps.BufferObjs]
    facts = [
        apply([], lambda: iniFile.downloadMode != FRB.DownloadMode.Disabled, "downloadsOn"),
        apply([], lambda: classifier.linkedBindsPosition(iniFile), "linkedBuffers"),     # a linked .ini binds her buffers
        apply([ROWS], lambda rows: FRB.GIMIClassicParser.bindsMesh(rows, MESH), "bindsMesh"),
        apply([], lambda: TARGET_NORMAL, "targetNormalMap"),            # the pair's data
        # each slot's layout and whether its names can be believed, off the mod's own lines -- read by the fixer too
        apply([ROWS], lambda rows: {s for s in SLOT_OBJS if readingOf(rows, s).normalMap}, "normalLayout"),
        apply([ROWS], lambda rows: {s for s in SLOT_OBJS if readingOf(rows, s).named}, "byName")]

    # ---- which of her game files the mod needs, one rule at a time
    hashOf = lambda obj: SKIN.hashes.get([MOD_TYPE_OF[obj[0]], obj[1]], version, False)
    SHARED = {obj: [o for o in TEXTURES if hashOf(o) is not None and hashOf(o) == hashOf(obj)] or [obj] for obj in TEXTURES}
    graphOf = lambda slot: parser.commandGraphs.get(slot) if parser.commandGraphs.get(slot) and not parser.commandGraphs[slot].isEmpty() else None
    drawnOf = lambda slot: graphOf(slot).usedWhere(useOf, endIfUnused = True) if graphOf(slot) else None
    fileKey = lambda f: (f.obj[0] + f.obj[1] + "@" + f.role, f.name)         # a row of FILES, as a decision knows it

    def notSelfBound(files, rows):
        """a texture its slot binds itself before every draw, in every state it draws in: its own binding stays, and her
        game file is not needed"""
        def bindsItself(f):
            binds = bindsRole(rows, f.obj, f.role)
            return graphOf(f.obj) and not graphOf(f.obj).uncoveredWhere(useOf, lambda key, value: True if binds(key, value) else None,
                                                                         endIfUnused = True).isSatisfiable()
        return [f for f in files if not (f.texture and bindsItself(f))]

    def boundByMod(files, rows, adopted, linkedBuffers):
        """a texture its slot does not always bind itself is bound by the mod's resources, each under its own `if`, the
        later keeping the last word: a recolour's `this =` (her draws never bind her own textures on the target, so the
        override would never fire; adopted from a linked .ini, its first `this` alone), then what a DONOR binds the role
        with, where the mod binds her buffers (else her UVs are the game's, on the game's atlas)"""
        def bindings(f):
            donor = SLOT_TABLE[f.obj].donor
            binds = bindsRole(rows, donor, f.role) if donor and (linkedBuffers or rowsOf(rows, (f.obj[0], POSITION_OBJ))) else None
            donorRows = [r for r in rowsOf(rows, donor) if binds(r.key, r.value)] if binds else []
            recolour = [r for obj in SHARED[f.texture] for r in rowsOf(rows, obj, K.This)]
            resources = lambda rs: [ROW(N.boundResource(r.value.strip()), r.condition) for r in rs]
            if recolour and any(obj in (adopted or ()) for obj in SHARED[f.texture]):
                return (ROW(resources(recolour)[0].value, None, f.reg), *FRB.GraphCollect.lastWord(resources(donorRows), drawnOf(f.obj), f.reg))
            return tuple(FRB.GraphCollect.lastWord(resources(recolour + donorRows), drawnOf(f.obj), f.reg))
        return [f._replace(bindings = bindings(f)) if f.texture else f for f in files]

    def notUndrawn(files, rows):
        """a slot the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards"""
        skips = lambda c: rowsOf(rows, (c, IB_OBJ), K.Handling, K.Skip)
        undrawn = lambda obj: obj in SLOT_OBJS and not rowsOf(rows, obj) and rowsOf(rows, (obj[0], POSITION_OBJ)) and skips(obj[0])
        return [f for f in files if not undrawn(f.obj)]

    def atLayout(files, rows, normal):
        """each texture at its role's register: by name, the target's (the remap by name sends it there); else the mod's
        layout's (a plain slot's normal map at PLAIN_FREE)"""
        target = FRB.TexRegLayout.fixLibraryRoles(normal)
        regOf = lambda f: (target if readingOf(rows, f.obj).named else readingOf(rows, f.obj).roles).of(f.role) or PLAIN_FREE
        return [f._replace(reg = regOf(f)) if f.texture else f for f in files]

    def notSiblingSupplied(files, rows, linkedBuffers):
        """a file whose buffers a linked .ini binds: only its own objects"""
        if any(rowsOf(rows, (c.name, POSITION_OBJ)) for c in COMPONENTS) or not linkedBuffers:
            return files
        return [f for f in files if f.obj in SLOT_OBJS and rowsOf(rows, f.obj)]

    # NO `notUnneeded` (keqingList.py's): a merged master's branch with no ib of its own still gets her game ib, so that
    # variant draws the whole skin from her game files
    choose = [
        named("everyFile", apply([], lambda: list(FILES), "files")),
        # a file recolouring her textures by hash and binding none of her mesh (no linked .ini binding it): her game files
        # ARE the mesh it draws
        apply([ROWS, "bindsMesh", "linkedBuffers"], lambda rows, mesh, linked:
              not mesh and not linked and any(rowsOf(rows, obj, K.This) for obj in TEXTURES), "recolourOnly"),
        named("drawsMesh", apply(["files", "bindsMesh", "recolourOnly"], lambda files, mesh, only: files if mesh or only else [], "files")),
        named("atLayout", apply(["files", ROWS, "targetNormalMap"], atLayout, "files")),
        named("notSelfBound", apply(["files", ROWS], notSelfBound, "files")),
        named("boundByMod", apply(["files", ROWS, "adopted", "linkedBuffers"], boundByMod, "files")),
        named("notUndrawn", apply(["files", ROWS], notUndrawn, "files")),
        # her normal maps only on a target that reads one
        named("readByTarget", apply(["files", "targetNormalMap"], lambda files, normal: [f for f in files if normal or f.role != FRB.TexRegLayout.NormalMap], "files")),
        named("notSiblingSupplied", apply(["files", ROWS, "linkedBuffers"], notSiblingSupplied, "files"))]

    # ---- what binds each file kept:
    #   fetched: the rows her game file is downloaded for -- downloads on, no binding of the mod's in every state
    #   bound <row>: a texture row's lines -- her game file where fetched, then the mod's bindings, each under its `if`
    #   gameDraw: her game's draw (the first component's ib and vertex limit) where the mod draws her and writes none
    #   invented: the objects given a section carrying their identity: gameDraw, and (downloads on) those with files and no section
    always = lambda f: any(FRB.GraphCollect.covers([b]) for b in f.bindings)
    boundVar = lambda r: "bound " + "/".join(r)

    def boundBy(r):
        def decide(files, fetched):
            f = next((f for f in files if fileKey(f) == r and (r in fetched or f.bindings)), None)
            if f is None:
                return None
            return FRB.GraphCollect.templateOf(([ROW(RESOURCE(f.name), None, f.reg)] if r in fetched else []) + list(f.bindings), Z3)
        return apply(["files", "fetched"], decide, boundVar(r))

    GAME_DRAW = [(FIRST.name, kind) for kind in DRAW_KINDS]
    decide = [
        apply(["files", "downloadsOn"], lambda files, on: {fileKey(f) for f in files if on and not always(f)}, "fetched"),
        *[boundBy(fileKey(f)) for f in FILES if f.texture],
        apply(["files", ROWS], lambda files, rows: {obj for obj in GAME_DRAW if files and not rowsOf(rows, obj)}, "gameDraw"),
        apply(["files", ROWS, "downloadsOn", "gameDraw"], lambda files, rows, on, gameDraw: gameDraw |
              ({f.obj for f in files if not rowsOf(rows, f.obj) and identity(f.obj)} if on else set()), "invented")]

    # ---- the files referenced: an invented section first, her buffers and ibs where the mod binds none, then each
    #      texture row's lines at the top of its object's sections (after the fills, which never see their `if`s)
    invent = [named("invent", FRB.GraphCreate(graph(obj), z3 = Z3, plainSections = [(N.getTextureOverrideRemapFix(*obj, SOURCE), identity(obj))],
                              onlyWhen = "invented", onlyWhenKey = obj)) for obj in OBJS]

    def fetch(f):
        """an ib once per section binding none, at its top and before its draw; a buffer on every part missing it"""
        if f.perSection:
            fill = FRB.RegFillMissing(f.reg, [(f.reg, RESOURCE(f.name))], FRB.RegFillMissingMode.TopdownCover, dependOnDownload = True,
                                      coverOnlyUncovered = True, bindBefore = K.DrawIndexed)
        else:
            fill = FRB.RegFillMissing(f.reg, [(f.reg, RESOURCE(f.name))] + list(f.refKeys), FRB.RegFillMissingMode.FillMissing,
                                      dependOnDownload = True, everyMissingPart = True)
        return named("fetch", FRB.GraphGroupEdit([{f.obj: [fill]}], onlyWhen = "fetched", onlyWhenKey = fileKey(f)))

    bind = [named("bind", edits({f.obj: [FRB.RegIfTemplateAdd(position = FRB.RegIfTemplateAdd.Position.Top, templateVariable = boundVar(fileKey(f)))]}))
            for f in FILES if f.texture]

    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
        commandEdits = [givenAway, *giveAway, adoptions, adopted, apply(["adoptions"], adoptedRefs, "adoptedRefs"), *adopt,
                        named("collect", FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, into = ROWS, withConditions = True)),
                        *facts, *choose, *decide, *invent, *[fetch(f) for f in FILES if not f.texture], *bind])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    Z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built (the compiled list's)
    fromVersion, toVersion = iniFile.fromVersion, iniFile.toVersion
    var = lambda name: parser.parseData.variables()[name] if name in parser.parseData.variables() else None
    isFixCall = FRB.GIMIFixer.isFixLibraryCall
    FIX_ROWS, MOD_ROWS = "fixRows", FRB.IniParseRows.Objs

    # THE DECISIONS, with the parser's normalLayout / byName (sets of slots):
    #   otherLayout: the plain slots; shifts: of those, the ones moved by position (their names cannot be believed)
    #   keepsOwnFixAt: per .ini, the target object of each normal-map slot calling a fix library itself, which keeps its
    #     call; addsFixAt: every other
    #   carriesNothing: no slot of hers is drawn here, and neither her face nor her position (a watcher) is matched
    #   downloads: the game files the parser fetched
    #   noBuffers: downloads off and no linked .ini binding them: the slots whose component binds no buffers here (all of
    #     them when the first component binds none) -- drawn, their ib would index the game's vertices
    #   drawsNothing: every slot has nothing to draw, so her game's draw is left to the game
    #   faceMoves: her face's diffuse sits on FACE_LIGHT_MAP (an older face), so it swaps with FACE_REG
    #   watchers: the `$var = ...` lines of her later components' position sections, which go -- written into the
    #     first component's, which goes into every file
    #   skipsGameFace: the mod hides the game's face (`handling = skip` on its face section): a component moved only with
    #     the game's face (OFFSETS) stays
    #   texFxGuards: the target objects no slot lands on, where the mod calls TexFx and carries anything: that object's
    #     own outline draw would serve the TexFx request the mod's last draw left pending, over the merged buffers
    callsFix = lambda rows, slot: any(isFixCall(r.value) for r in rowsOf(rows, slot, K.Run))

    def noBuffers(rows, on, linked):
        has = lambda c: bool(rowsOf(rows or [], (c.name, POSITION_OBJ)))
        if on or linked:
            return set()
        return set(SLOT_OBJS) if not has(FIRST) else {(c.name, s.name) for c in COMPONENTS if not has(c) for s in c.slots}

    def watcherLines(rows):
        setters = lambda c: [r for r in rowsOf(rows or [], (c.name, POSITION_OBJ)) if r.key.strip().startswith("$")]
        found = FRB.GraphCollect.distinctRows([r for c in COMPONENTS[1:] for r in setters(c)], setters(FIRST))
        return FRB.GraphCollect.templateOf(found, Z3) if found else None

    hasIndex = lambda obj: TARGET_TYPE.indices.get([toModName, "", obj], toVersion, False) is not None
    UNLANDED = [obj for _, obj in FRB.GIMISectionClassifier.defaultIndexKeyToModObj()["ib"].values()
                if obj not in SLOT_TARGETS.values() and hasIndex(obj)]

    CARRIED = SLOT_OBJS + [FACE, (FIRST.name, POSITION_OBJ)]
    decisions = [
        FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, into = FIX_ROWS, withConditions = True),
        apply(["normalLayout"], lambda normal: set(SLOT_OBJS) - normal, "otherLayout"),
        apply(["otherLayout", "byName"], lambda other, named: other - named, "shifts"),
        apply(["normalLayout", FIX_ROWS], lambda normal, rows: {(GROUP[s], "", SLOT_TARGETS[s]) for s in normal if callsFix(rows, s)}, "keepsOwnFixAt"),
        apply(["keepsOwnFixAt"], lambda keeps: {(GROUP[s], "", obj) for s, obj in SLOT_TARGETS.items()} - keeps, "addsFixAt"),
        apply([FIX_ROWS], lambda rows: not any(rowsOf(rows, obj, K.Hash) for obj in CARRIED), "carriesNothing"),
        apply(["fetched"], lambda fetched: {("download", name) for _, name in fetched or set()}, "downloads"),
        apply([MOD_ROWS, "downloadsOn", "linkedBuffers"], noBuffers, "noBuffers"),
        apply(["noBuffers"], lambda none: set(SLOT_OBJS) <= set(none or ()), "drawsNothing"),
        apply([FIX_ROWS], lambda rows: FRB.GIMIFixer.faceMoves(rows or [], FACE, FACE_REG), "faceMoves"),
        apply([FIX_ROWS], watcherLines, "watchers"),
        apply([FIX_ROWS], lambda rows: bool(rowsOf(rows or [], FACE, K.Handling, K.Skip)), "skipsGameFace"),
        apply(["carriesNothing"], lambda nothing: {("", obj) for obj in UNLANDED} if FRB.TexFxLayout.calledIn(iniFile) and not nothing
              else set(), "texFxGuards")]

    # 1. each game file the parser referenced, declared once over every object naming it; then each resource an adopted
    #    section binds; then a file carrying nothing of hers writes nothing
    def declare(name, rows):
        f = rows[0]
        ib = SKIN.hashes.get([MOD_TYPE_OF[(f.texture or f.obj)[0]], "ib"], fromVersion)
        folder = FRB.DownloadTools.versionFolder(SKIN.hashes.versionOf(ib))           # her component's ib row's version
        download = FRB.FileDownloadCreate.File(f.resKeys, FRB.DownloadTools.fixedFileName(SOURCE, f.file, f.ext),
                                               FRB.DownloadTools.url(GAME, SOURCE, folder, SOURCE, f.file, f.ext))
        return FRB.ResRegCollect(srcRegs = {graph(g.obj): [h.reg for h in rows if h.obj == g.obj] if f.reg else TEX_REGS for g in rows},
                                 resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name),
                                                                                {RESOURCE(name): download})},
                                 resPredicates = {graph(g.obj): lambda reg, value, d: value.strip() == RESOURCE(name) for g in rows},
                                 onlyWhen = "downloads", onlyWhenKey = ("download", name))

    # in the order of the parser's decided `files`, as the compiled fix declares them
    declares = ([named("declare", declare(name, DOWNLOADS[name])) for name in dict.fromkeys(f.name for f in var("files") or [])]
                if iniFile.downloadMode != FRB.DownloadMode.Disabled else [])
    declareRefs = FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, "adoptedRefs"), z3 = Z3,
                                  plainSections = lambda: var("adoptedRefs") or [])
    writeNothing = FRB.GraphGroupRemove(onlyWhen = "carriesNothing")

    # 2. every slot onto Citlali's normal-map layout: by NAME where its names can be believed, else a plain slot shifted
    #    up (a rotation, so the normal map the parser bound at PLAIN_FREE lands on ps-t0); and its TexFx calls switched to
    #    the normal-map variants
    byName = edits({slot: [FRB.RegRemap(FRB.TexRegLayout.byName(TARGET_ROLES, TEX_REGS))] for slot in SLOT_OBJS}, "byName")
    PLAIN = FRB.TexRegLayout.fixLibraryRoles(False)
    SHIFT = FRB.TexRegLayout.shift(FRB.TexRegLayout.Roles(PLAIN_FREE, PLAIN.diffuse, PLAIN.lightMap), TARGET_ROLES)     # the plain layout by position
    shift = edits({slot: [*[FRB.RegRemove({reg: None}) for reg in SHIFT.removed], FRB.RegRemap({a: [b] for a, b in SHIFT.moves})]
                   for slot in SLOT_OBJS}, "shifts")
    texFxLayout = edits({slot: FRB.TexFxLayout.switches(True) for slot in SLOT_OBJS}, "otherLayout")

    # 3. her light map bands onto Citlali's, gated by the diffuse beside it, per state (TexGuideGroupResource): the diffuse
    #    read only, ONE edited file per source light map; after step 2, so at the target's registers
    def bandsOf(slot):
        diffuse, lightMap = (0, slot[0], slot[1] + "DiffuseGuide"), (0, slot[0], slot[1] + "LightMapBands")
        band = FRB.CppMaterialBandRemapFilter(BANDS, passUnguided = False)          # no guide (no download): the band stays
        editor = FRB.TexEditor(filters = [band], compress = False, mipmaps = True)
        return FRB.ResGroupCollect(["bands"], {diffuse: {graph(slot): TARGET_ROLES.of(FRB.TexRegLayout.Diffuse)}, lightMap: {graph(slot): TARGET_ROLES.of(FRB.TexRegLayout.LightMap)}},
            {diffuse: {"bands": FRB.ResIdentity(diffuse, resType = "diffuse")},
             lightMap: {"bands": FRB.TexReplace((0, slot[0], slot[1] + "RemapTexLightMap"), editor, "resourceRemapTexEdit", resSubType = "LightMap")}},
            {"bands": lambda query, isBuilt: FRB.TexGuideGroupResource(slot[0] + slot[1] + "Bands", "diffuse", [band], isBuilt)},
            optionalResTypes = [diffuse], inputResTypes = [diffuse], perFileResTypes = [lightMap])

    # 4. THE BUFFERS MERGED, one set per state of the mod's toggles: each component's blend, position and texcoord, and the
    #    ib of each slot past the first component (written 32-bit, once per section naming it). The first component's take
    #    the merged ones; the others' are read only, and may be missing in a state
    BUFFERS = [(BLEND_OBJ, K.Vb1), (POSITION_OBJ, K.Vb0), (TEXCOORD_OBJ, K.Vb1)]
    srcRegs, resEdits = {}, {}
    for c in COMPONENTS:
        for kind, reg in BUFFERS:
            rt = (0, c.name, kind + "Merged")
            srcRegs[rt] = {graph((c.name, kind)): reg}
            resEdits[rt] = {"merge": FRB.BufReplace(rt, kind) if c == FIRST else FRB.ResIdentity(rt, resType = kind)}
    for slot, obj in SLOT_TARGETS.items():
        if slot[0] != FIRST.name:
            rt = (0, slot[0], slot[1] + "IbMerged")
            srcRegs[rt] = {graph(slot): K.Ib}
            resEdits[rt] = {"merge": FRB.BufReplace(rt, "ib", obj, extraKVPs = [(K.Format, K.FormatR32UInt)], filePerSection = True)}
    vgRemap = lambda c: SKIN.vgRemaps.get([SOURCE, c.name, toModName, ""], [fromVersion, toVersion])
    moved = lambda c: OFFSETS.get(c.name) if OFFSETS.get(c.name) and not (OFFSETS[c.name].onlyWithGameFace and var("skipsGameFace")) else None

    def merge(query, isBuilt):
        """one state's merged buffers, each component moved by its Offset where it moves (`moved`)"""
        components = []
        for c in COMPONENTS:
            files = FRB.VGMergeComponentFiles(FRB.VGMergeComponentSpec(c.name, vgRemap(c)), vertexCount = c.vertexCount)
            if moved(c):
                files.positionLineEdit = lambda line, o = moved(c): FRB.VGComponentSplit.offsetPositionLine(line, o.offset, o.fade)
            components.append(files)
        group = FRB.VGMergeGroupResource(SOURCE + toModName + "Buffers", isBuilt = isBuilt, components = components)
        return group
    bufferMerge = FRB.ResGroupCollect(["merge"], srcRegs, resEdits, {"merge": merge},
                                      optionalResTypes = [rt for rt in srcRegs if rt[1] != FIRST.name],
                                      inputResTypes = [rt for rt in srcRegs if rt[1] != FIRST.name and not rt[2].endswith("IbMerged")])

    # 5. the merged vertex count, read off the groups step 4 registered (none when nothing merged)
    counts = [apply([], lambda: max([g.vertexCount() for g in iniFile.getGroupedResources()
                                     if isinstance(g, FRB.VGMergeGroupResource)] or [None]), "mergedVertexCount"),
              apply(["mergedVertexCount"], lambda count: None if count is None else f"{count},0", "mergedDraw")]

    # 6. every hash Citlali's (each component's under its own mod type name), each slot's index hers
    hashRemap = lambda modTypeName, notFound = K.HashNotFound: FRB.RegAssetRemap({K.Hash: (SKIN.hashes, notFound)}, toModName,
                                                                                modTypeName, fromVersion, toVersion)
    index = lambda obj: TARGET_TYPE.indices.get([toModName, "", obj], toVersion)
    remapHashes = edits({**{slot: [hashRemap(MOD_TYPE_OF[slot[0]]), FRB.RegNewVals({K.MatchFirstIndex: index(obj)})]
                            for slot, obj in SLOT_TARGETS.items()},
                         **{(c.name, kind): [hashRemap(c.modTypeName)] for c in COMPONENTS for kind in KINDS},
                         FACE: [hashRemap(FIRST.modTypeName, None)]})

    # 7. THE REMAP: the slots `noBuffers` picked dropped (and her game draw where nothing draws); each slot onto its target
    #    object (a second slot of one object in a copy .ini); the first component's buffers onto hers and its position
    #    section, setting the `watchers`, into every file; the other components' buffers and the recolours' overrides gone
    keep = lambda name: name
    remap = [*[named("dropSlots", FRB.GraphGroupRemap({graph(slot): []}, onlyWhen = "noBuffers", onlyWhenKey = slot)) for slot in SLOT_TARGETS],
             named("dropGameDraw", FRB.GraphGroupRemap({graph((FIRST.name, kind)): [] for kind in DRAW_KINDS}, onlyWhen = "drawsNothing")),
             named("watch", edits({(FIRST.name, POSITION_OBJ): [FRB.RegIfTemplateAdd(templateVariable = "watchers")]})),
             named("split", FRB.GraphGroupRemap({
                 **{graph((c.name, kind)): [(0, "", kind, keep)] if c == FIRST else [] for c in COMPONENTS for kind in KINDS},
                 graph((FIRST.name, POSITION_OBJ)): [(group, "", POSITION_OBJ, keep) for group in FILES_OUT],
                 **{graph(slot): [(GROUP[slot], "", obj)] for slot, obj in SLOT_TARGETS.items()},
                 graph(FACE): [(0, *FACE, keep)],
                 **{graph(obj): [] for obj in TEXTURES}}))]

    # 8. every copied section its remap name
    rename = lambda name: [FRB.GraphRename(lambda section: name(section, toModName))]
    renames = everyGroup({**{("", obj): rename(N.getRemapFixName) for obj in TARGET_OBJS + [POSITION_OBJ, TEXCOORD_OBJ, OTHER_OBJ, FACE[1]]},
                          ("", IB_OBJ): rename(N.getRemapIbName), ("", BLEND_OBJ): rename(N.getRemapBlendName)})

    # 9. THE DRAWS: an object whose slot draws nothing drawn whole, the ib section's draw off, the blend skinning every
    #    merged vertex, the vertex limit raised to them; her game's draw skipped where the parser invented it
    BOTTOM = FRB.RegFillMissingMode.BottomCover
    draws = everyGroup({
        **{("", obj): [FRB.RegFillMissing(K.DrawIndexed, "auto", fillMode = BOTTOM, skipWhen = (K.Handling, K.Skip), onlyWhenAbsent = True)]
           for obj in TARGET_OBJS},
        ("", IB_OBJ): [FRB.RegRemove({K.DrawIndexed: None})],
        ("", BLEND_OBJ): [FRB.RegNewVals({}, fromVariables = {K.Draw: "mergedDraw"}), FRB.RegFillMissing(K.Handling, K.Skip, fillMode = BOTTOM),
                        FRB.RegFillMissing(K.Draw, "", fillMode = BOTTOM, valueVariable = "mergedDraw")],
        ("", OTHER_OBJ): [FRB.RegNewVals({K.OverrideByteStride: str(POSITION_STRIDE)}, fromVariables = {K.OverrideVertexCount: "mergedVertexCount"}),
                        FRB.RegFillMissing(K.OverrideByteStride, str(POSITION_STRIDE), fillMode = BOTTOM),
                        FRB.RegFillMissing(K.OverrideVertexCount, "", fillMode = BOTTOM, valueVariable = "mergedVertexCount")]})
    skipGameDraw = FRB.GraphGroupEdit([{("", IB_OBJ): [FRB.RegFillMissing(K.Handling, K.Skip, fillMode = BOTTOM)]}], everyGroup = True,
                                      onlyWhen = "gameDraw", onlyWhenKey = (FIRST.name, IB_OBJ))

    #    ...then the draw a GIMI export writes in a component's ib section (`handling = skip`, `drawindexed = auto`), which
    #    the ib section lost above: each target object drawn whole in the states its components' ib sections drew in and
    #    it draws nothing itself -- per state, so a merged master's variant drawn that way still draws
    DRAWN_AT = sorted({(GROUP[slot], obj) for slot, obj in SLOT_TARGETS.items()})
    targetDraws = FRB.GraphCollect({(group, "", obj): lambda key: useOf(key, "") == FRB.LineUse.Here for group, obj in DRAWN_AT},
                                   into = "targetDraws", withConditions = True)

    def ibDrawsOf(group, obj):
        components = sorted({slot[0] for slot, to in SLOT_TARGETS.items() if to == obj and GROUP[slot] == group})

        def decide(rows, drawn):
            ib = [r for c in components for r in rowsOf(rows or [], (c, IB_OBJ), K.DrawIndexed)]
            draw = FRB.GraphCollect.whereUnless(ib, [r for r in drawn or [] if tuple(r.graphId) == (group, "", obj)], "auto", K.DrawIndexed, Z3)
            return FRB.GraphCollect.templateOf(draw, Z3) if draw else None
        return apply([FIX_ROWS, "targetDraws"], decide, f"ibDraws {group}/{obj}")

    ibDraws = [targetDraws, *[ibDrawsOf(group, obj) for group, obj in DRAWN_AT],
               *[named("ibDrawn", FRB.GraphGroupEdit([{}] * group + [{("", obj): [FRB.RegIfTemplateAdd(position = FRB.RegIfTemplateAdd.Position.Bottom,
                                                                                    templateVariable = f"ibDraws {group}/{obj}")]}]))
                 for group, obj in DRAWN_AT]]

    #    ...and each slot NOT_OUTLINED names drawn only outside her outline pass: each of its draws (the mod's, or the one
    #    filled above), where it stands, under `if vs != <ORFix's outline filter_index>` -- in every section of the slot, the
    #    lists it calls included (a merged master draws in those)
    OUTLINE_GATE = FRB.SectionText(Z3, "").open(f"vs != {K.ORFixOutlineFilter}").close().build()
    AROUND = FRB.RegIfTemplateAdd.Position.AroundKey
    outlineGate = [named("outlineGate", FRB.GraphGroupEdit([{}] * GROUP[slot] + [{("", SLOT_TARGETS[slot]): [
                       FRB.RegIfTemplateAdd(OUTLINE_GATE, AROUND, key, everySection = True) for key in K.DrawCommands]}]))
                   for slot in NOT_OUTLINED]

    #    ...and on each target object `texFxGuards` picked, a section withdrawing the pending TexFx request: TexFx leaves
    #    that draw to the game's own shader
    def guardOf(obj):
        ib = TARGET_TYPE.hashes.get([toModName, "ib"], toVersion)
        keys = FRB.GIMIFixer.texFxGuardKeys(ib, index(obj))
        name = N.getTextureOverrideRemapFix("", obj + "TexFxGuard", toModName)
        return FRB.GraphCreate((0, "", obj + "TexFxGuard"), z3 = Z3, plainSections = [(name, keys)],
                               onlyWhen = "texFxGuards", onlyWhenKey = ("", obj))

    # 10. ORFix: the mod's own ORFix / NNFix calls go and ORFix is called once on each path before its draw -- or, where the
    #     mod's own call stays (`keepsOwnFixAt`), once per binding generation its calls do not already serve; GIMI's old
    #     reflection keys go too
    perPath = FRB.RegDelimitedAdd([(K.Run, K.ORFixPath)], {K.DrawIndexed: []},
                                  mode = FRB.RegDelimitedAddMode.PerPath)
    perGeneration = FRB.RegDelimitedAdd([(K.Run, K.ORFixPath)], {K.DrawIndexed: []}, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                                        invalidatorRegs = {reg: None for reg in TEX_REGS}, coveredRegs = {K.Run: isFixCall})
    fixLibrary = [named("removeFixCalls", everyGroup({("", obj): [FRB.RegRemove({K.Run: lambda _i, val: isFixCall(val)})] for obj in TARGET_OBJS}, "addsFixAt")),
                  named("reflectionKeys", everyGroup({("", obj): [FRB.RegRemove({key: None for key in FRB.GIMIFixer.reflectionKeys()})] for obj in TARGET_OBJS})),
                  named("addsFix", everyGroup({("", obj): [perPath] for obj in TARGET_OBJS}, "addsFixAt")),
                  named("keepsFix", everyGroup({("", obj): [perGeneration] for obj in TARGET_OBJS}, "keepsOwnFixAt"))]

    # 11. the face: no fix call, and its diffuse onto FACE_REG where `faceMoves` says it sits on FACE_LIGHT_MAP
    face = [named("faceNoFix", everyGroup({FACE: [FRB.RegRemove({K.Run: lambda _i, val: isFixCall(val)})]})),
            named("faceSwap", FRB.GraphGroupEdit([{FACE: [FRB.RegRemap({FACE_LIGHT_MAP: [FACE_REG], FACE_REG: [FACE_LIGHT_MAP]})]}], everyGroup = True,
                                                 onlyWhen = "faceMoves"))]

    steps = [*decisions,
             *declares, named("declareRefs", declareRefs), named("writeNothing", writeNothing),                        # 1
             named("byName", byName), named("shift", shift), named("texFxLayout", texFxLayout),                                  # 2
             *[named("lightMaps", bandsOf(slot)) for slot in SLOT_TARGETS],                   # 3
             named("bufferMerge", bufferMerge), *counts,                                        # 4, 5
             named("remapHashes", remapHashes),                                                 # 6
             *remap, named("renames", renames),                                             # 7, 8
             named("draws", draws), *ibDraws, named("skipGameDraw", skipGameDraw), *named("outlineGate", outlineGate), *[named("guards", guardOf(obj)) for obj in UNLANDED],     # 9
             *fixLibrary, *face]                                          # 10, 11
    fixer = FRB.GIMIFixer(parser, graphGroupEdits = steps, modsToFix = [toModName])
    fixer.copyPreamble = FRB.IniComments.GIMIObjMergerPreamble
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from SOURCE to TARGET with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {SKIN.modTypeId}, toModTypeIds = {TARGET_TYPE.modTypeId})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
