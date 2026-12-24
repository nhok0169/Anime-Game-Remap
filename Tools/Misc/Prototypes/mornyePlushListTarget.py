#
# ===== mornyePlushList (target shape) =====
#
# MornyePlush -> Mornye (WuWa) in mornyeListTarget.py's shape, the other way round: a WWMIParser with a classifier and ONE list
# of edits, a WWMIFixer with ONE list of edits around ONE GraphGroupRemap. Every hash, register, pass, colour and vertex group
# is read from the versioned asset tables at the run's versions.
#
# Mornye's merged skeleton is past 256 bones too. The skin draws three opaque parts where Mornye draws two, so her boots and
# gloves are a second section on Mornye's body slot; her stockings go through Mornye's see-through veil slot. Her body and her
# boots and gloves are drawn with her own shaders (`<pass>.gameShader`): their fur is loose cards her shader cuts into strands,
# and their gold glows; the outline pass is Mornye's own shader with the fur cards left out.
#
#   py -3 mornyePlushListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
#
import argparse
import functools
import operator
import os
import posixpath
import re
import struct

import FixRaidenBoss2 as FRB

K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect
R, W, WS = FRB.WWMIParser, FRB.WWMIFixer, FRB.WWMISections
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
ROWS, DECLARED, THIS, LINKED, OVERRIDES, ALL = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked", "overrides", "all"
LINKED_SECTIONS = "linkedSections"
LINKED_THIS = "linkedThis"
TEXTURE = FRB.IniGraphModObjKeywords.Texture
VERTEX_COUNT = K.Global + " " + K.WWMIMeshVertexCount

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "MornyePlush", "Mornye"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot: bangs, hair, face, body and eyes are the same parts on both; her coat goes onto Mornye's
# skirt slot, her stockings onto Mornye's veil slot. Mornye's see-through accessories (component7) take nothing.
# SAME_FILE: a further section on its slot, in the mod's own file (her boots and gloves, on the body slot too)
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component3",
         "component4": "component3", "component5": "component5", "component6": "component4", "component7": "component6"}
SAME_FILE = ["component4"]

# each component's texture list on Mornye's main pass: (the mod's role, Mornye's name for that register's role)
MAIN = {"component0": [(role, role) for role in ("bangsMask", "bangsDiffuse", "bangsRamp", "hairShadeRamp", "bangsStrand")],
        "component1": [(role, role) for role in ("hairMask", "hairDiffuse", "hairRamp", "hairShadeRamp", "hairStrand")],
        "component2": [("faceMask", "faceMask"), ("faceDiffuse", "faceDiffuse"), ("ramp", "ramp")],
        "component3": [*[(role, role) for role in ("upperNormal", "upperMask", "upperDetail", "upperDiffuse", "matcap", "ramp")]],
        "component4": [("lowerNormal", "upperNormal"), ("lowerMask", "upperMask"), ("lowerDetail", "upperDetail"), ("lowerDiffuse", "upperDiffuse"),
                       ("matcap", "matcap"), ("ramp", "ramp")],
        "component5": [("coatNormal", "lowerNormal"), ("coatMask", "lowerMask"), ("coatDetail", "lowerDetail"), ("coatDiffuse", "lowerDiffuse"),
                       ("matcap", "matcap"), ("coatGlow", "lowerGlow"), ("ramp", "ramp")],
        "component6": [("stockingNormal", "veilNormal"), ("stockingMask", "veilMask"), ("stockingDiffuse", "veilDiffuse"), ("matcap", "matcap")],
        "component7": [(role, role) for role in ("eyeIris", "eyeMask", "eyeDiffuse")]}

# ...and its lists for Mornye's other passes of the slot: the outline pass (other; the eyes' is their highlight), her face's
# shadow pass (other2); a see-through slot's velocity pass (other) and its depth and light passes (other2)
OTHER = {"component0": {"other": [("bangsDiffuse", "bangsDiffuse")]},
         "component1": {"other": [("hairDiffuse", "hairDiffuse")]},
         "component2": {"other2": [("faceShadow", "faceShadow")]},
         "component3": {"other": [("upperDiffuse", "upperDiffuse")]},
         "component4": {"other": [("lowerDiffuse", "upperDiffuse")]},
         "component5": {"other": [("coatDiffuse", "lowerDiffuse")]},
         "component6": {"other": [("stockingDiffuse", "veilDiffuse")],
                        "other2": [("stockingNormal", "veilNormal"), ("stockingMask", "veilMask"), ("stockingDiffuse", "veilDiffuse"), ("matcap", "matcap")]},
         "component7": {"other": [("eyeHighlight", "eyeHighlight")]}}

# her roles Mornye's slot has no register for, bound at her own register for a draw with her own shader on the slot's main
# passes ("Overlay")
OVERLAY = {"component3": ["sparkle", "foil", "upperFur", "sheerNoise"], "component4": ["lowerCells", "lowerFlow", "lowerCloud", "sheerNoise"]}

# the textures the fix makes: role -> (width, height, Mornye's slot, its colour)
CREATED = {}

# a role the mod has no texture for is her game texture, downloaded -- but these, the same textures on both characters
GAME_LEFT = ["bangsMask", "bangsRamp", "hairShadeRamp", "bangsStrand", "matcap", "eyeIris", "eyeDiffuse", "eyeHighlight", "faceShadow"]

# the texture edits: her role -> the edit's name in the file it writes. Her face mask is packed Mornye's way; the code map of her
# coat is numbered Mornye's way
EDITS = [("faceMask", "FaceMaskRepack", ""), ("coatDetail", "CoatCodes", ""), ("coatMask", "CoatMetalness", ""), ("coatNormal", "CoatRoughness", ""),
         ("coatDiffuse", "CoatWarmth", ""), ("ramp", "CoatRamp", "component5")]

# the influences a vertex the skin's draws read (both write 8) -- NO TABLE YET; the blend remap's stride is two bytes each
INFLUENCES = 8
BLEND_STRIDE = 2 * INFLUENCES

TARGET_LABELS = {"component0": "bangs", "component1": "hair", "component2": "face", "component3": "body", "component4": "veil",
                 "component5": "skirt", "component6": "eyes", "component7": "see-through accessories"}

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
NUMBER = {c: FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix) for c in TARGET_LABELS}
TARGET_OBJ = {c: (TARGET, SLOTS[c] + "_" + str(NUMBER[c])) if c in SAME_FILE else (TARGET, SLOTS[c]) for c in SLOTS}
TARGET_OBJS = list(dict.fromkeys(TARGET_OBJ.values()))
HASH_ONLY = [("", "boneData"), ("", "shapekeyOffsets"), ("", "shapekeyScale")]

