#
# ===== changliList (target shape) =====
#
# Changli -> ChangliNymph (WuWa) in lynaeListTarget.py's shape: a WWMIParser with a classifier and ONE list of edits, a
# WWMIFixer with ONE list of edits around ONE GraphGroupRemap. Every rule is a named step over what the mod writes
# (GraphCollect rows); WWMIParser / WWMIFixer / WWMISections hold only WWMI's FACTS. Every hash, register, pass, shader and
# vertex group is read from the versioned asset tables at the run's versions.
#
# What this pair has that Lynae's does not: her upper body's glow drawn OVER the skin's draw by her own shader (an overlay,
# which gives way to a mod's RabbitFX), her hair kept off the skin's outline pass, the skin's blindfold given her texture and
# the mod's own sections on her blindfold carried onto it, a cloth mask the fix makes, and her 4-wide blend widened to the
# skin's 8.
#
#   py -3 changliListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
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
ROWS, DECLARED, THIS, LINKED, OVERRIDES, LINKED_SECTIONS = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked", "overrides", "linkedSections"
TEXTURE = FRB.IniGraphModObjKeywords.Texture

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Changli", "ChangliNymph"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot; SAME_FILE: a further section on its slot, in the mod's own file. Her upper body,
# legs, coat and tattoo all go through the skin's BODY slot: its skirt slot draws with a G-buffer shader in the overworld
# that cut her parts away
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component4",
         "component4": "component4", "component5": "component4", "component6": "component6", "component7": "component4"}
SAME_FILE = ["component4", "component5", "component7"]

# each section's texture list: the draw whose registers it binds (the skin's slot, or her own component's where her own
# shader draws it) and the mod's roles on it, under that draw's name for each. Her coat has no mask the body shader can
# read: the fix MAKES one (CREATED); the body's glow map is left to the game
MAIN = {"component0": (TARGET, "component0", ["bangsMap", "bangsDiffuse", "bangsStrand"]),
        "component1": (TARGET, "component1", ["hairMap", "hairDiffuse", "hairStrand"]),
        "component2": (TARGET, "component2", ["faceMask", "faceDiffuse"]),
        "component3": (TARGET, "component4", {"upperNormal": "bodyNormal", "upperMask": "bodyMask", "upperDiffuse": "bodyDiffuse"}),
        "component4": (TARGET, "component4", {"lowerNormal": "bodyNormal", "lowerMask": "bodyMask", "lowerDiffuse": "bodyDiffuse"}),
        "component5": (TARGET, "component4", {"coatNormal": "bodyNormal", "flatClothMask": "bodyMask", "coatDiffuse": "bodyDiffuse"}),
        "component6": (TARGET, "component6", ["eyeIris", "eyeMask", "eyeDiffuse"]),
        "component7": (SOURCE, "component7", ["glow", "tattooNoise", "tattooFlow"])}

# ...and its list for the skin's OTHER pass of the slot (an outline, the eye's highlight), each role under the skin's name for it
OTHER = {"component0": {"bangsOutline": "bangsOutline"}, "component3": {"upperDiffuse": "bodyDiffuse"},
         "component4": {"lowerDiffuse": "bodyDiffuse"}, "component5": {"coatOutline": "bodyDiffuse"}, "component6": {"eyeHighlight": "eyeHighlight"}}

# ...and the list her overlay's shader reads, at the registers her own draw of the part binds them
OVERLAY_ROLES = {"component3": ["upperNormal", "upperMask", "upperDiffuse", "upperDetail", "upperRamp", "upperShared", "upperSubsurface"]}

# the textures the fix makes: role -> (width, height, the skin's slot, its MaterialColours type)
CREATED = {"flatClothMask": (16, 16, "component4", "bodyMask.cloth")}

# textures only her own shaders read beside the mod's art: always her game's, never a file of the mod's
GAME_ONLY = ["upperShared", "upperSubsurface", "tattooNoise", "tattooFlow"]
# a role the mod has no texture for is her game texture, downloaded -- but these, the same textures on both skins
GAME_LEFT = ["hairMap", "eyeIris", "eyeMask", "eyeDiffuse"]

# her parts drawn with her OWN game shaders in place of the skin's draw (her tattoo, by its cut-out pass), and OVER the
# skin's draw (her upper body's glow: written only to the emissive target, at the same depth, where its diffuse's alpha
# lights it): the draw's name, her game shader, its state
OWN_SHADERS = {"component7": ("ChangliTattoo", "ChangliTattoo", [])}
OVERLAYS = {"component3": ("Overlay", "ChangliUpper", [(K.DepthStencilStateMerge, "true"), (K.DepthFunc, "equal"), (K.DepthWriteMask, "zero"),
                                                       *[(K.Mask + "[%d]" % n, "0") for n in range(1, 7)]])}

# her hair kept off the skin's outline pass: its layered strands' outline shells showed through as a second, darker hair
OFF_OTHER = ["component1"]

# the skin's own meshes beside its slots, each given a texture of hers on its pass (her black blindfold for the skin's white
# lace: a download made for the skin, no game texture); and the meshes of hers whose sections the mod writes are carried onto
# the skin's counterpart (several mods hide her blindfold)
SHARED_MESHES = {"blindfoldMesh": ["blindfold"]}
COUNTERPARTS = ["blindfoldMesh"]

TARGET_LABELS = {"component0": "bangs", "component1": "hair", "component2": "face", "component3": "sheer dress", "component4": "body",
                 "component5": "skirt and veils", "component6": "eyes", "component7": "shawl"}

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
NUMBER = {c: FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix) for c in SLOTS}
TARGET_OBJ = {c: (TARGET, SLOTS[c] + "_" + str(NUMBER[c])) if c in SAME_FILE else (TARGET, SLOTS[c]) for c in SLOTS}
TARGET_OBJS = list(TARGET_OBJ.values())

# each list line: (section, list kind, whose draw's registers, that draw's component, its name for the role, the mod's role)
LINES = ([(c, "", who, comp, layoutRole, role) for c, (who, comp, roles) in MAIN.items()
          for role, layoutRole in (roles.items() if isinstance(roles, dict) else zip(roles, roles))]
         + [(c, "Pass0", TARGET, SLOTS[c], layoutRole + "@other", role) for c, roles in OTHER.items() for role, layoutRole in roles.items()]
         + [(c, "Overlay", SOURCE, c, role, role) for c, roles in OVERLAY_ROLES.items() for role in roles])
