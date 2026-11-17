#
# ===== listAB =====
#
# A list file (Tools/Misc/Prototypes/amberList.py, ayakaList.py, ...) against the compiled fix: fixes two scratch copies
# of each mod folder -- one with the library's own fix, one with the list file's `fix(folder, downloadMode)` -- and
# compares every file the two leave behind, byte for byte.
#
#   py -3 listAB.py <list file> <mod folder> [<mod folder> ...] [--download Normal|Disabled] [--keep]
#
# The list file uses nothing but the API; this harness only puts the repo's built API first on the path (or
# AG_REMAP_REPO's, set to an api/src/py folder) and imports the list file. A list file gives SOURCE and TARGET (mod type
# names) and fix(folder, downloadMode).
#

import argparse
import filecmp
import importlib.util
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


def _onReadOnly(func, path, _excInfo):
    os.chmod(path, stat.S_IWRITE)
    func(path)


def _files(folder):
    return sorted(os.path.relpath(os.path.join(root, name), folder)
                  for root, _dirs, names in os.walk(folder) for name in names)


def _compiled(folder, listFile, downloadMode):
    FRB.CppStrategyOverrides.clear()
    modTypes = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
    service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                               fromModTypeIds = {modTypes[listFile.SOURCE].modTypeId},
                               toModTypeIds = {modTypes[listFile.TARGET].modTypeId})
    service.fix()
    return service.stats


def main():
    args = argparse.ArgumentParser()
    args.add_argument("listFile")
    args.add_argument("folders", nargs = "+")
    args.add_argument("--download", default = "Normal")
    args.add_argument("--keep", action = "store_true")
    args = args.parse_args()

    spec = importlib.util.spec_from_file_location("listFile", args.listFile)
    listFile = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(listFile)
    downloadMode = getattr(FRB.DownloadMode, args.download)

    work = tempfile.mkdtemp(prefix = "listAB_")
    failed = 0
    for folder in args.folders:
        name = os.path.basename(os.path.normpath(folder))
        copies = [os.path.join(work, side, name) for side in ("compiled", "list")]
        for copy in copies:
            shutil.copytree(folder, copy)

        compiled = _compiled(copies[0], listFile, downloadMode)
        listed = listFile.fix(copies[1], downloadMode)
        for stats, side in ((compiled, "compiled"), (listed, "list")):
            for path, err in list(stats.ini.skipped.items()):
                print("      SKIPPED ({}) {}: {}".format(side, os.path.basename(path), err))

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

    if args.keep or failed:
        print("kept: {}".format(work))
    else:
        shutil.rmtree(work, onerror = _onReadOnly)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
