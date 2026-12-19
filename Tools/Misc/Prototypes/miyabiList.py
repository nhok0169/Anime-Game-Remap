#
# ===== miyabiList =====
#
# Miyabi -> MiyabiBlossom (ZZZ) in the approved shape (AI Agent Help/Design/RemapFixerShape.md): a MigotoParser with a
# classifier and ONE list of edits, and for each target component a MigotoFixer with ONE list of edits around ONE
# GraphGroupRemap. The parser reads the mod: three collects (every line; each draw, with the ib and vb0 bound when it runs;
# each `handling`, with its condition), then one named GraphVarApply per decision over them. The fixer turns those decisions
# into the edits of its list.
#
# A ZZZ character is several components, each a mesh of its own (Body, Legs, Hair, HairShadow), and so is the skin. Each
# source component lands on one target component, so the fix is one fixer per TARGET component (MiyabiBlossomDress, ...: the
# remap graph's targets). Each keeps only its own component's graphs and writes its own block.
#
# The Python twin of the compiled ZZMI fix: the same steps in the same order, A/B'd byte for byte by
# Tools/Misc/Diagnostics/listAB.py.
#
#   py -3 miyabiList.py <mod folder> [--download normal]
#

import argparse
import os

import FixRaidenBoss2 as FRB

K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GraphCollect
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's
SECTIONS = FRB.IniParseRows.Sections

SOURCE, TARGET = "Miyabi", "MiyabiBlossom"
S = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}[SOURCE]
TT = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}[TARGET]
COMPILED_TARGETS = None                      # the skin's components are the remap's targets


# ============================================================================================================ ZZMI's facts
# (the game's, not the pair's: in the API they go on a ZZMI class, as WuWa's are on WWMIParser / WWMIFixer)

# the hash types that name a component's graphs, and the object each sorts into
HASH_KINDS = {"ib": "ib", "blend_vb": "blend", "texcoord_vb": "texcoord", "draw_vb": "vertexlimit", "position_vb": "position"}
ZZMI_TEXTURE = "Resource\\ZZMI\\"            # ZZMI's own texture slots: `Resource\ZZMI\LightMap = ref ResourceX`
SET_TEXTURES = "CommandList\\ZZMI\\SetTextures"
ROLE_NAMES = {"diffuse": "Diffuse", "lightmap": "LightMap", "materialmap": "MaterialMap", "normalmap": "NormalMap", "matcap": "Matcap"}
PRE_SKIN_OUTPUTS = ("so0", "copy so0")       # a pre-skin pass captures its stream-out into a buffer: `ResourceX = copy so0`
BAND_LEVELS, BAND_TOLERANCE = (0, 77, 128, 179, 255), 8     # a light map's red material bands, and how near one a texel is on it
POSITION_STRIDE, BLEND_STRIDE = 40, 32
# the texcoord layouts: 20 bytes is COLOR, TEXCOORD0 (half2), TEXCOORD1 (float2), TEXCOORD2 (half2); 24 appends a TEXCOORD3
# (half2) that equals TEXCOORD0 on most vertices -- so narrowing drops it and widening copies TEXCOORD0 into it
TEXCOORD_LAYOUT = {stride: [FRB.BufElementType("COLOR", "R8G8B8A8_UNORM", [FRB.BufUnorm("UNORM", 1) for _ in range(4)]),
                            FRB.BufElementType("TEXCOORD", "R16G16_FLOAT", [FRB.BufFloat16() for _ in range(2)]),
                            FRB.BufElementType("TEXCOORD1", "R32G32_FLOAT", [FRB.BufFloat() for _ in range(2)]),
                            FRB.BufElementType("TEXCOORD2", "R16G16_FLOAT", [FRB.BufFloat16() for _ in range(2)])]
                   + ([FRB.BufElementType("TEXCOORD3", "R16G16_FLOAT", [FRB.BufFloat16() for _ in range(2)])] if stride >= 24 else [])
                   for stride in (20, 24)}
TEXCOORD_FILL = {"TEXCOORD3": "TEXCOORD"}


# ============================================================================================================ the pair

ROUTES = {"Body": "Dress", "Legs": "Body", "Hair": "Hair", "HairShadow": "HairShadow"}   # source component -> target's
CROSS = [("Body", "Legs")]      # a Body mesh the mod draws from the Legs slot goes back to the Body's: the two characters order
                                # their slots differently, so a mesh both draw shows the other slot's copy on the skin
BAND_MOVES = {"Body": {0: 179, 77: 179, 128: 0, 255: 179}}  # each band onto the skin's Dress band of the nearest tints;
                                                            # Legs keeps its own (moving them greyed Miyabi8's dress in game)
# the texture roles each component carries, by hash type: (hash type, role, whether a role the mod recolours by no hash gets
# her game texture). The sword's textures differ per outfit and its ibs do not: its recolours are carried, never defaulted
OUTFIT = [("tex_a_diffuse", "diffuse", True), ("tex_a_lightmap", "lightmap", True), ("tex_a_materialmap", "materialmap", True)]
TEXTURES = {"Body": OUTFIT + [("tex_weapon_diffuse", "weapondiffuse", False), ("tex_weapon_lightmap", "weaponlightmap", False),
                              ("tex_weapon_materialmap", "weaponmaterialmap", False)],
            "Legs": OUTFIT, "Hair": [], "HairShadow": []}

# ---- game data with NO TABLE YET: each is a proposed row of a versioned table ----
# IndexData / IndexCountData: each component's draw slots -- name: (source first index, target first index, target index count)
SLOTS = {"Body": {"a": ("0", "0", 24567)}, "Legs": {"a": ("0", "0", 56682)},
         "Hair": {"a": ("0", "0", 14916), "b": ("15132", "14916", 6702)}, "HairShadow": {"a": ("0", "0", 6702)}}