# each list line: (component, list kind -- "" the main pass, "game" the main pass's draws before the mod's section binds,
# "Overlay" a draw with her own shader, else the other pass's name --, the slot's name for the register -- the target slot's,
# her own component's for an overlay --, the mod's role)
LINES = ([(c, kind, (SLOTS[c], layoutRole), role) for c, pairs in MAIN.items() for kind in ("", "game") for role, layoutRole in pairs]
         + [(c, kind, (SLOTS[c], layoutRole + "@" + kind), role) for c, passes in OTHER.items() for kind, pairs in passes.items() for role, layoutRole in pairs]
         + [(c, "Overlay", (c, role), role) for c, roles in OVERLAY.items() for role in roles])
ROLES = list(dict.fromkeys((c, role) for c, _, _, role in LINES if role not in CREATED))
ROLE_NAMES = list(dict.fromkeys(role for _, role in ROLES))
LISTS = list(dict.fromkeys((c, kind) for c, kind, _, _ in LINES))
SUFFIX = {kind: "Pass" + str(int(kind[5:] or "1") - 1) if kind.startswith("other") else "Game" if kind == "game" else kind for _, kind in LISTS}
LIST_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "Textures" + SUFFIX[kind], TARGET) for c, kind in LISTS}
LINES_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "TextureLines" + SUFFIX[kind], TARGET) for c, kind in LISTS}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in ROLE_NAMES}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:]) for role in ROLE_NAMES}
MADE = {role: K.Resource + N.getRemapFixName(role, TARGET) for role in CREATED}
TEXCOORD = K.Resource + N.getRemapFixName("TexcoordNoNaN", TARGET)
SHAPE_KEYS = [("ShapeKeyVertexId", "DXGI_FORMAT_R32_UINT", "4", "vertexIds", K.WWMIShapeKeyVertexIdReg),
              ("ShapeKeyVertexOffset", "DXGI_FORMAT_R16_FLOAT", "2", "vertexOffsets", K.WWMIShapeKeyVertexOffsetReg),
              ("ShapeKeyOffset", "DXGI_FORMAT_R32G32B32A32_UINT", "16", "offsets", K.WWMIShapeKeyOffsetReg)]
