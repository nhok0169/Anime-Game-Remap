import sys
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class GIMIClassicParserTest(BaseUnitTest):
    """
    :class:`GIMIClassicParser`'s statics: which keys bind a character's mesh, and whether a file's rows bind any of it
    """

    def test_meshKeys_theBuffersTheDrawsAndTheTextures(self):
        self.compareList(FRB.GIMIParser.meshKeys(), ["vb0", "vb1", "vb2", "ib", *FRB.IniKeywords.DrawCommands, "ps-t0", "ps-t1", "ps-t2", "ps-t3"])

    def test_hashObjects_eachSharedObjectByItsHashType(self):
        self.compareList(FRB.GIMIParser.hashObjects(), [("ib", "ib"), ("blend_vb", "blend"), ("position_vb", "position"),
                                                        ("texcoord_vb", "texcoord"), ("draw_vb", "other")])

    def test_hashKeys_theIbAndTheFaceDiffuse(self):
        self.assertEqual(FRB.GIMIParser.ibHashKey(), "ib")
        self.assertEqual(FRB.GIMIParser.hashObjects()[0][0], FRB.GIMIParser.ibHashKey())
        self.assertEqual(FRB.GIMIParser.faceDiffuseHashKey(), "tex_face_diffuse")

    def test_bindsMesh_anObjectsRowAtAMeshKey(self):
        row = FRB.GraphCollect.Row.conditioned
        rows = [row("ResourcePosition", None, "vb0"), row("1", None, "$active")]
        watches = [row("1", None, "$active")]
        self.assertTrue(FRB.GIMIParser.bindsMesh(rows, [("", "body"), ("", "")]))
        self.assertFalse(FRB.GIMIParser.bindsMesh(rows, [("", "body")]))
        self.assertFalse(FRB.GIMIParser.bindsMesh(watches, [("", "")]))
        self.assertFalse(FRB.GIMIParser.bindsMesh(rows, []))


class GIMIClassicParserComponentsTest(BaseUnitTest):
    """
    :class:`GIMIClassicParser`'s table for a skin of several components: the game files it references. A slot with
    textures of its own downloads its own; a slot with none downloads its DONOR's, every one of them (the textures the game
    draws it with) -- each listed at the register of its role in BOTH layouts, for the parser to keep the one the mod's own
    layout gives it (a normal map in the plain layout at :meth:`TexRegLayout.plainFree`, which the fix's shift up onto a
    normal-map target turns onto ``ps-t0``) -- and each texture file names the texture object a recolour of it is
    """

    def setUp(self):
        P = FRB.GIMIClassicParser
        self._table = P.Table()
        self._table.folder, self._table.version, self._table.prefix = "YelanTranquil", "5_7", "YelanTranquil"
        self._table.components = [
            P.Component("Body", "YelanTranquilBody", 20, 25954, [P.Slot("A", "0", True)]),
            P.Component("Eye", "YelanTranquilEye", 12, 120, [P.Slot("A", "0", False, ("Body", "A"))])]
        self._files = P.files(self._table)

    def _of(self, component, obj):
        return [f for f in self._files if f.component == component and f.obj == obj]

    # one row per role, its register given per mod by the parser's `atLayout` step
    _BODY_A = [("", "BodyANormalMap", ("Body", "tex_a_normalmap")), ("", "BodyADiffuse", ("Body", "tex_a_diffuse")),
               ("", "BodyALightMap", ("Body", "tex_a_lightmap"))]

    def test_files_aSlotsOwnTexturesOncePerRoleAndIb(self):
        self.assertEqual([(f.reg, f.name, f.texture) for f in self._of("Body", "A")], self._BODY_A + [("ib", "BodyAIb", ("", ""))])

    def test_files_aSlotWithNoTexturesTakesEveryOneOfItsDonors(self):
        self.assertEqual([(f.reg, f.name, f.texture) for f in self._of("Eye", "A")], self._BODY_A + [("ib", "EyeAIb", ("", ""))])

    def test_files_aPlainSlotHasNoNormalMap(self):
        P = FRB.GIMIClassicParser
        self._table.components = [P.Component("Body", "YelanTranquilBody", 20, 25954, [P.Slot("A", "0", False)])]
        self.assertEqual([f.role for f in P.files(self._table) if f.obj == "A" and f.role != "ib"],
                         ["diffuse", "lightmap"])

    def test_files_eachComponentsBuffers(self):
        self.assertEqual([(f.reg, f.name) for f in self._of("Eye", "blend") + self._of("Eye", "position") + self._of("Eye", "texcoord")],
                         [("vb1", "EyeBlend"), ("vb0", "EyePosition"), ("vb1", "EyeTexcoord")])

    def test_files_noBindingUntilTheParseFindsOne(self):
        self.assertTrue(all(f.bindings == [] for f in self._files))

    def test_fileKey_isTheRowAndTheGameFile(self):
        diffuse = [f for f in self._of("Body", "A") if f.role == "diffuse"][0]
        self.assertEqual(FRB.GIMIClassicParser.fileKey(diffuse), ("BodyA@diffuse", "BodyADiffuse"))

    def test_files_aNormalMapsRegisterIsLeftToTheParse(self):
        self.assertEqual(FRB.TexRegLayout.plainFree(), "ps-t2")
        self.assertEqual([f.reg for f in self._of("Body", "A") if f.role == "normalmap"], [""])

    def test_Table_targetFactsDefaultToAPlainTarget(self):
        table = FRB.GIMIClassicParser.Table()
        self.assertFalse(table.targetNormalMap)

    def test_Table_sideMeshesDefaultToNoneAndAreTaken(self):
        table = FRB.GIMIClassicParser.Table()
        self.assertEqual(table.sideMeshes, [])
        table.sideMeshes = ["ib_face"]
        self.assertEqual(table.sideMeshes, ["ib_face"])

    def test_File_referenceAndUrl(self):
        diffuse = [f for f in self._of("Body", "A") if f.role == "diffuse"][0]
        self.assertEqual(diffuse.reference("YelanTranquil"), "ResourceYelanTranquilBodyADiffuseRemapDL")
        self.assertEqual(FRB.GIMIClassicParser.Slot("A", "0", True).normalMap, True)
        self.assertEqual(diffuse.url(), FRB.DownloadTools.url("GI", "YelanTranquil", "5_7", "YelanTranquil", "BodyADiffuse", ".dds"))

    def test_Slot_donorIsAComponentAndSlot(self):
        P = FRB.GIMIClassicParser
        self.assertEqual(P.Slot("A", "0", donor = ("Body", "A")).donor, ("Body", "A"))
        self.assertEqual(P.Slot("A", "0").donor, ("", ""))

    def test_files_anUnnamedComponentsSlotsAndItsBorrower(self):
        # a skin's unnamed main mesh (YaoyaoBamboo's: YaoyaoBambooHead.ib) -- a slot borrowing from it names ("", "Head")
        P = FRB.GIMIClassicParser
        self._table.components = [P.Component("", "YaoyaoBambooMain", 12, 27836, [P.Slot("Head", "0", True)]),
                                  P.Component("Bang", "YaoyaoBambooBang", 12, 2829, [P.Slot("A", "0", True, ("", "Head"))])]
        files = P.files(self._table)
        self.assertEqual(sorted({f.name for f in files if f.component == "Bang" and f.obj == "A"}),
                         ["BangAIb", "HeadDiffuse", "HeadLightMap", "HeadNormalMap"])
        self.assertEqual([(f.obj, f.name) for f in files if f.component == "" and f.role in ("ib", "blend")],
                         [("Head", "HeadIb"), ("blend", "Blend")])
