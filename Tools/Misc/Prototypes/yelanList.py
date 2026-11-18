#
# ===== yelanList =====
#
# YelanTranquil -> Yelan's PARSER from the API alone, every edit written out here -- the same list
# GIMIComponentParser.parser runs over the skin's table (yelanTable.py is that, through the convenience class). The fixer
# is the compiled one (makeGIMIMergeFixer's row), which reads what this parser files: the records of GIMISteps
# (DownloadsVar, RefsVar, RecoloursVar, AdoptedVar) and IniParseData.hasRemappableContent / isUndrawn. What the parse
# needs, for a mod of the skin:
#
#   * classify each section: one classifier per component (each files its hashes under its own mod type name), a drawn
#     slot by the component's ib hash and the slot's match_first_index
#   * the mod's recolours by texture hash bound on the slots that draw them, and the slots a linked .ini draws adopted
#   * a file with nothing of the skin to remap, or whose buffers a linked .ini binds, left alone
#   * the skin's game files referenced where the mod leaves them out -- none for a slot it leaves undrawn
#
#   py -3 yelanList.py <mod folder>          fixes the folder with this parser and the compiled fixer
#   (Tools/Misc/Diagnostics/listAB.py compares it with the compiled fix)
#

import sys

import FixRaidenBoss2 as FRB


K, N, G = FRB.IniKeywords, FRB.IniNamingTools, FRB.GIMISteps
SOURCE, TARGET = "YelanTranquil", "Yelan"
FRB.CppGlobalModTypes.registerAll()
SKIN = next(modType for modType in FRB.CppGlobalModTypes.all() if modType.name == SOURCE)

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

# the skin's objects: per component its slots and its buffers, then the face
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
record = lambda f: G.Download(obj = f[OBJ], reg = f[REG], name = f[FNAME], resource = RESOURCE(f[FNAME]), keys = f[RES_KEYS],
                              file = FRB.DownloadTools.fixedFileName(PREFIX, f[FILE], f[EXT]),
                              url = FRB.DownloadTools.url("GI", FOLDER, VERSION, PREFIX, f[FILE], f[EXT]))

