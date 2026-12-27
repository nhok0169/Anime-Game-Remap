"""
The ledger of one in-game audit epoch: every view the epoch owes, written down BEFORE it starts, and a check that
refuses to call the epoch clean while one is missing (Creating Remaps' "THE IN-GAME AUDIT").

Hiyuki <-> HiyukiNoire's epoch 5 "found nothing" without ever having looked at her second form, which was wrong.

    py -3 epochLedger.py make <views.csv> --mods <folder of the original mods> --direction "<prefix>=<direction>" ...
          --scenes outfit,overworld,team,overworld-form2 [--filesOnly <mod>,...]
    py -3 epochLedger.py check <views.csv> <items.csv> --build <core .pyd the mods were fixed with>

views.csv: one row per (direction, mod, scene, view), and one per key toggle of each mod.
  how       game | files (a state checked from the files) | ? (a toggle nobody has classified yet)
  by        the game agent that looked (never the remap agent: its own look is not an epoch)
  result    ok | fault | n/a (the note says why)
  evidence  the picture, or the report of the file check; ";" between several
items.csv: every item any epoch flagged (epoch, mod, view, seen, outcome, evidence, note).
  outcome   fixed | not ours | limitation

The check fails on: an empty or unknown result, a fault, missing evidence, evidence older than the build, a toggle that is
not classified, a view no game agent signed, an item without an outcome, and a ledger with no rows. Exits 0 only for a clean epoch.
"""

import argparse
import csv
import os
import re
import sys
from collections import Counter

VIEWS = ["all round", "near and far", "timed series"]
VIEW_FIELDS = ["direction", "mod", "scene", "view", "how", "by", "result", "evidence", "note"]
ITEM_FIELDS = ["epoch", "mod", "view", "seen", "outcome", "evidence", "note"]


def togglesOf(folder):
    """ The key sections of a mod that set a variable: [(section, keys, variables)] """

    found = []
    for root, _, files in os.walk(folder):
        for name in sorted(files):
            if (not name.lower().endswith(".ini") or name.lower().startswith(("disabled", "desktop"))):
                continue
            with open(os.path.join(root, name), encoding = "utf-8", errors = "replace") as f:
                text = f.read()
            for section in re.split(r"(?m)^\s*(?=\[)", text):
                header = re.match(r"\[(key[^\]]*)\]", section, re.I)
                if (header is None):
                    continue
                keys = re.findall(r"(?im)^\s*(?:key|back)\s*=\s*(.+?)\s*$", section)
                variables = re.findall(r"(?m)^\s*(\$\S+?)\s*=", section)
                if (keys and variables):
                    found.append((header.group(1), " / ".join(keys), " ".join(dict.fromkeys(variables))))
    return found


def make(args):
    if (os.path.exists(args.views)):
        sys.exit(f"{args.views} exists: a new epoch gets a new ledger")

    directions = [d.split("=", 1) for d in args.direction]
    directions.sort(key = lambda d: -len(d[0]))       # the longest prefix wins: HiyukiNoire before Hiyuki
    filesOnly = set(filter(None, args.filesOnly.split(",")))
    rows, mods = [], sorted(m for m in os.listdir(args.mods) if os.path.isdir(os.path.join(args.mods, m)))

    for mod in mods:
        name = mod[2:] if mod.startswith("T_") else mod
        direction = next((d for prefix, d in directions if name.startswith(prefix)), None)
        if (direction is None):
            sys.exit(f"no --direction for {name}")

        how = "files" if name in filesOnly else "game"
        for scene in args.scenes.split(","):
            rows += [[direction, name, scene, view, how, "", "", "", ""] for view in VIEWS]
        for section, keys, variables in togglesOf(os.path.join(args.mods, mod)):
            rows.append([direction, name, "toggle", f"[{section}] {keys}: {variables}",
                         "files" if name in filesOnly else "?", "", "", "", ""])

    with open(args.views, "w", newline = "", encoding = "utf-8") as f:
        csv.writer(f).writerows([VIEW_FIELDS] + rows)
    print(f"{len(mods)} mods, {len(rows)} rows, {sum(r[4] == '?' for r in rows)} toggles to classify")


def evidenceFault(evidence, built):
    paths = [p.strip() for p in evidence.split(";") if p.strip()]
    if (not paths):
        return "no evidence"
    for path in paths:
        if (not os.path.isfile(path)):
            return "evidence not found"
        if (os.path.getmtime(path) < built):
            return "evidence older than the build"
    return None


def check(args):
    built = os.path.getmtime(args.build)
    faults, checked = [], Counter()

    for path, fields, allowed, column in ((args.views, VIEW_FIELDS, ("ok", "n/a"), "result"),
                                          (args.items, ITEM_FIELDS, ("fixed", "not ours", "limitation"), "outcome")):
        with open(path, newline = "", encoding = "utf-8") as f:
            reader = csv.DictReader(f)
            if (reader.fieldnames != fields):
                sys.exit(f"{path}: the columns are {reader.fieldnames}, not {fields}")
            rows = list(reader)

        for row in rows:
            checked[column] += 1
            value = (row[column] or "").strip().lower()
            where = f"{row['mod']} | {row.get('scene') or 'item'} | {row['view']}"
            if (row.get("how") == "?"):
                faults.append(("toggle not classified", where))
            elif (value and row.get("how") == "game" and not (row["by"] or "").strip()):
                faults.append(("not signed by a game agent", where))
            elif (value not in allowed):
                faults.append((f"{column} is '{value}'" if value else f"no {column}", where))
            elif (value in ("n/a", "limitation") and not (row["note"] or "").strip()):
                faults.append((f"'{value}' with no reason", where))
            elif (value != "n/a"):
                fault = evidenceFault(row["evidence"] or "", built)
                if (fault):
                    faults.append((fault, where))

    if (not checked["result"]):
        sys.exit("no views in the ledger: nothing was checked")

    print(f"checked {checked['result']} views and {checked['outcome']} flagged items")
    for reason, count in Counter(reason for reason, _ in faults).most_common():
        print(f"  {count:4d}  {reason}")
        for where in [w for r, w in faults if r == reason][:args.show]:
            print(f"          {where}")
    print("NOT CLEAN" if faults else "CLEAN")
    sys.exit(1 if faults else 0)


def main():
    parser = argparse.ArgumentParser(description = __doc__, formatter_class = argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest = "command", required = True)

    maker = commands.add_parser("make")
    maker.add_argument("views")
    maker.add_argument("--mods", required = True)
    maker.add_argument("--direction", action = "append", required = True)
    maker.add_argument("--scenes", required = True)
    maker.add_argument("--filesOnly", default = "")

    checker = commands.add_parser("check")
    checker.add_argument("views")
    checker.add_argument("items")
    checker.add_argument("--build", required = True)
    checker.add_argument("--show", type = int, default = 3)

    args = parser.parse_args()
    make(args) if args.command == "make" else check(args)


if __name__ == "__main__":
    main()
