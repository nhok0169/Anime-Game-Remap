import sys
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class GIMIComponentBuildersTest(BaseUnitTest):
    """
    The Python face of the fields a skin's components take in a classic table (:class:`GIMIClassicFixer.Offset`,
    :class:`GIMIClassicFixer.SplitComponent`): the fixed-length fields their bindings convert
    """

    # Offset
    # -------------------------------------------------------------------------------------
    def test_offset_defaultsToNoMoveAndNoFade(self):
        offset = FRB.GIMIClassicFixer.Offset()
        self.assertEqual(list(offset.offset), [0.0, 0.0, 0.0])
        self.assertEqual(list(offset.fade), [0.0, 0.0])
        self.assertFalse(offset.onlyWithGameFace)

        offset.fade = [-0.0629, 1.4]
        self.assertAlmostEqual(offset.fade[0], -0.0629, places = 5)
        self.assertAlmostEqual(offset.fade[1], 1.4, places = 5)

    def test_offset_rejectsAWrongLengthSequence(self):
        offset = FRB.GIMIClassicFixer.Offset()
        with self.assertRaises(TypeError):
            offset.fade = [1.0, 2.0, 3.0]

    def test_splitComponent_offset_noneByDefault(self):
        component = FRB.GIMIClassicFixer.SplitComponent("Body")
        self.assertIsNone(component.offset)

        component.offset = FRB.GIMIClassicFixer.Offset([0.0, -0.01237, -0.00021], [1.22, 1.32], True)
        self.assertAlmostEqual(component.offset.offset[1], -0.01237, places = 6)
        self.assertAlmostEqual(component.offset.fade[1], 1.32, places = 5)
        self.assertTrue(component.offset.onlyWithGameFace)
