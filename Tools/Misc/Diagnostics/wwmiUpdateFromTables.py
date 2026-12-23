#
# ===== wwmiUpdateFromTables =====
#
# The `DrawPasses` rows of a WuWa game update that rehashes shaders, read off the TABLES and the new version's frame dumps
# alone. `wwmiUpdateRows.py` pairs each draw with one of a dump taken BEFORE the update; this one needs no old dump, which
# is what is left once an update has shipped and the old dumps were deleted.
#
# How: every slot's newest group of rows below --version is restated whole (a version's rows of a slot are that slot's
# WHOLE pass list, `ModType::getDrawPass`), and in each of its passes
#
#   * the pixel shader is kept if a new dump still draws the slot with it. Else it is the one new pixel shader drawn with a
#     vertex shader of that pass (or, for a `main` pass whose vertex shader is gone as well, the one no other pass has).
#     Characters who shared a pixel shader usually still do, so one clear answer settles the others whose slot is drawn with
#     it (not always: at 4.0 Peach Blossom's dress and Changli's coat went from one shader to two). What is still open (two
#     passes of one slot on one vertex shader) is listed as UNRESOLVED: read the two draws' textures and say which is which
#     with --map.
#   * the vertex shaders are replaced if no dump draws any of them with that pixel shader; else they are kept and the
#     others the dumps draw it with are added. A new one takes the tag its hash already has, else the pass' first.
#
# A slot no dump draws keeps its older rows (NOT DRAWN). Registers are not derived: compare them with
# `wwmiPassLayout.py`, and write a `TextureRegisters` group where a role moved.
#
# Dump every outfit in THREE scenes -- the character menu, the overworld and the TEAM menu -- with no mods. At 4.0
# Changli's coat had one new vertex shader in the first two and another in the team menu only.
#
# The 4.0 run (it reproduces the committed block, `--check`):
#   py -3 wwmiUpdateFromTables.py --version 4.0 --dumps "Upd40*" --check
#       --chars Sanhua,SanhuaExorcist,Chisa,ChisaParfait,Lynae,LynaePeppermint,Changli,ChangliNymph,Jinhsi,JinhsiBlossom
#       --map 06d66af8=8a2eb9f3 50cb1327=8f3cfb56 1f975d62=d4534fe6 65faa40c=407a136d 60325b32=91fda12f 0e72f01f=0fe6cb2b
#             fedc698c=472f8493 4c97a4e2=e2563221 24aac091=407c5ce8 73d8fb88=805326c3 160d8d24=0d2091cf de5bc679=48474029 3774d0b1=f6f20690
#             ChisaParfait.component0.main2=d704cdd4
#
import argparse
import glob
import os
import sys
from collections import defaultdict

import wwmiUpdateRows as U


def groupsOf(chars, before):
    """{(char, comp): {row type: value}}, in file order: each slot's newest group below `before`."""
    groups = defaultdict(dict)
    for line in open(os.path.join(U.DATA, "DrawPassData.cpp"), encoding = "utf-8"):
        m = U.ROW.search(line)
        if m and m[2] in chars and U.ver(m[1]) < U.ver(before):
            groups[(m[2], m[3])].setdefault(m[1], {})[m[4]] = m[5]
    return {k: g[max(g, key = U.ver)] for k, g in groups.items()}


def drawnBy(chars, version, folders):
    """{(char, comp): {pixel shader: {vertex shader}}} over the dumps."""
    vb0s, offsets = U.vb0sOf(chars), U.offsetsOf(chars, version)
    drawn = defaultdict(lambda: defaultdict(set))
    for folder in folders:
        for d in U.parseDump(folder):
            for c in chars:
                if d["vb0"] in vb0s[c] and d["ps"] and d["count"]:
                    comp = vb0s[c][d["vb0"]] or "component%d" % max((k for k, o in offsets[c].items() if d["start"] >= o),
                                                                    key = lambda k: offsets[c][k])
                    drawn[(c, comp)][d["ps"]].add(d["vs"])
    return drawn


