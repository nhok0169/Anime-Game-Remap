#
# ===== charlotteHurlockList =====
#
# CharlotteHurlock -> Charlotte from the API alone -- yelanList.py with Charlotte's data and the two things her target
# changes: the parser AND the fixer written out here as lists of the library's generic edits, no GIMI template, no GIMI
# parser or fixer class beyond the generic GIMIParser / GIMIFixer that run a list. The compiled fix is
# makeGIMIMergeFixer's row, which Tools/Misc/Diagnostics/listAB.py compares this with:
#
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/charlotteHurlockList.py <mod folder> ... --processes
#
#   py -3 charlotteHurlockList.py <mod folder>          fixes the folder with this parser and fixer
#
# The parse is yelanList.py's, plus one table column: a slot that borrows its donor's textures takes the donor's NORMAL MAP
# too (donorNormalMap), because Charlotte reads one -- without it the slot's draw reads whatever normal map was bound.
#
# The fix is yelanList.py's (keqingList.py's merge plus one buffer ResGroupCollect), onto a target that READS A NORMAL MAP:
#
#   * Charlotte's draws read normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2 under ORFix -- the skin's own
#     normal-map layout, so a slot in it keeps its registers and a plain slot is shifted UP
#   * a slot's bindings go onto the registers their NAMES say (TexRegLayout.byName), where the names can be believed: every
#     texture at ps-t0..2 names exactly one role, no two the same. A mod dumped from the game writes them in the game's
#     order, which ORFix reads rotated
#   * a slot in the normal-map layout that calls ORFix itself keeps its call, and gets one more per BINDING GENERATION
#     (a section binding twice, then drawing twice, needs two)
#   * no light map bands
#   * all six of her slots land on Charlotte's body: Body A in the mod's own file, each other in a copy .ini (1 ... 5)
#

import os
import sys

import FixRaidenBoss2 as FRB


K, N, C = FRB.IniKeywords, FRB.IniNamingTools, FRB.GIMIClassicFixer.RegValChecks
SOURCE, TARGET = "CharlotteHurlock", "Charlotte"
FRB.CppGlobalModTypes.registerAll()
MOD_TYPES = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
SKIN, CHARLOTTE = MOD_TYPES[SOURCE], MOD_TYPES[TARGET]

# ===================================================================================================== the pair's data

# Her 6.7 frame analysis, as CharlotteHurlockParser.cpp has it: a Body of four slots (A, B and D read a normal map, C does
# not; C and D have no textures of their own -- the game draws C with B's set and D with A's), Bangs drawn with Body A's
# set and Eyes with Body B's.
# (component, the mod type name its hashes are filed under, texcoord stride, the game's vertex count,
#  [(slot, match_first_index, diffuse register, light map register, normal map register, texture donor, the donor's
#    normal map too)])
COMPONENTS = [
    ("Body", "CharlotteHurlockBody", 20, 30214, [("A", "0", "ps-t1", "ps-t2", "ps-t0", "", False),
                                                 ("B", "53529", "ps-t1", "ps-t2", "ps-t0", "", False),
                                                 ("C", "99756", "ps-t0", "ps-t1", "", "Body;B", True),
                                                 ("D", "103914", "ps-t1", "ps-t2", "ps-t0", "Body;A", True)]),
    ("Bangs", "CharlotteHurlockBangs", 12, 1840, [("A", "0", "ps-t1", "ps-t2", "ps-t0", "Body;A", True)]),
    ("Eyes", "CharlotteHurlockEyes", 12, 120, [("A", "0", "ps-t0", "ps-t1", "", "Body;B", True)])]
FOLDER, VERSION, PREFIX = "CharlotteHurlock", "6_7", "CharlotteHurlock"
POSITION_STRIDE, BLEND_STRIDE = 40, 32
NAME, MOD_NAME, TEXCOORD_STRIDE, VERTEX_COUNT, SLOTS = range(5)
SLOT, INDEX, DIFFUSE, LIGHT_MAP, NORMAL_MAP, DONOR, DONOR_NORMAL_MAP = range(7)

# Which of Charlotte's objects each slot lands on (CharlotteHurlockFixer.cpp: every one her body), and the GAME model's
# index count of the slot -- the Body first in merge order, so its buffers need no offset
SLOT_TARGETS = {("Body", "A"): ("body", 53529), ("Body", "B"): ("body", 46227), ("Body", "C"): ("body", 4158),
                ("Body", "D"): ("body", 258), ("Bangs", "A"): ("body", 7104), ("Eyes", "A"): ("body", 468)}
TARGET_OBJS = ["head", "body"]                            # Charlotte's draw order

