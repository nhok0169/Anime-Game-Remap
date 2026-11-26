import sys
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class GIMIClassicFixerTest(BaseUnitTest):
    """
    The Python face of :class:`GIMIClassicFixer` -- the classic GI fixer's list over a data table, and the values its
    table holds.

    The register values (``RegRef`` / ``RegRemapRule``) are C++ values the table converts from plain Python shapes: a
    bare register name, a ``(from, [to, ...])`` tuple. When their conversions were once unbound, every list handed to a
    register edit raised ``TypeError``, so no Python fix could strip or rename a register at all.
    """

    def setUp(self):
        self._S = FRB.GIMIClassicFixer

    # ================== RegRef ==================

    def test_RegRef_fromAPlainRegisterName(self):
        rule = self._S.RegRemapRule("ps-t1", ["ps-t0", "$CharacterIB"])
        self.compareList([ref.reg for ref in rule.to], ["ps-t0", "$CharacterIB"])

    def test_RegRef_conditional(self):
        rule = self._S.RegRemapRule("ps-t1", ["ps-t3", self._S.RegRef("ps-t0", self._S.RegValChecks.isNormalMap)])
        self.compareList([ref.reg for ref in rule.to], ["ps-t3", "ps-t0"])

    def test_RegRef_noneCheckMeansUnconditional(self):
        ref = self._S.RegRef("ps-t1", None)
        self.assertEqual(ref.reg, "ps-t1")

    # ================== RegRemapRule ==================

    def test_RegRemapRule_fromATuple(self):
        rule = self._S.RegRemapRule(("ps-t2", ["ps-t1", "ps-t2"], True))
        self.assertEqual((rule.from_, [ref.reg for ref in rule.to], rule.keepIfNoneMatch), ("ps-t2", ["ps-t1", "ps-t2"], True))

    def test_RegRemapRule_keepIfNoneMatchDefaultsToFalse(self):
        rule = self._S.RegRemapRule("ps-t1", [self._S.RegRef("ps-t0", self._S.RegValChecks.isDiffuse)])
        self.assertFalse(rule.keepIfNoneMatch)

    def test_RegRemapRule_rejectsAMalformedTuple(self):
        with self.assertRaises(ValueError):
            self._S.RegRemapRule(("ps-t1",))

    # ================== RegValChecks ==================

    def test_RegValChecks_readTheResourceName(self):
        checks = self._S.RegValChecks
        self.assertTrue(checks.isDiffuse("ResourceKiraraBodyDiffuse"))
        self.assertFalse(checks.isDiffuse("ResourceKiraraBodyLightMap"))
        self.assertTrue(checks.isLightMap("ResourceKiraraBodyLightMap"))
        self.assertTrue(checks.isNormalMap("ResourceKiraraBodyNormalMap"))

    # ================== TexRegLayout ==================

    def test_TexRegLayout_fixLibraryRoles(self):
        roles = FRB.TexRegLayout.fixLibraryRoles(True)
        self.assertEqual((roles.normalMap, roles.diffuse, roles.lightMap), ("ps-t0", "ps-t1", "ps-t2"))
        roles = FRB.TexRegLayout.fixLibraryRoles(False)
        self.assertEqual((roles.normalMap, roles.diffuse, roles.lightMap), ("", "ps-t0", "ps-t1"))

    def test_TexRegLayout_byName_movesEachBindingToItsNamesRegister(self):
        # a mod dumped from the game binds light map / normal map / diffuse at ps-t0 / ps-t1 / ps-t2
        part = FRB.IfContentPart({"ps-t0": [(0, "ResourceBodyLightMap")], "ps-t1": [(1, "ResourceBodyNormalMap")],
                                  "ps-t2": [(2, "ResourceBodyDiffuse")], "ps-t3": [(3, "ResourceShadowRamp")]}, 0)
        rules = FRB.TexRegLayout.byName(FRB.TexRegLayout.fixLibraryRoles(True), ["ps-t0", "ps-t1", "ps-t2", "ps-t3"])
        FRB.RegRemap(rules).edit(part, "root", None)
        self.compareList(part.entries(), [("ps-t2", "ResourceBodyLightMap"), ("ps-t0", "ResourceBodyNormalMap"),
                                          ("ps-t1", "ResourceBodyDiffuse"), ("ps-t3", "ResourceShadowRamp")])

    def test_TexRegLayout_removeNormalMap_dropsItByName(self):
        part = FRB.IfContentPart({"ps-t0": [(0, "ResourceBodyNormalMap")], "ps-t1": [(1, "ResourceBodyDiffuse")]}, 0)
        FRB.RegRemove(FRB.TexRegLayout.removeNormalMap(["ps-t0", "ps-t1"])).edit(part, "root", None)
        self.compareList(part.entries(), [("ps-t1", "ResourceBodyDiffuse")])

    def test_TexRegLayout_Roles_of(self):
        roles = FRB.TexRegLayout.fixLibraryRoles(True)
        self.assertEqual([roles.of(r) for r in ("normalmap", "diffuse", "lightmap", "shadowramp")], ["ps-t0", "ps-t1", "ps-t2", ""])

    def test_TexRegLayout_roleOf_byNamePrecedence(self):
        roleOf = FRB.TexRegLayout.roleOf
        self.assertEqual([roleOf("ResourceBodyNormalMap"), roleOf("ResourceBodyLightMap"), roleOf("ResourceBodyDiffuse"),
                          roleOf("ResourceBodyDiffuseLightMapRemapTex"), roleOf("ResourceShadowRamp")],
                         ["normalmap", "lightmap", "diffuse", "lightmap", None])

    def test_TexRegLayout_read_theGamesOrderIsTheNormalMapLayout_namesBelieved(self):
        # a mod dumped from the game: light map / normal map / diffuse at ps-t0 / ps-t1 / ps-t2 -- it binds ps-t2
        reading = FRB.TexRegLayout.read([("ps-t0", "ResourceBodyLightMap"), ("ps-t1", "ResourceBodyNormalMap"),
                                         ("ps-t2", "ResourceBodyDiffuse")], False)
        self.assertEqual((reading.normalMap, reading.named, reading.roles.diffuse), (True, True, "ps-t1"))

    def test_TexRegLayout_read_aDiffuseAtPsT0IsThePlainLayout(self):
        reading = FRB.TexRegLayout.read([("ps-t0", "ResourceBodyDiffuse"), ("ps-t1", "ResourceBodyLightMap")], True)
        self.assertEqual((reading.normalMap, reading.named, reading.roles.lightMap), (False, True, "ps-t1"))

    def test_TexRegLayout_read_aDiffuseAtPsT1IsTheNormalMapLayout(self):
        # a normal-map slot leaving its light map to the game
        reading = FRB.TexRegLayout.read([("ps-t0", "ResourceBodyNormalMap"), ("ps-t1", "ResourceBodyDiffuse")], False)
        self.assertEqual((reading.normalMap, reading.named), (True, True))

    def test_TexRegLayout_read_namesThatSayNothing_takeTheDefault_andAreNotBelieved(self):
        bindings = [("ps-t0", "ResourceTex0"), ("ps-t1", "ResourceTex1")]
        self.assertEqual([(r.normalMap, r.named) for r in (FRB.TexRegLayout.read(bindings, True), FRB.TexRegLayout.read(bindings, False))],
                         [(True, False), (False, False)])

    def test_TexRegLayout_read_twoBindingsOfOneRole_areNotBelieved(self):
        reading = FRB.TexRegLayout.read([("ps-t0", "ResourceBodyDiffuse"), ("ps-t1", "ResourceBodyDiffuse2")], True)
        self.assertFalse(reading.named)

    def test_TexRegLayout_read_noBindings_theDefault_notBelieved(self):
        reading = FRB.TexRegLayout.read([], True)
        self.assertEqual((reading.normalMap, reading.named, reading.roles.normalMap), (True, False, "ps-t0"))

    # ================== what a list reads ==================

    def test_isFixLibraryCall_ignoresCaseAndSpaces(self):
        self.assertTrue(FRB.GIMIFixer.isFixLibraryCall(" commandlist\\global\\orfix\\orfix "))
        self.assertTrue(FRB.GIMIFixer.isFixLibraryCall(FRB.IniKeywords.NNFixPath))
        self.assertFalse(FRB.GIMIFixer.isFixLibraryCall("CommandList\\TexFx\\T.0"))

    def test_DownloadTools_resourceKVPs(self):
        self.assertEqual(FRB.DownloadTools.bufResourceKVPs(40), [("type", "Buffer"), ("stride", "40")])
        self.assertEqual(FRB.DownloadTools.ibResourceKVPs(), [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT")])

    # ================== TexEdit / TexAdd ==================

    def test_TexEdit_carriesTheMergeFields(self):
        edit = self._S.TexEdit("head", "ps-t1", "DarkenDiffuse", lambda texFile: None, srcObj = "body", toReg = "ps-t2",
                               check = self._S.RegValChecks.isDiffuse)
        self.assertEqual((edit.obj, edit.reg, edit.name, edit.srcObj, edit.toReg),
                         ("head", "ps-t1", "DarkenDiffuse", "body", "ps-t2"))

    def test_TexEdit_mergeFieldsDefaultToEmpty(self):
        edit = self._S.TexEdit("body", "ps-t0", "Edit", lambda texFile: None)
        self.assertEqual((edit.srcObj, edit.toReg), ("", ""))

    def test_TexEdit_rejectsANonCallableFilter(self):
        with self.assertRaises(TypeError):
            self._S.TexEdit("body", "ps-t0", "Edit", "notCallable")

    def test_TexAdd_carriesItsFields(self):
        add = self._S.TexAdd("head", "ps-t0", "NormalMap", FRB.CppTexCreator(4, 4))
        self.assertEqual((add.obj, add.reg, add.name), ("head", "ps-t0", "NormalMap"))

    # ================== splits ==================

    def test_oneToOne_keepsEachObject(self):
        self.compareList(self._S.oneToOne(["head", "body"]), [("head", ["head"]), ("body", ["body"])])

    def test_targetsOf_listsEachTargetOnce(self):
        splits = [("head", ["head"]), ("extra", ["head"]), ("body", ["body", "dress"])]
        self.compareList(self._S.targetsOf(splits), ["head", "body", "dress"])

    # ================== Table ==================

    def test_Table_defaultsChangeNothing(self):
        table = self._S.Table()
        self.assertEqual((table.splits, table.hiddenObjs, table.copyPreamble, table.positionEdit, table.texEdits,
                          table.removeRegs, table.removeFixCallPaths, table.fixCalls, table.texAdds),
                         ([], ["face"], "", None, [], [], [], [], []))

    def test_Table_takesPlainPythonShapes(self):
        table = self._S.Table()
        table.splits = self._S.oneToOne(["head", "body"])
        table.removeRegs = [("head", ["ps-t2", self._S.RegRef("ps-t3", self._S.RegValChecks.isShadow)])]
        table.remapRegs = [("body", [("ps-t1", ["ps-t0"], True)])]
        table.texEdits = [self._S.TexEdit("head", "ps-t0", "Edit", lambda texFile: None)]
        self.assertEqual([(obj, [ref.reg for ref in regs]) for obj, regs in table.removeRegs], [("head", ["ps-t2", "ps-t3"])])
        self.assertEqual([(obj, [(rule.from_, rule.keepIfNoneMatch) for rule in rules]) for obj, rules in table.remapRegs],
                         [("body", [("ps-t1", True)])])
        self.assertEqual([edit.name for edit in table.texEdits], ["Edit"])

    def test_Table_positionEditTakesAndClearsAFunction(self):
        table = self._S.Table()
        table.positionEdit = lambda line: line
        self.assertIsNotNone(table.positionEdit)
        table.positionEdit = None
        self.assertIsNone(table.positionEdit)

    # ================== a skin of several components ==================

    def test_Table_componentsDefaultToAClassicCharacter(self):
        table = self._S.Table()
        self.assertEqual((table.components, table.bands, table.faceReg, table.positionStride, table.blendStride),
                         ([], [], "ps-t1", 40, 32))

    def test_Table_takesComponents(self):
        table = self._S.Table()
        table.components = [self._S.Component("Body", "YelanTranquilBody", 25954, [self._S.Slot("A", "body"), self._S.Slot("B", "extra")]),
                            self._S.Component("Eye", "YelanTranquilEye", 120, [self._S.Slot("A", "head")])]
        self.assertEqual([(c.name, c.modTypeName, c.vertexCount, [(s.name, s.target) for s in c.slots]) for c in table.components],
                         [("Body", "YelanTranquilBody", 25954, [("A", "body"), ("B", "extra")]),
                          ("Eye", "YelanTranquilEye", 120, [("A", "head")])])

    def test_Table_takesBands(self):
        band = FRB.CppMaterialBandRemapFilter.Band
        table = self._S.Table()
        table.bands = [band(255, 121, FRB.CppMaterialBandRemapFilter.skinColoured)]
        self.assertEqual(len(table.bands), 1)

    def test_Table_diffuseEditsDefaultToNone(self):
        self.assertEqual(self._S.Table().diffuseEdits, {})

    def test_Table_takesDiffuseEditsPerTargetObject(self):
        table = self._S.Table()
        clear = lambda texFile: FRB.TexEditor.setTransparency(texFile, 0)
        table.diffuseEdits = {"body": [clear]}
        self.assertEqual((list(table.diffuseEdits), len(table.diffuseEdits["body"])), (["body"], 1))

    def test_Table_mergeAndSideFieldsDefaultToNothing(self):
        table = self._S.Table()
        self.assertEqual((table.texcoordStride, table.texcoordPadFrom, table.sideMeshes, table.texFxGuards), (0, -1, [], []))

    def test_Table_takesMergeAndSideFields(self):
        table = self._S.Table()
        table.texcoordStride, table.texcoordPadFrom = 20, 4
        table.sideMeshes, table.texFxGuards = ["ib_face", "ib_headupper"], ["dress"]
        self.assertEqual((table.texcoordStride, table.texcoordPadFrom, table.sideMeshes, table.texFxGuards),
                         (20, 4, ["ib_face", "ib_headupper"], ["dress"]))

    def test_Component_offsetDefaultsToNone(self):
        self.assertIsNone(self._S.Component("Eye", "NeuvilletteMelusentEye", 168, [self._S.Slot("A", "head")]).offset)

    def test_Component_takesAnOffset(self):
        offset = self._S.Offset((0.0, 0.5, 0.25), (1.0, 2.0), True)
        component = self._S.Component("Eye", "NeuvilletteMelusentEye", 168, [self._S.Slot("A", "head")], offset)
        self.assertEqual((tuple(component.offset.offset), tuple(component.offset.fade), component.offset.onlyWithGameFace),
                         ((0.0, 0.5, 0.25), (1.0, 2.0), True))

    def test_Offset_defaultsToNoMoveNoFade(self):
        offset = self._S.Offset()
        self.assertEqual((tuple(offset.offset), tuple(offset.fade), offset.onlyWithGameFace), ((0.0, 0.0, 0.0), (0.0, 0.0), False))

    def test_fixer_buildsAFactoryForASkin(self):
        table = self._S.Table()
        table.components = [self._S.Component("Body", "YelanTranquilBody", 25954, [self._S.Slot("A", "body")])]
        self.assertEqual(type(self._S.fixer(table)).__name__, "CppIniFixFactory")

    # ================== fixer ==================

    def test_fixer_buildsAFactory(self):
        self.assertEqual(type(self._S.fixer(self._S.Table())).__name__, "CppIniFixFactory")


class GIMIClassicParserComponentsTest(BaseUnitTest):
    """
    :class:`GIMIClassicParser`'s table for a skin of several components: the game files it references. A slot with
    textures of its own downloads its own; a slot with none downloads its DONOR's, every one of them (the textures the game
    draws it with) -- each listed at the register of its role in BOTH layouts, for the parser to keep the one the mod's own
    layout gives it -- and each texture file names the texture object a recolour of it is
    """

    def setUp(self):
        P = FRB.GIMIClassicParser
        self._table = P.Table()
        self._table.folder, self._table.version, self._table.prefix = "YelanTranquil", "5_7", "YelanTranquil"
        self._table.components = [
            P.Component("Body", "YelanTranquilBody", 20, 25954, [P.Slot("A", "0", True)]),
            P.Component("Eye", "YelanTranquilEye", 12, 120, [P.Slot("A", "0", False, ("Body", "A"))])]
        self._files = P.files(self._table)

    def _of(self, component, obj):
        return [f for f in self._files if f.component == component and f.obj == obj]

    _BODY_A = [("ps-t0", "BodyANormalMap", ("Body", "tex_a_normalmap")),
               ("ps-t0", "BodyADiffuse", ("Body", "tex_a_diffuse")), ("ps-t1", "BodyADiffuse", ("Body", "tex_a_diffuse")),
               ("ps-t1", "BodyALightMap", ("Body", "tex_a_lightmap")), ("ps-t2", "BodyALightMap", ("Body", "tex_a_lightmap"))]

    def test_files_aSlotsOwnTexturesAtBothLayoutsAndIb(self):
        self.assertEqual([(f.reg, f.name, f.texture) for f in self._of("Body", "A")], self._BODY_A + [("ib", "BodyAIb", ("", ""))])

    def test_files_aSlotWithNoTexturesTakesEveryOneOfItsDonors(self):
        self.assertEqual([(f.reg, f.name, f.texture) for f in self._of("Eye", "A")], self._BODY_A + [("ib", "EyeAIb", ("", ""))])

    def test_files_aPlainSlotHasNoNormalMap(self):
        P = FRB.GIMIClassicParser
        self._table.components = [P.Component("Body", "YelanTranquilBody", 20, 25954, [P.Slot("A", "0", False)])]
        self.assertEqual([f.role for f in P.files(self._table) if f.obj == "A" and f.role != "ib"],
                         ["diffuse", "diffuse", "lightmap", "lightmap"])

    def test_files_eachComponentsBuffers(self):
        self.assertEqual([(f.reg, f.name) for f in self._of("Eye", "blend") + self._of("Eye", "position") + self._of("Eye", "texcoord")],
                         [("vb1", "EyeBlend"), ("vb0", "EyePosition"), ("vb1", "EyeTexcoord")])

    def test_files_noBindingUntilTheParseFindsOne(self):
        self.assertTrue(all(f.bindings == [] for f in self._files))

    def test_fileKey_isTheRowAndTheGameFile(self):
        diffuse = self._of("Body", "A")[2]
        self.assertEqual(FRB.GIMIClassicParser.fileKey(diffuse), ("BodyA@ps-t1", "BodyADiffuse"))

    def test_Table_targetFactsDefaultToAPlainTarget(self):
        table = FRB.GIMIClassicParser.Table()
        self.assertEqual((table.targetNormalMap, table.texRegsByName), (False, False))

    def test_Table_sideMeshesDefaultToNoneAndAreTaken(self):
        table = FRB.GIMIClassicParser.Table()
        self.assertEqual(table.sideMeshes, [])
        table.sideMeshes = ["ib_face"]
        self.assertEqual(table.sideMeshes, ["ib_face"])

    def test_File_referenceAndUrl(self):
        diffuse = self._of("Body", "A")[1]
        self.assertEqual(diffuse.reference("YelanTranquil"), "ResourceYelanTranquilBodyADiffuseRemapDL")
        self.assertEqual(FRB.GIMIClassicParser.Slot("A", "0", True).normalMap, True)
        self.assertEqual(diffuse.url(), FRB.DownloadTools.url("GI", "YelanTranquil", "5_7", "YelanTranquil", "BodyADiffuse", ".dds"))

    def test_Slot_donorIsAComponentAndSlot(self):
        P = FRB.GIMIClassicParser
        self.assertEqual(P.Slot("A", "0", donor = ("Body", "A")).donor, ("Body", "A"))
        self.assertEqual(P.Slot("A", "0").donor, ("", ""))

    def test_files_anUnnamedComponentsSlotsAndItsBorrower(self):
        # a skin's unnamed main mesh (YaoyaoBamboo's: YaoyaoBambooHead.ib) -- a slot borrowing from it names ("", "Head")
        P = FRB.GIMIClassicParser
        self._table.components = [P.Component("", "YaoyaoBambooMain", 12, 27836, [P.Slot("Head", "0", True)]),
                                  P.Component("Bang", "YaoyaoBambooBang", 12, 2829, [P.Slot("A", "0", True, ("", "Head"))])]
        files = P.files(self._table)
        self.assertEqual(sorted({f.name for f in files if f.component == "Bang" and f.obj == "A"}),
                         ["BangAIb", "HeadDiffuse", "HeadLightMap", "HeadNormalMap"])
        self.assertEqual([(f.obj, f.name) for f in files if f.component == "" and f.role in ("ib", "blend")],
                         [("Head", "HeadIb"), ("blend", "Blend")])
