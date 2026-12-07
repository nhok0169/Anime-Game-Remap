#
# ===== yelanTable =====
#
# YelanTranquil -> Yelan through the CONVENIENCE classes: the skin's parse table handed to GIMIClassicParser.parser and its
# fix table to GIMIClassicFixer.fixer -- the classic classes, extended with a skin's components (Table.components). Each
# runs ONE list of the library's edits written out once; yelanList.py is the same parser and fixer with every edit
# written out instead, and Tools/Misc/Diagnostics/listAB.py compares this with the compiled fix:
#
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/yelanTable.py <mod folder> ... --processes
#
#   py -3 yelanTable.py <mod folder>          fixes the folder with these two tables
#

import sys

import FixRaidenBoss2 as FRB


SOURCE, TARGET = "YelanTranquil", "Yelan"
FRB.CppGlobalModTypes.registerAll()
P, F = FRB.GIMIClassicParser, FRB.GIMIClassicFixer


# ======================================================================================================== the tables

# Her 5.7 frame analysis, as YelanTranquilParser.cpp has it: a Body of three slots (A and B read a normal map, C does not),
# and a Bang and an Eye with no textures of their own -- the game draws both with the Body's slot A set.
# (slot, match_first_index, whether its shader reads a normal map, texture donor)
parse = P.Table(modTypeId = FRB.ModTypeId.YelanTranquil, folder = "YelanTranquil", version = "5_7", prefix = "YelanTranquil", components = [
    P.Component("Body", FRB.ModTypeId.YelanTranquilBody.name, 20, 25954, [P.Slot("A", "0", True), P.Slot("B", "53631", True),
                                                         P.Slot("C", "67374", False)]),
    P.Component("Bang", FRB.ModTypeId.YelanTranquilBang.name, 20, 2256, [P.Slot("A", "0", True, ("Body", "A"))]),
    P.Component("Eye", FRB.ModTypeId.YelanTranquilEye.name, 12, 120, [P.Slot("A", "0", False, ("Body", "A"))])])

# Which of Yelan's objects each slot is drawn through: Body A her body, B her jewellery (extra), C her dress, and the Bang
# and the Eye both her head -- the Eye, a second slot on the head, from a copy of the .ini
fix_ = F.Table(
    components = [F.Component("Body", FRB.ModTypeId.YelanTranquilBody.name, 25954, [F.Slot("A", "body"), F.Slot("B", "extra"), F.Slot("C", "dress")]),
                  F.Component("Bang", FRB.ModTypeId.YelanTranquilBang.name, 2256, [F.Slot("A", "head")]),
                  F.Component("Eye", FRB.ModTypeId.YelanTranquilEye.name, 120, [F.Slot("A", "head")])],
    # her light map bands onto Yelan's: her skin (255) onto 121, her white fur (0) onto Yelan's fur (255) where the diffuse
    # is white fur, her hair (115-128) onto Yelan's hair band (0) where the diffuse is not skin
    bands = [FRB.CppMaterialBandRemapFilter.Band(255, 121, FRB.CppMaterialBandRemapFilter.skinColoured),
             FRB.CppMaterialBandRemapFilter.Band(0, 255, FRB.CppMaterialBandRemapFilter.whiteFurColoured),
             FRB.CppMaterialBandRemapFilter.Band(115, 128, 0, FRB.CppMaterialBandRemapFilter.skinColoured, True)],
    hiddenObjs = [],
    copyPreamble = FRB.IniComments.GIMIObjMergerPreamble)


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from YelanTranquil to Yelan with these two tables"""
    FRB.CppStrategyOverrides.setParser(SOURCE, P.parser(parse))
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, F.fixer(fix_))
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {FRB.ModTypeId.YelanTranquil}, toModTypeIds = {FRB.ModTypeId.Yelan})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
