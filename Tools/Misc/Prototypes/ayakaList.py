#
# ===== ayakaList =====
#
# Ayaka -> AyakaSpringbloom at GI 6.1, from the API alone: a PARSER that only classifies, and a FIXER that is one list of
# the API's own edits -- the list first READS the mod, then FIXES it. The acceptance test of the GI refactor: it uses
# nothing but FixRaidenBoss2, so whatever it does, an API user can do.
#
#   py -3 ayakaList.py <mod folder>          fixes the folder with this list
#   (Tools/Misc/Diagnostics/listAB.py compares it with the compiled fix)
#
# The parser sorts the .ini's sections into Ayaka's objects by their hashes: her drawn objects by ib + match_first_index,
# her buffers, shared draw and face by a hash of their own. Nothing else.
#
# The fixer, in the order its list runs:
#
#   read
#     1. the recolours: each `this =` override of one of Ayaka's textures, its own and a linked .ini's
#     2. the adoptions: an object a linked .ini draws, which this file (it binds the buffers) takes in -- then what
#        the mod writes for each object is collected
#     3. which of Ayaka's game files the mod needs, one rule at a time
#     4. a section for an object the mod has none for, referencing its game files
#     5. each game file referenced where the mod leaves it out
#     6. each recolour bound at the top of its object's section, a toggled one in place of its download
#     7. a mod that only recolours turns the game's draw off, as a mesh mod does
#   fix
#     8. declare and fetch each game file referenced, and each linked file a recolour binds
#     9. remap the blend buffer onto AyakaSpringbloom's vertex groups
#    10. edit three textures: the head's diffuse nearly transparent, the body's light map brighter, the dress's
#        diffuse opaque
#    11. point each object's match_first_index at AyakaSpringbloom's
#    12. drop the registers the skin does not read, and the mod's own ORFix / NNFix calls
#    13. move each texture up to the register the skin reads it from
#    14. rename every copied section to its remap name
#    15. move the shared drawindexed off the ib section and onto each drawn object
#    16. call ORFix (head, body) or NNFix (dress) before each draw
#    17. point every hash at AyakaSpringbloom's
#    18. swap the face's diffuse and light map registers (GI 6.x reads them the other way round)
#    19. give the head and body the flat normal map the skin reads on ps-t0
#    20. write the copies of a sibling's toggles the recolours read
#

import sys

import FixRaidenBoss2 as FRB


K, N = FRB.IniKeywords, FRB.IniNamingTools
SOURCE, TARGET = "Ayaka", "AyakaSpringBloom"
FRB.CppGlobalModTypes.registerAll()
AYAKA = next(modType for modType in FRB.CppGlobalModTypes.all() if modType.name == SOURCE)

HEAD, BODY, DRESS = DRAWN = [("", "head"), ("", "body"), ("", "dress")]      # the objects she draws, in draw order
IB, BLEND, POSITION, TEXCOORD, OTHER, FACE = [("", obj) for obj in ("ib", "blend", "position", "texcoord", "other", "face")]
EVERY = DRAWN + [IB, BLEND, POSITION, TEXCOORD, OTHER, FACE]

# the hash types that name an object on their own (the drawn objects share 'ib' and differ by match_first_index)
HASH_OBJECTS = {"ib": IB, "blend_vb": BLEND, "position_vb": POSITION, "texcoord_vb": TEXCOORD, "draw_vb": OTHER,
                "tex_face_diffuse": FACE}

