"""A GI sweep corpus built from the repo alone: every GI character's identity mod and five structural variants.

    py -3 giSynthCorpus.py <out folder> [--names Yelan,YelanTranquil,...] [--list <corpus.txt>]

There is no GI mod library on every machine (the 245-mod sweep lives on the maintainer's other computer), so
this builds one from `Data/Mod Downloads/GI/<Name>/<version>`: those folders ARE the game's own model as GIMI
buffers and textures, per object (a classic character: `<Name><Obj>.ib`, one Position / Blend / Texcoord) or per
component (a multi-component skin: `<Name><Comp><Obj>.ib`, a Position / Blend / Texcoord per component). The
hashes come from the library's own `HashData` (every version merged, the newest winning) and an object's
`match_first_index` is the running total of the index buffers before it, which is what `IndexData` holds for the
classic characters (checked on Yelan: 0 / 20913 / 51759 / 54042).

Per character, one folder each:

  <Name>Identity   the game's model as a mod: every object drawn with its own textures
  <Name>Merged     a genshin_merge_mods.py-shaped master of two variants behind `$swapvar`, every override only
                   `hash` / `match_first_index` / `run =`, the bindings in command lists; variant 1's index
                   buffers are the same triangles in REVERSE order, so a fix that pairs a branch with the wrong
                   buffer moves bytes
  <Name>MergedNull the same master with one object `ib = null` in variant 1 (a hidden object, not a missing one)
  <Name>Ranges     the first drawn object drawn as two halves under two independent toggles
  <Name>Ib16       every index buffer 16-bit (R16_UINT), when the vertex counts allow it
  <Name>Missing    the identity without its last object (a classic character) or its last component (a skin)
  <Name>Recolour   the identity with one object's textures left to the game, and a sibling `Recolour.ini`
                   replacing that object's diffuse by its texture hash alone (`hash = <diffuse>` / `this =`),
                   behind a `$color` toggle with an `else` branch
  <Name>RecolourOwn the same recolour inside the mesh's own `.ini`
  <Name>Split      the identity with its last object's section and resources in a sibling `Side.ini`, which the
                   file binding the buffers adopts (when that mesh has more than one object, or -- a skin -- is the last
                   component, whose buffers stay in the main file)
  <Name>SplitLinked the same, with `Side.ini` LINKED to the main file (it declares the main file's position buffer,
                   so the two name one resource file) and drawing its object through a `run =` command list --
                   the shape a linked sibling's adoption and give-away actually run on
  <Name>SplitKept  the same, with the main file naming the side's command list too, so nothing is adopted: the side,
                   linked and binding none of the buffers, draws its object itself
  <Name>Face       the identity with a pre-6.x face: its diffuse, by texture hash, bound at ps-t0 alone
  <Name>TexFx      the identity with its first textured object calling TexFx's transparency on its diffuse
  <Name>NoDiffuse  the identity with its first textured object's diffuse left out (a light map with no guide when
                   nothing is downloaded)
  <Name>Plain      the identity bound in the plain layout (diffuse ps-t0, light map ps-t1), the light map's resource
                   named after no role

None of these is a real mod, and none replaces one: they cover the STRUCTURAL axes (branches, ranges, widths,
absences) on every character at once, which is what a change to the templates' shared code moves. `--list`
writes the folders, one per line, for `regressBuilds.py`.
"""
import argparse
import array
import os
import re
import shutil
import sys

Repo = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", ".."))
APISrc = os.path.join(Repo, "Anime Game Remap (for all users)", "api", "src", "py")
sys.path.insert(0, APISrc)
if hasattr(os, "add_dll_directory"):
    os.add_dll_directory(os.path.join(APISrc, "FixRaidenBoss2"))
import FixRaidenBoss2 as FRB  # noqa: E402

Downloads = os.path.join(Repo, "Data", "Mod Downloads", "GI")
Roles = [("Diffuse", "ps-t0"), ("LightMap", "ps-t1")]
SkinRoles = [("NormalMap", "ps-t0"), ("Diffuse", "ps-t1"), ("LightMap", "ps-t2")]


def verKey(v):
    return tuple(int(p) for p in re.findall(r"\d+", v))


def merged(table, name):
    """A name's rows of a version-keyed asset table, every version merged, the newest winning."""
    out = {}
    for ver in sorted(table, key = verKey):
        row = table[ver].get(name)
        if row is not None:
            out.update(row[""] if "" in row and isinstance(row[""], dict) else row)
    return out


