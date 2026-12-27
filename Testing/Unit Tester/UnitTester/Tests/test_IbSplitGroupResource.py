import os
import shutil
import struct
import sys
import tempfile
import unittest

from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


GIMI_UV = [("COLOR", "R8G8B8A8_UNORM"), ("TEXCOORD", "R32G32_FLOAT")]


class IbSplitGroupResourceTest(BaseUnitTest):
    """
    An index buffer split by a texture: two triangles, the first on the left texel of a 2 x 1 texture (alpha 120), the second
    on the right one (alpha 10) -- one group writes the triangles whose texel is in its ranges, another the others
    """

    def setUp(self):
        super().setUp()
        self._folder = tempfile.mkdtemp()
        self._ib = os.path.join(self._folder, "Head.ib")
        self._uv = os.path.join(self._folder, "Texcoord.buf")
        self._texture = os.path.join(self._folder, "LightMap.dds")

        # 16-bit: triangle 0 is vertices 0 1 2, triangle 1 vertices 3 4 5
        with open(self._ib, "wb") as file:
            file.write(struct.pack("<6H", 0, 1, 2, 3, 4, 5))

        # a colour, then the UV: the first three vertices on the left texel, the last three on the right
        with open(self._uv, "wb") as file:
            for u in (0.25, 0.25, 0.25, 0.75, 0.75, 0.75):
                file.write(bytes(4) + struct.pack("<2f", u, 0.5))

        texture = FRB.CppTextureFile(self._texture)
        texture.setPixels(bytes([0, 0, 0, 120, 0, 0, 0, 10]), 2, 1)
        texture.save(compress = False)

    def tearDown(self):
        shutil.rmtree(self._folder, ignore_errors = True)
        super().tearDown()

    def _group(self, fixed, taken, texture = None, ranges = ((100, 150),)):
        ib = FRB.IniFixResource("buf", self._folder, self._ib, fixed)
        ib.keys = [("format", "DXGI_FORMAT_R16_UINT")]
        group = FRB.IbSplitGroupResource("split", FRB.IbSplitConfig(list(ranges), GIMI_UV, taken = taken))
        group.addResource("ib", ib)
        group.addResource("texcoord", FRB.IniResource("texcoord", self._folder, self._uv))
        group.addResource("texture", FRB.IniResource("texture", self._folder, texture or self._texture))
        return group

    def _indices(self, path):
        with open(path, "rb") as file:
            data = file.read()
        return list(struct.unpack(f"<{len(data) // 4}I", data))

    def test_taken_writesTheTrianglesOnTexelsInTheRanges_at32Bits(self):
        fixed = os.path.join(self._folder, "Taken.ib")
        self._group(fixed, True).fix()
        self.assertEqual(self._indices(fixed), [0, 1, 2, 3, 3, 3])          # the other triangle degenerate, in its place

    def test_rest_writesTheOthers(self):
        fixed = os.path.join(self._folder, "Rest.ib")
        self._group(fixed, False).fix()
        self.assertEqual(self._indices(fixed), [0, 0, 0, 3, 4, 5])

    def test_aSplitIsTwoGroups_whoseHalvesMakeTheWhole(self):
        taken, rest = os.path.join(self._folder, "Taken.ib"), os.path.join(self._folder, "Rest.ib")
        self._group(taken, True).fix()
        self._group(rest, False).fix()
        drawn = lambda path: [t for t in zip(*[iter(self._indices(path))] * 3) if len(set(t)) == 3]
        self.assertEqual(sorted(drawn(taken) + drawn(rest)), [(0, 1, 2), (3, 4, 5)])

    def test_eachHalfKeepsEveryTriangleInItsPlace_soADrawRangeOfTheSourceHolds(self):
        taken, rest = os.path.join(self._folder, "Taken.ib"), os.path.join(self._folder, "Rest.ib")
        self._group(taken, True).fix()
        self._group(rest, False).fix()
        self.assertEqual((len(self._indices(taken)), len(self._indices(rest))), (6, 6))
        self.assertEqual((self._indices(taken)[3:], self._indices(rest)[3:]), ([3, 3, 3], [3, 4, 5]))    # `drawindexed = 3, 3, 0`

    def test_noTexture_leavesEveryTriangleToTheRest(self):
        taken, rest = os.path.join(self._folder, "Taken.ib"), os.path.join(self._folder, "Rest.ib")
        missing = os.path.join(self._folder, "Missing.dds")
        self._group(taken, True, missing).fix()
        self._group(rest, False, missing).fix()
        self.assertEqual((self._indices(taken), self._indices(rest)), ([0, 0, 0, 3, 3, 3], [0, 1, 2, 3, 4, 5]))

    def test_anUnreadableIndexBuffer_writesNothing_andSaysSo(self):
        fixed = os.path.join(self._folder, "Taken.ib")
        os.remove(self._ib)
        self.assertFalse(self._group(fixed, True).fix())
        self.assertFalse(os.path.exists(fixed))

    def test_anUnreadableIndexBuffer_splitsToNone(self):
        group = self._group(os.path.join(self._folder, "Taken.ib"), True)
        os.remove(self._ib)
        self.assertIsNone(FRB.IbSplitGroupResource.split(list(group.resources.values()), group.config))

    def test_anEmptyIndexBuffer_writtenEmpty_andFixed(self):
        fixed = os.path.join(self._folder, "Taken.ib")
        open(self._ib, "wb").close()
        self.assertTrue(self._group(fixed, True).fix())
        self.assertEqual(os.path.getsize(fixed), 0)

    def test_split_countsWhatTheTestTookAndLeft(self):
        group = self._group(os.path.join(self._folder, "Taken.ib"), True, ranges = ((0, 255),))
        self.assertEqual(FRB.IbSplitGroupResource.split(list(group.resources.values()), group.config), (2, 0))

    def _byGroups(self, fixed, taken, blend = None, **config):
        ib = FRB.IniFixResource("buf", self._folder, self._ib, fixed)
        ib.keys = [("format", "DXGI_FORMAT_R16_UINT")]
        group = FRB.IbSplitGroupResource("split", FRB.IbSplitConfig(taken = taken, **config))
        group.addResource("ib", ib)
        group.addResource("blend", FRB.IniResource("blend", self._folder, blend or self._blend([(4, 1.0)] * 4 + [(16, 0.25)] + [(4, 1.0)])))
        return group

    def _blend(self, vertices):
        path = os.path.join(self._folder, "Blend.buf")
        with open(path, "wb") as file:
            for group, weight in vertices:
                file.write(struct.pack("<4f4I", weight, 1 - weight, 0, 0, group, 4, 16, 16))
        return path

    def test_groups_takeATriangleWithAnyCornerWeightedToOne(self):
        taken, rest = os.path.join(self._folder, "Taken.ib"), os.path.join(self._folder, "Rest.ib")
        self._byGroups(taken, True, groups = {16}).fix()
        self._byGroups(rest, False, groups = {16}).fix()
        self.assertEqual((self._indices(taken), self._indices(rest)), ([0, 0, 0, 3, 4, 5], [0, 1, 2, 3, 3, 3]))   # a slot of weight 0 on 16 takes nothing

    def test_groups_aWeightAtMinWeightTakesNothing(self):
        group = self._byGroups(os.path.join(self._folder, "Taken.ib"), True, groups = {16}, minWeight = 0.25)
        self.assertEqual(FRB.IbSplitGroupResource.split(list(group.resources.values()), group.config), (0, 2))

    def test_groups_noBlend_orATrianglePastItsVertices_goesToTheRest(self):
        missing = self._byGroups(os.path.join(self._folder, "Taken.ib"), True, os.path.join(self._folder, "Missing.buf"), groups = {16})
        self.assertEqual(FRB.IbSplitGroupResource.split(list(missing.resources.values()), missing.config), (0, 2))
        short = self._byGroups(os.path.join(self._folder, "Taken.ib"), True, self._blend([(16, 1.0)] * 4), groups = {16})
        self.assertEqual(FRB.IbSplitGroupResource.split(list(short.resources.values()), short.config), (1, 1))

    def test_config_groupDefaults(self):
        config = FRB.IbSplitConfig()
        self.assertEqual((config.groups, config.blendType, config.minWeight, config.ranges, config.texcoordLayout), (set(), "blend", 0.001, [], []))

    def test_config_defaults(self):
        config = FRB.IbSplitConfig([(1, 2)], GIMI_UV)
        self.assertEqual((config.taken, config.channel, config.texcoordType, config.textureType, config.uvElement),
                         (True, 3, "texcoord", "texture", "TEXCOORD"))

    def test_isARemapGroup(self):
        self.assertTrue(issubclass(FRB.IbSplitGroupResource, FRB.IniGroupedResource))
        self.assertTrue(issubclass(FRB.IbSplitGroupResource, FRB.RemapIniResourceMixin))


