#
# ===== aetherHeavenList =====
#
# AetherHeaven -> Aether from the API alone: the parser AND the fixer written out as lists of the library's generic
# edits -- no GIMI template, no GIMI parser or fixer class beyond the generic GIMIParser / GIMIFixer that run a list.
# The compiled fix (GIMIClassicParser::componentParser / GIMIClassicFixer's componentList over AetherHeaven's tables)
# follows this list step for step, its decisions filed under the same variable names.
# Tools/Misc/Diagnostics/listAB.py compares the two:
#
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/aetherHeavenList.py <mod folder> ... --processes
#
#   py -3 aetherHeavenList.py <mod folder>          fixes the folder with this parser and fixer
#
# The file is the pair's DATA, then THE LIST of a skin of several components onto a target of one mesh -- the same list,
# character for character, in yelanList.py and the other skin lists (Tools/Misc/Diagnostics/listLockstep.py
# checks it).
#

import collections
import sys

import FixRaidenBoss2 as FRB


K, N = FRB.IniKeywords, FRB.IniNamingTools
Component = collections.namedtuple("Component", "name modTypeName texcoordStride vertexCount slots")
# a slot: one draw of its component's index buffer, told apart by its match_first_index, whose shader reads a normal map
# or not (normalMap: the normal-map layout, normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2, else the plain one,
# diffuse / light map at ps-t0 / ps-t1); with no textures of its own it draws with its DONOR's (a (component, slot) pair),
# every one of them (its normal map too, which a plain target drops: `readByTarget`)
Slot = collections.namedtuple("Slot", "name index normalMap donor", defaults = (None,))
# a component moved to the target's height: by `offset` (x, y, z), faded out with height (`fade`: whole at or below its first
# height, nothing at or above its second; (0, 0), no fade -- VGComponentSplit.offsetPositionLine), and with onlyWithGameFace
# only where the mod draws the game's face (a mod hiding it brings its own face, and its eyes sit where that face has them)
Offset = collections.namedtuple("Offset", "offset fade onlyWithGameFace", defaults = ((0.0, 0.0), False))

# =============================================================================================== DATA: the pair's own

SOURCE, TARGET = "AetherHeaven", "Aether"

# His 6.3 frame analysis: an UNNAMED main mesh (its hashes filed under AetherHeavenMain) of two slots reading a normal map,
# a Bang drawn with the main Head's set, and an Eye with its own textures (the skin's iris atlas) on a plain shader --
# LumineHeaven's shape, onto a target with one object fewer (he has no dress)
COMPONENTS = [
    Component("", "AetherHeavenMain", 12, 26421, [Slot("Head", "0", True),
                                                  Slot("Body", "31407", True)]),
    Component("Bang", "AetherHeavenBang", 12, 3193, [Slot("A", "0", True, ("", "Head"))]),
    Component("Eye", "AetherHeavenEye", 12, 400, [Slot("A", "0", False)])]
POSITION_STRIDE, BLEND_STRIDE = 40, 32

# which of the target's objects each slot is drawn through: the Bang and the Eye his head, the main Head and Body his BODY,
# and the HAIR of the main Head his head (SPLITS) -- his head draw shades everything as hair, his body draw as cloth, and the
# skin's Head slot holds both
SLOT_TARGETS = {("", "Head"): "body", ("", "Body"): "body", ("", "Hair"): "head", ("Bang", "A"): "head", ("Eye", "A"): "head"}
TARGET_OBJS = ["head", "body"]

# Aether draws every object on the PLAIN shader (diffuse, light map, no normal map) under NNFix, and a slot's bindings go
# where their NAMES say
TARGET_NORMAL_MAP = False
TEX_REGS_BY_NAME = True
# his face is not carried: the two skins draw DIFFERENT face meshes, and a face atlas does not move between them -- on Aether
# his own face is drawn
FACE_REG = ""

BANDS = []                        # no band moves
DIFFUSE_EDITS = {}                # no diffuse edits

OFFSETS = {}                      # no component moved to the target's height
TEXCOORD_STRIDE, TEXCOORD_PAD_FROM = 12, -1         # both Texcoords are 12 bytes a vertex
# a mod hiding the skin's face or head-upper by hash (a mask over the face) hides his: they are other hashes on him
SIDE_MESHES = ["ib_face", "ib_headupper"]
NOT_OUTLINED = []                 # every slot drawn in the target's outline pass too
# the main Head's HAIR split off onto his head: band 0 (3961 of the skin's own 10469 head triangles, all but 4 on the braid /
# head bones), where the cloth and legs sit on 71 and above -- 0-40 takes it with a margin
SPLITS = {("", "Hair"): ("Head", "lightmap", [(0, 40)])}
TEXFX_GUARDS = []                 # every target object some slot lands on
# his skin's one-sided LEFT BACK DRAPE (99 -> 104, shoulder to shin) is MODELLED splayed out to its left, and the skin's
# simulated bones swing it to the middle of its back: pulled in, more the lower it hangs (the whole pull at its hem, y 0.4,
# none at its root, 1.15). And every coat panel (front 58-65, side 66-73, back 74-81, and the drape's lowest links 103 / 104)
# pulled in towards his body's axis, more the lower it hangs: the skin's coat is MODELLED wider than its own bones let it hang
PUSH_AWAY = {"": [FRB.VGPushAway([99, 100, 101, 102, 103, 104], (-3.0, 0.0, -0.15), 0.13, -1, (0.4, 1.15)),
                  FRB.VGPushAway(list(range(58, 82)) + [103, 104], (0.0, 0.0, 0.0), -0.07, 0, (0.4, 1.0))]}
# ...and each drape link rides BOTH of his inner cape chains, half each -- its row's left link and the mirror on his right --
# so it hangs from the middle of his back
SPLIT_GROUPS = {"": {99: [(42, 0.5), (43, 0.5)], 100: [(46, 0.5), (52, 0.5)], 101: [(46, 0.5), (52, 0.5)],
                     102: [(47, 0.5), (53, 0.5)], 103: [(49, 0.5), (55, 0.5)], 104: [(49, 0.5), (55, 0.5)]}}

# ========================================================================================================== THE LIST

FRB.CppGlobalModTypes.registerAll()
MOD_TYPES = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
SKIN, TARGET_TYPE = MOD_TYPES[SOURCE], MOD_TYPES[TARGET]
GAME = FRB.GameTypeIdTools.getName(FRB.GameTypeId(SKIN.gameTypeId))        # her game's download folder

KINDS = ["ib", "blend", "position", "texcoord", "other"]
DRAW_KINDS = ["ib", "other"]          # her game's draw: its ib (skipped) and its vertex limit -- ONE section each on the target
FACE = ("", "face")
SIDES = [("", kind) for kind in SIDE_MESHES]          # her side meshes: unskinned draws of no mod object, by their hash types
TEX_REGS = ["ps-t0", "ps-t1", "ps-t2"]
graph = lambda obj: (0, *obj)

# a slot SPLITS names is drawn from a copy of another slot of its component: the slot its sections come from
SOURCE_OF = lambda slot: (slot[0], SPLITS[slot][0]) if slot in SPLITS else slot
# GIMI's Texcoord.buf of 'stride' bytes a vertex: a colour, then the UVs (then a second UV set)
UV_LAYOUT = lambda stride: [("COLOR", "R8G8B8A8_UNORM"), ("TEXCOORD", "R32G32_FLOAT")] + ([("TEXCOORD1", "R32G32_FLOAT")] if stride > 12 else [])

# which .ini each slot lands in: an object's first slot the mod's own (0), each later one a copy (1, ...)
GROUP, claims = {}, collections.Counter()
for slot, obj in SLOT_TARGETS.items():
    GROUP[slot], claims[obj] = claims[obj], claims[obj] + 1

