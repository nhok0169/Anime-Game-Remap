#
# ===== ayakaList =====
#
# Ayaka -> AyakaSpringbloom at GI 6.1, written as a PARSER and a FIXER that are each nothing but a list of the API's
# own edits -- no GIMIClassicParser / GIMISteps, no template subclass. The second acceptance test of the GI
# refactor, after amberList.py: the same fix, plus the texture work Ayaka's skin needs.
#
#   py -3 ayakaList.py <mod folder> [<mod folder> ...]    A/B: the compiled fix against this list, file by file
#
# What the fix does, in the order the list runs it:
#
#   parser: the classic parser every classic character shares (giClassicList.py), over Ayaka's table below
#
#   fixer
#     0. declare and fetch each game file the parser referenced, and declare each linked file it bound
#     1. remap the blend buffer onto AyakaSpringbloom's vertex groups
#     2. edit three textures: the head's diffuse nearly transparent (alpha 1), the body's light map brighter
#        (alpha - 78), the dress's diffuse opaque (alpha 177)
#     3. point each object's match_first_index at AyakaSpringbloom's
#     4. drop the registers the skin does not read (the head's ps-t2, the body's ps-t3)
#     5. drop the mod's own ORFix / NNFix calls
#     6. move each texture up to the register the skin reads it from (the diffuse stays on ps-t0 and is also bound on
#        ps-t1, the light map moves to ps-t2, the body's metal map to ps-t3)
#     7. rename every copied section to its remap name
#     8. move the shared drawindexed off the ib section and onto each drawn object
#     9. call ORFix (head, body) or NNFix (dress) before each draw
#    10. point every hash at AyakaSpringbloom's
#    11. swap the face's diffuse and light map registers (GI 6.x reads them the other way round)
#    12. give the head and body the flat normal map the skin reads on ps-t0
#    13. write the copies of a sibling's toggles the recolours read
#

import sys

from giListAB import FRB, modTypeOf, runAB
from giClassicList import (K, N, IB, BLEND, POSITION, TEXCOORD, OTHER, FACE, Character, standardFiles, declareFiles,
                           declareRefs, carryToggles)
import giClassicList


SOURCE, TARGET = "Ayaka", "AyakaSpringBloom"
HEAD, BODY, DRESS = DRAWN = [("", "head"), ("", "body"), ("", "dress")]   # the objects Ayaka draws, in draw order

# Ayaka's table: her game files published under GI/Ayaka/4_0, her texcoord 20 bytes a vertex
VERTICES = modTypeOf(SOURCE).getVertexCount(FRB.Version.parse("4.0"))
AYAKA = Character(SOURCE, DRAWN, standardFiles(DRAWN, blendStride = 32, texcoordStride = 20, vertices = VERTICES),
                  folder = "Ayaka", version = "4_0", prefix = "Ayaka")

GAMMA = 1 / 2.2                  # the gamma an edited texture is saved with


def setAlpha(alpha):
    """A texture filter: every pixel's alpha set to 'alpha'"""
    def edit(texFile):
        FRB.TexEditor.setTransparency(texFile, alpha)
        texFile.info["gamma"] = GAMMA
    return edit


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    return giClassicList.makeParser(iniFile, modTypeId, AYAKA)