def latestFolder(name):
    base = os.path.join(Downloads, name)
    # the newest folder holding the MESH: a later one may carry only textures (Nilou's 5_4)
    vers = [d for d in os.listdir(base) if os.path.isdir(os.path.join(base, d))
            and any(f.endswith("Position.buf") for f in os.listdir(os.path.join(base, d)))]
    return os.path.join(base, max(vers, key = verKey)) if vers else None


class Part:
    """One mesh: a classic character, or one component of a skin."""

    def __init__(self, prefix, files, hashes, folder, indices = None, notObjs = ()):
        self.prefix, self.hashes, self.folder = prefix, hashes, folder
        obj = re.compile(re.escape(prefix) + r"([A-Z][A-Za-z]*)\.ib$")
        self.objs = sorted(m.group(1) for m in (obj.match(f) for f in files)
                           if m and not any(m.group(1).startswith(c) for c in notObjs))
        if indices:
            self.objs.sort(key = lambda o: int(indices.get(o.lower(), "0")))
        else:
            # a skin's slots have no IndexData rows: in the game's draw order, which is the order of their vertices (a
            # dump lays a mesh's vertices out draw by draw) -- an unnamed main mesh draws its Head before its Body
            self.objs.sort(key = lambda o: (self.firstVertex(folder, prefix + o + ".ib"), o))
        self.first, at = {}, 0
        for o in self.objs:
            self.first[o] = at
            at += os.path.getsize(os.path.join(folder, prefix + o + ".ib")) // 4
        pos = os.path.join(folder, prefix + "Position.buf")
        self.vertices = os.path.getsize(pos) // 40 if os.path.isfile(pos) else 0
        self.texStride = (os.path.getsize(os.path.join(folder, prefix + "Texcoord.buf")) // self.vertices
                          if self.vertices else 20)

    @staticmethod
    def firstVertex(folder, ib):
        data = array.array("I")
        data.frombytes(open(os.path.join(folder, ib), "rb").read())
        return min(data) if data else 0

    def textures(self, o):
        roles = SkinRoles if any(os.path.isfile(os.path.join(self.folder, self.prefix + x + "NormalMap.dds")) for x in self.objs) else Roles
        return [(role, reg) for role, reg in roles if os.path.isfile(os.path.join(self.folder, self.prefix + o + role + ".dds"))]

    def ok(self):
        need = ["position_vb", "blend_vb", "texcoord_vb", "ib"]
        return self.vertices > 0 and self.objs and all(k in self.hashes for k in need)


def parts(name):
    folder = latestFolder(name)
    if folder is None:
        return None, []
    files = os.listdir(folder)
    mt = getattr(FRB.ModTypes, name).value
    H = mt.hashes.repo.toNestedDict()
    I = mt.indices.repo.toNestedDict()
    # a component is a mesh of its own (its own Position.buf); the unnamed one, beside named ones, is filed as <Name>Main
    comps = sorted({m.group(1) for m in (re.match(re.escape(name) + r"([A-Z][A-Za-z]*)Position\.buf$", f) for f in files) if m})
    if comps:
        result = [Part(name + c, files, merged(H, name + c), folder) for c in comps]
        if name + "Position.buf" in files:
            result.insert(0, Part(name, files, merged(H, name + "Main"), folder, notObjs = comps))
        return folder, result
    return folder, [Part(name, files, merged(H, name), folder, merged(I, name))]


def reverseIb(src, dst, bits16 = False):
    data = array.array("I")
    with open(src, "rb") as f:
        data.frombytes(f.read())
    tris = [data[i:i + 3] for i in range(0, len(data) - len(data) % 3, 3)]
    out = array.array("I")
    for t in reversed(tris):
        out.extend(t)
    with open(dst, "wb") as f:
        f.write(out.tobytes())


def narrowIb(src, dst):
    data = array.array("I")
    with open(src, "rb") as f:
        data.frombytes(f.read())
    out = array.array("H", data)
    with open(dst, "wb") as f:
        f.write(out.tobytes())


def resources(p, objs, ibDir = "", ibFormat = "DXGI_FORMAT_R32_UINT", suffix = ""):
    lines = []
    for kind, stride in (("Position", 40), ("Blend", 32), ("Texcoord", p.texStride)):
        lines += ["[Resource%s%s%s]" % (p.prefix, kind, suffix), "type = Buffer", "stride = %d" % stride,
                  "filename = %s%s.buf" % (p.prefix, kind), ""]
    for o in objs:
        lines += ["[Resource%s%sIB%s]" % (p.prefix, o, suffix), "type = Buffer", "format = " + ibFormat,
                  "filename = %s%s%s.ib" % (ibDir, p.prefix, o), ""]
    if not suffix:
        for o in objs:
            for role, _ in p.textures(o):
                lines += ["[Resource%s%s%s]" % (p.prefix, o, role), "filename = %s%s%s.dds" % (p.prefix, o, role), ""]
    return lines