# her objects, per component: each drawn slot, each buffer kind, and each texture of a slot with textures of its own
# (tex_<slot>_<role>) -- so a recolour by texture hash is an object too, as in ayakaList.py
SLOT_TABLE = {(c.name, s.name): s for c in COMPONENTS for s in c.slots}
MOD_TYPE_OF = {c.name: c.modTypeName for c in COMPONENTS}                   # each component's mod type
ROLES = lambda s: (["normalmap"] if s.normalMap else []) + ["diffuse", "lightmap"]      # the texture roles a slot reads
TEX = lambda component, slot, role: (component, f"tex_{slot.lower()}_{role}")
TEXTURES = [TEX(*obj, role) for obj, s in SLOT_TABLE.items() if not s.donor for role in ROLES(s)]
SLOT_OBJS = list(SLOT_TABLE)
OBJS = SLOT_OBJS + [(c.name, k) for c in COMPONENTS for k in KINDS] + TEXTURES + [FACE] + SIDES
HASH_OBJECT = {"position_vb": "position", "blend_vb": "blend", "texcoord_vb": "texcoord", "draw_vb": "other", "ib": "ib"}

# Her game files, published as GI/<SOURCE>/<version>/<SOURCE><Component><Slot><Kind> (a buffer:
# <SOURCE><Component><Kind>): per slot its textures (its donor's, for a slot with none of its own) and its index buffer, then each component's buffers -- no face diffuse, which a 6.x skin's mods bind at either
# register. A file's `bindings` are what bind it instead, each a row (GraphCollect.Row: its register, the resource and the
# `if` the mod writes it under): a recolour's override, a donor's own binding -- none for a game file, which is downloaded
File = collections.namedtuple("File", "obj reg role texture name file ext resKeys refKeys perSection bindings", defaults = ((),))
SUFFIX = {"normalmap": "NormalMap", "diffuse": "Diffuse", "lightmap": "LightMap"}
BUFFER_FILES = lambda c: [("blend", K.Vb1, BLEND_STRIDE), ("position", K.Vb0, POSITION_STRIDE), ("texcoord", K.Vb1, c.texcoordStride)]
# a texture row is listed at its role's register in the normal-map layout (normal map / diffuse / light map at ps-t0 /
# ps-t1 / ps-t2) and in the plain one (diffuse / light map at ps-t0 / ps-t1), and the parser keeps the one the mod's own
# layout gives it (`onModLayout`)
LAYOUT_REGS = lambda role: sorted({FRB.TexRegLayout.fixLibraryRoles(normal).of(role) for normal in (True, False)} - {""})
FILES = []
for c in COMPONENTS:
    for s in c.slots:
        obj = (c.name, s.name)
        owner = s.donor or obj                       # a slot with no textures of its own takes its donor's
        for role in ROLES(SLOT_TABLE[owner]):
            name = owner[0] + owner[1] + SUFFIX[role]
            for at in LAYOUT_REGS(role):
                FILES.append(File(obj, at, role, TEX(*owner, role), name, name, ".dds", [], [], True))
        FILES.append(File(obj, K.Ib, "ib", None, c.name + s.name + "Ib", c.name + s.name, ".ib", FRB.DownloadTools.ibResourceKVPs(), [], True))
    for kind, reg, stride in BUFFER_FILES(c):
        name = c.name + kind.capitalize()
        FILES.append(File((c.name, kind), reg, kind, None, name, name, ".buf", FRB.DownloadTools.bufResourceKVPs(stride),
                          FRB.DownloadData.blendRefKVPs(c.vertexCount) if kind == "blend" else [], False))
RESOURCE = lambda name: N.getRemapDLResourceName(SOURCE + name)       # a game file's resource: Resource<Mod><Name>RemapDL
DOWNLOADS = {f.name: [g for g in FILES if g.name == f.name] for f in FILES}  # each game file, and every row naming it

Z3 = FRB.Z3Context()                                                  # outlives every section a list makes


def rowsOf(rows, obj, key = None):
    """of `rows` (what a GraphCollect filed), the ones of object `obj` -- and of those, the ones of key `key`, if given"""
    return [r for r in rows if tuple(r.graphId[1:]) == obj and (key is None or r.key.strip().lower() == key)]


def useOf(key, value):
    """what a line of a slot's sections reads (IniSectionGraph.uncoveredWhere): a draw, the bindings at its line; an index
    buffer, the bindings once the section has run (the game draws then) -- never `ib = null`, which hides the slot"""
    key, value = key.strip().lower(), value.strip().lower()
    if key in (K.DrawIndexed, K.Draw):
        return FRB.LineUse.Here
    return FRB.LineUse.AtEnd if key == K.Ib and value != K.Null else FRB.LineUse.Unused


ROW = FRB.GraphCollect.Row.conditioned                 # a line made rather than collected: value, condition, key


def readingOf(rows, slot):
    """how slot `slot` is bound (TexRegLayout.read), off its OWN lines `rows` (before the parser's fills): its first binding at
    each texture register, the skin's layout (DATA's normalMap) where they do not say -- and where it binds none, as its
    donor is (it draws with the donor's set)"""
    first = [(reg, N.boundResource(found[0].value.strip())) for reg in TEX_REGS for found in [rowsOf(rows or [], slot, reg)] if found]
    if not first and SLOT_TABLE[slot].donor:
        return readingOf(rows, SLOT_TABLE[slot].donor)
    return FRB.TexRegLayout.read(first, SLOT_TABLE[slot].normalMap)


byNamed = lambda rows, slot: TEX_REGS_BY_NAME and readingOf(rows, slot).named     # remapped by its resources' NAMES


def bindsRole(rows, slot, role):
    """whether a line (key, value) of slot `slot` binds role `role`: by name (`byNamed`), a binding naming it; else one at
    its layout's register"""
    if byNamed(rows, slot):
        return lambda key, value: key.strip().lower() in TEX_REGS and FRB.TexRegLayout.roleOf(N.boundResource(value.strip())) == role
    reg = readingOf(rows, slot).roles.of(role)
    return lambda key, value: bool(reg) and key.strip().lower() == reg


# a section of plain `key = value` lines
plainSection = lambda name, kvps: FRB.GraphCollect.templateOf([ROW(value, None, key) for key, value in kvps], Z3, name)

# a slot's edits; with a decision's name, only on the slots that decision picked
edits = lambda perObj, onlyObjsIn = "": FRB.GraphGroupEdit([perObj], onlyObjsIn = onlyObjsIn)
everyGroup = lambda perObj, onlyObjsIn = "": FRB.GraphGroupEdit([perObj], everyGroup = True, onlyObjsIn = onlyObjsIn)


# ============================================================================================================ parser

