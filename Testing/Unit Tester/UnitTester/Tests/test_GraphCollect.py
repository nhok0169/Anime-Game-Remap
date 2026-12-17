import sys

from .baseIniFileTest import BaseIniFileTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class GraphCollectTest(BaseIniFileTest):
    _collectIniTxt = r"""
[TextureOverrideBody]
hash = 1
match_first_index = 0
ps-t0 = ResourceA
if $x == 1
    ps-t1 = ResourceB
    ps-t3 = ResourceE
else
    ps-t1 = ResourceC
    handling = skip
endif
run = CommandListBody

[CommandListBody]
drawindexed = 10, 0, 0
ps-t2 = ResourceD
"""

    Body = (0, "", "body")

    def parseWith(self, steps):
        self.setupIniTxt(self._collectIniTxt)
        self.createIniFile()
        self._parser = FRB.GIMIParser(self._iniFile, modObjs = [("", "body")], trackKeys = False, commandEdits = steps)
        self.useStrategies(parser = self._parser)
        self._iniFile.parse()
        return self._parser

    def collect(self, keys, **kwargs):
        collect = FRB.GraphCollect({self.Body: keys}, **kwargs)
        self.parseWith([collect])
        return collect.rows

    @classmethod
    def context(cls, row):
        return dict(row.context)

    # ====================== rows ===============================================

    def test_into_isTheStepsNameUntilTheStepIsRenamed(self):
        collect = FRB.GraphCollect({}, into = "rows")
        self.assertEqual((collect.into, collect.name), ("rows", "rows"))
        FRB.BaseIniGraphGroupEdit.named("collect", collect)
        self.assertEqual((collect.into, collect.name), ("rows", "collect"))

    def test_into_setLater_leavesTheStepsName(self):
        collect = FRB.GraphCollect({}, into = "rows")
        collect.into = "other"
        self.assertEqual((collect.into, collect.name), ("other", "rows"))

    def test_everyOccurrence_inWalkOrder_throughRun(self):
        rows = self.collect(["ps-t1", "ps-t2"])
        self.assertEqual([(row.section, row.key, row.value) for row in rows],
                         [("TextureOverrideBody", "ps-t1", "ResourceB"), ("TextureOverrideBody", "ps-t1", "ResourceC"),
                          ("CommandListBody", "ps-t2", "ResourceD")])
        self.assertEqual([row.line for row in rows], [0, 0, 1])
        self.assertEqual({row.graphId for row in rows}, {self.Body})

    def test_aKeyGivenAlone_isOneKey(self):
        self.assertEqual([row.value for row in self.collect("ps-t2")], ["ResourceD"])

    def test_aTestOfTheKeysName_collectsEveryKeyItAccepts_inFirstAppearanceOrder(self):
        rows = self.collect(lambda key: key.startswith("ps-t"))
        self.assertEqual([(row.key, row.value) for row in rows],
                         [("ps-t0", "ResourceA"), ("ps-t1", "ResourceB"), ("ps-t1", "ResourceC"), ("ps-t3", "ResourceE"),
                          ("ps-t2", "ResourceD")])

    def test_valPredicates_dropAnOccurrence(self):
        rows = self.collect(["ps-t1"], valPredicates = {self.Body: lambda key, val, iterData: val != "ResourceB"})
        self.assertEqual([row.value for row in rows], ["ResourceC"])

    def test_noConditions_byDefault(self):
        rows = self.collect(["ps-t2"])
        self.assertIsNone(rows[0].condition)
        self.assertEqual(rows[0].rootSection, "")

    def test_withConditions_eachRowCarriesItsConditionAndRoot(self):
        rows = self.collect(["ps-t1", "ps-t2"], withConditions = True)
        self.assertTrue(all(row.condition is not None for row in rows))
        self.assertEqual({row.rootSection for row in rows}, {"TextureOverrideBody"})

    def test_covers_bothBranches_coverEveryState_oneDoesNot(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        self.assertTrue(FRB.GraphCollect.covers(rows))
        self.assertFalse(FRB.GraphCollect.covers(rows[:1]))
        self.assertTrue(FRB.GraphCollect.covers(rows[:1], rows[0].condition))
        self.assertFalse(FRB.GraphCollect.covers(rows[1:], rows[0].condition))

    def test_covers_aRowWithNoCondition_coversAnything(self):
        rows = self.collect(["ps-t1"])
        self.assertTrue(FRB.GraphCollect.covers(rows[:1]))

    # ====================== lastWord ===========================================

    def test_lastWord_rowsCoveringEveryState_theFirstUnconditioned(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        lines = FRB.GraphCollect.lastWord(rows, None, "ps-t0")
        self.assertEqual([(r.key, r.value, r.condition is None) for r in lines],
                         [("ps-t0", "ResourceB", True), ("ps-t0", "ResourceC", False)])

    def test_lastWord_rowsMissingAState_keepTheirConditions(self):
        rows = self.collect(["ps-t1"], withConditions = True)[:1]
        lines = FRB.GraphCollect.lastWord(rows, None, "ps-t1")
        self.assertEqual([(r.value, r.condition is None) for r in lines], [("ResourceB", False)])

    def test_lastWord_oneValueEverywhere_isOneLine(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        same = [FRB.GraphCollect.Row.conditioned("ResourceB", row.condition) for row in rows]
        self.assertEqual([(r.value, r.condition is None) for r in FRB.GraphCollect.lastWord(same, None, "ps-t1")], [("ResourceB", True)])

    def test_lastWord_nothing_isNothing(self):
        self.assertEqual(FRB.GraphCollect.lastWord([], None, "ps-t1"), [])

    # ====================== whereUnless ========================================

    def test_whereUnless_oneBranchLessTheOther_isThatBranch(self):
        rows, z3 = self.collect(["ps-t1"], withConditions = True), FRB.Z3Context()
        lines = FRB.GraphCollect.whereUnless(rows[:1], rows[1:], "auto", "drawindexed", z3)
        self.assertEqual([(r.key, r.value) for r in lines], [("drawindexed", "auto")])
        self.assertIsNotNone(lines[0].condition)
        self.assertEqual(self.lines(FRB.GraphCollect.templateOf(lines, z3)), ["[]", "if $x == 1", "drawindexed = auto", "endif"])

    def test_whereUnless_aBranchLessItself_isNothing(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        self.assertEqual(FRB.GraphCollect.whereUnless(rows[:1], rows[:1], "auto", "drawindexed", FRB.Z3Context()), [])

    def test_whereUnless_anUnconditionedUnless_isNothing(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        always = [FRB.GraphCollect.Row.conditioned("x", None)]
        self.assertEqual(FRB.GraphCollect.whereUnless(rows, always, "auto", "drawindexed", FRB.Z3Context()), [])

    def test_whereUnless_noRows_isNothing(self):
        self.assertEqual(FRB.GraphCollect.whereUnless([], [], "auto", "drawindexed", FRB.Z3Context()), [])

    def test_whereUnless_unconditionedRowsAndNoUnless_haveNoCondition(self):
        always = [FRB.GraphCollect.Row.conditioned("x", None)]
        lines = FRB.GraphCollect.whereUnless(always, [], "auto", "drawindexed", FRB.Z3Context())
        self.assertEqual([(r.value, r.condition is None) for r in lines], [("auto", True)])

    def test_whereUnless_unconditionedRowsLessABranch_isTheOtherBranch(self):
        rows, z3 = self.collect(["ps-t1"], withConditions = True), FRB.Z3Context()
        always = [FRB.GraphCollect.Row.conditioned("x", None)]
        both = FRB.GraphCollect.whereUnless(always, rows[:1], "auto", "drawindexed", z3)
        self.assertEqual(len(both), 1)
        self.assertEqual(FRB.GraphCollect.whereUnless(both, rows[1:], "auto", "drawindexed", z3), [])

    # ====================== templateOf =========================================

    @classmethod
    def lines(cls, template):
        return [line.strip() for line in template.toStr().splitlines()]

    def test_templateOf_eachRowUnderItsCondition_inOrder(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        template = FRB.GraphCollect.templateOf(rows, FRB.Z3Context())
        self.assertEqual(self.lines(template), ["[]", "if $x == 1", "ps-t1 = ResourceB", "endif",
                                                "if !($x == 1)", "ps-t1 = ResourceC", "endif"])

    def test_templateOf_rowsOfOneConditionInARow_shareOneBlock(self):
        rows = self.collect(["ps-t1", "ps-t3"], withConditions = True)
        rows = [row for row in rows if row.value != "ResourceC"]
        template = FRB.GraphCollect.templateOf(rows, FRB.Z3Context(), "Name")
        self.assertEqual(self.lines(template), ["[Name]", "if $x == 1", "ps-t1 = ResourceB", "ps-t3 = ResourceE", "endif"])

    def test_templateOf_aRowThatAlwaysHolds_hasNoIf(self):
        rows = self.collect(["ps-t0", "ps-t2"], withConditions = True)
        self.assertEqual(self.lines(FRB.GraphCollect.templateOf(rows, FRB.Z3Context())),
                         ["[]", "ps-t0 = ResourceA", "ps-t2 = ResourceD"])

    def test_templateOf_aMadeRow_writesItsKey_andCarriesTheCollectedCondition(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        made = [FRB.GraphCollect.Row.conditioned("ResourceF", None, "ps-t5"),
                FRB.GraphCollect.Row.conditioned("ResourceG", rows[0].condition, "ps-t5")]
        self.assertEqual(made[0].key, "ps-t5")
        self.assertEqual(self.lines(FRB.GraphCollect.templateOf(made, FRB.Z3Context())),
                         ["[]", "ps-t5 = ResourceF", "if $x == 1", "ps-t5 = ResourceG", "endif"])

    def test_distinctRows_eachLineOnce_noneOfTheExcluded(self):
        row = FRB.GraphCollect.Row.conditioned
        rows = [row("1", None, "$a"), row(" 1 ", None, "$a "), row("2", None, "$b"), row("3", None, "$c")]
        kept = FRB.GraphCollect.distinctRows(rows, [row("2", None, "$b")])
        self.assertEqual([(r.key, r.value) for r in kept], [("$a", "1"), ("$c", "3")])

    def test_distinctRows_aKeyOfAnotherCase_isTheSameLine(self):
        row = FRB.GraphCollect.Row.conditioned
        kept = FRB.GraphCollect.distinctRows([row("1", None, "$Active"), row("1", None, "$active")], [])
        self.assertEqual([r.key for r in kept], ["$Active"])

    def test_rowsOf_aValue_keepsOnlyItsRows_comparedAs3DMigotoReadsIt(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        obj = self.Body[1:]
        self.assertEqual([r.value for r in FRB.GraphCollect.rowsOf(rows, obj, "PS-T1", " resourceb ")], ["ResourceB"])
        self.assertEqual(len(FRB.GraphCollect.rowsOf(rows, obj, "ps-t1")), 2)

    def test_distinctRows_aLineUnderAnotherCondition_isAnotherLine(self):
        rows = self.collect(["ps-t1"], withConditions = True)
        made = FRB.GraphCollect.Row.conditioned("ResourceB", None, "ps-t1")
        kept = FRB.GraphCollect.distinctRows([made] + rows + rows)
        self.assertEqual([r.value for r in kept], ["ResourceB", "ResourceB", "ResourceC"])

    def test_templateOf_noRows_anEmptySection(self):
        self.assertEqual(len(FRB.GraphCollect.templateOf([], FRB.Z3Context(), "Empty").parts), 0)

    def test_guards_theBranchesThePartSitsIn_inItsOwnSection(self):
        rows = self.collect(["ps-t0", "ps-t1"])
        self.assertEqual([(row.value, row.guards) for row in rows],
                         [("ResourceA", []), ("ResourceB", ["$x == 1"]), ("ResourceC", ["else"])])

    def test_guards_ofACalledSection_leaveOutTheCallersBranches(self):
        rows = self.collect(["ps-t2"], withConditions = True)
        self.assertEqual(rows[0].guards, [])

    def test_guards_nested_outermostFirst_andAnElseIfReplacesItsBranch(self):
        self.setupIniTxt(r"""
[TextureOverrideBody]
hash = 1
match_first_index = 0
if $a == 1
    if $b == 2
        ps-t0 = ResourceA
    else if $b == 3
        ps-t0 = ResourceB
    endif
    ps-t0 = ResourceC
endif
ps-t0 = ResourceD
""")
        self.createIniFile()
        collect = FRB.GraphCollect({self.Body: ["ps-t0"]})
        self._parser = FRB.GIMIParser(self._iniFile, modObjs = [("", "body")], trackKeys = False, commandEdits = [collect])
        self.useStrategies(parser = self._parser)
        self._iniFile.parse()
        self.assertEqual([(row.value, row.guards) for row in collect.rows],
                         [("ResourceA", ["$a == 1", "$b == 2"]), ("ResourceB", ["$a == 1", "$b == 3"]),
                          ("ResourceC", ["$a == 1"]), ("ResourceD", [])])

    def test_position_thePartsPlaceInItsSection_countingIfLines(self):
        self.setupIniTxt(r"""
[TextureOverrideBody]
hash = 1
match_first_index = 0
if $a == 1
    ps-t0 = ResourceA
endif
ps-t0 = ResourceB
""")
        self.createIniFile()
        collect = FRB.GraphCollect({self.Body: ["ps-t0"]})
        self._parser = FRB.GIMIParser(self._iniFile, modObjs = [("", "body")], trackKeys = False, commandEdits = [collect])
        self.useStrategies(parser = self._parser)
        self._iniFile.parse()
        self.assertEqual([(row.value, row.position) for row in collect.rows], [("ResourceA", 2), ("ResourceB", 4)])

    def test_blocks_twoBranchesOfTheSameTest_areTwoBlocks_andANestedPartStartsWithItsParents(self):
        self.setupIniTxt(r"""
[TextureOverrideBody]
hash = 1
match_first_index = 0
if $a == 1
    ps-t0 = ResourceA
    if $b == 2
        ps-t0 = ResourceB
    else
        ps-t0 = ResourceC
    endif
endif
if $a == 1
    ps-t0 = ResourceD
endif
ps-t0 = ResourceE
""")
        self.createIniFile()
        collect = FRB.GraphCollect({self.Body: ["ps-t0"]})
        self._parser = FRB.GIMIParser(self._iniFile, modObjs = [("", "body")], trackKeys = False, commandEdits = [collect])
        self.useStrategies(parser = self._parser)
        self._iniFile.parse()
        blocks = {row.value: row.blocks for row in collect.rows}

        self.assertEqual({row.value: row.guards for row in collect.rows}["ResourceD"], ["$a == 1"])
        self.assertEqual(len(blocks["ResourceA"]), 1)
        self.assertNotEqual(blocks["ResourceA"], blocks["ResourceD"])
        self.assertEqual(blocks["ResourceB"][:1], blocks["ResourceA"])
        self.assertEqual(blocks["ResourceC"][:1], blocks["ResourceA"])
        self.assertNotEqual(blocks["ResourceB"], blocks["ResourceC"])
        self.assertEqual(blocks["ResourceE"], [])

    def test_varApply_readsWhatEarlierStepsFiled_andFilesIntoTheParsersOwnData(self):
        seen = []
        def files(rows):
            seen.extend(row.value for row in rows)
            data = FRB.IniParseData.ResourceData()
            data.resourceFiles = {"resourcestep": "step.buf"}
            return data

        parser = self.parseWith([FRB.GraphCollect({self.Body: ["ps-t1"]}, into = "body"),
                                 FRB.GraphVarApply(["body"], files, FRB.IniParseData.ResourceDataVar)])

        self.assertEqual(seen, ["ResourceB", "ResourceC"])
        self.assertEqual(parser.parseData.resourceFile("ResourceStep"), "step.buf")

    def test_varApply_runInOrder_aLaterOneSeesWhatAnEarlierOneMade(self):
        seen = []
        parser = self.parseWith([FRB.GraphVarApply([], lambda: "a.buf", "a"),
                                 FRB.GraphVarApply(["a"], lambda a: seen.append(a), "b")])
        self.assertEqual(seen, ["a.buf"])
        self.assertNotIn("b", parser.parseData.variables())

    def test_firstCollected_aKeyInTheSectionItself_sectionMatchedRegardlessOfCase(self):
        parser = self.parseWith([FRB.GraphCollect({self.Body: ["ps-t1", "ps-t2"]}, into = "body")])
        data = parser.parseData
        self.assertEqual(data.firstCollected("body", "textureoverridebody", "ps-t1").value, "ResourceB")
        self.assertEqual(data.firstCollected("body", "CommandListBody", "ps-t2").value, "ResourceD")
        self.assertIsNone(data.firstCollected("body", "TextureOverrideBody", "ps-t2"))
        self.assertIsNone(data.firstCollected("other", "TextureOverrideBody", "ps-t1"))

    def test_collectedSections_inTheOrderTheyAreWritten(self):
        parser = self.parseWith([FRB.GraphCollect({self.Body: ["ps-t2", "ps-t1"]}, into = "body")])
        self.assertEqual(parser.parseData.collectedSections("body"), ["TextureOverrideBody", "CommandListBody"])
        self.assertEqual(parser.parseData.collectedSections("other"), [])

    def test_sectionRows_asWritten_notGroupedByKey(self):
        parser = self.parseWith([FRB.GraphCollect({self.Body: ["ps-t3", "ps-t0", "ps-t1"]}, into = "body")])
        rows = parser.parseData.sectionRows("body", "TextureOverrideBody")

        # the collect files ps-t3's row before ps-t0's; as written, ps-t0 comes first
        self.assertEqual([(row.key, row.value) for row in rows],
                         [("ps-t0", "ResourceA"), ("ps-t1", "ResourceB"), ("ps-t3", "ResourceE"), ("ps-t1", "ResourceC")])
        self.assertEqual(parser.parseData.sectionRows("body", "NoSuchSection"), [])

    # ====================== context ============================================

    def test_context_aValueSetInTheCallerBeforeRun_isCarriedWithNoLine(self):
        row = self.collect(["ps-t2"], contextKeys = {self.Body: ["ps-t0"]})[0]
        self.assertEqual(self.context(row)["ps-t0"], [(None, "ResourceA")])

    def test_context_aKeyInTheSamePart_givesItsLines(self):
        row = self.collect(["ps-t2"], contextKeys = {self.Body: ["drawindexed"]})[0]
        self.assertEqual(self.context(row)["drawindexed"], [(0, "10, 0, 0")])

    def test_context_aSiblingBranchIsNeverCarried(self):
        rows = self.collect(["handling"], contextKeys = {self.Body: ["ps-t3"]})
        self.assertEqual(self.context(rows[0])["ps-t3"], [])

    def test_context_aBranchsValueDoesNotLeakPastItsEndif(self):
        row = self.collect(["ps-t2"], contextKeys = {self.Body: ["handling"]})[0]
        self.assertEqual(self.context(row)["handling"], [])

    def test_context_inTheOrderNamed(self):
        row = self.collect(["ps-t2"], contextKeys = {self.Body: ["handling", "drawindexed", "ps-t0"]})[0]
        self.assertEqual([key for key, _ in row.context], ["handling", "drawindexed", "ps-t0"])

    # ====================== in a parser ========================================

    def test_aNamedCollectInParseSteps_filesItsRows(self):
        collect = FRB.GraphCollect({self.Body: ["ps-t1"]}, into = "textures")
        parser = self.parseWith([collect])
        self.assertEqual([row.value for row in parser.parseData.collected("textures")], ["ResourceB", "ResourceC"])
        self.assertEqual(parser.parseData.collected("other"), [])

    def test_anUnnamedCollect_filesNothing(self):
        parser = self.parseWith([FRB.GraphCollect({self.Body: ["ps-t1"]})])
        self.assertEqual(parser.parseData.collected(""), [])

    # ====================== groups =============================================

    def test_everyGroup_collectsInEveryGroupHoldingTheGraph(self):
        parser = self.parseWith([])
        groups = parser.parse()
        FRB.GraphGroupRemap(remap = {self.Body: [self.Body, (1, "", "body", lambda name: name + "Copy")]}).edit(groups, None)

        named = FRB.GraphCollect({self.Body: ["ps-t2"]})
        named.edit(groups, None)
        self.assertEqual([row.graphId for row in named.rows], [self.Body])

        every = FRB.GraphCollect({self.Body: ["ps-t2"]}, everyGroup = True)
        every.edit(groups, None)
        self.assertEqual([row.graphId for row in every.rows], [self.Body, (1, "", "body")])
        self.assertEqual(list(every.keys), [self.Body])

    def test_TexRegLayout_readRows_firstBindingAtEachRegister(self):
        rows = self.collect(["ps-t0", "ps-t1", "ps-t2"], withConditions = True)
        reading = FRB.TexRegLayout.readRows(rows, ("", "body"), ["ps-t0", "ps-t1", "ps-t2"], False)
        self.assertEqual(reading.regs, ["ps-t0", "ps-t1", "ps-t2"])
        self.assertTrue(reading.normalMap)              # it binds ps-t2, which only the normal-map layout has
        self.assertFalse(reading.named)                 # ResourceA / B / D name no role

    def test_TexRegLayout_readRows_anObjectBindingNone_readsAsNoBindings(self):
        rows = self.collect(["ps-t0", "ps-t1", "ps-t2"], withConditions = True)
        reading = FRB.TexRegLayout.readRows(rows, ("", "head"), ["ps-t0", "ps-t1", "ps-t2"], True)
        self.assertEqual(reading.regs, [])
        self.assertTrue(reading.normalMap)
        self.assertFalse(reading.named)

    def test_TexRegLayout_readRows_placedBindings_leftOut_whereTheObjectBindsItsOwn(self):
        rows = self.collect(["ps-t0", "ps-t1", "ps-t2"], withConditions = True)
        reading = FRB.TexRegLayout.readRows(rows, ("", "body"), ["ps-t0", "ps-t1", "ps-t2"], False, {"ResourceD": "lightmap"})
        self.assertEqual(reading.regs, ["ps-t0", "ps-t1"])  # ResourceD at ps-t2 was placed: it says nothing
        self.assertFalse(reading.normalMap)

    def test_TexRegLayout_readRows_onlyPlacedBindings_readAsTheirRoles(self):
        rows = self.collect(["ps-t0", "ps-t1", "ps-t2"], withConditions = True)
        placed = {"ResourceA": "diffuse", "ResourceB": "lightmap", "ResourceC": "lightmap", "ResourceD": ""}
        reading = FRB.TexRegLayout.readRows(rows, ("", "body"), ["ps-t0", "ps-t1", "ps-t2"], True, placed)
        self.assertEqual(reading.regs, ["ps-t0", "ps-t1"])  # an empty role says nothing
        self.assertFalse(reading.normalMap)                 # a diffuse at ps-t0: the plain layout
        self.assertFalse(reading.named)                     # the fix's bindings, not names to believe

        placed = {"ResourceA": "normalmap", "ResourceB": "diffuse", "ResourceC": "diffuse"}
        reading = FRB.TexRegLayout.readRows(rows, ("", "body"), ["ps-t0", "ps-t1"], False, placed)
        self.assertTrue(reading.normalMap)                  # a diffuse at ps-t1: the normal-map layout

    def test_TexRegLayout_readRows_anObjectBindingNone_readsAsItsDonor_withTheDonorsDefault(self):
        rows = self.collect(["ps-t0", "ps-t1", "ps-t2"], withConditions = True)
        regs = ["ps-t0", "ps-t1", "ps-t2"]
        own = FRB.TexRegLayout.readRows(rows, ("", "body"), regs, False)
        reading = FRB.TexRegLayout.readRows(rows, ("", "head"), regs, False, donor = ("", "body"))
        self.assertEqual(reading.regs, own.regs)
        self.assertEqual(reading.normalMap, own.normalMap)

        # a donor that binds none either: the donor's own default, else the object's
        reading = FRB.TexRegLayout.readRows(rows, ("", "head"), regs, False, donor = ("", "eye"), donorNormalMapByDefault = True)
        self.assertTrue(reading.normalMap)
        reading = FRB.TexRegLayout.readRows(rows, ("", "head"), regs, False, donor = ("", "eye"))
        self.assertFalse(reading.normalMap)

        # an object binding its own is read as itself
        reading = FRB.TexRegLayout.readRows(rows, ("", "body"), regs, False, donor = ("", "eye"), donorNormalMapByDefault = True)
        self.assertEqual(reading.regs, own.regs)

    def test_TexRegLayout_readRows_aSectionCallingNNFixAlone_isPlain(self):
        K = FRB.IniKeywords
        for call, normalMap in [(K.NNFixPath, False), (K.ORFixPath, True)]:
            with self.subTest(call = call):
                self.setupIniTxt(f"""
[TextureOverrideBody]
hash = 1
match_first_index = 0
ps-t0 = ResourceBodyNormalMap
ps-t1 = ResourceBodyDiffuse
ps-t2 = ResourceBodyLightMap
run = {call}
""")
                self.createIniFile()
                collect = FRB.GraphCollect({self.Body: ["ps-t0", "ps-t1", "ps-t2", K.Run]}, withConditions = True)
                parser = FRB.GIMIParser(self._iniFile, modObjs = [("", "body")], trackKeys = False, commandEdits = [collect])
                self.useStrategies(parser = parser)
                self._iniFile.parse()
                reading = FRB.TexRegLayout.readRows(collect.rows, ("", "body"), FRB.TexRegLayout.registers(), True)
                self.assertEqual(reading.normalMap, normalMap)
                self.assertEqual(reading.roles.diffuse, FRB.TexRegLayout.fixLibraryRoles(normalMap).diffuse)

    def test_clear_emptiesTheRows(self):
        collect = FRB.GraphCollect({self.Body: ["ps-t2"]})
        self.parseWith([collect])
        self.assertEqual(len(collect.rows), 1)
        collect.clear()
        self.assertEqual(collect.rows, [])
