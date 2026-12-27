#
# ===== chisaParfaitList (target shape) =====
#
# ChisaParfait -> Chisa (WuWa) in lynaeListTarget.py's shape: a WWMIParser with a classifier and ONE list of edits, a
# WWMIFixer with ONE list of edits around ONE GraphGroupRemap. Every rule is a named step over what the mod writes
# (GraphCollect rows); WWMIParser / WWMIFixer / WWMISections hold only WWMI's FACTS. Every hash, register, pass, colour and
# vertex group is read from the versioned asset tables at the run's versions.
#
# The reverse of chisaListTarget.py. Chisa's merged skeleton is past 256 bones and the skin's row lands on 186 of her bones
# up to 418, so -- like Changli's -- her merged skeleton is remapped once a frame and the blend goes through a blend remap.
# The skin has eight slots and Chisa seven: her frilled panel goes through Chisa's upper body and her hip prop through her
# lower body, each a further section in the mod's own file. The other pass of Chisa's two body slots draws nothing of the
# mod, and every remapped draw reads a zero shape-key stream. The mod's own texture lines stay where it wrote them (a
# section may rebind between its draws), moved onto Chisa's registers, and a section that draws before it binds gets her
# game textures for those draws. Her body masks are repacked into Chisa's layout (the thighs her
# skirt hides marked skin), and her body diffuses' alpha clamped into the band Chisa's body pass reads.
#
#   py -3 chisaParfaitListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
#

import argparse
import functools
import operator
import os
import posixpath

import FixRaidenBoss2 as FRB

K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect
R, W, WS = FRB.WWMIParser, FRB.WWMIFixer, FRB.WWMISections
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
ROWS, DECLARED, THIS, LINKED, OVERRIDES, ALL = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked", "overrides", "all"
TEXTURE = FRB.IniGraphModObjKeywords.Texture
VERTEX_COUNT = K.Global + " " + K.WWMIMeshVertexCount

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "ChisaParfait", "Chisa"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot; SAME_FILE: a further section on its slot, in the mod's own file. Her frilled panel is
# cloth (Chisa's slot 5 draws with her hair shader), and her hip prop sits on Chisa's lower body
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component3",
         "component4": "component4", "component5": "component3", "component6": "component6", "component7": "component4"}
SAME_FILE = ["component5", "component7"]

# each component's texture list on Chisa's main pass: (the mod's role, Chisa's name for that register's role). Her detail
# code map and her sheens have no input on Chisa's shaders, and her face mask is left to Chisa's own (the same mesh, and hers
# draws a shadow wedge there)
MAIN = {"component0": [("frontHairMask", "frontHairMask"), ("frontHairDiffuse", "frontHairDiffuse"), ("frontHairNormal", "frontHairNormal")],
        "component1": [("hairMask", "hairMask"), ("hairDiffuse", "hairDiffuse"), ("hairRamp", "hairRamp"), ("hairNormal", "hairNormal")],
        "component2": [("faceDiffuse", "faceDiffuse")],
        "component3": [("upperNormal", "upperNormal"), ("upperMask", "upperMask"), ("upperDiffuse", "upperDiffuse")],
        "component4": [("lowerNormal", "lowerNormal"), ("lowerMask", "lowerMask"), ("lowerDiffuse", "lowerDiffuse")],
        "component5": [("panelNormal", "upperNormal"), ("panelMask", "upperMask"), ("panelDiffuse", "upperDiffuse")],
        "component6": [("irisDiffuse", "irisDiffuse"), ("eyeDiffuse", "eyeDiffuse")],
        "component7": [("propNormal", "lowerNormal"), ("propMask", "lowerMask"), ("propDiffuse", "lowerDiffuse")]}

# ...and its list for Chisa's other pass of the slot: the diffuse
OTHER = {"component0": [("frontHairDiffuse", "frontHairDiffuse")], "component1": [("hairDiffuse", "hairDiffuse")],
         "component3": [("upperDiffuse", "upperDiffuse")], "component4": [("lowerDiffuse", "lowerDiffuse")],
         "component5": [("panelDiffuse", "upperDiffuse")], "component7": [("propDiffuse", "lowerDiffuse")]}

# Chisa's slots whose other pass draws nothing of the mod (drawn there, her body showed as a ghost limb)
NO_DRAW = ["component3", "component4"]

# a role the mod has no texture for is her game texture, downloaded -- but these: the same textures on both skins, and her
# hair's ramp (a lookup the game's own serves)
SHARED = ["frontHairMask", "frontHairDiffuse", "frontHairNormal", "irisDiffuse", "eyeDiffuse", "hairRamp"]

# her masks mark regions, so a flat one is refused (the mod's UVs are hers, so her game mask lands right) -- and her hair's,
# where the mod ships a flat one, are left to the game (Chisa's hair mask is flat itself)
FLAT_REFUSED = ["upperMask", "lowerMask", "panelMask", "propMask", "hairMask", "frontHairMask"]
FLAT_LEFT = ["hairMask", "frontHairMask"]

# the texture edits: (the mod's role, the edit's name in the file it writes). The masks: R and G kept, B and A in Chisa's
# packing (her mask's MaterialColours); the diffuses: their alpha clamped into the band Chisa's body pass reads (NO TABLE
# YET: the ceiling is measured over both characters' body diffuses, the compiled config's too)
EDITS = {"upperMask": "Repack", "lowerMask": "Repack", "panelMask": "Repack", "propMask": "Repack",
         "upperDiffuse": "AlphaClamp", "lowerDiffuse": "AlphaClamp", "panelDiffuse": "AlphaClamp", "propDiffuse": "AlphaClamp"}
