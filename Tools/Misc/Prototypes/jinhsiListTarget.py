#
# ===== jinhsiList (target shape) =====
#
# Jinhsi -> JinhsiBlossom (WuWa) in chisaParfaitListTarget.py's shape: a WWMIParser with a classifier and ONE list of edits,
# a WWMIFixer with ONE list of edits around ONE GraphGroupRemap. Every rule is a named step over what the mod writes
# (GraphCollect rows); WWMIParser / WWMIFixer / WWMISections hold only WWMI's FACTS. Every hash, register, pass, colour and
# vertex group is read from the versioned asset tables at the run's versions.
#
# The Python twin of the compiled JinhsiList (WWMIList over its table): the same steps, in the same order, so the two can be
# A/B'd file by file. The skin's merged skeleton is past 256 bones, so her merged skeleton is remapped once a frame and the
# blend goes through a blend remap. Her body and her skirt swap slots on the skin; the skin's sheer skirt takes nothing.
# Both characters shade through their OWN colour ramp at t3 / t4, so every list binds HER ramp where the skin's draw binds its
# own.
#
#   py -3 jinhsiListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
#

import argparse
import functools
import operator
import os
import posixpath
import struct
import tempfile

import FixRaidenBoss2 as FRB

K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect
R, W, WS = FRB.WWMIParser, FRB.WWMIFixer, FRB.WWMISections
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
ROWS, DECLARED, THIS, LINKED, OVERRIDES, ALL = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked", "overrides", "all"
LINKED_SECTIONS = "linkedSections"
TEXTURE = FRB.IniGraphModObjKeywords.Texture
VERTEX_COUNT = K.Global + " " + K.WWMIMeshVertexCount

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Jinhsi", "JinhsiBlossom"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot: bangs, hair, face, eyes and the nape mark are the same parts on both; her body goes
# onto the skin's body slot and her skirt onto its dress slot. The skin's sheer skirt (component7) takes nothing
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component4",
         "component4": "component3", "component5": "component5", "component6": "component6"}

