#
# ===== lynaeList =====
#
# Lynae -> LynaePeppermint at WuWa, from the API alone, in the shape of keqingList.py (AI Agent Help/Design/
# RemapFixerShape.md): the parser is a MigotoParser with a classifier and ONE list of edits, the fixer a MigotoFixer with
# ONE list of edits around ONE GraphGroupRemap. Every rule is a visible step, written out where it runs: a DECISION is a
# named GraphVarApply (its inputs, the rule, the variable it files), an EDIT builds library edits that read those
# variables. Nothing of hers is hardcoded: every register, pass, hash, index, shader, shape-key order, skeleton numbering,
# vertex group map, code field and texture description is read from the versioned asset tables at the RUN's versions.
#
#   * each of her components onto the skin's slot SLOTS names (two onto one slot: the second in the mod's own file)
#   * the draws of a component whose texels carry a code-map flag REROUTED through another slot (DrawUVCoverage)
#   * her parts drawn with her OWN game pixel shaders (OWN_SHADERS), the skeleton merged and remapped past 256 bones
#   * each texture list bound on the skin's passes, a toggle the mod writes carried as a copy, a missing role downloaded
#   * the shape keys in the skin's order, the blend through her vertex group row in WWMI's blend-remap space
#
# STAND-INS for API not yet there (the approved additions, numbered as proposed) are marked `# API n:` where they sit:
#   1 WWMISectionClassifier.buildDefaultClassifier   (the prototype class in wwmiSectionClassifier.py)
#   2 GraphCollect(..., linked = True)                (a second parser over each linked .ini)
#   3 ModType.getSkeletonNumberings(version)          (built here from the VGRemaps self-rows)
#   4 FileAddCreate(files = <variable>)               (a step sets the edit's `files`)
#   5 VGRemapBlendReplace(..., remapInputs)           (a fixFunc and the inputs a step records)
#   6 ModType.getGameShaderRegisters(name, version)   (read off the GameShaders table's rows)
#
#   py -3 lynaeList.py <mod folder> [--fromVersion X] [--version Y] [--download normal]
#   (Tools/Misc/Diagnostics/listAB.py compares it with the compiled fix)
#

import argparse
import functools
import os
import struct
import sys
import tempfile
import types

if __name__ == "__main__":
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "Anime Game Remap (for all users)", "api", "src", "py"))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import FixRaidenBoss2 as FRB                                 # noqa: E402
from wwmiSectionClassifier import WWMISectionClassifier     # noqa: E402   API 1

K, N, C, V = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect, FRB.Version.parse
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
ROWS, SECTION_ROWS, DECLARED, THIS = FRB.IniParseRows.Objs, FRB.IniParseRows.Sections, FRB.IniParseRows.Declared, "this"
TEXTURE = FRB.IniGraphModObjKeywords.Texture

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Lynae", "LynaePeppermint"

# each source component's target slot; SAME_FILE: drawn as a second section on its slot, in the mod's own file
SLOTS = {"component0": "component0", "component1": "component1", "component2": "component2", "component3": "component3",
         "component4": "component3", "component5": "component6", "component6": "component5", "component7": "component7"}
SAME_FILE = ["component4"]

# each target section's texture list: the draw whose REGISTERS it is bound in -- the target slot's, or (a part her own
# shader draws, OWN_SHADERS) her own component's -- and each role of the mod's under that draw's name for it
MAIN = {"component0": (SOURCE, "component0", {"bangsMask": "bangsMask", "bangsDiffuse": "bangsDiffuse", "hairShadeRamp": "hairShadeRamp",
                                              "bangsStrand": "bangsStrand"}),
        "component1": (SOURCE, "component1", {"hairMask": "hairMask", "hairDiffuse": "hairDiffuse", "hairRamp": "hairRamp",
                                              "hairShadeRamp": "hairShadeRamp", "hairStrand": "hairStrand"}),
        "component2": (TARGET, "component2", {"faceDiffuse": "faceDiffuse"}),
        "component3": (SOURCE, "component3", {"upperNormal": "upperNormal", "upperMask": "upperMask", "upperDetail": "upperDetail",
                                              "upperDiffuse": "upperDiffuse"}),
        "component4": (SOURCE, "component4", {"lowerNormal": "lowerNormal", "lowerMask": "lowerMask", "lowerDetail": "lowerDetail",
                                              "lowerDiffuse": "lowerDiffuse", "filmFoil": "filmFoil", "lowerSheer": "lowerSheer"}),
        "component5": (SOURCE, "component5", {"jacketNormal": "jacketNormal", "jacketMask": "jacketMask", "jacketDetail": "jacketDetail",
                                              "jacketDiffuse": "jacketDiffuse", "filmFoil": "filmFoil"}),
        # her props on the skin's hip pouch, her foil where the pouch reads its own
        "component6": (TARGET, "component5", {"propsNormal": "pouchNormal", "propsMask": "pouchMask", "propsDetail": "pouchDetail",
                                              "propsDiffuse": "pouchDiffuse", "filmFoil": "pouchFoil"}),
        "component7": (TARGET, "component7", {"eyeIris": "eyeIris", "eyeMask": "eyeMask", "eyeDiffuse": "eyeDiffuse"}),
        # the reroutes (REROUTES): her tights as her lower body; her jacket's and props' film by her film shader (her jacket's)
        "component104": (SOURCE, "component4", {"lowerNormal": "lowerNormal", "lowerMask": "lowerMask", "lowerDetail": "lowerDetail",
                                                "lowerDiffuse": "lowerDiffuse", "filmFoil": "filmFoil", "lowerSheer": "lowerSheer"}),
        "component105": (SOURCE, "component5", {"jacketNormal": "jacketNormal", "jacketMask": "jacketMask", "jacketDetail": "jacketDetail",
                                                "jacketDiffuse": "jacketDiffuse", "filmFoil": "filmFoil"}),
        "component106": (SOURCE, "component5", {"propsNormal": "jacketNormal", "propsMask": "jacketMask", "propsDetail": "jacketDetail",
                                                "propsDiffuse": "jacketDiffuse", "filmFoil": "filmFoil"})}

# ...and its list for the slot's OTHER pass (an outline, the eye's second pass), run right before its draw: each role
# under the TARGET slot's name for it
OTHER = {"component0": {"bangsDiffuse": "bangsDiffuse"}, "component1": {"hairDiffuse": "hairDiffuse"},
         "component3": {"upperDiffuse": "upperDiffuse"}, "component4": {"lowerDiffuse": "upperDiffuse"},
         "component5": {"jacketDiffuse": "jacketDiffuse"}, "component6": {"propsDiffuse": "pouchDiffuse"},
         "component7": {"eyeMask": "eyeMask"}, "component105": {"jacketDiffuse": "pouchDiffuse"},
         "component106": {"propsDiffuse": "pouchDiffuse"}}

# a role the mod has no texture for: Lynae's own game texture, downloaded -- but her eyes', which the skin's eye slot
# draws with its own
GAME_LEFT = ["eyeIris", "eyeMask", "eyeDiffuse"]

# her parts drawn with her OWN game pixel shaders: per target section, the draw's name, her game shader, the component of
# hers whose draw it is, its culling (None: the slot's own state), and the game textures it reads besides its list
OWN_SHADERS = {"component0": ("LynaeBangs", "LynaeBangs", "component0", "none", ["ramp"]),
               "component1": ("LynaeHair", "LynaeHair", "component1", "none", ["ramp"]),
               "component3": ("LynaeUpper", "LynaeUpper", "component3", "back", ["matcap", "ramp"]),
               "component4": ("LynaeLower", "LynaeLower", "component4", "back", ["glow", "flow", "noise", "ramp"]),
               "component5": ("LynaeJacket", "LynaeFilm", "component5", "back", ["ramp"]),
               "component104": ("LynaeLower", "LynaeLower", "component4", "back", ["glow", "flow", "noise", "ramp"]),
               "component105": ("LynaeFilm", "LynaeFilm", "component5", None, ["ramp"]),
               "component106": ("LynaeFilm", "LynaeFilm", "component5", None, ["ramp"])}
# ...each read supplied as: her ramp downloaded; the matcap both skins share, where the skin's slot holds it; the game's
# effect textures (glow, flow, noise), stashed off the skin's lower-body draw (STASHED)
SHADER_READS = {"ramp": "download", "matcap": "skin", "glow": "stash", "flow": "stash", "noise": "stash"}

# DRAW REROUTES: the draws of a component whose texels carry a flag of its code map go through another plan, as a second
# section in the mod's own file. Per reroute: its source component, its target slot, the code map's role, the flag (its
# bits from MaterialCodes), the share of a draw's vertices on flagged texels that takes it, and whether her own game code
# map stands in for a mod with no code map of its own
REROUTES = {"component104": ("component4", "component3", "lowerDetail", "tights", 0.01, False),
            "component105": ("component5", "component5", "jacketDetail", "film", 0.5, False),
            "component106": ("component6", "component5", "propsDetail", "film", 0.5, True)}
OFF_OTHER = ["component104"]                                            # a reroute kept off the slot's other pass

# RabbitFX pinned to her routing on a part her own shader draws (RabbitFX routes by the kind of texture at ps-t0..t3)
RABBITFX = ["component0", "component1", "component3", "component4", "component5"]

# a hidden target slot whose shader the mod's sections still need: the game textures stashed off its draw
STASHED = {"component4": (["component4", "component104"], ["glow", "flow", "noise"])}   # hidden slot -> (sections reading it, roles)
TARGET_LABELS = {"component0": "bangs", "component1": "hair", "component2": "face", "component3": "upper body",
                 "component4": "lower body", "component5": "hip pouch", "component6": "jacket", "component7": "eyes"}

# her props go onto the skin's hip pouch, whose shader draws every material her props' code map uses as its foil: all but
# her film become its plain material -- the fields and codes read from MaterialCodes
TEX_EDITS = {("component6", "propsDetail"): ("PropsDetailPlain", lambda FROM, TO: FRB.ChannelMapFilter.codeMap(
    [code if code & need(S.getMaterialCode("component6", "propsDetail.flags.film", FROM), "Lynae's props film flag")
     else (code & ~need(S.getMaterialCode("component6", "propsDetail.material", FROM), "Lynae's props material field"))
     | need(T.getMaterialCode("component5", "pouchDetail.material.plain", TO), "the pouch's plain material")
     for code in range(256)]))}

