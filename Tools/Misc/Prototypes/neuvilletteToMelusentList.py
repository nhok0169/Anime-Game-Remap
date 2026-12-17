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
#   * his main-mesh vertex group rows name the skin's component "" (vgComponent)
#   * his dress also drawn mirrored behind itself (single-layer cloth the skin's dress shader lights from inside)
#   * the mod's TexFx lines off the main mesh's slots (its shaders do not serve them), and each draw its TexFx mask marks
#     see-through blended instead, through a CustomShader of its own
#   * his coat panels shared between the pelvis and the thighs, his side flaps pushed off the thighs, his eyes moved into
#     the GAME's face sockets (but not where the mod hides that face)
#   * his face and head-upper meshes (side meshes) carried onto the skin's
#
# Its data is the two compiled rows, written out: his parse row (NeuvilletteParser.cpp, a GIMIClassicParser.Table: his game
# files) and the pair's fix row (NeuvilletteFixer.cpp, a GIMIClassicFixer.Table: the skin's components and the edits)
#
#   py -3 neuvilletteToMelusentList.py <mod folder>   fixes the folder with this parser and fixer
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/neuvilletteToMelusentList.py <mod folder> ... --processes
#                                                       compares it with the compiled fix
#


import os
import re
import sys

import FixRaidenBoss2 as FRB


K, N, L, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.LogicTools, FRB.GraphCollect
P, F = FRB.GIMIClassicParser, FRB.GIMIClassicFixer
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's (a decision is named after its variable)
ROWS = FRB.IniParseRows.Objs

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Neuvillette", "NeuvilletteMelusent"
FRB.CppGlobalModTypes.registerAll()
MOD_TYPES = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
CHAR = MOD_TYPES[SOURCE]

# his parse row: his game files, published under GI/Neuvillette/4_0 -- his head and dress on the plain layout (diffuse /
# light map at ps-t0 / ps-t1), his body on the normal-map one (normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2);
# his mods do not agree on a layout, so a section binding ANY of ps-t0 / ps-t1 / ps-t2 brings its own texture set, and one
# binding none gets all of his (coverRegs); no face (the face meshes are the skin's too); his face and head-upper meshes
# carried onto the skin's
SOURCE_TABLE = P.Table(CHAR.modTypeId, SOURCE, "4_0", SOURCE, ["head", "body", "dress"], 20,
    objRegs = [P.ObjRegs("head", "ps-t0", "ps-t1", "", ["ps-t0", "ps-t1", "ps-t2"]),
               P.ObjRegs("body", "ps-t1", "ps-t2", "ps-t0", ["ps-t0", "ps-t1", "ps-t2"]),
               P.ObjRegs("dress", "ps-t0", "ps-t1", "", ["ps-t0", "ps-t1", "ps-t2"])],
    face = False,
    bindRecolours = True,
    sideMeshes = ["ib_face", "ib_headupper"])

# the pair's fix row: his head, body and dress split onto the skin's components, each drawing the mod through one slot --
# every object of his it keeps a triangle of (the split decides, step 2). The main mesh (its files
# NeuvilletteMelusentHead.ib, ...; its vertex group rows name the component "") draws his head, his body and his dress each
# through the slot shading the same kind of part. TexFx does not serve its shaders (Neuvillette8's sheer shirt vanished),
# so its see-through draws are blended at 0.9. His dress is single-layer cloth the skin's Dress shader lights from inside:
# drawn mirrored too. His front coat panels share the pelvis (0) and the thighs (23 / 43), and his side flaps are pushed
# 4 cm off the thighs. The Coat and Bang draw on the normal-map layout like the main mesh; his eyes go to the skin's Eye,
# plain, 1.24 cm lower -- only into the game's face (NeuvilletteFixer.cpp has the measurements)
TABLE = F.Table(
    splitObjs = ["head", "body", "dress"],
    splitInto = [
        F.SplitComponent("Main", "NeuvilletteMelusentMain", "Head", "0", normalMap = True, face = True, texcoordStride = 12,
                         registers = ["ps-t0", "ps-t1", "ps-t2"], objSlots = {"body": ("Head", "46620"), "dress": ("Head", "71025")},
                         pushAway = [FRB.VGPushAway([40, 41, 42], (0.061, 0.596, -0.010), 0.04, 1),
                                     FRB.VGPushAway([32, 33, 34], (-0.061, 0.596, -0.010), 0.04, -1)],
                         splitGroups = {49: [(0, 0.75), (23, 0.25)], 50: [(0, 0.5), (23, 0.5)], 51: [(0, 0.25), (23, 0.75)],
                                        53: [(0, 0.75), (43, 0.25)], 54: [(0, 0.5), (43, 0.5)], 55: [(0, 0.25), (43, 0.75)]},
                         vgComponent = "", mirroredObjs = ["dress"], dropTexFx = True, seeThrough = 0.9),
        F.SplitComponent("Coat", "NeuvilletteMelusentCoat", "A", "0", normalMap = True, texcoordStride = 12, registers = ["ps-t0", "ps-t1", "ps-t2"]),
        F.SplitComponent("Bang", "NeuvilletteMelusentBang", "A", "0", normalMap = True, texcoordStride = 12, registers = ["ps-t0", "ps-t1", "ps-t2"]),
        F.SplitComponent("Eye", "NeuvilletteMelusentEye", "A", "0", texcoordStride = 12, registers = ["ps-t0", "ps-t1"],
                         offset = F.Offset((0.0, -0.01237, -0.00021), (0.0, 0.0), True))],
    # his light map bands: none (his white mods render right on the skin's legend as they are)
    # each texcoord line as the skin's own: at the component's width, the vertex colour's G and B at 128, the second UV set
    # zeroed -- whatever the mod carried
    splitTexcoordLine = lambda line: FRB.VGComponentSplit.fitTexcoordLine(line, 0, True, True),
    # the normal map a plain section reading one gets: BLUE = 0, which this skin's shaders read as a glitter mask
    flatNormalMap = FRB.CppColour(55, 55, 0, 255),
    # his side meshes: a mod's section on his face or head-upper mesh carried onto the skin's (a mod hiding them by hash)
    sideMeshes = ["ib_face", "ib_headupper"],
    copyPreamble = FRB.IniComments.GIMIObjMergerPreamble,
    # nothing of the skin hidden as a whole: the split hides what no component draws (step 11)
    hiddenObjs = []
    # (left at the table's defaults: nothing of the skin's hidden but what no component draws (the Coat: his whole outfit is on
    # the main mesh), no TexFx guards, no diffuse edits, every slot section drawn where the mod's own draws do not skip it)
    )
COMPONENTS = TABLE.splitInto


