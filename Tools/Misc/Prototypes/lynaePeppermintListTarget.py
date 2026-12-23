#
# ===== lynaePeppermintList (target shape) =====
#
# LynaePeppermint -> Lynae (WuWa), the reverse of lynaeListTarget.py and in its shape: a WWMIParser with a classifier and ONE
# list of edits, a WWMIFixer with ONE list of edits around ONE GraphGroupRemap. Every rule is a named step over what the mod
# writes (GraphCollect rows); WWMIParser / WWMIFixer / WWMISections hold only WWMI's FACTS. Every hash, register, pass,
# shader and vertex group is read from the versioned asset tables at the run's versions.
#
# What this direction has that the forward one does not: her shirt and coat drawn SEE-THROUGH by her own game shaders, held
# back until Lynae's upper body has drawn (WWMISections.ShaderDraw's afterTarget), over a body that marks itself in the
# stencil (a `ps = null` draw after it), and the overworld's black shirt of Lynae's skipped.
#
#   py -3 lynaePeppermintListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
#

import argparse
import functools
import operator
import os
import posixpath
import struct

import FixRaidenBoss2 as FRB

K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect
R, W, WS = FRB.WWMIParser, FRB.WWMIFixer, FRB.WWMISections
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
ROWS, DECLARED, THIS, LINKED = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked"
TEXTURE = FRB.IniGraphModObjKeywords.Texture

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "LynaePeppermint", "Lynae"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot; SAME_FILE: a second section on its slot, in the mod's own file (a copy .ini never
# fills the shape-keyed positions a mod with custom shape keys draws from). Her coat and shirt go through Lynae's LOWER body:
# they have to draw after the body they show, and Lynae draws her jacket slot before her upper body
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component3",
         "component4": "component4", "component5": "component4", "component6": "component4", "component7": "component7"}
SAME_FILE = ["component5", "component6"]

# each section's texture list: the draw whose registers it binds (Lynae's slot, or her own component's where her own shader
# draws it) and the mod's roles on it
MAIN = {"component0": (TARGET, "component0", ["bangsMask", "bangsDiffuse", "hairShadeRamp", "bangsStrand"]),
        "component1": (TARGET, "component1", ["hairMask", "hairDiffuse", "hairRamp", "hairShadeRamp", "hairStrand"]),
        "component2": (TARGET, "component2", ["faceDiffuse"]),
        "component3": (SOURCE, "component3", ["upperNormal", "upperMask", "upperDetail", "upperDiffuse", "jacketNoise", "upperFoil"]),
        "component4": (SOURCE, "component4", ["lowerNormal", "lowerMask", "lowerDetail", "lowerDiffuse", "jacketNoise", "jacketFoil"]),
        "component5": (SOURCE, "component5", ["pouchNormal", "pouchMask", "pouchDetail", "pouchDiffuse", "jacketNoise", "pouchFoil"]),
        "component6": (SOURCE, "component6", ["jacketNormal", "jacketMask", "jacketDiffuse", "jacketDetail", "jacketNoise", "jacketFoil"]),
        "component7": (TARGET, "component7", ["eyeIris", "eyeMask", "eyeDiffuse"])}

# ...and its list for Lynae's OTHER pass of the slot (an outline, the eye's second pass): (the mod's role, Lynae's name for the
# register). Her lower body's outline reads a mask and the diffuse: the mod's DIFFUSE goes at both (her own mask is a flat
# white, and with it the outline shell of a layered thigh drew as black bands)
OTHER = {"component0": [("bangsDiffuse", "bangsDiffuse")], "component1": [("hairDiffuse", "hairDiffuse")],
         "component3": [("upperDiffuse", "upperDiffuse")],
         **{c: [(diffuse, "outlineMask"), (diffuse, "lowerDiffuse")]
            for c, diffuse in [("component4", "lowerDiffuse"), ("component5", "pouchDiffuse"), ("component6", "jacketDiffuse")]},
         "component7": [("eyeMask", "eyeMask")]}

# a role the mod has no texture for is her game texture, downloaded -- but her eyes', the same textures on both skins
GAME_LEFT = ["eyeIris", "eyeMask", "eyeDiffuse"]

# her parts drawn with her OWN game shaders: the draw's name, its pass shaders (her game shader of each pass), the state of
# every pass, each pass's own state, and the game textures it reads besides its list (her ramp, downloaded)
BODY_STENCIL = [(K.DepthStencilStateMerge, "true"), (K.StencilEnable, "true"), (K.StencilRef, "14"), (K.StencilWriteMask, "0x8e"),
                (K.StencilFront, "always replace keep keep"), (K.StencilBack, "always replace keep keep")]
TWO_SIDED = [(K.RasterizerStateMerge, "true"), (K.Cull, "none")]
# the see-through pass writes some of the G-buffer and blends its base colour over the body where the body marked stencil
# bit 1; where it did not, the solid pass draws it opaque. 14 + the body mark, written through 0x8a
SHEER = [(K.DepthStencilStateMerge, "true"), (K.StencilEnable, "true"), (K.StencilRef, "15"), (K.StencilReadMask, "1"), (K.StencilWriteMask, "0x8a"), *TWO_SIDED]
SHEER_PASSES = [[(K.Mask + "[0]", "0"), (K.Mask + "[1]", "0x7"), (K.Mask + "[2]", "0x7"), (K.Mask + "[6]", "0"),
                 (K.BlendState + "[3]", "ADD SRC_ALPHA INV_SRC_ALPHA"), (K.Alpha + "[3]", "ADD ONE ZERO"),
                 (K.StencilFront, "equal replace keep keep"), (K.StencilBack, "equal replace keep keep")],
                [(K.Mask + "[0]", "0xf"), (K.Mask + "[1]", "0xf"), (K.Mask + "[2]", "0xf"), (K.Mask + "[6]", "0xf"),
                 (K.StencilFront, "not_equal replace keep keep"), (K.StencilBack, "not_equal replace keep keep")]]