# the WWMI runtime's own: the bone-data buffers the fix merges and remaps, the shape-key buffers it reorders, the lines a
# remapped section drops (her blend remap and skeleton merge, RabbitFX's), the mod's lists around a draw
CBS = [(K.WWMIBoneDataCb, "MergedSkeleton", "RemappedSkeleton"), (K.WWMIExtraBoneDataCb, "ExtraMergedSkeleton", "ExtraRemappedSkeleton")]
SHAPE_KEYS = [("ShapeKeyVertexId", "DXGI_FORMAT_R32_UINT", "4"), ("ShapeKeyVertexOffset", "DXGI_FORMAT_R16_FLOAT", "2"),
              ("ShapeKeyOffset", "DXGI_FORMAT_R32G32B32A32_UINT", "16")]
REMOVED = [(K.WWMIBlendBufferOverride, "ref"), ("ResourceMergedSkeletonOverride", "ref"), ("ResourceExtraMergedSkeletonOverride", "ref"),
           (K.Run, "commandlistmergeskeleton"), ("CheckTextureOverride", K.WWMIExtraBoneDataCb),
           ("CheckTextureOverride", K.WWMIBoneDataCb), (K.WWMIExtraBoneDataCb, "resourceextramergedskeleton"), (K.WWMIBoneDataCb, "resourcemergedskeleton"),
           (K.WWMIExtraBoneDataCb, "resourcemergedskeleton")]
RABBITFX_LINES = ["Resource\\RabbitFX\\Diffuse", "Resource\\RabbitFX\\Lightmap", "Resource\\RabbitFX\\Normalmap",
                  "Resource\\RabbitFX\\Materialmap", "Resource\\RabbitFX\\Cutoutmap", "Resource\\RabbitFX\\Specialmap"]
BYPASSABLE = [K.Ib] + ["vb" + str(n) for n in range(1, 10)]          # vb0 the mod parks itself
SHARED, CLEANUP = "CommandListOverrideSharedResources", "CommandListCleanupSharedResources"
NOT_TOGGLES = [K.WWMIObjectDetected, K.WWMIObjectDetected + "==1"]     # conditions every section of a WWMI mod sits under
SECTION_GUARDS = NOT_TOGGLES + [K.WWMIModEnabled.lower(), "resourcemergedskeleton!==null"]   # ...and a component's draw
REGION_ROLES = ["bangsMask", "faceMask", "hairMask", "jacketMask", "lowerMask", "propsMask", "upperMask"]   # masks: a flat one marks nothing

# ============================================================================================ what the data implies

S, T = FRB.ModTypes[SOURCE].value, FRB.ModTypes[TARGET].value
SLOT_NUM = lambda name: FRB.WWMIParserConfig.slotWithPrefix(("", name), FRB.WWMINames.SlotPrefix)   # a slot's number
RENAME = lambda name: N.getRemapFixName(name, TARGET)
CAPITAL = lambda role: role[:1].upper() + role[1:]
SRC = lambda c: REROUTES[c][0] if c in REROUTES else c                  # the source component a target section is drawn from
SLOT_OF = {**SLOTS, **{r: v[1] for r, v in REROUTES.items()}}           # every target section's slot
TARGET_OBJ = {c: (TARGET, slot + "_" + str(SLOT_NUM(c))) if c in SAME_FILE or c in REROUTES else (TARGET, slot) for c, slot in SLOT_OF.items()}
REROUTES_OF = lambda c: [r for r, v in REROUTES.items() if v[0] == c]
SOURCES = [("", c) for c in SLOTS]

# the names the fix writes
DOWNLOAD = lambda role: N.getRemapDLResourceName(SOURCE + CAPITAL(role))
GAME = lambda role: N.getRemapDLResourceName(SOURCE + CAPITAL(role) + "Game")          # ...as a toggle's default
STASH = lambda reg: K.Resource + RENAME("Stash4" + N.getRegTag(reg))
BACKUP = lambda reg: K.Resource + RENAME("ShaderBackup" + N.getRegTag(reg))
PIN = lambda c: RENAME(K.CommandList + "RabbitFXPin" + str(SLOT_NUM(c)))
SK = lambda name: K.Resource + RENAME(name)
MERGE = lambda slot: RENAME(K.CommandList + "MergeSlot" + str(SLOT_NUM(slot)))
BLEND_REMAP_LIST = RENAME(K.CommandList + "BlendRemap")
LIST_NAME = lambda c, kind = "": RENAME("CommandListLynae" + CAPITAL(c) + "Textures" + kind)
REF_NAME = lambda role: K.Resource + N.getModSuffixedName(CAPITAL(role), K.RemapRef, TARGET)
REROUTE_RENAME = lambda r: (lambda name: RENAME(name + "Reroute" + str(SLOT_NUM(r))))
TEXCOORD = K.Resource + RENAME("TexcoordNoNaN")       # the cleaned copy of the mod's texcoords

# the graphs, by id
ROLE = lambda c, role: (0, "role", c + ":" + role)                     # the mod's resource for a component's role
REF = lambda role: (0, "ref", role)                                     # a resource the fix declares for a linked .ini's file
GLOBAL = (0, "global", "")                                              # the whole file, while the parser reads it
LIST = lambda c, kind = "": (0, "list" + kind, c)                       # a target section's texture list
STAND_IN = lambda c, role: (0, "standIn", c + ":" + role)
SHADER = lambda c: (0, "shader", c)
PIN_GRAPH = lambda c: (0, "rabbitFXPin", c)
FIX_SECTIONS, SKELETON, BLEND_REMAP = (0, "", "fixSections"), (0, "", "skeleton"), (0, "", "blendRemap")
RESETS, CLEANED = (0, "", "resetsDetected"), (0, "", "texcoordCleaned")

GAME_FOLDER = os.path.join(tempfile.gettempdir(), "AGRemapGameTextures")    # her game textures a step reads, not the mod's


def need(value, what):
    """A table row the list cannot do without: missing, the list says which rather than writing a wrong section"""
    if value is None:
        raise LookupError("no asset table row for " + what)
    return value


# ======================================================================= the tables, at a run's versions (read, not decided)

def tables(FROM, TO):
    """What the asset tables say at a run's versions -- FROM her mods', TO the skin's"""
    regOf = lambda who, comp, role: need((S.getTextureRegister(comp, role, FROM) if who == SOURCE else T.getTextureRegister(comp, role, TO)),
                                         who + " " + comp + " " + role)
    t = types.SimpleNamespace(FROM = FROM, TO = TO)

    # each texture list's registers: MAIN's layouts, OTHER's on its slot's other pass (<role>@other)
    t.TEXTURES = {c: {regOf(who, comp, layoutRole): role for role, layoutRole in roles.items()} for c, (who, comp, roles) in MAIN.items()}
    t.PASS0 = {c: {regOf(TARGET, SLOT_OF[c], role + "@other"): srcRole for srcRole, role in roles.items()} for c, roles in OTHER.items()}
    t.LISTS = [(c, "", lines) for c, lines in t.TEXTURES.items()] + [(c, "Pass0", lines) for c, lines in t.PASS0.items()]
    t.ALL_LINES = [(c, kind, reg, role) for c, kind, lines in t.LISTS for reg, role in lines.items()]
    t.ROLES = list(dict.fromkeys((SRC(c), role) for c, lines in list(t.TEXTURES.items()) + list(t.PASS0.items()) for role in lines.values()))

    # the skin's slots and each one's passes, by their vertex shaders' tags (DrawPasses): a list binds only on its slot's passes
    t.TARGET_SLOTS = [FRB.WWMINames.SlotPrefix + str(n) for n in range(T.getComponentCount(FRB.WWMINames.SlotPrefix, TO))]
    t.SKELETON_SLOTS = str(FRB.WWMIFixerConfig.mergedSkeletonSlotsFor(T.getMergedBoneCount(FRB.WWMINames.SlotPrefix, TO)))
    passNames = lambda slot, kind: list(T.getDrawPassNames(slot, kind, TO))
    shadersOf = lambda slot, kind: [vs for name in passNames(slot, kind) for vs in T.getDrawPassShaders(slot, name, TO)]
    tagsOf = lambda slot, kind: [tag for name in passNames(slot, kind) for tag in T.getDrawPassTags(slot, name, TO)]
    t.PASSES = {vs: tag for kind in ("main", "other") for slot in t.TARGET_SLOTS for vs, tag in zip(shadersOf(slot, kind), tagsOf(slot, kind))}
    t.GUARDS = {slot: " || ".join("vs == " + tag for tag in dict.fromkeys(tagsOf(slot, "main"))) for slot in t.TARGET_SLOTS}
    t.PASS0_GUARDS = {slot: " || ".join("vs == " + tag for tag in dict.fromkeys(tagsOf(slot, "other"))) for slot in t.TARGET_SLOTS if tagsOf(slot, "other")}
    t.OFF_PASSES = {c: " && ".join("vs != " + tag for tag in dict.fromkeys(tagsOf(SLOT_OF[c], "other"))) for c in OFF_OTHER}

    # her game textures (Hashes), each downloaded from the folder of its row's version
    roles = dict.fromkeys([role for _, _, rs in MAIN.values() for role in rs] + [role for rs in OTHER.values() for role in rs]
                          + [read for *_, reads in OWN_SHADERS.values() for read in reads if read == "ramp"])
    t.DOWNLOADS = {role: textureHash for role in sorted(roles) if role not in GAME_LEFT for textureHash in [S.hashes.get([SOURCE, role], FROM, False)]
                   if textureHash is not None}
    t.FOLDER = lambda role: FRB.DownloadTools.versionFolder(S.hashes.versionOf(t.DOWNLOADS[role], [SOURCE, role]))
    t.URL = lambda role: FRB.DownloadTools.url("WuWa", SOURCE, t.FOLDER(role), SOURCE, "Texture" + t.DOWNLOADS[role], FRB.FileExt.DDS)

    # her own shaders (GameShaders): each draw's lines, its code and its constants
    t.STASH_REGS = {slot: [regOf(TARGET, slot, role) for role in roles] for slot, (_, roles) in STASHED.items()}
    supply = {"download": lambda c, role: DOWNLOAD(role),
              "skin": lambda c, role: K.Ref + " " + regOf(TARGET, SLOT_OF[c], role),
              "stash": lambda c, role: K.Ref + " " + STASH(next(regOf(TARGET, slot, role) for slot, (sections, _) in STASHED.items() if c in sections))}
    t.SHADERS = {c: (name, [(regOf(SOURCE, comp, read), supply[SHADER_READS[read]](c, read)) for read in shaderReads], cull, game)
                 for c, (name, game, comp, cull, shaderReads) in OWN_SHADERS.items()}
    t.SHADER_CODE = {c: need(S.getGameShader(game, FROM), game) for c, (*_, game) in t.SHADERS.items()}
    # API 6: a shader's constant-buffer register, read off its GameShaders rows ("<shader>.<register>", one each)
    t.CB_REG = {c: need(next(iter(sorted({rowType[len(game) + 1:] for names in S.gameShaders.repo.toNestedDict().values()
                                          for rowType in names.get(SOURCE, {}).get("", {}) if rowType.startswith(game + ".")})), None), game + "'s constants")
                for c, (*_, game) in t.SHADERS.items()}
    t.SHADER_CB4 = {c: list(need(S.getGameShaderBuffer(game, t.CB_REG[c], FROM), game + "." + t.CB_REG[c])) for c, (*_, game) in t.SHADERS.items()}
    t.CB4 = lambda c: K.Resource + RENAME(t.SHADERS[c][0] + N.getRegTag(t.CB_REG[c]))

    # where her own draws bind each role, as her mods write it (her register layout, and RabbitFX's keys)
    t.SOURCE_REGISTERS = {c: {reg: role for role in dict.fromkeys(role for d, (_, _, rs) in MAIN.items() if SRC(d) == c for role in rs)
                              for reg in (S.getTextureRegister(c, role + "@rabbitfx", FROM), S.getTextureRegister(c, role, FROM)) if reg is not None}
                          for c in SLOTS}
    t.RABBITFX_GAME_TAGS = {c: [FRB.RabbitFX.tagOf(*need(S.getTextureDesc(bound, FROM), SOURCE + " texture " + bound))
                                for reg in FRB.RabbitFX.Registers for bound in [need(S.getDrawPass(c, "main." + reg, FROM), SOURCE + " " + c + " main." + reg)]]
                            for c in RABBITFX}

    # API 3: her skeleton's numberings, one per model of hers (her vb0's versions), each onto the newest (VGRemaps self-rows)
    t.VB0 = {value.lower(): version for version, names in S.hashes.repo.toNestedDict().items() for kind, value in names.get(SOURCE, {}).items()
             if kind == K.Vb0}
    t.VERSIONS = sorted(set(t.VB0.values()), key = V)
    t.REFERENCE = t.VERSIONS[-1]
    t.NUMBERINGS = [FRB.SkeletonNumberingProbe.Numbering(version, {k: v for k, v in need(S.getVGRemap(SOURCE, V(version), V(t.REFERENCE)),
                                                                                         SOURCE + " " + version + " numbering").remap.items() if k != v})
                    for version in t.VERSIONS]
    t.CENTROIDS = S.getBoneCentroids(V(t.REFERENCE))
    # her components' vertex groups in her merged skeleton at a version (VGRemaps, component -> "")
    t.VG_MAPS = lambda version: {SLOT_NUM(c): [row.remap[i] for i in range(len(row.remap))]
                                 for c in SLOTS for row in [need(S.getVGRemap(SOURCE, V(version), V(version), c, ""), SOURCE + " " + c + " vg_map at " + version)]}
    t.VG_ROW = lambda version: S.getVGRemap(TARGET, V(version), TO)       # the vertex group row from a numbering
    t.SHAPE_KEY_ORDER = list(need(S.getShapeKeyRemap(TARGET, FROM, TO), "the shape-key order"))
    t.DISPATCH = need(T.getShapeKeyDispatchSize(TO), "the shape-key dispatch size")

    t.TOGGLE = lambda c, reg, role: (0, "toggle", role + ":" + reg + (":raw" if c in t.SHADERS else ""))
    t.TOGGLES = list(dict.fromkeys(t.TOGGLE(c, reg, role) for c, kind, reg, role in t.ALL_LINES))
    t.CLASSIFIER = lambda: WWMISectionClassifier(S, FROM, list(SLOTS), [role for _, role in t.ROLES],   # API 1
                                                 {"cb4": "boneData", "shapekey_offsets": "shapekeyOffsets", "shapekey_scale": "shapekeyScale"},
                                                 [SOURCE, TARGET])
    return t


