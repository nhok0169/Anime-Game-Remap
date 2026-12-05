import os
import sys
import tempfile
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class NeuvilletteTemplateOptionsTest(BaseUnitTest):
    """
    The options the Neuvillette <-> NeuvilletteMelusent pair added, at the binding (on
    :class:`GIMIClassicFixer.SplitComponent` and the parser's table since the split rows): each field's default is the
    behaviour every earlier config was confirmed with (so no compiled character moved), and each one set from Python
    reads back. The behaviour behind them is pinned by the compiled pair's A/B against its
    prototypes and by ``core/tests/VGComponentMerge_test.cpp``; the merge's texcoord floor is checked here too,
    because a stride is only visible in the bytes
    """

    def test_objDownloadRegs_coverRegs(self):
        regs = FRB.GIMIClassicParser.ObjRegs("head")
        self.assertEqual(regs.coverRegs, [])

        regs = FRB.GIMIClassicParser.ObjRegs("head", "ps-t0", "ps-t1", "", ["ps-t0", "ps-t1", "ps-t2"])
        self.assertEqual(regs.coverRegs, ["ps-t0", "ps-t1", "ps-t2"])
        regs.coverRegs = ["ps-t1"]
        self.assertEqual(regs.coverRegs, ["ps-t1"])

    def test_splitComponent_objSlots(self):
        component = FRB.GIMIClassicFixer.SplitComponent("Main")
        self.assertEqual(component.objSlots, {})
        component.objSlots = {"dress": ("B", "46620")}
        self.assertEqual(component.objSlots, {"dress": ("B", "46620")})

    def test_splitComponent_seamOptions(self):
        # all off by default: the plain-majority split every earlier config was confirmed with
        component = FRB.GIMIClassicFixer.SplitComponent("Bang")
        self.assertEqual((component.standIns, component.overlapRings), ({}, 0))
        component.standIns = {32: 85, 35: 73}
        component.overlapRings = 1
        self.assertEqual(component.standIns, {32: 85, 35: 73})
        self.assertEqual(component.overlapRings, 1)

    def test_splitComponent_dropTexFx(self):
        # off by default: a mod's TexFx lines are carried as before
        component = FRB.GIMIClassicFixer.SplitComponent("Main")
        self.assertFalse(component.dropTexFx)
        component.dropTexFx = True
        self.assertTrue(component.dropTexFx)

    def test_splitComponent_seeThrough(self):
        # 0 by default: a draw the mod's TexFx mask marks see-through stays opaque, as before
        component = FRB.GIMIClassicFixer.SplitComponent("Main")
        self.assertEqual(component.seeThrough, 0.0)
        component.seeThrough = 0.9
        self.assertAlmostEqual(component.seeThrough, 0.9, places = 6)

    def test_splitComponent_mirroredObjs(self):
        # empty by default: no object gets an inner layer
        component = FRB.GIMIClassicFixer.SplitComponent("Main")
        self.assertEqual(component.mirroredObjs, [])
        self.assertAlmostEqual(component.mirrorOffset, 0.005, places = 6)
        component.mirroredObjs = ["dress"]
        component.mirrorOffset = 0.002
        self.assertEqual(component.mirroredObjs, ["dress"])
        self.assertAlmostEqual(component.mirrorOffset, 0.002, places = 6)

    def test_parserTable_sideMeshes(self):
        # empty by default: no earlier table classifies a side mesh
        table = FRB.GIMIClassicParser.Table()
        self.assertEqual(table.sideMeshes, [])
        table.sideMeshes = ["ib_face", "ib_headupper"]
        self.assertEqual(table.sideMeshes, ["ib_face", "ib_headupper"])

    def test_mergeComponentFiles_positionLineEdit(self):
        files = FRB.VGMergeComponentFiles(FRB.VGMergeComponentSpec("Eye", FRB.VGRemap({})))
        self.assertIsNone(files.positionLineEdit)
        files.positionLineEdit = lambda line: line[::-1]
        self.assertEqual(files.positionLineEdit(b"\x01\x02\x03"), b"\x03\x02\x01")

    def test_splitComponent_splitGroups(self):
        component = FRB.GIMIClassicFixer.SplitComponent("Main")
        self.assertEqual(component.splitGroups, {})
        component.splitGroups = {49: [(0, 0.75), (23, 0.25)]}
        self.assertEqual(component.splitGroups, {49: [(0, 0.75), (23, 0.25)]})

    # ---- the side meshes, as both templates write them ----

    SideMeshIni = "\n".join(["[TextureOverrideNFace]", "hash = 24f8b383", "ib = null", "", "; a trailing comment", "",
                              "[TextureOverrideNEyebrows]", "hash = f151ddf7", "ib = null", "",
                              "[TextureOverrideOther]", "hash = 12345678", "ib = null", ""])

    def test_sideMeshes_reissuedOnTheTargetsHash(self):
        out = FRB.SideMeshes.build(self.SideMeshIni, FRB.Hashes(), "Neuvillette", None, ["ib_face", "ib_headupper"],
                                   "NeuvilletteMelusent", None)
        self.assertIn("[TextureOverrideNFaceNeuvilletteMelusentRemap]\nhash = 97cd1620\nib = null\n", out)
        self.assertNotIn("a trailing comment", out)
        # the eyebrows are shared (the same hash on both), and a hash that is no side mesh is none of this
        self.assertNotIn("NEyebrows", out)
        self.assertNotIn("TextureOverrideOther", out)

    def test_sideMeshes_bothWaysAndNothingWithoutTypes(self):
        back = "[TextureOverrideMask]\nhash = 81780578\nib = null\n"
        out = FRB.SideMeshes.build(back, FRB.Hashes(), "NeuvilletteMelusent", None, ["ib_face", "ib_headupper"], "Neuvillette", None)
        self.assertIn("hash = 8559c8e2", out)
        self.assertEqual(FRB.SideMeshes.build(back, FRB.Hashes(), "NeuvilletteMelusent", None, [], "Neuvillette", None), "")

    def _component(self, name, texcoordStride, fill):
        spec = FRB.VGMergeComponentSpec(name, FRB.VGRemap({0: 5}))
        return FRB.VGMergeComponent(spec, [[1.0, 0.0, 0.0, 0.0]] * 2, [[0, 0, 0, 0]] * 2, bytes(2 * 40),
                                    bytes([fill]) * (2 * texcoordStride))

    def test_merge_texcoordFloor_padsEveryLineAtItsEnd(self):
        merge = FRB.VGComponentMerge([self._component("", 12, 0xAA), self._component("Coat", 12, 0xBB)], 20)

        self.assertEqual(merge.stats.texcoordStride, 20)
        self.assertEqual(len(merge.texcoord), 4 * 20)
        self.assertEqual(merge.texcoord[:20], bytes([0xAA]) * 12 + bytes(8))
        self.assertEqual(merge.texcoord[40:60], bytes([0xBB]) * 12 + bytes(8))

    def test_merge_texcoordFloor_isNeverACut(self):
        merge = FRB.VGComponentMerge([self._component("", 12, 0xAA)], 8)
        self.assertEqual(merge.stats.texcoordStride, 12)

        # and without one, the widest component's, as before
        merge = FRB.VGComponentMerge([self._component("", 12, 0xAA), self._component("Coat", 8, 0xBB)])
        self.assertEqual(merge.stats.texcoordStride, 12)

    def test_mergeGroupResource_ibBytesPerIndex(self):
        group = FRB.VGMergeGroupResource("YelanTranquilYelanBuffers")
        self.assertEqual(group.ibBytesPerIndex, {})
        group.ibBytesPerIndex = {"C:/mod/BangA.ib": 2}
        self.assertEqual(group.ibBytesPerIndex, {"C:/mod/BangA.ib": 2})

    @staticmethod
    def _writeBytes(path, size):
        with open(path, "wb") as f:
            f.write(bytes(size))

    def test_mergeGroupResource_indexCountOf(self):
        with tempfile.TemporaryDirectory() as folder:
            wide, narrow = os.path.join(folder, "Body.ib"), os.path.join(folder, "Bang.ib")
            self._writeBytes(wide, 4 * 9)
            self._writeBytes(narrow, 2 * 6)
            group = FRB.VGMergeGroupResource("YelanTranquilYelanBuffers")
            group.ibBytesPerIndex = {narrow: 2}
            group.indexCounts = {"C:/game/EyeRemapDL.ib": 12}

            self.assertEqual(group.indexCountOf(wide), 9)
            self.assertEqual(group.indexCountOf(narrow), 6)
            self.assertEqual(group.indexCountOf("C:/game/EyeRemapDL.ib"), 12)
            self.assertEqual(group.indexCountOf("C:/nowhere.ib"), 0)

            # a file on disk is read, not the configured count
            group.indexCounts = {wide: 100}
            self.assertEqual(group.indexCountOf(wide), 9)

    def test_mergeGroupResource_drawsOf(self):
        with tempfile.TemporaryDirectory() as folder:
            bang, eye = os.path.join(folder, "Bang.ib"), os.path.join(folder, "Eye.ib")
            self._writeBytes(bang, 4 * 9)
            self._writeBytes(eye, 4 * 6)
            group = FRB.VGMergeGroupResource("YelanTranquilYelanBuffers")

            draws = group.drawsOf(FRB.VGMergeObject(bang, [("Bang", bang), ("Eye", eye)]))
            self.assertEqual([(d.component, d.path, d.count, d.start) for d in draws], [("Bang", bang, 9, 0), ("Eye", eye, 6, 9)])

            # a member null in this state draws nothing and takes no room
            draws = group.drawsOf(FRB.VGMergeObject(bang, [("Bang", ""), ("Eye", eye)]))
            self.assertEqual([(d.component, d.count, d.start) for d in draws], [("Eye", 6, 0)])

            # any unknown count: no draws at all, rather than a guessed offset for the members after it
            self.assertEqual(group.drawsOf(FRB.VGMergeObject(bang, [("Bang", bang), ("Eye", "C:/nowhere.ib")])), [])

    def test_mergeGroupResource_texcoordStride(self):
        group = FRB.VGMergeGroupResource("NeuvilletteMelusentNeuvilletteBuffers")
        self.assertEqual(group.texcoordStride, 0)
        group.texcoordStride = 20
        self.assertEqual(group.texcoordStride, 20)

    # ---- every setting of the merge is a constructor argument too ----

    def test_mergeComponentSpec_splitGroupsArgument(self):
        self.assertEqual(FRB.VGMergeComponentSpec("Body", {1: 2}).splitGroups, {})
        spec = FRB.VGMergeComponentSpec("Body", {1: 2}, splitGroups = {3: [(4, 0.6), (5, 0.4)]})
        self.assertEqual(spec.splitGroups, {3: [(4, 0.6), (5, 0.4)]})

    def test_mergeComponentFiles_editArguments(self):
        spec = FRB.VGMergeComponentSpec("Eye", FRB.VGRemap({}))
        files = FRB.VGMergeComponentFiles(spec, vertexCount = 7, positionLineEdit = lambda line: line[::-1],
                                          pushAway = [FRB.VGPushAway([3], [0.0, 1.0, 0.0], 0.05)])
        self.assertEqual(files.vertexCount, 7)
        self.assertEqual(files.positionLineEdit(b""), b"")
        self.assertEqual([p.groups for p in files.pushAway], [[3]])

        files = FRB.VGMergeComponentFiles(spec)
        self.assertIsNone(files.positionLineEdit)
        self.assertEqual(files.pushAway, [])

    def test_mergeGroupResource_texcoordArguments(self):
        group = FRB.VGMergeGroupResource("LumineHeavenLumineBuffers", texcoordStride = 20, texcoordPadFrom = 4)
        self.assertEqual((group.texcoordStride, group.texcoordPadFrom), (20, 4))
        group = FRB.VGMergeGroupResource("LumineHeavenLumineBuffers")
        self.assertEqual((group.texcoordStride, group.texcoordPadFrom), (0, -1))