def derive(chars, version, folders, given):
    groups, drawn, report = groupsOf(chars, version), drawnBy(chars, version, folders), []
    slots = [k for c in chars for k in groups if k[0] == c]
    report += ["NOT DRAWN " + " ".join(k) for k in slots if k not in drawn]
    slots = [k for k in slots if k in drawn]
    passes = [(k, t[:-3]) for k in slots for t in groups[k] if t.endswith(".ps")]
    full = lambda short: next((p for ps in drawn.values() for p in ps if p.startswith(short)), None)

    known = {}                                                  # old pixel shader -> new; "<char>.<comp>.<pass>" -> new
    for entry in given:
        old, new = entry.split("=")
        known[old if "." in old else next(g[t] for g in groups.values() for t in g if t.endswith(".ps") and g[t].startswith(old))] = full(new)

    def answer(k, name):
        old = groups[k][name + ".ps"]
        own = known.get(".".join(k + (name,)))
        return own or next((p for p in (old, known.get(old)) if p in drawn[k]), None)

    moved = True
    while moved:
        moved = False
        for k, name in passes:
            if answer(k, name):
                continue
            taken = {answer(k, n) for kk, n in passes if kk == k}
            free = [p for p in drawn[k] if p not in taken]
            hits = [p for p in free if drawn[k][p] & set(groups[k][name].split(","))]
            if not hits and name.startswith("main"):
                hits = [p for p in free if p not in {q for kk, g in groups.items() for t, q in g.items() if t.endswith(".ps")}]
            if len(hits) == 1:
                known[".".join(k + (name,))], moved = hits[0], True
                known.setdefault(groups[k][name + ".ps"], hits[0])

    tags = {}                                                   # vertex shader -> its tag, from every row there is
    for g in groups.values():
        for t in g:
            if t.endswith(".tags"):
                tags.update(zip(g[t[:-5]].split(","), g[t].split(",")))

    rows = []
    for k in slots:
        g = dict(groups[k])
        for name in [n for kk, n in passes if kk == k]:
            ps = answer(k, name)
            if ps is None and not any(v & set(g[name].split(",")) for v in drawn[k].values()) and not name.startswith("main"):
                report.append(f"PASS NOT DRAWN {' '.join(k)} {name}: kept")
                continue
            if ps is None:
                report.append(f"UNRESOLVED {' '.join(k)} {name} {g[name + '.ps']}: "
                              + ", ".join(f"{p} ({'/'.join(v)})" for p, v in drawn[k].items()))
                continue
            now, old = drawn[k][ps], g[name].split(",")
            kept = old if now & set(old) else []
            new = sorted(now - set(kept))
            if new:
                report.append(f"VS {' '.join(k)} {name}: {'+' if kept else g[name] + ' ->'} {','.join(new)}")
            first = g.get(name + ".tags", "").split(",")[0]
            for v in new:
                tags.setdefault(v, first)
            g[name] = ",".join(kept + new)
            if first:
                g[name + ".tags"] = ",".join(tags[v] for v in kept + new)
            g[name + ".ps"] = ps
        rows += [(k, t, v) for t, v in g.items()]
    return rows, report


def block(version, rows):
    out = [f"        // The game's {version} update rehashed these characters' shaders again -- read off their mod-free frame dumps",
           "        // (character menu, overworld, team menu) and the rows above (Tools/Misc/Diagnostics/wwmiUpdateFromTables.py).",
           "        // A version's rows of a slot are that slot's WHOLE pass list (ModType::getDrawPass), so each is restated whole"]
    last = None
    for (char, comp), typ, val in rows:
        if char != last:
            out.append("        // " + char)
            last = char
        out.append(f'        {{{{"{version}", ModTypeIdTools::getName(ModTypeId::{char}), "{comp}", "{typ}"}}, "{val}"}},')
    return {"DrawPassData.cpp": out}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--version", required = True, help = "the game version the dumps were taken at")
    ap.add_argument("--chars", required = True, help = "the characters, comma separated")
    ap.add_argument("--dumps", nargs = "+", required = True, help = "the dumps: folder names after 'FrameAnalysis-', * allowed")
    ap.add_argument("--folder", default = U.DUMPS, help = "the folder holding the FrameAnalysis-* dumps")
    ap.add_argument("--map", nargs = "*", default = [], help = "<old pixel shader>=<new>, or <char>.<comp>.<pass>=<new>; prefixes do")
    g = ap.add_mutually_exclusive_group()
    g.add_argument("--check", action = "store_true", help = "compare with the version's KEPT BY HAND block; exit 1 if different")
    g.add_argument("--write", action = "store_true", help = "replace (or insert) the version's KEPT BY HAND block")
    a = ap.parse_args()
    folders = sorted({f for d in a.dumps for f in glob.glob(os.path.join(a.folder, "FrameAnalysis-" + d)) if os.path.isfile(os.path.join(f, "log.txt"))})
    rows, report = derive(a.chars.split(","), a.version, folders, a.map)
    print(f"{len(folders)} dumps, {len(rows)} rows")
    print("\n".join(report))
    if any(r.startswith("UNRESOLVED") for r in report):
        sys.exit("give each UNRESOLVED pass a --map")
    if (a.check or a.write) and U.checkOrWrite(a.version, block(a.version, rows), a.write) and a.check:
        sys.exit(1)


if __name__ == "__main__":
    main()