TABLES = {}


def at(iniFile):
    """The tables at an .ini's run's versions: the ones the run was asked for, else her and the skin's newest"""
    FROM = iniFile.fromVersion or S.hashes.versionOf(S.hashes.get([SOURCE, K.Vb0], None, False), [SOURCE, K.Vb0])
    TO = iniFile.toVersion or FRB.WWMIFixerConfig.newestVersionOf(T)
    key = (FROM.toString(), TO.toString())
    if key not in TABLES:
        TABLES[key] = tables(FROM, TO)
    return TABLES[key]


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId, linked = False):
    t = at(iniFile)
    z3, FROM = iniFile.z3Ctx, t.FROM
    classifier = t.CLASSIFIER()
    LINKED_PARSE = [   # API 2: what is read of a linked .ini: its declarations, and every key of each component
        named("global", FRB.GraphCreate(GLOBAL, z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({GLOBAL: [K.Filename]}, into = DECLARED)),
        named("global", FRB.GraphRemove([GLOBAL])),
        named("collect", C({(0, "", c): lambda key: True for c in SLOTS}, into = ROWS))]

    parser = FRB.MigotoParser(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
                              keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount},
                              commandEdits = LINKED_PARSE if linked else [
        # ---- what the mod writes: every declaration and every key of the file, each component's keys with their `if`
        named("global", FRB.GraphCreate(GLOBAL, z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("collect", C({GLOBAL: [K.Filename, K.Type, K.Format, K.Stride]}, into = DECLARED)),
        named("collect", C({GLOBAL: lambda key: True}, into = SECTION_ROWS)),
        named("global", FRB.GraphRemove([GLOBAL])),
        named("collect", C({(0, "", c): lambda key: True for c in SLOTS}, into = ROWS, withConditions = True)),

        # ---- facts off the .ini
        # a mod from before WWMI's merged skeleton (no vg_offset) names each component's OWN bones
        named("merged", FRB.GraphVarApply([ROWS], lambda rows: any(r.key.strip().lower() == K.WWMIVgOffset.lower() for r in rows), "merged")),
        # a component DRAWS when a line it reaches draws, or runs a list this file does not hold (a library's)
        named("drawing", FRB.GraphVarApply([ROWS], lambda rows: [c for c in SLOTS if any(tuple(r.graphId[1:]) == ("", c) and (
            r.key.strip().lower() == K.DrawIndexed or (r.key.strip().lower() == K.Run and iniFile.getSection(r.value.strip()) is None
                                                       and "\\wwmiv1\\" not in r.value.lower())) for r in rows)], "drawing")),
        named("skipping", FRB.GraphVarApply([ROWS], lambda rows: [c for c in SLOTS if any(
            tuple(r.graphId[1:]) == ("", c) and r.key.strip().lower() == K.Handling and r.value.strip().lower() == K.Skip for r in rows)], "skipping")),
        # ...one that draws nothing and skips the game's draw is UNDRAWN -- unless every component looks so
        named("kept", FRB.GraphVarApply(["drawing", "skipping"], lambda drawing, skipping:
            [c for c in SLOTS if c in drawing or c not in skipping or not drawing], "kept")),
        # a component's draws: the ones in its own sections (not in a list they call), in order of (index count, first index)
        named("draws", FRB.GraphVarApply([ROWS], lambda rows: {c: sorted(dict.fromkeys(
            r.value.strip() for r in rows if tuple(r.graphId[1:]) == ("", c) and r.key.strip().lower() == K.DrawIndexed and r.section == r.rootSection),
            key = FRB.IniParseData.drawRangeOf) for c in SLOTS}, "draws")),
        named("roots", FRB.GraphVarApply([ROWS], lambda rows: {c: {r.rootSection for r in rows if tuple(r.graphId[1:]) == ("", c)} for c in SLOTS}, "roots")),
        # a register a component binds as a TOGGLE: several resources, each under one condition of the mod's
        named("regToggles", FRB.GraphVarApply([ROWS], lambda rows: {
            (c, reg): bound for c, regs in t.SOURCE_REGISTERS.items() for reg in regs
            for bound in [[r for r in rows if tuple(r.graphId[1:]) == ("", c) and N.sameKey(r.key, reg) and iniFile.resourceNamed(r.value)]]
            for toggles in [[[g for g in r.guards if g.replace(" ", "").lower() not in SECTION_GUARDS] for r in bound]]
            if bound and all(len(conditions) == 1 for conditions in toggles) and len({r.value.strip().lower() for r in bound}) > 1}, "regToggles")),
        # the buffers the mod's shared list rebinds
        named("bypassed", FRB.GraphVarApply([ROWS], lambda rows: [reg for reg in BYPASSABLE if any(
            r.section.lower() == SHARED.lower() and r.key.strip().lower() == reg for r in rows)], "bypassed")),
        # the mod's [Present] resets $object_detected (the skeleton remap then runs once a frame on it)
        named("resets", FRB.GraphVarApply([SECTION_ROWS], lambda rows: any(
            r.section == "Present" and r.key.strip().lower() == "post " + K.WWMIObjectDetected and r.value.strip() == "0" for r in rows), "resets")),
        # a component's sections run RabbitFX's SetTextures (directly or through a list they call)
        named("callsRabbitFX", FRB.GraphVarApply([ROWS], lambda rows: [c for c in RABBITFX if any(
            tuple(r.graphId[1:]) == ("", c) and r.key.strip().lower() == K.Run and r.value.strip().lower() == K.RabbitFXSetTexturesPath.lower()
            for r in rows)], "callsRabbitFX")),

        # a section that only WATCHES the source's vb0 is the fix's only in a file that draws none of her components
        named("watch", FRB.GraphFilter([(0, "", "watch")], lambda owner, part, i: not parser.parseData.collected(ROWS), removeEmptied = True)),
        named("collect", C({(0, TEXTURE, role): [K.Hash, K.This] for _, role in t.ROLES}, into = THIS, withConditions = True)),
        # the mod's override of a role's hash binds under a toggle; and one `this` toggles it
        named("toggled", FRB.GraphVarApply([THIS], lambda rows: [role for _, role in t.ROLES if any(
            any(g.replace(" ", "").lower() not in NOT_TOGGLES for g in r.guards)
            for r in rows if r.graphId[1:] == (TEXTURE, role) and r.key.strip().lower() == K.This)], "toggled")),
        named("single", FRB.GraphVarApply([THIS], lambda rows: [role for _, role in t.ROLES
            if len([r for r in rows if r.graphId[1:] == (TEXTURE, role) and r.key.strip().lower() == K.This]) == 1], "single")),
        # a resource the mod could use for a role: one whose file the folder holds -- and, for a mask, not a flat one
        named("usable", FRB.GraphVarApply([THIS, ROWS], lambda this, rows: [
            (resource, role) for resource, role in dict.fromkeys(
                [(iniFile.resourceNamed(r.value), r.graphId[2]) for r in this if r.key.strip().lower() == K.This]
                + [(iniFile.resourceNamed(r.value), role) for r in rows for c, regs in t.SOURCE_REGISTERS.items() if tuple(r.graphId[1:]) == ("", c)
                   for reg, role in regs.items() if N.sameKey(r.key, reg)])
            if resource for path in [iniFile.resourcePath(resource)] if path is not None and os.path.isfile(path)
            and not (role in REGION_ROLES and FRB.TexThumbprint.channelIsConstant(path, 0))], "usable")),

        # ---- API 3: which numbering the mod's bone ids are in: off its geometry (a merged mod's), else by its vb0, else her oldest
        named("boneNumbering", FRB.GraphVarApply(["merged", ROWS], lambda merged, rows: next(
            (t.NUMBERINGS[found.best].version for found in [FRB.SkeletonNumberingProbe.probe(
                iniFile.resourcePath(K.WWMIPositionBuffer), iniFile.resourcePath(K.WWMIBlendBuffer),
                iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer"), t.NUMBERINGS, t.CENTROIDS)] if found is not None)
            if merged and iniFile.resourcePath(K.WWMIPositionBuffer) and iniFile.resourcePath(K.WWMIBlendBuffer) else iter([]),
            next((t.VB0[h] for h in [r.value.strip().lower() for r in rows if r.key.strip().lower() == K.Hash] if h in t.VB0), t.VERSIONS[0])),
            "boneNumbering")),

        # ---- a component the mod draws nothing of, skipping the game's draw, is none of this fix's: its target slot is hidden
        *[named("undrawn", FRB.GraphFilter([(0, "", c)], lambda owner, part, i, c = c: c in parser.parseData.variables()["kept"], removeEmptied = True))
          for c in SLOTS],

        # ---- each component's resource for a role: the mod's override of the role's hash (when it does not toggle it) -- else
        #      what the component binds at the role's register; either only when it is usable
        *[named("roleResources", FRB.ResRegCollect({(0, TEXTURE, role): K.This}, {"": FRB.ResIdentity(ROLE(c, role), createResModel = False,
                                                                                                    fileOf = iniFile.resourceNamed)},
            resPredicates = {(0, TEXTURE, role): lambda reg, value, d, role = role: (iniFile.resourceNamed(value), role) in parser.parseData.variables()["usable"]
                             and role not in parser.parseData.variables()["toggled"]}))
          for c, role in t.ROLES],
        *[named("roleResources", FRB.ResRegCollect({(0, "", c): reg}, {"": FRB.ResIdentity(ROLE(c, role), createResModel = False, fileOf = iniFile.resourceNamed)},
            resPredicates = {(0, "", c): lambda r, value, d, c = c, reg = reg, role = role: (iniFile.resourceNamed(value), role) in parser.parseData.variables()["usable"]
                             and (c, reg) not in parser.parseData.variables()["regToggles"]}))
          for c, regs in t.SOURCE_REGISTERS.items() for reg, role in regs.items() if (c, role) in t.ROLES],

        # ---- the draws each reroute takes: of its source component, the ones more than its share of whose vertices land on
        #      texels of its code map carrying its flag -- the code map the mod draws the component with (its untoggled
        #      override of the role's hash, else what the component binds at the role's register; its own, not a previous
        #      fix's), else her own game map, fetched as a download is (none when downloads are disabled)
        named("codeMaps", FRB.GraphVarApply([THIS, ROWS, "usable", "toggled"], lambda this, rows, usable, toggled: {
            r: next((iniFile.resourcePath(resource) for value in
                     [x.value for x in this if x.graphId[1:] == (TEXTURE, role) and x.key.strip().lower() == K.This and role not in toggled]
                     + [x.value for x in rows if tuple(x.graphId[1:]) == ("", c)
                        and any(N.sameKey(reg, x.key) for reg, ro in t.SOURCE_REGISTERS.get(c, {}).items() if ro == role)]
                     for resource in [iniFile.resourceNamed(value)]
                     if resource and (resource, role) in usable and not N.looksRemapped(resource, [SOURCE, TARGET])), None)
            for r, (c, _, role, *_) in REROUTES.items()}, "codeMaps")),
        named("gameCodeMaps", FRB.GraphVarApply(["codeMaps", "kept", "draws"], lambda codeMaps, kept, draws: {
            r: FRB.FileDownload(t.URL(role), FRB.DownloadTools.fixedFileName(SOURCE, CAPITAL(role), FRB.FileExt.DDS)).get(GAME_FOLDER)[0]
            for r, (c, _, role, _, _, gameMap) in REROUTES.items()
            if gameMap and codeMaps.get(r) is None and c in kept and draws[c] and role in t.DOWNLOADS
            and iniFile.downloadMode != FRB.DownloadMode.Disabled}, "gameCodeMaps")),
        named("rerouteDraws", FRB.GraphVarApply(["codeMaps", "gameCodeMaps", "kept", "draws"], lambda codeMaps, gameCodeMaps, kept, draws: {
            r: [v for v in draws[c] if FRB.IniParseData.drawRangeOf(v) in taken]
            for index, texcoord, position in [(iniFile.resourcePath(K.WWMIIndexBuffer), iniFile.resourcePath(K.WWMITexcoordBuffer),
                                               iniFile.resourcePath(K.WWMIPositionBuffer))] if index and texcoord and position
            for coverage in [FRB.DrawUVCoverage.ofMesh(index, texcoord, os.path.getsize(position) // FRB.WWMIBlend.PositionStride)]
            for r, (c, _, role, flagName, share, _) in REROUTES.items() if c in kept and draws[c]
            for code in [codeMaps.get(r) or gameCodeMaps.get(r)] if code is not None
            for flags in [need(S.getMaterialCode(c, role + ".flags." + flagName, FROM), SOURCE + " " + c + " " + role + " flag " + flagName)]
            for tex in [FRB.CppTextureFile(code)] for _ in [tex.open()] if tex.hasImage
            for codes, w, h in [(tex.shaderChannel(0), tex.width, tex.height)]
            for taken in [set(map(tuple, coverage.coveredRanges([FRB.IniParseData.drawRangeOf(v) for v in draws[c]], w, h,
                                                               lambda x, y, codes = codes, w = w, flags = flags: (codes[y * w + x] & flags) != 0, share)))]},
            "splits")),
        # each target section's draws: a reroute's, the ones it takes; a component's, the rest -- and whether it draws at all
        named("drawsOf", FRB.GraphVarApply(["draws", "splits"], lambda draws, splits: {
            c: splits.get(c, []) if c in REROUTES else [v for v in draws[c] if not any(v in splits.get(r, []) for r in REROUTES_OF(c))]
            for c in SLOT_OF}, "drawsOf")),
        named("drawn", FRB.GraphVarApply(["drawsOf", "kept"], lambda drawsOf, kept: [c for c in SLOT_OF if SRC(c) in kept and drawsOf[c]], "drawn")),

        # ---- ...or the override that toggles a role, as it is: a copy per register it is bound at
        *[named("toggles", FRB.GraphCopy((0, TEXTURE, role), toggle, lambda owner, part, i, role = role:
              role in parser.parseData.variables()["toggled"] and part.getByInd(i)[0].lower() not in K.MatchKeys, keepEmpty = False))
          for toggle, role in dict.fromkeys((t.TOGGLE(c, reg, role), role) for c, kind, reg, role in t.ALL_LINES)],
        # ...or, toggled at the component's own register: each binding under its own conditions, as a toggle of the fix's
        *[named("toggles", FRB.GraphCreate(t.TOGGLE(c, reg, role), z3 = z3, onlyWithout = [t.TOGGLE(c, reg, role)[1:]], sectionsOf = lambda group, c = c, reg = reg, role = role: [
              functools.reduce(lambda text, row: text.open(" && ".join(g for g in row.guards if g.replace(" ", "").lower() not in SECTION_GUARDS))
                                             .key(reg, row.value.strip()).close(), rows, FRB.SectionText(z3, "CommandListRegisterToggle")).build()
              for rows in [[row for (src, sreg), bound in parser.parseData.variables()["regToggles"].items() if src == SRC(c)
                            and t.SOURCE_REGISTERS[src][sreg] == role for row in bound]] if rows] or None))
          for c, kind, reg, role in t.ALL_LINES],

        # ---- a role graph left empty is no graph: a fix tells "the mod has none" by its absence; a toggle copy no drawn
        #      section's list binds is none
        named("noRoles", FRB.GraphFilter([ROLE(c, role) for c, role in t.ROLES], lambda owner, part, i: True, removeEmptied = True)),
        *[named("noToggles", FRB.GraphFilter([toggle], lambda owner, part, i, toggle = toggle: any(
              t.TOGGLE(c, reg, role) == toggle and SRC(c) in parser.parseData.variables()["kept"]
              and (c not in REROUTES or parser.parseData.variables()["splits"].get(c)) for c, _, reg, role in t.ALL_LINES), removeEmptied = True))
          for toggle in t.TOGGLES],

        # ---- API 2: a role no line of this file binds, but a LINKED .ini binds on the component's draw: its file, declared by
        #      the fix (relative to this .ini's folder; the first linked file binding it)
        named("linkedFiles", FRB.GraphVarApply([], lambda: dict(reversed([
            ((c, role), os.path.relpath(os.path.join(sibling.folder, declared.value.strip()), iniFile.folder))
            for linkedIni in iniFile.linkedInis() for sibling in [iniFile.siblingOf(linkedIni, {getattr(FRB.ModTypeId, SOURCE)})]
            for reader in [makeParser(sibling, getattr(FRB.ModTypeId, SOURCE), linked = True)] for _ in [reader.parse()]
            for row in reader.parseData.collected(ROWS) for c in [row.graphId[2]]
            for role in [next((ro for reg, ro in t.SOURCE_REGISTERS.get(c, {}).items() if N.sameKey(reg, row.key)), None)]
            for declared in [reader.parseData.firstCollected(DECLARED, sibling.resourceNamed(row.value), K.Filename)]
            if role is not None and (c, role) in t.ROLES and declared is not None])), "linkedFiles")),
        *[named("linkedFiles", FRB.GraphCreate(graph, z3 = z3, onlyWithout = [ROLE(c, role)[1:]], sectionsOf = lambda group, c = c, role = role: (
              lambda rel: [FRB.SectionText(z3, REF_NAME(role)).key(K.Filename, rel).build()] if rel else None)(
              parser.parseData.variables()["linkedFiles"].get((c, role)))))
          for c, role in t.ROLES for graph in (REF(role), ROLE(c, role))],   # the declaration first: it is made while the role has none
    ])
    return parser


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    t = at(iniFile)
    z3, FROM, TO = iniFile.z3Ctx, t.FROM, t.TO
    found = parser.parseData.variables()          # what the parser decided (the fixer files its own decisions here too)
    FILE = lambda section: (lambda row: row.value.strip() if row is not None else None)(parser.parseData.firstCollected(DECLARED, section, K.Filename))
    MESHES = os.path.dirname((FILE(K.WWMIBlendBuffer) or "").replace("\\", "/"))      # where the mod's mesh is
    BESIDE_MESH = lambda name: "/".join(part for part in (MESHES, name) if part)
    DRAW = lambda c, i: RENAME(K.CommandList + t.SHADERS[c][0] + str(SLOT_NUM(c)) + "Draw" + str(i))
    DRAW_NAMES = lambda c: {DRAW(c, i) for i in range(len(found["drawsOf"][c]))} if c in t.SHADERS else set()

    # API 4: the files the fix makes, whose place (beside the mod's mesh) and contents the mod decides: the step "fixFiles"
    # sets them; API 5: what the blend remap reads besides the blend, recorded by the same step
    SHAPE_KEY_FILES = FRB.FileAddCreate((0, "", "shapeKeyFiles"), {})
    SHADER_BUFFERS = FRB.FileAddCreate((0, "", "shaderBuffers"), {})
    SHADER_SOURCES = FRB.FileRefAdd({})
    TEXCOORD_FILE = FRB.FileAddCreate((0, "", "texcoordFile"), {})
    BLEND_INPUTS = {}

    return FRB.MigotoFixer(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, graphGroupEdits = [
        # ---- the fix's files: the shape keys in the skin's order, her shaders' code and constants (beside the mod's mesh), the
        #      blend remap's inputs, the texcoords CLEANED for the skin's passes (a NaN second UV set to 0, a U past 1 folded
        #      unless its triangle straddles a tile -- written only when that changes something)
        named("fixFiles", FRB.GraphVarApply(["drawn", "merged", "draws", "boneNumbering"], lambda drawn, merged, draws, numbering: (
            setattr(SHAPE_KEY_FILES, "files", {K.Resource + RENAME(name + "Buffer"): FRB.FileAddCreate.File(
                keys = [(K.Type, K.Buffer), (K.Format, fmt), (K.Stride, stride)],
                file = BESIDE_MESH(N.getRemapElementName("", name, TARGET) + ".buf"),
                makeBytes = lambda which = {"ShapeKeyOffset": "offsets", "ShapeKeyVertexId": "vertexIds", "ShapeKeyVertexOffset": "vertexOffsets"}[name]:
                    getattr(FRB.WWMIShapeKeys.reordered(FRB.WWMIShapeKeys.Files(*[iniFile.resourcePath(K.Resource + n + "Buffer") for n in
                                                                                  ("ShapeKeyOffset", "ShapeKeyVertexId", "ShapeKeyVertexOffset")]), t.SHAPE_KEY_ORDER), which))
                for name, fmt, stride in SHAPE_KEYS} if all(FILE(K.Resource + name + "Buffer") for name, _, _ in SHAPE_KEYS) else SHAPE_KEY_FILES.files),
            setattr(SHADER_BUFFERS, "files", {t.CB4(c): FRB.FileAddCreate.File(
                keys = [(K.Type, K.Buffer), (K.Format, K.FormatR32G32B32A32FloatDxgi)],
                file = BESIDE_MESH(N.getRemapElementName("", t.SHADERS[c][0] + N.getRegTag(t.CB_REG[c]), TARGET) + ".buf"),
                bytes = struct.pack("<%dI" % len(t.SHADER_CB4[c]), *t.SHADER_CB4[c])) for c in t.SHADERS if c in drawn}),
            setattr(SHADER_SOURCES, "files", {BESIDE_MESH(N.getRemapElementName("", t.SHADERS[c][0], TARGET) + ".hlsl"): t.SHADER_CODE[c].encode("utf-8")
                                              for c in t.SHADERS if c in drawn}),
            BLEND_INPUTS.update({os.path.normpath(iniFile.resourcePath(K.WWMIBlendBuffer)): (
                os.path.normpath(iniFile.resourcePath(K.WWMIPositionBuffer)),
                os.path.normpath(iniFile.resourcePath(K.Resource + "BlendRemapVertexVGBuffer")) if FILE(K.Resource + "BlendRemapVertexVGBuffer") else "",
                t.VG_ROW(numbering),
                None if merged or not FILE(K.WWMIIndexBuffer) else FRB.WWMIBlend.LegacyLift(
                    iniFile.resourcePath(K.WWMIIndexBuffer), {SLOT_NUM(c): [FRB.IniParseData.drawRangeOf(v) for v in draws[c]] for c in SLOTS},
                    t.VG_MAPS(t.VERSIONS[0])))} if FILE(K.WWMIBlendBuffer) and FILE(K.WWMIPositionBuffer) else {}),
            {"texcoordCleaned": next((
                (setattr(TEXCOORD_FILE, "files", {TEXCOORD: FRB.FileAddCreate.File(
                    keys = [(K.Type, K.Buffer), (K.Format, fmt.value.strip() if fmt is not None else K.FormatR16G16Float), (K.Stride, str(stride))],
                    file = BESIDE_MESH(TARGET + K.Remap + "Texcoord.buf"),
                    makeBytes = lambda: (lambda copy: (copy.clean(keep), copy.read())[1])(FRB.TexcoordFile(path, FRB.TexcoordFile.halfElements(stride))))})
                 or True) if stats.cleared > 0 or stats.folded > 0 else False
                for path, index in [(iniFile.resourcePath(K.WWMITexcoordBuffer), iniFile.resourcePath(K.WWMIIndexBuffer))]
                if FILE(K.WWMITexcoordBuffer) and FILE(K.WWMIIndexBuffer) and os.path.isfile(path)
                for strideRow in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, K.Stride)]
                for stride in [int(strideRow.value) if strideRow is not None and strideRow.value.strip().isdigit() else 16]
                for fmt in [parser.parseData.firstCollected(DECLARED, K.WWMITexcoordBuffer, K.Format)]
                for keep in [FRB.TexcoordFile(path, FRB.TexcoordFile.halfElements(stride)).straddling(FRB.IbFile(index).getIndices())]
                for stats in [FRB.TexcoordFile(path, FRB.TexcoordFile.halfElements(stride)).clean(keep)]), False)})[-1], "fixFiles")),

        # ---- the mod's [Present] resets $object_detected: a graph the latch step is gated on
        named("resets", FRB.GraphCreate(RESETS, z3 = z3, sectionsOf = lambda group: [FRB.SectionText(z3, "").build()] if group == 0 and found["resets"] else None)),

        # ---- per source component: its merge and the blend remap after the shared list; each draw through her own shader,
        #      or a reroute's
        named("textureListCalls", FRB.GraphGroupEdit([{("", c): [
            FRB.RegSurroundedAdd([(K.Run, MERGE(SLOTS[c])), (K.Run, BLEND_REMAP_LIST)], {K.Run: lambda value: value.strip().lower() == SHARED.lower()}, {}, False),
            FRB.RegPartEdit(FRB.RegAnchorAdd([K.DrawIndexed], lambda key, value, c = c: (lambda r: [(K.Run, DRAW(r, found["drawsOf"][r].index(value.strip())))] if r
                                                 else [(K.Run, DRAW(c, found["drawsOf"][c].index(value.strip())))] if c in t.SHADERS else [(key, value)])(
                                                 next((r for r in REROUTES_OF(c) if value.strip() in found["drawsOf"][r]), None)),
                                             FRB.RegAnchorAdd.Placement.Replace),
                            lambda section, c = c: section in found["roots"][c])]
            for c in SLOTS}])),

        # ---- RabbitFX pinned to her routing after the mod's call, on a part her own shader draws: per register ps-t0..t3, the
        #      tag of what she has there -- the mod's own file when the component binds the register (untoggled), else the
        #      mod's `this` over her current game texture of the role, else her game texture's (DrawPasses, TextureDescs)
        named("rabbitFXPin", FRB.GraphGroupEdit([{("", c): [FRB.RegAnchorAdd([K.Run], lambda key, value, c = c: [(key, value), (K.Run, PIN(c))]
                                                             if value.strip().lower() == K.RabbitFXSetTexturesPath.lower() and c in found["callsRabbitFX"] else None,
                                                             FRB.RegAnchorAdd.Placement.Replace)] for c in RABBITFX}])),
        named("rabbitFXFlags", FRB.GraphVarApply([ROWS, THIS, "toggled"], lambda rows, this, toggled: {
            c: FRB.RabbitFX.routingFlags([
                next((tag for resource in ([bound[0]] if bound and role not in toggled else []) + overrides[:1]
                      for path in [iniFile.resourcePath(iniFile.resourceNamed(resource))] if path and os.path.isfile(path)
                      for tag in [FRB.RabbitFX.textureTag(path)] if tag is not None), gameTag) if role is not None else gameTag
                for reg, gameTag in zip(FRB.RabbitFX.Registers, t.RABBITFX_GAME_TAGS[c])
                for role in [t.SOURCE_REGISTERS.get(c, {}).get(reg)]
                for bound in [[r.value for r in rows if tuple(r.graphId[1:]) == ("", c) and N.sameKey(r.key, reg)]]
                for sections in [{r.section for r in this if r.graphId[1:] == (TEXTURE, role) and r.key.strip().lower() == K.Hash
                                  and r.value.strip().lower() == t.DOWNLOADS.get(role, "").lower()}]
                for overrides in [[r.value for r in this if r.graphId[1:] == (TEXTURE, role) and r.key.strip().lower() == K.This and r.section in sections]]])
            for c in RABBITFX if c in found["callsRabbitFX"]}, "rabbitFXFlags")),
        *[named("rabbitFXPin", FRB.GraphCreate(PIN_GRAPH(c), z3 = z3, onlyWith = ("", c), sectionsOf = lambda group, c = c: [
              FRB.SectionText(z3, PIN(c)).open(t.GUARDS[SLOTS[c]]).keys(list(zip(FRB.RabbitFX.FlagKeys, map(str, found["rabbitFXFlags"][c])))).close().build()]
              if c in found["callsRabbitFX"] else None))
          for c in RABBITFX],

        # ---- the shared list parks the buffers it rebinds, and the cleanup list puts them back
        named("bypass", FRB.GraphGroupEdit([{("", c): [*[FRB.RegPartEdit(FRB.RegAnchorAdd([reg], lambda key, value, reg = reg: [(K.Resource + RENAME("Bypass" + reg.capitalize()), K.Ref + " " + reg)],
                                                                                         FRB.RegAnchorAdd.Placement.Before, None, True, True),
                                                                         lambda section: section.lower() == SHARED.lower()) for reg in BYPASSABLE],
                                                       FRB.RegPartEdit(FRB.RegAdd([(K.Run, RENAME("CommandListRestoreSharedResources"))], True, True),
                                                                       lambda section: section.lower() == CLEANUP.lower())]
                                             for c in SLOTS}])),

        # ---- the fix's own sections when the mod draws any of her components: the parked buffers, the passes' tags, the
        #      registers a shader draw saves (the constant buffer, then each drawn shader's registers)
        named("fixSections", FRB.GraphCreate(FIX_SECTIONS, z3 = z3, onlyWith = SOURCES, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, K.Resource + RENAME("Bypass" + reg.capitalize())).build() for reg in found["bypassed"]],
            FRB.SectionText(z3, RENAME("CommandListRestoreSharedResources"))
               .keys([(reg, K.Ref + " " + K.Resource + RENAME("Bypass" + reg.capitalize())) for reg in found["bypassed"]]).build(),
            *[FRB.SectionText(z3, RENAME("ShaderOverridePass" + str(i))).keys([(K.Hash, vs), (K.FilterIndex, tag)]).build()
              for i, (vs, tag) in enumerate(t.PASSES.items())],
            *[FRB.SectionText(z3, BACKUP(reg)).build() for reg in list(dict.fromkeys(t.CB_REG[c] for c in t.SHADERS if c in found["drawn"])) + sorted(
                {reg for c, (_, lines, _, _) in t.SHADERS.items() if c in found["drawn"] for reg, _ in lines},
                key = lambda reg: (reg.rstrip("0123456789"), int(reg[len(reg.rstrip("0123456789")):] or 0)))]])),

        # ---- the skeleton: merged into buffers of the fix's, remapped into the skin's numbering once a frame, merged per slot
        #      -- and the stash of the hidden slot
        named("skeleton", FRB.GraphCreate(SKELETON, z3 = z3, onlyWith = SOURCES, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, STASH(reg)).build() for slot, (cs, _) in STASHED.items() if any(c in found["drawn"] for c in cs) for reg in t.STASH_REGS[slot]],
            *[FRB.SectionText(z3, SK(merged)).build() for _, merged, _ in CBS],
            *[FRB.SectionText(z3, SK(merged + "RW")).keys([(K.Type, K.RWBuffer), (K.Format, K.FormatR32G32B32A32Float),
                                                             (K.Array, t.SKELETON_SLOTS)]).build() for _, merged, _ in CBS],
            *[FRB.SectionText(z3, SK(remapped)).build() for _, _, remapped in CBS],
            *[FRB.SectionText(z3, SK(remapped + "RW")).build() for _, _, remapped in CBS],
            FRB.SectionText(z3, RENAME(K.CommandList + "RemapMergedSkeleton")).keys(
                [line for _, merged, remapped in CBS for line in [
                    (SK(merged), K.Copy + " " + SK(merged + "RW")), (K.WWMIRemapperForwardReg, SK("BlendRemapForwardBuffer")),
                    (K.WWMIBlendRemapId, "0"), (K.WWMIVgCount, str(len(set(t.VG_ROW(found["boneNumbering"]).remap.values())))),
                    (K.WWMIRemapperSkeletonReg, SK(merged)), (SK(remapped + "RW"), K.Copy + " " + SK(merged + "RW")),
                    (K.WWMIRemapperOutReg, SK(remapped + "RW")), (K.Run, K.WWMISkeletonRemapper), (SK(remapped), K.Copy + " " + SK(remapped + "RW"))]]).build(),
            *[FRB.SectionText(z3, MERGE(FRB.WWMINames.SlotPrefix + str(slot)))
                .open(K.WWMIBoneDataCb + " == " + FRB.WWMINames.BoneDataFilter).keys(
                    [(K.WWMIVgOffset, offset), (K.WWMIVgCount, count), (K.WWMICustomMeshScale, "1.00"), (K.WWMIMergerBonesReg, K.Ref + " " + K.WWMIBoneDataCb),
                     (K.WWMIMergerSkeletonReg, SK("MergedSkeletonRW")), (K.Run, K.WWMISkeletonMerger), (K.WWMIBoneDataCb, SK("RemappedSkeleton"))]).close()
                .open(K.WWMIExtraBoneDataCb + " == " + FRB.WWMINames.BoneDataFilter).keys(
                    [(K.WWMIVgOffset, offset), (K.WWMIVgCount, count), (K.WWMICustomMeshScale, "1.00"), (K.WWMIMergerBonesReg, K.Ref + " " + K.WWMIExtraBoneDataCb),
                     (K.WWMIMergerSkeletonReg, SK("ExtraMergedSkeletonRW")), (K.Run, K.WWMISkeletonMerger), (K.WWMIExtraBoneDataCb, SK("ExtraRemappedSkeleton"))]).close()
                .key(K.WWMIExtraBoneDataCb, SK("ExtraRemappedSkeleton")).build()
              for slot in range(len(t.TARGET_SLOTS))
              for offset, count in [(str(T.vgOffsets.get([TARGET, "", FRB.WWMINames.SlotPrefix + str(slot)], TO, False)),
                                     str(T.vgCounts.get([TARGET, "", FRB.WWMINames.SlotPrefix + str(slot)], TO, False)))]],
            FRB.SectionText(z3, RENAME(FRB.WWMINames.MergeWindowList)).key(K.WWMICustomMeshScale, "1.00")
               .open(K.WWMIBoneDataCb + " == " + FRB.WWMINames.BoneDataFilter).keys([(K.WWMIMergerBonesReg, K.Ref + " " + K.WWMIBoneDataCb),
                                                                                    (K.WWMIMergerSkeletonReg, SK("MergedSkeletonRW")), (K.Run, K.WWMISkeletonMerger)]).close()
               .open(K.WWMIExtraBoneDataCb + " == " + FRB.WWMINames.BoneDataFilter).keys([(K.WWMIMergerBonesReg, K.Ref + " " + K.WWMIExtraBoneDataCb),
                                                                                         (K.WWMIMergerSkeletonReg, SK("ExtraMergedSkeletonRW")), (K.Run, K.WWMISkeletonMerger)]).close().build(),
            FRB.SectionText(z3, RENAME(K.TextureOverride + "MarkBoneDataCB")).keys(
                [(K.Hash, T.hashes.get([TARGET, "cb4"], TO, False)), (K.MatchPriority, "0"), (K.FilterIndex, FRB.WWMINames.BoneDataFilter)]).build()])),

        # ---- the blend remap: its buffers (beside the remapped blend), and its one-time run that rewrites the blend's ids into
        #      the remap's LOCAL space
        named("blendRemap", FRB.GraphCreate(BLEND_REMAP, z3 = z3, onlyWith = SOURCES, sectionsOf = lambda group: [
            *[FRB.SectionText(z3, SK("BlendRemap" + which + "Buffer")).keys(
                [(K.Type, K.Buffer), (K.Format, K.FormatR16UInt), (K.Filename, BESIDE_MESH(N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"))]).build()
              for which in ("VertexVG", "Forward", "Reverse")],
            FRB.SectionText(z3, SK("BlendNoStride")).keys([(K.Type, K.Buffer), (K.Format, K.FormatR8UInt),
                                                           (K.Filename, N.getFixedBlendFile(FILE(K.WWMIBlendBuffer), TARGET))]).build(),
            FRB.SectionText(z3, SK("BlendStrided")).keys([(K.Type, K.Buffer), (K.Format, K.FormatR8UInt), (K.Stride, "16"),
                                                          (K.Filename, N.getFixedBlendFile(FILE(K.WWMIBlendBuffer), TARGET))]).build(),
            FRB.SectionText(z3, SK("RemappedBlendBufferRW")).build(), FRB.SectionText(z3, SK("RemappedBlendBuffer")).build(),
            FRB.SectionText(z3, BLEND_REMAP_LIST).key(K.Local + " $blendRemapReady").open("!$blendRemapReady").keys(
                [(K.WWMICustomVertexCount, K.WWMIMeshVertexCount), (K.WWMIWeightsPerVertexCount, "8"), (K.WWMIBlendRemapId, "0"),
                 (K.WWMIBlendRemapperReverseReg, K.Ref + " " + SK("BlendRemapReverseBuffer")), (K.WWMIBlendRemapperVertexVGReg, K.Ref + " " + SK("BlendRemapVertexVGBuffer")),
                 (SK("RemappedBlendBufferRW"), K.Copy + " " + SK("BlendNoStride")), (K.WWMIBlendRemapperOutReg, K.Ref + " " + SK("RemappedBlendBufferRW")),
                 (K.Run, K.WWMIBlendRemapper), (SK("RemappedBlendBuffer"), K.Copy + " " + SK("RemappedBlendBufferRW")),
                 (SK("RemappedBlendBuffer"), K.CopyDesc + " " + SK("BlendStrided")), ("$blendRemapReady", "1")]).close()
               .key(K.WWMIBlendReg, SK("RemappedBlendBuffer")).build()])),

        # ---- each target section's texture lists, guarded by the passes of the slot it goes to
        *[named("textureLists", FRB.GraphCreate(LIST(c, kind), z3 = z3, onlyWith = ("", SRC(c)), sectionsOf = lambda group, c = c, kind = kind: [
              FRB.SectionText(z3, LIST_NAME(c, kind)).open((t.GUARDS if kind == "" else t.PASS0_GUARDS)[SLOT_OF[c]]).close().build()]
              if c not in REROUTES or c in found["drawn"] else None))
          for c, kind, _ in t.LISTS],

        # ---- each draw through her own shader: a list that runs it on the slot's pass (and draws plainly elsewhere; a reroute
        #      kept off a pass: not there), saving and putting back what it sets; and the CustomShader itself. A shader with her
        #      own render state (a cull) runs only where the draw has a render target (o3)
        *[named("shaderDraws", FRB.GraphCreate(SHADER(c), z3 = z3, onlyWith = ("", SRC(c)), sectionsOf = lambda group, c = c: [
              section for i, value in enumerate(found["drawsOf"][c])
              for name, lines, cull, _ in [t.SHADERS[c]]
              for custom, regs in [(DRAW(c, i).replace(K.CommandList, K.CustomShader, 1), [t.CB_REG[c]] + [reg for reg, _ in lines])]
              for offPass in [RENAME(K.CommandList + "OffPass" + str(SLOT_NUM(c)) + "Draw" + "_".join(map(str, FRB.IniParseData.drawRangeOf(value))))]
              for plain in [[(K.Run, offPass)] if c in t.OFF_PASSES else [(K.DrawIndexed, value)]]
              for opened in [FRB.SectionText(z3, DRAW(c, i)).open(K.WWMIColourTarget + " !== " + K.Null) if cull else FRB.SectionText(z3, DRAW(c, i))]
              for guarded in [opened.open(t.GUARDS[SLOT_OF[c]]).keys([(BACKUP(reg), K.Ref + " " + reg) for reg in regs]).key(K.Run, custom)
                              .keys([(reg, K.Ref + " " + BACKUP(reg)) for reg in regs]).orElse().keys(plain).close()]
              for section in [(guarded.orElse().keys(plain).close() if cull else guarded).build(),
                              FRB.SectionText(z3, custom).keys([(K.Ps, BESIDE_MESH(N.getRemapElementName("", name, TARGET) + ".hlsl")), (t.CB_REG[c], t.CB4(c)), *lines,
                                                                *([(K.BlendState, "disable"), (K.RasterizerStateMerge, "true"), (K.Cull, cull)] if cull else []),
                                                                (K.DrawIndexed, value)]).build(),
                              *([FRB.SectionText(z3, offPass).open(t.OFF_PASSES[c]).key(K.DrawIndexed, value).close().build()] if c in t.OFF_PASSES else [])]]
              or None))
          for c in t.SHADERS],

        # ---- a role the mod toggles: the override doing so, renamed to a list of the fix's, its `this` moved to the register
        named("toggles", FRB.GraphGroupEdit([{t.TOGGLE(c, reg, role)[1:]: [FRB.GraphRename(lambda name, new = RENAME(K.CommandList + SOURCE + CAPITAL(role) + N.getRegTag(reg)
                                                                                                                     + ("Raw" if c in t.SHADERS else "")): new),
                                                                            FRB.RegRemap({K.This: [reg]})]
                                              for c, kind, reg, role in t.ALL_LINES}])),
        # ...a toggle of ONE `this`: off, the original drew her game texture -- so that comes first, the toggle after it
        named("toggles", FRB.GraphGroupEdit([{t.TOGGLE(c, reg, role)[1:]: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").key(reg, GAME(role)).build(),
                                                                                                FRB.RegIfTemplateAdd.Position.BeforeFirstIf, everySection = True,
                                                                                                sectionFilter = lambda name, section, role = role:
                                                                                                    role in found["single"] and role in found["toggled"])]
                                              for c, kind, reg, role in t.ALL_LINES if role in t.DOWNLOADS}])),

        # ---- a role the mod has no texture for: its stand-in, her game texture downloaded
        *[named("standIns", FRB.GraphCreate(STAND_IN(c, role), z3 = z3, onlyWithout = [ROLE(SRC(c), role)[1:], t.TOGGLE(c, reg, role)[1:]],
                                            sectionsOf = lambda group, role = role: [FRB.SectionText(z3, DOWNLOAD(role)).build()]))
          for c, kind, reg, role in t.ALL_LINES if role in t.DOWNLOADS],

        # ---- each list's lines, in register order: the role's resource at the register, a run of its toggle, or its stand-in
        *[named("textureLists", FRB.GraphInherit(LIST(c, kind), graph, line, partFilter = lambda d, modType, ini, name = LIST_NAME(c, kind):
              FRB.Ranges.createFull() if d.sectionName == name else FRB.Ranges.createEmpty()))
          for c, kind, reg, role in t.ALL_LINES for graph, line in [(ROLE(SRC(c), role), reg), (t.TOGGLE(c, reg, role), K.Run), (STAND_IN(c, role), reg)]],

        # ---- a list no line went into is no list; each one with lines runs from its component -- the texture list first thing,
        #      the other pass's after the blend remap
        named("textureLists", FRB.GraphFilter([LIST(c, kind) for c, kind, _ in t.LISTS], lambda owner, part, i: True, removeEmptied = True)),
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME(c))], beforeRegs = {K.MatchFirstIndex: lambda value: True})]}],
                                                       onlyWith = LIST(c)[1:])) for c in t.TEXTURES if c in SLOTS],
        *[named("textureListCalls", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.Run, LIST_NAME(c, "Pass0"))],
                                                                                        {K.Run: lambda value: value.strip().lower() == BLEND_REMAP_LIST.lower()}, {}, False)]}],
                                                       onlyWith = LIST(c, "Pass0")[1:])) for c in t.PASS0 if c in SLOTS],

        # ---- the cleaned texcoords, when the clean changed anything: bound after the blend remap, in every remapped section
        named("cleanTexcoords", FRB.GraphCreate(CLEANED, z3 = z3, sectionsOf = lambda group: [FRB.SectionText(z3, "").build()]
                                                if group == 0 and found["fixFiles"]["texcoordCleaned"] else None)),
        named("cleanTexcoords", FRB.GraphGroupEdit([{("", c): [FRB.RegSurroundedAdd([(K.WWMITexcoordReg, TEXCOORD)],
                                                                                    {K.Run: lambda value: value.strip().lower() == BLEND_REMAP_LIST.lower()}, {}, False)]
                                                     for c in SLOTS}], onlyWith = CLEANED[1:])),
        named("fixFiles", FRB.ResRegCollect({(0, "", c): K.WWMITexcoordReg for c in SLOTS}, {"texcoord": TEXCOORD_FILE},
                                            resPredicates = {(0, "", c): lambda reg, value, d: value.strip() == TEXCOORD for c in SLOTS})),

        # ---- the stand-ins have given the lists their lines: the download builds each one's section
        named("standIns", FRB.GraphRemove([STAND_IN(c, role) for c, _, _, role in t.ALL_LINES])),

        # ---- the downloads: the game defaults the toggles bind, then the ones the lists and the shader draws bind
        *[named("declareDownloads", FRB.ResRegCollect({toggle: reg for toggle, reg in dict.fromkeys((t.TOGGLE(c, r, ro), r) for c, _, r, ro in t.ALL_LINES if ro == role)},
              {"gameDefault": FRB.FileDownloadCreate((0, "gameDefault", role), {GAME(role): FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, CAPITAL(role) + "Game", FRB.FileExt.DDS), url = t.URL(role))})},
              resPredicates = {toggle: lambda key, value, d, role = role: value.strip() == GAME(role)
                               for toggle in dict.fromkeys(t.TOGGLE(c, r, ro) for c, _, r, ro in t.ALL_LINES if ro == role)}))
          for role in t.DOWNLOADS if any(ro == role for _, _, _, ro in t.ALL_LINES)],
        *[named("declareDownloads", FRB.ResRegCollect({**{LIST(c, kind): lambda key: True for c, kind, _ in t.LISTS}, **{SHADER(c): lambda key: True for c in t.SHADERS}},
              {"download": FRB.FileDownloadCreate((0, "download", role), {DOWNLOAD(role): FRB.FileDownloadCreate.File(
                  file = FRB.DownloadTools.fixedFileName(SOURCE, CAPITAL(role), FRB.FileExt.DDS), url = t.URL(role))})},
              resPredicates = {**{LIST(c, kind): lambda key, value, d, role = role: value.strip() == DOWNLOAD(role) for c, kind, _ in t.LISTS},
                               **{SHADER(c): lambda key, value, d, role = role: value.strip() == DOWNLOAD(role) for c in t.SHADERS}}))
          for role in t.DOWNLOADS],

        # ---- the texture edits, on the file each list binds for the role
        *[named("texEdits", FRB.ResRegCollect({LIST(c2, kind): [reg for reg, r in lines.items() if r == role] for c2, kind, lines in t.LISTS if c2 == c and role in lines.values()},
              {"texEdit": FRB.TexReplace((0, "", "texEdit" + name), FRB.TexEditor(filters = [makeFilter(FROM, TO)]), resSubType = name)},
              resPredicates = {LIST(c2, kind): FRB.ResRegCollect.skipsKeywords() for c2, kind, lines in t.LISTS if c2 == c and role in lines.values()}))
          for (c, role), (name, makeFilter) in TEX_EDITS.items()],

        # ---- her shaders' code and constants, beside the mod's mesh
        named("shaderFiles", FRB.ResRegCollect({SHADER(c): t.CB_REG[c] for c in t.SHADERS}, {"shaderBuffer": SHADER_BUFFERS},
                                               resPredicates = {SHADER(c): FRB.ResRegCollect.skipsKeywords() for c in t.SHADERS})),
        named("shaderFiles", FRB.ResRegCollect({SHADER(c): "ps" for c in t.SHADERS}, {"shaderSource": SHADER_SOURCES},
                                               resPredicates = {SHADER(c): FRB.ResRegCollect.skipsKeywords() for c in t.SHADERS})),

        # ---- the shape keys in the skin's order: the mod's shape-key lists bind the fix's reordered buffers
        named("shapeKeys", FRB.GraphGroupEdit([{("", "shapekeyOffsets"): [FRB.RegNewVals({reg: K.Resource + RENAME(name + "Buffer") for reg, name in (
            (K.WWMIShapeKeyOffsetReg, "ShapeKeyOffset"), (K.WWMIShapeKeyVertexIdReg, "ShapeKeyVertexId"), (K.WWMIShapeKeyVertexOffsetReg, "ShapeKeyVertexOffset"))})]}])),
        named("shapeKeys", FRB.ResRegCollect({(0, "", "shapekeyOffsets"): [K.WWMIShapeKeyOffsetReg, K.WWMIShapeKeyVertexIdReg, K.WWMIShapeKeyVertexOffsetReg]},
                                             {"shapeKeys": SHAPE_KEY_FILES})),

        # 1. THE REMAP: each component onto its target slot (two onto one slot: another file, but SAME_FILE in the mod's own;
        #    a reroute as a second section in the mod's own); the hash-only objects onto themselves (the shape keys in the
        #    mod's own file only); the fix's own graphs into every file
        named("slotRemap", FRB.GraphGroupRemap({
            **{(0, "", c): [(0,) + TARGET_OBJ[c] + (RENAME,)] + [(0,) + TARGET_OBJ[r] + (REROUTE_RENAME(r),) for r in REROUTES_OF(c)] for c in SLOTS},
            (0, "", "boneData"): [(0, "", "boneData", RENAME, True)],
            (0, "", "shapekeyOffsets"): [(0, "", "shapekeyOffsets", RENAME, False)],
            (0, "", "shapekeyScale"): [(0, "", "shapekeyScale", RENAME, False)],
            (0, "", "watch"): [(0, TARGET, "watch", RENAME)],
            **{graph: [graph + (lambda name: name, True)]
               for graph in [FIX_SECTIONS, SKELETON, BLEND_REMAP, RESETS, *[LIST(c, kind) for c, kind, _ in t.LISTS],
                             *[SHADER(c) for c in t.SHADERS], *[(0, "download", role) for role in t.DOWNLOADS],
                             (0, "", "shaderBuffers"), (0, "", "shapeKeyFiles"), (0, "", "texcoordFile"), *[(0, "", "texEdit" + name) for name, _ in TEX_EDITS.values()],
                             *t.TOGGLES, *dict.fromkeys(REF(role) for _, role in t.ROLES),
                             *[(0, "gameDefault", role) for role in t.DOWNLOADS], *[PIN_GRAPH(c) for c in RABBITFX]]}})),

        # ---- each reroute's section: none when it takes no draw; else the reroute's lists and its slot's merge in place of the
        #      component's, and only the draws it takes -- which the component's own section no longer has
        *[named("reroutes", FRB.GraphFilter([(0,) + TARGET_OBJ[r]], lambda owner, part, i, r = r: bool(found["splits"].get(r, [])), removeEmptied = True)) for r in REROUTES],
        *[named("reroutes", FRB.GraphGroupEdit([{TARGET_OBJ[r]: [FRB.RegAnchorAdd([K.Run], lambda key, value, r = r, kind = kind:
              [(key, LIST_NAME(r, kind))] if value.strip() == LIST_NAME(SRC(r), kind) else None, FRB.RegAnchorAdd.Placement.Replace)]}], onlyWith = LIST(r, kind)[1:]))
          for r in REROUTES for kind in ("", "Pass0")],
        *[named("reroutes", FRB.GraphGroupEdit([{TARGET_OBJ[r]: [FRB.RegAnchorAdd([K.Run], lambda key, value, r = r, kind = kind:
              [] if value.strip() == LIST_NAME(SRC(r), kind) else None, FRB.RegAnchorAdd.Placement.Replace)]}], onlyWithout = LIST(r, kind)[1:]))
          for r in REROUTES for kind in ("", "Pass0")],
        named("reroutes", FRB.GraphGroupEdit([{
            **{TARGET_OBJ[r]: [FRB.RegAnchorAdd([K.Run, K.DrawIndexed], lambda key, value, r = r:
                                                [(key, MERGE(SLOT_OF[r]))] if value.strip() == MERGE(SLOTS[SRC(r)])
                                                else [] if key.strip().lower() == K.DrawIndexed or value.strip() in DRAW_NAMES(SRC(r)) else None,
                                                FRB.RegAnchorAdd.Placement.Replace)] for r in REROUTES},
            **{TARGET_OBJ[c]: [FRB.RegAnchorAdd([K.Run], lambda key, value, c = c: [] if any(value.strip() in DRAW_NAMES(r) for r in REROUTES_OF(c)) else None,
                                                FRB.RegAnchorAdd.Placement.Replace)] for c in SLOTS if REROUTES_OF(c)}}])),

        # ---- each remapped section drops the lines that would undo the remap: her blend remap and skeleton merge, and RabbitFX's
        #      (kept, and pinned, on a part her own shader draws that calls it)
        named("removedLines", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [
            FRB.RegRemove([(reg, FRB.RegRemove.valueStartsWith(prefix) if prefix else None) for reg, prefix in REMOVED]),
            FRB.RegPartEdit(FRB.RegRemove([*[(reg, None) for reg in RABBITFX_LINES], (K.Run, FRB.RegRemove.valueStartsWith(K.RabbitFXSetTexturesPath.lower()))]),
                            lambda section, c = c: c not in RABBITFX or c not in found["callsRabbitFX"])]
            for c in SLOT_OF}], everyGroup = True)),

        # ---- each target object's numbers (its slot's), in every file
        named("slotValues", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegNewVals({key: str(table.get([TARGET, "", SLOT_OF[c]], TO, False))
                                                                                for key, table in [(K.MatchFirstIndex, T.indices), (K.MatchIndexCount, T.indexCounts),
                                                                                                   (K.WWMIVgOffset, T.vgOffsets), (K.WWMIVgCount, T.vgCounts)]})]
                                                 for c in SLOT_OF}], everyGroup = True)),

        # ---- the hashes onto the skin's, and the shape keys' dispatch size
        named("remapHashes", FRB.GraphGroupEdit([{
            **{TARGET_OBJ[c]: [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)] for c in SLOT_OF},
            **{("", obj): [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound),
                                              **{K.WWMIShapeKeyChecksum + s: (S.shapeKeyChecksums, FRB.WWMINames.ChecksumNotFound) for s in ("", "_batch0", "_batch1")}},
                                             TARGET, SOURCE, FROM, TO),
                           FRB.RegNewVals({K.WWMIShapeKeyDispatchSizeYOriginalBatch + n: t.DISPATCH for n in "01"})]
               for obj in ["boneData", "shapekeyOffsets", "shapekeyScale"]},
            (TARGET, "watch"): [FRB.RegAssetRemap({K.Hash: (S.hashes, K.HashNotFound)}, TARGET, SOURCE, FROM, TO)]}], everyGroup = True)),

        # ---- each target slot nothing of the mod lands on: the skin's own geometry skipped and its bones merged -- by the fix's
        #      merge of its window, skipped while the mod's skeleton is (a merged mod), else by the slot's own merge list -- and
        #      what it stashes, stashed
        *[named("hideSections", FRB.GraphCreate((0, TARGET, "hide" + slot), z3 = z3, onlyWith = [TARGET_OBJ[c] for c in SLOT_OF],
              onlyWithout = [TARGET_OBJ[c] for c in SLOT_OF if SLOT_OF[c] == slot], sectionsOf = lambda group, slot = slot: [(lambda text: (
                  text.open(K.WWMIColourTarget + " !== " + K.Null).keys([(STASH(reg), K.Ref + " " + reg) for reg in t.STASH_REGS[slot]]).close()
                  if slot in STASHED and any(c in found["drawn"] for c in STASHED[slot][0]) else text).close().build())(
                  (lambda text: text.keys([(K.WWMIVgOffset, str(T.vgOffsets.get([TARGET, "", slot], TO, False))), (K.WWMIVgCount, str(T.vgCounts.get([TARGET, "", slot], TO, False))),
                                           (K.Run, RENAME(FRB.WWMINames.MergeWindowList))]).open(K.Resource + "MergedSkeleton !== " + K.Null).key(K.Handling, K.Skip).close()
                   if found["merged"] else text.keys([(K.Run, MERGE(slot)), (K.Handling, K.Skip)]))(
                      FRB.SectionText(z3, K.TextureOverride + TARGET + CAPITAL(slot) + K.Remap + "Hide")
                      .prefix("; nothing of the mod is drawn through " + TARGET + "'s " + TARGET_LABELS[slot] + " slot: the skin's own geometry is skipped and its bones still merged")
                      .keys([(K.Hash, T.hashes.get([TARGET, K.Vb0], TO, False)), (K.MatchFirstIndex, str(T.indices.get([TARGET, "", slot], TO, False))),
                             (K.MatchIndexCount, str(T.indexCounts.get([TARGET, "", slot], TO, False))), (K.WWMIObjectDetected, "1")])
                      .open(K.WWMIModEnabled)))]))
          for slot in t.TARGET_SLOTS],

        # ---- the frame's skeleton remap: latched on $object_detected where the mod's [Present] resets it, before each drawing
        #      section's `$object_detected = 1`
        named("latch", FRB.GraphGroupEdit([{obj: [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").open(K.WWMIObjectDetected + " == 0")
                                                                       .key(K.Run, RENAME(K.CommandList + "RemapMergedSkeleton")).close().build(),
                                                                       FRB.RegIfTemplateAdd.Position.BeforeTopKey, K.WWMIObjectDetected, value = "1")]
                                            for obj in [TARGET_OBJ[c] for c in SLOT_OF] + [(TARGET, "hide" + slot) for slot in t.TARGET_SLOTS]}],
                                          everyGroup = True, onlyWith = RESETS[1:])),

        # ---- the blend, through her vertex group row onto the skin's, in the remap's local ids, in every file (API 5: the blend
        #      remap's three buffers written beside it by the fixFunc, from what "fixFiles" recorded)
        named("blend", FRB.ResRegCollect({(0,) + TARGET_OBJ[c]: K.WWMIBlendReg for c in SLOT_OF},
            {"blend": FRB.VGRemapBlendReplace((0, "", "blend"), S, FROM, TO, row = t.VG_ROW(t.REFERENCE),
                                              elements = lambda srcPath: FRB.BlendFile.byteElements(8),
                                              fixFunc = lambda resource: (lambda position, vertexVG, row, legacy: FRB.WWMIBlend.writeRemap(
                                                  resource.srcPath, resource.fixedPath, vertexVG, position, row, FRB.WWMIBlend.RemapFiles(*[
                                                      os.path.join(os.path.dirname(resource.fixedPath), N.getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf")
                                                      for which in ("VertexVG", "Forward", "Reverse")]), legacy) or True)(
                                                  *BLEND_INPUTS[os.path.normpath(resource.srcPath)]))},
            resPredicates = {(0,) + TARGET_OBJ[c]: FRB.ResRegCollect.skipsKeywords() for c in SLOT_OF}, everyGroup = True)),
        named("blend", FRB.GraphGroupRemap({(0, "", "blend"): [(0, "", "blend", lambda name: name, True)]})),
        named("rebind", FRB.GraphGroupEdit([{TARGET_OBJ[c]: [FRB.RegPartEdit(FRB.RegNewVals({K.WWMIBlendReg: N.getRemapBlendResourceName("", TARGET) + "Buffer"}),
                                                                             lambda section: section.lower().startswith(SHARED.lower()))]   # a reroute's copy too
                                             for c in SLOT_OF}], everyGroup = True)),

        # ---- the parser's texture graphs are not written; and nothing of Lynae found means nothing is written
        named("giveUp", FRB.GraphRemove([*[ROLE(c, role) for c, role in t.ROLES], RESETS, CLEANED,
                                         *[(0, TEXTURE, role) for _, _, _, role in t.ALL_LINES], (0, TEXTURE, "")])),
        named("giveUp", FRB.GraphGroupRemove(onlyWithout = [TARGET_OBJ[c] for c in SLOT_OF] + [(TARGET, "watch")])),
    ], hiddenModObjs = None)


def fix(folder, downloadMode = FRB.DownloadMode.Normal, fromVersion = None, toVersion = None):
    """Fixes the mods under 'folder' from SOURCE to TARGET with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, lambda parser, toModName, modTypeId: (lambda fixer: (
        setattr(fixer, "copyHiddenSectionNames", {name for name in parser.iniFile.getSectionNames() if name.startswith(K.TextureOverride)}), fixer)[1])(
        makeFixer(parser, toModName, modTypeId)))
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {S.modTypeId}, toModTypeIds = {T.modTypeId},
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
                V(args.fromVersion) if args.fromVersion else None, V(args.version) if args.version else None)
    for path, error in stats.ini.skipped.items():
        print("SKIPPED", path, error)
