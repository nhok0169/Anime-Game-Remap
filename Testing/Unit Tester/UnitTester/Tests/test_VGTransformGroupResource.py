import os
import shutil
import struct
import sys
import tempfile

from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


# a quarter turn about z, then a move of 10 along x
QUARTER = FRB.VGTransform([[0, -1, 0], [1, 0, 0], [0, 0, 1]], [10, 0, 0])


class VGTransformGroupResourceTest(BaseUnitTest):
    """
    Three vertices at (1, 0, 0): the first wholly on group 5, the second on none of it, the third half on it
    """

    def setUp(self):
        super().setUp()
        self._folder = tempfile.mkdtemp()
        self._position = os.path.join(self._folder, "Position.buf")
        self._blend = os.path.join(self._folder, "Blend.buf")
        self._fixed = os.path.join(self._folder, "Fixed.buf")
        self._vertex = struct.pack("<10f", 1, 0, 0,   1, 0, 0,   0, 0, 1, -1)

        with open(self._position, "wb") as file:
            file.write(self._vertex * 3)
        with open(self._blend, "wb") as file:
            for weights, groups in (((1, 0, 0, 0), (5, 0, 0, 0)), ((1, 0, 0, 0), (3, 5, 0, 0)), ((0.5, 0.5, 0, 0), (5, 3, 0, 0))):
                file.write(struct.pack("<4f4i", *weights, *groups))

    def tearDown(self):
        shutil.rmtree(self._folder, ignore_errors = True)
        super().tearDown()

    def _members(self, blend = None, position = None):
        return [FRB.IniFixResource("position", self._folder, position or self._position, self._fixed),
                FRB.IniResource("blend", self._folder, blend or self._blend)]

    def _vertices(self):
        with open(self._fixed, "rb") as file:
            data = file.read()
        return [struct.unpack("<10f", data[i: i + 40]) for i in range(0, len(data), 40)]

    def _assertClose(self, result, expected):
        self.assertEqual(len(result), len(expected))
        for a, b in zip(result, expected):
            self.assertAlmostEqual(a, b, places = 5)

    def test_wholeWeight_vertexTurnsAndMoves_directionsOnlyTurn(self):
        moved = FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: QUARTER}))
        self.assertEqual(moved, 2)
        self._assertClose(self._vertices()[0], (10, 1, 0,   0, 1, 0,   0, 0, 1, -1))

    def test_noWeight_vertexIsByteIdentical(self):
        FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: QUARTER}))
        with open(self._fixed, "rb") as file:
            self.assertEqual(file.read()[40:80], self._vertex)

    def test_halfWeight_vertexGoesHalfWay_directionKeepsItsLength(self):
        FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: QUARTER}))
        half = 0.5 ** 0.5
        self._assertClose(self._vertices()[2], (5.5, 0.5, 0,   half, half, 0,   0, 0, 1, -1))

    def test_poses_sharedVertexLandsWhereEachGroupAloneWouldCarryIt(self):
        # at the reference moment group 5's bone stands 4 higher and turned a quarter about z, group 3's is where it rests
        pose = [[0, -1, 0, 0], [1, 0, 0, 0], [0, 0, 1, 4]]
        FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: FRB.VGTransform(translation = [2, 0, 0], pose = pose)}))
        x, y, z = self._vertices()[2][:3]
        # the game: half of each bone's pose, on the vertex as it was written
        self._assertClose(((x - y) / 2, (x + y) / 2, z + 2), (0.5, 1.5, 2))
        self._assertClose(self._vertices()[0][:3], (3, 0, 0))

    def test_samePoses_changeNothing(self):
        pose = [[0, -1, 0, 7], [1, 0, 0, 0], [0, 0, 1, 4]]
        FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: QUARTER}))
        plain = self._vertices()
        FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: FRB.VGTransform(QUARTER.rotation, QUARTER.translation, pose), 3: FRB.VGTransform(pose = pose)}))
        for a, b in zip(self._vertices(), plain):
            self._assertClose(a, b)

    def test_posesThatCancelOut_vertexIsWrittenAsItWas(self):
        pose = [[-1, 0, 0, 0], [0, -1, 0, 0], [0, 0, -1, 0]]
        moved = FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: FRB.VGTransform(translation = [2, 0, 0], pose = pose)}))
        self.assertEqual(moved, 1)
        self._assertClose(self._vertices()[2], (1, 0, 0,   1, 0, 0,   0, 0, 1, -1))

    def test_defaultTransform_movesNothing(self):
        FRB.VGTransformGroupResource.transform(self._members(), FRB.VGTransformConfig({5: FRB.VGTransform()}))
        with open(self._fixed, "rb") as file:
            self.assertEqual(file.read(), self._vertex * 3)

    def test_unreadableBlend_positionsAreWrittenAsTheyWere(self):
        moved = FRB.VGTransformGroupResource.transform(self._members(blend = os.path.join(self._folder, "None.buf")), FRB.VGTransformConfig({5: QUARTER}))
        self.assertEqual(moved, 0)
        with open(self._fixed, "rb") as file:
            self.assertEqual(file.read(), self._vertex * 3)

    def test_unreadablePosition_nothingIsWritten(self):
        moved = FRB.VGTransformGroupResource.transform(self._members(position = os.path.join(self._folder, "None.buf")), FRB.VGTransformConfig({5: QUARTER}))
        self.assertIsNone(moved)
        self.assertFalse(os.path.exists(self._fixed))

    def test_group_fixesItsMembers(self):
        group = FRB.VGTransformGroupResource("rest", FRB.VGTransformConfig({5: QUARTER}))
        for name, member in zip(("position", "blend"), self._members()):
            group.addResource(name, member)
        group.fix()
        self._assertClose(self._vertices()[0][:3], (10, 1, 0))
