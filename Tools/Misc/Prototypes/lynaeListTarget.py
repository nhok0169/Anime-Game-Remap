#
# ===== lynaeList (target shape) =====
#
# Lynae -> LynaePeppermint (WuWa) in yelanList.py's shape: a WWMIParser with a classifier and ONE list of edits, a WWMIFixer
# with ONE list of edits around ONE GraphGroupRemap. Every rule is a named step over what the mod writes (GraphCollect rows).
# WWMIParser / WWMIFixer / WWMISections hold only WWMI's FACTS -- constants, key lists, the keys of one runtime section from
# values the list gives -- as GIMIParser / GIMIFixer hold GI's. Every hash, register, pass, shader and vertex group is read
# from the versioned asset tables at the run's versions.
#
# The API it uses beyond the generic edits (each a fact or a reading, none a rule):
#   1 WWMIParser(MigotoParser), WWMIFixer(MigotoFixer): the WuWa classes, as GIMIParser / GIMIFixer
#   2 facts: WWMIParser.isWWMICall(value), bypassableBuffers(); WWMIFixer.passGuard(modType, slot, kind, version, off = False) (`vs == <tag> ||
#     ...` over a slot's DrawPasses rows), passOverrides(modType, version) (each pass shader's hash and tag), removedLines()
#     (the lines a remapped section drops); RabbitFX.TextureKeys
#   3 the WWMISections structs (Skeleton, BlendRemap, Hide, ShaderDraw) take their fields as constructor arguments
#   4 WWMISectionClassifier.buildDefaultClassifier(modType, version, roles)
#   5 GraphCollect(..., linked = True): the rows of each linked .ini, each carrying its `iniFile`
#   6 FileAddCreate / FileRefAdd(files = "<variable>"), VGRemapBlendReplace(remapInputs = "<variable>")
#   7 ModType's table getters give None for a missing row, and raise with `required = True` -- which every read here that
#     must exist passes
#   8 ModType.getSkeletonNumberings(version), ModType.getGameShaderBuffers(name, version), TexcoordFile.cleanedBytes(path,
#     stride, ibPath)
#
#   py -3 lynaeListTarget.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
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
ROWS, DECLARED, THIS, LINKED = FRB.IniParseRows.Objs, FRB.IniParseRows.Declared, "this", "linked"
TEXTURE = FRB.IniGraphModObjKeywords.Texture

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Lynae", "LynaePeppermint"
S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value

# each source component's target slot; SAME_FILE: a second section on its slot, in the mod's own file
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component3",
         "component4": "component3", "component5": "component6", "component6": "component5", "component7": "component7"}
SAME_FILE = ["component4"]

# each target section's texture list: the draw whose registers it binds (the target slot's, or her own component's where
# her own shader draws it) and the mod's roles on it, renamed where that draw names them differently
LOWER = ["lowerNormal", "lowerMask", "lowerDetail", "lowerDiffuse", "filmFoil", "lowerSheer"]
JACKET = ["jacketNormal", "jacketMask", "jacketDetail", "jacketDiffuse", "filmFoil"]
PROPS = ["propsNormal", "propsMask", "propsDetail", "propsDiffuse", "filmFoil"]
MAIN = {"component0": (SOURCE, "component0", ["bangsMask", "bangsDiffuse", "hairShadeRamp", "bangsStrand"]),
        "component1": (SOURCE, "component1", ["hairMask", "hairDiffuse", "hairRamp", "hairShadeRamp", "hairStrand"]),
        "component2": (TARGET, "component2", ["faceDiffuse"]),
        "component3": (SOURCE, "component3", ["upperNormal", "upperMask", "upperDetail", "upperDiffuse"]),
        "component4": (SOURCE, "component4", LOWER),
        "component5": (SOURCE, "component5", JACKET),
        # her props on the skin's hip pouch, her foil where the pouch reads its own
        "component6": (TARGET, "component5", dict(zip(PROPS, ["pouchNormal", "pouchMask", "pouchDetail", "pouchDiffuse", "pouchFoil"]))),
        "component7": (TARGET, "component7", ["eyeIris", "eyeMask", "eyeDiffuse"]),
        # the reroutes (REROUTES): her tights as her lower body; her jacket's and props' film by her film shader (her jacket's)
        "component104": (SOURCE, "component4", LOWER),
        "component105": (SOURCE, "component5", JACKET),
        "component106": (SOURCE, "component5", dict(zip(PROPS, JACKET)))}

# ...and its list for the slot's OTHER pass (an outline, the eye's second pass), each role under the target's name for it
OTHER = {"component0": {"bangsDiffuse": "bangsDiffuse"}, "component1": {"hairDiffuse": "hairDiffuse"},
         "component3": {"upperDiffuse": "upperDiffuse"}, "component4": {"lowerDiffuse": "upperDiffuse"},
         "component5": {"jacketDiffuse": "jacketDiffuse"}, "component6": {"propsDiffuse": "pouchDiffuse"},
         "component7": {"eyeMask": "eyeMask"}, "component105": {"jacketDiffuse": "pouchDiffuse"},
         "component106": {"propsDiffuse": "pouchDiffuse"}}

# a role the mod has no texture for is her game texture, downloaded -- but her eyes', which the skin draws with its own
GAME_LEFT = ["eyeIris", "eyeMask", "eyeDiffuse"]