# Charlotte's draws READ A NORMAL MAP: normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2, ORFix before each draw --
# the skin's own normal-map layout. A plain slot of the skin binds diffuse / light map at ps-t0 / ps-t1
TEX_REGS = ["ps-t0", "ps-t1", "ps-t2"]
ROLES_ON_TARGET = FRB.TexRegLayout.fixLibraryRoles(True)
FIX_CALL = K.ORFixPath
PLAIN_LAYOUT = {"ps-t0": ["ps-t1"], "ps-t1": ["ps-t2"]}
FACE_REG = "ps-t1"                                         # both skins bind the face diffuse at ps-t1 since GI 6.x

BANDS = []                                                 # no light map band moves (CharlotteHurlockFixer.cpp)
MIPMAPS, COMPRESS = True, False
# which .ini each slot lands in: an object's first slot the mod's own (0), each later one a copy (1, ...)
GROUP = {slot: [s for s, (o, _) in SLOT_TARGETS.items() if o == obj].index(slot) for slot, (obj, _) in SLOT_TARGETS.items()}
GROUPS = max(GROUP.values()) + 1

KINDS = ["ib", "blend", "position", "texcoord", "other"]
FACE = ("", "face")
graph = lambda obj: (0, *obj)

# Her objects, per component: each drawn slot (by the component's ib hash and the slot's match_first_index), each buffer
# kind (by its own hash), and each texture of a slot with textures of its own (tex_<slot>_<role>) -- so a texture override
# is an object too, as in ayakaList.py
ROLES = lambda s: [("normalmap", s[NORMAL_MAP]), ("diffuse", s[DIFFUSE]), ("lightmap", s[LIGHT_MAP])]
TEX = lambda component, slot, role: (component, f"tex_{slot.lower()}_{role}")
TEXTURES = [TEX(c[NAME], s[SLOT], role) for c in COMPONENTS for s in c[SLOTS] if not s[DONOR] for role, reg in ROLES(s) if reg]
SLOT_OBJS = [(c[NAME], s[SLOT]) for c in COMPONENTS for s in c[SLOTS]]
OBJS = SLOT_OBJS + [(c[NAME], k) for c in COMPONENTS for k in KINDS] + TEXTURES + [FACE]
HASH_OBJECT = {"position_vb": "position", "blend_vb": "blend", "texcoord_vb": "texcoord", "draw_vb": "other", "ib": "ib"}

# Her game files, published under GI/CharlotteHurlock/6_7 as CharlotteHurlock<Component><Slot><Kind>: per slot its
# textures (its donor's, for a slot with none of its own -- with the donor's normal map where the table says) and its
# index buffer, then each component's buffers -- no face diffuse,
# which a 6.x skin's mods bind at either register. (object, register, the texture object it stands for, its name in the
# .ini, file, extension, its resource's keys, keys after a reference to it, referenced once per section)
BUFFER = lambda stride: [("type", "Buffer"), ("stride", str(stride))]
INDEX_BUFFER = [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")]


def gameFiles():
    files = []
    for c in COMPONENTS:
        for s in c[SLOTS]:
            obj, file = (c[NAME], s[SLOT]), c[NAME] + s[SLOT]
            owner, ownerSlot = s[DONOR].split(";") if s[DONOR] else (c[NAME], s[SLOT])
            for role, reg in ROLES(s):
                name = owner + ownerSlot + {"normalmap": "NormalMap", "diffuse": "Diffuse", "lightmap": "LightMap"}[role]
                if reg and not (s[DONOR] and role == "normalmap" and not s[DONOR_NORMAL_MAP]):
                    files.append((obj, reg, TEX(owner, ownerSlot, role), name, name, ".dds", [], [], True))
            files.append((obj, K.Ib, None, file + "Ib", file, ".ib", INDEX_BUFFER, [], True))
        draw = [("handling", "skip"), ("draw", f"{c[VERTEX_COUNT]},0")] if c[VERTEX_COUNT] > 0 else []
        files.append(((c[NAME], "blend"), K.Vb1, None, c[NAME] + "Blend", c[NAME] + "Blend", ".buf", BUFFER(BLEND_STRIDE), draw, False))
        files.append(((c[NAME], "position"), K.Vb0, None, c[NAME] + "Position", c[NAME] + "Position", ".buf", BUFFER(POSITION_STRIDE), [], False))
        files.append(((c[NAME], "texcoord"), K.Vb1, None, c[NAME] + "Texcoord", c[NAME] + "Texcoord", ".buf", BUFFER(c[TEXCOORD_STRIDE]), [], False))
    return files


FILES = gameFiles()
OBJ, REG, TEXOBJ, FNAME, FILE, EXT, RES_KEYS, REF_KEYS, PER_SECTION = range(9)
RESOURCE = lambda name: N.getRemapDLResourceName(SOURCE + name)       # Resource<Mod><Name>RemapDL

Z3 = FRB.Z3Context()                                                  # outlives every section a list makes
edits = lambda perObj: FRB.GraphGroupEdit([perObj])
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, groups: make() if group == 0 else [])