def makeParser(iniFile, modTypeId):
    version = iniFile.fromVersion

    # THE CLASSIFIER, its objects per component: each component's buffers and textures by their hashes among its own mod
    # type's rows (the face among the first's), her side meshes among the skin's own, and a slot by its component's ib
    # refined by the slot's LITERAL match_first_index
    hashKeys = {SOURCE: {kind: obj for kind, obj in zip(SIDE_MESHES, SIDES)}}
    for c in COMPONENTS:
        objs = {key: (c.name, kind) for key, kind in HASH_OBJECT.items()}       # its buffers, by hash type
        objs.update({obj[1]: obj for obj in TEXTURES if obj[0] == c.name})       # its textures, by role
        if c == COMPONENTS[0]:
            objs["tex_face_diffuse"] = FACE                                       # the face, among the first's
        hashKeys[c.modTypeName] = objs
    classifier = FRB.GIMISectionClassifier({}, SKIN.hashes, version = version, modTypeHashKeyToModObj = hashKeys,
        literalIndexToModObj = {(c.name, "ib"): {s.index: (c.name, s.name) for s in c.slots} for c in COMPONENTS})
    identity = classifier.identityOf                                  # what a section of an object carries to be found

    # the variables the steps file, in this parser's own parse data (the parser is made at the end of this function)
    var = lambda name: parser.parseData.variables()[name]
    ROWS = FRB.IniParseRows.Objs                                      # what the mod writes for each object (collected below)

    def bindsPosition(f):
        """whether .ini `f` binds her position buffer: a section whose hash is a component's position, binding a vb0"""
        for name, section in f.getIfTemplates().items():
            sectionHash = section.firstVal(K.Hash)
            if sectionHash is None:
                continue
            obj = classifier.hashOnlyModObj(sectionHash.strip().lower())
            if obj is not None and obj[1] == "position" and FRB.GraphCollect.rowsOf(f.sectionGraph(name), K.Vb0):
                return True
        return False

    # ---- AN OBJECT A LINKED .INI DRAWS MOVES TO THE FILE THAT BINDS THE BUFFERS: adopted there (IniFile.adoptions), given
    #      away here (IniFile.givenAway) -- a slot, or a recolour of one of her textures
    ADOPTABLE = SLOT_OBJS + TEXTURES
    identities = lambda: [identity(obj) for obj in ADOPTABLE]

    #   givenAway: the objects a linked .ini draws
    givenAway = FRB.GraphVarApply([], lambda: {ADOPTABLE[i] for i in iniFile.givenAway(identities(), bindsPosition)}, "givenAway")
    #   adoptions: each object adopted, with its sections and the resources they bind (renamed <name>RemapRef, for the fix
    #   to declare here: IniFile.copyGraph); adopted: those objects
    def adoptionsOf():
        """each object a linked .ini draws that this file binds the buffers of: its sections and their resources"""
        found = {}
        for i, (sections, resources), _source in iniFile.adoptions(identities(), bindsPosition):
            found[ADOPTABLE[i]] = (sections, resources)
        return found

    adoptions = FRB.GraphVarApply([], adoptionsOf, "adoptions")
    adopted = FRB.GraphVarApply(["adoptions"], lambda found: set(found or {}), "adopted")

    def adoptedRefs(found):
        """the resources the adoptions bind -- of a recolour, only the one its first `this =` binds (`boundByMod`): its
        other branches' would be declared and bound by nothing"""
        refs = []
        for obj, (sections, resources) in (found or {}).items():
            thisValues = [section.firstVal(K.This) for _, section in sections if section.firstVal(K.This) is not None]
            firstThis = N.boundResource(thisValues[0]) if thisValues else None
            refs += [r for r in resources if obj not in TEXTURES or r[0] == firstThis]
        return sorted(refs)

    giveAway = [FRB.GraphGroupRemap({graph(obj): []}, onlyWhen = "givenAway", onlyWhenKey = obj) for obj in ADOPTABLE]
    adopt = [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, obj = obj:
                             [section for _, section in var("adoptions")[obj][0]] if group == 0 else [],
                             onlyWhen = "adopted", onlyWhenKey = obj) for obj in ADOPTABLE]

    # ---- FACTS off the .ini, each a variable the decisions below name as an input:
    #   downloadsOn: her game files may be downloaded (the run's download mode)
    #   linkedBuffers: a linked .ini binds her buffers (the other file of a split mod draws the mesh)
    #   bindsMesh: the mod binds any of her mesh -- a buffer, an ib, a draw or a texture of a slot
    downloadsOn = FRB.GraphVarApply([], lambda: iniFile.downloadMode != FRB.DownloadMode.Disabled, "downloadsOn")
    linkedBuffers = FRB.GraphVarApply([], lambda: any(bindsPosition(f) for f in iniFile.linkedInis()), "linkedBuffers")
    MESH = SLOT_OBJS + [(c.name, k) for c in COMPONENTS for k in ("ib", "blend", "position", "texcoord")]
    # what binds a mesh: its vertex buffers (a skin's vb2 is its texcoord or blend), its ib, a draw, and the textures of a
    # slot (ps-t3: the registers a mod may write past her three)
    MESH_KEYS = (K.Vb0, K.Vb1, "vb2", K.Ib, K.DrawIndexed, K.Draw, *TEX_REGS, "ps-t3")
    bindsMesh = FRB.GraphVarApply([ROWS], lambda rows: any(rowsOf(rows, obj, key) for obj in MESH for key in MESH_KEYS), "bindsMesh")

    # ---- THE LAYOUTS, each off the mod's OWN lines (before the fills below), each a set of slots -- for the fixer too:
    #   targetNormalMap: the target reads a normal map (the pair's data, for the fixer to read)
    #   normalLayout: bound in the normal-map layout (`readingOf`)
    #   byName: its bound resources' NAMES can be believed (`byNamed`)
    targetNormalMap = FRB.GraphVarApply([], lambda: TARGET_NORMAL_MAP, "targetNormalMap")
    normalLayout = FRB.GraphVarApply([ROWS], lambda rows: {slot for slot in SLOT_OBJS if readingOf(rows, slot).normalMap},
                                     "normalLayout")
    byNameSlots = FRB.GraphVarApply([ROWS], lambda rows: {slot for slot in SLOT_OBJS if byNamed(rows, slot)}, "byName")

    # ---- which of her game files the mod needs, one rule at a time, each over the files the rule before it kept
    def recolourOnly(rows, bindsMesh, linkedBuffers):
        """a file binding none of her mesh that recolours her textures by hash, with no linked .ini binding her buffers: her
        game files ARE the mesh it draws -- the whole skin, with its recolours"""
        return not bindsMesh and any(rowsOf(rows, obj, K.This) for obj in TEXTURES) and not linkedBuffers

    def drawsMesh(files, bindsMesh, recolourOnly):
        """a file binding none of her mesh (icons, a watcher of her position) downloads nothing, unless it is a recolour only"""
        return files if bindsMesh or recolourOnly else []

    # a texture hash two of her textures share (one atlas on two slots) is classified as one of them: SHARED gives each
    # texture every texture of its hash, so a recolour of it reaches both
    hashOf = lambda obj: SKIN.hashes.get([MOD_TYPE_OF[obj[0]], obj[1]], version, False)
    SHARED = {obj: [other for other in TEXTURES if hashOf(other) is not None and hashOf(other) == hashOf(obj)] or [obj]
              for obj in TEXTURES}

    # slot `slot`'s sections (none: it has no section), and the states it draws in (IniSectionGraph.usedWhere; None, every
    # state -- a section the parser invents for it draws in all)
    graphOf = lambda slot: parser.commandGraphs.get(slot) if parser.commandGraphs.get(slot) and not parser.commandGraphs[slot].isEmpty() else None
    drawnOf = lambda slot: graphOf(slot).usedWhere(useOf, endIfUnused = True) if graphOf(slot) else None

    def donorRows(rows, f, linkedBuffers):
        """what the donor of row `f`'s slot binds the row's role with -- none where the slot's component is her game's (the
        mod binds none of its buffers): its UVs are then the game's, on the game's atlas"""
        donor = SLOT_TABLE[f.obj].donor
        ownMesh = linkedBuffers or rowsOf(rows, (f.obj[0], "position"))
        if not (donor and ownMesh):
            return []
        binds = bindsRole(rows, donor, f.role)
        return [r for r in rowsOf(rows, donor) if binds(r.key, r.value)]

    def selfBound(files, rows):
        """the texture rows whose slot binds the row's role itself before each of its draws, in every state it draws in
        (IniSectionGraph.uncoveredWhere): its own binding stays"""
        def bindsItself(f):
            binds = bindsRole(rows, f.obj, f.role)
            covering = lambda key, value: True if binds(key, value) else None
            return graphOf(f.obj) and not graphOf(f.obj).uncoveredWhere(useOf, covering, endIfUnused = True).isSatisfiable()
        return {fileKey(f) for f in files if f.texture and bindsItself(f)}

    def boundByMod(files, rows, selfBound, adopted, linkedBuffers):
        """a texture of a slot that does not bind it itself in every state it draws in (`selfBound`) is bound by the mod's resources, each
        under the `if` the mod writes it under, the later ones keeping the last word (states none binds keep her game file):
        - a recolour by hash of her texture: each `this =` of the override -- her draws never bind her own textures on the
          target, so it would never fire (adopted from a linked .ini, its first `this =` alone, always: its `if`s read that
          file's variables);
        - then, on a slot drawing with a donor's textures (`donorRows`), what the donor binds the role with: it stays bound
          into the slot's draw, and an override by hash never fires on a mod's own resource. A donor adopted from a linked
          .ini (its `if`s read in another context) is the slot's binding alone"""
        def bindings(f):
            drawn, donor = drawnOf(f.obj), donorRows(rows, f, linkedBuffers)
            recolour = [r for obj in SHARED[f.texture] for r in rowsOf(rows, obj, K.This)]
            resources = lambda rows: [ROW(N.boundResource(r.value.strip()), r.condition) for r in rows]
            if recolour and any(obj in (adopted or ()) for obj in SHARED[f.texture]):
                return (ROW(resources(recolour)[0].value, None, f.reg), *FRB.GraphCollect.lastWord(resources(donor), drawn, f.reg))
            return tuple(FRB.GraphCollect.lastWord(resources(recolour + donor), drawn, f.reg))
        return [f._replace(bindings = bindings(f)) if f.texture and fileKey(f) not in selfBound else f for f in files]

    def notUndrawn(files, rows):
        """a slot the mod skips the game's draw for and has no section of: the game's ib over its vertices is shards"""
        def undrawn(obj):
            skipsGameDraw = [r for r in rowsOf(rows, (obj[0], "ib"), K.Handling) if r.value.strip().lower() == K.Skip]
            return obj in SLOT_OBJS and not rowsOf(rows, obj) and rowsOf(rows, (obj[0], "position")) and skipsGameDraw
        return [f for f in files if not undrawn(f.obj)]

    def onModLayout(files, rows):
        """each texture at the register the list puts its role at -- by name, the target's (the remap by name sends the slot's
        named bindings there); else its layout's: of a texture's rows (one per layout), the one at that register, so a slot
        the mod binds in the plain layout gets her game light map at ps-t1, never at ps-t2"""
        regOf = lambda f: (FRB.TexRegLayout.fixLibraryRoles(TARGET_NORMAL_MAP) if byNamed(rows, f.obj) else readingOf(rows, f.obj).roles).of(f.role)
        return [f for f in files if not f.texture or regOf(f) == f.reg]

    def readByTarget(files):
        """her normal maps only on a target that reads one: a plain target's layout move drops every normal map binding
        (`shifts`, byName), so one fetched would be declared and bound by nothing"""
        return [f for f in files if f.role != "normalmap" or TARGET_NORMAL_MAP]

    def notSiblingSupplied(files, rows, linkedBuffers):
        """a file whose buffers a linked .ini binds: only its own objects"""
        if any(rowsOf(rows, (c.name, "position")) for c in COMPONENTS) or not linkedBuffers:
            return files
        return [f for f in files if f.obj in SLOT_OBJS and rowsOf(rows, f.obj)]

    # NO `notUnneeded` (keqingList.py's): a branch of a merged master with no ib of its own still gets her game ib, so
    # that variant draws the whole skin from her game files where a classic character's leaves the target's own draw

    # ---- what each of the files kept is bound by, as decisions per row of FILES (a row is known by its object and register,
    #      and its name):
    #   fetched: the rows her game file is downloaded for -- downloads on, no binding of the mod's that always holds, and a
    #     texture never where its slot binds it itself (`selfBound`; a binding in only some states keeps her game file as the
    #     default for the others)
    #   bound <row>: a texture row's lines, as a template: her game file where it is fetched, then each of the mod's
    #     resources binding it (`boundByMod`) under its own `if`
    #   invented: the objects with files kept and no section, which get one carrying their identity
    fileKey = lambda f: (f.obj[0] + f.obj[1] + "@" + f.reg, f.name)
    boundVar = lambda r: "bound " + "/".join(r)
    always = lambda f: any(FRB.GraphCollect.covers([b]) for b in f.bindings)     # a binding that holds in every state
    fetched = FRB.GraphVarApply(["files", "selfBound", "downloadsOn"], lambda files, selfBound, on: {fileKey(f) for f in files
                                if on and not always(f) and fileKey(f) not in selfBound}, "fetched")

    def boundBy(r):
        """the decision of texture row `r`: the lines that bind it -- none where it is neither fetched nor bound by the mod"""
        def decide(files, fetched):
            found = [f for f in files if fileKey(f) == r and (r in fetched or f.bindings)]
            if not found:
                return None
            f = found[0]
            game = [ROW(RESOURCE(f.name), None, f.reg)] if r in fetched else []
            return FRB.GraphCollect.templateOf(game + list(f.bindings), Z3)
        return FRB.GraphVarApply(["files", "fetched"], decide, boundVar(r))

    bound = [boundBy(fileKey(f)) for f in FILES if f.texture]
    #   gameDraw: her game's draw where the mod draws her mesh and its first component writes no section of it -- the
    #     first component's ib (the fixer skips its draw) and vertex limit (the fixer raises it to the merged count), the one
    #     the target has of each: a recolour only, or a mod leaving them to the game, would otherwise draw her own mesh under
    #     the merge, cut at her vertex limit
    #   invented: the objects that get a section carrying their identity -- those with files kept and no section (downloads
    #     on), and her game's draw (`gameDraw`)
    GAME_DRAW = [(COMPONENTS[0].name, kind) for kind in DRAW_KINDS]
    gameDraw = FRB.GraphVarApply(["files", ROWS], lambda files, rows: {obj for obj in GAME_DRAW if files and not rowsOf(rows, obj)},
                                 "gameDraw")
    invented = FRB.GraphVarApply(["files", ROWS, "downloadsOn", "gameDraw"], lambda files, rows, on, gameDraw: gameDraw |
                                 ({f.obj for f in files if not rowsOf(rows, f.obj) and identity(f.obj)} if on else set()), "invented")

    # ---- the files referenced: an invented section first, her buffers and index buffers where the mod binds none, then
    #      each texture row's lines (`bound <row>`) at the top of the row's object's root sections (a binding the section
    #      writes itself comes later and keeps the last word) -- after the buffer and ib fills, which never see their `if`s
    invent = [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, obj = obj:
                              [plainSection(N.getTextureOverrideRemapFix(*obj, SOURCE), identity(obj))] if group == 0 else [],
                              onlyWhen = "invented", onlyWhenKey = obj) for obj in OBJS]
    TOP, MISSING = FRB.RegFillMissingMode.TopdownCover, FRB.RegFillMissingMode.FillMissing

    def fetch(f):
        """buffer or ib row `f`'s game file where the mod binds none: an ib once per section that binds none, at its top and
        before its draw; a buffer on every part missing it, with the keys its reference carries"""
        resource = [(f.reg, RESOURCE(f.name))]
        if f.perSection:
            fill = FRB.RegFillMissing(f.reg, resource, TOP, dependOnDownload = True, coverOnlyUncovered = True, bindBefore = K.DrawIndexed)
        else:
            fill = FRB.RegFillMissing(f.reg, resource + list(f.refKeys), MISSING, dependOnDownload = True, everyMissingPart = True)
        return FRB.GraphGroupEdit([{f.obj: [fill]}], onlyWhen = "fetched", onlyWhenKey = fileKey(f))

    bind = [FRB.GraphGroupEdit([{f.obj: [FRB.RegIfTemplateAdd(position = FRB.RegIfTemplateAdd.Position.Top,
                                                              templateVariable = boundVar(fileKey(f)))]}]) for f in FILES if f.texture]

    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classifier], disjointModObjs = False, modTypeId = modTypeId,
        commandEdits = [
            givenAway, *giveAway,
            adoptions, adopted, FRB.GraphVarApply(["adoptions"], adoptedRefs, "adoptedRefs"), *adopt,
            FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = ROWS, withConditions = True),
            downloadsOn, linkedBuffers, bindsMesh, targetNormalMap, normalLayout, byNameSlots,
            FRB.GraphVarApply([], lambda: list(FILES), "files"),
            FRB.GraphVarApply([ROWS, "bindsMesh", "linkedBuffers"], recolourOnly, "recolourOnly"),
            FRB.GraphVarApply(["files", "bindsMesh", "recolourOnly"], drawsMesh, "files"),
            FRB.GraphVarApply(["files", ROWS], selfBound, "selfBound"),
            FRB.GraphVarApply(["files", ROWS, "selfBound", "adopted", "linkedBuffers"], boundByMod, "files"),
            FRB.GraphVarApply(["files", ROWS], notUndrawn, "files"),
            FRB.GraphVarApply(["files", ROWS], onModLayout, "files"),
            FRB.GraphVarApply(["files"], readByTarget, "files"),
            FRB.GraphVarApply(["files", ROWS, "linkedBuffers"], notSiblingSupplied, "files"),
            fetched, *bound, gameDraw, invented,
            *invent, *[fetch(f) for f in FILES if not f.texture], *bind])
    return parser


