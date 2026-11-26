import sys
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class GIMIComponentBuildersTest(BaseUnitTest):
    """
    The Python face of :class:`GIMIComponentFixerConfig` -- the config a prototype hands to
    :func:`makeGIMIComponentFixer`: the callables and fixed-length fields its binding converts
    """

    # lightMapEdit
    # -------------------------------------------------------------------------------------
    def test_lightMapEdit_readsBackTheSameCallable(self):
        def lightMapEdit(diffusePath):
            return None

        config = FRB.GIMIComponentFixerConfig()
        self.assertIsNone(config.lightMapEdit)

        config.lightMapEdit = lightMapEdit
        self.assertIs(config.lightMapEdit, lightMapEdit)

        config.lightMapEdit = None
        self.assertIsNone(config.lightMapEdit)

    def test_lightMapEdit_rejectsANonCallable(self):
        config = FRB.GIMIComponentFixerConfig()
        with self.assertRaises(TypeError):
            config.lightMapEdit = "notCallable"

    # positionOffsetFade
    # -------------------------------------------------------------------------------------
    def test_positionOffsetFade_defaultsToNoFade(self):
        component = FRB.GIMIComponentFixerConfig.Component()
        self.assertEqual(list(component.positionOffsetFade), [0.0, 0.0])

        component.positionOffsetFade = [-0.0629, 1.4]
        self.assertAlmostEqual(component.positionOffsetFade[0], -0.0629, places = 5)
        self.assertAlmostEqual(component.positionOffsetFade[1], 1.4, places = 5)

    def test_positionOffsetFade_rejectsAWrongLengthSequence(self):
        component = FRB.GIMIComponentFixerConfig.Component()
        with self.assertRaises(TypeError):
            component.positionOffsetFade = [1.0, 2.0, 3.0]