OWN_SHADERS = {"component3": ("LynaePeppermintUpper", ["LynaePeppermintUpper"], BODY_STENCIL, [[]], ["ramp"]),
               "component4": ("LynaePeppermintLower", ["LynaePeppermintLower"], BODY_STENCIL + TWO_SIDED, [[]], ["ramp"]),
               "component5": ("LynaePeppermintSheerCoat", ["LynaePeppermintSheerCoat"] * 2, SHEER, SHEER_PASSES, ["ramp"]),
               # her solid jacket shader draws the opaque pass, as her own draw does first
               "component6": ("LynaePeppermintSheer", ["LynaePeppermintSheer", "LynaePeppermintSolid"], SHEER, SHEER_PASSES, ["ramp"])}

# a shader draw held back until a component's draws of the pass are made: her shirt and coat after Lynae's upper body, which
# makes two G-buffer draws a pass (the second fills what the first leaves where the coat's stencil is)
AFTER = {"component5": ("component3", 2), "component6": ("component3", 2)}

# the body the see-through passes show marks itself (bit 1) where it is the visible surface: a draw after its own
MARK = [(K.DepthStencilStateMerge, "true"), (K.DepthFunc, "equal"), (K.DepthWriteMask, "zero"), (K.StencilEnable, "true"), (K.StencilRef, "1"),
        (K.StencilWriteMask, "1"), (K.StencilReadMask, "0xff"), (K.StencilFront, "always replace keep keep"), (K.StencilBack, "always replace keep keep")]
MARKS = {"component3": MARK, "component4": MARK + TWO_SIDED}

# Lynae's meshes the mod replaces: her black top under the shirt, drawn in the overworld only
HIDDEN_MESHES = ["blackShirt"]

TARGET_LABELS = {"component0": "bangs", "component1": "hair", "component2": "face", "component3": "upper body",
                 "component4": "lower body", "component5": "jacket", "component6": "props (headphones, pin, ID card)", "component7": "eyes"}

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
NUMBER = {c: FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix) for c in SLOTS}
TARGET_OBJ = {c: (TARGET, SLOTS[c] + "_" + str(NUMBER[c])) if c in SAME_FILE else (TARGET, SLOTS[c]) for c in SLOTS}
TARGET_OBJS = list(TARGET_OBJ.values())

# each list line: (section, list kind, whose draw's registers, that draw's component, its name for the role, the mod's role)
LINES = ([(c, "", who, comp, role, role) for c, (who, comp, roles) in MAIN.items() for role in roles]
         + [(c, "Pass0", TARGET, SLOTS[c], layoutRole + "@other", role) for c, pairs in OTHER.items() for role, layoutRole in pairs])
