#
# ===== giDownloadSteps =====
#
# A literal GI list (amberList.py, ayakaList.py, ...) with its DOWNLOADS written as steps of the lists instead of handed to
# the parser:
#
#   parser   an object the mod has no section for gets one carrying its hash (and match_first_index) and the references
#            to its game files (GraphCreate); every other game file is referenced where the mod leaves it out
#            (RegFillMissing)
#   fixer    each game file a reference names is declared and fetched (ResRegCollect + FileDownloadCreate)
#
#   py -3 giDownloadSteps.py <list module> <mod folder> [...]    A/B: the compiled fix against these lists, downloads on
#
# The downloads are read off the module's own parser, so there is one table of them.
#

import filecmp
import importlib
import os
import shutil
import sys
import tempfile

import giListAB as G

FRB = G.FRB
K = FRB.IniKeywords
N = FRB.IniNamingTools
Z3 = FRB.Z3Context()        # the invented sections' context, alive as long as they are

_downloads = {}             # id of a parser -> its downloads, for the fixer built from it


def _val(obj, name):
    attr = getattr(obj, name)
    return attr() if callable(attr) else attr


def capitalize(text):
    return text[:1].upper() + text[1:]


def downloadsOf(parser, source):
    """(object, register, resource, the resource's keys, the lines bound with it, once per root section, file, url)"""
    result = []
    for obj, regs in parser.downloads.items():
        for reg, data in regs.items():
            file = _val(data, "download")
            result.append((obj, reg, N.getRemapDLResourceName(capitalize(source) + capitalize(_val(data, "name"))),
                           list(_val(data, "resourceKVPs")), list(_val(data, "downloadRefKVPs")), _val(data, "refToSection"),
                           _val(file, "filename"), _val(file, "url")))
    return result


def identity(base, obj, version):
    """What a section of 'obj' carries to match its draw: the ib hash and the object's first index, or its own hash"""
    source = G.modTypeOf(base.SOURCE)
    if obj in base.DRAWN:
        return [(K.Hash, source.hashes.get([base.SOURCE, "ib"], version, False)),
                (K.MatchFirstIndex, source.indices.get([base.SOURCE, *obj], version, False))]
    hashType = {v: k for k, v in base.HASH_ONLY.items()}.get(obj)
    found = source.hashes.get([base.SOURCE, hashType], version, False) if hashType else None
    return [(K.Hash, found)] if found else []


def inventedLines(ident, downloads):
    """The lines of a section invented for an object with these downloads, in the order the parser writes them: its
    first reference, then what identifies it at the front, then each later reference -- at the front when it is
    referenced once per section, else after the rest with the lines bound with it"""
    lines = []
    for i, (_obj, reg, resource, _keys, refKVPs, perSection, _file, _url) in enumerate(downloads):
        if i == 0:
            lines = list(ident) + [(reg, resource)]
        elif perSection:
            lines = [(reg, resource)] + lines
        else:
            lines += [(reg, resource)] + refKVPs
    return lines


def asSteps(base):
    """'base''s makeParser / makeFixer, with the downloads as steps of their lists"""
    def makeParser(iniFile, modTypeId):
        parser = base.makeParser(iniFile, modTypeId)
        downloads = downloadsOf(parser, base.SOURCE)
        parser.downloads = {}
        _downloads[id(parser)] = downloads

        steps = []
        objs = list(dict.fromkeys(d[0] for d in downloads))
        if iniFile.downloadMode != FRB.DownloadMode.Disabled:
            steps.append(FRB.GraphFilter([(0, *obj) for obj in objs], removeEmptied = True))
            for obj in objs:
                ident = identity(base, obj, iniFile.fromVersion)
                if not ident:
                    continue
                lines = inventedLines(ident, [d for d in downloads if d[0] == obj])
                name = N.getTextureOverrideRemapFix(obj[0], obj[1], base.SOURCE)
                steps.append(FRB.GraphCreate((0, *obj), z3 = Z3, onlyWithout = [obj],
                                             sectionsOf = lambda group, name = name, lines = lines: [FRB.SectionText(Z3, name).keys(lines).build()]))

        fills = {}
        for obj, reg, resource, _keys, refKVPs, perSection, _file, _url in downloads:
            mode = FRB.RegFillMissingMode.TopdownCover if perSection else FRB.RegFillMissingMode.FillMissing
            fills.setdefault(obj, []).append(FRB.RegFillMissing(reg, [(reg, resource)] + (refKVPs if not perSection else []),
                                                                fillMode = mode, dependOnDownload = True))
        parser.commandEdits = steps + [FRB.GraphGroupEdit([fills])] + list(parser.commandEdits)
        return parser

    def makeFixer(parser, toModName, modTypeId):
        fixer = base.makeFixer(parser, toModName, modTypeId)
        declare = []
        for obj, reg, resource, keys, _refKVPs, _perSection, file, url in _downloads.get(id(parser), []):
            declare.append(FRB.ResRegCollect(
                {(0, *obj): reg},
                {"download": FRB.FileDownloadCreate((0, "download", resource), {resource: FRB.FileDownloadCreate.File(keys = keys, file = file, url = url)})},
                resPredicates = {(0, *obj): lambda key, value, d, resource = resource: value.strip() == resource}))
        fixer.graphGroupEdits = declare + list(fixer.graphGroupEdits)
        return fixer

    return makeParser, makeFixer


def _iniKey(path):
    """An .ini file as the sorted list of its sections, each with its lines in order -- where the file puts a section
    does not change what 3DMigoto does"""
    sections, current = [], []
    for line in open(path, encoding = "utf-8", errors = "replace").read().splitlines():
        if line.startswith("["):
            if current:
                sections.append(tuple(current))
            current = [line]
        elif line.strip():
            current.append(line)
    if current:
        sections.append(tuple(current))
    return sorted(sections)


def main(moduleName, folders):
    base = importlib.import_module(moduleName)
    makeParser, makeFixer = asSteps(base)
    work = tempfile.mkdtemp(prefix = "giDownloadSteps_")
    failed = 0
    for folder in folders:
        name = os.path.basename(os.path.normpath(folder))
        copies = [os.path.join(work, side, name) for side in ("compiled", "steps")]
        for copy in copies:
            shutil.copytree(folder, copy)
        G._fix(copies[0], base.SOURCE, base.TARGET, None, None, "Normal")
        G._fix(copies[1], base.SOURCE, base.TARGET, makeParser, makeFixer, "Normal")

        a, b = G._files(copies[0]), G._files(copies[1])
        onlyOne = sorted(set(a) ^ set(b))
        differ = []
        for f in (f for f in a if f in set(b)):
            p, q = os.path.join(copies[0], f), os.path.join(copies[1], f)
            same = _iniKey(p) == _iniKey(q) if f.lower().endswith(".ini") else filecmp.cmp(p, q, shallow = False)
            if not same:
                differ.append(f)
        failed += bool(onlyOne or differ)
        print("{:<32} {}".format(name, "SAME" if not onlyOne and not differ else "DIFFERS"))
        for f in onlyOne:
            print("      ONLY IN ONE: {}".format(f))
        for f in differ:
            print("      DIFFERS:     {}".format(f))
    print("kept", work)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1], sys.argv[2:]))
