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

#include "AGRemapCore/data/IniFixData/Sanhua/SanhuaList.h"

#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphFilter.h"


namespace AGRemapCore {
    WWMIList::Table SanhuaList::table() {
        WWMIList::Table t;
        t.source = ModTypeId::Sanhua;
        t.target = ModTypeId::SanhuaExorcist;
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component3"}, {"component5", "component3"}, {"component6", "component5"}};

        // her skin, bodice and skirt all on the skin's torso
        const std::string T = "SanhuaExorcist";
        t.main = {{"component0", {T, "component0", {"bangsDiffuse", "bangsMask", "t5Ramp"}}},
                  {"component1", {T, "component1", {"hairDiffuse", "hairNormal", "t5Ramp"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse"}}},
                  {"component3", {T, "component3", {{"skinNormal", "torsoNormal"}, {"SkinMask", "torsoMask"}, {"skinDiffuse", "torsoDiffuse"}}}},
                  {"component4", {T, "component3", {{"bodiceNormal", "torsoNormal"}, {"bodiceMask", "torsoMask"}, {"bodiceDiffuse", "torsoDiffuse"}}}},
                  {"component5", {T, "component3", {{"skirtNormal", "torsoNormal"}, {"skirtMask", "torsoMask"}, {"skirtDiffuse", "torsoDiffuse"}}}},
                  {"component6", {T, "component5", {"eyeMask", "irisDiffuse", "t5Ramp"}}}};

        // her skin's mask, which she has none of: the skin's torso mask coloured as skin
        t.created = {{"SkinMask", {16, 16, "component3", "torsoMask.skin"}}};
        t.gameLeft = {"faceMask", "eyeMask"};
        t.influences = 4;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "torso, arms, ribbons"},
                          {"component4", "hair bun, trousers"}, {"component5", "eyes"}};
        return t;
    }


    WWMIList::Own SanhuaList::own() {
        WWMIList::Own own;

        // ---- a mod from before the merged skeleton is none of this fix's: her components have no lift onto it
        own.parserFilters = [](WWMIList::ParserRun& run, WWMIList::Steps& steps) {
            std::vector<WWMIList::GraphId> graphs;
            for (const WWMIList::ModObj& obj : run.names->sourceObjs) {
                graphs.emplace_back(0, obj.first, obj.second);
            }
            for (const WWMIList::ModObj& obj : run.names->hashOnly) {
                graphs.emplace_back(0, obj.first, obj.second);
            }
            TemplateParser* parser = run.parser;
            auto legacy = std::make_unique<GraphFilter<>>(std::move(graphs), [parser](const auto&, const auto&, std::size_t) {
                return *parser->parseData().variables().find<bool>("merged");
            });
            legacy->removeEmptied = true;
            steps.push_back(run.named("legacy", std::move(legacy)));
        };

        // RabbitFX stays on every part: both characters draw each part on the shader family it was made for
        own.fixer = [](WWMIList::FixerRun& run) {
            for (const auto& [c, slot] : run.table->slots) {
                run.keepsRabbitFX.insert(c);
            }
            return WWMIList::FixerHooks{};
        };
        return own;
    }


    IniParseBuilder::Factory SanhuaList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory SanhuaList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
