#
# ===== amberList =====
#
# Amber -> AmberCN at GI 6.1, written as a PARSER and a FIXER that are each nothing but a list of the API's own edits --
# no makeGIMICharParser / GIMISteps, no template subclass. It is the acceptance test of the GI refactor: an API
# user reads this file top to bottom and knows what the fix does, and changes it by changing one step.
#
#   py -3 amberList.py <mod folder> [<mod folder> ...]    A/B: the compiled fix against this list, file by file
#
# What the fix does, in the order the list runs it:
#
#   parser
#     1. sort the .ini's sections into Amber's objects (head / body by their ib + match_first_index, and the
#        blend / position / texcoord / ib / draw / face sections by their hash)
#     2. prepare the downloads Amber's parts fall back on (each object's textures and ib, the face, the buffers)
#
#   fixer
#     1. remap the blend buffer onto AmberCN's vertex groups
#     2. point each object's match_first_index at AmberCN's
#     3. drop the mod's own ORFix / NNFix calls
#     4. rename every copied section to its remap name
#     5. move the shared drawindexed off the ib section and onto each drawn object
#     6. call NNFix before each draw
#     7. point every hash at AmberCN's
#     8. swap the face's diffuse and light map registers (GI 6.x reads them the other way round)
#

import os
import sys

from giListAB import FRB, modTypeOf, runAB


SOURCE, TARGET = "Amber", "AmberCN"
K = FRB.IniKeywords
N = FRB.IniNamingTools

DRAWN = [("", "head"), ("", "body")]                                       # the objects Amber draws
IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = [("", obj) for obj in ("ib", "blend", "position", "texcoord", "other", "face")]

# the hash types that name each object on their own
HASH_ONLY = {"ib": IB, "blend_vb": BLEND, "position_vb": POSITION, "texcoord_vb": TEXCOORD, "draw_vb": OTHER,
             "tex_face_diffuse": FACE}

