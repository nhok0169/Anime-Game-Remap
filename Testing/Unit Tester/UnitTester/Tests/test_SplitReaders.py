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
