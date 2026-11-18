#
# ===== monaTable =====
#
# Mona -> MonaCN at GI 6.1 through the CONVENIENCE classes: her parse table handed to GIMIClassicParser.parser and her
# fix table to GIMIClassicFixer.fixer, each of which runs ONE list of the library's edits written out once for every
# classic GI character. monaList.py is the same fix with every edit written out here instead; the two are compared with
#
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/monaTable.py <mod folder> ...
#
#   py -3 monaTable.py <mod folder>          fixes the folder with this parser and fixer
#

import sys

import FixRaidenBoss2 as FRB


SOURCE, TARGET = "Mona", "MonaCN"
FRB.CppGlobalModTypes.registerAll()


# ======================================================================================================== parser

# her game files, published under GI/Mona/4_0 as Mona<Name>: the drawn objects' textures and index buffers, the face's
# diffuse, and the blend / position / texcoord buffers (texcoord 12 bytes a vertex)
parse = FRB.GIMIClassicParser.Table()
parse.modTypeId = FRB.ModTypeId.Mona
parse.folder, parse.version, parse.prefix = "Mona", "4_0", "Mona"
parse.drawnObjs = ["head", "body"]
parse.texcoordStride = 12


# ========================================================================================================= fixer

# each object stays itself (head -> head, body -> body); every other field is left empty, so its step changes nothing --
# the list still re-issues NNFix on each drawn object and swaps the face's registers
fix_ = FRB.GIMIClassicFixer.Table()
fix_.splits = FRB.GIMIClassicFixer.oneToOne(["head", "body"])

# and, unlike Amber, Mona's mods keep their shared drawindexed on the ib section: that step leaves the list
fixer = FRB.GIMIClassicFixer.fixer(fix_).withList(lambda steps: [step for step in steps if step.name != "moveDrawIndexed"])


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from Mona to MonaCN with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, FRB.GIMIClassicParser.parser(parse))
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, fixer)
    try:
        modTypes = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {modTypes[SOURCE].modTypeId}, toModTypeIds = {modTypes[TARGET].modTypeId})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
