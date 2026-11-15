#
# ===== giListAB =====
#
# The A/B harness of the GI list prototypes (amberList.py, ayakaList.py, ...): fixes two scratch copies of each mod
# folder -- one with the compiled fix, one with the prototype's parser and fixer registered over it through
# CppStrategyOverrides -- and compares every file the two leave behind, byte for byte.
#
# Only the harness lives here. Nothing a fix does is in this file.
#

import filecmp
import os
import shutil
import stat
import sys
import tempfile

API = os.environ.get("AG_REMAP_REPO", os.path.join(
    os.path.dirname(os.path.abspath(__file__)), "..", "..", "..", "Anime Game Remap (for all users)", "api", "src", "py"))
sys.path.insert(0, os.path.abspath(API))
if hasattr(os, "add_dll_directory"):
    os.add_dll_directory(os.path.join(os.path.abspath(API), "FixRaidenBoss2"))

import FixRaidenBoss2 as FRB  # noqa: E402

FRB.CppGlobalModTypes.registerAll()
_MOD_TYPES = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}


def modTypeOf(name):
    """The registered mod type called 'name'"""
    return _MOD_TYPES[name]


def _onReadOnly(func, path, _excInfo):
    os.chmod(path, stat.S_IWRITE)
    func(path)


def _files(folder):
    return sorted(os.path.relpath(os.path.join(root, name), folder)
                  for root, _dirs, names in os.walk(folder) for name in names)


def _fix(folder, source, target, makeParser, makeFixer, download):
    FRB.CppStrategyOverrides.clear()
    if makeParser is not None:
        FRB.CppStrategyOverrides.setParser(source, makeParser)
        FRB.CppStrategyOverrides.setFixer(source, target, makeFixer)
    service = FRB.RemapService(path = folder, keepBackups = False, fromModTypeIds = {modTypeOf(source).modTypeId},
                               toModTypeIds = {modTypeOf(target).modTypeId},
                               downloadMode = getattr(FRB.DownloadMode, download))
    service.fix()
    FRB.CppStrategyOverrides.clear()
    for path, err in list(service.stats.ini.skipped.items()):
        print("      SKIPPED {}: {}".format(os.path.basename(path), err))
    return service.stats


def runAB(source, target, makeParser, makeFixer, folders, download = "Disabled", keep = False):
    """0 when every folder fixes identically both ways"""
    if not folders:
        print("usage: <mod folder> [<mod folder> ...]")
        return 2

    work = tempfile.mkdtemp(prefix = "giListAB_")
    failed = 0
    for folder in folders:
        name = os.path.basename(os.path.normpath(folder))
        copies = [os.path.join(work, side, name) for side in ("compiled", "list")]
        for copy in copies:
            shutil.copytree(folder, copy)

        compiled = _fix(copies[0], source, target, None, None, download)
        listed = _fix(copies[1], source, target, makeParser, makeFixer, download)

        a, b = _files(copies[0]), _files(copies[1])
        onlyOne = sorted(set(a) ^ set(b))
        differ = [f for f in a if f in set(b) and not filecmp.cmp(os.path.join(copies[0], f), os.path.join(copies[1], f),
                                                                   shallow = False)]
        same = not onlyOne and not differ
        failed += not same
        print("{:<40} ini fixed {}/{}  files {}  {}".format(name, len(compiled.ini.fixed), len(listed.ini.fixed), len(a),
                                                             "IDENTICAL" if same else "DIFFERS"))
        for f in onlyOne:
            print("      ONLY IN ONE: {}".format(f))
        for f in differ:
            print("      DIFFERS:     {}".format(f))

    if keep or failed:
        print("kept: {}".format(work))
    else:
        shutil.rmtree(work, onerror = _onReadOnly)
    return 1 if failed else 0
