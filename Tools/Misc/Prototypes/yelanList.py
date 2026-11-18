#
# ===== yelanList =====
#
# YelanTranquil -> Yelan from the API alone: the parser AND the fixer written out here as lists of the library's generic
# edits -- no GIMI template, no GIMI parser or fixer class beyond the generic GIMIParser / GIMIFixer that run a list.
# yelanTable.py is the parser through the convenience class (GIMIComponentParser.parser); the compiled fix is
# makeGIMIMergeFixer's row, which Tools/Misc/Diagnostics/listAB.py compares this with:
#
#   py -3 Tools/Misc/Diagnostics/listAB.py Tools/Misc/Prototypes/yelanList.py <mod folder> ... --processes
#
#   py -3 yelanList.py <mod folder>          fixes the folder with this parser and fixer
#
# What the parse needs, for a mod of the skin:
#
#   * classify each section: one classifier per component (each files its hashes under its own mod type name), a drawn
#     slot by the component's ib hash and the slot's match_first_index
#   * the mod's recolours by texture hash bound on the slots that draw them, and the slots a linked .ini draws adopted
#   * a file with nothing of the skin to remap, or whose buffers a linked .ini binds, left alone
#   * the skin's game files referenced where the mod leaves them out -- none for a slot it leaves undrawn
#
# And what the fix does with it, onto Yelan's one mesh:
#
#   * READ: what each component and slot binds, through `run =` and per `if` branch -- its buffers, its index buffer
#     per branch, its textures in its own register layout, whether it draws or calls ORFix / NNFix itself
#   * the components' buffers MERGED into one set (a merged master: one set per state of its toggles), each component's
#     blend through its own vertex group row, and every slot's index buffer offset into it
#   * each slot onto Yelan's object, a second slot on one object as a command list the first one calls
#   * Yelan's register layout (no normal map), her light map bands, her hashes and indices, NNFix before each draw
#

import os
import sys

import FixRaidenBoss2 as FRB


K, N = FRB.IniKeywords, FRB.IniNamingTools
SOURCE, TARGET = "YelanTranquil", "Yelan"
FRB.CppGlobalModTypes.registerAll()
MOD_TYPES = {modType.name: modType for modType in FRB.CppGlobalModTypes.all()}
SKIN, YELAN = MOD_TYPES[SOURCE], MOD_TYPES[TARGET]

# ===================================================================================================== the pair's data

# Her 5.7 frame analysis, as YelanTranquilParser.cpp has it: a Body of three slots (A and B read a normal map, C does
# not), and a Bang and an Eye with no textures of their own -- the game draws both with the Body's slot A set.
# (component, the mod type name its hashes are filed under, texcoord stride, the game's vertex count,
#  [(slot, match_first_index, diffuse register, light map register, normal map register, texture donor)])
COMPONENTS = [
    ("Body", "YelanTranquilBody", 20, 25954, [("A", "0", "ps-t1", "ps-t2", "ps-t0", ""),
                                              ("B", "53631", "ps-t1", "ps-t2", "ps-t0", ""),
                                              ("C", "67374", "ps-t0", "ps-t1", "", "")]),
    ("Bang", "YelanTranquilBang", 20, 2256, [("A", "0", "ps-t1", "ps-t2", "ps-t0", "Body;A")]),
    ("Eye", "YelanTranquilEye", 12, 120, [("A", "0", "ps-t0", "ps-t1", "", "Body;A")])]
FOLDER, VERSION, PREFIX = "YelanTranquil", "5_7", "YelanTranquil"
POSITION_STRIDE, BLEND_STRIDE = 40, 32
NAME, MOD_NAME, TEXCOORD_STRIDE, VERTEX_COUNT, SLOTS = range(5)
SLOT, INDEX, DIFFUSE, LIGHT_MAP, NORMAL_MAP, DONOR = range(6)

# Which of Yelan's objects each slot lands on, isolated draw by draw out of the two frame analyses, and the GAME model's
# index count of the slot (its ib's when the mod has none): Body A the body, B the jewellery (her extra), C the outfit
# (her dress), and the Bang and the Eye both her head -- the Body first in merge order, so its buffers need no offset
SLOT_TARGETS = {("Body", "A"): ("body", 53631), ("Body", "B"): ("extra", 13743), ("Body", "C"): ("dress", 20340),
                ("Bang", "A"): ("head", 7692), ("Eye", "A"): ("head", 468)}
TARGET_OBJS = ["head", "body", "dress", "extra"]          # Yelan's draw order

# Yelan's four draws read no normal map: her diffuse at ps-t0 and her light map at ps-t1, NNFix before each draw. A
# slot of the skin with a normal map binds normal / diffuse / light map at ps-t0 / ps-t1 / ps-t2
TARGET_DIFFUSE, TARGET_LIGHT_MAP, FIX_CALL = "ps-t0", "ps-t1", K.NNFixPath
NORMAL_LAYOUT = {"ps-t1": ["ps-t0"], "ps-t2": ["ps-t1"]}
FACE_REG = "ps-t1"                                         # both skins bind the face diffuse at ps-t1 since GI 6.x

# Her light map bands onto Yelan's, every decision from the ORIGINAL alpha: her skin (255) onto Yelan's 121, her white
# fur (0) onto Yelan's fur (255) where the diffuse is white fur, her hair (115-128) onto Yelan's hair band (0) where the
# diffuse is not skin
B = FRB.CppMaterialBandRemapFilter
BANDS = [B.Band(255, 121, B.skinColoured), B.Band(0, 255, B.whiteFurColoured), B.Band(115, 128, 0, B.skinColoured, True)]
MIPMAPS, COMPRESS = True, False

KINDS = ["ib", "blend", "position", "texcoord", "other"]
FACE = ("", "face")
OBJS = [(c[NAME], s[SLOT]) for c in COMPONENTS for s in c[SLOTS] + [(k,) for k in KINDS]] + [FACE]
HASH_OBJECT = {"position_vb": "position", "blend_vb": "blend", "texcoord_vb": "texcoord", "draw_vb": "other", "ib": "ib"}
graph = lambda obj: (0, *obj)