# her parts drawn with her OWN game shaders: the draw's name, her shader, her component it was read from, its culling (None:
# the slot's), and the game textures it reads besides its list: her ramp downloaded, the matcap both skins share (where the
# skin's slot holds it), the game's effect textures stashed off the skin's lower-body draw (STASHED)
OWN_SHADERS = {"component0": ("LynaeBangs", "LynaeBangs", "component0", "none", ["ramp"]),
               "component1": ("LynaeHair", "LynaeHair", "component1", "none", ["ramp"]),
               "component3": ("LynaeUpper", "LynaeUpper", "component3", "back", ["matcap", "ramp"]),
               "component4": ("LynaeLower", "LynaeLower", "component4", "back", ["glow", "flow", "noise", "ramp"]),
               "component5": ("LynaeJacket", "LynaeFilm", "component5", "back", ["ramp"]),
               "component104": ("LynaeLower", "LynaeLower", "component4", "back", ["glow", "flow", "noise", "ramp"]),
               "component105": ("LynaeFilm", "LynaeFilm", "component5", None, ["ramp"]),
               "component106": ("LynaeFilm", "LynaeFilm", "component5", None, ["ramp"])}
SHADER_READS = {"ramp": "download", "matcap": "skin", "glow": "stash", "flow": "stash", "noise": "stash"}

# DRAW REROUTES, a second section in the mod's own file: the source component, the target slot, the code map's role, the
# flag (MaterialCodes), the share of a draw's vertices on flagged texels that takes it, and whether her game code map
# stands in for a mod without one; OFF_OTHER: a reroute kept off the slot's other pass
REROUTES = {"component104": ("component4", "component3", "lowerDetail", "tights", 0.01, False),
            "component105": ("component5", "component5", "jacketDetail", "film", 0.5, False),
            "component106": ("component6", "component5", "propsDetail", "film", 0.5, True)}
OFF_OTHER = ["component104"]

# RabbitFX pinned to her routing on a part her own shader draws (RabbitFX routes by the kind of texture at ps-t0..t3)
RABBITFX = ["component0", "component1", "component3", "component4", "component5"]

# a hidden slot whose game textures the mod's sections still read: stashed off its draw (slot -> sections reading, roles)
STASHED = {"component4": (["component4", "component104"], ["glow", "flow", "noise"])}
TARGET_LABELS = {"component0": "bangs", "component1": "hair", "component2": "face", "component3": "upper body",
                 "component4": "lower body", "component5": "hip pouch", "component6": "jacket", "component7": "eyes"}

# her props' code map on the pouch, whose shader draws every material of it as foil: all but her film become its plain one
PROPS_PLAIN = ("component6", "propsDetail", "PropsDetailPlain")

# ======================================================================================= the names the rules talk about

SOURCE_OBJS = [("", c) for c in SLOTS]
SLOT_OF = {**SLOTS, **{r: v[1] for r, v in REROUTES.items()}}                        # every target section's slot...
SOURCE_OF = {c: REROUTES[c][0] if c in REROUTES else c for c in SLOT_OF}              # ...and the component it is drawn from
REROUTES_OF = {c: [r for r, v in REROUTES.items() if v[0] == c] for c in SLOTS}
NUMBER = {c: FRB.WWMIParser.slotWithPrefix(("", c), FRB.WWMINames.SlotPrefix) for c in SLOT_OF}
TARGET_OBJ = {c: (TARGET, SLOT_OF[c] + "_" + str(NUMBER[c])) if c in SAME_FILE or c in REROUTES else (TARGET, SLOT_OF[c]) for c in SLOT_OF}
TARGET_OBJS = list(TARGET_OBJ.values())

# each list line: (target section, list kind, whose draw's registers, that draw's component, its name for the role, the mod's role)
LINES = ([(c, "", who, comp, layoutRole, role) for c, (who, comp, roles) in MAIN.items()
          for role, layoutRole in (roles.items() if isinstance(roles, dict) else zip(roles, roles))]
         + [(c, "Pass0", TARGET, SLOT_OF[c], layoutRole + "@other", role) for c, roles in OTHER.items() for role, layoutRole in roles.items()])