TEXCOORD_STRIDES = {"Body": (24, 20), "Legs": (20, 20), "Hair": (20, 20), "HairShadow": (24, 24)}   # (source, target) bytes
ROLE_REGS = {"diffuse": "ps-t3", "lightmap": "ps-t5", "materialmap": "ps-t6", "normalmap": "ps-t4"}  # TextureRegisters
# HashData / VertexCountData / IndexCountData: her hair accessories (name, ib, vertices, indices), drawn by her base outfit only
EXTRAS = {"Hair": [("HairAccessory1", "ef64351c", 72, 240), ("HairAccessory2", "4b465238", 96, 144)]}
# her own material tables, per pass: the skin's Body draws have the stocking material switched off in their ps-cb3, and its
# Dress draws carry the skin's own per-material colours. Their layout is the game version's (3.4 added five rows), so each
# version has its own copy: (register, per pass, versions)
FROZEN = {"Legs": [("ps-cb3", [("51840.1", "LegsMainCb3"), ("51840.2", "LegsOutlineCb3")], ["3.2", "3.4"])],
          "Body": [("ps-cb3", [("51840.1", "BodyMainCb3"), ("51840.2", "BodyOutlineCb3")], ["3.2", "3.4"])]}
# her game textures every draw of hers reads, and the skin's draws read their own of: (role, register) -- her matcap
GAME_TEXTURES = {"Body": [("matcap", "ps-t7")], "Legs": [("matcap", "ps-t7")], "Hair": [("matcap", "ps-t7")]}
DOWNLOADS = ("ZZZ", "Miyabi", "3_2")        # the extras' version folder, once these files have rows

# ---- the pair's choices over versioned tables ----
# the passes the extras and her Legs table are drawn in: (label, the skin's draw, its pass, filter_index) -- the shader is the
# draw's DrawPasses row `<pass>.ps` at the run's target version
PASSES = [("MainPS", "BodyA", "main", "51840.1"), ("OutlinePS", "BodyA", "outline", "51840.2")]

# each component's objects: its slots, the objects its hash types sort into, and its texture roles
OBJS = {c: list(dict.fromkeys(list(SLOTS[c]) + list(HASH_KINDS.values()) + ["tex_" + role for _, role, _ in TEXTURES[c]]))
        for c in ROUTES}
