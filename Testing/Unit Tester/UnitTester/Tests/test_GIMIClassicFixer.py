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

    def test_TexRegLayout_registers_theNormalMapLayoutsInOrder(self):
        self.compareList(FRB.TexRegLayout.registers(), ["ps-t0", "ps-t1", "ps-t2"])

    def test_TexRegLayout_shift_ontoPlain_dropsTheNormalMapAndMovesDown(self):
        shift = FRB.TexRegLayout.shift(FRB.TexRegLayout.fixLibraryRoles(True), FRB.TexRegLayout.fixLibraryRoles(False))
        self.compareList(shift.removed, ["ps-t0"])
        self.compareList(shift.moves, [("ps-t1", "ps-t0"), ("ps-t2", "ps-t1")])

    def test_TexRegLayout_shift_ontoNormalMap_aRotation(self):
        plain = FRB.TexRegLayout.fixLibraryRoles(False)
        shift = FRB.TexRegLayout.shift(FRB.TexRegLayout.Roles("ps-t2", plain.diffuse, plain.lightMap), FRB.TexRegLayout.fixLibraryRoles(True))
        self.compareList(shift.removed, [])
        self.compareList(shift.moves, [("ps-t0", "ps-t1"), ("ps-t1", "ps-t2"), ("ps-t2", "ps-t0")])

    def test_TexRegLayout_shift_sameLayout_movesNothing(self):
        shift = FRB.TexRegLayout.shift(FRB.TexRegLayout.fixLibraryRoles(True), FRB.TexRegLayout.fixLibraryRoles(True))
        self.compareList(shift.removed, [])
        self.compareList(shift.moves, [])

    def test_texcoordLayout_aSecondUVSetPast12Bytes(self):
        self.compareList(FRB.GIMIClassicFixer.texcoordLayout(12), [("COLOR", "R8G8B8A8_UNORM"), ("TEXCOORD", "R32G32_FLOAT")])
        self.compareList(FRB.GIMIClassicFixer.texcoordLayout(20), [("COLOR", "R8G8B8A8_UNORM"), ("TEXCOORD", "R32G32_FLOAT"),
                                                                   ("TEXCOORD1", "R32G32_FLOAT")])

    def test_TexRegLayout_roleNames_areWhatRolesOfReads(self):
        roles = FRB.TexRegLayout.fixLibraryRoles(True)
        L = FRB.TexRegLayout
        self.assertEqual((L.NormalMap, L.Diffuse, L.LightMap), ("normalmap", "diffuse", "lightmap"))
        self.assertEqual((roles.of(L.NormalMap), roles.of(L.Diffuse), roles.of(L.LightMap)), ("ps-t0", "ps-t1", "ps-t2"))
        self.assertEqual(L.roleOf("ResourceBodyLightMap"), L.LightMap)

    def test_TexRegLayout_read_aRegisterAs3DMigotoReadsIt(self):
        reading = FRB.TexRegLayout.read([(" PS-T0", "ResourceBodyDiffuse"), ("Ps-T1", "ResourceBodyLightMap")], False)
        self.compareList(reading.regs, ["ps-t0", "ps-t1"])
        self.assertTrue(reading.bindsRole(FRB.TexRegLayout.Diffuse, "ps-t0", "ResourceBodyDiffuse"))
        self.assertFalse(reading.normalMap)

    def test_TexRegLayout_read_aMetalMapOrShadowRampAtPsT2_saysNothing(self):
        L = FRB.TexRegLayout
        for other in ["ResourceBodyMetalMap", "ResourceHeadShadowRamp"]:
            with self.subTest(other = other):
                self.assertFalse(L.read([("ps-t0", "ResourceBodyDiffuse"), ("ps-t1", "ResourceBodyLightMap"), ("ps-t2", other)], True).normalMap)
                self.assertTrue(L.read([("ps-t2", other)], True).normalMap)     # where nothing else says: the default
        self.assertTrue(L.read([("ps-t2", "ResourceBodyTex")], False).normalMap)  # an unnamed ps-t2 still says it

    def test_TexRegLayout_read_withoutUnreadSaysNothing_anyPsT2SaysTheNormalMapLayout(self):
        # a mod naming its textures one role off (Citlali5: a normal map called a diffuse, a light map called a shadow)
        L = FRB.TexRegLayout
        bindings = [("ps-t0", "ResourceBodyDiffuse"), ("ps-t1", "ResourceBodyLightMap"), ("ps-t2", "ResourceBodyShadow")]
        self.assertFalse(L.read(bindings, False).normalMap)
        self.assertFalse(L.read(bindings, False, unreadSaysNothing = True).normalMap)
        self.assertTrue(L.read(bindings, False, unreadSaysNothing = False).normalMap)

    def test_Table_splitUnreadSaysNothing_offByDefault(self):
        table = FRB.GIMIClassicFixer.Table()
        self.assertFalse(table.splitUnreadSaysNothing)
        table.splitUnreadSaysNothing = True
        self.assertTrue(table.splitUnreadSaysNothing)

    def test_Slot_donor(self):
        S = FRB.GIMIClassicFixer
        self.assertEqual(tuple(S.Slot("A", "head").donor), ("", ""))
        self.assertEqual(tuple(S.Slot("A", "head", donor = ("Body", "A")).donor), ("Body", "A"))

    def test_IniKeywords_Vb2(self):
        self.assertEqual(FRB.IniKeywords.Vb2, "vb2")

    def test_faceLightMapReg(self):
        self.assertEqual(FRB.GIMIFixer.faceLightMapReg(), "ps-t0")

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

    def test_TexRegLayout_Reading_bindsRole_byNameWhereTheNamesAreBelieved(self):
        reading = FRB.TexRegLayout.read([("ps-t0", "ResourceBodyLightMap"), ("ps-t1", "ResourceBodyNormalMap"),
                                         ("ps-t2", "ResourceBodyDiffuse")], False)
        self.assertTrue(reading.named)
        self.assertEqual(reading.regs, ["ps-t0", "ps-t1", "ps-t2"])
        self.assertTrue(reading.bindsRole("diffuse", " PS-T2 ", " ResourceBodyDiffuse"))
        self.assertTrue(reading.bindsRole("lightmap", "ps-t0", "ResourceBodyLightMap"))
        self.assertFalse(reading.bindsRole("diffuse", "ps-t0", "ResourceBodyLightMap"))
        self.assertFalse(reading.bindsRole("diffuse", "ps-t3", "ResourceBodyDiffuse"))      # not a register it was read at

    def test_TexRegLayout_Reading_bindsRole_atItsLayoutsRegisterOtherwise(self):
        reading = FRB.TexRegLayout.read([("ps-t0", "ResourceA")], False)
        self.assertFalse(reading.named)
        self.assertTrue(reading.bindsRole("diffuse", "ps-t0", "ResourceAnything"))
        self.assertFalse(reading.bindsRole("lightmap", "ps-t0", "ResourceA"))
        self.assertFalse(reading.bindsRole("normalmap", "ps-t0", "ResourceA"))             # the plain layout has none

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

    def test_TexFxLayout_isCall_anyCommandListUnderTexFx_ignoringCase(self):
        self.assertTrue(FRB.TexFxLayout.isCall(FRB.IniKeywords.TexFxFolder + "\\T.0"))
        self.assertTrue(FRB.TexFxLayout.isCall(" commandlist\\texfx\\Glow "))
        self.assertFalse(FRB.TexFxLayout.isCall(FRB.IniKeywords.ORFixPath))
        self.assertFalse(FRB.TexFxLayout.isCall(FRB.IniKeywords.TexFxFolder + "Other"))

    def test_TexFxLayout_isCall_onlyAPathThatStartsThere(self):
        self.assertFalse(FRB.TexFxLayout.isCall("CommandList\\Mod\\" + FRB.IniKeywords.TexFxFolder + "\\T.0"))

    def test_TexFxLayout_isCall_theFolderAloneNamesNoCommandList(self):
        self.assertFalse(FRB.TexFxLayout.isCall(FRB.IniKeywords.TexFxFolder + "\\"))
        self.assertIsNone(FRB.TexFxLayout.retarget(FRB.IniKeywords.TexFxFolder + "\\", True))

    def test_TexFxLayout_calledIn_anyRunLineOfTheFile(self):
        called = FRB.IniFile(txt = "[TextureOverrideBody]\nhash = 1a2b3c4d\n\n[CommandListNobodyRuns]\n"
                                   "run = CommandList\\TexFx\\T.0\n")
        commented = FRB.IniFile(txt = "[TextureOverrideBody]\nhash = 1a2b3c4d\n;run = CommandList\\TexFx\\T.0\n")
        otherKey = FRB.IniFile(txt = "[TextureOverrideBody]\nhash = 1a2b3c4d\n$x = CommandList\\TexFx\\T.0\n")
        self.assertTrue(FRB.TexFxLayout.calledIn(called))
        self.assertFalse(FRB.TexFxLayout.calledIn(commented))
        self.assertFalse(FRB.TexFxLayout.calledIn(otherKey))

    def test_texFxGuardKeys_hashFirstIndexAndTheWithdrawal(self):
        self.compareList(FRB.GIMIFixer.texFxGuardKeys("1a2b3c4d", "120"),
                         [(FRB.IniKeywords.Hash, "1a2b3c4d"), (FRB.IniKeywords.MatchFirstIndex, "120"),
                          (FRB.IniKeywords.TexFxUseDefaultShader, "-1")])

    def test_reflectionKeys_characterIBAndEveryObjectsRefs(self):
        keys = FRB.GIMIFixer.reflectionKeys()
        self.assertEqual(len(keys), 13)
        self.assertIn("$CharacterIB", keys)
        self.assertIn("ResourceRefHeadDiffuse", keys)
        self.assertIn("ResourceRefExtraNormalMap", keys)

    def test_faceMoves_onlyAFaceInTheOlderOrder(self):
        row = FRB.GraphCollect.Row.conditioned        # a made row is of the object ("", "")
        face = ("", "")
        moves = lambda rows, faceReg = "ps-t1": FRB.GIMIFixer.faceMoves(rows, face, faceReg)
        self.assertTrue(moves([row("ResourceFaceHeadDiffuse", None, "ps-t0"), row("ResourceFaceHeadLightMap", None, "ps-t1")]))
        self.assertTrue(moves([row("ResourceFaceHeadNormalMap", None, "ps-t0")]))       # one texture, older
        self.assertFalse(moves([row("ResourceFaceHeadLightMap", None, "ps-t0"), row("ResourceFaceHeadDiffuse", None, "ps-t1")]))
        self.assertFalse(moves([row("ResourceFaceHeadDiffuse", None, "ps-t1")]))         # nothing at ps-t0
        self.assertFalse(moves([row("ResourceFaceHeadDiffuse", None, "ps-t0")], ""))     # a face not carried
        self.assertFalse(moves([row("ResourceFaceHeadDiffuse", None, "ps-t0")], "ps-t0"))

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
        self.assertEqual((add.creator.width, add.creator.height), (4, 4))

    def test_TexEdit_filterAndCheck_readBack(self):
        darken = lambda texFile: None
        edit = self._S.TexEdit("head", "ps-t1", "DarkenDiffuse", darken, check = self._S.RegValChecks.isDiffuse)
        self.assertIs(edit.filter, darken)
        self.assertIs(edit.check, self._S.RegValChecks.isDiffuse)
        self.assertTrue(edit.check("ResourceHeadDiffuse"))
        self.assertFalse(edit.check("ResourceHeadLightMap"))
        self.assertIsNone(self._S.TexEdit("head", "ps-t1", "Edit", darken).check)

        edit.check = None
        self.assertIsNone(edit.check)
        brighten = lambda texFile: None
        edit.filter = brighten
        self.assertIs(edit.filter, brighten)

    def test_RegRef_checkReadsBack(self):
        isNormalMap = self._S.RegValChecks.isNormalMap
        ref = self._S.RegRef("ps-t0", isNormalMap)
        self.assertIs(ref.check, isNormalMap)
        self.assertTrue(ref.check("ResourceBodyNormalMap"))
        self.assertIsNone(self._S.RegRef("ps-t0").check)

    def test_RegRef_checkSurvivesARuleAndTheTable(self):
        isShadow = self._S.RegValChecks.isShadow
        rule = self._S.RegRemapRule(("ps-t1", [self._S.RegRef("ps-t3", isShadow)], False))
        self.assertIs(rule.to[0].check, isShadow)
        table = self._S.Table()
        table.removeRegs = [("head", ["ps-t2", self._S.RegRef("ps-t3", isShadow)])]
        table.remapRegs = [("body", [rule])]
        self.assertIs(table.removeRegs[0][1][1].check, isShadow)
        self.assertIsNone(table.removeRegs[0][1][0].check)
        self.assertIs(table.remapRegs[0][1][0].to[0].check, isShadow)

    def test_GIMISteps_sharedObjs(self):
        steps = FRB.GIMISteps
        self.assertEqual(steps.BufferObjs, [steps.IbObj, steps.BlendObj, steps.PositionObj, steps.TexcoordObj])
        self.assertEqual(steps.SharedObjs, ["ib", "blend", "position", "texcoord", "other", "face"])
        self.assertIn(steps.FaceObj, self._S.Table().hiddenObjs)

    def test_Table_diffuseEdits_handBackTheirFilters(self):
        edit = lambda texFile: None
        table = self._S.Table()
        table.diffuseEdits = {"body": [edit]}
        self.assertEqual(list(table.diffuseEdits), ["body"])
        self.assertIs(table.diffuseEdits["body"][0], edit)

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
        self.assertEqual((table.texcoordStride, table.texcoordPadFrom, table.sideMeshes), (0, -1, []))

    def test_Table_takesMergeAndSideFields(self):
        table = self._S.Table()
        table.texcoordStride, table.texcoordPadFrom = 20, 4
        table.sideMeshes = ["ib_face", "ib_headupper"]
        self.assertEqual((table.texcoordStride, table.texcoordPadFrom, table.sideMeshes), (20, 4, ["ib_face", "ib_headupper"]))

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
