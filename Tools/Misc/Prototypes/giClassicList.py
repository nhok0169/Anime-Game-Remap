#
# ===== giClassicList =====
#
# The PARSER every classic-shape GI character runs (one mesh, objects told apart by ib + match_first_index), written as
# a list of the API's own edits over the character's data table -- the same list for every character, as the compiled
# classic parse rows are the same eight steps over a table each. A character's list file (amberList.py, ayakaList.py)
# gives its table (`Character`) and its own fixer list; this file holds what every one of them shares:
#
#   parser (makeParser)
#     0. sort the .ini's sections into the character's objects (the drawn ones by their ib + match_first_index, and
#        the blend / position / texcoord / ib / draw / face sections by their hash) -- less an object a linked .ini
#        that binds the buffers takes over (step 2)
#     1. read the mod's recolours of the character's textures (`hash = <her texture>` / `this = ...`), its own and, in
#        a file that draws the mesh, its linked .ini files' -- a sibling's toggle carried under a copy of its variable
#     2. adopt an object drawn from a linked .ini into the file that binds the buffers
#     3. choose which of the game's files the mod needs, one rule at a time
#     4. an object the mod has no section for gets one, referencing the game's files for it
#     5. each game file is referenced wherever the mod leaves it out
#     6. bind each recolour at the top of its object's section, a toggled one under its own `if`
#     7. a mod that is only a recolour turns the game's draw off, as a mesh mod does
#
#   fixer edits every classic fixer list starts / ends with
#     declareFiles   declare and fetch each game file the parser referenced
#     declareRefs    declare each linked file the parser bound, under its RemapRef name
#     carryToggles   write the copies of a sibling's toggles the recolours read
#

from giListAB import FRB, modTypeOf


K = FRB.IniKeywords
N = FRB.IniNamingTools

IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = [("", obj) for obj in ("ib", "blend", "position", "texcoord", "other", "face")]
OBJ, REG, ROLE, NAME, FILE, EXT, RES_KEYS, REF_KEYS, PER_SECTION = range(9)      # the columns of a character's files
BUFFER = lambda stride: [("type", "Buffer"), ("stride", str(stride))]
INDEX_BUFFER = [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")]


class Character:
    """
    A classic character's data table: its name, the objects it draws (in the order the game draws them), its buffers'
    strides, where its game files are published (GI/<folder>/<version>/<prefix><file><ext>) and, per game file a mod
    may leave out, a row (object, register, role, name, file, extension, resource keys, keys written after a reference
    to it, referenced once per section)
    """

    def __init__(self, name, drawn, files, folder, version, prefix, positionStride = 40):
        self.name, self.drawn, self.files = name, drawn, files
        self.folder, self.version, self.prefix, self.positionStride = folder, version, prefix, positionStride
        self.every = drawn + [IB, BLEND, POSITION, TEXCOORD, OTHER, FACE]
        # the hash types that name an object on their own (the drawn ones share 'ib' and differ by match_first_index)
        self.hashOnly = {"ib": IB, "blend_vb": BLEND, "position_vb": POSITION, "texcoord_vb": TEXCOORD, "draw_vb": OTHER,
                         "tex_face_diffuse": FACE}
        self.vertices = modTypeOf(name).getVertexCount(FRB.Version.parse(version.replace("_", ".")))

    def resource(self, name):
        """The resource a game file is declared as: Resource<Mod><Name>RemapDL"""
        return N.getRemapDLResourceName(self.name + name[:1].upper() + name[1:])


def standardFiles(drawn, blendStride, texcoordStride, vertices, positionStride = 40):
    """The usual game files: per drawn object its diffuse (ps-t0), light map (ps-t1) and ib; the face diffuse; the
    blend, position and texcoord buffers"""
    return [
        *[f for obj in drawn for name in [obj[1][:1].upper() + obj[1][1:]] for f in (
            (obj, "ps-t0", "diffuse", name + "Diffuse", name + "Diffuse", ".dds", [], [], True),
            (obj, "ps-t1", "lightmap", name + "LightMap", name + "LightMap", ".dds", [], [], True),
            (obj, K.Ib, "ib", name + "Ib", name, ".ib", INDEX_BUFFER, [], True))],
        (FACE, "ps-t0", "diffuse", "FaceDiffuse", "FaceDiffuse", ".dds", [], [], False),
        (BLEND, K.Vb1, "blend", K.Blend, "Blend", ".buf", BUFFER(blendStride), FRB.DownloadData.blendRefKVPs(vertices), False),
        (POSITION, K.Vb0, "position", K.Position, "Position", ".buf", BUFFER(positionStride), [], False),
        (TEXCOORD, K.Vb1, "texcoord", K.Texcoord, "Texcoord", ".buf", BUFFER(texcoordStride), [], False)]


edits = lambda perObj, **kwargs: FRB.GraphGroupEdit([perObj], **kwargs)
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, graphGroups: make() if group == 0 else [])
Z3 = FRB.Z3Context()                                                       # outlives every section a list makes
data, ini = (lambda: FRB.EditScope.parseData()), (lambda: FRB.EditScope.ini())
var = lambda name: data().variables()[name]