# ============================================================================================================= fixer

def need(value, what):
    """a table row the list cannot do without: refused, never guessed"""
    if value is None:
        raise ValueError(f"no {what} in the asset tables")
    return value


def makeFixer(parser, toModName, modTypeId):
    iniFile = parser.iniFile
    fromVersion, toVersion = iniFile.fromVersion, iniFile.toVersion
    data = parser.parseData
    var = lambda name: data.variables()[name] if name in data.variables() else None
    isFixCall = FRB.GIMIFixer.isFixLibraryCall
    # the target's layout and fix library, as the parser has it
    TARGET_NORMAL = var("targetNormalMap")
    FIX_CALL = K.ORFixPath if TARGET_NORMAL else K.NNFixPath

    # fixRows: what the mod writes for each object, each line with the `if` it sits under
    FIX_ROWS = "fixRows"
    fixRows = FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = FIX_ROWS, withConditions = True)

    # THE DECISIONS, each off the slots' own sections (through `run =`), each a set of slots -- with the parser's
    # `normalLayout` and `byName`:
    #   otherLayout: read in the layout other than the target's; shifts: of those, the ones moved by position (their names
    #     cannot be believed)
    #   keepsOwnFixAt: per .ini, the target object of each slot already in the target's normal-map layout that calls a fix
    #     library itself, which keeps its call; addsFixAt: every other
    #   then, below: carriesNothing, downloads, noBuffers (slots with nothing to draw), drawsNothing (her game draw's
    #   sections), faceMoves (the face's diffuse) and watchers (the mod's variables her later components set)
    MOD_ROWS = FRB.IniParseRows.Objs
    otherLayout = FRB.GraphVarApply(["normalLayout"],
                                    lambda normal: set(SLOT_OBJS) - normal if TARGET_NORMAL else normal, "otherLayout")
    shifts = FRB.GraphVarApply(["otherLayout", "byName"], lambda other, named: other - named, "shifts")
    callsFix = lambda rows, slot: any(isFixCall(r.value) for r in rowsOf(rows, slot, K.Run))
    keepsOwnFixAt = FRB.GraphVarApply(["normalLayout", FIX_ROWS], lambda normal, rows: {(GROUP[s], "", SLOT_TARGETS[s]) for s in normal
                                      if TARGET_NORMAL and callsFix(rows, s)}, "keepsOwnFixAt")
    addsFixAt = FRB.GraphVarApply(["keepsOwnFixAt"], lambda keeps: {(GROUP[s], "", obj) for s, obj in SLOT_TARGETS.items()} - keeps,
                                  "addsFixAt")
    #   carriesNothing: no slot of hers is drawn here, her face is not recoloured here and her position is not watched here
    #   (no slot, face, side mesh or first component's position section matches a hash) -- a sibling recolouring her slot
    #   textures, which the parser binds on the slots of the file that draws them. A face recolour or side mesh hide is
    #   carried wherever it sits (an override by hash, onto the target's hash), and so is a watcher of her position (a glider
    #   shown while `$active` is set): on the target her position hash never fires
    CARRIED = SLOT_OBJS + [FACE, (COMPONENTS[0].name, "position")] + SIDES
    carriesNothing = FRB.GraphVarApply([FIX_ROWS], lambda rows: not any(rowsOf(rows, obj, K.Hash) for obj in CARRIED),
                                       "carriesNothing")
    #   emptyCopies: the copy .ini files no slot of this file is drawn in -- the first component's position section, written
    #   into every file, stays out of them
    FILES_OUT = sorted(set(GROUP.values()))           # the .ini files the fix may write: the mod's own (0) and its copies
    emptyCopies = FRB.GraphVarApply([FIX_ROWS], lambda rows: {("file", str(g)) for g in FILES_OUT if g} -
                                    {("file", str(GROUP[s])) for s in SLOT_TARGETS if rowsOf(rows, SOURCE_OF(s), K.Hash)}, "emptyCopies")
    #   downloads: the game files the parser fetched, by name
    downloads = FRB.GraphVarApply(["fetched"], lambda fetched: {("download", name) for _, name in fetched or set()}, "downloads")
    #   noBuffers: the slots with nothing to draw -- downloads off, no linked .ini binding her buffers, and the slot's
    #   component binds none here: drawn, its own index buffer would index the game's vertices (shards). With none of her
    #   first component's, every slot: nothing to merge onto, and the first component's slots would draw her textures
    #   on the target's own mesh
    def noBuffers(rows, on, linked):
        if on or linked:
            return set()
        has = lambda c: bool(rowsOf(rows or [], (c.name, "position")))
        if not has(COMPONENTS[0]):
            return set(SLOT_OBJS)
        return {(c.name, s.name) for c in COMPONENTS if not has(c) for s in c.slots}

    #   faceMoves: her face's diffuse sits on ps-t0, where the target reads the face's light map -- the binding there names a
    #   diffuse, or the face binds nothing on FACE_REG (a pre-6.x face of one texture). A 6.x face, its light map on ps-t0
    #   and its diffuse on FACE_REG, stays; and a face not carried (FACE_REG empty) never moves
    def faceMoves(rows):
        onZero = rowsOf(rows or [], FACE, "ps-t0")
        if FACE_REG in ("", "ps-t0") or not onZero:
            return False
        return FRB.RegValChecks.isDiffuse(N.boundResource(onZero[0].value.strip())) or not rowsOf(rows, FACE, FACE_REG)

    #   drawsNothing: every slot has nothing to draw (`noBuffers`): her game's draw is then left to the game, never skipped
    noBuffersOf = FRB.GraphVarApply([MOD_ROWS, "downloadsOn", "linkedBuffers"], noBuffers, "noBuffers")
    drawsNothing = FRB.GraphVarApply(["noBuffers"], lambda none: set(SLOT_OBJS) <= set(none or ()), "drawsNothing")
    faceMovesOf = FRB.GraphVarApply([FIX_ROWS], faceMoves, "faceMoves")

    #   watchers: the lines setting the mod's own variables (`$active = 1`, ...) in her later components' position sections,
    #     as a template -- their sections go, so the first component's position section, written into every file, sets them
    #     (each line once: none the first component's section already has)
    def watcherLines(rows):
        line = lambda r: (r.key.strip(), r.value.strip(), str(r.condition))         # what a row writes, and under what
        setters = lambda c: [r for r in rowsOf(rows or [], (c.name, "position")) if r.key.strip().startswith("$")]
        found = {}
        for r in (r for c in COMPONENTS[1:] for r in setters(c)):
            if line(r) not in {line(s) for s in setters(COMPONENTS[0])}:
                found.setdefault(line(r), r)
        return FRB.GraphCollect.templateOf(list(found.values()), Z3) if found else None

    watchers = FRB.GraphVarApply([FIX_ROWS], watcherLines, "watchers")

    #   faceStays: the mod's own face section already does on the target what a copy would -- her face hash is the target's
    #     (one face mesh, one texture, on both) and its diffuse does not move (`faceMoves`): a copy would be a second override
    #     of one hash, which 3DMigoto reports as a mod conflict. And a face not carried (FACE_REG empty) stays as the mod wrote it
    skinFace = SKIN.hashes.get([COMPONENTS[0].modTypeName, "tex_face_diffuse"], fromVersion, False)
    sameFace = skinFace is not None and skinFace == SKIN.hashes.get([toModName, "tex_face_diffuse"], toVersion, False)
    faceStays = FRB.GraphVarApply(["faceMoves"], lambda moves: not FACE_REG or (sameFace and not moves), "faceStays")
    #   skipsGameFace: the mod hides the game's face (`handling = skip` on its face section) -- a component moved only with
    #     the game's face (OFFSETS) stays
    skipsGameFace = FRB.GraphVarApply([FIX_ROWS], lambda rows: any(r.value.strip().lower() == K.Skip for r in rowsOf(rows or [], FACE, K.Handling)),
                                      "skipsGameFace")
    #   texFxGuards: the target objects no slot lands on that are guarded (TEXFX_GUARDS), where the mod calls TexFx and
    #     carries anything: that object's own outline draw would serve a TexFx request the mod's last draw left pending, by
    #     drawing its whole ib over the merged buffers
    callsTexFx = lambda rows: any((K.TexFxFolder + "\\").lower() in r.value.lower() for r in rows or [])
    texFxGuards = FRB.GraphVarApply([FIX_ROWS, "carriesNothing"], lambda rows, nothing: {("", obj) for obj in TEXFX_GUARDS} if callsTexFx(rows) and not nothing
                                    else set(), "texFxGuards")
    decisions = [otherLayout, shifts, keepsOwnFixAt, addsFixAt, carriesNothing, emptyCopies, downloads, noBuffersOf,
                 drawsNothing, faceMovesOf, watchers, faceStays, skipsGameFace, texFxGuards]

    # 1. each game file the parser referenced, declared and fetched once over every object naming it (one edit per game
    #    file, run when `downloads` has it), then each resource an adopted section binds (the parser's `adoptedRefs`)
    def folder(f):
        """the folder of row `f`'s game file: the version of the hash row of its component's ib at the run's version (a
        texture's, its owner's)"""
        component = (f.texture or f.obj)[0]
        ib = need(SKIN.hashes.get([MOD_TYPE_OF[component], "ib"], fromVersion, False), f"{SOURCE} {component} ib at {fromVersion}")
        return FRB.DownloadTools.versionFolder(SKIN.hashes.versionOf(ib))

    def declare(name, fileRows):
        """game file `name`, declared and fetched once over every object whose rows name it -- when `downloads` has it"""
        f = fileRows[0]
        download = FRB.FileDownloadCreate.File(f.resKeys, FRB.DownloadTools.fixedFileName(SOURCE, f.file, f.ext),
                                               FRB.DownloadTools.url(GAME, SOURCE, folder(f), SOURCE, f.file, f.ext))
        bindsIt = lambda reg, value, d: value.strip() == RESOURCE(name)
        return FRB.ResRegCollect(srcRegs = {graph(g.obj): [h.reg for h in fileRows if h.obj == g.obj] for g in fileRows},
                                 resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name),
                                                                                {RESOURCE(name): download})},
                                 resPredicates = {graph(g.obj): bindsIt for g in fileRows},
                                 onlyWhen = "downloads", onlyWhenKey = ("download", name))

    def adoptedRefSections(group):
        """the sections declaring the resources the adoptions bind (the parser's `adoptedRefs`), in the mod's own file"""
        return [plainSection(name, keys) for name, keys in var("adoptedRefs") or []] if group == 0 else []

    # with downloads off nothing is downloaded, so nothing is declared -- nor is her files' folder looked up (a table row the
    # list refuses to guess)
    declares = [declare(name, fileRows) for name, fileRows in DOWNLOADS.items()] if iniFile.downloadMode != FRB.DownloadMode.Disabled else []
    declareRefs = FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, "adoptedRefs"), z3 = Z3, sectionsOf = adoptedRefSections)

    # then a file carrying none of her slots or her face writes nothing -- the declarations above with the rest
    writeNothing = FRB.GraphGroupRemove(onlyWhen = "carriesNothing")

    # 2. every slot onto the target's layout: by NAME where its names can be believed (each bound resource names one role,
    #    no two the same), else by position (`shifts`) -- onto a plain target a normal-map slot loses its normal map and
    #    shifts down, onto a normal-map target a plain slot shifts up -- and a slot read in the other layout calls TexFx's
    #    variants for the target's
    roles = FRB.TexRegLayout.fixLibraryRoles(TARGET_NORMAL)
    byName = edits({slot: ([] if TARGET_NORMAL else [FRB.RegRemove(FRB.TexRegLayout.removeNormalMap(TEX_REGS))]) +
                          [FRB.RegRemap(FRB.TexRegLayout.byName(roles, TEX_REGS))] for slot in SLOT_OBJS}, "byName")
    SHIFT = ([FRB.RegRemap({"ps-t0": ["ps-t1"], "ps-t1": ["ps-t2"]})] if TARGET_NORMAL else
             [FRB.RegRemove({"ps-t0": None}), FRB.RegRemap({"ps-t1": ["ps-t0"], "ps-t2": ["ps-t1"]})])
    shift = edits({slot: SHIFT for slot in SLOT_OBJS}, "shifts")
    texFxLayout = edits({slot: FRB.TexFxLayout.switches(TARGET_NORMAL) for slot in SLOT_OBJS}, "otherLayout")

    # 3. her light map bands onto the target's, each slot's gated by the diffuse beside it: the two collected together, per
    #    state of the mod, the diffuse read only and handed to that slot's band filter as its guide (TexGuideGroupResource),
    #    and ONE edited file per source light map in each slot's collect, whichever states pair it (perFileResTypes) --
    #    a light map two slots share is edited once for each.
    #    After step 2, so every slot reads its diffuse and its light map where the target does
    DIFFUSE_REG, LIGHT_MAP_REG = ("ps-t1", "ps-t2") if TARGET_NORMAL else ("ps-t0", "ps-t1")

    # 2a. each slot SPLITS names: a copy of the slot it comes from (its sections renamed after it), and that slot's index buffer
    #     split between the two by one of its textures (IbSplitGroupResource): the triangles whose texel of the role is in
    #     the ranges go to the split slot, the rest stay -- each state's index buffer against that state's texcoord and
    #     texture, one collect a half. Neither keeps the mod's draws, which address the unsplit buffer: each draws its whole
    #     half (step 9). After step 2, so the role is read where the target reads it
    ROLE_REGS = {"diffuse": DIFFUSE_REG, "lightmap": LIGHT_MAP_REG}

    def splitOf(slot):
        src, (_, role, ranges) = SOURCE_OF(slot), SPLITS[slot]
        layout = UV_LAYOUT(next(c for c in COMPONENTS if c.name == slot[0]).texcoordStride)

        def half(obj, taken):
            """the collect writing slot `obj`'s half: the taken triangles, or the others"""
            ib, uv, texture = ((0, slot[0], slot[1] + kind + ("Taken" if taken else "Rest")) for kind in ("Ib", "UV", "Texture"))
            srcRegs = {ib: {graph(obj): K.Ib}, uv: {graph((slot[0], "texcoord")): K.Vb1}, texture: {graph(src): ROLE_REGS[role]}}
            resEdits = {ib: {"split": FRB.BufReplace(ib, "ib", "Taken" if taken else "Rest", extraKVPs = [(K.Format, K.FormatR32UInt)],
                                                     filePerSection = True)},
                        uv: {"split": FRB.ResIdentity(uv, resType = "texcoord")},
                        texture: {"split": FRB.ResIdentity(texture, resType = "texture")}}
            config = FRB.IbSplitConfig(ranges, layout, taken = taken)
            group = lambda query, isBuilt: FRB.IbSplitGroupResource(obj[0] + obj[1] + "Split", config, isBuilt)
            return FRB.ResGroupCollect(["split"], srcRegs, resEdits, {"split": group}, optionalResTypes = [uv, texture],
                                       inputResTypes = [uv, texture])

        return [FRB.GraphCopy(graph(src), graph(slot)),
                edits({slot: [FRB.GraphRename(lambda section: section + slot[1])]}),
                half(slot, True), half(src, False),
                edits({obj: [FRB.RegRemove({K.DrawIndexed: None})] for obj in (slot, src)})]

    splits = [step for slot in SPLITS for step in splitOf(slot)]
    # a gated band move applies only where the diffuse is read: no guide (a failed download, downloads off), and the mod's
    # band stays
    band = {slot: FRB.CppMaterialBandRemapFilter(BANDS, passUnguided = False) for slot in SLOT_TARGETS}
    diffuse = lambda slot: (0, slot[0], slot[1] + "DiffuseGuide")
    lightMap = lambda slot: (0, slot[0], slot[1] + "LightMapBands")
    def bandsOf(slot):
        """slot `slot`'s light map band-edited, gated by its diffuse: the diffuse read only, the light map one edited file"""
        srcRegs = {diffuse(slot): {graph(slot): DIFFUSE_REG}, lightMap(slot): {graph(slot): LIGHT_MAP_REG}}
        editor = FRB.TexEditor(filters = [band[slot]], compress = False, mipmaps = True)
        resEdits = {diffuse(slot): {"bands": FRB.ResIdentity(diffuse(slot), resType = "diffuse")},
                    lightMap(slot): {"bands": FRB.TexReplace((0, slot[0], slot[1] + "RemapTexLightMap"), editor, "resourceRemapTexEdit",
                                                             resSubType = "LightMap")}}
        group = lambda query, isBuilt: FRB.TexGuideGroupResource(slot[0] + slot[1] + "Bands", "diffuse", [band[slot]], isBuilt)
        return FRB.ResGroupCollect(["bands"], srcRegs, resEdits, {"bands": group}, optionalResTypes = [diffuse(slot)],
                                   inputResTypes = [diffuse(slot)], perFileResTypes = [lightMap(slot)])

    lightMaps = [bandsOf(slot) for slot in SLOT_TARGETS] if BANDS else []

    #    ...and her diffuse edited on the slots drawn through a target object with an edit (DIFFUSE_EDITS): one edited file
    #    per diffuse each such slot binds
    def diffuseEditOf(slot):
        editor = FRB.TexEditor(filters = DIFFUSE_EDITS[SLOT_TARGETS[slot]], compress = False, mipmaps = True)
        return FRB.ResRegCollect(srcRegs = {graph(slot): DIFFUSE_REG}, resEdits = {slot[1]: FRB.TexReplace(
            (0, slot[0], slot[1] + "RemapTexDiffuse"), editor, "resourceRemapTexEdit", resSubType = "Diffuse", modObj = slot[1])})

    diffuseEdits = [diffuseEditOf(slot) for slot in SLOT_TARGETS if SLOT_TARGETS[slot] in DIFFUSE_EDITS]

    # 4. THE BUFFERS MERGED: each component's blend, position and texcoord, and the index buffer of each slot past the first
    #    component, collected together -- one merged set per state of the mod's toggles. The first component's buffers take
    #    the merged ones; the others' are read only (ResIdentity). A later component with no buffers in a state is merged
    #    without it (optionalResTypes); the first component's are needed (`noBuffers` drops every slot when none are).
    #    The members, each id's component first: the BUFFERS of each component, and the INDEX BUFFER of each slot past the
    #    first component, which the merge writes 32-bit and once per section naming it
    first, later = COMPONENTS[0], COMPONENTS[1:]
    BUFFERS = [("blend", K.Vb1), ("position", K.Vb0), ("texcoord", K.Vb1)]
    buffer = lambda component, kind: (0, component, kind + "Merged")
    indexBuffer = lambda slot: (0, slot[0], slot[1] + "IbMerged")
    laterSlots = {slot: obj for slot, obj in SLOT_TARGETS.items() if slot[0] != first.name}
    srcRegs, resEdits = {}, {}
    for c in COMPONENTS:
        for kind, reg in BUFFERS:
            srcRegs[buffer(c.name, kind)] = {graph((c.name, kind)): reg}
            if c == first:
                # takes the merged buffer -- a texcoord at the target's stride, where DATA gives one
                stride = [(K.Stride, str(TEXCOORD_STRIDE))] if kind == "texcoord" and TEXCOORD_STRIDE else []
                resEdits[buffer(c.name, kind)] = {"merge": FRB.BufReplace(buffer(c.name, kind), kind, extraKVPs = stride)}
            else:
                resEdits[buffer(c.name, kind)] = {"merge": FRB.ResIdentity(buffer(c.name, kind), resType = kind)}   # read only
    for slot, obj in laterSlots.items():
        srcRegs[indexBuffer(slot)] = {graph(slot): K.Ib}
        resEdits[indexBuffer(slot)] = {"merge": FRB.BufReplace(indexBuffer(slot), "ib", obj, extraKVPs = [(K.Format, K.FormatR32UInt)],
                                                               filePerSection = True)}

    def moved(c):
        """component `c`'s Offset, where it moves: in OFFSETS, and not one moved only with the game's face the mod hides"""
        offset = OFFSETS.get(c.name)
        return offset if offset and not (offset.onlyWithGameFace and var("skipsGameFace")) else None

    def merge(query, isBuilt):
        """one state's merged buffers: each component's onto the target's skeleton, by its vertex group remap (its groups
        SPLIT_GROUPS shares spread over several bones), its position pushed (PUSH_AWAY) and moved by its Offset (`moved`), the
        texcoord at the target's stride (TEXCOORD_STRIDE)"""
        components = []
        for c in COMPONENTS:
            vgRemap = need(SKIN.vgRemaps.get([SOURCE, c.name, toModName, ""], [fromVersion, toVersion], False),
                           f"{SOURCE} {c.name} -> {toModName} vertex group remap at {fromVersion} -> {toVersion}")
            spec = FRB.VGMergeComponentSpec(c.name, vgRemap)
            spec.splitGroups = SPLIT_GROUPS.get(c.name, {})
            # her game file's count, for a blend downloaded only later
            files = FRB.VGMergeComponentFiles(spec, vertexCount = c.vertexCount)
            files.pushAway = PUSH_AWAY.get(c.name, [])
            offset = moved(c)
            if offset:
                files.positionLineEdit = lambda line, o = offset: FRB.VGComponentSplit.offsetPositionLine(line, o.offset, o.fade)
            components.append(files)
        group = FRB.VGMergeGroupResource(SOURCE + toModName + "Buffers", isBuilt = isBuilt, components = components)
        group.texcoordStride, group.texcoordPadFrom = TEXCOORD_STRIDE, TEXCOORD_PAD_FROM
        return group
    bufferMerge = FRB.ResGroupCollect(["merge"], srcRegs, resEdits, {"merge": merge},
                                      optionalResTypes = [rt for rt in srcRegs if rt[1] != first.name],
                                      inputResTypes = [buffer(c.name, kind) for c in later for kind, _ in BUFFERS])

    # 5. the merged vertex count, for the vertex limit and the blend's draw: the most any state of the mod merges, read off
    #    the groups step 4 registered on the .ini (so it runs after step 4, with no variable of its own to name: the merge's
    #    output IS those groups) -- none when nothing merged, so the draws below write no count
    mergedVertexCount = FRB.GraphVarApply([], lambda: max([g.vertexCount() for g in iniFile.getGroupedResources()
                                                           if isinstance(g, FRB.VGMergeGroupResource)] or [None]), "mergedVertexCount")
    mergedDraw = FRB.GraphVarApply(["mergedVertexCount"], lambda count: None if count is None else f"{count},0", "mergedDraw")

    # 6. every hash the target's (each component's under its own mod type name, a side mesh's under the skin's), and each
    #    slot's index
    hashRemap = lambda modTypeName, notFound = K.HashNotFound: FRB.RegAssetRemap(
        {K.Hash: (SKIN.hashes, notFound)}, toModName, modTypeName, fromVersion, toVersion)
    index = lambda obj: need(TARGET_TYPE.indices.get([toModName, "", obj], toVersion, False), f"{toModName} {obj} index at {toVersion}")
    remapHashes = edits({**{slot: [hashRemap(MOD_TYPE_OF[slot[0]]), FRB.RegNewVals({K.MatchFirstIndex: index(obj)})]
                            for slot, obj in SLOT_TARGETS.items()},
                         **{(c.name, kind): [hashRemap(c.modTypeName)] for c in COMPONENTS for kind in KINDS},
                         FACE: [hashRemap(COMPONENTS[0].modTypeName, None)],
                         **{side: [hashRemap(SOURCE, None)] for side in SIDES}})

    # 7. the slots `noBuffers` picked draw nothing. Then each slot onto
    #    the target's object (an object's first slot in the mod's own file, each later one in a copy of it); every
    #    component's buffers onto the target's through the first component's; the first component's position section into
    #    EVERY file, setting the mod's variables (`watchers`) there -- a merged mod's toggles read the `$active` a position
    #    section sets, and each copy has toggles of its own; her game draw's sections from the first component (the
    #    parser invented them where it has none), every other component's gone -- or the first's too where every slot draws
    #    nothing (`drawsNothing`); and each recolour's override gone (the parser bound the recolour on its slots)
    dropSlots = [FRB.GraphGroupRemap({graph(slot): []}, onlyWhen = "noBuffers", onlyWhenKey = SOURCE_OF(slot)) for slot in SLOT_TARGETS]
    dropGameDraw = FRB.GraphGroupRemap({graph((first.name, kind)): [] for kind in DRAW_KINDS}, onlyWhen = "drawsNothing")
    watch = edits({(first.name, "position"): [FRB.RegIfTemplateAdd(templateVariable = "watchers")]})
    split = FRB.GraphGroupRemap({
        **{graph((c.name, kind)): [(0, "", kind, lambda name: name)] if c == first else []
           for c in COMPONENTS for kind in KINDS},
        graph((first.name, "position")): [(group, "", "position", lambda name: name) for group in FILES_OUT],
        **{graph(slot): [(GROUP[slot], "", obj)] for slot, obj in SLOT_TARGETS.items()},
        graph(FACE): [(0, *FACE, lambda name: name)],
        **{graph(side): [(0, *side, lambda name: name)] for side in SIDES},
        **{graph(obj): [] for obj in TEXTURES}})
    dropFace = FRB.GraphGroupRemap({graph(FACE): []}, onlyWhen = "faceStays")
    dropPositions = [FRB.GraphGroupRemap({(g, "", "position"): []}, onlyWhen = "emptyCopies", onlyWhenKey = ("file", str(g)))
                     for g in FILES_OUT if g]

    # 8. every copied section its remap name
    rename = lambda name: [FRB.GraphRename(lambda section: name(section, toModName))]
    renames = everyGroup({**{("", obj): rename(N.getRemapFixName) for obj in TARGET_OBJS + ["position", "texcoord", "other"]},
                          ("", "ib"): rename(N.getRemapIbName), ("", "blend"): rename(N.getRemapBlendName), FACE: rename(N.getRemapFixName),
                          **{side: rename(N.getRemapFixName) for side in SIDES}})

    # 9. the draws: each object's index buffer drawn whole where its slot draws nothing, the ib section's off, the blend
    #    skinning every merged vertex and the vertex limit raised to them; and her game's draw skipped where the parser
    #    invented its section (`gameDraw`: no component writes one, so that section is the only one in the ib graph)
    BOTTOM = FRB.RegFillMissingMode.BottomCover
    draws = everyGroup({
        **{("", obj): [FRB.RegFillMissing(K.DrawIndexed, "auto", fillMode = BOTTOM,
                                          skipWhen = (K.Handling, K.Skip), onlyWhenAbsent = True)] for obj in TARGET_OBJS},
        ("", "ib"): [FRB.RegRemove({K.DrawIndexed: None})],
        ("", "blend"): [FRB.RegNewVals({}, fromVariables = {K.Draw: "mergedDraw"}),
                        FRB.RegFillMissing(K.Handling, K.Skip, fillMode = BOTTOM),
                        FRB.RegFillMissing(K.Draw, "", fillMode = BOTTOM, valueVariable = "mergedDraw")],
        ("", "other"): [FRB.RegNewVals({K.OverrideByteStride: str(POSITION_STRIDE)}, fromVariables = {K.OverrideVertexCount: "mergedVertexCount"}),
                        FRB.RegFillMissing(K.OverrideByteStride, str(POSITION_STRIDE), fillMode = BOTTOM),
                        FRB.RegFillMissing(K.OverrideVertexCount, "", fillMode = BOTTOM, valueVariable = "mergedVertexCount")]})
    skipGameDraw = FRB.GraphGroupEdit([{("", "ib"): [FRB.RegFillMissing(K.Handling, K.Skip, fillMode = BOTTOM)]}], everyGroup = True,
                                      onlyWhen = "gameDraw", onlyWhenKey = (first.name, "ib"))

    #    ...and each slot NOT_OUTLINED names drawn only outside the target's outline pass: its draws (the mod's, or the one
    #    filled above) moved to the bottom of its section, each under its own `if` and `vs != <ORFix's outline filter_index>`
    notOutlined = FRB.IfPredPart.getLogicQuery(FRB.ParseContext(f"vs != {K.ORFixOutlineFilter}"), Z3)
    DRAW_KEYS = (K.DrawIndexed, K.Draw)
    drawsOf = lambda slot: (GROUP[slot], "", SLOT_TARGETS[slot])          # the graph the slot's draws are in, after step 7
    outlineDraws = FRB.GraphCollect({drawsOf(slot): lambda key: key.strip().lower() in DRAW_KEYS for slot in NOT_OUTLINED},
                                    name = "outlineDraws", withConditions = True)

    def notOutlinedOf(slot):
        """slot `slot`'s draws as a template, each under its own `if` and outside the outline pass"""
        def decide(rows):
            under = lambda r: notOutlined if r.condition is None else FRB.IfPredPart.reparent(r.condition, Z3) & notOutlined
            drawn = [ROW(r.value, under(r), r.key) for r in rows or [] if tuple(r.graphId) == drawsOf(slot)]
            return FRB.GraphCollect.templateOf(drawn, Z3) if drawn else None
        return FRB.GraphVarApply(["outlineDraws"], decide, "notOutlined " + "/".join(slot))

    def outlineGate(slot):
        """slot `slot`'s draws removed, and written back under the outline condition (`notOutlined <slot>`)"""
        group = GROUP[slot]
        gate = [FRB.RegRemove({key: None for key in DRAW_KEYS}),
                FRB.RegIfTemplateAdd(position = FRB.RegIfTemplateAdd.Position.Bottom, templateVariable = "notOutlined " + "/".join(slot))]
        return FRB.GraphGroupEdit([{}] * group + [{("", SLOT_TARGETS[slot]): gate}])

    outlineGates = [outlineDraws, *[notOutlinedOf(slot) for slot in NOT_OUTLINED], *[outlineGate(slot) for slot in NOT_OUTLINED]]

    #    ...and on each target object `texFxGuards` picked, a section withdrawing the pending TexFx request: TexFx leaves
    #    that draw to the game's own shader
    def guardOf(obj):
        ib = need(TARGET_TYPE.hashes.get([toModName, "ib"], toVersion, False), f"{toModName} ib at {toVersion}")
        keys = [(K.Hash, ib), (K.MatchFirstIndex, index(obj)), (K.TexFxUseDefaultShader, "-1")]
        name = N.getTextureOverrideRemapFix("", obj + "TexFxGuard", toModName)
        return FRB.GraphCreate((0, "", obj + "TexFxGuard"), z3 = Z3, sectionsOf = lambda group: [plainSection(name, keys)] if group == 0 else [],
                               onlyWhen = "texFxGuards", onlyWhenKey = ("", obj))

    guards = [guardOf(obj) for obj in TEXFX_GUARDS]

    # 10. the target's fix library: the mod's own ORFix / NNFix calls go and the target's is called once on each path before
    #     its draw -- or, where the mod's own call stays (`keepsOwnFixAt`), once per binding generation its calls do not
    #     already serve. Per .ini: the object each slot there became
    perPath = FRB.RegDelimitedAdd([(K.Run, FIX_CALL)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                  mode = FRB.RegDelimitedAddMode.PerPath)
    perGeneration = FRB.RegDelimitedAdd([(K.Run, FIX_CALL)], {K.DrawIndexed: []}, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                                        invalidatorRegs = {reg: None for reg in TEX_REGS}, coveredRegs = {K.Run: isFixCall})
    removeFixCalls = everyGroup({("", obj): [FRB.RegRemove({K.Run: lambda _i, val: isFixCall(val)})] for obj in TARGET_OBJS}, "addsFixAt")
    addsFix = everyGroup({("", obj): [perPath] for obj in TARGET_OBJS}, "addsFixAt")
    keepsFix = everyGroup({("", obj): [perGeneration] for obj in TARGET_OBJS}, "keepsOwnFixAt")

    # 11. the face: no fix call, and its diffuse onto FACE_REG where `faceMoves` says it sits on ps-t0 -- swapped with what
    #     FACE_REG binds, the face's light map
    faceNoFix = everyGroup({FACE: [FRB.RegRemove({K.Run: lambda _i, val: isFixCall(val)})]})
    faceSwap = FRB.GraphGroupEdit([{FACE: [FRB.RegRemap({"ps-t0": [FACE_REG], FACE_REG: ["ps-t0"]})]}], everyGroup = True,
                                  onlyWhen = "faceMoves")

    steps = [fixRows, *decisions,
             *declares, declareRefs, writeNothing,                                          # 1
             byName, shift, texFxLayout, *splits,                                           # 2
             *lightMaps, *diffuseEdits,                                                     # 3
             bufferMerge,                                                                   # 4
             mergedVertexCount, mergedDraw,                                                 # 5
             remapHashes,                                                                   # 6
             *dropSlots, dropGameDraw, watch, split, dropFace, *dropPositions,              # 7
             renames,                                                                       # 8
             draws, skipGameDraw, *outlineGates, *guards,                                   # 9
             removeFixCalls, addsFix, keepsFix,                                             # 10
             faceNoFix, faceSwap]                                                           # 11
    fixer = FRB.GIMIFixer(parser, graphGroupEdits = steps, modsToFix = [toModName])
    fixer.copyPreamble = FRB.IniComments.GIMIObjMergerPreamble
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from SOURCE to TARGET with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {SKIN.modTypeId}, toModTypeIds = {TARGET_TYPE.modTypeId})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