# the strides of Amber's buffers
POSITION_STRIDE, BLEND_STRIDE, TEXCOORD_STRIDE = 40, 32, 12


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    source = modTypeOf(SOURCE)
    version = iniFile.fromVersion

    # ---- 1. classify: head and body share the 'ib' hash and differ by match_first_index; the rest by their hash ----
    classifier = FRB.GIMISectionClassifier(HASH_ONLY, source.hashes, {"ib": {obj: obj for obj in DRAWN}}, source.indices,
                                           version, hashNonVersionVals = [SOURCE, None])

    # ---- 2. the downloads: where a mod leaves a part out, the game's own file stands in ----
    # (GI/Amber/4_0 is the folder Amber's assets are published under)
    def download(kind, file, ext, resourceKVPs = None, downloadRefKVPs = None, refToSection = False):
        url = FRB.DownloadTools.url("GI", SOURCE, "4_0", SOURCE, file, ext)
        return FRB.DownloadData(kind, FRB.FileDownload(url, FRB.DownloadTools.fixedFileName(SOURCE, file, ext)),
                                refToSection, downloadRefKVPs or [], resourceKVPs or [])

    buffer = lambda stride: [("type", "Buffer"), ("stride", str(stride))]
    indexBuffer = [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")]
    downloads = {}
    for obj in DRAWN:
        name = obj[1].capitalize()
        downloads[obj] = {"ps-t0": download(name + "Diffuse", name + "Diffuse", ".dds", refToSection = True),
                          "ps-t1": download(name + "LightMap", name + "LightMap", ".dds", refToSection = True),
                          K.Ib: download(name + "Ib", name, ".ib", indexBuffer, refToSection = True)}
    downloads[FACE] = {"ps-t0": download("FaceDiffuse", "FaceDiffuse", ".dds")}
    downloads[BLEND] = {K.Vb1: download(K.Blend, "Blend", ".buf", buffer(BLEND_STRIDE),
                                        FRB.DownloadData.blendRefKVPs(source.getVertexCount(FRB.Version.parse("4.0"))))}
    downloads[POSITION] = {K.Vb0: download(K.Position, "Position", ".buf", buffer(POSITION_STRIDE))}
    downloads[TEXCOORD] = {K.Vb1: download(K.Texcoord, "Texcoord", ".buf", buffer(TEXCOORD_STRIDE))}

    return FRB.GIMIParser(iniFile, modObjs = DRAWN + [IB, BLEND, POSITION, TEXCOORD, OTHER, FACE],
                          objTargetFuncs = [classifier], downloads = downloads, disjointModObjs = False,
                          modTypeId = modTypeId)


# ========================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    source = modTypeOf(SOURCE)
    ini = parser._iniFile
    fromVersion, toVersion = ini.fromVersion, ini.toVersion
    objFilter = FRB.GIMIObjPartFilter(source.hashes, source.indices, {"ib"}, fromVersion)
    everyObj = DRAWN + [IB, BLEND, POSITION, TEXCOORD, OTHER, FACE]
    edits = lambda perObj, **kwargs: FRB.GraphGroupEdit([perObj], **kwargs)

    # ---- 1. the blend buffer, remapped onto AmberCN's vertex groups ----
    blendRemap = FRB.ResRegCollect(
        srcRegs = {(0, "", "blend"): K.Vb1},
        resEdits = {K.Blend: FRB.VGRemapBlendReplace((0, "", "blendRemapBlend"), source, fromVersion, toVersion)},
        partPredicates = {(0, "", "blend"): objFilter.hashTypeParts("blend_vb")},
        trackKeys = {(0, "", "blend"): True}, keysToTrack = {(0, "", "blend"): {K.Hash}})

    # ---- 2. each drawn object's match_first_index, AmberCN's ----
    firstIndex = edits({obj: [FRB.RegNewVals({K.MatchFirstIndex: source.indices.get([TARGET, *obj], toVersion, False)})]
                        for obj in DRAWN},
                       keyFilters = {obj: [objFilter.filter(obj)] for obj in DRAWN},
                       trackKeys = True, keysToTrack = {obj: objFilter.keysToTrack() for obj in DRAWN})

    # ---- 3. the mod's own ORFix / NNFix calls go: step 6 issues them again ----
    removeFixCalls = edits({obj: [FRB.RegRemove({K.Run: lambda _i, val: val.strip().lower() in
                                                 (K.ORFixPath.lower(), K.NNFixPath.lower())})] for obj in DRAWN})

    # ---- 4. every copied section takes its remap name ----
    rename = edits({**{obj: [FRB.GraphRename(lambda name: N.getRemapFixName(name, toModName))]
                       for obj in DRAWN + [OTHER, FACE]},
                    IB: [FRB.GraphRename(lambda name: N.getRemapIbName(name, toModName))],
                    BLEND: [FRB.GraphRename(lambda name: N.getRemapBlendName(name, toModName))],
                    POSITION: [FRB.GraphRename(lambda name: N.getRemapPositionName(name, toModName))],
                    TEXCOORD: [FRB.GraphRename(lambda name: N.getRemapTexcoordName(name, toModName))]})

    # ---- 5. the shared drawindexed moves off the ib section and onto each drawn object ----
    fillDrawIndexed = FRB.RegFillMissing(K.DrawIndexed, "auto")
    fillDrawIndexed.skipWhen = (K.Handling, "skip")
    moveDrawIndexed = edits({**{obj: [fillDrawIndexed] for obj in DRAWN}, IB: [FRB.RegRemove({K.DrawIndexed: None})]})

    # ---- 6. NNFix, once on each path before its draw ----
    nnFix = edits({obj: [FRB.RegDelimitedAdd([(K.Run, K.NNFixPath)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                             mode = FRB.RegDelimitedAddMode.PerPath)] for obj in DRAWN})

    # ---- 7. every hash, AmberCN's (the face keeps a hash AmberCN does not have) ----
    hashes = lambda notFound: FRB.RegAssetRemap({K.Hash: (source.hashes, notFound)}, toModName, SOURCE, fromVersion, toVersion)
    remapHashes = edits({**{obj: [hashes(K.HashNotFound)] for obj in everyObj if obj != FACE}, FACE: [hashes(None)]})

    # ---- 8. the face: GI 6.x reads its diffuse at ps-t1 and its light map at ps-t0 ----
    faceSwap = edits({FACE: [FRB.RegRemap({"ps-t0": ["ps-t1"], "ps-t1": ["ps-t0"]})]})

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = [blendRemap, firstIndex, removeFixCalls, rename, moveDrawIndexed,
                                                     nnFix, remapHashes, faceSwap],
                          modsToFix = [toModName])
    fixer.hiddenModObjs = {FACE}      # the mod's original face sections are commented out: the fix's copy replaces them
    fixer.keepAlive(objFilter)        # its part filters (steps 1 and the index step) borrow it
    return fixer


if __name__ == "__main__":
    sys.exit(runAB(SOURCE, TARGET, makeParser, makeFixer, sys.argv[1:]))
