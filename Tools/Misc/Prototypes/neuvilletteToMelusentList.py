#
# ===== neuvilletteToMelusentList =====
#
# Neuvillette -> NeuvilletteMelusent from the API alone: a character of one mesh onto a skin of four components (an unnamed
# main mesh of three slots, Coat, Bang, Eye), ONE list for the whole skin. It is citlaliToWhisperList.py's split with what
# this pair needs:
#
#   * his head and dress on the plain layout and his body on the normal-map one (each section's own layout is read), the
#     main mesh drawing each of his objects through the slot that shades the same kind of part
#   * a binding whose resource NAMES can be believed goes where its name says first (byName: a mod dumped in the game's
#     register order)
#   * his main-mesh vertex group rows name the skin's component "" (VG_COMPONENT)
#   * his dress also drawn mirrored behind itself (single-layer cloth the skin's dress shader lights from inside)
#   * the mod's TexFx lines off the main mesh's slots (its shaders do not serve them), and each draw its TexFx mask marks
#     see-through blended instead, through a CustomShader of its own
#   * his coat panels shared between the pelvis and the thighs, his side flaps pushed off the thighs, his eyes moved into
#     the GAME's face sockets (but not where the mod hides that face)
#   * his face and head-upper meshes (side meshes) carried onto the skin's
#
#   py -3 neuvilletteToMelusentList.py <mod folder>   fixes the folder with this parser and fixer
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/neuvilletteToMelusentList.py <mod folder> ... --processes
#                                                       compares it with the compiled fix
#

import collections
import os
import sys

import FixRaidenBoss2 as FRB


K, N, L, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.LogicTools, FRB.GraphCollect
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's (a decision is named after its variable)
ROWS = FRB.IniParseRows.Objs
Component = collections.namedtuple("Component", "name modTypeName slot index negativeIndex normalMap face texcoordStride registers objSlots "
                                                "offset standIns overlapRings pushAway splitGroups vgComponent mirroredObjs mirrorOffset "
                                                "mirrorBackedReach dropTexFx seeThrough",
                                     defaults = [None, {}, 0, [], {}, None, [], 0.005, 0.0, False, 0.0])

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Neuvillette", "NeuvilletteMelusent"
COMPILED_TARGETS = None  # listAB: the old compiled fix is one row per skin component
FRB.CppGlobalModTypes.registerAll()
MOD_TYPES = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
CHAR = MOD_TYPES[SOURCE]

HEAD, BODY, DRESS = DRAWN = [("", "head"), ("", "body"), ("", "dress")]

# the skin's components, each drawing the mod through one slot -- every object of his it keeps a triangle of (the split
# decides, step 2); negativeIndex -- the component draws the whole mod's vertices, every bone of another component a
# sentinel; normalMap -- its shader reads one (ORFix's layout); face -- it carries his face; texcoordStride -- the width of
# its own texcoord line; registers -- the texture registers its slot reads; objSlots -- an object drawn through another
# slot of the component; offset -- where its split position moves (GIMIClassicFixer.Offset); standIns -- a group it does
# not own onto a bone of its own; overlapRings -- rings of its neighbours' triangles it draws too; pushAway -- its vertices
# pushed; splitGroups -- a group's weight shared among several of its bones; vgComponent -- the component its vertex group
# rows name; mirroredObjs -- his objects it also draws mirrored behind themselves (mirrorOffset back; mirrorBackedReach: a
# triangle with a layer facing the other way that close behind it gets no twin); dropTexFx -- its slots lose the mod's TexFx
# lines; seeThrough -- the opacity a draw the mod's TexFx mask marks see-through is blended at
#
# The main mesh (its files NeuvilletteMelusentHead.ib, ...; its vertex group rows name the component "") draws his head, his
# body and his dress each through the slot shading the same kind of part. TexFx does not serve its shaders (Neuvillette8's
# sheer shirt vanished), so its see-through draws are blended at 0.9. His dress is single-layer cloth the skin's Dress
# shader lights from inside: drawn mirrored too. His front coat panels share the pelvis (0) and the thighs (23 / 43), and
# his side flaps are pushed 4 cm off the thighs. The Coat and Bang draw on the normal-map layout like the main mesh; his
# eyes go to the skin's Eye, plain, 1.24 cm lower -- only into the game's face (NeuvilletteFixer.cpp has the measurements)
CLOTH = ["ps-t0", "ps-t1", "ps-t2"]
COMPONENTS = [Component("Main", "NeuvilletteMelusentMain", "Head", "0", False, True, True, 12, CLOTH,
                        {"body": ("Head", "46620"), "dress": ("Head", "71025")},
                        pushAway = [FRB.VGPushAway([40, 41, 42], (0.061, 0.596, -0.010), 0.04, 1),
                                    FRB.VGPushAway([32, 33, 34], (-0.061, 0.596, -0.010), 0.04, -1)],
                        splitGroups = {49: [(0, 0.75), (23, 0.25)], 50: [(0, 0.5), (23, 0.5)], 51: [(0, 0.25), (23, 0.75)],
                                       53: [(0, 0.75), (43, 0.25)], 54: [(0, 0.5), (43, 0.5)], 55: [(0, 0.25), (43, 0.75)]},
                        vgComponent = "", mirroredObjs = ["dress"], dropTexFx = True, seeThrough = 0.9),
              Component("Coat", "NeuvilletteMelusentCoat", "A", "0", False, True, False, 12, CLOTH, {}),
              Component("Bang", "NeuvilletteMelusentBang", "A", "0", False, True, False, 12, CLOTH, {}),
              Component("Eye", "NeuvilletteMelusentEye", "A", "0", False, False, False, 12, ["ps-t0", "ps-t1"], {},
                        offset = FRB.GIMIClassicFixer.Offset((0.0, -0.01237, -0.00021), (0.0, 0.0), True))]
# nothing of the skin's hidden but what no component draws (the Coat: his whole outfit is on the main mesh)
HIDDEN = []
# no TexFx guards
GUARDED = {}

# his light map bands: none (his white mods render right on the skin's legend as they are)
BANDS = []
BAND_OBJS = []

# each texcoord line as the skin's own: at the component's width, the vertex colour's G and B at 128, the second UV set
# zeroed -- whatever the mod carried
TEXCOORD_LINE = lambda line: FRB.VGComponentSplit.fitTexcoordLine(line, 0, True, True)
# ...each line first resized to the component's width
RESIZED = lambda width: lambda line: TEXCOORD_LINE(FRB.VGComponentSplit.fitTexcoordLine(line, width, False, False))
# the normal map a plain section reading one gets: BLUE = 0, which this skin's shaders read as a glitter mask
FLAT_NORMAL = FRB.CppColour(55, 55, 0, 255)
# his side meshes: a mod's section on his face or head-upper mesh carried onto the skin's (a mod hiding them by hash)
SIDES = [("", "ib_face"), ("", "ib_headupper")]
isTextureRegister = lambda key: key.startswith("ps-t") and key not in (K.PsT69, K.PsT70)


# ============================================================================================ what the data implies

IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = SHARED = [("", obj) for obj in FRB.GIMISteps.SharedObjs]
MESH = DRAWN + [IB, BLEND, POSITION, TEXCOORD]  # every object of her mesh a file may bind
HASH_OBJECTS = {**{key: ("", kind) for key, kind in FRB.GIMIParser.hashObjects()}, "tex_face_diffuse": FACE}
TEXTURES = sorted(obj for key, obj in FRB.GIMISectionClassifier.buildDefaultClassifier(CHAR).hashKeyOnlyToModObj.items()
                  if key.startswith("tex_") and key not in HASH_OBJECTS)