class ShaderOperandsTest(BaseUnitTest):
    """
    3DMigoto's shader operands (``vs``, ``ps``, ...) read with no ``$`` -- ``if vs != 037730.0`` keeps lines out of the outline
    passes ORFix tags
    """

    def test_operands(self):
        self.assertEqual(FRB.IfPredTokenizer.shaderOperands(), ["vs", "ps", "cs", "ds", "gs", "hs"])
        self.assertEqual(FRB.IniKeywords.ORFixOutlineFilter, "037730.0")

    def test_aShaderOperandIsReadAndWrittenBack(self):
        z3 = FRB.Z3Context()
        query = FRB.IfPredPart.getLogicQuery(FRB.ParseContext(f"vs != {FRB.IniKeywords.ORFixOutlineFilter}"), z3)
        self.assertIsNotNone(query)
        text = FRB.IfPredPart.getIfPredStr(query)
        self.assertIn("vs", text)
        self.assertFalse((query & ~FRB.IfPredPart.getLogicQuery(FRB.ParseContext(text), z3)).isSatisfiable())

    def test_aShaderOperandCombinesWithAVariable(self):
        z3 = FRB.Z3Context()
        query = FRB.IfPredPart.getLogicQuery(FRB.ParseContext("ps == 1 && $x == 2"), z3)
        self.assertIsNotNone(query)
        self.assertTrue(query.isSatisfiable())

    def test_anUnknownBareName_isStillNotAPredicate(self):
        self.assertIsNone(FRB.IfPredPart.getLogicQuery(FRB.ParseContext("vsx == 1"), FRB.Z3Context()))


