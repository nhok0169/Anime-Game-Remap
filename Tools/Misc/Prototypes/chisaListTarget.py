#
# ===== chisaList (target shape) =====
#
# Chisa -> ChisaParfait (WuWa) in lynaeListTarget.py's shape: a WWMIParser with a classifier and ONE list of edits, a
# WWMIFixer with ONE list of edits around ONE GraphGroupRemap. Every rule is a named step over what the mod writes
# (GraphCollect rows); WWMIParser / WWMIFixer / WWMISections hold only WWMI's FACTS. Every hash, register, pass, colour and
# vertex group is read from the versioned asset tables at the run's versions.
#
# Both skins are of one character past 256 bones on ONE skeleton numbering, so -- unlike Changli -- no skeleton is
# remapped: the mod's own merged skeleton is kept and its blend is written in the skin's ids, through the ids the mod's
# blend remap pairs with each vertex. What this pair has: two extra passes per slot (an outline and, on slot 5, two
# material passes), four flat textures the fix makes for registers her art has nothing for, and five texture edits --
# her hair's normal map and her two body masks repacked into the skin's layout, her sheen made foil, and her ribbon
# graded from the hair shader's colour to the cloth shader's.
#
#   py -3 chisaListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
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
ROWS, DECLARED, THIS, LINKED, OVERRIDES = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked", "overrides"
TEXTURE = FRB.IniGraphModObjKeywords.Texture

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Chisa", "ChisaParfait"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot (slot for slot: one character, two outfits)
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component3",
         "component4": "component4", "component5": "component5", "component6": "component6"}

# each component's texture list on the skin's main pass: (the mod's role, the skin's name for that register's role). The
# skin's body reads a detail code map, a glint sprite and a subsurface lookup her shaders have no input for: each takes a
# flat the fix makes (CREATED). Her ribbon (component 5) goes through the skin's slot 5, whose main pass reads one texture
MAIN = {"component0": [("frontHairMask", "frontHairMask"), ("frontHairDiffuse", "frontHairDiffuse"), ("frontHairNormal", "frontHairNormal")],
        "component1": [("hairMask", "hairMask"), ("hairDiffuse", "hairDiffuse"), ("hairRamp", "hairRamp"), ("hairNormal", "hairNormal")],
        "component2": [("faceMask", "faceMask"), ("faceDiffuse", "faceDiffuse")],
        "component3": [("upperNormal", "upperNormal"), ("upperMask", "upperMask"), ("DetailZero000000FF", "upperDetail"), ("upperDiffuse", "upperDiffuse"),
                       ("DetailZero00000000", "upperGlint"), ("bodySheen", "bodySheen"), ("DetailZero00000000", "subsurfaceRamp")],
        "component4": [("lowerNormal", "lowerNormal"), ("lowerMask", "lowerMask"), ("DetailZero000000FF", "lowerDetail"), ("lowerDiffuse", "lowerDiffuse"),
                       ("bodySheen", "lowerSheen")],
        "component5": [("accessoryDiffuse", "panelMainMap")],
        "component6": [("irisDiffuse", "irisDiffuse"), ("eyeDiffuse", "eyeDiffuse")]}

# ...and its lists for the skin's OTHER passes of the slot, by pass: the outline's diffuse; slot 5's two material passes
OTHER = {"component0": {"other2": [("frontHairDiffuse", "frontHairDiffuse")]},
         "component1": {"other2": [("hairDiffuse", "hairDiffuse")]},
         "component3": {"other": [("upperDiffuse", "upperDiffuse")]},
         "component4": {"other": [("lowerDiffuse", "lowerDiffuse")]},
         "component5": {p: [("Flat050000FF", "panelDetail"), ("FlatDE5A7E00", "panelMask"), ("accessoryNormal", "panelNormal"), ("accessoryDiffuse", "panelDiffuse")]
                        for p in ("other", "other2")}}

# the textures the fix makes: role -> (width, height, the skin's slot, its MaterialColours type)
CREATED = {"DetailZero000000FF": (16, 16, "component3", "upperDetail.zero"), "DetailZero00000000": (16, 16, "component3", "upperGlint.off"),
           "Flat050000FF": (16, 16, "component5", "panelDetail.flat"), "FlatDE5A7E00": (16, 16, "component5", "panelMask.flat")}