OBJS = DRAWN + SHARED + TEXTURES + SIDES
BUFFERS = [IB, BLEND, POSITION, TEXCOORD, OTHER]
graph = lambda obj: (0, *obj)

# each of her objects in an .ini of its own, in draw order; a component's slot and buffers in every .ini it draws in
GROUP = {obj: i for i, obj in enumerate(DRAWN)}
GROUPS = len(DRAWN)
groupsOf = lambda c: [GROUP[obj] for obj in DRAWN]
SLOT = lambda c, obj: (c.name, c.objSlots.get(obj[1], (c.slot,))[0])    # the slot a component draws an object through
INDEX = lambda c, obj: c.objSlots.get(obj[1], (c.slot, c.index))[1]       # ...and its match_first_index
SLOTS = lambda c: list(dict.fromkeys(SLOT(c, obj) for obj in DRAWN))     # every slot a component draws through
own = lambda c, obj: (c.name, obj[1])             # a component's copy of one of her shared objects
FIX_PATH = lambda c: K.ORFixPath if c.normalMap else K.NNFixPath

# his game files, published under GI/Neuvillette/4_0: his head and dress on the plain layout (diffuse / light map at ps-t0 /
# ps-t1), his body on the normal-map one (normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2), and no face (the
# face meshes are the skin's too): (object, register, the texture hash type it stands for, its name in the .ini, file,
# extension, its resource's keys, keys after a reference to it, referenced once per section)
File = collections.namedtuple("File", "obj reg texture name file ext resKeys refKeys perSection")
FOLDER, VERSION, PREFIX = SOURCE, "4_0", SOURCE
NORMAL_LAYOUT = [BODY]
# his mods do not agree on a layout, so a section binding ANY of these brings its own texture set, and one binding none gets
# all of his (GIMIClassicParser::ObjRegs::coverRegs)
COVERS = ["ps-t0", "ps-t1", "ps-t2"]
FILES = [file for obj in DRAWN for name in [obj[1].capitalize()] for normal in [obj in NORMAL_LAYOUT] for file in [
            *([File(obj, "ps-t0", ("", f"tex_{obj[1]}_normalmap"), name + "NormalMap", name + "NormalMap", ".dds", [], [], True)] if normal else []),
            File(obj, "ps-t1" if normal else "ps-t0", ("", f"tex_{obj[1]}_diffuse"), name + "Diffuse", name + "Diffuse", ".dds", [], [], True),
            File(obj, "ps-t2" if normal else "ps-t1", ("", f"tex_{obj[1]}_lightmap"), name + "LightMap", name + "LightMap", ".dds", [], [], True),
            File(obj, K.Ib, None, name + "Ib", name, ".ib", FRB.DownloadTools.ibResourceKVPs(), [], True)]] + [
         File(BLEND, K.Vb1, None, K.Blend, "Blend", ".buf", FRB.DownloadTools.bufResourceKVPs(32), FRB.DownloadData.blendRefKVPs(CHAR.getVertexCount(FRB.Version.parse("4.0"))), False),
         File(POSITION, K.Vb0, None, K.Position, "Position", ".buf", FRB.DownloadTools.bufResourceKVPs(40), [], False),
         File(TEXCOORD, K.Vb1, None, K.Texcoord, "Texcoord", ".buf", FRB.DownloadTools.bufResourceKVPs(20), [], False)]
OBJ, REG, TEX, NAME, FILE, EXT, RES_KEYS, REF_KEYS, PER_SECTION = range(9)
RESOURCE = {f.name: N.getRemapDLResourceName(SOURCE + f.name) for f in FILES}      # Resource<Mod><Name>RemapDL

