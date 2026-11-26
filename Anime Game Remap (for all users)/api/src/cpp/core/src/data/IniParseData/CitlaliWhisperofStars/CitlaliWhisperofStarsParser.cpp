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

#include "AGRemapCore/data/IniParseData/CitlaliWhisperofStars/CitlaliWhisperofStarsParser.h"

#include <utility>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::citlaliWhisperofStars6_7() {
        // Her 6.7 frame analysis: a Body of four slots (A, B and C read a normal map, D does not), and Bangs and Eyes with no
        // textures of their own -- the game draws both with the Body's slot A set (Tools/Misc/Prototypes/citlaliWhisperofStarsList.py)
        using P = GIMIClassicParser;
        P::Table config{};
        config.modTypeId = ModTypeId::CitlaliWhisperofStars;
        config.folder = "CitlaliWhisperofStars";
        config.version = "6_7";
        config.prefix = "CitlaliWhisperofStars";

        P::Component body{};
        body.name = "Body";
        body.modTypeName = ModTypeIdTools::getName(ModTypeId::CitlaliWhisperofStarsBody);
        body.texcoordStride = 20;
        body.vertexCount = 37631;
        body.slots = {{"A", "0", true}, {"B", "60888", true}, {"C", "111096", true}, {"D", "122916", false}};

        P::Component bangs{};
        bangs.name = "Bangs";
        bangs.modTypeName = ModTypeIdTools::getName(ModTypeId::CitlaliWhisperofStarsBangs);
        bangs.texcoordStride = 12;
        bangs.vertexCount = 3210;
        bangs.slots = {{"A", "0", true, {"Body", "A"}}};

        P::Component eyes{};
        eyes.name = "Eyes";
        eyes.modTypeName = ModTypeIdTools::getName(ModTypeId::CitlaliWhisperofStarsEyes);
        eyes.texcoordStride = 12;
        eyes.vertexCount = 255;
        eyes.slots = {{"A", "0", true, {"Body", "A"}}};
        config.components = {std::move(body), std::move(bangs), std::move(eyes)};

        // Citlali reads normal map / diffuse / light map at ps-t0 / ps-t1 / ps-t2 under ORFix, and the skin's mods bind light
        // map / normal map / diffuse at ps-t0 / ps-t1 / ps-t2 (the GAME's order): a slot's bindings go where their NAMES say
        config.targetNormalMap = true;
        config.texRegsByName = true;
        return P::componentParser(std::move(config));
    }

    IniParseBuilder::Factory CitlaliWhisperofStarsParser::v6_7() {
        return IniParseBuilderFuncs::citlaliWhisperofStars6_7();
    }
}