# Her game files, published under GI/YelanTranquil/5_7 as YelanTranquil<Component><Slot><Kind>: per slot its textures
# (its donor's, for a slot with none of its own) and its index buffer, then each component's buffers -- no face diffuse,
# which a 6.x skin's mods bind at either register. (object, register, its name in the .ini, file, extension, its
# resource's keys, keys after a reference to it, referenced once per section)
BUFFER = lambda stride: [("type", "Buffer"), ("stride", str(stride))]
INDEX_BUFFER = [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")]


def gameFiles():
    files = []
    texture = lambda obj, reg, name: files.append((obj, reg, name, name, ".dds", [], [], True))
    for c in COMPONENTS:
        for s in c[SLOTS]:
            obj, file = (c[NAME], s[SLOT]), c[NAME] + s[SLOT]
            if s[DONOR]:
                donor = s[DONOR].replace(";", "")
                texture(obj, s[DIFFUSE], donor + "Diffuse")
                texture(obj, s[LIGHT_MAP], donor + "LightMap")
            else:
                if s[NORMAL_MAP]:
                    texture(obj, s[NORMAL_MAP], file + "NormalMap")
                texture(obj, s[DIFFUSE], file + "Diffuse")
                texture(obj, s[LIGHT_MAP], file + "LightMap")
            files.append((obj, K.Ib, file + "Ib", file, ".ib", INDEX_BUFFER, [], True))
        draw = [("handling", "skip"), ("draw", f"{c[VERTEX_COUNT]},0")] if c[VERTEX_COUNT] > 0 else []
        files.append(((c[NAME], "blend"), K.Vb1, c[NAME] + "Blend", c[NAME] + "Blend", ".buf", BUFFER(BLEND_STRIDE), draw, False))
        files.append(((c[NAME], "position"), K.Vb0, c[NAME] + "Position", c[NAME] + "Position", ".buf", BUFFER(POSITION_STRIDE), [], False))
        files.append(((c[NAME], "texcoord"), K.Vb1, c[NAME] + "Texcoord", c[NAME] + "Texcoord", ".buf", BUFFER(c[TEXCOORD_STRIDE]), [], False))
    return files


FILES = gameFiles()
OBJ, REG, FNAME, FILE, EXT, RES_KEYS, REF_KEYS, PER_SECTION = range(8)
RESOURCE = lambda name: N.getRemapDLResourceName(SOURCE + name)       # Resource<Mod><Name>RemapDL

# what the parse files for the fix: one record per download (each object referencing the file, at its register)
record = lambda f: {"obj": f[OBJ], "reg": f[REG], "name": f[FNAME], "resource": RESOURCE(f[FNAME]), "keys": f[RES_KEYS],
                    "file": FRB.DownloadTools.fixedFileName(PREFIX, f[FILE], f[EXT]),
                    "url": FRB.DownloadTools.url("GI", FOLDER, VERSION, PREFIX, f[FILE], f[EXT])}

Z3 = FRB.Z3Context()                                                  # outlives every section a list makes
edits = lambda perObj: FRB.GraphGroupEdit([perObj])
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, groups: make() if group == 0 else [])
BINDING_KEYS = (K.Vb0, K.Vb1, "vb2", K.Ib, K.DrawIndexed, "draw", "ps-t0", "ps-t1", "ps-t2", "ps-t3")


def named(step, name):
    step.name = name
    return step


