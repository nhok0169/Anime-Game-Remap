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

#include "AGRemapCore/data/IniParseData/KeqingOpulent/KeqingOpulentParser.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::keqingOpulent4_0() {
        // The standard GIMI character shape -- see GIMIClassicParser for what that means and for
        // every mod object this produces. Only what KeqingOpulent does differently lives here.
        GIMIClassicParser::Table config{};
        config.modTypeId = ModTypeId::KeqingOpulent;
        config.folder = "KeqingOpulent";
        config.version = "4_0";
        config.prefix = "KeqingOpulent";
        config.drawnObjs = {"head", "body"};
        config.texcoordStride = 20;

        return GIMIClassicParser::parser(config);
    }


    IniParseBuilder::Factory KeqingOpulentParser::v4_0() {
        return IniParseBuilderFuncs::keqingOpulent4_0();
    }
}
