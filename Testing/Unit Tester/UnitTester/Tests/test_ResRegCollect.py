import sys
from ordered_set import OrderedSet

from .baseIniFileTest import BaseIniFileTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class ResRegCollectTest(BaseIniFileTest):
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

    def test_differentInis_blendResourcesCollected(self):
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))})]

        tests = [
                    [self._defaultIniTxt, 4, [
                    """
                    [Constants]
                    global persist $swapvar = 0
                    global persist $swapvarn = 0
                    global persist $swapmain = 0
                    global persist $swapoffice = 0
                    global persist $swapglasses = 0

                    [KeyVar]
                    condition = $active == 1
                    key = VK_DOWN
                    type = cycle
                    $swapvar = 0,1,2

                    [KeyIntoTheHole]
                    condition = $active == 1
                    key = VK_RIGHT
                    type = cycle
                    $swapvarn = 0,1

                    ; The top part is not really important, so I not going to finish
                    ;   typing all the key swaps... 😋
                    ;
                    ; The bottom part is what the fix actually cares about

                    [TextureOverrideRaidenShogunBlend]
                    run = CommandListRaidenShogunBlend
                    handling = skip
                    draw = 21916,0

                    [CommandListRaidenShogunBlend]
                    if $swapmain == 0
                        if $swapvar == 0 && $swapvarn == 0
                            vb1 = ResourceRaidenShogunBlend.0
                        else
                            vb1 = ResourceEiBlendsHerBlenderInsteadOfHerSmoothie
                        endif
                    else if $swapmain == 1
                        run = SubSubTextureOverride
                    endif

                    [SubSubTextureOverride]
                    if $swapoffice == 0 && $swapglasses == 0
                        vb1 = GIMINeedsResourcesToAllStartWithResource
                    endif

                    [ResourceRaidenShogunBlend.0]
                    type = Buffer
                    stride = 32
                    filename = ..\\..\\..\\../../../../../../2-BunnyRaidenShogun\\RaidenShogunBlend.buf

                    [ResourceEiBlendsHerBlenderInsteadOfHerSmoothie]
                    type = Buffer
                    stride = 32
                    if $swapmain == 1
                        filename = M:\\AnotherDrive\\CuteLittleEi.buf
                    else
                        run = RaidenPuppetCommandResource
                    endif

                    [GIMINeedsResourcesToAllStartWithResource]
                    type = Buffer
                    stride = 32
                    filename = ./../AAA/BBBB\\CCCCCC\\DDDDDRemapBlend.buf

                    [TextureOverrideRaidenShogunRemapBlend]
                    run = CommandListRaidenShogunRemapBlend
                    handling = skip
                    draw = 21916,0
                    [RaidenPuppetCommandResource]
                    type = Buffer
                    stride = 32
                    filename = ./Dont/Use\\If/Statements\\Or/SubCommands\\In/Resource\\Sections.buf

                    ; ------ some lines originally generated from the fix ---------

                    [ResourceEiBlendsHerRemapBlenderInsteadOfHerSmoothie]
                    ; she drank the smoothie

                    type = Buffer
                    stride = 32

                    if $swapmain == 1
                        filename = M:\\AnotherDrive\\CuteLittleEiRemapBlend.buf

                    else
                        run = RaidenPuppetCommandResourceRemapBlend
                    endif

                    [ResourceRaidenShogunRemapBlend.0]
                    type = Buffer
                    stride = 32

                    ; where does this go?
                    filename = ..\\..\\..\\..\\..\\..\\..\\..\\..\\2-BunnyRaidenShogun\\RaidenShogunRemapBlend.buf

                    [RaidenPuppetCommandResourceRemapBlend]
                    type = Buffer
                    stride = 32

                    # for some reason, GIMI does not work as what you expect for this case
                    filename = Dont\\Use\\If\\Statements\\Or\\SubCommands\\In\\Resource\\SectionsRemapBlend.buf

                    ; --------------------------------------------------------------


                    ; --------------- Raiden Boss Fix -----------------
                    ; Raiden boss fixed by NK#1321 if you used it for fix your raiden pls give credit for "Nhok0169"
                    ; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 and Albert Gold#2696 for support

                    [TextureOverrideRaidenShogunRemapBlend]
                    run = CommandListRaidenShogunRemapBlend
                    handling = skip
                    draw = 21916,0

                    [CommandListRaidenShogunRemapBlend]

                    # main swap
                    if $swapmain == 0

                        # some other subvariable swap
                        if $swapvar == 0 && $swapvarn == 0
                            vb1 = ResourceRaidenShogunRemapBlend.0

                        ; ruin the smoothie
                        else
                            vb1 = ResourceEiBlendsHerRemapBlenderInsteadOfHerSmoothie
                        endif

                    ; some boring swap
                    else if $swapmain == 1
                        run = SubSubTextureOverrideRemapBlend
                    endif

                    [SubSubTextureOverrideRemapBlend]
                    if $swapoffice == 0 && $swapglasses == 0
                        vb1 = ResourceGIMINeedsResourcesToAllStartWithResourceRemapBlend
                    endif


                    [GIMINeedsResourcesToAllStartWithResourceRemapBlend]
                    type = Buffer
                    stride = 32
                    filename = ..\\AAA\\BBBB\\CCCCCC\\DDDDDRemapRemapBlend.buf

                    [ResourceEiBlendsHerRemapBlenderInsteadOfHerSmoothie]
                    type = Buffer
                    stride = 32
                    if $swapmain == 1
                        filename = M:\\AnotherDrive\\CuteLittleEiRemapBlend.buf
                    else
                        run = RaidenPuppetCommandResourceRemapBlend
                    endif

                    [ResourceRaidenShogunRemapBlend.0]
                    type = Binaries
                    stride = 31
                    filename = ..\\..\\..\\..\\..\\..\\..\\..\\..\\2-BunnyRaidenShogun\\RaidenShogunRemapBlend.buf

                    [RaidenPuppetCommandResourceRemapBlend]
                    type = Buffer
                    stride = 32
                    filename = Dont\\Use\\If\\Statements\\Or\\SubCommands\\In\\Resource\\SectionsRemapBlend.buf


                    ; -------------------------------------------------

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenShogunBlend]
run = CommandListRaidenShogunBlend
handling = skip
draw = 21916,0

[CommandListRaidenShogunBlend]
if $swapmain == 0
\tif $swapvar == 0 && $swapvarn == 0
\t\tvb1 = ResourceRaidenShogunRikaRemapBlend.0
\telse
\t\tvb1 = ResourceEiBlendsHerRikaRemapBlenderInsteadOfHerSmoothie
\tendif
else if $swapmain == 1
\trun = SubSubTextureOverride
endif

[SubSubTextureOverride]
if $swapoffice == 0 && $swapglasses == 0
\tvb1 = ResourceGIMINeedsResourcesToAllStartWithResourceRikaRemapBlend
endif

[ResourceRaidenShogunRikaRemapBlend.0]
type = Buffer
stride = 32
filename = ..\\..\\..\\..\\..\\..\\..\\..\\..\\2-BunnyRaidenShogun\\RaidenShogunRikaRemapBlend.buf

[ResourceEiBlendsHerRikaRemapBlenderInsteadOfHerSmoothie]
type = Buffer
stride = 32
if $swapmain == 1
\tfilename = M:\\AnotherDrive\\CuteLittleEiRikaRemapBlend.buf
else
\trun = ResourceRaidenPuppetCommandResourceRikaRemapBlend
endif

[ResourceRaidenPuppetCommandResourceRikaRemapBlend]
type = Buffer
stride = 32
filename = .\\Dont\\Use\\If\\Statements\\Or\\SubCommands\\In\\Resource\\SectionsRikaRemapBlend.buf

[ResourceGIMINeedsResourcesToAllStartWithResourceRikaRemapBlend]
type = Buffer
stride = 32
filename = .\\..\\AAA\\BBBB\\CCCCCC\\DDDDDRemapRikaRemapBlend.buf

; --------------------------------------------"""
                    ]],
                    ["""
                     [boo]
                     tao = 1""", 0, []]
                 ]

        for test in tests:
            iniTxt = test[0]
            expectedResourceCount = test[1]
            expectedIniTxt = test[2]

            self.writeIniTxt(iniTxt)
            self._iniFile.clear()

            self._iniFile.parse()
            resultFix = self._iniFile.fix()

            resultResources = self._iniFile.getResources()

            self.assertEqual(len(resultResources), expectedResourceCount)

            fixLen = len(resultFix)
            self.assertEqual(fixLen, len(expectedIniTxt))

            resultFix = list(resultFix.values())
            for i in range(fixLen):
                currentResultFix = resultFix[i]
                currentExpectedFix = expectedIniTxt[i]

                self.assertEqual(currentResultFix, currentExpectedFix)

    def test_differentInis_blendSubTypeResourcesCollected(self):
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType1": FRB.RemapBlendReplace((0, "Life", "remapBlend"), resSubType = "JenovaLife"),
                                                                                     "blendType2": FRB.RemapBlendReplace((0, "Death", "remapBlend"), resSubType = "JenovaDeath"),
                                                                                     "blendType3": FRB.ResIdentity((0, "Birth", "remapBlend")),
                                                                                     "blendType4": FRB.ResIdentity((0, "Synthesis", "remapBlend"), createResModel = False)},
                                                         remaps = {(0, "", "blend"): {"blendType1": (0, "Life", "blend", lambda name: name + "Life"),
                                                                                      "blendType2": (0, "Death", "blend", lambda name: name + "Death"),
                                                                                      "blendType3": (0, "", "blend")}})]

        tests = [
                    [self._defaultIniTxt, 12, [
                    """
                    [Constants]
                    global persist $swapvar = 0
                    global persist $swapvarn = 0
                    global persist $swapmain = 0
                    global persist $swapoffice = 0
                    global persist $swapglasses = 0

                    [KeyVar]
                    condition = $active == 1
                    key = VK_DOWN
                    type = cycle
                    $swapvar = 0,1,2

                    [KeyIntoTheHole]
                    condition = $active == 1
                    key = VK_RIGHT
                    type = cycle
                    $swapvarn = 0,1

                    ; The top part is not really important, so I not going to finish
                    ;   typing all the key swaps... 😋
                    ;
                    ; The bottom part is what the fix actually cares about

                    [TextureOverrideRaidenShogunBlend]
                    run = CommandListRaidenShogunBlend
                    handling = skip
                    draw = 21916,0

                    [CommandListRaidenShogunBlend]
                    if $swapmain == 0
                        if $swapvar == 0 && $swapvarn == 0
                            vb1 = ResourceRaidenShogunBlend.0
                        else
                            vb1 = ResourceEiBlendsHerBlenderInsteadOfHerSmoothie
                        endif
                    else if $swapmain == 1
                        run = SubSubTextureOverride
                    endif

                    [SubSubTextureOverride]
                    if $swapoffice == 0 && $swapglasses == 0
                        vb1 = GIMINeedsResourcesToAllStartWithResource
                    endif

                    [ResourceRaidenShogunBlend.0]
                    type = Buffer
                    stride = 32
                    filename = ..\\..\\..\\../../../../../../2-BunnyRaidenShogun\\RaidenShogunBlend.buf

                    [ResourceEiBlendsHerBlenderInsteadOfHerSmoothie]
                    type = Buffer
                    stride = 32
                    if $swapmain == 1
                        filename = M:\\AnotherDrive\\CuteLittleEi.buf
                    else
                        run = RaidenPuppetCommandResource
                    endif

                    [GIMINeedsResourcesToAllStartWithResource]
                    type = Buffer
                    stride = 32
                    filename = ./../AAA/BBBB\\CCCCCC\\DDDDDRemapBlend.buf

                    [TextureOverrideRaidenShogunRemapBlend]
                    run = CommandListRaidenShogunRemapBlend
                    handling = skip
                    draw = 21916,0
                    [RaidenPuppetCommandResource]
                    type = Buffer
                    stride = 32
                    filename = ./Dont/Use\\If/Statements\\Or/SubCommands\\In/Resource\\Sections.buf

                    ; ------ some lines originally generated from the fix ---------

                    [ResourceEiBlendsHerRemapBlenderInsteadOfHerSmoothie]
                    ; she drank the smoothie

                    type = Buffer
                    stride = 32

                    if $swapmain == 1
                        filename = M:\\AnotherDrive\\CuteLittleEiRemapBlend.buf

                    else
                        run = RaidenPuppetCommandResourceRemapBlend
                    endif

                    [ResourceRaidenShogunRemapBlend.0]
                    type = Buffer
                    stride = 32

                    ; where does this go?
                    filename = ..\\..\\..\\..\\..\\..\\..\\..\\..\\2-BunnyRaidenShogun\\RaidenShogunRemapBlend.buf

                    [RaidenPuppetCommandResourceRemapBlend]
                    type = Buffer
                    stride = 32

                    # for some reason, GIMI does not work as what you expect for this case
                    filename = Dont\\Use\\If\\Statements\\Or\\SubCommands\\In\\Resource\\SectionsRemapBlend.buf

                    ; --------------------------------------------------------------


                    ; --------------- Raiden Boss Fix -----------------
                    ; Raiden boss fixed by NK#1321 if you used it for fix your raiden pls give credit for "Nhok0169"
                    ; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 and Albert Gold#2696 for support

                    [TextureOverrideRaidenShogunRemapBlend]
                    run = CommandListRaidenShogunRemapBlend
                    handling = skip
                    draw = 21916,0

                    [CommandListRaidenShogunRemapBlend]

                    # main swap
                    if $swapmain == 0

                        # some other subvariable swap
                        if $swapvar == 0 && $swapvarn == 0
                            vb1 = ResourceRaidenShogunRemapBlend.0

                        ; ruin the smoothie
                        else
                            vb1 = ResourceEiBlendsHerRemapBlenderInsteadOfHerSmoothie
                        endif

                    ; some boring swap
                    else if $swapmain == 1
                        run = SubSubTextureOverrideRemapBlend
                    endif

                    [SubSubTextureOverrideRemapBlend]
                    if $swapoffice == 0 && $swapglasses == 0
                        vb1 = ResourceGIMINeedsResourcesToAllStartWithResourceRemapBlend
                    endif


                    [GIMINeedsResourcesToAllStartWithResourceRemapBlend]
                    type = Buffer
                    stride = 32
                    filename = ..\\AAA\\BBBB\\CCCCCC\\DDDDDRemapRemapBlend.buf

                    [ResourceEiBlendsHerRemapBlenderInsteadOfHerSmoothie]
                    type = Buffer
                    stride = 32
                    if $swapmain == 1
                        filename = M:\\AnotherDrive\\CuteLittleEiRemapBlend.buf
                    else
                        run = RaidenPuppetCommandResourceRemapBlend
                    endif

                    [ResourceRaidenShogunRemapBlend.0]
                    type = Binaries
                    stride = 31
                    filename = ..\\..\\..\\..\\..\\..\\..\\..\\..\\2-BunnyRaidenShogun\\RaidenShogunRemapBlend.buf

                    [RaidenPuppetCommandResourceRemapBlend]
                    type = Buffer
                    stride = 32
                    filename = Dont\\Use\\If\\Statements\\Or\\SubCommands\\In\\Resource\\SectionsRemapBlend.buf


                    ; -------------------------------------------------

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenShogunBlendLife]
run = CommandListRaidenShogunBlendLife
handling = skip
draw = 21916,0

[CommandListRaidenShogunBlendLife]
if $swapmain == 0
\tif $swapvar == 0 && $swapvarn == 0
\t\tvb1 = ResourceRaidenShogunRikaJenovaLifeRemapBlend.0
\telse
\t\tvb1 = ResourceEiBlendsHerRikaJenovaLifeRemapBlenderInsteadOfHerSmoothie
\tendif
else if $swapmain == 1
\trun = SubSubTextureOverrideLife
endif

[SubSubTextureOverrideLife]
if $swapoffice == 0 && $swapglasses == 0
\tvb1 = ResourceGIMINeedsResourcesToAllStartWithResourceRikaJenovaLifeRemapBlend
endif

[TextureOverrideRaidenShogunBlendDeath]
run = CommandListRaidenShogunBlendDeath
handling = skip
draw = 21916,0

[CommandListRaidenShogunBlendDeath]
if $swapmain == 0
\tif $swapvar == 0 && $swapvarn == 0
\t\tvb1 = ResourceRaidenShogunRikaJenovaDeathRemapBlend.0
\telse
\t\tvb1 = ResourceEiBlendsHerRikaJenovaDeathRemapBlenderInsteadOfHerSmoothie
\tendif
else if $swapmain == 1
\trun = SubSubTextureOverrideDeath
endif

[SubSubTextureOverrideDeath]
if $swapoffice == 0 && $swapglasses == 0
\tvb1 = ResourceGIMINeedsResourcesToAllStartWithResourceRikaJenovaDeathRemapBlend
endif

[TextureOverrideRaidenShogunBlend]
run = CommandListRaidenShogunBlend
handling = skip
draw = 21916,0

[CommandListRaidenShogunBlend]
if $swapmain == 0
\tif $swapvar == 0 && $swapvarn == 0
\t\tvb1 = ResourceRaidenShogunBlend.0
\telse
\t\tvb1 = ResourceEiBlendsHerBlenderInsteadOfHerSmoothie
\tendif
else if $swapmain == 1
\trun = SubSubTextureOverride
endif

[SubSubTextureOverride]
if $swapoffice == 0 && $swapglasses == 0
\tvb1 = GIMINeedsResourcesToAllStartWithResource
endif

[ResourceRaidenShogunRikaJenovaLifeRemapBlend.0]
type = Buffer
stride = 32
filename = ..\\..\\..\\..\\..\\..\\..\\..\\..\\2-BunnyRaidenShogun\\RaidenShogunRikaJenovaLifeRemapBlend.buf

[ResourceEiBlendsHerRikaJenovaLifeRemapBlenderInsteadOfHerSmoothie]
type = Buffer
stride = 32
if $swapmain == 1
\tfilename = M:\\AnotherDrive\\CuteLittleEiRikaJenovaLifeRemapBlend.buf
else
\trun = ResourceRaidenPuppetCommandResourceRikaJenovaLifeRemapBlend
endif

[ResourceRaidenPuppetCommandResourceRikaJenovaLifeRemapBlend]
type = Buffer
stride = 32
filename = .\\Dont\\Use\\If\\Statements\\Or\\SubCommands\\In\\Resource\\SectionsRikaJenovaLifeRemapBlend.buf

[ResourceGIMINeedsResourcesToAllStartWithResourceRikaJenovaLifeRemapBlend]
type = Buffer
stride = 32
filename = .\\..\\AAA\\BBBB\\CCCCCC\\DDDDDRemapRikaJenovaLifeRemapBlend.buf

[ResourceRaidenShogunRikaJenovaDeathRemapBlend.0]
type = Buffer
stride = 32
filename = ..\\..\\..\\..\\..\\..\\..\\..\\..\\2-BunnyRaidenShogun\\RaidenShogunRikaJenovaDeathRemapBlend.buf

[ResourceEiBlendsHerRikaJenovaDeathRemapBlenderInsteadOfHerSmoothie]
type = Buffer
stride = 32
if $swapmain == 1
\tfilename = M:\\AnotherDrive\\CuteLittleEiRikaJenovaDeathRemapBlend.buf
else
\trun = ResourceRaidenPuppetCommandResourceRikaJenovaDeathRemapBlend
endif

[ResourceRaidenPuppetCommandResourceRikaJenovaDeathRemapBlend]
type = Buffer
stride = 32
filename = .\\Dont\\Use\\If\\Statements\\Or\\SubCommands\\In\\Resource\\SectionsRikaJenovaDeathRemapBlend.buf

[ResourceGIMINeedsResourcesToAllStartWithResourceRikaJenovaDeathRemapBlend]
type = Buffer
stride = 32
filename = .\\..\\AAA\\BBBB\\CCCCCC\\DDDDDRemapRikaJenovaDeathRemapBlend.buf

[ResourceRaidenShogunBlend.0]
type = Buffer
stride = 32
filename = ..\\..\\..\\../../../../../../2-BunnyRaidenShogun\\RaidenShogunBlend.buf

[ResourceEiBlendsHerBlenderInsteadOfHerSmoothie]
type = Buffer
stride = 32
if $swapmain == 1
\tfilename = M:\\AnotherDrive\\CuteLittleEi.buf
else
\trun = RaidenPuppetCommandResource
endif

[RaidenPuppetCommandResource]
type = Buffer
stride = 32
filename = ./Dont/Use\\If/Statements\\Or/SubCommands\\In/Resource\\Sections.buf

[GIMINeedsResourcesToAllStartWithResource]
type = Buffer
stride = 32
filename = ./../AAA/BBBB\\CCCCCC\\DDDDDRemapBlend.buf

; --------------------------------------------"""
                    ]],
                    ["""
                     [boo]
                     tao = 1""", 0, []]
                 ]

        for test in tests:
            iniTxt = test[0]
            expectedResourceCount = test[1]
            expectedIniTxt = test[2]

            self.writeIniTxt(iniTxt)
            self._iniFile.clear()

            self._iniFile.parse()
            resultFix = self._iniFile.fix()

            resultResources = self._iniFile.getResources()
            self.assertEqual(len(resultResources), expectedResourceCount)

            fixLen = len(resultFix)
            self.assertEqual(fixLen, len(expectedIniTxt))

            resultFix = list(resultFix.values())

            for i in range(fixLen):
                currentResultFix = resultFix[i]
                currentExpectedFix = expectedIniTxt[i]

                self.assertEqual(currentResultFix, currentExpectedFix)

    def test_differentInis_filteredBlendResourcesCollected(self):
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType1": FRB.RemapBlendReplace((0, "", "remapBlend"))},
                                                         partPredicates = {(0, "", "blend"): lambda iterData: iterData.colouring.getRanges(keyFilters = {"hash": lambda ind, val: val == "poopoo"})},
                                                         trackKeys = True, keysToTrack = {(0, "", "blend"): {"hash"}})]

        tests = [
                    ["""
[TextureOverrideRaiden1Blend]
hash = poopoo
vb1 = ResourceRaidenBingo1

[TextureOverrideRaiden2Blend]
hash = apple
vb1 = ResourceRaidenBlend2
if $x == 1
    hash = baby
    vb1 = ResourceRaidenBlend3
    if $y == 2
        vb1 = ResourceRaidenBingo2
        hash = poopoo
        vb1 = ResourceRaidenBingo3
    else
        hash = cat
        vb1 = ResourceRaidenBlend4
    endif
else
    hash = poopoo
    vb1 = ResourceRaidenBingo2
endif

[TextureOverrideRaiden3Blend]
hash = doggy

[ResourceRaidenBingo1]
filename = file1.buf

[ResourceRaidenBingo2]
filename = file2.buf

[ResourceRaidenBingo3]
filename = file3.buf

[ResourceRaidenBlend2]
filename = afile1.buf

[ResourceRaidenBlend3]
filename = afile2.buf

[ResourceRaidenBlend4]
filename = afile3.buf
""", 3, ["""
[TextureOverrideRaiden1Blend]
hash = poopoo
vb1 = ResourceRaidenBingo1

[TextureOverrideRaiden2Blend]
hash = apple
vb1 = ResourceRaidenBlend2
if $x == 1
    hash = baby
    vb1 = ResourceRaidenBlend3
    if $y == 2
        vb1 = ResourceRaidenBingo2
        hash = poopoo
        vb1 = ResourceRaidenBingo3
    else
        hash = cat
        vb1 = ResourceRaidenBlend4
    endif
else
    hash = poopoo
    vb1 = ResourceRaidenBingo2
endif

[TextureOverrideRaiden3Blend]
hash = doggy

[ResourceRaidenBingo1]
filename = file1.buf

[ResourceRaidenBingo2]
filename = file2.buf

[ResourceRaidenBingo3]
filename = file3.buf

[ResourceRaidenBlend2]
filename = afile1.buf

[ResourceRaidenBlend3]
filename = afile2.buf

[ResourceRaidenBlend4]
filename = afile3.buf

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaiden1Blend]
hash = poopoo
vb1 = ResourceRaidenBingo1RikaRemapBlend

[TextureOverrideRaiden2Blend]
hash = apple
vb1 = ResourceRaidenBlend2
if $x == 1
\thash = baby
\tvb1 = ResourceRaidenBlend3
\tif $y == 2
\t\tvb1 = ResourceRaidenBingo2
\t\thash = poopoo
\t\tvb1 = ResourceRaidenBingo3RikaRemapBlend
\telse
\t\thash = cat
\t\tvb1 = ResourceRaidenBlend4
\tendif
else
\thash = poopoo
\tvb1 = ResourceRaidenBingo2RikaRemapBlend
endif

[TextureOverrideRaiden3Blend]
hash = doggy

[ResourceRaidenBingo1RikaRemapBlend]
filename = file1RikaRemapBlend.buf

[ResourceRaidenBingo3RikaRemapBlend]
filename = file3RikaRemapBlend.buf

[ResourceRaidenBingo2RikaRemapBlend]
filename = file2RikaRemapBlend.buf

; --------------------------------------------"""]]
                 ]

        for test in tests:
            iniTxt = test[0]
            expectedResourceCount = test[1]
            expectedIniTxt = test[2]

            self.writeIniTxt(iniTxt)
            self._iniFile.clear()

            self._iniFile.parse()
            resultFix = self._iniFile.fix()
            resultResources = self._iniFile.getResources()

            self.assertEqual(len(resultResources), expectedResourceCount)

            fixLen = len(resultFix)
            self.assertEqual(fixLen, len(expectedIniTxt))

            resultFix = list(resultFix.values())
            for i in range(fixLen):
                currentResultFix = resultFix[i]
                currentExpectedFix = expectedIniTxt[i]

                self.assertEqual(currentResultFix, currentExpectedFix)
            

    def test_differentInis_textureCreateCollected(self):
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResRegCollect({(0, "head", ""): "ps-t0", (0, "body", ""): "ps-t1"}, {"texType": FRB.TexCreate((0, "", "remapNormalTex"), "NormalMap", FRB.TexCreator(512, 512))})]

        tests = [
                    ["""
[TextureOverrideRaidenHead]
hash = 1bc3490d
;hash = 231723d2
match_first_index = 0
ib = ResourceBarbaraHeadIB
ps-t0 = ResourceBarbaraHeadDiffuse
ps-t1 = ResourceBarbaraHeadLightMap
ps-t2 = ResourceBarbaraHeadMetalMap
ps-t3 = ResourceBarbaraHeadShadowRamp

[SubSubBody]
ib = null
ps-t1 = ResourceBarbaraBodyLightMap3
run = NonExistentFunc

[SubBody]
if $x == 2
    ps-t1 = ResourceBarbaraBodyLightMap2
else if $x == 3
    run = SubSubBody
else
    ib = null
endif

[TextureOverrideRaidenBody]
hash = 1bc3490d
;hash = 231723d2
match_first_index = 12015

if $v == 1
    ib = ResourceBarbaraBodyIB
    ps-t0 = ResourceBarbaraBodyDiffuse
    ps-t1 = ResourceBarbaraBodyLightMap
    ps-t2 = ResourceBarbaraBodyMetalMap
    ps-t3 = ResourceBarbaraBodyShadowRamp
else
    run = SubBody
endif

[TextureOverrideRaidenDress]
hash = 1bc3490d
;hash = 231723d2
match_first_index = 46248
ib = ResourceBarbaraDressIB
ps-t0 = ResourceBarbaraDressDiffuse
ps-t1 = ResourceBarbaraDressLightMap
ps-t2 = ResourceBarbaraDressMetalMap
ps-t3 = ResourceBarbaraDressShadowRamp

[ResourceBarbaraHeadDiffuse]
filename = BarbaraHeadDiffuse.dds
filename = BarbaraHeadDiffuse2.dds
run = SubResource

[SubResource]
filename = BarbaraHeadDiffuse3.dds

[ResourceBarbaraBodyLightMap]
filename = BarbaraBodyLightMap.dds

[ResourceBarbaraBodyLightMap2]
filename = BarbaraBodyLightMap2.dds

[ResourceBarbaraBodyLightMap3]
filename = BarbaraBodyLightMap3.dds""", 1, [
"""
[TextureOverrideRaidenHead]
hash = 1bc3490d
;hash = 231723d2
match_first_index = 0
ib = ResourceBarbaraHeadIB
ps-t0 = ResourceBarbaraHeadDiffuse
ps-t1 = ResourceBarbaraHeadLightMap
ps-t2 = ResourceBarbaraHeadMetalMap
ps-t3 = ResourceBarbaraHeadShadowRamp

[SubSubBody]
ib = null
ps-t1 = ResourceBarbaraBodyLightMap3
run = NonExistentFunc

[SubBody]
if $x == 2
    ps-t1 = ResourceBarbaraBodyLightMap2
else if $x == 3
    run = SubSubBody
else
    ib = null
endif

[TextureOverrideRaidenBody]
hash = 1bc3490d
;hash = 231723d2
match_first_index = 12015

if $v == 1
    ib = ResourceBarbaraBodyIB
    ps-t0 = ResourceBarbaraBodyDiffuse
    ps-t1 = ResourceBarbaraBodyLightMap
    ps-t2 = ResourceBarbaraBodyMetalMap
    ps-t3 = ResourceBarbaraBodyShadowRamp
else
    run = SubBody
endif

[TextureOverrideRaidenDress]
hash = 1bc3490d
;hash = 231723d2
match_first_index = 46248
ib = ResourceBarbaraDressIB
ps-t0 = ResourceBarbaraDressDiffuse
ps-t1 = ResourceBarbaraDressLightMap
ps-t2 = ResourceBarbaraDressMetalMap
ps-t3 = ResourceBarbaraDressShadowRamp

[ResourceBarbaraHeadDiffuse]
filename = BarbaraHeadDiffuse.dds
filename = BarbaraHeadDiffuse2.dds
run = SubResource

[SubResource]
filename = BarbaraHeadDiffuse3.dds

[ResourceBarbaraBodyLightMap]
filename = BarbaraBodyLightMap.dds

[ResourceBarbaraBodyLightMap2]
filename = BarbaraBodyLightMap2.dds

[ResourceBarbaraBodyLightMap3]
filename = BarbaraBodyLightMap3.dds

; --------------- Raiden Remap ---------------
; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"
; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support

[TextureOverrideRaidenHead]
hash = 1bc3490d
match_first_index = 0
ib = ResourceBarbaraHeadIB
ps-t0 = ResourceRikaNormalMapRemapTex
ps-t1 = ResourceBarbaraHeadLightMap
ps-t2 = ResourceBarbaraHeadMetalMap
ps-t3 = ResourceBarbaraHeadShadowRamp

[TextureOverrideRaidenBody]
hash = 1bc3490d
match_first_index = 12015
if $v == 1
\tib = ResourceBarbaraBodyIB
\tps-t0 = ResourceBarbaraBodyDiffuse
\tps-t1 = ResourceRikaNormalMapRemapTex
\tps-t2 = ResourceBarbaraBodyMetalMap
\tps-t3 = ResourceBarbaraBodyShadowRamp
else
\trun = SubBody
endif

[SubBody]
if $x == 2
\tps-t1 = ResourceRikaNormalMapRemapTex
else if $x == 3
\trun = SubSubBody
else
\tib = null
endif

[SubSubBody]
ib = null
ps-t1 = ResourceRikaNormalMapRemapTex
run = NonExistentFunc

[ResourceRikaNormalMapRemapTex]
filename = RikaNormalMapRemapTex.dds

; --------------------------------------------"""
]]
                 ]

        for test in tests:
            iniTxt = test[0]
            expectedResourceCount = test[1]
            expectedIniTxt = test[2]

            self.writeIniTxt(iniTxt)
            self._iniFile.clear()

            self._iniFile.parse()
            resultFix = self._iniFile.fix()
            resultResources = self._iniFile.getResources()

            self.assertEqual(len(resultResources), expectedResourceCount)

            fixLen = len(resultFix)
            self.assertEqual(fixLen, len(expectedIniTxt))

            resultFix = list(resultFix.values())
            for i in range(fixLen):
                currentResultFix = resultFix[i]
                currentExpectedFix = expectedIniTxt[i]

                self.assertEqual(currentResultFix, currentExpectedFix)

    # ===================================================================


    def test_severalRegisters_oneEditBuildsEveryResource(self):
        # one graph, two registers, one edit: srcRegs takes a list, and the edit builds every
        # resource it collects -- two collects sharing it would leave the second one's references
        # pointing at names nothing declares
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResRegCollect({(0, "", "blend"): ["vb1", "vb2"]}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))})]

        iniTxt = """
[TextureOverrideRaidenShogunBlend]
vb1 = ResourceRaidenShogunBlend
vb2 = ResourceRaidenShogunBlendAlt
handling = skip
draw = 21916,0

[ResourceRaidenShogunBlend]
type = Buffer
stride = 32
filename = RaidenShogunBlend.buf

[ResourceRaidenShogunBlendAlt]
type = Buffer
stride = 32
filename = RaidenShogunBlendAlt.buf"""

        self.writeIniTxt(iniTxt)
        self._iniFile.clear()
        self._iniFile.parse()
        resultFix = list(self._iniFile.fix().values())

        self.assertEqual(len(self._iniFile.getResources()), 2)
        self.assertEqual(len(resultFix), 1)
        self.assertEqual(resultFix[0], '\n[TextureOverrideRaidenShogunBlend]\nvb1 = ResourceRaidenShogunBlend\nvb2 = ResourceRaidenShogunBlendAlt\nhandling = skip\ndraw = 21916,0\n\n[ResourceRaidenShogunBlend]\ntype = Buffer\nstride = 32\nfilename = RaidenShogunBlend.buf\n\n[ResourceRaidenShogunBlendAlt]\ntype = Buffer\nstride = 32\nfilename = RaidenShogunBlendAlt.buf\n\n; --------------- Raiden Remap ---------------\n; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"\n; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support\n\n[TextureOverrideRaidenShogunBlend]\nvb1 = ResourceRaidenShogunRikaRemapBlend\nvb2 = ResourceRaidenShogunRikaRemapBlendAlt\nhandling = skip\ndraw = 21916,0\n\n[ResourceRaidenShogunRikaRemapBlend]\ntype = Buffer\nstride = 32\nfilename = RaidenShogunRikaRemapBlend.buf\n\n[ResourceRaidenShogunRikaRemapBlendAlt]\ntype = Buffer\nstride = 32\nfilename = RaidenShogunRikaRemapBlendAlt.buf\n\n; --------------------------------------------')


    def test_registerTest_collectsEveryRegisterItAccepts(self):
        # a test of the register's name in place of the names: every register of the graph it accepts is
        # collected (here every `vb`), and one it rejects (`ib`) is not
        self.create()
        self._fixer.graphGroupEdits = [FRB.ResRegCollect({(0, "", "blend"): lambda reg: reg.startswith("vb")},
                                                         {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))})]

        iniTxt = """
[TextureOverrideRaidenShogunBlend]
vb1 = ResourceRaidenShogunBlend
vb2 = ResourceRaidenShogunBlendAlt
ib = ResourceRaidenShogunIB
handling = skip
draw = 21916,0

[ResourceRaidenShogunBlend]
type = Buffer
stride = 32
filename = RaidenShogunBlend.buf

[ResourceRaidenShogunBlendAlt]
type = Buffer
stride = 32
filename = RaidenShogunBlendAlt.buf

[ResourceRaidenShogunIB]
type = Buffer
format = DXGI_FORMAT_R32_UINT
filename = RaidenShogunIB.ib"""

        self.writeIniTxt(iniTxt)
        self._iniFile.clear()
        self._iniFile.parse()
        resultFix = list(self._iniFile.fix().values())

        self.assertEqual(len(self._iniFile.getResources()), 2)
        self.assertEqual(len(resultFix), 1)
        self.assertIn("vb1 = ResourceRaidenShogunRikaRemapBlend\n", resultFix[0])
        self.assertIn("vb2 = ResourceRaidenShogunRikaRemapBlendAlt\n", resultFix[0])
        self.assertIn("ib = ResourceRaidenShogunIB\n", resultFix[0])

    def test_resourceInAGraph_isBuilt(self):
        # a resource the .ini does not declare but a graph of the fix does (a download the fix adds):
        # the edit builds its copy from the graph's section rather than repointing the reference at a
        # name nothing declares
        self.create()
        resource = FRB.IfTemplate([FRB.IfContentPart({"type": [(0, "Buffer")], "stride": [(1, "32")], "filename": [(2, "FixBlend.buf")]}, 0)],
                                  name = "ResourceFixBlend")
        self._fixer.graphGroupEdits = [FRB.GraphCreate((0, "", "fixResources"), FRB.IniSectionGraph({"ResourceFixBlend": resource}, ["ResourceFixBlend"])),
                                       FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))})]

        iniTxt = """
[TextureOverrideRaidenShogunBlend]
vb1 = ResourceFixBlend
handling = skip
draw = 21916,0"""

        self.writeIniTxt(iniTxt)
        self._iniFile.clear()
        self._iniFile.parse()
        resultFix = list(self._iniFile.fix().values())

        self.assertEqual(len(self._iniFile.getResources()), 1)
        self.assertEqual(len(resultFix), 1)
        self.assertEqual(resultFix[0], '\n[TextureOverrideRaidenShogunBlend]\nvb1 = ResourceFixBlend\nhandling = skip\ndraw = 21916,0\n\n; --------------- Raiden Remap ---------------\n; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for "Albert Gold#2696" and "Nhok0169"\n; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support\n\n[TextureOverrideRaidenShogunBlend]\nvb1 = ResourceFixRikaRemapBlend\nhandling = skip\ndraw = 21916,0\n\n[ResourceFixBlend]\ntype = Buffer\nstride = 32\nfilename = FixBlend.buf\n\n[ResourceFixRikaRemapBlend]\ntype = Buffer\nstride = 32\nfilename = FixRikaRemapBlend.buf\n\n; --------------------------------------------')


    # ====================== everyGroup =================================

    _everyGroupIniTxt = """
[TextureOverrideRaidenShogunBlend]
vb1 = ResourceRaidenShogunBlend
handling = skip
draw = 21916,0

[ResourceRaidenShogunBlend]
type = Buffer
stride = 32
filename = RaidenShogunBlend.buf"""

    def _fixWithCopy(self, collect):
        # group 1 is a copy of group 0's blend graph, made by an edit before the collect -- renamed, since a
        # copy that only repeats group 0 is not written
        self.create()
        self._fixer.graphGroupEdits = [FRB.GraphGroupRemap(remap = {(0, "", "blend"): [(0, "", "blend"), (1, "", "blend", lambda name: name + "Copy")]}), collect]

        self.writeIniTxt(self._everyGroupIniTxt)
        self._iniFile.clear()
        self._iniFile.parse()
        return list(self._iniFile.fix().values())

    @classmethod
    def _fixBlock(cls, txt):
        # the fix's own block, without the mod's text it follows
        return txt[txt.find("; --------------- Raiden Remap"):]

    def test_everyGroup_off_collectsOnlyInTheNamedGroup(self):
        # the control: a collect on group 0 leaves the copy in group 1 alone
        collect = FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))})
        resultFix = self._fixWithCopy(collect)

        self.assertEqual(len(resultFix), 2)
        self.assertIn("vb1 = ResourceRaidenShogunRikaRemapBlend\n", self._fixBlock(resultFix[0]))
        self.assertIn("vb1 = ResourceRaidenShogunBlend\n", self._fixBlock(resultFix[1]))
        self.assertNotIn("RikaRemapBlend", self._fixBlock(resultFix[1]))

    def test_everyGroup_collectsInEveryGroup_andBuildsOnce(self):
        # configured on group 0, the collect runs in every group holding the graph, and builds the
        # resource once for both
        collect = FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))},
                                    everyGroup = True)
        resultFix = self._fixWithCopy(collect)

        self.assertEqual(len(resultFix), 2)
        for txt in resultFix:
            self.assertIn("vb1 = ResourceRaidenShogunRikaRemapBlend\n", self._fixBlock(txt))
            self.assertNotIn("vb1 = ResourceRaidenShogunBlend\n", self._fixBlock(txt))
        self.assertEqual(len(self._iniFile.getResources()), 1)

    def test_everyGroup_leavesTheSettingsAsConfigured(self):
        # the per-group copies are made for one edit only
        srcRegs = {(0, "", "blend"): "vb1"}
        collect = FRB.ResRegCollect(dict(srcRegs), {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))}, everyGroup = True)
        self._fixWithCopy(collect)

        self.assertTrue(collect.everyGroup)
        self.assertEqual(collect.srcRegs, srcRegs)

        # ...and a second fix gives the same output
        first = self._fixWithCopy(collect)
        second = self._fixWithCopy(collect)
        self.assertEqual(first, second)

    def test_everyGroup_remapTargetStaysInItsSourcesGroup(self):
        # a subtype remap configured within group 0 is a remap within each group: each group gets its
        # own remapped copy, pointing at the subtype's resource, built once
        collect = FRB.ResRegCollect({(0, "", "blend"): "vb1"},
                                    {"blendType1": FRB.RemapBlendReplace((0, "Life", "remapBlend"), resSubType = "JenovaLife")},
                                    remaps = {(0, "", "blend"): {"blendType1": (0, "Life", "blend", lambda name: name + "Life")}},
                                    everyGroup = True)
        resultFix = self._fixWithCopy(collect)

        self.assertEqual(len(resultFix), 2)
        group0, group1 = self._fixBlock(resultFix[0]), self._fixBlock(resultFix[1])
        self.assertEqual(group0.count("[TextureOverrideRaidenShogunBlendRikaRemapFixLife]\n"), 1)
        self.assertEqual(group1.count("[TextureOverrideRaidenShogunBlendCopyLife]\n"), 1)
        self.assertNotIn("CopyLife]", group0)
        self.assertNotIn("RikaRemapFixLife]", group1)
        for txt in (group0, group1):
            self.assertEqual(txt.count("vb1 = ResourceRaidenShogunRikaJenovaLifeRemapBlend\n"), 1)
        self.assertEqual(len(self._iniFile.getResources()), 1)

    def test_everyGroup_remapTargetFollowsASourceInALaterGroup(self):
        # the source graph lives only in group 1 (an edit moved it there): its remap target, configured
        # within group 0, lands in group 1 beside it -- not in group 0, which has nothing of the source
        self.create()
        collect = FRB.ResRegCollect({(0, "", "blend"): "vb1"},
                                    {"blendType1": FRB.RemapBlendReplace((0, "Life", "remapBlend"), resSubType = "JenovaLife")},
                                    remaps = {(0, "", "blend"): {"blendType1": (0, "Life", "blend", lambda name: name + "Life")}},
                                    everyGroup = True)
        self._fixer.graphGroupEdits = [FRB.GraphGroupRemap(remap = {(0, "", "blend"): [(1, "", "blend", lambda name: name + "Copy")]}), collect]

        self.writeIniTxt(self._everyGroupIniTxt)
        self._iniFile.clear()
        self._iniFile.parse()
        resultFix = [self._fixBlock(txt) for txt in self._iniFile.fix().values()]

        self.assertEqual(len(resultFix), 2)
        self.assertNotIn("Life]", resultFix[0])
        self.assertEqual(resultFix[1].count("[TextureOverrideRaidenShogunBlendCopyLife]\n"), 1)
        self.assertEqual(resultFix[1].count("vb1 = ResourceRaidenShogunRikaJenovaLifeRemapBlend\n"), 1)

    # ====================== resourcesPerGroup ==========================

    def test_resourcesPerGroup_eachGroupDeclaresWhatItBinds(self):
        # each group rebinds the blend AND declares the remapped resource in its own block
        collect = FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))},
                                    everyGroup = True, resourcesPerGroup = True)
        resultFix = self._fixWithCopy(collect)

        self.assertTrue(collect.resourcesPerGroup)
        self.assertEqual(len(resultFix), 2)
        for txt in resultFix:
            block = self._fixBlock(txt)
            self.assertIn("vb1 = ResourceRaidenShogunRikaRemapBlend\n", block)
            self.assertEqual(block.count("[ResourceRaidenShogunRikaRemapBlend]\n"), 1)

    def test_resourcesPerGroup_buildsInTheGroupThatNamesIt(self):
        # the source graph lives only in group 1: the resource is built there, not in the configured group 0
        self.create()
        collect = FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))},
                                    everyGroup = True, resourcesPerGroup = True)
        self._fixer.graphGroupEdits = [FRB.GraphGroupRemap(remap = {(0, "", "blend"): [(1, "", "blend", lambda name: name + "Copy")]}), collect]

        self.writeIniTxt(self._everyGroupIniTxt)
        self._iniFile.clear()
        self._iniFile.parse()
        resultFix = [self._fixBlock(txt) for txt in self._iniFile.fix().values()]

        self.assertEqual(len(resultFix), 2)
        self.assertNotIn("[ResourceRaidenShogunRikaRemapBlend]", resultFix[0])
        self.assertEqual(resultFix[1].count("[ResourceRaidenShogunRikaRemapBlend]\n"), 1)
        self.assertEqual(resultFix[1].count("vb1 = ResourceRaidenShogunRikaRemapBlend\n"), 1)

    def test_resourcesPerGroup_withoutEveryGroup_changesNothing(self):
        # the control's output exactly
        control = self._fixWithCopy(FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))}))
        withFlag = self._fixWithCopy(FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": FRB.RemapBlendReplace((0, "", "remapBlend"))},
                                                       resourcesPerGroup = True))
        self.assertEqual(control, withFlag)

    def test_resourcesPerGroup_leavesTheResourceTargetAsConfigured(self):
        # the per-group targets are set for one edit only
        replace = FRB.RemapBlendReplace((0, "", "remapBlend"))
        collect = FRB.ResRegCollect({(0, "", "blend"): "vb1"}, {"blendType": replace}, everyGroup = True, resourcesPerGroup = True)
        first = self._fixWithCopy(collect)
        self.assertEqual(tuple(replace.resModObj), (0, "", "remapBlend"))
        self.assertEqual(first, self._fixWithCopy(collect))
