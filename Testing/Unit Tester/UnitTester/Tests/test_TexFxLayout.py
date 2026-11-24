import sys
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class TexFxLayoutTest(BaseUnitTest):
    """
    TexFx's per-layout calls: ``.0`` for a part with no normal map, ``.1`` for one with it at ``ps-t0``, and the
    unsuffixed aliases of each family
    """

    T0 = "CommandList\\TexFx\\T.0"
    T1 = "CommandList\\TexFx\\T.1"

    # ================================================
    # =================== calls ======================

    def test_calls_oneCallPerFamily_inTheLayoutAsked(self):
        plain, normal = FRB.TexFxLayout.calls(False), FRB.TexFxLayout.calls(True)
        self.assertEqual(len(plain), len(normal))
        self.assertEqual(plain[0], self.T0)
        self.assertEqual(normal[0], self.T1)
        self.assertTrue(all(call.endswith(".0") for call in plain))
        self.assertTrue(all(call.endswith(".1") for call in normal))
        self.assertEqual([call[:-2] for call in plain], [call[:-2] for call in normal])

    # ================================================
    # ================== retarget ====================

    def test_retarget_otherLayout_isThatLayoutsCall(self):
        self.assertEqual(FRB.TexFxLayout.retarget(self.T1, False), self.T0)
        self.assertEqual(FRB.TexFxLayout.retarget(self.T0, True), self.T1)

    def test_retarget_sameLayout_isNone(self):
        self.assertIsNone(FRB.TexFxLayout.retarget(self.T0, False))
        self.assertIsNone(FRB.TexFxLayout.retarget(self.T1, True))

    def test_retarget_unsuffixedAlias_isItsLayout(self):
        self.assertEqual(FRB.TexFxLayout.retarget("CommandList\\TexFx\\T", True), self.T1)
        self.assertIsNone(FRB.TexFxLayout.retarget("CommandList\\TexFx\\T", False))
        self.assertEqual(FRB.TexFxLayout.retarget("CommandList\\TexFx\\TN", False), "CommandList\\TexFx\\TN.0")

    def test_retarget_caseInsensitive(self):
        self.assertEqual(FRB.TexFxLayout.retarget("  commandlist\\texfx\\t.1 ", False), self.T0)

    def test_retarget_notATexFxCall_isNone(self):
        self.assertIsNone(FRB.TexFxLayout.retarget("CommandList\\global\\ORFix\\NNFix", False))
        self.assertIsNone(FRB.TexFxLayout.retarget("CommandList\\TexFx\\Unknown.1", False))

    # ================================================
    # ============ as a RegNewVals step ==============

    def test_switches_bound_areTheSameEditsAsTheirRetargets(self):
        part = FRB.IfContentPart({"run": [(0, self.T1), (1, "CommandList\\TexFx\\C.0"),
                                           (2, "CommandList\\global\\ORFix\\NNFix")]}, 0)
        switches = FRB.TexFxLayout.switches(False)
        self.assertEqual(len(switches), len(FRB.TexFxLayout.calls(False)))
        for switch in switches:
            switch.edit(part, "TextureOverrideTest", None)
        self.assertEqual([value for _, value in part.entries()],
                         [self.T0, "CommandList\\TexFx\\C.0", "CommandList\\global\\ORFix\\NNFix"])

    def test_switches_movesOnlyCallsOfTheOtherLayout(self):
        part = FRB.IfContentPart({"run": [(0, self.T1), (1, "CommandList\\TexFx\\C.0"),
                                           (2, "CommandList\\global\\ORFix\\NNFix")]}, 0)
        for call in FRB.TexFxLayout.calls(False):
            switch = FRB.RegNewVals({"run": FRB.ReplaceIf(call, lambda value, modType, call = call:
                                                                 FRB.TexFxLayout.retarget(value, False) == call)})
            switch.edit(part, "TextureOverrideTest", None)

        self.assertEqual([value for _, value in part.entries()],
                         [self.T0, "CommandList\\TexFx\\C.0", "CommandList\\global\\ORFix\\NNFix"])