ROLES = list(dict.fromkeys((c, role) for c, _, _, _, _, role in LINES))
LISTS = list(dict.fromkeys((c, kind) for c, kind, *_ in LINES))
LIST_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "Textures" + kind, TARGET) for c, kind in LISTS}
LINES_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "TextureLines" + kind, TARGET) for c, kind in LISTS}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in dict.fromkeys(role for _, role in ROLES)}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:]) for role in dict.fromkeys([line[-1] for line in LINES] + ["ramp"])}
TEXCOORD = K.Resource + N.getRemapFixName("TexcoordNoNaN", TARGET)
FILE_GRAPHS = [(0, "", "shaderBuffers"), (0, "", "shapeKeyFiles"), (0, "", "texcoordFile")]
AFTER_LIST = {first: N.getRemapFixName(K.CommandList + FRB.WWMINames.DrawAfter + str(NUMBER[first]), TARGET) for first, _ in AFTER.values()}
AFTER_LATCH = {first: "$" + N.getRemapFixName(FRB.WWMINames.DrawAfter + str(NUMBER[first]) + FRB.WWMINames.Latch, TARGET) for first in AFTER_LIST}


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    # the tables at the run's versions: each list line's register -- a part her own shader draws at the registers of that
    # shader's version (her copied game shaders are older than the game) -- where her own draws bind each role, which roles
    # are masks
    SHADER_AT = {c: S.gameShaders.versionOf(S.getGameShader(games[0], FROM, required = True), [SOURCE, "", games[0]]) for c, (_, games, *_) in OWN_SHADERS.items()}
    AT = [(c, kind, S.getTextureRegister(comp, layoutRole, SHADER_AT.get(c, FROM), required = True) if who == SOURCE else T.getTextureRegister(comp, layoutRole, TO, required = True), role)
          for c, kind, who, comp, layoutRole, role in LINES]
    SOURCE_REGS = {c: {reg: role for role in dict.fromkeys(role for d, kind, *_, role in LINES if kind == "" and d == c)
                       for reg in (S.getTextureRegister(c, role + "@rabbitfx", FROM), S.getTextureRegister(c, role, FROM))
                       if reg is not None} for c in SLOTS}
    MASKS = {role for c, role in ROLES if S.getTextureKind(c, role, FROM) == "Mask"}
    classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(S, FROM, roles = list(dict.fromkeys(role for _, role in ROLES)))

    parser = R(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
               keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount}, commandEdits = [
        # ---- what the mod writes: each resource's declaration (and [Present]'s reset); each component's keys with their
        #      `if`, here and in each linked .ini; the mod's overrides of her textures' hashes
        named("global", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({(0, "global", ""): [K.Filename, K.Type, K.Format, K.Stride, "post " + K.WWMIObjectDetected]}, into = DECLARED)),
        named("collect", C({(0, "global", ""): [K.Hash, K.FilterIndex]}, into = "passTagRows", withConditions = True)),
        named("global", FRB.GraphRemove([(0, "global", "")])),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = ROWS, withConditions = True)),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = LINKED, linked = True)),
        named("collect", C({(0, TEXTURE, role): [K.Hash, K.This] for _, role in ROLES}, into = THIS, withConditions = True)),

        # ---- the mod's own tags on her passes: a `filter_index` the mod gives one of her pass shaders (any version's
        #      DrawPasses row), per component: (the stage it tests, `vs` or `ps`; the tag). A binding the mod writes under
        #      `if vs == <tag>` means that pass of hers, which the fix draws as the target's: its condition is read with the
        #      stage set to the tag
        FRB.GraphVarApply(["passTagRows"], lambda rows: {c: [("ps" if key[2].endswith(".ps") else "vs", r.value.strip())
            for r in C.rowsOf(rows, ("global", ""), K.FilterIndex)
            for h in C.rowsOf(rows, ("global", ""), K.Hash) if h.section == r.section
            for key in S.drawPasses.getKeys(h.value.strip().lower()) if key[0] == SOURCE and key[1] == c] for c in SLOTS}, "passTags"),

        # ---- facts off the .ini
        #   merged: written for WWMI's merged skeleton (a vg_offset), so its bone ids are her merged skeleton's
        #   drawing: a component draws when a line of it draws, or runs a list this file does not hold (a library's)
        #   undrawn: one that draws nothing and skips the game's draw -- unless every component looks so
        #   draws: each component's own draws (not a called list's), by (index count, first index); roots: its sections
        #   bypassed: the buffers the mod's shared list rebinds; resets: its [Present] resets $object_detected
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, SOURCE_OBJS, K.WWMIVgOffset)), "merged"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj for obj in SOURCE_OBJS if C.rowsOf(rows, obj, K.DrawIndexed) or any(
            iniFile.getSection(r.value.strip()) is None and not R.isWWMICall(r.value) for r in C.rowsOf(rows, obj, K.Run))}, "drawing"),
        FRB.GraphVarApply([ROWS, "drawing"], lambda rows, drawing: {obj for obj in SOURCE_OBJS if drawing and obj not in drawing
                                                                    and C.rowsOf(rows, obj, K.Handling, K.Skip)}, "undrawn"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: sorted({r.value.strip() for r in C.rowsOf(rows, obj, K.DrawIndexed) if r.section == r.rootSection},
                                                            key = FRB.IniParseData.drawRangeOf) for obj in SOURCE_OBJS}, "draws"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: {r.rootSection for r in C.rowsOf(rows, obj)} for obj in SOURCE_OBJS}, "roots"),
        FRB.GraphVarApply([ROWS], lambda rows: [reg for reg in R.bypassableBuffers() if any(
            r.section.lower() == FRB.WWMINames.OverrideSharedResourcesList.lower() for r in C.rowsOf(rows, SOURCE_OBJS, reg))], "bypassed"),
        FRB.GraphVarApply([DECLARED], lambda rows: any(r.section == "Present" for r in C.rowsOf(rows, ("global", ""), "post " + K.WWMIObjectDetected, "0")),
                          "resets"),

        # ---- an undrawn component is none of this fix's (its target slot is hidden), and a component this file has no section
        #      of is no graph (an empty one still counts for `onlyWith`); a section that only WATCHES her vb0 is the fix's only in
        #      a file that draws none of her components
        *[named("undrawn", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "undrawn", onlyWhenKey = obj)) for obj in SOURCE_OBJS],
        named("undrawn", FRB.GraphFilter([(0, *obj) for obj in SOURCE_OBJS], lambda owner, part, i: True, removeEmptied = True)),
        named("watch", FRB.GraphFilter([(0, "", "watch")], lambda owner, part, i: not parser.parseData.collected(ROWS), removeEmptied = True)),

        # ---- what binds each of her roles in the mod, in the order 3DMigoto runs it, each under its own `if`: what the component
        #      binds at the role's register, then the mod's override of the role's hash, whose `this` has the last word where it
        #      fires -- a resource the mod could use only (its file in the folder and, for a mask, not flat); where this file
        #      binds none, what a LINKED .ini binds on the component's draw, its file declared by the fix
        #   drawnWhere: the states each component draws in, which the bindings are asked to cover -- WWMI runs a mod's sections
        #   only once it has detected the object (`$object_detected == 1`), and a variable takes only the values the mod gives it
        FRB.GraphVarApply([], lambda: {obj: where & FRB.Z3Predicate.valuesOf(z3, K.WWMIObjectDetected, FRB.Ranges([1]))
                                            & (iniFile.variableBounds() or FRB.Z3Predicate.trueValue(z3)) if where is not None else None
                                       for obj in SOURCE_OBJS for where in [parser.commandGraphs[obj].usedWhere(FRB.IniSectionGraph.drawUse, endIfUnused = True)
                                       if parser.commandGraphs.get(obj) and not parser.commandGraphs[obj].isEmpty() else None]}, "drawnWhere"),
        FRB.GraphVarApply([LINKED], lambda rows: dict(reversed([((c, role), os.path.relpath(path, iniFile.folder))
            for c, regs in SOURCE_REGS.items() for reg, role in regs.items() if (c, role) in ROLES
            for row in C.rowsOf(rows, ("", c), reg) for path in [row.iniFile.resourcePath(row.value)] if path is not None])), "linkedFiles"),
        #   a condition is read at $object_detected = 1: the mod's overrides fire from its component's
        #   TriggerResourceOverrides after the section sets it, while the fix's lists run before
        FRB.GraphVarApply([ROWS, THIS, "linkedFiles", "passTags"], lambda rows, this, linked, passTags: {(c, role): [C.Row.conditioned(resource,
            r.condition if r.condition is None else functools.reduce(operator.or_, [r.condition.withValue(K.WWMIObjectDetected, "1").withValue(stage, tag)
            for stage, tag in passTags[c] or [(K.WWMIObjectDetected, "1")]]))
            for r in C.rowsOf(this, (TEXTURE, role), K.This) + C.rowsOf(rows, ("", c), [reg for reg, ro in SOURCE_REGS[c].items() if ro == role])
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            and not (role in MASKS and FRB.TexThumbprint.channelIsConstant(path, 0))]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
        *[named("linkedFiles", FRB.GraphCreate((0, "ref", role), z3 = z3, sectionsOf = lambda group, role = role: [
              FRB.SectionText(z3, REF_NAME[role]).key(K.Filename, rel).build() for rel in [next((rel for (c, ro), rel in parser.parseData.variables()["linkedFiles"].items()
              if ro == role and any(r.value == REF_NAME[role] for r in parser.parseData.variables()["bindings"][(c, ro)])), None)] if rel] or None))
          for role in dict.fromkeys(role for _, role in ROLES)],
        #   drawn: the components with a draw
        FRB.GraphVarApply(["draws", "undrawn"], lambda draws, undrawn: {obj for obj in SOURCE_OBJS if obj not in undrawn and draws[obj]}, "drawn"),
        named("lines", FRB.GraphVarApply([], lambda: AT, "lines")),         # each list line's register, for the fixer
    ])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    found = parser.parseData.variables()          # what the parser decided (the fixer files its own decisions here too)
    # the tables at the run's versions: Lynae's slots; the skin's game textures; what her own shaders bind; her skeleton's
    # newest numbering (her mods' bone ids)
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    HASH = {role: h for role in DOWNLOAD if role not in GAME_LEFT for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    CBS = {c: S.getGameShaderBuffers(games[0], FROM) for c, (_, games, *_) in OWN_SHADERS.items()}
    READS = {c: [(S.getTextureRegister(c, read, S.gameShaders.versionOf(S.getGameShader(games[0], FROM, required = True), [SOURCE, "", games[0]]), required = True), DOWNLOAD[read])
                 for read in reads] for c, (_, games, *_, reads) in OWN_SHADERS.items()}
    NUMBERING = FRB.Version.parse(S.getSkeletonNumberings(FROM)[-1].version)
    BLEND_FILE = next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMIBlendBuffer, K.Filename)] if r), "")
    MESH_FOLDER = posixpath.dirname(BLEND_FILE.replace("\\", "/"))
    SHADER_FILE = {(c, p): posixpath.join(MESH_FOLDER, N.getRemapElementName("", name + (FRB.WWMINames.Pass + str(p) if games[p] != games[0] else ""), TARGET) + ".hlsl")
                   for c, (name, games, *_) in OWN_SHADERS.items() for p in range(len(games))}
    # the WWMI runtime's values: her merged skeleton, remapped into Lynae's numbering (once a frame on a latch where the mod
    # resets detection), the early passes' current pose read from vs-cb3 alone; the blend remap; each shader draw's list
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = True,
        latched = found["resets"], currentPoseInCb3Only = True, blendRemapBones = len(set(S.getVGRemap(TARGET, NUMBERING, TO, required = True).remap.values())),
        blendRemapForward = N.getRemapFixName(K.WWMIBlendRemapForwardBuffer, TARGET),
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])
    BLEND_REMAP = WS.BlendRemap(name = lambda name: N.getRemapFixName(name, TARGET), blendFile = N.getFixedBlendFile(BLEND_FILE, TARGET),
        remapFile = lambda which: posixpath.join(MESH_FOLDER, N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"),
        blendStride = 16, influences = 8, blendReg = K.WWMIBlendReg)
    DRAW_LIST = {(c, value): N.getRemapFixName(K.CommandList + OWN_SHADERS[c][0] + str(NUMBER[c]) + FRB.WWMINames.Draw + str(i), TARGET)
                 for c in OWN_SHADERS for i, value in enumerate(found["draws"][("", c)])}
    MARK_LIST = {(c, value): N.getRemapFixName(K.CommandList + FRB.WWMINames.Mark + str(NUMBER[c]) + FRB.WWMINames.Draw + str(i), TARGET)
                 for c in MARKS for i, value in enumerate(found["draws"][("", c)])}
    # a held-back draw waits for its component's draws only where the mod draws that component
    WAITS = {c: draws if ("", first) in found["drawn"] else 0 for c, (first, draws) in AFTER.items()}

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- the fix's files, each beside the mod's mesh: the shape keys in Lynae's order; her shaders' constants and code;
        #      the texcoords cleaned for Lynae's passes, only where that changes something; what the blend remap reads
        FRB.GraphVarApply([], lambda: {K.Resource + N.getRemapFixName(name + "Buffer", TARGET): FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, N.getRemapElementName("", name, TARGET) + ".buf"),
            makeBytes = lambda field = field: getattr(FRB.WWMIShapeKeys.reordered(FRB.WWMIShapeKeys.Files(*[iniFile.resourcePath(K.Resource + n + "Buffer")
                for n in ("ShapeKeyOffset", "ShapeKeyVertexId", "ShapeKeyVertexOffset")]), S.getShapeKeyRemap(TARGET, FROM, TO, required = True)), field))
            for name, fmt, stride, field in [("ShapeKeyVertexId", "DXGI_FORMAT_R32_UINT", "4", "vertexIds"), ("ShapeKeyVertexOffset", "DXGI_FORMAT_R16_FLOAT", "2", "vertexOffsets"),
                                             ("ShapeKeyOffset", "DXGI_FORMAT_R32G32B32A32_UINT", "16", "offsets")]}
            if all(parser.parseData.firstCollected(DECLARED, K.Resource + n + "Buffer", K.Filename) for n in ("ShapeKeyOffset", "ShapeKeyVertexId", "ShapeKeyVertexOffset"))
            else {}, "shapeKeyFiles"),
        FRB.GraphVarApply(["drawn"], lambda drawn: {K.Resource + N.getRemapFixName(OWN_SHADERS[c][0] + N.getRegTag(reg), TARGET): FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, K.FormatR32G32B32A32FloatDxgi)],
            file = posixpath.join(MESH_FOLDER, N.getRemapElementName("", OWN_SHADERS[c][0] + N.getRegTag(reg), TARGET) + ".buf"),
            bytes = struct.pack("<%dI" % len(words), *words)) for c in OWN_SHADERS if ("", c) in drawn for reg, words in CBS[c].items()}, "shaderBuffers"),
        FRB.GraphVarApply(["drawn"], lambda drawn: {SHADER_FILE[(c, p)]: S.getGameShader(game, FROM, required = True).encode("utf-8")
            for c, (_, games, *_) in OWN_SHADERS.items() if ("", c) in drawn for p, game in enumerate(games)}, "shaderSources"),
        FRB.GraphVarApply([], lambda: {TEXCOORD: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, TARGET + K.Remap + "Texcoord.buf"), bytes = cleaned)
            for fmt, stride in [tuple(next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, key)] if r), default)
                                      for key, default in ((K.Format, K.FormatR16G16Float), (K.Stride, "16")))]
            for cleaned in [FRB.TexcoordFile.cleanedBytes(iniFile.resourcePath(K.WWMITexcoordBuffer), int(stride), iniFile.resourcePath(K.WWMIIndexBuffer))]
            if cleaned is not None}, "texcoordFile"),
        FRB.GraphVarApply(["texcoordFile"], bool, "texcoordCleaned"),
        #   ...and -- a mod from before the merged skeleton -- its components lifted into her merged skeleton (VGRemaps
        #   component -> "", at her oldest numbering)
        FRB.GraphVarApply(["merged", ROWS], lambda merged, rows: FRB.WWMIBlend.RemapInputs(
            iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer") or "", S.getVGRemap(TARGET, NUMBERING, TO, required = True),
            FRB.WWMIBlend.RemapFiles(*[BLEND_REMAP.remapFile(which) for which in ("VertexVG", "Forward", "Reverse")]),
            None if merged or not iniFile.resourcePath(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(iniFile.resourcePath(K.WWMIIndexBuffer),
                {NUMBER[c]: [r for row in C.rowsOf(rows, ("", c), K.DrawIndexed) for r in [FRB.IniParseData.drawRangeOf(row.value.strip())] if r is not None] for c in SLOTS},
                {NUMBER[c]: [to for _, to in sorted(S.getVGRemap(SOURCE, FRB.Version.parse(oldest), FRB.Version.parse(oldest), c, "", required = True).remap.items())] for c in SLOTS
                 for oldest in [S.getSkeletonNumberings(FROM)[0].version]}))
            if iniFile.resourcePath(K.WWMIBlendBuffer) and iniFile.resourcePath(K.WWMIPositionBuffer) else None, "blendInputs"),
        FRB.GraphVarApply([], lambda: FRB.CustomShaderBackups(lambda reg: K.Resource + N.getRemapFixName("ShaderBackup" + N.getRegTag(reg), TARGET)), "backups"),

        # ---- per source component: its slot's merge and the blend remap after the shared list; each draw her own shader draws
        #      through its list, and the body's stencil mark after it
        named("textureListCalls", FRB.GraphGroupEdit([{obj: [
            FRB.RegSurroundedAdd([(K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[obj[1]]])), (K.Run, WS.blendRemapInitList(BLEND_REMAP))],
                                 {K.Run: lambda value: value.strip().lower() == FRB.WWMINames.OverrideSharedResourcesList.lower()}, {}, False),
            FRB.RegPartEdit(FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value, c = obj[1]: (
                [(K.Run, DRAW_LIST[(c, value.strip())])] if (c, value.strip()) in DRAW_LIST else [(key, value)])
                + ([(K.Run, MARK_LIST[(c, value.strip())])] if (c, value.strip()) in MARK_LIST else []), FRB.RegAnchorAdd.Placement.Replace),
                            lambda section, obj = obj: section in found["roots"][obj])]
            for obj in SOURCE_OBJS}])),

        # ---- the shared list parks each buffer it rebinds before rebinding it, and the cleanup list puts them back
        FRB.GraphVarApply(["bypassed"], bool, "bypassing"),
        named("bypass", FRB.GraphGroupEdit([{obj: [*[FRB.RegPartEdit(FRB.RegAnchorAdd([reg], lambda key, value, reg = reg:
                                                       [(K.Resource + N.getRemapFixName("Bypass" + reg.capitalize(), TARGET), K.Ref + " " + reg)],
                                                       FRB.RegAnchorAdd.Placement.Before, None, True, True),
                                                       lambda section: section.lower() == FRB.WWMINames.OverrideSharedResourcesList.lower())
                                                     for reg in found["bypassed"]],
                                                   FRB.RegPartEdit(FRB.RegAdd([(K.Run, WS.restoreListName(TARGET))], True, True),
                                                                   lambda section: section.lower() == FRB.WWMINames.CleanupSharedResourcesList.lower())]
                                             for obj in SOURCE_OBJS}], onlyWhen = "bypassing")),

        # ---- the fix's own sections, when the mod draws any of her components: the pass shaders' tags, the parked buffers'
        #      resources and their restore list, her merged skeleton, the blend remap, and Lynae's meshes the mod replaces
        named("fixSections", FRB.GraphCreate((0, "", "fixSections"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePass" + str(i), TARGET)).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(W.passOverrides(T, TO))],
            *WS.bypassSections(z3, [(reg, K.Resource + N.getRemapFixName("Bypass" + reg.capitalize(), TARGET)) for reg in found["bypassed"]],
                               WS.restoreListName(TARGET))])),
        named("skeleton", FRB.GraphCreate((0, "", "skeleton"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: WS.skeletonSections(z3, SKELETON, not found["merged"]))),
        named("blendRemap", FRB.GraphCreate((0, "", "blendRemap"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: WS.blendRemapSections(z3, BLEND_REMAP))),
        named("hiddenMeshes", FRB.GraphCreate((0, "", "hiddenMeshes"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            FRB.SectionText(z3, N.getRemapFixName(K.TextureOverride + TARGET + "HiddenMesh" + str(i), TARGET))
            .prefix("; a mesh of " + TARGET + "'s own outfit the mod replaces: skipped").key(K.Hash, T.hashes.get([TARGET, mesh], TO))
            .open(K.WWMIModEnabled).key(K.Handling, K.Skip).close().build() for i, mesh in enumerate(HIDDEN_MESHES)])),

        # ---- each section's texture lists: its lines, in register order, each the mod's binding of the role with the last word
        #      where its component draws -- her game texture first where those do not cover every state (a role with a game
        #      texture) -- and a list running them on the passes of the slot it goes to; a list with no line is none
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere"], lambda lines, bindings, drawnWhere: {(c, kind): [line
            for c2, kind2, reg, role in lines if (c2, kind2) == (c, kind) and drawnWhere[("", c)] is not None
            for where, mod in [(drawnWhere[("", c)], bindings[(c, role)])]
            for line in ([C.Row.conditioned(DOWNLOAD[role], None, reg)] if role in HASH and not C.covers(mod, where) else []) + C.lastWord(mod, where, reg)]
            for c, kind in LISTS}, "listLines"),
        *[named("textureLists", FRB.GraphCreate((0, "list" + kind, c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c, kind = kind: [
              FRB.SectionText(z3, LIST_NAME[(c, kind)]).open(W.passGuard(T, SLOTS[c], "other" if kind else "main", TO)).key(K.Run, LINES_NAME[(c, kind)]).close().build(),
              C.templateOf(found["listLines"][(c, kind)], z3, LINES_NAME[(c, kind)])] if found["listLines"][(c, kind)] else None))
          for c, kind in LISTS],

        # ---- each draw her own shader draws: a list running it on the slot's pass (where the pass binds the G-buffer's base
        #      colour), saving and putting back what it sets, and drawing plainly elsewhere; a held-back one waits for its
        #      component's draws of the pass, with the registers of its own list carried to then
        *[named("shaderDraws", FRB.GraphCreate((0, "shader", c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c: [
              section for i, value in enumerate(found["draws"][("", c)])
              for name, games, state, passes, _ in [OWN_SHADERS[c]]
              for draw in [WS.ShaderDraw(name = lambda kind, suffix, i = i, name = name: N.getRemapFixName(kind + name + str(NUMBER[c]) + FRB.WWMINames.Draw + str(i) + suffix, TARGET),
                                         draw = value, onPlan = W.passGuard(T, SLOTS[c], "main", TO), onlyWith = K.WWMIColourTarget, fallback = (K.DrawIndexed, value),
                                         passes = [[(K.Ps, SHADER_FILE[(c, p)]), *[(reg, K.Resource + N.getRemapFixName(name + N.getRegTag(reg), TARGET)) for reg in CBS[c]],
                                                    *READS[c], *state, *passes[p]] for p in range(len(games))],
                                         assigned = [*[(reg, "") for reg in CBS[c]], *READS[c], *state],
                                         afterTarget = K.WWMIColourTarget if WAITS.get(c) else "", afterDraws = WAITS.get(c, 0),
                                         afterCarried = list(dict.fromkeys(reg for c2, kind, reg, _ in found["lines"] if (c2, kind) == (c, ""))) if WAITS.get(c) else [])]
              for section in [*WS.shaderDrawSections(z3, draw, found["backups"]),
                              *([FRB.SectionText(z3, K.Constants).keys(WS.shaderDrawConstants(draw)).build()] if WAITS.get(c) else [])]] or None))
          for c in OWN_SHADERS],
        #   ...the list each awaited component's section runs before its cleanup list, once a game draw, running the draws held
        #   back for it
        *[named("shaderDraws", FRB.GraphCreate((0, "after", first), z3 = z3, onlyWith = ("", first), sectionsOf = lambda group, first = first: [
              FRB.SectionText(z3, AFTER_LIST[first]).open(AFTER_LATCH[first] + " == 0").key(AFTER_LATCH[first], "1")
              .keys([(K.Run, N.getRemapFixName(K.CommandList + OWN_SHADERS[c][0] + str(NUMBER[c]) + FRB.WWMINames.Draw + str(i) + "After", TARGET))
                     for c, (f, _) in AFTER.items() if f == first and WAITS[c] for i in range(len(found["draws"][("", c)]))]).close().build(),
              FRB.SectionText(z3, K.Constants).key(K.Global + " " + AFTER_LATCH[first], "0").build()]
              if any(f == first and WAITS[c] and found["draws"][("", c)] for c, (f, _) in AFTER.items()) else None))
          for first in AFTER_LIST],
        #   ...and the body's stencil mark: a draw with no pixel shader after the mod's own, on the slot's passes
        *[named("shaderDraws", FRB.GraphCreate((0, "mark", c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c: [
              section for i, value in enumerate(found["draws"][("", c)])
              for section in WS.shaderDrawSections(z3, WS.ShaderDraw(
                  name = lambda kind, suffix, i = i: N.getRemapFixName(kind + FRB.WWMINames.Mark + str(NUMBER[c]) + FRB.WWMINames.Draw + str(i) + suffix, TARGET),
                  draw = value, onPlan = W.passGuard(T, SLOTS[c], "main", TO), onlyWith = "", fallback = ("", ""),
                  passes = [[(K.Ps, "null"), *MARKS[c]]], assigned = MARKS[c]), found["backups"])] or None))
          for c in MARKS],
        named("shaderBackups", FRB.GraphCreate((0, "", "shaderBackups"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            found["backups"].section(reg) for reg in found["backups"].registers()])),

        # ---- each list runs from its component: the texture list first thing, the other pass's after the blend remap
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "")])], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = ("list", c))) for c in MAIN],
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "Pass0")])],
              {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)]}],
              onlyWith = ("listPass0", c))) for c in OTHER],
        #   ...and an awaited component runs its held-back draws' list before its cleanup list, clearing the latch after the draw
        *[named("afterShaders", FRB.GraphGroupEdit([{("", first): [FRB.RegAnchorAdd([K.Run], lambda key, value, first = first:
              [(K.Run, AFTER_LIST[first]), (K.Post + " " + AFTER_LATCH[first], "0")]
              if value.strip().lower() == FRB.WWMINames.CleanupSharedResourcesList.lower() else None, FRB.RegAnchorAdd.Placement.Before)]}],
              onlyWith = ("after", first))) for first in AFTER_LIST],

        # ---- the cleaned texcoords, where the clean changed anything: bound after the blend remap, in every remapped section
        named("cleanTexcoords", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)],
            {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)] for obj in SOURCE_OBJS}], onlyWhen = "texcoordCleaned")),

        # ---- the files: the cleaned texcoords; her game textures, wherever a list or a shader draw binds one; her shaders'
        #      constants and code; the shape keys in Lynae's order
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMITexcoordReg for obj in SOURCE_OBJS}, {"texcoord": FRB.FileAddCreate(FILE_GRAPHS[2], files = "texcoordFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == TEXCOORD for obj in SOURCE_OBJS})),
        *[named("declareDownloads", FRB.ResRegCollect({graph: lambda key: True for graph in [*[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "shader", c) for c in OWN_SHADERS]]},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FRB.DownloadTools.versionFolder(S.hashes.versionOf(h, [SOURCE, role])), SOURCE, "Texture" + h, FRB.FileExt.DDS))})},
              resPredicates = {graph: lambda key, value, d, role = role: value.strip() == DOWNLOAD[role]
                               for graph in [*[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "shader", c) for c in OWN_SHADERS]]}))
          for role, h in HASH.items()],
        named("shaderFiles", FRB.ResRegCollect({(0, "shader", c): list(CBS[c]) for c in OWN_SHADERS}, {"shaderBuffer": FRB.FileAddCreate(FILE_GRAPHS[0], files = "shaderBuffers")},
                                               resPredicates = {(0, "shader", c): FRB.ResRegCollect.skipsKeywords() for c in OWN_SHADERS})),
        named("shaderFiles", FRB.ResRegCollect({(0, "shader", c): K.Ps for c in OWN_SHADERS}, {"shaderSource": FRB.FileRefAdd(files = "shaderSources")},
                                               resPredicates = {(0, "shader", c): FRB.ResRegCollect.skipsKeywords() for c in OWN_SHADERS})),
        named("shapeKeys", FRB.GraphGroupEdit([{("", "shapekeyOffsets"): [FRB.RegNewVals({reg: K.Resource + N.getRemapFixName(name + "Buffer", TARGET) for reg, name in (
            (K.WWMIShapeKeyOffsetReg, "ShapeKeyOffset"), (K.WWMIShapeKeyVertexIdReg, "ShapeKeyVertexId"), (K.WWMIShapeKeyVertexOffsetReg, "ShapeKeyVertexOffset"))})]}])),
        named("shapeKeys", FRB.ResRegCollect({(0, "", "shapekeyOffsets"): [K.WWMIShapeKeyOffsetReg, K.WWMIShapeKeyVertexIdReg, K.WWMIShapeKeyVertexOffsetReg]},
                                             {"shapeKeys": FRB.FileAddCreate(FILE_GRAPHS[1], files = "shapeKeyFiles")})),

        # 1. THE REMAP: each component onto its target slot (SAME_FILE: a second section in the mod's own file); the hash-only
        #    objects onto themselves (the shape keys in the mod's own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0, *TARGET_OBJ[c], lambda name: N.getRemapFixName(name, TARGET))] for c in SLOTS},
            (0, "", "boneData"): [(0, "", "boneData", lambda name: N.getRemapFixName(name, TARGET), True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "watch"): [(0, TARGET, "watch", lambda name: N.getRemapFixName(name, TARGET))],
            **{graph: [graph + (lambda name: name, True)]
               for graph in [(0, "", "fixSections"), (0, "", "skeleton"), (0, "", "blendRemap"), (0, "", "hiddenMeshes"), (0, "", "shaderBackups"), *FILE_GRAPHS,
                             *[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "shader", c) for c in OWN_SHADERS], *[(0, "after", f) for f in AFTER_LIST],
                             *[(0, "mark", c) for c in MARKS], *[(0, "download", role) for role in HASH], *dict.fromkeys((0, "ref", role) for _, role in ROLES)]}})),

        # ---- each remapped section drops the lines that would undo the remap, and RabbitFX's; its numbers are its slot's
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegRemove(W.removedLines()), FRB.RegRemove(
            [*[(reg, None) for reg in FRB.RabbitFX.TextureKeys], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower()))])] for c in SLOTS}], everyGroup = True)),
        named("slotValues", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegNewVals({key: str(table.get([TARGET, "", SLOTS[c]], TO)) for key, table in
            [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts), (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
            for c in SLOTS}], everyGroup = True)),

        # ---- the hashes onto Lynae's, and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)] for obj in TARGET_OBJS + [(TARGET, "watch")]},
            **{("", obj): [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound), **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound)
                                                                                 for s in ("", "_batch0", "_batch1")}}, TARGET, SOURCE, FROM, TO),
                           FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: T.getShapeKeyDispatchSize(TO, required = True) for n in "01"})]
               for obj in ["boneData", "shapekeyOffsets", "shapekeyScale"]}}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: Lynae's own geometry skipped and its bones merged (by the slot's
        #      merge list too for a mod from before the merged skeleton)
        *[named("hideSections", FRB.GraphCreate((0, TARGET, "hide" + slot), z3 = z3, onlyWith = TARGET_OBJS,
              onlyWithout = [TARGET_OBJ[c] for c in SLOTS if SLOTS[c] == slot], sectionsOf = lambda group, n = n, slot = slot: [WS.hideSection(z3, WS.Hide(
                  name = K.TextureOverride + TARGET + slot[:1].upper() + slot[1:] + K.Remap + "Hide",
                  comment = "; nothing of the mod is drawn through " + TARGET + "'s " + TARGET_LABELS[slot] + " slot: the skin's own geometry is skipped and its bones still merged",
                  vb0Hash = T.hashes.get([TARGET, K.Vb0], TO), indexOffset = str(T.indices.get([TARGET, "", slot], TO)), indexCount = str(T.indexCounts.get([TARGET, "", slot], TO)),
                  vgOffset = str(T.vgOffsets.get([TARGET, "", slot], TO)), vgCount = str(T.vgCounts.get([TARGET, "", slot], TO)), slot = str(n),
                  legacyMergeList = "" if found["merged"] else WS.mergeListName(SKELETON, n), gameBones = WS.gameBones(SKELETON), mergeWindowList = N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET),
                  mergeSkeletonList = N.getRemapFixName(FRB.WWMINames.MergeSkeletonList, TARGET), stashed = []))]))
          for n, slot in enumerate(TARGET_SLOTS)],

        # ---- the frame's skeleton remap, latched on $object_detected where the mod's [Present] resets it: before each drawing
        #      section's `$object_detected = 1`
        named("latch", FRB.GraphGroupEdit([{obj: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(K.WWMIObjectDetected + " == 0")
                                                  .key(K.Run, N.getRemapFixName(K.CommandList + "RemapMergedSkeleton", TARGET)).close().build(),
                                                  FRB.RegIfTemplateAdd.Position.BeforeTopKey, K.WWMIObjectDetected, value = "1")]
                                            for obj in TARGET_OBJS + [(TARGET, "hide" + slot) for slot in TARGET_SLOTS]}], everyGroup = True, onlyWhen = "resets")),

        # ---- the blend, through her vertex group row onto Lynae's, in the remap's local ids, in every file -- the blend remap's
        #      three buffers written beside it from `blendInputs`
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = S.getVGRemap(TARGET, NUMBERING, TO, required = True),
                                              elements = lambda srcPath: FRB.BlendFile.byteElements(8), remapInputs = "blendInputs")},
            resPredicates = {(0, *obj): FRB.ResRegCollect.skipsKeywords() for obj in TARGET_OBJS}, everyGroup = True)),
        named("blend", FRB.GraphGroupRemap({(0, "", "blend"): [(0, "", "blend", lambda name: name, True)]})),
        named("rebind", FRB.GraphGroupEdit([{obj: [FRB.RegPartEdit(FRB.RegNewVals({K.WWMIBlendReg: N.getRemapBlendResourceName("", TARGET) + "Buffer"}),
            lambda section: section.lower().startswith(FRB.WWMINames.OverrideSharedResourcesList.lower()))] for obj in TARGET_OBJS}], everyGroup = True)),

        # ---- the parser's texture graphs are not written; and nothing of her found means nothing is written
        named("giveUp", FRB.GraphRemove([*[(0, TEXTURE, role) for _, role in ROLES], (0, TEXTURE, "")])),
        named("giveUp", FRB.GraphGroupRemove(onlyWithout = TARGET_OBJS + [(TARGET, "watch")])),
    ])
    fixer.copyHiddenSectionNames = {name for name in iniFile.getSectionNames() if name.startswith(K.TextureOverride)}
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal, fromVersion = None, toVersion = None):
    """Fixes the mods under 'folder' from SOURCE to TARGET with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode, fromModTypeIds = {S.modTypeId}, toModTypeIds = {T.modTypeId},
                                   **({"fromVersion": fromVersion} if fromVersion else {}), **({"toVersion": toVersion} if toVersion else {}))
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("folder")
    args.add_argument("--fromVersion", default = None)
    args.add_argument("--version", default = None)
    args.add_argument("--download", default = "Disabled", help = "the run's download mode: Disabled (the default), Normal or Always")
    args = args.parse_args()
    stats = fix(os.path.abspath(args.folder), getattr(FRB.DownloadMode, args.download.capitalize()),
                FRB.Version.parse(args.fromVersion) if args.fromVersion else None, FRB.Version.parse(args.version) if args.version else None)
    for path, error in stats.ini.skipped.items():
        print("SKIPPED", path, error)
