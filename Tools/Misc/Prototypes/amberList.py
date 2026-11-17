#
# ===== amberList =====
#
# Amber -> AmberCN at GI 6.1, written as a PARSER and a FIXER that are each nothing but a list of the API's own edits --
# no GIMIClassicParser / GIMISteps, no template subclass. It is the acceptance test of the GI refactor: an API
# user reads this file top to bottom and knows what the fix does, and changes it by changing one edit.
#
#   py -3 amberList.py <mod folder> [<mod folder> ...]    A/B: the compiled fix against this list, file by file
#
# What the fix does, in the order the lists run it:
#
#   parser: the classic parser every classic character shares (giClassicList.py), over Amber's table below
#
#   fixer
#     1. declare and fetch each game file the parser referenced, and declare each linked file it bound
#     2. remap the blend buffer onto AmberCN's vertex groups
#     3. point each object's match_first_index at AmberCN's
#     4. drop the mod's own ORFix / NNFix calls
#     5. rename every copied section to its remap name
#     6. move the shared drawindexed off the ib section and onto each drawn object
#     7. call NNFix before each draw
#     8. point every hash at AmberCN's
#     9. swap the face's diffuse and light map registers (GI 6.x reads them the other way round)
#    10. write the copies of a sibling's toggles the recolours read
#

import sys

from giListAB import FRB, modTypeOf, runAB
from giClassicList import (K, N, IB, BLEND, POSITION, TEXCOORD, OTHER, FACE, Character, standardFiles, declareFiles,
                           declareRefs, carryToggles, edits)
import giClassicList


SOURCE, TARGET = "Amber", "AmberCN"
DRAWN = [("", "head"), ("", "body")]                                       # the objects Amber draws, in draw order

# Amber's table: her game files published under GI/Amber/4_0, her texcoord 12 bytes a vertex
VERTICES = modTypeOf(SOURCE).getVertexCount(FRB.Version.parse("4.0"))
AMBER = Character(SOURCE, DRAWN, standardFiles(DRAWN, blendStride = 32, texcoordStride = 12, vertices = VERTICES),
                  folder = "Amber", version = "4_0", prefix = "Amber")


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    return giClassicList.makeParser(iniFile, modTypeId, AMBER)


# ========================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    source = modTypeOf(SOURCE)
    ini = parser._iniFile
    fromVersion, toVersion = ini.fromVersion, ini.toVersion
    objFilter = FRB.GIMIObjPartFilter(source.hashes, source.indices, {"ib"}, fromVersion)

    # ---- 1. each game file the parser referenced: declared and fetched; then each linked .ini's file it bound ----
    declare = declareFiles(AMBER) + [declareRefs()]

    # ---- 2. the blend buffer, remapped onto AmberCN's vertex groups ----
    blendRemap = FRB.ResRegCollect(
        srcRegs = {(0, "", "blend"): K.Vb1},
        resEdits = {K.Blend: FRB.VGRemapBlendReplace((0, "", "blendRemapBlend"), source, fromVersion, toVersion)},
        partPredicates = {(0, "", "blend"): objFilter.hashTypeParts("blend_vb")},
        trackKeys = {(0, "", "blend"): True}, keysToTrack = {(0, "", "blend"): {K.Hash}})

    # ---- 3. each drawn object's match_first_index, AmberCN's ----
    firstIndex = edits({obj: [FRB.RegNewVals({K.MatchFirstIndex: source.indices.get([TARGET, *obj], toVersion, False)})]
                        for obj in DRAWN},
                       keyFilters = {obj: [objFilter.filter(obj)] for obj in DRAWN},
                       trackKeys = True, keysToTrack = {obj: objFilter.keysToTrack() for obj in DRAWN})

    # ---- 4. the mod's own ORFix / NNFix calls go: step 7 issues them again ----
    removeFixCalls = edits({obj: [FRB.RegRemove({K.Run: lambda _i, val: val.strip().lower() in
                                                 (K.ORFixPath.lower(), K.NNFixPath.lower())})] for obj in DRAWN})

    # ---- 5. every copied section takes its remap name ----
    rename = edits({**{obj: [FRB.GraphRename(lambda name: N.getRemapFixName(name, toModName))]
                       for obj in DRAWN + [OTHER, FACE]},
                    IB: [FRB.GraphRename(lambda name: N.getRemapIbName(name, toModName))],
                    BLEND: [FRB.GraphRename(lambda name: N.getRemapBlendName(name, toModName))],
                    POSITION: [FRB.GraphRename(lambda name: N.getRemapPositionName(name, toModName))],
                    TEXCOORD: [FRB.GraphRename(lambda name: N.getRemapTexcoordName(name, toModName))]})

    # ---- 6. the shared drawindexed moves off the ib section and onto each drawn object ----
    fillDrawIndexed = FRB.RegFillMissing(K.DrawIndexed, "auto")
    fillDrawIndexed.skipWhen = (K.Handling, "skip")
    moveDrawIndexed = edits({**{obj: [fillDrawIndexed] for obj in DRAWN}, IB: [FRB.RegRemove({K.DrawIndexed: None})]})

    # ---- 7. NNFix, once on each path before its draw ----
    nnFix = edits({obj: [FRB.RegDelimitedAdd([(K.Run, K.NNFixPath)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                             mode = FRB.RegDelimitedAddMode.PerPath)] for obj in DRAWN})

    # ---- 8. every hash, AmberCN's (the face keeps a hash AmberCN does not have) ----
    hashes = lambda notFound: FRB.RegAssetRemap({K.Hash: (source.hashes, notFound)}, toModName, SOURCE, fromVersion, toVersion)
    remapHashes = edits({**{obj: [hashes(K.HashNotFound)] for obj in AMBER.every if obj != FACE}, FACE: [hashes(None)]})

    # ---- 9. the face: GI 6.x reads its diffuse at ps-t1 and its light map at ps-t0 ----
    faceSwap = edits({FACE: [FRB.RegRemap({"ps-t0": ["ps-t1"], "ps-t1": ["ps-t0"]})]})

    # ---- 10. the copies of a sibling's toggles the recolours read, in every .ini the fix writes ----
    toggles = carryToggles()

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = declare + [blendRemap, firstIndex, removeFixCalls, rename,
                                                               moveDrawIndexed, nnFix, remapHashes, faceSwap, toggles],
                          modsToFix = [toModName])
    fixer.hiddenModObjs = {FACE}      # the mod's original face sections are commented out: the fix's copy replaces them
    fixer.keepAlive(objFilter)        # its part filters (steps 2 and 3) borrow it
    return fixer


if __name__ == "__main__":
    sys.exit(runAB(SOURCE, TARGET, makeParser, makeFixer, sys.argv[1:], download = "Normal"))
