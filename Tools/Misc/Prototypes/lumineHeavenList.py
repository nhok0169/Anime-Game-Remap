#
# ===== lumineHeavenList =====
#
# LumineHeaven -> Lumine from the API alone: a skin of three components (an unnamed main mesh, Bang, Eye) onto a character
# of one mesh.
# The parser is a GIMIParser with a classifier and ONE list of edits, the fixer a GIMIFixer with ONE list of edits; every
# rule is a visible step, written out where it runs over what the mod writes (GraphCollect rows). The fixer is
# keqingList.py's merge -- objects moved by ONE GraphGroupRemap, a second slot on an object going to a copy .ini -- plus
# one ResGroupCollect that merges the components' buffers.
#
#   py -3 lumineHeavenList.py <mod folder>          fixes the folder with this parser and fixer
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/lumineHeavenList.py <mod folder> ... --processes
#                                            compares it with the compiled fix (GIMIClassicFixer's componentList)
#
# Each skin list carries only the steps its pair's MODELS need. Lumine reads the plain layout (diffuse / light map at
# ps-t0 / ps-t1, NNFix) and her face is not carried, so this list is yaoyaoBambooList.py's less the face and the diffuse
# edit, plus the skin's side meshes, the hair SPLIT off the main Head, and a TexFx guard on her dress, which no slot lands on.
#

import sys

import FixRaidenBoss2 as FRB


K, N, C, P = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect, FRB.GIMIClassicParser
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's (a decision is named after its variable)
ROWS, FIX_ROWS = FRB.IniParseRows.Objs, "fixRows"
# the objects every GI character shares: her buffers, her VertexLimitRaise section
IB_OBJ, BLEND_OBJ, POSITION_OBJ, TEXCOORD_OBJ, OTHER_OBJ = [FRB.GIMISteps.IbObj, FRB.GIMISteps.BlendObj,
    FRB.GIMISteps.PositionObj, FRB.GIMISteps.TexcoordObj, FRB.GIMISteps.OtherObj]
FACE = ("", FRB.GIMISteps.FaceObj)

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "LumineHeaven", "Lumine"
FRB.CppGlobalModTypes.registerAll()
SKIN, TARGET_TYPE = [next(t for t in FRB.CppGlobalModTypes.all() if t.name == name) for name in (SOURCE, TARGET)]

# her 6.3 frame analysis: an UNNAMED main mesh (its hashes filed under LumineHeavenMain) of two slots reading a normal map,
# a Bang drawn with the main Head's set, and an Eye with its own textures (the skin's iris atlas) on a plain shader.
# A slot is one draw of its component's ib, told apart by its match_first_index; normalMap: its shader reads one; a donor:
# the slot whose textures it draws with. Her game files are published in GI/LumineHeaven/6_3
TABLE = P.Table(SKIN.modTypeId, SOURCE, "6_3", SOURCE)
TABLE.components = COMPONENTS = [
    P.Component("", "LumineHeavenMain", 12, 31179, [P.Slot("Head", "0", True), P.Slot("Body", "57141", True)]),
    P.Component("Bang", "LumineHeavenBang", 12, 2740, [P.Slot("A", "0", True, ("", "Head"))]),
    P.Component("Eye", "LumineHeavenEye", 12, 246, [P.Slot("A", "0", False)])]

# the main Head's HAIR (light map band 126-128, taken with a margin) split off as a slot of its own: 4478 of the skin's
# own 19047 head triangles -- {split slot: (the slot it comes from, the role it is told by, the ranges taken)}
SPLITS = {("", "Hair"): (("", "Head"), FRB.TexRegLayout.LightMap, [(100, 150)])}

# the target object each slot is drawn through, in her draw order: the main Head and Body her BODY -- the main Head carries
# the skin's sleeves, neck scarf and bow beside the back hair, and her head draw shades everything as hair -- its HAIR, the
# Bang and the Eye her head. Her dress receives nothing: the skipped ib hides it. Her face is not carried: the two skins
# draw DIFFERENT face meshes, and a face atlas does not move between them
SLOT_TARGETS = {("", "Head"): "body", ("", "Body"): "body", ("", "Hair"): "head", ("Bang", "A"): "head", ("Eye", "A"): "head"}
TARGET_OBJS = ["head", "body", "dress"]

# her Texcoord is 20 bytes a vertex (a second UV set) where every component of the skin carries 12, and her dress shader is
# two-sided, texturing every BACK face through that second set: the padding is a copy of the first UV set (from byte 4)
TEXCOORD_STRIDE, TEXCOORD_PAD_FROM = 20, 4
# a mod hiding the skin's face or head-upper by hash (a mask over the face) hides hers: they are other hashes on her
SIDES = [("", "ib_face"), ("", "ib_headupper")]

# Lumine reads the plain layout: where her fix library reads each role, and how a slot in the normal-map layout is moved
# onto it by position; a normal map in the plain layout sits at the register it leaves free
TARGET_NORMAL = False
TEX_REGS = FRB.TexRegLayout.registers()
TARGET_ROLES = FRB.TexRegLayout.fixLibraryRoles(TARGET_NORMAL)
SHIFT = FRB.TexRegLayout.shift(FRB.TexRegLayout.fixLibraryRoles(True), TARGET_ROLES)
PLAIN_FREE = FRB.TexRegLayout.plainFree()


