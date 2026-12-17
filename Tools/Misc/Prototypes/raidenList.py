#
# ===== raidenList =====
#
# Raiden -> RaidenBoss at GI 6.1, from the API alone. The boss draws Raiden's own model -- the same hashes, the same
# index windows -- and only its blend weights differ, so this is a fix IN PLACE: each object's sections are copied under
# the fix's names and the mod's own commented out. The parser is a GIMIParser with a classifier and an empty list; the
# fixer a GIMIFixer with ONE list:
#
#   * the blend remapped onto the boss's vertex groups, its hash the boss's
#   * every ORFix / NNFix call of the mod removed, and NNFix called again before each draw
#   * the face's diffuse and light map registers swapped (GI 6.x reads them the other way round)
#
#   py -3 raidenList.py <mod folder>          fixes the folder with this parser and fixer
#   (Tools/Misc/Diagnostics/listAB.py compares it with the compiled fix)
#

import sys

import FixRaidenBoss2 as FRB


K, N = FRB.IniKeywords, FRB.IniNamingTools
named = FRB.BaseIniGraphGroupEdit.named      # a step's name, the compiled list's

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "Raiden", "RaidenBoss"
COMPILED_TARGETS = None      # RaidenBoss is a target-only type: no registered mod type to name

# her drawn objects (one ib, told apart by match_first_index); her blend; her face's diffuse (its own hash)
DRAWN = [("", "head"), ("", "body"), ("", "dress")]
BLEND, FACE = ("", FRB.GIMISteps.BlendObj), ("", FRB.GIMISteps.FaceObj)
OBJS = DRAWN + [BLEND, FACE]

# ============================================================================================ what the data implies

FRB.CppGlobalModTypes.registerAll()
CHAR = next(modType for modType in FRB.CppGlobalModTypes.all() if modType.name == SOURCE)
BLEND_KEY = next(key for key, kind in FRB.GIMIParser.hashObjects() if kind == BLEND[1])     # the hash type naming her Blend.buf


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    # by its own hash type: the blend and the face's diffuse; by ib + match_first_index: the drawn objects
    classifier = FRB.GIMISectionClassifier({BLEND_KEY: BLEND, FRB.GIMIParser.faceDiffuseHashKey(): FACE}, CHAR.hashes,
                                           {FRB.GIMIParser.ibHashKey(): {obj: obj for obj in DRAWN}}, CHAR.indices, iniFile.fromVersion)
    return FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classifier], disjointModObjs = False,
                          modTypeId = modTypeId, commandEdits = [])


# ============================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    fromVersion, toVersion = iniFile.fromVersion, iniFile.toVersion
    window = FRB.GIMIObjPartFilter(CHAR.hashes, CHAR.indices, {FRB.GIMIParser.ibHashKey()}, fromVersion)   # reads which parts name her Blend.buf

    return FRB.GIMIFixer(parser, modsToFix = [toModName],
      hiddenModObjs = set(DRAWN + [FACE]),     # the mod's own sections are commented out: the fix's copies, on the same hashes, replace them
      graphGroupEdits = [
        # 1. the blend, onto the boss's vertex groups
        named("blendRemap", FRB.ResRegCollect(srcRegs = {(0, *BLEND): K.Vb1}, resEdits = {
              K.Blend: FRB.VGRemapBlendReplace((0, "", BLEND[1] + "RemapBlend"), CHAR, fromVersion, toVersion)},
              partPredicates = {(0, *BLEND): window.hashTypeParts(BLEND_KEY)},
              trackKeys = {(0, *BLEND): True}, keysToTrack = {(0, *BLEND): {K.Hash}})),

        # 2. every copied section its remap name
        named("renames", FRB.GraphGroupEdit([{
            **{obj: [FRB.GraphRename(lambda section: N.getRemapFixName(section, toModName))] for obj in DRAWN + [FACE]},
            BLEND: [FRB.GraphRename(lambda section: N.getRemapBlendName(section, toModName))]}])),

        # 3. every ORFix / NNFix call of the mod goes; step 4 calls NNFix again before each draw -- over each drawn
        #    object's whole sections (the compiled fix's object windows never applied: see GraphGroupEdit's keyFilters note)
        named("removeFixCalls", FRB.GraphGroupEdit([{obj: [FRB.RegRemove({K.Run: lambda _i, val: FRB.GIMIFixer.isFixLibraryCall(val)})]
                                                     for obj in DRAWN}])),
        named("fixCalls", FRB.GraphGroupEdit([{obj: [FRB.RegDelimitedAdd([(K.Run, K.NNFixPath)], {K.DrawIndexed: []})]
                                               for obj in DRAWN}])),

        # 5. the blend's hash the boss's (the drawn objects keep theirs: the boss draws Raiden's model)
        named("remapHashes", FRB.GraphGroupEdit([{BLEND: [FRB.RegAssetRemap({K.Hash: (CHAR.hashes, K.HashNotFound)}, toModName, SOURCE,
                                                                            fromVersion, toVersion)]}])),

        # 6. the face: GI 6.x reads its diffuse at ps-t1 and its light map at ps-t0 -- swapped on every part
        named("faceSwap", FRB.GraphGroupEdit([{FACE: [FRB.RegRemap({FRB.GIMIFixer.faceDiffuseReg(): [FRB.GIMIFixer.faceLightMapReg()],
                                                                    FRB.GIMIFixer.faceLightMapReg(): [FRB.GIMIFixer.faceDiffuseReg()]})]}])),
        ])


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from SOURCE to TARGET with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {CHAR.modTypeId})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
