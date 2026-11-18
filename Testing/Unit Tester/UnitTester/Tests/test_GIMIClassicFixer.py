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

    # ================== fixer ==================

    def test_fixer_buildsAFactory(self):
        self.assertEqual(type(self._S.fixer(self._S.Table())).__name__, "CppIniFixFactory")