# ============================================================================================ what the data implies

DRAWN = [("", obj) for obj in TABLE.splitObjs]
IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = SHARED = [("", obj) for obj in FRB.GIMISteps.SharedObjs]
SIDES = [("", side) for side in TABLE.sideMeshes]  # his side meshes: a mod's section on one carried onto the skin's
MESH = DRAWN + [IB, BLEND, POSITION, TEXCOORD]  # every object of his mesh a file may bind
HASH_OBJECTS = {**{key: ("", kind) for key, kind in FRB.GIMIParser.hashObjects()}, FRB.GIMIParser.faceDiffuseHashKey(): FACE}
TEXTURES = sorted(obj for key, obj in FRB.GIMISectionClassifier.buildDefaultClassifier(CHAR).hashKeyOnlyToModObj.items()
                  if key.startswith("tex_") and key not in HASH_OBJECTS)
OBJS = DRAWN + SHARED + TEXTURES + SIDES
BUFFERS = [IB, BLEND, POSITION, TEXCOORD, OTHER]
FILES = P.files(SOURCE_TABLE)
FIX_ROWS = "fixRows"  # what the mod writes for each of his objects, as the fixer reads it

# each of his objects in an .ini of its own, in draw order; a component's slot and buffers in every .ini it draws in
GROUP = {obj: i for i, obj in enumerate(DRAWN)}
SLOT = {(c.name, obj): (c.name, c.objSlots.get(obj[1], (c.slot,))[0]) for c in COMPONENTS for obj in DRAWN}  # the slot a component draws an object through
INDEX = {(c.name, obj): c.objSlots.get(obj[1], (c.slot, c.index))[1] for c in COMPONENTS for obj in DRAWN}  # ...and its match_first_index
SLOTS = {c.name: list(dict.fromkeys(SLOT[c.name, obj] for obj in DRAWN)) for c in COMPONENTS}  # every slot a component draws through
# the buffers split per component: each one's shared object, the register binding it, and its kind
BUFFER_KINDS = [(BLEND, K.Vb1, "blend"), (TEXCOORD, K.Vb1, "texcoord"), (POSITION, K.Vb0, "position")]
# a section on the normal-map layout onto a slot reading none: its normal map dropped, the other two down a slot
SHIFT_DOWN = FRB.TexRegLayout.shift(FRB.TexRegLayout.fixLibraryRoles(True), FRB.TexRegLayout.fixLibraryRoles(False))
FLAT_MARKER = "RemapFlatNormalMap"  # where the flat normal map goes on a section binding none of its own


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx  # the file's own context, where every condition of its sections is built
    classifier = FRB.GIMISectionClassifier.buildDefaultClassifier(CHAR, iniFile.fromVersion)
    # his side meshes: unskinned draws of no mod object, by their hash types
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
        FRB.GraphVarApply([], lambda: classifier.linkedBindsPosition(iniFile), "linkedBuffers"),   # a linked .ini binds his buffers
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, MESH, FRB.GIMIParser.meshKeys())), "bindsMesh"),
        # a drawn object's texture recoloured by hash is bound ON the object (the skin has no counterpart of the texture's
        # hash to remap the override onto): per texture file of a drawn object, the lines binding what the override's
        # `this =` lines bind, at the file's register, each under its condition, the later keeping the last word
        FRB.GraphVarApply([ROWS], lambda rows: {((f.component, f.obj), f.reg): C.lastWord(
            [C.Row.conditioned(N.boundResource(r.value.strip()), r.condition) for r in C.rowsOf(rows, [f.texture], [K.This])], None, f.reg)
            for f in FILES if (f.component, f.obj) in DRAWN and f.reg.startswith("ps-t")}, "recolours"),

        # ---- his game files, then each rule
        named("everyFile", FRB.GraphVarApply([], lambda: list(FILES), "files")),
        # a file binding none of his mesh (icons, a watcher of his position, a recolour by texture hash) downloads nothing
        named("drawsMesh", FRB.GraphVarFilter("files", ["bindsMesh"], lambda f, mesh: mesh)),
        # a texture the mod recolours by hash is left to the game, where the remapped override replaces it -- a drawn
        # object's, bound on the object, still downloaded while some state binds no recolour
        named("notRecoloured", FRB.GraphVarFilter("files", [ROWS, "recolours"], lambda f, rows, recolours:
            not (recolours[((f.component, f.obj), f.reg)] and C.covers(recolours[((f.component, f.obj), f.reg)][:1]))
            if ((f.component, f.obj), f.reg) in recolours
            else not C.rowsOf(rows, [FACE if (f.component, f.obj) == FACE else f.texture], [K.This]))),
        # an object the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards
        named("notUndrawn", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: not ((f.component, f.obj) in DRAWN
            and not C.rowsOf(rows, [(f.component, f.obj)])
            and bool(C.rowsOf(rows, [POSITION]))
            and bool(C.rowsOf(rows, [IB], [K.Handling], K.Skip))))),
        # a file whose buffers a linked .ini binds: only its own objects
        named("notSiblingSupplied", FRB.GraphVarFilter("files", [ROWS, "linkedBuffers"], lambda f, rows, linked: not linked
            or bool(C.rowsOf(rows, [POSITION]))
            or ((f.component, f.obj) not in (BLEND, POSITION, TEXCOORD) and bool(C.rowsOf(rows, [(f.component, f.obj)]))))),
        # where the mod binds his position, an object of a section no state draws in -- with no ib of its own, no draw, and
        # no game draw (his position bound and the game's draw not skipped) -- needs none of its files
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

        # ---- what is fetched: every file kept of an object the mod has sections of, downloads on; and the objects given a
        #      section carrying their identity and all their files
        FRB.GraphVarApply(["files", ROWS, "downloadsOn"], lambda files, rows, on: {(f.obj, f.reg) for f in files if on
            and C.rowsOf(rows, [(f.component, f.obj)])}, "fetched"),
        FRB.GraphVarApply(["files", ROWS, "downloadsOn"], lambda files, rows, on: {(f.component, f.obj) for f in files if on
            and not C.rowsOf(rows, [(f.component, f.obj)]) and classifier.identityOf((f.component, f.obj), SOURCE)}, "invented"),

        # ---- an invented section: the object's identity and its first file, each later texture or ib above them (the last
        #      first), each later buffer below with the keys after it
        *[named("invent", FRB.GraphCreate((0, *obj), z3 = z3, plainSections = lambda obj = obj: [(N.getTextureOverrideRemapFix(*obj, SOURCE),
              [(f.reg, f.reference(SOURCE)) for f in reversed(files[1:]) if f.perSection]
              + list(classifier.identityOf(obj, SOURCE)) + [(files[0].reg, files[0].reference(SOURCE))]
              + [line for f in files[1:] if not f.perSection for line in [(f.reg, f.reference(SOURCE)), *f.refKVPs]])
              for files in [[f for f in FRB.EditScope.parseData().variables()["files"] if (f.component, f.obj) == obj]]],
              onlyWhen = "invented", onlyWhenKey = obj)) for obj in OBJS],

        # ---- each drawn object's recolours by hash at the top of its root sections -- a download, filled after them, goes
        #      above where some state binds none
        *[FRB.GraphVarApply(["recolours"], lambda recolours, obj = obj: C.templateOf(lines, z3) if (lines := [
              line for f in FILES if ((f.component, f.obj), f.reg) in recolours and (f.component, f.obj) == obj
              for line in recolours[((f.component, f.obj), f.reg)]]) else None,
              "recoloured " + obj[1]) for obj in DRAWN],
        *[named("bindRecolours", FRB.GraphGroupEdit([{obj: [FRB.RegIfTemplateAdd(position = FRB.RegIfTemplateAdd.Position.Top,
                                                                                  templateVariable = "recoloured " + obj[1])]}]))
          for obj in DRAWN],

        # ---- each file referenced where the mod leaves it out. A drawn object's textures are ONE set (its covers): a
        #      section binding any of them brings its own, one binding none gets all of them, in the order separate fills
        #      would leave them (the last first); a register the object's recolours bind is no cover -- those lines are the
        #      parser's. The set is the files kept, per mod, so its fill is made per mod
        FRB.GraphVarApply(["files", "fetched"], lambda files, fetched: {obj: members for obj in DRAWN for members in [
            [f for f in files if (f.component, f.obj) == obj and f.perSection and f.covers and (f.obj, f.reg) in fetched]] if members},
            "textureSets"),
        named("fill", FRB.IterGraphGroupEdit(lambda group, groups: [FRB.GraphGroupEdit([{obj: [FRB.RegFillMissing(
              members[0].reg, [(f.reg, f.reference(SOURCE)) for f in reversed(members)], FRB.RegFillMissingMode.TopdownCover, True,
              coverOnlyUncovered = True, coverRegs = [reg for reg in members[0].covers if not variables["recolours"].get((obj, reg))])]
              for variables in [FRB.EditScope.parseData().variables()] for obj, members in variables["textureSets"].items()}])]
              if group == 0 and FRB.EditScope.parseData().variables()["textureSets"] else [])),
        #      ...and each other file at the top of each section (an ib) or on every part missing it (a buffer)
        *[named("fill", FRB.GraphGroupEdit([{(f.component, f.obj): [
              FRB.RegFillMissing(f.reg, [(f.reg, f.reference(SOURCE))], FRB.RegFillMissingMode.TopdownCover, True, coverOnlyUncovered = True)
              if f.perSection else
              FRB.RegFillMissing(f.reg, [(f.reg, f.reference(SOURCE))] + list(f.refKVPs), FRB.RegFillMissingMode.FillMissing, True,
                                 everyMissingPart = True)]}], onlyWhen = "fetched", onlyWhenKey = (f.obj, f.reg)))
          for f in FILES if not f.covers]])


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    z3, fromVersion, toVersion = iniFile.z3Ctx, iniFile.fromVersion, iniFile.toVersion
    window = FRB.GIMIObjPartFilter(CHAR.hashes, CHAR.indices, {FRB.GIMIParser.ibHashKey()}, fromVersion)   # a source object's lines in a shared ib section

    return FRB.GIMIFixer(parser, modsToFix = [toModName], copyPreamble = TABLE.copyPreamble,
      hiddenModObjs = {("", obj) for obj in TABLE.hiddenObjs}, graphGroupEdits = [
        # ---- 2. THE DECISIONS, off what the mod writes for each of HIS objects (FIX_ROWS), read before anything moves
        named(FIX_ROWS, C({(0, *obj): lambda key: True for obj in OBJS}, into = FIX_ROWS, withConditions = True)),
        #   faceMoves: HIS face's diffuse sits where GI 6.x reads its light map (it then swaps with the 6.x face register)
        named("faceMoves", FRB.GraphVarApply([FIX_ROWS], lambda rows: FRB.GIMIFixer.faceMoves(rows or [], FACE, TABLE.faceReg), "faceMoves")),
        #   skipsGameFace: the mod hides the game's face (`handling = skip` on its face section) -- a component moved only with
        #     the game's face (its offset's onlyWithGameFace) stays
        named("skipsGameFace", FRB.GraphVarApply([FIX_ROWS], lambda rows: bool(C.rowsOf(rows or [], [FACE], [K.Handling], K.Skip)), "skipsGameFace")),
        #   noBuffers: the file binds no blend of the mod's (a side .ini naming nothing of the mod's main one: at most the
        #     game's, downloaded; or one naming a file not on disk), so it has none of HIS buffers to split and writes nothing.
        #     A blend another file declares (an adoption) counts: its folder is not known here
        named("noBuffers", FRB.GraphVarApply([FIX_ROWS, "adoptedRefs"], lambda rows, adopted: not any(
            iniFile.resourceKVPs(r.value.strip(), adopted or []) is not None if iniFile.resourceKVPs(r.value.strip()) is None
            else (blend := iniFile.resourcePath(r.value.strip())) is None or os.path.isfile(blend)
            for r in C.rowsOf(rows or [], [BLEND], [K.Vb1])), "noBuffers")),
        #   undrawn: the objects the file draws in no state -- no section of theirs here, or every ib null: nothing of them is
        #     remapped
        named("undrawn", FRB.GraphVarApply([FIX_ROWS], lambda rows: {obj for obj in DRAWN if not C.rowsOf(rows or [], [obj])
            or C.rowsOf(rows or [], [obj], [K.Ib]) and all(r.value.strip().lower() == K.Null for r in C.rowsOf(rows or [], [obj], [K.Ib]))},
            "undrawn")),
        #   unkept: per component, the objects it keeps no triangle of in any state of the mod -- the split read off the mod's
        #     files, state by state, before anything is collected (VGComponentSplit.fromFiles): per state its blend, its
        #     position and each drawn object's ib with its index width, resources declared here or in a linked .ini whose
        #     sections the parser adopted. A state whose files are not all on disk (eg. a linked .ini's, from another folder)
        #     counts every object it draws as kept
        named("unkept", FRB.GraphVarApply([FIX_ROWS, "adoptedRefs"], lambda rows, adopted: {c.name: set(DRAWN) - {
            obj for state in C.states([C.rowsOf(rows or [], [BLEND], [K.Vb1]), *[C.rowsOf(rows or [], [o], [K.Ib]) for o in DRAWN]], z3)
            for blend in [iniFile.resourcePath(C.valueUnder(C.rowsOf(rows or [], [BLEND], [K.Vb1]), "", state, z3).strip(), adopted or []) or ""]
            for position in [iniFile.resourcePath(C.valueUnder(C.rowsOf(rows or [], [POSITION], [K.Vb0]), "", state, z3).strip(), adopted or []) or ""]
            for ibs in [[(o, ib, FRB.IbFile.bytesPerIndexOf(iniFile.resourceKVPs(value, adopted or []) or []))
                         for o in DRAWN for value in [C.valueUnder(C.rowsOf(rows or [], [o], [K.Ib]), "", state, z3)]
                         for ib in [iniFile.resourcePath(value, adopted or [])] if ib]]
            for split in [FRB.VGComponentSplit.fromFiles(blend, [ib for _, ib, _ in ibs], [FRB.VGComponentSpec(s.name, CHAR.getVGRemap(
                              TARGET, fromVersion, toVersion, "", s.name if s.vgComponent is None else s.vgComponent),
                              secondary = {**s.standIns, **({} if not s.negativeIndex else {source: bone
                                  for reverse in [CHAR.vgRemaps.get([TARGET, s.name if s.vgComponent is None else s.vgComponent, SOURCE, ""],
                                                                    [None, None], False)] if reverse is not None
                                  for bone, source in reversed(list(reverse.remap.items()))})}, negativeIndex = s.negativeIndex, overlapRings = s.overlapRings, splitGroups = s.splitGroups)
                              for s in COMPONENTS], {ib: width for _, ib, width in ibs if width != 4}, position if os.path.isfile(position) else "")
                          if os.path.isfile(blend) and all(os.path.isfile(ib) for _, ib, _ in ibs) else None]
            for (obj, _, _), n in zip(ibs, split.split(c.name).stats.trianglesKept if split is not None else [1] * len(ibs)) if n > 0}
            for c in COMPONENTS}, "unkept")),
        *[named("unkept " + c.name, FRB.GraphVarApply(["unkept"], lambda unkept, c = c: (unkept or {}).get(c.name, set()), "unkept " + c.name))
          for c in COMPONENTS],
        #   hidden: the components none of whose objects the mod draws, or keeps a triangle of: the skin's own draw of each is
        #     hidden
        named("hidden", FRB.GraphVarApply([FIX_ROWS, "undrawn", "unkept"], lambda rows, undrawn, unkept: {c.modTypeName for c in COMPONENTS
            if not any(C.rowsOf(rows or [], [obj]) and obj not in undrawn and obj not in (unkept or {}).get(c.name, ()) for obj in DRAWN)}
            if any(C.rowsOf(rows or [], [obj]) for obj in DRAWN) else set(), "hidden")),
        #   normalLayout: the objects whose section is on the normal-map layout already, as TexRegLayout.readRows reads it -- the
        #     mod's own bindings, else what the parser placed on it by its role (a game file it filled in, or a recolour by
        #     texture hash: a placed diffuse at ps-t1 is the normal-map layout, at ps-t0 the plain one); plainLayout: every
        #     other object the mod has
        named("normalLayout", FRB.GraphVarApply([FIX_ROWS, "files"], lambda rows, files: {obj for obj in DRAWN if FRB.TexRegLayout.readRows(
            rows or [], obj, FRB.TexRegLayout.registers(), False,
            dict(reversed([*[(f.reference(SOURCE), f.role) for f in files or []],
                           *[(r.value.strip(), FRB.TexRegLayout.roleOf(texture[1]) or "") for texture in TEXTURES
                             for r in C.rowsOf(rows or [], [texture], [K.This])]])),
            unreadSaysNothing = False).normalMap},
            "normalLayout")),
        named("plainLayout", FRB.GraphVarApply([FIX_ROWS, "normalLayout"], lambda rows, normal: {obj for obj in DRAWN
            if C.rowsOf(rows or [], [obj]) and obj not in normal}, "plainLayout")),
        #   ownCallPlain: of the sections calling NNFix themselves and no ORFix, those binding something at ps-t2, which the
        #     shift's light map is about to land on
        named("ownCallPlain", FRB.GraphVarApply([FIX_ROWS], lambda rows: {obj for obj in DRAWN
            if any(r.value.strip().lower() == K.NNFixPath.lower() for r in C.rowsOf(rows or [], [obj], [K.Run]))
            and not any(r.value.strip().lower() == K.ORFixPath.lower() for r in C.rowsOf(rows or [], [obj], [K.Run]))
            and C.rowsOf(rows or [], [obj], ["ps-t2"])}, "ownCallPlain")),
        #   callsLibrary: the objects whose slot gets the fix library -- all but one on the normal-map layout calling ORFix itself
        named("callsLibrary", FRB.GraphVarApply([FIX_ROWS, "normalLayout"], lambda rows, normal: {obj for obj in DRAWN if obj not in normal
            or not any(r.value.strip().lower() == K.ORFixPath.lower() for r in C.rowsOf(rows or [], [obj], [K.Run]))}, "callsLibrary")),
        #   byName: the objects whose bound resources' NAMES can be believed (TexRegLayout.Reading.named) -- each binding then
        #     goes where its name says, in the layout the object reads as: a mod dumped from the game binds its textures in the
        #     game's order, which the shift by position would misread
        named("byName", FRB.GraphVarApply([FIX_ROWS], lambda rows: {obj for obj in DRAWN if FRB.TexRegLayout.readRows(
            rows or [], obj, FRB.TexRegLayout.registers(), False).named}, "byName")),
        *[named("byName " + layout, FRB.GraphVarApply(["byName", layout], lambda named, onLayout: set(named or ()) & set(onLayout or ()),
                                                      "byName " + layout)) for layout in ("plainLayout", "normalLayout")],
        #   seeThrough: per object, the mod's draws its TexFx mask (the object's first file at ps-t69) marks see-through -- most
        #     of the range's vertices on a mask code of 1-254 at their first UV (DrawUVCoverage.markedDraws). Only where the
        #     object binds one ib and the mod one texcoord (a merged master's ranges belong to each variant's ib)
        named("seeThrough", FRB.GraphVarApply([FIX_ROWS, "adoptedRefs"], lambda rows, adopted: {obj: set(marked) for obj in DRAWN
            for texcoord in [{r.value.strip().lower(): r.value.strip() for r in C.rowsOf(rows or [], [TEXCOORD], [K.Vb1])}]
            for ib in [{r.value.strip().lower(): r.value.strip() for r in C.rowsOf(rows or [], [obj], [K.Ib])}]
            for mask in [next((m for r in C.rowsOf(rows or [], [obj], [K.PsT69]) for m in [iniFile.resourcePath(r.value.strip(), adopted or [])] if m), None)]
            if len(texcoord) == 1 and len(ib) == 1 and K.Null not in ib and mask
            for value in [next((v for k, v in reversed(iniFile.resourceKVPs(*texcoord.values(), adopted or []) or []) if k.lower() == K.Stride.lower()), "")]
            for m in [re.match(r"\s*[+-]?\d+", value)] for stride in [int(m.group()) if m else 0]
            for marked in [FRB.DrawUVCoverage.markedDraws(iniFile.resourcePath(*ib.values(), adopted or []) or "",
                FRB.IbFile.bytesPerIndexOf(iniFile.resourceKVPs(*ib.values(), adopted or []) or []),
                iniFile.resourcePath(*texcoord.values(), adopted or []) or "", stride, F.texcoordLayout(stride), mask,
                [r.value for r in C.rowsOf(rows or [], [obj], [K.DrawIndexed])], 1, 254)] if marked}, "seeThrough")),
        #   ...and an undrawn object's lines go
        *[named("undrawnLines", FRB.GraphFilter([(0, *obj)], lambda section, part, i, obj = obj:
              obj not in (FRB.EditScope.parseData().variables()["undrawn"] or ()))) for obj in DRAWN],
        #   ...and each recolour by texture hash's own section: the parser bound it on its object, and the skin has no
        #   counterpart of its hash
        named("overrides", FRB.GraphFilter([(0, *texture) for texture in TEXTURES], lambda *args: False, removeEmptied = True)),
        #   ...and a file with none of HIS buffers writes nothing -- before anything is built for it
        named("writeNothing", FRB.GraphGroupRemove(onlyWhen = "noBuffers")),

        # 1. each game file the parser referenced, declared once over every object naming it, in the order of the parser's
        #    `files`; the first file of a name gives its download, an object's first file its register (as the compiled
        #    fix's first-wins); then each resource an adopted section binds
        *[named("declareDownloads", FRB.ResRegCollect(
              srcRegs = {(0, f.component, f.obj): f.reg for f in reversed(files)},
              resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name), {
                  files[0].reference(SOURCE): FRB.FileDownloadCreate.File(files[0].resourceKVPs, files[0].fixedName(), files[0].url())})},
              resPredicates = {(0, f.component, f.obj): lambda reg, value, d, resource = files[0].reference(SOURCE): value.strip() == resource
                               for f in files}))
          for name, files in {f.name: [g for g in parser.parseData.variables()["files"] if g.name == f.name]
                              for f in (parser.parseData.variables()["files"] if "files" in parser.parseData.variables() else [])}.items()],
        *[named("declareDownloads", FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = z3,
                                                    plainSections = lambda name = name, keys = keys: [(name, keys)]))
          for name, keys in (parser.parseData.variables()["adoptedRefs"] if "adoptedRefs" in parser.parseData.variables() else None) or []],

        # 3. THE SPLIT: each of HIS objects onto the slot of every component drawing it, in its own .ini; HIS buffers, HIS vertex
        #    limit and HIS face onto each such component's own, in every .ini it draws in
        named("split", FRB.GraphGroupRemap({
            **{(0, *obj): [(GROUP[obj], *SLOT[c.name, obj], lambda name: name) for c in COMPONENTS] for obj in DRAWN},
            **{(0, *buffer): [(GROUP[obj], c.name, buffer[1], lambda name: name) for c in COMPONENTS for obj in DRAWN] for buffer in BUFFERS},
            (0, *FACE): [(GROUP[obj], c.name, FACE[1], lambda name: name) for c in COMPONENTS if c.face for obj in DRAWN],
            #  HIS side meshes stay where they are, carried onto the skin's in step 9
            **{(0, *side): [(0, *side, lambda name: name)] for side in SIDES},
            })),
        #    ...and each component's slot and copies gone from the file of each object it keeps no triangle of (`unkept`)
        *[named("unkept", FRB.GraphFilter([(GROUP[obj], *SLOT[c.name, obj])] + [(GROUP[obj], c.name, kind) for _, kind in BUFFERS]
                                          + ([(GROUP[obj], c.name, FACE[1])] if c.face else []),
                                          lambda *args: False, removeEmptied = True, onlyWhen = "unkept " + c.name, onlyWhenKey = obj))
          for c in COMPONENTS for obj in DRAWN],
        #    ...and each binding of an object whose names can be believed (`byName`) put where its name says, in the layout it
        #    reads as -- in the plain one its normal map dropped (the shift up gives it the flat one)
        *[step for obj in DRAWN for step in (
            named("byName", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegRemove(FRB.TexRegLayout.removeNormalMap(FRB.TexRegLayout.registers())),
                FRB.RegRemap(FRB.TexRegLayout.byName(FRB.TexRegLayout.fixLibraryRoles(False), FRB.TexRegLayout.registers()))] for c in COMPONENTS}],
                group = GROUP[obj], onlyWhen = "byName plainLayout", onlyWhenKey = obj)),
            named("byName", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [
                FRB.RegRemap(FRB.TexRegLayout.byName(FRB.TexRegLayout.fixLibraryRoles(True), FRB.TexRegLayout.registers()))] for c in COMPONENTS}],
                group = GROUP[obj], onlyWhen = "byName normalLayout", onlyWhenKey = obj)))],

        #    ...each slot onto the layout it reads, per object: a section on the plain layout (`plainLayout`), on a slot reading
        #    a normal map, has each texture up a slot (the diffuse also at ps-t0, for the normal map to replace) and the flat
        #    normal map at ps-t0 (one per component); a section on the normal-map layout (`normalLayout`), on a slot reading
        #    none, has its normal map dropped and the other two down a slot (TexRegLayout.shift); either way the mod's TexFx
        #    calls go onto the variant the slot reads; and a section on the normal-map layout binding no normal map of its own,
        #    on a slot reading one, gets the flat one there (a marker filled where ps-t0 is missing, and only the marker
        #    collected: a normal map of the mod's own is never replaced). The mod's own ps-t2 goes first off a section
        #    `ownCallPlain` names, before the shift puts the light map there
        *[step for obj in DRAWN for step in [
            named("ownCallPlain", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegRemove({"ps-t2": None})] for c in COMPONENTS if c.normalMap}],
                                                     group = GROUP[obj], onlyWhen = "ownCallPlain", onlyWhenKey = obj)),
            named("shift", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegRemap({"ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})]
                                                for c in COMPONENTS if c.normalMap}], group = GROUP[obj], onlyWhen = "plainLayout", onlyWhenKey = obj)),
            named("shift", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegRemove({reg: None for reg in SHIFT_DOWN.removed}),
                                                                    FRB.RegRemap({src: [dst] for src, dst in SHIFT_DOWN.moves})]
                                                for c in COMPONENTS if not c.normalMap}], group = GROUP[obj], onlyWhen = "normalLayout", onlyWhenKey = obj)),
            *[named("normalMap", FRB.ResRegCollect(srcRegs = {(GROUP[obj], *SLOT[c.name, obj]): "ps-t0"}, resEdits = {c.name: FRB.TexCreate(
                  (0, c.name, "NormalMapRemapTex"), "NormalMap", FRB.CppTexCreator(1024, 1024, TABLE.flatNormalMap, mipmaps = True))},
                  onlyWhen = "plainLayout", onlyWhenKey = obj)) for c in COMPONENTS if c.normalMap],
            named("normalMap", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegFillMissing("ps-t0", [("ps-t0", FLAT_MARKER)],
                                                                                           FRB.RegFillMissingMode.TopdownCover, coverOnlyUncovered = True)]
                                                    for c in COMPONENTS if c.normalMap}], group = GROUP[obj], onlyWhen = "normalLayout", onlyWhenKey = obj)),
            *[named("normalMap", FRB.ResRegCollect(srcRegs = {(GROUP[obj], *SLOT[c.name, obj]): "ps-t0"}, resEdits = {c.name: FRB.TexCreate(
                  (0, c.name, "NormalMapRemapTex"), "NormalMap", FRB.CppTexCreator(1024, 1024, TABLE.flatNormalMap, mipmaps = True))},
                  resPredicates = {(GROUP[obj], *SLOT[c.name, obj]): lambda key, value, data: value.strip() == FLAT_MARKER},
                  onlyWhen = "normalLayout", onlyWhenKey = obj)) for c in COMPONENTS if c.normalMap],
            named("texFxLayout", FRB.GraphGroupEdit([{SLOT[c.name, obj]: FRB.TexFxLayout.switches(True) for c in COMPONENTS if c.normalMap}],
                                                    group = GROUP[obj], onlyWhen = "plainLayout", onlyWhenKey = obj)),
            named("texFxLayout", FRB.GraphGroupEdit([{SLOT[c.name, obj]: FRB.TexFxLayout.switches(False) for c in COMPONENTS if not c.normalMap}],
                                                    group = GROUP[obj], onlyWhen = "normalLayout", onlyWhenKey = obj))]],
        #    ...and the mod's TexFx lines off each slot whose shader TexFx does not serve (dropTexFx): its calls, and the mask and
        #    pattern they read at ps-t69 / ps-t70
        named("dropTexFx", FRB.GraphGroupEdit([{slot: [FRB.RegRemove({K.PsT69: None, K.PsT70: None, K.Run: lambda _i, value: FRB.TexFxLayout.isCall(value)})]
                                                for c in COMPONENTS if c.dropTexFx for slot in SLOTS[c.name]}], everyGroup = True)),

        # 5. THE BUFFERS SPLIT, one set per state of the mod's toggles: per component, the mod's blend, texcoord, position
        #    (but where the component draws every vertex) and each object's ib, written for that component alone -- named
        #    after the component, as several components draw one object's file; the split ib 32-bit, whatever width the mod's
        #    was. The split reads every object's ib of the state (`local`): a component keeps the vertices of all its triangles.
        #    Each texcoord line resized to the component's width first, then as the skin's own (splitTexcoordLine)
        *[named("bufferSplit", FRB.ResGroupCollect([c.name],
              {**{(GROUP[obj], c.name, "Remap" + kind.capitalize()): {(GROUP[obj], c.name, shared[1]): reg} for shared, reg, kind in BUFFER_KINDS
                  if kind != "position" or not c.negativeIndex},
               (GROUP[obj], c.name, obj[1] + "RemapIB"): {(GROUP[obj], *SLOT[c.name, obj]): K.Ib}},
              {**{(GROUP[obj], c.name, "Remap" + kind.capitalize()): {c.name: FRB.BufReplace((GROUP[obj], c.name, "Remap" + kind.capitalize()), kind, c.name,
                      extraKVPs = [(K.Stride, str(c.texcoordStride))] if kind == "texcoord" and c.texcoordStride else [])}
                  for shared, reg, kind in BUFFER_KINDS if kind != "position" or not c.negativeIndex},
               (GROUP[obj], c.name, obj[1] + "RemapIB"): {c.name: FRB.BufReplace((GROUP[obj], c.name, obj[1] + "RemapIB"), "ib", c.name + obj[1].capitalize(),
                                                                                 extraKVPs = [(K.Format, K.FormatR32UInt)], filePerSection = True)}},
              {c.name: lambda query, isBuilt, c = c, obj = obj: [FRB.VGSplitGroupResource(SOURCE + TARGET + c.name + obj[1].capitalize() + "Buffers",
                  component = c.name, isBuilt = isBuilt,
                  specs = [FRB.VGComponentSpec(s.name, CHAR.getVGRemap(TARGET, fromVersion, toVersion, "", s.name if s.vgComponent is None else s.vgComponent),
                               secondary = {**s.standIns, **({} if not s.negativeIndex else {source: bone
                                   for reverse in [CHAR.vgRemaps.get([TARGET, s.name if s.vgComponent is None else s.vgComponent, SOURCE, ""],
                                                                     [None, None], False)] if reverse is not None
                                   for bone, source in reversed(list(reverse.remap.items()))})}, negativeIndex = s.negativeIndex, overlapRings = s.overlapRings, splitGroups = s.splitGroups,
                               mirroredIbs = [i for i, (o, _, _) in enumerate(ibs) if o[1] in s.mirroredObjs],
                               mirrorBackedReach = s.mirrorBackedReach if s.mirroredObjs else 0.0) for s in COMPONENTS],
                  ibPaths = [ib for _, ib, _ in ibs], ibBytesPerIndex = {ib: width for _, ib, width in ibs if width != 4},
                  texcoordLineEdit = (lambda line, width = c.texcoordStride: (TABLE.splitTexcoordLine or (lambda resized: resized))(
                                         FRB.VGComponentSplit.fitTexcoordLine(line, width, False, False)))
                                     if c.texcoordStride else TABLE.splitTexcoordLine,
                  #  its position moved by its offset (not one moved only with the game's face, where the mod hides that face)
                  positionLineEdit = (lambda line, offset = c.offset: FRB.VGComponentSplit.offsetPositionLine(line, offset.offset, offset.fade))
                                     if c.offset is not None and not (c.offset.onlyWithGameFace and variables["skipsGameFace"]) else None,
                  pushAway = c.pushAway,
                  #  its twins of its mirrored objects turned round and set back
                  mirrorLineEdit = (lambda line, o = c.mirrorOffset: FRB.VGComponentSplit.mirrorPositionLine(line, o)) if c.mirroredObjs else None,
                  mirrorOffset = c.mirrorOffset if c.mirroredObjs else 0.0, mirrorBackUV = c.mirrorBackUV if c.mirroredObjs else False,
                  )
              for variables in [FRB.EditScope.parseData().variables()]
              for local in [None if query is None else FRB.ResGroupCollect.combineQueries(query, FRB.Z3Predicate.trueValue(z3), z3)]
              for ibs in [[(o, ib, FRB.IbFile.bytesPerIndexOf(iniFile.resourceKVPs(value, variables["adoptedRefs"] or []) or []))
                           for o in DRAWN for value in [C.valueUnder(C.rowsOf(variables[FIX_ROWS] or [], [o], [K.Ib]), "", local, z3)]
                           for ib in [iniFile.resourcePath(value, variables["adoptedRefs"] or [])] if ib]]][0]}, id = 0))
          for c in COMPONENTS for obj in DRAWN],
        #    ...and how many vertices each component keeps (the largest state's), read off the groups registered above
        *[step for c in COMPONENTS for step in (
            named("kept " + c.name, FRB.GraphVarApply([], lambda c = c: FRB.VGSplitGroupResource.keptVertices(iniFile, c.name), "kept " + c.name)),
            named("draw " + c.name, FRB.GraphVarApply(["kept " + c.name], lambda kept: None if kept is None else f"{kept},0", "draw " + c.name)))],
        #    ...the see-through draws (`seeThrough`) first, each drawn by a `run =` of its own CustomShader in place, named after
        #    the component and the remapped range
        *[named("seeThrough", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value, c = c, obj = obj: next((
              [(K.Run, K.CustomShader + c.modTypeName + K.Remap + "SeeThrough" + "_".join(re.findall(r"\d+", remapped)))]
              for variables in [FRB.EditScope.parseData().variables()]
              if value.strip() in (variables["seeThrough"] or {}).get(obj, ())
              for remapped in [FRB.VGSplitGroupResource.remapDrawRange(iniFile, c.name, iniFile.resourcePath(C.valueUnder(
                  C.rowsOf(variables[FIX_ROWS] or [], [obj], [K.Ib]), "", None, z3), variables["adoptedRefs"] or []) or "", value.strip())]), None),
              FRB.RegAnchorAdd.Placement.Replace)]}], group = GROUP[obj]))
          for c in COMPONENTS if c.seeThrough > 0 for obj in DRAWN],
        #    ...and each numbered draw of the mod's (`drawindexed = <count>, <first>, <base>`, eg. a toggled part) moved onto the
        #    component's split index buffer of the state it draws in (`local`): it keeps only some of the object's triangles,
        #    and in a merged master each variant's own
        named("drawRanges", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegBranchAdd(lambda query, part, c = c, obj = obj:
            None if part.part is None or not part.part.getVals(K.DrawIndexed) else
            (f"{part.sectionName};{part.part.id}", [], [], [], [(K.DrawIndexed, [
                FRB.VGSplitGroupResource.remapDrawRange(iniFile, c.name, iniFile.resourcePath(C.valueUnder(C.rowsOf(variables[FIX_ROWS] or [], [obj], [K.Ib]),
                    "", local, z3), variables["adoptedRefs"] or []) or "", old.strip())
                for variables in [FRB.EditScope.parseData().variables()]
                for local in [FRB.ResGroupCollect.combineQueries(query, FRB.Z3Predicate.trueValue(z3), z3)]
                for old in part.part.getVals(K.DrawIndexed)])]))] for c in COMPONENTS} for obj in DRAWN])),
        #    ...and each see-through draw's CustomShader, in the .ini of the object it draws: the remapped range blended into the
        #    colour target by the component's seeThrough, every other target left as it was under the part
        *[named("seeThroughShaders", FRB.GraphCreate((GROUP[obj], "", "seeThroughShaders"), z3 = z3, plainSections = lambda obj = obj: list({
              K.CustomShader + c.modTypeName + K.Remap + "SeeThrough" + "_".join(re.findall(r"\d+", remapped)):
                  [(f"{K.BlendState}[{target}]", K.BlendByFactor if str(target) == K.GIMIColourTarget else K.BlendKeepTarget) for target in range(8)]
                  + [(f"{K.BlendFactor}[{channel}]", f"{c.seeThrough:.6f}") for channel in range(4)] + [(K.DrawIndexed, remapped)]
              for variables in [FRB.EditScope.parseData().variables()]
              for c in COMPONENTS if c.seeThrough > 0 for value in sorted((variables["seeThrough"] or {}).get(obj, ()))
              for remapped in [FRB.VGSplitGroupResource.remapDrawRange(iniFile, c.name, iniFile.resourcePath(C.valueUnder(
                  C.rowsOf(variables[FIX_ROWS] or [], [obj], [K.Ib]), "", None, z3), variables["adoptedRefs"] or []) or "", value)]}.items())))
          for obj in DRAWN],
        #    ...and each slot binding only the texture registers the skin's slot reads, each once
        named("trim", FRB.GraphGroupEdit([{slot: [FRB.RegRestrict(c.registers, lambda key: key.startswith("ps-t") and key not in (K.PsT69, K.PsT70))]
                                           for c in COMPONENTS if c.registers for slot in SLOTS[c.name]}], everyGroup = True)),

        # 6. each slot's index the skin's, written only in the window of HIS object it came from
        named("firstIndex", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegNewVals({K.MatchFirstIndex: INDEX[c.name, obj]})] for c in COMPONENTS}
                                                for obj in DRAWN], trackKeys = True,
                                               keysToTrack = [{SLOT[c.name, obj]: window.keysToTrack() for c in COMPONENTS} for obj in DRAWN],
                                               keyFilters = [{SLOT[c.name, obj]: window.filter(obj) for c in COMPONENTS} for obj in DRAWN])),

        # 7. THE DRAWS: each slot drawn where it draws nothing itself (anywhere, with splitDrawOnlyWhenUndrawn), the ib section's
        #    draw off, the blend skinning the component's kept vertices, the vertex limit raised to them
        named("draws", FRB.GraphGroupEdit([{k: v for c in COMPONENTS for k, v in {
            **{slot: [FRB.RegFillMissing(K.DrawIndexed, "auto", fillMode = FRB.RegFillMissingMode.BottomCover, skipWhen = (K.Handling, K.Skip),
                                         onlyWhenAbsent = TABLE.splitDrawOnlyWhenUndrawn)] for slot in SLOTS[c.name]},
            (c.name, IB[1]): [FRB.RegRemove({K.DrawIndexed: None})],
            (c.name, BLEND[1]): [FRB.RegNewVals({}, fromVariables = {K.Draw: "draw " + c.name}),
                                 FRB.RegFillMissing(K.Handling, K.Skip, fillMode = FRB.RegFillMissingMode.BottomCover),
                                 FRB.RegFillMissing(K.Draw, "", fillMode = FRB.RegFillMissingMode.BottomCover, valueVariable = "draw " + c.name)],
            (c.name, OTHER[1]): [FRB.RegNewVals({K.OverrideByteStride: str(TABLE.positionStride)}, fromVariables = {K.OverrideVertexCount: "kept " + c.name}),
                                 FRB.RegFillMissing(K.OverrideByteStride, str(TABLE.positionStride), fillMode = FRB.RegFillMissingMode.BottomCover),
                                 FRB.RegFillMissing(K.OverrideVertexCount, "", fillMode = FRB.RegFillMissingMode.BottomCover,
                                                    valueVariable = "kept " + c.name)]}.items()}], everyGroup = True)),

        # 8. the fix libraries: GIMI's old reflection keys go; ORFix or NNFix (what the slot reads) once on each path before its
        #    draw, the mod's own calls removed -- except on a slot reading a normal map, whose section on the normal-map layout
        #    already calling ORFix keeps it (`callsLibrary`). The face takes none
        named("reflectionKeys", FRB.GraphGroupEdit([{slot: [FRB.RegRemove({key: None for key in FRB.GIMIFixer.reflectionKeys()})]
                                                     for c in COMPONENTS for slot in SLOTS[c.name]}], everyGroup = True)),
        named("removeFixCalls", FRB.GraphGroupEdit([{(c.name, FACE[1]): [FRB.RegRemove({K.Run: lambda _i, value: FRB.GIMIFixer.isFixLibraryCall(value)})]
                                                     for c in COMPONENTS if c.face}], everyGroup = True)),
        *[step for obj in DRAWN for step in (
            named("removeFixCalls", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegRemove({K.Run: lambda _i, value: FRB.GIMIFixer.isFixLibraryCall(value)})]
                                                         for c in COMPONENTS if not c.normalMap}], group = GROUP[obj])),
            named("removeFixCalls", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegRemove({K.Run: lambda _i, value: FRB.GIMIFixer.isFixLibraryCall(value)})]
                                                         for c in COMPONENTS if c.normalMap}], group = GROUP[obj], onlyWhen = "callsLibrary", onlyWhenKey = obj)),)],
        *[step for obj in DRAWN for step in (
            named("fixCalls", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegDelimitedAdd([(K.Run, K.NNFixPath)], {K.DrawIndexed: []},
                                                                                         mode = FRB.RegDelimitedAddMode.PerPath)]
                                                   for c in COMPONENTS if not c.normalMap}], group = GROUP[obj])),
            named("fixCalls", FRB.GraphGroupEdit([{SLOT[c.name, obj]: [FRB.RegDelimitedAdd([(K.Run, K.ORFixPath)], {K.DrawIndexed: []},
                                                                                         mode = FRB.RegDelimitedAddMode.PerPath)]
                                                   for c in COMPONENTS if c.normalMap}], group = GROUP[obj], onlyWhen = "callsLibrary", onlyWhenKey = obj)),)],

        # 9. every hash the skin's (each component's under its own name), every section its remap name
        named("remapHashes", FRB.GraphGroupEdit([{**{k: v for c in COMPONENTS for k, v in {
            **{(c.name, kind): [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, K.HashNotFound)}, c.modTypeName, SOURCE, fromVersion, toVersion)]
               for _, kind in BUFFERS},
            **{slot: [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, K.HashNotFound)}, c.modTypeName, SOURCE, fromVersion, toVersion)] for slot in SLOTS[c.name]},
            **({(c.name, FACE[1]): [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, None)}, c.modTypeName, SOURCE, fromVersion, toVersion)]} if c.face else {})}.items()},
            #  ...and each side mesh onto the skin's own, under the skin's name
            **{side: [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, None)}, toModName, SOURCE, fromVersion, toVersion)] for side in SIDES},
            }], everyGroup = True)),
        named("renames", FRB.GraphGroupEdit([{**{k: v for c in COMPONENTS for k, v in {
            (c.name, IB[1]): [FRB.GraphRename(lambda section, c = c: N.getRemapIbName(section, c.modTypeName))],
            (c.name, BLEND[1]): [FRB.GraphRename(lambda section, c = c: N.getRemapBlendName(section, c.modTypeName))],
            **{obj: [FRB.GraphRename(lambda section, c = c: N.getRemapFixName(section, c.modTypeName))]
               for obj in SLOTS[c.name] + [(c.name, POSITION[1]), (c.name, TEXCOORD[1]), (c.name, OTHER[1])] + ([(c.name, FACE[1])] if c.face else [])}}.items()},
            **{side: [FRB.GraphRename(lambda section: N.getRemapFixName(section, toModName))] for side in SIDES},
            }], everyGroup = True)),

        # 10. the face's diffuse onto the 6.x register where `faceMoves` says it sits on the older one
        named("faceSwap", FRB.GraphGroupEdit([{(c.name, FACE[1]): [FRB.RegRemap({FRB.GIMIFixer.faceLightMapReg(): [TABLE.faceReg],
                                                                              TABLE.faceReg: [FRB.GIMIFixer.faceLightMapReg()]})]
                                               for c in COMPONENTS if c.face}], everyGroup = True, onlyWhen = "faceMoves")),

        # 11. the skin's own draw of each component the mod draws nothing onto (`hidden`, and every splitHidden one) skipped;
        #     and the copy .ini of an object the mod hides in every state goes (from the last copy down: the indices stay)
        named("hide", FRB.GraphCreate((0, "", "hidden"), z3 = z3, plainSections = lambda: [] if FRB.EditScope.parseData().variables()["noBuffers"] else
            [("TextureOverride" + name + "IB" + K.Remap + "Hide", [(K.Hash, ib), (K.Handling, K.Skip)])
             for name in [c.modTypeName for c in COMPONENTS if c.modTypeName in (FRB.EditScope.parseData().variables()["hidden"] or ())] + list(TABLE.splitHidden)
             for ib in [CHAR.hashes.get([name, FRB.GIMIParser.ibHashKey()], toVersion, False)] if ib]
            )),
        *[named("undrawnCopies", FRB.GraphGroupRemove([GROUP[obj]], onlyWhen = "undrawn", onlyWhenKey = obj))
          for obj in reversed(DRAWN) if GROUP[obj] > 0]])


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