ALPHA_MAX = 119

# the thighs the skin's skirt hides, marked skin in the lower body's mask: the triangles of that component's islands running
# up past the hem, at or above it (a triangle by its centroid's height), grown a few texels. NO TABLE YET: the hem, its
# margin and the growth are measured literals (the compiled config's too)
THIGH_COMPONENT, THIGH_MASK, HEM, HEM_MARGIN, THIGH_GROW = "component4", "lowerMask", 72.0, 2.0, 4

# the blend's width on Chisa's draws, and its stride (NO TABLE YET, as Changli's)
INFLUENCES, BLEND_STRIDE = 8, 16

TARGET_LABELS = {"component0": "front hair", "component1": "hair", "component2": "face", "component3": "upper body", "component4": "lower body",
                 "component5": "ribbon and props", "component6": "eyes"}

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
NUMBER = {c: FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix) for c in SLOTS}
TARGET_OBJ = {c: (TARGET, SLOTS[c] + "_" + str(NUMBER[c])) if c in SAME_FILE else (TARGET, SLOTS[c]) for c in SLOTS}
TARGET_OBJS = list(TARGET_OBJ.values())
HASH_ONLY = [("", "boneData"), ("", "shapekeyOffsets"), ("", "shapekeyScale")]

# each list line: (component, list kind -- "" for the main pass, "game" for the main pass's draws before the mod's section binds,
# else "other" --, Chisa's type for the role, the mod's role)
LINES = ([(c, kind, layoutRole, role) for c, pairs in MAIN.items() for kind in ("", "game") for role, layoutRole in pairs]
         + [(c, "other", layoutRole + "@other", role) for c, pairs in OTHER.items() for role, layoutRole in pairs])
