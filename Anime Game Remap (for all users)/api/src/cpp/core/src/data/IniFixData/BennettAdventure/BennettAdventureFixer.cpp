// ##### Credits

// ===== Anime Game Remap (AG Remap) =====
// Authors: Albert Gold#2696, NK#1321
//
// if you used it to remap your mods pls give credit for "Albert Gold#2696" and "Nhok0169"
// Special Thanks:
//   nguen#2011 (for support)
//   SilentNightSound#7430 (for internal knowdege so wrote the blendCorrection code)
//   HazrateGolabi#1364 (for being awesome, and improving the code)

// ##### EndCredits

#include "AGRemapCore/data/IniFixData/BennettAdventure/BennettAdventureFixer.h"

#include <utility>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"


namespace AGRemapCore {
    IniFixBuilder::Factory IniFixBuilderFuncs::bennettAdventureToBennett6_1() {
        // A skin of several components onto Bennett's one mesh: the classic list for a merge -- each slot onto its target
        // object, a second slot on one object drawn from a copy of the .ini -- with what a skin adds (GIMIClassicFixer::Table::
        // components). Tools/Misc/Prototypes/bennettAdventureList.py is this list in Python
        GIMIClassicFixer::Table t{};
        t.components = {{"Body", ModTypeIdTools::getName(ModTypeId::BennettAdventureBody), 26057, {{"A", "body"}, {"B", "body"}}}, 
                        {"Bang", ModTypeIdTools::getName(ModTypeId::BennettAdventureBang), 2492, {{.name = "A", .target = "head", .donor = {"Body", "A"}}}}, 
                        {"Eye", ModTypeIdTools::getName(ModTypeId::BennettAdventureEye), 202, {{.name = "A", .target = "head", .donor = {"Body", "A"}}}}};
        // NO band moves: her pale ramp sits at 176-178 and his hair band at 0, but band 0 is the default a lazy or ported mod
        // leaves everything on and his own band 0 is his hair-and-dark-cloth band, so a move onto it needs a diffuse gate
        // nobody has measured for this pair. A wrong move is not a no-op
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return GIMIClassicFixer::fixer(std::move(t));
    }


    IniFixBuilder::Factory BennettAdventureFixer::toBennett6_1() {
        return IniFixBuilderFuncs::bennettAdventureToBennett6_1();
    }
}
