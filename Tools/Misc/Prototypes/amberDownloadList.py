#
# ===== amberDownloadList =====
#
# amberList.py with its DOWNLOADS written as steps of the lists rather than handed to the parser: the parser's list
# references each game file where the mod leaves it out (RegFillMissing), and the fixer's list declares and fetches
# each file a reference names (ResRegCollect + FileDownloadCreate). A measurement of how far those existing edits
# reproduce the parser's own download stage -- run it with downloads on.
#
#   py -3 amberDownloadList.py <mod folder> [<mod folder> ...]
#

import sys

from giListAB import FRB, runAB
import amberList as base


SOURCE, TARGET = base.SOURCE, base.TARGET
K = FRB.IniKeywords
DRAWN, IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = base.DRAWN, base.IB, base.BLEND, base.POSITION, base.TEXCOORD, base.OTHER, base.FACE

BUFFER = lambda stride: [("type", "Buffer"), ("stride", str(stride))]
INDEX_BUFFER = [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")]


def downloads():
    """(object, register, name, file, ext, the resource's keys, the lines bound with it, once per root section)"""
    result = []
    for obj in DRAWN:
        name = obj[1].capitalize()
        result += [(obj, "ps-t0", name + "Diffuse", name + "Diffuse", ".dds", [], [], True),
                   (obj, "ps-t1", name + "LightMap", name + "LightMap", ".dds", [], [], True),
                   (obj, K.Ib, name + "Ib", name, ".ib", INDEX_BUFFER, [], True)]
    vertexCount = base.modTypeOf(SOURCE).getVertexCount(FRB.Version.parse("4.0"))
    result += [(FACE, "ps-t0", "FaceDiffuse", "FaceDiffuse", ".dds", [], [], False),
               (BLEND, K.Vb1, K.Blend, "Blend", ".buf", BUFFER(base.BLEND_STRIDE), FRB.DownloadData.blendRefKVPs(vertexCount), False),
               (POSITION, K.Vb0, K.Position, "Position", ".buf", BUFFER(base.POSITION_STRIDE), [], False),
               (TEXCOORD, K.Vb1, K.Texcoord, "Texcoord", ".buf", BUFFER(base.TEXCOORD_STRIDE), [], False)]
    return result


def resourceOf(name):
    return FRB.IniNamingTools.getRemapDLResourceName(SOURCE + name)


Z3 = FRB.Z3Context()        # the invented sections' context, alive as long as they are


def identity(obj, version):
    """What a section of 'obj' carries to match its draw: the ib hash and the object's first index, or its own hash"""
    source = base.modTypeOf(SOURCE)
    if obj in DRAWN:
        return [(K.Hash, source.hashes.get([SOURCE, "ib"], version, False)),
                (K.MatchFirstIndex, source.indices.get([SOURCE, *obj], version, False))]
    hashType = {v: k for k, v in base.HASH_ONLY.items()}.get(obj)
    found = source.hashes.get([SOURCE, hashType], version, False) if hashType else None
    return [(K.Hash, found)] if found else []


def makeParser(iniFile, modTypeId):
    parser = base.makeParser(iniFile, modTypeId)
    parser.downloads = {}
    version = iniFile.fromVersion
    downloaded = list(dict.fromkeys(obj for obj, *_ in downloads()))

    # an object the mod has no section for gets one carrying what matches its draw, for its downloads to land in
    # (nothing is downloaded with downloads off, so nothing is invented then either)
    invent = []
    if iniFile.downloadMode != FRB.DownloadMode.Disabled:
        invent.append(FRB.GraphFilter([(0, *obj) for obj in downloaded], removeEmptied = True))
        for obj in downloaded:
            kvps = identity(obj, version)
            if not kvps:
                continue
            name = FRB.IniNamingTools.getTextureOverrideRemapFix(obj[0], obj[1], SOURCE)
            invent.append(FRB.GraphCreate((0, *obj), z3 = Z3, onlyWithout = [obj],
                                          sectionsOf = lambda group, name = name, kvps = kvps: [FRB.SectionText(Z3, name).keys(kvps).build()]))

    # each game file, referenced where the mod leaves it out
    fills = {}
    for obj, reg, name, _file, _ext, _keys, refKVPs, perSection in downloads():
        mode = FRB.RegFillMissingMode.TopdownCover if perSection else FRB.RegFillMissingMode.FillMissing
        fills.setdefault(obj, []).append(FRB.RegFillMissing(reg, [(reg, resourceOf(name))] + list(refKVPs),
                                                            fillMode = mode, dependOnDownload = True))
    parser.commandEdits = invent + [FRB.GraphGroupEdit([fills])]
    return parser


def makeFixer(parser, toModName, modTypeId):
    fixer = base.makeFixer(parser, toModName, modTypeId)

    # each game file a reference names, declared and fetched
    declare = []
    for obj, reg, name, file, ext, keys, _refKVPs, _perSection in downloads():
        resource = resourceOf(name)
        declare.append(FRB.ResRegCollect(
            {(0, *obj): reg},
            {"download": FRB.FileDownloadCreate((0, "download", name), {resource: FRB.FileDownloadCreate.File(
                keys = keys, file = FRB.DownloadTools.fixedFileName(SOURCE, file, ext),
                url = FRB.DownloadTools.url("GI", SOURCE, "4_0", SOURCE, file, ext))})},
            resPredicates = {(0, *obj): lambda key, value, d, resource = resource: value.strip() == resource}))
    fixer.graphGroupEdits = declare + list(fixer.graphGroupEdits)
    return fixer


if __name__ == "__main__":
    sys.exit(runAB(SOURCE, TARGET, makeParser, makeFixer, sys.argv[1:], download = "Normal", keep = True))
