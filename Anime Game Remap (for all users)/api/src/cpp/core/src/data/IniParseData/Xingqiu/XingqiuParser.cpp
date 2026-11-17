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

#include "AGRemapCore/data/IniParseData/Xingqiu/XingqiuParser.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::xingqiu4_0() {
        // The standard GIMI character shape -- see GIMIClassicParser for what that means and for
        // every mod object this produces. Only what Xingqiu does differently lives here.
        GIMIClassicParser::Table config{};
        config.modTypeId = ModTypeId::Xingqiu;
        config.folder = "Xingqiu";
        config.version = "4_0";
        config.prefix = "Xingqiu";
        config.drawnObjs = {"head", "body"};

        // 12, where his skin is 20 -- the pair does not share a stride.
        config.texcoordStride = 12;

        return GIMIClassicParser::parser(config);
    }


    IniParseBuilder::Factory XingqiuParser::v4_0() {
        return IniParseBuilderFuncs::xingqiu4_0();
    }
}
