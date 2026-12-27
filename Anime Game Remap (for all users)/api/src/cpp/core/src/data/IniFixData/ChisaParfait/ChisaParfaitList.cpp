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

#include "AGRemapCore/data/IniFixData/ChisaParfait/ChisaParfaitList.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/WWMINames.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/buffers/BufElementType.h"
#include "AGRemapCore/model/buffers/BufFloat.h"
#include "AGRemapCore/model/buffers/DrawUVCoverage.h"
#include "AGRemapCore/model/files/BufFile.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegSurroundedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileAddEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/RegionFilter.h"
#include "AGRemapCore/model/textures/TexThumbprint.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;
        using K = IniKeywords;
        using N = IniNamingTools;
        using Apply = GraphVarApply;
        using ModObj = L::ModObj;
        using GraphId = L::GraphId;
        using Pair = L::Pair;
        using Files = std::unordered_map<std::string, FileAddCreate<>::File>;

        // the island a region filter edits: the coverage of the mod's mesh, a component's triangles and which of them it takes
        struct Island {
            std::shared_ptr<const DrawUVCoverage> coverage;
            std::vector<DrawUVCoverage::Triangle> triangles;
            std::vector<bool> accepted;
        };
        using Islands = std::optional<Island>;

        // the texture edits: (the mod's role, the edit's name in the file it writes). The masks: R and G kept, B and A in
        // Chisa's packing (her mask's MaterialColours); the diffuses: their alpha clamped into the band Chisa's body pass reads
        // (NO TABLE YET: the ceiling is measured over both characters' body diffuses, the compiled config's too)
        const L::Ordered<std::string> EDITS = {{"upperMask", "Repack"}, {"lowerMask", "Repack"}, {"panelMask", "Repack"}, {"propMask", "Repack"},
                                               {"upperDiffuse", "AlphaClamp"}, {"lowerDiffuse", "AlphaClamp"}, {"panelDiffuse", "AlphaClamp"}, {"propDiffuse", "AlphaClamp"}};
        const int ALPHA_MAX = 119;
        // the thighs the skin's skirt hides, marked skin in the lower body's mask: the triangles of that component's islands
        // running up past the hem, at or above it (a triangle by its centroid's height), grown a few texels. NO TABLE YET: the
        // hem, its margin and the growth are measured literals (the compiled config's too)
        const std::string THIGH_COMPONENT = "component4", THIGH_MASK = "lowerMask";
        const double HEM = 72.0, HEM_MARGIN = 2.0;
        const int THIGH_GROW = 4;
        const std::string VERTEX_COUNT = "global $mesh_vertex_count";

        std::string upperFirst(const std::string& s) {
            return s.empty() ? s : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])))) + s.substr(1);
        }

        std::string trim(const std::string& value) {
            return std::string(StringTools::strip(value));
        }

        // the role the mod's component binds at a register
        std::string roleAt(const L::SourceRegs& sourceRegs, const std::string& c, const std::string& reg) {
            for (const auto& [r, role] : sourceRegs.at(c)) {
                if (r == reg) {
                    return role;
                }
            }
            throw std::out_of_range("ChisaParfaitList: " + c + " binds no role at " + reg);
        }
    }


    WWMIList::Table ChisaParfaitList::table() {
        L::Table t;
        t.source = ModTypeId::ChisaParfait;
        t.target = ModTypeId::Chisa;

        // her frilled panel is cloth (Chisa's slot 5 draws with her hair shader), and her hip prop sits on Chisa's lower body
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component4"}, {"component5", "component3"}, {"component6", "component6"}, {"component7", "component4"}};
        t.sameFile = {"component5", "component7"};

        // her detail code map and her sheens have no input on Chisa's shaders, and her face mask is left to Chisa's own (the
        // same mesh, and hers draws a shadow wedge there)
        const std::string T = "Chisa";
        t.main = {{"component0", {T, "component0", {"frontHairMask", "frontHairDiffuse", "frontHairNormal"}}},
                  {"component1", {T, "component1", {"hairMask", "hairDiffuse", "hairRamp", "hairNormal"}}},
                  {"component2", {T, "component2", {"faceDiffuse"}}},
                  {"component3", {T, "component3", {"upperNormal", "upperMask", "upperDiffuse"}}},
                  {"component4", {T, "component4", {"lowerNormal", "lowerMask", "lowerDiffuse"}}},
                  {"component5", {T, "component3", {{"panelNormal", "upperNormal"}, {"panelMask", "upperMask"}, {"panelDiffuse", "upperDiffuse"}}}},
                  {"component6", {T, "component6", {"irisDiffuse", "eyeDiffuse"}}},
                  {"component7", {T, "component4", {{"propNormal", "lowerNormal"}, {"propMask", "lowerMask"}, {"propDiffuse", "lowerDiffuse"}}}}};
        t.other = {{"component0", {{"other", {"frontHairDiffuse"}}}}, {"component1", {{"other", {"hairDiffuse"}}}},
                   {"component3", {{"other", {"upperDiffuse"}}}}, {"component4", {{"other", {"lowerDiffuse"}}}},
                   {"component5", {{"other", {{"panelDiffuse", "upperDiffuse"}}}}}, {"component7", {{"other", {{"propDiffuse", "lowerDiffuse"}}}}}};
        // the same textures on both skins, and her hair's ramp (a lookup the game's own serves)
        t.gameLeft = {"frontHairMask", "frontHairDiffuse", "frontHairNormal", "irisDiffuse", "eyeDiffuse", "hairRamp"};
        // her hair's masks, where the mod ships a flat one, are left to the game (Chisa's hair mask is flat itself)
        t.flatLeft = {"hairMask", "frontHairMask"};
        // the blend's width on Chisa's draws -- no table yet
        t.influences = 8;
        t.targetLabels = {{"component0", "front hair"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "upper body"}, {"component4", "lower body"},
                          {"component5", "ribbon and props"}, {"component6", "eyes"}};
        return t;
    }


    WWMIList::Own ChisaParfaitList::own() {
        L::Own own;

        own.derive = [](L::Names& n) {
            n.fileGraphs.emplace_back(0, "", "zeroStreamFile");
        };

        // per (component, register its own lines bind a mask at), the flat files they bind there
        own.parserEnd = [](L::ParserRun& run, L::Steps& steps) {
            steps.push_back(run.named("flatLines", Apply::of<L::Rows, L::SourceRegs>({IniParseRows::Objs, "sourceRegs"},
                    [&S = *run.source, FROM = run.from, iniFile = run.iniFile, table = run.table](const L::Rows& objRows, const L::SourceRegs& sourceRegs) {
                L::FlatLines flat;
                for (const auto& [c, slot] : table->slots) {
                    for (const auto& [reg, role] : sourceRegs.at(c)) {
                        if (S.getTextureKind(c, role, FROM) != std::optional<std::string>("Mask") || !StringTools::startsWith(StringTools::toLower(reg), K::TexRegPrefix)) {
                            continue;
                        }
                        auto& found = flat[{c, reg}];
                        for (const L::Row* r : GraphCollect<>::rowsOf(objRows, ModObj("", c), reg)) {
                            const std::optional<std::string> path = iniFile->resourcePath(iniFile->resourceNamed(r->value));
                            if (path.has_value() && std::filesystem::is_regular_file(FileService::strToPath(*path)) && TexThumbprint::channelIsConstant(*path, 0)) {
                                found.insert(trim(r->value));
                            }
                        }
                    }
                }
                return flat;
            }, "flatLines")));
        };

        own.fixer = [](L::FixerRun& run) {
            const ModType& S = *run.source;
            const ModType& T = *run.target;
            const L::Table& table = *run.table;
            const L::Names& n = *run.names;
            const std::string SOURCE = n.source, TARGET = n.target;
            const std::optional<Version> FROM = run.from, TO = run.to;
            IniFile* iniFile = run.iniFile;
            const std::string ZERO = K::Resource + N::getRemapFixName(WWMINames::ShapeKeyZero, TARGET);
            const std::string MESH_FOLDER = run.meshFolder;

            // her game textures from the folder of her vb0's version at the run's (no table says which folder holds a texture);
            // each edit's filter: the masks' packing read per target slot (the mod's role lands on Chisa's mask of that slot); the
            // thighs' skin colour
            const std::optional<std::string> vb0 = S.hashes->get({SOURCE, K::Vb0}, FROM, false);
            for (const auto& [role, h] : run.hash) {
                run.folderOf[role] = DownloadTools::versionFolder(*S.hashes->versionOf(*vb0, {SOURCE, K::Vb0}));
            }
            std::map<std::string, std::pair<std::string, std::string>> MASK_OF;
            for (const auto& [c, main] : table.main) {
                for (const L::Role& role : main.roles) {
                    if (std::any_of(EDITS.begin(), EDITS.end(), [&role](const auto& e) { return e.first == role.role; })) {
                        for (const auto& [section, slot] : n.slotOf) {
                            if (section == c) {
                                MASK_OF[role.role] = {slot, role.onDraw};
                            }
                        }
                    }
                }
            }
            std::map<std::string, std::shared_ptr<ChannelMapFilter>> FILTER;
            for (const auto& [role, kind] : EDITS) {
                auto filter = std::make_shared<ChannelMapFilter>();
                if (kind == "Repack") {
                    filter->data = true;
                    const Colour cloth = T.required(&ModType::getMaterialColour, "getMaterialColour", MASK_OF.at(role).first, MASK_OF.at(role).second + ".cloth", TO);
                    filter->channels[2] = {2, ChannelMapFilter::constant(static_cast<std::uint8_t>(cloth.blue))};
                    filter->channels[3] = {3, ChannelMapFilter::constant(static_cast<std::uint8_t>(cloth.alpha))};
                } else {
                    std::vector<std::uint8_t> clamp;
                    for (int v = 0; v < 256; ++v) {
                        clamp.push_back(static_cast<std::uint8_t>(std::min(v, ALPHA_MAX)));
                    }
                    filter->channels[3] = {3, std::move(clamp)};
                }
                FILTER[role] = filter;
            }
            auto THIGH_SKIN = std::make_shared<ChannelMapFilter>();
            THIGH_SKIN->data = true;
            std::string thighSlot;
            for (const auto& [c, slot] : table.slots) {
                if (c == THIGH_COMPONENT) {
                    thighSlot = slot;
                }
            }
            THIGH_SKIN->channels[0] = {0, ChannelMapFilter::constant(static_cast<std::uint8_t>(
                T.required(&ModType::getMaterialColour, "getMaterialColour", thighSlot, THIGH_MASK + ".skin", TO).red))};
            for (const auto& [edited, kind] : EDITS) {
                run.fixGraphs.emplace_back(0, "", "texEdit" + edited);
            }

            const auto named = [&run](const std::string& name, auto step) { return run.named(name, std::move(step)); };
            const auto apply = [&run](auto made) { const std::string into = made->into; return run.named(into, std::move(made)); };   // 'into' first: an argument may be moved from before another is read
            const auto keep = [&run](auto edit) { return run.keep(std::move(edit)); };
            const auto reg = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit)))); };
            const auto graphEdit = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::move(edit)))); };
            const auto config = TemplateFixer::resEditConfig();
            const std::optional<std::string> POSITION = iniFile->resourcePath(K::WWMIPositionBuffer);
            const std::string AFTER_SHARED = run.afterShared;
            L::FixerHooks hooks;

            // ---- the zero shape-key stream Chisa's draws read (one line a vertex of the mod's), beside the mod's mesh; and the
            //      thighs her lower body's mask marks skin: off the mod's own mesh, from that component alone
            hooks.files = [=, &run](L::Steps& steps) {
                steps.push_back(apply(Apply::of<>({}, [&run, ZERO, MESH_FOLDER, TARGET]() {
                    Files files;
                    const auto* row = run.parser->parseData().firstCollected(IniParseRows::Declared, K::Constants, VERTEX_COUNT);
                    if (row == nullptr) {
                        return files;
                    }
                    const std::string value = trim(row->value);
                    const long long count = !value.empty() && std::all_of(value.begin(), value.end(), [](unsigned char ch) { return std::isdigit(ch); }) ? std::stoll(value) : 0;
                    if (count <= 0) {
                        return files;
                    }
                    const std::string file = N::getRemapElementName("", WWMINames::ShapeKeyZero, TARGET) + ".buf";
                    FileAddCreate<>::File zero;
                    zero.keys = {{K::Type, K::Buffer}, {K::Format, K::FormatR32G32B32Float}, {K::Stride, std::to_string(WWMINames::ShapeKeyStreamStride)}};
                    zero.file = MESH_FOLDER.empty() ? file : MESH_FOLDER + "/" + file;
                    zero.bytes = std::vector<std::uint8_t>(static_cast<std::size_t>(count) * WWMINames::ShapeKeyStreamStride, 0);
                    files[ZERO] = std::move(zero);
                    return files;
                }, "zeroStreamFile")));
                steps.push_back(apply(Apply::of<Files>({"zeroStreamFile"}, [](const Files& files) { return !files.empty(); }, "zeroStream")));
                steps.push_back(apply(Apply::of<L::Draws>({"draws"}, [iniFile, POSITION](const L::Draws& draws) -> std::optional<Islands> {   // the value itself, none included
                    const std::vector<std::string>& thighDraws = draws.at(ModObj("", THIGH_COMPONENT));
                    const std::optional<std::string> index = iniFile->resourcePath(K::WWMIIndexBuffer), texcoord = iniFile->resourcePath(K::WWMITexcoordBuffer);
                    if (!POSITION.has_value() || !index.has_value() || !texcoord.has_value() || thighDraws.empty()) {
                        return std::optional<Islands>(Islands());
                    }
                    std::vector<std::unique_ptr<BufElementType>> elements;
                    elements.push_back(BufElementType::repeated("POSITION", 3, [] { return std::make_unique<BufFloat>(); }));
                    const std::vector<double> heights = BufFile(*POSITION, std::move(elements), "Position.buf").column("POSITION", 2);
                    Island island;
                    island.coverage = std::make_shared<DrawUVCoverage>(DrawUVCoverage::ofMesh(*index, *texcoord, heights.size()));
                    std::vector<std::pair<long long, long long>> ranges;
                    for (const std::string& v : thighDraws) {
                        ranges.push_back(*IniParseData::drawRangeOf(v));
                    }
                    island.triangles = island.coverage->triangles(ranges);
                    const std::vector<std::size_t> islands = DrawUVCoverage::islands(island.triangles);
                    std::map<std::size_t, std::pair<double, double>> span;
                    for (std::size_t t = 0; t < island.triangles.size(); ++t) {
                        for (long long v : island.triangles[t]) {
                            auto found = span.find(islands[t]);
                            if (found == span.end()) {
                                span[islands[t]] = {heights[v], heights[v]};
                            } else {
                                found->second.first = std::min(found->second.first, heights[v]);
                                found->second.second = std::max(found->second.second, heights[v]);
                            }
                        }
                    }
                    for (std::size_t t = 0; t < island.triangles.size(); ++t) {
                        const auto& [low, high] = span.at(islands[t]);
                        const DrawUVCoverage::Triangle& tri = island.triangles[t];
                        island.accepted.push_back(low < HEM && HEM < high && (heights[tri[0]] + heights[tri[1]] + heights[tri[2]]) / 3 >= HEM - HEM_MARGIN);
                    }
                    return std::optional<Islands>(Islands(std::move(island)));
                }, "thighs")));
            };

            // ---- the zero shape-key stream, bound after the section's own lists, in every remapped section; a flat file the mod's
            //      own lines bind for a role a flat file is refused for: her game texture in its place (a flatLeft role's, the line
            //      dropped: the game draws it)
            hooks.bindings = [=, &run, &n, &table](L::Steps& steps) {
                GraphGroupEdit<>::IniEdits zero;
                for (const ModObj& obj : n.sourceObjs) {
                    zero.edits[obj].push_back(graphEdit(std::make_unique<RegSurroundedAdd<>>(RegSurroundedAdd<>::Additions{{K::WWMIShapeKeyStreamReg, ZERO}},
                        RegSurroundedAdd<>::RegMap{{K::Run, [AFTER_SHARED](const std::string& value) { return StringTools::toLower(trim(value)) == StringTools::toLower(AFTER_SHARED); }}},
                        RegSurroundedAdd<>::RegMap{}, false)));
                }
                auto zeroStep = std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(zero)});
                zeroStep->onlyWhen = "zeroStream";
                steps.push_back(named("zeroShapeKeyStream", std::move(zeroStep)));

                const L::FlatLines& flatLines = run.found<L::FlatLines>("flatLines");
                const L::SourceRegs& sourceRegs = run.found<L::SourceRegs>("sourceRegs");
                GraphGroupEdit<>::IniEdits flats;
                for (const auto& [c, slot] : table.slots) {
                    std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> removed;
                    std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> replaced;
                    for (const auto& [key, values] : flatLines) {
                        if (key.first != c || values.empty()) {
                            continue;
                        }
                        const std::string role = roleAt(sourceRegs, c, key.second);
                        const auto isFlat = [values = values](const std::string& value) { return values.count(trim(value)) > 0; };
                        if (std::find(table.flatLeft.begin(), table.flatLeft.end(), role) != table.flatLeft.end()) {
                            removed.emplace_back(key.second, RegRemove<>::RemoveKeyCheck([isFlat](long long, const std::string& value) { return isFlat(value); }));
                        } else if (run.standIn.count(role)) {
                            replaced.emplace_back(key.second, std::pair<RegNewVals<>::NewVal, RegNewVals<>::ModTypePredicate>(
                                RegNewVals<>::NewVal(run.standIn.at(role)), [isFlat](const std::string& value, const ModType*) { return isFlat(value); }));
                        }
                    }
                    flats.edits[ModObj("", c)].push_back(reg(std::make_unique<RegRemove<>>(std::move(removed))));
                    flats.edits[ModObj("", c)].push_back(reg(std::make_unique<RegNewVals<>>(std::move(replaced))));
                }
                steps.push_back(named("flatLines", std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(flats)})));
            };

            // ---- the zero stream; each texture edit, on every file a list or the mod's own lines bind for its role -- the lower
            //      body's mask with the thighs marked skin after its repack
            hooks.resources = [=, &run, &n, &table](L::Steps& steps) {
                auto* zeroFiles = keep(std::make_unique<FileAddCreate<>>(GraphId(0, "", "zeroStreamFile"), Files{}, config));
                zeroFiles->filesVariable = "zeroStreamFile";
                auto zeroCollect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"zeroStream", zeroFiles}});
                for (const ModObj& obj : n.sourceObjs) {
                    const GraphId graph(0, obj.first, obj.second);
                    zeroCollect->srcRegs[graph] = K::WWMIShapeKeyStreamReg;
                    zeroCollect->resPredicates[graph] = [ZERO](const std::string&, const std::string& value, const auto&) { return trim(value) == ZERO; };
                }
                steps.push_back(named("fixFiles", std::move(zeroCollect)));

                const L::LineRegs& lines = run.found<L::LineRegs>("lines");
                const L::SourceRegs& sourceRegs = run.found<L::SourceRegs>("sourceRegs");
                const ResRegCollect<>::ResPredicate SKIPS = ResRegCollect<>::skipsKeywords();
                for (const auto& [edited, kind] : EDITS) {
                    std::vector<TexEditor::Filter> filters = {[filter = FILTER.at(edited)](TextureFile& tex) { filter->transform(tex); }};
                    if (edited == THIGH_MASK) {
                        auto region = std::make_shared<RegionFilter>(THIGH_SKIN, [&run](long long width, long long height) {
                            const Islands& thighs = run.found<Islands>("thighs");
                            return thighs.has_value() ? thighs->coverage->region(thighs->triangles, thighs->accepted, width, height, THIGH_GROW) : std::vector<bool>{};
                        });
                        filters.push_back([region](TextureFile& tex) { region->transform(tex); });
                    }
                    auto* replace = keep(std::make_unique<TexReplace<>>(GraphId(0, "", "texEdit" + edited), std::make_shared<TexEditor>(std::move(filters)),
                                                                        config, "resourceRemapTexEdit", upperFirst(edited) + kind));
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
                    }
                    for (const auto& [c, slot] : table.slots) {
                        std::vector<std::string> regs;
                        const auto& move = run.move.at(c);
                        for (const auto& [r, role] : sourceRegs.at(c)) {
                            if (move.count(r) && role == edited) {
                                regs.push_back(r);
                            }
                        }
                        if (!regs.empty()) {
                            collect->extraSrcRegs[GraphId(0, "", c)] = std::move(regs);
                        }
                    }
                    for (const auto& [c, listKind] : n.lists) {
                        collect->resPredicates[GraphId(0, "list" + listKind, c)] = SKIPS;
                    }
                    for (const auto& [c, slot] : table.slots) {
                        collect->resPredicates[GraphId(0, "", c)] = SKIPS;
                    }
                    steps.push_back(named("texEdits", std::move(collect)));
                }
            };
            return hooks;
        };
        return own;
    }


    IniParseBuilder::Factory ChisaParfaitList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory ChisaParfaitList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