class SkinListTableFieldsTest(BaseUnitTest):
    """
    The skin fields a list sets and the classic tables carry: a split slot, a slot kept out of the outline pass, and a
    component's pushes and shared groups on the merge
    """

    def test_classicFixerSlot_split(self):
        slot = FRB.GIMIClassicFixer.Slot("Hair", "head")
        self.assertEqual((slot.splitFrom, slot.splitRole, slot.splitRanges), ("", "lightmap", []))
        slot.splitFrom, slot.splitRanges = "Head", [(100, 150)]
        self.assertEqual((slot.splitFrom, slot.splitRanges), ("Head", [(100, 150)]))

    def test_classicFixerComponent_pushAwayAndSplitGroups(self):
        component = FRB.GIMIClassicFixer.Component("", "AetherHeavenMain", 26421)
        self.assertEqual((component.texcoordStride, component.pushAway, component.splitGroups), (12, [], {}))
        component.pushAway = [FRB.VGPushAway([99], (0.0, 0.0, 0.0), 0.1, 0, (0.0, 0.0))]
        component.splitGroups = {99: [(42, 0.5), (43, 0.5)]}
        self.assertEqual((len(component.pushAway), component.splitGroups), (1, {99: [(42, 0.5), (43, 0.5)]}))

    def test_classicFixerTable_notOutlined(self):
        table = FRB.GIMIClassicFixer.Table()
        self.assertEqual(table.notOutlined, [])
        table.notOutlined = [("Body", "B")]
        self.assertEqual(table.notOutlined, [("Body", "B")])

    def test_mergeSpecAndFiles_carryTheirPushesAndSharedGroups(self):
        spec = FRB.VGMergeComponentSpec("Body", {})
        spec.splitGroups = {1: [(2, 0.5), (3, 0.5)]}
        files = FRB.VGMergeComponentFiles(spec)
        files.pushAway = [FRB.VGPushAway([1], (0.0, 0.0, 0.0), 0.1, 0, (0.0, 0.0))]
        self.assertEqual((files.spec.splitGroups, len(files.pushAway)), ({1: [(2, 0.5), (3, 0.5)]}, 1))


if __name__ == "__main__":
    unittest.main()
