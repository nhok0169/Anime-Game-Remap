##### Credits

# ===== Anime Game Remap (AG Remap) =====
# Authors: Albert Gold#2696, NK#1321
#
# if you used it to remap your mods pls give credit for "Albert Gold#2696" and "Nhok0169"
# Special Thanks:
#   nguen#2011 (for support)
#   SilentNightSound#7430 (for internal knowdege so wrote the blendCorrection code)
#   HazrateGolabi#1364 (for being awesome, and improving the code)

##### EndCredits

##### ExtImports
import sys
##### EndExtImports

##### LocalImports
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB
##### EndLocalImports


class _FakeIni():
    """
    The only thing :meth:`RegFillMissing.editFromIni` ever reads off an `.ini` file is its
    ``downloadMode`` -- a real ``IniFile`` needs a whole classifier/parser setup to construct, and
    none of it is relevant here
    """

    def __init__(self, downloadMode):
        self.downloadMode = downloadMode


class RegFillMissingTest(BaseUnitTest):
    def makeGraph(self, name: str = "a", src = None) -> FRB.IniSectionGraph:
        if (src is None):
            src = {"x": [(0, "1")]}

        return FRB.IniSectionGraph({name: FRB.IfTemplate([FRB.IfContentPart(src, 0)], name = name)}, [name])

    def entries(self, graph: FRB.IniSectionGraph, name: str = "a", partInd: int = 0):
        return graph.getSection(name).parts[partInd].entries()

    # ================================================
    # =================== __init__ ====================

    def test_init_setsAttributes(self):
        fillMissing = [("a", "1")]
        edit = FRB.RegFillMissing("ib", fillMissing, fillMode = FRB.RegFillMissingMode.TopdownCover,
                                  dependOnDownload = True)

        self.assertEqual(edit.reg, "ib")
        self.assertIs(edit.fillMissing, fillMissing)
        self.assertIs(edit.fillMode, FRB.RegFillMissingMode.TopdownCover)
        self.assertTrue(edit.dependOnDownload)

    def test_init_settingsAsArguments(self):
        edit = FRB.RegFillMissing("ps-t0", "ResourceX", FRB.RegFillMissingMode.TopdownCover, coverOnlyUncovered = True,
                                  everyMissingPart = True, skipWhen = ("handling", "skip"), bindBefore = "drawindexed")
        self.assertTrue(edit.coverOnlyUncovered)
        self.assertTrue(edit.everyMissingPart)
        self.assertEqual(edit.skipWhen, ("handling", "skip"))
        self.assertEqual(edit.bindBefore, "drawindexed")

    def test_init_coverSettingsAsArguments(self):
        edit = FRB.RegFillMissing("ps-t0", "ResourceX", FRB.RegFillMissingMode.TopdownCover, coverRegs = ["ps-t1"],
                                  onlyWhenAbsent = True, countMissingElse = True)
        self.assertEqual(edit.coverRegs, ["ps-t1"])
        self.assertTrue(edit.onlyWhenAbsent)
        self.assertTrue(edit.countMissingElse)

    def test_init_settingsDefaultOff(self):
        edit = FRB.RegFillMissing("ib", "null")
        self.assertFalse(edit.coverOnlyUncovered)
        self.assertFalse(edit.everyMissingPart)
        self.assertIsNone(edit.skipWhen)
        self.assertIsNone(edit.bindBefore)
        self.assertEqual(edit.coverRegs, [])
        self.assertFalse(edit.onlyWhenAbsent)
        self.assertFalse(edit.countMissingElse)

    def test_init_defaults_fillMissingModeAndNoDownloadDependency(self):
        edit = FRB.RegFillMissing("ib", "null")

        self.assertIs(edit.fillMode, FRB.RegFillMissingMode.FillMissing)
        self.assertFalse(edit.dependOnDownload)

    def test_init_callableFillMissing_keepsTheExactCallable(self):
        # pybind11's std::function caster cannot hand a callable back as the same callable, so the
        # binding has to remember the caller's own object
        fn = lambda part: part
        edit = FRB.RegFillMissing("ib", fn)
        self.assertIs(edit.fillMissing, fn)

    def test_isSubclassOfBaseIniGraphEdit(self):
        self.assertTrue(issubclass(FRB.RegFillMissing, FRB.BaseIniGraphEdit))
        self.assertIsInstance(FRB.RegFillMissing("ib", "null"), FRB.BaseIniGraphEdit)

    # ================================================
    # ============= edit -- FillMissing mode ==========

    def test_edit_returnsTheSameGraphInstance(self):
        graph = self.makeGraph()
        result = FRB.RegFillMissing("z", "9").edit(graph, None)
        self.assertIs(result, graph)

    def test_edit_strFillMissing_addsTheKVPToTheBackOfTheMissingPart(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", "9").edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_edit_listFillMissing_addsEveryKVPToTheBackOfTheMissingPart(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", [("z", "9"), ("w", "8")]).edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "9"), ("w", "8")])

    def test_edit_callableFillMissing_calledWithTheMissingPart(self):
        graph = self.makeGraph()
        seen = []

        def fill(part):
            seen.append(part)
            part.addKVP("z", "9")

        FRB.RegFillMissing("z", fill).edit(graph, None)

        self.assertEqual(len(seen), 1)
        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_edit_keyAlreadyPresent_nothingAdded(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("x", "9").edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1")])

    def test_edit_manySectionsMissingTheKey_eachPartFilledExactlyOnce(self):
        # "parentA"/"parentB" both call the same "child" and none of the three has the register --
        # every missing part gets filled, and the shared "child" part exactly once even though it is
        # reachable from both parents (the `partVisited` guard the pure-Python original also had)
        sections = {
            "parentA": FRB.IfTemplate([FRB.IfContentPart({"a": [(0, "1")], "run": [(1, "child")]}, 0)], name = "parentA"),
            "parentB": FRB.IfTemplate([FRB.IfContentPart({"b": [(0, "1")], "run": [(1, "child")]}, 0)], name = "parentB"),
            "child": FRB.IfTemplate([FRB.IfContentPart({"c": [(0, "2")]}, 0)], name = "child"),
        }
        # "child" is a target as well, so this stays a test of the partVisited dedup rather than
        # of target scoping -- without that it would inherit "z" from whichever parent ran it and
        # never be filled in its own right.
        graph = FRB.IniSectionGraph(sections, ["parentA", "parentB", "child"])

        FRB.RegFillMissing("z", "9").edit(graph, None)

        for sectionName in ["parentA", "parentB", "child"]:
            zEntries = [entry for entry in self.entries(graph, name = sectionName) if entry[0] == "z"]
            self.compareList(zEntries, [("z", "9")])

    def test_edit_reachableButNotATarget_onlyTheTargetIsFilled(self):
        # One addition per GRAPH, not per section. Every branch below "parent" is missing the
        # register, so the verdict bubbles up to "parent" and the superseded "child" is left alone --
        # at runtime it inherits the register from whichever target ran it, and filling it too would
        # be a second, redundant placement (for a draw call, a second draw).
        sections = {
            "parent": FRB.IfTemplate([FRB.IfContentPart({"a": [(0, "1")], "run": [(1, "child")]}, 0)], name = "parent"),
            "child": FRB.IfTemplate([FRB.IfContentPart({"b": [(0, "2")]}, 0)], name = "child"),
        }
        graph = FRB.IniSectionGraph(sections, ["parent"])

        FRB.RegFillMissing("z", "9").edit(graph, None)

        self.compareList(self.entries(graph, "parent"), [("a", "1"), ("run", "child"), ("z", "9")])
        self.compareList(self.entries(graph, "child"), [("b", "2")])

    def test_edit_emptyGraph_noError(self):
        graph = FRB.IniSectionGraph({}, [])
        result = FRB.RegFillMissing("z", "9").edit(graph, None)
        self.assertIs(result, graph)

    # ================================================
    # ============ edit -- TopdownCover mode ==========

    def test_edit_topdownCover_addsToTheFrontOfTheRootSection(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.TopdownCover).edit(graph, None)

        self.compareList(self.entries(graph), [("z", "9"), ("x", "1")])

    def test_edit_topdownCover_listFillMissing_addsEveryKVPToTheFront(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", [("z", "9"), ("w", "8")],
                           fillMode = FRB.RegFillMissingMode.TopdownCover).edit(graph, None)

        self.compareList(self.entries(graph), [("z", "9"), ("w", "8"), ("x", "1")])

    def test_edit_topdownCover_rootsAlreadyCovered_nothingAdded(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("x", "9", fillMode = FRB.RegFillMissingMode.TopdownCover).edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1")])

    # ================================================
    # ============ edit -- BottomCover mode ===========

    def test_edit_bottomCover_addsToTheBackOfTheRootSection(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.BottomCover).edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_edit_bottomCover_splitSection_landsAfterTheLastPart(self):
        # FillMissing fills the FIRST part lacking the register; BottomCover has to land after the
        # LAST one, which is what a draw call needs once a collect has split the section
        name = "a"
        parts = [FRB.IfContentPart({"x": [(0, "1")]}, 0), FRB.IfContentPart({"y": [(0, "2")]}, 0)]
        graph = FRB.IniSectionGraph({name: FRB.IfTemplate(parts, name = name)}, [name])

        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.BottomCover).edit(graph, None)

        self.compareList(self.entries(graph, partInd = 0), [("x", "1")])
        self.compareList(self.entries(graph, partInd = 1), [("y", "2"), ("z", "9")])

    def test_edit_bottomCover_listFillMissing_addsEveryKVPToTheBack(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", [("z", "9"), ("w", "8")],
                           fillMode = FRB.RegFillMissingMode.BottomCover).edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "9"), ("w", "8")])

    def test_edit_bottomCover_rootsAlreadyCovered_nothingAdded(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("x", "9", fillMode = FRB.RegFillMissingMode.BottomCover).edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1")])

    def makeChainGraph(self, withDraw: bool = True) -> FRB.IniSectionGraph:
        # the shape a fixer hands the fill: a collected binding spliced into its own `if 1 ... endif`, then the mod's
        # own if / else if chain with NO else -- its toggle between variants of one object. The `if 1` block is a
        # branch without the register, so a cover lands at the bottom and runs on every path
        z3Ctx = FRB.Z3Context()
        branch0 = {"z": [(0, "a")]} if withDraw else {"y": [(0, "a")]}
        branch1 = {"z": [(0, "b")]} if withDraw else {"y": [(0, "b")]}
        sections = {"a": FRB.IfTemplate([
            FRB.IfPredPart("if 1", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart({"ib": [(0, "r")]}, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx),
            FRB.IfContentPart({"x": [(0, "1")]}, 0),
            FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart(branch0, 1),
            FRB.IfPredPart("else if $i == 1", FRB.IfPredPartType.Elif, z3Ctx),
            FRB.IfContentPart(branch1, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx),
        ], name = "a")}
        return FRB.IniSectionGraph(sections, ["a"])

    # ================================================
    # ==================== skipWhen ===================

    def test_skipWhen_defaultsToNone(self):
        self.assertIsNone(FRB.RegFillMissing("z", "9").skipWhen)

    def test_skipWhen_roundTrips(self):
        edit = FRB.RegFillMissing("z", "9")
        edit.skipWhen = ("handling", "skip")
        self.assertEqual(edit.skipWhen, ("handling", "skip"))

        edit.skipWhen = None
        self.assertIsNone(edit.skipWhen)

    def test_skipWhen_notAPair_raises(self):
        edit = FRB.RegFillMissing("z", "9")
        with self.assertRaises(TypeError):
            edit.skipWhen = ("handling",)

    def test_edit_skipWhen_partCarryingTheKVP_leftAlone(self):
        graph = self.makeGraph(src = {"x": [(0, "1")], "handling": [(1, "skip")]})
        edit = FRB.RegFillMissing("z", "9")
        edit.skipWhen = ("handling", "skip")
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1"), ("handling", "skip")])

    def test_edit_skipWhen_valueComparedStrippedAndCaseInsensitively(self):
        graph = self.makeGraph(src = {"handling": [(0, " SKIP ")]})
        edit = FRB.RegFillMissing("z", "9")
        edit.skipWhen = ("handling", "skip")
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("handling", " SKIP ")])

    def test_edit_skipWhen_otherValue_stillFilled(self):
        graph = self.makeGraph(src = {"handling": [(0, "skip_all")]})
        edit = FRB.RegFillMissing("z", "9")
        edit.skipWhen = ("handling", "skip")
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("handling", "skip_all"), ("z", "9")])

    def test_edit_skipWhen_onlyTheSectionCarryingIt_isSkipped(self):
        sections = {"a": FRB.IfTemplate([FRB.IfContentPart({"handling": [(0, "skip")]}, 0)], name = "a"),
                    "b": FRB.IfTemplate([FRB.IfContentPart({"y": [(0, "2")]}, 0)], name = "b")}
        graph = FRB.IniSectionGraph(sections, ["a", "b"])

        edit = FRB.RegFillMissing("z", "9")
        edit.skipWhen = ("handling", "skip")
        edit.edit(graph, None)

        self.compareList(self.entries(graph, "a"), [("handling", "skip")])
        self.compareList(self.entries(graph, "b"), [("y", "2"), ("z", "9")])

    # a toggle that binds 'z' only while it is on: `if $i == 0 / z = a / endif`, after a part with 'x'
    def makeToggleGraph(self) -> FRB.IniSectionGraph:
        z3Ctx = FRB.Z3Context()
        sections = {"a": FRB.IfTemplate([
            FRB.IfContentPart({"x": [(0, "1")]}, 0),
            FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart({"z": [(0, "a")]}, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx),
        ], name = "a")}
        return FRB.IniSectionGraph(sections, ["a"])

    def test_countMissingElse_defaultsToFalse(self):
        self.assertFalse(FRB.RegFillMissing("z", "9").countMissingElse)

    def test_edit_topdownCover_toggleWithoutElse_takenAsCoveredByDefault(self):
        graph = self.makeToggleGraph()
        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.TopdownCover).edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1")])

    def test_edit_topdownCover_countMissingElse_toggleWithoutElse_coveredAtTheFront(self):
        graph = self.makeToggleGraph()
        edit = FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.TopdownCover)
        edit.countMissingElse = True
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("z", "9"), ("x", "1")])

    # ================================================
    # ============ FillMissingElse =====================

    def test_edit_fillMissingElse_toggleWithoutElse_filledInAnElseOfItsOwn(self):
        # the path through no branch gets the register, and no other path does: not the part before the chain
        graph = self.makeToggleGraph()
        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.FillMissingElse).edit(graph, None)

        section = graph.getSection("a")
        self.assertEqual(len(section), 6)
        self.compareList(self.entries(graph), [("x", "1")])
        self.compareList(self.entries(graph, partInd = 2), [("z", "a")])
        self.assertEqual(section[3].type, FRB.IfPredPartType.Else)
        self.compareList(self.entries(graph, partInd = 4), [("z", "9")])
        self.assertEqual(section[5].type, FRB.IfPredPartType.EndIf)

    def test_edit_fillMissingElse_chainNotSettingTheRegister_noElse(self):
        # a chain that never sets 'z' keeps its shape: FillMissing's own placement, nothing more
        z3Ctx = FRB.Z3Context()
        sections = {"a": FRB.IfTemplate([
            FRB.IfContentPart({"x": [(0, "1")]}, 0),
            FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart({"y": [(0, "a")]}, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx)], name = "a")}
        graph = FRB.IniSectionGraph(sections, ["a"])
        graphWithElse = FRB.IniSectionGraph({"a": sections["a"].deepcopy()}, ["a"])

        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.FillMissingElse).edit(graph, None)
        FRB.RegFillMissing("z", "9").edit(graphWithElse, None)

        self.assertEqual(len(graph.getSection("a")), 4)
        for i in (0, 2):
            self.compareList(self.entries(graph, partInd = i), self.entries(graphWithElse, partInd = i))

    def test_edit_fillMissingElse_chainWithElse_unchanged(self):
        z3Ctx = FRB.Z3Context()
        sections = {"a": FRB.IfTemplate([
            FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart({"z": [(0, "a")]}, 1),
            FRB.IfPredPart("else", FRB.IfPredPartType.Else, z3Ctx),
            FRB.IfContentPart({"z": [(0, "b")]}, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx)], name = "a")}
        graph = FRB.IniSectionGraph(sections, ["a"])

        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.FillMissingElse).edit(graph, None)

        self.assertEqual(len(graph.getSection("a")), 5)
        self.compareList(self.entries(graph, partInd = 3), [("z", "b")])

    def test_addMissingElses_nestedChain_bothGetAnElse(self):
        # the inner chain sets 'z' on some paths of the outer branch, so the outer chain lacks it on its other path too
        z3Ctx = FRB.Z3Context()
        sections = {"a": FRB.IfTemplate([
            FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfPredPart("if $j == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart({"z": [(0, "a")]}, 2),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx)], name = "a")}
        graph = FRB.IniSectionGraph(sections, ["a"])

        self.assertTrue(FRB.RegFillMissing.addMissingElses(graph, "z"))

        types = [getattr(part, "type", None) for part in graph.getSection("a").parts]
        self.assertEqual(types, [FRB.IfPredPartType.If, FRB.IfPredPartType.If, None, FRB.IfPredPartType.Else, None,
                                 FRB.IfPredPartType.EndIf, FRB.IfPredPartType.Else, None, FRB.IfPredPartType.EndIf])

    def test_addMissingElses_nothingToAdd_false(self):
        graph = self.makeGraph()
        self.assertFalse(FRB.RegFillMissing.addMissingElses(graph, "z"))

    # `if $i == 0 / z = a / elif $i == 1 / y = b / endif` in 'z3Ctx', and a condition in the same context
    def makeTwoBranchGraph(self, z3Ctx) -> FRB.IniSectionGraph:
        sections = {"a": FRB.IfTemplate([
            FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart({"z": [(0, "a")]}, 1),
            FRB.IfPredPart("else if $i == 1", FRB.IfPredPartType.Elif, z3Ctx),
            FRB.IfContentPart({"y": [(0, "b")]}, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx)], name = "a")}
        return FRB.IniSectionGraph(sections, ["a"])

    def condition(self, text: str, z3Ctx) -> FRB.Z3Predicate:
        return FRB.IfPredPart("if " + text, FRB.IfPredPartType.If, z3Ctx).query

    def test_addMissingElses_where_chainCoversEveryDrawnState_noElse(self):
        # the mod draws only while $i is 0 or 1, and the chain has a branch for each: the `else` never runs where it draws
        z3Ctx = FRB.Z3Context()
        graph = self.makeTwoBranchGraph(z3Ctx)
        where = self.condition("$i == 0", z3Ctx) | self.condition("$i == 1", z3Ctx)

        self.assertFalse(FRB.RegFillMissing.addMissingElses(graph, "z", where))
        self.assertEqual(len(graph.getSection("a")), 5)

    def test_addMissingElses_where_drawnStateOutsideTheChain_elseAdded(self):
        z3Ctx = FRB.Z3Context()
        graph = self.makeTwoBranchGraph(z3Ctx)
        where = self.condition("$i == 2", z3Ctx)

        self.assertTrue(FRB.RegFillMissing.addMissingElses(graph, "z", where))
        self.assertEqual(graph.getSection("a")[4].type, FRB.IfPredPartType.Else)

    def test_addMissingElses_where_drawnOnlyInTheBranch_noElse(self):
        # a namespace-merged member: `if $m == 0 ... endif`, the mod drawing only while $m is 0 -- the `else` is another member's
        z3Ctx = FRB.Z3Context()
        sections = {"a": FRB.IfTemplate([
            FRB.IfPredPart("if $m == 0", FRB.IfPredPartType.If, z3Ctx),
            FRB.IfContentPart({"z": [(0, "a")]}, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx)], name = "a")}
        graph = FRB.IniSectionGraph(sections, ["a"])

        self.assertFalse(FRB.RegFillMissing.addMissingElses(graph, "z", self.condition("$m == 0", z3Ctx)))
        self.assertEqual(len(graph.getSection("a")), 3)

    def test_elseWhereVariable_defaultsToEmpty(self):
        self.assertEqual(FRB.RegFillMissing("z", "9").elseWhereVariable, "")

    # ================================================
    # ============ bindBefore ==========================

    # a root that DRAWS before it binds the register: covered by the unordered test, not by a binding that has to come
    # first (a slot drawn with whatever was bound before it -- CharlotteHurlock2's Body A)
    def makeDrawFirstGraph(self) -> FRB.IniSectionGraph:
        return self.makeGraph(src = {"drawindexed": [(0, "auto")], "ps-t0": [(1, "ResourceMod")]})

    def test_bindBefore_defaultsToNone(self):
        self.assertIsNone(FRB.RegFillMissing("z", "9").bindBefore)

    def test_edit_topdownCover_drawBeforeBinding_coveredWithoutBindBefore(self):
        graph = self.makeDrawFirstGraph()
        edit = FRB.RegFillMissing("ps-t0", "ResourceGame", fillMode = FRB.RegFillMissingMode.TopdownCover)
        edit.coverOnlyUncovered = True
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("drawindexed", "auto"), ("ps-t0", "ResourceMod")])

    def test_edit_topdownCover_bindBefore_drawBeforeBinding_coveredAtTheFront(self):
        graph = self.makeDrawFirstGraph()
        edit = FRB.RegFillMissing("ps-t0", "ResourceGame", fillMode = FRB.RegFillMissingMode.TopdownCover)
        edit.coverOnlyUncovered = True
        edit.bindBefore = "drawindexed"
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("ps-t0", "ResourceGame"), ("drawindexed", "auto"), ("ps-t0", "ResourceMod")])

    def test_edit_topdownCover_bindBefore_bindingBeforeTheDraw_nothingAdded(self):
        graph = self.makeGraph(src = {"ps-t0": [(0, "ResourceMod")], "drawindexed": [(1, "auto")]})
        edit = FRB.RegFillMissing("ps-t0", "ResourceGame", fillMode = FRB.RegFillMissingMode.TopdownCover)
        edit.coverOnlyUncovered = True
        edit.bindBefore = "drawindexed"
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("ps-t0", "ResourceMod"), ("drawindexed", "auto")])

    def test_onlyWhenAbsent_defaultsToFalse(self):
        self.assertFalse(FRB.RegFillMissing("z", "9").onlyWhenAbsent)

    def test_edit_bottomCover_chainWithoutElse_coveredByDefault(self):
        # the path through neither branch lacks 'z', so the default cover lands at the bottom -- on EVERY path
        graph = self.makeChainGraph()
        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.BottomCover).edit(graph, None)

        self.assertEqual(len(graph.getSection("a")), 10)
        self.compareList(graph.getSection("a").parts[9].entries(), [("z", "9")])

    def test_edit_bottomCover_onlyWhenAbsent_chainThatDrawsSomewhere_leftAlone(self):
        graph = self.makeChainGraph()
        edit = FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.BottomCover)
        edit.onlyWhenAbsent = True
        edit.edit(graph, None)

        self.assertEqual(len(graph.getSection("a")), 9)

    def test_edit_bottomCover_onlyWhenAbsent_graphWithoutTheRegister_stillCovered(self):
        graph = self.makeChainGraph(withDraw = False)
        edit = FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.BottomCover)
        edit.onlyWhenAbsent = True
        edit.edit(graph, None)

        self.assertEqual(len(graph.getSection("a")), 10)
        self.compareList(graph.getSection("a").parts[9].entries(), [("z", "9")])

    def test_edit_topdownCover_onlyWhenAbsent_chainThatDrawsSomewhere_leftAlone(self):
        graph = self.makeChainGraph()
        edit = FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.TopdownCover)
        edit.onlyWhenAbsent = True
        edit.edit(graph, None)

        self.assertEqual(len(graph.getSection("a")), 9)

    def test_edit_bottomCover_onlyWhenAbsent_askedPerRoot(self):
        # two roots: 'a' draws on some path, 'b' nowhere -- a mod keeping two sections for one slot. Asked of the
        # whole graph, a's draw suppressed b's cover and b's object vanished
        graph = self.makeChainGraph()
        sections = {"a": graph.getSection("a"), "b": FRB.IfTemplate([FRB.IfContentPart({"y": [(0, "1")]}, 0)], name = "b")}
        graph = FRB.IniSectionGraph(sections, ["a", "b"])

        edit = FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.BottomCover)
        edit.onlyWhenAbsent = True
        edit.edit(graph, None)

        self.assertEqual(len(graph.getSection("a")), 9)
        # b's one part is already at the section's own depth, so the bottom cover reuses it
        self.compareList(graph.getSection("b").parts[-1].entries(), [("y", "1"), ("z", "9")])

    def test_edit_bottomCover_onlyWhenAbsent_drawBehindRun_counts(self):
        # the root's only draw is in a section it runs -- a merged master's shape -- so it is left alone
        z3Ctx = FRB.Z3Context()
        sections = {"a": FRB.IfTemplate([
                        FRB.IfContentPart({"run": [(0, "c")]}, 0),
                        FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, z3Ctx),
                        FRB.IfContentPart({"y": [(0, "1")]}, 1),
                        FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx)], name = "a"),
                    "c": FRB.IfTemplate([
                        FRB.IfPredPart("if $j == 0", FRB.IfPredPartType.If, z3Ctx),
                        FRB.IfContentPart({"z": [(0, "c")]}, 1),
                        FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, z3Ctx)], name = "c")}
        graph = FRB.IniSectionGraph(sections, ["a"])

        edit = FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.BottomCover)
        edit.onlyWhenAbsent = True
        edit.edit(graph, None)

        self.assertEqual(len(graph.getSection("a")), 4)

    def test_edit_fillMissing_onlyWhenAbsent_ignored(self):
        # FillMissing fills the parts lacking the register one by one; onlyWhenAbsent is a cover option only
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9")
        edit.onlyWhenAbsent = True
        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_addBottomCover_static_addsToTheBack(self):
        graph = self.makeGraph()
        result = FRB.RegFillMissing.addBottomCover(graph, "z", "9")

        self.assertIs(result, graph)
        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_edit_modeReassignedAfterConstruction_isHonoured(self):
        # the C++ member is re-derived from the stored Python object at the start of every edit, so
        # both the mode *and* which end of the part the value lands on have to follow the change
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9")
        edit.fillMode = FRB.RegFillMissingMode.TopdownCover

        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("z", "9"), ("x", "1")])

    def test_edit_fillMissingReassignedAfterConstruction_isHonoured(self):
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9")
        edit.fillMissing = [("z", "later"), ("w", "8")]

        edit.edit(graph, None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "later"), ("w", "8")])

    # ================================================
    # ================== editFromIni ==================

    def test_editFromIni_noDownloadDependency_editsRegardlessOfTheDownloadMode(self):
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9")

        result = edit.editFromIni(graph, _FakeIni(FRB.DownloadMode.Disabled), None)

        self.assertIs(result, graph)
        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_editFromIni_downloadDisabled_skipsTheEditEntirely(self):
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9", dependOnDownload = True)

        result = edit.editFromIni(graph, _FakeIni(FRB.DownloadMode.Disabled), None)

        self.assertIs(result, graph)
        self.compareList(self.entries(graph), [("x", "1")])

    def test_editFromIni_downloadNormal_editsWithoutNormalizing(self):
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9", dependOnDownload = True)

        edit.editFromIni(graph, _FakeIni(FRB.DownloadMode.Normal), None)

        self.assertEqual(len(graph.getSection("a")), 1)
        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_editFromIni_downloadAlways_normalizesTheGraphFirst(self):
        sections = {"a": FRB.IfTemplate([
            FRB.IfContentPart({"x": [(0, "1")]}, 0),
            FRB.IfPredPart("if $i == 0", FRB.IfPredPartType.If, FRB.Z3Context()),
            FRB.IfContentPart({"y": [(0, "2")]}, 1),
            FRB.IfPredPart("endIf", FRB.IfPredPartType.EndIf, FRB.Z3Context()),
        ], name = "a")}
        graph = FRB.IniSectionGraph(sections, ["a"])
        edit = FRB.RegFillMissing("z", "9", dependOnDownload = True)

        edit.editFromIni(graph, _FakeIni(FRB.DownloadMode.Always), None)

        # normalize() inserts the missing 'else' branch -- 4 parts become 6
        self.assertEqual(len(graph.getSection("a")), 6)

    def test_editFromIni_iniIsNone_treatedAsTheNormalDownloadMode(self):
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9", dependOnDownload = True)

        edit.editFromIni(graph, None, None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_editFromIni_iniWithoutADownloadMode_treatedAsTheNormalDownloadMode(self):
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9", dependOnDownload = True)

        edit.editFromIni(graph, "SOME INI", None)

        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_editFromIni_reachesAPurePythonEditOverride(self):
        seen = []

        class SpyEdit(FRB.RegFillMissing):
            def edit(self, graph, modType, modName = "", partFilter = None, trackKeys = False, keysToTrack = None):
                seen.append(modName)
                return graph

        graph = self.makeGraph()
        SpyEdit("z", "9").editFromIni(graph, None, None, modName = "rika")

        self.compareList(seen, ["rika"])
        self.compareList(self.entries(graph), [("x", "1")])

    # ================================================
    # ================ fillMissingGraph ===============

    def test_fillMissingGraph_fillsEveryMissingPart(self):
        graph = self.makeGraph()
        result = FRB.RegFillMissing.fillMissingGraph(graph, "z", lambda part: part.addKVP("z", "9"))

        self.assertIs(result, graph)
        self.compareList(self.entries(graph), [("x", "1"), ("z", "9")])

    def test_fillMissingGraph_keyAlreadyPresent_nothingAdded(self):
        graph = self.makeGraph()
        FRB.RegFillMissing.fillMissingGraph(graph, "x", lambda part: part.addKVP("x", "9"))

        self.compareList(self.entries(graph), [("x", "1")])

    # ================================================
    # ==================== addCover ===================

    def test_addCover_rootMissingTheKey_coveredAtTheFront(self):
        graph = self.makeGraph()
        result = FRB.RegFillMissing.addCover(graph, "z", lambda part: part.addKVPToFront("z", "9"))

        self.assertIs(result, graph)
        self.compareList(self.entries(graph), [("z", "9"), ("x", "1")])

    def test_addCover_rootsAlreadyCovered_nothingAdded(self):
        graph = self.makeGraph()
        FRB.RegFillMissing.addCover(graph, "x", lambda part: part.addKVPToFront("x", "9"))

        self.compareList(self.entries(graph), [("x", "1")])

    # ================================================
    # ============ partFilter / trackKeys =============

    def makeParentChildGraph(self) -> FRB.IniSectionGraph:
        # BOTH sections are targets. RegFillMissing places one addition per graph -- a verdict that
        # bubbles up to a target supersedes the sections below it -- so a reachable-but-untargeted
        # "child" would not be filled at all, and the partFilter/trackKeys tests below would be
        # measuring one part instead of two for a reason that has nothing to do with their subject.
        # See test_edit_reachableButNotATarget_onlyTheTargetIsFilled for that behaviour itself.
        return FRB.IniSectionGraph({
            "parent": FRB.IfTemplate([FRB.IfContentPart({"a": [(0, "1")], "run": [(1, "child")]}, 0)], name = "parent"),
            "child": FRB.IfTemplate([FRB.IfContentPart({"b": [(0, "2")]}, 0)], name = "child"),
        }, ["parent", "child"])

    def test_init_trackKeysDefaults_offAndTracksEveryKey(self):
        edit = FRB.RegFillMissing("z", "9")

        self.assertFalse(edit.trackKeys)
        self.assertIsNone(edit.keysToTrack)

    def test_init_keysToTrack_keepsTheExactSet(self):
        keysToTrack = {"a"}
        edit = FRB.RegFillMissing("z", "9", trackKeys = True, keysToTrack = keysToTrack)

        self.assertTrue(edit.trackKeys)
        self.assertEqual(edit.keysToTrack, keysToTrack)   # held as the edit's own (C++) data, read back

    def test_edit_noPartFilter_everyMissingPartStillFilled(self):
        graph = self.makeParentChildGraph()
        FRB.RegFillMissing("z", "9").edit(graph, None)

        self.compareList(self.entries(graph, "parent"), [("a", "1"), ("run", "child"), ("z", "9")])
        self.compareList(self.entries(graph, "child"), [("b", "2"), ("z", "9")])

    def test_edit_partFilterRejectsEverything_nothingFilled(self):
        graph = self.makeParentChildGraph()
        FRB.RegFillMissing("z", "9").edit(graph, None, partFilter = lambda iterData, modType, ini: FRB.Ranges.createEmpty())

        self.compareList(self.entries(graph, "parent"), [("a", "1"), ("run", "child")])
        self.compareList(self.entries(graph, "child"), [("b", "2")])

    def test_edit_partFilterAcceptsOneSection_onlyThatSectionFilled(self):
        graph = self.makeParentChildGraph()
        FRB.RegFillMissing("z", "9").edit(
            graph, None,
            partFilter = lambda iterData, modType, ini: FRB.Ranges.createFull() if iterData.sectionName == "child" else FRB.Ranges.createEmpty())

        self.compareList(self.entries(graph, "parent"), [("a", "1"), ("run", "child")])
        self.compareList(self.entries(graph, "child"), [("b", "2"), ("z", "9")])

    def test_edit_partFilterReceivesTheModTypeItWasGiven(self):
        seen = []
        modType = object()
        graph = self.makeGraph()

        def partFilter(iterData, seenModType, ini):
            seen.append(seenModType)
            return FRB.Ranges.createFull()

        FRB.RegFillMissing("z", "9").edit(graph, modType, partFilter = partFilter)
        self.assertIs(seen[0], modType)

    def test_edit_trackKeysOff_partFilterGetsNoColouring(self):
        seen = []
        graph = self.makeParentChildGraph()

        def partFilter(iterData, modType, ini):
            seen.append(iterData.colouring)
            return FRB.Ranges.createFull()

        FRB.RegFillMissing("z", "9", trackKeys = False).edit(graph, None, partFilter = partFilter)
        self.compareList(seen, [None, None])

    def test_edit_trackKeysOn_partFilterGetsTheColouringSoFar(self):
        seen = []
        graph = self.makeParentChildGraph()

        def partFilter(iterData, modType, ini):
            seen.append((iterData.sectionName, sorted(iterData.colouring.keys())))
            return FRB.Ranges.createFull()

        FRB.RegFillMissing("z", "9", trackKeys = True).edit(graph, None, partFilter = partFilter)

        # 'child' additionally sees the 'z' that filling 'parent' just added -- the fill is
        # reflected back into the running colouring before the walk moves on
        self.compareList(seen, [("parent", ["a", "run"]), ("child", ["a", "b", "run", "z"])])

    def test_edit_keysToTrack_narrowsTheColouring(self):
        seen = []
        graph = self.makeParentChildGraph()

        def partFilter(iterData, modType, ini):
            seen.append(sorted(iterData.colouring.keys()))
            return FRB.Ranges.createFull()

        FRB.RegFillMissing("z", "9", trackKeys = True, keysToTrack = {"a"}).edit(graph, None, partFilter = partFilter)
        self.compareList(seen, [["a"], ["a"]])

    def test_edit_partFilterUsingTheColouring_selectsOnTrackedState(self):
        graph = self.makeParentChildGraph()

        # Only fill a part whose tracked state already carries a 'b' -- true for 'child' (its own
        # KVP), false for 'parent', which never sees its callee's keys
        def partFilter(iterData, modType, ini):
            return FRB.Ranges.createFull() if iterData.colouring.contains("b") else FRB.Ranges.createEmpty()

        FRB.RegFillMissing("z", "9", trackKeys = True).edit(graph, None, partFilter = partFilter)

        self.compareList(self.entries(graph, "parent"), [("a", "1"), ("run", "child")])
        self.compareList(self.entries(graph, "child"), [("b", "2"), ("z", "9")])

    def test_edit_keysToTrackMutatedAfterConstruction_isHonoured(self):
        seen = []
        keysToTrack = {"a"}
        edit = FRB.RegFillMissing("z", "9", trackKeys = True, keysToTrack = keysToTrack)
        # the edit holds what it was given as its own (C++) data, so a change is set through the property
        keysToTrack.add("b")
        edit.keysToTrack = keysToTrack

        def partFilter(iterData, modType, ini):
            seen.append(sorted(iterData.colouring.keys()))
            return FRB.Ranges.createFull()

        edit.edit(self.makeParentChildGraph(), None, partFilter = partFilter)
        self.compareList(seen, [["a"], ["a", "b"]])

    def test_edit_topdownCover_partFilterRejectsTheRoot_nothingAdded(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.TopdownCover).edit(
            graph, None, partFilter = lambda iterData, modType, ini: FRB.Ranges.createEmpty())

        self.compareList(self.entries(graph), [("x", "1")])

    def test_edit_topdownCover_partFilterAcceptsTheRoot_coveredAtTheFront(self):
        graph = self.makeGraph()
        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.TopdownCover).edit(
            graph, None, partFilter = lambda iterData, modType, ini: FRB.Ranges.createFull())

        self.compareList(self.entries(graph), [("z", "9"), ("x", "1")])

    def test_edit_topdownCover_partFilterSeesTheRootsOwnFirstPart(self):
        seen = []
        graph = self.makeGraph()

        def partFilter(iterData, modType, ini):
            seen.append((iterData.sectionName, iterData.part.entries()))
            return FRB.Ranges.createFull()

        FRB.RegFillMissing("z", "9", fillMode = FRB.RegFillMissingMode.TopdownCover).edit(graph, None, partFilter = partFilter)
        self.compareList(seen, [("a", [("x", "1")])])

    def test_editFromIni_forwardsThePartFilter(self):
        graph = self.makeParentChildGraph()
        FRB.RegFillMissing("z", "9").editFromIni(
            graph, _FakeIni(FRB.DownloadMode.Normal), None,
            partFilter = lambda iterData, modType, ini: FRB.Ranges.createEmpty())

        self.compareList(self.entries(graph, "parent"), [("a", "1"), ("run", "child")])
        self.compareList(self.entries(graph, "child"), [("b", "2")])

    def test_editFromIni_dependOnDownload_forwardsThePartFilter(self):
        graph = self.makeParentChildGraph()
        FRB.RegFillMissing("z", "9", dependOnDownload = True).editFromIni(
            graph, _FakeIni(FRB.DownloadMode.Normal), None,
            partFilter = lambda iterData, modType, ini: FRB.Ranges.createEmpty())

        self.compareList(self.entries(graph, "parent"), [("a", "1"), ("run", "child")])
        self.compareList(self.entries(graph, "child"), [("b", "2")])

    def test_edit_partFilterReturningNone_raisesTypeError(self):
        graph = self.makeGraph()
        edit = FRB.RegFillMissing("z", "9")

        with self.assertRaises(TypeError):
            edit.edit(graph, None, partFilter = lambda iterData, modType, ini: None)

    # ================================================
    # ====== inheriting the caller's key tracking =====

    def _colouringsUnderGroup(self, edit, groupTrackKeys = False, groupKeysToTrack = None):
        """
        Runs 'edit' under a :class:`GraphGroupEdit` carrying its own key-tracking settings, and
        reports the colouring the edit's ``partFilter`` saw for each part
        """

        seen = []

        def partFilter(iterData, modType, ini):
            seen.append(None if iterData.colouring is None else sorted(iterData.colouring.keys()))
            return FRB.Ranges.createFull()

        graph = self.makeParentChildGraph()
        graphGroups = [FRB.IniGraphGroup({("comp", "obj"): graph})]

        kwargs = {}
        if (groupKeysToTrack is not None):
            kwargs["keysToTrack"] = [{("comp", "obj"): groupKeysToTrack}]

        FRB.GraphGroupEdit([{("comp", "obj"): [edit]}],
                           trackKeys = groupTrackKeys,
                           keyFilters = [{("comp", "obj"): [partFilter]}],
                           **kwargs).edit(graphGroups, None)
        return seen

    def test_edit_callerTrackKeys_inheritedWhenTheEditHasNoneOfItsOwn(self):
        seen = self._colouringsUnderGroup(FRB.RegFillMissing("z", "9"),
                                          groupTrackKeys = True, groupKeysToTrack = {"a"})
        self.compareList(seen, [["a"], ["a"]])

    def test_edit_callerTrackKeysOff_editTrackKeysOn_stillTracks(self):
        seen = self._colouringsUnderGroup(FRB.RegFillMissing("z", "9", trackKeys = True),
                                          groupTrackKeys = False)
        self.assertIsNotNone(seen[0])

    def test_edit_neitherSideTracks_noColouring(self):
        seen = self._colouringsUnderGroup(FRB.RegFillMissing("z", "9"), groupTrackKeys = False)
        self.compareList(seen, [None, None])

    def test_edit_editKeysToTrack_overridesTheCallers(self):
        seen = self._colouringsUnderGroup(FRB.RegFillMissing("z", "9", keysToTrack = {"b"}),
                                          groupTrackKeys = True, groupKeysToTrack = {"a"})

        # 'b' is tracked instead of the group's 'a' -- 'parent' holds no 'b' of its own, so its
        # colouring comes back empty, while 'child' (whose own KVP is 'b') has it
        self.compareList(seen, [[], ["b"]])

    def test_edit_callerKeysToTrack_inheritedWhenTheEditHasNoneOfItsOwn(self):
        seen = self._colouringsUnderGroup(FRB.RegFillMissing("z", "9", trackKeys = True),
                                          groupTrackKeys = False, groupKeysToTrack = {"a"})
        self.compareList(seen, [["a"], ["a"]])

    def test_edit_trackKeysPassedDirectly_isHonoured(self):
        seen = []

        def partFilter(iterData, modType, ini):
            seen.append(None if iterData.colouring is None else sorted(iterData.colouring.keys()))
            return FRB.Ranges.createFull()

        FRB.RegFillMissing("z", "9").edit(self.makeParentChildGraph(), None, partFilter = partFilter,
                                          trackKeys = True, keysToTrack = {"a"})
        self.compareList(seen, [["a"], ["a"]])

    def test_editFromIni_forwardsTheCallersKeyTracking(self):
        seen = []

        def partFilter(iterData, modType, ini):
            seen.append(None if iterData.colouring is None else sorted(iterData.colouring.keys()))
            return FRB.Ranges.createFull()

        FRB.RegFillMissing("z", "9").editFromIni(self.makeParentChildGraph(), _FakeIni(FRB.DownloadMode.Normal), None,
                                                 partFilter = partFilter, trackKeys = True, keysToTrack = {"a"})
        self.compareList(seen, [["a"], ["a"]])