# each component's texture list on the skin's main pass: (the mod's role, the skin's name for that register's role)
MAIN = {"component0": [("bangsDiffuse", "bangsDiffuse"), ("bangsStrand", "bangsStrand"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")],
        "component1": [("hairDiffuse", "hairDiffuse"), ("hairStrand", "hairStrand"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")],
        "component2": [("faceMask", "faceMask"), ("faceDiffuse", "faceDiffuse"), ("ramp", "t4Ramp")],
        "component3": [("bodyNormal", "bodyNormal"), ("bodyMask", "bodyMask"), ("bodyDiffuse", "bodyDiffuse"), ("ramp", "t4Ramp")],
        "component4": [("skirtNormal", "dressNormal"), ("skirtDiffuse", "dressDiffuse"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")],
        "component5": [("eyeIris", "eyeIris"), ("eyeMask", "eyeMask"), ("eyeDiffuse", "eyeDiffuse")],
        "component6": [("napeGlow", "napeGlow"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")]}

# ...and its lists for the skin's other passes of the slot: the outline pass (other), her bangs' eye-highlight pass and her
# face's shadow pass (other2)
OTHER = {"component0": {"other": [("hairOutline", "hairOutline"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")],
                        "other2": [("eyeHighlight", "eyeHighlight"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")]},
         "component1": {"other": [("hairOutline", "hairOutline"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")]},
         "component2": {"other": [("faceDiffuse", "faceDiffuse"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")],
                        "other2": [("faceShadow", "faceShadow"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")]},
         "component3": {"other": [("bodyDiffuse", "bodyDiffuse"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")]},
         "component4": {"other": [("skirtDiffuse", "dressDiffuse"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")]},
         "component5": {"other": [("eyeHighlight", "eyeHighlight"), ("ramp", "t3Ramp"), ("ramp", "t4Ramp")]}}

# her roles the skin's slot has no register for, bound at her own register for a draw with her own shader (her hair's
# normal map, which her hair shader reads and the skin's does not)
OVERLAY = {"component1": ["hairMap"]}

# a role the mod has no texture for is her game texture, downloaded -- but these, the same textures on both skins
GAME_LEFT = ["eyeMask", "eyeIris", "napeGlow"]

# the influences a vertex the skin's draws read (both write 4) -- NO TABLE YET; the blend remap's stride is two bytes each
INFLUENCES = 4
BLEND_STRIDE = 2 * INFLUENCES

# the skin's body and dress shaders read the colour stream's blue, which her mods of her body and skirt leave white: those
# components' vertex colours are set where both characters' game meshes agree (VertexColourFile); her hair, face and eyes keep
# the mod's colours (an author's streaks on the hair, the irises' tint)
VERTEX_COLOURS = ["component3", "component4"]

TARGET_LABELS = {"component0": "bangs", "component1": "hair", "component2": "face", "component3": "dress", "component4": "body",
                 "component5": "eyes", "component6": "nape mark", "component7": "sheer skirt"}

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
NUMBER = {c: FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix) for c in SLOTS}
TARGET_OBJ = {c: (TARGET, SLOTS[c]) for c in SLOTS}
TARGET_OBJS = list(dict.fromkeys(TARGET_OBJ.values()))
HASH_ONLY = [("", "boneData"), ("", "shapekeyOffsets"), ("", "shapekeyScale")]

# each list line: (component, list kind -- "" the main pass, "game" the main pass's draws before the mod's section binds,
# "Overlay" a draw with her own shader, else the other pass's name --, the slot's name for the register -- the target slot's,
# her own component's for an overlay --, the mod's role)
LINES = ([(c, kind, (SLOTS[c], layoutRole), role) for c, pairs in MAIN.items() for kind in ("", "game") for role, layoutRole in pairs]
         + [(c, kind, (SLOTS[c], layoutRole + "@" + kind), role) for c, passes in OTHER.items() for kind, pairs in passes.items() for role, layoutRole in pairs]
         + [(c, "Overlay", (c, role), role) for c, roles in OVERLAY.items() for role in roles])
ROLES = list(dict.fromkeys((c, role) for c, _, _, role in LINES))
ROLE_NAMES = list(dict.fromkeys(role for _, role in ROLES))
LISTS = list(dict.fromkeys((c, kind) for c, kind, _, _ in LINES))
SUFFIX = {kind: "Pass" + str(int(kind[5:] or "1") - 1) if kind.startswith("other") else "Game" if kind == "game" else kind for _, kind in LISTS}
LIST_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "Textures" + SUFFIX[kind], TARGET) for c, kind in LISTS}
LINES_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "TextureLines" + SUFFIX[kind], TARGET) for c, kind in LISTS}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in ROLE_NAMES}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:]) for role in dict.fromkeys(role for *_, role in LINES)}
TEXCOORD = K.Resource + N.getRemapFixName("TexcoordNoNaN", TARGET)
COLOUR = K.Resource + N.getRemapFixName("VertexColour", TARGET)
FILE_GRAPHS = [(0, "", "texcoordFile")] + ([(0, "", "colourFile")] if VERTEX_COLOURS else [])


def gameMesh(modType, name, slot):
    """A character's game mesh -- (its vertex colours, its indices, its version) -- fetched as a download is, from the folder of
    the first texture the slot's main draw binds; None when it cannot be"""
    version = next((modType.hashes.versionOf(h, [name, role]) for reg in range(16) for role in [modType.getTextureRole(slot, "ps-t" + str(reg))] if role
                    for h in [modType.hashes.get([name, role], None, False)] if h is not None), None)
    if version is None:
        return None
    folder = FRB.DownloadTools.versionFolder(version)
    into = os.path.join(tempfile.gettempdir(), "AGRemapGameMeshes", name, folder)
    try:
        paths = [FRB.FileDownload(FRB.DownloadTools.url("WuWa", name, folder, name, kind, FRB.FileExt.Buf),
                                  FRB.DownloadTools.fixedFileName(name, kind, FRB.FileExt.Buf)).get(into)[0] for kind in ("Color", "Index")]
    except Exception:
        return None
    colours = FRB.VertexColourFile.readBytes(paths[0])
    if colours is None or FRB.VertexColourFile.readBytes(paths[1]) is None:
        return None
    return colours, FRB.IbFile(paths[1]).getIndices(), version


def gameVertices(modType, name, mesh, slot):
    """The vertices a slot of a character's game mesh draws"""
    first, count = modType.indices.get([name, "", slot], mesh[2], False), modType.indexCounts.get([name, "", slot], mesh[2], False)
    return [] if first is None or count is None else FRB.VertexColourFile.verticesOf(mesh[1], [(int(count), int(first))])


def vertexColourFile(iniFile, parser, meshFolder, draws):
    """The mod's vertex colours set where both characters' game meshes agree, as the fix's file -- {} when nothing changes"""
    colour, index = iniFile.resourcePath(K.WWMIColorBuffer), iniFile.resourcePath(K.WWMIIndexBuffer)
    fmt = parser.parseData.firstCollected(DECLARED, K.WWMIColorBuffer, K.Format)
    stride = parser.parseData.firstCollected(DECLARED, K.WWMIColorBuffer, K.Stride)
    if (not colour or not index or fmt is None or iniFile.downloadMode == FRB.DownloadMode.Disabled
            or (stride is not None and stride.value.strip() != str(FRB.VertexColourFile.Stride))):
        return {}
    modColours = FRB.VertexColourFile.readBytes(colour)
    if modColours is None or not SLOTS:
        return {}
    ibFormat = parser.parseData.firstCollected(DECLARED, K.WWMIIndexBuffer, K.Format)
    modIndices = FRB.IbFile(index, 4 if ibFormat is None else FRB.IbFile.bytesPerIndexOf(ibFormat.value.strip())).getIndices()
    first = next(iter(SLOTS.items()))
    source, target = gameMesh(S, SOURCE, first[0]), gameMesh(T, TARGET, first[1])
    if source is None or target is None:
        return {}
    overwrites = [FRB.VertexColourFile.Overwrite(
        FRB.VertexColourFile.verticesOf(modIndices, [r for v in draws.get(("", c), []) for r in [FRB.IniParseData.drawRangeOf(v)] if r is not None]),
        FRB.VertexColourFile.agreed(FRB.VertexColourFile.constantChannels(source[0], gameVertices(S, SOURCE, source, c)),
                                    FRB.VertexColourFile.commonChannels(target[0], gameVertices(T, TARGET, target, slot))))
        for c, slot in SLOTS.items() if c in VERTEX_COLOURS]
    changed = FRB.VertexColourFile.overwritten(modColours, overwrites)
    if changed is None:
        return {}
    return {COLOUR: FRB.FileAddCreate.File(keys = [(K.Type, K.Buffer), (K.Format, fmt.value.strip()), (K.Stride, str(FRB.VertexColourFile.Stride))],
                                           file = posixpath.join(meshFolder, TARGET + K.Remap + "Color.buf"), bytes = changed)}


def usableFile(iniFile, resource):
    """The path of a resource whose file is in the folder, else None"""
    path = iniFile.resourcePath(resource) if resource else None
    return path if path is not None and os.path.isfile(path) else None


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    # the tables at the run's versions: each list line's register; which of her roles are masks (a flat one is refused); her
    # skeleton's numberings; her game textures' thumbprints
    AT = [(c, kind, S.getTextureRegister(slot, layoutRole, FROM, required = True) if kind == "Overlay" else T.getTextureRegister(slot, layoutRole, TO, required = True), role)
          for c, kind, (slot, layoutRole), role in LINES]
    MASKS = {role for c, role in ROLES if S.getTextureKind(c, role, FROM) == "Mask"}
    NUMBERINGS = S.getSkeletonNumberings(FROM)

    def legacyNumbering():
        """a mod from before the merged skeleton: its components' own ids, lifted through her component maps -- read from her
        oldest numbering (its vb0 says nothing of its ids: a restored mod carries a newer one), in the newest at which those
        maps still say the same"""
        def mapsAt(at):
            return [dict(m.remap) if (m := S.getVGRemap(SOURCE, at, at, c, "")) is not None else {} for c in SLOTS]
        versions = [FRB.Version.parse(numbering.version) for numbering in NUMBERINGS]
        found, oldest = versions[0], mapsAt(versions[0])
        for at in versions[1:]:
            if mapsAt(at) != oldest:
                break
            found = at
        return found
    THUMBS = S.getTextureThumbprints(FROM)
    classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(S, FROM, roles = ROLE_NAMES)

    def sourceRegs(version):
        """per component, (register, role) where her own draws bind each role of its main list, first register first"""
        found = {}
        for c in SLOTS:
            regs = found[c] = {}
            for role in dict.fromkeys(role for d, kind, _, role in LINES if not kind.startswith("other") and d == c):
                for reg in (S.getTextureRegister(c, role + "@rabbitfx", version), S.getTextureRegister(c, role, version)):
                    if reg is not None and reg not in regs:
                        regs[reg] = role
        return found

    def usable(role, resource):
        path = usableFile(iniFile, resource)
        return path is not None and not (role in MASKS and FRB.TexThumbprint.channelIsConstant(path, 0))

    parser = R(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
               keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount}, commandEdits = [
        # ---- what the mod writes: each resource's declaration (its vertex count, and [Present]'s reset); every override's hash,
        #      `this` and tag; every line of the file; each component's keys with their `if`, here and in each linked .ini; the
        #      mod's overrides of her textures' hashes; every line of each linked .ini
        named("global", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({(0, "global", ""): [K.Filename, K.Type, K.Format, K.Stride, VERTEX_COUNT, "post " + K.WWMIObjectDetected]}, into = DECLARED)),
        named("collect", C({(0, "global", ""): [K.Hash, K.This, K.FilterIndex]}, into = OVERRIDES, withConditions = True)),
        named("collect", C({(0, "global", ""): lambda key: True}, into = ALL)),
        named("global", FRB.GraphRemove([(0, "global", "")])),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = ROWS, withConditions = True)),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = LINKED, linked = True, withConditions = True)),
        named("collect", C({(0, TEXTURE, role): [K.Hash, K.MatchPriority, K.This] for role in ROLE_NAMES}, into = THIS, withConditions = True)),
        *[step for n, linkedIni in enumerate(iniFile.linkedInis()) for step in [
            named("linkedSections", FRB.GraphCreate((0, "linkedGlobal", str(n)), z3 = z3, sectionsOf = lambda group, linkedIni = linkedIni:
                  list(linkedIni.getIfTemplates().values()) if group == 0 else [])),
            named("linkedSections", C({(0, "linkedGlobal", str(n)): lambda key: True}, into = LINKED_SECTIONS + str(n))),
            named("linkedSections", FRB.GraphRemove([(0, "linkedGlobal", str(n))]))]],

        # ---- the mod's own tags on her passes: a `filter_index` the mod gives one of her pass shaders (any version's
        #      DrawPasses row), per component: (the stage it tests, `vs` or `ps`; the tag)
        FRB.GraphVarApply([OVERRIDES], lambda rows: {c: [("ps" if key[2].endswith(".ps") else "vs", r.value.strip())
            for r in C.rowsOf(rows, ("global", ""), K.FilterIndex)
            for h in C.rowsOf(rows, ("global", ""), K.Hash) if h.section == r.section
            for key in S.drawPasses.getKeys(h.value.strip().lower()) if len(key) > 2 and key[0] == SOURCE and key[1] == c] for c in SLOTS}, "passTags"),

        # ---- where her own draws bind each role, in the layout of the game the mod was made for (its vb0's version, else the
        #      run's): the registers its own lines bind
        FRB.GraphVarApply([ROWS], lambda rows: next((v for r in C.rowsOf(rows, SOURCE_OBJS, K.Hash) for v in [S.hashes.versionOf(r.value.strip().lower(), [SOURCE, K.Vb0])]
                                                     if v is not None), FROM), "modVersion"),
        FRB.GraphVarApply(["modVersion"], sourceRegs, "sourceRegs"),

        # ---- facts off the .ini
        #   merged: written for WWMI's merged skeleton (a vg_offset); drawing: a component draws when a line of it draws, or runs
        #   a list this file does not hold; undrawn: draws nothing and skips the game's draw -- unless every component looks so;
        #   draws: its own draws; roots: its sections; drawn: with a draw, not undrawn; texKeys: the texture registers its
        #   sections write; late: the texture registers its own sections bind only after one of them has drawn -- none where the
        #   mod replaces a texture by hash; bypassed: the buffers the shared list rebinds; resets: [Present] resets
        #   $object_detected; noMesh: sections of her components but no mesh
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, SOURCE_OBJS, K.WWMIVgOffset)), "merged"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj for obj in SOURCE_OBJS if C.rowsOf(rows, obj, K.DrawIndexed) or any(
            iniFile.getSection(r.value.strip()) is None and not R.isWWMICall(r.value) for r in C.rowsOf(rows, obj, K.Run))}, "drawing"),
        FRB.GraphVarApply([ROWS, "drawing"], lambda rows, drawing: {obj for obj in SOURCE_OBJS if drawing and obj not in drawing
                                                                    and C.rowsOf(rows, obj, K.Handling, K.Skip)}, "undrawn"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: sorted({r.value.strip() for r in C.rowsOf(rows, obj, K.DrawIndexed) if r.section == r.rootSection},
                                                            key = FRB.IniParseData.drawRangeOf) for obj in SOURCE_OBJS}, "draws"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: {r.rootSection for r in C.rowsOf(rows, obj)} for obj in SOURCE_OBJS}, "roots"),
        FRB.GraphVarApply(["draws", "undrawn"], lambda draws, undrawn: {obj for obj in SOURCE_OBJS if obj not in undrawn and draws[obj]}, "drawn"),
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
        #      of is no graph; a section that only WATCHES her vb0 is the fix's only in a file that draws none of her components
        *[named("undrawn", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "undrawn", onlyWhenKey = obj)) for obj in SOURCE_OBJS],
        named("undrawn", FRB.GraphFilter([(0, *obj) for obj in SOURCE_OBJS], lambda owner, part, i: True, removeEmptied = True)),
        named("watch", FRB.GraphFilter([(0, "", "watch")], lambda owner, part, i: not parser.parseData.collected(ROWS), removeEmptied = True)),

        # ---- which numbering of her skeleton the mod's bone ids are in: off its geometry (a merged mod), else its vb0's version
        #      -- for a mod from before the merged skeleton (its components' own ids), the newest from her oldest on at which her
        #      component maps still say the same --,
        #      else her oldest (the run's, for a character with none filed)
        named("boneNumbering", FRB.GraphVarApply(["merged", ROWS], lambda merged, rows: legacyNumbering() if not merged and len(NUMBERINGS) > 1 else next(
            (FRB.Version.parse(NUMBERINGS[found.best].version) for found in [FRB.SkeletonNumberingProbe.probe(
                iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.WWMIBlendBuffer),
                iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer"), NUMBERINGS, S.getBoneCentroids(FRB.Version.parse(NUMBERINGS[-1].version)))] if found is not None)
            if merged and len(NUMBERINGS) > 1 and iniFile.resourcePath(K.WWMIPositionBuffer) and iniFile.resourcePath(K.WWMIBlendBuffer) else iter([]),
            next((version for r in C.rowsOf(rows, SOURCE_OBJS, K.Hash) for vb0 in [S.hashes.versionOf(r.value.strip().lower(), [SOURCE, K.Vb0])]
                  if vb0 is not None for version in [vb0]), FRB.Version.parse(NUMBERINGS[0].version) if NUMBERINGS else FROM)), "boneNumbering")),

        # ---- what binds each of her roles in the mod, in the order 3DMigoto runs it, each under its own `if`: what the component
        #      binds at the role's register, then the mod's overrides of the role's hashes, oldest hash first, one hash's sections
        #      by match_priority then section name -- a resource the mod could use only (its file in the folder and, for a mask,
        #      not flat); else a file that IS one of her game textures by its pixels; where this file binds none, what a LINKED
        #      .ini binds on the component's draw at that file's starting values, its file declared by the fix
        #   drawnWhere: the states each component draws in, which the bindings are asked to cover
        FRB.GraphVarApply([], lambda: {obj: where & FRB.Z3Predicate.valuesOf(z3, K.WWMIObjectDetected, FRB.Ranges([1]))
                                            & (iniFile.variableBounds() or FRB.Z3Predicate.trueValue(z3)) if where is not None else None
                                       for obj in SOURCE_OBJS for where in [parser.commandGraphs[obj].usedWhere(FRB.IniSectionGraph.drawUse, endIfUnused = True)
                                       if parser.commandGraphs.get(obj) and not parser.commandGraphs[obj].isEmpty() else None]}, "drawnWhere"),
        #   linkedStart: the values each linked file's variables start at; linkedFiles: per (component, role), the file a linked
        #   .ini binds at a register of the role, showing at its start
        FRB.GraphVarApply([], lambda: {linkedIni.file: parser.parseData.startingValues(LINKED_SECTIONS + str(n), z3)
                                       for n, linkedIni in enumerate(iniFile.linkedInis())}, "linkedStart"),
        FRB.GraphVarApply([LINKED, "linkedStart", "sourceRegs"], lambda rows, start, regsOf: dict(reversed([((c, role), os.path.relpath(path, iniFile.folder))
            for c, regs in regsOf.items() for reg, role in regs.items() if (c, role) in ROLES
            for row in C.rowsOf(rows, ("", c), reg) if row.iniFile is not None for path in [row.iniFile.resourcePath(row.value)] if path is not None
            and C.anyUnder([row], start.get(row.iniFile.file), z3)])), "linkedFiles"),
        #   identified: a file that IS one of her game textures by its pixels -- of a texture override of a hash none of her roles
        #   is, or a .dds the mod declares and no line names: (that texture's role, the resource, its condition)
        FRB.GraphVarApply([OVERRIDES, THIS, ALL], lambda rows, this, everything: [(key[1], resource, condition) for resource, condition in
            [(iniFile.resourceNamed(r.value), r.condition) for r in C.rowsOf(rows, ("global", ""), K.This)
             if r.section not in {t.section for role in ROLE_NAMES for t in C.rowsOf(this, (TEXTURE, role), K.This)}]
            + [(r.section, None) for r in C.rowsOf(everything, ("global", ""), K.Filename) if r.value.strip().lower().endswith(FRB.FileExt.DDS.lower())
               and not any(N.removeRefPrefix(v.value).strip().lower() == r.section.lower() for v in C.rowsOf(everything, ("global", "")))]
            if (path := usableFile(iniFile, resource)) is not None
            for found in [FRB.TexThumbprint.identifyFile(path, THUMBS, FRB.WWMIParser.ThumbprintSize, FRB.WWMIParser.IdentityMin, FRB.WWMIParser.IdentityGap)] if found
            for key in [S.hashes.getKey(found, None, [SOURCE, None], False)] if key and len(key) > 1], "identified"),
        #   a condition is read at $object_detected = 1 and, where the mod tags her passes, at each tag
        FRB.GraphVarApply([ROWS, THIS, "linkedFiles", "identified", "passTags", "sourceRegs"], lambda rows, this, linked, identified, passTags, regsOf: {(c, role): [C.Row.conditioned(resource,
            r.condition if r.condition is None else functools.reduce(operator.or_, [r.condition.withValue(K.WWMIObjectDetected, "1").withValue(stage, tag)
            for stage, tag in passTags[c] or [(K.WWMIObjectDetected, "1")]]))
            for r in (sorted(C.rowsOf(this, (TEXTURE, role), K.This),
                key = lambda r: (-S.hashes.age(SOURCE, next((h.value.strip() for h in C.rowsOf(this, (TEXTURE, role), K.Hash) if h.section == r.section), "")),
                                 next((int(p.value) for p in C.rowsOf(this, (TEXTURE, role), K.MatchPriority) if p.section == r.section), 0), r.section)) if any(t.value.strip().lower().startswith(K.TexRegPrefix) for t in C.rowsOf(rows, ("", c), K.CheckTextureOverride)) else []) + C.rowsOf(rows, ("", c), [reg for reg, ro in regsOf[c].items() if ro == role])
            for resource in [iniFile.resourceNamed(r.value)] if usable(role, resource)]
            or [C.Row.conditioned(resource, condition) for idRole, resource, condition in identified if idRole == role and usable(role, resource)]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
        #   flatLines: per (component, register its own lines bind a mask at), the flat files they bind there
        FRB.GraphVarApply([ROWS, "sourceRegs"], lambda rows, regsOf: {(c, reg): {r.value.strip() for r in C.rowsOf(rows, ("", c), reg)
            for path in [usableFile(iniFile, iniFile.resourceNamed(r.value))] if path is not None and FRB.TexThumbprint.channelIsConstant(path, 0)}
            for c in SLOTS for reg, role in regsOf[c].items() if role in MASKS and reg.lower().startswith(K.TexRegPrefix)}, "flatLines"),
        #   flatLeft: no role of hers is left to the game for a flat file
        FRB.GraphVarApply([], lambda: set(), "flatLeft"),
        *[named("linkedFiles", FRB.GraphCreate((0, "ref", role), z3 = z3, sectionsOf = lambda group, role = role: [
              FRB.SectionText(z3, REF_NAME[role]).key(K.Filename, rel).build() for rel in [next((rel for (c, ro), rel in parser.parseData.variables()["linkedFiles"].items()
              if ro == role and any(r.value == REF_NAME[role] for r in parser.parseData.variables()["bindings"].get((c, ro), []))), None)] if rel] or None))
          for role in ROLE_NAMES],
        named("lines", FRB.GraphVarApply([], lambda: AT, "lines")),         # each list line's register, for the fixer
    ])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    found = parser.parseData.variables()          # what the parser decided (the fixer files its own decisions here too)
    # her passes drawn her own way: one her table draws on both sides of its faces (`<pass>.cull = none`) or with her own game
    # shader (`<pass>.gameShader`); the names of the list each of such a component's draws runs and of the CustomShader per pass
    twoSided = lambda c, p: S.getDrawPass(c, p + ".cull", FROM) == "none"
    gameShader = lambda c, p: S.getDrawPass(c, p + ".gameShader", FROM)
    OWN_PASSES = {c: passes for c in sorted(SLOTS) for passes in [[p for p in S.getDrawPassNames(c, "main", FROM) if twoSided(c, p) or gameShader(c, p)]] if passes}
    drawId = lambda value: "_".join("".join(ch if ch.isdigit() else " " for ch in value.strip()).split())
    ownList = lambda c, value: K.CommandList + N.getRemapFixName("OwnShader" + c[0].upper() + c[1:] + "_" + drawId(value), TARGET)
    ownShader = lambda c, p, value: K.CustomShader + N.getRemapFixName("OwnShader" + c[0].upper() + c[1:] + p[0].upper() + p[1:] + "_" + drawId(value), TARGET)
    # the tables at the run's versions: the skin's slots; her vertex group row onto the skin's at the mod's numbering (the
    # blend remap's) and at her newest (the blend's); whether the skin is past 256 bones
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    NUMBERINGS = S.getSkeletonNumberings(FROM)
    ROW = S.getVGRemap(TARGET, found["boneNumbering"], TO, required = True)
    NEWEST_ROW = S.getVGRemap(TARGET, FRB.Version.parse(NUMBERINGS[-1].version) if NUMBERINGS else FROM, TO, required = True)
    BONES = set(ROW.remap.values())
    PAST_256 = max(BONES, default = -1) > FRB.WWMIBlend.MaxByteBone and len(BONES) <= FRB.WWMIBlend.RemapSize
    # her game textures: each role's hash at the run's version, fetched from its hash row's version folder
    HASH = {role: h for role in DOWNLOAD if role not in GAME_LEFT for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    FOLDER = {role: FRB.DownloadTools.versionFolder(S.hashes.versionOf(h, [SOURCE, role])) for role, h in HASH.items()}
    STAND_IN = {role: DOWNLOAD[role] for role in HASH}
    POSITION, VERTEX_VG = iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer")
    SKIPS = FRB.ResRegCollect.skipsKeywords()
    BLEND_FILE = next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMIBlendBuffer, K.Filename)] if r), "")
    MESH_FOLDER = posixpath.dirname(BLEND_FILE.replace("\\", "/"))
    # the WWMI runtime's values: her merged skeleton, remapped into the skin's numbering (once a frame on a latch where the mod
    # resets detection); the merge lists; the blend remap; the list after which a section's own lists run
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = PAST_256,
        latched = PAST_256 and found["resets"], blendRemapBones = len(BONES) if PAST_256 else 0,
        blendRemapForward = N.getRemapFixName(K.WWMIBlendRemapForwardBuffer, TARGET) if PAST_256 else "",
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])
    MERGE_LISTS = {N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET)} | {WS.mergeListName(SKELETON, n) for n in range(len(TARGET_SLOTS))}
    BLEND_REMAP = WS.BlendRemap(name = lambda name: N.getRemapFixName(name, TARGET), blendFile = N.getFixedBlendFile(BLEND_FILE, TARGET),
        remapFile = lambda which: posixpath.join(MESH_FOLDER, N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"),
        blendStride = BLEND_STRIDE, influences = INFLUENCES, blendReg = K.WWMIBlendReg)
    AFTER_SHARED = WS.blendRemapInitList(BLEND_REMAP) if PAST_256 else FRB.WWMINames.OverrideSharedResourcesList
    runIs = lambda name: {K.Run: lambda value: value.strip().lower() == name.lower()}
    # each register the mod's own lines bind, onto the skin's register of its role on the slot's main pass (none: dropped)
    MOVE = {c: {reg: to for reg, role in found["sourceRegs"][c].items() if reg.lower().startswith(K.TexRegPrefix)
                for to in [next((r for c2, kind, r, ro in found["lines"] if (c2, kind, ro) == (c, "", role)), None)] if to is not None} for c in SLOTS}
    # her game shaders' code and constant buffers, files beside the mod's mesh; the registers a CustomShader assigns are saved
    # before it runs and put back after; the resource a cycle of register moves goes through
    OWN_BUFFERS = {game: S.getGameShaderBuffers(game, FROM) for game in sorted({gameShader(c, p) for c, passes in OWN_PASSES.items() for p in passes} - {None})}
    shaderFile = lambda game: posixpath.join(MESH_FOLDER, N.getRemapElementName("", game, TARGET) + ".hlsl")
    bufferName = lambda game, reg: K.Resource + N.getRemapFixName(game + N.getRegTag(reg), TARGET)
    backupName = lambda reg: K.Resource + N.getRemapFixName("Own" + FRB.WWMINames.ShaderBackup + N.getRegTag(reg), TARGET)
    OWN_MOVE = K.Resource + N.getRemapFixName("OwnShaderMove", TARGET)
    # the graphs the remap writes into every file, and those a game texture may be bound in
    FIX_GRAPHS = [(0, "", "fixSections"), (0, "", "skeleton"), (0, "", "blendRemap"), *FILE_GRAPHS, *[(0, "list" + kind, c) for c, kind in LISTS],
                  *[(0, "download", role) for role in HASH], *dict.fromkeys((0, "ref", role) for _, role in ROLES),
                  *([(0, "", "ownShaderBuffers")] if OWN_BUFFERS else [])]
    BOUND_GRAPHS = [*[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "", c) for c in SLOTS]]
    UNDO = (W.removedLines() if PAST_256 else
            [(key, FRB.RegRemove.valueStartsWith(K.Ref)) for key in (K.WWMIBlendBufferOverride, K.WWMIMergedSkeletonOverride, K.WWMIExtraMergedSkeletonOverride)])

    def ownGuard(slot, p):
        """the guard of a target slot's pass: its vertex shaders' tags, and its pixel shader's tag where it has one (a pass the
        slot does not have: all its main passes)"""
        if p not in T.getDrawPassNames(slot, "main", TO):
            return W.passGuard(T, slot, "main", TO)
        tags = T.getDrawPassTags(slot, p, TO)
        vs = " || ".join("vs == " + tag for tag in tags)
        psTag = T.getDrawPass(slot, p + ".psTag", TO)
        return vs if psTag is None else ("(" + vs + ")" if len(tags) > 1 else vs) + " && ps == " + psTag

    def psTags():
        """each target pass's pixel shader with a tag (`<pass>.psTag`), the first tag of a shader two passes share"""
        tags = {}
        for slot in TARGET_SLOTS:
            for kind in ("main", "other"):
                for p in T.getDrawPassNames(slot, kind, TO):
                    ps, tag = T.getDrawPass(slot, p + ".ps", TO), T.getDrawPass(slot, p + ".psTag", TO)
                    if ps is not None and tag is not None:
                        tags.setdefault(ps, tag)
        return tags

    def ownMoves(c, slot, game):
        """the moves into her layout, read at her shader's version: each register of her pass reading a role the target's lists
        bound at another register takes it from there (the table's role on the target, else the role of her name), in an order
        that reads every register before it is written (a cycle through the move resource)"""
        at = S.gameShaders.versionOf(S.getGameShader(game, FROM, required = True), [SOURCE, "", game])
        pending = []
        for i in range(128):
            reg = "ps-t" + str(i)
            role = S.getTextureRole(c, reg, at)
            if not role:
                continue
            layout = next((l for r, l in MAIN.get(c, []) if r == role), None)
            onTarget = T.getTextureRegister(slot, layout, TO) if layout is not None else None
            if onTarget is None:
                onTarget = T.getTextureRegister(slot, role, TO)
            if onTarget is not None and onTarget != reg:
                pending.append([reg, onTarget])
        moves = []
        while pending:
            free = next((m for m in pending if not any(other[1] == m[0] for other in pending)), None)
            if free is None:
                saved = pending[0][0]
                moves.append((OWN_MOVE, K.Ref + " " + saved))
                for m in pending:
                    if m[1] == saved:
                        m[1] = OWN_MOVE
                continue
            moves.append((free[0], K.Ref + " " + free[1]))
            pending.remove(free)
        return moves

    def ownSections():
        sections, made, moved = [], set(), False
        backups = FRB.CustomShaderBackups(backupName)
        for c, passes in OWN_PASSES.items():
            if ("", c) not in found["draws"]:
                continue
            slot = SLOTS[c]
            for value in [v.strip() for v in found["draws"][("", c)]]:
                listName = ownList(c, value)
                if value.lower() == "auto" or listName in made:
                    continue
                made.add(listName)
                text, shaders = FRB.SectionText(z3, listName), []
                for i, p in enumerate(passes):
                    shader = ownShader(c, p, value)
                    runs, lines, assigned = [(K.Run, shader)], [], []
                    game = gameShader(c, p)
                    if game:
                        lines.append((K.Ps, shaderFile(game)))
                        for reg in OWN_BUFFERS[game]:
                            lines.append((reg, bufferName(game, reg)))
                            assigned.append((reg, ""))
                        for move in ownMoves(c, slot, game):
                            lines.append(move)
                            if move[0] == OWN_MOVE:
                                moved = True
                            else:
                                assigned.append((move[0], ""))
                        if c in OVERLAY:
                            lines.append((K.Run, LIST_NAME[(c, "Overlay")]))
                            assigned += [(at, "") for role in OVERLAY[c] for at in [S.getTextureRegister(c, role, FROM)] if at is not None]
                    if assigned:
                        runs = backups.wrap(runs, assigned)
                    if twoSided(c, p):
                        lines.append((K.Cull, "none"))
                    lines.append((K.DrawIndexed, value))
                    (text.open if i == 0 else text.orElseIf)(ownGuard(slot, p))
                    text.keys(runs)
                    shaders.append(FRB.SectionText(z3, shader).keys(lines).build())
                sections.append(text.orElse().key(K.DrawIndexed, value).close().build())
                sections += shaders
        if moved:
            sections.append(FRB.SectionText(z3, OWN_MOVE).build())
        return sections + [backups.section(reg) for reg in backups.registers()]

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- a file that declares no mesh has no fix of its own: its graphs go first
        named("giveUp", FRB.GraphGroupRemove(onlyWhen = "noMesh")),
        # ---- the fix's files, each beside the mod's mesh: the texcoords cleaned for the skin's passes, only where that changes
        #      something; what the blend remap reads besides the blend
        FRB.GraphVarApply([], lambda: {TEXCOORD: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, TARGET + K.Remap + "Texcoord.buf"), bytes = cleaned)
            for fmt, stride in [tuple(next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, key)] if r), default)
                                      for key, default in ((K.Format, K.FormatR16G16Float), (K.Stride, "16")))]
            for cleaned in [FRB.TexcoordFile.cleanedBytes(iniFile.resourcePath(K.WWMITexcoordBuffer), int(stride), iniFile.resourcePath(K.WWMIIndexBuffer))]
            if cleaned is not None} if iniFile.resourcePath(K.WWMITexcoordBuffer) and iniFile.resourcePath(K.WWMIIndexBuffer) else {}, "texcoordFile"),
        FRB.GraphVarApply(["texcoordFile"], bool, "texcoordCleaned"),
        # ---- the mod's vertex colours, set on each component to the value of every channel her game mesh holds at one value
        #      that the target slot's game mesh mostly holds too; both game meshes fetched as downloads are, from the folder of
        #      the first texture the slot's main draw binds (none with downloads disabled); only where that changes something
        *([FRB.GraphVarApply(["draws"], lambda draws: vertexColourFile(iniFile, parser, MESH_FOLDER, draws), "colourFile"),
           FRB.GraphVarApply(["colourFile"], bool, "colourFixed")] if VERTEX_COLOURS else []),
        FRB.GraphVarApply(["merged", "draws"], lambda merged, draws: FRB.WWMIBlend.RemapInputs(
            POSITION, VERTEX_VG or "", ROW, FRB.WWMIBlend.RemapFiles(*[BLEND_REMAP.remapFile(which) for which in ("VertexVG", "Forward", "Reverse")])
                if PAST_256 else FRB.WWMIBlend.RemapFiles("", "", ""),
            None if merged or not iniFile.resourcePath(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(iniFile.resourcePath(K.WWMIIndexBuffer),
                {NUMBER[c]: [FRB.IniParseData.drawRangeOf(v) for v in draws[("", c)]] for c in SLOTS},
                {NUMBER[c]: list(S.getVGRemap(SOURCE, found["boneNumbering"], found["boneNumbering"], c, "", required = True).remap.values()) for c in SLOTS}))
            if iniFile.resourcePath(K.WWMIBlendBuffer) and POSITION else None, "blendInputs"),

        # ---- per source component, after the shared list: its slot's merge and (past 256 bones) the blend remap -- where the
        #      skin is past 256 bones or the mod is from before the merged skeleton
        FRB.GraphVarApply(["merged"], lambda merged: PAST_256 or not merged, "merging"),
        named("textureListCalls", FRB.GraphGroupEdit([{obj: [
            FRB.RegSurroundedAdd([(K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[obj[1]]])), *([(K.Run, WS.blendRemapInitList(BLEND_REMAP))] if PAST_256 else [])],
                                 runIs(FRB.WWMINames.OverrideSharedResourcesList), {}, False)]
            for obj in SOURCE_OBJS}], onlyWhen = "merging")),

        # ---- the shared list parks each buffer it rebinds before rebinding it, and the cleanup list puts them back
        FRB.GraphVarApply(["bypassed"], bool, "bypassing"),
        named("bypass", FRB.GraphGroupEdit([{obj: [*[FRB.RegPartEdit(FRB.RegAnchorAdd([reg], lambda key, value, reg = reg:
                                                       [(K.Resource + N.getRemapFixName("Bypass" + reg.lower().capitalize(), TARGET), K.Ref + " " + reg)],
                                                       FRB.RegAnchorAdd.Placement.Before, None, True, True),
                                                       lambda section: section.lower() == FRB.WWMINames.OverrideSharedResourcesList.lower())
                                                     for reg in found["bypassed"]],
                                                   FRB.RegPartEdit(FRB.RegAdd([(K.Run, WS.restoreListName(TARGET))], True, True),
                                                                   lambda section: section.lower() == FRB.WWMINames.CleanupSharedResourcesList.lower())]
                                             for obj in SOURCE_OBJS}], onlyWhen = "bypassing")),

        # ---- the fix's own sections, when the mod draws any of her components: the pass shaders' tags, the parked buffers'
        #      resources and their restore list; her merged skeleton (past 256 bones, or for a mod from before it) and the blend
        #      remap (past 256 bones)
        named("fixSections", FRB.GraphCreate((0, "", "fixSections"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePass" + str(i), TARGET)).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(W.passOverrides(T, TO))],
            # a pass's pixel shader's tag (`<pass>.psTag`), where two passes of one vertex shader need telling apart
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePassPs" + str(i), TARGET)).keys([(K.Hash, ps), (K.FilterIndex, tag)]).build()
              for i, (ps, tag) in enumerate(psTags().items())],
            *WS.bypassSections(z3, [(reg, K.Resource + N.getRemapFixName("Bypass" + reg.lower().capitalize(), TARGET)) for reg in found["bypassed"]],
                               WS.restoreListName(TARGET))])),
        named("skeleton", FRB.GraphCreate((0, "", "skeleton"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group:
              WS.skeletonSections(z3, SKELETON) if PAST_256 or not found["merged"] else [])),
        named("blendRemap", FRB.GraphCreate((0, "", "blendRemap"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group:
              WS.blendRemapSections(z3, BLEND_REMAP) if PAST_256 else [])),

        # ---- each component's texture lists: its lines, in the table's order, each the mod's binding of the role with the last
        #      word where the component draws -- the role's stand-in first (her game texture) where those do not cover every state
        #      (and in the game list, the stand-in alone) -- and a list running them on the passes of the slot it goes to; a list
        #      with no line is none. A pass the skin's table says a remap does not draw on (`<pass>.draw = none`) is told so
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere", "flatLeft", "late"], lambda lines, bindings, drawnWhere, flatLeft, late: {(c, kind): [] if kind == "game" and not late.get(c) else [line
            for where in [drawnWhere.get(("", c))] if where is not None
            for c2, kind2, reg, role in lines if (c2, kind2) == (c, kind)
            for mod in [bindings.get((c, role), [])]
            for line in ([C.Row.conditioned(STAND_IN[role], None, reg)] if role in STAND_IN and (c, role) not in flatLeft and (kind == "game" or not C.covers(mod, where)) else [])
                        + (C.lastWord(mod, where, reg) if kind != "game" else [])]
            + ([C.Row.conditioned("null", None, K.Ib)] if kind not in ("", "game") and T.getDrawPass(SLOTS[c], kind + ".draw", TO) == "none"
               and drawnWhere.get(("", c)) is not None else [])
            for c, kind in LISTS}, "listLines"),
        *[named("textureLists", FRB.GraphCreate((0, "list" + kind, c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c, kind = kind: [
              FRB.SectionText(z3, LIST_NAME[(c, kind)]).key(K.Run, LINES_NAME[(c, kind)]).build() if kind == "Overlay" else
              FRB.SectionText(z3, LIST_NAME[(c, kind)]).open(W.passGuard(T, SLOTS[c], "main" if kind in ("", "game") else kind, TO))
                  .key(K.Run, LINES_NAME[(c, kind)]).close().build(),
              C.templateOf(found["listLines"][(c, kind)], z3, LINES_NAME[(c, kind)])] if found["listLines"][(c, kind)] else None))
          for c, kind in LISTS],

        # ---- each list runs from its component: the main list first thing, the others after the section's own lists
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "")])], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = ("list", c))) for c in MAIN],
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, kind)])], runIs(AFTER_SHARED), {}, False)]}],
              onlyWith = ("list" + kind, c))) for c, kind in LISTS if kind and kind != "Overlay"],

        # ---- the cleaned texcoords, where the clean changed anything: bound after the section's own lists, in every remapped section
        named("cleanTexcoords", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)], runIs(AFTER_SHARED), {}, False)]
                                                     for obj in SOURCE_OBJS}], onlyWhen = "texcoordCleaned")),
        # ---- the set vertex colours, where setting them changed anything: bound after the section's own lists, in every remapped section
        *([named("vertexColours", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMIColorReg, COLOUR)], runIs(AFTER_SHARED), {}, False)]
                                                       for obj in SOURCE_OBJS}], onlyWhen = "colourFixed"))] if VERTEX_COLOURS else []),
        # ---- a pass of hers drawn her own way on the target: one her table draws on both sides of its faces (`<pass>.cull =
        #      none`) or with her own game shader (`<pass>.gameShader`). Each draw of such a component runs a list that, on the
        #      target slot's pass of the same name (its vertex shaders' tags, and its pixel shader's `<pass>.psTag` where it has
        #      one), draws it through a CustomShader: with `cull = none` where she draws both sides, with her shader where she
        #      names one -- its code and constant buffers files beside the mod's mesh, the textures the lists bound at the
        #      target's registers moved to hers (`ref`), a role of hers the target has no register for bound by her overlay list
        #      -- and as it was on the slot's other passes. Every register a CustomShader assigns is saved before it runs and put
        #      back after (a later draw reads it)
        named("ownShader", FRB.GraphGroupEdit([{("", c): [FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value, c = c: None if value.strip().lower() == "auto"
                                                          else [(K.Run, ownList(c, value))], FRB.RegAnchorAdd.Placement.Replace)]
                                                for c in OWN_PASSES}])),
        named("ownShader", FRB.GraphCreate((0, "", "ownShader"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: ownSections())),
        *([named("ownShader", FRB.ResRegCollect({(0, "", "ownShader"): list(dict.fromkeys(reg for buffers in OWN_BUFFERS.values() for reg in buffers))},
                                                {"ownShaderBuffer": FRB.FileAddCreate((0, "", "ownShaderBuffers"), files = {bufferName(game, reg): FRB.FileAddCreate.File(
                                                    keys = [(K.Type, K.Buffer), (K.Format, K.FormatR32G32B32A32FloatDxgi)],
                                                    file = posixpath.join(MESH_FOLDER, N.getRemapElementName("", game + N.getRegTag(reg), TARGET) + ".buf"),
                                                    bytes = struct.pack("<%dI" % len(words), *words)) for game, buffers in OWN_BUFFERS.items() for reg, words in buffers.items()})},
                                                resPredicates = {(0, "", "ownShader"): SKIPS})),
           named("ownShader", FRB.ResRegCollect({(0, "", "ownShader"): K.Ps},
                                                {"ownShaderSource": FRB.FileRefAdd(files = {shaderFile(game): S.getGameShader(game, FROM, required = True).encode("utf-8")
                                                                                             for game in OWN_BUFFERS})},
                                                resPredicates = {(0, "", "ownShader"): SKIPS}))] if OWN_BUFFERS else []),

        # ---- the files: the cleaned texcoords; her game textures, wherever a list or a mod's own line binds one
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMITexcoordReg for obj in SOURCE_OBJS}, {"texcoord": FRB.FileAddCreate(FILE_GRAPHS[0], files = "texcoordFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == TEXCOORD for obj in SOURCE_OBJS})),
        *([named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMIColorReg for obj in SOURCE_OBJS}, {"colour": FRB.FileAddCreate((0, "", "colourFile"), files = "colourFile")},
                                               resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == COLOUR for obj in SOURCE_OBJS}))] if VERTEX_COLOURS else []),
        *[named("declareDownloads", FRB.ResRegCollect({graph: lambda key: True for graph in BOUND_GRAPHS},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FOLDER[role], SOURCE, "Texture" + h, FRB.FileExt.DDS))})},
              resPredicates = {graph: lambda key, value, d, role = role: value.strip() == DOWNLOAD[role] for graph in BOUND_GRAPHS}))
          for role, h in HASH.items()],

        # 1. THE REMAP: each component onto its target slot; the hash-only objects onto themselves (the shape keys in the mod's
        #    own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0, *TARGET_OBJ[c], lambda name: N.getRemapFixName(name, TARGET))] for c in SLOTS},
            (0, "", "boneData"): [(0, "", "boneData", lambda name: N.getRemapFixName(name, TARGET), True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "watch"): [(0, TARGET, "watch", lambda name: N.getRemapFixName(name, TARGET))],
            **{graph: [graph + (lambda name: name, True)] for graph in FIX_GRAPHS}})),

        # ---- each remapped section drops the lines that would undo the remap and RabbitFX's routing; its own texture lines move
        #      onto the skin's registers of their roles, and a line the fix's would collide with -- a source role with no place on
        #      the skin, or a register the fix binds there -- is dropped; its numbers are its slot's
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [
            FRB.RegRemove(UNDO),
            FRB.RegPartEdit(FRB.RegRemove([*[(reg, None) for reg in FRB.RabbitFX.TextureKeys], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower()))]),
                            lambda section: True),
            FRB.RegRemove([(reg, None) for reg in found["texKeys"][c] if reg not in MOVE[c]
                           and (reg in found["sourceRegs"][c] or any(c2 == c and r == reg for c2, _, r, _ in found["lines"]))]),
            FRB.RegRemap({reg: [to] for reg, to in MOVE[c].items()})] for c in SLOTS}], everyGroup = True)),
        named("slotValues", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegNewVals({key: str(table.get([TARGET, "", SLOTS[c]], TO)) for key, table in
            [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts), (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
            for c in SLOTS}], everyGroup = True)),

        # ---- the hashes onto the skin's, and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)] for obj in TARGET_OBJS + [(TARGET, "watch")]},
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound), **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound)
                                                                             for s in ("", "_batch0", "_batch1")}}, TARGET, SOURCE, FROM, TO),
                     FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: T.getShapeKeyDispatchSize(TO, required = True) for n in "01"})]
               for obj in HASH_ONLY}}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: the skin's own geometry skipped and its bones merged
        *[named("hideSections", FRB.GraphCreate((0, TARGET, "hide" + slot), z3 = z3, onlyWith = TARGET_OBJS,
              onlyWithout = [TARGET_OBJ[c] for c in SLOTS if SLOTS[c] == slot], sectionsOf = lambda group, n = n, slot = slot: [WS.hideSection(z3, WS.Hide(
                  name = K.TextureOverride + TARGET + slot[:1].upper() + slot[1:] + K.Remap + "Hide",
                  comment = "; nothing of the mod is drawn through " + TARGET + "'s " + TARGET_LABELS[slot] + " slot: the skin's own geometry is skipped and its bones still merged",
                  vb0Hash = T.hashes.get([TARGET, K.Vb0], TO), indexOffset = str(T.indices.get([TARGET, "", slot], TO)), indexCount = str(T.indexCounts.get([TARGET, "", slot], TO)),
                  vgOffset = str(T.vgOffsets.get([TARGET, "", slot], TO)), vgCount = str(T.vgCounts.get([TARGET, "", slot], TO)), slot = str(n),
                  legacyMergeList = "" if found["merged"] else WS.mergeListName(SKELETON, n),
                  mergeWindowList = N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET) if PAST_256 else "",
                  mergeSkeletonList = N.getRemapFixName(FRB.WWMINames.MergeSkeletonList, TARGET), stashed = []))]))
          for n, slot in enumerate(TARGET_SLOTS)],

        # ---- past 256 bones, the frame's skeleton remap, latched on $object_detected where the mod's [Present] resets it
        FRB.GraphVarApply(["resets"], lambda resets: PAST_256 and resets, "latching"),
        named("latch", FRB.GraphGroupEdit([{obj: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(K.WWMIObjectDetected + " == 0")
                                                  .key(K.Run, N.getRemapFixName(K.CommandList + "RemapMergedSkeleton", TARGET)).close().build(),
                                                  FRB.RegIfTemplateAdd.Position.BeforeTopKey, K.WWMIObjectDetected, value = "1", everySection = True,
                                                  sectionFilter = lambda name, section: bool(MERGE_LISTS & {c for cs in section.calledSubCommands.values() for c in cs})),
                                                  FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(K.WWMIObjectDetected + " == 0")
                                                  .key(K.Run, N.getRemapFixName(K.CommandList + "RemapMergedSkeleton", TARGET)).close()
                                                  .key(K.WWMIObjectDetected, "1").build(), FRB.RegIfTemplateAdd.Position.BeforeFirstIf, everySection = True,
                                                  sectionFilter = lambda name, section: section.firstVal(K.WWMIObjectDetected) is None
                                                      and bool(MERGE_LISTS & {c for cs in section.calledSubCommands.values() for c in cs}))]
                                            for obj in TARGET_OBJS + [(TARGET, "hide" + slot) for slot in TARGET_SLOTS]}], everyGroup = True, onlyWhen = "latching")),

        # ---- the blend, through her vertex group row onto the skin's (past 256 bones her newest numbering,
        #      the mod's own being the blend remap's; else the mod's own), at the skin's width, in every file -- past 256 bones in the remap's local ids
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = NEWEST_ROW if PAST_256 else ROW, influences = INFLUENCES, remapInputs = "blendInputs",
                                              elements = lambda srcPath: FRB.WWMIBlend.blendElements(FRB.WWMIBlend.influencesOf(os.path.join(iniFile.folder, srcPath), 0, POSITION or "")),
                                              **({"pairedIds": lambda srcPath: [FRB.VGRemapBlendReplace.PairedIds(os.path.normpath(os.path.join(iniFile.folder, BLEND_REMAP.remapFile("VertexVG"))), 2)]}
                                                 if PAST_256 else {}))},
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
