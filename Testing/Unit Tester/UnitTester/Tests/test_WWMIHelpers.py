import sys
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class WWMIHelpersTest(BaseUnitTest):
    """The small readings a WWMI parser and fixer share with a parser or fixer built from Python"""

    def test_drawRangeOf_countAndFirst_wholeNumbersOnly(self):
        self.assertEqual(FRB.IniParseData.drawRangeOf("300, 12, 0"), (300, 12))
        self.assertEqual(FRB.IniParseData.drawRangeOf("300, 12, 5, 7"), (300, 12))
        for value in ("auto", "300, 12", "300, x, 0", "-1, 0, 0", "3, -2, 0"):
            self.assertIsNone(FRB.IniParseData.drawRangeOf(value), value)

    def test_drawRangeOf_zeroBase_onlyThreeFieldsBasedAtZero(self):
        self.assertEqual(FRB.IniParseData.drawRangeOf("300, 12, 0", zeroBase = True), (300, 12))
        self.assertIsNone(FRB.IniParseData.drawRangeOf("300, 12, 4", zeroBase = True))
        self.assertIsNone(FRB.IniParseData.drawRangeOf("300, 12, 0, 1", zeroBase = True))

    def test_slotWithPrefix_theSlotsNumber_underThePrefix(self):
        slot, prefix = FRB.WWMIParser.slotWithPrefix, FRB.WWMINames.SlotPrefix
        self.assertEqual(slot(("", "component3"), prefix), 3)
        self.assertIsNone(slot(("texture", "component3"), prefix))
        self.assertIsNone(slot(("", "component"), prefix))
        self.assertIsNone(slot(("", "head"), prefix))
        self.assertEqual(slot(("", "slot12"), "slot"), 12)
        self.assertIsNone(slot(("", "slot5x"), "slot"))

    def test_mergedSkeletonSlotsFor_threeABone_inWWMIToolsSteps(self):
        step = FRB.WWMINames.MergedSkeletonStep
        self.assertEqual(FRB.WWMIFixer.mergedSkeletonSlotsFor(1), step)
        self.assertEqual(FRB.WWMIFixer.mergedSkeletonSlotsFor(step // 3 + 1), 2 * step)
        self.assertEqual(FRB.WWMIFixer.mergedSkeletonSlotsFor(0), step)

    def test_removedLines_theSourcesSkeletonOverridesAndItsOwnMergeLines(self):
        keys = [key for key, check in FRB.WWMIFixer.removedLines()]
        self.assertEqual(keys[:3], ["ResourceBlendBufferOverride", "ResourceMergedSkeletonOverride", "ResourceExtraMergedSkeletonOverride"])
        self.assertIn("run", keys)

    def test_thumbprintThresholds(self):
        self.assertEqual(FRB.WWMIParser.ThumbprintSize, 16)
        self.assertGreater(FRB.WWMIParser.IdentityMin, FRB.WWMIParser.IdentityGap)

    def test_names_areTheStringsTheFixWrites(self):
        self.assertEqual(FRB.WWMINames.TextureOverridesRows, "WWMIParser.textureOverrides")
        self.assertEqual(FRB.WWMINames.MergeWindowList, "CommandListMergeWindow")
        self.assertEqual(FRB.WWMINames.LiveSuffix, "Live")