FIXES = [TARGET] + [TARGET + t for t in ROUTES.values()]    # a previous fix's sections: none of the mod's own


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    z3, FROM = iniFile.z3Ctx, iniFile.fromVersion
    # one classifier per component, filtered to that component's own hash rows (every component carries the same hash TYPES);
    # a drawn object is its ib plus the literal first index of one of its slots
    classifiers = [FRB.GIMISectionClassifier(
        {**{kind: ("", f"{c}_{obj}") for kind, obj in HASH_KINDS.items()}, **{kind: ("", f"{c}_tex_{role}") for kind, role, _ in TEXTURES[c]}},
        S.hashes, {}, S.indices, FROM, hashNonVersionVals = {"name": SOURCE + c},
        literalIndexToModObj = {("", f"{c}_ib"): {first: ("", f"{c}_{slot}") for slot, (first, _, _) in SLOTS[c].items()}}) for c in ROUTES]

    return FRB.MigotoParser(iniFile, modObjs = [("", f"{c}_{obj}") for c in ROUTES for obj in OBJS[c]], disjointModObjs = False,
                            objTargetFuncs = [lambda parser, name, section, disjoint, part, colouring:
                                              [obj for classifier in classifiers for obj in classifier(parser, name, section, disjoint, part, colouring)]],
                            trackKeys = True, keysToTrack = {K.Hash, K.MatchFirstIndex}, modTypeId = modTypeId, commandEdits = [
        # ---- what the mod writes: every line of every section, and each draw of a component's sections with the ib and vb0
        #      bound when it runs
        named("lines", FRB.GraphCreate((0, "global", ""), z3 = z3, sectionsOf = lambda group: list(iniFile.getIfTemplates().values()) if group == 0 else [])),
        named("lines", C({(0, "global", ""): lambda key: True}, into = SECTIONS)),
        named("lines", FRB.GraphRemove([(0, "global", "")])),
        named("lines", C({(0, "", f"{c}_{obj}"): K.DrawIndexed for c in ROUTES for obj in ["ib", *SLOTS[c]]},
                         contextKeys = {(0, "", f"{c}_{obj}"): [K.Ib, K.Vb0] for c in ROUTES for obj in ["ib", *SLOTS[c]]}, into = "drawRows")),

        # ---- the source's hashes, by component and hash type
        named("hashes", FRB.GraphVarApply([], lambda: {(c, kind): (S.hashes.get([SOURCE + c, kind], FROM, False) or "").lower() or None
                                                       for c in ROUTES for kind in list(HASH_KINDS) + [kind for kind, _, _ in TEXTURES[c]] + ["tex_a_" + role for role in ROLE_REGS]},
                                                   "sourceHashes")),
        # ---- the mod's own sections (none a previous fix wrote), and the first value of each of their keys
        named("own", FRB.GraphVarApply([SECTIONS], lambda rows: [n for n in dict.fromkeys(r.section for r in rows) if not N.looksRemapped(n, FIXES)], "own")),
        named("own", FRB.GraphVarApply(["own"], lambda own: {(n, r.key.strip().lower()): r.value.strip() for n in own
                                                             for r in reversed(FRB.EditScope.parseData().sectionRows(SECTIONS, n))}, "firstValue")),
        # ---- which components the mod draws: its sections on each component's ib; those of them with a first index, in name order
        named("draws", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            c: [n for n in own if first.get((n, K.Hash), "").lower() == hashes[(c, "ib")]] for c in ROUTES}, "onIb")),
        named("draws", FRB.GraphVarApply(["onIb", "firstValue"], lambda onIb, first: {
            c: sorted((n for n in names if (n, K.MatchFirstIndex) in first), key = str.lower) for c, names in onIb.items()}, "drawn")),
        # ---- each draw where it is written -- (section, part position, line) -- with the ib and vb0 bound when it runs and the index
        #      range it draws: None for whatever is bound (`auto`, or one field), (0, 0) for values that are not numbers
        named("draws", FRB.GraphVarApply(["drawRows"], lambda rows: {
            (r.section, r.position, r.line): (
                next((N.removeRefPrefix(v) for line, v in reversed(dict(r.context).get(K.Ib, [])) if line is None or line < r.line), None),
                next((N.removeRefPrefix(v) for line, v in reversed(dict(r.context).get(K.Vb0, [])) if line is None or line < r.line), None),
                (drawn[1], drawn[1] + drawn[0]) if drawn is not None else None if fields.size() < 2 or (fields.at(0) or "").lower() == "auto" else (0, 0))
            for r in rows for drawn, fields in [(FRB.IniParseData.drawRangeOf(r.value), FRB.ListValue(r.value))]}, "drawState")),
        # ---- each resource's declared stride: a texcoord a section borrows from another component is told by it
        named("strides", FRB.GraphVarApply(["own", "firstValue"], lambda own, first: {
            n: int(first[(n, K.Stride)]) for n in own if n.startswith(K.Resource) and (n, K.Stride) in first and (n, K.Filename) in first}, "strides")),

        # ---- a mesh two components' sections both draw: the index ranges each component's sections draw, by ib resource -- a
        #      section binding no ib draws the one its hash's other sections bind, when they bind exactly one
        named("ranges", FRB.GraphVarApply([SECTIONS, "onIb"], lambda rows, onIb: {
            c: {N.removeRefPrefix(r.value) for r in rows if r.section in onIb[c] and r.key.strip().lower() == K.Ib
                and N.removeRefPrefix(r.value).lower() != K.Null} for c in ROUTES}, "boundIbs")),
        named("ranges", FRB.GraphVarApply(["drawState", "onIb", "boundIbs"], lambda state, onIb, bound: {
            c: {ib: [drawn for (section, _, _), (drawIb, _, drawn) in state.items() if section in onIb[c]
                     and (drawIb or (next(iter(bound[c])) if len(bound[c]) == 1 else None)) == ib]
                for ib in {drawIb or (next(iter(bound[c])) if len(bound[c]) == 1 else None) for (section, _, _), (drawIb, _, _) in state.items() if section in onIb[c]}
                if ib is not None and ib.lower() != K.Null}
            for c in ROUTES}, "ranges")),
        # ---- ... and the draws of the first component's sections that overlap one the second's sections make from the same ib
        named("ranges", FRB.GraphVarApply(["drawState", "onIb", "ranges"], lambda state, onIb, ranges: {
            (first, second): {position for position, (_, _, a) in state.items() if position[0] in onIb[first]
                              and any(a is None or b is None or (a[0] < b[1] and b[0] < a[1])
                                      for ib in ranges[first] for b in ranges[second].get(ib, []))}
            for first, second in CROSS}, "doubled")),

        # ---- the Body draws the mod makes from the Legs slot: the buffers the Body pre-skins into, the Legs sections that draw
        #      it (made while vb0 is such a buffer), the ib each such draw binds, and the lines of those sections that move with
        #      them -- an ib, a vb0 / vb3 naming a pre-skin buffer, a texture line, the SetTextures call and the cross draw itself
        named("cross", FRB.GraphVarApply([SECTIONS, "own", "firstValue", "sourceHashes"], lambda rows, own, first, hashes: {
            (one, two): {r.key.strip() for r in rows if r.section in own
                         and first.get((r.section, K.Hash), "").lower() in {hashes[(one, kind)] for kind in HASH_KINDS}
                         and (r.value.strip().lower() in PRE_SKIN_OUTPUTS
                              or (first.get((r.section, K.Hash), "").lower() == hashes[(one, "ib")] and r.value.strip().lower() == "copy vb0"))}
            for one, two in CROSS}, "preSkinned")),
        named("cross", FRB.GraphVarApply(["preSkinned", "drawn"], lambda preSkinned, drawn: {
            (first, second): drawn[second] if preSkinned[(first, second)] and drawn[first] else [] for first, second in CROSS}, "crossSections")),
        named("cross", FRB.GraphVarApply(["drawState", "preSkinned", "crossSections"], lambda state, preSkinned, sections: {
            pair: {position for position, (ib, vb0, _) in state.items() if position[0] in sections[pair] and vb0 in preSkinned[pair] and ib is not None}
            for pair in CROSS}, "crossDraws")),
        named("cross", FRB.GraphVarApply(["drawState", "crossDraws"], lambda state, crossDraws: {
            pair: {state[position][0] for position in positions} for pair, positions in crossDraws.items()}, "crossIbs")),
        # ---- the mod's own command lists that bind a texture (a ps-tN or ZZMI texture line, or the SetTextures call)
        named("cross", FRB.GraphVarApply([SECTIONS, "own"], lambda rows, own: {r.section for r in rows
            if r.section in own and r.section.lower().startswith(K.CommandList.lower()) and (
                (r.key.strip().lower().startswith(ZZMI_TEXTURE.lower()) and len(r.key.strip()) > len(ZZMI_TEXTURE))
                or (r.key.strip().lower().startswith("ps-t") and len(r.key.strip()) > 4)
                or (r.key.strip().lower() == K.Run and r.value.strip().lower() == SET_TEXTURES.lower()))}, "texLists")),
        named("cross", FRB.GraphVarApply([SECTIONS, "preSkinned", "crossSections", "crossDraws", "crossIbs", "texLists"], lambda rows, preSkinned, sections, crossDraws, crossIbs, texLists: {
            pair: crossDraws[pair] | {(r.section, r.position, r.line) for r in rows if (r.section in sections[pair] and (
                r.key.strip().lower() == K.Ib
                or (r.key.strip().lower() in (K.Vb0, "vb3") and N.removeRefPrefix(r.value) in preSkinned[pair])
                or (r.key.strip().lower().startswith(ZZMI_TEXTURE.lower()) and len(r.key.strip()) > len(ZZMI_TEXTURE))
                or (r.key.strip().lower().startswith("ps-t") and len(r.key.strip()) > 4)
                or (r.key.strip().lower() == K.Run and r.value.strip().lower() == SET_TEXTURES.lower())
                or (r.key.strip().lower() == K.Run and r.value.strip() in texLists)))
                or (r.section in texLists and any(q.section in sections[pair] and q.key.strip().lower() == K.Run and q.value.strip() == r.section for q in rows))}
            if crossIbs[pair] else set() for pair in CROSS}, "crossLines")),
        # ---- the mod's recolours of the Legs textures those draws read
        named("cross", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            (second, role): [n for n in own if first.get((n, K.Hash), "").lower() == hashes[(second, "tex_a_" + role)] and (n, K.This) in first]
            for _, second in CROSS for role in sorted(ROLE_REGS)}, "crossRecolours")),

        # ---- the hashes the mod recolours (`this =`), here and in every .ini linked to it
        named("recoloured", FRB.GraphVarApply([], lambda: {tpl.firstVal(K.Hash).lower() for ini in [iniFile, *iniFile.linkedInis()] for name, tpl in ini.getIfTemplates().items()
                                                           if K.Remap not in name and tpl.firstVal(K.Hash) is not None and tpl.firstVal(K.This) is not None}, "recoloured")),

        # ---- the extra objects: the mod's vertex count (they are pre-skinned after it), the sections drawing its first slot
        #      (they are drawn first in the first of them), and when the mod skips each -- under the conditions of its `handling =
        #      skip` lines on the object's ib (read off each such section's own graph); never when it skips it with no condition,
        #      or draws geometry of its own there
        #      The mod's pre-skin draws (`draw = <count>, 0` on its blend or position buffer): one per mesh variant it toggles
        named("extras", FRB.GraphVarApply(["own", "firstValue", "sourceHashes"], lambda own, first, hashes: {
            c: list(dict.fromkeys(r.value.strip() for n in own if first.get((n, K.Hash), "").lower() in {hashes[(c, "blend_vb")], hashes[(c, "position_vb")]}
                                  for r in C.rowsOf(iniFile.sectionGraph(n), K.Draw) if r.section == n)) for c in EXTRAS}, "drawCounts")),
        #      The mod's vertex count: its raised vertex limit, else its largest pre-skin draw
        named("extras", FRB.GraphVarApply(["own", "firstValue", "sourceHashes", "drawCounts"], lambda own, first, hashes, draws: {
            c: next((int(first[(n, "override_vertex_count")]) for n in own if first.get((n, K.Hash), "").lower() == hashes[(c, "draw_vb")]
                     and (n, "override_vertex_count") in first),
                    max((int(v.split(",")[0]) for v in draws[c] if v.split(",")[0].strip().isdigit()), default = None)) for c in EXTRAS}, "vertexCount")),
        named("extras", FRB.GraphVarApply(["onIb", "firstValue"], lambda onIb, first: {
            c: sorted((n for n in onIb[c] if first.get((n, K.MatchFirstIndex), "") == next(iter(SLOTS[c].values()))[0]), key = str.lower) for c in EXTRAS}, "firstSlotDrawn")),
        named("extras", FRB.GraphVarApply(["own", "firstValue"], lambda own, first: {
            (c, name): [r for n in own if first.get((n, K.Hash), "").lower() == ib for r in C.rowsOf(iniFile.sectionGraph(n), K.Handling)
                        if r.section == n and r.value.strip().lower() == K.Skip]
            for c in EXTRAS for name, ib, _, _ in EXTRAS[c]}, "skips")),
        named("extras", FRB.GraphVarApply(["own", "firstValue", "skips"], lambda own, first, skips: {
            (c, name): None if any((n, K.Ib) in first or (n, K.DrawIndexed) in first for n in own if first.get((n, K.Hash), "").lower() == ib)
                              or any(not r.guards or r.condition is None for r in skips[(c, name)])
                       else [FRB.IfPredPart.getIfPredStr(r.condition) for r in skips[(c, name)]]
            for c in EXTRAS for name, ib, _, _ in EXTRAS[c]}, "gates")),
    ])