# ========================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    source = modTypeOf(SOURCE)
    ini = parser._iniFile
    fromVersion, toVersion = ini.fromVersion, ini.toVersion
    objFilter = FRB.GIMIObjPartFilter(source.hashes, source.indices, {"ib"}, fromVersion)
    edits = lambda perObj, **kwargs: FRB.GraphGroupEdit([perObj], **kwargs)
    graph = lambda obj: (0, *obj)

    # ---- 0. each game file the parser referenced: declared and fetched; then each linked .ini's file it bound ----
    declare = declareFiles(AYAKA) + [declareRefs()]

    # ---- 1. the blend buffer, remapped onto AyakaSpringbloom's vertex groups ----
    blendRemap = FRB.ResRegCollect(
        srcRegs = {graph(BLEND): K.Vb1},
        resEdits = {K.Blend: FRB.VGRemapBlendReplace((0, "", "blendRemapBlend"), source, fromVersion, toVersion)},
        partPredicates = {graph(BLEND): objFilter.hashTypeParts("blend_vb")},
        trackKeys = {graph(BLEND): True}, keysToTrack = {graph(BLEND): {K.Hash}})

    # ---- 2. three texture edits, each on the file one register of one object binds ----
    def texEdit(obj, reg, name, filter):
        editor = FRB.TexEditor(filters = [filter])
        return FRB.ResRegCollect(srcRegs = {graph(obj): reg},
                                 resEdits = {obj[1]: FRB.TexReplace((0, "", obj[1] + "RemapTex" + name), editor,
                                                                    "resourceRemapTexEdit", resSubType = name,
                                                                    modObj = obj[1])})

    headDiffuse = texEdit(HEAD, "ps-t0", "TransparentDiffuse", setAlpha(1))
    bodyLightMap = texEdit(BODY, "ps-t1", "BrightLightMap", FRB.CppTransparencyAdjustFilter(-78).transform)
    dressDiffuse = texEdit(DRESS, "ps-t0", "OpaqueDiffuse", setAlpha(177))

    # ---- 3. each drawn object's match_first_index, AyakaSpringbloom's ----
    firstIndex = edits({obj: [FRB.RegNewVals({K.MatchFirstIndex: source.indices.get([TARGET, *obj], toVersion, False)})]
                        for obj in DRAWN},
                       keyFilters = {obj: [objFilter.filter(obj)] for obj in DRAWN},
                       trackKeys = True, keysToTrack = {obj: objFilter.keysToTrack() for obj in DRAWN})

    # ---- 4. the registers the skin does not read ----
    removeRegs = edits({HEAD: [FRB.RegRemove({"ps-t2": None})], BODY: [FRB.RegRemove({"ps-t3": None})]})

    # ---- 5. the mod's own ORFix / NNFix calls go: step 9 issues them again ----
    removeFixCalls = edits({obj: [FRB.RegRemove({K.Run: lambda _i, val: val.strip().lower() in
                                                 (K.ORFixPath.lower(), K.NNFixPath.lower())})] for obj in DRAWN})

    # ---- 6. each texture up to the register the skin reads it from ----
    remapRegs = edits({HEAD: [FRB.RegRemap({"ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})],
                       BODY: [FRB.RegRemap({"ps-t2": ["ps-t3"], "ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})]})

    # ---- 7. every copied section takes its remap name ----
    rename = edits({**{obj: [FRB.GraphRename(lambda name: N.getRemapFixName(name, toModName))]
                       for obj in DRAWN + [OTHER, FACE]},
                    IB: [FRB.GraphRename(lambda name: N.getRemapIbName(name, toModName))],
                    BLEND: [FRB.GraphRename(lambda name: N.getRemapBlendName(name, toModName))],
                    POSITION: [FRB.GraphRename(lambda name: N.getRemapPositionName(name, toModName))],
                    TEXCOORD: [FRB.GraphRename(lambda name: N.getRemapTexcoordName(name, toModName))]})

    # ---- 8. the shared drawindexed moves off the ib section and onto each drawn object ----
    fillDrawIndexed = FRB.RegFillMissing(K.DrawIndexed, "auto")
    fillDrawIndexed.skipWhen = (K.Handling, "skip")
    moveDrawIndexed = edits({**{obj: [fillDrawIndexed] for obj in DRAWN}, IB: [FRB.RegRemove({K.DrawIndexed: None})]})

    # ---- 9. ORFix (head, body) or NNFix (dress), once on each path before its draw ----
    fixCall = lambda path: FRB.RegDelimitedAdd([(K.Run, path)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                               mode = FRB.RegDelimitedAddMode.PerPath)
    fixCalls = edits({HEAD: [fixCall(K.ORFixPath)], BODY: [fixCall(K.ORFixPath)], DRESS: [fixCall(K.NNFixPath)]})

    # ---- 10. every hash, AyakaSpringbloom's (the face keeps a hash the skin does not have) ----
    hashes = lambda notFound: FRB.RegAssetRemap({K.Hash: (source.hashes, notFound)}, toModName, SOURCE, fromVersion, toVersion)
    remapHashes = edits({**{obj: [hashes(K.HashNotFound)] for obj in AYAKA.every if obj != FACE}, FACE: [hashes(None)]})

    # ---- 11. the face: GI 6.x reads its diffuse at ps-t1 and its light map at ps-t0 ----
    faceSwap = edits({FACE: [FRB.RegRemap({"ps-t0": ["ps-t1"], "ps-t1": ["ps-t0"]})]})

    # ---- 12. the flat normal map the skin reads on ps-t0, which Ayaka never had ----
    def normalMap(obj):
        create = FRB.TexCreate((0, "", obj[1] + "RemapTexAdd"), "NormalMap",
                               FRB.CppTexCreator(1024, 1024, FRB.Colours.NormalMapPurple1))
        return FRB.ResRegCollect(srcRegs = {graph(obj): "ps-t0"}, resEdits = {obj[1]: create})

    # ---- 13. the copies of a sibling's toggles the recolours read, in every .ini the fix writes ----
    toggles = carryToggles()

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = declare + [blendRemap, headDiffuse, bodyLightMap, dressDiffuse,
                                                               firstIndex, removeRegs, removeFixCalls, remapRegs, rename,
                                                               moveDrawIndexed, fixCalls, remapHashes, faceSwap,
                                                               normalMap(HEAD), normalMap(BODY), toggles],
                          modsToFix = [toModName])
    fixer.hiddenModObjs = {FACE}      # the mod's original face sections are commented out: the fix's copy replaces them
    fixer.keepAlive(objFilter)        # its part filters (steps 1 and the index step) borrow it
    return fixer


if __name__ == "__main__":
    sys.exit(runAB(SOURCE, TARGET, makeParser, makeFixer, sys.argv[1:], download = "Normal"))