Z3 = FRB.Z3Context()                                                  # outlives every section a list makes
edits = lambda perObj: FRB.GraphGroupEdit([perObj])
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, groups: make() if group == 0 else [])
BINDING_KEYS = (K.Vb0, K.Vb1, "vb2", K.Ib, K.DrawIndexed, "draw", "ps-t0", "ps-t1", "ps-t2", "ps-t3")


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    version = iniFile.fromVersion
    variables = lambda: parser.parseData.variables()
    var = lambda name: variables()[name] if name in variables() else None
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
        variables()[FRB.GIMIComponentParser.OwnOverridesVar] = bool(overrides)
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
                        recolours.append(G.Recolour(obj = (c[NAME], s[SLOT]), reg = reg, resource = overrides[f"{source};{role}"]))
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
                            adoptions.append(G.Adoption(obj = s[SLOT], root = root, sibling = sibling.file, component = c[NAME]))
                ownSlots.add(key)
        return adoptions

    def adopt():
        adoptedRefs.clear()
        made = []
        for adoption in var(G.AdoptedVar) or []:
            sibling = next(s for s in iniFile.linkedInis() if s.file == adoption.sibling)
            copied, resources = sibling.copyGraph(adoption.root)
            for name, keys in resources:
                adoptedRefs[name] = keys
                siblingRefs.update({name: value for key, value in keys if key == K.Filename})
            copies = [section for _, section in copied]
            kept.append(copies)
            made.append(FRB.GraphCreate(graph((adoption.component, adoption.obj)), z3 = Z3,
                                        sectionsOf = lambda group, copies = copies: copies if group == 0 else []))
        return made

    # ---- which of her game files the mod needs, one rule at a time
    def notRecoloured(files, recolours):
        bound = {(tuple(r.obj), r.reg) for r in recolours or []}
        return [f for f in files if (f[OBJ], f[REG]) not in bound]

    def targetsBindSomething():
        return any(tuple(r.graphId[1:]) != FACE and r.key.strip().lower() in BINDING_KEYS for r in allRows())

    def siblingDrawsRecolouredMesh():
        return not targetsBindSomething() and var(FRB.GIMIComponentParser.OwnOverridesVar) \
            and any(drawsMesh(s) for s in iniFile.linkedInis())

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
        for recolour in var(G.RecoloursVar) or []:
            bindings.setdefault(tuple(recolour.obj), []).append((recolour.reg, recolour.resource))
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
        bound = {r.resource for r in var(G.RecoloursVar) or []}
        refs = []
        for name in sorted(siblingRefs):
            if name not in bound and name not in adoptedRefs:
                continue
            if name in iniFile.getSectionNames():
                keys = [kvp for part in iniFile.getSection(name).parts if isinstance(part, FRB.IfContentPart) for kvp in part.entries()]
            else:
                keys = adoptedRefs.get(name, [(K.Filename, siblingRefs[name])])
            refs.append(G.Ref(name = name, keys = list(keys)))
        return refs

    # ---- A MOD WITH NO COMPONENT-LEVEL ib OR VertexLimitRaise SECTION STILL NEEDS THEM: invented for the first
    #      component the mod gives a slot, when no component has one and the file has something to remap
    def componentSection(kind, suffix, extra):
        if not var(FRB.GIMIComponentParser.RemappableVar):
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
        for f in var(FRB.GIMIComponentParser.FilesVar) or []:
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
        invented = {tuple(d.obj) for d in var("invented") or []}
        perObj = {}
        for f in var(FRB.GIMIComponentParser.FilesVar) or []:
            if f[OBJ] not in invented and rows(f[OBJ]):
                perObj.setdefault(f[OBJ], []).append(fill(f))
        kept.append(perObj)
        return [edits(perObj)]

    # one record per object and register, even where several name one resource (a slot borrowing its donor's
    # textures names the donor slot's own download): only the objects that reference it declare it
    def downloads(files, invented):
        made_ = {tuple(d.obj) for d in invented or []}
        return [record(f) for f in files or [] if f[OBJ] not in made_] + list(invented or [])

    # ---- the list
    P = FRB.GIMIComponentParser
    decide = lambda name, inputs, into, rule: named(FRB.GraphVarApply(inputs, rule, into), name)
    collect = FRB.GraphCollect({graph(obj): lambda key: True for obj in OBJS}, name = FRB.IniParseRows.Objs, withConditions = True)
    steps = [
        decide("readRecolours", [], G.RecoloursVar, readRecolours),
        decide("readAdoptions", [], G.AdoptedVar, readAdoptions),
        named(onGroup0(adopt), "adopt"),
        collect,                                          # named IniParseRows.Objs: the variable its rows are filed in
        decide("everyFile", [], P.FilesVar, lambda: list(FILES)),
        decide("notRecoloured", [P.FilesVar, G.RecoloursVar], P.FilesVar, notRecoloured),
        decide("noRecolours", [G.RecoloursVar], G.RecoloursVar, lambda r: [] if siblingDrawsRecolouredMesh() else r),
        decide("remappable", [G.RecoloursVar], P.RemappableVar, remappable),
        decide("noFiles", [P.FilesVar, P.RemappableVar], P.FilesVar, lambda files, ok: files if ok else []),
        decide("notUndrawn", [P.FilesVar, P.RemappableVar], P.FilesVar, notUndrawn)]
    if iniFile.downloadMode != FRB.DownloadMode.Disabled:
        steps += [named(onGroup0(invent), "invent"), named(onGroup0(fills), "fill"),
                  decide("downloads", [P.FilesVar, "invented"], G.DownloadsVar, downloads)]
    # after the files are referenced: the recolours above the downloads, an invented section's too, and the component
    # sections owned by the first component with a slot section, invented ones included
    steps += [
        named(onGroup0(bindRecolours), "bindRecolours"),
        decide("declareRefs", [], G.RefsVar, declareRefs),
        named(onGroup0(lambda: componentSection("ib", "IB", [(K.Handling, "skip")])), "skipGameDraw"),
        named(onGroup0(lambda: componentSection("other", "VertexLimitRaise", [])), "raiseVertexLimit")]

    parser = FRB.GIMIParser(iniFile, modObjs = OBJS, objTargetFuncs = [classify], disjointModObjs = False,
                            modTypeId = modTypeId, commandEdits = steps)
    return parser


def named(step, name):
    step.name = name
    return step


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from YelanTranquil to Yelan with this parser and the compiled fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {SKIN.modTypeId}, toModTypeIds = {FRB.ModTypeId.Yelan})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
