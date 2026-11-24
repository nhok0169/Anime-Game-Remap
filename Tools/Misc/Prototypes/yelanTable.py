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
# (slot, match_first_index, diffuse register, light map register, normal map register, texture donor)
parse = P.Table()
parse.modTypeId = int(FRB.ModTypeId.YelanTranquil)
parse.folder, parse.version, parse.prefix = "YelanTranquil", "5_7", "YelanTranquil"
parse.components = [
    P.Component("Body", "YelanTranquilBody", 20, 25954, [P.Slot("A", "0", "ps-t1", "ps-t2", "ps-t0"),
                                                         P.Slot("B", "53631", "ps-t1", "ps-t2", "ps-t0"),
                                                         P.Slot("C", "67374", "ps-t0", "ps-t1", "")]),
    P.Component("Bang", "YelanTranquilBang", 20, 2256, [P.Slot("A", "0", "ps-t1", "ps-t2", "ps-t0", ("Body", "A"))]),
    P.Component("Eye", "YelanTranquilEye", 12, 120, [P.Slot("A", "0", "ps-t0", "ps-t1", "", ("Body", "A"))])]

# Which of Yelan's objects each slot is drawn through: Body A her body, B her jewellery (extra), C her dress, and the Bang
# and the Eye both her head -- the Eye, a second slot on the head, from a copy of the .ini
B = FRB.CppMaterialBandRemapFilter
fix_ = F.Table()
fix_.components = [F.Component("Body", "YelanTranquilBody", 25954, [F.Slot("A", "body"), F.Slot("B", "extra"), F.Slot("C", "dress")]),
                   F.Component("Bang", "YelanTranquilBang", 2256, [F.Slot("A", "head")]),
                   F.Component("Eye", "YelanTranquilEye", 120, [F.Slot("A", "head")])]
fix_.downloadPrefix = "YelanTranquil"
# her light map bands onto Yelan's: her skin (255) onto 121, her white fur (0) onto Yelan's fur (255) where the diffuse is
# white fur, her hair (115-128) onto Yelan's hair band (0) where the diffuse is not skin
fix_.bands = [B.Band(255, 121, B.skinColoured), B.Band(0, 255, B.whiteFurColoured), B.Band(115, 128, 0, B.skinColoured, True)]
fix_.faceReg = "ps-t1"
fix_.hiddenObjs = []
fix_.copyPreamble = FRB.IniComments.GIMIObjMergerPreamble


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