ROLES = list(dict.fromkeys((SOURCE_OF[c], role) for c, _, _, _, _, role in LINES))
LISTS = list(dict.fromkeys((c, kind) for c, kind, *_ in LINES))
LIST_NAME = {(c, kind): N.getRemapFixName("CommandListLynae" + c[:1].upper() + c[1:] + "Textures" + kind, TARGET) for c, kind in LISTS}
LINES_NAME = {(c, kind): N.getRemapFixName("CommandListLynae" + c[:1].upper() + c[1:] + "TextureLines" + kind, TARGET) for c, kind in LISTS}
REF_NAME = {role: K.Resource + N.getModSuffixedName(role[:1].upper() + role[1:], K.RemapRef, TARGET) for role in dict.fromkeys(role for _, role in ROLES)}
DOWNLOAD = {role: N.getRemapDLResourceName(SOURCE + role[:1].upper() + role[1:]) for role in dict.fromkeys([line[-1] for line in LINES] + ["ramp"])}
TEXCOORD = K.Resource + N.getRemapFixName("TexcoordNoNaN", TARGET)
FILE_GRAPHS = [(0, "", "shaderBuffers"), (0, "", "shapeKeyFiles"), (0, "", "texcoordFile")]
GAME_FOLDER = os.path.join(tempfile.gettempdir(), "AGRemapGameTextures")    # her game textures a step reads, not the mod's


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    # the run's versions, else her newest model's (the version of her newest vb0 row) and the skin's newest (its model or its passes)
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    # the tables at the run's versions: each list line's register, where her own draws bind each role, which roles are masks,
    # her skeleton's numberings
    AT = [(c, kind, S.getTextureRegister(comp, layoutRole, FROM, required = True) if who == SOURCE else T.getTextureRegister(comp, layoutRole, TO, required = True), role)
          for c, kind, who, comp, layoutRole, role in LINES]
    SOURCE_REGS = {c: {reg: role for role in dict.fromkeys(role for d, kind, *_, role in LINES if kind == "" and SOURCE_OF[d] == c)
                       for reg in (S.getTextureRegister(c, role + "@rabbitfx", FROM), S.getTextureRegister(c, role, FROM))
                       if reg is not None} for c in SLOTS}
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
        #   callsRabbitFX: the components whose sections run RabbitFX's SetTextures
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
        FRB.GraphVarApply([ROWS], lambda rows: {("", c) for c in RABBITFX if C.rowsOf(rows, ("", c), K.Run, K.RabbitFXSetTexturesPath)}, "callsRabbitFX"),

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

        # ---- what binds each of her roles in the mod, in the order 3DMigoto runs it, each under its own `if` (Yelan's
        #      conditioned rows): what the component binds at the role's register, then the mod's override of the role's hash,
        #      whose `this` has the last word where it fires -- a resource the mod could use only (its file in the folder and,
        #      for a mask, not flat); where this file binds none, what a LINKED .ini binds on the component's draw, its file
        #      declared by the fix (relative to this .ini; the first linked file binding it)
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
            for r in (C.rowsOf(this, (TEXTURE, role), K.This) if any(t.value.strip().lower().startswith(K.TexRegPrefix) for t in C.rowsOf(rows, ("", c), K.CheckTextureOverride)) else []) + C.rowsOf(rows, ("", c), [reg for reg, ro in SOURCE_REGS[c].items() if ro == role])
            for resource in [iniFile.resourceNamed(r.value)] if resource and (path := iniFile.resourcePath(resource)) is not None and os.path.isfile(path)
            and not (role in MASKS and FRB.TexThumbprint.channelIsConstant(path, 0))]
            or ([C.Row.conditioned(REF_NAME[role], None)] if (c, role) in linked else []) for c, role in ROLES}, "bindings"),
        *[named("linkedFiles", FRB.GraphCreate((0, "ref", role), z3 = z3, sectionsOf = lambda group, role = role: [
              FRB.SectionText(z3, REF_NAME[role]).key(K.Filename, rel).build() for rel in [next((rel for (c, ro), rel in parser.parseData.variables()["linkedFiles"].items()
              if ro == role and any(r.value == REF_NAME[role] for r in parser.parseData.variables()["bindings"][(c, ro)])), None)] if rel] or None))
          for role in dict.fromkeys(role for _, role in ROLES)],

        # ---- the draws each reroute takes: of its source component, the ones with more than its share of vertices on texels
        #      of its code map carrying its flag -- the one file the mod binds the code map's role with wherever the component
        #      draws, else (a reroute that says so) her game code map, fetched as a download is (none with downloads disabled)
        FRB.GraphVarApply(["bindings", "drawnWhere", "undrawn", "draws"], lambda bindings, where, undrawn, draws: {r: next(
            (path for rows in [bindings[(c, role)]] if len({x.value for x in rows}) == 1 and C.covers(rows, where[("", c)])
             for path in [iniFile.resourcePath(rows[0].value)] if path), None) or (FRB.FileDownload(
                FRB.DownloadTools.url("WuWa", SOURCE, FRB.DownloadTools.versionFolder(S.hashes.versionOf(h, [SOURCE, role])), SOURCE, "Texture" + h, FRB.FileExt.DDS),
                FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS)).get(GAME_FOLDER)[0]
            if gameMap and ("", c) not in undrawn and draws[("", c)] and iniFile.downloadMode != FRB.DownloadMode.Disabled
            and (h := S.hashes.get([SOURCE, role], FROM, False)) is not None else None)
            for r, (c, _, role, _, _, gameMap) in REROUTES.items()}, "codeMaps"),
        FRB.GraphVarApply([], lambda: FRB.DrawUVCoverage.ofMesh(iniFile.resourcePath(K.WWMIIndexBuffer), iniFile.resourcePath(K.WWMITexcoordBuffer),
                                                                 os.path.getsize(iniFile.resourcePath(K.WWMIPositionBuffer)) // FRB.WWMIBlend.PositionStride)
                          if all(iniFile.resourcePath(b) for b in (K.WWMIIndexBuffer, K.WWMITexcoordBuffer, K.WWMIPositionBuffer)) else None, "coverage"),
        named("rerouteDraws", FRB.GraphVarApply(["coverage", "codeMaps", "undrawn", "draws"], lambda coverage, codeMaps, undrawn, draws: {
            r: [v for v in draws[("", c)] if FRB.IniParseData.drawRangeOf(v) in taken]
            for r, (c, _, role, flag, share, _) in REROUTES.items() if coverage is not None and codeMaps[r] and ("", c) not in undrawn
            for tex in [FRB.CppTextureFile(codeMaps[r])] for _ in [tex.open()] if tex.hasImage
            for codes, bit in [(tex.shaderChannel(0), S.getMaterialCode(c, role + ".flags." + flag, FROM, required = True))]
            for taken in [set(map(tuple, coverage.coveredRanges([FRB.IniParseData.drawRangeOf(v) for v in draws[("", c)]], tex.width, tex.height,
                                                               lambda x, y, codes = codes, w = tex.width, bit = bit: (codes[y * w + x] & bit) != 0, share)))]},
            "splits")),
        #   drawsOf: each target section's draws -- a reroute's, the ones it takes; its component's, the rest; drawn: those with any
        FRB.GraphVarApply(["draws", "splits"], lambda draws, splits: {c: splits.get(c, []) if c in REROUTES else
            [v for v in draws[("", c)] if not any(v in splits.get(r, []) for r in REROUTES_OF[c])] for c in SLOT_OF}, "drawsOf"),
        FRB.GraphVarApply(["drawsOf", "undrawn"], lambda drawsOf, undrawn: {("", c) for c in SLOT_OF if ("", SOURCE_OF[c]) not in undrawn and drawsOf[c]},
                          "drawn"),

        # ---- RabbitFX's routing on a part her own shader draws, per register ps-t0..t3: the tag of the one file the mod binds
        #      the role with wherever the component draws, else of her game texture (DrawPasses, TextureDescs)
        FRB.GraphVarApply(["bindings", "drawnWhere", "callsRabbitFX"], lambda bindings, where, calls: {obj: FRB.RabbitFX.routingFlags([next((tag
              for rows in [bindings.get((obj[1], role), [])] if len({x.value for x in rows}) == 1 and C.covers(rows, where[obj])
              for path in [iniFile.resourcePath(rows[0].value)] if path for tag in [FRB.RabbitFX.textureTag(path)] if tag is not None), gameTag)
            for reg in FRB.RabbitFX.Registers for role in [SOURCE_REGS[obj[1]].get(reg)]
            for gameTag in [FRB.RabbitFX.tagOf(*S.getTextureDesc(S.getDrawPass(obj[1], "main." + reg, FROM, required = True), FROM, required = True))]])
            for obj in calls}, "rabbitFXFlags"),
        named("lines", FRB.GraphVarApply([], lambda: AT, "lines")),         # each list line's register, for the fixer
    ])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    # the run's versions, else her newest model's (the version of her newest vb0 row) and the skin's newest (its model or its passes)
    z3 = iniFile.z3Ctx
    FROM, TO = iniFile.fromVersion, iniFile.toVersion       # the run's; none given: each table's newest row
    found = parser.parseData.variables()          # what the parser decided (the fixer files its own decisions here too)
    # the tables at the run's versions: the skin's slots; her game textures; what her own shaders bind; the slot a shader's
    # stashed texture is captured off
    TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    HASH = {role: h for role in DOWNLOAD if role not in GAME_LEFT for h in [S.hashes.get([SOURCE, role], FROM, False)] if h is not None}
    STASH = {reg: K.Resource + N.getRemapFixName("Stash" + str(NUMBER[slot]) + N.getRegTag(reg), TARGET)
             for slot, (_, roles) in STASHED.items() for reg in [T.getTextureRegister(slot, role, TO, required = True) for role in roles]}
    CBS = {c: S.getGameShaderBuffers(game, FROM) for c, (_, game, *_) in OWN_SHADERS.items()}
    SHADER_LINES = {c: [(S.getTextureRegister(comp, read, FROM, required = True), DOWNLOAD[read] if SHADER_READS[read] == "download"
                         else K.Ref + " " + T.getTextureRegister(SLOT_OF[c], read, TO, required = True) if SHADER_READS[read] == "skin"
                         else K.Ref + " " + STASH[T.getTextureRegister(next(s for s, (cs, _) in STASHED.items() if c in cs), read, TO, required = True)])
                        for read in reads] for c, (_, _, comp, _, reads) in OWN_SHADERS.items()}
    BLEND_FILE = next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMIBlendBuffer, K.Filename)] if r), "")
    MESH_FOLDER = posixpath.dirname(BLEND_FILE.replace("\\", "/"))
    # the WWMI runtime's values: her merged skeleton, remapped into the skin's numbering (once a frame on a latch where the mod
    # resets detection); the blend remap; each own-shader draw's list
    SKELETON = WS.Skeleton(name = lambda name: N.getRemapFixName(name, TARGET), cb4Hash = T.hashes.get([TARGET, "cb4"], TO),
        mergedSkeletonSlots = FRB.WWMIFixer.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)), remapped = True,
        latched = found["resets"], blendRemapBones = len(set(S.getVGRemap(TARGET, found["boneNumbering"], TO, required = True).remap.values())),
        blendRemapForward = N.getRemapFixName(K.WWMIBlendRemapForwardBuffer, TARGET),
        slotWindows = [(str(T.vgOffsets.get([TARGET, "", slot], TO)), str(T.vgCounts.get([TARGET, "", slot], TO))) for slot in TARGET_SLOTS])
    BLEND_REMAP = WS.BlendRemap(name = lambda name: N.getRemapFixName(name, TARGET), blendFile = N.getFixedBlendFile(BLEND_FILE, TARGET),
        remapFile = lambda which: posixpath.join(MESH_FOLDER, N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"),
        blendStride = 16, influences = 8, blendReg = K.WWMIBlendReg)
    DRAW_LIST = {(c, value): N.getRemapFixName(K.CommandList + OWN_SHADERS[c][0] + str(NUMBER[c]) + "Draw" + str(i), TARGET)
                 for c in OWN_SHADERS for i, value in enumerate(found["drawsOf"][c])}

    fixer = W(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, hiddenModObjs = None, graphGroupEdits = [
        # ---- the fix's files, each beside the mod's mesh: the shape keys in the skin's order; her shaders' constants and code;
        #      the texcoords cleaned for the skin's passes (a NaN second UV zeroed, a U past 1 folded where its triangle does
        #      not straddle a tile), only where that changes something; what the blend remap reads besides the blend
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
        FRB.GraphVarApply(["drawn"], lambda drawn: {posixpath.join(MESH_FOLDER, N.getRemapElementName("", OWN_SHADERS[c][0], TARGET) + ".hlsl"):
            S.getGameShader(OWN_SHADERS[c][1], FROM, required = True).encode("utf-8") for c in OWN_SHADERS if ("", c) in drawn}, "shaderSources"),
        FRB.GraphVarApply([], lambda: {TEXCOORD: FRB.FileAddCreate.File(
            keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)], file = posixpath.join(MESH_FOLDER, TARGET + K.Remap + "Texcoord.buf"), bytes = cleaned)
            for fmt, stride in [tuple(next((r.value.strip() for r in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, key)] if r), default)
                                      for key, default in ((K.Format, K.FormatR16G16Float), (K.Stride, "16")))]
            for cleaned in [FRB.TexcoordFile.cleanedBytes(iniFile.resourcePath(K.WWMITexcoordBuffer), int(stride), iniFile.resourcePath(K.WWMIIndexBuffer))]
            if cleaned is not None}, "texcoordFile"),
        FRB.GraphVarApply(["texcoordFile"], bool, "texcoordCleaned"),
        #   ...the vertex group row of the mod's numbering, and -- a mod from before the merged skeleton -- its components lifted
        #   into her merged skeleton (VGRemaps component -> "", at the mod's numbering)
        FRB.GraphVarApply(["merged", ROWS, "boneNumbering"], lambda merged, rows, numbering: FRB.WWMIBlend.RemapInputs(
            iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer") or "", S.getVGRemap(TARGET, numbering, TO, required = True),
            FRB.WWMIBlend.RemapFiles(*[BLEND_REMAP.remapFile(which) for which in ("VertexVG", "Forward", "Reverse")]),
            None if merged or not iniFile.resourcePath(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(iniFile.resourcePath(K.WWMIIndexBuffer),
                {NUMBER[c]: [r for row in C.rowsOf(rows, ("", c), K.DrawIndexed) for r in [FRB.IniParseData.drawRangeOf(row.value.strip())] if r is not None] for c in SLOTS},
                {NUMBER[c]: [to for _, to in sorted(S.getVGRemap(SOURCE, numbering, numbering, c, "", required = True).remap.items())] for c in SLOTS}))
            if iniFile.resourcePath(K.WWMIBlendBuffer) and iniFile.resourcePath(K.WWMIPositionBuffer) else None, "blendInputs"),
        FRB.GraphVarApply([], lambda: FRB.CustomShaderBackups(lambda reg: K.Resource + N.getRemapFixName("ShaderBackup" + N.getRegTag(reg), TARGET)), "backups"),

        # ---- per source component: its slot's merge and the blend remap after the shared list; each own draw through the
        #      list of the section that takes it (a reroute's, else its own) where that section's shader draws it
        named("textureListCalls", FRB.GraphGroupEdit([{obj: [
            FRB.RegSurroundedAdd([(K.Run, WS.mergeListName(SKELETON, NUMBER[SLOTS[obj[1]]])), (K.Run, WS.blendRemapInitList(BLEND_REMAP))],
                                 {K.Run: lambda value: value.strip().lower() == FRB.WWMINames.OverrideSharedResourcesList.lower()}, {}, False),
            FRB.RegPartEdit(FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value, c = obj[1]: next(([(K.Run, DRAW_LIST[(d, value.strip())])]
                                             for d in REROUTES_OF[c] + [c] if (d, value.strip()) in DRAW_LIST), [(key, value)]), FRB.RegAnchorAdd.Placement.Replace),
                            lambda section, obj = obj: section in found["roots"][obj])]
            for obj in SOURCE_OBJS}])),

        # ---- RabbitFX pinned to her routing after the mod's call, on a part her own shader draws (`rabbitFXFlags`)
        named("rabbitFXPin", FRB.GraphGroupEdit([{("", c): [FRB.RegAnchorAdd([K.Run], lambda key, value, c = c: [
            (key, value), (K.Run, N.getRemapFixName(K.CommandList + "RabbitFXPin" + str(NUMBER[c]), TARGET))]
            if value.strip().lower() == K.RabbitFXSetTexturesPath.lower() else None, FRB.RegAnchorAdd.Placement.Replace)] for c in RABBITFX}],
            onlyObjsIn = "callsRabbitFX")),
        *[named("rabbitFXPin", FRB.GraphCreate((0, "rabbitFXPin", c), z3 = z3, onlyWhen = "callsRabbitFX", onlyWhenKey = ("", c), sectionsOf = lambda group, c = c: [
              FRB.SectionText(z3, N.getRemapFixName(K.CommandList + "RabbitFXPin" + str(NUMBER[c]), TARGET)).open(W.passGuard(T, SLOTS[c], "main", TO))
              .keys(list(zip(FRB.RabbitFX.FlagKeys, map(str, found["rabbitFXFlags"][("", c)])))).close().build()]))
          for c in RABBITFX],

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
        #      resources and their restore list, her merged skeleton (with the stash of a hidden slot a drawn shader reads)
        #      and the blend remap
        named("fixSections", FRB.GraphCreate((0, "", "fixSections"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, N.getRemapFixName("ShaderOverridePass" + str(i), TARGET)).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(W.passOverrides(T, TO))],
            *WS.bypassSections(z3, [(reg, K.Resource + N.getRemapFixName("Bypass" + reg.capitalize(), TARGET)) for reg in found["bypassed"]],
                               WS.restoreListName(TARGET))])),
        named("skeleton", FRB.GraphCreate((0, "", "skeleton"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, name).build() for slot, (cs, _) in STASHED.items() if any(("", c) in found["drawn"] for c in cs)
              for reg, name in STASH.items() if reg in [T.getTextureRegister(slot, role, TO, required = True) for role in STASHED[slot][1]]],
            *WS.skeletonSections(z3, SKELETON, not found["merged"])])),
        named("blendRemap", FRB.GraphCreate((0, "", "blendRemap"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: WS.blendRemapSections(z3, BLEND_REMAP))),

        # ---- each target section's texture lists: its lines, in register order, each the mod's binding of the role with the
        #      last word where its component draws -- her game texture first where those do not cover every state (a role
        #      with a game texture) -- and a list running them on the passes of the slot it goes to; a list with no line is none
        FRB.GraphVarApply(["lines", "bindings", "drawnWhere"], lambda lines, bindings, drawnWhere: {(c, kind): [line
            for c2, kind2, reg, role in lines if (c2, kind2) == (c, kind) and drawnWhere[("", SOURCE_OF[c])] is not None
            for where, mod in [(drawnWhere[("", SOURCE_OF[c])], bindings[(SOURCE_OF[c], role)])]
            for line in ([C.Row.conditioned(DOWNLOAD[role], None, reg)] if role in HASH and not C.covers(mod, where) else []) + C.lastWord(mod, where, reg)]
            for c, kind in LISTS}, "listLines"),
        *[named("textureLists", FRB.GraphCreate((0, "list" + kind, c), z3 = z3, onlyWith = ("", SOURCE_OF[c]), sectionsOf = lambda group, c = c, kind = kind: [
              FRB.SectionText(z3, LIST_NAME[(c, kind)]).open(W.passGuard(T, SLOT_OF[c], "other" if kind else "main", TO)).key(K.Run, LINES_NAME[(c, kind)]).close().build(),
              C.templateOf(found["listLines"][(c, kind)], z3, LINES_NAME[(c, kind)])]
              if found["listLines"][(c, kind)] and (c not in REROUTES or ("", c) in found["drawn"]) else None))
          for c, kind in LISTS],

        # ---- each draw her own shader draws: a list running it on the slot's pass, saving and putting back what it sets, and
        #      drawing plainly elsewhere (a reroute kept off the other pass: not there); one with her own culling only where the
        #      draw has a render target (o3)
        *[named("shaderDraws", FRB.GraphCreate((0, "shader", c), z3 = z3, onlyWith = ("", SOURCE_OF[c]), sectionsOf = lambda group, c = c: [
              section for i, value in enumerate(found["drawsOf"][c])
              for offPass in [N.getRemapFixName(K.CommandList + "OffPass" + str(NUMBER[c]) + "Draw" + "_".join(map(str, FRB.IniParseData.drawRangeOf(value))), TARGET)]
              for draw in [WS.ShaderDraw(name = lambda kind, suffix, i = i: N.getRemapFixName(kind + OWN_SHADERS[c][0] + str(NUMBER[c]) + "Draw" + str(i) + suffix, TARGET),
                                         draw = value, onPlan = W.passGuard(T, SLOT_OF[c], "main", TO), onlyWith = K.WWMIColourTarget if OWN_SHADERS[c][3] else "",
                                         fallback = (K.Run, offPass) if c in OFF_OTHER else (K.DrawIndexed, value),
                                         passes = [[(K.Ps, posixpath.join(MESH_FOLDER, N.getRemapElementName("", OWN_SHADERS[c][0], TARGET) + ".hlsl")),
                                                    *[(reg, K.Resource + N.getRemapFixName(OWN_SHADERS[c][0] + N.getRegTag(reg), TARGET)) for reg in CBS[c]], *SHADER_LINES[c],
                                                    *([(K.BlendState, "disable"), (K.RasterizerStateMerge, "true"), (K.Cull, OWN_SHADERS[c][3])] if OWN_SHADERS[c][3] else [])]],
                                         assigned = [*[(reg, "") for reg in CBS[c]], *SHADER_LINES[c]])]
              for section in [*WS.shaderDrawSections(z3, draw, found["backups"]), *([FRB.SectionText(z3, offPass)
                  .open(W.passGuard(T, SLOT_OF[c], "other", TO, off = True)).key(K.DrawIndexed, value).close().build()] if c in OFF_OTHER else [])]] or None))
          for c in OWN_SHADERS],
        named("shaderBackups", FRB.GraphCreate((0, "", "shaderBackups"), z3 = z3, onlyWith = SOURCE_OBJS, sectionsOf = lambda group: [
            found["backups"].section(reg) for reg in found["backups"].registers()])),

        # ---- each list runs from its component: the texture list first thing, the other pass's after the blend remap
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "")])], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = ("list", c))) for c in MAIN if c in SLOTS],
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME[(c, "Pass0")])],
              {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)]}],
              onlyWith = ("listPass0", c))) for c in OTHER if c in SLOTS],

        # ---- the cleaned texcoords, where the clean changed anything: bound after the blend remap, in every remapped section
        named("cleanTexcoords", FRB.GraphGroupEdit([{obj: [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)],
            {K.Run: lambda value: value.strip().lower() == WS.blendRemapInitList(BLEND_REMAP).lower()}, {}, False)] for obj in SOURCE_OBJS}], onlyWhen = "texcoordCleaned")),

        # ---- the files: the cleaned texcoords; her game textures, wherever a list or a shader draw binds one; her props' code
        #      map on the pouch; her shaders' constants and code; the shape keys in the skin's order
        named("fixFiles", FRB.ResRegCollect({(0, *obj): K.WWMITexcoordReg for obj in SOURCE_OBJS}, {"texcoord": FRB.FileAddCreate(FILE_GRAPHS[2], files = "texcoordFile")},
                                            resPredicates = {(0, *obj): lambda reg, value, d: value.strip() == TEXCOORD for obj in SOURCE_OBJS})),
        *[named("declareDownloads", FRB.ResRegCollect({graph: lambda key: True for graph in [*[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "shader", c) for c in OWN_SHADERS]]},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD[role]: FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, role[:1].upper() + role[1:], FRB.FileExt.DDS),
                  url = FRB.DownloadTools.url("WuWa", SOURCE, FRB.DownloadTools.versionFolder(S.hashes.versionOf(h, [SOURCE, role])), SOURCE, "Texture" + h, FRB.FileExt.DDS))})},
              resPredicates = {graph: lambda key, value, d, role = role: value.strip() == DOWNLOAD[role]
                               for graph in [*[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "shader", c) for c in OWN_SHADERS]]}))
          for role, h in HASH.items()],
        named("texEdits", FRB.ResRegCollect({(0, "list" + kind, c): [reg for c2, kind2, reg, role in found["lines"] if (c2, kind2, role) == (c, kind, PROPS_PLAIN[1])]
                                             for c, kind in LISTS if c == PROPS_PLAIN[0]},
            {"texEdit": FRB.TexReplace((0, "", "texEdit"), FRB.TexEditor(filters = [FRB.ChannelMapFilter.codeMap(
                [code if code & S.getMaterialCode(PROPS_PLAIN[0], PROPS_PLAIN[1] + ".flags.film", FROM, required = True)
                 else (code & ~S.getMaterialCode(PROPS_PLAIN[0], PROPS_PLAIN[1] + ".material", FROM, required = True)) | T.getMaterialCode(SLOTS[PROPS_PLAIN[0]], "pouchDetail.material.plain", TO, required = True)
                 for code in range(256)])]), resSubType = PROPS_PLAIN[2])},
            resPredicates = {(0, "list" + kind, c): FRB.ResRegCollect.skipsKeywords() for c, kind in LISTS if c == PROPS_PLAIN[0]})),
        named("shaderFiles", FRB.ResRegCollect({(0, "shader", c): list(CBS[c]) for c in OWN_SHADERS}, {"shaderBuffer": FRB.FileAddCreate(FILE_GRAPHS[0], files = "shaderBuffers")},
                                               resPredicates = {(0, "shader", c): FRB.ResRegCollect.skipsKeywords() for c in OWN_SHADERS})),
        named("shaderFiles", FRB.ResRegCollect({(0, "shader", c): K.Ps for c in OWN_SHADERS}, {"shaderSource": FRB.FileRefAdd(files = "shaderSources")},
                                               resPredicates = {(0, "shader", c): FRB.ResRegCollect.skipsKeywords() for c in OWN_SHADERS})),
        named("shapeKeys", FRB.GraphGroupEdit([{("", "shapekeyOffsets"): [FRB.RegNewVals({reg: K.Resource + N.getRemapFixName(name + "Buffer", TARGET) for reg, name in (
            (K.WWMIShapeKeyOffsetReg, "ShapeKeyOffset"), (K.WWMIShapeKeyVertexIdReg, "ShapeKeyVertexId"), (K.WWMIShapeKeyVertexOffsetReg, "ShapeKeyVertexOffset"))})]}])),
        named("shapeKeys", FRB.ResRegCollect({(0, "", "shapekeyOffsets"): [K.WWMIShapeKeyOffsetReg, K.WWMIShapeKeyVertexIdReg, K.WWMIShapeKeyVertexOffsetReg]},
                                             {"shapeKeys": FRB.FileAddCreate(FILE_GRAPHS[1], files = "shapeKeyFiles")})),

        # 1. THE REMAP: each component onto its target slot (two onto one slot: another file, but SAME_FILE in the mod's own; a
        #    reroute as a second section in the mod's own); the hash-only objects onto themselves (the shape keys in the mod's
        #    own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0, *TARGET_OBJ[c], lambda name: N.getRemapFixName(name, TARGET))]
                           + [(0, *TARGET_OBJ[r], lambda name, r = r: N.getRemapFixName(name + "Reroute" + str(NUMBER[r]), TARGET)) for r in REROUTES_OF[c]]
               for c in SLOTS},
            (0, "", "boneData"): [(0, "", "boneData", lambda name: N.getRemapFixName(name, TARGET), True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", lambda name: N.getRemapFixName(name, TARGET), False)],
            (0, "", "watch"): [(0, TARGET, "watch", lambda name: N.getRemapFixName(name, TARGET))],
            **{graph: [graph + (lambda name: name, True)]
               for graph in [(0, "", "fixSections"), (0, "", "skeleton"), (0, "", "blendRemap"), (0, "", "shaderBackups"), (0, "", "texEdit"), *FILE_GRAPHS,
                             *[(0, "list" + kind, c) for c, kind in LISTS], *[(0, "shader", c) for c in OWN_SHADERS], *[(0, "download", role) for role in HASH],
                             *dict.fromkeys((0, "ref", role) for _, role in ROLES), *[(0, "rabbitFXPin", c) for c in RABBITFX]]}})),

        # ---- each reroute's section: none where it takes no draw; else its own lists and its slot's merge in place of its
        #      component's (no list where it has none), and only the draws it takes -- which its component's section drops
        *[named("reroutes", FRB.GraphFilter([(0, *TARGET_OBJ[r])], lambda owner, part, i, r = r: bool(found["splits"].get(r)), removeEmptied = True)) for r in REROUTES],
        *[named("reroutes", FRB.GraphGroupEdit([{TARGET_OBJ[r]: [FRB.RegAnchorAdd([K.Run], lambda key, value, r = r, kind = kind, has = has:
              ([(key, LIST_NAME[(r, kind)])] if has else []) if value.strip() == LIST_NAME[(REROUTES[r][0], kind)] else None, FRB.RegAnchorAdd.Placement.Replace)]}],
              **({"onlyWith": ("list" + kind, r)} if has else {"onlyWithout": ("list" + kind, r)})))
          for r in REROUTES for kind in ("", "Pass0") if (REROUTES[r][0], kind) in LIST_NAME for has in (True, False)],
        named("reroutes", FRB.GraphGroupEdit([{
            **{TARGET_OBJ[r]: [FRB.RegAnchorAdd([K.Run, K.DrawIndexed], lambda key, value, r = r:
                  [(key, WS.mergeListName(SKELETON, NUMBER[SLOT_OF[r]]))] if value.strip() == WS.mergeListName(SKELETON, NUMBER[SLOTS[REROUTES[r][0]]])
                  else [] if key.strip().lower() == K.DrawIndexed or value.strip() in {n for (d, _), n in DRAW_LIST.items() if d == REROUTES[r][0]} else None,
                  FRB.RegAnchorAdd.Placement.Replace)] for r in REROUTES},
            **{TARGET_OBJ[c]: [FRB.RegAnchorAdd([K.Run], lambda key, value, c = c: [] if value.strip() in {n for (d, _), n in DRAW_LIST.items() if d in REROUTES_OF[c]}
                                                else None, FRB.RegAnchorAdd.Placement.Replace)] for c in SLOTS if REROUTES_OF[c]}}])),

        # ---- each remapped section drops the lines that would undo the remap, and RabbitFX's (kept, and pinned, on a part her
        #      own shader draws that calls it); its numbers are its slot's
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegRemove(W.removedLines()), FRB.RegPartEdit(FRB.RegRemove(
            [*[(reg, None) for reg in FRB.RabbitFX.TextureKeys], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower()))]),
            lambda section, c = c: c not in RABBITFX or ("", c) not in found["callsRabbitFX"])] for c in SLOT_OF}], everyGroup = True)),
        named("slotValues", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegNewVals({key: str(table.get([TARGET, "", SLOT_OF[c]], TO)) for key, table in
            [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts), (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
            for c in SLOT_OF}], everyGroup = True)),

        # ---- the hashes onto the skin's, and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{obj: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)] for obj in TARGET_OBJS + [(TARGET, "watch")]},
            **{("", obj): [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound), **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound)
                                                                                 for s in ("", "_batch0", "_batch1")}}, TARGET, SOURCE, FROM, TO),
                           FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: T.getShapeKeyDispatchSize(TO, required = True) for n in "01"})]
               for obj in ["boneData", "shapekeyOffsets", "shapekeyScale"]}}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: the skin's own geometry skipped and its bones merged (by the slot's
        #      merge list too for a mod from before the merged skeleton), and what a drawn shader of hers reads stashed off it
        *[named("hideSections", FRB.GraphCreate((0, TARGET, "hide" + slot), z3 = z3, onlyWith = TARGET_OBJS,
              onlyWithout = [TARGET_OBJ[c] for c in SLOT_OF if SLOT_OF[c] == slot], sectionsOf = lambda group, n = n, slot = slot: [WS.hideSection(z3, WS.Hide(
                  name = K.TextureOverride + TARGET + slot[:1].upper() + slot[1:] + K.Remap + "Hide",
                  comment = "; nothing of the mod is drawn through " + TARGET + "'s " + TARGET_LABELS[slot] + " slot: the skin's own geometry is skipped and its bones still merged",
                  vb0Hash = T.hashes.get([TARGET, K.Vb0], TO), indexOffset = str(T.indices.get([TARGET, "", slot], TO)), indexCount = str(T.indexCounts.get([TARGET, "", slot], TO)),
                  vgOffset = str(T.vgOffsets.get([TARGET, "", slot], TO)), vgCount = str(T.vgCounts.get([TARGET, "", slot], TO)), slot = str(n),
                  legacyMergeList = "" if found["merged"] else WS.mergeListName(SKELETON, n), gameBones = WS.gameBones(SKELETON), mergeWindowList = N.getRemapFixName(FRB.WWMINames.MergeWindowList, TARGET),
                  mergeSkeletonList = N.getRemapFixName(FRB.WWMINames.MergeSkeletonList, TARGET),
                  stashed = [(STASH[reg], K.Ref + " " + reg) for reg in [T.getTextureRegister(slot, role, TO, required = True) for role in STASHED[slot][1]]]
                            if slot in STASHED and any(("", c) in found["drawn"] for c in STASHED[slot][0]) else []))]))
          for n, slot in enumerate(TARGET_SLOTS)],

        # ---- the frame's skeleton remap, latched on $object_detected where the mod's [Present] resets it: before each drawing
        #      section's `$object_detected = 1`
        named("latch", FRB.GraphGroupEdit([{obj: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(K.WWMIObjectDetected + " == 0")
                                                  .key(K.Run, N.getRemapFixName(K.CommandList + "RemapMergedSkeleton", TARGET)).close().build(),
                                                  FRB.RegIfTemplateAdd.Position.BeforeTopKey, K.WWMIObjectDetected, value = "1")]
                                            for obj in TARGET_OBJS + [(TARGET, "hide" + slot) for slot in TARGET_SLOTS]}], everyGroup = True, onlyWhen = "resets")),

        # ---- the blend, through her vertex group row onto the skin's, in the remap's local ids, in every file -- the blend remap's
        #      three buffers written beside it from `blendInputs`
        named("blend", FRB.ResRegCollect({(0, *obj): K.WWMIBlendReg for obj in TARGET_OBJS},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = S.getVGRemap(TARGET, FRB.Version.parse(S.getSkeletonNumberings(FROM)[-1].version), TO, required = True),
                                              elements = lambda srcPath: FRB.BlendFile.byteElements(8), remapInputs = "blendInputs")},
            resPredicates = {(0, *obj): FRB.ResRegCollect.skipsKeywords() for obj in TARGET_OBJS}, everyGroup = True)),
        named("blend", FRB.GraphGroupRemap({(0, "", "blend"): [(0, "", "blend", lambda name: name, True)]})),
        named("rebind", FRB.GraphGroupEdit([{obj: [FRB.RegPartEdit(FRB.RegNewVals({K.WWMIBlendReg: N.getRemapBlendResourceName("", TARGET) + "Buffer"}),
            lambda section: section.lower().startswith(FRB.WWMINames.OverrideSharedResourcesList.lower()))] for obj in TARGET_OBJS}], everyGroup = True)),

        # ---- the parser's texture graphs are not written; and nothing of Lynae found means nothing is written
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
