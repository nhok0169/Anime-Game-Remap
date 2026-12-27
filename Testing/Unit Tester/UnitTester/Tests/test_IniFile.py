import gc
import os
import sys
import tempfile
import weakref
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class IniFileTest(BaseUnitTest):
    """
    Tests for the pybind11 binding over AGRemapCore::IniFile.

    This class is C++-backed all the way down, so -- unlike the pure-Python IniFile -- it does
    NOT honour the harness's Python-level ``builtins.open``/``os.path``/``FileService.read``
    mocks: a std::filesystem call inside the core bypasses every one of them. The disk-touching
    tests below therefore use a real temporary file rather than a patched one.
    """

    @classmethod
    def setUpClass(cls):
        super().setUpClass()
        cls._iniTxt = "[TextureOverrideBody]\nhash = abc123\nvb0 = ResourceBody\n\n[ResourceBody]\nfilename = body.buf\n"

    # ================================================
    # ================== construction ================

    def test_txtOnly_readImmediatelyWithNoFile(self):
        ini = FRB.IniFile(txt = self._iniTxt)

        self.assertIsNone(ini.file)
        self.assertTrue(ini.fileLinesRead)
        self.assertEqual(ini.fileTxt, self._iniTxt)
        self.assertEqual(len(ini.fileLines), 6)

    def test_noFile_folderIsEmpty(self):
        # A deliberate divergence from the pure-Python IniFile, whose 'folder' falls back to the
        # folder the script is run from -- see the binding's own note.
        self.assertEqual(FRB.IniFile(txt = self._iniTxt).folder, "")

    def test_defaultConstruction_isEmptyAndUnclassified(self):
        ini = FRB.IniFile()

        self.assertIsNone(ini.file)
        self.assertEqual(ini.fileTxt, "")
        self.assertFalse(ini.isClassified)
        self.assertFalse(ini.isModIni)
        self.assertFalse(ini.isFixed)

    def test_fileTxtSetter_rereadsLines(self):
        ini = FRB.IniFile(txt = "[A]\n")
        ini.fileTxt = "[B]\nhash = x\n"

        self.assertEqual(ini.fileTxt, "[B]\nhash = x\n")
        self.assertEqual(len(ini.fileLines), 2)

    # ================================================
    # ================= download mode ================

    def test_downloadMode_acceptsEnumMemberAndBareString(self):
        # the bound enum member, and the name a user types for it on the command line
        for mode in (FRB.DownloadMode.Disabled, FRB.DownloadMode.Normal, FRB.DownloadMode.Always,
                     "disabled", "normal", "always", None):
            FRB.IniFile(txt = "", downloadMode = mode)

    def test_downloadMode_unknownValueRejected(self):
        with self.assertRaises(ValueError):
            FRB.IniFile(txt = "", downloadMode = "notAMode")

    # ================================================
    # =================== sections ===================

    def test_getSectionNames_inDeclarationOrder(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        self.compareList(ini.getSectionNames(), ["TextureOverrideBody", "ResourceBody"])

    def test_getSection_foundAndMissing(self):
        ini = FRB.IniFile(txt = self._iniTxt)

        self.assertIsInstance(ini.getSection("TextureOverrideBody"), FRB.IfTemplate)
        self.assertIsNone(ini.getSection("NoSuchSection"))

    def test_removeSection_keepsOrderOfTheRest(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.removeSection("TextureOverrideBody")

        self.compareList(ini.getSectionNames(), ["ResourceBody"])

    def test_isSectionHeaderLine(self):
        self.assertTrue(FRB.IniFile.isSectionHeaderLine("[TextureOverrideBody]"))
        self.assertFalse(FRB.IniFile.isSectionHeaderLine("hash = abc123"))

    def test_getSectionNameFromLine(self):
        self.assertEqual(FRB.IniFile.getSectionNameFromLine("[TextureOverrideBody]"), "TextureOverrideBody")

    def test_z3Ctx_theContextItsSectionsConditionsAreBuiltIn(self):
        ini = FRB.IniFile(txt = "[TextureOverrideBody]\nhash = abc123\nif $a == 1\n    vb0 = ResourceBody\nendif\n")
        condition = FRB.GraphCollect.rowsOf(ini.sectionGraph("TextureOverrideBody"), "vb0")[0].condition

        self.assertIsInstance(ini.z3Ctx, FRB.Z3Context)
        self.assertTrue((condition & FRB.Z3Predicate.trueValue(ini.z3Ctx)).isSatisfiable())
        self.assertFalse((condition & FRB.Z3Predicate.falseValue(ini.z3Ctx)).isSatisfiable())
        self.assertFalse((condition & ~condition | FRB.Z3Predicate.falseValue(ini.z3Ctx)).isSatisfiable())

    # ================================================
    # ======== a section declared more than once =====
    # 3DMigoto's rule (IniHandler.cpp) for an included .ini: a prefixed section's repeat is rejected, any
    # other name's repeat is appended to the first declaration

    def _values(self, section, key):
        values = []
        for part in section.parts:
            if isinstance(part, FRB.IfContentPart):
                values += [value.strip() for entryKey, value in part.entries() if entryKey == key]
        return values

    def test_mergesRepeatedSection(self):
        for name in ["Constants", "Present", "ClearRenderTargetView", "present", "SomethingUnknown"]:
            self.assertTrue(FRB.IniFile.mergesRepeatedSection(name), name)

        for name in ["TextureOverrideBody", "textureoverridebody", "ResourceBody", "CommandListX", "KeySwap", "ShaderRegexA", "CustomShaderB", "Preset1", "Include"]:
            self.assertFalse(FRB.IniFile.mergesRepeatedSection(name), name)

    def test_addSection_newName_appendedAndReturned(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.getIfTemplates()
        z3 = FRB.Z3Context()

        added = ini.addSection("TextureOverrideAdded", FRB.SectionText(z3, "TextureOverrideAdded").keys([("hash", "def456")]).build())

        self.assertEqual(added.firstVal("hash"), "def456")
        self.compareList(list(ini.getIfTemplates().keys()), ["TextureOverrideBody", "ResourceBody", "TextureOverrideAdded"])
        self.assertIs(ini.getIfTemplates()["TextureOverrideAdded"], added)
        self.compareList([row.value for row in FRB.GraphCollect.rowsOf(ini.sectionGraph("TextureOverrideAdded"), "hash")], ["def456"])

    def test_addSection_existingName_replaced(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.getIfTemplates()
        z3 = FRB.Z3Context()

        ini.addSection("TextureOverrideBody", FRB.SectionText(z3, "TextureOverrideBody").keys([("hash", "def456")]).build())

        self.compareList(list(ini.getIfTemplates().keys()), ["TextureOverrideBody", "ResourceBody"])
        self.assertEqual(ini.getIfTemplates()["TextureOverrideBody"].firstVal("hash"), "def456")

    def test_getIfTemplates_repeatedPresent_mergedIntoTheFirst(self):
        ini = FRB.IniFile(txt = "[Present]\npost $a = 0\n\n[TextureOverrideBody]\nhash = abc123\n\n[present]\npost $object_detected = 0\n")

        self.compareList(ini.getSectionNames(), ["Present", "TextureOverrideBody"])
        present = ini.getSection("Present")
        self.compareList(self._values(present, "post $a"), ["0"])
        self.compareList(self._values(present, "post $object_detected"), ["0"])

    def test_getIfTemplates_repeatedConstants_keepsEveryDeclarationsLines(self):
        ini = FRB.IniFile(txt = "[Constants]\nglobal $a = 1\n\n[Constants]\nglobal $mesh_vertex_count = 42\n\n[Constants]\nglobal $b = 2\n")

        constants = ini.getSection("Constants")
        self.compareList(self._values(constants, "global $a"), ["1"])
        self.compareList(self._values(constants, "global $mesh_vertex_count"), ["42"])
        self.compareList(self._values(constants, "global $b"), ["2"])

    def test_getIfTemplates_repeatedTextureOverride_firstOnly(self):
        ini = FRB.IniFile(txt = "[TextureOverrideBody]\nhash = abc123\n\n[textureoverridebody]\nhash = def456\nrun = CommandListRabbitFX\n")

        self.compareList(ini.getSectionNames(), ["TextureOverrideBody"])
        body = ini.getSection("TextureOverrideBody")
        self.compareList(self._values(body, "hash"), ["abc123"])
        self.compareList(self._values(body, "run"), [])

    # ================================================
    # ================== classifying =================

    def test_classify_namesTheModType(self):
        # The global classifier arrives populated with every shipped mod type, so a real section
        # name resolves all the way to a ModType -- this was None for every input until the
        # classifier was populated.
        ini = FRB.IniFile(txt = "[TextureOverrideRaidenBody]\nhash = abc123\n")
        ini.classify()

        self.assertIsNotNone(ini.availableType)
        self.assertEqual(ini.availableType.name, "Raiden")

    def test_classify_matchesRegardlessOfCase(self):
        # Registered keywords are lowercase; real sections are not.
        for sectionName in ("TextureOverrideRaidenBody", "textureoverrideraidenbody"):
            with self.subTest(sectionName = sectionName):
                ini = FRB.IniFile(txt = f"[{sectionName}]\n")
                ini.classify()
                self.assertEqual(ini.availableType.name, "Raiden")

    def test_classify_longerKeywordWins(self):
        # What the pure-Python builder needs a negative lookahead for -- here the maximal match
        # settles it, so an AmberCN section must never come back as Amber.
        ini = FRB.IniFile(txt = "[TextureOverrideAmberCNBody]\n")
        ini.classify()

        self.assertEqual(ini.availableType.name, "AmberCN")

    def test_classify_setsIsModIni(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        self.assertFalse(ini.isClassified)

        ini.classify()

        self.assertTrue(ini.isClassified)
        self.assertTrue(ini.isModIni)

    def test_classify_nonModIni(self):
        ini = FRB.IniFile(txt = "[SomethingElse]\nkey = value\n")
        ini.classify()

        self.assertTrue(ini.isClassified)
        self.assertFalse(ini.isModIni)

    def test_isFixed_settable(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.isFixed = True
        self.assertTrue(ini.isFixed)

    # ================================================
    # ================== resources ===================

    def test_resourcesAndDownloads_emptyBeforeParse(self):
        ini = FRB.IniFile(txt = self._iniTxt)

        self.compareList(ini.getResources(), [])
        self.compareList(ini.getFileDownloads(), [])
        self.compareList(ini.getReferencedFolders(), [])

    def test_parse_returnsNone(self):
        # The parsed graph groups stay on the C++ side: the IniGraphGroup bound to Python is a
        # separate pybind-layer class, not the instantiation IniFile::parse produces.
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.classify()

        self.assertIsNone(ini.parse())

    def test_clearModels_keepsReadText(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.clearModels()

        self.compareList(ini.getResources(), [])
        self.assertEqual(ini.fileTxt, self._iniTxt)
        self.assertTrue(ini.fileLinesRead)

    def test_clear_dropsClassificationAndText(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.classify()

        ini.clear()

        self.assertFalse(ini.isClassified)
        self.assertFalse(ini.isModIni)

    # ================================================
    # ============ getIfTemplates lifetime ===========
    # The sections are owned by the IniFile (unique_ptrs in its own map), so every IfTemplate
    # wrapper getIfTemplates() hands out must keep the IniFile alive for as long as it lives --
    # otherwise 'sections = ini.getIfTemplates(); del ini' (or an IniSectionGraph built over those
    # sections outliving the IniFile) dangles every section and part. Checked through a weakref on
    # the IniFile rather than by reading the sections afterwards, since a dangling read is
    # undefined behaviour that "passes" by luck far more often than it crashes.

    def test_getIfTemplates_sectionsKeepTheIniFileAlive(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        iniRef = weakref.ref(ini)
        sections = ini.getIfTemplates()
        self.compareSet(set(sections.keys()), {"TextureOverrideBody", "ResourceBody"})

        del ini
        gc.collect()

        self.assertIsNotNone(iniRef(), "a live section wrapper must keep its owning IniFile alive")
        self.assertEqual(len(sections["TextureOverrideBody"].parts), 1)

        del sections
        gc.collect()
        self.assertIsNone(iniRef(), "dropping the last section wrapper must release the IniFile")

    def test_getIfTemplates_graphBuiltOverTheSectionsKeepsTheIniFileAlive(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        iniRef = weakref.ref(ini)
        sections = ini.getIfTemplates()
        graph = FRB.IniSectionGraph(sections, sorted(sections))

        del ini
        del sections
        gc.collect()

        # The graph's own keep-alive pins the section wrappers, which now pin the IniFile
        self.assertIsNotNone(iniRef())
        self.assertEqual(len(graph.buildCallGraph().partsById), 2)

        del graph
        gc.collect()
        self.assertIsNone(iniRef())

    # ================================================
    # ==================== on disk ===================

    def _writeTempIni(self):
        handle, path = tempfile.mkstemp(suffix = ".ini")
        with os.fdopen(handle, "w", encoding = "utf-8") as file:
            file.write(self._iniTxt)

        self.addCleanup(lambda: os.path.exists(path) and os.remove(path))
        return path

    def test_fileConstruction_isLazy(self):
        path = self._writeTempIni()
        ini = FRB.IniFile(path)

        self.assertEqual(ini.file, path)
        self.assertFalse(ini.fileLinesRead)
        self.assertEqual(ini.fileTxt, "")

        self.assertEqual(len(ini.readFileLines()), 6)
        self.assertTrue(ini.fileLinesRead)

    def test_clearRead_alsoDropsTheParsedSections(self):
        # A removal writes the file back and calls clearRead; a fix in the same run must then parse the file
        # as it is now, not the sections cached from before the removal
        path = self._writeTempIni()
        ini = FRB.IniFile(path)
        self.compareSet(set(ini.getIfTemplates().keys()), {"TextureOverrideBody", "ResourceBody"})

        with open(path, "w", encoding = "utf-8") as file:
            file.write("[ResourceOther]\nfilename = other.buf\n")
        ini.clearRead()

        self.compareSet(set(ini.getIfTemplates().keys()), {"ResourceOther"})

    def test_clearRead_noFile_keepsTheParsedSections(self):
        ini = FRB.IniFile(txt = self._iniTxt)
        ini.getIfTemplates()
        ini.clearRead()

        self.compareSet(set(ini.getIfTemplates().keys()), {"TextureOverrideBody", "ResourceBody"})

    def test_sibling_readTheWayThisOneIs_andClassified(self):
        ini = FRB.IniFile(txt = "[TextureOverrideAmberCNBody]\n", downloadMode = "disabled",
                          fromVersion = FRB.Version.parse("4.0"), toVersion = FRB.Version.parse("5.0"))
        ini.classify()

        path = self._writeTempIni()
        with open(path, "w", encoding = "utf-8") as file:
            file.write("[TextureOverrideAmberCNHead]\n")
        other = ini.sibling(path)

        self.assertEqual(other.file, path)
        self.assertTrue(other.isClassified)
        self.assertEqual(other.availableType.name, "AmberCN")
        self.assertEqual(other.downloadMode, ini.downloadMode)
        self.assertEqual(str(other.fromVersion), str(ini.fromVersion))
        self.assertEqual(str(other.toVersion), str(ini.toVersion))

    def test_sibling_forced_classifiedAsTheForcedType(self):
        ini = FRB.IniFile(txt = "[TextureOverrideAmberCNBody]\n")
        ini.classify()
        amberCN = list(ini.getModTypes().keys())

        path = self._writeTempIni()
        with open(path, "w", encoding = "utf-8") as file:
            file.write("[SomethingElse]\nkey = value\n")

        self.assertFalse(ini.sibling(path).isModIni)
        self.compareList(list(ini.sibling(path, forcedFromModTypeIds = set(amberCN)).getModTypes().keys()), amberCN)

    def test_folder_derivedFromFile(self):
        path = self._writeTempIni()
        self.assertEqual(FRB.IniFile(path).folder, os.path.dirname(path))

    def test_write_roundTrips(self):
        path = self._writeTempIni()
        ini = FRB.IniFile(path)

        written = ini.write("[Rewritten]\n")
        self.assertEqual(written, "[Rewritten]\n")

        with open(path, "r", encoding = "utf-8") as file:
            self.assertEqual(file.read(), "[Rewritten]\n")

    def test_getReferencedFolders_afterSeedingResources(self):
        path = self._writeTempIni()
        folder = os.path.dirname(path)

        ini = FRB.IniFile(path)
        ini.getResources().append(FRB.IniResource("blend", folder, "blends/one.buf"))

        # getResources() hands out borrowed pointers into the .ini file's own storage, so
        # appending to the returned list does NOT reach it -- the folder list stays empty.
        self.compareList(ini.getReferencedFolders(), [])