def variable(data, name):
    found = data.variables()
    return found[name] if name in found else None


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    version = iniFile.fromVersion

    # ONE CLASSIFIER PER COMPONENT, each looking hashes up among its own component's rows; a drawn slot is the
    # component's ib hash at the slot's match_first_index
    classifiers = [FRB.GIMISectionClassifier({**{key: (c[NAME], kind) for key, kind in HASH_OBJECT.items()},
                                              **{obj[1]: obj for obj in TEXTURES if obj[0] == c[NAME]}, "tex_face_diffuse": FACE},
                                             SKIN.hashes, {}, SKIN.indices, version, hashNonVersionVals = [c[MOD_NAME], None])
                   for c in COMPONENTS]
    slotOf = {(c[NAME], s[INDEX]): (c[NAME], s[SLOT]) for c in COMPONENTS for s in c[SLOTS]}

    def classifyOwn(gimiParser, name, section, disjoint, part, kvps):
        if kvps is None:
            return []
        index = kvps.getVals(K.MatchFirstIndex) or ([section.firstVal(K.MatchFirstIndex)]
                                                    if section is not None and section.firstVal(K.MatchFirstIndex) is not None else [])
        for c, classifier in zip(COMPONENTS, classifiers):
            found = [tuple(o) for o in classifier(gimiParser, name, section, disjoint, part, kvps)]
            if found:
                return [slotOf.get((c[NAME], index[0].strip()), o) if index and o == (c[NAME], "ib") else o for o in found]
        return []

    # the variables the steps file, in this parser's own parse data (the parser is made at the end of this function)
    var = lambda name: parser.parseData.variables()[name]

    # what the mod writes for each object, each line with the `if` it sits under
    rows = lambda obj, key = None: [r for r in var(FRB.IniParseRows.Objs) if tuple(r.graphId[1:]) == obj
                                    and (key is None or r.key.strip().lower() == key)]
    hashOf = lambda section: next((key[-1] for c in COMPONENTS for key in SKIN.hashes.getKeys(
        section.firstVal(K.Hash).strip().lower(), version, [c[MOD_NAME], None])), None)
    bindsPosition = lambda f: any(hashOf(s) == "position_vb" and FRB.GraphCollect.rowsOf(f.sectionGraph(n), K.Vb0)
                                  for n, s in f.getIfTemplates().items() if s.firstVal(K.Hash) is not None)

    # ---- AN OBJECT A LINKED .INI HAS AND THIS FILE, WHICH BINDS THE BUFFERS, LACKS IS ADOPTED: a slot it draws, or a
    #      recolour of one of her textures. Found by what its section carries (its hash, and a slot's match_first_index);
    #      a section moves only when none of the sections it reaches is named in the other file too
    def identity(obj):
        get = lambda modName, key: SKIN.hashes.get([modName, key], version, False)
        modName = next((c[MOD_NAME] for c in COMPONENTS if c[NAME] == obj[0]), COMPONENTS[0][MOD_NAME])
        if obj in TEXTURES or obj == FACE:
            found = get(modName, obj[1] if obj != FACE else "tex_face_diffuse")
            return {K.Hash: found} if found else {}
        index = next((s[INDEX] for c in COMPONENTS for s in c[SLOTS] if (c[NAME], s[SLOT]) == obj), None)
        key = "ib" if index is not None else next((k for k, kind in HASH_OBJECT.items() if kind == obj[1]), None)
        found = get(modName, key) if key else None
        return ({K.Hash: found} if found else {}) | ({K.MatchFirstIndex: index} if found and index is not None else {})
    sectionWith = lambda f, ident: next((n for n, s in f.getIfTemplates().items() if ident and all(
        (s.firstVal(key) or "").strip().lower() == val.lower() for key, val in ident.items())), "")
    reached = lambda f, root: set(f.sectionGraph(root).sections.keys())
    movable = lambda f, root, other: not reached(f, root) & set(other.getIfTemplates().keys())
    ADOPTABLE = SLOT_OBJS + TEXTURES

    def givenAway():
        """this file's objects a linked .ini that binds the buffers adopts -- asked as that file's adoptions() asks it"""
        if iniFile.file is None or bindsPosition(iniFile):
            return []
        own = FRB.IniFile(iniFile.file)
        return [obj for obj in ADOPTABLE if any(bindsPosition(s) and not sectionWith(s, identity(obj)) and sectionWith(own, identity(obj))
                                                and movable(own, sectionWith(own, identity(obj)), s) for s in iniFile.linkedInis())]

    given = []
    def classify(*args):
        if not given:
            given.append(givenAway())
        return [obj for obj in classifyOwn(*args) if tuple(obj) not in given[0]]

    def adoptions():
        """(object, its sections, the resources they bind) for each object this file, which binds the buffers, lacks:
        the sibling's section of it, with every section it reaches, copied out of the linked .ini -- the resources renamed
        <name>RemapRef, for the fix to declare here (IniFile.copyGraph)"""
        if not bindsPosition(iniFile):
            return []
        found, taken = [], set()
        for obj in ADOPTABLE:
            if sectionWith(iniFile, identity(obj)):
                continue
            for s in iniFile.linkedInis():
                root = sectionWith(s, identity(obj))
                if root and s.file is not None and movable(s, root, iniFile) and not reached(s, root) & taken:
                    taken |= reached(s, root)
                    found.append((obj, *s.copyGraph(root)))
                    break
        return found

    adopt = onGroup0(lambda: [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, sections = sections:
                                              [section for _, section in sections] if group == 0 else [])
                              for obj, sections, _ in var("adoptions")])

    # ---- which of her game files the mod needs, one rule at a time
    def drawsMesh(files):
        """a file binding none of her mesh (icons, a watcher of her position) downloads nothing -- but one recolouring her
        textures by hash, which no linked .ini draws the mesh for, draws the whole skin from her game files with its recolours"""
        binds = (K.Vb0, K.Vb1, "vb2", K.Ib, K.DrawIndexed, "draw", "ps-t0", "ps-t1", "ps-t2", "ps-t3")
        mesh = SLOT_OBJS + [(c[NAME], k) for c in COMPONENTS for k in ("ib", "blend", "position", "texcoord")]
        if any(rows(obj, key) for obj in mesh for key in binds):
            return files
        recolours = any(rows(obj, K.This) for obj in TEXTURES)
        return files if recolours and not any(bindsPosition(s) for s in iniFile.linkedInis()) else []

    def recoloured(files):
        """a texture the mod recolours by hash is bound in place of her game file: the override's first `this =` -- her
        draws never bind her own textures on the target, so an override by hash would never fire"""
        this = lambda obj: next((r.value.strip() for r in rows(obj, K.This)), None)
        return [f[:FNAME] + (this(f[TEXOBJ]),) + f[FNAME + 1:] if f[TEXOBJ] and this(f[TEXOBJ]) else f for f in files]

    SLOT_TABLE = {(c[NAME], s[SLOT]): s for c in COMPONENTS for s in c[SLOTS]}

    def borrowed(files):
        """downloads off: a slot with no textures of its own draws with its donor slot's, as the mod binds them -- left
        unbound, it would draw with the TARGET's own textures"""
        if downloads:
            return files
        def donorBinding(f):
            owner, (_, slot, role) = f[TEXOBJ][0], f[TEXOBJ][1].split("_")
            donor = (owner, slot.upper())
            reg = dict(ROLES(SLOT_TABLE[donor]))[role]
            return next((N.boundResource(r.value) for r in rows(donor, reg)), None)
        borrows = lambda f: f[TEXOBJ] and SLOT_TABLE[f[OBJ]][DONOR] and downloadName(f) == RESOURCE(f[FNAME]) and donorBinding(f)
        return [f[:FNAME] + (donorBinding(f),) + f[FNAME + 1:] if borrows(f) else f for f in files]

    def notUndrawn(files):
        """a slot the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards"""
        skip = lambda obj: [r for r in rows(obj, K.Handling) if r.value.strip().lower() == K.Skip]
        return [f for f in files if not (f[OBJ] in SLOT_OBJS and not rows(f[OBJ]) and rows((f[OBJ][0], "position")) and skip((f[OBJ][0], "ib")))]

    def notSiblingSupplied(files):
        """a file whose buffers a linked .ini binds: only its own objects"""
        if any(rows((c[NAME], "position")) for c in COMPONENTS) or not any(bindsPosition(s) for s in iniFile.linkedInis()):
            return files
        return [f for f in files if f[OBJ] in SLOT_OBJS and rows(f[OBJ])]

    # ---- each needed file referenced: an object with no section gets one, carrying its hash (and match_first_index)
    downloadName = lambda f: f[FNAME] if f[FNAME].startswith("Resource") else RESOURCE(f[FNAME])

    def invented(obj):
        lines = []
        for i, f in enumerate([f for f in var("files") if f[OBJ] == obj]):
            ref = [(f[REG], downloadName(f))]
            lines = list(identity(obj).items()) + ref if i == 0 else \
                    (ref + lines if f[PER_SECTION] else lines + ref + list(f[REF_KEYS]))
        return lines

    invent = [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, obj = obj: [
                 FRB.SectionText(Z3, N.getTextureOverrideRemapFix(*obj, SOURCE)).keys(invented(obj)).build()]
                 if group == 0 and not rows(obj) and identity(obj) and invented(obj) else []) for obj in OBJS]

    def fill(f):
        """referenced where the mod leaves it out: at the top of each section (a texture, an ib), or on every part (a buffer)"""
        mode = FRB.RegFillMissingMode.TopdownCover if f[PER_SECTION] else FRB.RegFillMissingMode.FillMissing
        isDownload = downloadName(f) == RESOURCE(f[FNAME])         # a recolour is the mod's own file: no download needed
        edit = FRB.RegFillMissing(f[REG], [(f[REG], downloadName(f))] + ([] if f[PER_SECTION] else list(f[REF_KEYS])), mode, isDownload)
        edit.coverOnlyUncovered = f[PER_SECTION]
        edit.everyMissingPart = not f[PER_SECTION]
        edit.bindBefore = K.DrawIndexed if f[PER_SECTION] else None
        return edit

    downloads = iniFile.downloadMode != FRB.DownloadMode.Disabled
    bound = lambda f: downloads or downloadName(f) != RESOURCE(f[FNAME])
    # a recolour bound after her game files, so it ends up above them
    fills = onGroup0(lambda: [edits({obj: [fill(f) for f in sorted(var("files"), key = lambda f: downloadName(f) != RESOURCE(f[FNAME]))
                                           if f[OBJ] == obj and bound(f)] for obj in OBJS if rows(obj)})])

    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classify], disjointModObjs = False, modTypeId = modTypeId,
        commandEdits = [
            FRB.GraphVarApply([], adoptions, "adoptions"),
            FRB.GraphVarApply(["adoptions"], lambda found: sorted(r for _, _, resources in found or [] for r in resources),
                              "adoptedRefs"),
            adopt,
            FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = FRB.IniParseRows.Objs, withConditions = True),
            FRB.GraphVarApply([], lambda: list(FILES), "files"),
            FRB.GraphVarApply(["files"], drawsMesh, "files"),
            FRB.GraphVarApply(["files"], recoloured, "files"),
            FRB.GraphVarApply(["files"], borrowed, "files"),
            FRB.GraphVarApply(["files"], notUndrawn, "files"),
            FRB.GraphVarApply(["files"], notSiblingSupplied, "files"),
            *(invent if downloads else []), fills])
    return parser


