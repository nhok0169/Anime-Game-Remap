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

#include "AGRemapCore/data/IniFixData/CharlotteHurlock/CharlotteHurlockFixer.h"

#include <utility>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::charlotteHurlockToCharlotte6_7() {
        // A skin of several components onto Charlotte's one mesh, every slot onto her body: Body A in the mod's own .ini, each
        // other slot in a copy of it. That Charlotte READS A NORMAL MAP (normal map / diffuse / light map at ps-t0 / ps-t1 /
        // ps-t2, ORFix) and that a slot's bindings go where their NAMES say are the parser's table (CharlotteHurlockParser.cpp),
        // which the fix reads. No light map bands. Tools/Misc/Prototypes/charlotteHurlockList.py is this list in Python
        GIMIClassicFixer::Table t{};
        t.components = {{"Body", ModTypeIdTools::getName(ModTypeId::CharlotteHurlockBody), 30214,
                         {{"A", "body"}, {"B", "body"}, {.name = "C", .target = "body", .donor = {"Body", "B"}}, {"D", "body"}}},
                        {"Bangs", ModTypeIdTools::getName(ModTypeId::CharlotteHurlockBangs), 1840, {{.name = "A", .target = "body", .donor = {"Body", "A"}}}},
                        {"Eyes", ModTypeIdTools::getName(ModTypeId::CharlotteHurlockEyes), 120, {{.name = "A", .target = "body", .donor = {"Body", "B"}}}}};
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return GIMIClassicFixer::fixer(std::move(t));
    }


    IniFixBuilder::Factory CharlotteHurlockFixer::toCharlotte6_7() {
        return IniFixBuilderFuncs::charlotteHurlockToCharlotte6_7();
    }
}