def plainOverrides(p, objs, drawOf = None):
    h = p.hashes
    lines = ["[TextureOverride%sPosition]" % p.prefix, "hash = " + h["position_vb"], "vb0 = Resource%sPosition" % p.prefix, "",
             "[TextureOverride%sBlend]" % p.prefix, "hash = " + h["blend_vb"], "vb1 = Resource%sBlend" % p.prefix,
             "handling = skip", "draw = %d,0" % p.vertices, "",
             "[TextureOverride%sTexcoord]" % p.prefix, "hash = " + h["texcoord_vb"], "vb1 = Resource%sTexcoord" % p.prefix, ""]
    if "draw_vb" in h:
        lines += ["[TextureOverride%sVertexLimitRaise]" % p.prefix, "hash = " + h["draw_vb"], ""]
    lines += ["[TextureOverride%sIB]" % p.prefix, "hash = " + h["ib"], "handling = skip", ""]
    for o in objs:
        lines += objSection(p, o, drawOf)
    return lines


def objSection(p, o, drawOf = None):
    lines = ["[TextureOverride%s%s]" % (p.prefix, o), "hash = " + p.hashes["ib"], "match_first_index = %d" % p.first[o],
             "ib = Resource%s%sIB" % (p.prefix, o)]
    lines += ["%s = Resource%s%s%s" % (reg, p.prefix, o, role) for role, reg in p.textures(o)]
    return lines + (drawOf(o) if drawOf else ["drawindexed = auto"]) + [""]


def recolourTarget(ps):
    """The first drawn object whose diffuse HashData names: (part, object, its diffuse hash)"""
    for p in ps:
        for o in p.objs:
            h = p.hashes.get("tex_%s_diffuse" % o.lower())
            if h and any(role == "Diffuse" for role, _ in p.textures(o)):
                return p, o, h
    return None


def recolour(ps):
    """A recolour toggled by `$color`: the object's diffuse replaced by one of two files, by texture hash alone"""
    p, o, h = recolourTarget(ps)
    other = "LightMap" if any(role == "LightMap" for role, _ in p.textures(o)) else "Diffuse"
    return ["[Constants]", "global persist $color = 0", "",
            "[KeyColor]", "key = VK_UP", "type = cycle", "$color = 0,1", "",
            "[TextureOverride%s%sRecolour]" % (p.prefix, o), "hash = " + h,
            "if $color == 0", "    this = Resource%s%sRecolourA" % (p.prefix, o),
            "else", "    this = Resource%s%sRecolourB" % (p.prefix, o), "endif", "",
            "[Resource%s%sRecolourA]" % (p.prefix, o), "filename = %s%sDiffuse.dds" % (p.prefix, o), "",
            "[Resource%s%sRecolourB]" % (p.prefix, o), "filename = %s%s%s.dds" % (p.prefix, o, other), ""]


def unbound(lines, p, o):
    """'lines' without the `ps-tN =` bindings of object 'o' of part 'p' in its own section"""
    out, inside = [], False
    for line in lines:
        if line.startswith("["):
            inside = line == "[TextureOverride%s%s]" % (p.prefix, o)
        if inside and re.match(r"ps-t\d+ = ", line):
            continue
        out.append(line)
    return out


def split(ps):
    """The identity with its last object's section, and that object's resources, in a sibling .ini"""
    p = ps[-1]
    o = p.objs[-1]
    rest = [x for x in p.objs if x != o]
    main = []
    for q in ps:
        objs = rest if q is p else q.objs
        main += plainOverrides(q, objs) + resources(q, objs)
    side = objSection(p, o) + ["[Resource%s%sIB]" % (p.prefix, o), "type = Buffer", "format = DXGI_FORMAT_R32_UINT",
                               "filename = %s%s.ib" % (p.prefix, o), ""]
    for role, _ in p.textures(o):
        side += ["[Resource%s%s%s]" % (p.prefix, o, role), "filename = %s%s%s.dds" % (p.prefix, o, role), ""]
    return main, side


