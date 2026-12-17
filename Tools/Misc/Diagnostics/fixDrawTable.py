#
# ===== fixDrawTable =====
#
# What a FIXED folder draws, independent of how the fix lays it out -- every draw in one merged index buffer through
# CommandLists, or a copy .ini per slot over its own. Every `drawindexed` the fix's own TextureOverride sections issue
# (a section with `Remap` in its name), as
#
#   (hash, match_first_index, md5 of the INDEX VALUES drawn, md5 of the files at ps-t0 / ps-t1 / ps-t2, whether ORFix /
#    NNFix ran since the last texture binding)
#
# and two folders compared as MULTISETS of those draws. Written for slice B of the GI merge refactor (2026-11-20), where
# the list's copy-per-slot layout and the old merge fixer's CommandLists differ in every byte of the .ini: on
# CharlotteHurlock -> Charlotte it found a copy binding a merged ib declared only in the mod's own file (NOIB / UNDECLARED
# rows), borrowing slots binding nothing with downloads off (None columns), and slots drawn twice.
#
#   py -3 fixDrawTable.py <fixed folder A> <fixed folder B>
#
# Limits, read before trusting a SAME: `run =` is followed within the file; `if` blocks are FLATTENED (every branch's
# lines in order, state carried across), so a folder with conditions is flagged "(conditional)" and a register a branch
# leaves bound shows as bound in the next; a resource is resolved in the file that binds it (3DMigoto's rule), so a
# binding of another file's resource reads UNDECLARED.
#

import collections, hashlib, os, re, struct, sys


def parse(path):
    sections, name = {}, None
    for raw in open(path, encoding = "utf-8", errors = "replace").read().splitlines():
        line = raw.split(";", 1)[0].strip() if not raw.lstrip().startswith(";") else ""
        if not line:
            continue
        m = re.match(r"\[(.+)\]$", line)
        if m:
            name = m.group(1).lower()
            sections.setdefault(name, [])
            continue
        if name is not None:
            sections[name].append(line)
    return sections


def kv(line):
    if "=" not in line:
        return line.lower(), ""
    k, v = line.split("=", 1)
    return k.strip().lower(), v.strip()


def md5(data):
    return hashlib.md5(data).hexdigest()[:10]


def table(folder):
    draws, conditional = collections.Counter(), False
    for d, _, files in os.walk(folder):
        for f in files:
            if not f.lower().endswith(".ini") or f.lower().startswith("disabled"):
                continue
            path = os.path.join(d, f)
            secs = parse(path)

            def resFile(name):
                lines = secs.get(name.lower())
                if lines is None:
                    return None, None
                fname = next((v for k, v in map(kv, lines) if k == "filename"), None)
                fmt = next((v for k, v in map(kv, lines) if k == "format"), "")
                if fname is None:
                    return None, None
                full = os.path.normpath(os.path.join(d, fname.replace("\\", os.sep)))
                return (full if os.path.exists(full) else "MISSING:" + fname), fmt

            def texOf(value):
                if not value or value.lower() == "null":
                    return value
                full, _ = resFile(value)
                if full is None:
                    return "UNDECLARED:" + value
                return full if full.startswith("MISSING") else md5(open(full, "rb").read())

            def indices(value, count, start):
                full, fmt = resFile(value) if value else (None, None)
                if full is None or full.startswith("MISSING"):
                    return "NOIB:" + str(value)
                data = open(full, "rb").read()
                width, code = (2, "H") if "R16" in (fmt or "").upper() else (4, "I")
                vals = struct.unpack("<%d%s" % (len(data) // width, code), data[:len(data) // width * width])
                if count is not None:
                    vals = vals[start:start + count]
                return md5(struct.pack("<%dI" % len(vals), *vals)) + "/%d" % len(vals)

            def run(name, state, depth = 0):
                nonlocal conditional
                for line in secs.get(name, []):
                    k, v = kv(line)
                    if k.startswith(("if ", "else", "elif")) or k in ("if", "endif") or line.lower().startswith(("if ", "else", "endif", "elif")):
                        conditional = conditional or not line.lower().startswith(("if 1", "endif"))
                        continue
                    if k == "ib":
                        state["ib"] = v
                    elif re.fullmatch(r"ps-t[0-9]+", k):
                        state[k] = v
                        state["fix"] = False
                    elif k == "run":
                        if "orfix" in v.lower() or "nnfix" in v.lower():
                            state["fix"] = True
                        elif v.lower() in secs and depth < 8:
                            run(v.lower(), state, depth + 1)
                    elif k == "drawindexed":
                        if v.lower() == "auto":
                            count, start = None, 0
                        else:
                            parts = [int(p) for p in v.replace(" ", "").split(",")]
                            count, start = parts[0], parts[1]
                        draws[(state["hash"], state["mfi"], indices(state.get("ib"), count, start),
                               texOf(state.get("ps-t0")), texOf(state.get("ps-t1")), texOf(state.get("ps-t2")), state["fix"])] += 1

            for name, lines in secs.items():
                if not name.startswith("textureoverride") or "remap" not in name:
                    continue
                h = next((v for k, v in map(kv, lines) if k == "hash"), None)
                mfi = next((v for k, v in map(kv, lines) if k == "match_first_index"), "")
                if h is None:
                    continue
                run(name, {"hash": h, "mfi": mfi, "fix": False})
    return draws, conditional


if __name__ == "__main__":
    a, ca = table(sys.argv[1])
    b, cb = table(sys.argv[2])
    same = a == b
    print("draws", sum(a.values()), "vs", sum(b.values()), "SAME" if same else "DIFFER", "(conditional)" if ca or cb else "")
    if not same:
        for row, n in sorted((a - b).items()):
            print("  only A x%d" % n, row)
        for row, n in sorted((b - a).items()):
            print("  only B x%d" % n, row)
