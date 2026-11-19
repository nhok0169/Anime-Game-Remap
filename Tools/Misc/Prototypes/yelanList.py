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
# And what the fix does with it, onto Yelan's one mesh -- keqingList.py's fixer (the classic merge: a GraphGroupRemap puts
# each of her slots on Yelan's object, a second slot on one object in a copy .ini), plus the one thing a skin of several
# components adds:
#
#   * which register layout each slot's section is in (a ps-t2 is the normal-map layout) -- the list's one decision
#   * her light map bands onto Yelan's, her layout onto Yelan's (no normal map), her hashes and indices
#   * THE BUFFERS MERGED (ResGroupCollect + VGMergeGroupResource): the components' buffers into one set, each component's
#     blend through its own vertex group row, every slot's index buffer offset into it -- one set per state of a merged
#     master, a slot `null` in a state an optional member (ResGroupCollect.optionalResTypes)
#   * each slot onto Yelan's object (GraphGroupRemap), the draws, NNFix before each draw, the face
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
# which .ini each slot lands in: an object's first slot the mod's own (0), each later one a copy (1, ...)
GROUP = {slot: [s for s, (o, _) in SLOT_TARGETS.items() if o == obj].index(slot) for slot, (obj, _) in SLOT_TARGETS.items()}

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
        refs = dict(var("refs") or [])                        # a linked .ini's resource the parser bound here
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
    declare.append(onGroup0(lambda: [FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                                     sectionsOf = lambda group, sec = keep(FRB.SectionText(Z3, name).keys(keys).build()): [sec])
                                     for name, keys in var("refs") or []]))

    # THE ONE DECISION: which layout each slot's section is in -- a slot binding a ps-t2 reads normal map / diffuse /
    # light map at ps-t0 / ps-t1 / ps-t2, any other diffuse / light map at ps-t0 / ps-t1 (mods of one slot disagree)
    SLOTS_ = [(c[NAME], s[SLOT]) for c in COMPONENTS for s in c[SLOTS]]
    layouts = FRB.GraphVarApply([], lambda: {slot: bool(rows(slot, "ps-t2")) for slot in SLOTS_}, "normalLayout")
    normal = lambda slot: var("normalLayout")[slot]
    diffuseReg, lightMapReg = (lambda slot: "ps-t1" if normal(slot) else "ps-t0"), (lambda slot: "ps-t2" if normal(slot) else "ps-t1")

    # 1. her light map bands onto Yelan's, gated by the diffuse beside it
    def bands(slot):
        diffuse = fileOf(next((r.value for r in rows(slot, diffuseReg(slot))), ""))
        editor = FRB.TexEditor(filters = [FRB.CppMaterialBandRemapFilter(BANDS, diffuse)], compress = COMPRESS, mipmaps = MIPMAPS)
        return FRB.ResRegCollect(srcRegs = {graph(slot): lightMapReg(slot)}, resEdits = {"lightMap": FRB.TexReplace(
            (0, slot[0], slot[1] + "RemapTexLightMap"), editor, "resourceRemapTexEdit", resSubType = "LightMap")})
    lightMaps = onGroup0(lambda: [bands(slot) for slot in SLOTS_])

    # 2. a slot read in the normal-map layout calls TexFx's normal-map variants: Yelan's plain ones
    texFx = [FRB.RegNewVals({K.Run: FRB.ReplaceIf(call, lambda val, modType, call = call: FRB.TexFxLayout.retarget(val, False) == call)})
             for call in FRB.TexFxLayout.calls(False)]
    texFxLayout = onGroup0(lambda: [edits({slot: texFx for slot in SLOTS_ if normal(slot)})])

    # 3. that layout onto Yelan's: no normal map, the diffuse at ps-t0, the light map at ps-t1
    layout = onGroup0(lambda: [edits({slot: [FRB.RegRemove({"ps-t0": None}), FRB.RegRemap(NORMAL_LAYOUT)] for slot in SLOTS_ if normal(slot)})])

    # 4. every ORFix / NNFix call of the mod goes: step 11 calls NNFix again, once before each draw
    removeFixCalls = FRB.RegRemove({K.Run: lambda _i, val: val.strip() in (K.ORFixPath, K.NNFixPath)})
    fixCallsOut = edits({obj: [removeFixCalls] for obj in SLOT_TARGETS})

    # 5. Yelan's hashes and indices, before the remap folds the components together (each component's hashes are filed
    #    under its own mod type name)
    hashRemap = lambda component, notFound = K.HashNotFound: FRB.RegAssetRemap(
        {K.Hash: (SKIN.hashes, notFound)}, toModName, SOURCE + component, fromVersion, toVersion)
    index = lambda obj: YELAN.indices.get([toModName, "", obj], toVersion, False)
    remapAssets = edits({**{slot: [hashRemap(slot[0]), FRB.RegNewVals({K.MatchFirstIndex: index(obj)})] for slot, (obj, _) in SLOT_TARGETS.items()},
                         **{(c[NAME], kind): [hashRemap(c[NAME])] for c in COMPONENTS for kind in KINDS}, FACE: [hashRemap("Body", None)]})

    # 6. each slot onto Yelan's object, as a merge does (Keqing's): the first slot of an object in the mod's own file, each
    #    later one in a copy of it (group 1, ...). Every component's buffers onto Yelan's through the Body's
    keepAll = lambda kind: [(0, "", kind, lambda name: name)]
    slotRemap = FRB.GraphGroupRemap({
        **{graph((c[NAME], kind)): keepAll(kind) if c[NAME] == "Body" else [] for c in COMPONENTS for kind in KINDS},
        **{graph(slot): [(GROUP[slot], "", obj)] for slot, (obj, _) in SLOT_TARGETS.items()},
        graph(FACE): [(0, *FACE, lambda name: name)]})

    everyGroup = lambda perObj: FRB.GraphGroupEdit([perObj], everyGroup = True)

    # 7. every section takes its remap name
    rename = lambda name: [FRB.GraphRename(lambda section: name(section, toModName))]
    renames = everyGroup({**{("", obj): rename(N.getRemapFixName) for obj in TARGET_OBJS + ["position", "texcoord", "other"]},
                     ("", "ib"): rename(N.getRemapIbName), ("", "blend"): rename(N.getRemapBlendName), FACE: rename(N.getRemapFixName)})

    # 8. THE BUFFERS MERGED, one set per state of the mod's toggles: each component's files in that state (her game file
    #    where the mod has none), each component's blend through its own vertex group row, and each of Yelan's objects'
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

    # 9. the draws: each object's index buffer drawn whole where it has no draw, her ib section's off, her blend skinning
    #    every merged vertex and her vertex limit raised to them -- the most any state of the mod merges
    vertices = lambda: max([sum(FRB.CppBufFile.linesOf(filesOf(c[NAME], "blend", K.Vb1, r.condition), BLEND_STRIDE) or c[VERTEX_COUNT]
                                for c in COMPONENTS) for r in rows(("Body", "blend"), K.Vb1)] or
                           [sum(FRB.CppBufFile.linesOf(filesOf(c[NAME], "blend", K.Vb1, None), BLEND_STRIDE) or c[VERTEX_COUNT] for c in COMPONENTS)])
    fillDraw = FRB.RegFillMissing(K.DrawIndexed, "auto", fillMode = FRB.RegFillMissingMode.BottomCover)
    fillDraw.skipWhen = (K.Handling, K.Skip)
    draws = onGroup0(lambda: [everyGroup({
        **{("", obj): [fillDraw] for obj in TARGET_OBJS}, ("", "ib"): [FRB.RegRemove({K.DrawIndexed: None})],
        ("", "blend"): [FRB.RegNewVals({K.Draw: f"{vertices()},0"}), FRB.RegFillMissing(K.Handling, K.Skip, fillMode = FRB.RegFillMissingMode.BottomCover),
                        FRB.RegFillMissing(K.Draw, f"{vertices()},0", fillMode = FRB.RegFillMissingMode.BottomCover)],
        ("", "other"): [FRB.RegNewVals({"override_byte_stride": str(POSITION_STRIDE), "override_vertex_count": str(vertices())}, addNewKVPs = False),
                        FRB.RegFillMissing("override_byte_stride", str(POSITION_STRIDE), fillMode = FRB.RegFillMissingMode.BottomCover),
                        FRB.RegFillMissing("override_vertex_count", str(vertices()), fillMode = FRB.RegFillMissingMode.BottomCover)]})])

    # 10. NNFix, once on each path before its draw
    fixCalls = everyGroup({("", obj): [FRB.RegDelimitedAdd([(K.Run, FIX_CALL)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                                      mode = FRB.RegDelimitedAddMode.PerPath)] for obj in TARGET_OBJS})

    # 11. the face: its diffuse at ps-t1, no fix call
    face = everyGroup({FACE: [removeFixCalls, FRB.RegRemap({"ps-t0": [FACE_REG]})]})

    # a file with nothing of the skin to remap, or drawing none of her slots (a recolour sibling, bound on the slots of
    # the file that draws them), is left alone
    drawsSkin = lambda: data.hasRemappableContent() and any(rows(slot, K.Hash) for slot in SLOT_TARGETS)
    writeNothing = onGroup0(lambda: [] if drawsSkin() else [FRB.GraphGroupRemove()])

    steps = [fixRows, layouts, writeNothing, *declare, lightMaps, texFxLayout, layout, fixCallsOut, remapAssets, bufferMerge, slotRemap,
             renames, draws, fixCalls, face]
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
