#
# ===== yelanTable =====
#
# YelanTranquil -> Yelan's PARSER through the CONVENIENCE class: the skin's table handed to GIMIComponentParser.parser,
# which runs ONE list of the library's edits written out once for every skin of several components. yelanList.py is the
# same parser with every edit written out instead. The fixer is the compiled one (makeGIMIMergeFixer's row) in both, so
# the two compare the parser alone:
#
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/yelanTable.py <mod folder> ...
#
#   py -3 yelanTable.py <mod folder>          fixes the folder with this parser and the compiled fixer
#

import sys

import FixRaidenBoss2 as FRB


SOURCE, TARGET = "YelanTranquil", "Yelan"
FRB.CppGlobalModTypes.registerAll()
P = FRB.GIMIComponentParser


def slot(name, index, diffuseReg, lightMapReg, normalMapReg, donor = ""):
    """one draw slot: its match_first_index, its texture registers, and the slot whose textures the game draws it with
    when it has none of its own"""
    result = P.Slot()
    result.name, result.index = name, index
    result.diffuseReg, result.lightMapReg, result.normalMapReg = diffuseReg, lightMapReg, normalMapReg
    result.noTextures, result.textureDonor = bool(donor), donor
    return result


def component(name, modTypeName, texcoordStride, vertexCount, slots):
    result = P.Component()
    result.name, result.modTypeName = name, modTypeName
    result.texcoordStride, result.vertexCount, result.slots = texcoordStride, vertexCount, slots
    return result


# ======================================================================================================== the table

# Her 5.7 frame analysis, as YelanTranquilParser.cpp has it: a Body of three slots (A and B read a normal map, C does not),
# and a Bang and an Eye with no textures of their own -- the game draws both with the Body's slot A set
table = P.Table()
table.modTypeId = FRB.ModTypeId.YelanTranquil
table.downloadCharFolder, table.downloadVersionFolder, table.downloadPrefix = "YelanTranquil", "5_7", "YelanTranquil"
table.components = [
    component("Body", "YelanTranquilBody", 20, 25954, [slot("A", "0", "ps-t1", "ps-t2", "ps-t0"),
                                                       slot("B", "53631", "ps-t1", "ps-t2", "ps-t0"),
                                                       slot("C", "67374", "ps-t0", "ps-t1", "")]),
    component("Bang", "YelanTranquilBang", 20, 2256, [slot("A", "0", "ps-t1", "ps-t2", "ps-t0", "Body;A")]),
    # no second UV set: the Eye's Texcoord.buf is stride 12
    component("Eye", "YelanTranquilEye", 12, 120, [slot("A", "0", "ps-t0", "ps-t1", "", "Body;A")])]


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from YelanTranquil to Yelan with this parser and the compiled fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, P.parser(table))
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
