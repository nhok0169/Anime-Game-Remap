#
# ===== sanhuaExorcistList (target shape) =====
#
# SanhuaExorcist -> Sanhua (WuWa) in lynaeListTarget.py's shape: a WWMIParser with a classifier and ONE list of edits, a
# WWMIFixer with ONE list of edits around ONE GraphGroupRemap. Every rule is a named step over what the mod writes (GraphCollect
# rows); WWMIParser / WWMIFixer / WWMISections hold only WWMI's facts. Every hash, register, pass, colour and vertex group is
# read from the versioned asset tables at the run's versions.
#
# The reverse of sanhuaListTarget.py: both characters stay under 256 bones, every part is drawn by Sanhua's own shaders,
# and the skin's bangs and hair both go through Sanhua's hair slot (the merge: another file). A mod from before WWMI's merged
# skeleton is lifted into it (WWMIBlend.liftLegacy over her vg_maps), and the skin's hair bun and trousers get the mask
# Sanhua's skirt slot reads and the skin's own draw has none of.
#
#   py -3 sanhuaExorcistListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
#

import argparse
import functools
import operator
import os

import FixRaidenBoss2 as FRB

K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect
R, W, WS = FRB.WWMIParser, FRB.WWMIFixer, FRB.WWMISections
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
ROWS, DECLARED, THIS, LINKED = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked"
TEXTURE = FRB.IniGraphModObjKeywords.Texture

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "SanhuaExorcist", "Sanhua"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot: her bangs AND hair through Sanhua's hair slot (her bangs shaders would warm a dark
# fringe brown; another file), her torso through the bodice slot and her hair bun and trousers through the skirt slot (both of
# Sanhua's body family); nothing through Sanhua's bangs or arm-skin slots (that shader reads no mask: all of it skin)
SLOTS = {"component0": "component1", "component1": "component1", "component2": "component2", "component3": "component4",
         "component4": "component5", "component5": "component6"}

# each component's texture list: the mod's roles, each under the name the target slot's draw has for it
MAIN = {"component0": {"bangsDiffuse": "hairDiffuse", "bangsMask": "hairNormal", "t5Ramp": "t5Ramp"},
        "component1": {"hairDiffuse": "hairDiffuse", "hairNormal": "hairNormal", "t5Ramp": "t5Ramp"},
        "component2": {"faceMask": "faceMask", "faceDiffuse": "faceDiffuse"},
        "component3": {"torsoNormal": "bodiceNormal", "torsoMask": "bodiceMask", "torsoDiffuse": "bodiceDiffuse"},
        "component4": {"lowerNormal": "skirtNormal", "ClothMask": "skirtMask", "lowerDiffuse": "skirtDiffuse"},
        "component5": {"eyeMask": "eyeMask", "irisDiffuse": "irisDiffuse", "t5Ramp": "t5Ramp"}}

# a role the mod has no texture for is her game texture, downloaded -- but her face's mask and her eyes', which Sanhua's slots
# draw with their own -- or one the fix makes: the mask her hair bun and trousers lack (her own draw reads none), flat, in
# the colour Sanhua's skirt mask marks plain cloth with
GAME_LEFT = ["faceMask", "eyeMask", "irisDiffuse"]
CREATED = {"ClothMask": (16, 16, "component5", "skirtMask.cloth")}          # role -> (width, height, the target's slot, its colour)

# the masks a flat file is refused for: none
FLAT_REFUSED = []

TARGET_LABELS = {"component0": "bangs", "component1": "hair", "component2": "face", "component3": "arm skin",
                 "component4": "bodice, hat, ribbons, boots", "component5": "skirt", "component6": "eyes"}

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
TARGET_OBJ = {c: (TARGET, slot) for c, slot in SLOTS.items()}
TARGET_OBJS = list(dict.fromkeys(TARGET_OBJ.values()))
HASH_ONLY = [("", "boneData"), ("", "shapekeyOffsets"), ("", "shapekeyScale")]