# ============================================================================================================ fixer

def makeFixer(parser, toModName, modTypeId):
    """The fixer of the target component 'toModName' (MiyabiBlossomDress, ...), from the source component that lands on it"""
    c = next(c for c, t in ROUTES.items() if TARGET + t == toModName)
    t = ROUTES[c]
    iniFile = parser.iniFile
    z3, FROM, TO = iniFile.z3Ctx, iniFile.fromVersion, iniFile.toVersion
    found = parser.parseData.variables()          # what the parser read off the mod
    fromStride, toStride = TEXCOORD_STRIDES[c]
    borrowedStride = 24 if toStride == 20 else 20
    slots = [("", f"{c}_{slot}") for slot in SLOTS[c]]
    draws = bool(found["onIb"][c])

    # ---- the blend, through the vertex group row of the skin (the rows are keyed by the skin and its component)
    blend = FRB.VGRemapBlendReplace((0, "", f"{c}_RemapBlend"), S, FROM, TO, "blend", None, c, t)
    blend.rowModName = TARGET

    # ---- the band edit: each source band onto its target band, every decision from the ORIGINAL red (moves may permute)
    bands = [FRB.CppMaterialBandRemapFilter.Band(max(0, level - BAND_TOLERANCE), min(255, level + BAND_TOLERANCE), to)
             for level in BAND_LEVELS for to in [BAND_MOVES.get(c, {}).get(level, level)] if to != level]
    lightMaps = [(("", f"{c}_tex_lightmap"), K.This, "RemapTexLightMap")] + [ref for slot in SLOTS[c] for ref in [
        (("", f"{c}_{slot}"), ZZMI_TEXTURE + "LightMap", slot + "RemapTexLightMap"), (("", f"{c}_{slot}"), ROLE_REGS["lightmap"], slot + "RemapTexLightMapT")]]

    # ---- names (the tag after "TextureOverride", to keep 3DMigoto's run order) and hashes
    rename = {kind: FRB.GraphRename(lambda name, fn = fn: N.getRunOrderName(name, fn(name, toModName)))
              for kind, fn in [("fix", N.getRemapFixName), ("ib", N.getRemapIbName), ("blend", N.getRemapBlendName)]}
    hashRemap = FRB.RegAssetRemap({K.Hash: (S.hashes, "HashNotFound")}, toModName, SOURCE + c, FROM, TO)
    doubled = set().union(*[found["doubled"][(first, second)] for first, second in CROSS if first == c])

    # ---- her game texture for each role the mod recolours by no hash: an override of the fix's own on the target's hash --
    #      or, where the mod recolours it (maybe only under a toggle), bound FIRST in each copy that recolours it
    fallbacks = [(role, ROLE_NAMES[role], src, dst) for kind, role, fallback in TEXTURES[c] if fallback and draws
                 for src, dst in [(S.hashes.get([SOURCE + c, kind], FROM, False), S.hashes.get([TARGET + t, kind], FROM, False))]
                 if src is not None and dst is not None]
    recoloured = [(role, Role) for role, Role, src, _ in fallbacks if src.lower() in found["recoloured"]]
    overrides = [(K.TextureOverride + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file),
                  [(K.Hash, dst), (K.This, K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file))])
                 for role, Role, _, dst in fallbacks if (role, Role) not in recoloured]
    raws = [(K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + "Raw", [(K.Filename, FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + "Raw.dds")])
            for role, Role, _, _ in fallbacks if role == "lightmap" and bands]
    downloads = {K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file): FRB.FileDownloadCreate.File(
                     file = FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + ".dds", url = FRB.DownloadTools.url(*DOWNLOADS, SOURCE + c, "A" + Role, ".dds"),
                     **({"texEdit": FRB.TexEditor(filters = [FRB.CppMaterialBandRemapFilter(bands, "", 0)], compress = False, mipmaps = True),
                         "rawFile": FRB.DownloadTools.perIniName(toModName, Role, iniFile.file) + "Raw.dds"} if role == "lightmap" and bands else {}))
                 for role, Role, _, _ in fallbacks}
    downloadSources = [("", f"{c}_tex_{role}") for role, _ in recoloured] + ([("", f"{c}_fallback")] if overrides else [])

    # ---- the Body draws made from the Legs slot: the Legs copies null the ib a cross draw binds, and the Body's first own
    #      section runs the moved lines (and the mod's recolours of the Legs textures, by register) at its END
    moved = [(first, second) for first, second in CROSS if first == c and found["crossLines"][(first, second)] and found["drawn"][first]]
    into = {first: N.getRunOrderName(found["drawn"][first][0], N.getRemapFixName(found["drawn"][first][0], toModName)) for first, _ in moved}
    crossTex = [(second, role) for _, second in moved for role in sorted(ROLE_REGS) if found["crossRecolours"][(second, role)]]
    crossCopies = [(first, second, slot) for first, second in moved for slot in SLOTS[second]]
    listGraphs = [("", f"{c}_crossTex_{role}") for _, role in crossTex] + [("", f"{c}_cross_{slot}") for _, _, slot in crossCopies]

    # ---- each pass's pixel shader: the target draw's DrawPasses row at the run's target version
    passShaders = [TT.getDrawPass(obj, drawPass + ".ps", TO, required = True) for _, obj, drawPass, _ in PASSES]

    # ---- her own Legs material table, per pass:  if ps == <main> / ps-cb3 = <its copy> / else if ps == <outline> / ... / endif
    #      -- the copy taken at the newest version at or below the run's target version (the newest when none is given)
    frozen = []
    for reg, perPass, versions in (FROZEN.get(c, []) if draws else []):
        taken = max((v for v in map(FRB.Version.parse, versions) if v is not None and (TO is None or v <= TO)), default = None)
        if taken is not None:
            frozen.append((reg, perPass, FRB.DownloadTools.versionFolder(taken)))
    # ---- her game textures every draw of hers reads (her matcap):  <reg> = <her download>
    gameTextures = GAME_TEXTURES.get(c, []) if draws else []
    gameTextureText = [FRB.SectionText(z3, "").key(reg, K.Resource + FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file)).build()
                       for role, reg in gameTextures]
    frozenText = []
    for reg, perPass, _ in frozen:
        text = FRB.SectionText(z3, "")
        for n, (index, file) in enumerate(perPass):
            (text.orElseIf if n else text.open)(f"ps == {index}").key(reg, K.Resource + FRB.DownloadTools.perIniName(toModName, file, iniFile.file))
        frozenText.append(text.close().build())

    # ---- her hair accessories: pre-skinned after the mod's mesh (stream-out APPENDS, so they land at vertex N, the mod's
    #      vertex count, every mesh variant padded up to it), the vertex limit raised by their count, and drawn FIRST in the first object copy -- before the mod's
    #      own bindings, so they read the game's textures -- in the passes the game draws them in, with base vertex N and a
    #      texcoord padded with N empty entries. A mod's `handling = skip` on one (under its condition) skips it
    tags = FRB.ShaderFilterTags()
    for shader, (_, _, _, index) in zip(passShaders, PASSES):
        tags.add(shader, index)
    count = found["vertexCount"].get(c) if c in EXTRAS else None
    drawnFirst = found["firstSlotDrawn"].get(c) if c in EXTRAS else None
    extras = [(name, ib, vertices, indices, found["gates"][(c, name)]) for name, ib, vertices, indices in EXTRAS.get(c, [])
              if draws and count is not None and drawnFirst and found["gates"][(c, name)] is not None]
    bak, pad = K.Resource + toModName + K.Remap + "Vb1Bak", K.Resource + FRB.DownloadTools.perIniName(toModName, "AccessoryTexcoord", iniFile.file)
    preSkinKeys = [kvp for name, _, vertices, _, _ in extras for kvp in [
        (K.Vb0, K.Resource + FRB.DownloadTools.perIniName(toModName, name + "Position", iniFile.file)),
        (K.Vb1, K.Resource + FRB.DownloadTools.perIniName(toModName, name + "Texcoord", iniFile.file)),
        ("vb2", K.Resource + FRB.DownloadTools.perIniName(toModName, name + "Blend", iniFile.file)), (K.Draw, f"{vertices}, 0")]]
    #      After each of the mod's pre-skin draws: the stream-out padded up to its vertex count first, so a mesh variant with
    #      fewer vertices leaves them at the same base vertex
    preSkins = [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").keys(([(K.Draw, f"{count - int(value.split(',')[0])}, {int(value.split(',')[0])}")]
                                                                   if int(value.split(",")[0]) < count else []) + preSkinKeys).build(),
                                     FRB.RegIfTemplateAdd.Position.AfterKey, K.Draw, value)
                for value in (found["drawCounts"].get(c, []) if c in EXTRAS else []) if value.split(",")[0].strip().isdigit() and preSkinKeys]
    drawText = (FRB.SectionText(z3, "").keys([(f"local $remap{name.lower()}", "") for name, *_ in extras])
                .open(tags.condition("ps", [tag.shaderHash for tag in tags.tags()])).keys([(bak, "ref vb1"), (K.Vb1, pad)]))
    base = count
    for name, _, vertices, indices, gates in extras:
        drawText.key(f"$remap{name.lower()}", "1")
        for gate in gates:
            drawText.open(gate).key(f"$remap{name.lower()}", "0").close()
        drawText.open(f"$remap{name.lower()} == 1").keys([(K.Ib, K.Resource + FRB.DownloadTools.perIniName(toModName, name + "IB", iniFile.file)),
                                                         (K.DrawIndexed, f"{indices}, 0, {base}")]).close()
        base += vertices
    drawText = drawText.key(K.Vb1, bak).close().build()
    extraFiles = [("Position", K.Vb0, [("", f"{c}_blend"), ("", f"{c}_position")], ".buf", [(K.Type, "Buffer"), (K.Stride, str(POSITION_STRIDE))]),
                  ("Texcoord", K.Vb1, [("", f"{c}_blend"), ("", f"{c}_position")], ".buf", [(K.Type, "Buffer"), (K.Stride, "20")]),
                  ("Blend", "vb2", [("", f"{c}_blend"), ("", f"{c}_position")], ".buf", [(K.Type, "Buffer"), (K.Stride, str(BLEND_STRIDE))]),
                  ("IB", K.Ib, [slots[0]], ".ib", [(K.Type, "Buffer"), (K.Format, "DXGI_FORMAT_R32_UINT")])]

    # ---- the pass filters both of those use, once per .ini: by the first component that needs them and that the mod draws
    owner = next((d for d in ROUTES if (d in EXTRAS or d in FROZEN) and found["onIb"][d]), None)
    passFilters = [tags.section(i, "ShaderOverride" + TARGET + K.Remap + label) for i, tag in enumerate(tags.tags())
                   for shader, (label, _, _, _) in zip(passShaders, PASSES) if shader == tag.shaderHash]

    return FRB.MigotoFixer(parser, modsToFix = [toModName], copyPreamble = FRB.IniComments.GIMIObjMergerPreamble, graphGroupEdits = [
        # ---- 1. the lines a Body mesh drawn from the Legs slot carries, copied before the remap drops the Legs graphs
        *[named("crossCopy", FRB.GraphCopy((0, "", f"{second}_{slot}"), (0, "", f"{c}_cross_{slot}"),
                lambda section, part, i, lines = found["crossLines"][(first, second)]: (section.name, [p.id for p in section.parts].index(part.id), i) in lines))
          for first, second, slot in crossCopies],

        # ---- 2. this component's graphs only: every other component's are another fixer's
        named("remap", FRB.GraphGroupRemap({**{(0, "", f"{d}_{obj}"): [(0, "", f"{d}_{obj}", lambda name: name)] if d == c else []
                                               for d in ROUTES for obj in OBJS[d]},
                                            **{(0, "", f"{c}_cross_{slot}"): [(0, "", f"{c}_cross_{slot}", lambda name: name)] for _, _, slot in crossCopies}})),

        # ---- 3. the blend, wherever the component's sections bind it (a mod may pre-skin from the Blend or the Position
        #         section); the texcoord where the two strides differ, and one a section borrows from another component
        named("blend", FRB.ResRegCollect({(0, "", f"{c}_blend"): "vb2", (0, "", f"{c}_position"): "vb2"}, {K.Blend: blend})),
        *([named("texcoord", FRB.ResRegCollect({(0, "", f"{c}_texcoord"): K.Vb1},
            {"texcoord": FRB.BufRestrideReplace((0, "", f"{c}_RemapTexcoord"), "texcoord", TEXCOORD_LAYOUT[fromStride], TEXCOORD_LAYOUT[toStride], TEXCOORD_FILL)},
            resPredicates = {(0, "", f"{c}_texcoord"): lambda reg, value, data: found["strides"].get(N.removeRefPrefix(value), fromStride) == fromStride}))]
          if fromStride != toStride else []),
        named("texcoord", FRB.ResRegCollect({(0, *g): K.Vb1 for g in slots + [("", f"{c}_blend"), ("", f"{c}_position")]},
            {"texcoord": FRB.BufRestrideReplace((0, "", f"{c}_RemapBorrowedTexcoord"), "texcoord", TEXCOORD_LAYOUT[borrowedStride], TEXCOORD_LAYOUT[toStride], TEXCOORD_FILL)},
            resPredicates = {(0, *g): lambda reg, value, data: found["strides"].get(N.removeRefPrefix(value)) == borrowedStride
                             for g in slots + [("", f"{c}_blend"), ("", f"{c}_position")]})),
        *([named("texcoord", FRB.GraphGroupEdit([{("", f"{c}_RemapTexcoord"): [FRB.RegNewVals({K.Stride: str(toStride)})]}]))] if fromStride != toStride else []),
        named("texcoord", FRB.GraphGroupEdit([{("", f"{c}_RemapBorrowedTexcoord"): [FRB.RegNewVals({K.Stride: str(toStride)})]}])),

        # ---- 4. THE BAND EDIT on every light map the component binds: the `ref` comes off for the collect (which looks the
        #         value up as a section name) and goes back on (without it 3DMigoto COPIES the resource); a `ref <variable>`
        #         names no file and is left alone
        *([named("bands", FRB.GraphGroupEdit([{slot: [FRB.RegNewVals({ZZMI_TEXTURE + "LightMap": FRB.FromOldVal(lambda old, modType: N.removeRefPrefix(old))})] for slot in slots}]))]
          + [named("bands", FRB.ResRegCollect({(0, *graph): reg},
                {"lightMap": FRB.TexReplace((0, "", f"{c}_{resName}"), FRB.TexEditor(filters = [FRB.CppMaterialBandRemapFilter(bands, "", 0)], compress = False, mipmaps = True),
                                            "resourceRemapTexEdit", resSubType = t + "LightMap")},
                resPredicates = {(0, *graph): lambda reg, value, data: not value.strip().lower().startswith("ref ")}))
             for graph, reg, resName in lightMaps]
          + [named("bands", FRB.GraphGroupEdit([{slot: [FRB.RegNewVals({ZZMI_TEXTURE + "LightMap": FRB.FromOldVal(
                lambda old, modType: old if N.removeRefPrefix(old).lower() == K.Null else "ref " + N.removeRefPrefix(old))})] for slot in slots}]))]
          if bands else []),

        # ---- 5. a draw the other component's sections also make from the same ib draws nothing; then names, hashes, each
        #         slot's first index and count, and the draw stride (Position + Texcoord + Blend: the target's)
        *([named("noDouble", FRB.GraphGroupEdit([{g: [FRB.RegNewVals({K.DrawIndexed: "0, 0, 0"})] for g in [("", f"{c}_ib")] + slots}],
            keyFilters = [{g: lambda data, modType, ini: FRB.Ranges.createFromSet({line for section, part, line in doubled
                                                                                  if section == data.sectionName and part == [p.id for p in data.section.parts].index(data.part.id)})
                           for g in [("", f"{c}_ib")] + slots}]))] if doubled else []),
        named("objects", FRB.GraphGroupEdit([{
            ("", f"{c}_ib"): [rename["ib"], hashRemap],
            ("", f"{c}_blend"): [rename["blend"], hashRemap],
            ("", f"{c}_texcoord"): [rename["fix"], hashRemap],
            ("", f"{c}_vertexlimit"): [rename["fix"], hashRemap, FRB.RegNewVals({"override_byte_stride": str(POSITION_STRIDE + toStride + BLEND_STRIDE)})],
            ("", f"{c}_position"): [rename["fix"], hashRemap],
            **{("", f"{c}_{slot}"): [rename["fix"], hashRemap, FRB.RegNewVals({K.MatchFirstIndex: index, "match_index_count": str(indexCount)})]
               for slot, (_, index, indexCount) in SLOTS[c].items()},
            **{("", f"{c}_tex_{role}"): [rename["fix"], hashRemap] for _, role, _ in TEXTURES[c]}}])),

        # ---- 6. her game textures: the overrides, the raw light map downloads (an undo deletes what the fix's sections name),
        #         the binding first in each recolouring copy, and the downloads behind every `this` naming one
        *([named("fallbacks", FRB.GraphCreate((0, "", f"{c}_fallback"), plainSections = overrides))] if overrides else []),
        *([named("fallbacks", FRB.GraphCreate((0, "", f"{c}_fallbackRaw"), plainSections = raws))] if raws else []),
        *([named("fallbacks", FRB.GraphGroupEdit(
            [{("", f"{c}_tex_{role}"): [FRB.RegIfTemplateAdd(FRB.SectionText(z3, "").key(K.This, K.Resource + FRB.DownloadTools.perIniName(toModName, Role, iniFile.file)).build(),
                                                             FRB.RegIfTemplateAdd.Position.AfterKey, K.Hash)] for role, Role in recoloured}],
            keyFilters = [{("", f"{c}_tex_{role}"): lambda data, modType, ini: FRB.Ranges.createFull() if data.section.firstVal(K.This) is not None else FRB.Ranges.createEmpty()
                           for role, _ in recoloured}]))] if recoloured else []),
        *([named("fallbacks", FRB.ResRegCollect({(0, *g): K.This for g in downloadSources}, {"download": FRB.FileDownloadCreate((0, "", f"{c}_fallbackDL"), downloads)},
                                                resPredicates = {(0, *g): lambda reg, value, data: N.removeRefPrefix(value) in downloads for g in downloadSources}))]
          if downloads else []),

        # ---- 7. the Body draws made from the Legs slot
        *[named("cross", FRB.GraphGroupEdit([{("", f"{second}_{slot}"): [FRB.RegNewVals({K.Ib: FRB.FromOldVal(
            lambda old, modType, ibs = found["crossIbs"][(first, second)]: K.Null if N.removeRefPrefix(old) in ibs else old)})] for slot in SLOTS[second]}]))
          for first, second in CROSS if second == c and found["crossLines"][(first, second)]],
        *[step for second, role in crossTex for step in [
            named("cross", FRB.GraphCreate((0, "", f"{c}_crossTex_{role}"), graph = lambda names = found["crossRecolours"][(second, role)]:
                  FRB.IniSectionGraph({n: iniFile.getIfTemplates()[n] for n in names}, names))),
            named("cross", FRB.GraphFilter([(0, "", f"{c}_crossTex_{role}")], lambda section, part, i: part.getByInd(i)[0].strip().lower() == K.This)),
            named("cross", FRB.GraphGroupEdit([{("", f"{c}_crossTex_{role}"): [FRB.RegRemap({K.This: [ROLE_REGS[role]]})]}]))]],
        *([named("cross", FRB.GraphGroupEdit([{g: [FRB.GraphRename(lambda name: "CommandList" + toModName + K.Remap + "Cross"
                                                                   + (name[len(K.TextureOverride):] if name.startswith(K.TextureOverride)
                                                                      else name[len(K.CommandList):] if name.startswith(K.CommandList) else name))] for g in listGraphs}]))]
          + [named("cross", FRB.GraphInherit((0, *slots[0]), (0, *g), K.Run, True,
                                             partFilter = lambda data, modType, ini: FRB.Ranges.createFull() if data.sectionName == into[c] else FRB.Ranges.createEmpty(),
                                             adder = lambda graph, kvps, ini, modType, modName: FRB.RegBottomAdd(kvps))) for g in listGraphs]
          if listGraphs else []),

        # ---- 8a. her own Legs material table, per pass, after each drawn copy's first index
        *([named("frozen", FRB.GraphGroupEdit([{slot: [FRB.RegIfTemplateAdd(text, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex) for text in frozenText]
                                                for slot in slots}]))]
          + [named("frozen", FRB.ResRegCollect({(0, *slot): reg for slot in slots},
                {"extra": FRB.FileDownloadCreate((0, "", f"{c}_frozenDL{n}"), {
                    K.Resource + FRB.DownloadTools.perIniName(toModName, file, iniFile.file): FRB.FileDownloadCreate.File(
                        [(K.Type, "Buffer")], FRB.DownloadTools.perIniName(toModName, file, iniFile.file) + ".buf", FRB.DownloadTools.url(*DOWNLOADS[:2], folder, SOURCE, file, ".buf"))
                    for _, file in perPass})},
                resPredicates = {(0, *slot): lambda reg, value, data, names = {K.Resource + FRB.DownloadTools.perIniName(toModName, file, iniFile.file) for _, file in perPass}:
                                 N.removeRefPrefix(value) in names for slot in slots}))
             for n, (reg, perPass, folder) in enumerate(frozen)]
          if frozen else []),

        # ---- 8b. her hair accessories
        *([named("extras", FRB.GraphGroupEdit([{
            ("", f"{c}_blend"): preSkins,
            ("", f"{c}_position"): preSkins,
            ("", f"{c}_vertexlimit"): [FRB.RegNewVals({"override_vertex_count": FRB.FromOldVal(lambda old, modType: str(base) if old.strip() == str(count) else old)})],
            slots[0]: [FRB.RegIfTemplateAdd(drawText, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex)]}],
            keyFilters = [{slots[0]: lambda data, modType, ini, into = N.getRunOrderName(drawnFirst[0], N.getRemapFixName(drawnFirst[0], toModName)):
                           FRB.Ranges.createFull() if data.sectionName == into else FRB.Ranges.createEmpty()}]))]
          + [named("extras", FRB.ResRegCollect({(0, *g): reg for g in graphs}, {"extra": FRB.FileDownloadCreate((0, "", f"{c}_extraDL{kind}"), {
                K.Resource + FRB.DownloadTools.perIniName(toModName, name + kind, iniFile.file): FRB.FileDownloadCreate.File(
                    keys, FRB.DownloadTools.perIniName(toModName, name + kind, iniFile.file) + ext,
                    FRB.DownloadTools.url(*DOWNLOADS, SOURCE, name + ("A" if kind == "IB" else kind), ext)) for name, *_ in extras})},
                resPredicates = {(0, *g): lambda reg, value, data, kind = kind: N.removeRefPrefix(value) in {
                    K.Resource + FRB.DownloadTools.perIniName(toModName, name + kind, iniFile.file) for name, *_ in extras} for g in graphs}))
             for kind, reg, graphs, ext, keys in extraFiles]
          + [named("extras", FRB.ResRegCollect({(0, *slots[0]): K.Vb1}, {"extra": FRB.FileAddCreate((0, "", f"{c}_extraPad"), {
                pad: FRB.FileAddCreate.File([(K.Type, "Buffer"), (K.Stride, "20")], FRB.DownloadTools.perIniName(toModName, "AccessoryTexcoord", iniFile.file) + ".buf",
                                            bytes = bytes(20 * count),
                                            appendFiles = [FRB.DownloadTools.perIniName(toModName, name + "Texcoord", iniFile.file) + ".buf" for name, *_ in extras])})},
                resPredicates = {(0, *slots[0]): lambda reg, value, data: N.removeRefPrefix(value) == pad})),
             named("extras", FRB.GraphCreate((0, "", f"{c}_extraBak"), plainSections = [(bak, [])]))]
          if extras else []),

        # ---- 8c. her game textures, after each drawn copy's first index (so before her hair accessories too)
        *([named("gameTextures", FRB.GraphGroupEdit([{slot: [FRB.RegIfTemplateAdd(text, FRB.RegIfTemplateAdd.Position.AfterKey, K.MatchFirstIndex) for text in gameTextureText]
                                                      for slot in slots}])),
           named("gameTextures", FRB.ResRegCollect({(0, *slot): [reg for _, reg in gameTextures] for slot in slots},
                {"extra": FRB.FileDownloadCreate((0, "", f"{c}_gameTexturesDL"), {
                    K.Resource + FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file): FRB.FileDownloadCreate.File(
                        [], FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file) + ".dds", FRB.DownloadTools.url(*DOWNLOADS, SOURCE, ROLE_NAMES[role], ".dds"))
                    for role, _ in gameTextures})},
                resPredicates = {(0, *slot): lambda reg, value, data, names = {K.Resource + FRB.DownloadTools.perIniName(toModName, ROLE_NAMES[role], iniFile.file) for role, _ in gameTextures}:
                                 N.removeRefPrefix(value) in names for slot in slots}))]
          if gameTextures else []),

        # ---- 8d. the pass filters
        *([named("passFilters", FRB.GraphCreate((0, "", f"{c}_passFilters"), z3 = z3, sectionsOf = lambda group: passFilters if group == 0 else []))]
          if owner == c and (frozen or extras) else []),
    ])


def fix(folder, downloadMode = FRB.DownloadMode.Normal, fromVersion = None, toVersion = None):
    """Fixes the mods under 'folder' from SOURCE to every component of TARGET with this parser and its fixers"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    for t in ROUTES.values():
        FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET + t, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode, fromModTypeIds = {S.modTypeId},
                                   **({"fromVersion": fromVersion} if fromVersion else {}), **({"toVersion": toVersion} if toVersion else {}))
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    args = argparse.ArgumentParser()
    args.add_argument("folder")
    args.add_argument("--download", default = "Disabled", help = "the run's download mode: Disabled (the default), Normal or Always")
    args = args.parse_args()
    stats = fix(os.path.abspath(args.folder), getattr(FRB.DownloadMode, args.download.capitalize()))
    for path, error in stats.ini.skipped.items():
        print("SKIPPED", path, error)