def splitLinked(ps):
    """split(), with the side file linked to the main one and its object drawn through a command list"""
    main, _side = split(ps)
    p = ps[-1]
    o = p.objs[-1]
    body = objSection(p, o)
    head, rest = body[:3], [line for line in body[3:] if line]
    side = head + ["run = CommandList%s%sSide" % (p.prefix, o), "", "[CommandList%s%sSide]" % (p.prefix, o)] + rest + [""]
    side += ["[Resource%s%sIB]" % (p.prefix, o), "type = Buffer", "format = DXGI_FORMAT_R32_UINT",
             "filename = %s%s.ib" % (p.prefix, o), ""]
    for role, _ in p.textures(o):
        side += ["[Resource%s%s%s]" % (p.prefix, o, role), "filename = %s%s%s.dds" % (p.prefix, o, role), ""]
    side += ["[Resource%sPosition]" % p.prefix, "type = Buffer", "stride = 40", "filename = %sPosition.buf" % p.prefix, ""]
    return main, side


def splitKept(ps):
    """splitLinked(), with the main file naming the side's command list too: a graph one of whose sections the adopter
    names is not adopted (IniFile.adoptions), so the side keeps drawing its object -- linked, binding none of the buffers"""
    main, side = splitLinked(ps)
    p = ps[-1]
    return main + ["[CommandList%s%sSide]" % (p.prefix, p.objs[-1]), ""], side


def face(ps):
    """the identity with a pre-6.x face: the face's diffuse, by its texture hash, bound at ps-t0 alone"""
    h = next((p.hashes["tex_face_diffuse"] for p in ps if "tex_face_diffuse" in p.hashes), None)
    if h is None:
        return None
    name = re.sub(r"(Body|Bang|Eye|Main)$", "", ps[0].prefix)
    file = name + "FaceDiffuse.dds"
    if not os.path.isfile(os.path.join(ps[0].folder, file)):
        return None
    return identity(ps) + ["[TextureOverride%sFace]" % name, "hash = " + h, "ps-t0 = Resource%sFaceDiffuse" % name, "",
                           "[Resource%sFaceDiffuse]" % name, "filename = " + file, ""]


def firstTextured(ps):
    """the first object binding a diffuse: (part, object, its textures)"""
    for p in ps:
        for o in p.objs:
            if any(role == "Diffuse" for role, _ in p.textures(o)):
                return p, o, p.textures(o)
    return None


def texFx(ps):
    """the identity with the first textured object calling TexFx's transparency on its diffuse (ps-t69 bound, the
    sub-command for the register the diffuse sits at)"""
    p, o, roles = firstTextured(ps)
    reg = dict(roles)["Diffuse"]
    out, inside = [], False
    for line in identity(ps):
        if line.startswith("["):
            inside = line == "[TextureOverride%s%s]" % (p.prefix, o)
        if inside and line == "drawindexed = auto":
            out += ["ps-t69 = Resource%s%sDiffuse" % (p.prefix, o), "run = CommandList\\TexFx\\TN.%s" % reg[-1]]
        out.append(line)
    return out


def noDiffuse(ps):
    """the identity with the first textured object's diffuse left out (its light map kept): a band move with no guide
    where the diffuse is not downloaded"""
    p, o, _ = firstTextured(ps)
    drop = "Resource%s%sDiffuse" % (p.prefix, o)
    out, skip = [], False
    for line in identity(ps):
        if line.startswith("["):
            skip = line == "[%s]" % drop
        if skip or line.endswith("= " + drop):
            continue
        out.append(line)
    return out


def plain(ps):
    """the identity bound in the PLAIN layout (diffuse ps-t0, light map ps-t1, no normal map), the light map's resource
    named after no role: its diffuse's name says the layout, and its names cannot be believed"""
    out, skip = [], False
    for line in identity(ps):
        if line.startswith("["):
            skip = line.endswith("NormalMap]")
        m = re.match(r"(ps-t\d+) = (Resource\w+?)(NormalMap|Diffuse|LightMap)$", line)
        if skip or (m and m.group(3) == "NormalMap"):
            continue
        if m:
            line = "%s = %s%s" % ({"Diffuse": "ps-t0", "LightMap": "ps-t1"}[m.group(3)], m.group(2),
                                  "Diffuse" if m.group(3) == "Diffuse" else "Tex")
        elif line.startswith("[Resource") and line.endswith("LightMap]"):
            line = line[:-len("LightMap]")] + "Tex]"
        out.append(line)
    return out