# Ayaka's game files a mod may leave out, published under GI/Ayaka/4_0: (object, register, the texture's hash type,
# what the .ini calls it, file, extension, its resource's keys, keys written after a reference to it, referenced once
# per section)
OBJ, REG, TEX, NAME, FILE, EXT, RES_KEYS, REF_KEYS, PER_SECTION = range(9)
BUFFER = lambda stride: [("type", "Buffer"), ("stride", str(stride))]
VERTICES = AYAKA.getVertexCount(FRB.Version.parse("4.0"))
FILES = [
    *[f for obj in DRAWN for name in [obj[1].capitalize()] for f in (
        (obj, "ps-t0", "tex_" + obj[1] + "_diffuse", name + "Diffuse", name + "Diffuse", ".dds", [], [], True),
        (obj, "ps-t1", "tex_" + obj[1] + "_lightmap", name + "LightMap", name + "LightMap", ".dds", [], [], True),
        (obj, K.Ib, None, name + "Ib", name, ".ib", [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")], [], True))],
    (FACE, "ps-t0", "tex_face_diffuse", "FaceDiffuse", "FaceDiffuse", ".dds", [], [], False),
    (BLEND, K.Vb1, None, K.Blend, "Blend", ".buf", BUFFER(32), FRB.DownloadData.blendRefKVPs(VERTICES), False),
    (POSITION, K.Vb0, None, K.Position, "Position", ".buf", BUFFER(40), [], False),
    (TEXCOORD, K.Vb1, None, K.Texcoord, "Texcoord", ".buf", BUFFER(20), [], False)]
RESOURCE = lambda name: N.getRemapDLResourceName(SOURCE + name)       # Resource<Mod><Name>RemapDL
POSITION_STRIDE = 40
GAMMA = 1 / 2.2                                                       # the gamma an edited texture is saved with


def classifierOf(version):
    """Ayaka's classifier: the default one built from the hash and index tables, narrowed to her objects -- the
    default names every character's hash types, and a texture override is read as a recolour, not an object"""
    classifier = FRB.GIMISectionClassifier.buildDefaultClassifier(AYAKA, version)
    classifier.hashNonVersionVals = [SOURCE, None]
    classifier.hashKeyOnlyToModObj = HASH_OBJECTS
    classifier.indexKeyToModObj = {"ib": {obj: obj for obj in DRAWN}}
    return classifier


# ---- reading an .ini through the API
Z3 = FRB.Z3Context()                                                  # outlives every section a list makes
ini = lambda: FRB.EditScope.ini()
var = lambda name: FRB.EditScope.parseData().variables()[name]
onGroup0 = lambda make: FRB.IterGraphGroupEdit(lambda group, graphGroups: make() if group == 0 else [])
edits = lambda perObj, **kwargs: FRB.GraphGroupEdit([perObj], **kwargs)
TRUE, FALSE = "true", "false"                                         # a condition that always / never holds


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


keysOf = lambda h, version: [key for _, key in AYAKA.hashes.getKeys(h.strip().lower(), version, [SOURCE, None])]
textureKeysOf = lambda h: [key for _, key in AYAKA.hashes.getKeys(h.strip().lower(), None, [SOURCE, None]) if key.startswith("tex_")]
hashed = lambda f: [(name, s) for name, s in f.getIfTemplates().items() if s.firstVal(K.Hash) is not None]
# a file draws Ayaka's mesh when one of her buffer / ib sections binds one; it binds her buffers when her position
# section binds vb0
drawsMesh = lambda f: any(not key.startswith("tex_") and any(N.boundResource(s.firstVal(reg)) for reg in (K.Ib, K.Vb0, K.Vb1))
                          for name, s in hashed(f) for key in keysOf(s.firstVal(K.Hash), f.fromVersion))
bindsPosition = lambda f: any(key == "position_vb" and FRB.GraphCollect.rowsOf(f.sectionGraph(name), K.Vb0)
                              for name, s in hashed(f) for key in keysOf(s.firstVal(K.Hash), f.fromVersion))
# the first section of a file carrying an object's hash and match_first_index
identity = lambda obj, version: dict(classifierOf(version).identityOf(obj, SOURCE))
sectionWith = lambda templates, ident: next((name for name, s in templates.items()
                                             if s.firstVal(K.Hash) is not None and s.firstVal(K.MatchFirstIndex) is not None
                                             and s.firstVal(K.Hash).strip().lower() == ident.get(K.Hash, "").lower()
                                             and s.firstVal(K.MatchFirstIndex).strip() == ident.get(K.MatchFirstIndex)), "")
# a sibling's section can move into another file when none of the sections it reaches is named there too
adoptable = lambda sibling, root, own: (lambda reached: bool(reached) and not any(n in own for n in reached))(
    list(sibling.sectionGraph(root).sections.keys()))


# ======================================================================================================== parser

def makeParser(iniFile, modTypeId):
    classifier = classifierOf(iniFile.fromVersion)
    givenAway = []

    # an object this file draws that a linked .ini binding the buffers adopts is that file's to draw, not this one's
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
                ident, root = identity(obj, iniFile.fromVersion), ""
                if K.Hash in ident and K.MatchFirstIndex in ident and not sectionWith(theirs, ident):
                    root = sectionWith(own, ident)
                if root and adoptable(FRB.IniFile(iniFile.file), root, theirs) and obj not in objs:
                    objs.append(obj)
        return objs

    def classify(*args):
        if not givenAway:
            givenAway.append(giveAway())
        return [obj for obj in classifier(*args) if tuple(obj) not in givenAway[0]]

    return FRB.GIMIParser(iniFile, modObjs = EVERY, objTargetFuncs = [classify], disjointModObjs = False, modTypeId = modTypeId)


# ========================================================================================================= fixer

def makeFixer(parser, toModName, modTypeId):
    fromVersion, toVersion = parser._iniFile.fromVersion, parser._iniFile.toVersion
    objFilter = FRB.GIMIObjPartFilter(AYAKA.hashes, AYAKA.indices, {"ib"}, fromVersion)
    graph = lambda obj: (0, *obj)

    # ================================================================================================= read

    # ---- what the mod writes for each object (run after the adoptions, below) ----
    collect = FRB.GraphCollect({graph(obj): lambda key: True for obj in EVERY}, name = FRB.IniParseRows.Objs,
                               withConditions = True)
    rows = lambda obj: [row for row in var(FRB.IniParseRows.Objs) if tuple(row.graphId[1:]) == obj]
    hasSection = lambda obj: bool(rows(obj))
    rowsOf = lambda obj, key, accept = (lambda value: True): [r for r in rows(obj) if r.key.strip().lower() == key
                                                              and accept(r.value.strip().lower())]
    rootOf = lambda obj: rows(obj)[0].section if rows(obj) else ""
    adopted = lambda: [obj for obj, _, _ in var("adoptions")]

    # ---- 1. the recolours: (object, register, resource, condition) ----
    def readRecolours():
        own = ini().getIfTemplates()
        ownVars = declaredVars(own)
        bindings, refs, carried, carriedSections, carriedNames = {}, {}, {}, [], set()
        needsModel, ownOverrides = False, False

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

        def addOverrides(f, resourceOf, isOwn):
            nonlocal needsModel, ownOverrides
            templates = f.getIfTemplates()
            renames = {}
            for textureHash, row in FRB.GIMIParser.textureOverrides(f):
                targets = [(file[OBJ], file[REG]) for key in textureKeysOf(textureHash) for file in FILES if file[TEX] == key]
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

        addOverrides(ini(), lambda resource: resource, True)
        if drawsMesh(ini()):
            for sibling in ini().linkedInis():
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
        variables = FRB.EditScope.parseData().variables()
        variables["siblingRefs"] = refs
        variables["carried"] = carriedSections
        variables["needsModel"] = needsModel
        variables["ownOverrides"] = ownOverrides
        return plain + toggled

    # ---- 2. the adoptions: each drawn object this file (which binds the buffers) has no section for and a linked .ini
    #         does -- its sections copied in, each resource they name declared again here as <name>RemapRef
    def readAdoptions():
        if not bindsPosition(ini()):
            return []
        own, taken, adoptions = ini().getIfTemplates(), set(), []
        for obj in DRAWN:
            ident = identity(obj, ini().fromVersion)
            if K.Hash not in ident or K.MatchFirstIndex not in ident or sectionWith(own, ident):
                continue
            for sibling in ini().linkedInis():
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
            result += [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, copies = copies: copies if group == 0 else []),
                       edits({obj: [FRB.RegNewVals({key: FRB.FromOldVal(renamed) for key in keys})]})]
        FRB.EditScope.parseData().variables()["adoptedRefs"] = adoptedRefs
        return result

    # ---- 3. which game files this mod needs, one rule at a time ----
    BINDING_KEYS = {K.Vb0, K.Vb1, "vb2", K.Ib, K.DrawIndexed, "draw", "ps-t0", "ps-t1", "ps-t2", "ps-t3"}
    bindsSomething = lambda: any(r.key.strip().lower() in BINDING_KEYS for obj in EVERY if obj != FACE and obj not in adopted()
                                 for r in rows(obj))

    # a texture a plain recolour replaces is never referenced: the recolour is bound in its place
    notRecoloured = lambda files, recolours: [f for f in files if (f[OBJ], f[REG]) not in
                                              {(obj, reg) for obj, reg, _, cond in recolours if not cond}]

    # an object the mod does not draw gets nothing: it skips the game's draw and writes no section for the object, so
    # the game's index buffer over the mod's vertices would be shards
    skipsGameDraw = lambda: bool(rowsOf(IB, K.Handling, lambda v: v == K.Skip))
    notUndrawn = lambda files: files if not bindsSomething() else [
        f for f in files if not (f[OBJ] in DRAWN and not hasSection(f[OBJ]) and hasSection(POSITION) and hasSection(IB) and skipsGameDraw())]

    # a file whose buffers a linked .ini binds keeps only its own objects: none of the model's files
    siblingBinds = lambda: any(bindsPosition(s) for s in ini().linkedInis())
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

    # a file with nothing of Ayaka's model to remap gets nothing (it overrides icons, watches a hash, recolours a texture
    # AyakaSpringbloom draws too, or recolours a mesh a linked .ini draws) -- otherwise a file that only recolours her
    # draws her whole model from the game's files
    nothingToRemap = lambda: not bindsSomething() and (not var("needsModel") or (var("ownOverrides") and any(drawsMesh(s) for s in ini().linkedInis())))
    recolourOnly = lambda: not bindsSomething() and not nothingToRemap()
    downloads = lambda: ini().downloadMode != FRB.DownloadMode.Disabled

    # ---- 4. an object the mod has no section for: one carrying what matches its draw (its identity) and the
    #         references to its files -- the first after the identity, each later per-section one to the front,
    #         each later per-part one after the rest with its own keys
    def invented(obj):
        lines = []
        for i, f in enumerate([f for f in var("files") if f[OBJ] == obj]):
            if i == 0:
                lines = list(classifierOf(ini().fromVersion).identityOf(obj, SOURCE)) + [(f[REG], RESOURCE(f[NAME]))]
            elif f[PER_SECTION]:
                lines.insert(0, (f[REG], RESOURCE(f[NAME])))
            else:
                lines += [(f[REG], RESOURCE(f[NAME]))] + list(f[REF_KEYS])
        return lines

    invent = [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, obj = obj: [
                 FRB.SectionText(Z3, N.getTextureOverrideRemapFix(obj[0], obj[1], SOURCE)).keys(invented(obj)).build()]
                 if group == 0 and downloads() and not hasSection(obj) and invented(obj) else [])
              for obj in EVERY]

    # ---- 5. each game file, referenced where the mod leaves it out: once at the top of each section that does not
    #         bind its register (a texture, an index buffer), or on every part that lacks it (a buffer, with its keys)
    def fill(f):
        mode = FRB.RegFillMissingMode.TopdownCover if f[PER_SECTION] else FRB.RegFillMissingMode.FillMissing
        edit = FRB.RegFillMissing(f[REG], [(f[REG], RESOURCE(f[NAME]))] + ([] if f[PER_SECTION] else list(f[REF_KEYS])), mode, True)
        edit.coverOnlyUncovered = f[PER_SECTION]
        edit.everyMissingPart = not f[PER_SECTION]
        return edit

    fills = onGroup0(lambda: [edits({obj: [fill(f) for f in var("files") if f[OBJ] == obj] for obj in EVERY if hasSection(obj)})]
                     if downloads() else [])

    # ---- 6. each recolour bound at the top of its object's entry section: a plain one as it is; a toggled one in place
    #         of the object's download for its register -- the download first, then the recolour under its own `if`
    onRoot = lambda obj: (lambda name, section, root = rootOf(obj): name == root)
    top = lambda obj, text: FRB.RegIfTemplateAdd(text.build(), FRB.RegIfTemplateAdd.Position.Top, sectionFilter = onRoot(obj))
    downloadOf = lambda obj, reg: next((RESOURCE(f[NAME]) for f in var("files") if f[OBJ] == obj and f[REG] == reg), None) if downloads() else None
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

    # the linked .ini files' resources this file binds, for the fix to declare (the adopted ones with every key they had)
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
    recolourDraw = [FRB.GraphCreate(graph(obj), z3 = Z3, sectionsOf = lambda group, obj = obj, suffix = suffix, extra = extra: [
                        FRB.SectionText(Z3, "TextureOverride" + SOURCE + suffix).keys(
                            list(classifierOf(ini().fromVersion).identityOf(obj, SOURCE)) + extra).build()]
                        if group == 0 and recolourOnly() and not hasSection(obj) and classifierOf(ini().fromVersion).identityOf(obj, SOURCE) else [])
                    for obj, suffix, extra in ((IB, "IB", [(K.Handling, K.Skip)]),
                                               (OTHER, "VertexLimitRaise", [("override_byte_stride", str(POSITION_STRIDE)),
                                                                            ("override_vertex_count", str(VERTICES))]))]

    read = [
        FRB.GraphVarApply([], readRecolours, "recolours"),
        FRB.GraphVarApply([], readAdoptions, "adoptions"),
        onGroup0(adopt),
        collect,                                                      # after the adoptions: an adopted object has rows too
        FRB.GraphVarApply([], lambda: list(FILES), "files"),
        FRB.GraphVarApply(["files", "recolours"], notRecoloured, "files"),
        FRB.GraphVarApply(["files"], notUndrawn, "files"),
        FRB.GraphVarApply(["files"], notSiblingSupplied, "files"),
        FRB.GraphVarApply(["files"], notUnneeded, "files"),
        FRB.GraphVarApply(["files"], lambda files: [] if nothingToRemap() else files, "files"),
        FRB.GraphVarApply(["recolours"], lambda recolours: [] if nothingToRemap() else recolours, "recolours"),
        FRB.GraphVarApply(["carried"], lambda carried: [] if nothingToRemap() else carried, "carried"),
        *invent,
        fills,
        onGroup0(bindPlain),
        onGroup0(bindToggled),
        FRB.GraphVarApply([], declaredRefs, "refs"),
        *recolourDraw]

    # ================================================================================================== fix

    # ---- 8. each game file referenced, declared and fetched; then each linked file a recolour binds, declared here
    declare = [FRB.ResRegCollect(
                   srcRegs = {graph(f[OBJ]): f[REG]},
                   resEdits = {"download": FRB.FileDownloadCreate((0, FRB.IniGraphModObjKeywords.Download, f[NAME]), {
                       RESOURCE(f[NAME]): FRB.FileDownloadCreate.File(
                           f[RES_KEYS], FRB.DownloadTools.fixedFileName(SOURCE, f[FILE], f[EXT]),
                           FRB.DownloadTools.url("GI", SOURCE, "4_0", SOURCE, f[FILE], f[EXT]))})},
                   resPredicates = {graph(f[OBJ]): lambda reg, value, d, name = f[NAME]: value.strip() == RESOURCE(name)})
               for f in FILES]
    sectionOf = lambda name, kvps: FRB.SectionText(Z3, name).keys(kvps).build()
    declare.append(onGroup0(lambda: [FRB.GraphCreate((0, FRB.IniGraphModObjKeywords.Download, name), z3 = Z3,
                                                     sectionsOf = lambda group, name = name, kvps = kvps: [sectionOf(name, kvps)])
                                     for name, kvps in var("refs")]))

    # ---- 9. the blend buffer, remapped onto AyakaSpringbloom's vertex groups ----
    blendRemap = FRB.ResRegCollect(
        srcRegs = {graph(BLEND): K.Vb1},
        resEdits = {K.Blend: FRB.VGRemapBlendReplace((0, "", "blendRemapBlend"), AYAKA, fromVersion, toVersion)},
        partPredicates = {graph(BLEND): objFilter.hashTypeParts("blend_vb")},
        trackKeys = {graph(BLEND): True}, keysToTrack = {graph(BLEND): {K.Hash}})

    # ---- 10. three texture edits, each on the file one register of one object binds ----
    def setAlpha(alpha):
        def edit(texFile):
            FRB.TexEditor.setTransparency(texFile, alpha)
            texFile.info["gamma"] = GAMMA
        return edit

    def texEdit(obj, reg, name, filter):
        editor = FRB.TexEditor(filters = [filter])
        return FRB.ResRegCollect(srcRegs = {graph(obj): reg},
                                 resEdits = {obj[1]: FRB.TexReplace((0, "", obj[1] + "RemapTex" + name), editor,
                                                                    "resourceRemapTexEdit", resSubType = name, modObj = obj[1])})

    headDiffuse = texEdit(HEAD, "ps-t0", "TransparentDiffuse", setAlpha(1))
    bodyLightMap = texEdit(BODY, "ps-t1", "BrightLightMap", FRB.CppTransparencyAdjustFilter(-78).transform)
    dressDiffuse = texEdit(DRESS, "ps-t0", "OpaqueDiffuse", setAlpha(177))

    # ---- 11. each drawn object's match_first_index, AyakaSpringbloom's ----
    firstIndex = edits({obj: [FRB.RegNewVals({K.MatchFirstIndex: AYAKA.indices.get([TARGET, *obj], toVersion, False)})]
                        for obj in DRAWN},
                       keyFilters = {obj: [objFilter.filter(obj)] for obj in DRAWN},
                       trackKeys = True, keysToTrack = {obj: objFilter.keysToTrack() for obj in DRAWN})

    # ---- 12. the registers the skin does not read; the mod's own ORFix / NNFix calls (step 16 issues them again) ----
    removeRegs = edits({HEAD: [FRB.RegRemove({"ps-t2": None})], BODY: [FRB.RegRemove({"ps-t3": None})]})
    removeFixCalls = edits({obj: [FRB.RegRemove({K.Run: lambda _i, val: val.strip().lower() in
                                                 (K.ORFixPath.lower(), K.NNFixPath.lower())})] for obj in DRAWN})

    # ---- 13. each texture up to the register the skin reads it from ----
    remapRegs = edits({HEAD: [FRB.RegRemap({"ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})],
                       BODY: [FRB.RegRemap({"ps-t2": ["ps-t3"], "ps-t1": ["ps-t2"], "ps-t0": ["ps-t0", "ps-t1"]})]})

    # ---- 14. every copied section takes its remap name ----
    rename = edits({**{obj: [FRB.GraphRename(lambda name: N.getRemapFixName(name, toModName))]
                       for obj in DRAWN + [OTHER, FACE]},
                    IB: [FRB.GraphRename(lambda name: N.getRemapIbName(name, toModName))],
                    BLEND: [FRB.GraphRename(lambda name: N.getRemapBlendName(name, toModName))],
                    POSITION: [FRB.GraphRename(lambda name: N.getRemapPositionName(name, toModName))],
                    TEXCOORD: [FRB.GraphRename(lambda name: N.getRemapTexcoordName(name, toModName))]})

    # ---- 15. the shared drawindexed moves off the ib section and onto each drawn object ----
    fillDrawIndexed = FRB.RegFillMissing(K.DrawIndexed, "auto")
    fillDrawIndexed.skipWhen = (K.Handling, "skip")
    moveDrawIndexed = edits({**{obj: [fillDrawIndexed] for obj in DRAWN}, IB: [FRB.RegRemove({K.DrawIndexed: None})]})

    # ---- 16. ORFix (head, body) or NNFix (dress), once on each path before its draw ----
    fixCall = lambda path: FRB.RegDelimitedAdd([(K.Run, path)], {K.DrawIndexed: []}, pathEndOnlyWhenUndelimited = True,
                                               mode = FRB.RegDelimitedAddMode.PerPath)
    fixCalls = edits({HEAD: [fixCall(K.ORFixPath)], BODY: [fixCall(K.ORFixPath)], DRESS: [fixCall(K.NNFixPath)]})

    # ---- 17. every hash, AyakaSpringbloom's (the face keeps a hash the skin does not have) ----
    hashes = lambda notFound: FRB.RegAssetRemap({K.Hash: (AYAKA.hashes, notFound)}, toModName, SOURCE, fromVersion, toVersion)
    remapHashes = edits({**{obj: [hashes(K.HashNotFound)] for obj in EVERY if obj != FACE}, FACE: [hashes(None)]})

    # ---- 18. the face: GI 6.x reads its diffuse at ps-t1 and its light map at ps-t0 ----
    faceSwap = edits({FACE: [FRB.RegRemap({"ps-t0": ["ps-t1"], "ps-t1": ["ps-t0"]})]})

    # ---- 19. the flat normal map the skin reads on ps-t0, which Ayaka never had ----
    def normalMap(obj):
        create = FRB.TexCreate((0, "", obj[1] + "RemapTexAdd"), "NormalMap",
                               FRB.CppTexCreator(1024, 1024, FRB.Colours.NormalMapPurple1))
        return FRB.ResRegCollect(srcRegs = {graph(obj): "ps-t0"}, resEdits = {obj[1]: create})

    # ---- 20. the copies of a sibling's toggles the recolours read, in every .ini the fix writes ----
    toggles = onGroup0(lambda: [FRB.GraphCreate((0, "", "carriedRemap" + str(i)), z3 = Z3,
                                                sectionsOf = lambda group, name = name, kvps = kvps: [sectionOf(name, kvps)])
                                for i, (name, kvps) in enumerate(var("carried"))])

    fix = declare + [blendRemap, headDiffuse, bodyLightMap, dressDiffuse, firstIndex, removeRegs, removeFixCalls, remapRegs,
                     rename, moveDrawIndexed, fixCalls, remapHashes, faceSwap, normalMap(HEAD), normalMap(BODY), toggles]

    fixer = FRB.GIMIFixer(parser, graphGroupEdits = read + fix, modsToFix = [toModName])
    fixer.hiddenModObjs = {FACE}      # the mod's original face sections are commented out: the fix's copy replaces them
    fixer.keepAlive(objFilter)        # its part filters (the blend and the index steps) borrow it
    return fixer


def fix(folder, downloadMode = FRB.DownloadMode.Normal):
    """Fixes the mods under 'folder' from Ayaka to AyakaSpringbloom with this parser and fixer"""
    FRB.CppStrategyOverrides.setParser(SOURCE, makeParser)
    FRB.CppStrategyOverrides.setFixer(SOURCE, TARGET, makeFixer)
    try:
        service = FRB.RemapService(path = folder, keepBackups = False, downloadMode = downloadMode,
                                   fromModTypeIds = {AYAKA.modTypeId}, toModTypeIds = {FRB.ModTypeId.AyakaSpringbloom})
        service.fix()
        return service.stats
    finally:
        FRB.CppStrategyOverrides.clear()


if __name__ == "__main__":
    print(dict(fix(sys.argv[1]).ini.skipped))
