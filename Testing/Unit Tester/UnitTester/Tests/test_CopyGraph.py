import sys
import unittest

from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


# A body drawn through a command list: the graph from TextureOverrideBody reaches CommandListBody, not the head
SideIni = """
[TextureOverrideHead]
hash = 11111111
ib = ResourceHeadIB

[TextureOverrideBody]
hash = 00000000
match_first_index = 5670
run = CommandListBody

[CommandListBody]
ib = ref ResourceBodyIB
ps-t0 = ResourceBodyDiffuse
if $swapvar == 1
    ps-t1 = ResourceBodyLightMap
endif
drawindexed = auto

[ResourceHeadIB]
type = Buffer
format = DXGI_FORMAT_R32_UINT
filename = Head.ib

[ResourceBodyIB]
type = Buffer
format = DXGI_FORMAT_R32_UINT
filename = Body.ib

[ResourceBodyDiffuse]
filename = BodyDiffuse.dds

[ResourceBodyLightMap]
filename = BodyLightMap.dds
"""


class CopyGraphTest(unittest.TestCase):
    """:meth:`IniFile.copyGraph`: a section's call graph copied out of one .ini to paste into another"""

    def setUp(self):
        self._ini = FRB.IniFile(txt = SideIni)
        self._ini.getIfTemplates()

    def _lines(self, section):
        return [(key.strip(), value.strip()) for part in section.parts if hasattr(part, "entries") for key, value in part.entries()]

    def test_copiesTheRootAndWhatItReaches_inFileOrder(self):
        sections, _ = self._ini.copyGraph("TextureOverrideBody")
        self.assertEqual([name for name, _ in sections], ["TextureOverrideBody", "CommandListBody"])

    def test_renamesEachResourceItNames_withRefAndInBranches(self):
        sections, _ = self._ini.copyGraph("TextureOverrideBody")
        body = dict(sections)["CommandListBody"]
        self.assertEqual(self._lines(body), [("ib", "ref ResourceBodyIBRemapRef"), ("ps-t0", "ResourceBodyDiffuseRemapRef"),
                                             ("ps-t1", "ResourceBodyLightMapRemapRef"), ("drawindexed", "auto")])
        self.assertEqual(self._lines(dict(sections)["TextureOverrideBody"]),
                         [("hash", "00000000"), ("match_first_index", "5670"), ("run", "CommandListBody")])

    def test_returnsTheResourcesItNames_renamed_withAllTheirKeys(self):
        _, resources = self._ini.copyGraph("TextureOverrideBody")
        self.assertEqual(resources, [
            ("ResourceBodyDiffuseRemapRef", [("filename", "BodyDiffuse.dds")]),
            ("ResourceBodyIBRemapRef", [("type", "Buffer"), ("format", "DXGI_FORMAT_R32_UINT"), ("filename", "Body.ib")]),
            ("ResourceBodyLightMapRemapRef", [("filename", "BodyLightMap.dds")])])

    def test_theCopyIsDeep(self):
        sections, _ = self._ini.copyGraph("TextureOverrideBody")
        FRB.RegRemove({"ps-t0": None}).edit(dict(sections)["CommandListBody"].parts[0], "CommandListBody", None)
        self.assertIsNone(dict(sections)["CommandListBody"].firstVal("ps-t0"))
        self.assertEqual(self._ini.getIfTemplates()["CommandListBody"].firstVal("ps-t0").strip(), "ResourceBodyDiffuse")

    def test_takesAnotherSuffix(self):
        sections, resources = self._ini.copyGraph("TextureOverrideHead", "Adopted")
        self.assertEqual(self._lines(dict(sections)["TextureOverrideHead"])[1], ("ib", "ResourceHeadIBAdopted"))
        self.assertEqual([name for name, _ in resources], ["ResourceHeadIBAdopted"])

    def test_aMissingRoot_copiesNothing(self):
        self.assertEqual(self._ini.copyGraph("TextureOverrideNothing"), ([], []))
