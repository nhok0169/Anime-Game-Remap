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

#include "AGRemapCore/data/IniParseData/BennettAdventure/BennettAdventureParser.h"

#include <utility>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::bennettAdventure5_7() {
        // A skin of several components: the classic parser with its components -- each a classifier of its own, a slot by
        // the component's ib hash and the slot's index, each slot's textures objects (a recolour is bound on the slots
        // that draw it). Tools/Misc/Prototypes/bennettAdventureList.py is this parser in Python
        GIMIClassicParser::Table config{};
        config.modTypeId = ModTypeId::BennettAdventure;
        config.folder = "BennettAdventure";
        config.version = "5_7";
        config.prefix = "BennettAdventure";

        GIMIClassicParser::Component body{};
        body.name = "Body";
        body.modTypeName = ModTypeIdTools::getName(ModTypeId::BennettAdventureBody);
        body.texcoordStride = 20;
        body.vertexCount = 26057;
        body.slots = {{"A", "0", "ps-t1", "ps-t2", "ps-t0"},
                      {"B", "44334", "ps-t1", "ps-t2", "ps-t0"}};

        GIMIClassicParser::Component bang{};
        bang.name = "Bang";
        bang.modTypeName = ModTypeIdTools::getName(ModTypeId::BennettAdventureBang);
        bang.texcoordStride = 12;
        bang.vertexCount = 2492;
        bang.slots = {{"A", "0", "ps-t1", "ps-t2", "ps-t0", {"Body", "A"}}};

        GIMIClassicParser::Component eye{};
        eye.name = "Eye";
        eye.modTypeName = ModTypeIdTools::getName(ModTypeId::BennettAdventureEye);
        eye.texcoordStride = 12;
        eye.vertexCount = 202;
        eye.slots = {{"A", "0", "ps-t0", "ps-t1", "", {"Body", "A"}}};

        config.components = {body, bang, eye};
        return GIMIClassicParser::componentParser(std::move(config));
    }


    IniParseBuilder::Factory BennettAdventureParser::v5_7() {
        return IniParseBuilderFuncs::bennettAdventure5_7();
    }
}