# ======================================================================================================== fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser._iniFile
    fromVersion, toVersion = iniFile.fromVersion, iniFile.toVersion
    data = parser.parseData
    var = lambda name: variable(data, name)
    folder = os.path.abspath(iniFile.folder)
    kept = []                                                         # what the edits borrow, as long as the fixer
    keep = lambda thing: kept.append(thing) or thing

    # what the mod writes for each object, each line with the `if` it sits under -- read at the start of the fix, so it
    # sees the game files the parser referenced too
    fixRows = FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = "fixRows", withConditions = True)
    rows = lambda obj, key: [r for r in data.collected("fixRows") if tuple(r.graphId[1:]) == obj and r.key.strip().lower() == key]
    downloaded = {RESOURCE(f[FNAME]): FRB.DownloadTools.fixedFileName(PREFIX, f[FILE], f[EXT]) for f in FILES}
    # the file a binding names: its resource's `filename =`, else the game file the parser referenced
    def fileOf(value):
        res = iniFile.resourceNamed(value or "") or N.boundResource(value or "")
        refs = dict(var("adoptedRefs") or [])                        # a linked .ini's resource the parser bound here
        file = (iniFile.getSection(res).firstVal(K.Filename) if res in iniFile.getSectionNames() else None) or downloaded.get(res)             or next((v for k, v in refs.get(res, []) if k.lower() == K.Filename), None)
        return os.path.normpath(os.path.join(folder, file.strip())) if file and file.strip() else ""

    # 0. each game file the parser referenced, declared and fetched -- once, however many objects name it -- then each
    #    linked .ini resource it bound
    named_ = {}
    for f in FILES:
        named_.setdefault(f[FNAME], []).append(f)
    declare = [FRB.ResRegCollect(
                   srcRegs = {graph(f[OBJ]): f[REG] for f in fs},
                   resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name), {
                       RESOURCE(name): FRB.FileDownloadCreate.File(
                           fs[0][RES_KEYS], FRB.DownloadTools.fixedFileName(PREFIX, fs[0][FILE], fs[0][EXT]),
                           FRB.DownloadTools.url("GI", FOLDER, VERSION, PREFIX, fs[0][FILE], fs[0][EXT]))})},
                   resPredicates = {graph(f[OBJ]): lambda reg, value, d, name = name: value.strip() == RESOURCE(name) for f in fs})
               for name, fs in named_.items()]
    # a resource is declared where something drawn binds it (an adopted recolour's other branches bind nothing here)
    drawnBinds = lambda name: any(N.boundResource(r.value) == name for r in data.collected("fixRows") if tuple(r.graphId[1:]) not in TEXTURES)
    declare.append(onGroup0(lambda: [FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                                     sectionsOf = lambda group, sec = keep(FRB.SectionText(Z3, name).keys(keys).build()): [sec])
                                     for name, keys in var("adoptedRefs") or [] if drawnBinds(name)]))

    # THE DECISIONS, each off the slot's own section (through `run =`):
    #   * which layout it is in -- a slot binding a ps-t2 reads normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2,
    #     any other diffuse / light map at ps-t0 / ps-t1 (mods of one slot disagree)
    #   * whether its NAMES can be believed: every texture at ps-t0..2 names exactly one role, no two the same (one mod of
    #     another skin labels its textures one position off, and "Shadow" names none)
    #   * whether it calls ORFix / NNFix itself
    SLOTS_ = [(c[NAME], s[SLOT]) for c in COMPONENTS for s in c[SLOTS]]
    first = lambda slot, reg: next((N.boundResource(r.value) for r in rows(slot, reg)), "")
    roleOf = lambda res: ("normalmap" if C.isNormalMap(res) else "lightmap" if C.isLightMap(res) else "diffuse" if C.isDiffuse(res) else None)
    def believed(slot):
        roles = [roleOf(first(slot, reg)) for reg in TEX_REGS if first(slot, reg)]
        return None not in roles and len(roles) == len(set(roles))
    isFixCall = lambda val: val.strip().lower() in (K.ORFixPath.lower(), K.NNFixPath.lower())
    layouts = FRB.GraphVarApply([], lambda: {slot: bool(rows(slot, "ps-t2")) for slot in SLOTS_}, "normalLayout")
    names = FRB.GraphVarApply([], lambda: {slot: believed(slot) for slot in SLOTS_}, "byName")
    ownFixes = FRB.GraphVarApply([], lambda: {slot: any(isFixCall(r.value) for r in rows(slot, K.Run)) for slot in SLOTS_}, "ownFix")
    normal, byName = (lambda slot: var("normalLayout")[slot]), (lambda slot: var("byName")[slot])
    keepsOwnFix = lambda slot: normal(slot) and var("ownFix")[slot]

    # 1. a slot read in the plain layout calls TexFx's plain variants: the target's normal-map ones
    texFx = [FRB.RegNewVals({K.Run: FRB.ReplaceIf(call, lambda val, modType, call = call: FRB.TexFxLayout.retarget(val, True) == call)})
             for call in FRB.TexFxLayout.calls(True)]
    texFxLayout = onGroup0(lambda: [edits({slot: texFx for slot in SLOTS_ if not normal(slot)})])

    # 2. every slot onto the target's layout: by NAME where the names can be believed, else a plain slot shifted up
    layout = onGroup0(lambda: [edits({**{slot: [FRB.RegRemap(FRB.TexRegLayout.byName(ROLES_ON_TARGET, TEX_REGS))]
                                         for slot in SLOTS_ if byName(slot)},
                                      **{slot: [FRB.RegRemap(PLAIN_LAYOUT)] for slot in SLOTS_ if not byName(slot) and not normal(slot)}})])

    # 3. every ORFix / NNFix call of the mod goes -- step 10 calls ORFix again -- but a normal-map slot's own call, which
    #    already reads the target's layout
    removeFixCalls = FRB.RegRemove({K.Run: lambda _i, val: isFixCall(val)})
    fixCallsOut = onGroup0(lambda: [edits({slot: [removeFixCalls] for slot in SLOT_TARGETS if not keepsOwnFix(slot)})])

    # 5. The target's hashes and indices, before the remap folds the components together (each component's hashes are filed
    #    under its own mod type name)
    hashRemap = lambda component, notFound = K.HashNotFound: FRB.RegAssetRemap(
        {K.Hash: (SKIN.hashes, notFound)}, toModName, SOURCE + component, fromVersion, toVersion)
    index = lambda obj: CHARLOTTE.indices.get([toModName, "", obj], toVersion, False)
    remapAssets = edits({**{slot: [hashRemap(slot[0]), FRB.RegNewVals({K.MatchFirstIndex: index(obj)})] for slot, (obj, _) in SLOT_TARGETS.items()},
                         **{(c[NAME], kind): [hashRemap(c[NAME])] for c in COMPONENTS for kind in KINDS}, FACE: [hashRemap("Body", None)]})

    # 6. each slot onto the target's object, as a merge does (Keqing's): the first slot of an object in the mod's own file, each
    #    later one in a copy of it (group 1, ...). Every component's buffers onto the target's through the Body's
    keepAll = lambda kind: [(0, "", kind, lambda name: name)]
    slotRemap = FRB.GraphGroupRemap({
        **{graph((c[NAME], kind)): keepAll(kind) if c[NAME] == "Body" else [] for c in COMPONENTS for kind in KINDS},
        **{graph(slot): [(GROUP[slot], "", obj)] for slot, (obj, _) in SLOT_TARGETS.items()},
        graph(FACE): [(0, *FACE, lambda name: name)],
        **{graph(obj): [] for obj in TEXTURES}})                    # a recolour is bound on its slots: its override goes

    everyGroup = lambda perObj: FRB.GraphGroupEdit([perObj], everyGroup = True)

    # 7. every section takes its remap name
    rename = lambda name: [FRB.GraphRename(lambda section: name(section, toModName))]
    renames = everyGroup({**{("", obj): rename(N.getRemapFixName) for obj in TARGET_OBJS + ["position", "texcoord", "other"]},
                     ("", "ib"): rename(N.getRemapIbName), ("", "blend"): rename(N.getRemapBlendName), FACE: rename(N.getRemapFixName)})

    # 8. THE BUFFERS MERGED, one set per state of the mod's toggles: each component's files in that state (the skin's game file
    #    where the mod has none), each component's blend through its own vertex group row, and each of the target's objects'
    #    index buffers -- the head's is the Bang's and the Eye's, one after the other
    def filesOf(component, kind, reg, here):
        found = [FRB.GraphCollect.Row.conditioned(fileOf(r.value), r.condition) for r in rows((component, kind), reg) if fileOf(r.value)]
        game = os.path.normpath(os.path.join(folder, FRB.DownloadTools.fixedFileName(PREFIX, component + kind.capitalize(), ".buf")))
        return FRB.GraphCollect.valueUnder(found, found[0].value, here, Z3) if found else game

    def ibOf(slot, here):
        found = [FRB.GraphCollect.Row.conditioned("" if r.value.strip().lower() == K.Null else fileOf(r.value), r.condition)
                 for r in rows(slot, K.Ib)]
        return FRB.GraphCollect.valueUnder(found, found[0].value, here, Z3) if found else ""

    formatOf = lambda value: (lambda res: (iniFile.getSection(res).firstVal(K.Format) or "").upper()
                              if res in iniFile.getSectionNames() else "")(N.boundResource(value))

    def mergeGroup(query, isBuilt):
        here = None if query is None else FRB.ResGroupCollect.combineQueries(query, FRB.Z3Predicate.trueValue(Z3), Z3)
        group = FRB.VGMergeGroupResource(SOURCE + toModName + "Buffers", isBuilt = isBuilt)
        group.components = [FRB.VGMergeComponentFiles(
            FRB.VGMergeComponentSpec(c[NAME], SKIN.vgRemaps.get([SOURCE, c[NAME], toModName, ""], [fromVersion, toVersion], False)),
            filesOf(c[NAME], "blend", K.Vb1, here), filesOf(c[NAME], "position", K.Vb0, here), filesOf(c[NAME], "texcoord", K.Vb1, here))
            for c in COMPONENTS]
        group.objects = [FRB.VGMergeObject(ibOf(slot, here), [(slot[0], ibOf(slot, here))]) for slot in SLOT_TARGETS if ibOf(slot, here)]
        group.ibBytesPerIndex = {fileOf(r.value): 2 for slot in SLOT_TARGETS for r in rows(slot, K.Ib) if "R16" in formatOf(r.value)}
        return group

    # merged BEFORE the slots move: every slot is still its own graph in the mod's own file, so the merge reads one
    # file's states; the remap then carries each rebound section to its object
    merged = lambda kind, reg: (lambda resObj: ({resObj: {(0, COMPONENTS[0][NAME], kind): reg}}, {resObj: {"merge": FRB.BufReplace(resObj, kind)}}))((0, "", "Merged" + kind.capitalize()))
    srcRegs, resEdits = {}, {}
    for kind, reg in (("blend", K.Vb1), ("position", K.Vb0), ("texcoord", K.Vb1)):
        s, e = merged(kind, reg)
        srcRegs.update(s)
        resEdits.update(e)
    for slot, (obj, _) in SLOT_TARGETS.items():
        if slot[0] != COMPONENTS[0][NAME]:            # an index buffer past the first component, shifted by the ones before it
            resObj = (0, "", slot[0] + slot[1] + "MergedIb")
            srcRegs[resObj], resEdits[resObj] = {graph(slot): K.Ib}, {"merge": FRB.BufReplace(resObj, "ib", obj)}
            resEdits[resObj]["merge"].extraKVPs = [(K.Format, "DXGI_FORMAT_R32_UINT")]     # the merge writes 32-bit indices
    for edit in resEdits.values():
        edit["merge"].filePerSection = True
    # a slot's index buffer is an optional member: a state where it is `null` merges the others without it
    slotIbs = {resObj for resObj in srcRegs if resObj[2].endswith("MergedIb")}
    bufferMerge = onGroup0(lambda: [FRB.ResGroupCollect(["merge"], srcRegs, resEdits, {"merge": keep(mergeGroup)},
                                                        optionalResTypes = slotIbs)] if drawsSkin() else [])

    # 9. the draws: each object's index buffer drawn whole where it has no draw, the ib section's off, the blend skinning
    #    every merged vertex and the vertex limit raised to them -- the most any state of the mod merges
    vertices = lambda: max([sum(FRB.CppBufFile.linesOf(filesOf(c[NAME], "blend", K.Vb1, r.condition), BLEND_STRIDE) or c[VERTEX_COUNT]
                                for c in COMPONENTS) for r in rows(("Body", "blend"), K.Vb1)] or
                           [sum(FRB.CppBufFile.linesOf(filesOf(c[NAME], "blend", K.Vb1, None), BLEND_STRIDE) or c[VERTEX_COUNT] for c in COMPONENTS)])
    fillDraw = FRB.RegFillMissing(K.DrawIndexed, "auto", fillMode = FRB.RegFillMissingMode.BottomCover)
    fillDraw.skipWhen = (K.Handling, K.Skip)
    # a slot drawing anything has said what it wants drawn (an `if` chain the fill cannot prove exhaustive, an `ib = null`
    # branch): only a slot that draws nothing gets `drawindexed = auto`. Per .ini: the slot each one holds
    fills = lambda: FRB.GraphGroupEdit([{("", obj): [fillDraw] for slot, (obj, _) in SLOT_TARGETS.items()
                                         if GROUP[slot] == group and not rows(slot, K.DrawIndexed)} for group in range(GROUPS)])
    draws = onGroup0(lambda: [fills(), everyGroup({
        ("", "ib"): [FRB.RegRemove({K.DrawIndexed: None})],
        ("", "blend"): [FRB.RegNewVals({K.Draw: f"{vertices()},0"}), FRB.RegFillMissing(K.Handling, K.Skip, fillMode = FRB.RegFillMissingMode.BottomCover),
                        FRB.RegFillMissing(K.Draw, f"{vertices()},0", fillMode = FRB.RegFillMissingMode.BottomCover)],
        ("", "other"): [FRB.RegNewVals({"override_byte_stride": str(POSITION_STRIDE), "override_vertex_count": str(vertices())}, addNewKVPs = False),
                        FRB.RegFillMissing("override_byte_stride", str(POSITION_STRIDE), fillMode = FRB.RegFillMissingMode.BottomCover),
                        FRB.RegFillMissing("override_vertex_count", str(vertices()), fillMode = FRB.RegFillMissingMode.BottomCover)]})])

    # 10. ORFix, once on each path before its draw -- or, where the mod's own call stays, once per binding generation the
    #     mod's calls do not already serve. Per .ini: the slot each copy holds
    perPath = FRB.RegDelimitedAdd([(K.Run, FIX_CALL)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                  mode = FRB.RegDelimitedAddMode.PerPath)
    perGeneration = FRB.RegDelimitedAdd([(K.Run, FIX_CALL)], {K.DrawIndexed: []}, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                                        invalidatorRegs = {reg: None for reg in TEX_REGS}, coveredRegs = {K.Run: isFixCall})
    fixCalls = onGroup0(lambda: [FRB.GraphGroupEdit([{("", obj): [perGeneration if keepsOwnFix(slot) else perPath]
                                                      for slot, (obj, _) in SLOT_TARGETS.items() if GROUP[slot] == group}
                                                     for group in range(GROUPS)])])

    # 11. the face: its diffuse at ps-t1, no fix call
    face = everyGroup({FACE: [removeFixCalls, FRB.RegRemap({"ps-t0": [FACE_REG]})]})

    # a file with nothing of the skin to remap, or drawing none of the skin's slots (a recolour sibling, bound on the slots of
    # the file that draws them), is left alone
    drawsSkin = lambda: any(rows(slot, K.Hash) for slot in SLOT_TARGETS)
    writeNothing = onGroup0(lambda: [] if drawsSkin() else [FRB.GraphGroupRemove()])

    steps = [fixRows, layouts, names, ownFixes, writeNothing, *declare, texFxLayout, layout, fixCallsOut, remapAssets, bufferMerge,
             slotRemap, renames, draws, fixCalls, face]
    fixer = FRB.GIMIFixer(parser, graphGroupEdits = steps, modsToFix = [toModName])
    fixer.copyPreamble = FRB.IniComments.GIMIObjMergerPreamble
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from CharlotteHurlock to Charlotte with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {SKIN.modTypeId}, toModTypeIds = {CHARLOTTE.modTypeId})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
