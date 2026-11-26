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

#include "AGRemapCore/data/IniParseData/LumineHeaven/LumineHeavenParser.h"

#include <utility>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::lumineHeaven6_3() {
        // An UNNAMED main mesh of two slots reading a normal map, a Bang drawn with the main Head's set, and an Eye with its own
        // textures (the skin's iris atlas) on a plain shader (Tools/Misc/Prototypes/lumineHeavenList.py)
        using P = GIMIClassicParser;
        P::Table config{};
        config.modTypeId = ModTypeId::LumineHeaven;
        config.folder = "LumineHeaven";
        config.version = "6_3";
        config.prefix = "LumineHeaven";

        P::Component main{};
        main.name = "";
        main.modTypeName = ModTypeIdTools::getName(ModTypeId::LumineHeavenMain);
        main.texcoordStride = 12;
        main.vertexCount = 31179;
        main.slots = {{"Head", "0", true}, {"Body", "57141", true}};

        P::Component bang{};
        bang.name = "Bang";
        bang.modTypeName = ModTypeIdTools::getName(ModTypeId::LumineHeavenBang);
        bang.texcoordStride = 12;
        bang.vertexCount = 2740;
        bang.slots = {{"A", "0", true, {"", "Head"}}};

        P::Component eye{};
        eye.name = "Eye";
        eye.modTypeName = ModTypeIdTools::getName(ModTypeId::LumineHeavenEye);
        eye.texcoordStride = 12;
        eye.vertexCount = 246;
        eye.slots = {{"A", "0", false}};
        config.components = {std::move(main), std::move(bang), std::move(eye)};

        // Lumine draws every object on the PLAIN shader (diffuse, light map, no normal map) under NNFix, and a slot's bindings
        // go where their NAMES say
        config.targetNormalMap = false;
        config.texRegsByName = true;
        config.sideMeshes = {"ib_face", "ib_headupper"};
        return P::componentParser(std::move(config));
    }

    IniParseBuilder::Factory LumineHeavenParser::v6_3() {
        return IniParseBuilderFuncs::lumineHeaven6_3();
    }
}
