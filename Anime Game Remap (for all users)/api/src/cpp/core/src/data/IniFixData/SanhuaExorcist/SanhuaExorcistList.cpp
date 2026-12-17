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

#include "AGRemapCore/data/IniFixData/SanhuaExorcist/SanhuaExorcistList.h"


namespace AGRemapCore {
    WWMIList::Table SanhuaExorcistList::table() {
        WWMIList::Table t;
        t.source = ModTypeId::SanhuaExorcist;
        t.target = ModTypeId::Sanhua;
        t.slots = {{"component0", "component1"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component4"},
                   {"component4", "component5"}, {"component5", "component6"}};

        const std::string T = "Sanhua";
        t.main = {{"component0", {T, "component1", {{"bangsDiffuse", "hairDiffuse"}, {"bangsMask", "hairNormal"}, "t5Ramp"}}},
                  {"component1", {T, "component1", {"hairDiffuse", "hairNormal", "t5Ramp"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse"}}},
                  {"component3", {T, "component4", {{"torsoNormal", "bodiceNormal"}, {"torsoMask", "bodiceMask"}, {"torsoDiffuse", "bodiceDiffuse"}}}},
                  {"component4", {T, "component5", {{"lowerNormal", "skirtNormal"}, {"ClothMask", "skirtMask"}, {"lowerDiffuse", "skirtDiffuse"}}}},
                  {"component5", {T, "component6", {"eyeMask", "irisDiffuse", "t5Ramp"}}}};

        // her lower body's mask, which she has none of: the target's skirt mask coloured as cloth
        t.created = {{"ClothMask", {16, 16, "component5", "skirtMask.cloth"}}};
        t.gameLeft = {"faceMask", "eyeMask", "irisDiffuse"};
        t.influences = 4;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "arm skin"},
                          {"component4", "bodice, hat, ribbons, boots"}, {"component5", "skirt"}, {"component6", "eyes"}};
        return t;
    }


    WWMIList::Own SanhuaExorcistList::own() {
        WWMIList::Own own;

        // RabbitFX stays on every part: both characters draw each part on the shader family it was made for
        own.fixer = [](WWMIList::FixerRun& run) {
            for (const auto& [c, slot] : run.table->slots) {
                run.keepsRabbitFX.insert(c);
            }
            return WWMIList::FixerHooks{};
        };
        return own;
    }


    IniParseBuilder::Factory SanhuaExorcistList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory SanhuaExorcistList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
