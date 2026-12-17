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


_Z3CTX = FRB.Z3Context()  # shared across every IfPredPart built in this test file


# RegDelimitedAdd is C++-backed (see AI Agent Help/IniGraphEditing/CLAUDE.md). Its invariant: cut
# every execution path at each accepted delimiter; every resulting delimiter-free segment (start ->
# first delimiter, delimiter -> delimiter, last delimiter -> end of path) holds the addition exactly
# once, as late as possible. Two placement rules realise it: right before every delimiter, and at the
# end of every path-terminal part. The tests below check the invariant on the placed output rather
# than any internal state, since that is all a caller can see.
class RegDelimitedAddTest(BaseUnitTest):
    _DRAW = {"drawindexed": None}

    def _getContentPart(self, graph: FRB.IniSectionGraph, sectionName: str, partInd: int = 0) -> FRB.IfContentPart:
        return graph.getSection(sectionName).parts[partInd]

    def _contentEntries(self, section: FRB.IfTemplate):
        return [p.entries() for p in section.parts if isinstance(p, FRB.IfContentPart)]

    def _ifElse(self, ifPart: FRB.IfContentPart, elsePart: FRB.IfContentPart, pred: str = "if $x == 2"):
        return [
            FRB.IfPredPart(pred, FRB.IfPredPartType.If, _Z3CTX),
            ifPart,
            FRB.IfPredPart("else", FRB.IfPredPartType.Else, _Z3CTX),
            elsePart,
            FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
        ]

    # ================================================
    # =================== __init__ ====================

    def test_init_setsAttributes(self):
        edit = FRB.RegDelimitedAdd(("insertion", "NNFix"), delimiterRegs = {"drawindexed": None, "drawindexedinstanced": None})

        self.compareList(edit.additions, [("insertion", "NNFix")])
        self.compareDict(edit.delimiterRegs, {"drawindexed": None, "drawindexedinstanced": None})

    def test_init_defaults_noDelimiters(self):
        edit = FRB.RegDelimitedAdd(("insertion", "NNFix"))

        self.compareDict(edit.delimiterRegs, {})

    def test_init_reassignDelimiterRegs_takesEffect(self):
        edit = FRB.RegDelimitedAdd(("insertion", "NNFix"))
        edit.delimiterRegs = self._DRAW
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)])}, ["root"])

        edit.edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [("insertion", "NNFix"), ("drawindexed", "a"), ("insertion", "NNFix")])

    def test_isSubclassOfBaseIniGraphEdit(self):
        self.assertTrue(issubclass(FRB.RegDelimitedAdd, FRB.BaseIniGraphEdit))
        self.assertIsInstance(FRB.RegDelimitedAdd(("insertion", "NNFix")), FRB.BaseIniGraphEdit)

    # ================================================
    # ===================== edit ======================

    def test_edit_returnsTheSameGraphObject(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"x": [(0, "0")]}, 0)])}, ["root"])

        self.assertIs(FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None), graph)

    def test_edit_theMotivatingExample(self):
        #   a = 1
        #   if $x == 2
        #      drawindexed = a
        #   else
        #     foo = 2
        #   endif
        #   b = 3
        #
        # the draw gets the addition right before it; the shared end gets it once, covering both the
        # post-draw stretch of the if-path and the whole draw-free else-path. Nothing after "a = 1"
        # (that would double the if-path's pre-draw stretch) and nothing after "foo = 2" (that would
        # double the else-path)
        section = FRB.IfTemplate([
            FRB.IfContentPart({"a": [(0, "1")]}, 0),
            *self._ifElse(FRB.IfContentPart({"drawindexed": [(0, "a")]}, 1), FRB.IfContentPart({"foo": [(0, "2")]}, 1)),
            FRB.IfContentPart({"b": [(0, "3")]}, 0),
        ])
        graph = FRB.IniSectionGraph({"root": section}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._contentEntries(section), [
            [("a", "1")],
            [("insertion", "NNFix"), ("drawindexed", "a")],
            [("foo", "2")],
            [("b", "3"), ("insertion", "NNFix")],
        ])

    def test_edit_noDelimiterOnThePath_onceAtTheEnd(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"x": [(0, "0")], "y": [(1, "1")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [("x", "0"), ("y", "1"), ("insertion", "NNFix")])

    def test_edit_severalDelimitersInOnePart_beforeEachAndOnceAfterTheLast(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a"), (2, "b")], "x": [(1, "0")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [
            ("insertion", "NNFix"), ("drawindexed", "a"),
            ("x", "0"),
            ("insertion", "NNFix"), ("drawindexed", "b"),
            ("insertion", "NNFix"),
        ])

    def test_edit_adjacentDelimiters_oneBetweenThem(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a"), (1, "b")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [
            ("insertion", "NNFix"), ("drawindexed", "a"), ("insertion", "NNFix"), ("drawindexed", "b"), ("insertion", "NNFix"),
        ])

    def test_edit_multipleDelimiterRegisters(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexedinstanced": [(0, "i")], "x": [(1, "0")], "drawindexed": [(2, "a")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), {"drawindexed": None, "drawindexedinstanced": None}).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [
            ("insertion", "NNFix"), ("drawindexedinstanced", "i"),
            ("x", "0"),
            ("insertion", "NNFix"), ("drawindexed", "a"),
            ("insertion", "NNFix"),
        ])

    def test_edit_predicate_onlyAcceptedOccurencesDelimit(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "skip"), (1, "auto")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), {"drawindexed": lambda val: val == "auto"}).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [
            ("drawindexed", "skip"), ("insertion", "NNFix"), ("drawindexed", "auto"), ("insertion", "NNFix"),
        ])

    def test_edit_noDelimiterRegs_onceAtTheEndOfEveryPath(self):
        section = FRB.IfTemplate([
            FRB.IfContentPart({"a": [(0, "1")]}, 0),
            *self._ifElse(FRB.IfContentPart({"drawindexed": [(0, "a")]}, 1), FRB.IfContentPart({"foo": [(0, "2")]}, 1)),
        ])
        graph = FRB.IniSectionGraph({"root": section}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix")).edit(graph, None)

        self.compareList(self._contentEntries(section), [
            [("a", "1")],
            [("drawindexed", "a"), ("insertion", "NNFix")],
            [("foo", "2"), ("insertion", "NNFix")],
        ])

    def test_edit_unreachableSection_untouched(self):
        # IniSectionGraph only keeps the sections reachable from its roots, so the orphan never even
        # enters the graph -- it is checked through the object the test still holds
        orphan = FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)])
        sections = {
            "root": FRB.IfTemplate([FRB.IfContentPart({"x": [(0, "0")]}, 0)]),
            "orphan": orphan,
        }
        graph = FRB.IniSectionGraph(sections, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [("x", "0"), ("insertion", "NNFix")])
        self.compareList(orphan.parts[0].entries(), [("drawindexed", "a")])
        with self.assertRaises(IndexError):
            graph.getSection("orphan")

    def test_edit_editFromIni_forwardsToEdit(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).editFromIni(graph, None, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [("insertion", "NNFix"), ("drawindexed", "a"), ("insertion", "NNFix")])

    # ================================================
    # ==================== trees ======================

    def test_edit_branchEndingRightAfterItsDraw_trailingInsertionInsideTheBranch(self):
        # nothing after the endif, so each branch's last part is a path end: the draw branch gets one
        # before the draw and one after it (the post-draw stretch ends there), the other gets its one
        section = FRB.IfTemplate([
            FRB.IfContentPart({"a": [(0, "1")]}, 0),
            *self._ifElse(FRB.IfContentPart({"drawindexed": [(0, "a")]}, 1), FRB.IfContentPart({"foo": [(0, "2")]}, 1)),
        ])
        graph = FRB.IniSectionGraph({"root": section}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._contentEntries(section), [
            [("a", "1")],
            [("insertion", "NNFix"), ("drawindexed", "a"), ("insertion", "NNFix")],
            [("foo", "2"), ("insertion", "NNFix")],
        ])

    def test_edit_ifWithoutElse_fallThroughPathCoveredByTheSharedEnd(self):
        section = FRB.IfTemplate([
            FRB.IfContentPart({"a": [(0, "1")]}, 0),
            FRB.IfPredPart("if $x == 2", FRB.IfPredPartType.If, _Z3CTX),
            FRB.IfContentPart({"drawindexed": [(0, "a")]}, 1),
            FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
            FRB.IfContentPart({"c": [(0, "9")]}, 0),
        ])
        graph = FRB.IniSectionGraph({"root": section}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._contentEntries(section), [
            [("a", "1")],
            [("insertion", "NNFix"), ("drawindexed", "a")],
            [("c", "9"), ("insertion", "NNFix")],
        ])

    def test_edit_nestedBranches(self):
        #   if $x == 1
        #     drawindexed = a
        #   else
        #      if $y == 2
        #          foo = 2
        #      else
        #          foo = 1
        #          drawindexed = b
        #      endif
        #      bar = 1
        #   endif
        section = FRB.IfTemplate([
            FRB.IfPredPart("if $x == 1", FRB.IfPredPartType.If, _Z3CTX),
            FRB.IfContentPart({"drawindexed": [(0, "a")]}, 1),
            FRB.IfPredPart("else", FRB.IfPredPartType.Else, _Z3CTX),
            FRB.IfPredPart("if $y == 2", FRB.IfPredPartType.If, _Z3CTX),
            FRB.IfContentPart({"foo": [(0, "2")]}, 2),
            FRB.IfPredPart("else", FRB.IfPredPartType.Else, _Z3CTX),
            FRB.IfContentPart({"foo": [(0, "1")], "drawindexed": [(1, "b")]}, 2),
            FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
            FRB.IfContentPart({"bar": [(0, "1")]}, 1),
            FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
        ])
        graph = FRB.IniSectionGraph({"root": section}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        # every path: [NNFix, draw a, NNFix] / [foo 2, bar 1, NNFix] / [foo 1, NNFix, draw b, bar 1, NNFix]
        self.compareList(self._contentEntries(section), [
            [("insertion", "NNFix"), ("drawindexed", "a"), ("insertion", "NNFix")],
            [("foo", "2")],
            [("foo", "1"), ("insertion", "NNFix"), ("drawindexed", "b")],
            [("bar", "1"), ("insertion", "NNFix")],
        ])

    # ================================================
    # ================== run calls ====================

    def test_edit_runCall_drawInTheCallee_trailingInsertionInTheCaller(self):
        # the callee's end is not a path end -- the caller continues after the call returns
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"hash": [(0, "h")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "override").entries(), [("hash", "h"), ("run", "cmd"), ("insertion", "NNFix")])
        self.compareList(self._getContentPart(graph, "cmd").entries(), [("insertion", "NNFix"), ("drawindexed", "a")])

    def test_edit_runCall_contentAfterTheCall_trailingInsertionAtTheVeryEnd(self):
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")], "b": [(1, "3")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "override").entries(), [("run", "cmd"), ("b", "3"), ("insertion", "NNFix")])
        self.compareList(self._getContentPart(graph, "cmd").entries(), [("insertion", "NNFix"), ("drawindexed", "a")])

    def test_edit_sharedCallee_editedOnce_everyCallerGetsItsOwnEnd(self):
        sections = {
            "A": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0)]),
            "B": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["A", "B"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "A").entries(), [("run", "cmd"), ("insertion", "NNFix")])
        self.compareList(self._getContentPart(graph, "B").entries(), [("run", "cmd"), ("insertion", "NNFix")])
        self.compareList(self._getContentPart(graph, "cmd").entries(), [("insertion", "NNFix"), ("drawindexed", "a")])

    def test_edit_calleeWithBranches_noTrailingInsertionInTheCallee(self):
        cmd = FRB.IfTemplate(self._ifElse(FRB.IfContentPart({"drawindexed": [(0, "a")]}, 1), FRB.IfContentPart({"foo": [(0, "2")]}, 1), "if $c == 1"))
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0)]),
            "cmd": cmd,
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "override").entries(), [("run", "cmd"), ("insertion", "NNFix")])
        self.compareList(self._contentEntries(cmd), [
            [("insertion", "NNFix"), ("drawindexed", "a")],
            [("foo", "2")],
        ])

    def test_edit_drawInTheCallerBeforeTheCall_delimiterBeforeItAndEndAfterTheCall(self):
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"x": [(0, "0")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "override").entries(), [("insertion", "NNFix"), ("drawindexed", "a"), ("run", "cmd"), ("insertion", "NNFix")])
        self.compareList(self._getContentPart(graph, "cmd").entries(), [("x", "0")])

    def test_edit_sectionBothRootAndCallee_noTrailingInsertionThere_theDocumentedLimit(self):
        # "cmd" is run by A and is also a root of its own: its end is a path end on the direct path
        # but not on A's, and one position cannot be both. The edit never doubles the addition, so
        # "cmd" gets no trailing insertion at all (only A's own end does)
        sections = {
            "A": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["A", "cmd"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "A").entries(), [("run", "cmd"), ("insertion", "NNFix")])
        self.compareList(self._getContentPart(graph, "cmd").entries(), [("insertion", "NNFix"), ("drawindexed", "a")])

    def test_edit_mutualRunCallCycle_delimitersOnly_noPathEnds(self):
        # every part on a never-ending cycle has a successor, so nothing is a path end
        sections = {
            "A": FRB.IfTemplate([FRB.IfContentPart({"hash": [(0, "h")], "run": [(1, "B")]}, 0)]),
            "B": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")], "run": [(1, "A")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["A"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "A").entries(), [("hash", "h"), ("run", "B")])
        self.compareList(self._getContentPart(graph, "B").entries(), [("insertion", "NNFix"), ("drawindexed", "a"), ("run", "A")])

    # ================================================
    # ================== partFilter ===================

    def test_edit_partFilter_gatesEachPositionOnItsOwn(self):
        # the part wants [NNFix, draw a, x, NNFix, draw b, NNFix] (positions 0, 2 and 3); restricting
        # the part to [0, 3) keeps the two pre-draw ones and drops the trailing one
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a"), (2, "b")], "x": [(1, "0")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None, partFilter = lambda iterData, modType, ini: FRB.Ranges([(0, 3)]))

        self.compareList(self._getContentPart(graph, "root").entries(), [
            ("insertion", "NNFix"), ("drawindexed", "a"), ("x", "0"), ("insertion", "NNFix"), ("drawindexed", "b"),
        ])

    def test_edit_partFilter_empty_skipsThePart(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None, partFilter = lambda iterData, modType, ini: FRB.Ranges.createEmpty())

        self.compareList(self._getContentPart(graph, "root").entries(), [("drawindexed", "a")])

    def test_edit_partFilter_perSection(self):
        sections = {
            "keep": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)]),
            "skip": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "b")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["keep", "skip"])

        def partFilter(iterData, modType, ini):
            return FRB.Ranges.createFull() if iterData.sectionName == "keep" else FRB.Ranges.createEmpty()

        FRB.RegDelimitedAdd(("insertion", "NNFix"), self._DRAW).edit(graph, None, partFilter = partFilter)

        self.compareList(self._getContentPart(graph, "keep").entries(), [("insertion", "NNFix"), ("drawindexed", "a"), ("insertion", "NNFix")])
        self.compareList(self._getContentPart(graph, "skip").entries(), [("drawindexed", "b")])

    # ================================================
    # ================== additions ====================

    def test_init_additions_list_andSingleTupleNormalized(self):
        self.compareList(FRB.RegDelimitedAdd([("a", "1"), ("b", "2")]).additions, [("a", "1"), ("b", "2")])
        self.compareList(FRB.RegDelimitedAdd(("a", "1")).additions, [("a", "1")])

        edit = FRB.RegDelimitedAdd(("a", "1"))
        edit.additions = [("c", "3"), ("d", "4")]
        self.compareList(edit.additions, [("c", "3"), ("d", "4")])

    def test_edit_additions_severalRows_landTogetherInOrder_beforeEachDrawAndAtTheEnd(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a"), (2, "b")], "x": [(1, "0")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd([("run", "NNFix"), ("run", "ORFix")], self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [
            ("run", "NNFix"), ("run", "ORFix"), ("drawindexed", "a"),
            ("x", "0"),
            ("run", "NNFix"), ("run", "ORFix"), ("drawindexed", "b"),
            ("run", "NNFix"), ("run", "ORFix"),
        ])

    def test_edit_additions_severalRows_partFilterGatesThePositionNotTheRows(self):
        # positions 0 (before the draw) and 1 (the end) are the candidates; [0, 1) keeps only the
        # first, and the whole list lands there
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd([("run", "NNFix"), ("run", "ORFix")], self._DRAW).edit(graph, None, partFilter = lambda iterData, modType, ini: FRB.Ranges([(0, 1)]))

        self.compareList(self._getContentPart(graph, "root").entries(), [("run", "NNFix"), ("run", "ORFix"), ("drawindexed", "a")])

    def test_edit_additions_empty_noOp(self):
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "a")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd([], self._DRAW).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [("drawindexed", "a")])


    # ================================================
    # ========= RegDelimitedAddMode.PerBindingGeneration =========
    #
    # The rule PerPath approximates: a fix library re-slots the registers bound when it runs, so
    # RE-BINDING one starts a generation that needs its own call, while a second call over registers
    # that have not moved undoes the first. Every test below pins the difference from PerPath on the
    # same fixture -- a mode that silently behaved as PerPath would pass none of them.

    _BIND = {"ps-t0": None}
    _FIX = {"run": lambda val: val == "ORFix"}

    def _twoGenerations(self):
        """bind, draw, bind, draw -- two generations, neither served"""
        return FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart(
            {"ps-t0": [(0, "A"), (2, "B")], "drawindexed": [(1, "1"), (3, "2")]}, 0)])}, ["root"])

    def test_edit_perBindingGeneration_addsOnePerGeneration(self):
        graph = self._twoGenerations()

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("drawindexed", "1"),
                          ("ps-t0", "B"), ("run", "ORFix"), ("drawindexed", "2")])

    def test_edit_perPath_leavesTheSecondGenerationUnserved(self):
        # THE SAME FIXTURE under PerPath, which is what makes the test above mean something: one
        # call for the whole path, so the re-bound registers of the second draw are never re-slotted
        graph = self._twoGenerations()

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW,
                             mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("drawindexed", "1"),
                          ("ps-t0", "B"), ("drawindexed", "2")])

    def test_edit_perBindingGeneration_keepsTheModsOwnCall(self):
        # bind, draw, bind, the AUTHOR's own call, draw: the second generation is already served, so
        # only the first gets one and the author's placement is untouched
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart(
            {"ps-t0": [(0, "A"), (2, "B")], "run": [(3, "ORFix")], "drawindexed": [(1, "1"), (4, "2")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("drawindexed", "1"),
                          ("ps-t0", "B"), ("run", "ORFix"), ("drawindexed", "2")])

    def test_edit_perBindingGeneration_noInvalidatorsIsPerPath(self):
        # one generation for the whole path, so two draws share a single call
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart(
            {"ps-t0": [(0, "A")], "drawindexed": [(1, "1"), (2, "2")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW,
                             mode = FRB.RegDelimitedAddMode.PerBindingGeneration).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("drawindexed", "1"), ("drawindexed", "2")])

    def test_edit_perBindingGeneration_servesAGenerationNothingDraws(self):
        # a generation still live where the path ENDS was never consumed -- the draw may be in a
        # section outside this graph, so it still gets its call
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart(
            {"ps-t0": [(0, "A")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(), [("ps-t0", "A"), ("run", "ORFix")])

    def _mergedMaster(self):
        """A merged master: the section binds and runs a CommandList whose every branch keeps the mod's own call
        (one re-binds first and leaves the draw to the game, one draws on the section's bindings)"""
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate(self._ifElse(FRB.IfContentPart({"ps-t0": [(0, "B")], "run": [(1, "ORFix")]}, 0),
                                               FRB.IfContentPart({"run": [(0, "ORFix")], "drawindexed": [(1, "1")]}, 0))),
        }
        return FRB.IniSectionGraph(sections, ["override"])

    def test_edit_perBindingGeneration_callServedInTheCallee_nothingAfterTheCall(self):
        # every path through the called list is served, so a call after the `run =` would undo it
        graph = self._mergedMaster()

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._getContentPart(graph, "override").entries(), [("ps-t0", "A"), ("run", "cmd")])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("ps-t0", "B"), ("run", "ORFix")], [("run", "ORFix"), ("drawindexed", "1")]])

    def test_edit_perBindingGeneration_bindingAfterTheCall_servedAfterTheCall(self):
        # what follows the `run =` in the same part runs after the callee returns: a binding there opens
        # a generation of its own, and its call lands after the call, not before it
        graph = self._mergedMaster()
        override = self._getContentPart(graph, "override")
        override.addKVPAt(2, "ps-t1", "C")

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = {"ps-t0": None, "ps-t1": None}, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(override.entries(), [("ps-t0", "A"), ("run", "cmd"), ("ps-t1", "C"), ("run", "ORFix")])

    def test_edit_perBindingGeneration_bindingBetweenTwoCalls_servedInTheSecondCallee(self):
        # a part calling two lists of the graph with a binding between the calls: the first callee is entered served
        # (the mod's own ORFix), the second after the binding -- live, so its draw takes the call
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A"), (3, "B")],
                                                           "run": [(1, "ORFix"), (2, "cmdX"), (4, "cmdY")]}, 0)]),
            "cmdX": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)]),
            "cmdY": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "2")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._getContentPart(graph, "override").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("run", "cmdX"), ("ps-t0", "B"), ("run", "cmdY")])
        self.compareList(self._contentEntries(graph.getSection("cmdX")), [[("drawindexed", "1")]])
        self.compareList(self._contentEntries(graph.getSection("cmdY")), [[("run", "ORFix"), ("drawindexed", "2")]])

    def _perGeneration(self, sections, roots):
        graph = FRB.IniSectionGraph(sections, roots)
        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)
        return graph

    def test_edit_perBindingGeneration_aCalleeThatBinds_theNextCalleeServesIt(self):
        # what follows a call runs from what THAT callee returned: cmdBind leaves a generation open, which cmdY's draw
        # serves -- though cmdY itself returns served
        graph = self._perGeneration({
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "ORFix"), (2, "cmdBind"), (3, "cmdY")]}, 0)]),
            "cmdBind": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "B")]}, 0)]),
            "cmdY": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "2")]}, 0)])}, ["override"])

        self.compareList(self._contentEntries(graph.getSection("cmdY")), [[("run", "ORFix"), ("drawindexed", "2")]])
        self.compareList(self._getContentPart(graph, "override").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("run", "cmdBind"), ("run", "cmdY")])

    def test_edit_perBindingGeneration_aCalleeCalledTwice_servedBeforeTheFirstCallOnly(self):
        # the second call runs the callee over the same bindings: a call inside it would run twice and undo itself,
        # so the one call goes before the first `run =`
        graph = self._perGeneration({
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd"), (2, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)])}, ["override"])

        self.compareList(self._getContentPart(graph, "override").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("run", "cmd"), ("run", "cmd")])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("drawindexed", "1")]])

    def test_edit_perBindingGeneration_aCalleeCalledTwiceAroundADraw_eachGenerationOnce(self):
        graph = self._perGeneration({
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A"), (2, "B")], "run": [(1, "cmd"), (4, "cmd")],
                                                           "drawindexed": [(3, "auto")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)])}, ["override"])

        self.compareList(self._getContentPart(graph, "override").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("run", "cmd"), ("ps-t0", "B"), ("run", "ORFix"), ("drawindexed", "auto"),
                          ("run", "cmd")])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("drawindexed", "1")]])

    def test_edit_perBindingGeneration_aCalleeOfTwoCallers_theLiveCallerServesBeforeItsCall(self):
        # one caller serves its own binding, the other does not: the callee is entered served, so the call goes before
        # the live caller's `run =`
        graph = self._perGeneration({
            "a": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "b": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "B")], "run": [(1, "ORFix"), (2, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)])}, ["a", "b"])

        self.compareList(self._getContentPart(graph, "a").entries(), [("ps-t0", "A"), ("run", "ORFix"), ("run", "cmd")])
        self.compareList(self._getContentPart(graph, "b").entries(), [("ps-t0", "B"), ("run", "ORFix"), ("run", "cmd")])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("drawindexed", "1")]])

    def test_edit_perBindingGeneration_aCalleeOfTwoCallersThatRebinds_noCallBeforeTheRun(self):
        # the callee binds before it draws: what a caller bound is never drawn through it, so no call goes before the
        # caller's `run =` -- one there and one inside the callee would undo each other on what the callee does not rebind
        graph = self._perGeneration({
            "a": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "b": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")], "run": [(2, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "Z")], "drawindexed": [(1, "2")]}, 0)])}, ["a", "b"])

        self.compareList(self._getContentPart(graph, "a").entries(), [("ps-t0", "A"), ("run", "cmd")])
        self.compareList(self._getContentPart(graph, "b").entries(), [("ps-t0", "B"), ("run", "ORFix"), ("drawindexed", "1"), ("run", "cmd")])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("ps-t0", "Z"), ("run", "ORFix"), ("drawindexed", "2")]])

    def test_edit_perBindingGeneration_pathEndOnlyWhenUndelimited_aCalleeThatDraws_delimits(self):
        # as in the other modes, a path that ran a list which draws has delimited: no addition at its end
        graph = FRB.IniSectionGraph({
            "a": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A"), (2, "A2")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)])}, ["a"])
        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, pathEndOnlyWhenUndelimited = True,
                             mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._getContentPart(graph, "a").entries(), [("ps-t0", "A"), ("run", "cmd"), ("ps-t0", "A2")])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("run", "ORFix"), ("drawindexed", "1")]])

    def test_edit_perBindingGeneration_aBindingInABranch_servedAtTheBranchEnd(self):
        # the mod serves its own binding, then rebinds under an `if`: where the branches join the draw is entered served
        # (the other path), so the branch's generation takes its call at the end of the branch
        graph = self._perGeneration({
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "ORFix")]}, 0),
                                        FRB.IfPredPart("if $y == 1", FRB.IfPredPartType.If, _Z3CTX),
                                        FRB.IfContentPart({"ps-t0": [(0, "Z")]}, 0),
                                        FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                        FRB.IfContentPart({"drawindexed": [(0, "auto")]}, 0)])}, ["override"])

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("ps-t0", "A"), ("run", "ORFix")], [("ps-t0", "Z"), ("run", "ORFix")], [("drawindexed", "auto")]])

    def test_edit_perBindingGeneration_aBindingInABranchOfACallee_servedAtTheBranchEnd(self):
        # the same through a list: its branch rebinds, the caller draws after the list returns
        graph = self._perGeneration({
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "ORFix"), (2, "cmd")],
                                                           "drawindexed": [(3, "auto")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"$k": [(0, "1")]}, 0),
                                   FRB.IfPredPart("if $y == 1", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"ps-t0": [(0, "Z")]}, 0),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)])}, ["override"])

        self.compareList(self._getContentPart(graph, "override").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("run", "cmd"), ("drawindexed", "auto")])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("$k", "1")], [("ps-t0", "Z"), ("run", "ORFix")]])

    def test_edit_perBindingGeneration_aBindingBeforeABranchThatServes_noCallBeforeTheJoin(self):
        # the generation is live into a branch that serves it and into the join, entered served: no one place serves
        # the path that skips the branch without serving the branch's path twice, so nothing is added
        graph = self._perGeneration({
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "Z")]}, 0),
                                        FRB.IfPredPart("if $y == 1", FRB.IfPredPartType.If, _Z3CTX),
                                        FRB.IfContentPart({"run": [(0, "ORFix")]}, 0),
                                        FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                        FRB.IfContentPart({"drawindexed": [(0, "auto")]}, 0)])}, ["override"])

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("ps-t0", "Z")], [("run", "ORFix")], [("drawindexed", "auto")]])

    def _branchThatDrawsElseRebinds(self):
        return {"a": FRB.IfTemplate(self._ifElse(FRB.IfContentPart({"run": [(0, "cmd")]}, 0),
                                                 FRB.IfContentPart({"ps-t0": [(0, "Z")]}, 0))),
                "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)])}

    def test_edit_perBindingGeneration_pathEndOnlyWhenUndelimited_readForEachPath(self):
        # only the branch that runs the list has drawn: the `else` that only rebinds still ends undelimited
        graph = FRB.IniSectionGraph(self._branchThatDrawsElseRebinds(), ["a"])
        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, pathEndOnlyWhenUndelimited = True,
                             mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("a")), [[("run", "cmd")], [("ps-t0", "Z"), ("run", "ORFix")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("run", "ORFix"), ("drawindexed", "1")]])

    def test_edit_perSegment_pathEndOnlyWhenUndelimited_readForEachPath(self):
        graph = FRB.IniSectionGraph(self._branchThatDrawsElseRebinds(), ["a"])
        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, pathEndOnlyWhenUndelimited = True).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("a")), [[("run", "cmd")], [("ps-t0", "Z"), ("run", "ORFix")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("run", "ORFix"), ("drawindexed", "1")]])

    def test_edit_perBindingGeneration_noInvalidators_aRejectedCallIsNotMovedBeforeABinding(self):
        # with no invalidator registers a binding is no event, so moving the call back from a `run =` the part filter
        # rejects could put it in front of the binding it serves: it is not made
        graph = FRB.IniSectionGraph({
            "a": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "b": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "ORFix"), (1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)])}, ["a", "b"])

        def partFilter(iterData, modType, ini):
            return FRB.Ranges([(0, 1)]) if iterData.sectionName == "a" else FRB.Ranges.createFull()

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             coveredRegs = self._FIX).edit(graph, None, partFilter = partFilter)

        self.compareList(self._getContentPart(graph, "a").entries(), [("ps-t0", "A"), ("run", "cmd")])

    def test_edit_perPath_aCalleeAPathCanRunNoneOf_servedBeforeEachBranchDraw(self):
        # a merged master's CommandList: an `if` / `else if` chain with no `else`, each branch binding and drawing. A path
        # can run none of it, which is no reason to put the call after the `run =`, behind every branch's draw
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfPredPart("if $x == 0", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"ps-t0": [(0, "A")], "drawindexed": [(1, "1")]}, 1),
                                   FRB.IfPredPart("else if $x == 1", FRB.IfPredPartType.Elif, _Z3CTX),
                                   FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, True, FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("ps-t0", "A"), ("run", "NNFix"), ("drawindexed", "1")],
                          [("ps-t0", "B"), ("run", "NNFix"), ("drawindexed", "1")]])

    def test_edit_perPath_aGatedDrawInEachBranch_servedInsideTheGate(self):
        # each branch binds and then draws only under a gate (Citlali's `if vs != ...`): the path that skips the gate draws
        # nothing, and its way back to the caller joins the branches that drew -- no reason to call before the gate
        def branch(tex):
            return [FRB.IfContentPart({"ps-t0": [(0, tex)]}, 1),
                    FRB.IfPredPart("if vs != 1", FRB.IfPredPartType.If, _Z3CTX),
                    FRB.IfContentPart({"drawindexed": [(0, "auto")]}, 2),
                    FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)]

        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfPredPart("if $x == 0", FRB.IfPredPartType.If, _Z3CTX), *branch("A"),
                                   FRB.IfPredPart("else if $x == 1", FRB.IfPredPartType.Elif, _Z3CTX), *branch("B"),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, True, FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("ps-t0", "A")], [("run", "ORFix"), ("drawindexed", "auto")],
                          [("ps-t0", "B")], [("run", "ORFix"), ("drawindexed", "auto")]])

    def test_edit_perPath_aSkipBranchBesideDrawingBranches_servedInTheSkipBranch(self):
        # a merged master's CommandList where one branch draws and another only skips the game's draw (Ayaka9 / Ayaka10):
        # the skip branch's only way on is back to a caller the drawing branch made dirty, so it is the last place its path
        # can take the call
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfPredPart("if $x == 0", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "auto")]}, 1),
                                   FRB.IfPredPart("else if $x == 1", FRB.IfPredPartType.Elif, _Z3CTX),
                                   FRB.IfContentPart({"handling": [(0, "skip")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, True, FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("ps-t0", "A"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("run", "NNFix"), ("drawindexed", "auto")],
                          [("handling", "skip"), ("run", "NNFix")]])

    def test_edit_perPath_drawAfterACallInTheGraph_servedInTheCallee(self):
        # a section that runs a list and then draws under an `if` (a fix carrying a merged master's ib-section draw
        # over): the list's branches take the call -- before the draw of the one that draws, at the end of the one that
        # does not -- and nothing goes after the `run =`, where it would come after the branch's draw
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0),
                                        FRB.IfPredPart("if $x == 1", FRB.IfPredPartType.If, _Z3CTX),
                                        FRB.IfContentPart({"drawindexed": [(0, "auto")]}, 0),
                                        FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)]),
            "cmd": FRB.IfTemplate(self._ifElse(FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")]}, 0),
                                               FRB.IfContentPart({"ps-t0": [(0, "C")]}, 0))),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("run", "cmd")], [("drawindexed", "auto")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("ps-t0", "B"), ("run", "NNFix"), ("drawindexed", "1")], [("ps-t0", "C"), ("run", "NNFix")]])

    def test_edit_perPath_drawAfterACallWithNoCondition_servedInTheCallee(self):
        # the caller draws after its `run =` on every path: that draw comes AFTER the list's, so it cannot make the
        # list's branches dirty -- each branch takes the call (before its draw, or at its end), none goes in the caller
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")], "drawindexed": [(1, "auto")]}, 0)]),
            "cmd": FRB.IfTemplate(self._ifElse(FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")]}, 0),
                                               FRB.IfContentPart({"ps-t0": [(0, "C")]}, 0))),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("run", "cmd"), ("drawindexed", "auto")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("ps-t0", "B"), ("run", "NNFix"), ("drawindexed", "1")], [("ps-t0", "C"), ("run", "NNFix")]])

    def test_edit_perPath_drawBetweenTwoCalls_servedBeforeTheDraw(self):
        # a part runs its calls in order: the draw between them comes after the first list (which draws nothing) and
        # before the second, so it takes the call -- and the second list, run after it, takes none
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmdA"), (2, "cmdB")], "drawindexed": [(1, "auto")]}, 0)]),
            "cmdA": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")]}, 0)]),
            "cmdB": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("run", "cmdA"), ("run", "NNFix"), ("drawindexed", "auto"), ("run", "cmdB")]])
        self.compareList(self._contentEntries(graph.getSection("cmdA")), [[("ps-t0", "A")]])
        self.compareList(self._contentEntries(graph.getSection("cmdB")), [[("ps-t0", "B"), ("drawindexed", "1")]])

    def test_edit_perPath_twoListsThatBothDraw_servedOnce(self):
        # the second list runs after the first has drawn, so only the first takes the call
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmdA"), (1, "cmdB")]}, 0)]),
            "cmdA": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "drawindexed": [(1, "1")]}, 0)]),
            "cmdB": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("run", "cmdA"), ("run", "cmdB")]])
        self.compareList(self._contentEntries(graph.getSection("cmdA")),
                         [[("ps-t0", "A"), ("run", "NNFix"), ("drawindexed", "1")]])
        self.compareList(self._contentEntries(graph.getSection("cmdB")), [[("ps-t0", "B"), ("drawindexed", "1")]])

    def test_edit_perPath_listCalledTwice_servedOnceBeforeTheFirstCall(self):
        # a position inside the list runs twice on the path, so the caller takes the one call, before its first `run =`
        # -- which is also before the list's own binding: PerPath does not read bindings
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd"), (1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "drawindexed": [(1, "1")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("run", "NNFix"), ("run", "cmd"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("ps-t0", "A"), ("drawindexed", "1")]])

    def test_edit_perPath_callerServesBothEntriesOfItsCallee_beforeTheCall(self):
        # a list whose first part is skippable (`if` with no `else`) has two entries; the caller is the latest place
        # serving both, and the call goes before its `run =` -- not after it, behind both draws
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfPredPart("if $o == 1", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "500, 0, 0")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "1000, 500, 0")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("ps-t0", "A"), ("run", "NNFix"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("drawindexed", "500, 0, 0")], [("drawindexed", "1000, 500, 0")]])

    def test_edit_perPath_secondCallerOfADirtyList_servedBeforeItsCall(self):
        # two callers of one list, one of which has drawn: the list is dirty, so the other caller serves it -- before
        # its `run =`, where the list's draw comes after the call
        sections = {
            "a": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")], "run": [(1, "cmd")]}, 0)]),
            "b": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "2")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["a", "b"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("a")), [[("run", "NNFix"), ("drawindexed", "1"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("b")), [[("ps-t0", "A"), ("run", "NNFix"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("drawindexed", "2")]])

    def test_edit_perPath_callerRefusedByTheFilter_otherCallerServedOnce(self):
        # two callers of a list with two entries (a leading `if` with no `else`); the filter refuses the first caller's
        # position. The second caller takes the call before its `run =`, and the list's branch must not take another:
        # on the second caller's path that would be two calls. The refused caller's path gets none.
        sections = {
            "a": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")]}, 0)]),
            "b": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "B")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfPredPart("if $o == 1", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "500, 0, 0")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "1000, 500, 0")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["a", "b"])

        def partFilter(iterData, modType, ini):
            return FRB.Ranges.createEmpty() if iterData.sectionName == "a" else FRB.Ranges.createFull()

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None, partFilter = partFilter)

        self.compareList(self._contentEntries(graph.getSection("a")), [[("ps-t0", "A"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("b")), [[("ps-t0", "B"), ("run", "NNFix"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("drawindexed", "500, 0, 0")], [("drawindexed", "1000, 500, 0")]])

    def test_edit_perPath_bindingListCalledAroundADraw_servedAfterTheFirstCall(self):
        # a list that only binds, called before and after a draw: nothing the list does is a delimiter, so its calls are
        # plain lines of the part, and the call goes right before the draw -- after the first call's binding, not
        # before it (its second call, after the draw, used to make the list look dirty on every path)
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd"), (2, "cmd")], "drawindexed": [(1, "auto")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "C")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("run", "cmd"), ("run", "NNFix"), ("drawindexed", "auto"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("ps-t0", "C")]])

    def test_edit_perPath_skippableListThenADraw_skipPathTakesNone(self):
        # PerPath's documented limit: a list a path can run none of, then a draw in the caller. The list's branch takes
        # the call before its draw; the path that skips the branch draws with none, since the one position serving it
        # (before the `run =`) is also before the branch's binding and on the branch's path
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")], "run": [(1, "cmd")], "drawindexed": [(2, "auto")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfPredPart("if $x == 0", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("ps-t0", "A"), ("run", "cmd"), ("drawindexed", "auto")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("ps-t0", "B"), ("run", "NNFix"), ("drawindexed", "1")]])

    def test_edit_perPath_listSharedWithASkippableCaller_otherCallerServedBeforeItsCall(self):
        # a list called from inside a root's `if` with no `else` and from a second root: the first root's header serves
        # both of its paths (the skip path draws after the `endif`), which covers the list on that path -- so the second
        # root, whose only path into the list is uncovered, takes the call before its own `run =`. It used to take none.
        sections = {
            "r1": FRB.IfTemplate([FRB.IfContentPart({"hash": [(0, "1")]}, 0),
                                  FRB.IfPredPart("if $a == 1", FRB.IfPredPartType.If, _Z3CTX),
                                  FRB.IfContentPart({"run": [(0, "cmd")]}, 1),
                                  FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                  FRB.IfContentPart({"drawindexed": [(0, "auto")]}, 0)]),
            "r2": FRB.IfTemplate([FRB.IfContentPart({"hash": [(0, "2")], "run": [(1, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["r1", "r2"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("r1")),
                         [[("hash", "1"), ("run", "NNFix")], [("run", "cmd")], [("drawindexed", "auto")]])
        self.compareList(self._contentEntries(graph.getSection("r2")), [[("hash", "2"), ("run", "NNFix"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")), [[("drawindexed", "1")]])

    def test_edit_perPath_inlineIfThenADraw_servedBeforeTheIf(self):
        # rule 3: a part before an `if` with no `else` serves both paths (the branch's draw and the draw after the
        # `endif`), so it takes the call -- before the branch's binding: this mode reads no bindings
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"hash": [(0, "1")]}, 0),
                                        FRB.IfPredPart("if $s == 1", FRB.IfPredPartType.If, _Z3CTX),
                                        FRB.IfContentPart({"ps-t0": [(0, "A")], "drawindexed": [(1, "1")]}, 1),
                                        FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                        FRB.IfContentPart({"drawindexed": [(0, "2")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")),
                         [[("hash", "1"), ("run", "NNFix")], [("ps-t0", "A"), ("drawindexed", "1")], [("drawindexed", "2")]])

    def test_edit_perPath_listWithALineBeforeItsIf_servedBeforeTheIf(self):
        # the same shape inside a called list: its first part runs on every path, so it serves both, and the list is not
        # one a path can run none of -- unlike a list that starts with the `if`
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")], "drawindexed": [(1, "auto")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"$k": [(0, "1")]}, 0),
                                   FRB.IfPredPart("if $x == 0", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"ps-t0": [(0, "B")], "drawindexed": [(1, "1")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("run", "cmd"), ("drawindexed", "auto")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("$k", "1"), ("run", "NNFix")], [("ps-t0", "B"), ("drawindexed", "1")]])

    def test_edit_perPath_listThatCallsItself_servedBeforeItsCaller(self):
        # a list that runs itself before it draws: any position inside it runs once per depth, so it takes none; the
        # caller from outside the cycle takes the one call, before its `run =` -- it used to take one after its binding,
        # which a second depth ran again, and then none at all
        sections = {
            "override": FRB.IfTemplate([FRB.IfContentPart({"run": [(0, "cmd")]}, 0)]),
            "cmd": FRB.IfTemplate([FRB.IfContentPart({"ps-t0": [(0, "A")]}, 0),
                                   FRB.IfPredPart("if $d < 3", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"run": [(0, "cmd")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "1")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["override"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("override")), [[("run", "NNFix"), ("run", "cmd")]])
        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("ps-t0", "A")], [("run", "cmd")], [("drawindexed", "1")]])

    def test_edit_perPath_rootAfterALeadingIf_notServedTwice(self):
        # a graph rooted at a list that starts with an `if` and draws in it and after it: the part after the `endif` is
        # an entry AND follows the branch's draw, so it is not clean -- the branch's path takes one call, not two
        sections = {
            "cmd": FRB.IfTemplate([FRB.IfPredPart("if $a == 1", FRB.IfPredPartType.If, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "1")]}, 1),
                                   FRB.IfPredPart("endif", FRB.IfPredPartType.EndIf, _Z3CTX),
                                   FRB.IfContentPart({"drawindexed": [(0, "2")]}, 0)]),
        }
        graph = FRB.IniSectionGraph(sections, ["cmd"])

        FRB.RegDelimitedAdd(("run", "NNFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerPath).edit(graph, None)

        self.compareList(self._contentEntries(graph.getSection("cmd")),
                         [[("run", "NNFix"), ("drawindexed", "1")], [("drawindexed", "2")]])

    def test_edit_perBindingGeneration_addsNothingWhereTheModAlreadyServes(self):
        # the author's call covers the only generation: nothing to add, and adding one would be the
        # double call that renders a model flat green
        graph = FRB.IniSectionGraph({"root": FRB.IfTemplate([FRB.IfContentPart(
            {"ps-t0": [(0, "A")], "run": [(1, "ORFix")], "drawindexed": [(2, "1")]}, 0)])}, ["root"])

        FRB.RegDelimitedAdd(("run", "ORFix"), self._DRAW, mode = FRB.RegDelimitedAddMode.PerBindingGeneration,
                             invalidatorRegs = self._BIND, coveredRegs = self._FIX).edit(graph, None)

        self.compareList(self._getContentPart(graph, "root").entries(),
                         [("ps-t0", "A"), ("run", "ORFix"), ("drawindexed", "1")])