# ---- what an .ini says, read through the API: each section's hash key, the sections it reaches, its declared variables
TRUE, FALSE = "true", "false"                                              # a condition that always / never holds


def anyOf(rows):
    """The condition under which any of 'rows' holds: TRUE when one has none"""
    result = FALSE
    for row in rows:
        if row.condition is None:
            return TRUE
        result = row.condition if result == FALSE else (result | row.condition)
    return result


def both(a, b):
    return FALSE if FALSE in (a, b) else b if a == TRUE else a if b == TRUE else (a & b)


def either(a, b):
    return TRUE if TRUE in (a, b) else b if a == FALSE else a if b == FALSE else (a | b)


def negate(a):
    return FALSE if a == TRUE else TRUE if a == FALSE else ~a


def holds(a):
    return a == TRUE or (a != FALSE and a.isSatisfiable())


def declaredVars(templates):
    """Every variable the `[Constants]` sections of 'templates' declare, lowercased"""
    return {N.varsIn(key)[-1] for name, section in templates.items() if name.lower() == "constants"
            for part in section.parts if hasattr(part, "entries") for key, _ in part.entries() if N.varsIn(key)}




# ======================================================================================================== parser

def makeParser(iniFile, modTypeId, char):
    SOURCE, DRAWN, EVERY, FILES, RESOURCE = char.name, char.drawn, char.every, char.files, char.resource
    HASH_ONLY, POSITION_STRIDE, VERTICES = char.hashOnly, char.positionStride, char.vertices
    source = modTypeOf(SOURCE)
    version = iniFile.fromVersion
    keysOf = lambda h: [key for _, key in source.hashes.getKeys(h.strip().lower(), version, [SOURCE, None])]
    textureKeysOf = lambda h: [key for _, key in source.hashes.getKeys(h.strip().lower(), None, [SOURCE, None]) if key.startswith("tex_")]
    hashed = lambda f: [(name, s) for name, s in f.getIfTemplates().items() if s.firstVal(K.Hash) is not None]
    # a file draws Amber's mesh when one of her buffer / ib sections binds one
    drawsMesh = lambda f: any(not key.startswith("tex_") and any(N.boundResource(s.firstVal(reg)) for reg in (K.Ib, K.Vb0, K.Vb1))
                              for name, s in hashed(f) for key in keysOf(s.firstVal(K.Hash)))
    # a file binds her buffers when her position section binds vb0
    bindsPosition = lambda f: any(key == "position_vb" and FRB.GraphCollect.rowsOf(f.sectionGraph(name), K.Vb0)
                                  for name, s in hashed(f) for key in keysOf(s.firstVal(K.Hash)))
    linked = lambda: ini().linkedInis()

    # the hash and match_first_index an object's section carries, and the first section of a file carrying them
    identity = lambda obj: dict(classifier.identityOf(obj, SOURCE))
    sectionWith = lambda templates, ident: next((name for name, s in templates.items()
                                                 if s.firstVal(K.Hash) is not None and s.firstVal(K.MatchFirstIndex) is not None
                                                 and s.firstVal(K.Hash).strip().lower() == ident.get(K.Hash, "").lower()
                                                 and s.firstVal(K.MatchFirstIndex).strip() == ident.get(K.MatchFirstIndex)), "")
    # a sibling's section can move into another file when none of the sections it reaches is named there too
    adoptable = lambda sibling, root, own: (lambda reached: bool(reached) and not any(n in own for n in reached))(
        list(sibling.sectionGraph(root).sections.keys()))

    downloads = iniFile.downloadMode != FRB.DownloadMode.Disabled

    # ---- 0. classify (an object a linked .ini that binds the buffers takes over is not this file's) ----
    classifier = FRB.GIMISectionClassifier(HASH_ONLY, source.hashes, {"ib": {obj: obj for obj in DRAWN}}, source.indices,
                                           version, hashNonVersionVals = [SOURCE, None])
    givenAway = []

    def giveAway():
        if iniFile.file is None or bindsPosition(iniFile):
            return []
        own = FRB.IniFile(iniFile.file).getIfTemplates()
        objs = []
        for sibling in iniFile.linkedInis():
            theirs = sibling.getIfTemplates()
            if not bindsPosition(sibling):
                continue
            for obj in DRAWN:
                ident, root = identity(obj), ""
                if K.Hash in ident and K.MatchFirstIndex in ident and not sectionWith(theirs, ident):
                    root = sectionWith(own, ident)
                if root and adoptable(FRB.IniFile(iniFile.file), root, theirs) and obj not in objs:
                    objs.append(obj)
        return objs

    def classify(*args):
        if not givenAway:
            givenAway.append(giveAway())
        return [obj for obj in classifier(*args) if tuple(obj) not in givenAway[0]]

    # what the mod writes for each object (collected after the adoptions, so an adopted object has its rows)
    rows = lambda obj: [row for row in data().collected(FRB.IniParseRows.Objs) if tuple(row.graphId[1:]) == obj]
    hasSection = lambda obj: bool(rows(obj))
    rowsOf = lambda obj, key, accept = (lambda value: True): [r for r in rows(obj) if r.key.strip().lower() == key and accept(r.value.strip().lower())]
    rootOf = lambda obj: rows(obj)[0].section if rows(obj) else ""
    adopted = lambda: [obj for obj, _, _ in var("adoptions")]

    # ---- 1. the recolours: (object, register, resource, condition), and whether one needs Amber's own model ----
    def readRecolours():
        own = ini().getIfTemplates()
        ownVars = declaredVars(own)
        bindings, refs, carried, carriedSections, carriedNames = {}, {}, {}, [], set()
        needsModel, ownOverrides = False, False

        def addOverrides(f, resourceOf, isOwn):
            nonlocal needsModel, ownOverrides
            templates = f.getIfTemplates()
            renames = {}
            for textureHash, row in FRB.GIMIParser.textureOverrides(f):
                targets = [(f_[OBJ], f_[REG]) for key in textureKeysOf(textureHash) for f_ in FILES
                           if "tex_" + f_[OBJ][1] + "_" + f_[ROLE] == key and f_[ROLE] != "ib"]
                resource = resourceOf(row.value) if targets else ""
                if not resource:
                    continue
                if isOwn:
                    ownOverrides = True
                    needsModel = needsModel or (any(obj != FACE for obj, _ in targets) and FRB.GlobalIniClassifiers.claims(textureHash) <= 1)
                condition = ""
                if row.guards:
                    condition = FRB.IfPredPart.getIfPredStr(row.condition) if row.condition is not None else None
                    if condition is None:
                        continue
                if not isOwn and condition:
                    condition = carryCondition(templates, condition, renames)
                for target in targets:
                    bindings.setdefault(target, (resource, condition))
            if not isOwn:
                carrySections(templates, renames)

        # a sibling's condition, reading this file's copies of its toggled variables -- "" (always) when one cannot be read
        def carryCondition(templates, condition, renames):
            siblingVars, mine = declaredVars(templates), {}
            for v in N.varsIn(condition):
                if v in siblingVars and keySets(templates, v):
                    mine[v] = v + K.RemapRef
                elif v not in ownVars:
                    return ""
            renames.update(mine)
            carried.update(mine)
            return N.renameVars(condition, mine)

        keySets = lambda templates, v: any(name.lower().startswith("key") and key.strip().lower() == "$" + v
                                           for name, s in templates.items() for part in s.parts if hasattr(part, "entries")
                                           for key, _ in part.entries())

        # the copies of a sibling's toggles: a [Constants] declaring each copy, and each key section setting one
        def carrySections(templates, renames):
            if not renames:
                return
            visible = ownVars | {v.lower() for v in carried.values()}
            constants = [(N.renameVars(key.strip(), renames), value.strip()) for name, s in templates.items() if name.lower() == "constants"
                         for part in s.parts if hasattr(part, "entries") for key, value in part.entries()
                         if N.varsIn(key) and N.varsIn(key)[-1] in renames and ("$" + N.varsIn(key)[-1]) not in carriedNames
                         and not carriedNames.add("$" + N.varsIn(key)[-1])]
            if constants:
                carriedSections.append(("Constants", constants))
            for name, s in templates.items():
                if not name.lower().startswith("key"):
                    continue
                body, sets = [], False
                for part in s.parts:
                    for key, value in (part.entries() if hasattr(part, "entries") else []):
                        key = key.strip()
                        if key.startswith("$"):
                            if key[1:].lower() in renames:
                                body.append(("$" + renames[key[1:].lower()], value.strip()))
                                sets = True
                        elif key.lower() == "condition":
                            cond = N.renameVars(value, renames)
                            if all(v in visible for v in N.varsIn(cond)):
                                body.append((key, cond.strip()))
                        else:
                            body.append((key, value.strip()))
                copyName = name + K.RemapRef
                if sets and copyName.lower() not in carriedNames:
                    carriedNames.add(copyName.lower())
                    carriedSections.append((copyName, body))

        addOverrides(ini(), lambda resource: resource, True)
        if drawsMesh(ini()):
            for sibling in linked():
                theirs = sibling.getIfTemplates()

                def resourceOf(resource, theirs = theirs):
                    s = theirs.get(resource)
                    file = s.firstVal(K.Filename) if s is not None else None
                    if file is None or not file.strip():
                        return ""
                    refs[resource + K.RemapRef] = file.strip()
                    return resource + K.RemapRef
                addOverrides(sibling, resourceOf, False)

        plain = sorted((obj, reg, res, cond) for (obj, reg), (res, cond) in bindings.items() if not cond)
        toggled = sorted((obj, reg, res, cond) for (obj, reg), (res, cond) in bindings.items() if cond)
        data().variables()["siblingRefs"] = refs
        data().variables()["carried"] = carriedSections
        data().variables()["needsModel"] = needsModel
        data().variables()["ownOverrides"] = ownOverrides
        return plain + toggled

    # ---- 2. the adoptions: each drawn object this file (which binds the buffers) has no section for and a linked .ini
    #         does -- its sections copied in, each resource they name declared again here as <name>RemapRef
    def readAdoptions():
        if not bindsPosition(ini()):
            return []
        own, taken, adoptions = ini().getIfTemplates(), set(), []
        for obj in DRAWN:
            ident = identity(obj)
            if K.Hash not in ident or K.MatchFirstIndex not in ident or sectionWith(own, ident):
                continue
            for sibling in linked():
                root = sectionWith(sibling.getIfTemplates(), ident)
                if not root or sibling.file is None or not adoptable(sibling, root, own):
                    continue
                reached = list(sibling.sectionGraph(root).sections.keys())
                if any(n in taken for n in reached):
                    continue
                taken.update(reached)
                adoptions.append((obj, root, sibling))
                break
        return adoptions

    def adopt():
        result, adoptedRefs = [], {}
        for obj, root, sibling in var("adoptions"):
            theirs = sibling.getIfTemplates()
            resourceOf = lambda field, theirs = theirs: (lambda n: n if n in theirs and theirs[n].firstVal(K.Filename) is not None else "")(
                N.removeRefPrefix(field))
            reached = sibling.sectionGraph(root).sections
            copies = [s.deepcopy() for name, s in theirs.items() if name in reached]
            keys = set()
            for copy in copies:
                for part in copy.parts:
                    for key, value in (part.entries() if hasattr(part, "entries") else []):
                        for field in FRB.ListValue(value).fields:
                            resource = resourceOf(field)
                            if resource:
                                keys.add(key)
                                adoptedRefs.setdefault(resource + K.RemapRef, [(k, v.strip()) for p in theirs[resource].parts
                                                                               if hasattr(p, "entries") for k, v in p.entries()])

            def renamed(old, _modType, resourceOf = resourceOf):
                value = FRB.ListValue(old)
                for i in range(value.size()):
                    field = value.at(i)
                    resource = resourceOf(field)
                    if resource:
                        value.set(i, field[:len(field) - len(resource)] + resource + K.RemapRef)
                return value.str()
            result += [FRB.GraphCreate((0, *obj), z3 = Z3, sectionsOf = lambda group, copies = copies: copies if group == 0 else []),
                       edits({obj: [FRB.RegNewVals({key: FRB.FromOldVal(renamed) for key in keys})]})]
        data().variables()["adoptedRefs"] = adoptedRefs
        return result

    # ---- 3. which game files this mod needs, one rule at a time ----
    BINDING_KEYS = {K.Vb0, K.Vb1, "vb2", K.Ib, K.DrawIndexed, "draw", "ps-t0", "ps-t1", "ps-t2", "ps-t3"}
    bindsSomething = lambda: any(r.key.strip().lower() in BINDING_KEYS for obj in EVERY if obj != FACE and obj not in adopted()
                                 for r in rows(obj))
    everyFile = lambda: list(FILES)

    # a texture a plain recolour replaces is never referenced: the recolour is bound in its place
    notRecoloured = lambda files, recolours: [f for f in files if (f[OBJ], f[REG]) not in
                                              {(obj, reg) for obj, reg, _, cond in recolours if not cond}]

    # an object the mod does not draw gets nothing: it skips the game's draw and writes no section for the object, so the
    # game's index buffer over the mod's vertices would be shards
    skipsGameDraw = lambda: bool(rowsOf(IB, K.Handling, lambda v: v == K.Skip))
    notUndrawn = lambda files: files if not bindsSomething() else [
        f for f in files if not (f[OBJ] in DRAWN and not hasSection(f[OBJ]) and hasSection(POSITION) and hasSection(IB) and skipsGameDraw())]

    # a file whose buffers a linked .ini binds keeps only its own objects: none of the model's files
    siblingBinds = lambda: any(bindsPosition(s) for s in linked())
    notSiblingSupplied = lambda files: files if not bindsSomething() or hasSection(POSITION) or not siblingBinds() else [
        f for f in files if f[OBJ] not in (BLEND, POSITION, TEXCOORD) and not (f[OBJ] in DRAWN and not hasSection(f[OBJ]))]

    # an object's downloaded ib only where some state of the mod draws without its own:
    #   drawn without the mod's ib  =  !ib && (draws || (vb0 && !skip));   not drawn in any state: none of its files
    def notUnneeded(files):
        if not bindsSomething() or not hasSection(POSITION):
            return files
        vb0 = anyOf(rowsOf(POSITION, K.Vb0))
        sharedDraws = either(anyOf(rowsOf(IB, K.DrawIndexed)), anyOf(rowsOf(IB, "draw")))
        sharedSkip = anyOf(rowsOf(IB, K.Handling, lambda v: v == K.Skip))
        drop = set()
        for obj in DRAWN:
            if not any(f[OBJ] == obj for f in files) or not hasSection(obj):
                continue
            ib = anyOf(rowsOf(obj, K.Ib))
            draws = either(sharedDraws, either(anyOf(rowsOf(obj, K.DrawIndexed)), anyOf(rowsOf(obj, "draw"))))
            gameDraws = both(vb0, negate(either(sharedSkip, anyOf(rowsOf(obj, K.Handling, lambda v: v == K.Skip)))))
            if not holds(either(ib, either(draws, gameDraws))):
                drop |= {(obj, f[REG]) for f in files if f[OBJ] == obj}
            elif not holds(both(negate(ib), either(draws, gameDraws))):
                drop.add((obj, K.Ib))
        return [f for f in files if (f[OBJ], f[REG]) not in drop]

    # a file with nothing of Amber's model to remap gets nothing (it overrides icons, watches a hash, recolours a texture
    # AmberCN draws too, or recolours a mesh a linked .ini draws) -- otherwise a file that only recolours her draws
    # her whole model from the game's files
    nothingToRemap = lambda: not bindsSomething() and (not var("needsModel") or (var("ownOverrides") and any(drawsMesh(s) for s in linked())))
    noFiles = lambda files: [] if nothingToRemap() else files
    noRecolours = lambda recolours: [] if nothingToRemap() else recolours
    noCarried = lambda carried: [] if nothingToRemap() else carried
    recolourOnly = lambda: not bindsSomething() and not nothingToRemap()

    # ---- 4. an object the mod has no section for: one carrying what matches its draw (its identity) and the
    #         references to its files -- the first after the identity, each later per-section one to the front,
    #         each later per-part one after the rest with its own keys
    def invented(obj):
        lines = []
        for i, f in enumerate([f for f in var("files") if f[OBJ] == obj]):
            if i == 0:
                lines = list(classifier.identityOf(obj, SOURCE)) + [(f[REG], RESOURCE(f[NAME]))]
            elif f[PER_SECTION]:
                lines.insert(0, (f[REG], RESOURCE(f[NAME])))
            else:
                lines += [(f[REG], RESOURCE(f[NAME]))] + list(f[REF_KEYS])
        return lines

    invent = [FRB.GraphCreate((0, *obj), z3 = Z3, sectionsOf = lambda group, obj = obj: [
                 FRB.SectionText(Z3, N.getTextureOverrideRemapFix(obj[0], obj[1], SOURCE)).keys(invented(obj)).build()]
                 if group == 0 and not hasSection(obj) and invented(obj) else [])
              for obj in EVERY]

    # ---- 5. each game file, referenced where the mod leaves it out: once at the top of each section that does not
    #         bind its register (a texture, an index buffer), or on every part that lacks it (a buffer, with its keys)
    def fill(f):
        mode = FRB.RegFillMissingMode.TopdownCover if f[PER_SECTION] else FRB.RegFillMissingMode.FillMissing
        edit = FRB.RegFillMissing(f[REG], [(f[REG], RESOURCE(f[NAME]))] + ([] if f[PER_SECTION] else list(f[REF_KEYS])), mode, True)
        edit.coverOnlyUncovered = f[PER_SECTION]
        edit.everyMissingPart = not f[PER_SECTION]
        return edit

    fills = onGroup0(lambda: [edits({obj: [fill(f) for f in var("files") if f[OBJ] == obj] for obj in EVERY if hasSection(obj)})])

    # ---- 6. each recolour bound at the top of its object's entry section, where a download is bound too: a plain one as
    #         it is; a toggled one in place of the object's download for its register -- the download first, then the
    #         recolour under the override's own `if`
    onRoot = lambda obj: (lambda name, section, root = rootOf(obj): name == root)
    top = lambda obj, text: FRB.RegIfTemplateAdd(text.build(), FRB.RegIfTemplateAdd.Position.Top, sectionFilter = onRoot(obj))
    # the download the fills referenced for (object, register) -- none when downloads are off
    downloadOf = lambda obj, reg: next((RESOURCE(f[NAME]) for f in var("files") if f[OBJ] == obj and f[REG] == reg), None) if downloads else None
    toggledBound = lambda: [(obj, reg, res, cond) for obj, reg, res, cond in var("recolours")
                            if cond and rootOf(obj) and downloadOf(obj, reg) is not None]

    def bindPlain():
        byObj = {}
        for obj, reg, resource, condition in var("recolours"):
            if not condition and rootOf(obj):
                byObj.setdefault(obj, []).append((reg, resource))
        return [edits({obj: [top(obj, FRB.SectionText(Z3, rootOf(obj)).keys(lines))] for obj, lines in byObj.items()})]

    def bindToggled():
        perObj = {}
        for obj, reg, resource, condition in toggledBound():
            perObj.setdefault(obj, []).append((reg, resource, condition, downloadOf(obj, reg)))
        result = {}
        for obj, binds in perObj.items():
            text = FRB.SectionText(Z3, rootOf(obj)).keys([(reg, download) for reg, _, _, download in binds])
            for condition in dict.fromkeys(c for _, _, c, _ in binds):
                text = text.open(condition).keys([(reg, res) for reg, res, c, _ in binds if c == condition]).close()
            result[obj] = [FRB.RegRemove({reg: (lambda _i, val, d = download: val.strip() == d) for reg, _, _, download in binds}),
                           top(obj, text)]
        return [edits(result)]

    # the linked .ini files' resources this file binds, for the fixer to declare (the adopted ones with every key they had)
    def declaredRefs():
        bound = {res for _, _, res, cond in var("recolours") if not cond} | {res for _, _, res, _ in toggledBound()}
        adoptedRefs = var("adoptedRefs")
        refs = []
        for name, file in sorted({**var("siblingRefs"), **{n: next((v for k, v in kvps if k == K.Filename), "")
                                                            for n, kvps in adoptedRefs.items()}}.items()):
            if name not in bound and name not in adoptedRefs:
                continue
            existing = ini().getSection(name)
            kvps = ([(k, v) for p in existing.parts if hasattr(p, "entries") for k, v in p.entries()] if existing is not None
                    else adoptedRefs.get(name, [(K.Filename, file)]))
            refs.append((name, kvps))
        return refs

    # ---- 7. a recolour has none of the sections that turn the game's draw off: its ib skipped, its vertex limit raised
    recolourDraw = [FRB.GraphCreate((0, *obj), z3 = Z3, sectionsOf = lambda group, obj = obj, suffix = suffix, extra = extra: [
                        FRB.SectionText(Z3, "TextureOverride" + SOURCE + suffix).keys(list(classifier.identityOf(obj, SOURCE)) + extra).build()]
                        if group == 0 and recolourOnly() and not hasSection(obj) and classifier.identityOf(obj, SOURCE) else [])
                    for obj, suffix, extra in ((IB, "IB", [(K.Handling, K.Skip)]),
                                               (OTHER, "VertexLimitRaise", [("override_byte_stride", str(POSITION_STRIDE)),
                                                                            ("override_vertex_count", str(VERTICES))]))]

    commandEdits = [
        FRB.GraphVarApply([], readRecolours, "recolours"),
        FRB.GraphVarApply([], readAdoptions, "adoptions"),
        onGroup0(adopt),
        FRB.GraphCollect({(0, *obj): lambda key: True for obj in EVERY}, name = FRB.IniParseRows.Objs, withConditions = True),
        FRB.GraphVarApply([], everyFile, "files"),
        FRB.GraphVarApply(["files", "recolours"], notRecoloured, "files"),
        FRB.GraphVarApply(["files"], notUndrawn, "files"),
        FRB.GraphVarApply(["files"], notSiblingSupplied, "files"),
        FRB.GraphVarApply(["files"], notUnneeded, "files"),
        FRB.GraphVarApply(["files"], noFiles, "files"),
        FRB.GraphVarApply(["recolours"], noRecolours, "recolours"),
        FRB.GraphVarApply(["carried"], noCarried, "carried"),
        *(invent + [fills] if downloads else []),
        onGroup0(bindPlain),
        onGroup0(bindToggled),
        FRB.GraphVarApply([], declaredRefs, "refs"),
        *recolourDraw]

    return FRB.GIMIParser(iniFile, modObjs = EVERY, objTargetFuncs = [classify], disjointModObjs = False,
                          modTypeId = modTypeId, commandEdits = commandEdits)