# ======================================================================================= the names the rules talk about

FIRST = COMPONENTS[0]
MOD_TYPE_OF = {c.name: c.modTypeName for c in COMPONENTS}
SLOT_TABLE = {(c.name, s.name): s for c in COMPONENTS for s in c.slots}
SLOT_OBJS = list(SLOT_TABLE)
DONOR = {obj: s.donor for obj, s in SLOT_TABLE.items() if any(s.donor)}        # a slot drawn with another's textures
GAME_DRAW = [(FIRST.name, IB_OBJ), (FIRST.name, OTHER_OBJ)]   # her game's draw: its ib (skipped) and its vertex limit

# her game files (per slot its -- or its donor's -- textures and its ib, per component its buffers), and the texture
# objects they stand for
FILES = P.files(TABLE)
BUFFERS = [f for f in FILES if f.role in (BLEND_OBJ, POSITION_OBJ, TEXCOORD_OBJ)]
TEXTURES = list(dict.fromkeys(f.texture for f in FILES if any(f.texture)))

OBJS = SLOT_OBJS + [(c.name, kind) for c in COMPONENTS for _, kind in FRB.GIMIParser.hashObjects()] + TEXTURES + [FACE] + SIDES
MESH = SLOT_OBJS + [(c.name, k) for c in COMPONENTS for k in FRB.GIMISteps.BufferObjs]     # every object of her mesh
ADOPTABLE = SLOT_OBJS + TEXTURES          # the objects a linked .ini may draw
CARRIED = SLOT_OBJS + [FACE, (FIRST.name, POSITION_OBJ)] + SIDES       # what a file draws, watches or hides of hers