def variable(data, name):
    found = data.variables()
    return found[name] if name in found else None


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    version = iniFile.fromVersion
    variables = lambda: parser.parseData.variables()
    var = lambda name: variable(parser.parseData, name)
    kept = []                                                         # what the edits borrow, as long as the parser

    # ---- ONE CLASSIFIER PER COMPONENT, each filtered to the component's own mod type name; a slot by the component's
    #      ib hash and the slot's match_first_index (a namespace-merged mod writes the index in another part)
    classifiers = [FRB.GIMISectionClassifier({key: (c[NAME], kind) for key, kind in HASH_OBJECT.items()} | {"tex_face_diffuse": FACE},
                                             SKIN.hashes, {}, SKIN.indices, version, hashNonVersionVals = [c[MOD_NAME], None])
                   for c in COMPONENTS]

    def classify(gimiParser, name, section, disjoint, part, kvps):
        if kvps is None:
            return []
        for c, classifier in zip(COMPONENTS, classifiers):
            found = classifier(gimiParser, name, section, disjoint, part, kvps)
            if not found:
                continue
            index = kvps.getVals(K.MatchFirstIndex) or ([section.firstVal(K.MatchFirstIndex)]
                                                        if section is not None and section.firstVal(K.MatchFirstIndex) is not None else [])
            slots = {s[INDEX]: s[SLOT] for s in c[SLOTS]}
            return [(o[0], slots.get(index[0], o[1])) if index and tuple(o) == (c[NAME], "ib") else tuple(o) for o in found]
        return []

    # what a section of an object carries, for one the parser makes: the component's ib hash and the slot's index for a
    # drawn slot, the kind's hash for a buffer
    def identity(obj):
        get = lambda modName, key: SKIN.hashes.get([modName, key], version, False)
        if obj == FACE:
            hash_ = get(COMPONENTS[0][MOD_NAME], "tex_face_diffuse")
            return [(K.Hash, hash_)] if hash_ else []
        for c in COMPONENTS:
            if c[NAME] != obj[0]:
                continue
            slot = next((s for s in c[SLOTS] if s[SLOT] == obj[1]), None)
            key = "ib" if slot else next((k for k, kind in HASH_OBJECT.items() if kind == obj[1]), None)
            hash_ = get(c[MOD_NAME], key) if key else None
            lines = [(K.Hash, hash_)] if hash_ else []
            return lines + [(K.MatchFirstIndex, slot[INDEX])] if slot else lines
        return []

    # what the mod writes for each object, each line with the `if` it sits under
    allRows = lambda: parser.parseData.collected(FRB.IniParseRows.Objs)
    rows = lambda obj, key = None: [r for r in allRows() if tuple(r.graphId[1:]) == obj
                                    and (key is None or r.key.strip().lower() == key)]
    isSkip = lambda value: value.strip().lower() == K.Skip

    # the hash type a section's hash is, per component
    def hashKeys(hash_):
        keys = []
        for c in COMPONENTS:
            found = SKIN.hashes.getKey(hash_.strip().lower(), version, [c[MOD_NAME], None], False)
            keys.append(found[-1] if found else "")
        return keys
    sections = lambda ini: [(name, ini.getSection(name)) for name in ini.getSectionNames()]

    def drawsMesh(ini):
        for name, section in sections(ini):
            hash_ = section.firstVal(K.Hash)
            if hash_ is not None and any(key and not key.startswith("tex_") for key in hashKeys(hash_)) \
                    and any(N.boundResource(section.firstVal(reg)) for reg in (K.Ib, K.Vb0, K.Vb1)):
                return True
        return False

    def bindsPosition(ini):
        return any(section.firstVal(K.Hash) is not None and "position_vb" in hashKeys(section.firstVal(K.Hash))
                   and FRB.GraphCollect.rowsOf(ini.sectionGraph(name), K.Vb0) for name, section in sections(ini))

    # ---- THE RECOLOURS: each `this =` override of a skin texture, bound on every slot that draws it -- its own or, for a
    #      slot with none, its donor's -- at the slot's register for its role. A file that draws the mesh reads its linked
    #      .ini files' overrides too, after its own; each sibling file is declared here under a RemapRef name
    siblingRefs, adoptedRefs = {}, {}

    def overridesOf(ini, bindingOf, overrides):
        for hash_, row in FRB.GIMIParser.textureOverrides(ini):
            for c in COMPONENTS:
                keys = []
                for key in SKIN.hashes.getKeys(hash_, None, [c[MOD_NAME], None]):
                    if len(key) >= 2 and key[1].startswith("tex_") and key[1] not in keys:
                        keys.append(key[1])
                for key in keys:
                    slot, _, role = key[len("tex_"):].rpartition("_")
                    binding = bindingOf(row.value)
                    if slot and binding:
                        overrides.setdefault(f"{c[NAME]};{slot};{role}", binding)

    def siblingBinding(ini):
        def bindingOf(resource):
            section = ini.getSection(resource) if resource in ini.getSectionNames() else None
            file = section.firstVal(K.Filename) if section is not None else None
            if not file or not file.strip():
                return ""
            siblingRefs[resource + K.RemapRef] = file.strip()
            return resource + K.RemapRef
        return bindingOf

    def readRecolours():
        siblingRefs.clear()
        overrides = {}
        overridesOf(iniFile, lambda resource: resource, overrides)
        variables()["ownOverrides"] = bool(overrides)
        if drawsMesh(iniFile):
            for sibling in iniFile.linkedInis():
                overridesOf(sibling, siblingBinding(sibling), overrides)

        recolours = []
        for c in COMPONENTS:
            for s in c[SLOTS]:
                component, slot = s[DONOR].split(";") if s[DONOR] else (c[NAME], s[SLOT])
                source = f"{component};{slot.lower()}"
                for role, reg in (("diffuse", s[DIFFUSE]), ("lightmap", s[LIGHT_MAP]), ("normalmap", s[NORMAL_MAP])):
                    if reg and f"{source};{role}" in overrides:
                        recolours.append(((c[NAME], s[SLOT]), reg, overrides[f"{source};{role}"]))
        return recolours

    # ---- A SLOT A LINKED .INI DRAWS IS ADOPTED BY THE FILE THAT BINDS THE BUFFERS: the sibling's section of a slot this
    #      file has none of, with every command list it runs, when no name it brings is one this file has too
    def slotsOf(ini):
        found = {}
        for name, section in sorted(sections(ini)):
            hash_, index = section.firstVal(K.Hash), section.firstVal(K.MatchFirstIndex)
            if hash_ is None or index is None:
                continue
            for c, key in zip(COMPONENTS, hashKeys(hash_)):
                if key == "ib" and any(s[INDEX] == index.strip() for s in c[SLOTS]):
                    found[name] = (c[NAME], index.strip())
        return found

    def readAdoptions():
        adoptions = []
        if not bindsPosition(iniFile):
            return adoptions
        own = set(iniFile.getSectionNames())
        ownSlots = set(slotsOf(iniFile).values())
        for sibling in iniFile.linkedInis():
            if sibling.file is None:
                continue
            for root, key in slotsOf(sibling).items():
                reached = set(sibling.sectionGraph(root).sections)
                if key in ownSlots or not reached or reached & own:
                    continue
                for c in COMPONENTS:
                    for s in c[SLOTS]:
                        if (c[NAME], s[INDEX]) == key:
                            adoptions.append(((c[NAME], s[SLOT]), root, sibling.file))
                ownSlots.add(key)
        return adoptions

    def adopt():
        adoptedRefs.clear()
        made = []
        for obj, root, siblingFile in var("adopted") or []:
            sibling = next(s for s in iniFile.linkedInis() if s.file == siblingFile)
            copied, resources = sibling.copyGraph(root)
            for name, keys in resources:
                adoptedRefs[name] = keys
                siblingRefs.update({name: value for key, value in keys if key == K.Filename})
            copies = [section for _, section in copied]
            kept.append(copies)
            made.append(FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, copies = copies: copies if group == 0 else []))
        return made

    # ---- which of her game files the mod needs, one rule at a time
    def notRecoloured(files, recolours):
        bound = {(obj, reg) for obj, reg, _ in recolours or []}
        return [f for f in files if (f[OBJ], f[REG]) not in bound]

    def targetsBindSomething():
        return any(tuple(r.graphId[1:]) != FACE and r.key.strip().lower() in BINDING_KEYS for r in allRows())

    def siblingDrawsRecolouredMesh():
        return not targetsBindSomething() and var("ownOverrides") and any(drawsMesh(s) for s in iniFile.linkedInis())

    def remappable(recolours):
        binds = targetsBindSomething()
        result = bool(recolours) or binds
        ownsPosition = any(rows((c[NAME], "position")) for c in COMPONENTS)
        if binds and not ownsPosition and any(bindsPosition(s) for s in iniFile.linkedInis()):
            result = False
        parser.parseData.setRemappableContent(result)
        return result

    def notUndrawn(files, isRemappable):
        parser.parseData.clearUndrawn()
        if not isRemappable:
            return files
        for c in COMPONENTS:
            ib = (c[NAME], "ib")
            if not rows((c[NAME], "position")) or not rows(ib) or not any(isSkip(r.value) for r in rows(ib, K.Handling)):
                continue
            ibDraws = bool(rows(ib, K.DrawIndexed))
            for s in c[SLOTS]:
                obj = (c[NAME], s[SLOT])
                if rows(obj):
                    if ibDraws:
                        continue
                    draws = any(r.value.strip().lower() != K.Null for r in rows(obj, K.Ib)) or bool(rows(obj, K.DrawIndexed))
                    if draws or not any(isSkip(r.value) for r in rows(obj, K.Handling)):
                        continue
                files = [f for f in files if f[OBJ] != obj]
                parser.parseData.addUndrawn(obj)
        return files

    # ---- THE RECOLOURS BOUND at the top of each slot's entry section, where a download is bound too
    def bindRecolours():
        bindings = {}
        for obj, reg, resource in var("recolours") or []:
            bindings.setdefault(obj, []).append((reg, resource))
        perObj = {}
        for obj, kvps in bindings.items():
            objRows = rows(obj)
            if not objRows:
                continue
            root = objRows[0].rootSection
            template = FRB.SectionText(Z3, root).keys(kvps).build()
            kept.append(template)
            perObj[obj] = [FRB.RegIfTemplateAdd(template, FRB.RegIfTemplateAdd.Position.Top,
                                                sectionFilter = lambda name, section, root = root: name == root)]
        return [edits(perObj)]

    # the linked .ini's resources this file binds -- the recolours, and what an adopted section needs -- for the fix
    # to declare after the downloads: an existing one (a previous fix's) as it is
    def declareRefs():
        bound = {resource for _, _, resource in var("recolours") or []}
        refs = []
        for name in sorted(siblingRefs):
            if name not in bound and name not in adoptedRefs:
                continue
            if name in iniFile.getSectionNames():
                keys = [kvp for part in iniFile.getSection(name).parts if isinstance(part, FRB.IfContentPart) for kvp in part.entries()]
            else:
                keys = adoptedRefs.get(name, [(K.Filename, siblingRefs[name])])
            refs.append((name, list(keys)))
        return refs

    # ---- A MOD WITH NO COMPONENT-LEVEL ib OR VertexLimitRaise SECTION STILL NEEDS THEM: invented for the first
    #      component the mod gives a slot, when no component has one and the file has something to remap
    def componentSection(kind, suffix, extra):
        if not var("remappable"):
            return []
        if any(rows((c[NAME], kind)) for c in COMPONENTS):
            return []
        owner = next((c for c in COMPONENTS if any(rows((c[NAME], s[SLOT])) for s in c[SLOTS])), None)
        lines = identity((owner[NAME], kind)) if owner else []
        name = f"TextureOverride{SOURCE}{owner[NAME]}{suffix}" if owner else ""
        if not lines or name in iniFile.getSectionNames():
            return []
        return [made((owner[NAME], kind), name, lines + extra)]

    def made(obj, name, lines):
        section = FRB.SectionText(Z3, name).keys(lines).build()
        kept.append(section)
        return FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group: [section] if group == 0 else [])

    # ---- each needed file referenced: an object with no section gets one carrying its identity and its references;
    #      the others a fill where they leave a file out -- a texture or an ib not bound before the first draw
    def invent():
        invented, made_ = [], []
        filesByObj = {}
        for f in var("files") or []:
            filesByObj.setdefault(f[OBJ], []).append(f)
        for obj, objFiles in filesByObj.items():
            lines = identity(obj)
            if rows(obj) or not lines:
                continue
            for i, f in enumerate(objFiles):
                ref = (f[REG], RESOURCE(f[FNAME]))
                lines = lines + [ref] if i == 0 else ([ref] + lines if f[PER_SECTION] else lines + [ref] + f[REF_KEYS])
                invented.append(record(f))
            made_.append(made(obj, N.getTextureOverrideRemapFix(*obj, SOURCE), lines))
        variables()["invented"] = invented
        return made_

    def fill(f):
        mode = FRB.RegFillMissingMode.TopdownCover if f[PER_SECTION] else FRB.RegFillMissingMode.FillMissing
        edit = FRB.RegFillMissing(f[REG], [(f[REG], RESOURCE(f[FNAME]))] + ([] if f[PER_SECTION] else f[REF_KEYS]), mode, True)
        edit.coverOnlyUncovered = f[PER_SECTION]
        edit.everyMissingPart = not f[PER_SECTION]
        edit.bindBefore = K.DrawIndexed if f[PER_SECTION] else None
        return edit

    def fills():
        invented = {tuple(d["obj"]) for d in var("invented") or []}
        perObj = {}
        for f in var("files") or []:
            if f[OBJ] not in invented and rows(f[OBJ]):
                perObj.setdefault(f[OBJ], []).append(fill(f))
        kept.append(perObj)
        return [edits(perObj)]

    # one record per object and register, even where several name one resource (a slot borrowing its donor's
    # textures names the donor slot's own download): only the objects that reference it declare it
    def downloads(files, invented):
        made_ = {tuple(d["obj"]) for d in invented or []}
        return [record(f) for f in files or [] if f[OBJ] not in made_] + list(invented or [])

    # ---- the list
    decide = lambda name, inputs, into, rule: named(FRB.GraphVarApply(inputs, rule, into), name)
    collect = FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = FRB.IniParseRows.Objs, withConditions = True)
    steps = [
        decide("readRecolours", [], "recolours", readRecolours),
        decide("readAdoptions", [], "adopted", readAdoptions),
        named(onGroup0(adopt), "adopt"),
        collect,                                          # named IniParseRows.Objs: the variable its rows are filed in
        decide("everyFile", [], "files", lambda: list(FILES)),
        decide("notRecoloured", ["files", "recolours"], "files", notRecoloured),
        decide("noRecolours", ["recolours"], "recolours", lambda r: [] if siblingDrawsRecolouredMesh() else r),
        decide("remappable", ["recolours"], "remappable", remappable),
        decide("noFiles", ["files", "remappable"], "files", lambda files, ok: files if ok else []),
        decide("notUndrawn", ["files", "remappable"], "files", notUndrawn)]
    if iniFile.downloadMode != FRB.DownloadMode.Disabled:
        steps += [named(onGroup0(invent), "invent"), named(onGroup0(fills), "fill"),
                  decide("downloads", ["files", "invented"], "downloads", downloads)]
    # after the files are referenced: the recolours above the downloads, an invented section's too, and the component
    # sections owned by the first component with a slot section, invented ones included
    steps += [
        named(onGroup0(bindRecolours), "bindRecolours"),
        decide("declareRefs", [], "refs", declareRefs),
        named(onGroup0(lambda: componentSection("ib", "IB", [(K.Handling, "skip")])), "skipGameDraw"),
        named(onGroup0(lambda: componentSection("other", "VertexLimitRaise", [])), "raiseVertexLimit")]

    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classify], disjointModObjs = False,
                            modTypeId = modTypeId, commandEdits = steps)
    return parser


