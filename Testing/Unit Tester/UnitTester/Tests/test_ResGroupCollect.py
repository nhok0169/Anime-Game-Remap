import sys
from ordered_set import OrderedSet

from .baseIniFileTest import BaseIniFileTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class ResGroupCollectTest(BaseIniFileTest):
    @classmethod
    def setUpClass(cls):
        super().setUpClass()

        cls._parser = None
        cls._fixer = None

    def createParser(self):
        self._parser = FRB.GIMIParser(self._iniFile, modObjs = OrderedSet([("", "blend"), ("head", ""), ("body", "")]), trackKeys = False)
        
    def createFixer(self):
        self._fixer = FRB.GIMIFixer(self._parser,
                                    modsToFix = ["rika"])                                                                       

    def create(self):
        self.createIniFile()
        self.createParser()
        self.createFixer()
        self.useStrategies(parser = self._parser, fixer = self._fixer)

    # ====================== edit =======================================

    # ---------------------------------------------------------------------------------------------
    # The cases below reach ONE TexCreate from two or more call sites of one mod (a register bound
    # twice, or in several branches). TexCreate names one created texture per mod (commit 607648f2),
    # so every one of those call sites renames to the SAME section -- and until 2026-09-17
    # ResGroupCollect kept only the last call site per section name: the mod's own 'headPs0 = Resource2'
    # line survived, and an unnamed '[]' section was written. Each call site now forms its own groups,
    # rewritten to the one created texture of each group. Kept apart from the other cases because they
    # were pinned as expected failures while that bug was open.
    # ---------------------------------------------------------------------------------------------

    # ---------------------------------------------------------------------------------------------
    # A builder that defines beginGroup(query) is handed the query of each group before it builds it -- one
    # per state of the mod's toggles -- and combineQueries tests a condition against it across contexts
    # ---------------------------------------------------------------------------------------------

    def test_combineQueries_differentContexts_isTheirAnd(self):
        a, b = FRB.Z3Context(), FRB.Z3Context()
        combined = FRB.ResGroupCollect.combineQueries(FRB.Z3Predicate.trueValue(a), FRB.Z3Predicate.falseValue(b), a)
        self.assertTrue(combined.belongsTo(a))
        self.assertFalse(combined.isSatisfiable())
        self.assertTrue(FRB.ResGroupCollect.combineQueries(FRB.Z3Predicate.trueValue(a), FRB.Z3Predicate.trueValue(b), b).isSatisfiable())

    def test_edit_builderWithBeginGroup_handedEachGroupsQuery(self):
        queries = []

        class Builder(FRB.IniGroupedResBuilder):
            def __init__(self):
                super().__init__(FRB.RemapIniGroupedResource, args = ["testResGroup"])

            def beginGroup(self, query):
                queries.append(query)

        self.create()
        self._fixer.graphGroupEdits = [FRB.ResGroupCollect(["OG"], {(0, "", "remapBlend"): {(0, "", "blend"): "vb1"}},
                                                           {(0, "", "remapBlend"): {"OG": FRB.RemapBlendReplace((0, "", "remapBlend"))}},
                                                           {"OG": Builder()}, id = 0)]
        self.clearHashStates()
        self.writeIniTxt("""
[Constants]
global $swapvar = 0

[TextureOverrideRaidenBlend]
if $swapvar == 0
    vb1 = Resource1
else
    vb1 = Resource2
endif

[Resource1]
filename = someBlend.buf

[Resource2]
filename = someBlend2.buf
""")
        self._iniFile.clear()
        self._iniFile.parse()
        self._iniFile.fix()

        self.assertEqual(len(queries), 2)
        self.assertTrue(all(query is not None and query.isSatisfiable() for query in queries))
        z3 = FRB.Z3Context()
        self.assertFalse(FRB.ResGroupCollect.combineQueries(queries[0], queries[1], z3).isSatisfiable())

    def test_edit_callableBuilder_handedEachGroupsQueryAndBuilds(self):
        calls = []

        def builder(query, isBuilt):
            calls.append((query, isBuilt))
            return FRB.RemapIniGroupedResource("testResGroup", isBuilt = isBuilt)

        self.create()
        self._fixer.graphGroupEdits = [FRB.ResGroupCollect(["OG"], {(0, "", "remapBlend"): {(0, "", "blend"): "vb1"}},
                                                           {(0, "", "remapBlend"): {"OG": FRB.RemapBlendReplace((0, "", "remapBlend"))}},
                                                           {"OG": builder}, id = 0)]
        self.clearHashStates()
        self.writeIniTxt("""
[Constants]
global $swapvar = 0

[TextureOverrideRaidenBlend]
if $swapvar == 0
    vb1 = Resource1
else
    vb1 = Resource2
endif

[Resource1]
filename = someBlend.buf

[Resource2]
filename = someBlend2.buf
""")
        self._iniFile.clear()
        self._iniFile.parse()
        self._iniFile.fix()

        self.assertEqual(len(calls), 2)
        self.assertTrue(all(query is not None and query.isSatisfiable() and isBuilt is False for query, isBuilt in calls))
        z3 = FRB.Z3Context()
        self.assertFalse(FRB.ResGroupCollect.combineQueries(calls[0][0], calls[1][0], z3).isSatisfiable())

    # An optional resource type: a state of the mod without it still forms a group -- the merge of a skin whose slot is
    # `ib = null` in one variant of a merged master
    _OptionalIni = """
[Constants]
global $swapvar = 0

[TextureOverrideRaidenBlend]
if $swapvar == 0
    vb1 = Resource1
else
    vb1 = Resource2
endif

[TextureOverrideRaidenHead]
if $swapvar == 0
    headPs0 = Resource3
else
    headPs0 = null
endif

[Resource1]
filename = someBlend.buf

[Resource2]
filename = someBlend2.buf

[Resource3]
filename = someTex.dds
"""

    def _groupsBuilt(self, optionalResTypes):
        built = []

        def builder(query, isBuilt):
            built.append(query)
            return FRB.RemapIniGroupedResource("testResGroup", isBuilt = isBuilt)

        self.create()
        self._fixer.graphGroupEdits = [FRB.ResGroupCollect(
            ["OG"], {(0, "", "remapBlend"): {(0, "", "blend"): "vb1"}, (0, "", "remapTex"): {(0, "head", ""): "headPs0"}},
            {(0, "", "remapBlend"): {"OG": FRB.RemapBlendReplace((0, "", "remapBlend"))},
             (0, "", "remapTex"): {"OG": FRB.RemapBlendReplace((0, "", "remapTex"))}},
            {"OG": builder}, id = 0, optionalResTypes = optionalResTypes)]
        self.clearHashStates()
        self.writeIniTxt(self._OptionalIni)
        self._iniFile.clear()
        self._iniFile.parse()
        self._iniFile.fix()
        return built

    def test_optionalResTypes_default_everyTypeRequired(self):
        self.assertEqual(FRB.ResGroupCollect(["OG"], {}, {}, {}).optionalResTypes, set())
        # the state without the texture is no group
        self.assertEqual(len(self._groupsBuilt(None)), 1)

    def test_optionalResTypes_stateWithoutTheType_stillAGroup(self):
        built = self._groupsBuilt({(0, "", "remapTex")})
        self.assertEqual(len(built), 2)
        # one group per state, and the two states exclude each other
        z3 = FRB.Z3Context()
        self.assertFalse(FRB.ResGroupCollect.combineQueries(built[0], built[1], z3).isSatisfiable())

    def test_optionalResTypes_property_roundTrips(self):
        collect = FRB.ResGroupCollect(["OG"], {}, {}, {}, optionalResTypes = [(0, "", "remapTex")])
        self.assertEqual(collect.optionalResTypes, {(0, "", "remapTex")})
        collect.optionalResTypes = None
        self.assertEqual(collect.optionalResTypes, set())

    TexCreateSharedCases = {3, 4}
    TexCreateSharedCasesWithRemaps = {4, 5, 6}

    def test_editDifferentInis_resGroupCollected(self):
        self._checkEditDifferentInis(lambda ind: ind not in self.TexCreateSharedCases)

    def test_editDifferentInis_oneTexCreateManyCallSites_resGroupCollected(self):
        self._checkEditDifferentInis(lambda ind: ind in self.TexCreateSharedCases)

    def test_editDifferentInisWithRemaps_resGroupCollected(self):
        self._checkEditDifferentInisWithRemaps(lambda ind: ind not in self.TexCreateSharedCasesWithRemaps)

    def test_editDifferentInisWithRemaps_oneTexCreateManyCallSites_resGroupCollected(self):
        self._checkEditDifferentInisWithRemaps(lambda ind: ind in self.TexCreateSharedCasesWithRemaps)

    # A RESOURCE reached from two or more call sites, and a resource replicated for more than one group,
    # with no TexCreate involved -- the buffer half of the bug above. The first case left the '$x == 1'
    # branch's own 'vb1 = Resource1' unremapped; the second wrote the second replica as an empty '[]'.
    def test_editOneResourceManyCallSites_everyCallSiteRewritten(self):
        self._checkEditBuffersOnly([
["""
[TextureOverrideRaidenBlend]
if $x == 1
    vb1 = Resource1
else
    vb1 = Resource1
endif

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf
""", 2, ["""
[TextureOverrideRaidenBlend]
if $x == 1
    vb1 = Resource1
else
    vb1 = Resource1
endif

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenBlend]
if $x == 1
\tif $x == 1
\t\tvb1 = Resource1RikaRemapBlend0_0_0_0
\tendif
else
\tif !($x == 1)
\t\tvb1 = Resource1RikaRemapBlend0_0_0_1
\tendif
endif

[TextureOverrideRaidenHead]
if $x == 1
\theadPs0 = Resource2RikaRemapBlend0_0_1_0
endif
if !($x == 1)
\theadPs0 = Resource2RikaRemapBlend0_0_1_1
endif

[Resource1RikaRemapBlend0_0_0_0]
filename = someRikaRemapBlend_B8g.buf

[Resource1RikaRemapBlend0_0_0_1]
filename = someRikaRemapBlend_HIj.buf

[Resource2RikaRemapBlend0_0_1_0]
filename = somefileRikaRemapBlend_Fz6.buf

[Resource2RikaRemapBlend0_0_1_1]
filename = somefileRikaRemapBlend_HHn.buf

; --------------------------------------------"""]]
])

    # perFileResTypes: a resource type of one replica per FILE -- every group that reaches it shares it, so it is named
    # with no replica id and its references are rewritten in place, with no condition of their own
    def test_perFileResTypes_oneReplicaPerFile_referencesRewrittenInPlace(self):
        self._checkEditBuffersOnly([
["""
[TextureOverrideRaidenBlend]
if $x == 1
    vb1 = Resource1
else
    vb1 = Resource1
endif

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf
""", 2, ["""
[TextureOverrideRaidenBlend]
if $x == 1
    vb1 = Resource1
else
    vb1 = Resource1
endif

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenBlend]
if $x == 1
	vb1 = Resource1RikaRemapBlend
else
	vb1 = Resource1RikaRemapBlend
endif

[TextureOverrideRaidenHead]
if $x == 1
	headPs0 = Resource2RikaRemapBlend0_0_1_0
endif
if !($x == 1)
	headPs0 = Resource2RikaRemapBlend0_0_1_1
endif

[Resource1RikaRemapBlend]
filename = someRikaRemapBlend.buf

[Resource2RikaRemapBlend0_0_1_0]
filename = somefileRikaRemapBlend_Fz6.buf

[Resource2RikaRemapBlend0_0_1_1]
filename = somefileRikaRemapBlend_HHn.buf

; --------------------------------------------"""]]], perFileResTypes = {(0, "", "remapBlend")})

    def test_perFileResTypes_property_roundTrips(self):
        collect = FRB.ResGroupCollect(["OG"], {}, {}, {}, perFileResTypes = [(0, "", "remapBlend")])
        self.assertEqual(collect.perFileResTypes, {(0, "", "remapBlend")})
        self.assertEqual(FRB.ResGroupCollect(["OG"], {}, {}, {}).perFileResTypes, set())

    def test_editResourceInSeveralGroups_everyReplicaWritten(self):
        self._checkEditBuffersOnly([
["""
[TextureOverrideRaidenBlend]
vb1 = Resource1

[TextureOverrideRaidenHead]
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf

[Resource4]
filename = somefile2.buf
""", 2, ["""
[TextureOverrideRaidenBlend]
vb1 = Resource1

[TextureOverrideRaidenHead]
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf

[Resource4]
filename = somefile2.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenBlend]
if 1
\tvb1 = Resource1RikaRemapBlend0_0_0_0
endif
if 1
\tvb1 = Resource1RikaRemapBlend0_0_0_1
endif

[TextureOverrideRaidenHead]
if 1
\theadPs0 = Resource2RikaRemapBlend0_0_1_0
endif
if 1
\theadPs0 = Resource4RikaRemapBlend0_0_1_0
endif

[Resource1RikaRemapBlend0_0_0_0]
filename = someRikaRemapBlend_B8g.buf

[Resource1RikaRemapBlend0_0_0_1]
filename = someRikaRemapBlend_HIj.buf

[Resource2RikaRemapBlend0_0_1_0]
filename = somefileRikaRemapBlend_Fz6.buf

[Resource4RikaRemapBlend0_0_1_0]
filename = somefile2RikaRemapBlend_Fz6.buf

; --------------------------------------------"""]]
])

    def _checkEditBuffersOnly(self, tests, perFileResTypes = None):
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResGroupCollect(["OG"],
                                                           {(0, "", "remapBlend"): {(0, "head", ""): "headVb1", (0, "body", ""): "bodyVb1", (0, "", "blend"): "vb1"},
                                                            (0, "", "remapNormalTex"): {(0, "head", ""): "headPs0"}},
                                                           {(0, "", "remapBlend"): {"OG": FRB.RemapBlendReplace((0, "", "remapBlend"))},
                                                            (0, "", "remapNormalTex"): {"OG": FRB.RemapBlendReplace((0, "", "remapNormalTex"))}},
                                                           {"OG": FRB.IniGroupedResBuilder(FRB.RemapIniGroupedResource, args = ["testResGroup"])},
                                                           id = 0, perFileResTypes = perFileResTypes)]

        for iniTxt, expectedResourceCount, expectedIniTxt in tests:
            self.clearHashStates()
            self.writeIniTxt(iniTxt)
            self._iniFile.clear()

            self._iniFile.parse()
            resultFix = list(self._iniFile.fix().values())
            self.assertEqual(len(self._iniFile.getGroupedResources()), expectedResourceCount)
            self.assertEqual(resultFix, expectedIniTxt)

    def _checkEditDifferentInis(self, keepCase):
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResGroupCollect(["OG"],
                                                           {(0, "", "remapBlend"): {(0, "head", ""): "headVb1", (0, "body", ""): "bodyVb1", (0, "", "blend"): "vb1"},
                                                            (0, "", "remapNormalTex"): {(0, "head", ""): "headPs0"}},
                                                           {(0, "", "remapBlend"): {"OG": FRB.RemapBlendReplace((0, "", "remapBlend"))},
                                                            (0, "", "remapNormalTex"): {"OG": FRB.TexCreate((0, "", "remapNormalTex"), "NormalMap", FRB.TexCreator(512, 512))}},
                                                            {"OG": FRB.IniGroupedResBuilder(FRB.RemapIniGroupedResource, args = ["testResGroup"])},
                                                            id = 0)]
        
        tests = [
["""
[TextureOverrideRaidenHead]
ps-t0 = 1
ps-t2 = 2""", 0, ["""
[TextureOverrideRaidenHead]
ps-t0 = 1
ps-t2 = 2

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHead]
ps-t0 = 1
ps-t2 = 2

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenHead]
headVb1 = Resource1

[Resource1]
filename = someBlend.buf
""", 0, ["""
[TextureOverrideRaidenHead]
headVb1 = Resource1

[Resource1]
filename = someBlend.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHead]
headVb1 = Resource1

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
vb1 = Resource1

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf
""", 1, ["""
[TextureOverrideRaidenBlend]
vb1 = Resource1

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenBlend]
if 1
\tvb1 = Resource1RikaRemapBlend0_0_0_0
endif

[TextureOverrideRaidenHead]
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_0
endif

[Resource1RikaRemapBlend0_0_0_0]
filename = someRikaRemapBlend_B8g.buf

[ResourceRikaNormalMapRemapTex0_0_1_0]
filename = RikaNormalMapRemapTex_Fz6.dds

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
vb1 = Resource1
vb1 = Resource3

[TextureOverrideRaidenHead]
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf
""", 4, ["""
[TextureOverrideRaidenBlend]
vb1 = Resource1
vb1 = Resource3

[TextureOverrideRaidenHead]
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenBlend]
if 1
\tvb1 = Resource1RikaRemapBlend0_0_0_0
endif
if 1
\tvb1 = Resource1RikaRemapBlend0_0_0_1
endif
if 1
\tvb1 = Resource3RikaRemapBlend0_0_0_0
endif
if 1
\tvb1 = Resource3RikaRemapBlend0_0_0_1
endif

[TextureOverrideRaidenHead]
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_0
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_1
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_2
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_3
endif

[Resource1RikaRemapBlend0_0_0_0]
key = 1
filename = someRikaRemapBlend_B8g.buf

[Resource3RikaRemapBlend0_0_0_0]
key = 3
filename = someRikaRemapBlend2_B8g.buf

[Resource1RikaRemapBlend0_0_0_1]
key = 1
filename = someRikaRemapBlend_HIj.buf

[Resource3RikaRemapBlend0_0_0_1]
key = 3
filename = someRikaRemapBlend2_HIj.buf

[ResourceRikaNormalMapRemapTex0_0_1_0]
filename = RikaNormalMapRemapTex_Fz6.dds

[ResourceRikaNormalMapRemapTex0_0_1_1]
filename = RikaNormalMapRemapTex_HHn.dds

[ResourceRikaNormalMapRemapTex0_0_1_2]
filename = RikaNormalMapRemapTex_If0.dds

[ResourceRikaNormalMapRemapTex0_0_1_3]
filename = RikaNormalMapRemapTex_G24.dds

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
if $x > 10
    vb1 = Resource1
else if $x >= 5
    vb1 = Resource3
else
    vb1 = Resource5
endif

[TextureOverrideRaidenHead]
if $x <= 6
    headPs0 = Resource2
endif

[TextureOverrideRaiden2Head]
if $x == 8
    headPs0 = Resource4
else
    run = TextureOverrideRaiden3Head
endif

[TextureOverrideRaiden3Head]
if $y == 8
    headPs0 = Resource6
endif

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

[Resource5]
key = 5
filename = someBlend3.buf

[Resource6]
key = 6
filename = somefile3.buf
""", 6, ["""
[TextureOverrideRaidenBlend]
if $x > 10
    vb1 = Resource1
else if $x >= 5
    vb1 = Resource3
else
    vb1 = Resource5
endif

[TextureOverrideRaidenHead]
if $x <= 6
    headPs0 = Resource2
endif

[TextureOverrideRaiden2Head]
if $x == 8
    headPs0 = Resource4
else
    run = TextureOverrideRaiden3Head
endif

[TextureOverrideRaiden3Head]
if $y == 8
    headPs0 = Resource6
endif

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

[Resource5]
key = 5
filename = someBlend3.buf

[Resource6]
key = 6
filename = somefile3.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenBlend]
if $x > 10
\tif $y == 8 && !($x <= 10)
\t\tvb1 = Resource1RikaRemapBlend0_0_0_0
\tendif
else if $x >= 5
\tif $x <= 6 && $x <= 10 && $x >= 5
\t\tvb1 = Resource3RikaRemapBlend0_0_0_0
\tendif
\tif $x == 8
\t\tvb1 = Resource3RikaRemapBlend0_0_0_1
\tendif
\tif !($x == 8) && $y == 8 && $x <= 10 && $x >= 5
\t\tvb1 = Resource3RikaRemapBlend0_0_0_2
\tendif
else
\tif $x <= 10 && !($x >= 5)
\t\tvb1 = Resource5RikaRemapBlend0_0_0_0
\tendif
\tif $y == 8 && $x <= 10 && !($x >= 5)
\t\tvb1 = Resource5RikaRemapBlend0_0_0_1
\tendif
endif

[TextureOverrideRaidenHead]
if $x <= 6
\tif $x <= 6 && $x <= 10 && $x >= 5
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_0
\tendif
\tif $x <= 10 && !($x >= 5)
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_1
\tendif
endif

[TextureOverrideRaiden2Head]
if $x == 8
\tif $x == 8
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_2
\tendif
else
\trun = TextureOverrideRaiden3Head
endif

[TextureOverrideRaiden3Head]
if $y == 8
\tif $y == 8 && !($x <= 10)
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_3
\tendif
\tif !($x == 8) && $y == 8 && $x <= 10 && $x >= 5
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_4
\tendif
\tif $y == 8 && $x <= 10 && !($x >= 5)
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_0_1_5
\tendif
endif

[Resource1RikaRemapBlend0_0_0_0]
key = 1
filename = someRikaRemapBlend_B8g.buf

[Resource3RikaRemapBlend0_0_0_0]
key = 3
filename = someRikaRemapBlend2_B8g.buf

[Resource5RikaRemapBlend0_0_0_0]
key = 5
filename = someRikaRemapBlend3_B8g.buf

[Resource3RikaRemapBlend0_0_0_1]
key = 3
filename = someRikaRemapBlend2_HIj.buf

[Resource5RikaRemapBlend0_0_0_1]
key = 5
filename = someRikaRemapBlend3_HIj.buf

[Resource3RikaRemapBlend0_0_0_2]
key = 3
filename = someRikaRemapBlend2_NHd.buf

[ResourceRikaNormalMapRemapTex0_0_1_0]
filename = RikaNormalMapRemapTex_Fz6.dds

[ResourceRikaNormalMapRemapTex0_0_1_1]
filename = RikaNormalMapRemapTex_HHn.dds

[ResourceRikaNormalMapRemapTex0_0_1_2]
filename = RikaNormalMapRemapTex_If0.dds

[ResourceRikaNormalMapRemapTex0_0_1_3]
filename = RikaNormalMapRemapTex_G24.dds

[ResourceRikaNormalMapRemapTex0_0_1_4]
filename = RikaNormalMapRemapTex_BsT.dds

[ResourceRikaNormalMapRemapTex0_0_1_5]
filename = RikaNormalMapRemapTex_PjK.dds

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
if $x > 10
    vb1 = Resource1
else if $x >= 5
    vb1 = Resource3
endif

[TextureOverrideRaidenHead]
if $x <= 0
    headPs0 = Resource2
endif

[TextureOverrideRaiden2Head]
if 0
    headPs0 = Resource4
endif

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf
""", 0, ["""
[TextureOverrideRaidenBlend]
if $x > 10
    vb1 = Resource1
else if $x >= 5
    vb1 = Resource3
endif

[TextureOverrideRaidenHead]
if $x <= 0
    headPs0 = Resource2
endif

[TextureOverrideRaiden2Head]
if 0
    headPs0 = Resource4
endif

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenBlend]
if $x > 10
\tvb1 = Resource1
else if $x >= 5
\tvb1 = Resource3
endif

[TextureOverrideRaidenHead]
if $x <= 0
\theadPs0 = Resource2
endif

[TextureOverrideRaiden2Head]
if 0
\theadPs0 = Resource4
endif

; --------------------------------------------"""]]
]

        tests = [test for ind, test in enumerate(tests) if keepCase(ind)]
        for test in tests:
            self.clearHashStates()
            iniTxt = test[0]
            expectedResourceCount = test[1]
            expectedIniTxt = test[2]

            self.writeIniTxt(iniTxt)
            self._iniFile.clear()

            self._iniFile.parse()
            resultFix = self._iniFile.fix()
            resultResources = self._iniFile.getGroupedResources()

            self.assertEqual(len(resultResources), expectedResourceCount)

            fixLen = len(resultFix)
            self.assertEqual(fixLen, len(expectedIniTxt))

            resultFix = list(resultFix.values())
            for i in range(fixLen):
                currentResultFix = resultFix[i]
                currentExpectedFix = expectedIniTxt[i]

                self.assertEqual(currentResultFix, currentExpectedFix)

    def _checkEditDifferentInisWithRemaps(self, keepCase):
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResGroupCollect(["OG", "Semi", "Full"],
                                                           {(0, "", "remapBlend"): {(0, "head", ""): "headVb1", (0, "body", ""): "bodyVb1", (0, "", "blend"): "vb1"},
                                                            (0, "", "remapNormalTex"): {(0, "head", ""): "headPs0"}},
                                                           {(0, "", "remapBlend"): {"OG": FRB.RemapBlendReplace((0, "OG", "remapBlend")),
                                                                                    "Semi": FRB.RemapBlendReplace((0, "Semi", "remapBlend")),
                                                                                    "Full": FRB.RemapBlendReplace((0, "Full", "remapBlend"))},
                                                            (0, "", "remapNormalTex"): {"OG": FRB.TexCreate((0, "OG", "remapNormalTex"), "NormalMap", FRB.TexCreator(512, 512)),
                                                                                        "Semi": FRB.TexCreate((0, "Semi", "remapNormalTex"), "NormalMap", FRB.TexCreator(512, 512)),
                                                                                        "Full": FRB.TexCreate((0, "Full", "remapNormalTex"), "NormalMap", FRB.TexCreator(512, 512))}},
                                                            {"OG": FRB.IniGroupedResBuilder(FRB.RemapIniGroupedResource, args = ["OGtestResGroup"]),
                                                             "Semi": FRB.IniGroupedResBuilder(FRB.RemapIniGroupedResource, args = ["SemitestResGroup"]),
                                                             "Full": FRB.IniGroupedResBuilder(FRB.RemapIniGroupedResource, args = ["FulltestResGroup"])},
                                                             trackKeys = True,
                                                             keysToTrack = {(0, "", "remapBlend"): {(0, "head", ""): {"hash"}, (0, "body", ""): {"hash"}, (0, "", "blend"): {"hash"}},
                                                                            (0, "", "remapNormalTex"): {(0, "head", ""): {"hash"}}},
                                                             remaps = {(0, "head", ""): {"Semi": (0, "Semi", "headGone", lambda name: name + "Semi"),
                                                                                         "Full": (0, "Full", "headGone", lambda name: name + "Full")},
                                                                       (0, "body", ""): {"Full": (0, "Full", "bodyGone", lambda name: name + "Full")},
                                                                       (0, "", "blend"): {"Full": (0, "Full", "blendGone", lambda name: name + "Full")}},
                                                             partPredicates = {(0, "", "remapBlend"): {(0, "head", ""): lambda iterData: iterData.colouring.getRanges(keysExists = {"hash": True}, keyFilters = {"hash": lambda ind, val: val == "head"}), 
                                                                                                       (0, "body", ""): lambda iterData: iterData.colouring.getRanges(keysExists = {"hash": True}, keyFilters = {"hash": lambda ind, val: val == "body"}), 
                                                                                                       (0, "", "blend"): lambda iterData: iterData.colouring.getRanges(keysExists = {"hash": True}, keyFilters = {"hash": lambda ind, val: val == "blend"})},
                                                                               (0, "", "remapNormalTex"): {(0, "head", ""): lambda iterData: iterData.colouring.getRanges(keysExists = {"hash": True}, keyFilters = {"hash": lambda ind, val: val == "head"})}},
                                                             resGroupTypesSameTopology = True,
                                                             id = 0)]
        
        tests = [
["""
[TextureOverrideRaidenHead]
ps-t0 = 1
ps-t2 = 2""", 0, ["""
[TextureOverrideRaidenHead]
ps-t0 = 1
ps-t2 = 2

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHeadSemi]
ps-t0 = 1
ps-t2 = 2

[TextureOverrideRaidenHeadFull]
ps-t0 = 1
ps-t2 = 2

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenHead]
headVb1 = Resource1

[Resource1]
filename = someBlend.buf
""", 0, ["""
[TextureOverrideRaidenHead]
headVb1 = Resource1

[Resource1]
filename = someBlend.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHeadSemi]
headVb1 = Resource1

[TextureOverrideRaidenHeadFull]
headVb1 = Resource1

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
vb1 = Resource1

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf
""", 0, ["""
[TextureOverrideRaidenBlend]
vb1 = Resource1

[TextureOverrideRaidenHead]
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHeadSemi]
headPs0 = Resource2

[TextureOverrideRaidenHeadFull]
headPs0 = Resource2

[TextureOverrideRaidenBlendFull]
vb1 = Resource1

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
hash = blend
vb1 = Resource1

[TextureOverrideRaidenHead]
hash = head
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf
""", 3, ["""
[TextureOverrideRaidenBlend]
hash = blend
vb1 = Resource1

[TextureOverrideRaidenHead]
hash = head
headPs0 = Resource2

[Resource1]
filename = someBlend.buf

[Resource2]
filename = somefile.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHeadSemi]
hash = head
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_0
endif

[TextureOverrideRaidenHeadFull]
hash = head
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_0
endif

[TextureOverrideRaidenBlendFull]
hash = blend
if 1
\tvb1 = Resource1RikaRemapBlend0_2_0_0
endif

[Resource1RikaRemapBlend0_0_0_0]
filename = someRikaRemapBlend_B8g.buf

[ResourceRikaNormalMapRemapTex0_0_1_0]
filename = RikaNormalMapRemapTex_Fz6.dds

[Resource1RikaRemapBlend0_1_0_0]
filename = someRikaRemapBlend_MQ5.buf

[ResourceRikaNormalMapRemapTex0_1_1_0]
filename = RikaNormalMapRemapTex_OOZ.dds

[Resource1RikaRemapBlend0_2_0_0]
filename = someRikaRemapBlend_LRT.buf

[ResourceRikaNormalMapRemapTex0_2_1_0]
filename = RikaNormalMapRemapTex_Mnb.dds

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
hash = blend
vb1 = Resource1
vb1 = Resource3

[TextureOverrideRaidenHead]
hash = head
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf
""", 12, ["""
[TextureOverrideRaidenBlend]
hash = blend
vb1 = Resource1
vb1 = Resource3

[TextureOverrideRaidenHead]
hash = head
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHeadSemi]
hash = head
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_0
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_1
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_2
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_3
endif

[TextureOverrideRaidenHeadFull]
hash = head
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_0
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_1
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_2
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_3
endif

[TextureOverrideRaidenBlendFull]
hash = blend
if 1
\tvb1 = Resource1RikaRemapBlend0_2_0_0
endif
if 1
\tvb1 = Resource1RikaRemapBlend0_2_0_1
endif
if 1
\tvb1 = Resource3RikaRemapBlend0_2_0_0
endif
if 1
\tvb1 = Resource3RikaRemapBlend0_2_0_1
endif

[Resource1RikaRemapBlend0_0_0_0]
key = 1
filename = someRikaRemapBlend_B8g.buf

[Resource3RikaRemapBlend0_0_0_0]
key = 3
filename = someRikaRemapBlend2_B8g.buf

[Resource1RikaRemapBlend0_0_0_1]
key = 1
filename = someRikaRemapBlend_HIj.buf

[Resource3RikaRemapBlend0_0_0_1]
key = 3
filename = someRikaRemapBlend2_HIj.buf

[ResourceRikaNormalMapRemapTex0_0_1_0]
filename = RikaNormalMapRemapTex_Fz6.dds

[ResourceRikaNormalMapRemapTex0_0_1_1]
filename = RikaNormalMapRemapTex_HHn.dds

[ResourceRikaNormalMapRemapTex0_0_1_2]
filename = RikaNormalMapRemapTex_If0.dds

[ResourceRikaNormalMapRemapTex0_0_1_3]
filename = RikaNormalMapRemapTex_G24.dds

[Resource1RikaRemapBlend0_1_0_0]
key = 1
filename = someRikaRemapBlend_MQ5.buf

[Resource3RikaRemapBlend0_1_0_0]
key = 3
filename = someRikaRemapBlend2_MQ5.buf

[Resource1RikaRemapBlend0_1_0_1]
key = 1
filename = someRikaRemapBlend_JmC.buf

[Resource3RikaRemapBlend0_1_0_1]
key = 3
filename = someRikaRemapBlend2_JmC.buf

[ResourceRikaNormalMapRemapTex0_1_1_0]
filename = RikaNormalMapRemapTex_OOZ.dds

[ResourceRikaNormalMapRemapTex0_1_1_1]
filename = RikaNormalMapRemapTex_FbM.dds

[ResourceRikaNormalMapRemapTex0_1_1_2]
filename = RikaNormalMapRemapTex_9c.dds

[ResourceRikaNormalMapRemapTex0_1_1_3]
filename = RikaNormalMapRemapTex_K6N.dds

[Resource1RikaRemapBlend0_2_0_0]
key = 1
filename = someRikaRemapBlend_LRT.buf

[Resource3RikaRemapBlend0_2_0_0]
key = 3
filename = someRikaRemapBlend2_LRT.buf

[Resource1RikaRemapBlend0_2_0_1]
key = 1
filename = someRikaRemapBlend_HWh.buf

[Resource3RikaRemapBlend0_2_0_1]
key = 3
filename = someRikaRemapBlend2_HWh.buf

[ResourceRikaNormalMapRemapTex0_2_1_0]
filename = RikaNormalMapRemapTex_Mnb.dds

[ResourceRikaNormalMapRemapTex0_2_1_1]
filename = RikaNormalMapRemapTex_N2i.dds

[ResourceRikaNormalMapRemapTex0_2_1_2]
filename = RikaNormalMapRemapTex_C+F.dds

[ResourceRikaNormalMapRemapTex0_2_1_3]
filename = RikaNormalMapRemapTex_MXX.dds

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
hash = blend
vb1 = Resource1
hash = poopoo
vb1 = Resource3

[TextureOverrideRaidenHead]
hash = peepee
hash = head
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf
""", 6, ["""
[TextureOverrideRaidenBlend]
hash = blend
vb1 = Resource1
hash = poopoo
vb1 = Resource3

[TextureOverrideRaidenHead]
hash = peepee
hash = head
headPs0 = Resource2
headPs0 = Resource4

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHeadSemi]
hash = peepee
hash = head
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_0
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_1
endif

[TextureOverrideRaidenHeadFull]
hash = peepee
hash = head
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_0
endif
if 1
\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_1
endif

[TextureOverrideRaidenBlendFull]
hash = blend
if 1
\tvb1 = Resource1RikaRemapBlend0_2_0_0
endif
if 1
\tvb1 = Resource1RikaRemapBlend0_2_0_1
endif
hash = poopoo
vb1 = Resource3

[Resource1RikaRemapBlend0_0_0_0]
key = 1
filename = someRikaRemapBlend_B8g.buf

[Resource1RikaRemapBlend0_0_0_1]
key = 1
filename = someRikaRemapBlend_HIj.buf

[ResourceRikaNormalMapRemapTex0_0_1_0]
filename = RikaNormalMapRemapTex_Fz6.dds

[ResourceRikaNormalMapRemapTex0_0_1_1]
filename = RikaNormalMapRemapTex_HHn.dds

[Resource1RikaRemapBlend0_1_0_0]
key = 1
filename = someRikaRemapBlend_MQ5.buf

[Resource1RikaRemapBlend0_1_0_1]
key = 1
filename = someRikaRemapBlend_JmC.buf

[ResourceRikaNormalMapRemapTex0_1_1_0]
filename = RikaNormalMapRemapTex_OOZ.dds

[ResourceRikaNormalMapRemapTex0_1_1_1]
filename = RikaNormalMapRemapTex_FbM.dds

[Resource1RikaRemapBlend0_2_0_0]
key = 1
filename = someRikaRemapBlend_LRT.buf

[Resource1RikaRemapBlend0_2_0_1]
key = 1
filename = someRikaRemapBlend_HWh.buf

[ResourceRikaNormalMapRemapTex0_2_1_0]
filename = RikaNormalMapRemapTex_Mnb.dds

[ResourceRikaNormalMapRemapTex0_2_1_1]
filename = RikaNormalMapRemapTex_N2i.dds

; --------------------------------------------"""]],

["""
[TextureOverrideRaidenBlend]
hash = blend
if $x > 10
    vb1 = Resource1
else if $x >= 5
    hash = peepee
    vb1 = Resource3
else
    vb1 = Resource5
endif
hash = bang

[TextureOverrideRaidenHead]
if $x <= 6
    headPs0 = Resource2
endif

[TextureOverrideRaiden2Head]
if $x == 8
    hash = boo
    headPs0 = Resource4
else
    hash = head
    run = TextureOverrideRaiden3Head
endif

[TextureOverrideRaiden3Head]
if $y == 8
    headPs0 = Resource6
endif

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

[Resource5]
key = 5
filename = someBlend3.buf

[Resource6]
key = 6
filename = somefile3.buf
""", 6, ["""
[TextureOverrideRaidenBlend]
hash = blend
if $x > 10
    vb1 = Resource1
else if $x >= 5
    hash = peepee
    vb1 = Resource3
else
    vb1 = Resource5
endif
hash = bang

[TextureOverrideRaidenHead]
if $x <= 6
    headPs0 = Resource2
endif

[TextureOverrideRaiden2Head]
if $x == 8
    hash = boo
    headPs0 = Resource4
else
    hash = head
    run = TextureOverrideRaiden3Head
endif

[TextureOverrideRaiden3Head]
if $y == 8
    headPs0 = Resource6
endif

[Resource1]
key = 1
filename = someBlend.buf

[Resource2]
key = 2
filename = somefile.buf

[Resource3]
key = 3
filename = someBlend2.buf

[Resource4]
key = 4
filename = somefile2.buf

[Resource5]
key = 5
filename = someBlend3.buf

[Resource6]
key = 6
filename = somefile3.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHeadSemi]
if $x <= 6
\theadPs0 = Resource2
endif

[TextureOverrideRaiden2HeadSemi]
if $x == 8
\thash = boo
\theadPs0 = Resource4
else
\thash = head
\trun = TextureOverrideRaiden3HeadSemi
endif

[TextureOverrideRaiden3HeadSemi]
if $y == 8
\tif $y == 8 && !($x <= 10)
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_0
\tendif
\tif $y == 8 && $x <= 10 && !($x >= 5)
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_1_1_1
\tendif
endif

[TextureOverrideRaidenHeadFull]
if $x <= 6
\theadPs0 = Resource2
endif

[TextureOverrideRaiden2HeadFull]
if $x == 8
\thash = boo
\theadPs0 = Resource4
else
\thash = head
\trun = TextureOverrideRaiden3HeadFull
endif

[TextureOverrideRaiden3HeadFull]
if $y == 8
\tif $y == 8 && !($x <= 10)
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_0
\tendif
\tif $y == 8 && $x <= 10 && !($x >= 5)
\t\theadPs0 = ResourceRikaNormalMapRemapTex0_2_1_1
\tendif
endif

[TextureOverrideRaidenBlendFull]
hash = blend
if $x > 10
\tif $y == 8 && !($x <= 10)
\t\tvb1 = Resource1RikaRemapBlend0_2_0_0
\tendif
else if $x >= 5
\thash = peepee
\tvb1 = Resource3
else
\tif $y == 8 && $x <= 10 && !($x >= 5)
\t\tvb1 = Resource5RikaRemapBlend0_2_0_0
\tendif
endif
hash = bang

[Resource1RikaRemapBlend0_0_0_0]
key = 1
filename = someRikaRemapBlend_B8g.buf

[Resource5RikaRemapBlend0_0_0_0]
key = 5
filename = someRikaRemapBlend3_B8g.buf

[ResourceRikaNormalMapRemapTex0_0_1_0]
filename = RikaNormalMapRemapTex_Fz6.dds

[ResourceRikaNormalMapRemapTex0_0_1_1]
filename = RikaNormalMapRemapTex_HHn.dds

[Resource1RikaRemapBlend0_1_0_0]
key = 1
filename = someRikaRemapBlend_MQ5.buf

[Resource5RikaRemapBlend0_1_0_0]
key = 5
filename = someRikaRemapBlend3_MQ5.buf

[ResourceRikaNormalMapRemapTex0_1_1_0]
filename = RikaNormalMapRemapTex_OOZ.dds

[ResourceRikaNormalMapRemapTex0_1_1_1]
filename = RikaNormalMapRemapTex_FbM.dds

[Resource1RikaRemapBlend0_2_0_0]
key = 1
filename = someRikaRemapBlend_LRT.buf

[Resource5RikaRemapBlend0_2_0_0]
key = 5
filename = someRikaRemapBlend3_LRT.buf

[ResourceRikaNormalMapRemapTex0_2_1_0]
filename = RikaNormalMapRemapTex_Mnb.dds

[ResourceRikaNormalMapRemapTex0_2_1_1]
filename = RikaNormalMapRemapTex_N2i.dds

; --------------------------------------------"""]]
]
        tests = [test for ind, test in enumerate(tests) if keepCase(ind)]
        sameTopology = [False, True]

        for fixSameTopology in sameTopology:
            for test in tests:
                self.clearHashStates()
                self._fixer.graphGroupEdits[0].resGroupTypesSameTopology = fixSameTopology

                iniTxt = test[0]
                expectedResourceCount = test[1]
                expectedIniTxt = test[2]

                self.writeIniTxt(iniTxt)
                self._iniFile.clear()

                self._iniFile.parse()
                resultFix = self._iniFile.fix()
                resultResources = self._iniFile.getGroupedResources()

                self.assertEqual(len(resultResources), expectedResourceCount)

                fixLen = len(resultFix)
                self.assertEqual(fixLen, len(expectedIniTxt))

                resultFix = list(resultFix.values())
                for i in range(fixLen):
                    currentResultFix = resultFix[i]
                    currentExpectedFix = expectedIniTxt[i]

                    self.assertEqual(currentResultFix, currentExpectedFix)