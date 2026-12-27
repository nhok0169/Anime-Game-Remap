import os
import shutil
import sys
import tempfile

from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class WWMIFactsTest(BaseUnitTest):
    """
    What a WuWa list of edits reads besides the generic edits: the facts of WWMIParser / WWMIFixer, WWMISectionClassifier's
    defaults, ModType's table getters with `required`, getSkeletonNumberings / getGameShaderBuffers, and the edits' variable
    arguments (GraphCollect.linked, FileAddCreate / FileRefAdd files, VGRemapBlendReplace.remapInputs, WWMIBlend.RemapInputs),
    TexcoordFile.cleanedBytes and the WWMISections structs' keyword constructors
    """

    V37, V38 = FRB.Version.parse("3.7"), FRB.Version.parse("3.8")

    def modType(self, name):
        return FRB.ModTypes[name].value

    # =========================== ModType getters ===========================

    def test_missingRow_isNoneUnlessRequired(self):
        lynae = self.modType("Lynae")
        self.assertIsNone(lynae.getTextureRegister("noSuchComponent", "noSuchRole", self.V37))
        with self.assertRaises(KeyError):
            lynae.getTextureRegister("noSuchComponent", "noSuchRole", self.V37, required = True)
        with self.assertRaises(LookupError):
            lynae.getGameShader("noSuchShader", self.V37, required = True)

    def test_presentRow_sameWithRequired(self):
        lynae = self.modType("Lynae")
        self.assertEqual(lynae.getTextureRegister("component0", "bangsDiffuse", self.V37),
                         lynae.getTextureRegister("component0", "bangsDiffuse", self.V37, required = True))
        self.assertIsNotNone(lynae.getGameShader("LynaeBangs", self.V37, required = True))

    def test_skeletonNumberings_oldestFirstOntoNewest(self):
        numberings = self.modType("Lynae").getSkeletonNumberings(self.V37)
        self.assertEqual([n.version for n in numberings], ["3.6", "3.7"])

    def test_gameShaderBuffers_everyRegister(self):
        lynae = self.modType("Lynae")
        buffers = lynae.getGameShaderBuffers("LynaeBangs", self.V37)
        self.assertEqual(list(buffers), ["ps-cb4"])
        self.assertEqual(buffers["ps-cb4"], lynae.getGameShaderBuffer("LynaeBangs", "ps-cb4", self.V37))
        self.assertEqual(lynae.getGameShaderBuffers("noSuchShader", self.V37), {})

    # =========================== WWMIParser / WWMIFixer facts ===========================

    def test_isWWMICall(self):
        self.assertTrue(FRB.WWMIParser.isWWMICall("CommandList\\WWMIv1\\Draw"))
        self.assertTrue(FRB.WWMIParser.isWWMICall("  commandlist\\wwmiv1\\Something "))
        self.assertFalse(FRB.WWMIParser.isWWMICall("CommandList\\RabbitFX\\SetTextures"))
        self.assertFalse(FRB.WWMIParser.isWWMICall("CommandListComponent0"))

    def test_bypassableBuffers(self):
        self.assertEqual(FRB.WWMIParser.bypassableBuffers(), [FRB.IniKeywords.Ib] + ["vb" + str(n) for n in range(1, 10)])

    def test_passGuard_matchesTables(self):
        skin = self.modType("LynaePeppermint")
        for slot in ["component0", "component3"]:
            for kind in ["main", "other"]:
                tags = list(dict.fromkeys(tag for name in skin.getDrawPassNames(slot, kind, self.V38)
                                          for tag in skin.getDrawPassTags(slot, name, self.V38)))
                self.assertEqual(FRB.WWMIFixer.passGuard(skin, slot, kind, self.V38), " || ".join("vs == " + t for t in tags))
                self.assertEqual(FRB.WWMIFixer.passGuard(skin, slot, kind, self.V38, off = True), " && ".join("vs != " + t for t in tags))
        self.assertEqual(FRB.WWMIFixer.passGuard(skin, "noSuchSlot", "main", self.V38), "")

    def test_passOverrides_oneEntryPerShader(self):
        skin = self.modType("LynaePeppermint")
        overrides = FRB.WWMIFixer.passOverrides(skin, self.V38)
        shaders = [vs for vs, _ in overrides]
        self.assertEqual(len(shaders), len(set(shaders)))
        expected = {}
        for kind in ["main", "other"]:
            for n in range(skin.getComponentCount(FRB.WWMINames.SlotPrefix, self.V38)):
                slot = FRB.WWMINames.SlotPrefix + str(n)
                for name in skin.getDrawPassNames(slot, kind, self.V38):
                    expected.update(zip(skin.getDrawPassShaders(slot, name, self.V38), skin.getDrawPassTags(slot, name, self.V38)))
        self.assertEqual(dict(overrides), expected)

    def test_removedLines(self):
        lines = FRB.WWMIFixer.removedLines()
        self.assertEqual([key for key, _ in lines],
                         [FRB.IniKeywords.WWMIBlendBufferOverride, FRB.IniKeywords.WWMIMergedSkeletonOverride,
                          FRB.IniKeywords.WWMIExtraMergedSkeletonOverride, FRB.IniKeywords.Run, FRB.IniKeywords.CheckTextureOverride,
                          FRB.IniKeywords.CheckTextureOverride, FRB.IniKeywords.WWMIExtraBoneDataCb, FRB.IniKeywords.WWMIBoneDataCb,
                          FRB.IniKeywords.WWMIExtraBoneDataCb])
        self.assertTrue(all(check is not None for _, check in lines))
        # each check is RegRemove's: a value starting with its prefix, `ref` or not
        _, check = lines[0]
        self.assertTrue(check(0, "ref ResourceSomething"))
        self.assertFalse(check(0, "null"))
        FRB.RegRemove(lines)

    # =========================== WWMISectionClassifier ===========================

    def test_classifier_defaults(self):
        lynae = self.modType("Lynae")
        classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(lynae, self.V37)
        slots = lynae.getComponentCount(FRB.WWMINames.SlotPrefix, self.V37)
        self.assertEqual(classifier.objects[:slots], [("", FRB.WWMINames.SlotPrefix + str(n)) for n in range(slots)])
        self.assertEqual(classifier.objects[slots:slots + 3], [("", "boneData"), ("", "shapekeyOffsets"), ("", "shapekeyScale")])
        self.assertEqual(classifier.objects[-2:], [(FRB.IniGraphModObjKeywords.Texture, ""), ("", "watch")])
        self.assertEqual(classifier.remapNames[0], "Lynae")
        self.assertIn("LynaePeppermint", classifier.remapNames)
        self.assertTrue(classifier.vb0s)
        self.assertTrue(all(vb0 == vb0.lower() for vb0 in classifier.vb0s))
        self.assertIsInstance(classifier, FRB.GIMISectionClassifier)

    def test_classifier_roles(self):
        lynae = self.modType("Lynae")
        classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(lynae, self.V37, roles = ["bangsDiffuse"])
        textures = [obj for obj in classifier.objects if obj[0] == FRB.IniGraphModObjKeywords.Texture]
        self.assertEqual(textures, [(FRB.IniGraphModObjKeywords.Texture, "bangsDiffuse"), (FRB.IniGraphModObjKeywords.Texture, "")])

    def test_classifier_meshOfItsOwn(self):
        changli = self.modType("Changli")
        classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(changli)
        self.assertIn(("", "blindfoldMesh"), classifier.objects)

    # =========================== edits reading variables ===========================

    def test_graphCollect_linked(self):
        collect = FRB.GraphCollect({}, linked = True)
        self.assertTrue(collect.linked)
        collect.linked = False
        self.assertFalse(FRB.GraphCollect({}).linked)

    def test_graphCollect_linked_readsTheKeysOnlyALinkedFileWrites(self):
        # a Sanhua mod whose component 0 binds one texture, and a linked file (it names the same resource file) that binds
        # another on the same draw through a key the mod never writes: a linked collect of every key finds that key's row,
        # from a parser built in Python
        K, sanhua = FRB.IniKeywords, self.modType("Sanhua")
        vb0, first = sanhua.hashes.get(["Sanhua", K.Vb0], None, False), str(sanhua.indices.get(["Sanhua", "", "component0"], None, False))
        root = tempfile.mkdtemp(prefix = "AGRemapLinkedCollect")
        files = {"mod.ini": f"[TextureOverrideComponent0]\nhash = {vb0}\nmatch_first_index = {first}\n$\\WWMIv1\\vg_offset = 0\n"
                            "ps-t0 = ResourceA\ndrawindexed = 3, 0, 0\n\n[ResourceA]\nfilename = a.dds\n",
                 "cloak.ini": f"[TextureOverrideCloak]\nhash = {vb0}\nmatch_first_index = {first}\nrun = CommandListCloak\n\n"
                              "[CommandListCloak]\nResource\\RabbitFX\\Diffuse = ref ResourceCloak\n\n"
                              "[ResourceCloak]\nfilename = cloak.dds\n\n[ResourceA]\nfilename = a.dds\n"}
        rows = {}

        def makeParser(iniFile, modTypeId):
            classifier = FRB.WWMISectionClassifier.buildDefaultClassifier(sanhua, None, roles = [])
            parser = FRB.WWMIParser(iniFile, modObjs = classifier.objects, objTargetFuncs = [classifier], disjointModObjs = False,
                                    modTypeId = modTypeId, keysToTrack = {K.Hash, K.MatchFirstIndex, K.MatchIndexCount}, commandEdits = [
                FRB.GraphCollect({(0, "", "component0"): lambda key: True}, into = "linked", linked = True)])
            return parser

        def makeFixer(parser, toModName, modTypeId):
            if os.path.basename(parser.iniFile.file) == "mod.ini":
                rows["linked"] = [(r.key, r.value.strip(), os.path.basename(r.iniFile.file)) for r in parser.parseData.collected("linked")]
            return FRB.MigotoFixer(parser, graphGroupEdits = [], modsToFix = [toModName])

        try:
            for name, text in files.items():
                with open(os.path.join(root, name), "w", encoding = "utf-8") as f:
                    f.write(text)
            FRB.CppStrategyOverrides.setParser("Sanhua", makeParser)
            FRB.CppStrategyOverrides.setFixer("Sanhua", "SanhuaExorcist", makeFixer)
            FRB.RemapService(path = root, keepBackups = False, downloadMode = FRB.DownloadMode.Disabled,
                             fromModTypeIds = {sanhua.modTypeId}, toModTypeIds = {self.modType("SanhuaExorcist").modTypeId}).fix()
        finally:
            FRB.CppStrategyOverrides.clear()
            shutil.rmtree(root, ignore_errors = True)

        self.assertIn(("Resource\\RabbitFX\\Diffuse", "ref ResourceCloak", "cloak.ini"), rows.get("linked", []))
        self.assertFalse([row for row in rows.get("linked", []) if row[2] == "mod.ini"])     # the edited file's own rows are not linked rows

    def test_fileEdits_filesVariable(self):
        create = FRB.FileAddCreate((0, "", "x"), files = "made")
        self.assertEqual(create.filesVariable, "made")
        ref = FRB.FileRefAdd(files = "sources")
        self.assertEqual(ref.filesVariable, "sources")
        self.assertEqual(FRB.FileRefAdd().filesVariable, "")

    def test_remapInputs(self):
        files = FRB.WWMIBlend.RemapFiles("a.buf", "b.buf", "c.buf")
        inputs = FRB.WWMIBlend.RemapInputs("Position.buf", "VertexVG.buf", FRB.VGRemap(), files)
        self.assertEqual(inputs.positionPath, "Position.buf")
        self.assertEqual(inputs.vertexVGPath, "VertexVG.buf")
        self.assertIsNone(inputs.legacy)
        replace = FRB.VGRemapBlendReplace((0, "", "blend"), self.modType("Lynae"), remapInputs = "blendInputs")
        self.assertEqual(replace.remapInputs, "blendInputs")

    def test_cleanedBytes_missingFiles(self):
        self.assertIsNone(FRB.TexcoordFile.cleanedBytes(None, 16, None))
        self.assertIsNone(FRB.TexcoordFile.cleanedBytes("noSuchTexcoord.buf", 16, "noSuchIb.buf"))

    def test_sections_keywordConstructors(self):
        skeleton = FRB.WWMISections.Skeleton(remapped = True, cb4Hash = "abcd1234")
        self.assertTrue(skeleton.remapped)
        self.assertEqual(skeleton.cb4Hash, "abcd1234")
        with self.assertRaises(AttributeError):
            FRB.WWMISections.Hide(noSuchField = 1)

    # a see-through pass keeps its camera in vs-cb3: the previous pose must not be bound there when nothing marks it as bones
    def test_sections_extraPoseWhereMarked_neverBoundOutsideTheMarkerTest(self):
        for cb3Only in (False, True):
            for marked in (False, True):
                with self.subTest(cb3Only = cb3Only, marked = marked):
                    skeleton = FRB.WWMISections.Skeleton(name = lambda name: name, remapped = True, latched = True, slotWindows = [("0", "5")],
                                                         currentPoseInCb3Only = cb3Only, extraPoseWhereMarked = marked)
                    z3 = FRB.Z3Context()
                    name = FRB.WWMISections.mergeListName(skeleton, 0)
                    section = next(s for s in FRB.WWMISections.skeletonSections(z3, skeleton) if s.name == name)
                    depth, unmarked = [], 0
                    for line in section.toStr().split("\n"):
                        line = line.strip()
                        if line.startswith("if "):
                            depth.append(line)
                        elif line == "endif":
                            depth.pop()
                        elif line.startswith("vs-cb3 = ") and not any("vs-cb3 == " + FRB.WWMINames.BoneDataFilter in test or test == "if $cb3_only == 1" for test in depth):
                            unmarked += 1
                    self.assertEqual(unmarked, 0 if marked else 1)
