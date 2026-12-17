"""Does any EXECUTION PATH call a fix library twice over ONE SET OF BINDINGS?

    python fixCallPaths.py <fixed folder> [<fixed folder> ...]

``NNFix`` and ``ORFix`` are **involutions**. They do not set the ``ps-t`` registers, they re-slot
the ones already bound -- ``CommandListReferenceNoNormal`` reads the diffuse out of ``ps-t0`` and
the light map out of ``ps-t1``, and ``CommandListLDX`` writes them back the other way round, while
``CommandListClear`` nulls only the ``Resource*`` refs and leaves the swap standing. Call one twice
over one set of bindings and you are back where you started, with the LIGHT MAP sampled as the
albedo: the model renders **flat green**.

Three units, and only the third is the real invariant:

  * **per section** is what is tempting to write and it OVER-reports. A chain of ``if`` /
    ``else if`` / ``else`` branches is exclusive -- exactly one branch runs -- so two calls in two
    branches of one chain is one call per path, which is right.
  * **per path** is closer, and separate ``if ... endif`` blocks are INDEPENDENT and do stack,
    which is the shape that renders green. But it over-reports too, on this library's own output.
  * **per path per BINDING GENERATION** is the invariant. A call is undone by the next call only
    while the registers underneath it have not moved, so **re-binding a ``ps-t`` resets the
    count**. Where several source objects merge onto one target and need different textures, the
    fix emits one ``ps-t0`` / ``ps-t1`` / ``run = NNFix`` / ``drawindexed`` block per member -- two
    calls on one path, both correct, because the second acts on registers the first never saw.

So the worst path through a section is, since the last rebinding::

    top-level calls  +  sum over chains of (max over that chain's branches)

Two counting mistakes this makes it easy to avoid, both made here first. GIMI spells the chain
``if`` / ``else if`` / ``endif`` -- **two words, no ``elif``** -- so a tally looking for ``elif``
reports every chain as a single branch. And the per-SECTION count reports every exclusive chain as
a violation.

A unit test cannot see this: it needs real mods with real toggles. Fix scratch COPIES of a library
(``runCompiled.py`` per folder) and point this at the output.

Exits non-zero on any violation, and on finding no fixed ``.ini`` at all -- a missing input is not
a pass. Needs nothing but the ``.ini`` files -- no API, no build."""
import os
import re
import sys

# A mod folder may be named in any script -- a Korean-named folder took the whole run down with a
# UnicodeEncodeError on the Windows console's code page (2026-10-05), after the scan had finished.
if hasattr(sys.stdout, "reconfigure"):
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    sys.stderr.reconfigure(encoding="utf-8", errors="replace")
import sys

Section = re.compile(r"^\[(.+)\]$")
FixCall = re.compile(r"^run\s*=.*[\\/](NNFix|ORFix)\s*$", re.IGNORECASE)
Binding = re.compile(r"^ps-t\d+\s*=", re.IGNORECASE)
Marker = "Remap ---"

worst = []
sections = 0
files = 0
RunCall = re.compile(r"^run\s*=\s*(.+)$", re.IGNORECASE)
MaxDepth = 16


def sectionsOf(text):
    """Every section of a file, by its name in lower case (3DMigoto's lookup): its lines"""
    found, name = {}, None
    for line in text.splitlines():
        s = line.split(";", 1)[0].strip() if not line.strip().startswith(";") else ""
        match = Section.match(s)
        if (match is not None):
            name = match.group(1).strip().lower()
            found.setdefault(name, [])
        elif (name is not None and s):
            found[name].append(s)
    return found


def worstOf(lines, known, depth = 0, seen = ()):
    """The most fix-library calls any path through 'lines' makes over one set of bindings, FOLLOWING ``run =`` into the
    command lists of the same file -- a call inside a list the section runs counts on the section's path. Each path is
    a count since its last ``ps-t`` binding; an ``if`` / ``else if`` / ``else`` chain is exclusive, independent blocks
    stack, and a chain with no ``else`` may also run none of its branches"""
    high = 0

    def run(lines, states, depth, seen):
        nonlocal high
        i = 0
        while i < len(lines):
            s = lines[i]
            low = s.lower()
            if low.startswith("if "):
                # the chain: its branches up to the matching endif
                branches, current, nest, j, hasElse = [], [], 0, i + 1, False
                while j < len(lines):
                    l = lines[j].lower()
                    if l.startswith("if "):
                        nest += 1
                    elif l == "endif":
                        if nest == 0:
                            break
                        nest -= 1
                    elif nest == 0 and (l.startswith("else if ") or l.startswith("elif ") or l == "else"):
                        branches.append(current)
                        current = []
                        hasElse = hasElse or l == "else"
                        j += 1
                        continue
                    current.append(lines[j])
                    j += 1
                branches.append(current)
                after = set() if hasElse else set(states)
                for branch in branches:
                    after |= run(branch, set(states), depth, seen)
                states, i = after, j + 1
                continue
            if low == "endif" or low.startswith("else"):
                i += 1                                   # a stray one: 3DMigoto ignores it
                continue
            if Binding.match(s):
                states = {0}
            elif FixCall.match(s):
                states = {n + 1 for n in states}
                high = max([high] + list(states))
            else:
                called = RunCall.match(s)
                name = called.group(1).strip().lower() if called else None
                if name is not None and name in known and name not in seen and depth < MaxDepth:
                    states = run(known[name], states, depth + 1, seen + (name,))
            i += 1
        return states

    run(lines, {0}, depth, seen)
    return high


def worstPath(block, known):
    """Yields (section name, calls on the worst path since the last rebinding) for each remapped TextureOverride"""
    for name, lines in sectionsOf(block).items():
        if name.startswith("textureoverride"):
            yield name, worstOf(lines, known)


for target in sys.argv[1:]:
    for root, _, names in os.walk(target):
        for f in names:
            if (not f.lower().endswith(".ini")):
                continue

            path = os.path.join(root, f)
            try:
                text = open(path, encoding = "utf-8", errors = "replace").read()
            except OSError as error:
                print(f"  UNREADABLE {path}: {error}")
                continue

            if (Marker not in text):
                continue
            files += 1

            text = text.replace("\r\n", "\n")
            for name, calls in worstPath(text.split(Marker, 1)[1], sectionsOf(text)):
                sections += 1
                if (calls > 1):
                    worst.append((os.path.relpath(path, target), name, calls))

print(f"remapped sections checked : {sections}   across {files} fixed .ini files")
print(f"sections where SOME PATH calls a fix library twice over one set of bindings: {len(worst)}")
for path, name, calls in worst[:40]:
    print(f"  {calls} calls on one path   [{name}]   {path}")
if (len(worst) > 40):
    print(f"  ... and {len(worst) - 40} more")

if (not files):
    print("\nNO FIXED .ini FILES FOUND -- nothing was checked, which is not a pass")
    sys.exit(1)
sys.exit(1 if worst else 0)