# her masks mark regions, so a flat one is refused (the mod's UVs are hers, so her game mask lands right) -- and her hair's,
# where the mod ships a flat one, are left to the game rather than downloaded (a mod shipping none takes her game mask)
FLAT_REFUSED = ["upperMask", "lowerMask", "faceMask", "hairMask", "frontHairMask"]
GAME_LEFT = ["hairMask", "frontHairMask"]

# the texture edits: (the mod's role, the edit's name in the file it writes, what it does to the texture). The masks: skin
# where her mask's red reaches the skin threshold (MaterialCodes), written in the skin's skin colour, the rest keeping its
# red in the skin's cloth packing (MaterialColours). Her hair's normal map: only green carries the strands, the rest take
# the skin's packing (its R and B 0, A 255). Her sheen's four channels are four greyscale profiles: every channel her first
EDITS = ["hairNormal", "upperMask", "lowerMask", "bodySheen", "accessoryDiffuse"]

# her ribbon is painted by a hair shader and the skin draws it with a cloth one, which grades the same diffuse warmer: the
# gain back, on the ribbon only -- component 5 above this height (its sash below stays white). NO TABLE YET: the gain and
# the height are measured literals (the compiled config's too)
GRADE = (0.772, 0.616, 0.577)
GRADE_COMPONENT, GRADE_SPLIT = "component5", 123.0

# parts the skin has no counterpart for, pinned to one bone each (a source bone -> its chain): her props and her skirt
ANCHOR_CHAINS = {3: [409, 410, 411, 412, 413, 414, 415, 416, 417, 418],
                 193: list(range(292, 316))}

TARGET_LABELS = {"component0": "front hair", "component1": "hair", "component2": "face", "component3": "upper body", "component4": "lower body",
                 "component5": "left-side accessory", "component6": "eyes", "component7": "right hip"}

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
TARGET_OBJ = {c: (TARGET, slot) for c, slot in SLOTS.items()}
TARGET_OBJS = list(dict.fromkeys(TARGET_OBJ.values()))
HASH_ONLY = [("", "boneData"), ("", "shapekeyOffsets"), ("", "shapekeyScale")]

# each list line: (component, list kind -- "" for the main pass, else the pass --, the skin's type for the role, the mod's role)
LINES = ([(c, "", layoutRole, role) for c, pairs in MAIN.items() for role, layoutRole in pairs]
         + [(c, p, layoutRole + "@" + p, role) for c, passes in OTHER.items() for p, pairs in passes.items() for role, layoutRole in pairs])