# each slot onto its target object, a second slot onto one object drawn from a copy .ini; and each target object in each file
SLOT_REMAP = FRB.GraphGroupRemap.copies([(slot, ("", obj)) for slot, obj in SLOT_TARGETS.items()])
DRAWN_AT = sorted({(group, obj) for targets in SLOT_REMAP.values() for group, _, obj in targets})
# her objects no slot lands on (with an index row of hers)
UNLANDED = [obj for _, obj in FRB.GIMISectionClassifier.defaultIndexKeyToModObj()["ib"].values()
            if obj not in SLOT_TARGETS.values() and TARGET_TYPE.indices.get([TARGET, "", obj], None, False) is not None]


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3, version = iniFile.z3Ctx, iniFile.fromVersion     # the file's own context, where every condition of its sections is built

    # THE CLASSIFIER: her side meshes among the skin's own rows, each component's buffers and textures by their hashes
    # among its own (the face among the first's), a slot by its component's ib and its literal match_first_index
    classifier = FRB.GIMISectionClassifier({}, SKIN.hashes, version = version,
        modTypeHashKeyToModObj = {SOURCE: {side[1]: side for side in SIDES},
                                  **{c.modTypeName: {**{key: (c.name, kind) for key, kind in FRB.GIMIParser.hashObjects()},
                                                     **{t[1]: t for t in TEXTURES if t[0] == c.name},
                                                     **({"tex_face_diffuse": FACE} if c.name == FIRST.name else {})} for c in COMPONENTS}},
        literalIndexToModObj = {(c.name, IB_OBJ): {s.index: (c.name, s.name) for s in c.slots} for c in COMPONENTS})

    # A file's row is keyed (<component><object>, <role>) -- eg. ("BangA", "diffuse") -- by the steps that decide per file
    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
      commandEdits = [
        # ---- correlated .ini states: an object a linked .ini draws goes to the file that binds the buffers -- given away
        #      here, adopted (with every section it reaches) there; of the adopted sections' resources, a recolour's only
        #      the one its first `this =` binds
        FRB.GraphVarApply([], lambda: {ADOPTABLE[i] for i in iniFile.givenAway([classifier.identityOf(obj) for obj in ADOPTABLE],
                                                                                 classifier.bindsPosition)}, "givenAway"),
        *[named("giveAway", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "givenAway", onlyWhenKey = obj)) for obj in ADOPTABLE],
        FRB.GraphVarApply([], lambda: {ADOPTABLE[i]: found for i, found, _ in iniFile.adoptions(
            [classifier.identityOf(obj) for obj in ADOPTABLE], classifier.bindsPosition)}, "adoptions"),
        FRB.GraphVarApply(["adoptions"], lambda found: set(found or {}), "adopted"),
        FRB.GraphVarApply(["adoptions"], lambda found: sorted(r for obj, (sections, resources) in (found or {}).items() for r in resources
            if obj not in TEXTURES or any(r[0] == N.boundResource(this) for this in
                                          [s.firstVal(K.This) for _, s in sections if s.firstVal(K.This) is not None][:1])), "adoptedRefs"),
        *[named("adopt", FRB.GraphCreate((0, *obj), z3 = z3, sectionsOf = lambda group, obj = obj:
              [s for _, s in FRB.EditScope.parseData().variables()["adoptions"][obj][0]] if group == 0 else [],
              onlyWhen = "adopted", onlyWhenKey = obj)) for obj in ADOPTABLE],

        # ---- what the mod writes for each object, each line with its `if`
        named("collect", C({(0, *obj): lambda key: True for obj in OBJS}, into = ROWS, withConditions = True)),

        # ---- facts off the .ini
        FRB.GraphVarApply([], lambda: iniFile.downloadMode != FRB.DownloadMode.Disabled, "downloadsOn"),
        FRB.GraphVarApply([], lambda: classifier.linkedBindsPosition(iniFile), "linkedBuffers"),   # a linked .ini binds her buffers
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, MESH, FRB.GIMIParser.meshKeys())), "bindsMesh"),
        # how each slot is bound: off its own lines, its table's layout where they do not say -- and, binding none, as its
        # donor is (TexRegLayout.readRows); read by the fixer too
        FRB.GraphVarApply([ROWS], lambda rows: {s: FRB.TexRegLayout.readRows(rows or [], s, TEX_REGS, SLOT_TABLE[s].normalMap,
            donor = DONOR.get(s), donorNormalMapByDefault = SLOT_TABLE[DONOR.get(s, s)].normalMap) for s in SLOT_OBJS}, "readings"),
        FRB.GraphVarApply(["readings"], lambda readings: {s for s, reading in readings.items() if reading.normalMap}, "normalLayout"),
        FRB.GraphVarApply(["readings"], lambda readings: {s for s, reading in readings.items() if reading.named}, "byName"),
        # her textures sharing a hash at the mod's version: a recolour of one is a recolour of each
        FRB.GraphVarApply([], lambda: {obj: [t for t in TEXTURES if SKIN.hashes.get([MOD_TYPE_OF[t[0]], t[1]], version, False) is not None
                                             and SKIN.hashes.get([MOD_TYPE_OF[t[0]], t[1]], version, False)
                                                 == SKIN.hashes.get([MOD_TYPE_OF[obj[0]], obj[1]], version, False)] or [obj]
                                       for obj in TEXTURES}, "sameTexture"),
        # where each slot draws (None: a slot with no section)
        FRB.GraphVarApply([], lambda: {s: parser.commandGraphs[s].usedWhere(FRB.IniSectionGraph.drawUse, endIfUnused = True)
                                       if parser.commandGraphs.get(s) and not parser.commandGraphs[s].isEmpty() else None
                                       for s in SLOT_OBJS}, "drawnWhere"),

        # ---- her game files, then each rule
        named("everyFile", FRB.GraphVarApply([], lambda: list(FILES), "files")),
        # a file recolouring her textures by hash and binding none of her mesh (no linked .ini binding it): her game files
        # ARE the mesh it draws
        FRB.GraphVarApply([ROWS, "bindsMesh", "linkedBuffers"], lambda rows, mesh, linked: not mesh and not linked
                          and bool(C.rowsOf(rows, TEXTURES, [K.This])), "recolourOnly"),
        # a file binding none of her mesh (icons, a watcher of her position) downloads nothing
        named("drawsMesh", FRB.GraphVarFilter("files", ["bindsMesh", "recolourOnly"], lambda f, mesh, only: mesh or only)),
        # each texture at its role's register: by name, the target's (the remap by name sends it there); else its layout's
        named("atLayout", FRB.GraphVarApply(["files", "readings"], lambda files, readings: {(f.component + f.obj, f.role):
            (TARGET_ROLES if readings[(f.component, f.obj)].named else readings[(f.component, f.obj)].roles).of(f.role) or PLAIN_FREE
            for f in files if any(f.texture)}, "regs")),
        # a texture its slot binds itself before every draw, in every state it draws in: its own binding stays, and her
        # game file is not needed
        named("notSelfBound", FRB.GraphVarFilter("files", ["readings"], lambda f, readings: not (any(f.texture)
            and parser.commandGraphs.get((f.component, f.obj)) and not parser.commandGraphs[(f.component, f.obj)].isEmpty()
            and not parser.commandGraphs[(f.component, f.obj)].uncoveredWhere(FRB.IniSectionGraph.drawUse, lambda key, value:
                True if readings[(f.component, f.obj)].bindsRole(f.role, key, value) else None, endIfUnused = True).isSatisfiable()))),
        # what binds each texture's role otherwise, each under its own `if`: a recolour's `this =` (her draws never bind her
        # own textures on the target, so the override would never fire) ...
        FRB.GraphVarApply([ROWS, "sameTexture"], lambda rows, same: {(f.component + f.obj, f.role): [
            C.Row.conditioned(N.boundResource(r.value.strip()), r.condition) for r in C.rowsOf(rows, same[f.texture], [K.This])]
            for f in FILES if any(f.texture)}, "recolourBindings"),
        # ... and what a DONOR binds the role with, where the mod binds the slot's buffers (else her UVs are the game's,
        # on the game's atlas)
        FRB.GraphVarApply([ROWS, "readings", "linkedBuffers"], lambda rows, readings, linked: {(f.component + f.obj, f.role): [
            C.Row.conditioned(N.boundResource(r.value.strip()), r.condition) for r in C.rowsOf(rows, [DONOR[(f.component, f.obj)]])
            if readings[DONOR[(f.component, f.obj)]].bindsRole(f.role, r.key, r.value)]
            for f in FILES if any(f.texture) and (f.component, f.obj) in DONOR
            and (linked or bool(C.rowsOf(rows, [(f.component, POSITION_OBJ)])))}, "donorBindings"),
        # the later binding keeping the last word where the slot draws; a recolour adopted from a linked .ini: its first
        # `this` alone, everywhere
        named("boundByMod", FRB.GraphVarApply(["files", "regs", "recolourBindings", "donorBindings", "adopted", "sameTexture", "drawnWhere"],
            lambda files, regs, recolour, donor, adopted, same, drawn: {key:
                (C.Row.conditioned(recolour[key][0].value, None, regs[key]), *C.lastWord(donor.get(key, []), drawn[(f.component, f.obj)], regs[key]))
                if recolour[key] and any(obj in (adopted or ()) for obj in same[f.texture]) else
                tuple(C.lastWord(recolour[key] + donor.get(key, []), drawn[(f.component, f.obj)], regs[key]))
                for f in files if any(f.texture) for key in [(f.component + f.obj, f.role)]}, "modBindings")),
        # a slot the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards
        named("notUndrawn", FRB.GraphVarFilter("files", [ROWS], lambda f, rows: not ((f.component, f.obj) in SLOT_OBJS
            and not C.rowsOf(rows, [(f.component, f.obj)])
            and bool(C.rowsOf(rows, [(f.component, POSITION_OBJ)]))
            and bool(C.rowsOf(rows, [(f.component, IB_OBJ)], [K.Handling], K.Skip))))),
        # her normal maps only on a target that reads one
        named("readByTarget", FRB.GraphVarFilter("files", [], lambda f: TARGET_NORMAL or f.role != FRB.TexRegLayout.NormalMap)),
        # a file whose buffers a linked .ini binds: only its own slots
        named("notSiblingSupplied", FRB.GraphVarFilter("files", [ROWS, "linkedBuffers"], lambda f, rows, linked: not linked
            or bool(C.rowsOf(rows, [(c.name, POSITION_OBJ) for c in COMPONENTS]))
            or ((f.component, f.obj) in SLOT_OBJS and bool(C.rowsOf(rows, [(f.component, f.obj)]))))),
        # NO `notUnneeded` (keqingList.py's): a merged master's branch with no ib of its own still gets her game ib, so that
        # variant draws the whole skin from her game files

        # ---- what binds each file kept:
        #   fetched: the rows her game file is downloaded for -- downloads on, no binding of the mod's in every state
        #   bound <row>: a texture row's lines -- her game file where fetched, then the mod's bindings, each under its `if`
        #   gameDraw: her game's draw (the first component's ib and vertex limit) where the mod draws her and writes none
        #   invented: the objects given a section carrying their identity: gameDraw, and (downloads on) those with files and no section
        FRB.GraphVarApply(["files", "downloadsOn", "modBindings"], lambda files, on, bindings: {(f.component + f.obj, f.role)
                          for f in files if on and not any(C.covers([b]) for b in bindings.get((f.component + f.obj, f.role), ()))},
                          "fetched"),
        *[FRB.GraphVarApply(["files", "fetched", "regs", "modBindings"], lambda files, fetched, regs, bindings, file = file,
              key = (file.component + file.obj, file.role): next((C.templateOf(
              ([C.Row.conditioned(file.reference(SOURCE), None, regs[key])] if key in fetched else []) + list(bindings.get(key, ())), z3)
              for f in files if (f.component + f.obj, f.role) == key and (key in fetched or bindings.get(key))), None),
              f"bound {file.component}{file.obj}/{file.role}")
          for file in FILES if any(file.texture)],
        FRB.GraphVarApply(["files", ROWS], lambda files, rows: {obj for obj in GAME_DRAW if files
                          and not C.rowsOf(rows, [obj])}, "gameDraw"),
        FRB.GraphVarApply(["files", ROWS, "downloadsOn", "gameDraw"], lambda files, rows, on, gameDraw: gameDraw | ({
                          (f.component, f.obj) for f in files if not C.rowsOf(rows, [(f.component, f.obj)])
                          and classifier.identityOf((f.component, f.obj))} if on else set()), "invented"),

        # ---- the files referenced: an invented section first, her buffers and ibs where the mod binds none (an ib once per
        #      section binding none, at its top and before its draw; a buffer on every part missing it), then each texture
        #      row's lines at the top of its object's sections (after the fills, which never see their `if`s)
        *[named("invent", FRB.GraphCreate((0, *obj), z3 = z3, plainSections = [(N.getTextureOverrideRemapFix(*obj, SOURCE),
                                                                                  classifier.identityOf(obj))],
                                          onlyWhen = "invented", onlyWhenKey = obj)) for obj in OBJS],
        *[named("fetch", FRB.GraphGroupEdit([{(f.component, f.obj): [
              FRB.RegFillMissing(f.reg, [(f.reg, f.reference(SOURCE))], FRB.RegFillMissingMode.TopdownCover, dependOnDownload = True,
                                 coverOnlyUncovered = True, bindBefore = K.DrawIndexed)
              if f.perSection else
              FRB.RegFillMissing(f.reg, [(f.reg, f.reference(SOURCE))] + list(f.refKVPs), FRB.RegFillMissingMode.FillMissing,
                                 dependOnDownload = True, everyMissingPart = True)]}],
              onlyWhen = "fetched", onlyWhenKey = (f.component + f.obj, f.role)))
          for f in FILES if not any(f.texture)],
        *[named("bind", FRB.GraphGroupEdit([{(f.component, f.obj): [FRB.RegIfTemplateAdd(position = FRB.RegIfTemplateAdd.Position.Top,
                                                                    templateVariable = f"bound {f.component}{f.obj}/{f.role}")]}]))
          for f in FILES if any(f.texture)]])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    z3, fromVersion, toVersion = iniFile.z3Ctx, iniFile.fromVersion, iniFile.toVersion

    return FRB.GIMIFixer(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, graphGroupEdits = [
        # ---- decisions
        #   shifts: of the slots read in the normal-map layout, the ones moved by position (their names cannot be believed)
        #   carriesNothing: no slot of hers is drawn here, and neither her face, a side mesh nor her position (a watcher) is matched
        #   downloads: the game files the parser fetched
        #   noBuffers: downloads off and no linked .ini binding them: the slots whose component binds no buffers here (all of
        #     them when the first component binds none) -- drawn, their ib would index the game's vertices
        #   drawsNothing: every slot has nothing to draw, so her game's draw is left to the game
        #   watchers: the `$var = ...` lines of her later components' position sections, which go -- written into the
        #     first component's, which goes into every file
        #   texFxGuards: the mod calls TexFx and carries anything: each target object no slot lands on (her dress) would serve
        #     a TexFx request the mod's last draw left pending with its own outline draw, drawing its whole ib over the merged
        #     buffers
        C({(0, *obj): lambda key: True for obj in OBJS}, into = FIX_ROWS, withConditions = True),
        FRB.GraphVarApply(["normalLayout", "byName"], lambda normal, byName: normal - byName, "shifts"),
        FRB.GraphVarApply([FIX_ROWS], lambda rows: not C.rowsOf(rows, CARRIED, [K.Hash]), "carriesNothing"),
        FRB.GraphVarApply(["files", "fetched"], lambda files, fetched: {("download", f.name) for f in files or []
                          if (f.component + f.obj, f.role) in (fetched or set())}, "downloads"),
        FRB.GraphVarApply([ROWS, "downloadsOn", "linkedBuffers"], lambda rows, on, linked: set() if on or linked else
            {slot for slot in SLOT_OBJS if not C.rowsOf(rows or [], [(slot[0], POSITION_OBJ)])
             or not C.rowsOf(rows or [], [(FIRST.name, POSITION_OBJ)])}, "noBuffers"),
        FRB.GraphVarApply(["noBuffers"], lambda none: set(SLOT_OBJS) <= set(none or ()), "drawsNothing"),
        FRB.GraphVarApply([FIX_ROWS], lambda rows: C.distinctRows(
            [r for r in C.rowsOf(rows or [], [(c.name, POSITION_OBJ) for c in COMPONENTS[1:]]) if r.key.strip().startswith("$")],
            [r for r in C.rowsOf(rows or [], [(FIRST.name, POSITION_OBJ)]) if r.key.strip().startswith("$")]), "watcherRows"),
        FRB.GraphVarApply(["watcherRows"], lambda rows: C.templateOf(rows, z3) if rows else None, "watchers"),
        FRB.GraphVarApply(["carriesNothing"], lambda nothing: FRB.TexFxLayout.calledIn(iniFile) and not nothing, "texFxGuards"),

        # 1. each game file the parser fetched, declared once over every object naming it, in the order of the parser's
        #    decided `files` (none with downloads off); then each resource an adopted section binds; then a file carrying
        #    nothing of hers writes nothing
        *[named("declare", FRB.ResRegCollect(
              srcRegs = {(0, f.component, f.obj): [g.reg for g in rows if (g.component, g.obj) == (f.component, f.obj)] if f.reg else TEX_REGS
                         for f in rows},
              resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name), {
                  rows[0].reference(SOURCE): FRB.FileDownloadCreate.File(rows[0].resourceKVPs, rows[0].fixedName(), rows[0].url())})},
              resPredicates = {(0, f.component, f.obj): lambda reg, value, d, resource = rows[0].reference(SOURCE): value.strip() == resource
                               for f in rows},
              onlyWhen = "downloads", onlyWhenKey = ("download", name)))
          for name, rows in {f.name: [g for g in parser.parseData.variables()["files"] if g.name == f.name]
                             for f in (parser.parseData.variables()["files"] if iniFile.downloadMode != FRB.DownloadMode.Disabled
                                       and "files" in parser.parseData.variables() else [])}.items()],
        named("declareRefs", FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, "adoptedRefs"), z3 = z3,
                                             plainSections = lambda: FRB.EditScope.parseData().variables()["adoptedRefs"] or [])),
        named("writeNothing", FRB.GraphGroupRemove(onlyWhen = "carriesNothing")),

        # 2. every slot onto Lumine's plain layout: by NAME where its names can be believed (the normal map dropped), else a
        #    normal-map slot shifted down; and its TexFx calls switched to the plain variants
        named("byName", FRB.GraphGroupEdit([{s: [FRB.RegRemove(FRB.TexRegLayout.removeNormalMap(TEX_REGS)),
                                                 FRB.RegRemap(FRB.TexRegLayout.byName(TARGET_ROLES, TEX_REGS))] for s in SLOT_OBJS}],
                                           onlyObjsIn = "byName")),
        named("shift", FRB.GraphGroupEdit([{s: [*[FRB.RegRemove({reg: None}) for reg in SHIFT.removed],
                                                FRB.RegRemap({a: [b] for a, b in SHIFT.moves})] for s in SLOT_OBJS}],
                                          onlyObjsIn = "shifts")),
        named("texFxLayout", FRB.GraphGroupEdit([{s: FRB.TexFxLayout.switches(False) for s in SLOT_OBJS}], onlyObjsIn = "normalLayout")),

        # 3. each slot SPLITS names: a copy of the slot it comes from (renamed after it), and that slot's ib split between the
        #    two by one of its textures (IbSplitGroupResource): the triangles whose texel of the role is in the ranges go to
        #    the split slot, the rest stay, per state -- each half in place, so the mod's draws hold for both
        *[step for slot, (src, role, ranges) in SPLITS.items() for step in named("splits", [
            FRB.GraphCopy((0, *src), (0, *slot)),
            FRB.GraphGroupEdit([{slot: [FRB.GraphRename(lambda section, name = slot[1]: section + name)]}]),
            *[FRB.ResGroupCollect(["split"],
                  {(0, slot[0], slot[1] + "Ib" + half): {(0, *obj): K.Ib},
                   (0, slot[0], slot[1] + "UV" + half): {(0, slot[0], TEXCOORD_OBJ): K.Vb1},
                   (0, slot[0], slot[1] + "Texture" + half): {(0, *src): TARGET_ROLES.of(role)}},
                  {(0, slot[0], slot[1] + "Ib" + half): {"split": FRB.BufReplace((0, slot[0], slot[1] + "Ib" + half), "ib", half,
                                                                                 extraKVPs = [(K.Format, K.FormatR32UInt)], filePerSection = True)},
                   (0, slot[0], slot[1] + "UV" + half): {"split": FRB.ResIdentity((0, slot[0], slot[1] + "UV" + half), resType = "texcoord")},
                   (0, slot[0], slot[1] + "Texture" + half): {"split": FRB.ResIdentity((0, slot[0], slot[1] + "Texture" + half), resType = "texture")}},
                  {"split": lambda query, isBuilt, obj = obj, taken = half == "Taken": FRB.IbSplitGroupResource(obj[0] + obj[1] + "Split",
                      FRB.IbSplitConfig(ranges, FRB.GIMIClassicFixer.texcoordLayout(next(c for c in COMPONENTS if c.name == slot[0]).texcoordStride),
                                        taken = taken), isBuilt)},
                  optionalResTypes = [(0, slot[0], slot[1] + "UV" + half), (0, slot[0], slot[1] + "Texture" + half)],
                  inputResTypes = [(0, slot[0], slot[1] + "UV" + half), (0, slot[0], slot[1] + "Texture" + half)], id = 0)
              for obj, half in [(slot, "Taken"), (src, "Rest")]]])],

        # 4. THE BUFFERS MERGED, one set per state of the mod's toggles: each component's blend, position and texcoord (the
        #    first component's take the merged ones, the texcoord at TEXCOORD_STRIDE, padded from TEXCOORD_PAD_FROM; the
        #    others' are read only, and may be missing in a state), and the ib of each slot past the first component (written
        #    32-bit, once per section naming it); 5. the merged vertex count, read off the groups step 4 registered (none when
        #    nothing merged)
        named("bufferMerge", FRB.ResGroupCollect(["merge"],
            {**{(0, f.component, f.obj + "Merged"): {(0, f.component, f.obj): f.reg} for f in BUFFERS},
             **{(0, slot[1], slot[2] + "IbMerged"): {slot: K.Ib} for slot in SLOT_REMAP if slot[1] != FIRST.name}},
            {**{(0, f.component, f.obj + "Merged"): {"merge": FRB.BufReplace((0, f.component, f.obj + "Merged"), f.obj,
                                                      extraKVPs = [(K.Stride, str(TEXCOORD_STRIDE))] if f.obj == TEXCOORD_OBJ else [])
                                                      if f.component == FIRST.name else
                                                      FRB.ResIdentity((0, f.component, f.obj + "Merged"), resType = f.obj)} for f in BUFFERS},
             **{(0, slot[1], slot[2] + "IbMerged"): {"merge": FRB.BufReplace((0, slot[1], slot[2] + "IbMerged"), "ib", targets[0][2],
                    extraKVPs = [(K.Format, K.FormatR32UInt)], filePerSection = True)}
                for slot, targets in SLOT_REMAP.items() if slot[1] != FIRST.name}},
            {"merge": lambda query, isBuilt: FRB.VGMergeGroupResource(SOURCE + toModName + "Buffers", isBuilt = isBuilt, components = [
                FRB.VGMergeComponentFiles(FRB.VGMergeComponentSpec(c.name, SKIN.vgRemaps.get([SOURCE, c.name, toModName, ""], [fromVersion, toVersion])),
                                          vertexCount = c.vertexCount) for c in COMPONENTS],
                texcoordStride = TEXCOORD_STRIDE, texcoordPadFrom = TEXCOORD_PAD_FROM)},
            optionalResTypes = [(0, f.component, f.obj + "Merged") for f in BUFFERS if f.component != FIRST.name]
                               + [(0, slot[1], slot[2] + "IbMerged") for slot in SLOT_REMAP if slot[1] != FIRST.name],
            inputResTypes = [(0, f.component, f.obj + "Merged") for f in BUFFERS if f.component != FIRST.name], id = 0)),
        FRB.GraphVarApply([], lambda: max([g.vertexCount() for g in iniFile.getGroupedResources()
                                           if isinstance(g, FRB.VGMergeGroupResource)] or [None]), "mergedVertexCount"),
        FRB.GraphVarApply(["mergedVertexCount"], lambda count: None if count is None else f"{count},0", "mergedDraw"),

        # 6. every hash Lumine's (each component's under its own mod type name, a side mesh's under the skin's), each slot's
        #    index hers
        named("remapHashes", FRB.GraphGroupEdit([{
            **{slot: [FRB.RegAssetRemap({K.Hash: (SKIN.hashes, K.HashNotFound)}, toModName, MOD_TYPE_OF[slot[0]], fromVersion, toVersion),
                      FRB.RegNewVals({K.MatchFirstIndex: TARGET_TYPE.indices.get([toModName, "", obj], toVersion)})]
               for slot, obj in SLOT_TARGETS.items()},
            **{(c.name, kind): [FRB.RegAssetRemap({K.Hash: (SKIN.hashes, K.HashNotFound)}, toModName, c.modTypeName, fromVersion, toVersion)]
               for c in COMPONENTS for _, kind in FRB.GIMIParser.hashObjects()},
            **{side: [FRB.RegAssetRemap({K.Hash: (SKIN.hashes, None)}, toModName, SOURCE, fromVersion, toVersion)] for side in SIDES}}])),

        # 7. THE REMAP: the slots `noBuffers` picked dropped (a split slot with the slot it comes from; and her game draw where
        #    nothing draws); each slot onto its target object (SLOT_REMAP: a second slot of one object in a copy .ini); the
        #    first component's buffers onto hers and its position section, setting the `watchers`, into every file; her side
        #    meshes kept; the other components' buffers, the recolours' overrides and her face gone (it is not carried)
        *[named("dropSlots", FRB.GraphGroupRemap({(0, *slot): []}, onlyWhen = "noBuffers", onlyWhenKey = SPLITS[slot][0] if slot in SPLITS else slot))
          for slot in SLOT_TARGETS],
        named("dropGameDraw", FRB.GraphGroupRemap({(0, *obj): [] for obj in GAME_DRAW}, onlyWhen = "drawsNothing")),
        named("watch", FRB.GraphGroupEdit([{(FIRST.name, POSITION_OBJ): [FRB.RegIfTemplateAdd(templateVariable = "watchers")]}])),
        named("split", FRB.GraphGroupRemap({
            **{(0, c.name, kind): [(0, "", kind, lambda name: name)] if c.name == FIRST.name else []
               for c in COMPONENTS for _, kind in FRB.GIMIParser.hashObjects()},
            (0, FIRST.name, POSITION_OBJ): [(group, "", POSITION_OBJ, lambda name: name) for group in sorted({g for g, _ in DRAWN_AT})],
            **SLOT_REMAP,
            **{(0, *side): [(0, *side, lambda name: name)] for side in SIDES},
            (0, *FACE): [],
            **{(0, *obj): [] for obj in TEXTURES}})),

        # 8. every copied section its remap name
        named("renames", FRB.GraphGroupEdit([{
            **{("", obj): [FRB.GraphRename(lambda section: N.getRemapFixName(section, toModName))]
               for obj in TARGET_OBJS + [POSITION_OBJ, TEXCOORD_OBJ, OTHER_OBJ] + [side[1] for side in SIDES]},
            ("", IB_OBJ): [FRB.GraphRename(lambda section: N.getRemapIbName(section, toModName))],
            ("", BLEND_OBJ): [FRB.GraphRename(lambda section: N.getRemapBlendName(section, toModName))]}], everyGroup = True)),

        # 9. THE DRAWS: an object whose slot draws nothing drawn whole, the ib section's draw off, the blend skinning every
        #    merged vertex, the vertex limit raised to them
        named("draws", FRB.GraphGroupEdit([{
            **{("", obj): [FRB.RegFillMissing(K.DrawIndexed, "auto", fillMode = FRB.RegFillMissingMode.BottomCover,
                                              skipWhen = (K.Handling, K.Skip), onlyWhenAbsent = True)] for obj in TARGET_OBJS},
            ("", IB_OBJ): [FRB.RegRemove({K.DrawIndexed: None})],
            ("", BLEND_OBJ): [FRB.RegNewVals({}, fromVariables = {K.Draw: "mergedDraw"}),
                              FRB.RegFillMissing(K.Handling, K.Skip, fillMode = FRB.RegFillMissingMode.BottomCover),
                              FRB.RegFillMissing(K.Draw, "", fillMode = FRB.RegFillMissingMode.BottomCover, valueVariable = "mergedDraw")],
            ("", OTHER_OBJ): [FRB.RegNewVals({K.OverrideByteStride: str(TABLE.positionStride)}, fromVariables = {K.OverrideVertexCount: "mergedVertexCount"}),
                              FRB.RegFillMissing(K.OverrideByteStride, str(TABLE.positionStride), fillMode = FRB.RegFillMissingMode.BottomCover),
                              FRB.RegFillMissing(K.OverrideVertexCount, "", fillMode = FRB.RegFillMissingMode.BottomCover,
                                                 valueVariable = "mergedVertexCount")]}], everyGroup = True)),
        #    ...then the draw a GIMI export writes in a component's ib section (`handling = skip`, `drawindexed = auto`), which
        #    the ib section lost above: each target object drawn whole in the states the ib sections of the components drawn
        #    onto it drew in and it draws nothing itself -- per state, so a merged master's variant drawn that way still draws
        C({(group, "", obj): lambda key: FRB.IniSectionGraph.drawUse(key, "") == FRB.LineUse.Here for group, obj in DRAWN_AT},
          into = "targetDraws", withConditions = True),
        *[FRB.GraphVarApply([FIX_ROWS, "targetDraws"], lambda rows, drawn, group = group, obj = obj: C.whereUnless(
              C.rowsOf(rows or [], [(slot[1], IB_OBJ) for slot, targets in SLOT_REMAP.items() if targets == [(group, "", obj)]], [K.DrawIndexed]),
              [r for r in drawn or [] if tuple(r.graphId) == (group, "", obj)], "auto", K.DrawIndexed, z3), f"ibDrawRows {group}/{obj}")
          for group, obj in DRAWN_AT],
        *[FRB.GraphVarApply([f"ibDrawRows {group}/{obj}"], lambda rows: C.templateOf(rows, z3) if rows else None, f"ibDraws {group}/{obj}")
          for group, obj in DRAWN_AT],
        *[named("ibDrawn", FRB.GraphGroupEdit([{}] * group + [{("", obj): [FRB.RegIfTemplateAdd(
              position = FRB.RegIfTemplateAdd.Position.Bottom, templateVariable = f"ibDraws {group}/{obj}")]}]))
          for group, obj in DRAWN_AT],
        #    ...her game's draw skipped where the parser invented it
        named("skipGameDraw", FRB.GraphGroupEdit([{("", IB_OBJ): [FRB.RegFillMissing(K.Handling, K.Skip, fillMode = FRB.RegFillMissingMode.BottomCover)]}],
                                                 everyGroup = True, onlyWhen = "gameDraw", onlyWhenKey = (FIRST.name, IB_OBJ))),
        #    ...and where `texFxGuards`, on each object of hers no slot lands on, a section withdrawing the pending TexFx
        #    request: TexFx leaves that draw to the game's own shader
        *[named("guards", FRB.GraphCreate((0, "", obj + "TexFxGuard"), z3 = z3, plainSections = [
              (N.getTextureOverrideRemapFix("", obj + "TexFxGuard", toModName), FRB.GIMIFixer.texFxGuardKeys(
                  TARGET_TYPE.hashes.get([toModName, "ib"], toVersion), TARGET_TYPE.indices.get([toModName, "", obj], toVersion)))],
              onlyWhen = "texFxGuards"))
          for obj in UNLANDED],

        # 10. NNFix: the mod's own ORFix / NNFix calls go, and NNFix is called once on each path before its draw; GIMI's old
        #     reflection keys go too
        named("removeFixCalls", FRB.GraphGroupEdit([{("", obj): [FRB.RegRemove({K.Run: lambda _i, val: FRB.GIMIFixer.isFixLibraryCall(val)})]
                                                     for obj in TARGET_OBJS}], everyGroup = True)),
        named("reflectionKeys", FRB.GraphGroupEdit([{("", obj): [FRB.RegRemove({key: None for key in FRB.GIMIFixer.reflectionKeys()})]
                                                     for obj in TARGET_OBJS}], everyGroup = True)),
        named("addsFix", FRB.GraphGroupEdit([{("", obj): [FRB.RegDelimitedAdd([(K.Run, K.NNFixPath)], {K.DrawIndexed: []},
                                                                               mode = FRB.RegDelimitedAddMode.PerPath)]
                                              for obj in TARGET_OBJS}], everyGroup = True))])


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