# each list line: (component, the target slot's name for the role, the mod's role)
LINES = [(c, layoutRole, role) for c, roles in MAIN.items() for role, layoutRole in roles.items()]
ROLES = list(dict.fromkeys((c, role) for c, _, role in LINES))
LIST_NAME = {c: N.getRemapFixName("CommandListSanhuaExorcist" + c[:1].upper() + c[1:] + "Textures", TARGET) for c in MAIN}
LINES_NAME = {c: N.getRemapFixName("CommandListSanhuaExorcist" + c[:1].upper() + c[1:] + "TextureLines", TARGET) for c in MAIN}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in dict.fromkeys(role for _, role in ROLES)}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:]) for role in dict.fromkeys(role for _, role in ROLES)}
MADE = {role: K.Resource + N.getRemapFixName(role, TARGET) for role in CREATED}


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    # the tables at the run's versions: each list line's register, where her own draws bind each role
    AT = [(c, T.getTextureRegister(SLOTS[c], layoutRole, TO, required = True), role) for c, layoutRole, role in LINES]
    SOURCE_REGS = {c: {reg: role for role in MAIN[c] for reg in (S.getTextureRegister(c, role + "@rabbitfx", FROM), S.getTextureRegister(c, role, FROM))
                       if reg is not None} for c in SLOTS}
    classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(S, FROM, roles = list(dict.fromkeys(role for _, role in ROLES)))

    parser = R(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
               keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount}, commandEdits = [
        # ---- what the mod writes: each resource's declaration; each component's keys with their `if`, here and in each
        #      linked .ini; the mod's overrides of her textures' hashes
        named("global", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({(0, "global", ""): [K.Filename]}, into = DECLARED)),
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
        #   merged: written for WWMI's merged skeleton (a vg_offset); a mod from before it carries each component's own bone ids
        #   drawing: a component draws when a line of it draws, or runs a list this file does not hold (a library's)
        #   undrawn: one that draws nothing and skips the game's draw -- unless every component looks so
        #   draws: each component's own draws (not a called list's), by (index count, first index)
        #   bypassed: the buffers the mod's shared list rebinds
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, SOURCE_OBJS, K.WWMIVgOffset)), "merged"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj for obj in SOURCE_OBJS if C.rowsOf(rows, obj, K.DrawIndexed) or any(
            iniFile.getSection(r.value.strip()) is None and not R.isWWMICall(r.value) for r in C.rowsOf(rows, obj, K.Run))}, "drawing"),
        FRB.GraphVarApply([ROWS, "drawing"], lambda rows, drawing: {obj for obj in SOURCE_OBJS if drawing and obj not in drawing
                                                                    and C.rowsOf(rows, obj, K.Handling, K.Skip)}, "undrawn"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: sorted({r.value.strip() for r in C.rowsOf(rows, obj, K.DrawIndexed) if r.section == r.rootSection},
                                                            key = FRB.IniParseData.drawRangeOf) for obj in SOURCE_OBJS}, "draws"),
        FRB.GraphVarApply([ROWS], lambda rows: [reg for reg in R.bypassableBuffers() if any(
            r.section.lower() == FRB.WWMINames.OverrideSharedResourcesList.lower() for r in C.rowsOf(rows, SOURCE_OBJS, reg))], "bypassed"),

        # ---- an undrawn component is none of this fix's (its target slot is hidden), and a component this file has no section
        #      of is no graph (an empty one still counts for `onlyWith`); a section that only WATCHES her vb0 is the fix's only
        #      in a file that draws none of her components
        *[named("undrawn", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "undrawn", onlyWhenKey = obj)) for obj in SOURCE_OBJS],
        named("undrawn", FRB.GraphFilter([(0, *obj) for obj in SOURCE_OBJS], lambda owner, part, i: True, removeEmptied = True)),
        named("watch", FRB.GraphFilter([(0, "", "watch")], lambda owner, part, i: not parser.parseData.collected(ROWS), removeEmptied = True)),

        # ---- what binds each of her roles in the mod, in the order 3DMigoto runs it, each under its own `if`: what the
        #      component binds at the role's register, then the mod's override of the role's hash, whose `this` has the last
        #      word where it fires -- a resource the mod could use only (its file in the folder and, for FLAT_REFUSED, not flat);
        #      where this file binds none, what a LINKED .ini binds on the component's draw, its file declared by the fix
        #      (relative to this .ini; the first linked file binding it)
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
            and not (role in FLAT_REFUSED and FRB.TexThumbprint.channelIsConstant(path, 0))]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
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
    found = parser.parseData.variables()          # what the parser decided
    # the tables at the run's versions: the skin's slots; her game textures; the textures the fix makes
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    HASH = {role: h for role in DOWNLOAD if role not in GAME_LEFT and role not in CREATED for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    STAND_IN = {**{role: DOWNLOAD[role] for role in HASH}, **MADE}
    NUMBER = {slot: FRB.WWMIParser.slotWithPrefix(("", slot), FRB.WWMINames.SlotPrefix) for slot in TARGET_SLOTS}
    # the merged skeleton the fix supplies a mod from before WWMI's (one merge list per Sanhua slot, not remapped: both are
    # under 256 bones)
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = False,
        latched = False, blendRemapBones = 0, blendRemapForward = "",
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- what the blend remap reads besides the blend: the mod's own merged ids where it has them, else -- a mod from
        #      before the merged skeleton -- its components lifted into her merged skeleton (VGRemaps component -> ""); no
        #      blend remap files (Sanhua is under 256 bones)
        FRB.GraphVarApply(["merged", ROWS], lambda merged, rows: FRB.WWMIBlend.RemapInputs(
            iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer") or "", S.getVGRemap(TARGET, FROM, TO, required = True),
            FRB.WWMIBlend.RemapFiles("", "", ""),
            None if merged or not iniFile.resourcePath(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(iniFile.resourcePath(K.WWMIIndexBuffer),
                {FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix): [r for row in C.rowsOf(rows, ("", c), K.DrawIndexed) for r in [FRB.IniParseData.drawRangeOf(row.value.strip())] if r is not None] for c in SLOTS},
                {FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix): [to for _, to in sorted(S.getVGRemap(SOURCE, FROM, FROM, c, "", required = True).remap.items())]
                 for c in SLOTS}))
            if iniFile.resourcePath(K.WWMIBlendBuffer) and iniFile.resourcePath(K.WWMIPositionBuffer) else None, "blendInputs"),

        # ---- a mod from before the merged skeleton: its slot's merge after the shared list, and the merged skeleton's sections
        FRB.GraphVarApply(["merged"], lambda merged: not merged, "legacy"),
        named("textureListCalls", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[obj[1]]]))],
                                 {K.Run: lambda value: value.strip().lower() == FRB.WWMINames.OverrideSharedResourcesList.lower()}, {}, False)]
                                                       for obj in SOURCE_OBJS}], onlyWhen = "legacy")),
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

        # ---- each component's texture list: its lines, in register order, each the mod's binding of the role with the last
        #      word where the component draws -- the role's stand-in first (her game texture, or the one the fix makes) where
        #      those do not cover every state -- and a list running them on the passes of the slot it goes to
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere"], lambda lines, bindings, drawnWhere: {c: [line
            for c2, reg, role in lines if c2 == c and drawnWhere[("", c)] is not None
            for where, mod in [(drawnWhere[("", c)], bindings[(c, role)])]
            for line in ([C.Row.conditioned(STAND_IN[role], None, reg)] if role in STAND_IN and not C.covers(mod, where) else []) + C.lastWord(mod, where, reg)]
            for c in MAIN}, "listLines"),
        *[named("textureLists", FRB.GraphCreate((0, "list", c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c: [
              FRB.SectionText(z3, LIST_NAME[c]).open(W.passGuard(T, SLOTS[c], "main", TO)).key(K.Run, LINES_NAME[c]).close().build(),
              C.templateOf(found["listLines"][c], z3, LINES_NAME[c])] if found["listLines"][c] else None))
          for c in MAIN],

        # ---- each list runs from its component, first thing (the mod's own register lines after it still win)
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[c])], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = ("list", c))) for c in MAIN],

        # ---- the files: her game textures, and the textures the fix makes, wherever a list binds one
        *[named("declareDownloads", FRB.ResRegCollect({(0, "list", c): lambda key: True for c in MAIN},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FRB.DownloadTools.versionFolder(S.hashes.versionOf(h, [SOURCE, role])), SOURCE, "Texture" + h, FRB.FileExt.DDS))})},
              resPredicates = {(0, "list", c): lambda key, value, d, role = role: value.strip() == DOWNLOAD[role] for c in MAIN}))
          for role, h in HASH.items()],
        *[named("createdTextures", FRB.ResRegCollect({(0, "list", c): lambda key: True for c in MAIN},
              {"created": FRB.TexCreate((0, "created", role), "", FRB.CppTexCreator(width, height, T.getMaterialColour(slot, colour, TO, required = True)),
                                        files = {MADE[role]: N.getModSuffixedName(role, K.RemapTex, TARGET) + FRB.FileExt.DDS})},
              resPredicates = {(0, "list", c): lambda key, value, d, role = role: value.strip() == MADE[role] for c in MAIN}))
          for role, (width, height, slot, colour) in CREATED.items()],

        # 1. THE REMAP: each component onto its target slot (two onto one slot: another file); the hash-only objects onto
        #    themselves (the shape keys in the mod's own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0, *TARGET_OBJ[c], lambda name: N.getRemapFixName(name, TARGET))] for c in SLOTS},
            (0, "", "boneData"): [(0, "", "boneData", lambda name: N.getRemapFixName(name, TARGET), True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "watch"): [(0, TARGET, "watch", lambda name: N.getRemapFixName(name, TARGET))],
            **{graph: [graph + (lambda name: name, True)]
               for graph in [(0, "", "fixSections"), (0, "", "skeleton"), *[(0, "list", c) for c in MAIN], *[(0, "download", role) for role in HASH],
                             *[(0, "created", role) for role in CREATED], *dict.fromkeys((0, "ref", role) for _, role in ROLES)]}})),

        # ---- each remapped section's numbers are its slot's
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
                  legacyMergeList = "" if found["merged"] else WS.mergeListName(SKELETON, n), gameBones = WS.gameBones(SKELETON), mergeWindowList = "",
                  mergeSkeletonList = N.getRemapFixName(FRB.WWMINames.MergeSkeletonList, TARGET), stashed = []))]))
          for n, slot in enumerate(TARGET_SLOTS)],

        # ---- the blend, through her vertex group row onto the skin's, in every file
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = S.getVGRemap(TARGET, FROM, TO, required = True),
                                              elements = lambda srcPath: FRB.BlendFile.byteElements(4), remapInputs = "blendInputs")},
            resPredicates = {(0, *obj): FRB.ResRegCollect.skipsKeywords() for obj in TARGET_OBJS}, everyGroup = True)),
        named("blend", FRB.GraphGroupRemap({(0, "", "blend"): [(0, "", "blend", lambda name: name, True)]})),

        # ---- the parser's texture graphs are not written; and nothing of SanhuaExorcist found means nothing is written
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
