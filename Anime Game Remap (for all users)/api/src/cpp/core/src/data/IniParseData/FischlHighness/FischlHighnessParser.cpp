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

#include "AGRemapCore/data/IniParseData/FischlHighness/FischlHighnessParser.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::fischlHighness4_0() {
        // The standard GIMI character shape -- see GIMIClassicParser for what that means and for
        // every mod object this produces. Only what FischlHighness does differently lives here.

        // head and body only; Fischl's dress is geometry this skin does not have.

        GIMIClassicParser::Table config{};
        config.modTypeId = ModTypeId::FischlHighness;
        config.folder = "FischlHighness";
        config.version = "4_0";
        config.prefix = "FischlHighness";
        config.drawnObjs = {"head", "body"};
        config.texcoordStride = 12;

        return GIMIClassicParser::parser(config);
    }


    IniParseBuilder::Factory FischlHighnessParser::v4_0() {
        return IniParseBuilderFuncs::fischlHighness4_0();
    }
}
