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

#include "AGRemapCore/data/IniParseData/CharlotteHurlock/CharlotteHurlockParser.h"

#include <utility>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::charlotteHurlock6_7() {
        // Her 6.7 frame analysis: a Body of four slots (A, B and D read a normal map, C does not; C and D have no textures of
        // their own -- the game draws C with B's set and D with A's), Bangs drawn with Body A's set and Eyes with Body B's. A
        // borrowing slot takes its donor's normal map too: Charlotte reads one
        GIMIClassicParser::Table config{};
        config.modTypeId = ModTypeId::CharlotteHurlock;
        config.folder = "CharlotteHurlock";
        config.version = "6_7";
        config.prefix = "CharlotteHurlock";

        GIMIClassicParser::Component body{};
        body.name = "Body";
        body.modTypeName = ModTypeIdTools::getName(ModTypeId::CharlotteHurlockBody);
        body.texcoordStride = 20;
        body.vertexCount = 30214;
        body.slots = {{"A", "0", true}, {"B", "53529", true}, {"C", "99756", false, {"Body", "B"}},
                      {"D", "103914", true, {"Body", "A"}}};

        GIMIClassicParser::Component bangs{};
        bangs.name = "Bangs";
        bangs.modTypeName = ModTypeIdTools::getName(ModTypeId::CharlotteHurlockBangs);
        bangs.texcoordStride = 12;
        bangs.vertexCount = 1840;
        bangs.slots = {{"A", "0", true, {"Body", "A"}}};

        GIMIClassicParser::Component eyes{};
        eyes.name = "Eyes";
        eyes.modTypeName = ModTypeIdTools::getName(ModTypeId::CharlotteHurlockEyes);
        eyes.texcoordStride = 12;
        eyes.vertexCount = 120;
        eyes.slots = {{"A", "0", false, {"Body", "B"}}};

        config.components = {std::move(body), std::move(bangs), std::move(eyes)};
        // the target, Charlotte, reads a normal map (normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2, ORFix), and a
        // slot's bindings go where their NAMES say, where they can be believed
        config.targetNormalMap = true;
        config.texRegsByName = true;
        return GIMIClassicParser::componentParser(std::move(config));
    }


    IniParseBuilder::Factory CharlotteHurlockParser::v6_7() {
        return IniParseBuilderFuncs::charlotteHurlock6_7();
    }
}
