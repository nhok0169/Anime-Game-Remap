import sys
from .baseUnitTest import BaseUnitTest
from ..src.Config import Configs
from ..src.constants.ConfigKeys import ConfigKeys

sys.path.insert(1, Configs[ConfigKeys.SysPath])
import src.py.FixRaidenBoss2 as FRB


class ZZMIListTest(BaseUnitTest):
    """
    The table of :class:`ZZMIList`, the shared list over a ZZZ pair's data
    """

    def test_Merged_keepsItsFields(self):
        merged = FRB.ZZMIList.Merged("ps-cb3", "fade", file = "LegsMainCb3", liveRows = [25, 26], rows = 133)
        self.assertEqual((merged.reg, merged.drawPass, merged.file, merged.liveRows, merged.rows), ("ps-cb3", "fade", "LegsMainCb3", [25, 26], 133))

    def test_Table_merged_isEmptyByDefaultAndSettable(self):
        table = FRB.ZZMIList.Table()
        self.assertEqual(table.merged, [])
        table.merged = [("Legs", [FRB.ZZMIList.Merged("ps-cb3", "fade", "LegsMainCb3", [25], 133)])]
        self.assertEqual([(c, [r.reg for r in regs]) for c, regs in table.merged], [("Legs", ["ps-cb3"])])

    def test_MiyabiList_merged_namesWhatItsTableHas(self):
        # each one's pass and frozen copy exist, and the rows the game animates are rows of the table
        table = FRB.MiyabiList.table()
        passes, frozen = {p.drawPass for p in table.passes}, dict(table.frozen)
        self.assertTrue(table.merged)
        for component, tables in table.merged:
            files = {file for f in frozen[component] for _, file in f.perPass}
            for merged in tables:
                self.assertIn(merged.drawPass, passes)
                self.assertIn(merged.file, files)
                self.assertTrue(merged.liveRows)
                self.assertLess(max(merged.liveRows), merged.rows)

    def test_IniKeywords_computeShader(self):
        self.assertEqual((FRB.IniKeywords.ByteWidth, FRB.IniKeywords.Cs, FRB.IniKeywords.Dispatch), ("byte_width", "cs", "Dispatch"))
