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

#include "AGRemapCore/data/IniFixData/Chisa/ChisaList.h"

#include <algorithm>
#include <array>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/model/buffers/BufElementType.h"
#include "AGRemapCore/model/buffers/BufFloat.h"
#include "AGRemapCore/model/buffers/DrawUVCoverage.h"
#include "AGRemapCore/model/files/BufFile.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/RegionFilter.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;
        using K = IniKeywords;
        using Apply = GraphVarApply;
        using ModObj = L::ModObj;
        using GraphId = L::GraphId;

        // the island a region filter edits: the coverage of the mod's mesh, a component's triangles and which of them it takes
        struct Island {
            std::shared_ptr<const DrawUVCoverage> coverage;
            std::vector<DrawUVCoverage::Triangle> triangles;
            std::vector<bool> accepted;
        };
        using Islands = std::optional<Island>;

        // the texture edits: the mod's roles edited (by the filters the fixer builds), and the name of the edit in the file it
        // writes
        const L::Ordered<std::string> EDITS = {{"hairNormal", "Repack"}, {"upperMask", "Repack"}, {"lowerMask", "Repack"}, {"bodySheen", "Foil"},
                                               {"accessoryDiffuse", "Grade"}};
        // her ribbon is painted by a hair shader and the skin draws it with a cloth one, which grades the same diffuse warmer:
        // the gain back, on the ribbon only -- component 5 above this height (its sash below stays white). NO TABLE YET: the
        // gain and the height are measured literals (the compiled config's too)
        const std::array<double, 3> GRADE = {0.772, 0.616, 0.577};
        const std::string GRADE_COMPONENT = "component5";
        const double GRADE_SPLIT = 123.0;

        std::string upperFirst(const std::string& s) {
            return s.empty() ? s : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])))) + s.substr(1);
        }
    }


    WWMIList::Table ChisaList::table() {
        L::Table t;
        t.source = ModTypeId::Chisa;
        t.target = ModTypeId::ChisaParfait;

        // slot for slot: one character, two outfits
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component4"}, {"component5", "component5"}, {"component6", "component6"}};

        // the skin's body reads a detail code map, a glint sprite and a subsurface lookup her shaders have no input for: each
        // takes a flat the fix makes (created). Her ribbon (component 5) goes through the skin's slot 5, whose main pass reads
        // one texture
        const std::string T = "ChisaParfait";
        t.main = {{"component0", {T, "component0", {"frontHairMask", "frontHairDiffuse", "frontHairNormal"}}},
                  {"component1", {T, "component1", {"hairMask", "hairDiffuse", "hairRamp", "hairNormal"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse"}}},
                  {"component3", {T, "component3", {"upperNormal", "upperMask", {"DetailZero000000FF", "upperDetail"}, "upperDiffuse",
                                                    {"DetailZero00000000", "upperGlint"}, "bodySheen", {"DetailZero00000000", "subsurfaceRamp"}}}},
                  {"component4", {T, "component4", {"lowerNormal", "lowerMask", {"DetailZero000000FF", "lowerDetail"}, "lowerDiffuse", {"bodySheen", "lowerSheen"}}}},
                  {"component5", {T, "component5", {{"accessoryDiffuse", "panelMainMap"}}}},
                  {"component6", {T, "component6", {"irisDiffuse", "eyeDiffuse"}}}};
        // the outline's diffuse; slot 5's two material passes
        const std::vector<L::Role> PANEL = {{"Flat050000FF", "panelDetail"}, {"FlatDE5A7E00", "panelMask"}, {"accessoryNormal", "panelNormal"}, {"accessoryDiffuse", "panelDiffuse"}};
        t.other = {{"component0", {{"other2", {"frontHairDiffuse"}}}}, {"component1", {{"other2", {"hairDiffuse"}}}},
                   {"component3", {{"other", {"upperDiffuse"}}}}, {"component4", {{"other", {"lowerDiffuse"}}}},
                   {"component5", {{"other", PANEL}, {"other2", PANEL}}}};
        t.created = {{"DetailZero000000FF", {16, 16, "component3", "upperDetail.zero"}}, {"DetailZero00000000", {16, 16, "component3", "upperGlint.off"}},
                     {"Flat050000FF", {16, 16, "component5", "panelDetail.flat"}}, {"FlatDE5A7E00", {16, 16, "component5", "panelMask.flat"}}};
        // her hair's masks, where the mod ships a flat one, are left to the game rather than downloaded (a mod shipping none
        // takes her game mask)
        t.flatLeft = {"hairMask", "frontHairMask"};
        // parts the skin has no counterpart for, pinned to one bone each (a source bone -> its chain): her props and her skirt
        t.anchorChains[3] = {409, 410, 411, 412, 413, 414, 415, 416, 417, 418};
        for (long long bone = 292; bone < 316; ++bone) {
            t.anchorChains[193].push_back(bone);
        }
        t.targetLabels = {{"component0", "front hair"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "upper body"}, {"component4", "lower body"},
                          {"component5", "left-side accessory"}, {"component6", "eyes"}, {"component7", "right hip"}};
        return t;
    }


    WWMIList::Own ChisaList::own() {
        L::Own own;

        own.fixer = [](L::FixerRun& run) {
            const ModType& S = *run.source;
            const ModType& T = *run.target;
            const L::Names& n = *run.names;
            const std::string SOURCE = n.source;
            const std::optional<Version> FROM = run.from, TO = run.to;
            IniFile* iniFile = run.iniFile;

            // her game textures from the folder of her vb0's version at the run's (no table says which folder holds a texture);
            // each edit's filter: the mask threshold and colours, read per mask
            const std::optional<std::string> vb0 = S.hashes->get({SOURCE, K::Vb0}, FROM, false);
            for (const auto& [role, h] : run.hash) {
                run.folderOf[role] = DownloadTools::versionFolder(*S.hashes->versionOf(*vb0, {SOURCE, K::Vb0}));
            }
            std::map<std::string, std::shared_ptr<ChannelMapFilter>> FILTER;
            for (const auto& [edited, kind] : EDITS) {
                FILTER[edited] = std::make_shared<ChannelMapFilter>();
                FILTER[edited]->data = edited != "accessoryDiffuse";
            }
            for (const auto& [channel, value] : std::vector<std::pair<int, int>>{{0, 0}, {2, 0}, {3, 255}}) {
                FILTER["hairNormal"]->channels[channel] = {channel, ChannelMapFilter::constant(static_cast<std::uint8_t>(value))};
            }
            for (const auto& [mask, slot] : std::vector<std::pair<std::string, std::string>>{{"upperMask", "component3"}, {"lowerMask", "component4"}}) {
                const long long skinFrom = S.required(&ModType::getMaterialCode, "getMaterialCode", slot, mask + ".skin", FROM);
                const Colour skin = T.required(&ModType::getMaterialColour, "getMaterialColour", slot, mask + ".skin", TO);
                const Colour cloth = T.required(&ModType::getMaterialColour, "getMaterialColour", slot, mask + ".cloth", TO);
                std::vector<std::uint8_t> red;
                for (int v = 0; v < 256; ++v) {
                    red.push_back(static_cast<std::uint8_t>(v >= skinFrom ? skin.red : v));
                }
                FILTER[mask]->channels[0] = {0, std::move(red)};
                for (const auto& [channel, value] : std::vector<std::pair<int, int>>{{1, cloth.green}, {2, cloth.blue}, {3, cloth.alpha}}) {
                    FILTER[mask]->channels[channel] = {channel, ChannelMapFilter::constant(static_cast<std::uint8_t>(value))};
                }
            }
            for (int channel : {1, 2, 3}) {
                FILTER["bodySheen"]->channels[channel] = {0, {}};
            }
            for (int channel = 0; channel < 3; ++channel) {
                std::vector<std::uint8_t> gain;
                for (int v = 0; v < 256; ++v) {
                    gain.push_back(static_cast<std::uint8_t>(std::min(255, static_cast<int>(v * GRADE[channel]))));
                }
                FILTER["accessoryDiffuse"]->channels[channel] = {channel, std::move(gain)};
            }
            for (const auto& [edited, kind] : EDITS) {
                run.fixGraphs.emplace_back(0, "", "texEdit" + edited);
            }

            const auto apply = [&run](auto made) { const std::string into = made->into; return run.named(into, std::move(made)); };   // 'into' first: an argument may be moved from before another is read
            const auto keep = [&run](auto edit) { return run.keep(std::move(edit)); };
            const std::optional<std::string> POSITION = iniFile->resourcePath(K::WWMIPositionBuffer);
            L::FixerHooks hooks;

            //   ...and the island her ribbon's grade applies to: the triangles of its component drawn above the split, off the
            //   mod's own mesh (a triangle by its centroid's height); none where the component draws nothing of its own, which
            //   grades nothing
            hooks.files = [=](L::Steps& steps) {
                steps.push_back(apply(Apply::of<L::Draws>({"draws"}, [iniFile, POSITION](const L::Draws& draws) -> std::optional<Islands> {   // the value itself, none included
                    const std::vector<std::string>& graded = draws.at(ModObj("", GRADE_COMPONENT));
                    const std::optional<std::string> index = iniFile->resourcePath(K::WWMIIndexBuffer), texcoord = iniFile->resourcePath(K::WWMITexcoordBuffer);
                    if (!POSITION.has_value() || !index.has_value() || !texcoord.has_value() || graded.empty()) {
                        return std::optional<Islands>(Islands());
                    }
                    std::vector<std::unique_ptr<BufElementType>> elements;
                    elements.push_back(BufElementType::repeated("POSITION", 3, [] { return std::make_unique<BufFloat>(); }));
                    const std::vector<double> heights = BufFile(*POSITION, std::move(elements), "Position.buf").column("POSITION", 2);
                    Island island;
                    island.coverage = std::make_shared<DrawUVCoverage>(DrawUVCoverage::ofMesh(*index, *texcoord, heights.size()));
                    std::vector<std::pair<long long, long long>> ranges;
                    for (const std::string& v : graded) {
                        ranges.push_back(*IniParseData::drawRangeOf(v));
                    }
                    island.triangles = island.coverage->triangles(ranges);
                    for (const DrawUVCoverage::Triangle& t : island.triangles) {
                        island.accepted.push_back((heights[t[0]] + heights[t[1]] + heights[t[2]]) / 3 >= GRADE_SPLIT);
                    }
                    return std::optional<Islands>(Islands(std::move(island)));
                }, "island")));
            };

            // ---- each texture edit, on every file a list binds for its role but a made one
            hooks.resources = [=, &run, &n](L::Steps& steps) {
                const L::LineRegs& lines = run.found<L::LineRegs>("lines");
                const ResRegCollect<>::ResPredicate SKIPS = ResRegCollect<>::skipsKeywords();
                std::set<std::string> made;
                for (const auto& [role, resource] : n.made) {
                    made.insert(resource);
                }
                for (const auto& [edited, kind] : EDITS) {
                    std::vector<TexEditor::Filter> filters;
                    if (edited == "accessoryDiffuse") {
                        auto region = std::make_shared<RegionFilter>(FILTER.at(edited), [&run](long long width, long long height) {
                            const Islands& island = run.found<Islands>("island");
                            return island.has_value() ? island->coverage->region(island->triangles, island->accepted, width, height, 2) : std::vector<bool>{};
                        });
                        filters.push_back([region](TextureFile& tex) { region->transform(tex); });
                    } else {
                        filters.push_back([filter = FILTER.at(edited)](TextureFile& tex) { filter->transform(tex); });
                    }
                    auto* replace = keep(std::make_unique<TexReplace<>>(GraphId(0, "", "texEdit" + edited), std::make_shared<TexEditor>(std::move(filters)),
                                                                        TemplateFixer::resEditConfig(), "resourceRemapTexEdit", upperFirst(edited) + kind));
                    auto collect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"texEdit", replace}});
                    for (const auto& [c, listKind] : n.lists) {
                        const GraphId graph(0, "list" + listKind, c);
                        std::vector<std::string> regs;
                        for (const auto& [c2, kind2, r, role] : lines) {
                            if (c2 == c && kind2 == listKind && role == edited) {
                                regs.push_back(r);
                            }
                        }
                        if (!regs.empty()) {
                            collect->extraSrcRegs[graph] = std::move(regs);
                        }
                        collect->resPredicates[graph] = [SKIPS, made](const std::string& reg, const std::string& value, const auto& data) {
                            return SKIPS(reg, value, data) && made.count(std::string(StringTools::strip(value))) == 0;
                        };
                    }
                    steps.push_back(run.named("texEdits", std::move(collect)));
                }
            };
            return hooks;
        };
        return own;
    }


    IniParseBuilder::Factory ChisaList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory ChisaList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