ROLES = list(dict.fromkeys((c, role) for c, _, _, _, _, role in LINES if role not in CREATED))
LISTS = list(dict.fromkeys((c, kind) for c, kind, *_ in LINES))
LIST_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "Textures" + kind, TARGET) for c, kind in LISTS}
LINES_NAME = {(c, kind): N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + "TextureLines" + kind, TARGET) for c, kind in LISTS}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in dict.fromkeys(role for _, role in ROLES)}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:])
            for role in dict.fromkeys([line[-1] for line in LINES] + [role for roles in SHARED_MESHES.values() for role in roles]) if role not in CREATED}
MADE = {role: K.Resource + N.getRemapFixName(role, TARGET) for role in CREATED}
TEXCOORD = K.Resource + N.getRemapFixName("TexcoordNoNaN", TARGET)
FILE_GRAPHS = [(0, "", "shaderBuffers"), (0, "", "shapeKeyFiles"), (0, "", "texcoordFile"), (0, "", "ownMeshFiles")]
DRAWN_BY = {**{c: v for c, v in OWN_SHADERS.items()}, **{c: v for c, v in OVERLAYS.items()}}     # every draw of a shader of hers


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    # the tables at the run's versions: each list line's register, where her own draws bind each role, which roles are masks,
    # her skeleton's numberings
    #   (a part her own shader draws at the registers of that shader's version: her copied game shaders are older than the game)
    SHADER_AT = {c: S.gameShaders.versionOf(S.getGameShader(game, FROM, required = True), [SOURCE, "", game]) for c, (_, game, _) in DRAWN_BY.items()}
    AT = [(c, kind, S.getTextureRegister(comp, layoutRole, SHADER_AT.get(c, FROM), required = True) if who == SOURCE else T.getTextureRegister(comp, layoutRole, TO, required = True), role)
          for c, kind, who, comp, layoutRole, role in LINES]
    SOURCE_REGS = {c: {reg: role for role in dict.fromkeys(role for d, kind, *_, role in LINES if kind != "Pass0" and d == c and role not in CREATED)
                       for reg in (S.getTextureRegister(c, role + "@rabbitfx", FROM), S.getTextureRegister(c, role, FROM))
                       if reg is not None} for c in SLOTS}
    MASKS = {role for c, role in ROLES if S.getTextureKind(c, role, FROM) == "Mask"}
    THUMBS = S.getTextureThumbprints(FROM)      # her game textures' thumbprints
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
    classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(S, FROM, roles = list(dict.fromkeys(role for _, role in ROLES)))

    parser = R(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
               keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount}, commandEdits = [
        # ---- what the mod writes: each resource's declaration (and [Present]'s reset); each component's keys with their
        #      `if`, here and in each linked .ini; the mod's overrides of her textures' hashes
        named("global", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({(0, "global", ""): [K.Filename, K.Type, K.Format, K.Stride, "post " + K.WWMIObjectDetected]}, into = DECLARED)),
        named("collect", C({(0, "global", ""): [K.Hash, K.This, K.FilterIndex]}, into = OVERRIDES, withConditions = True)),
        named("global", FRB.GraphRemove([(0, "global", "")])),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = ROWS, withConditions = True)),
        named("collect", C({(0, *obj): lambda key: True for obj in SOURCE_OBJS}, into = LINKED, linked = True, withConditions = True)),
        *[step for n, linkedIni in enumerate(iniFile.linkedInis()) for step in [
            named("linkedSections", FRB.GraphCreate((0, "linkedGlobal", str(n)), z3 = z3, sectionsOf = lambda group, linkedIni = linkedIni:
                  list(linkedIni.getIfTemplates().values()) if group == 0 else [])),
            named("linkedSections", C({(0, "linkedGlobal", str(n)): lambda key: True}, into = LINKED_SECTIONS + str(n))),
            named("linkedSections", FRB.GraphRemove([(0, "linkedGlobal", str(n))]))]],
        named("collect", C({(0, TEXTURE, role): [K.Hash, K.This] for _, role in ROLES}, into = THIS, withConditions = True)),

        # ---- the mod's own tags on her passes: a `filter_index` the mod gives one of her pass shaders (any version's
        #      DrawPasses row), per component: (the stage it tests, `vs` or `ps`; the tag). A binding the mod writes under
        #      `if vs == <tag>` means that pass of hers, which the fix draws as the target's: its condition is read with the
        #      stage set to the tag
        FRB.GraphVarApply([OVERRIDES], lambda rows: {c: [("ps" if key[2].endswith(".ps") else "vs", r.value.strip())
            for r in C.rowsOf(rows, ("global", ""), K.FilterIndex)
            for h in C.rowsOf(rows, ("global", ""), K.Hash) if h.section == r.section
            for key in S.drawPasses.getKeys(h.value.strip().lower()) if key[0] == SOURCE and key[1] == c] for c in SLOTS}, "passTags"),

        # ---- facts off the .ini
        #   merged: written for WWMI's merged skeleton (a vg_offset), so its bone ids are her merged skeleton's
        #   drawing: a component draws when a line of it draws, or runs a list this file does not hold (a library's)
        #   undrawn: one that draws nothing and skips the game's draw -- unless every component looks so
        #   draws: each component's own draws (not a called list's), by (index count, first index); roots: its sections
        #   bypassed: the buffers the mod's shared list rebinds; resets: its [Present] resets $object_detected
        #   usesRabbitFX: the components whose sections run a RabbitFX list
        #   noMesh: the file has sections of her components but declares no mesh (a recolour, a linked file of another's mod): no
        #   fix of its own. A file that only watches her vb0 is fixed
        #   ownMeshes: the components drawn from mesh files of their own -- a `run =` of a `<shared list>.<name>` list binding an
        #   index, position and blend buffer of its own: (that list, its blend resource, the blend's file, the position's file, the
        #   section's vg_offset)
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
        FRB.GraphVarApply([ROWS], lambda rows: {obj for obj in SOURCE_OBJS if any(FRB.RabbitFX.names(r.value) for r in C.rowsOf(rows, obj, K.Run))}, "usesRabbitFX"),
        FRB.GraphVarApply([DECLARED, ROWS], lambda declared, rows: bool(rows) and not any(r.section.lower() == K.WWMIPositionBuffer.lower()
                                                                                          for r in C.rowsOf(declared, ("global", ""), K.Filename)), "noMesh"),
        FRB.GraphVarApply([ROWS], lambda rows: {obj: (r.value.strip(), blend, iniFile.resourcePath(blend), iniFile.resourcePath(position),
                int(offset[0]) if offset and offset[0].isdigit() else 0)
            for obj in SOURCE_OBJS for r in C.rowsOf(rows, obj, K.Run) if r.value.strip().lower().startswith(FRB.WWMINames.OverrideSharedResourcesList.lower() + ".")
            for ib, blend, position in [tuple(next((FRB.IniNamingTools.removeRefPrefix(b.value).strip() for b in C.rowsOf(rows, obj, reg)
                                                    if b.section.lower() == r.value.strip().lower()), "") for reg in (K.Ib, K.WWMIBlendReg, K.Vb0))]
            if ib and ib.lower() != K.WWMIIndexBuffer.lower() and blend and position and iniFile.resourcePath(blend) and iniFile.resourcePath(position)
            for offset in [next((v.value.split() for v in C.rowsOf(rows, obj, K.WWMIVgOffset) if v.section == v.rootSection), [])]}, "ownMeshes"),

        # ---- an undrawn component is none of this fix's (its target slot is hidden), and a component this file has no section
        #      of is no graph (an empty one still counts for `onlyWith`); a section that only WATCHES her vb0 is the fix's only in
        #      a file that draws none of her components
        *[named("undrawn", FRB.GraphGroupRemap({(0, *obj): []}, onlyWhen = "undrawn", onlyWhenKey = obj)) for obj in SOURCE_OBJS],
        named("undrawn", FRB.GraphFilter([(0, *obj) for obj in SOURCE_OBJS], lambda owner, part, i: True, removeEmptied = True)),
        named("watch", FRB.GraphFilter([(0, "", "watch")], lambda owner, part, i: not parser.parseData.collected(ROWS), removeEmptied = True)),

        # ---- which numbering of her skeleton the mod's bone ids are in: off its geometry (a merged mod), else its vb0's
        #      version -- for a mod from before the merged skeleton (its components' own ids), the newest from her oldest on at
        #      which her component maps still say the same --, else her oldest
        named("boneNumbering", FRB.GraphVarApply(["merged", ROWS], lambda merged, rows: legacyNumbering() if not merged and len(NUMBERINGS) > 1 else next(
            (FRB.Version.parse(NUMBERINGS[found.best].version) for found in [FRB.SkeletonNumberingProbe.probe(
                iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.WWMIBlendBuffer),
                iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer"), NUMBERINGS, S.getBoneCentroids(FRB.Version.parse(NUMBERINGS[-1].version)))] if found is not None)
            if merged and iniFile.resourcePath(K.WWMIPositionBuffer) and iniFile.resourcePath(K.WWMIBlendBuffer) else iter([]),
            next((version for r in C.rowsOf(rows, SOURCE_OBJS, K.Hash) for vb0 in [S.hashes.versionOf(r.value.strip().lower(), [SOURCE, K.Vb0])]
                  if vb0 is not None for version in [vb0]), FRB.Version.parse(NUMBERINGS[0].version))), "boneNumbering")),

        # ---- what binds each of her roles in the mod, in the order 3DMigoto runs it, each under its own `if`: what the component
        #      binds at the role's register, then the mod's override of the role's hash, whose `this` has the last word where it
        #      fires -- a resource the mod could use only (its file in the folder and, for a mask, not flat); where this file
        #      binds none, what a LINKED .ini binds on the component's draw, its file declared by the fix. A role only her own
        #      shaders read is never the mod's
        #   drawnWhere: the states each component draws in, which the bindings are asked to cover -- WWMI runs a mod's sections
        #   only once it has detected the object (`$object_detected == 1`), and a variable takes only the values the mod gives it
        FRB.GraphVarApply([], lambda: {obj: where & FRB.Z3Predicate.valuesOf(z3, K.WWMIObjectDetected, FRB.Ranges([1]))
                                            & (iniFile.variableBounds() or FRB.Z3Predicate.trueValue(z3)) if where is not None else None
                                       for obj in SOURCE_OBJS for where in [parser.commandGraphs[obj].usedWhere(FRB.IniSectionGraph.drawUse, endIfUnused = True)
                                       if parser.commandGraphs.get(obj) and not parser.commandGraphs[obj].isEmpty() else None]}, "drawnWhere"),
        #   linkedStart: the values each linked file's variables start at
        #   linkedFiles: per (component, role), the file a linked .ini binds at a register of the role, showing at its start
        FRB.GraphVarApply([], lambda: {linkedIni.file: parser.parseData.startingValues(LINKED_SECTIONS + str(n), z3)
                                       for n, linkedIni in enumerate(iniFile.linkedInis())}, "linkedStart"),
        FRB.GraphVarApply([LINKED, "linkedStart"], lambda rows, start: dict(reversed([((c, role), os.path.relpath(path, iniFile.folder))
            for c, regs in SOURCE_REGS.items() for reg, role in regs.items() if (c, role) in ROLES and role not in GAME_ONLY
            for row in C.rowsOf(rows, ("", c), reg) for path in [row.iniFile.resourcePath(row.value)] if path is not None
            and C.anyUnder([row], start.get(row.iniFile.file), z3)])), "linkedFiles"),
        #   identified: a texture override of a hash none of her roles is (an older generation, a mod's own), whose file IS one
        #   of her game textures by its pixels (TextureThumbprints, at the API's thresholds): (that texture's role, the override's
        #   resource, its condition)
        FRB.GraphVarApply([OVERRIDES, THIS], lambda rows, this: [(key[1], resource, r.condition) for r in C.rowsOf(rows, ("global", ""), K.This)
            if r.section not in {t.section for _, role in ROLES for t in C.rowsOf(this, (TEXTURE, role), K.This)}
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            for found in [FRB.TexThumbprint.identifyFile(path, THUMBS, FRB.WWMIParser.ThumbprintSize, FRB.WWMIParser.IdentityMin, FRB.WWMIParser.IdentityGap)] if found
            for key in [S.hashes.getKey(found, None, [SOURCE, None], False)] if key and len(key) > 1], "identified"),
        #   a condition is read at $object_detected = 1: the mod's overrides fire from its component's
        #   TriggerResourceOverrides after the section sets it, while the fix's lists run before
        FRB.GraphVarApply([ROWS, THIS, "linkedFiles", "identified", "passTags"], lambda rows, this, linked, identified, passTags: {(c, role): [] if role in GAME_ONLY else [C.Row.conditioned(resource,
            r.condition if r.condition is None else functools.reduce(operator.or_, [r.condition.withValue(K.WWMIObjectDetected, "1").withValue(stage, tag)
            for stage, tag in passTags[c] or [(K.WWMIObjectDetected, "1")]]))
            for r in (C.rowsOf(this, (TEXTURE, role), K.This) if any(t.value.strip().lower().startswith(K.TexRegPrefix) for t in C.rowsOf(rows, ("", c), K.CheckTextureOverride)) else []) + C.rowsOf(rows, ("", c), [reg for reg, ro in SOURCE_REGS[c].items() if ro == role])
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            and not (role in MASKS and FRB.TexThumbprint.channelIsConstant(path, 0))]
            or [C.Row.conditioned(resource, condition) for idRole, resource, condition in identified if idRole == role]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
        *[named("linkedFiles", FRB.GraphCreate((0, "ref", role), z3 = z3, sectionsOf = lambda group, role = role: [
              FRB.SectionText(z3, REF_NAME[role]).key(K.Filename, rel).build() for rel in [next((rel for (c, ro), rel in parser.parseData.variables()["linkedFiles"].items()
              if ro == role and any(r.value == REF_NAME[role] for r in parser.parseData.variables()["bindings"][(c, ro)])), None)] if rel] or None))
          for role in dict.fromkeys(role for _, role in ROLES)],
        #   drawn: the components with a draw; overlaid: those her overlay draws over -- not a part the mod hands to RabbitFX
        FRB.GraphVarApply(["draws", "undrawn"], lambda draws, undrawn: {obj for obj in SOURCE_OBJS if obj not in undrawn and draws[obj]}, "drawn"),
        FRB.GraphVarApply(["drawn", "usesRabbitFX"], lambda drawn, rabbitFX: {("", c) for c in OVERLAYS if ("", c) in drawn and ("", c) not in rabbitFX}, "overlaid"),
        #   carried: what a linked .ini sets on a drawn component's draws that no binding above carries -- RabbitFX's glow map,
        #   and a role's register under a condition: (its key or "", its role or "", its condition -- None where it always holds --,
        #   its file, the linked file)
        #   ownResources: the resource of the mod's own that declares each file (not one a previous fix wrote)
        FRB.GraphVarApply([LINKED, "drawn"], lambda rows, drawn: {obj: [(key, role, condition, path, r.iniFile)
            for r in C.rowsOf(rows, obj)
            for key in [r.key.strip() if N.sameKey(r.key, FRB.RabbitFX.GlowMapKey) else ""]
            for role in ["" if key else next((ro for reg, ro in SOURCE_REGS[obj[1]].items() if N.sameKey(reg, r.key)), "")] if key or role
            for condition in [r.condition if r.condition is not None and (~r.condition).isSatisfiable() else None] if key or condition is not None
            for path in [r.iniFile.resourcePath(r.value)] if path is not None and os.path.isfile(path)]
            for obj in SOURCE_OBJS if obj in drawn}, "carried"),
        FRB.GraphVarApply([DECLARED], lambda rows: dict(reversed([(os.path.normpath(path), r.section) for r in C.rowsOf(rows, ("global", ""), K.Filename)
            if not N.looksRemapped(r.section, [SOURCE, TARGET]) for path in [iniFile.resourcePath(r.section)] if path is not None])), "ownResources"),
        named("lines", FRB.GraphVarApply([], lambda: AT, "lines")),         # each list line's register, for the fixer
    ])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    found = parser.parseData.variables()          # what the parser decided (the fixer files its own decisions here too)
    # the tables at the run's versions: the skin's slots; her game textures, all from the folder of her newest texture rows
    # (her textures did not change between the versions Hashes files them at, and only the newest has a folder); her shaders
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    HASH = {role: h for role in DOWNLOAD if role not in GAME_LEFT for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    FOLDER = FRB.DownloadTools.versionFolder(max((S.hashes.versionOf(h, [SOURCE, role]) for role, h in HASH.items()), key = lambda v: v))
    FILE_OF = {**{role: "Texture" + h for role, h in HASH.items()},
               **{role: "Texture" + role[:1].upper() + role[1:] + "On" + TARGET.replace(SOURCE, "") for roles in SHARED_MESHES.values() for role in roles}}
    STAND_IN = {**{role: DOWNLOAD[role] for role in HASH}, **MADE}
    CBS = {c: S.getGameShaderBuffers(game, FROM) for c, (_, game, _) in DRAWN_BY.items()}
    OVERLAY_REGS = {c: [reg for c2, kind, reg, _ in found["lines"] if (c2, kind) == (c, "Overlay")] for c in OVERLAYS}
    POSITION, VERTEX_VG = iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer")
    # a component drawn from its own mesh: its own blend, remapped (the main blend's remap cannot: its vertex count is not the mesh's)
    OWN = found["ownMeshes"]
    OWN_BLEND = {obj: K.Resource + N.getRemapFixName(FRB.WWMINames.OwnMeshSkin + obj[1][len(FRB.WWMINames.SlotPrefix):], TARGET) for obj in OWN}
    SKIPS = FRB.ResRegCollect.skipsKeywords()
    # what linked files set that the fix carries (the parser's `carried`): the state each keeps for the variables those lines'
    # conditions read (IniFile.varState), its variables renamed <var><target>RemapRef (then 2, 3, ... per further file); each
    # carried file's resource -- the mod's own, else the fix's for a role's linked file, else one the fix declares,
    # Resource<Glow|Carried><file><target>RemapRef (then 2, 3, ...); each component's glow lines: its carried keys, then each role's
    # register where its list binds the role
    CARRIED = found["carried"]
    LINKED_INIS = {line[4].file: line[4] for lines in CARRIED.values() for line in lines}
    STATES = {file: linkedIni.varState(names) for file, linkedIni in LINKED_INIS.items()
              for names in [{var for lines in CARRIED.values() for *_, condition, _, other in lines if other.file == file and condition is not None
                             for var in N.varsIn(FRB.IfPredPart.getIfPredStr(condition))}] if names}
    RENAMES = {var: var + TARGET + K.RemapRef + (str(n + 1) if n else "") for n, state in enumerate(STATES.values()) for var in state.vars}
    LINKED_REFS = {os.path.normpath(os.path.join(iniFile.folder, rel)): REF_NAME[role] for (c, role), rel in found["linkedFiles"].items()}
    NEW_PATHS = list(dict.fromkeys(os.path.normpath(path) for lines in CARRIED.values() for *_, path, _ in lines
                                   if os.path.normpath(path) not in found["ownResources"] and os.path.normpath(path) not in LINKED_REFS))
    NEW_BASES = [K.Resource + next("Glow" if key else "Carried" for lines in CARRIED.values() for key, _, _, other, _ in lines if os.path.normpath(other) == path)
                 + "".join(ch for ch in stem[:1].upper() + stem[1:] if ch.isalnum()) for path in NEW_PATHS for stem in [os.path.splitext(os.path.basename(path))[0]]]
    NEW_FILES = {path: base + (str(NEW_BASES[:i].count(base) + 1) if NEW_BASES[:i].count(base) else "") + TARGET + K.RemapRef
                 for i, (path, base) in enumerate(zip(NEW_PATHS, NEW_BASES))}
    CARRIED_RESOURCE = {**NEW_FILES, **LINKED_REFS, **found["ownResources"]}
    GLOW_ROWS = {c: ([C.Row.conditioned(K.Ref + " " + CARRIED_RESOURCE[os.path.normpath(path)], condition, key) for key, _, condition, path, _ in lines if key],
                     [C.Row.conditioned(K.Ref + " " + CARRIED_RESOURCE[os.path.normpath(path)], condition, reg) for key, role, condition, path, _ in lines if not key
                      for reg in [next((reg for c2, kind, reg, ro in found["lines"] if (c2, kind, ro) == (c, "", role)), None)] if reg is not None])
                 for (_, c), lines in CARRIED.items() if lines}
    GLOW_NAME = {c: N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + FRB.WWMINames.Glow, TARGET) for c in SLOTS}
    GLOW_KEYS = {c: N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + FRB.WWMINames.Glow + "Keys", TARGET) for c in SLOTS}
    GLOW_REGS = {c: N.getRemapFixName(K.CommandList + SOURCE + c[:1].upper() + c[1:] + FRB.WWMINames.Glow + "Registers", TARGET) for c in SLOTS}
    BLEND_FILE = next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMIBlendBuffer, K.Filename)] if r), "")
    MESH_FOLDER = posixpath.dirname(BLEND_FILE.replace("\\", "/"))
    SHADER_FILE = {game: posixpath.join(MESH_FOLDER, N.getRemapElementName("", game, TARGET) + ".hlsl") for _, game, _ in DRAWN_BY.values()}
    # the WWMI runtime's values: her merged skeleton, remapped into the skin's numbering (once a frame on a latch where the mod
    # resets detection); the blend remap; each shader draw's list
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = True,
        latched = found["resets"], blendRemapBones = len(set(S.getVGRemap(TARGET, found["boneNumbering"], TO, required = True).remap.values())),
        blendRemapForward = N.getRemapFixName(K.WWMIBlendRemapForwardBuffer, TARGET),
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])
    # the lists a drawing section runs to merge its bones: the merge window, and each slot's list (a mod from before the merged
    # skeleton)
    MERGE_LISTS = {N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET)} | {WS.mergeListName(SKELETON, n) for n in range(len(TARGET_SLOTS))}
    BLEND_REMAP = WS.BlendRemap(name = lambda name: N.getRemapFixName(name, TARGET), blendFile = N.getFixedBlendFile(BLEND_FILE, TARGET),
        remapFile = lambda which: posixpath.join(MESH_FOLDER, N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"),
        blendStride = 16, influences = 8, blendReg = K.WWMIBlendReg)
    DRAW_LIST = {(c, value): N.getRemapFixName(K.CommandList + name + str(NUMBER[c]) + FRB.WWMINames.Draw + str(i), TARGET)
                 for c, (name, _, _) in DRAWN_BY.items() for i, value in enumerate(found["draws"][("", c)])}
    OFF_LIST = {(c, value): N.getRemapFixName(K.CommandList + "OffPass" + str(NUMBER[c]) + FRB.WWMINames.Draw + "_".join(map(str, FRB.IniParseData.drawRangeOf(value))), TARGET)
                for c in OFF_OTHER for value in found["draws"][("", c)]}

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- a file that declares no mesh (a recolour, another mod's linked file) has no fix of its own: its graphs go
        #      first, so no later step declares, writes or fetches a file for it
        named("giveUp", FRB.GraphGroupRemove(onlyWhen = "noMesh")),
        # ---- the fix's files, each beside the mod's mesh: the shape keys in the skin's order; her shaders' constants and code;
        #      the texcoords cleaned for the skin's passes, only where that changes something; what the blend remap reads
        FRB.GraphVarApply([], lambda: {K.Resource + N.getRemapFixName(name + "Buffer", TARGET): FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, N.getRemapElementName("", name, TARGET) + ".buf"),
            makeBytes = lambda field = field: getattr(FRB.WWMIShapeKeys.reordered(FRB.WWMIShapeKeys.Files(*[iniFile.resourcePath(K.Resource + n + "Buffer")
                for n in ("ShapeKeyOffset", "ShapeKeyVertexId", "ShapeKeyVertexOffset")]), S.getShapeKeyRemap(TARGET, FROM, TO, required = True)), field))
            for name, fmt, stride, field in [("ShapeKeyVertexId", "DXGI_FORMAT_R32_UINT", "4", "vertexIds"), ("ShapeKeyVertexOffset", "DXGI_FORMAT_R16_FLOAT", "2", "vertexOffsets"),
                                             ("ShapeKeyOffset", "DXGI_FORMAT_R32G32B32A32_UINT", "16", "offsets")]}
            if all(parser.parseData.firstCollected(DECLARED, K.Resource + n + "Buffer", K.Filename) for n in ("ShapeKeyOffset", "ShapeKeyVertexId", "ShapeKeyVertexOffset"))
            else {}, "shapeKeyFiles"),
        FRB.GraphVarApply(["drawn", "overlaid"], lambda drawn, overlaid: {K.Resource + N.getRemapFixName(game + N.getRegTag(reg), TARGET): FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, K.FormatR32G32B32A32FloatDxgi)],
            file = posixpath.join(MESH_FOLDER, N.getRemapElementName("", game + N.getRegTag(reg), TARGET) + ".buf"),
            bytes = struct.pack("<%dI" % len(words), *words)) for c, (_, game, _) in DRAWN_BY.items() if ("", c) in (overlaid if c in OVERLAYS else drawn)
            for reg, words in CBS[c].items()}, "shaderBuffers"),
        FRB.GraphVarApply(["drawn", "overlaid"], lambda drawn, overlaid: {SHADER_FILE[game]: S.getGameShader(game, FROM, required = True).encode("utf-8")
            for c, (_, game, _) in DRAWN_BY.items() if ("", c) in (overlaid if c in OVERLAYS else drawn)}, "shaderSources"),
        FRB.GraphVarApply([], lambda: {TEXCOORD: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, TARGET + K.Remap + "Texcoord.buf"), bytes = cleaned)
            for fmt, stride in [tuple(next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, key)] if r), default)
                                      for key, default in ((K.Format, K.FormatR16G16Float), (K.Stride, "16")))]
            for cleaned in [FRB.TexcoordFile.cleanedBytes(iniFile.resourcePath(K.WWMITexcoordBuffer), int(stride), iniFile.resourcePath(K.WWMIIndexBuffer))]
            if cleaned is not None}, "texcoordFile"),
        FRB.GraphVarApply(["texcoordFile"], bool, "texcoordCleaned"),
        #   ...each own mesh's blend, beside the mod's: each id out of the component's window, through her merged skeleton (VGRemaps
        #   component -> "", at her oldest numbering), then her row onto the skin's -- in the skin's local ids, widened to 8
        FRB.GraphVarApply(["boneNumbering"], lambda numbering: {OWN_BLEND[obj]: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, K.FormatR8UInt), (K.Stride, str(max(layout.influences, 8) * 2))],
            file = posixpath.join(posixpath.dirname(os.path.relpath(blendFile, iniFile.folder).replace(os.sep, "/")),
                                  TARGET + K.Remap + FRB.WWMINames.OwnMeshBlend + obj[1][len(FRB.WWMINames.SlotPrefix):] + ".buf"),
            makeBytes = lambda blendFile = blendFile, positionFile = positionFile, offset = offset, obj = obj, n = max(layout.influences, 8): FRB.WWMIBlend.componentBlend(
                blendFile, positionFile, offset, [to for _, to in sorted(S.getVGRemap(SOURCE, FRB.Version.parse(oldest), FRB.Version.parse(oldest), obj[1], "", required = True).remap.items())],
                S.getVGRemap(TARGET, numbering, TO, required = True), n)[0])
            for obj, (_, _, blendFile, positionFile, offset) in OWN.items() for layout in [FRB.WWMIBlend.layoutOf(blendFile, positionFile)] if layout is not None
            for oldest in [S.getSkeletonNumberings(FROM)[0].version]}, "ownMeshFiles"),
        #   ...the vertex group row of the mod's numbering, and -- a mod from before the merged skeleton -- its components lifted
        #   into her merged skeleton (VGRemaps component -> "", at the mod's numbering)
        FRB.GraphVarApply(["merged", ROWS, "boneNumbering"], lambda merged, rows, numbering: FRB.WWMIBlend.RemapInputs(
            POSITION, VERTEX_VG or "", S.getVGRemap(TARGET, numbering, TO, required = True),
            FRB.WWMIBlend.RemapFiles(*[BLEND_REMAP.remapFile(which) for which in ("VertexVG", "Forward", "Reverse")]),
            None if merged or not iniFile.resourcePath(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(iniFile.resourcePath(K.WWMIIndexBuffer),
                {NUMBER[c]: [r for row in C.rowsOf(rows, ("", c), K.DrawIndexed) for r in [FRB.IniParseData.drawRangeOf(row.value.strip())] if r is not None] for c in SLOTS},
                {NUMBER[c]: [to for _, to in sorted(S.getVGRemap(SOURCE, numbering, numbering, c, "", required = True).remap.items())] for c in SLOTS}))
            if iniFile.resourcePath(K.WWMIBlendBuffer) and POSITION else None, "blendInputs"),
        FRB.GraphVarApply([], lambda: FRB.CustomShaderBackups(lambda reg: K.Resource + N.getRemapFixName("ShaderBackup" + N.getRegTag(reg), TARGET)), "backups"),

        # ---- per source component: its slot's merge and the blend remap after the shared list; each draw through her own
        #      shader, or followed by her overlay, or kept off the slot's other pass
        named("textureListCalls", FRB.GraphGroupEdit([{obj: [
            FRB.RegSurroundedAdd([(K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[obj[1]]])),
                                  (K.WWMIBlendReg, OWN_BLEND[obj]) if obj in OWN else (K.Run, WS.blendRemapInitList(BLEND_REMAP))],
                                 {K.Run: lambda value, obj = obj: value.strip().lower() in {FRB.WWMINames.OverrideSharedResourcesList.lower()}
                                                                    | ({OWN[obj][0].lower()} if obj in OWN else set())}, {}, False),
            FRB.RegPartEdit(FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value, c = obj[1]:
                [(K.Run, DRAW_LIST[(c, value.strip())])] if c in OWN_SHADERS and (c, value.strip()) in DRAW_LIST
                else [(K.Run, OFF_LIST[(c, value.strip())])] if (c, value.strip()) in OFF_LIST
                else [(key, value), (K.Run, DRAW_LIST[(c, value.strip())])] if ("", c) in found["overlaid"] and (c, value.strip()) in DRAW_LIST
                else [(key, value)], FRB.RegAnchorAdd.Placement.Replace),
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
        #      resources and their restore list, her merged skeleton, the blend remap, and the skin's own meshes given her texture
        named("fixSections", FRB.GraphCreate((0, "", "fixSections"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePass" + str(i), TARGET)).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(W.passOverrides(T, TO))],
            *WS.bypassSections(z3, [(reg, K.Resource + N.getRemapFixName("Bypass" + reg.capitalize(), TARGET)) for reg in found["bypassed"]],
                               WS.restoreListName(TARGET))])),
        named("skeleton", FRB.GraphCreate((0, "", "skeleton"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: WS.skeletonSections(z3, SKELETON, not found["merged"]))),
        named("blendRemap", FRB.GraphCreate((0, "", "blendRemap"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: WS.blendRemapSections(z3, BLEND_REMAP))),
        named("sharedMeshes", FRB.GraphCreate((0, "", "sharedMeshes"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            FRB.SectionText(z3, N.getRemapFixName(K.TextureOverride + SOURCE + "SharedMesh" + str(i), TARGET)).key(K.Hash, T.hashes.get([TARGET, mesh], TO))
            .open(W.passGuard(T, mesh, "main", TO)).keys([(T.getTextureRegister(mesh, role, TO, required = True), DOWNLOAD[role]) for role in roles]).close().build()
            for i, (mesh, roles) in enumerate(SHARED_MESHES.items())])),

        # ---- each section's texture lists: its lines, in register order, each the mod's binding of the role with the last word
        #      where its component draws -- her game texture (or the fix's made texture) first where those do not cover every
        #      state -- and a list running them on the passes of the slot it goes to (her overlay's: run by its draw); a list with
        #      no line is none
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere"], lambda lines, bindings, drawnWhere: {(c, kind): [line
            for c2, kind2, reg, role in lines if (c2, kind2) == (c, kind) and drawnWhere[("", c)] is not None
            for where, mod in [(drawnWhere[("", c)], bindings.get((c, role), []))]
            for line in ([C.Row.conditioned(STAND_IN[role], None, reg)] if role in STAND_IN and not C.covers(mod, where) else []) + C.lastWord(mod, where, reg)]
            for c, kind in LISTS}, "listLines"),
        *[named("textureLists", FRB.GraphCreate((0, "list" + kind, c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c, kind = kind: [
              (FRB.SectionText(z3, LIST_NAME[(c, kind)]).key(K.Run, LINES_NAME[(c, kind)]) if kind == "Overlay" else
               FRB.SectionText(z3, LIST_NAME[(c, kind)]).open(W.passGuard(T, SLOTS[c], "other" if kind else "main", TO)).key(K.Run, LINES_NAME[(c, kind)]).close()).build(),
              C.templateOf(found["listLines"][(c, kind)], z3, LINES_NAME[(c, kind)])]
              if found["listLines"][(c, kind)] and (kind != "Overlay" or ("", c) in found["overlaid"]) else None))
          for c, kind in LISTS],

        # ---- each draw her own shader draws: a list running it on the slot's pass (where the pass binds the G-buffer's base
        #      colour), saving and putting back what it sets, and drawing plainly elsewhere; her overlay the same way, after the
        #      skin's own draw and nowhere else, its textures bound by its list
        *[named("shaderDraws", FRB.GraphCreate((0, "shader", c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c: [
              section for i, value in enumerate(found["draws"][("", c)])
              for name, game, state in [DRAWN_BY[c]]
              for section in WS.shaderDrawSections(z3, WS.ShaderDraw(
                  name = lambda kind, suffix, i = i, name = name: N.getRemapFixName(kind + name + str(NUMBER[c]) + FRB.WWMINames.Draw + str(i) + suffix, TARGET),
                  draw = value, onPlan = W.passGuard(T, SLOTS[c], "main", TO), onlyWith = K.WWMIColourTarget,
                  fallback = ("", "") if c in OVERLAYS else (K.DrawIndexed, value),
                  passes = [[(K.Ps, SHADER_FILE[game]), *[(reg, K.Resource + N.getRemapFixName(game + N.getRegTag(reg), TARGET)) for reg in CBS[c]], *state]],
                  before = [(K.Run, LIST_NAME[(c, "Overlay")])] if c in OVERLAYS else [],
                  assigned = [*[(reg, "") for reg in CBS[c]], *[(reg, "") for reg in OVERLAY_REGS.get(c, [])], *state]), found["backups"])]
              if ("", c) in (found["overlaid"] if c in OVERLAYS else found["drawn"]) else None))
          for c in DRAWN_BY],
        #   ...and each draw of a part kept off the slot's other pass
        *[named("offPasses", FRB.GraphCreate((0, "offPass", c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c: [
              FRB.SectionText(z3, OFF_LIST[(c, value)]).open(W.passGuard(T, SLOTS[c], "other", TO, off = True)).key(K.DrawIndexed, value).close().build()
              for value in found["draws"][("", c)]] or None))
          for c in OFF_OTHER],
        named("shaderBackups", FRB.GraphCreate((0, "", "shaderBackups"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            found["backups"].section(reg) for reg in found["backups"].registers()])),

        # ---- each list runs from its component: the texture list first thing, the other pass's after the blend remap
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "")])], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = ("list", c))) for c in MAIN],
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "Pass0")])],
              {K.WWMIBlendReg: lambda value: value.strip() in OWN_BLEND.values()} if ("", c) in OWN else
              {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)]}],
              onlyWith = ("listPass0", c))) for c in OTHER],

        # ---- what linked files set on a component's draws: its glow list runs its carried keys, then its role registers on the
        #      slot's main pass, each line under its condition; run after the blend remap. The linked files' state, and the files
        #      the fix declares for them; the copies' variables and sections renamed
        *[named("linkedLines", FRB.GraphCreate((0, "glow", c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c: [section
              for keys, regs in [GLOW_ROWS[c]] for section in [
                  (FRB.SectionText(z3, GLOW_NAME[c]).keys([(K.Run, GLOW_KEYS[c])] if keys else []).open(W.passGuard(T, SLOTS[c], "main", TO)).key(K.Run, GLOW_REGS[c]).close()
                   if regs else FRB.SectionText(z3, GLOW_NAME[c]).key(K.Run, GLOW_KEYS[c])).build(),
                  *([C.templateOf(keys, z3, GLOW_KEYS[c])] if keys else []), *([C.templateOf(regs, z3, GLOW_REGS[c])] if regs else [])]]))
          for c in GLOW_ROWS],
        named("linkedLines", FRB.GraphCreate((0, "", "linkedState"), z3 = z3, sectionsOf = lambda group: [section for state in STATES.values()
            for section in [*state.takeSections(), *([FRB.SectionText(z3, K.Constants).keys([(K.Global + " $" + var, "0") for var in sorted(state.undeclared)]).build()]
                                                     if state.undeclared else [])]] or None)),
        named("linkedLines", FRB.GraphCreate((0, "", "carried"), z3 = z3, sectionsOf = lambda group: [
            FRB.SectionText(z3, resource).key(K.Filename, os.path.relpath(path, iniFile.folder)).build() for path, resource in NEW_FILES.items()] or None)),
        named("linkedLines", FRB.GraphGroupEdit([{**{("glow", c): [FRB.GraphVarRename(RENAMES, z3)] for c in GLOW_ROWS},
                                                  ("", "linkedState"): [FRB.GraphVarRename(RENAMES, z3), FRB.GraphRename(lambda name: name
                                                      if name.lower() in (K.Constants.lower(), K.Present.lower()) else N.getRemapFixName(name, TARGET))]}])),
        *[named("linkedLines", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, GLOW_NAME[c])],
              {K.WWMIBlendReg: lambda value: value.strip() in OWN_BLEND.values()} if ("", c) in OWN else
              {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)]}], onlyWith = ("glow", c))) for c in GLOW_ROWS],

        # ---- the cleaned texcoords, where the clean changed anything: bound after the blend remap, in every remapped section
        named("cleanTexcoords", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)],
            {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)] for obj in SOURCE_OBJS}], onlyWhen = "texcoordCleaned")),

        # ---- the files: the cleaned texcoords; her game textures and the made one, wherever a list or a mesh of the skin's binds
        #      one; her shaders' constants and code; the shape keys in the skin's order
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMITexcoordReg for obj in SOURCE_OBJS}, {"texcoord": FRB.FileAddCreate(FILE_GRAPHS[2], files = "texcoordFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == TEXCOORD for obj in SOURCE_OBJS})),
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in SOURCE_OBJS}, {"ownMesh": FRB.FileAddCreate(FILE_GRAPHS[3], files = "ownMeshFiles")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() in OWN_BLEND.values() for obj in SOURCE_OBJS})),
        *[named("declareDownloads", FRB.ResRegCollect({graph: lambda key: True for graph in [*[(0, "list" + kind, c) for c, kind in LISTS], (0, "", "sharedMeshes")]},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FOLDER, SOURCE, file, FRB.FileExt.DDS))})},
              resPredicates = {graph: lambda key, value, d, role = role: value.strip() == DOWNLOAD[role]
                               for graph in [*[(0, "list" + kind, c) for c, kind in LISTS], (0, "", "sharedMeshes")]}))
          for role, file in FILE_OF.items()],
        *[named("createdTextures", FRB.ResRegCollect({(0, "list" + kind, c): lambda key: True for c, kind in LISTS},
              {"created": FRB.TexCreate((0, "created", role), "", FRB.CppTexCreator(width, height, T.getMaterialColour(slot, colour, TO, required = True)),
                                        files = {MADE[role]: N.getModSuffixedName(role, K.RemapTex, TARGET) + FRB.FileExt.DDS})},
              resPredicates = {(0, "list" + kind, c): lambda key, value, d, role = role: value.strip() == MADE[role] for c, kind in LISTS}))
          for role, (width, height, slot, colour) in CREATED.items()],
        named("shaderFiles", FRB.ResRegCollect({(0, "shader", c): list(CBS[c]) for c in DRAWN_BY}, {"shaderBuffer": FRB.FileAddCreate(FILE_GRAPHS[0], files = "shaderBuffers")},
                                               resPredicates = {(0, "shader", c): FRB.ResRegCollect.skipsKeywords() for c in DRAWN_BY})),
        named("shaderFiles", FRB.ResRegCollect({(0, "shader", c): K.Ps for c in DRAWN_BY}, {"shaderSource": FRB.FileRefAdd(files = "shaderSources")},
                                               resPredicates = {(0, "shader", c): FRB.ResRegCollect.skipsKeywords() for c in DRAWN_BY})),
        named("shapeKeys", FRB.GraphGroupEdit([{("", "shapekeyOffsets"): [FRB.RegNewVals({reg: K.Resource + N.getRemapFixName(name + "Buffer", TARGET) for reg, name in (
            (K.WWMIShapeKeyOffsetReg, "ShapeKeyOffset"), (K.WWMIShapeKeyVertexIdReg, "ShapeKeyVertexId"), (K.WWMIShapeKeyVertexOffsetReg, "ShapeKeyVertexOffset"))})]}])),
        named("shapeKeys", FRB.ResRegCollect({(0, "", "shapekeyOffsets"): [K.WWMIShapeKeyOffsetReg, K.WWMIShapeKeyVertexIdReg, K.WWMIShapeKeyVertexOffsetReg]},
                                             {"shapeKeys": FRB.FileAddCreate(FILE_GRAPHS[1], files = "shapeKeyFiles")})),

        # 1. THE REMAP: each component onto its target slot (SAME_FILE: a further section in the mod's own file); the mod's
        #    sections on a mesh of hers onto the skin's counterpart; the hash-only objects onto themselves (the shape keys in the
        #    mod's own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0, *TARGET_OBJ[c], lambda name: N.getRemapFixName(name, TARGET))] for c in SLOTS},
            **{(0, "", mesh): [(0, TARGET, mesh, lambda name: N.getRemapFixName(name, TARGET))] for mesh in COUNTERPARTS},
            (0, "", "boneData"): [(0, "", "boneData", lambda name: N.getRemapFixName(name, TARGET), True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "watch"): [(0, TARGET, "watch", lambda name: N.getRemapFixName(name, TARGET))],
            **{graph: [graph + (lambda name: name, True)]
               for graph in [(0, "", "fixSections"), (0, "", "skeleton"), (0, "", "blendRemap"), (0, "", "sharedMeshes"), (0, "", "shaderBackups"), *FILE_GRAPHS,
                             *[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "shader", c) for c in DRAWN_BY], *[(0, "offPass", c) for c in OFF_OTHER],
                             *[(0, "glow", c) for c in GLOW_ROWS], (0, "", "linkedState"), (0, "", "carried"),
                             *[(0, "download", role) for role in FILE_OF], *[(0, "created", role) for role in CREATED],
                             *dict.fromkeys((0, "ref", role) for _, role in ROLES)]}})),

        # ---- each remapped section drops the lines that would undo the remap, and RabbitFX's; its numbers are its slot's
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegRemove(W.removedLines()), FRB.RegRemove(
            [*[(reg, None) for reg in FRB.RabbitFX.TextureKeys], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower()))])] for c in SLOTS}], everyGroup = True)),
        named("slotValues", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegNewVals({key: str(table.get([TARGET, "", SLOTS[c]], TO)) for key, table in
            [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts), (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
            for c in SLOTS}], everyGroup = True)),

        # ---- the hashes onto the skin's (a counterpart's onto the skin's mesh of that type), and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)]
               for obj in TARGET_OBJS + [(TARGET, "watch")] + [(TARGET, mesh) for mesh in COUNTERPARTS]},
            **{("", obj): [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound), **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound)
                                                                                 for s in ("", "_batch0", "_batch1")}}, TARGET, SOURCE, FROM, TO),
                           FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: T.getShapeKeyDispatchSize(TO, required = True) for n in "01"})]
               for obj in ["boneData", "shapekeyOffsets", "shapekeyScale"]}}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: the skin's own geometry skipped and its bones merged (by the slot's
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

        # ---- the blend, through her vertex group row onto the skin's, in the remap's local ids, widened to the 8 influences the
        #      skin's draws read (the blend remap's ids following), in every file
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = S.getVGRemap(TARGET, FRB.Version.parse(S.getSkeletonNumberings(FROM)[-1].version), TO, required = True),
                                              influences = 8, remapInputs = "blendInputs",
                                              elements = lambda srcPath: FRB.WWMIBlend.blendElements(FRB.WWMIBlend.influencesOf(os.path.join(iniFile.folder, srcPath), 0, POSITION)),
                                              pairedIds = lambda srcPath: [FRB.VGRemapBlendReplace.PairedIds(os.path.normpath(os.path.join(iniFile.folder, BLEND_REMAP.remapFile("VertexVG"))), 2)])},
            resPredicates = {(0, *obj): lambda reg, value, d: SKIPS(reg, value, d) and value.strip().lower() not in
                             {own[1].lower() for own in OWN.values()} | {name.lower() for name in OWN_BLEND.values()} for obj in TARGET_OBJS}, everyGroup = True)),
        named("blend", FRB.GraphGroupRemap({(0, "", "blend"): [(0, "", "blend", lambda name: name, True)]})),
        named("rebind", FRB.GraphGroupEdit([{obj: [FRB.RegPartEdit(FRB.RegNewVals({K.WWMIBlendReg: N.getRemapBlendResourceName("", TARGET) + "Buffer"}),
            lambda section: section.lower().startswith(FRB.WWMINames.OverrideSharedResourcesList.lower())
                            and section.lower() not in {N.getRemapFixName(own[0], TARGET).lower() for own in OWN.values()})] for obj in TARGET_OBJS}], everyGroup = True)),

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