ROLES = list(dict.fromkeys((c, role) for c, _, _, role in LINES if role not in CREATED))
LISTS = list(dict.fromkeys((c, kind) for c, kind, _, _ in LINES))
SUFFIX = {kind: kind[:1].upper() + kind[1:] for _, kind in LISTS}
LIST_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "Textures" + SUFFIX[kind], TARGET) for c, kind in LISTS}
LINES_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "TextureLines" + SUFFIX[kind], TARGET) for c, kind in LISTS}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in dict.fromkeys(role for _, role in ROLES)}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:]) for role in dict.fromkeys(role for _, role in ROLES)}
MADE = {role: K.Resource + N.getRemapFixName(role, TARGET) for role in CREATED}
TEXCOORD = K.Resource + N.getRemapFixName("TexcoordNoNaN", TARGET)


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    # the tables at the run's versions: each list line's register, where her own draws bind each role
    AT = [(c, kind, T.getTextureRegister(SLOTS[c], layoutRole, TO, required = True), role) for c, kind, layoutRole, role in LINES]
    SOURCE_REGS = {c: {reg: role for role in dict.fromkeys(role for d, kind, _, role in LINES if not kind and d == c and role not in CREATED)
                       for reg in (S.getTextureRegister(c, role + "@rabbitfx", FROM), S.getTextureRegister(c, role, FROM)) if reg is not None} for c in SLOTS}
    classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(S, FROM, roles = list(dict.fromkeys(role for _, role in ROLES)))

    parser = R(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
               keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount}, commandEdits = [
        # ---- what the mod writes: each resource's declaration; each component's keys with their `if`, here and in each
        #      linked .ini; the mod's overrides of her textures' hashes
        named("global", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({(0, "global", ""): [K.Filename, K.Type, K.Format, K.Stride]}, into = DECLARED)),
        named("collect", C({(0, "global", ""): [K.Hash, K.FilterIndex]}, into = OVERRIDES, withConditions = True)),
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

        # ---- facts off the .ini
        #   drawing: a component draws when a line of it draws, or runs a list this file does not hold (a library's)
        #   undrawn: one that draws nothing and skips the game's draw -- unless every component looks so
        #   draws: each component's own draws (not a called list's), by (index count, first index)
        #   bypassed: the buffers the mod's shared list rebinds
        #   noMesh: the file has sections of her components but declares no mesh (a recolour, a linked file of another's mod): no
        #   fix of its own. A file that only watches her vb0 is fixed
        FRB.GraphVarApply([ROWS], lambda rows: {obj for obj in SOURCE_OBJS if C.rowsOf(rows, obj, K.DrawIndexed) or any(
            iniFile.getSection(r.value.strip()) is None and not R.isWWMICall(r.value) for r in C.rowsOf(rows, obj, K.Run))}, "drawing"),
        FRB.GraphVarApply([ROWS, "drawing"], lambda rows, drawing: {obj for obj in SOURCE_OBJS if drawing and obj not in drawing
                                                                    and C.rowsOf(rows, obj, K.Handling, K.Skip)}, "undrawn"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: sorted({r.value.strip() for r in C.rowsOf(rows, obj, K.DrawIndexed) if r.section == r.rootSection},
                                                            key = FRB.IniParseData.drawRangeOf) for obj in SOURCE_OBJS}, "draws"),
        FRB.GraphVarApply([ROWS], lambda rows: [reg for reg in R.bypassableBuffers() if any(
            r.section.lower() == FRB.WWMINames.OverrideSharedResourcesList.lower() for r in C.rowsOf(rows, SOURCE_OBJS, reg))], "bypassed"),
        #   merged: the mod is made for WWMI's merged skeleton (it sets her vg windows); one from before it is lifted into it
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, SOURCE_OBJS, K.WWMIVgOffset)), "merged"),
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
        #      3DMigoto runs them all, by match_priority then section name -- the last `this` has the last word where it fires -- a resource the mod could use only (its file in the folder and, for FLAT_REFUSED, not flat);
        #      where this file binds none, what a LINKED .ini binds on the component's draw, its file declared by the fix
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
            for r in sorted(C.rowsOf(this, (TEXTURE, role), K.This),
                key = lambda r: (-S.hashes.age(SOURCE, next(h.value.strip() for h in C.rowsOf(this, (TEXTURE, role), K.Hash) if h.section == r.section)),
                                 next((int(p.value) for p in C.rowsOf(this, (TEXTURE, role), K.MatchPriority) if p.section == r.section), 0), r.section)) + C.rowsOf(rows, ("", c), [reg for reg, ro in SOURCE_REGS[c].items() if ro == role])
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            and not (role in FLAT_REFUSED and FRB.TexThumbprint.channelIsConstant(path, 0))]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
        #   flatLeft: the GAME_LEFT roles the mod binds a flat file for, which the game draws in place of a stand-in
        FRB.GraphVarApply([ROWS, THIS], lambda rows, this: {(c, role) for c, role in ROLES if role in GAME_LEFT
            for r in C.rowsOf(this, (TEXTURE, role), K.This) + C.rowsOf(rows, ("", c), [reg for reg, ro in SOURCE_REGS[c].items() if ro == role])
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
    # the tables at the run's versions: the skin's slots; her game textures, from the folder of the model they were dumped
    # with (her vb0's version at the run's); the textures the fix makes
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    HASH = {role: h for role in DOWNLOAD for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    FOLDER = FRB.DownloadTools.versionFolder(S.hashes.versionOf(S.hashes.get([SOURCE, K.Vb0], FROM), [SOURCE, K.Vb0]))
    STAND_IN = {**{role: DOWNLOAD[role] for role in HASH}, **MADE}
    NUMBER = {slot: FRB.WWMIParser.slotWithPrefix(("", slot), FRB.WWMINames.SlotPrefix) for slot in TARGET_SLOTS}
    POSITION = iniFile.resourcePath(K.WWMIPositionBuffer)
    # the merged skeleton the fix supplies a mod from before it: the skin's, no skeleton remap (her row lands on no skin bone
    # past 255)
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = False,
        latched = False, blendRemapBones = 0, blendRemapForward = "",
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])
    SKIPS = FRB.ResRegCollect.skipsKeywords()
    BLEND_FILE = next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMIBlendBuffer, K.Filename)] if r), "")
    MESH_FOLDER = posixpath.dirname(BLEND_FILE.replace("\\", "/"))
    # each edit's filter: the mask threshold and colours, read per mask
    FILTER = {
        "hairNormal": FRB.ChannelMapFilter(data = True),
        **{mask: FRB.ChannelMapFilter(data = True) for mask in ("upperMask", "lowerMask")},
        "bodySheen": FRB.ChannelMapFilter(data = True),
        "accessoryDiffuse": FRB.ChannelMapFilter(),
    }
    for channel, value in ((0, 0), (2, 0), (3, 255)):
        FILTER["hairNormal"].setChannel(channel, channel, FRB.ChannelMapFilter.constant(value))
    for mask, slot in (("upperMask", "component3"), ("lowerMask", "component4")):
        skinFrom, skin, cloth = (S.getMaterialCode(slot, mask + ".skin", FROM, required = True), T.getMaterialColour(slot, mask + ".skin", TO, required = True),
                                 T.getMaterialColour(slot, mask + ".cloth", TO, required = True))
        FILTER[mask].setChannel(0, 0, [skin.red if v >= skinFrom else v for v in range(256)])
        for channel, value in ((1, cloth.green), (2, cloth.blue), (3, cloth.alpha)):
            FILTER[mask].setChannel(channel, channel, FRB.ChannelMapFilter.constant(value))
    for channel in (1, 2, 3):
        FILTER["bodySheen"].setChannel(channel, 0)
    for channel, gain in enumerate(GRADE):
        FILTER["accessoryDiffuse"].setChannel(channel, channel, [min(255, int(v * gain)) for v in range(256)])

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- a file that declares no mesh (a recolour, another mod's linked file) has no fix of its own: its graphs go
        #      first, so no later step declares, writes or fetches a file for it
        named("giveUp", FRB.GraphGroupRemove(onlyWhen = "noMesh")),
        # ---- the fix's files, each beside the mod's mesh: the texcoords cleaned for the skin's passes, only where that changes
        #      something
        FRB.GraphVarApply([], lambda: {TEXCOORD: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, TARGET + K.Remap + "Texcoord.buf"), bytes = cleaned)
            for fmt, stride in [tuple(next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, key)] if r), default)
                                      for key, default in ((K.Format, K.FormatR16G16Float), (K.Stride, "16")))]
            for cleaned in [FRB.TexcoordFile.cleanedBytes(iniFile.resourcePath(K.WWMITexcoordBuffer), int(stride), iniFile.resourcePath(K.WWMIIndexBuffer))]
            if cleaned is not None}, "texcoordFile"),
        FRB.GraphVarApply(["texcoordFile"], bool, "texcoordCleaned"),
        #   ...and the island her ribbon's grade applies to: the triangles of its component drawn above the split, off the mod's
        #   own mesh (a triangle by its centroid's height); none where the component draws nothing of its own, which grades nothing
        FRB.GraphVarApply(["draws"], lambda draws: next(((coverage, triangles, [sum(heights[v] for v in t) / 3 >= GRADE_SPLIT for t in triangles])
            for heights in [FRB.CppBufFile(POSITION, [FRB.BufElementType("POSITION", "R32G32B32_FLOAT", [FRB.BufFloat(), FRB.BufFloat(), FRB.BufFloat()])],
                                           "Position.buf").column("POSITION", 2)]
            for coverage in [FRB.DrawUVCoverage.ofMesh(iniFile.resourcePath(K.WWMIIndexBuffer), iniFile.resourcePath(K.WWMITexcoordBuffer), len(heights))]
            for triangles in [coverage.triangles([FRB.IniParseData.drawRangeOf(v) for v in draws[("", GRADE_COMPONENT)]])]), ())
            if POSITION and all(iniFile.resourcePath(b) for b in (K.WWMIIndexBuffer, K.WWMITexcoordBuffer)) and draws[("", GRADE_COMPONENT)] else (), "island"),

        # ---- what the blend remap reads besides the blend: the mod's own merged ids (its BlendRemapVertexVG.buf: past 256 bones
        #      the blend's byte is only an index into her merged skeleton) where it has them, else -- a mod from before the merged
        #      skeleton -- its components lifted into her merged skeleton (VGRemaps component -> ""); no blend remap files (the
        #      skin's bones she lands on are under 256)
        FRB.GraphVarApply(["merged", ROWS], lambda merged, rows: FRB.WWMIBlend.RemapInputs(
            POSITION, iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer") or "", S.getVGRemap(TARGET, FROM, TO, required = True),
            FRB.WWMIBlend.RemapFiles("", "", ""),
            None if merged or not iniFile.resourcePath(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(iniFile.resourcePath(K.WWMIIndexBuffer),
                {FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix): [r for row in C.rowsOf(rows, ("", c), K.DrawIndexed) for r in [FRB.IniParseData.drawRangeOf(row.value.strip())] if r is not None] for c in SLOTS},
                {FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix): [to for _, to in sorted(S.getVGRemap(SOURCE, FROM, FROM, c, "", required = True).remap.items())]
                 for c in SLOTS}))
            if iniFile.resourcePath(K.WWMIBlendBuffer) and POSITION else None, "blendInputs"),

        # ---- a mod from before the merged skeleton: the merged skeleton's sections (its slot's merge is called below)
        FRB.GraphVarApply(["merged"], lambda merged: not merged, "legacy"),
        named("skeleton", FRB.GraphCreate((0, "", "skeleton"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group:
            None if found["merged"] else WS.skeletonSections(z3, SKELETON, not found["merged"]))),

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

        # ---- the fix's own sections, when the mod draws any of her components: the pass shaders' tags, and the parked
        #      buffers' resources with their restore list
        named("fixSections", FRB.GraphCreate((0, "", "fixSections"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePass" + str(i), TARGET)).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(W.passOverrides(T, TO))],
            *WS.bypassSections(z3, [(reg, K.Resource + N.getRemapFixName("Bypass" + reg.capitalize(), TARGET)) for reg in found["bypassed"]],
                               WS.restoreListName(TARGET))])),

        # ---- each component's texture lists: its lines, in register order, each the mod's binding of the role with the last
        #      word where the component draws -- the role's stand-in first (her game texture, or the one the fix makes) where
        #      those do not cover every state, but for a flat one the game draws (flatLeft) -- and a list running them on its pass of the slot it goes to (the main pass, or
        #      one named pass: `vs ==` each of that pass's tags); a list with no line is none
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere", "flatLeft"], lambda lines, bindings, drawnWhere, flatLeft: {(c, kind): [line
            for c2, kind2, reg, role in lines if (c2, kind2) == (c, kind) and drawnWhere[("", c)] is not None
            for where, mod in [(drawnWhere[("", c)], bindings.get((c, role), []))]
            for line in ([C.Row.conditioned(STAND_IN[role], None, reg)] if role in STAND_IN and (c, role) not in flatLeft and not C.covers(mod, where) else [])
                        + C.lastWord(mod, where, reg)]
            for c, kind in LISTS}, "listLines"),
        *[named("textureLists", FRB.GraphCreate((0, "list" + kind, c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c, kind = kind: [
              FRB.SectionText(z3, LIST_NAME[(c, kind)]).open(W.passGuard(T, SLOTS[c], "main", TO) if not kind else
                  " || ".join("vs == " + tag for tag in dict.fromkeys(T.getDrawPassTags(SLOTS[c], kind, TO)))).key(K.Run, LINES_NAME[(c, kind)]).close().build(),
              C.templateOf(found["listLines"][(c, kind)], z3, LINES_NAME[(c, kind)])] if found["listLines"][(c, kind)] else None))
          for c, kind in LISTS],

        # ---- each list runs from its component: the main pass's first thing (the mod's own register lines after it still
        #      win), an other pass's after the shared list
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "")])], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = ("list", c))) for c in MAIN],
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, kind)])],
              {K.Run: lambda value: value.strip().lower() == FRB.WWMINames.OverrideSharedResourcesList.lower()}, {}, False)]}],
              onlyWith = ("list" + kind, c))) for c, kind in LISTS if kind],

        # ---- the cleaned texcoords, where the clean changed anything: bound after the shared list, in every remapped section
        named("cleanTexcoords", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)],
            {K.Run: lambda value: value.strip().lower() == FRB.WWMINames.OverrideSharedResourcesList.lower()}, {}, False)] for obj in SOURCE_OBJS}], onlyWhen = "texcoordCleaned")),

        # ---- a mod from before the merged skeleton: its slot's merge right after the shared list (added last, so it lands
        #      first there)
        named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[c]]))],
                                 {K.Run: lambda value: value.strip().lower() == FRB.WWMINames.OverrideSharedResourcesList.lower()}, {}, False)]
                                                       for c in SLOTS}], onlyWhen = "legacy")),

        # ---- the files: the cleaned texcoords; her game textures and the made ones, wherever a list binds one; each texture
        #      edit, on every file a list binds for its role but a made one
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMITexcoordReg for obj in SOURCE_OBJS}, {"texcoord": FRB.FileAddCreate((0, "", "texcoordFile"), files = "texcoordFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == TEXCOORD for obj in SOURCE_OBJS})),
        *[named("declareDownloads", FRB.ResRegCollect({(0, "list" + kind, c): lambda key: True for c, kind in LISTS},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FOLDER, SOURCE, "Texture" + h, FRB.FileExt.DDS))})},
              resPredicates = {(0, "list" + kind, c): lambda key, value, d, role = role: value.strip() == DOWNLOAD[role] for c, kind in LISTS}))
          for role, h in HASH.items()],
        *[named("createdTextures", FRB.ResRegCollect({(0, "list" + kind, c): lambda key: True for c, kind in LISTS},
              {"created": FRB.TexCreate((0, "created", role), "", FRB.CppTexCreator(width, height, T.getMaterialColour(slot, colour, TO, required = True)),
                                        files = {MADE[role]: N.getModSuffixedName(role, K.RemapTex, TARGET) + FRB.FileExt.DDS})},
              resPredicates = {(0, "list" + kind, c): lambda key, value, d, role = role: value.strip() == MADE[role] for c, kind in LISTS}))
          for role, (width, height, slot, colour) in CREATED.items()],
        *[named("texEdits", FRB.ResRegCollect({(0, "list" + kind, c): regs for c, kind in LISTS
                                               for regs in [[reg for c2, kind2, reg, role in found["lines"] if (c2, kind2, role) == (c, kind, edited)]] if regs},
              {"texEdit": FRB.TexReplace((0, "", "texEdit" + edited), FRB.TexEditor(filters = [
                  FRB.RegionFilter(FILTER[edited], lambda width, height: found["island"][0].region(found["island"][1], found["island"][2], width, height, 2)
                                                   if found["island"] else [])
                  if edited == "accessoryDiffuse" else FILTER[edited]]),
                  resSubType = edited[:1].upper() + edited[1:] + {"hairNormal": "Repack", "upperMask": "Repack", "lowerMask": "Repack", "bodySheen": "Foil",
                                                                 "accessoryDiffuse": "Grade"}[edited])},
              resPredicates = {(0, "list" + kind, c): lambda reg, value, d: SKIPS(reg, value, d) and value.strip() not in MADE.values() for c, kind in LISTS}))
          for edited in EDITS],

        # 1. THE REMAP: each component onto its target slot; the hash-only objects onto themselves (the shape keys in the mod's
        #    own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0, *TARGET_OBJ[c], lambda name: N.getRemapFixName(name, TARGET))] for c in SLOTS},
            (0, "", "boneData"): [(0, "", "boneData", lambda name: N.getRemapFixName(name, TARGET), True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "watch"): [(0, TARGET, "watch", lambda name: N.getRemapFixName(name, TARGET))],
            **{graph: [graph + (lambda name: name, True)]
               for graph in [(0, "", "fixSections"), (0, "", "skeleton"), (0, "", "texcoordFile"), *[(0, "list" + kind, c) for c, kind in LISTS],
                             *[(0, "download", role) for role in HASH], *[(0, "created", role) for role in CREATED],
                             *[(0, "", "texEdit" + edited) for edited in EDITS], *dict.fromkeys((0, "ref", role) for _, role in ROLES)]}})),

        # ---- each remapped section drops the three lines of a source past 256 bones that would undo the remap, and RabbitFX's
        #      (the mod's own merge list stays: her row lands on no skin bone past 255, so the blend is 8-bit and no skeleton is
        #      remapped); its numbers are its slot's
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegRemove([(key, FRB.RegRemove.valueStartsWith(K.Ref)) for key in
            (K.WWMIBlendBufferOverride, K.WWMIMergedSkeletonOverride, K.WWMIExtraMergedSkeletonOverride)]), FRB.RegRemove(
            [*[(reg, None) for reg in FRB.RabbitFX.TextureKeys], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower()))])] for c in SLOTS}], everyGroup = True)),
        named("slotValues", FRB.GraphGroupEdit([{obj: [FRB.RegNewVals({key: str(table.get([TARGET, "", obj[1]], TO)) for key, table in
            [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts), (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
            for obj in TARGET_OBJS}], everyGroup = True)),

        # ---- the hashes onto the skin's, and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)] for obj in TARGET_OBJS + [(TARGET, "watch")]},
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound), **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound)
                                                                             for s in ("", "_batch0", "_batch1")}}, TARGET, SOURCE, FROM, TO),
                     FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: T.getShapeKeyDispatchSize(TO, required = True) for n in "01"})]
               for obj in HASH_ONLY}}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: the skin's own geometry skipped, its bones still merged
        *[named("hideSections", FRB.GraphCreate((0, TARGET, "hide" + slot), z3 = z3, onlyWith = TARGET_OBJS, onlyWithout = (TARGET, slot),
              sectionsOf = lambda group, n = n, slot = slot: [WS.hideSection(z3, WS.Hide(
                  name = K.TextureOverride + TARGET + slot[:1].upper() + slot[1:] + K.Remap + "Hide",
                  comment = "; nothing of the mod is drawn through " + TARGET + "'s " + TARGET_LABELS[slot] + " slot: the skin's own geometry is skipped and its bones still merged",
                  vb0Hash = T.hashes.get([TARGET, K.Vb0], TO), indexOffset = str(T.indices.get([TARGET, "", slot], TO)), indexCount = str(T.indexCounts.get([TARGET, "", slot], TO)),
                  vgOffset = str(T.vgOffsets.get([TARGET, "", slot], TO)), vgCount = str(T.vgCounts.get([TARGET, "", slot], TO)), slot = str(n),
                  legacyMergeList = "" if found["merged"] else WS.mergeListName(SKELETON, n), gameBones = WS.gameBones(SKELETON), mergeWindowList = "", mergeSkeletonList = N.getRemapFixName(FRB.WWMINames.MergeSkeletonList, TARGET), stashed = []))]))
          for n, slot in enumerate(TARGET_SLOTS)],

        # ---- the blend, through her vertex group row onto the skin's (8-bit: the row lands on no skin bone past 255) from what
        #      blendInputs reads, her parts with no counterpart pinned to their root -- in every file, and bound in the shared
        #      list in place of the mod's
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = S.getVGRemap(TARGET, FROM, TO, required = True), anchorChains = ANCHOR_CHAINS,
                                              elements = lambda srcPath: FRB.WWMIBlend.blendElements(FRB.WWMIBlend.influencesOf(os.path.join(iniFile.folder, srcPath), 0, POSITION)),
                                              remapInputs = "blendInputs")},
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