def identity(ps, dropLast = False):
    ps = ps[:-1] if dropLast and len(ps) > 1 else ps
    lines = []
    for i, p in enumerate(ps):
        objs = p.objs[:-1] if dropLast and len(ps) == 1 and len(p.objs) > 1 else p.objs
        lines += plainOverrides(p, objs) + resources(p, objs)
    return lines


def ranges(ps):
    lines = ["[Constants]", "global persist $halfA = 1", "global persist $halfB = 1", "",
             "[KeyHalfA]", "key = VK_LEFT", "type = cycle", "$halfA = 0,1", "",
             "[KeyHalfB]", "key = VK_RIGHT", "type = cycle", "$halfB = 0,1", ""]
    for i, p in enumerate(ps):
        target = p.objs[0]
        count = os.path.getsize(os.path.join(p.folder, p.prefix + target + ".ib")) // 4
        half = (count // 6) * 3

        def drawOf(o, target = target, count = count, half = half):
            if o != target or i != 0:
                return ["drawindexed = auto"]
            return ["if $halfA == 1", "    drawindexed = %d, 0, 0" % half, "endif",
                    "if $halfB == 1", "    drawindexed = %d, %d, 0" % (count - half, half), "endif"]
        lines += plainOverrides(p, p.objs, drawOf) + resources(p, p.objs)
    return lines


def master(ps, nullLast = False):
    lines = ["[Constants]", "global persist $swapvar = 0", "global $active", "", "[Present]", "post $active = 0", "",
             "[KeySwap]", "condition = $active == 1", "key = VK_DOWN", "type = cycle", "$swapvar = 0,1", ""]
    for p in ps:
        h = p.hashes
        nulled = p.objs[-1] if nullLast and p is ps[-1] else None
        lines += ["[TextureOverride%sPosition]" % p.prefix, "hash = " + h["position_vb"], "run = CommandList%sPosition" % p.prefix,
                  "$active = 1", "",
                  "[TextureOverride%sBlend]" % p.prefix, "hash = " + h["blend_vb"], "run = CommandList%sBlend" % p.prefix, "",
                  "[TextureOverride%sTexcoord]" % p.prefix, "hash = " + h["texcoord_vb"], "run = CommandList%sTexcoord" % p.prefix, ""]
        if "draw_vb" in h:
            lines += ["[TextureOverride%sVertexLimitRaise]" % p.prefix, "hash = " + h["draw_vb"], ""]
        lines += ["[TextureOverride%sIB]" % p.prefix, "hash = " + h["ib"], "run = CommandList%sIB" % p.prefix, ""]
        for o in p.objs:
            lines += ["[TextureOverride%s%s]" % (p.prefix, o), "hash = " + h["ib"], "match_first_index = %d" % p.first[o],
                      "run = CommandList%s%s" % (p.prefix, o), ""]

        def chain(body):
            out = []
            for v in (0, 1):
                out += [("if" if v == 0 else "else if") + " $swapvar == %d" % v] + ["    " + l for l in body(v)]
            return out + ["endif", ""]
        lines += ["[CommandList%sPosition]" % p.prefix] + chain(lambda v: ["vb0 = Resource%sPosition.%d" % (p.prefix, v)])
        lines += ["[CommandList%sBlend]" % p.prefix] + chain(lambda v: ["vb1 = Resource%sBlend.%d" % (p.prefix, v), "handling = skip",
                                                                     "draw = %d,0" % p.vertices])
        lines += ["[CommandList%sTexcoord]" % p.prefix] + chain(lambda v: ["vb1 = Resource%sTexcoord.%d" % (p.prefix, v)])
        lines += ["[CommandList%sIB]" % p.prefix] + chain(lambda v: ["handling = skip"])
        for o in p.objs:
            def body(v, o = o):
                if v == 1 and o == nulled:
                    return ["ib = null"]
                return (["ib = Resource%s%sIB.%d" % (p.prefix, o, v)]
                        + ["%s = Resource%s%s%s" % (reg, p.prefix, o, role) for role, reg in p.textures(o)]
                        + ["drawindexed = auto"])
            lines += ["[CommandList%s%s]" % (p.prefix, o)] + chain(body)
        for v in (0, 1):
            lines += resources(p, p.objs, ibDir = "" if v == 0 else "Variant1/", suffix = ".%d" % v)
        for o in p.objs:
            for role, _ in p.textures(o):
                lines += ["[Resource%s%s%s]" % (p.prefix, o, role), "filename = %s%s%s.dds" % (p.prefix, o, role), ""]
    return lines


def write(out, name, folder, lines, ps, ibOp = None, variant1 = False, siblings = None):
    if os.path.isdir(out):
        shutil.rmtree(out)
    os.makedirs(out)
    for f in os.listdir(folder):
        if not f.endswith(".ib") or ibOp is None:
            shutil.copy2(os.path.join(folder, f), os.path.join(out, f))
        else:
            ibOp(os.path.join(folder, f), os.path.join(out, f))
    if variant1:
        os.makedirs(os.path.join(out, "Variant1"))
        for p in ps:
            for o in p.objs:
                f = p.prefix + o + ".ib"
                reverseIb(os.path.join(folder, f), os.path.join(out, "Variant1", f))
    with open(os.path.join(out, name + ".ini"), "w", encoding = "utf-8", newline = "\r\n") as f:
        f.write("\n".join(lines))
    for fileName, more in (siblings or {}).items():
        with open(os.path.join(out, fileName), "w", encoding = "utf-8", newline = "\r\n") as f:
            f.write("\n".join(more))


def build(name, root):
    folder, ps = parts(name)
    if folder is None or not ps or not all(p.ok() for p in ps):
        return [], "skipped (no download folder, or hashes missing for " + ", ".join(p.prefix for p in ps if not p.ok()) + ")"
    made = []
    for suffix, lines, kw in (("Identity", identity(ps), {}), ("Merged", master(ps), {"variant1": True}),
                              ("MergedNull", master(ps, True), {"variant1": True}), ("Ranges", ranges(ps), {}),
                              ("Missing", identity(ps, True), {})):
        out = os.path.join(root, name + suffix)
        write(out, name, folder, lines, ps, **kw)
        made.append(out)
    if all(p.vertices < 65536 for p in ps):
        out = os.path.join(root, name + "Ib16")
        lines = []
        for p in ps:
            lines += plainOverrides(p, p.objs) + resources(p, p.objs, ibFormat = "DXGI_FORMAT_R16_UINT")
        write(out, name, folder, lines, ps, ibOp = narrowIb)
        made.append(out)
    target = recolourTarget(ps)
    if target is not None:
        # the recoloured object binds no textures of its own, so the fix fills them from downloads and binds
        # the recolour over the download under the toggle
        mesh = unbound(identity(ps), target[0], target[1])
        out = os.path.join(root, name + "Recolour")
        write(out, name, folder, mesh, ps, siblings = {"Recolour.ini": recolour(ps)})
        made.append(out)
        out = os.path.join(root, name + "RecolourOwn")
        write(out, name, folder, mesh + recolour(ps), ps)
        made.append(out)
    if len(ps[-1].objs) > 1 or len(ps) > 1:
        main, side = split(ps)
        out = os.path.join(root, name + "Split")
        write(out, name, folder, main, ps, siblings = {"Side.ini": side})
        made.append(out)
        main, side = splitLinked(ps)
        out = os.path.join(root, name + "SplitLinked")
        write(out, name, folder, main, ps, siblings = {"Side.ini": side})
        made.append(out)
        main, side = splitKept(ps)
        out = os.path.join(root, name + "SplitKept")
        write(out, name, folder, main, ps, siblings = {"Side.ini": side})
        made.append(out)
    shapes = [("Face", face(ps))]
    if firstTextured(ps) is not None:
        shapes += [("TexFx", texFx(ps)), ("NoDiffuse", noDiffuse(ps)), ("Plain", plain(ps))]
    for suffix, lines in shapes:
        if lines is not None:
            out = os.path.join(root, name + suffix)
            write(out, name, folder, lines, ps)
            made.append(out)
    return made, "%d folders, %s" % (len(made), " + ".join("%s(%s)" % (p.prefix, ",".join(p.objs)) for p in ps))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out")
    ap.add_argument("--names", default = "")
    ap.add_argument("--list", default = "")
    a = ap.parse_args()
    names = [n for n in a.names.split(",") if n] or sorted(d for d in os.listdir(Downloads)
                                                           if os.path.isdir(os.path.join(Downloads, d)) and hasattr(FRB.ModTypes, d))
    os.makedirs(a.out, exist_ok = True)
    every = []
    for n in names:
        made, how = build(n, a.out)
        print("%-26s %s" % (n, how))
        every += made
    if a.list:
        with open(a.list, "w", encoding = "utf-8") as f:
            f.write("\n".join(every) + "\n")
    print("built", len(every), "folders")


if __name__ == "__main__":
    main()
