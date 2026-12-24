import os
import re
import sys
import tempfile
import unittest

from PIL import Image

from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class PythonParityTest(unittest.TestCase):
    """Capabilities the C++ fixers use that Python reaches too: where downloads are fetched from, a register's tag, the
    copy preamble, RabbitFX's name, texture thumbprints, running a parser the builder made, removing one key twice, a
    file's texture overrides, WWMI's own sections, skipping a `ref` when collecting, and a register edit on some sections"""

    def test_downloadTools_urlIsTheFolderThenThePath(self):
        path = FRB.DownloadTools.urlPath("WuWa", "Sanhua", "2_5", "Sanhua", "Texture89ba19a1", ".dds")
        self.assertEqual(path, "WuWa/Sanhua/2_5/SanhuaTexture89ba19a1.dds")
        self.assertEqual(FRB.DownloadTools.url("WuWa", "Sanhua", "2_5", "Sanhua", "Texture89ba19a1", ".dds"),
                         FRB.DownloadTools.downloadFolder() + "/" + path)

    def test_getRegTag_dropsDashesAndCapitalises(self):
        self.assertEqual(FRB.IniNamingTools.getRegTag("ps-t0"), "Pst0")
        self.assertEqual(FRB.IniNamingTools.getRegTag("vb4"), "Vb4")

    def test_iniComments_andRabbitFXName(self):
        self.assertTrue(FRB.IniComments.GIMIObjMergerPreamble.startswith(";"))
        self.assertEqual(FRB.RabbitFX.Name, "RabbitFX")
        self.assertEqual(FRB.RabbitFX.GlowMapKey, "Resource\\RabbitFX\\GlowMap")

    # ---- a variable of another file, carried under a name of the fix's own ----

    def test_varsIn_eachPlainVariable_lowerCased_notAnotherFilesNamespaced(self):
        self.assertEqual(FRB.IniNamingTools.varsIn("if $Break == 1 && $\\entei\\fire == 1 || $x_2"), ["break", "x_2"])
        self.assertEqual(FRB.IniNamingTools.varsIn("global persist $mask"), ["mask"])
        self.assertEqual(FRB.IniNamingTools.varsIn("no variable"), [])

    def test_renameVars_onlyTheNamedOnes_anyCase(self):
        renames = {"break": "breakFix", "breakcheck": "breakcheckFix"}
        self.assertEqual(FRB.IniNamingTools.renameVars("$BREAK != $breakCheck && $other", renames),
                         "$breakFix != $breakcheckFix && $other")
        self.assertEqual(FRB.IniNamingTools.renameVars("$\\ns\\break", renames), "$\\ns\\break")

    def _section(self, text):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        path = os.path.join(folder.name, "t.ini")
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)
        ini = FRB.IniFile(path)
        self.addCleanup(lambda: ini)
        return ini, ini.getIfTemplates()

    def test_graphVarRename_keysValuesAndConditions_movedIntoTheGivenContext(self):
        ini, templates = self._section("[Present]\nif $mask != $maskCheck\n\t$mask = $maskCheck\nendif\npost $maskCheck = 0\n"
                                       "\n[Constants]\nglobal persist $mask = 0\n")
        z3 = FRB.Z3Context()
        present = templates["Present"].deepcopy()
        FRB.GraphVarRename.renameIn(present, {"mask": "maskX", "maskcheck": "maskcheckX"}, z3)
        text = present.toStr()
        for line in ("if $maskX != $maskcheckX", "$maskX = $maskcheckX", "post $maskcheckX = 0"):
            self.assertIn(line, text)
        self.assertNotIn("$mask ", text)

        constants = templates["Constants"].deepcopy()
        FRB.GraphVarRename.renameIn(constants, {"mask": "maskX"})
        self.assertIn("global persist $maskX = 0", constants.toStr())

    def test_varState_closureAndEachSectionCutToItsState_noDrawNorResource(self):
        ini, templates = self._section(
            "[Constants]\nglobal persist $mask = 0\nglobal $other = 0\n"
            "\n[Present]\nif $mask != $maskCheck\n\t$mask = $maskCheck\nendif\nrun = CommandListX\npost $maskCheck = 0\n"
            "\n[KeyMask]\nkey = VK_F1\ntype = cycle\nback = VK_F2\n$mask = 0,1\n$other = 0,1\n"
            "\n[KeyOther]\nkey = VK_F3\n$other = 0,1\n"
            "\n[TextureOverrideTrigger]\nhash = abcdef01\nps-t0 = ResourceX\n$maskCheck = 1\n"
            "\n[TextureOverrideMesh]\nhash = abcdef02\nmatch_first_index = 0\n$mask = 1\n"
            "\n[ResourceX]\nfilename = x.dds\n")
        state = ini.varState({"mask"})
        self.assertEqual(state.vars, {"mask", "maskcheck"})
        self.assertEqual(state.undeclared, {"maskcheck"})

        sections = state.takeSections()
        self.assertEqual([section.name for section in sections], ["Constants", "Present", "KeyMask", "TextureOverrideTrigger"])
        lines = lambda section: [line.strip() for line in section.toStr().splitlines() if line.strip()][1:]
        self.assertEqual(lines(sections[0]), ["global persist $mask = 0"])
        self.assertEqual(lines(sections[1]), ["if $mask != $maskCheck", "$mask = $maskCheck", "endif", "post $maskCheck = 0"])
        self.assertEqual(lines(sections[2]), ["key = VK_F1", "type = cycle", "back = VK_F2", "$mask = 0,1"])
        self.assertEqual(lines(sections[3]), ["hash = abcdef01", "$maskCheck = 1"])
        self.assertEqual(state.takeSections(), [])

        # the file's own sections are untouched
        self.assertIn("run = CommandListX", templates["Present"].toStr())

    def _sat(self, ini, bounds, text):
        cond = FRB.IfPredPart("if " + text, FRB.IfPredPartType.If, ini.z3Ctx).query
        return (bounds & cond).isSatisfiable()

    def test_valuesOf_runsOfThreeOrMoreAreRanges_shorterRunsAreEqualities(self):
        z3 = FRB.Z3Context()
        values = lambda vs: FRB.Z3Predicate.valuesOf(z3, "$x", FRB.Ranges(vs))
        x = lambda text: FRB.IfPredPart("if " + text, FRB.IfPredPartType.If, z3).query

        # one range, and an integer: a value between two of the chain's equalities is not one of them
        oneRange = values([0, 1, 2, 3])
        self.assertIn("to_int", oneRange.toString())
        self.assertFalse((oneRange & x("$x == 4")).isSatisfiable())
        self.assertFalse((oneRange & x("$x > 0 && $x < 1")).isSatisfiable())
        self.assertTrue((oneRange & x("$x == 3")).isSatisfiable())

        # two ranges
        twoRanges = values([0, 1, 2, 5, 6, 7])
        self.assertFalse((twoRanges & x("$x == 3 || $x == 4")).isSatisfiable())
        self.assertTrue((twoRanges & x("$x == 6")).isSatisfiable())

        # no run longer than one value: equalities only, no range and no integer term
        equalities = values([0, 2, 4, 6, 8])
        self.assertNotIn("to_int", equalities.toString())
        self.assertNotIn(">=", equalities.toString())
        self.assertFalse((equalities & x("$x == 1")).isSatisfiable())
        self.assertTrue((equalities & x("$x == 8")).isSatisfiable())

        # a run of two is two equalities
        self.assertNotIn("to_int", values([3, 4]).toString())
        self.assertFalse((values([]) & x("$x == 0")).isSatisfiable())

    def test_withValue_theConditionWithTheVariableSet_otherVariablesKept(self):
        z3 = FRB.Z3Context()
        x = lambda text: FRB.IfPredPart("if " + text, FRB.IfPredPartType.If, z3).query
        gated = x("!($mod_enabled == 0) && vs == 1718.3")

        # on the pass the mod tags: what is left is the rest of the condition
        onPass = gated.withValue("vs", "1718.3")
        self.assertNotIn("vs", onPass.toString())
        self.assertTrue((onPass & x("$mod_enabled == 1")).isSatisfiable())
        self.assertFalse((onPass & x("$mod_enabled == 0")).isSatisfiable())

        # on another pass it never holds; a condition that does not read the variable is unchanged
        self.assertFalse(gated.withValue("vs", "3381.522").isSatisfiable())
        plain = x("$swapvar == 2").withValue("vs", "1718.3")
        self.assertFalse((plain & x("$swapvar == 1")).isSatisfiable())
        self.assertTrue((plain & x("$swapvar == 2")).isSatisfiable())

    def test_variableBounds_keyCycleAndConstants_elseOfAFullChainUnreachable(self):
        ini, _ = self._section(
            "[Constants]\nglobal persist $swapvar = 0\n"
            "\n[KeySwap]\nkey = VK_F1\ntype = cycle\n$swapvar = 0,1,2,3,4,5,6,7,8,9,10,11\n"
            "\n[TextureOverrideBody]\nhash = abcdef01\nif $swapvar == 0\n\tx = 1\nendif\n")
        bounds = ini.variableBounds()
        chain = " && ".join(f"!($swapvar == {i})" for i in range(12))
        self.assertFalse(self._sat(ini, bounds, chain))
        self.assertTrue(self._sat(ini, bounds, "$swapvar == 11"))

    def test_variableBounds_literalsAnywhere_undeclaredStartsAtZero_spellingsAndTwoVariablesAnded(self):
        ini, _ = self._section(
            "[Constants]\nglobal $a = 5\nglobal $b\n"
            "\n[KeyA]\nkey = VK_F1\n$a = 5,6\n"
            "\n[CommandListX]\nif $B == 1\n\t$c = 7\nendif\n$b = 1\n")
        bounds = ini.variableBounds()
        self.assertFalse(self._sat(ini, bounds, "$a == 0"))        # declared with a value: no 0
        self.assertTrue(self._sat(ini, bounds, "$a == 6"))
        self.assertTrue(self._sat(ini, bounds, "$b == 0"))         # declared without one: 0
        self.assertFalse(self._sat(ini, bounds, "$B == 2"))        # another spelling of $b
        self.assertTrue(self._sat(ini, bounds, "$c == 0"))         # undeclared: 0
        self.assertFalse(self._sat(ini, bounds, "$c == 1"))
        self.assertFalse(self._sat(ini, bounds, "$a == 6 && $c == 1"))

    def test_variableBounds_nonLiteralOrNamespaced_unconstrained_noneWhenNothingIs(self):
        ini, _ = self._section(
            "[Constants]\nglobal $a = 0\nglobal $f = 0\n"
            "\n[KeyA]\nkey = VK_F1\n$a = 0,1\n$f = 0.5\n"
            "\n[Present]\n$a = $a + 1\n$\\other\\swapvar = 3\n")
        self.assertIsNone(ini.variableBounds())

        ini, _ = self._section("[Present]\nif $\\other\\swapvar == 1\n\tx = 1\nendif\n")
        self.assertIsNone(ini.variableBounds())

    def test_variableBounds_anEmptyEntryWritesNothing(self):
        # a cycle's blank step leaves the variable as it is, and a line with no value is one 3DMigoto ignores (two real
        # Chisa mods: `$haircolor = 0,1,` and a stray `$swapvar_eyes` line in another key's section)
        ini, _ = self._section(
            "[Constants]\nglobal persist $hair = 0\nglobal persist $eyes = 0\n"
            "\n[KeyHair]\nkey = VK_F1\ntype = cycle\n$hair = 0,1,\n$eyes\n"
            "\n[KeyEyes]\nkey = VK_F2\ntype = cycle\n$eyes = -1, 0,1\n")
        bounds = ini.variableBounds()
        self.assertIsNotNone(bounds)
        self.assertTrue(self._sat(ini, bounds, "$hair == 1"))
        self.assertFalse(self._sat(ini, bounds, "!($hair == 0) && !($hair == 1)"))
        self.assertTrue(self._sat(ini, bounds, "$eyes == -1"))
        self.assertFalse(self._sat(ini, bounds, "!($eyes == -1) && !($eyes == 0) && !($eyes == 1)"))

    def test_variableBounds_rebuiltAfterClear(self):
        ini, _ = self._section("[KeyA]\nkey = VK_F1\n$a = 0,1\n")
        self.assertFalse(self._sat(ini, ini.variableBounds(), "$a == 2"))
        ini.clear()
        bounds = ini.variableBounds()
        self.assertIsNotNone(bounds)
        self.assertFalse(self._sat(ini, bounds, "$a == 2"))

    def test_removeEmptyBlocks_anIfLeftWithNoLineGoes_andAnEnclosingOneWithIt(self):
        ini, templates = self._section("[Present]\nif $a == 1\n\tif $b == 1\n\t\tx = 1\n\tendif\nendif\nif $c == 1\n\ty = 2\nendif\nz = 3\n")
        present = templates["Present"].deepcopy()
        for part in present.parts:
            if isinstance(part, FRB.IfContentPart):
                entries = part.entries()
                for i in reversed(range(len(entries))):
                    if entries[i][0] == "x":
                        part.removeKVPAt(i)
        self.assertTrue(present.removeEmptyBlocks())
        text = present.toStr()
        self.assertNotIn("$a", text)
        self.assertNotIn("$b", text)
        self.assertIn("if $c == 1", text)
        self.assertIn("z = 3", text)
        self.assertFalse(present.removeEmptyBlocks())

    def test_texThumbprint_identifiesTheCleanWinnerOnly(self):
        stored = [0, 64, 128, 255]
        self.assertAlmostEqual(FRB.TexThumbprint.correlation([0.0, 64.0, 128.0, 255.0], stored), 1.0)
        table = {"same": stored, "inverse": [255, 191, 127, 0]}
        self.assertEqual(FRB.TexThumbprint.identify([1.0, 60.0, 130.0, 250.0], table, 0.9, 0.5), "same")
        self.assertIsNone(FRB.TexThumbprint.identify([1.0, 60.0, 130.0, 250.0], {"a": stored, "b": stored}, 0.9, 0.5))
        self.assertIsNone(FRB.TexThumbprint.of(os.path.join(tempfile.gettempdir(), "noSuchTexture.dds"), 16))

    def test_regRemove_aListCanNameOneKeyTwice(self):
        part = FRB.IfContentPart({"vs-cb3": [(0, "ref ResourceA"), (1, "ref ResourceB"), (2, "ResourceC")]}, 0)
        remove = FRB.RegRemove([("vs-cb3", FRB.RegRemove.valueStartsWith("ref ResourceA")),
                                ("vs-cb3", FRB.RegRemove.valueStartsWith("ref ResourceB"))])
        remove.edit(part, "TextureOverrideX", None)
        self.assertEqual(part.getVals("vs-cb3"), ["ResourceC"])

    def test_cppBaseIniParser_parse_runsABuiltParser(self):
        folder = tempfile.mkdtemp(prefix = "AGRemapParity")
        path = os.path.join(folder, "mod.ini")
        with open(path, "w", encoding = "utf-8") as file:
            file.write("[TextureOverrideRaidenShogunBody]\nhash = 428c56cd\nmatch_first_index = 17769\n")
        ini = FRB.IniFile(file = path)
        ini.classify()
        modType = FRB.ModTypes.Raiden.value
        parser = modType.iniParseBuilder.build(ini, modType.name, None, modType.modTypeId)
        parser.parse()
        self.assertIsInstance(parser.parseData, FRB.IniParseData)

    def test_gimiParser_textureOverrides_firstOwnThisPerHashedSection(self):
        folder = tempfile.mkdtemp(prefix = "AGRemapParity")
        path = os.path.join(folder, "mod.ini")
        with open(path, "w", encoding = "utf-8") as file:
            file.write("[TextureOverrideA]\nhash = ABCD1234\nthis = ResourceA\nthis = ResourceB\n\n"
                       "[TextureOverrideNoHash]\nthis = ResourceC\n\n"
                       "[TextureOverrideB]\nhash = 0000ffff\nif $x == 1\n    this = ref ResourceD\nendif\n\n"
                       "[ResourceA]\nfilename = a.dds\n")
        ini = FRB.IniFile(file = path)
        overrides = FRB.GIMIParser.textureOverrides(ini)
        self.assertEqual([(hash, row.section, row.value) for hash, row in overrides],
                         [("abcd1234", "TextureOverrideA", "ResourceA"), ("0000ffff", "TextureOverrideB", "ref ResourceD")])
        self.assertEqual(overrides[1][1].guards, ["$x == 1"])

    def test_wwmiSections_hideSkipsTheSlotAndMergesItsBones(self):
        hide = FRB.WWMISections.Hide()
        hide.name, hide.comment, hide.vb0Hash = "TextureOverrideXComponent4RemapHide", "; hidden", "b101dcf3"
        hide.indexOffset, hide.indexCount, hide.vgOffset, hide.vgCount = "10", "20", "127", "63"
        hide.slot, hide.mergeSkeletonList = "4", "CommandListMergeSkeletonXRemapFix"
        section = FRB.WWMISections.hideSection(FRB.Z3Context(), hide)
        self.assertEqual(section.name, "TextureOverrideXComponent4RemapHide")
        text = section.toStr()
        for line in ("hash = b101dcf3", "match_first_index = 10", "run = CommandListMergeSkeletonXRemapFix", "handling = skip"):
            self.assertIn(line, text)

    def test_wwmiSections_hideMergeWindow_mergesTheWindowAndSkips(self):
        merge = FRB.WWMISections.Hide()
        merge.name, merge.comment, merge.vb0Hash = "TextureOverrideXComponent2RemapHide", "; hidden", "b101dcf3"
        merge.indexOffset, merge.indexCount, merge.vgOffset, merge.vgCount = "10", "20", "127", "63"
        merge.mergeWindowList = "CommandListMergeWindowRemapFix"
        text = FRB.WWMISections.hideSection(FRB.Z3Context(), merge).toStr()
        for line in ("hash = b101dcf3", "match_first_index = 10", "vg_offset = 127", "run = CommandListMergeWindowRemapFix",
                     "handling = skip", "$object_detected = 1"):
            self.assertIn(line, text)

    def test_wwmiSections_hideLegacyMerge_putsTheGamesBoneDataBack(self):
        z3 = FRB.Z3Context()
        skeleton = FRB.WWMISections.Skeleton()
        skeleton.name = lambda name: name + "XRemapFix"
        skeleton.slotWindows = [("0", "10")]
        bones = FRB.WWMISections.gameBones(skeleton)
        self.assertEqual([reg for reg, _ in bones], ["vs-cb4", "vs-cb3"])

        hide = FRB.WWMISections.Hide()
        hide.name, hide.legacyMergeList, hide.gameBones = "TextureOverrideXComponent0RemapHide", FRB.WWMISections.mergeListName(skeleton, 0), bones
        lines = [line.strip() for line in FRB.WWMISections.hideSection(z3, hide).toStr().split("\n")]
        merge = lines.index("run = " + hide.legacyMergeList)
        for reg, resource in bones:
            self.assertLess(lines.index(f"{resource} = ref {reg}"), merge)
            self.assertGreater(lines.index(f"{reg} = ref {resource}"), merge)

        names = lambda parks: {section.name for section in FRB.WWMISections.skeletonSections(z3, skeleton, parks)}
        self.assertEqual(names(True) - names(False), {resource for _, resource in bones})

    def test_wwmiSections_mergeListNameGoesThroughTheSkeletonsName(self):
        skeleton = FRB.WWMISections.Skeleton()
        skeleton.name = lambda name: name + "RemapFix"
        self.assertEqual(FRB.WWMISections.mergeListName(skeleton, 3), "CommandListMergeSlot3RemapFix")

    @classmethod
    def shaderDraw(cls) -> FRB.WWMISections.ShaderDraw:
        draw = FRB.WWMISections.ShaderDraw()
        draw.name = lambda kind, suffix: kind + "XShader5Draw0" + suffix + "RemapFix"
        draw.draw, draw.onPlan, draw.fallback = "300, 0, 0", "vs == 3381.61", ("drawindexed", "300, 0, 0")
        draw.passes = [[("ps", "XShader.hlsl"), ("ps-t5", "ResourceRamp")], [("ps", "XShaderPass1.hlsl")]]
        draw.assigned = [("ps-t5", "role ramp")]
        return draw

    def test_wwmiSections_shaderDraw_drawsEachPassOnThePlanAndFallsBackElsewhere(self):
        backups = FRB.CustomShaderBackups(lambda reg: "ResourceBackup" + reg.replace("-", ""))
        sections = FRB.WWMISections.shaderDrawSections(FRB.Z3Context(), self.shaderDraw(), backups)
        self.assertEqual([section.name for section in sections],
                         ["CommandListXShader5Draw0RemapFix", "CustomShaderXShader5Draw0RemapFix", "CustomShaderXShader5Draw0RemapFixPass1"])
        listText = sections[0].toStr()
        for line in ("if vs == 3381.61", "ResourceBackuppst5 = ref ps-t5", "run = CustomShaderXShader5Draw0RemapFix",
                     "run = CustomShaderXShader5Draw0RemapFixPass1", "ps-t5 = ref ResourceBackuppst5", "else", "drawindexed = 300, 0, 0"):
            self.assertIn(line, listText)
        self.assertIn("ps-t5 = ResourceRamp", sections[1].toStr())
        self.assertIn("drawindexed = 300, 0, 0", sections[2].toStr())
        self.assertEqual(backups.registers(), ["ps-t5"])
        self.assertEqual(FRB.WWMISections.shaderDrawConstants(self.shaderDraw()), [])

    def test_wwmiSections_shaderDraw_noFallbackDrawsNothingOffThePlan(self):
        draw = self.shaderDraw()
        draw.fallback = ("", "")
        sections = FRB.WWMISections.shaderDrawSections(FRB.Z3Context(), draw, FRB.CustomShaderBackups(lambda reg: "B" + reg))
        listText = sections[0].toStr()
        self.assertIn("run = CustomShaderXShader5Draw0RemapFix", listText)
        self.assertNotIn("else", listText)
        self.assertEqual(listText.count("drawindexed"), 0)

        draw.onlyWith = "o3"
        listText = FRB.WWMISections.shaderDrawSections(FRB.Z3Context(), draw, FRB.CustomShaderBackups(lambda reg: "B" + reg))[0].toStr()
        self.assertIn("if o3 !== null", listText)
        self.assertNotIn("else", listText)

    def test_wwmiSections_shaderDraw_beforeLinesRunInsideTheSaveAndRestore(self):
        draw = self.shaderDraw()
        draw.fallback = ("", "")
        draw.before = [("ps-t7", "ResourceGlow")]
        draw.assigned = [("ps-t7", "")]
        backups = FRB.CustomShaderBackups(lambda reg: "B" + reg.replace("-", ""))
        listText = FRB.WWMISections.shaderDrawSections(FRB.Z3Context(), draw, backups)[0].toStr()
        lines = [line.strip() for line in listText.splitlines()]
        save, bind, run = lines.index("Bpst7 = ref ps-t7"), lines.index("ps-t7 = ResourceGlow"), lines.index("run = CustomShaderXShader5Draw0RemapFix")
        restore = lines.index("ps-t7 = ref Bpst7")
        self.assertLess(save, bind)
        self.assertLess(bind, run)
        self.assertLess(run, restore)

    def test_wwmiSections_shaderDraw_heldBackCountsTheAwaitedDraws(self):
        draw = self.shaderDraw()
        draw.afterTarget, draw.afterDraws, draw.afterCarried = "o3", 2, ["ps-t0"]
        sections = FRB.WWMISections.shaderDrawSections(FRB.Z3Context(), draw, FRB.CustomShaderBackups(lambda reg: "B" + reg))
        names = [section.name for section in sections]
        self.assertEqual(names[:5], ["CommandListXShader5Draw0RemapFix", "CommandListXShader5Draw0AfterRemapFix",
                                     "ResourceXShader5Draw0SeenRemapFix", "ResourceXShader5Draw0PendingRemapFix",
                                     "ResourceXShader5Draw0CarriedPst0RemapFix"])
        self.assertIn("$XShader5Draw0CountRemapFix >= 2", sections[1].toStr())
        self.assertEqual(FRB.WWMISections.shaderDrawConstants(draw),
                         [("global $XShader5Draw0FrameRemapFix", "-1"), ("global $XShader5Draw0CountRemapFix", "0")])

    def test_resRegCollect_skipsKeywords_skipsARef(self):
        skips = FRB.ResRegCollect.skipsKeywords()
        self.assertFalse(skips("vb4", "ref ResourceBlendBufferOverride", None))
        self.assertTrue(skips("vb4", "ResourceBlendBuffer", None))

    def test_regPartEdit_keepsItsEditAndFilter(self):
        add = FRB.RegAdd([("run", "CommandListX")], True, True)
        part = FRB.RegPartEdit(add, lambda name: name == "CommandListCleanup")
        self.assertIs(part.edit, add)
        self.assertTrue(part.sectionFilter("CommandListCleanup"))
        self.assertFalse(part.sectionFilter("CommandListOverride"))

    def test_wwmiRows_theShippedRowsAreTheLists(self):
        ids, name = FRB.ModTypeId, FRB.ModTypeIdTools.getName
        pairs = [(ids.Sanhua, ids.SanhuaExorcist), (ids.SanhuaExorcist, ids.Sanhua), (ids.Chisa, ids.ChisaParfait),
                 (ids.ChisaParfait, ids.Chisa), (ids.Changli, ids.ChangliNymph), (ids.ChangliNymph, ids.Changli),
                 (ids.Lynae, ids.LynaePeppermint), (ids.LynaePeppermint, ids.Lynae),
                 (ids.Mornye, ids.MornyePlush), (ids.MornyePlush, ids.Mornye)]
        for source, target in pairs:
            modType = FRB.ModTypes[name(source)].value
            self.assertIsInstance(modType.iniFixBuilder.factoryOf(name(source), name(target)), FRB.CppIniFixFactory, name(source))
            self.assertIsInstance(modType.iniParseBuilder.factoryOf(name(source)), FRB.CppIniParseFactory, name(source))
            pairList = getattr(FRB, name(source) + "List")
            self.assertEqual(pairList.table().target, target)
        # the shared list over a pair's table, without the pair's own steps, is a factory too
        self.assertIsInstance(FRB.WWMIList.fixer(FRB.SanhuaList.table()), FRB.CppIniFixFactory)
        self.assertIsInstance(FRB.WWMIList.parser(FRB.SanhuaList.table()), FRB.CppIniParseFactory)

    def test_wwmiListTable_textureEdits_readAndReplaced(self):
        table = FRB.MornyePlushList.table()
        self.assertEqual([(role, edit.name) for role, edit in table.texEdits], [("faceMask", "FaceMaskRepack"), ("coatDetail", "CoatCodes"), ("coatMask", "CoatMetalness"), ("coatNormal", "CoatRoughness"), ("coatDiffuse", "CoatWarmth"), ("ramp", "CoatRamp")])
        self.assertEqual([edit.component for _, edit in table.texEdits], ["", "", "", "", "component5"])
        self.assertTrue(table.shapeKeysReordered)

        table.texEdits = [("faceMask", FRB.WWMIList.TexEdit("Blue", lambda run: lambda texture: None))]
        self.assertEqual([(role, edit.name) for role, edit in table.texEdits], [("faceMask", "Blue")])
        self.assertIsInstance(FRB.WWMIList.fixer(table), FRB.CppIniFixFactory)
        with self.assertRaises(TypeError):
            FRB.WWMIList.TexEdit("Blue", 5)

    def test_wwmiFixerRun_theFileDrawnBesideAMask_andItsMetalnessCarried(self):
        # a mod with a mask per variant, and a code map for one of them alone: the other variant is drawn with her game's
        mornye = FRB.ModTypes["Mornye"].value
        folder = tempfile.mkdtemp(prefix = "AGRemapBeside")
        inFolder = lambda name: os.path.normcase(os.path.abspath(os.path.join(folder, name)))
        for name, colour in (("MaskA", (9, 100, 9, 0)), ("MaskB", (9, 100, 9, 0)), ("CodesA", (2, 2, 2, 255))):
            image = Image.new("RGBA", (4, 4), colour)
            image.putpixel((0, 0), (0, 0, 0, 0))
            image.save(os.path.join(folder, name + ".dds"))
        with open(os.path.join(folder, "Position.buf"), "wb") as file:
            file.write(bytes(36))
        hashOf = lambda role: mornye.hashes.get(["Mornye", role])
        with open(os.path.join(folder, "mod.ini"), "w", encoding = "utf-8") as file:
            file.write("[Constants]\nglobal $v = 0\n\n"
                       "[TextureOverrideComponent5]\nhash = 691e4f5f\nmatch_first_index = 173493\nmatch_index_count = 77604\nhandling = skip\n"
                       "CheckTextureOverride = ps-t1\nCheckTextureOverride = ps-t2\ndrawindexed = 3, 0, 0\n\n"
                       "[ResourcePositionBuffer]\ntype = Buffer\nstride = 12\nfilename = Position.buf\n\n"
                       f"[TextureOverrideMask]\nhash = {hashOf('lowerMask')}\nif $v == 0\n    this = ResourceMaskA\nelse\n    this = ResourceMaskB\nendif\n\n"
                       f"[TextureOverrideCodes]\nhash = {hashOf('lowerDetail')}\nif $v == 0\n    this = ResourceCodesA\nendif\n\n"
                       + "".join(f"[Resource{name}]\nfilename = {name}.dds\n\n" for name in ("MaskA", "MaskB", "CodesA")))
        seen = {}
        ramp = FRB.CppTextureFile(os.path.join(folder, "Ramp.dds"))      # one grey a row
        ramp.setPixels(b"".join(bytes([50 * row, 50 * row, 50 * row, row]) for row in range(5)), 1, 5)

        def edit(run):
            fileOf = run.besides("component5", "lowerMask", "lowerDetail")
            for name in ("MaskA", "MaskB", "Other"):
                seen[name] = os.path.normcase(fileOf(os.path.join(folder, name + ".dds")))
            with self.assertRaises(ValueError):
                run.carryMetalness("component5", "lowerMask", "noSuchMap", list(range(16)))
            with self.assertRaises(ValueError):
                run.carryRoughness("component5", "lowerNormal", "lowerMask", "noSuchMap", list(range(16)))
            with self.assertRaises(ValueError):
                run.carryShade("component5", "noSuchMap", 0, 1)
            run.carryShade("component5", "lowerDetail", 0, 1)(ramp)
            return run.carryMetalness("component5", "lowerMask", "lowerDetail", [15] * 16)

        table = FRB.MornyeList.table()
        table.texEdits = [("lowerMask", FRB.WWMIList.TexEdit("Metal", edit))]
        FRB.CppStrategyOverrides.setFixer("Mornye", "MornyePlush", FRB.WWMIList.fixer(table))
        try:
            service = FRB.RemapService(path = folder, downloadMode = FRB.DownloadMode.Disabled, toModTypeIds = {FRB.ModTypeId.MornyePlush})
            service.fix()
        finally:
            FRB.CppStrategyOverrides.clear()

        self.assertEqual({k: str(v) for k, v in dict(service.stats.ini.skipped).items()}, {})
        self.assertEqual(seen["MaskA"], inFolder("CodesA.dds"))
        self.assertEqual(os.path.basename(seen["MaskB"]), "mornyelowerdetailremapdl.dds")
        self.assertEqual(seen["Other"], "")
        # her cloth's shade is 80% her shader's colour and 20% the ramp's row 1; the skin's shader mixes its own colour with row 2,
        # half and half
        plush = FRB.ModTypes["MornyePlush"].value
        hers, its = (mod.getMaterialColour("component5", name + ".shade", None).getTuple()[:3] for mod, name in ((mornye, "lowerDetail"), (plush, "coatDetail")))
        needed = [round(2 * (0.8 * a + 0.2 * 50) - b) for a, b in zip(hers, its)]
        pixels = ramp.getPixels()
        self.assertEqual([list(pixels[row * 4:row * 4 + 4]) for row in range(5)], [[0, 0, 0, 0], [50, 50, 50, 1], needed + [2], [150, 150, 150, 3], [200, 200, 200, 4]])
        added = int(mornye.getMaterialCode("component5", "lowerDetail.metalness.2", None))
        with open(os.path.join(folder, "mod.ini"), encoding = "utf-8") as file:
            fixed = file.read()
        section = fixed[fixed.index("[ResourceMaskAMornyePlushMetalRemapTex]"):]
        with Image.open(os.path.join(folder, re.search(r"filename = (.*)", section)[1].strip())) as image:
            green = image.convert("RGBA").getpixel((1, 1))[1]
        self.assertEqual(green, min(255, 100 + int(mornye.getMaterialCode("component5", "lowerDetail.metalness.2", None))))

    def test_steps_aGraphVarApplyIsNamedAfterItsVariable_withListTakesOnlyBoundEdits(self):
        apply = FRB.GraphVarApply(["a"], lambda a: a, "b")
        self.assertEqual(apply.name, "b")
        apply.name = "renamed"
        self.assertEqual(apply.name, "renamed")

        factory = FRB.ModTypes["Lynae"].value.iniFixBuilder.factoryOf("Lynae", "LynaePeppermint")
        tweaked = factory.withList(lambda steps: steps)
        self.assertIsInstance(tweaked, FRB.CppIniFixFactory)

    def test_wwmiList_oneWayToTweak(self):
        # a WuWa fix is tweaked through withList alone: its list is the edits a fixer built for one .ini
        factory = FRB.LynaeList.fixer()
        self.assertIsInstance(factory.withList(lambda steps: steps), FRB.CppIniFixFactory)
        self.assertFalse(hasattr(FRB, "wwmiSteps"))
        self.assertFalse(hasattr(FRB, "makeWWMIFixer"))

    def test_gimiClassicParser_theTable_inTheOrderTheFixDeclaresIt(self):
        P = FRB.GIMIClassicParser
        table = P.Table(int(FRB.ModTypeId.Kirara), "Kirara", "4_0", "Kirara", ["head", "body"], 20)
        table.objRegs = [P.ObjRegs("head", "ps-t1", "ps-t2", "ps-t0")]
        files = P.files(table)
        self.assertEqual([(file.obj, file.reg, file.role) for file in files],
                         [("head", "ps-t0", "normalmap"), ("head", "ps-t1", "diffuse"), ("head", "ps-t2", "lightmap"), ("head", "ib", "ib"),
                          ("body", "ps-t0", "diffuse"), ("body", "ps-t1", "lightmap"), ("body", "ib", "ib"),
                          ("face", "ps-t0", "diffuse"), ("blend", "vb1", "blend"), ("position", "vb0", "position"),
                          ("texcoord", "vb1", "texcoord")])
        self.assertEqual(files[1].urlPath(), "GI/Kirara/4_0/KiraraHeadDiffuse.dds")
        self.assertEqual(files[1].name, "HeadDiffuse")
        self.assertTrue(files[1].perSection)
        self.assertFalse(files[-1].perSection)

    def test_gimiClassicParser_itsListRewritten_parsesAsItIsToldTo(self):
        # AmberCN's parser, its list handed to Python and given back as it is, fixes a mod exactly as the shipped row does
        mod = ("[TextureOverrideAmberCNBody]\nhash = b41d4d94\nmatch_first_index = 5670\n"
               "ib = ResourceAmberCNBodyIB\nps-t0 = ResourceAmberCNBodyDiffuse\n\n"
               "[ResourceAmberCNBodyIB]\ntype = Buffer\nformat = DXGI_FORMAT_R32_UINT\nfilename = AmberCNBody.ib\n\n"
               "[ResourceAmberCNBodyDiffuse]\nfilename = AmberCNBodyDiffuse.dds\n")
        P = FRB.GIMIClassicParser
        table = P.Table(int(FRB.ModTypeId.AmberCN), "AmberCN", "4_0", "AmberCN", ["head", "body"], 12)
        names = []

        def same(steps):
            names[:] = [step.name for step in steps]
            return steps

        def fixed(parser):
            folder = tempfile.mkdtemp(prefix = "AGRemapParity")
            with open(os.path.join(folder, "mod.ini"), "w", encoding = "utf-8") as file:
                file.write(mod)
            if parser is not None:
                FRB.CppStrategyOverrides.setParser("AmberCN", parser)
            try:
                service = FRB.RemapService(path = folder, downloadMode = FRB.DownloadMode.Disabled, toModTypeIds = {FRB.ModTypeId.Amber})
                service.fix()
            finally:
                FRB.CppStrategyOverrides.clear()
            self.assertEqual(dict(service.stats.ini.skipped), {})
            with open(os.path.join(folder, "mod.ini"), encoding = "utf-8") as file:
                return file.read()

        compiled = fixed(None)
        listed = fixed(P.parser(table, same))
        # downloads are off, so the list stops before the invented sections, the fills and the downloads
        self.assertEqual(names, ["givenAway", "giveAway", "adoptions", "adoptedRefs", "adopt", "collect", "everyFile", "drawsMesh", "notRecoloured",
                                 "notUndrawn", "notSiblingSupplied", "notUnneeded", "filledFirst"])
        self.assertIn("[TextureOverrideAmberCNBodyAmberRemapFix]", listed)
        self.assertEqual(listed, compiled)

        # the parse leaves the files it references and the linked .ini's resources it adopted, for the fix to declare
        self.assertEqual(P.FilesVar, "files")
        self.assertEqual(P.AdoptedRefsVar, "adoptedRefs")
        self.assertTrue(callable(P.componentParser))


    def test_withList_theWholeListRunsWithEditsBuiltInPython(self):
        # the shipped AmberCN -> Amber fix, its list rewritten with edits built in Python: they run in the compiled fix
        folder = tempfile.mkdtemp(prefix = "AGRemapParity")
        with open(os.path.join(folder, "mod.ini"), "w", encoding = "utf-8") as file:
            file.write("[TextureOverrideAmberCNBody]\nhash = b41d4d94\nmatch_first_index = 5670\n"
                       "ib = ResourceAmberCNBodyIB\nps-t0 = ResourceAmberCNBodyDiffuse\n\n"
                       "[ResourceAmberCNBodyIB]\ntype = Buffer\nformat = DXGI_FORMAT_R32_UINT\nfilename = AmberCNBody.ib\n\n"
                       "[ResourceAmberCNBodyDiffuse]\nfilename = AmberCNBodyDiffuse.dds\n")

        seen = []
        body = ("", "body")

        def rewrite(steps):
            seen.extend(step.name for step in steps)
            add = FRB.GraphGroupEdit([{body: [FRB.RegAdd([("run", "CommandListTweak")])]}])
            collect = FRB.ResRegCollect({(0,) + body: "ps-t0"},
                                        {"tex": FRB.TexReplace((0, "", "tweakTex"), FRB.CppTexEditor(), resSubType = "Tweak")})
            return steps + [add, collect]

        amberCN = FRB.ModTypes["AmberCN"].value
        FRB.CppStrategyOverrides.setFixer("AmberCN", "Amber", amberCN.iniFixBuilder.factoryOf("AmberCN", "Amber").withList(rewrite))
        try:
            service = FRB.RemapService(path = folder, downloadMode = FRB.DownloadMode.Disabled, toModTypeIds = {FRB.ModTypeId.Amber})
            service.fix()
        finally:
            FRB.CppStrategyOverrides.clear()

        # the list handed over is the whole fix: GIMIClassicFixer's list, by name
        self.assertEqual(seen, ["declareDownloads", "faceRows", "faceMoves", "split", "blendRemap", "positionEdit", "firstIndex",
                                "removeRegs", "reflectionKeys", "srcRemoveRegs",
                                "removeFixCalls", "remapRegs", "srcRemapRegs", "rename", "moveDrawIndexed", "fixCalls", "remapHashes",
                                "newVals", "faceSwap"])
        self.assertEqual(dict(service.stats.ini.skipped), {})
        with open(os.path.join(folder, "mod.ini"), encoding = "utf-8") as file:
            text = file.read()
        remapped = text[text.index("[TextureOverrideAmberCNBodyAmberRemapFix]"):]
        remapped = remapped[:remapped.index("\n\n")]
        self.assertIn("run = CommandListTweak", remapped)
        self.assertIn("ps-t0 = ResourceAmberCNBodyDiffuseAmberTweakRemapTex", remapped)