# ========================================================================================================= fixer edits

def declareFiles(char):
    """One edit per game file: where the parser referenced it, its resource section declared and the file fetched"""
    return [FRB.ResRegCollect(
                srcRegs = {(0, *obj): reg},
                resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, name), {
                    char.resource(name): FRB.FileDownloadCreate.File(
                        resourceKVPs, FRB.DownloadTools.fixedFileName(char.prefix, file, ext),
                        FRB.DownloadTools.url("GI", char.folder, char.version, char.prefix, file, ext))})},
                resPredicates = {(0, *obj): lambda reg_, value, d, name = name: value.strip() == char.resource(name)})
            for (obj, reg, _role, name, file, ext, resourceKVPs, _k, _p) in char.files]


sectionOf = lambda name, kvps: FRB.SectionText(Z3, name).keys(kvps).build()

# each linked .ini's file the parser bound, declared here under its RemapRef name
declareRefs = lambda: onGroup0(lambda: [FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                                        sectionsOf = lambda group, name = name, kvps = kvps: [sectionOf(name, kvps)])
                                        for name, kvps in var("refs")])

# the copies of a sibling's toggles the recolours read, in every .ini the fix writes
carryToggles = lambda: onGroup0(lambda: [FRB.GraphCreate((0, "", "carriedRemap" + str(i)), z3 = Z3,
                                                         sectionsOf = lambda group, name = name, kvps = kvps: [sectionOf(name, kvps)])
                                         for i, (name, kvps) in enumerate(var("carried"))])
