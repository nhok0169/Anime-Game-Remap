import os
import shutil
import sys
import tempfile
import unittest

from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


Ini = """
[TextureOverrideBody]
hash = 00000000
ib = ResourceBodyIB
vb1 = ResourceNoFile

[ResourceBodyIB]
type = Buffer
format = DXGI_FORMAT_R16_UINT
filename = .\\Sub\\Body.ib

[ResourceNoFile]
type = Buffer

[ResourceBlank]
filename =
"""


class SplitReadersTest(unittest.TestCase):
    """What a split reads off a mod: the file a binding names (:meth:`IniFile.resourcePath`), an index buffer's width
    (:meth:`IbFile.bytesPerIndexOf`), and what the file's split groups keep (:meth:`VGSplitGroupResource.keptVertices`,
    :meth:`VGSplitGroupResource.remapDrawRange`)"""

    def setUp(self):
        self._folder = tempfile.mkdtemp()
        self._path = os.path.join(self._folder, "mod.ini")
        with open(self._path, "w", encoding = "utf-8") as f:
            f.write(Ini)
        self._ini = FRB.IniFile(file = self._path)
        self._ini.getIfTemplates()

    def tearDown(self):
        shutil.rmtree(self._folder, ignore_errors = True)

    def test_resourcePath_absoluteFromTheFilesFolder(self):
        expected = os.path.normcase(os.path.normpath(os.path.join(self._folder, "Sub", "Body.ib")))
        for binding in ["ResourceBodyIB", "ref ResourceBodyIB", "  resourcebodyib  "]:
            path = self._ini.resourcePath(binding)
            self.assertIsNotNone(path, binding)
            self.assertEqual(os.path.normcase(os.path.normpath(path)), expected)

    def test_resourcePath_noneWithoutAFile(self):
        for binding in ["", "null", "NULL", "ResourceMissing", "ResourceNoFile", "ResourceBlank"]:
            self.assertIsNone(self._ini.resourcePath(binding), binding)

    def test_resourcePath_elsewhere(self):
        elsewhere = [("ResourceAdopted", [("filename", "Other\\Adopted.buf")])]
        self.assertIsNone(self._ini.resourcePath("ResourceAdopted"))
        path = self._ini.resourcePath("ResourceAdopted", elsewhere)
        self.assertEqual(os.path.normcase(os.path.normpath(path)),
                         os.path.normcase(os.path.normpath(os.path.join(self._folder, "Other", "Adopted.buf"))))

    def test_bytesPerIndexOf(self):
        self.assertEqual(FRB.IbFile.bytesPerIndexOf(self._ini.resourceKVPs("ResourceBodyIB")), 2)
        self.assertEqual(FRB.IbFile.bytesPerIndexOf([("format", "DXGI_FORMAT_R32_UINT")]), 4)
        self.assertEqual(FRB.IbFile.bytesPerIndexOf([("Format", " dxgi_format_r16_uint ")]), 2)
        self.assertEqual(FRB.IbFile.bytesPerIndexOf([]), 4)
        # the first format decides
        self.assertEqual(FRB.IbFile.bytesPerIndexOf([("format", "DXGI_FORMAT_R32_UINT"), ("format", "DXGI_FORMAT_R16_UINT")]), 4)
        # ...read as the format overload reads one
        self.assertEqual(FRB.IbFile.bytesPerIndexOf("DXGI_FORMAT_R16_UINT"), 2)
        self.assertEqual(FRB.IbFile.bytesPerIndexOf(""), 4)

    def test_splitGroupReaders_noGroups(self):
        self.assertIsNone(FRB.VGSplitGroupResource.keptVertices(self._ini, "Body"))
        # no group splits the ib: the draw as written; a draw that is no numbered range, unchanged
        self.assertEqual(FRB.VGSplitGroupResource.remapDrawRange(self._ini, "Body", "a.ib", "9, 3, 0"), "9, 3, 0")
        self.assertEqual(FRB.VGSplitGroupResource.remapDrawRange(self._ini, "Body", "a.ib", "auto"), "auto")

    def test_settingsAsConstructorArguments(self):
        edit = lambda line: line
        group = FRB.VGSplitGroupResource("group", component = "Body", ibBytesPerIndex = {"a.ib": 2},
                                         pushAway = [FRB.VGPushAway([0], [-1.0, 0.0, 0.0], 0.5)], mirrorLineEdit = edit,
                                         mirrorOffset = 0.25, mirrorBackUV = True, innerOutline = FRB.InnerLayerOutline(),
                                         innerOutlineIbs = [1])
        self.assertEqual(group.ibBytesPerIndex, {"a.ib": 2})
        self.assertEqual(len(group.pushAway), 1)
        self.assertIs(group.mirrorLineEdit, edit)
        self.assertEqual(group.mirrorOffset, 0.25)
        self.assertTrue(group.mirrorBackUV)
        self.assertIsNotNone(group.innerOutline)
        self.assertEqual(group.innerOutlineIbs, [1])

        spec = FRB.VGComponentSpec("Body", {0: 1}, splitGroups = {3: [(1, 0.6), (2, 0.4)]}, mirroredIbs = [0], mirrorBackedReach = 0.5)
        self.assertEqual(spec.splitGroups, {3: [(1, 0.6), (2, 0.4)]})
        self.assertEqual(spec.mirroredIbs, [0])
        self.assertEqual(spec.mirrorBackedReach, 0.5)

        gated = FRB.GraphFilter([(0, "", "body")], lambda *args: False, removeEmptied = True, onlyWhen = "unkept Body",
                                onlyWhenKey = ("", "body"))
        self.assertEqual(gated.onlyWhen, "unkept Body")
        self.assertEqual(tuple(gated.onlyWhenKey), ("", "body"))

    def test_resGroupCollect_onlyWhenAsConstructorArguments(self):
        collect = FRB.ResGroupCollect([], {}, {}, {}, onlyWhen = "plainLayout", onlyWhenKey = ("", "head"))
        self.assertEqual(collect.onlyWhen, "plainLayout")
        self.assertEqual(tuple(collect.onlyWhenKey), ("", "head"))
        self.assertEqual(FRB.ResGroupCollect([], {}, {}, {}).onlyWhen, "")

    def test_classicFiles_textureObject(self):
        P = FRB.GIMIClassicParser
        table = P.Table(0, "Char", "4_0", "Char", ["head", "body"], 12)
        table.objRegs = [P.ObjRegs("head", "ps-t1", "ps-t2", "ps-t0")]
        textures = {(f.obj, f.role): tuple(f.texture) for f in P.files(table)}
        self.assertEqual(textures[("head", "normalmap")], ("", "tex_head_normalmap"))
        self.assertEqual(textures[("head", "diffuse")], ("", "tex_head_diffuse"))
        self.assertEqual(textures[("body", "lightmap")], ("", "tex_body_lightmap"))
        # a buffer or an index buffer stands for no texture
        self.assertEqual(textures[("head", "ib")], ("", ""))
        self.assertEqual(textures[("blend", "blend")], ("", ""))

    def test_tables_everyFieldAsKeywordArgument(self):
        P, F = FRB.GIMIClassicParser, FRB.GIMIClassicFixer
        source = P.Table(0, "Char", "4_0", "Char", ["head", "body"], 20, bindRecolours = True, positionStride = 40)
        self.assertEqual((source.folder, source.drawnObjs, source.texcoordStride), ("Char", ["head", "body"], 20))
        self.assertTrue(source.bindRecolours)
        self.assertEqual(source.positionStride, 40)

        edit = lambda line: line
        table = F.Table(splitObjs = ["head", "body"], hiddenObjs = set(), copyPreamble = "; merged", splitTexcoordLine = edit)
        self.assertEqual(table.splitObjs, ["head", "body"])
        self.assertEqual(len(table.hiddenObjs), 0)
        self.assertEqual(table.copyPreamble, "; merged")
        self.assertEqual(table.splitTexcoordLine(b"ab"), b"ab")
        # with none given, the defaults
        self.assertEqual(F.Table().splitObjs, [])
        self.assertEqual(set(F.Table().hiddenObjs), {"face"})
        # a keyword naming no field
        with self.assertRaises(AttributeError):
            F.Table(splitObject = ["head"])
        with self.assertRaises(AttributeError):
            P.Table(0, "Char", "4_0", "Char", [], 12, bindRecolour = True)

    def test_splitComponent_everyFieldAsConstructorArgument(self):
        F = FRB.GIMIClassicFixer
        push = FRB.VGPushAway([0], [-1.0, 0.0, 0.0], 0.5)
        component = F.SplitComponent("Main", "SkinMain", "Head", "0", normalMap = True, face = True, texcoordStride = 12,
                                     registers = ["ps-t0"], objSlots = {"body": ("Head", "43092")}, standIns = {91: 0},
                                     overlapRings = 2, splitGroups = {3: [(1, 0.6), (2, 0.4)]}, pushAway = [push], vgComponent = "",
                                     mirroredObjs = ["dress"], mirrorOffset = 0.01, mirrorBackedReach = 0.02, mirrorBackUV = True,
                                     innerOutlineObjs = ["head"], dropTexFx = True, seeThrough = 0.5)
        self.assertEqual((component.name, component.slot, component.objSlots), ("Main", "Head", {"body": ("Head", "43092")}))
        self.assertEqual(component.standIns, {91: 0})
        self.assertEqual(component.overlapRings, 2)
        self.assertEqual(component.splitGroups, {3: [(1, 0.6), (2, 0.4)]})
        self.assertEqual(len(component.pushAway), 1)
        self.assertEqual(component.vgComponent, "")
        self.assertEqual(component.mirroredObjs, ["dress"])
        self.assertAlmostEqual(component.mirrorOffset, 0.01)
        self.assertAlmostEqual(component.mirrorBackedReach, 0.02)
        self.assertTrue(component.mirrorBackUV and component.dropTexFx)
        self.assertEqual(component.innerOutlineObjs, ["head"])
        self.assertAlmostEqual(component.seeThrough, 0.5)

        # the defaults are the struct's
        plain = F.SplitComponent("Eye")
        self.assertIsNone(plain.vgComponent)
        self.assertIsNone(plain.offset)
        self.assertAlmostEqual(plain.mirrorOffset, 0.005)
        self.assertEqual((plain.standIns, plain.innerOutlineObjs, plain.seeThrough), ({}, [], 0.0))
