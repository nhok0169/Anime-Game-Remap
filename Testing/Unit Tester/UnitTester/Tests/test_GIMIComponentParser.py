import os
import sys
import tempfile

from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class GIMIComponentParserTest(BaseUnitTest):
    """
    The Python face of :class:`GIMIComponentParser` -- the parser of a GI skin of several components, as one list over
    the skin's table -- and the two pieces of API it brought: the records a GI parser files for its fixer
    (:class:`GIMISteps`) crossing into the parse data's variables as the C++ lists the fixer reads, and
    :attr:`RegFillMissing.bindBefore`.
    """

    def setUp(self):
        self._P = FRB.GIMIComponentParser

    def _slot(self, name, index, diffuseReg, lightMapReg, normalMapReg = "", donor = ""):
        slot = self._P.Slot()
        slot.name, slot.index = name, index
        slot.diffuseReg, slot.lightMapReg, slot.normalMapReg = diffuseReg, lightMapReg, normalMapReg
        slot.noTextures, slot.textureDonor = bool(donor), donor
        return slot

    def _component(self, name, modTypeName, texcoordStride, vertexCount, slots):
        component = self._P.Component()
        component.name, component.modTypeName = name, modTypeName
        component.texcoordStride, component.vertexCount, component.slots = texcoordStride, vertexCount, slots
        return component

    # YelanTranquil's table, as her compiled row has it
    def _yelanTranquil(self):
        table = self._P.Table()
        table.modTypeId = FRB.ModTypeId.YelanTranquil
        table.downloadCharFolder, table.downloadVersionFolder, table.downloadPrefix = "YelanTranquil", "5_7", "YelanTranquil"
        table.components = [
            self._component("Body", "YelanTranquilBody", 20, 25954, [self._slot("A", "0", "ps-t1", "ps-t2", "ps-t0"),
                                                                     self._slot("B", "53631", "ps-t1", "ps-t2", "ps-t0"),
                                                                     self._slot("C", "67374", "ps-t0", "ps-t1")]),
            self._component("Bang", "YelanTranquilBang", 20, 2256, [self._slot("A", "0", "ps-t1", "ps-t2", "ps-t0", "Body;A")]),
            self._component("Eye", "YelanTranquilEye", 12, 120, [self._slot("A", "0", "ps-t0", "ps-t1", "", "Body;A")])]
        return table

    # ================== Table ==================

    def test_Table_defaults(self):
        table = self._P.Table()
        self.assertEqual((table.positionStride, table.blendStride, table.downloadsByName), (40, 32, False))
        self.assertEqual(self._P.Slot().diffuseReg, "ps-t0")
        self.assertEqual(self._P.Component().texcoordStride, 20)

    # ================== files ==================

    def test_files_perSlotThenTheComponentsBuffers_noFace(self):
        files = self._P.files(self._yelanTranquil())
        body = [(f.component, f.obj, f.reg, f.name) for f in files if f.component == "Body"]
        self.compareList(body[:4], [("Body", "A", "ps-t0", "BodyANormalMap"), ("Body", "A", "ps-t1", "BodyADiffuse"),
                                    ("Body", "A", "ps-t2", "BodyALightMap"), ("Body", "A", "ib", "BodyAIb")])
        self.compareList([f.obj for f in files if f.component == "Body"][-3:], ["blend", "position", "texcoord"])
        self.assertFalse(any(f.obj == "face" for f in files))

    def test_files_aSlotWithNoTexturesDownloadsItsDonors(self):
        bang = [(f.reg, f.name, f.perSection) for f in self._P.files(self._yelanTranquil()) if (f.component, f.obj) == ("Bang", "A")]
        self.compareList(bang, [("ps-t1", "BodyADiffuse", True), ("ps-t2", "BodyALightMap", True), ("ib", "BangAIb", True)])

    def test_files_aBlendIsDrawnWithTheComponentsVertexCount(self):
        blend = next(f for f in self._P.files(self._yelanTranquil()) if (f.component, f.obj) == ("Eye", "blend"))
        self.assertEqual((blend.reg, blend.file, blend.perSection), ("vb1", "EyeBlend", False))
        self.compareList(blend.refKVPs, [("handling", "skip"), ("draw", "120,0")])

    # ================== parser ==================

    def _fixed(self, parser, mod):
        folder = tempfile.mkdtemp(prefix = "AGRemapComponent")
        with open(os.path.join(folder, "mod.ini"), "w", encoding = "utf-8") as file:
            file.write(mod)
        if parser is not None:
            FRB.CppStrategyOverrides.setParser("YelanTranquil", parser)
        try:
            service = FRB.RemapService(path = folder, downloadMode = FRB.DownloadMode.Disabled,
                                       fromModTypeIds = {FRB.ModTypeId.YelanTranquil}, toModTypeIds = {FRB.ModTypeId.Yelan})
            service.fix()
        finally:
            FRB.CppStrategyOverrides.clear()
        self.assertEqual(dict(service.stats.ini.skipped), {})
        with open(os.path.join(folder, "mod.ini"), encoding = "utf-8") as file:
            return file.read()

    # a mod of one slot of her Body, by her own ib hash and its match_first_index
    def _bodyC(self):
        hashes = next(t for t in FRB.CppGlobalModTypes.all() if t.name == "YelanTranquil").hashes
        ib = hashes.get(["YelanTranquilBody", "ib"], None, False)
        return (f"[TextureOverrideYelanTranquilBodyC]\nhash = {ib}\nmatch_first_index = 67374\n"
                "ib = ResourceYelanTranquilBodyCIB\nps-t0 = ResourceYelanTranquilBodyCDiffuse\n\n"
                "[ResourceYelanTranquilBodyCIB]\ntype = Buffer\nformat = DXGI_FORMAT_R32_UINT\nfilename = BodyC.ib\n\n"
                "[ResourceYelanTranquilBodyCDiffuse]\nfilename = BodyCDiffuse.dds\n")

    # (the compiled YelanTranquil row ran this parser until 2026-11-19; it runs GIMIClassicParser with components now, so the
    # list handed back unchanged is compared with the same parser given no rewrite)
    def test_parser_itsListRewrittenUnchanged_parsesAsWithoutARewrite(self):
        mod = self._bodyC()
        names = []

        def same(steps):
            names[:] = [step.name for step in steps]
            return steps

        compiled = self._fixed(self._P.parser(self._yelanTranquil()), mod)
        listed = self._fixed(self._P.parser(self._yelanTranquil(), same), mod)
        # downloads are off, so the list stops before the invented sections, the fills and the downloads
        self.compareList(names, ["readRecolours", "readAdoptions", "adopt", "everyFile", "notRecoloured", "noRecolours",
                                 "remappable", "noFiles", "notUndrawn", "bindRecolours", "declareRefs", "skipGameDraw",
                                 "raiseVertexLimit"])        # downloads off: no invent, fill, downloads before these
        self.assertEqual(listed, compiled)

    def test_parser_downloadsByNameIsAStepOfTheList(self):
        table = self._yelanTranquil()
        table.downloadsByName = True
        names = []

        def same(steps):
            names[:] = [step.name for step in steps]
            return steps

        self._fixed(self._P.parser(table, same), self._bodyC())
        self.assertEqual(names[names.index("notRecoloured") + 1], "byName")

    # ================== the records, as variables ==================

    def test_records_crossIntoTheVariablesAsTheirOwnType(self):
        G = FRB.GIMISteps
        variables = FRB.GraphEditVariables()
        variables[G.DownloadsVar] = [G.Download(obj = ("Body", "A"), reg = "ps-t1", name = "BodyADiffuse",
                                                resource = "ResourceXBodyADiffuseRemapDL", file = "XBodyADiffuseRemapDL.dds")]
        variables[G.RefsVar] = [G.Ref(name = "ResourceTexRemapRef", keys = [("filename", "tex.dds")])]
        variables[G.AdoptedVar] = [G.Adoption(obj = "A", root = "TextureOverrideXBodyA", sibling = "x.ini", component = "Body")]

        download = variables[G.DownloadsVar][0]
        self.assertIsInstance(download, G.Download)
        self.assertEqual((tuple(download.obj), download.reg, download.resource), (("Body", "A"), "ps-t1", "ResourceXBodyADiffuseRemapDL"))
        self.compareList(variables[G.RefsVar][0].keys, [("filename", "tex.dds")])
        self.assertEqual(variables[G.AdoptedVar][0].component, "Body")

    def test_records_aListOfOtherThingsStaysPython(self):
        variables = FRB.GraphEditVariables()
        variables["mixed"] = [FRB.GIMISteps.Ref(name = "a"), "b"]
        self.assertEqual(variables["mixed"][1], "b")

    # ================== RegFillMissing.bindBefore ==================

    def test_RegFillMissing_bindBefore(self):
        fill = FRB.RegFillMissing("ps-t0", [("ps-t0", "ResourceX")], FRB.RegFillMissingMode.TopdownCover, True)
        self.assertIsNone(fill.bindBefore)
        fill.bindBefore = "drawindexed"
        self.assertEqual(fill.bindBefore, "drawindexed")
        fill.bindBefore = None
        self.assertIsNone(fill.bindBefore)