edits = lambda perObj: FRB.GraphGroupEdit([perObj])
everyGroup = lambda perObj: FRB.GraphGroupEdit([perObj], everyGroup = True)
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, groups: make() if group == 0 else [])
apply = FRB.GraphVarApply


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built
    classifier = FRB.GIMISectionClassifier.buildDefaultClassifier(CHAR, iniFile.fromVersion)
    # her side meshes: unskinned draws of no mod object, by their hash types
    classifier.hashKeyOnlyToModObj = {**classifier.hashKeyOnlyToModObj, **HASH_OBJECTS, **{side[1]: side for side in SIDES}}
    classifier.hashNonVersionVals = {"name": SOURCE}      # a hash lookup only among the source's own rows

    return FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
      commandEdits = [
        # ---- correlated .ini states: an object a linked .ini draws goes to the file that binds the buffers -- given away
        #      here, adopted (with every section it reaches) there; the adopted sections' resources renamed <name>RemapRef.
        #      A drawn object is found by its hash AND index: one with no index row by nothing
        FRB.GraphVarApply([], lambda: [identity if any(key == K.MatchFirstIndex for key, _ in identity) else []
                                       for identity in (classifier.identityOf(obj, SOURCE) for obj in DRAWN)], "identities"),
        FRB.GraphVarApply(["identities"], lambda identities: {DRAWN[i] for i in iniFile.givenAway(identities, classifier.bindsPosition)},
                          "givenAway"),
        *[named("giveAway", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "givenAway", onlyWhenKey = obj)) for obj in DRAWN],
        FRB.GraphVarApply(["identities"], lambda identities: {DRAWN[i]: found for i, found, _ in iniFile.adoptions(
            identities, classifier.bindsPosition)}, "adoptions"),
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
        # a drawn object's texture recoloured by hash is bound ON the object (the skin has no counterpart of the texture's
        # hash to remap the override onto): per texture file of a drawn object, the lines binding what the override's
        # `this =` lines bind, at the file's register, each under its condition, the later keeping the last word
        FRB.GraphVarApply([ROWS], lambda rows: {(f.obj, f.reg): C.lastWord(
            [C.Row.conditioned(N.boundResource(r.value.strip()), r.condition) for r in C.rowsOf(rows, [f.texture], [K.This])], None, f.reg)
            for f in FILES if f.obj in DRAWN and f.reg.startswith("ps-t")}, "recolours"),

        # ---- her game files, then each rule
        named("everyFile", FRB.GraphVarApply([], lambda: list(FILES), "files")),
        # a file binding none of her mesh (icons, a watcher of her position, a recolour by texture hash) downloads nothing
        named("drawsMesh", FRB.GraphVarFilter("files", ["bindsMesh"], lambda f, mesh: mesh)),
        # a texture the mod recolours by hash is left to the game, where the remapped override replaces it -- a drawn
        # object's, bound on the object, still downloaded while some state binds no recolour
        named("notRecoloured", FRB.GraphVarFilter("files", [ROWS, "recolours"], lambda f, rows, recolours:
            not (recolours[(f.obj, f.reg)] and C.covers(recolours[(f.obj, f.reg)][:1])) if (f.obj, f.reg) in recolours
            else f.texture is None or not C.rowsOf(rows, [f.texture], [K.This]))),
        # an object the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards
        named("notUndrawn", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: not (f.obj in DRAWN
            and not C.rowsOf(rows, [f.obj])
            and bool(C.rowsOf(rows, [POSITION]))
            and bool(C.rowsOf(rows, [IB], [K.Handling], K.Skip))))),
        # a file whose buffers a linked .ini binds: only its own objects
        named("notSiblingSupplied", FRB.GraphVarFilter("files", [ROWS, "linkedBuffers"], lambda f, rows, linked: not linked
            or bool(C.rowsOf(rows, [POSITION]))
            or (f.obj not in (BLEND, POSITION, TEXCOORD) and bool(C.rowsOf(rows, [f.obj]))))),
        # where the mod binds her position, an object of a section no state draws in -- with no ib of its own, no draw, and
        # no game draw (her position bound and the game's draw not skipped) -- needs none of its files
        named("notUnneeded", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: f.obj not in DRAWN
            or not C.rowsOf(rows, [POSITION])
            or not C.rowsOf(rows, [f.obj])
            or L.sometimes(L.conditionOf(C.rowsOf(rows, [f.obj], [K.Ib]), z3)
                           | L.conditionOf(C.rowsOf(rows, [IB, f.obj], list(K.DrawCommands)), z3)
                           | (L.conditionOf(C.rowsOf(rows, [POSITION], [K.Vb0]), z3)
                              & ~L.conditionOf(C.rowsOf(rows, [IB, f.obj], [K.Handling], K.Skip), z3))))),
        # ...and its game ib only where some state draws without the mod's own: !ib && (draws || (vb0 && !skip))
        named("notUnneeded", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: f.obj not in DRAWN or f.reg != K.Ib
            or not C.rowsOf(rows, [POSITION])
            or not C.rowsOf(rows, [f.obj])
            or L.sometimes(~L.conditionOf(C.rowsOf(rows, [f.obj], [K.Ib]), z3)
                           & (L.conditionOf(C.rowsOf(rows, [IB, f.obj], list(K.DrawCommands)), z3)
                              | (L.conditionOf(C.rowsOf(rows, [POSITION], [K.Vb0]), z3)
                                 & ~L.conditionOf(C.rowsOf(rows, [IB, f.obj], [K.Handling], K.Skip), z3)))))),
        # the files of the objects the mod has sections of first, then the ones it has none of
        named("filledFirst", FRB.GraphVarApply(["files", ROWS], lambda files, rows: sorted(
            files, key = lambda f: not C.rowsOf(rows, [f.obj])), "files")),

        # ---- what is fetched: every file kept of an object the mod has sections of, downloads on; and the objects given a
        #      section carrying their identity and all their files
        FRB.GraphVarApply(["files", ROWS, "downloadsOn"], lambda files, rows, on: {(f.obj[1], f.reg) for f in files if on
            and C.rowsOf(rows, [f.obj])}, "fetched"),
        FRB.GraphVarApply(["files", ROWS, "downloadsOn"], lambda files, rows, on: {f.obj for f in files if on
            and not C.rowsOf(rows, [f.obj]) and classifier.identityOf(f.obj, SOURCE)}, "invented"),

        # ---- an invented section: the object's identity and its first file, each later texture or ib above them (the last
        #      first), each later buffer below with the keys after it
        *[named("invent", FRB.GraphCreate((0, *obj), z3 = z3, plainSections = lambda obj = obj: [(N.getTextureOverrideRemapFix(*obj, SOURCE),
              [(f.reg, RESOURCE[f.name]) for f in reversed(files[1:]) if f.perSection]
              + list(classifier.identityOf(obj, SOURCE)) + [(files[0].reg, RESOURCE[files[0].name])]
              + [line for f in files[1:] if not f.perSection for line in [(f.reg, RESOURCE[f.name]), *f.refKeys]])
              for files in [[f for f in FRB.EditScope.parseData().variables()["files"] if f.obj == obj]]],
              onlyWhen = "invented", onlyWhenKey = obj)) for obj in OBJS],

        # ---- each drawn object's recolours by hash at the top of its root sections -- a download, filled after them, goes
        #      above where some state binds none
        *[FRB.GraphVarApply(["recolours"], lambda recolours, obj = obj: C.templateOf(lines, z3) if (lines := [
              line for f in FILES if f.obj == obj and (f.obj, f.reg) in recolours for line in recolours[(f.obj, f.reg)]]) else None,
              "recoloured " + obj[1]) for obj in DRAWN],
        *[named("bindRecolours", FRB.GraphGroupEdit([{obj: [FRB.RegIfTemplateAdd(position = FRB.RegIfTemplateAdd.Position.Top,
                                                                                  templateVariable = "recoloured " + obj[1])]}]))
          for obj in DRAWN],

        # ---- each file referenced where the mod leaves it out. A drawn object's textures are ONE set (COVERS): a section
        #      binding any of them brings its own, one binding none gets all of them, in the order separate fills would
        #      leave them (the last first); a register the object's recolours bind is no cover -- those lines are the
        #      parser's. The set is the files kept, per mod, so its fill is made per mod
        FRB.GraphVarApply(["files", "fetched"], lambda files, fetched: {obj: members for obj in DRAWN for members in [
            [f for f in files if f.obj == obj and f.perSection and f.reg in COVERS and (obj[1], f.reg) in fetched]] if members},
            "textureSets"),
        named("fill", FRB.IterGraphGroupEdit(lambda group, groups: [FRB.GraphGroupEdit([{obj: [FRB.RegFillMissing(
              members[0].reg, [(f.reg, RESOURCE[f.name]) for f in reversed(members)], FRB.RegFillMissingMode.TopdownCover, True,
              coverOnlyUncovered = True, coverRegs = [reg for reg in COVERS if reg != members[0].reg and not variables["recolours"].get((obj, reg))])]
              for variables in [FRB.EditScope.parseData().variables()] for obj, members in variables["textureSets"].items()}])]
              if group == 0 and FRB.EditScope.parseData().variables()["textureSets"] else [])),
        #      ...and each other file at the top of each section (an ib) or on every part missing it (a buffer)
        *[named("fill", FRB.GraphGroupEdit([{f.obj: [
              FRB.RegFillMissing(f.reg, [(f.reg, RESOURCE[f.name])], FRB.RegFillMissingMode.TopdownCover, True, coverOnlyUncovered = True)
              if f.perSection else
              FRB.RegFillMissing(f.reg, [(f.reg, RESOURCE[f.name])] + list(f.refKeys), FRB.RegFillMissingMode.FillMissing, True,
                                 everyMissingPart = True)]}], onlyWhen = "fetched", onlyWhenKey = (f.obj[1], f.reg)))
          for f in FILES if not (f.obj in DRAWN and f.perSection and f.reg in COVERS)]])


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    Z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built (the compiled list's)
    fromVersion, toVersion = iniFile.fromVersion, iniFile.toVersion
    data = parser.parseData
    var = lambda name: data.variables()[name] if name in data.variables() else None
    ROWS = "fixRows"
    rows = lambda obj, key = None: FRB.GraphCollect.rowsOf(var(ROWS) or [], obj, key)

    # 1. each game file the parser referenced, declared once over every object naming it; then each resource an adopted
    #    section binds
    def declareDownloads():
        rowsByName = collections.defaultdict(list)
        for f in var("files") or []:
            rowsByName[f[NAME]].append(f)
        return [FRB.ResRegCollect(
                    srcRegs = {graph(f[OBJ]): f[REG] for f in fs},
                    resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name), {
                        RESOURCE[name]: FRB.FileDownloadCreate.File(
                            fs[0][RES_KEYS], FRB.DownloadTools.fixedFileName(PREFIX, fs[0][FILE], fs[0][EXT]),
                            FRB.DownloadTools.url("GI", FOLDER, VERSION, PREFIX, fs[0][FILE], fs[0][EXT]))})},
                    resPredicates = {graph(f[OBJ]): lambda reg, value, d, name = name: value.strip() == RESOURCE[name] for f in fs})
                for name, fs in rowsByName.items()] + \
               [FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                sectionsOf = lambda group, name = name, keys = keys: [FRB.SectionText(Z3, name).keys(keys).build()])
                for name, keys in var("adoptedRefs") or []]
    declare = onGroup0(declareDownloads)

    # the role of each binding the PARSER placed -- a game file it filled, or a recolour by texture hash it bound on the
    # object: not a file of the mod's, and read only where the object binds none of its own (TexRegLayout.readRows)
    placedRoles = lambda: {**{r.value.strip(): FRB.TexRegLayout.roleOf(obj[1]) or "" for obj in TEXTURES for r in rows(obj, K.This)},
                           **{RESOURCE[f[NAME]]: FRB.TexRegLayout.roleOf(f.texture[1]) or "" for f in var("files") or [] if f[TEX]}}
    ownCalls = lambda obj, path: any(r.value.strip().lower() == path.lower() for r in rows(obj, K.Run))

    def gate(step, onlyWhen, key):
        """'step' run only where 'key' is in the decision 'onlyWhen'"""
        step.onlyWhen, step.onlyWhenKey = onlyWhen, key
        return step

    # 2. what the mod writes for each of her objects, read before anything moves; and whether her face's diffuse sits
    #    where an older face has it (it then swaps with the 6.x face register)
    FACE_REG, FACE_LIGHT_MAP = FRB.GIMIFixer.faceDiffuseReg(), FRB.GIMIFixer.faceLightMapReg()

    SEE_THROUGH = "seeThrough"

    def seeThroughDraws():
        """per object, the mod's draws (``drawindexed`` values) its TexFx mask (the object's first file at ps-t69) marks
        see-through -- most of the range's vertices on a mask code of 1-254 at their first UV. Only where the object binds one
        ib and the mod one texcoord; a file that cannot be read marks nothing"""
        found = {}
        # the one value 'rs' all give (as the first writes it), or None
        oneValue = lambda rs: rs[0].value.strip() if rs and len({r.value.strip().lower() for r in rs}) == 1 else None
        texcoordValue = oneValue(rows(TEXCOORD, K.Vb1))
        if texcoordValue is None:
            return found
        texcoord = iniFile.resourcePath(texcoordValue, var("adoptedRefs") or [])
        strides = [v for k, v in iniFile.resourceKVPs(texcoordValue, var("adoptedRefs") or []) or [] if k.lower() == K.Stride]
        try:
            stride = int(strides[-1].strip()) if strides else 0
        except ValueError:
            stride = 0
        layout = FRB.GIMIClassicFixer.texcoordLayout(stride)
        if not texcoord or stride != (20 if len(layout) > 2 else 12):
            return found
        for obj in DRAWN:
            ibValue = oneValue(rows(obj, K.Ib))
            masks = [iniFile.resourcePath(r.value, var("adoptedRefs") or []) for r in rows(obj, K.PsT69)]
            mask = next((m for m in masks if m), None)
            if ibValue is None or ibValue.lower() == K.Null or not mask:
                continue
            try:
                ib = iniFile.resourcePath(ibValue, var("adoptedRefs") or [])
                width = FRB.IbFile.bytesPerIndexOf(iniFile.resourceKVPs(ibValue, var("adoptedRefs") or []) or [])
                maskFile = FRB.TextureFile(mask)
                maskFile.open()
                w, h = maskFile.width, maskFile.height
                uvs = FRB.TexcoordFile(texcoord, [FRB.BufElementType(semantic, fmt, FRB.VbFile.parseFormatName(fmt)) for semantic, fmt in layout])
                us, vs = uvs.column("TEXCOORD", 0), uvs.column("TEXCOORD", 1)
                coverage = FRB.DrawUVCoverage(FRB.IbFile(ib, width).getIndices(), us, vs, len(us))
                if not ib or w <= 0 or h <= 0:
                    continue
                for r in rows(obj, K.DrawIndexed):
                    numbered = FRB.IniParseData.drawRangeOf(r.value)
                    if numbered is None:
                        continue
                    count = coverage.count(numbered[1], numbered[0], w, h, lambda x, y: 1 <= maskFile.getPixel(x, y).red <= 254)
                    if count.vertices > 0 and count.matched * 2 > count.vertices:
                        found.setdefault(obj, set()).add(r.value.strip())
            except Exception:
                continue
        return found

    decisions = [FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, into = ROWS, withConditions = True),
                 apply([ROWS], lambda rs: FRB.GIMIFixer.faceMoves(rs or [], FACE, FACE_REG), "faceMoves"),
                 # the mod hides the game's face (`handling = skip` on its face section): a component moved only into the
                 # game's face stays where the mod put it
                 apply([ROWS], lambda rs: bool(FRB.GraphCollect.rowsOf(rs, FACE, K.Handling, K.Skip)), "skipsGameFace"),
                 # a file binding no blend of the mod's (eg. a side .ini naming nothing of the mod's main one: at most the
                 # game's, downloaded; or one naming a file not on disk) has none of her buffers to split, so it writes nothing
                 apply([ROWS, "adoptedRefs"], lambda rs, adopted: not any(
                     iniFile.resourceKVPs(r.value.strip(), adopted or []) is not None if iniFile.resourceKVPs(r.value.strip()) is None
                     else (blend := iniFile.resourcePath(r.value.strip())) is None or os.path.isfile(blend)
                     for r in rows(BLEND, K.Vb1)), "noBuffers"),
                 # an object the file draws in no state -- no section of its own here, or every ib null: nothing of it is remapped
                 apply([ROWS], lambda rs: {obj for obj in DRAWN if not rows(obj) or rows(obj, K.Ib) and
                                           all(r.value.strip().lower() == K.Null for r in rows(obj, K.Ib))} or set(), "undrawn"),
                 # the files each state of the mod draws with: its blend, its position and each drawn object's ib with its index
                 # width -- resources declared here, or in a linked .ini whose sections the parser adopted
                 apply([ROWS, "adoptedRefs"], lambda rs, adopted: [(
                     iniFile.resourcePath(C.valueUnder(rows(BLEND, K.Vb1), "", state, Z3), adopted or []),
                     iniFile.resourcePath(C.valueUnder(rows(POSITION, K.Vb0), "", state, Z3), adopted or []),
                     [(obj, ib, FRB.IbFile.bytesPerIndexOf(iniFile.resourceKVPs(value, adopted or []) or []))
                      for obj in DRAWN for value in [C.valueUnder(rows(obj, K.Ib), "", state, Z3)]
                      for ib in [iniFile.resourcePath(value, adopted or [])] if ib])
                     for state in C.states([rows(BLEND, K.Vb1), *[rows(obj, K.Ib) for obj in DRAWN]], Z3)], "stateFiles"),
                 # ...each state's split, read off those files before anything is collected; none for a state whose files are
                 # not all on disk (eg. a linked .ini's, from another folder)
                 apply(["stateFiles"], lambda states: [(ibs, FRB.VGComponentSplit.fromFiles(
                           blend, [ib for _, ib, _ in ibs], [specOf(c) for c in COMPONENTS], {ib: width for _, ib, width in ibs if width != 4},
                           position if position and os.path.isfile(position) else "")
                       if blend and os.path.isfile(blend) and all(os.path.isfile(ib) for _, ib, _ in ibs) else None)
                       for blend, position, ibs in states or []], "stateSplits"),
                 # ...and each component's objects it keeps no triangle of in any state (a state not split keeps every object it
                 # draws): its graphs leave their files (step 3)
                 apply(["stateSplits"], lambda splits: {c.name: set(DRAWN) - {
                           obj for ibs, split in splits or [] for (obj, _, _), n in
                           zip(ibs, split.split(c.name).stats.trianglesKept if split is not None else [1] * len(ibs)) if n > 0}
                       for c in COMPONENTS}, "unkept"),
                 *[apply(["unkept"], lambda u, c = c: (u or {}).get(c.name, set()), "unkept " + c.name) for c in COMPONENTS],
                 # a component none of whose objects the mod draws, or keeps a triangle of, draws nothing: the skin's own
                 # draw of it is hidden
                 apply([ROWS, "undrawn", "unkept"], lambda rs, undrawn, u: {c.modTypeName for c in COMPONENTS
                                                                             if not any(rows(obj) and obj not in undrawn and
                                                                                        obj not in (u or {}).get(c.name, ())
                                                                                        for obj in DRAWN)}
                       if any(rows(obj) for obj in DRAWN) else set(), "hidden"),
                 # each object's section on her own layout (the normal-map one) or the plain one, as TexRegLayout.readRows
                 # reads it; of the plain ones, those calling NNFix themselves and binding something at ps-t2, which the
                 # shift's light map is about to land on (ownCallPlain); and the ones of hers that call ORFix themselves,
                 # which keep it
                 apply([ROWS], lambda rs: {obj for obj in DRAWN if FRB.TexRegLayout.readRows(
                     rs or [], obj, FRB.TexRegLayout.registers(), False, placedRoles()).normalMap}, "normalLayout"),
                 apply([ROWS, "normalLayout"], lambda rs, normal: {obj for obj in DRAWN if rows(obj) and obj not in normal}, "plainLayout"),
                 apply([ROWS], lambda rs: {obj for obj in DRAWN if ownCalls(obj, K.NNFixPath) and not ownCalls(obj, K.ORFixPath)
                                           and rows(obj, "ps-t2")}, "ownCallPlain"),
                 apply([ROWS, "normalLayout"], lambda rs, normal: {obj for obj in DRAWN if not (obj in normal and any(
                     r.value.strip().lower() == K.ORFixPath.lower() for r in rows(obj, K.Run)))}, "callsLibrary"),
                 # the objects whose bound resources' NAMES can be believed: each binding then goes where its name says, in
                 # the layout the object reads as (a mod dumped from the game binds in the game's order)
                 apply([ROWS], lambda rs: {obj for obj in DRAWN if FRB.TexRegLayout.readRows(rs or [], obj, FRB.TexRegLayout.registers(), False).named},
                       "byName"),
                 *[apply(["byName", layout], lambda named, onLayout: set(named or ()) & set(onLayout or ()), "byName " + layout)
                   for layout in ("plainLayout", "normalLayout")],
                 # the mod's draws its TexFx mask marks see-through (step 5)
                 *([apply([ROWS], lambda rs: seeThroughDraws(), SEE_THROUGH)] if any(c.seeThrough > 0 for c in COMPONENTS) else []),
                 *[FRB.GraphFilter([graph(obj)], lambda section, part, i, obj = obj: obj not in (var("undrawn") or []))
                   for obj in DRAWN],
                 # ...and each recolour by texture hash's own section: the parser bound it on its object, and the skin has no
                 # counterpart of its hash
                 named("overrides", FRB.GraphFilter([graph(obj) for obj in TEXTURES], lambda *args: False, removeEmptied = True))]

    # 3. THE SPLIT: each of her objects onto the slot of every component drawing it, in its own .ini; her buffers, her
    #    vertex limit and her face onto each such component's own, in every .ini it draws in
    keepName = lambda name: name
    split = FRB.GraphGroupRemap({
        **{graph(obj): [(GROUP[obj], *SLOT(c, obj), keepName) for c in COMPONENTS] for obj in DRAWN},
        **{graph(obj): [(g, *own(c, obj), keepName) for c in COMPONENTS for g in groupsOf(c)] for obj in BUFFERS},
        graph(FACE): [(g, *own(c, FACE), keepName) for c in COMPONENTS if c.face for g in groupsOf(c)],
        # his side meshes stay where they are, carried onto the skin's in step 9
        **{graph(side): [(0, *side, keepName)] for side in SIDES}})

    # ...and each component's slot and copies gone from the file of each object it keeps no triangle of
    unkeptGraphs = [FRB.GraphFilter([(GROUP[obj], *SLOT(c, obj))] + [(GROUP[obj], *own(c, o)) for o in BUFFERS + ([FACE] if c.face else [])],
                                    lambda *args: False, removeEmptied = True, onlyWhen = "unkept " + c.name, onlyWhenKey = obj)
                    for c in COMPONENTS for obj in DRAWN]

    # ...and each binding of an object whose names can be believed (`byName`) put where its name says, in the layout it
    # reads as -- in the plain one its normal map dropped (the shift up gives it the flat one)
    L = FRB.TexRegLayout
    byNamePlain = [FRB.RegRemove(L.removeNormalMap(L.registers())), FRB.RegRemap(L.byName(L.fixLibraryRoles(False), L.registers()))]
    byNameNormal = [FRB.RegRemap(L.byName(L.fixLibraryRoles(True), L.registers()))]
    onEverySlot = lambda obj, regEdits: FRB.GraphGroupEdit([{SLOT(c, obj): regEdits for c in COMPONENTS} if g == GROUP[obj] else {}
                                                            for g in range(GROUPS)])
    byName = [step for obj in DRAWN for step in (gate(onEverySlot(obj, byNamePlain), "byName plainLayout", obj),
                                                 gate(onEverySlot(obj, byNameNormal), "byName normalLayout", obj))]

    # 4. each slot onto the layout it reads: a section still on the plain layout, on a slot reading a normal map, has each
    #    texture up a slot (the diffuse also at ps-t0, for the normal map to replace) and the flat normal map at ps-t0; a
    #    section on her normal-map layout, on a PLAIN slot, has its normal map dropped and the other two down a slot; and
    #    either way the mod's TexFx calls onto the variant the slot reads
    perObj = lambda obj, perSlot: FRB.GraphGroupEdit([perSlot if g == GROUP[obj] else {} for g in range(GROUPS)])

    # ...her light map bands first, on each slot reading a normal map, gated by the diffuse beside it -- read where the
    # section has them: the plain layout's registers, or her own normal-map layout's
    def bands(obj, normalLayout):
        group, roles = GROUP[obj], FRB.TexRegLayout.fixLibraryRoles(normalLayout)
        slots = [(group, *SLOT(c, obj)) for c in COMPONENTS if c.normalMap]    # one texture, edited ONCE
        diffuse, lightMap = (group, "", obj[1] + "DiffuseGuide"), (group, "", obj[1] + "LightMapBands")
        band = FRB.CppMaterialBandRemapFilter(BANDS, passUnguided = False)    # a gate with no diffuse to read stays shut
        editor = FRB.TexEditor(filters = [band], compress = False, mipmaps = True)    # the alpha is a band SELECTOR: never BC7
        # the light map first: a collect's groups start from its first type, and the diffuse is optional (no diffuse,
        # and the ungated moves still apply)
        step = FRB.ResGroupCollect(["bands"], {lightMap: {slot: roles.lightMap for slot in slots}, diffuse: {slot: roles.diffuse for slot in slots}},
            {lightMap: {"bands": FRB.TexReplace((group, "", obj[1] + "RemapTexLightMap"), editor, "resourceRemapTexEdit",
                                                resSubType = "LightMap", modObj = obj[1])},
             diffuse: {"bands": FRB.ResIdentity(diffuse, resType = "diffuse")}},
            {"bands": lambda query, isBuilt: FRB.TexGuideGroupResource(obj[1] + "Bands", "diffuse", [band], isBuilt)},
            optionalResTypes = [diffuse], inputResTypes = [diffuse], perFileResTypes = [lightMap], id = 0)
        return gate(step, "normalLayout" if normalLayout else "plainLayout", obj)

    texEdits = [bands(obj, normalLayout) for obj in BAND_OBJS for normalLayout in (False, True)]
    up = [FRB.RegRemap({"ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})]
    # (down: the normal-map layout moved by position onto the plain one)
    shiftDown = FRB.TexRegLayout.shift(FRB.TexRegLayout.fixLibraryRoles(True), FRB.TexRegLayout.fixLibraryRoles(False))
    down = [FRB.RegRemove({reg: None for reg in shiftDown.removed}), FRB.RegRemap({src: [dst] for src, dst in shiftDown.moves})]
    onSlots = lambda obj, normalMap, regEdits: {SLOT(c, obj): regEdits for c in COMPONENTS if c.normalMap == normalMap}
    # a section on the normal-map layout binding no normal map of its own, on a slot reading one, gets the flat one there:
    # a marker filled where ps-t0 is missing, and only the marker collected (a normal map of the mod's own is never replaced)
    FLAT_MARKER = "RemapFlatNormalMap"
    markMissing = [FRB.RegFillMissing("ps-t0", [("ps-t0", FLAT_MARKER)], FRB.RegFillMissingMode.TopdownCover, coverOnlyUncovered = True)]
    flatNormalMap = lambda c, obj, **onlyMarker: FRB.ResRegCollect(srcRegs = {(GROUP[obj], *SLOT(c, obj)): "ps-t0"}, resEdits = {c.name: FRB.TexCreate(
        (0, c.name, "NormalMapRemapTex"), "NormalMap", FRB.CppTexCreator(1024, 1024, FLAT_NORMAL, mipmaps = True))}, **onlyMarker)
    layoutSteps = []
    for obj in DRAWN:
        plain = lambda step, obj = obj: gate(step, "plainLayout", obj)
        normal = lambda step, obj = obj: gate(step, "normalLayout", obj)
        # the mod's own ps-t2 off a section ownCallPlain names, before the shift puts the light map there
        layoutSteps += [named("ownCallPlain", gate(perObj(obj, onSlots(obj, True, [FRB.RegRemove({"ps-t2": None})])), "ownCallPlain", obj))]
        layoutSteps += [named("shift", plain(perObj(obj, onSlots(obj, True, up)))),
                        named("shift", normal(perObj(obj, onSlots(obj, False, down)))),
                        *[named("normalMap", plain(flatNormalMap(c, obj))) for c in COMPONENTS if c.normalMap],
                        named("normalMap", normal(perObj(obj, onSlots(obj, True, markMissing)))),
                        *[named("normalMap", normal(flatNormalMap(c, obj, resPredicates = {(GROUP[obj], *SLOT(c, obj)):
                                                                                           lambda key, val, data: val.strip() == FLAT_MARKER})))
                          for c in COMPONENTS if c.normalMap],
                        named("texFxLayout", plain(perObj(obj, onSlots(obj, True, FRB.TexFxLayout.switches(True))))),
                        named("texFxLayout", normal(perObj(obj, onSlots(obj, False, FRB.TexFxLayout.switches(False)))))]

    # ...and the mod's TexFx lines off each slot whose shader TexFx does not serve: its calls, and the mask and pattern they
    # read at ps-t69 / ps-t70
    dropTexFx = everyGroup({slot: [FRB.RegRemove({K.PsT69: None, K.PsT70: None, K.Run: lambda _i, val: FRB.TexFxLayout.isCall(val)})]
                            for c in COMPONENTS if c.dropTexFx for slot in SLOTS(c)})

    # 5. THE BUFFERS SPLIT, one set per state of the mod's toggles: per component, the mod's blend, texcoord, position
    #    (but where the component draws every vertex) and each object's ib, written for that component alone. The split
    #    reads every object's ib of the state -- a component keeps the vertices of all its triangles
    def specOf(c, objsOfState = ()):
        """the component's bones; for one drawing every vertex, its own bones mapped back as well (the reverse row). With
        the objects of a state (by the position of their ibs), its mirrored inner layer"""
        rows = c.name if c.vgComponent is None else c.vgComponent        # the component its vertex group rows name
        forward = CHAR.getVGRemap(TARGET, fromVersion, toVersion, "", rows)
        reverse = CHAR.vgRemaps.get([TARGET, rows, SOURCE, ""], [None, None], False) if c.negativeIndex else None
        secondary = {} if reverse is None else \
                    {source: bone for bone, source in reversed(list(reverse.remap.items())) if source not in forward.remap}
        # ...its stand-ins for groups its row does not map, its overlap band and its shared groups
        secondary.update({source: bone for source, bone in c.standIns.items() if source not in forward.remap and source not in secondary})
        return FRB.VGComponentSpec(c.name, forward, secondary = secondary, negativeIndex = c.negativeIndex, overlapRings = c.overlapRings,
                                   splitGroups = c.splitGroups,
                                   mirroredIbs = [i for i, o in enumerate(objsOfState) if o[1] in c.mirroredObjs],
                                   mirrorBackedReach = c.mirrorBackedReach if c.mirroredObjs else 0.0)

    def splitOf(c, obj):
        """the component's buffers in the .ini of one of her objects: that file's own copy of each (a member read from
        several sections would be collected once per combination of them)"""
        g = GROUP[obj]
        kinds = [(BLEND, K.Vb1, "blend"), (TEXCOORD, K.Vb1, "texcoord")] + ([] if c.negativeIndex else [(POSITION, K.Vb0, "position")])
        srcRegs, resEdits = {}, {}
        for shared, reg, kind in kinds:
            rt = (g, c.name, "Remap" + kind.capitalize())
            srcRegs[rt] = {(g, *own(c, shared)): reg}
            # named after the component: two draw one object's file; the texcoord at the component's width
            resEdits[rt] = {c.name: FRB.BufReplace(rt, kind, c.name, extraKVPs = [(K.Stride, str(c.texcoordStride))] if kind == "texcoord" else [])}
        rt = (g, c.name, obj[1] + "RemapIB")
        srcRegs[rt] = {(g, *SLOT(c, obj)): K.Ib}
        # the split ib is written 32-bit, whatever width the mod's was (a 16-bit ib's section says otherwise)
        resEdits[rt] = {c.name: FRB.BufReplace(rt, "ib", c.name + obj[1].capitalize(), extraKVPs = [(K.Format, K.FormatR32UInt)], filePerSection = True)}
        def build(query, isBuilt):
            # this state's ibs: each drawn object's, with its index width
            local = None if query is None else FRB.ResGroupCollect.combineQueries(query, FRB.Z3Predicate.trueValue(Z3), Z3)
            ibs = [(obj, ib, FRB.IbFile.bytesPerIndexOf(iniFile.resourceKVPs(value, var("adoptedRefs") or []) or []))
                   for obj in DRAWN for value in [C.valueUnder(rows(obj, K.Ib), "", local, Z3)]
                   for ib in [iniFile.resourcePath(value, var("adoptedRefs") or [])] if ib]
            # every component's mirrored inner layer, by the position of its objects in this state's ibs (each component's
            # split reads every spec)
            objsOfState = [obj for obj, _, _ in ibs]
            specs = [specOf(other, objsOfState) for other in COMPONENTS]
            # its position moved by its offset (not one moved only into the game's face, where the mod hides that face)
            offset = c.offset if c.offset is not None and not (c.offset.onlyWithGameFace and var("skipsGameFace")) else None
            position = None if offset is None else \
                lambda line, o = offset: FRB.VGComponentSplit.offsetPositionLine(line, o.offset, o.fade)
            return FRB.VGSplitGroupResource(SOURCE + TARGET + c.name + obj[1].capitalize() + "Buffers", component = c.name, specs = specs,
                                            ibPaths = [ib for _, ib, _ in ibs], isBuilt = isBuilt, texcoordLineEdit = RESIZED(c.texcoordStride),
                                            positionLineEdit = position,
                                            ibBytesPerIndex = {ib: width for _, ib, width in ibs if width != 4},
                                            pushAway = c.pushAway,
                                            mirrorLineEdit = (lambda line, o = c.mirrorOffset: FRB.VGComponentSplit.mirrorPositionLine(line, o)) if c.mirroredObjs else None,
                                            mirrorOffset = c.mirrorOffset if c.mirroredObjs else 0.0)
        return FRB.ResGroupCollect([c.name], srcRegs, resEdits, {c.name: build}, id = 0)

    # ...and how many vertices each component keeps (the largest state's), read off the groups step 5 registered
    counts = [step for c in COMPONENTS for step in (
              apply([], lambda c = c: FRB.VGSplitGroupResource.keptVertices(iniFile, c.name), "kept " + c.name),
              apply(["kept " + c.name], lambda n: None if n is None else f"{n},0", "draw " + c.name))]

    # ...and each numbered draw of the mod's (`drawindexed = <count>, <first>, <base>`, eg. a toggled part) moved onto the
    # component's split index buffer of the state it draws in (`local`): it keeps only some of the object's triangles, and in
    # a merged master each variant's own
    drawRanges = FRB.GraphGroupEdit([{SLOT(c, obj): [FRB.RegBranchAdd(lambda query, part, c = c, obj = obj:
        None if part.part is None or not part.part.getVals(K.DrawIndexed) else
        (f"{part.sectionName};{part.part.id}", [], [], [], [(K.DrawIndexed, [
            FRB.VGSplitGroupResource.remapDrawRange(iniFile, c.name, iniFile.resourcePath(C.valueUnder(rows(obj, K.Ib), "", local, Z3), var("adoptedRefs") or []) or "", old.strip())
            for local in [FRB.ResGroupCollect.combineQueries(query, FRB.Z3Predicate.trueValue(Z3), Z3)]
            for old in part.part.getVals(K.DrawIndexed)])]))] for c in COMPONENTS} for obj in DRAWN])

    # ...the see-through ones (`seeThrough`) first, each drawn by a `run =` of its own CustomShader in place, named after the
    # component and the remapped range
    def seeThroughShader(c, remapped):
        suffix = ""
        for ch in remapped:
            if ch.isdigit():
                suffix += ch
            elif ch == "," and suffix and suffix[-1] != "_":
                suffix += "_"
        return K.CustomShader + c.modTypeName + K.Remap + "SeeThrough" + suffix

    def reroute(c, obj):
        def adder(key, value):
            draws = (var(SEE_THROUGH) or {}).get(obj, set())
            return [(K.Run, seeThroughShader(c, FRB.VGSplitGroupResource.remapDrawRange(iniFile, c.name, iniFile.resourcePath(C.valueUnder(rows(obj, K.Ib), "", None, Z3), var("adoptedRefs") or []) or "", value.strip())))] if value.strip() in draws else None
        return FRB.RegAnchorAdd([K.DrawIndexed], adder, FRB.RegAnchorAdd.Placement.Replace)
    seeThrough = [FRB.GraphGroupEdit([{SLOT(c, obj): [reroute(c, obj)]} if g == GROUP[obj] else {} for g in range(GROUPS)])
                  for c in COMPONENTS if c.seeThrough > 0 for obj in DRAWN]

    # ...and each see-through draw's CustomShader, in the .ini of the object it draws: the remapped range blended into the
    # colour target by the component's seeThrough, every other target left as it was under the part
    def seeThroughSections(obj):
        sections, written = [], set()
        draws = (var(SEE_THROUGH) or {}).get(obj)
        if draws is None:
            return sections
        for c in COMPONENTS:
            if c.seeThrough <= 0:
                continue
            for value in sorted(draws):
                remapped = FRB.VGSplitGroupResource.remapDrawRange(iniFile, c.name, iniFile.resourcePath(C.valueUnder(rows(obj, K.Ib), "", None, Z3), var("adoptedRefs") or []) or "", value)
                name = seeThroughShader(c, remapped)
                if name in written:
                    continue
                written.add(name)
                sections.append((name, [(f"{K.BlendState}[{t}]", K.BlendByFactor if str(t) == K.GIMIColourTarget else K.BlendKeepTarget)
                                        for t in range(8)] +
                                       [(f"{K.BlendFactor}[{ch}]", f"{c.seeThrough:.6f}") for ch in range(4)] +
                                       [(K.DrawIndexed, remapped)]))
        return sections
    seeThroughShaders = [FRB.GraphCreate((GROUP[obj], "", SEE_THROUGH + "Shaders"), z3 = Z3, plainSections = lambda obj = obj: seeThroughSections(obj))
                         for obj in DRAWN] if any(c.seeThrough > 0 for c in COMPONENTS) else []

    # 6. each slot's index the skin's, written only in the window of her object it came from
    window = FRB.GIMIObjPartFilter(CHAR.hashes, CHAR.indices, {"ib"}, fromVersion)
    firstIndex = FRB.GraphGroupEdit(
        [{SLOT(c, obj): [FRB.RegNewVals({K.MatchFirstIndex: INDEX(c, obj)})] for c in COMPONENTS} for obj in DRAWN],
        trackKeys = True,
        keysToTrack = [{SLOT(c, obj): window.keysToTrack() for c in COMPONENTS} for obj in DRAWN],
        keyFilters = [{SLOT(c, obj): window.filter(obj) for c in COMPONENTS} for obj in DRAWN])

    # ...and each slot binding only the texture registers the skin's slot reads, each once
    trim = everyGroup({slot: [FRB.RegRestrict(c.registers, isTextureRegister)] for c in COMPONENTS for slot in SLOTS(c)})

    # 7. THE DRAWS: each slot drawn where it draws nothing itself, the ib section's draw off, the blend skinning the
    #    component's kept vertices, the vertex limit raised to them
    BOTTOM = FRB.RegFillMissingMode.BottomCover
    draws = everyGroup({k: v for c in COMPONENTS for k, v in {
        **{slot: [FRB.RegFillMissing(K.DrawIndexed, "auto", fillMode = BOTTOM, skipWhen = (K.Handling, K.Skip))] for slot in SLOTS(c)},
        own(c, IB): [FRB.RegRemove({K.DrawIndexed: None})],
        own(c, BLEND): [FRB.RegNewVals({}, fromVariables = {K.Draw: "draw " + c.name}),
                        FRB.RegFillMissing(K.Handling, K.Skip, fillMode = BOTTOM),
                        FRB.RegFillMissing(K.Draw, "", fillMode = BOTTOM, valueVariable = "draw " + c.name)],
        own(c, OTHER): [FRB.RegNewVals({K.OverrideByteStride: "40"}, fromVariables = {K.OverrideVertexCount: "kept " + c.name}),
                        FRB.RegFillMissing(K.OverrideByteStride, "40", fillMode = BOTTOM),
                        FRB.RegFillMissing(K.OverrideVertexCount, "", fillMode = BOTTOM, valueVariable = "kept " + c.name)]}.items()})

    # 8. the fix libraries: GIMI's old reflection keys go; ORFix or NNFix (what the slot reads) once on each path before its
    #    draw, the mod's own calls removed -- but a section on her own layout that calls ORFix itself keeps it on a slot
    #    reading a normal map. The face takes none
    isFixCall = FRB.GIMIFixer.isFixLibraryCall
    removeCall = lambda: [FRB.RegRemove({K.Run: lambda _i, val: isFixCall(val)})]
    addCall = lambda c: [FRB.RegDelimitedAdd([(K.Run, FIX_PATH(c))], {K.DrawIndexed: []}, mode = FRB.RegDelimitedAddMode.PerPath)]
    reflectionKeys = everyGroup({slot: [FRB.RegRemove({key: None for key in FRB.GIMIFixer.reflectionKeys()})] for c in COMPONENTS for slot in SLOTS(c)})
    removeFixCalls, fixCalls = [everyGroup({own(c, FACE): removeCall() for c in COMPONENTS if c.face})], []
    for obj in DRAWN:
        calls = lambda step, obj = obj: gate(step, "callsLibrary", obj)
        removeFixCalls += [perObj(obj, {SLOT(c, obj): removeCall() for c in COMPONENTS if not c.normalMap}),
                           calls(perObj(obj, {SLOT(c, obj): removeCall() for c in COMPONENTS if c.normalMap}))]
        fixCalls += [perObj(obj, {SLOT(c, obj): addCall(c) for c in COMPONENTS if not c.normalMap}),
                     calls(perObj(obj, {SLOT(c, obj): addCall(c) for c in COMPONENTS if c.normalMap}))]

    # 9. every hash the skin's (each component's under its own name), every section its remap name
    remap = lambda c, notFound: FRB.RegAssetRemap({K.Hash: (CHAR.hashes, notFound)}, c.modTypeName, SOURCE, fromVersion, toVersion)
    remapHashes = everyGroup({**{k: v for c in COMPONENTS for k, v in {
        **{own(c, obj): [remap(c, K.HashNotFound)] for obj in BUFFERS}, **{slot: [remap(c, K.HashNotFound)] for slot in SLOTS(c)},
        **({own(c, FACE): [remap(c, None)]} if c.face else {})}.items()},
        # ...and each side mesh onto the skin's own, under the skin's name
        **{side: [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, None)}, TARGET, SOURCE, fromVersion, toVersion)] for side in SIDES}})
    rename = lambda name, c: [FRB.GraphRename(lambda section: name(section, c.modTypeName))]
    renames = everyGroup({**{k: v for c in COMPONENTS for k, v in {
        own(c, IB): rename(N.getRemapIbName, c), own(c, BLEND): rename(N.getRemapBlendName, c),
        **{obj: rename(N.getRemapFixName, c) for obj in [*SLOTS(c), own(c, POSITION), own(c, TEXCOORD), own(c, OTHER)] + ([own(c, FACE)] if c.face else [])}}.items()},
        **{side: [FRB.GraphRename(lambda section: N.getRemapFixName(section, TARGET))] for side in SIDES}})

    # 10. the face's diffuse onto the 6.x register where `faceMoves` says it sits on the older one
    faceSwap = FRB.GraphGroupEdit([{own(c, FACE): [FRB.RegRemap({FACE_LIGHT_MAP: [FACE_REG], FACE_REG: [FACE_LIGHT_MAP]})] for c in COMPONENTS if c.face}],
                                  everyGroup = True, onlyWhen = "faceMoves")

    # 11. the skin's own draw of each component the mod draws nothing onto, skipped
    def hideSections():
        if var("noBuffers"):
            return []
        hashOf = lambda c: CHAR.hashes.get([c.modTypeName, "ib"], toVersion, False)
        return [FRB.SectionText(Z3, "TextureOverride" + c.modTypeName + "IB" + K.Remap + "Hide").keys(
                    [(K.Hash, hashOf(c)), (K.Handling, K.Skip)]).build()
                for c in [*COMPONENTS, *[Component(name, name, *[None] * (len(Component._fields) - 2)) for name in HIDDEN]]
                if (c.modTypeName in (var("hidden") or ()) or c.modTypeName in HIDDEN) and hashOf(c)] + \
               [FRB.SectionText(Z3, "TextureOverride" + name + index + K.Remap + "TexFxGuard").keys(
                    FRB.GIMIFixer.texFxGuardKeys(hashOf(Component(name, name, *[None] * (len(Component._fields) - 2))), index)).build()
                for name, indices in GUARDED.items() if FRB.TexFxLayout.calledIn(iniFile) and hashOf(Component(name, name, *[None] * (len(Component._fields) - 2)))
                for index in indices]
    hide = FRB.GraphCreate((0, "", "hidden"), z3 = Z3, sectionsOf = lambda group: hideSections() if group == 0 else [])

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = [
        *decisions, named("writeNothing", FRB.GraphGroupRemove(onlyWhen = "noBuffers")),                 # 2: before anything is built for the file
        named("declareDownloads", declare),                                                             # 1
        named("split", split), *named("unkept", unkeptGraphs), *named("byName", byName),              # 3
        *named("texEdits", texEdits), *layoutSteps, named("dropTexFx", dropTexFx),                       # 4
        *named("bufferSplit", [splitOf(c, obj) for c in COMPONENTS for obj in DRAWN]), *counts,          # 5
        *named("seeThrough", seeThrough), named("drawRanges", drawRanges), *named("seeThroughShaders", seeThroughShaders),
        named("trim", trim), named("firstIndex", firstIndex), named("draws", draws),                     # 6, 7
        named("reflectionKeys", reflectionKeys), *named("removeFixCalls", removeFixCalls), *named("fixCalls", fixCalls),  # 8
        named("remapHashes", remapHashes), named("renames", renames), named("faceSwap", faceSwap),     # 9, 10
        named("hide", hide),
        # and the copy .ini of an object the mod hides in every state goes (from the last copy down: the indices stay)
        *named("undrawnCopies", [FRB.GraphGroupRemove([GROUP[obj]], onlyWhen = "undrawn", onlyWhenKey = obj)
                                 for obj in sorted(DRAWN, key = lambda o: -GROUP[o]) if GROUP[obj] > 0])],                                                                           # 11
        modsToFix = [toModName])
    fixer.copyPreamble = FRB.IniComments.GIMIObjMergerPreamble
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from SOURCE to TARGET with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {CHAR.modTypeId}, toModTypeIds = {MOD_TYPES[TARGET].modTypeId})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