# ======================================================================================================== fixer

def makeFixer(parser, toModName, modTypeId):
    iniFile = parser._iniFile
    fromVersion, toVersion = iniFile.fromVersion, iniFile.toVersion
    data = parser.parseData
    var = lambda name: variable(data, name)
    kept = []                                                         # what the edits borrow, as long as the fixer
    keep = lambda thing: kept.append(thing) or thing
    folder = os.path.abspath(iniFile.folder)
    sameKey = lambda key, other: key.strip().lower() == other.strip().lower()
    isFixCall = lambda value: value.strip().lower() in (K.ORFixPath.lower(), K.NNFixPath.lower())
    fileSize = lambda path: os.path.getsize(path) if path and os.path.isfile(path) else 0

    # ---- READ: what each object of the skin writes, each line with the `if` it sits under, as the parse left it -- the
    #      game files it referenced included
    fixRows = FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = "fixRows", withConditions = True)

    def rowsOf(obj, key):
        return [r for r in data.collected("fixRows") if tuple(r.graphId[1:]) == obj and sameKey(r.key, key)]

    # the file a resource names: its section in the .ini, else the game file or linked .ini resource the parse referenced
    def resourceKeys(resource):
        if not resource:
            return []
        if resource in iniFile.getSectionNames():
            section = iniFile.getSection(resource)
            return [(key, section.firstVal(key)) for key in (K.Filename, K.Format) if section.firstVal(key) is not None]
        for d in var("downloads") or []:
            if d["resource"] == resource:
                return [(K.Filename, d["file"])] + list(d["keys"])
        for name, keys in var("refs") or []:
            if name == resource:
                return list(keys)
        return []

    def keyOf(resource, key):
        return next((value for k, value in resourceKeys(resource) if sameKey(k, key)), None)

    def fileOf(resource):
        file = keyOf(resource, K.Filename)
        return os.path.normpath(os.path.join(folder, file.strip())) if file and file.strip() else ""

    def bytesPerIndexOf(resource):
        return 2 if (keyOf(resource, K.Format) or "").strip().upper() == "DXGI_FORMAT_R16_UINT" else 4

    conditioned = FRB.GraphCollect.Row.conditioned
    firstValue = lambda obj, key: next((r.value for r in rowsOf(obj, key)), None)

    def files(obj, key):
        found = []
        for r in rowsOf(obj, key):
            file = fileOf(N.boundResource(r.value))
            if file:
                found.append(conditioned(file, r.condition))
        return found

    # each component's buffers, every branch of a merged master, and whether it has the ib / VertexLimitRaise sections
    def readComponents():
        return {c[NAME]: {"positions": files((c[NAME], "position"), K.Vb0), "blends": files((c[NAME], "blend"), K.Vb1),
                          "texcoords": files((c[NAME], "texcoord"), K.Vb1),
                          "hasIb": bool(rowsOf((c[NAME], "ib"), K.Hash)),
                          "hasOther": bool(rowsOf((c[NAME], "other"), K.Hash))} for c in COMPONENTS}

    # each drawn slot: its index buffer per branch (`null` an empty one), its draws, its textures in its own layout --
    # a ps-t2 is the normal-map layout -- and whether it calls ORFix / NNFix itself. A slot the mod leaves undrawn is none
    def readSlots():
        slots = {}
        for c in COMPONENTS:
            for s in c[SLOTS]:
                obj = (c[NAME], s[SLOT])
                if not rowsOf(obj, K.Hash) or data.isUndrawn(obj):
                    continue
                normalMap = bool(N.boundResource(firstValue(obj, "ps-t2")))
                ibs, widths = [], {}
                for r in rowsOf(obj, K.Ib):
                    if sameKey(r.value, K.Null):
                        ibs.append(conditioned("", r.condition))
                        continue
                    file = fileOf(N.boundResource(r.value))
                    if file:
                        widths[file] = bytesPerIndexOf(N.boundResource(r.value))
                        ibs.append(conditioned(file, r.condition))
                textures = lambda reg: N.boundResource(firstValue(obj, reg))
                slots[obj] = {"section": rowsOf(obj, K.Hash)[0].rootSection, "normalMap": normalMap,
                              "ibs": ibs, "nullIb": any(not r.value for r in ibs), "widths": widths,
                              "draws": rowsOf(obj, K.DrawIndexed),
                              "texRegs": [rowsOf(obj, reg) for reg in ("ps-t0", "ps-t1", "ps-t2")],
                              "ownFix": any(isFixCall(r.value) for r in rowsOf(obj, K.Run)),
                              "diffuse": textures("ps-t1" if normalMap else "ps-t0"),
                              "lightMap": textures("ps-t2" if normalMap else "ps-t1"),
                              "normal": textures("ps-t0") if normalMap else "", "borrowed": False}
        return slots

    # the mod's own index buffers before any downloaded one: a slot that names both draws its own
    def preferAuthored(slots):
        for slot in slots.values():
            if any(r.value and not N.isDownloadFile(r.value) for r in slot["ibs"]):
                slot["ibs"] = [r for r in slot["ibs"] if not r.value or not N.isDownloadFile(r.value)]
        return slots

    # a component or slot the mod has none of is merged from her game files
    def gameFallback(components, slots):
        path = lambda name, ext: os.path.normpath(os.path.join(folder, FRB.DownloadTools.fixedFileName(PREFIX, name, ext)))
        for c in COMPONENTS:
            files_ = components[c[NAME]]
            for kind, plural in (("Blend", "blends"), ("Position", "positions"), ("Texcoord", "texcoords")):
                if not files_[plural]:
                    files_[plural] = [conditioned(path(c[NAME] + kind, ".buf"), None)]
            for s in c[SLOTS]:
                obj = (c[NAME], s[SLOT])
                if data.isUndrawn(obj):
                    continue
                slot = slots.setdefault(obj, {"section": "", "normalMap": False, "ibs": [], "nullIb": False, "widths": {},
                                              "draws": [], "texRegs": [[], [], []], "ownFix": False, "diffuse": "",
                                              "lightMap": "", "normal": "", "borrowed": False})
                if not any(r.value for r in slot["ibs"]) and not slot["nullIb"]:
                    slot["ibs"] = [conditioned(path(c[NAME] + s[SLOT], ".ib"), None)]
        return components, slots

    # how many indices each slot's ib holds (at its declared width; the game's count for a file not on disk yet), and
    # each component's vertices (the game's for one with no blend on disk)
    def sizes(components, slots):
        for obj, slot in slots.items():
            ib = next((r.value for r in slot["ibs"] if r.value), "")
            slot["ib"] = ib
            slot["indexCount"] = fileSize(ib) // slot["widths"].get(ib, 4) or SLOT_TARGETS[obj][1]
        for c in COMPONENTS:
            files_ = components[c[NAME]]
            files_["vertexCount"] = fileSize(files_["blends"][0].value) // BLEND_STRIDE or c[VERTEX_COUNT]
            position = fileSize(files_["positions"][0].value)
            files_["positionStride"] = position // files_["vertexCount"] if position and files_["vertexCount"] else 0
        return components, slots

    # a slot with no textures of its own draws with its donor's
    def borrow(slots):
        for c in COMPONENTS:
            for s in c[SLOTS]:
                slot, donor = slots.get((c[NAME], s[SLOT])), slots.get(tuple(s[DONOR].split(";"))) if s[DONOR] else None
                if slot is None or donor is None or slot["diffuse"] or slot["lightMap"]:
                    continue
                slot.update({"diffuse": donor["diffuse"], "lightMap": donor["lightMap"], "texRegs": donor["texRegs"],
                             "borrowed": True, "normalMap": False})
        return slots

    # the merge: the components in order, each at the offset of the vertices before it, and each of Yelan's objects with
    # its slots -- the first one (its REPRESENTATIVE) the object's own section, every other a member drawn after it
    def targets(components, slots):
        order, offsets, total, members = [], {}, 0, {}
        for c in COMPONENTS:
            files_ = components[c[NAME]]
            if not files_["vertexCount"]:
                continue
            order.append(c[NAME])
            offsets[c[NAME]], total = total, total + files_["vertexCount"]
            for s in c[SLOTS]:
                slot = slots.get((c[NAME], s[SLOT]))
                if slot is not None and not (slot["nullIb"] and not slot["ib"]):
                    members.setdefault(SLOT_TARGETS[(c[NAME], s[SLOT])][0], []).append((c[NAME], s[SLOT]))
        stride = next((components[c]["positionStride"] for c in order if components[c]["positionStride"]), POSITION_STRIDE)
        return {"order": order, "offsets": offsets, "total": total, "positionStride": stride,
                "drawn": [obj for obj in TARGET_OBJS if obj in members], "members": members}

    # a member after an object's first is carried as a command list of its own, its draws shifted to where it sits in
    # the merged ib -- unless either one branches (a merged master's offsets are per branch)
    def carried(slots, merge):
        result = {}
        for obj in merge["drawn"]:
            rep = slots[merge["members"][obj][0]]
            for member in merge["members"][obj][1:]:
                slot = slots[member]
                if len(rep["ibs"]) <= 1 and slot["section"] and len(slot["ibs"]) <= 1 and slot["indexCount"] > 0:
                    result[member] = f"{obj};{member[0]};{member[1]}"
        return result

    S = lambda name: var(name)
    slotOf = lambda member: S("slots")[member]
    rep = lambda obj: S("merge")["members"][obj][0]
    hasTextures = lambda slot: bool(slot["diffuse"] or slot["lightMap"])
    lightMapName = lambda res: N.getRemapTexResourceName(res, TARGET + "LightMap")
    membersDiffer = lambda obj: any((slotOf(m)["diffuse"], slotOf(m)["lightMap"]) != (slotOf(rep(obj))["diffuse"], slotOf(rep(obj))["lightMap"])
                                    for m in S("merge")["members"][obj])
    copyName = lambda member: (lambda name: (lambda renamed: "CommandList" + renamed[len("TextureOverride"):]
                                             if renamed.lower().startswith("textureoverride") else renamed)(
                                                 N.getRemapFixName(name, toModName + member[0] + member[1])))
    hashRemap = lambda component, notFound = K.HashNotFound: FRB.RegAssetRemap(
        {K.Hash: (SKIN.hashes, notFound)}, toModName, SOURCE + component, fromVersion, toVersion)

    # ---- WHAT THE FIX DOES WITH THIS FILE: a mod is merged; a file with nothing of the skin to remap that matches one of
    #      her buffers only to watch her (a help overlay, a merged master's `$active`) gets that section on Yelan's
    #      hash and draws nothing; anything else is left alone -- the fix writes nothing for it
    def watched():
        owners = {}
        for c in COMPONENTS:
            for kind in KINDS:
                lines = [r.line for r in rowsOf((c[NAME], kind), K.Hash)]
                if lines and (kind not in owners or min(lines) < owners[kind][1]):
                    owners[kind] = (c[NAME], min(lines))
        return {kind: owner for kind, (owner, _) in owners.items()}

    def plan(merge, watchers):
        if not data.hasRemappableContent():
            return "watch" if watchers else "nothing"
        return "merge" if merge["drawn"] else "nothing"

    whenPlan = lambda wanted, make: onGroup0(lambda: make() if var("plan") == wanted else [])

    def watcherRemap():
        keepName = lambda name: name
        remap = {}
        for c in COMPONENTS:
            for kind in KINDS:
                remap[graph((c[NAME], kind))] = [(0, "", kind, keepName)] if S("watchers").get(kind) == c[NAME] else []
            for s in c[SLOTS]:
                remap[graph((c[NAME], s[SLOT]))] = []
        remap[graph(FACE)] = []
        return [FRB.GraphGroupRemap(remap)]

    def watcherEdits():
        rename = FRB.GraphRename(lambda section: N.getRemapFixName(section, toModName))
        return [edits({("", kind): [rename, hashRemap(component)] for kind, component in S("watchers").items()})]

    # ---- 0. each game file and linked .ini resource the parse referenced, declared once however many objects name it
    def declareDownloads():
        records = var("downloads") or []
        byResource = {}
        for d in records:
            byResource.setdefault(d["resource"], []).append(d)
        references = lambda d: any(r.value.strip() == d["resource"] for r in FRB.GraphCollect.rowsOf(parserGraph(d["obj"]), d["reg"])) \
            if parserGraph(d["obj"]) is not None else False
        first = {}
        for i, d in enumerate(records):
            if d["resource"] not in first and references(d):
                first[d["resource"]] = i
        order = sorted(byResource, key = lambda res: first.get(res, records.index(byResource[res][0])))
        made = []
        for resource in order:
            d = byResource[resource][0]
            create = FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, d["name"]),
                                            {resource: FRB.FileDownloadCreate.File(d["keys"], d["file"], d["url"])})
            made.append(FRB.ResRegCollect(
                srcRegs = {graph(r["obj"]): r["reg"] for r in byResource[resource]}, resEdits = {"download": create},
                resPredicates = {graph(r["obj"]): lambda reg, value, data_, resource = resource: value.strip() == resource
                                 for r in byResource[resource]}))
        for name, keys in var("refs") or []:
            section = keep(FRB.SectionText(Z3, name).keys(keys).build())
            made.append(FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                        sectionsOf = lambda group, section = section: [section] if group == 0 else []))
        return made

    parserGraphs = {}
    parserGraph = lambda obj: parserGraphs.get(tuple(obj))

    def snapshotGraphs(group, groups):
        if group == 0:
            parserGraphs.clear()
            for obj, graph_ in parser.commandGraphs.items():
                parserGraphs[tuple(obj)[-2:]] = graph_
        return []

    # ---- 1. every slot's TexFx calls onto Yelan's layout: a slot read in the normal-map layout calls the .1 variants
    def texFxLayout():
        switches = [FRB.RegNewVals({K.Run: FRB.ReplaceIf(call, lambda value, modType, call = call:
                                                               FRB.TexFxLayout.retarget(value, False) == call)})
                    for call in FRB.TexFxLayout.calls(False)]
        keep(switches)
        perObj = {obj: list(switches) for obj, slot in S("slots").items() if slot["section"] and not slot["borrowed"] and slot["normalMap"]}
        return [edits(perObj)] if perObj else []

    # ---- 2. her light map bands onto Yelan's, on a member's own textures (before the remap folds its graph into the
    #         object's), and on each object's
    def lightMapEdit(obj, graphObj, slot, resObj):
        reg = "ps-t2" if slot["normalMap"] else "ps-t1"
        editor = FRB.TexEditor(filters = [FRB.CppMaterialBandRemapFilter(BANDS, fileOf(slot["diffuse"]))], compress = COMPRESS, mipmaps = MIPMAPS)
        return FRB.ResRegCollect(srcRegs = {graph(graphObj): reg},
                                 resEdits = {"lightMap": FRB.TexReplace(resObj, editor, "resourceRemapTexEdit", resSubType = "LightMap")})

    def memberLightMaps():
        made = []
        for obj in S("merge")["drawn"]:
            first = slotOf(rep(obj))
            for member in S("merge")["members"][obj][1:]:
                slot = slotOf(member)
                if slot["lightMap"] and slot["lightMap"] != first["lightMap"]:
                    made.append(lightMapEdit(obj, member, slot, (0, member[0], member[1] + "RemapTexLightMap")))
        return made

    def objectLightMaps():
        return [lightMapEdit(obj, ("", obj), slotOf(rep(obj)), (0, "", obj + "RemapTexLightMap"))
                for obj in S("merge")["drawn"] if slotOf(rep(obj))["lightMap"]]

    # ---- 3. each slot onto Yelan's object, in one .ini: a component's buffers onto Yelan's from the first component
    #         (the ib section and the VertexLimitRaise from the first that has one), a carried member to its own copy
    def slotRemap():
        merge, components = S("merge"), S("components")
        first = merge["order"][0]
        donor = lambda has: first if components[first][has] else next((c for c in merge["order"] if components[c][has]), first)
        donors = {"ib": donor("hasIb"), "other": donor("hasOther")}
        keepName = lambda name: name
        remap = {}
        for c in COMPONENTS:
            for kind in KINDS:
                remap[graph((c[NAME], kind))] = [(0, "", kind, keepName)] if c[NAME] == donors.get(kind, first) else []
            for s in c[SLOTS]:
                member = (c[NAME], s[SLOT])
                obj = SLOT_TARGETS[member][0]
                if obj in merge["drawn"] and rep(obj) == member:
                    remap[graph(member)] = [(0, "", obj)]
                elif member in S("carried"):
                    remap[graph(member)] = [(0, "", S("carried")[member], copyName(member))]
                else:
                    remap[graph(member)] = []
        remap[graph(FACE)] = [(0, *FACE, keepName)]
        return [FRB.GraphGroupRemap(remap)]

    # ---- 4. an object whose first slot borrows its textures gets its donor's bound before each draw
    def borrowBindings():
        perObj = {}
        for obj in S("merge")["drawn"]:
            slot = slotOf(rep(obj))
            if slot["borrowed"] and slot["diffuse"] and slot["lightMap"]:
                perObj[("", obj)] = [keep(FRB.RegDelimitedAdd([(TARGET_DIFFUSE, slot["diffuse"]), (TARGET_LIGHT_MAP, slot["lightMap"])],
                                                               {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                                               mode = FRB.RegDelimitedAddMode.PerPath))]
        return [edits(perObj)] if perObj else []

    # ---- 5. the buffers MERGED, one group per state of the mod's toggles: each component's files under the group's
    #         condition, its blend through its own vertex group row, every object's slots' index buffers one after another
    class MergeBuilder(FRB.IniGroupedResBuilder):
        def __init__(self):
            super().__init__(FRB.VGMergeGroupResource)
            self.query = None

        def beginGroup(self, query):
            self.query = query

        def build(self, isBuilt = True):
            local = None if self.query is None else FRB.ResGroupCollect.combineQueries(self.query, FRB.Z3Predicate.trueValue(Z3), Z3)
            under = lambda rows_, fallback: FRB.GraphCollect.valueUnder(rows_, fallback, local, Z3)
            merge, components, slots = S("merge"), S("components"), S("slots")
            group = FRB.VGMergeGroupResource(SOURCE + toModName + "Buffers", isBuilt = isBuilt)
            group.components = [FRB.VGMergeComponentFiles(
                FRB.VGMergeComponentSpec(c, SKIN.vgRemaps.get([SOURCE, c, toModName, ""], [fromVersion, toVersion], False)),
                under(components[c]["blends"], components[c]["blends"][0].value),
                under(components[c]["positions"], components[c]["positions"][0].value),
                under(components[c]["texcoords"], components[c]["texcoords"][0].value)) for c in merge["order"]]
            objects = []
            for obj in merge["drawn"]:
                srcPath = under(slots[rep(obj)]["ibs"], slots[rep(obj)]["ib"])
                if not srcPath:
                    continue
                members = [(m[0], under(slots[m]["ibs"], slots[m]["ib"])) for m in merge["members"][obj]]
                objects.append(FRB.VGMergeObject(srcPath, [(component, path) for component, path in members if path]))
            group.objects = objects
            group.ibBytesPerIndex = {path: width for slot in slots.values() for path, width in slot["widths"].items()}
            return group

    def bufferMerge():
        merge = S("merge")
        srcRegs, resEdits = {}, {}
        for kind, reg in (("blend", K.Vb1), ("position", K.Vb0), ("texcoord", K.Vb1)):
            resObj = (0, "", "Merged" + kind.capitalize())
            replace = FRB.BufReplace(resObj, kind)
            replace.filePerSection = True
            srcRegs[resObj], resEdits[resObj] = {(0, "", kind): reg}, {"merge": replace}
        # only an index buffer the merge moves: an object of several slots, or one past the first component
        for obj in merge["drawn"]:
            members = merge["members"][obj]
            if len(members) <= 1 and all(merge["offsets"].get(m[0], 0) == 0 for m in members):
                continue
            resObj = (0, "", obj + "MergedIb")
            replace = FRB.BufReplace(resObj, "ib", obj)
            replace.filePerSection = True
            if any(width == 2 for m in members for width in slotOf(m)["widths"].values()):
                replace.extraKVPs = [(K.Format, "DXGI_FORMAT_R32_UINT")]       # the merge writes 32-bit indices
            srcRegs[resObj], resEdits[resObj] = {(0, "", obj): K.Ib}, {"merge": replace}
        builder = keep(MergeBuilder())
        return [FRB.ResGroupCollect(["merge"], srcRegs, resEdits, {"merge": builder})]

    # ---- 6. Yelan's index on each object
    def indices():
        return [edits({("", obj): [FRB.RegNewVals({K.MatchFirstIndex: YELAN.indices.get([toModName, "", obj], toVersion, False)})]
                       for obj in S("merge")["drawn"] if YELAN.indices.get([toModName, "", obj], toVersion, False) is not None})]

    # ---- 7. each object: the mod's fix calls out, her layout onto Yelan's, a draw where it has none, its other members'
    #         draws after it, NNFix before each draw, and Yelan's hashes
    removeFixCalls = FRB.RegRemove({K.Run: lambda i, value: isFixCall(value)})
    toPlain = [FRB.RegRemove({"ps-t0": None}), FRB.RegRemap(NORMAL_LAYOUT)]
    addFixCall = FRB.RegDelimitedAdd([(K.Run, FIX_CALL)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                     mode = FRB.RegDelimitedAddMode.PerPath)
    fillDraw = lambda value: FRB.RegFillMissing(K.DrawIndexed, value, fillMode = FRB.RegFillMissingMode.BottomCover)

    def memberBindings(member, bound, slot = None):
        slot = slot or slotOf(member)
        if not hasTextures(slot) or (slot["diffuse"], slot["lightMap"]) == (bound["diffuse"], bound["lightMap"]):
            return [], bound
        lines = ([(TARGET_DIFFUSE, slot["diffuse"])] if slot["diffuse"] else []) + \
                ([(TARGET_LIGHT_MAP, lightMapName(slot["lightMap"]))] if slot["lightMap"] else [])
        return lines + [(K.Run, FIX_CALL)], slot

    # ---- a merged master's variants: the textures a slot binds in one of them, and its index count there
    local = lambda query: None if query is None else FRB.ResGroupCollect.combineQueries(query, FRB.Z3Predicate.trueValue(Z3), Z3)
    compatible = lambda a, b: FRB.ResGroupCollect.combineQueries(a, b, Z3).isSatisfiable()
    indexCountOf = lambda path, slot: fileSize(path) // slot["widths"].get(path, 4)

    def rolesInBranch(slot, query):
        if query is None or not any(r.condition is not None for rows_ in slot["texRegs"] for r in rows_):
            return slot
        res = [next((N.boundResource(r.value) for r in rows_ if r.condition is None or compatible(query, r.condition)), "")
               for rows_ in slot["texRegs"]]
        normalMap = bool(res[2])
        return dict(slot, diffuse = res[1] if normalMap else res[0], lightMap = res[2] if normalMap else res[1])

    # an object whose first slot's ib differs per variant draws its members per variant, each at the offsets that
    # variant's own index buffers give
    def branchDraws(obj):
        members, first = S("merge")["members"][obj], slotOf(S("merge")["members"][obj][0])

        def branchOf(query, iterData):
            here = local(query)
            branch = FRB.GraphCollect.onlyUnder(first["ibs"], here, Z3)
            if branch < 0:
                return None
            firstDraws = FRB.GraphCollect.anyUnder(first["draws"], here, Z3)
            additions, offset, bound = [], 0, rolesInBranch(first, here)
            for i, member in enumerate(members):
                slot = slotOf(member)
                path = FRB.GraphCollect.valueUnder(slot["ibs"], slot["ib"], here, Z3)
                if not path:
                    continue
                count = indexCountOf(path, slot)
                if count <= 0:
                    return None
                if i > 0:
                    texQuery = here
                    candidate = next((r for r in slot["ibs"] if r.value == path), None)
                    if candidate is not None and here is not None and candidate.condition is not None                             and not compatible(here, candidate.condition):
                        texQuery = candidate.condition
                    lines, bound = memberBindings(member, bound, rolesInBranch(slot, texQuery))
                    additions += lines
                if i > 0 or not firstDraws:
                    additions.append((K.DrawIndexed, f"{count}, {offset}, 0"))
                offset += count
            return (f"{obj};{branch}", additions) if additions else None
        return [keep(FRB.RegBranchAdd(branchOf))]

    # the other members' draws, after the object's own: a carried one through its copy, the others each a range of the
    # merged ib with its own textures where they differ
    def memberDraws(obj):
        members = S("merge")["members"][obj]
        first = slotOf(members[0])
        if len(members) < 2:
            undrawnBranch = any(r.value and not FRB.GraphCollect.anyUnder(first["draws"], r.condition, Z3) for r in first["ibs"])
            return (branchDraws(obj) if first["draws"] and len(first["ibs"]) > 1 and undrawnBranch else []), None
        if not first["draws"] and not membersDiffer(obj) and not any(m in S("carried") for m in members):
            return [], None
        if len(first["ibs"]) > 1:
            return branchDraws(obj), None
        counts = [slotOf(m)["indexCount"] for m in members]
        if any(count <= 0 for count in counts):
            return [], None
        made, block, bound, offset = [], [], first, counts[0]
        for member, count in zip(members[1:], counts[1:]):
            if member in S("carried"):
                if block:
                    made.append(FRB.RegBottomAdd(block))
                    block = []
                made.append(FRB.RegBottomAdd([(K.Run, copyName(member)(slotOf(member)["section"]))]))
                bound = {"diffuse": None, "lightMap": None}
            else:
                lines, bound = memberBindings(member, bound)
                block += lines + [(K.DrawIndexed, f"{count}, {offset}, 0")]
            offset += count
        if block:
            made.append(FRB.RegBottomAdd(block))
        # a mod that calls TexFx reads the textures bound when it does: the object's own are bound again after its
        # members drew with others
        callsTexFx = (K.TexFxFolder + "\\").lower() in iniFile.fileTxt.lower()
        if callsTexFx and bound is not first and bound.get("diffuse") is not None:
            restore, _ = memberBindings(members[0], bound)
            if restore:
                made.append(FRB.RegBottomAdd(restore[:-1]))
        firstFill = fillDraw(f"{counts[0]}, 0, 0") if membersDiffer(obj) or any(m in S("carried") for m in members) else None
        return made, firstFill

    def objectEdits():
        perObj = {}
        for obj in S("merge")["drawn"]:
            slot = slotOf(rep(obj))
            objEdits = [removeFixCalls] + (toPlain if slot["normalMap"] else [])
            draws, firstFill = memberDraws(obj)
            if not slot["draws"]:
                objEdits.append(firstFill or fillDraw("auto"))
            objEdits += draws
            if hasTextures(slot):
                objEdits.append(addFixCall)
            objEdits.append(hashRemap(rep(obj)[0]))
            perObj[("", obj)] = objEdits
        return perObj

    # a carried member's copy: no hash or index of its own, her layout onto Yelan's, its draws shifted to where it sits
    # in the merged ib, its textures bound at the top, NNFix, and TexFx's registers cleared after its draw
    def shiftDraws(start, count):
        def shifted(key, value):
            values = FRB.ListValue(value)
            if not sameKey(key, K.DrawIndexed):
                first = values.number(0)
                if values.size() != 1 or first is None or first < 0 or "-" in values.at(0):
                    return None
                return [(key, str(first + start))]
            if values.size() == 1 and sameKey(values.at(0), "auto"):
                return [(key, f"{count}, {start}, 0")]
            first = values.number(1)
            if first is None or first < 0 or "-" in values.at(1):
                return None
            values.setNumber(1, first + start)
            return [(key, values.str())]
        return FRB.RegAnchorAdd([K.DrawIndexed, "$\\texfx\\_2"], shifted, FRB.RegAnchorAdd.Placement.Replace)

    def carriedEdits():
        perObj = {}
        for obj in S("merge")["drawn"]:
            members, offset = S("merge")["members"][obj], 0
            for member in members:
                slot, count = slotOf(member), slotOf(member)["indexCount"]
                if member in S("carried"):
                    copyEdits = [FRB.RegRemove({K.Hash: None, K.MatchFirstIndex: None, K.Handling: None, K.Ib: None}),
                                 removeFixCalls] + (toPlain if slot["normalMap"] else []) + [shiftDraws(offset, count)]
                    if not slot["draws"]:
                        copyEdits.append(fillDraw(f"{count}, {offset}, 0"))
                    if hasTextures(slot):
                        bindings = ([(TARGET_DIFFUSE, slot["diffuse"])] if slot["diffuse"] else []) + \
                                   ([(TARGET_LIGHT_MAP, lightMapName(slot["lightMap"]))] if slot["lightMap"] else [])
                        copyEdits += [FRB.RegFillMissing(reg, [(reg, value)], FRB.RegFillMissingMode.TopdownCover)
                                      for reg, value in reversed(bindings)]
                        copyEdits.append(addFixCall)
                    clears = [(reg, K.Null) for reg in ("ps-t69", "ps-t70")
                              if any(not sameKey(r.value, K.Null) for r in rowsOf(member, reg))]
                    if clears:
                        copyEdits.append(FRB.RegBottomAdd(clears))
                    copyEdits.append(hashRemap(member[0]))
                    perObj[("", S("carried")[member])] = copyEdits
                offset += count
        return perObj

    # the merged buffers on Yelan's hashes: her ib section skips her own draw, her blend draws every merged vertex, her
    # VertexLimitRaise raises her limit to them
    def bufferEdits():
        merge, components = S("merge"), S("components")
        first = merge["order"][0]
        donor = lambda has: first if components[first][has] else next((c for c in merge["order"] if components[c][has]), first)
        rename = lambda name: FRB.GraphRename(lambda section: name(section, toModName))
        # the vertices merged in one variant: each component's blend there, or its game count
        def vertices(query):
            return sum(fileSize(FRB.GraphCollect.valueUnder(components[c]["blends"], components[c]["blends"][0].value, query, Z3))
                       // BLEND_STRIDE or components[c]["vertexCount"] for c in merge["order"])
        blends = components[first]["blends"]
        total, stride = str(merge["total"]), str(merge["positionStride"])
        most = str(max([merge["total"]] + [vertices(r.condition) for r in blends]))
        draw = FRB.RegNewVals({K.Draw: f"{total},0"}) if len(blends) <= 1 else keep(FRB.RegBranchAdd.perBranchReplacements(
            Z3, blends, "blend", lambda i, query: [(K.Draw, f"{vertices(query)},0")] if vertices(query) else []))
        return {("", "ib"): [rename(N.getRemapIbName), hashRemap(donor("hasIb")), FRB.RegRemove({K.DrawIndexed: None})],
                ("", "blend"): [rename(N.getRemapBlendName), hashRemap(first), draw,
                                FRB.RegFillMissing(K.Handling, K.Skip, fillMode = FRB.RegFillMissingMode.BottomCover),
                                FRB.RegFillMissing(K.Draw, f"{total},0", fillMode = FRB.RegFillMissingMode.BottomCover)],
                ("", "position"): [rename(N.getRemapFixName), hashRemap(first)],
                ("", "texcoord"): [rename(N.getRemapFixName), hashRemap(first)],
                ("", "other"): [rename(N.getRemapFixName), hashRemap(donor("hasOther")),
                                FRB.RegNewVals({"override_byte_stride": stride, "override_vertex_count": most}, addNewKVPs = False),
                                FRB.RegFillMissing("override_byte_stride", stride, fillMode = FRB.RegFillMissingMode.BottomCover),
                                FRB.RegFillMissing("override_vertex_count", most, fillMode = FRB.RegFillMissingMode.BottomCover)],
                # the face on Yelan's hash, its diffuse at ps-t1 and no fix call
                FACE: [rename(N.getRemapFixName), removeFixCalls, hashRemap(first, None), FRB.RegRemap({"ps-t0": [FACE_REG]})]}

    def mainEdits():
        perObj = objectEdits()
        perObj.update(carriedEdits())
        perObj.update(bufferEdits())
        return [edits(perObj)]

    # ---- the list
    decide = lambda name, inputs, into, rule: named(FRB.GraphVarApply(inputs, rule, into), name)
    steps = [
        named(FRB.IterGraphGroupEdit(snapshotGraphs), "parserGraphs"),
        fixRows,
        decide("readComponents", [], "components", readComponents),
        decide("readSlots", [], "slots", readSlots),
        decide("preferAuthored", ["slots"], "slots", preferAuthored),
        decide("gameFallback", ["components", "slots"], "fallback", gameFallback),
        decide("sizes", ["fallback"], "sized", lambda fallback: sizes(*fallback)),
        decide("components", ["sized"], "components", lambda sized: sized[0]),
        decide("borrow", ["sized"], "slots", lambda sized: borrow(sized[1])),
        decide("targets", ["components", "slots"], "merge", targets),
        decide("carried", ["slots", "merge"], "carried", carried),
        decide("watchers", [], "watchers", watched),
        decide("plan", ["merge", "watchers"], "plan", plan),
        named(onGroup0(lambda: declareDownloads() if var("plan") != "nothing" else []), "declareDownloads"),
        # a file that only watches her
        named(whenPlan("watch", watcherRemap), "watcherRemap"),
        named(whenPlan("watch", watcherEdits), "watcherEdits"),
        # a mod
        named(whenPlan("merge", texFxLayout), "texFxLayout"),
        named(whenPlan("merge", memberLightMaps), "memberLightMaps"),
        named(whenPlan("merge", slotRemap), "slotRemap"),
        named(whenPlan("merge", borrowBindings), "borrow"),
        named(whenPlan("merge", objectLightMaps), "lightMaps"),
        named(whenPlan("merge", bufferMerge), "bufferMerge"),
        named(whenPlan("merge", indices), "indices"),
        named(whenPlan("merge", mainEdits), "mainEdits"),
        # anything else: nothing written
        named(whenPlan("nothing", lambda: [FRB.GraphGroupRemove()]), "writeNothing")]

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = steps, modsToFix = [toModName])
    fixer.copyPreamble = FRB.IniComments.GIMIObjMergerPreamble
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from YelanTranquil to Yelan with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {SKIN.modTypeId}, toModTypeIds = {YELAN.modTypeId})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
