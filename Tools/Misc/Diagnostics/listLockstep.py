#
# ===== listLockstep =====
#
# The skin acceptance lists (Tools/Misc/Prototypes/charlotteHurlockList.py, yelanList.py, bennettAdventureList.py, ...) are
# one file per skin by the maintainer's choice (2026-11-20): each is its pair's DATA block, then THE LIST, the same list in
# every file. Copies drift -- two of three once kept a case-sensitive fix-library check the third had fixed -- so this checks
# that every file's part from its "THE LIST" marker on, and its imports and named tuples above the data, are identical to
# the first file's, and prints a diff of the first difference.
#
#   py -3 listLockstep.py [<list file> ...]          default: every skin list the repo has
#
# Exit 0 when all agree, 1 otherwise.
#

import difflib
import os
import sys

PROTOTYPES = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Prototypes")
SKIN_LISTS = ["charlotteHurlockList.py", "yelanList.py", "bennettAdventureList.py", "yaoyaoBambooList.py", "neuvilletteMelusentList.py",
             "citlaliWhisperofStarsList.py", "lumineHeavenList.py", "aetherHeavenList.py"]
DATA_START = "# =============================================================================================== DATA: the pair's own\n"
LIST_START = "# ========================================================================================================== THE LIST\n"


def shared(path):
    """the parts every skin list has in common: the imports and named tuples, and THE LIST"""
    text = open(path, encoding = "utf-8").read().replace("\r\n", "\n")
    if DATA_START not in text or LIST_START not in text:
        raise SystemExit(f"{path}: no DATA / THE LIST markers")
    head, rest = text.split(DATA_START)
    return head[head.index("import "):] + rest.split(LIST_START)[1]


def main():
    files = sys.argv[1:] or [os.path.join(PROTOTYPES, name) for name in SKIN_LISTS]
    reference = shared(files[0])
    failed = False
    for path in files[1:]:
        other = shared(path)
        if other == reference:
            print("SAME   ", os.path.basename(path))
            continue
        failed = True
        print("DIFFERS", os.path.basename(path), "from", os.path.basename(files[0]))
        diff = difflib.unified_diff(reference.split("\n"), other.split("\n"), os.path.basename(files[0]), os.path.basename(path), lineterm = "", n = 1)
        for line in list(diff)[:30]:
            print("   ", line)
    print("checked", len(files), "files")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