FILE_GRAPHS = [(0, "", "texcoordFile")]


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
          for c, kind, (slot, layoutRole), role in LINES if kind != "Overlay" or S.getTextureRegister(slot, layoutRole, FROM) is not None]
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

    def checksTextures(rows, c):
        """whether component 'c' checks its textures' hashes (an override of one fires on its draw only there)"""
        return any(r.value.strip().lower().startswith(K.TexRegPrefix) for r in C.rowsOf(rows, ("", c), K.CheckTextureOverride))

    disabled = lambda ini: any(N.isDisabled(part) for part in re.split(r"[\\/]", ini.file or ""))
    loaded = lambda linkedIni: linkedIni is not None and (disabled(iniFile) or not disabled(linkedIni))     # 3DMigoto loads no DISABLED file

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
        named("collect", C({(0, TEXTURE, role): [K.Hash, K.This] for role in ROLE_NAMES}, into = LINKED_THIS, linked = True, withConditions = True)),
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
        #   draws: its own draws; texKeys: the texture registers its
        #   sections write; late: the texture registers its own sections bind only after one of them has drawn -- none where the
        #   mod replaces a texture by hash; bypassed: the buffers the shared list rebinds; resets: [Present] resets
        #   $object_detected; noMesh: sections of her components but no mesh
        FRB.GraphVarApply([ROWS], lambda rows: bool(C.rowsOf(rows, SOURCE_OBJS, K.WWMIVgOffset)), "merged"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj for obj in SOURCE_OBJS if C.rowsOf(rows, obj, K.DrawIndexed) or any(
            iniFile.getSection(r.value.strip()) is None and not R.isWWMICall(r.value) for r in C.rowsOf(rows, obj, K.Run))}, "drawing"),
        FRB.GraphVarApply([ROWS, "drawing"], lambda rows, drawing: {obj for obj in SOURCE_OBJS if drawing and obj not in drawing
                                                                    and C.rowsOf(rows, obj, K.Handling, K.Skip)}, "undrawn"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: sorted({r.value.strip() for r in C.rowsOf(rows, obj, K.DrawIndexed) if r.section == r.rootSection},
                                                            key = lambda v: (FRB.IniParseData.drawRangeOf(v) or (), v)) for obj in SOURCE_OBJS}, "draws"),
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
        FRB.GraphVarApply([ROWS, "drawing", LINKED, LINKED_THIS, "linkedStart", "sourceRegs"], lambda own, drawing, rows, this, start, regsOf: dict(reversed([*[((c, role), os.path.relpath(path, iniFile.folder))
            for c, regs in regsOf.items() for reg, role in regs.items() if (c, role) in ROLES
            for row in C.rowsOf(rows, ("", c), reg) if loaded(row.iniFile) for path in [usableFile(row.iniFile, row.value)]
            if path is not None and not (role in MASKS and FRB.TexThumbprint.channelIsConstant(path, 0))
            and C.anyUnder([row], start.get(row.iniFile.file), z3)], *[((c, role), os.path.relpath(path, iniFile.folder))
            for c, role in ROLES if ("", c) in drawing and checksTextures(own, c)
            for row in C.rowsOf(this, (TEXTURE, role), K.This) if loaded(row.iniFile) for path in [usableFile(row.iniFile, row.value)]
            if path is not None and not (role in MASKS and FRB.TexThumbprint.channelIsConstant(path, 0))
            and C.anyUnder([row], start.get(row.iniFile.file), z3)]])), "linkedFiles"),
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
                                 next((int(p.value) for p in C.rowsOf(this, (TEXTURE, role), K.MatchPriority) if p.section == r.section), 0), r.section)) if checksTextures(rows, c) else []) + [r for r in C.rowsOf(rows, ("", c), list(regsOf[c]))
                 if regsOf[c].get(r.key.strip().lower(), regsOf[c].get(r.key.strip())) == role]
            for resource in [iniFile.resourceNamed(r.value)] if usable(role, resource)]
            or [C.Row.conditioned(resource, condition) for idRole, resource, condition in identified if idRole == role and usable(role, resource)]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
        #   strayLines: per (component, register), the files its own lines bind there that the fix's list does not: a flat mask
        FRB.GraphVarApply([ROWS, "sourceRegs"], lambda rows, regsOf: {(c, reg): {r.value.strip() for r in C.rowsOf(rows, ("", c), reg)
            for resource in [iniFile.resourceNamed(r.value)] if usableFile(iniFile, resource) is not None
            and not usable(role, resource)}
            for c in SLOTS for reg, role in regsOf[c].items() if reg.lower().startswith(K.TexRegPrefix)}, "strayLines"),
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
    # her passes drawn with her own game shader (`<pass>.gameShader`); the names of the list each of such a component's draws
    # runs and of the CustomShader per pass
    gameShader = lambda c, p: S.getDrawPass(c, p + ".gameShader", FROM)
    OWN_PASSES = {c: passes for c in sorted(SLOTS) for passes in [[p for kind in ("main", "other") for p in S.getDrawPassNames(c, kind, FROM) if gameShader(c, p)]] if passes}
    drawId = lambda value: re.sub("[^A-Za-z0-9_]+", " ", value.replace("-", "m")).strip().replace(" ", "_")      # spelled as a section name can be
    ownList = lambda c, value: K.CommandList + N.getRemapFixName("OwnShader" + c[0].upper() + c[1:] + "_" + drawId(value), TARGET)
    ownShader = lambda c, p, value: K.CustomShader + N.getRemapFixName("OwnShader" + c[0].upper() + c[1:] + p[0].upper() + p[1:] + "_" + drawId(value), TARGET)
    # the tables at the run's versions: Mornye's slots; her vertex group row onto Mornye's at the mod's numbering (the
    # blend remap's) and at her newest (the blend's)
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    NUMBERINGS = S.getSkeletonNumberings(FROM)
    ROW = S.getVGRemap(TARGET, found["boneNumbering"], TO, required = True)
    NEWEST_ROW = S.getVGRemap(TARGET, FRB.Version.parse(NUMBERINGS[-1].version) if NUMBERINGS else FROM, TO, required = True)
    # her game textures: each role's hash at the run's version, fetched from its hash row's version folder
    HASH = {role: h for role in DOWNLOAD if role not in GAME_LEFT for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    FOLDER = {role: FRB.DownloadTools.versionFolder(S.hashes.versionOf(h, [SOURCE, role])) for role, h in HASH.items()}
    STAND_IN = {**{role: DOWNLOAD[role] for role in HASH}, **MADE}
    POSITION, VERTEX_VG = iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer")
    SKIPS = FRB.ResRegCollect.skipsKeywords()
    namesFile = lambda value: iniFile.resourcePath(iniFile.resourceNamed(value)) is not None
    BLEND_FILE = next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMIBlendBuffer, K.Filename)] if r), "")
    MESH_FOLDER = posixpath.dirname(BLEND_FILE.replace("\\", "/"))
    # the WWMI runtime's values: her merged skeleton, remapped into Mornye's numbering (once a frame on a latch where the mod
    # resets detection); the merge lists; the blend remap; the list after which a section's own lists run
    # the blend remap's tables: one byte of a vertex names a bone, so where her row reaches more than 256 of the target's, each
    # component's draws get a table (and a gathered skeleton) of their own; else one table serves the mesh
    INDEX, BLEND = iniFile.resourcePath(K.WWMIIndexBuffer), iniFile.resourcePath(K.WWMIBlendBuffer)
    DRAWS = {NUMBER[c]: [r for row in C.rowsOf(parser.parseData.collected(ROWS), ("", c), K.DrawIndexed) for r in [FRB.IniParseData.drawRangeOf(row.value.strip())
                         or ((2 ** 32 - 1, 0) if row.value.strip().lower() == "auto" else None)] if r is not None] for c in SLOTS}     # auto: the whole buffer
    LEGACY = None if found["merged"] or not (INDEX and BLEND and POSITION) else FRB.WWMIBlend.LegacyLift(INDEX, DRAWS,
        {NUMBER[c]: [to for _, to in sorted(S.getVGRemap(SOURCE, found["boneNumbering"], found["boneNumbering"], c, "", required = True).remap.items())] for c in SLOTS})
    TABLES = FRB.WWMIBlend.remapTables(BLEND, VERTEX_VG or "", POSITION, ROW, INDEX, {n: draws for n, draws in DRAWS.items() if draws},
                                       LEGACY) if BLEND and POSITION and INDEX else {}
    TABLE = {c: list(TABLES).index(NUMBER[c]) if NUMBER[c] in TABLES else 0 for c in SLOTS}
    # her see-through passes: the depth ones read the current pose from cb3 alone, the coloured ones their camera
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        currentPoseInCb3Only = True, extraPoseWhereMarked = True,
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = True,
        latched = found["resets"], blendRemapBones = len(set(ROW.remap.values())), blendRemapTables = [len(bones) for bones in TABLES.values()],
        blendRemapForward = N.getRemapFixName(K.WWMIBlendRemapForwardBuffer, TARGET),
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])
    MERGE_LISTS = {N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET)} | {WS.mergeListName(SKELETON, n) for n in range(len(TARGET_SLOTS))}
    BLEND_REMAP = WS.BlendRemap(name = lambda name: N.getRemapFixName(name, TARGET), blendFile = N.getFixedBlendFile(BLEND_FILE, TARGET),
        remapFile = lambda which: posixpath.join(MESH_FOLDER, N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"),
        blendStride = BLEND_STRIDE, influences = INFLUENCES, blendReg = K.WWMIBlendReg, tables = max(len(TABLES), 1))
    AFTER_SHARED = {c: WS.blendRemapInitList(BLEND_REMAP, TABLE[c]) for c in SLOTS}
    # where the shared list parks what the game bound: each buffer it rebinds, and the game's bone data
    BONE_DATA = [K.WWMIBoneDataCb, K.WWMIExtraBoneDataCb]
    PARKED = {reg: [(r, K.Resource + N.getRemapFixName("Bypass" + "".join(r.split("-")).capitalize(), TARGET)) for r in ([reg, *BONE_DATA] if reg == K.Ib else [reg])]
              for reg in found["bypassed"]}
    runIs = lambda name: {K.Run: lambda value: value.strip().lower() == name.lower()}
    # each register the mod's own lines bind, onto Mornye's register of its role on the slot's main pass (none: dropped)
    MOVE = {c: {reg: to for reg, role in found["sourceRegs"][c].items() if reg.lower().startswith(K.TexRegPrefix)
                for to in [next((r for c2, kind, r, ro in found["lines"] if (c2, kind, ro) == (c, "", role)), None)] if to is not None} for c in SLOTS}
    # her game shaders' code and constant buffers, files beside the mod's mesh; the registers a CustomShader assigns are saved
    # before it runs and put back after; the resource a cycle of register moves goes through
    OWN_BUFFERS = {game: S.getGameShaderBuffers(game, FROM) for game in sorted({gameShader(c, p) for c, passes in OWN_PASSES.items() for p in passes})}
    shaderFile = lambda game: posixpath.join(MESH_FOLDER, N.getRemapElementName("", game, TARGET) + ".hlsl")
    bufferName = lambda game, reg: K.Resource + N.getRemapFixName(game + N.getRegTag(reg), TARGET)
    backupName = lambda reg: K.Resource + N.getRemapFixName("Own" + FRB.WWMINames.ShaderBackup + N.getRegTag(reg), TARGET)
    OWN_MOVE = K.Resource + N.getRemapFixName("OwnShaderMove", TARGET)
    # the graphs the remap writes into every file, and those a game texture may be bound in
    FIX_GRAPHS = [(0, "", "fixSections"), (0, "", "skeleton"), (0, "", "blendRemap"), *FILE_GRAPHS, *[(0, "list" + kind, c) for c, kind in LISTS],
                  *[(0, "download", role) for role in HASH], *[(0, "created", role) for role in CREATED], *dict.fromkeys((0, "ref", role) for _, role in ROLES),
                  *([(0, "", "ownShader"), (0, "", "ownShaderBuffers")] if OWN_BUFFERS else []), *[(0, "", "texEdit" + role + component) for role, _, component in EDITS], (0, "", "shapeKeyFiles")]
    BOUND_GRAPHS = [*[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "", c) for c in SLOTS]]
    UNDO = W.removedLines()

    def ownGuard(slot, p):
        """the guard of a target slot's pass: its vertex shaders' tags, and its pixel shader's tag where it has one (a pass the
        slot does not have: all its main passes)"""
        if not any(p in T.getDrawPassNames(slot, kind, TO) for kind in ("main", "other")):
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

    OWN_DRAWN = {c: [] for c in OWN_PASSES}

    def replaceDraw(c, value):
        """the list a draw of hers becomes, noted for `ownSections` wherever the draw is written: a list the component's section
        calls has draws too"""
        if value.lower() == "auto":
            return None
        if ownList(c, value) not in [ownList(c, v) for v in OWN_DRAWN[c]]:
            OWN_DRAWN[c].append(value)
        return [(K.Run, ownList(c, value))]

    def ownSections():
        sections, moved = [], False
        backups = FRB.CustomShaderBackups(backupName)
        for c, passes in OWN_PASSES.items():
            slot = SLOTS[c]
            for value in OWN_DRAWN[c]:
                text, shaders = FRB.SectionText(z3, ownList(c, value)), []
                for i, p in enumerate(passes):
                    shader, game = ownShader(c, p, value), gameShader(c, p)
                    runs, lines, assigned = [(K.Run, shader)], [(K.Ps, shaderFile(game))], []
                    for reg in OWN_BUFFERS[game]:
                        lines.append((reg, bufferName(game, reg)))
                        assigned.append((reg, ""))
                    for move in ownMoves(c, slot, game) if p.startswith("main") else []:
                        lines.append(move)
                        if move[0] == OWN_MOVE:
                            moved = True
                        else:
                            assigned.append((move[0], ""))
                    if p.startswith("main") and c in OVERLAY:      # each bound at her register for the role
                        lines.append((K.Run, LIST_NAME[(c, "Overlay")]))
                        assigned += [(S.getTextureRegister(c, role, FROM, required = True), "") for role in OVERLAY[c]]
                    if assigned:
                        runs = backups.wrap(runs, assigned)
                    cull = S.getDrawPass(c, p + ".cull", FROM)      # the faces her pass culls, where the slot's differ
                    if cull is not None:
                        lines += [(K.RasterizerStateMerge, "true"), (K.Cull, cull)]
                    lines.append((K.DrawIndexed, value))
                    (text.open if i == 0 else text.orElseIf)(ownGuard(slot, p))
                    text.keys(runs)
                    shaders.append(FRB.SectionText(z3, shader).keys(lines).build())
                sections.append(text.orElse().key(K.DrawIndexed, value).close().build())
                sections += shaders
        if moved:
            sections.append(FRB.SectionText(z3, OWN_MOVE).build())
        return sections + [backups.section(reg) for reg in backups.registers()]

    # the format and stride the mod declares its texcoords with
    TEXCOORD_FORMAT, TEXCOORD_STRIDE = (next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, key)] if r), default)
                                        for key, default in ((K.Format, K.FormatR16G16Float), (K.Stride, "16")))
    texcoordFile = lambda data: {TEXCOORD: FRB.FileAddCreate.File(keys = [(K.Type, K.Buffer), (K.Format, TEXCOORD_FORMAT), (K.Stride, TEXCOORD_STRIDE)],
                                                                  file = posixpath.join(MESH_FOLDER, TARGET + K.Remap + "Texcoord.buf"), bytes = data)}

    def cleanedTexcoords():
        """the mod's texcoords cleaned for Mornye's passes, where that changes something"""
        path = iniFile.resourcePath(K.WWMITexcoordBuffer)
        cleaned = FRB.TexcoordFile.cleanedBytes(path, int(TEXCOORD_STRIDE), INDEX) if path is not None and INDEX is not None else None
        return texcoordFile(cleaned) if cleaned is not None else {}

    def withColourAlpha(files):
        """'files' (the cleaned texcoords, if the clean changed any) with, on the parts whose outline her own shader cuts, each
        vertex colour's alpha in the first value of the fourth UV set: Mornye's vertex shader passes no colour on, and nothing
        else that draws those parts reads that value. A mod without colours keeps every outline"""
        path, colours = usableFile(iniFile, K.WWMITexcoordBuffer), usableFile(iniFile, K.WWMIColorBuffer)
        if path is None or usableFile(iniFile, K.WWMIIndexBuffer) is None:
            return files
        texcoord = FRB.TexcoordFile(files[TEXCOORD].bytes if TEXCOORD in files else path, FRB.TexcoordFile.halfElements(int(TEXCOORD_STRIDE)))
        indices = FRB.IbFile(INDEX).getIndices()
        columns = texcoord.decodeAll()
        alphas = columns.get((FRB.TexcoordFile.UVKey, 6))
        cards = {v for c, passes in OWN_PASSES.items() if "other" in passes 
                 for row in C.rowsOf(parser.parseData.collected(ROWS), ("", c), K.DrawIndexed) for draw in [FRB.IniParseData.drawRangeOf(row.value.strip())] if draw is not None
                 for v in indices[draw[1] : draw[1] + draw[0]]}
        if alphas is None or not cards:
            return files
        colour = FRB.CppBufFile(colours, [FRB.BufElementType("COLOR", "R8G8B8A8_UNORM", [FRB.BufUnorm("UNorm8", 1)] * 4)]).column("COLOR", 3) if colours else []
        for v in cards:
            if v < len(alphas):
                alphas[v] = colour[v] if v < len(colour) else 1
        texcoord.encodeAll(columns)
        return texcoordFile(bytes(texcoord.data))

    # Mornye's face shader reads which texels are skin off the mask's red, hers off its alpha: her mask repacked into Mornye's
    SKIN, OTHER_SKIN = (T.getMaterialColour("component2", "faceMask." + part, TO, required = True) for part in ("skin", "cloth"))
    #   the channel her mask tells skin from cloth in: from nothing to full
    OWN_SKIN, OWN_OTHER = (S.getMaterialColour("component2", "faceMask." + part, FROM, required = True).getTuple() for part in ("skin", "cloth"))
    MARKS = next(channel for channel in range(4) if abs(OWN_SKIN[channel] - OWN_OTHER[channel]) == 255)
    FACE_MASK = FRB.ChannelMapFilter(data = True)
    for channel, (skin, other) in enumerate(zip(SKIN.getTuple(), OTHER_SKIN.getTuple())):
        FACE_MASK.setChannel(channel, MARKS, [round(other + (skin - other) * alpha / 255) for alpha in range(256)])
    FILTER = {"FaceMaskRepack": FACE_MASK}
    # the code map of her coat: a cloth texel is Mornye's plain cloth; the rest keep their number
    COAT_CLOTH = S.getMaterialCode("component5", "coatDetail.material.cloth", FROM, required = True)
    PLAIN = T.getMaterialCode("component5", "lowerDetail.material.cloth", TO, required = True)
    COAT_MATERIALS = [PLAIN if material == COAT_CLOTH else material for material in range(16)]
    FILTER["CoatCodes"] = FRB.ChannelMapFilter.codeMap(COAT_MATERIALS)

    def besides(component, role, other):
        """what gives, for a file of 'role', the file of role 'other' drawn beside it: the mod's (its own or a linked .ini's) under
        the same condition, else her game texture the fix fetches; empty where neither is there"""
        fileKey = lambda path: os.path.normcase(os.path.abspath(path))
        inFolder = lambda rel: os.path.join(iniFile.folder, rel)
        pathOf = lambda ro, value: inFolder(found["linkedFiles"][(component, ro)]) if value == REF_NAME[ro] and (component, ro) in found["linkedFiles"] else iniFile.resourcePath(value)
        gameFile = lambda ro: inFolder(FRB.DownloadTools.fixedFileName(SOURCE, ro[:1].upper() + ro[1:], FRB.FileExt.DDS)) if ro in HASH else ""

        def beside(condition):
            held = [row for row in found["bindings"].get((component, other), []) if C.anyUnder([row], condition, z3)]
            return (pathOf(other, C.valueUnder(held, "", condition, z3)) or "") if held else gameFile(other)
        files = {}
        for row in found["bindings"].get((component, role), []):
            file = pathOf(role, row.value)
            if file is not None:
                files.setdefault(fileKey(file), beside(row.condition))
        if gameFile(role):
            files.setdefault(fileKey(gameFile(role)), beside(None))
        return lambda file: files.get(fileKey(file), "")

    def carried(component, role, codes, renumber, what, channel, mask = ""):
        """an amount a body shader adds to a texture's channel by the material the code map drawn beside it names (metalness: a mask's
        green, roughness: a normal map's alpha): each texel gets what her shader adds for its material, less what the target's adds
        for the material's new number. 'mask': whose alpha says which of the code map's two materials a texel is, where not its own"""
        slot, onTarget = next(onDraw for c, kind, onDraw, role in LINES if (c, kind, role) == (component, "", codes))
        amounts = [(S.getMaterialCode(component, f"{codes}.{what}.{material}", FROM) or 0) - (T.getMaterialCode(slot, f"{onTarget}.{what}.{renumber[material]}", TO) or 0)
                   for material in range(16)]
        filter = FRB.GuidedScaleFilter.byMaterial([[amount if k == channel else 0 for k in range(4)] for amount in amounts])
        codesOf, maskOf = besides(component, role, codes), besides(component, role, mask) if mask else lambda file: ""

        def edit(tex):
            filter.guide, filter.opacity = codesOf(tex.src), maskOf(tex.src)
            filter.transform(tex)
        return edit
    # (Mornye's coat shader adds a metalness and a roughness of its own by material; the skin's adds none)
    FILTER["CoatMetalness"] = carried("component5", "coatMask", "coatDetail", COAT_MATERIALS, "metalness", 1)
    FILTER["CoatRoughness"] = carried("component5", "coatNormal", "coatDetail", COAT_MATERIALS, "roughness", 3, "coatMask")
    # her coat's shader warms its leather by a colour overlaid on the diffuse, stronger to its edges, which Mornye's does not: the
    # overlay's average goes into the colour. Every channel of it is over a half, where an overlay is a screen
    LEATHER = S.getMaterialCode("component5", "coatDetail.material.leather", FROM, required = True)
    SCREENED = [2 * v / 255 - 1 for v in S.getMaterialColour("component5", "coatDiffuse.leather", FROM, required = True).getTuple()[:3]]
    COAT_WARMTH = FRB.GuidedScaleFilter()
    COAT_WARMTH.read, COAT_WARMTH.linear = FRB.ChannelMapFilter.Read.ShaderCode, True
    COAT_WARMTH.factors = [[1 - v for v in SCREENED] if code & 15 == LEATHER else [1, 1, 1] for code in range(256)]
    COAT_WARMTH.offsets = [[255 * v for v in SCREENED] + [0] if code & 15 == LEATHER else [0, 0, 0, 0] for code in range(256)]
    coatCodesOf = besides("component5", "coatDiffuse", "coatDetail")

    def coatWarmth(tex):
        COAT_WARMTH.guide = coatCodesOf(tex.src)
        COAT_WARMTH.transform(tex)
    FILTER["CoatWarmth"] = coatWarmth

    def shade(component, codes, material, number):
        """the shade ramp drawn beside a code map: a body shader shades cloth by a colour of its own mixed with one of the ramp's five
        rows, and the row the skin's reads for 'number' becomes the one that mixes to the shade her own shader gives 'material'"""
        slot, onTarget = next(onDraw for c, kind, onDraw, role in LINES if (c, kind, role) == (component, "", codes))

        def ofShader(mod, component, codes, number, version):
            row, percent = (mod.getMaterialCode(component, f"{codes}.ramp.{number}{part}", version, required = True) for part in ("", ".percent"))
            return [v / 255 for v in mod.getMaterialColour(component, codes + ".shade", version, required = True).getTuple()[:3]], row, percent / 100
        (tint, row, share), (onTint, onRow, onShare) = ofShader(S, component, codes, material, FROM), ofShader(T, slot, onTarget, number, TO)

        def edit(tex):
            w, h, px, power = tex.width, tex.height, bytearray(tex.getPixels()), 2.2 if tex.gamma is not None else 1
            middle = (2 * row + 1) * h // 10
            line = bytearray(px[middle * w * 4:(middle + 1) * w * 4])
            for i, v in enumerate(line):
                if i % 4 != 3:
                    mixed = (1 - share) * tint[i % 4] + share * (v / 255) ** power
                    needed = min(1, max(0, (mixed - (1 - onShare) * onTint[i % 4]) / onShare))
                    line[i] = int(needed ** (1 / power) * 255 + 0.5)
            for y in range(onRow * h // 5, (onRow + 1) * h // 5):
                colours = bytearray(line)
                colours[3::4] = px[y * w * 4 + 3:(y + 1) * w * 4:4]
                px[y * w * 4:(y + 1) * w * 4] = colours
            tex.setPixels(bytes(px), w, h)
        return edit
    # Mornye's coat shader shades cloth mid grey where hers shades it dark brown: the row of her ramp it reads darkens it
    FILTER["CoatRamp"] = shade("component5", "coatDetail", LEATHER, COAT_MATERIALS[LEATHER])
    # where each edited role is bound: the lists' lines, and the mod's own that bind a file there
    EDIT_REGS = {edit: {**{(0, "list" + kind, c): regs for c, kind in LISTS if c == (edit[2] or c)
                           for regs in [[reg for c2, kind2, reg, role in found["lines"] if (c2, kind2, role) == (c, kind, edit[0])]] if regs},
                        **{(0, "", c): regs for c in SLOTS if c == (edit[2] or c)
                           for regs in [[reg for reg in MOVE[c] if found["sourceRegs"][c][reg] == edit[0]]] if regs}} for edit in EDITS}
    EDITED = {role for role, *_ in EDITS}
    OWN_EDITED = {(0, "", c): regs for c in SLOTS for regs in [[reg for reg in MOVE[c] if found["sourceRegs"][c][reg] in EDITED]] if regs}
    # her shape keys are reordered where the mod's buffers are ones the order applies to; else its own stay
    KEY_ORDER = S.getShapeKeyRemap(TARGET, FROM, TO, required = True)
    KEY_FILES = FRB.WWMIShapeKeys.Files(*[iniFile.resourcePath(K.Resource + n + "Buffer") or "" for n in ("ShapeKeyOffset", "ShapeKeyVertexId", "ShapeKeyVertexOffset")])
    HAS_KEYS = (all(parser.parseData.firstCollected(DECLARED, K.Resource + n + "Buffer", K.Filename) for n, *_ in SHAPE_KEYS)
                and not FRB.WWMIShapeKeys.checkReorder(KEY_FILES, KEY_ORDER))

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- a file that declares no mesh has no fix of its own: its graphs go first
        named("giveUp", FRB.GraphGroupRemove(onlyWhen = "noMesh")),
        # ---- the fix's files, each beside the mod's mesh: the texcoords for Mornye's passes, only where they change; what the
        #      blend remap reads besides the blend
        FRB.GraphVarApply([], cleanedTexcoords, "texcoordFile"),
        named("outlineAlpha", FRB.GraphVarApply(["texcoordFile"], withColourAlpha, "texcoordFile")),
        FRB.GraphVarApply(["texcoordFile"], bool, "texcoordCleaned"),
        #   her shape keys in Mornye's order: the game drives them by slot
        FRB.GraphVarApply([], lambda: {K.Resource + N.getRemapFixName(name + "Buffer", TARGET): FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, N.getRemapElementName("", name, TARGET) + ".buf"),
            makeBytes = lambda field = field: getattr(FRB.WWMIShapeKeys.reordered(KEY_FILES, KEY_ORDER), field))
            for name, fmt, stride, field, _ in SHAPE_KEYS} if HAS_KEYS else {}, "shapeKeyFiles"),
        FRB.GraphVarApply(["shapeKeyFiles"], bool, "shapeKeysReordered"),
        FRB.GraphVarApply([], lambda: FRB.WWMIBlend.RemapInputs(
            POSITION, VERTEX_VG or "", ROW, FRB.WWMIBlend.RemapFiles(*[BLEND_REMAP.remapFile(which) for which in ("VertexVG", "Forward", "Reverse")]),
            LEGACY, TABLES, INDEX or "", DRAWS)
            if BLEND and POSITION else None, "blendInputs"),

        # ---- per source component, after the shared list: the skeleton of its table, its slot's merge and the blend remap
        named("textureListCalls", FRB.GraphGroupEdit([{obj: [
            FRB.RegSurroundedAdd([*WS.skeletonTable(SKELETON, TABLE[obj[1]]), (K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[obj[1]]])), (K.Run, AFTER_SHARED[obj[1]])],
                                 runIs(FRB.WWMINames.OverrideSharedResourcesList), {}, False)]
            for obj in SOURCE_OBJS}])),

        # ---- the shared list parks each buffer it rebinds before rebinding it, and the cleanup list puts them back -- the game's
        #      bone data too: her boots and gloves are a second section on her body's slot, and merging that slot's bones from the
        #      merged skeleton the first section left bound would copy the wrong bones over them
        FRB.GraphVarApply(["bypassed"], bool, "bypassing"),
        named("bypass", FRB.GraphGroupEdit([{obj: [*[FRB.RegPartEdit(FRB.RegAnchorAdd([reg], lambda key, value, reg = reg:
                                                       [(resource, K.Ref + " " + r) for r, resource in PARKED[reg]],
                                                       FRB.RegAnchorAdd.Placement.Before, None, True, True),
                                                       lambda section: section.lower() == FRB.WWMINames.OverrideSharedResourcesList.lower())
                                                     for reg in found["bypassed"]],
                                                   FRB.RegPartEdit(FRB.RegAdd([(K.Run, WS.restoreListName(TARGET))], True, True),
                                                                   lambda section: section.lower() == FRB.WWMINames.CleanupSharedResourcesList.lower())]
                                             for obj in SOURCE_OBJS}], onlyWhen = "bypassing")),

        # ---- the fix's own sections, when the mod draws any of her components: the pass shaders' tags, the parked buffers'
        #      resources and their restore list; her merged skeleton and the blend remap
        named("fixSections", FRB.GraphCreate((0, "", "fixSections"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePass" + str(i), TARGET)).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(W.passOverrides(T, TO))],
            # a pass's pixel shader's tag (`<pass>.psTag`), where two passes of one vertex shader need telling apart
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePassPs" + str(i), TARGET)).keys([(K.Hash, ps), (K.FilterIndex, tag)]).build()
              for i, (ps, tag) in enumerate(psTags().items())],
            *WS.bypassSections(z3, [park for parks in PARKED.values() for park in parks],
                               WS.restoreListName(TARGET))])),
        named("skeleton", FRB.GraphCreate((0, "", "skeleton"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group:
              WS.skeletonSections(z3, SKELETON, not found["merged"]))),
        named("blendRemap", FRB.GraphCreate((0, "", "blendRemap"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group:
              WS.blendRemapSections(z3, BLEND_REMAP))),

        # ---- each component's texture lists: its lines, in the table's order, each the mod's binding of the role with the last
        #      word where the component draws -- the role's stand-in first (her game texture) where those do not cover every state
        #      (and in the game list, the stand-in alone) -- and a list running them on the passes of the slot it goes to; a list
        #      with no line is none. A pass Mornye's table says a remap does not draw on (`<pass>.draw = none`), or the source's
        #      table says the component is not drawn on (`<pass>.remapDraw = none`), is told so
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere", "flatLeft", "late"], lambda lines, bindings, drawnWhere, flatLeft, late: {(c, kind): [] if kind == "game" and not late.get(c) else [line
            for where in [drawnWhere.get(("", c))] if where is not None
            for c2, kind2, reg, role in lines if (c2, kind2) == (c, kind)
            for mod in [bindings.get((c, role), [])]
            for line in ([C.Row.conditioned(STAND_IN[role], None, reg)] if role in STAND_IN and (c, role) not in flatLeft and (kind == "game" or not C.covers(mod, where)) else [])
                        + (C.lastWord(mod, where, reg) if kind != "game" else [])]
            + ([C.Row.conditioned("null", None, K.Ib)] if kind not in ("", "game") and (T.getDrawPass(SLOTS[c], kind + ".draw", TO) == "none"
                    or S.getDrawPass(c, kind + ".remapDraw", FROM) == "none")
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
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, kind)])], runIs(AFTER_SHARED[c]), {}, False)]}],
              onlyWith = ("list" + kind, c))) for c, kind in LISTS if kind not in ("", "Overlay")],

        # ---- the remapped texcoords, where anything changed: bound after the section's own lists, in every remapped section
        named("cleanTexcoords", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)], runIs(AFTER_SHARED[obj[1]]), {}, False)]
                                                     for obj in SOURCE_OBJS}], onlyWhen = "texcoordCleaned")),
        # ---- a pass of hers drawn with her own game shader on the target (`<pass>.gameShader`). Each draw of such a component
        #      runs a list that, on the target slot's pass of the same name (its vertex shaders' tags, and its pixel shader's
        #      `<pass>.psTag` where it has one), draws it through a CustomShader with her shader (culling the target slot's faces, or
        #      hers where the two differ: `<pass>.cull`) -- its code and constant buffers files beside the mod's mesh, the textures the lists bound at the
        #      target's registers moved to hers (`ref`), a role of hers the target has no register for bound by her overlay list
        #      -- and as it was on the slot's other passes. Every register a CustomShader assigns is saved before it runs and put
        #      back after (a later draw reads it)
        named("ownShader", FRB.GraphGroupEdit([{("", c): [FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value, c = c: replaceDraw(c, value.strip()), FRB.RegAnchorAdd.Placement.Replace)]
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

        # ---- the files: the remapped texcoords; her game textures, wherever a list or a mod's own line binds one
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMITexcoordReg for obj in SOURCE_OBJS}, {"texcoord": FRB.FileAddCreate(FILE_GRAPHS[0], files = "texcoordFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == TEXCOORD for obj in SOURCE_OBJS})),
        *[named("declareDownloads", FRB.ResRegCollect({graph: lambda key: True for graph in BOUND_GRAPHS},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FOLDER[role], SOURCE, "Texture" + h, FRB.FileExt.DDS))})},
              resPredicates = {graph: lambda key, value, d, role = role: value.strip() == DOWNLOAD[role] for graph in BOUND_GRAPHS}))
          for role, h in HASH.items()],
        *[named("createdTextures", FRB.ResRegCollect({(0, "list" + kind, c): lambda key: True for c, kind in LISTS},
              {"created": FRB.TexCreate((0, "created", role), "", FRB.CppTexCreator(width, height, T.getMaterialColour(slot, colour, TO, required = True)),
                                        files = {MADE[role]: N.getModSuffixedName(role, K.RemapTex, TARGET) + FRB.FileExt.DDS})},
              resPredicates = {(0, "list" + kind, c): lambda key, value, d, role = role: value.strip() == MADE[role] for c, kind in LISTS}))
          for role, (width, height, slot, colour) in CREATED.items()],
        # ---- a file the fix's list does not take is dropped from the mod's own lines, before an edit renames it
        named("strayLines", FRB.GraphGroupEdit([{("", c): [FRB.RegRemove([(reg, lambda ind, value, stray = stray: value.strip() in stray)
            for (c2, reg), stray in found["strayLines"].items() if c2 == c and stray])] for c in SLOTS}])),
        named("ownEditedLines", FRB.GraphGroupEdit([{graph[1:]: [FRB.RegNewVals({reg: FRB.FromOldVal(lambda old, modType: iniFile.resourceNamed(old) if namesFile(old) else old)
                                                                               for reg in regs})]
                                                   for graph, regs in OWN_EDITED.items()}])),
        *[named("texEdits", FRB.ResRegCollect(regs,
            {"texEdit": FRB.TexReplace((0, "", "texEdit" + role + component), FRB.TexEditor(filters = [FILTER[name]]), resSubType = name, modObj = name)},
            resPredicates = {graph: SKIPS if graph[1] else lambda reg, value, d: namesFile(value) for graph in regs}))
          for (role, name, component), regs in EDIT_REGS.items() if regs],
        named("shapeKeys", FRB.GraphGroupEdit([{("", "shapekeyOffsets"): [FRB.RegNewVals({reg: K.Resource + N.getRemapFixName(name + "Buffer", TARGET)
                                                                                         for name, *_, reg in SHAPE_KEYS})]}], onlyWhen = "shapeKeysReordered")),
        named("shapeKeys", FRB.ResRegCollect({(0, "", "shapekeyOffsets"): [reg for *_, reg in SHAPE_KEYS]},
                                             {"shapeKeys": FRB.FileAddCreate((0, "", "shapeKeyFiles"), files = "shapeKeyFiles")})),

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
        #      onto Mornye's registers of their roles, and a line the fix's would collide with -- a source role with no place on
        #      Mornye, or a register the fix binds there -- is dropped; its numbers are its slot's
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [
            FRB.RegRemove(UNDO),
            FRB.RegPartEdit(FRB.RegRemove([*[(reg, None) for reg in FRB.RabbitFX.TextureKeys], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower()))]),
                            lambda section: True),
            FRB.RegRemove([(reg, None) for reg in found["texKeys"][c] if reg not in MOVE[c]
                           and (reg in found["sourceRegs"][c] or S.getTextureRole(c, reg.lower(), found["modVersion"]) is not None or any(c2 == c and r == reg for c2, _, r, _ in found["lines"]))]),
            FRB.RegRemap({reg: [to] for reg, to in MOVE[c].items()})] for c in SLOTS}], everyGroup = True)),
        named("slotValues", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegNewVals({key: str(table.get([TARGET, "", SLOTS[c]], TO)) for key, table in
            [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts), (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
            for c in SLOTS}], everyGroup = True)),

        # ---- the hashes onto Mornye's, and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)] for obj in TARGET_OBJS + [(TARGET, "watch")]},
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound), **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound)
                                                                             for s in ("", "_batch0", "_batch1")}}, TARGET, SOURCE, FROM, TO),
                     FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: T.getShapeKeyDispatchSize(TO, required = True) for n in "01"})]
               for obj in HASH_ONLY}}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: Mornye's own geometry skipped and its bones merged
        *[named("hideSections", FRB.GraphCreate((0, TARGET, "hide" + slot), z3 = z3, onlyWith = TARGET_OBJS,
              onlyWithout = [TARGET_OBJ[c] for c in SLOTS if SLOTS[c] == slot], sectionsOf = lambda group, n = n, slot = slot: [WS.hideSection(z3, WS.Hide(
                  name = K.TextureOverride + TARGET + slot[:1].upper() + slot[1:] + K.Remap + "Hide",
                  comment = "; nothing of the mod is drawn through " + TARGET + "'s " + TARGET_LABELS[slot] + " slot: the skin's own geometry is skipped and its bones still merged",
                  vb0Hash = T.hashes.get([TARGET, K.Vb0], TO), indexOffset = str(T.indices.get([TARGET, "", slot], TO)), indexCount = str(T.indexCounts.get([TARGET, "", slot], TO)),
                  vgOffset = str(T.vgOffsets.get([TARGET, "", slot], TO)), vgCount = str(T.vgCounts.get([TARGET, "", slot], TO)), slot = str(n),
                  legacyMergeList = "" if found["merged"] else WS.mergeListName(SKELETON, n), gameBones = WS.gameBones(SKELETON),
                  mergeWindowList = N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET),
                  mergeSkeletonList = N.getRemapFixName(FRB.WWMINames.MergeSkeletonList, TARGET), stashed = []))]))
          for n, slot in enumerate(TARGET_SLOTS)],

        # ---- the frame's skeleton remap, latched on $object_detected where the mod's [Present] resets it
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

        # ---- the blend, through her vertex group row onto Mornye's (her newest numbering, the mod's own
        #      being the blend remap's), at Mornye's width, in every file, in the remap's local ids
        # a line of the mod's that names a file is first written with the resource as it is declared: no `ref`, and in its own letter case;
        # a line that names none is left as it is
        named("blend", FRB.GraphGroupEdit([{obj: [FRB.RegNewVals({K.WWMIBlendReg: FRB.FromOldVal(lambda old, modType:
            iniFile.resourceNamed(old) if namesFile(old) else old)})] for obj in TARGET_OBJS}], everyGroup = True)),
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = NEWEST_ROW, influences = INFLUENCES, remapInputs = "blendInputs",
                                              elements = lambda srcPath: FRB.WWMIBlend.blendElements(FRB.WWMIBlend.influencesOf(os.path.join(iniFile.folder, srcPath), 0, POSITION or "")),
                                              pairedIds = lambda srcPath: [FRB.VGRemapBlendReplace.PairedIds(os.path.normpath(os.path.join(iniFile.folder, BLEND_REMAP.remapFile("VertexVG"))), 2)])},
            resPredicates = {(0, *obj): lambda reg, value, d: SKIPS(reg, value, d) and namesFile(value) for obj in TARGET_OBJS}, everyGroup = True)),
        named("blend", FRB.GraphGroupRemap({(0, "", "blend"): [(0, "", "blend", lambda name: name, True)]})),
        # WWMI's own line of the shared list that takes the source's blend remap binds the remapped blend; every other line keeps its own
        named("rebind", FRB.GraphGroupEdit([{obj: [FRB.RegPartEdit(FRB.RegNewVals({K.WWMIBlendReg: FRB.FromOldVal(lambda old, modType:
            N.getRemapBlendResourceName("", TARGET) + "Buffer" if iniFile.resourceNamed(old).lower() == K.WWMIBlendBufferOverride.lower() else old)}),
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