ROLES = list(dict.fromkeys((c, role) for c, _, _, role in LINES))
LISTS = list(dict.fromkeys((c, kind) for c, kind, _, _ in LINES))
SUFFIX = {kind: kind[:1].upper() + kind[1:] for _, kind in LISTS}
LIST_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "Textures" + SUFFIX[kind], TARGET) for c, kind in LISTS}
LINES_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "TextureLines" + SUFFIX[kind], TARGET) for c, kind in LISTS}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in dict.fromkeys(role for _, role in ROLES)}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:]) for role in dict.fromkeys(role for _, role in ROLES) if role not in SHARED}
TEXCOORD = K.Resource + N.getRemapFixName("TexcoordNoNaN", TARGET)
ZERO = K.Resource + N.getRemapFixName(FRB.WWMINames.ShapeKeyZero, TARGET)
FILE_GRAPHS = [(0, "", "texcoordFile"), (0, "", "zeroStreamFile")]


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    # the tables at the run's versions: each list line's register
    AT = [(c, kind, T.getTextureRegister(SLOTS[c], layoutRole, TO, required = True), role) for c, kind, layoutRole, role in LINES]
    THUMBS = S.getTextureThumbprints(FROM)      # her game textures' thumbprints
    classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(S, FROM, roles = list(dict.fromkeys(role for _, role in ROLES)))

    parser = R(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
               keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount}, commandEdits = [
        # ---- what the mod writes: each resource's declaration (its vertex count, and [Present]'s reset); each component's keys
        #      with their `if`, here and in each linked .ini; the mod's overrides of her textures' hashes
        named("global", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({(0, "global", ""): [K.Filename, K.Type, K.Format, K.Stride, VERTEX_COUNT, "post " + K.WWMIObjectDetected]}, into = DECLARED)),
        named("collect", C({(0, "global", ""): [K.Hash, K.This, K.FilterIndex]}, into = OVERRIDES, withConditions = True)),
        named("collect", C({(0, "global", ""): lambda key: True}, into = ALL)),
        named("global", FRB.GraphRemove([(0, "global", "")])),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = ROWS, withConditions = True)),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = LINKED, linked = True)),
        named("collect", C({(0, TEXTURE, role): [K.Hash, K.MatchPriority, K.This] for _, role in ROLES}, into = THIS, withConditions = True)),

        # ---- the mod's own tags on her passes: a `filter_index` the mod gives one of her pass shaders (any version's
        #      DrawPasses row), per component: (the stage it tests, `vs` or `ps`; the tag). A binding the mod writes under
        #      `if vs == <tag>` means that pass of hers, which the fix draws as the target's: its condition is read with the
        #      stage set to the tag
        FRB.GraphVarApply([OVERRIDES], lambda rows: {c: [("ps" if key[2].endswith(".ps") else "vs", r.value.strip())
            for r in C.rowsOf(rows, ("global", ""), K.FilterIndex)
            for h in C.rowsOf(rows, ("global", ""), K.Hash) if h.section == r.section
            for key in S.drawPasses.getKeys(h.value.strip().lower()) if key[0] == SOURCE and key[1] == c] for c in SLOTS}, "passTags"),

        # ---- where her own draws bind each role, in the layout of the game the mod was made for (its vb0's version, else the
        #      run's): the registers its own lines bind
        FRB.GraphVarApply([ROWS], lambda rows: next((v for r in C.rowsOf(rows, SOURCE_OBJS, K.Hash) for v in [S.hashes.versionOf(r.value.strip().lower(), [SOURCE, K.Vb0])]
                                                     if v is not None), FROM), "modVersion"),
        FRB.GraphVarApply(["modVersion"], lambda version: {c: {reg: role for role in dict.fromkeys(role for d, kind, _, role in LINES if not kind and d == c)
            for reg in (S.getTextureRegister(c, role + "@rabbitfx", version), S.getTextureRegister(c, role, version)) if reg is not None} for c in SLOTS}, "sourceRegs"),

        # ---- facts off the .ini
        #   merged: written for WWMI's merged skeleton (a vg_offset), so its bone ids are her merged skeleton's
        #   drawing: a component draws when a line of it draws, or runs a list this file does not hold (a library's)
        #   undrawn: one that draws nothing and skips the game's draw -- unless every component looks so
        #   draws: each component's own draws (not a called list's), by (index count, first index)
        #   texKeys: the texture registers each component's sections write, here and in the lists they run
        #   late: the texture registers each component's own sections bind only after one of them has drawn (those draws render
        #   with what the game bound) -- none where the mod replaces a texture by hash, which the game's binding then is
        #   bypassed: the buffers the mod's shared list rebinds; resets: its [Present] resets $object_detected
        #   noMesh: the file has sections of her components but declares no mesh (a recolour, a linked file of another's mod): no
        #   fix of its own. A file that only watches her vb0 is fixed
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, SOURCE_OBJS, K.WWMIVgOffset)), "merged"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj for obj in SOURCE_OBJS if C.rowsOf(rows, obj, K.DrawIndexed) or any(
            iniFile.getSection(r.value.strip()) is None and not R.isWWMICall(r.value) for r in C.rowsOf(rows, obj, K.Run))}, "drawing"),
        FRB.GraphVarApply([ROWS, "drawing"], lambda rows, drawing: {obj for obj in SOURCE_OBJS if drawing and obj not in drawing
                                                                    and C.rowsOf(rows, obj, K.Handling, K.Skip)}, "undrawn"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: sorted({r.value.strip() for r in C.rowsOf(rows, obj, K.DrawIndexed) if r.section == r.rootSection},
                                                            key = FRB.IniParseData.drawRangeOf) for obj in SOURCE_OBJS}, "draws"),
        FRB.GraphVarApply([ROWS], lambda rows: {c: sorted({r.key.strip() for r in C.rowsOf(rows, ("", c)) if r.key.strip().lower().startswith(K.TexRegPrefix)})
                                                for c in SLOTS}, "texKeys"),
        FRB.GraphVarApply([ROWS, OVERRIDES], lambda rows, overrides: {} if C.rowsOf(overrides, ("global", ""), K.This) else {c: list(dict.fromkeys(
            r.key.strip().lower() for r in root if r.key.strip().lower().startswith(K.TexRegPrefix) and any(d.section == r.section and (d.position, d.line) < (r.position, r.line)
            and (d.key == K.DrawIndexed or (d.key == K.Run and iniFile.getSection(d.value.strip()) is None and not R.isWWMICall(d.value))) for d in root)))
            for c in SLOTS for root in [[r for r in C.rowsOf(rows, ("", c)) if r.section == r.rootSection]]}, "late"),
        FRB.GraphVarApply([ROWS], lambda rows: [reg for reg in R.bypassableBuffers() if any(
            r.section.lower() == FRB.WWMINames.OverrideSharedResourcesList.lower() for r in C.rowsOf(rows, SOURCE_OBJS, reg))], "bypassed"),
        FRB.GraphVarApply([DECLARED], lambda rows: any(r.section == "Present" for r in C.rowsOf(rows, ("global", ""), "post " + K.WWMIObjectDetected, "0")),
                          "resets"),
        FRB.GraphVarApply([DECLARED, ROWS], lambda declared, rows: bool(rows) and not any(r.section.lower() == K.WWMIPositionBuffer.lower()
                                                                                          for r in C.rowsOf(declared, ("global", ""), K.Filename)), "noMesh"),

        # ---- an undrawn component is none of this fix's (its target slot is hidden), and a component this file has no section
        #      of is no graph (an empty one still counts for `onlyWith`); a section that only WATCHES her vb0 is the fix's only in
        #      a file that draws none of her components
        *[named("undrawn", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "undrawn", onlyWhenKey = obj)) for obj in SOURCE_OBJS],
        named("undrawn", FRB.GraphFilter([(0, *obj) for obj in SOURCE_OBJS], lambda owner, part, i: True, removeEmptied = True)),
        named("watch", FRB.GraphFilter([(0, "", "watch")], lambda owner, part, i: not parser.parseData.collected(ROWS), removeEmptied = True)),

        # ---- what binds each of her roles in the mod, in the order 3DMigoto runs it, each under its own `if`: what the
        #      component binds at the role's register, then the mod's overrides of the role's hashes, oldest hash first (only
        #      the game's current one fires, so the newest a mod overrides has the last word) and one hash's sections as
        #      3DMigoto runs them all, by match_priority then section name -- the last `this` has the last word where it fires --
        #      a resource the mod could use only (its file in the folder and, for FLAT_REFUSED, not flat); where this file binds
        #      none, what a LINKED .ini binds on the component's draw, its file declared by the fix
        #   drawnWhere: the states each component draws in, which the bindings are asked to cover -- WWMI runs a mod's sections
        #   only once it has detected the object (`$object_detected == 1`), and a variable takes only the values the mod gives it
        FRB.GraphVarApply([], lambda: {obj: where & FRB.Z3Predicate.valuesOf(z3, K.WWMIObjectDetected, FRB.Ranges([1]))
                                            & (iniFile.variableBounds() or FRB.Z3Predicate.trueValue(z3)) if where is not None else None
                                       for obj in SOURCE_OBJS for where in [parser.commandGraphs[obj].usedWhere(FRB.IniSectionGraph.drawUse, endIfUnused = True)
                                       if parser.commandGraphs.get(obj) and not parser.commandGraphs[obj].isEmpty() else None]}, "drawnWhere"),
        FRB.GraphVarApply([LINKED, "sourceRegs"], lambda rows, sourceRegs: dict(reversed([((c, role), os.path.relpath(path, iniFile.folder))
            for c, regs in sourceRegs.items() for reg, role in regs.items() if (c, role) in ROLES
            for row in C.rowsOf(rows, ("", c), reg) for path in [row.iniFile.resourcePath(row.value)] if path is not None])), "linkedFiles"),
        #   identified: a file that IS one of her game textures by its pixels (TextureThumbprints, at the API's thresholds) -- of a
        #   texture override of a hash none of her roles is (an older generation, a mod's own), or a .dds the mod declares and no
        #   line names: (that texture's role, the resource, its condition)
        FRB.GraphVarApply([OVERRIDES, THIS, ALL], lambda rows, this, everything: [(key[1], resource, condition) for resource, condition in
            [(iniFile.resourceNamed(r.value), r.condition) for r in C.rowsOf(rows, ("global", ""), K.This)
             if r.section not in {t.section for _, role in ROLES for t in C.rowsOf(this, (TEXTURE, role), K.This)}]
            + [(r.section, None) for r in C.rowsOf(everything, ("global", ""), K.Filename) if r.value.strip().lower().endswith(FRB.FileExt.DDS.lower())
               and not any(N.removeRefPrefix(v.value).strip().lower() == r.section.lower() for v in C.rowsOf(everything, ("global", "")))]
            if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            for found in [FRB.TexThumbprint.identifyFile(path, THUMBS, FRB.WWMIParser.ThumbprintSize, FRB.WWMIParser.IdentityMin, FRB.WWMIParser.IdentityGap)] if found
            for key in [S.hashes.getKey(found, None, [SOURCE, None], False)] if key and len(key) > 1], "identified"),
        #   a condition is read at $object_detected = 1: the mod's overrides fire from its component's
        #   TriggerResourceOverrides after the section sets it, while the fix's lists run before
        FRB.GraphVarApply([ROWS, THIS, "linkedFiles", "identified", "passTags", "sourceRegs"], lambda rows, this, linked, identified, passTags, sourceRegs: {(c, role): [C.Row.conditioned(resource,
            r.condition if r.condition is None else functools.reduce(operator.or_, [r.condition.withValue(K.WWMIObjectDetected, "1").withValue(stage, tag)
            for stage, tag in passTags[c] or [(K.WWMIObjectDetected, "1")]]))
            for r in sorted(C.rowsOf(this, (TEXTURE, role), K.This),
                key = lambda r: (-S.hashes.age(SOURCE, next(h.value.strip() for h in C.rowsOf(this, (TEXTURE, role), K.Hash) if h.section == r.section)),
                                 next((int(p.value) for p in C.rowsOf(this, (TEXTURE, role), K.MatchPriority) if p.section == r.section), 0), r.section)) + C.rowsOf(rows, ("", c), [reg for reg, ro in sourceRegs[c].items() if ro == role])
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            and not (role in FLAT_REFUSED and FRB.TexThumbprint.channelIsConstant(path, 0))]
            or [C.Row.conditioned(resource, condition) for idRole, resource, condition in identified if idRole == role]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
        #   flatLines: per (component, register its own lines bind a FLAT_REFUSED role at), the flat files they bind there
        FRB.GraphVarApply([ROWS, "sourceRegs"], lambda rows, sourceRegs: {(c, reg): {r.value.strip() for r in C.rowsOf(rows, ("", c), reg)
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            and FRB.TexThumbprint.channelIsConstant(path, 0)} for c in SLOTS for reg, role in sourceRegs[c].items()
            if role in FLAT_REFUSED and reg.lower().startswith(K.TexRegPrefix)}, "flatLines"),
        #   flatLeft: the FLAT_LEFT roles the mod binds a flat file for, which the game draws in place of a stand-in
        FRB.GraphVarApply([ROWS, THIS, "sourceRegs"], lambda rows, this, sourceRegs: {(c, role) for c, role in ROLES if role in FLAT_LEFT
            for r in C.rowsOf(this, (TEXTURE, role), K.This) + C.rowsOf(rows, ("", c), [reg for reg, ro in sourceRegs[c].items() if ro == role])
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            and FRB.TexThumbprint.channelIsConstant(path, 0)}, "flatLeft"),
        *[named("linkedFiles", FRB.GraphCreate((0, "ref", role), z3 = z3, sectionsOf = lambda group, role = role: [
              FRB.SectionText(z3, REF_NAME[role]).key(K.Filename, rel).build() for rel in [next((rel for (c, ro), rel in parser.parseData.variables()["linkedFiles"].items()
              if ro == role and any(r.value == REF_NAME[role] for r in parser.parseData.variables()["bindings"][(c, ro)])), None)] if rel] or None))
          for role in dict.fromkeys(role for _, role in ROLES)],
        named("lines", FRB.GraphVarApply([], lambda: AT, "lines")),         # each list line's register, for the fixer
    ])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    found = parser.parseData.variables()          # what the parser decided (the fixer files its own decisions here too)
    # the tables at the run's versions: Chisa's slots; her game textures, from the folder of the model they were dumped with
    # (her vb0's version at the run's); her vertex group row onto Chisa's
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    HASH = {role: h for role in DOWNLOAD for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    FOLDER = FRB.DownloadTools.versionFolder(S.hashes.versionOf(S.hashes.get([SOURCE, K.Vb0], FROM), [SOURCE, K.Vb0]))
    STAND_IN = {role: DOWNLOAD[role] for role in HASH}
    ROW = S.getVGRemap(TARGET, FROM, TO, required = True)
    POSITION, VERTEX_VG = iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer")
    SKIPS = FRB.ResRegCollect.skipsKeywords()
    BLEND_FILE = next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMIBlendBuffer, K.Filename)] if r), "")
    MESH_FOLDER = posixpath.dirname(BLEND_FILE.replace("\\", "/"))
    # the WWMI runtime's values: her merged skeleton, remapped into Chisa's numbering (once a frame on a latch where the mod
    # resets detection); the blend remap
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = True,
        latched = found["resets"], blendRemapBones = len(set(ROW.remap.values())), blendRemapForward = N.getRemapFixName(K.WWMIBlendRemapForwardBuffer, TARGET),
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])
    # the lists a drawing section runs to merge its bones: the merge window, and each slot's list
    MERGE_LISTS = {N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET)} | {WS.mergeListName(SKELETON, n) for n in range(len(TARGET_SLOTS))}
    BLEND_REMAP = WS.BlendRemap(name = lambda name: N.getRemapFixName(name, TARGET), blendFile = N.getFixedBlendFile(BLEND_FILE, TARGET),
        remapFile = lambda which: posixpath.join(MESH_FOLDER, N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"),
        blendStride = BLEND_STRIDE, influences = INFLUENCES, blendReg = K.WWMIBlendReg)
    # each edit's filter: the masks' packing read per target slot (the mod's role lands on Chisa's mask of that slot)
    MASK_OF = {role: (SLOTS[c], layoutRole) for c, pairs in MAIN.items() for role, layoutRole in pairs if role in EDITS}
    FILTER = {role: FRB.ChannelMapFilter(data = True) if kind == "Repack" else FRB.ChannelMapFilter() for role, kind in EDITS.items()}
    for role, kind in EDITS.items():
        if kind == "Repack":
            cloth = T.getMaterialColour(MASK_OF[role][0], MASK_OF[role][1] + ".cloth", TO, required = True)
            FILTER[role].setChannel(2, 2, FRB.ChannelMapFilter.constant(cloth.blue))
            FILTER[role].setChannel(3, 3, FRB.ChannelMapFilter.constant(cloth.alpha))
        else:
            FILTER[role].setChannel(3, 3, [min(v, ALPHA_MAX) for v in range(256)])
    # each register the mod's own lines bind, onto Chisa's register of its role on the slot's main pass (none: dropped)
    MOVE = {c: {reg: next(r for c2, kind, r, ro in found["lines"] if (c2, kind, ro) == (c, "", role)) for reg, role in found["sourceRegs"][c].items()
                if reg.lower().startswith(K.TexRegPrefix) and any((c2, kind, ro) == (c, "", role) for c2, kind, _, ro in found["lines"])} for c in SLOTS}
    THIGH_SKIN = FRB.ChannelMapFilter(data = True)
    THIGH_SKIN.setChannel(0, 0, FRB.ChannelMapFilter.constant(T.getMaterialColour(SLOTS[THIGH_COMPONENT], THIGH_MASK + ".skin", TO, required = True).red))

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- a file that declares no mesh (a recolour, another mod's linked file) has no fix of its own: its graphs go
        #      first, so no later step declares, writes or fetches a file for it
        named("giveUp", FRB.GraphGroupRemove(onlyWhen = "noMesh")),
        # ---- the fix's files, each beside the mod's mesh: the texcoords cleaned for Chisa's passes, only where that changes
        #      something; the zero shape-key stream Chisa's draws read (one line a vertex of the mod's)
        FRB.GraphVarApply([], lambda: {TEXCOORD: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, TARGET + K.Remap + "Texcoord.buf"), bytes = cleaned)
            for fmt, stride in [tuple(next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, key)] if r), default)
                                      for key, default in ((K.Format, K.FormatR16G16Float), (K.Stride, "16")))]
            for cleaned in [FRB.TexcoordFile.cleanedBytes(iniFile.resourcePath(K.WWMITexcoordBuffer), int(stride), iniFile.resourcePath(K.WWMIIndexBuffer))]
            if cleaned is not None}, "texcoordFile"),
        FRB.GraphVarApply(["texcoordFile"], bool, "texcoordCleaned"),
        FRB.GraphVarApply([], lambda: {ZERO: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, K.FormatR32G32B32Float), (K.Stride, str(FRB.WWMINames.ShapeKeyStreamStride))],
            file = posixpath.join(MESH_FOLDER, N.getRemapElementName("", FRB.WWMINames.ShapeKeyZero, TARGET) + ".buf"),
            bytes = bytes(count * FRB.WWMINames.ShapeKeyStreamStride))
            for row in [parser.parseData.firstCollected(DECLARED, K.Constants, VERTEX_COUNT)] if row
            for count in [int(row.value.strip()) if row.value.strip().isdigit() else 0] if count > 0}, "zeroStreamFile"),
        FRB.GraphVarApply(["zeroStreamFile"], bool, "zeroStream"),
        #   ...and the thighs her lower body's mask marks skin: off the mod's own mesh, from that component alone
        FRB.GraphVarApply(["draws"], lambda draws: next(((coverage, triangles, [low < HEM < high and sum(heights[v] for v in t) / 3 >= HEM - HEM_MARGIN
                                                                               for t, i in zip(triangles, islands) for low, high in [span[i]]])
            for heights in [FRB.CppBufFile(POSITION, [FRB.BufElementType("POSITION", "R32G32B32_FLOAT", [FRB.BufFloat(), FRB.BufFloat(), FRB.BufFloat()])],
                                           "Position.buf").column("POSITION", 2)]
            for coverage in [FRB.DrawUVCoverage.ofMesh(iniFile.resourcePath(K.WWMIIndexBuffer), iniFile.resourcePath(K.WWMITexcoordBuffer), len(heights))]
            for triangles in [coverage.triangles([FRB.IniParseData.drawRangeOf(v) for v in draws[("", THIGH_COMPONENT)]])]
            for islands in [FRB.DrawUVCoverage.islands(triangles)]
            for span in [{i: (min(heights[v] for t, j in zip(triangles, islands) if j == i for v in t), max(heights[v] for t, j in zip(triangles, islands) if j == i for v in t))
                          for i in set(islands)}]), ())
            if POSITION and all(iniFile.resourcePath(b) for b in (K.WWMIIndexBuffer, K.WWMITexcoordBuffer)) and draws[("", THIGH_COMPONENT)] else (), "thighs"),

        # ---- what the blend remap reads besides the blend: the mod's own merged ids (its BlendRemapVertexVG.buf) where it has
        #      them, else -- a mod from before the merged skeleton -- its components lifted into her merged skeleton (VGRemaps
        #      component -> ""); the blend remap's files
        FRB.GraphVarApply(["merged", ROWS], lambda merged, rows: FRB.WWMIBlend.RemapInputs(
            POSITION, VERTEX_VG or "", ROW, FRB.WWMIBlend.RemapFiles(*[BLEND_REMAP.remapFile(which) for which in ("VertexVG", "Forward", "Reverse")]),
            None if merged or not iniFile.resourcePath(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(iniFile.resourcePath(K.WWMIIndexBuffer),
                {NUMBER[c]: [r for row in C.rowsOf(rows, ("", c), K.DrawIndexed) for r in [FRB.IniParseData.drawRangeOf(row.value.strip())] if r is not None] for c in SLOTS},
                {NUMBER[c]: [to for _, to in sorted(S.getVGRemap(SOURCE, FROM, FROM, c, "", required = True).remap.items())] for c in SLOTS}))
            if iniFile.resourcePath(K.WWMIBlendBuffer) and POSITION else None, "blendInputs"),

        # ---- per source component: its slot's merge and the blend remap after the shared list
        named("textureListCalls", FRB.GraphGroupEdit([{obj: [
            FRB.RegSurroundedAdd([(K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[obj[1]]])), (K.Run, WS.blendRemapInitList(BLEND_REMAP))],
                                 {K.Run: lambda value: value.strip().lower() == FRB.WWMINames.OverrideSharedResourcesList.lower()}, {}, False)]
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
        #      resources and their restore list, her merged skeleton remapped, the blend remap
        named("fixSections", FRB.GraphCreate((0, "", "fixSections"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePass" + str(i), TARGET)).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(W.passOverrides(T, TO))],
            *WS.bypassSections(z3, [(reg, K.Resource + N.getRemapFixName("Bypass" + reg.capitalize(), TARGET)) for reg in found["bypassed"]],
                               WS.restoreListName(TARGET))])),
        named("skeleton", FRB.GraphCreate((0, "", "skeleton"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: WS.skeletonSections(z3, SKELETON, not found["merged"]))),
        named("blendRemap", FRB.GraphCreate((0, "", "blendRemap"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: WS.blendRemapSections(z3, BLEND_REMAP))),

        # ---- each component's texture lists: its lines, in register order, each the mod's binding of the role with the last
        #      word where the component draws -- the role's stand-in first (her game texture) where those do not cover every
        #      state, but for a flat one the game draws (flatLeft) -- and, on a NO_DRAW slot's other pass, its draw skipped; for a
        #      component that draws before its section binds, the game list: her game textures; and a list running them on its
        #      pass of the slot it goes to (the main pass, or the other pass: `vs ==` each of its tags); a list with no line is none
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere", "flatLeft", "late"], lambda lines, bindings, drawnWhere, flatLeft, late: {(c, kind): [line
            for c2, kind2, reg, role in lines if (c2, kind2) == (c, kind) and drawnWhere[("", c)] is not None
            for where, mod in [(drawnWhere[("", c)], bindings.get((c, role), []))]
            for line in ([C.Row.conditioned(STAND_IN[role], None, reg)] if role in STAND_IN and (c, role) not in flatLeft and (kind == "game" or not C.covers(mod, where)) else [])
                        + (C.lastWord(mod, where, reg) if kind != "game" else [])]
            + ([C.Row.conditioned("null", None, K.Ib)] if kind == "other" and SLOTS[c] in NO_DRAW and drawnWhere[("", c)] is not None else [])
            if kind != "game" or late.get(c) else [] for c, kind in LISTS}, "listLines"),
        *[named("textureLists", FRB.GraphCreate((0, "list" + kind, c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c, kind = kind: [
              FRB.SectionText(z3, LIST_NAME[(c, kind)]).open(W.passGuard(T, SLOTS[c], "main", TO) if kind != "other" else
                  " || ".join("vs == " + tag for tag in dict.fromkeys(T.getDrawPassTags(SLOTS[c], kind, TO)))).key(K.Run, LINES_NAME[(c, kind)]).close().build(),
              C.templateOf(found["listLines"][(c, kind)], z3, LINES_NAME[(c, kind)])] if found["listLines"][(c, kind)] else None))
          for c, kind in LISTS],

        # ---- each list runs from its component: the main pass's first thing (the mod's own register lines after it still
        #      win), the other pass's and (added last, so it lands first) the game list after the blend remap
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "")])], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = ("list", c))) for c in MAIN],
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, kind)])],
              {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)]}],
              onlyWith = ("list" + kind, c))) for kind in ("other", "game") for c, kind2 in LISTS if kind2 == kind],

        # ---- the cleaned texcoords, where the clean changed anything, then (added last, so it lands first) the zero shape-key
        #      stream: bound after the blend remap, in every remapped section
        named("cleanTexcoords", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)],
            {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)] for obj in SOURCE_OBJS}], onlyWhen = "texcoordCleaned")),
        named("zeroShapeKeyStream", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMIShapeKeyStreamReg, ZERO)],
            {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)] for obj in SOURCE_OBJS}], onlyWhen = "zeroStream")),

        # ---- a flat file the mod's own lines bind for a role a flat file is refused for: her game texture in its place (a
        #      FLAT_LEFT role's, the line dropped: the game draws it)
        named("flatLines", FRB.GraphGroupEdit([{("", c): [FRB.RegRemove([(reg, lambda value, flats = flats: value.strip() in flats)
                                                                         for (c2, reg), flats in found["flatLines"].items() if c2 == c and flats and found["sourceRegs"][c][reg] in FLAT_LEFT]),
                                                       FRB.RegNewVals({reg: FRB.ReplaceIf(STAND_IN[found["sourceRegs"][c][reg]], lambda value, modType, flats = flats: value.strip() in flats)
                                                                       for (c2, reg), flats in found["flatLines"].items() if c2 == c and flats
                                                                       and found["sourceRegs"][c][reg] not in FLAT_LEFT and found["sourceRegs"][c][reg] in STAND_IN})]
                                            for c in SLOTS}])),

        # ---- the files: the cleaned texcoords and the zero stream; her game textures, wherever a list binds one; each texture
        #      edit, on every file a list or the mod's own lines bind for its role -- the lower body's mask with the thighs marked
        #      skin after its repack
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMITexcoordReg for obj in SOURCE_OBJS}, {"texcoord": FRB.FileAddCreate(FILE_GRAPHS[0], files = "texcoordFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == TEXCOORD for obj in SOURCE_OBJS})),
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMIShapeKeyStreamReg for obj in SOURCE_OBJS}, {"zeroStream": FRB.FileAddCreate(FILE_GRAPHS[1], files = "zeroStreamFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == ZERO for obj in SOURCE_OBJS})),
        *[named("declareDownloads", FRB.ResRegCollect({**{(0, "list" + kind, c): lambda key: True for c, kind in LISTS}, **{(0, "", c): lambda key: True for c in SLOTS}},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FOLDER, SOURCE, "Texture" + h, FRB.FileExt.DDS))})},
              resPredicates = {**{(0, "list" + kind, c): lambda key, value, d, role = role: value.strip() == DOWNLOAD[role] for c, kind in LISTS},
                               **{(0, "", c): lambda key, value, d, role = role: value.strip() == DOWNLOAD[role] for c in SLOTS}}))
          for role, h in HASH.items()],
        *[named("texEdits", FRB.ResRegCollect({**{(0, "list" + kind, c): regs for c, kind in LISTS
                                                  for regs in [[reg for c2, kind2, reg, role in found["lines"] if (c2, kind2, role) == (c, kind, edited)]] if regs},
                                               **{(0, "", c): regs for c in SLOTS for regs in [[reg for reg in MOVE[c] if found["sourceRegs"][c][reg] == edited]] if regs}},
              {"texEdit": FRB.TexReplace((0, "", "texEdit" + edited), FRB.TexEditor(filters = [FILTER[edited], *([
                  FRB.RegionFilter(THIGH_SKIN, lambda width, height: found["thighs"][0].region(found["thighs"][1], found["thighs"][2], width, height, THIGH_GROW)
                                               if found["thighs"] else [])] if edited == THIGH_MASK else [])]),
                  resSubType = edited[:1].upper() + edited[1:] + kind)},
              resPredicates = {**{(0, "list" + kind2, c): SKIPS for c, kind2 in LISTS}, **{(0, "", c): SKIPS for c in SLOTS}}))
          for edited, kind in EDITS.items()],

        # 1. THE REMAP: each component onto its target slot (SAME_FILE: a further section in the mod's own file); the hash-only
        #    objects onto themselves (the shape keys in the mod's own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0, *TARGET_OBJ[c], lambda name: N.getRemapFixName(name, TARGET))] for c in SLOTS},
            (0, "", "boneData"): [(0, "", "boneData", lambda name: N.getRemapFixName(name, TARGET), True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "watch"): [(0, TARGET, "watch", lambda name: N.getRemapFixName(name, TARGET))],
            **{graph: [graph + (lambda name: name, True)]
               for graph in [(0, "", "fixSections"), (0, "", "skeleton"), (0, "", "blendRemap"), *FILE_GRAPHS, *[(0, "list" + kind, c) for c, kind in LISTS],
                             *[(0, "download", role) for role in HASH], *[(0, "", "texEdit" + edited) for edited in EDITS],
                             *dict.fromkeys((0, "ref", role) for _, role in ROLES)]}})),

        # ---- each remapped section drops the lines that would undo the remap (the mod's own merge, for her 256-bone skeleton),
        #      RabbitFX's, and the mod's own texture registers of no role Chisa's slot reads; the others move onto Chisa's register
        #      of their role; its numbers are its slot's
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegRemove(W.removedLines()), FRB.RegRemove(
            [*[(reg, None) for reg in FRB.RabbitFX.TextureKeys], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower())),
             *[(reg, None) for reg in found["texKeys"][c] if reg not in MOVE[c]]]), FRB.RegRemap({reg: [to] for reg, to in MOVE[c].items()})] for c in SLOTS}], everyGroup = True)),
        named("slotValues", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegNewVals({key: str(table.get([TARGET, "", SLOTS[c]], TO)) for key, table in
            [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts), (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
            for c in SLOTS}], everyGroup = True)),

        # ---- the hashes onto Chisa's, and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)] for obj in TARGET_OBJS + [(TARGET, "watch")]},
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound), **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound)
                                                                             for s in ("", "_batch0", "_batch1")}}, TARGET, SOURCE, FROM, TO),
                     FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: T.getShapeKeyDispatchSize(TO, required = True) for n in "01"})]
               for obj in HASH_ONLY}}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: Chisa's own geometry skipped and its bones merged
        *[named("hideSections", FRB.GraphCreate((0, TARGET, "hide" + slot), z3 = z3, onlyWith = TARGET_OBJS,
              onlyWithout = [TARGET_OBJ[c] for c in SLOTS if SLOTS[c] == slot], sectionsOf = lambda group, n = n, slot = slot: [WS.hideSection(z3, WS.Hide(
                  name = K.TextureOverride + TARGET + slot[:1].upper() + slot[1:] + K.Remap + "Hide",
                  comment = "; nothing of the mod is drawn through " + TARGET + "'s " + TARGET_LABELS[slot] + " slot: the skin's own geometry is skipped and its bones still merged",
                  vb0Hash = T.hashes.get([TARGET, K.Vb0], TO), indexOffset = str(T.indices.get([TARGET, "", slot], TO)), indexCount = str(T.indexCounts.get([TARGET, "", slot], TO)),
                  vgOffset = str(T.vgOffsets.get([TARGET, "", slot], TO)), vgCount = str(T.vgCounts.get([TARGET, "", slot], TO)), slot = str(n),
                  legacyMergeList = "" if found["merged"] else WS.mergeListName(SKELETON, n), gameBones = WS.gameBones(SKELETON), mergeWindowList = N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET),
                  mergeSkeletonList = N.getRemapFixName(FRB.WWMINames.MergeSkeletonList, TARGET), stashed = []))]))
          for n, slot in enumerate(TARGET_SLOTS)],

        # ---- the frame's skeleton remap, latched on $object_detected where the mod's [Present] resets it, in each section that
        #      runs a merge list: before its `$object_detected = 1`, else (an author sets it in one section only) before its first
        #      `if`, setting it there
        named("latch", FRB.GraphGroupEdit([{obj: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(K.WWMIObjectDetected + " == 0")
                                                  .key(K.Run, N.getRemapFixName(K.CommandList + "RemapMergedSkeleton", TARGET)).close().build(),
                                                  FRB.RegIfTemplateAdd.Position.BeforeTopKey, K.WWMIObjectDetected, value = "1", everySection = True,
                                                  sectionFilter = lambda name, section: bool(MERGE_LISTS & {c for cs in section.calledSubCommands.values() for c in cs})),
                                                  FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(K.WWMIObjectDetected + " == 0")
                                                  .key(K.Run, N.getRemapFixName(K.CommandList + "RemapMergedSkeleton", TARGET)).close()
                                                  .key(K.WWMIObjectDetected, "1").build(), FRB.RegIfTemplateAdd.Position.BeforeFirstIf, everySection = True,
                                                  sectionFilter = lambda name, section: section.firstVal(K.WWMIObjectDetected) is None
                                                      and bool(MERGE_LISTS & {c for cs in section.calledSubCommands.values() for c in cs}))]
                                            for obj in TARGET_OBJS + [(TARGET, "hide" + slot) for slot in TARGET_SLOTS]}], everyGroup = True, onlyWhen = "resets")),

        # ---- the blend, through her vertex group row onto Chisa's, in the remap's local ids, at the width Chisa's draws read
        #      (the blend remap's ids following), in every file
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = ROW, influences = INFLUENCES, remapInputs = "blendInputs",
                                              elements = lambda srcPath: FRB.WWMIBlend.blendElements(FRB.WWMIBlend.influencesOf(os.path.join(iniFile.folder, srcPath), 0, POSITION)),
                                              pairedIds = lambda srcPath: [FRB.VGRemapBlendReplace.PairedIds(os.path.normpath(os.path.join(iniFile.folder, BLEND_REMAP.remapFile("VertexVG"))), 2)])},
            resPredicates = {(0, *obj): SKIPS for obj in TARGET_OBJS}, everyGroup = True)),
        named("blend", FRB.GraphGroupRemap({(0, "", "blend"): [(0, "", "blend", lambda name: name, True)]})),
        named("rebind", FRB.GraphGroupEdit([{obj: [FRB.RegPartEdit(FRB.RegNewVals({K.WWMIBlendReg: N.getRemapBlendResourceName("", TARGET) + "Buffer"}),
            lambda section: section.lower().startswith(FRB.WWMINames.OverrideSharedResourcesList.lower()))] for obj in TARGET_OBJS}], everyGroup = True)),

        # ---- the parser's texture graphs are not written; and nothing of hers found means nothing is written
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
