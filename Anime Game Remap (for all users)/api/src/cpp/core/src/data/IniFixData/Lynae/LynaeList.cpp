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

#include "AGRemapCore/data/IniFixData/Lynae/LynaeList.h"

#include <array>
#include <filesystem>
#include <tuple>

#include "AGRemapCore/constants/DownloadMode.h"
#include "AGRemapCore/constants/FileExt.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniFixData/WWMIFixer.h"
#include "AGRemapCore/data/IniFixData/WWMISections.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/data/RabbitFX.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/buffers/DrawUVCoverage.h"
#include "AGRemapCore/model/buffers/WWMIBlend.h"
#include "AGRemapCore/model/buffers/WWMIShapeKeys.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/iniFixers/CustomShaderBackups.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileAddEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAnchorAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ChannelMapFilter.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/files/FileDownload.h"
#include "AGRemapCore/tools/files/FileService.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;
        using K = IniKeywords;
        using N = IniNamingTools;
        using C = GraphCollect<>;
        using W = WWMIFixer;
        using WS = WWMISections;
        using Apply = GraphVarApply;
        using ModObj = L::ModObj;
        using GraphId = L::GraphId;
        using Rows = L::Rows;
        using Pair = L::Pair;
        using Section = IfTemplate<std::string, std::string>;
        using Files = std::unordered_map<std::string, FileAddCreate<>::File>;
        using Sources = std::unordered_map<std::string, std::vector<std::uint8_t>>;
        using CodeMaps = std::map<std::string, std::optional<std::string>>;
        using Coverage = std::shared_ptr<const DrawUVCoverage>;
        using Flags = std::map<ModObj, std::array<int, 4>>;
        using Backups = std::shared_ptr<CustomShaderBackups>;

        // ---- her own data, besides the table

        // her parts drawn with her OWN game shaders: the draw's name, her shader, her component it was read from, its culling
        // (none: the slot's), and the game textures it reads besides its list: her ramp downloaded, the matcap both skins
        // share (where the skin's slot holds it), the game's effect textures stashed off the skin's lower-body draw (STASHED)
        struct OwnShader {
            std::string name, game, component;
            std::optional<std::string> cull;
            std::vector<std::string> reads;
        };
        const L::Ordered<OwnShader> OWN_SHADERS = {
            {"component0", {"LynaeBangs", "LynaeBangs", "component0", "none", {"ramp"}}},
            {"component1", {"LynaeHair", "LynaeHair", "component1", "none", {"ramp"}}},
            {"component3", {"LynaeUpper", "LynaeUpper", "component3", "back", {"matcap", "ramp"}}},
            {"component4", {"LynaeLower", "LynaeLower", "component4", "back", {"glow", "flow", "noise", "ramp"}}},
            {"component5", {"LynaeJacket", "LynaeFilm", "component5", "back", {"ramp"}}},
            {"component104", {"LynaeLower", "LynaeLower", "component4", "back", {"glow", "flow", "noise", "ramp"}}},
            {"component105", {"LynaeFilm", "LynaeFilm", "component5", std::nullopt, {"ramp"}}},
            {"component106", {"LynaeFilm", "LynaeFilm", "component5", std::nullopt, {"ramp"}}}};
        const std::map<std::string, std::string> SHADER_READS = {{"ramp", "download"}, {"matcap", "skin"}, {"glow", "stash"}, {"flow", "stash"}, {"noise", "stash"}};
        // a reroute kept off the slot's other pass
        const std::vector<std::string> OFF_OTHER = {"component104"};
        // RabbitFX pinned to her routing on a part her own shader draws (RabbitFX routes by the kind of texture at ps-t0..t3)
        const std::vector<std::string> RABBITFX = {"component0", "component1", "component3", "component4", "component5"};
        // a hidden slot whose game textures the mod's sections still read: stashed off its draw (slot -> sections reading, roles)
        const L::Ordered<std::pair<std::vector<std::string>, std::vector<std::string>>> STASHED = {
            {"component4", {{"component4", "component104"}, {"glow", "flow", "noise"}}}};
        // her props' code map on the pouch, whose shader draws every material of it as foil: all but her film become its plain one
        const std::string PROPS_PLAIN_COMPONENT = "component6", PROPS_PLAIN_ROLE = "propsDetail", PROPS_PLAIN_NAME = "PropsDetailPlain";

        template <typename T>
        bool has(const std::vector<T>& items, const T& item) {
            return std::find(items.begin(), items.end(), item) != items.end();
        }

        template <typename V>
        const V& at(const L::Ordered<V>& table, const std::string& key) {
            for (const auto& [k, v] : table) {
                if (k == key) {
                    return v;
                }
            }
            throw std::out_of_range("LynaeList: no entry '" + key + "'");
        }

        std::string trim(const std::string& value) {
            return std::string(StringTools::strip(value));
        }

        // The sections a GraphCreate writes, built when it runs and kept as long as the edit: GraphCreate borrows them
        std::function<std::vector<Section*>(std::size_t)> owned(std::function<std::vector<std::unique_ptr<Section>>(std::size_t)> build) {
            auto kept = std::make_shared<std::vector<std::unique_ptr<Section>>>();
            return [build = std::move(build), kept](std::size_t group) {
                std::vector<Section*> sections;
                for (std::unique_ptr<Section>& section : build(group)) {
                    sections.push_back(section.get());
                    kept->push_back(std::move(section));
                }
                return sections;
            };
        }

        // the one file the mod binds a role with wherever its component draws
        std::optional<std::string> onlyFile(IniFile* iniFile, const Rows& rows, const std::optional<Z3Predicate>& where) {
            if (rows.empty()) {
                return std::nullopt;
            }
            for (const auto& row : rows) {
                if (row.value != rows[0].value) {
                    return std::nullopt;
                }
            }
            return C::covers(rows, where) ? iniFile->resourcePath(rows[0].value) : std::nullopt;
        }
    }


    // ============================================================================================================ the table

    WWMIList::Table LynaeList::table() {
        L::Table t;
        t.source = ModTypeId::Lynae;
        t.target = ModTypeId::LynaePeppermint;
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component3"}, {"component5", "component6"}, {"component6", "component5"}, {"component7", "component7"}};
        t.sameFile = {"component4"};

        // her own parts on her own component's registers (her own shaders draw them); her props on the skin's hip pouch, her
        // foil where the pouch reads its own; the reroutes: her tights as her lower body, her jacket's and props' film by her
        // film shader (her jacket's)
        const std::vector<L::Role> LOWER = {"lowerNormal", "lowerMask", "lowerDetail", "lowerDiffuse", "filmFoil", "lowerSheer"};
        const std::vector<L::Role> JACKET = {"jacketNormal", "jacketMask", "jacketDetail", "jacketDiffuse", "filmFoil"};
        const std::vector<L::Role> PROPS_ON_POUCH = {{"propsNormal", "pouchNormal"}, {"propsMask", "pouchMask"}, {"propsDetail", "pouchDetail"},
                                                     {"propsDiffuse", "pouchDiffuse"}, {"filmFoil", "pouchFoil"}};
        const std::vector<L::Role> PROPS_ON_JACKET = {{"propsNormal", "jacketNormal"}, {"propsMask", "jacketMask"}, {"propsDetail", "jacketDetail"},
                                                      {"propsDiffuse", "jacketDiffuse"}, {"filmFoil", "filmFoil"}};
        const std::string S = "Lynae", T = "LynaePeppermint";
        t.main = {{"component0", {S, "component0", {"bangsMask", "bangsDiffuse", "hairShadeRamp", "bangsStrand"}}},
                  {"component1", {S, "component1", {"hairMask", "hairDiffuse", "hairRamp", "hairShadeRamp", "hairStrand"}}},
                  {"component2", {T, "component2", {"faceDiffuse"}}},
                  {"component3", {S, "component3", {"upperNormal", "upperMask", "upperDetail", "upperDiffuse"}}},
                  {"component4", {S, "component4", LOWER}},
                  {"component5", {S, "component5", JACKET}},
                  {"component6", {T, "component5", PROPS_ON_POUCH}},
                  {"component7", {T, "component7", {"eyeIris", "eyeMask", "eyeDiffuse"}}},
                  {"component104", {S, "component4", LOWER}},
                  {"component105", {S, "component5", JACKET}},
                  {"component106", {S, "component5", PROPS_ON_JACKET}}};
        t.other = {{"component0", {{"other", {"bangsDiffuse"}}}}, {"component1", {{"other", {"hairDiffuse"}}}},
                   {"component3", {{"other", {"upperDiffuse"}}}}, {"component4", {{"other", {{"lowerDiffuse", "upperDiffuse"}}}}},
                   {"component5", {{"other", {"jacketDiffuse"}}}}, {"component6", {{"other", {{"propsDiffuse", "pouchDiffuse"}}}}},
                   {"component7", {{"other", {"eyeMask"}}}}, {"component105", {{"other", {{"jacketDiffuse", "pouchDiffuse"}}}}},
                   {"component106", {{"other", {{"propsDiffuse", "pouchDiffuse"}}}}}};
        t.gameLeft = {"eyeIris", "eyeMask", "eyeDiffuse"};      // her eyes', which the skin draws with its own
        t.extraDownloads = {"ramp"};

        // DRAW REROUTES, a second section in the mod's own file: the source component, the target slot, the code map's role,
        // the flag (MaterialCodes), the share of a draw's vertices on flagged texels that takes it, and whether her game code
        // map stands in for a mod without one
        t.reroutes = {{"component104", {"component4", "component3", "lowerDetail", "tights", 0.01, false}},
                      {"component105", {"component5", "component5", "jacketDetail", "film", 0.5, false}},
                      {"component106", {"component6", "component5", "propsDetail", "film", 0.5, true}}};
        t.influences = 8;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "upper body"},
                          {"component4", "lower body"}, {"component5", "hip pouch"}, {"component6", "jacket"}, {"component7", "eyes"}};
        return t;
    }


    // ======================================================================================================== her own steps

    WWMIList::Own LynaeList::own() {
        L::Own own;

        own.derive = [](L::Names& n) {
            n.fileGraphs.emplace_back(0, "", "shaderBuffers");
            n.fileGraphs.emplace_back(0, "", "shapeKeyFiles");
            for (const auto& [c, shader] : OWN_SHADERS) {
                n.ownShaderOf[shader.component] = shader.game;
            }
        };

        //   callsRabbitFX: the components whose sections run RabbitFX's SetTextures
        own.parserFacts = [](L::ParserRun& run, L::Steps& steps) {
            steps.push_back(run.named("callsRabbitFX", Apply::of<Rows>({IniParseRows::Objs}, [](const Rows& rows) {
                L::ObjSet calls;
                for (const std::string& c : RABBITFX) {
                    if (!C::rowsOf(rows, ModObj("", c), K::Run, K::RabbitFXSetTexturesPath).empty()) {
                        calls.insert(ModObj("", c));
                    }
                }
                return calls;
            }, "callsRabbitFX")));
        };

        own.parserEnd = [](L::ParserRun& run, L::Steps& steps) {
            IniFile* iniFile = run.iniFile;
            const ModType& S = *run.source;
            const L::Table& table = *run.table;
            const L::Names& n = *run.names;
            const std::string SOURCE = n.source;
            const std::optional<Version> FROM = run.from;

            // ---- the draws each reroute takes: of its source component, the ones with more than its share of vertices on
            //      texels of its code map carrying its flag -- the one file the mod binds the code map's role with wherever the
            //      component draws, else (a reroute that says so) her game code map, fetched as a download is (none with
            //      downloads disabled)
            steps.push_back(run.named("codeMaps", Apply::of<L::Bindings, L::Where, L::ObjSet, L::Draws>({"bindings", "drawnWhere", "undrawn", "draws"},
                    [iniFile, &S, &table, SOURCE, FROM](const L::Bindings& bindings, const L::Where& where, const L::ObjSet& undrawn, const L::Draws& draws) {
                CodeMaps codeMaps;
                for (const auto& [r, reroute] : table.reroutes) {
                    const ModObj obj("", reroute.component);
                    const auto bound = bindings.find({reroute.component, reroute.codeRole});
                    const auto whereOf = where.find(obj);
                    std::optional<std::string> path = onlyFile(iniFile, bound == bindings.end() ? Rows{} : bound->second,
                                                               whereOf == where.end() ? std::nullopt : whereOf->second);
                    const auto drawsOf = draws.find(obj);
                    const std::optional<std::string> h = S.hashes->get({SOURCE, reroute.codeRole}, FROM, false);
                    if (!path.has_value() && reroute.gameMap && undrawn.count(obj) == 0 && drawsOf != draws.end() && !drawsOf->second.empty()
                            && iniFile->downloadMode != DownloadMode::Disabled && h.has_value()) {
                        FileDownload download(DownloadTools::url("WuWa", SOURCE, DownloadTools::versionFolder(*S.hashes->versionOf(*h, {SOURCE, reroute.codeRole})),
                                                                 SOURCE, "Texture" + *h, FileExt::DDS),
                                              DownloadTools::fixedFileName(SOURCE, std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(reroute.codeRole[0])))) + reroute.codeRole.substr(1), FileExt::DDS));
                        path = std::get<0>(download.get(FileService::pathToStr(std::filesystem::temp_directory_path() / "AGRemapGameTextures")));
                    }
                    codeMaps[r] = path;
                }
                return codeMaps;
            }, "codeMaps")));
            steps.push_back(run.named("coverage", Apply::of<>({}, [iniFile]() {
                const std::optional<std::string> index = iniFile->resourcePath(K::WWMIIndexBuffer), texcoord = iniFile->resourcePath(K::WWMITexcoordBuffer),
                                                 position = iniFile->resourcePath(K::WWMIPositionBuffer);
                if (!index.has_value() || !texcoord.has_value() || !position.has_value()) {
                    return Coverage();
                }
                return Coverage(std::make_shared<DrawUVCoverage>(DrawUVCoverage::ofMesh(*index, *texcoord,
                    static_cast<std::size_t>(std::filesystem::file_size(FileService::strToPath(*position)) / WWMIBlend::PositionStride))));
            }, "coverage")));
            steps.push_back(run.named("rerouteDraws", Apply::of<Coverage, CodeMaps, L::ObjSet, L::Draws>({"coverage", "codeMaps", "undrawn", "draws"},
                    [&S, &table, FROM](const Coverage& coverage, const CodeMaps& codeMaps, const L::ObjSet& undrawn, const L::Draws& draws) {
                L::ByComponent splits;
                for (const auto& [r, reroute] : table.reroutes) {
                    const ModObj obj("", reroute.component);
                    const auto map = codeMaps.find(r);
                    if (coverage == nullptr || map == codeMaps.end() || !map->second.has_value() || undrawn.count(obj) > 0) {
                        continue;
                    }
                    TextureFile tex(*map->second);
                    tex.open();
                    if (!tex.hasImage()) {
                        continue;
                    }
                    const std::vector<std::uint8_t> codes = tex.shaderChannel(0);
                    const long long bit = S.required(&ModType::getMaterialCode, "getMaterialCode", reroute.component, reroute.codeRole + ".flags." + reroute.flag, FROM);
                    const long long w = tex.getWidth();
                    const std::vector<std::string>& drawn = draws.at(obj);
                    std::vector<IniParseData::DrawRange> ranges;
                    for (const std::string& v : drawn) {
                        ranges.push_back(*IniParseData::drawRangeOf(v));
                    }
                    const auto covered = coverage->coveredRanges(ranges, tex.getWidth(), tex.getHeight(),
                        [&codes, w, bit](long long x, long long y) { return (codes[y * w + x] & bit) != 0; }, reroute.share);
                    const std::set<IniParseData::DrawRange> taken(covered.begin(), covered.end());
                    std::vector<std::string>& out = splits[r];
                    for (const std::string& v : drawn) {
                        if (taken.count(*IniParseData::drawRangeOf(v))) {
                            out.push_back(v);
                        }
                    }
                }
                return splits;
            }, "splits")));

            //   drawsOf: each target section's draws -- a reroute's, the ones it takes; its component's, the rest; drawn: those
            //   with any
            steps.push_back(run.named("drawsOf", Apply::of<L::Draws, L::ByComponent>({"draws", "splits"}, [&n, &table](const L::Draws& draws, const L::ByComponent& splits) {
                L::ByComponent drawsOf;
                for (const auto& [c, slot] : n.slotOf) {
                    const auto split = splits.find(c);
                    if (std::any_of(table.reroutes.begin(), table.reroutes.end(), [&c](const auto& r) { return r.first == c; })) {
                        drawsOf[c] = split == splits.end() ? std::vector<std::string>{} : split->second;
                        continue;
                    }
                    std::vector<std::string>& out = drawsOf[c];
                    for (const std::string& v : draws.at(ModObj("", c))) {
                        const bool taken = std::any_of(n.reroutesOf.at(c).begin(), n.reroutesOf.at(c).end(), [&splits, &v](const std::string& r) {
                            const auto s = splits.find(r);
                            return s != splits.end() && has(s->second, v);
                        });
                        if (!taken) {
                            out.push_back(v);
                        }
                    }
                }
                return drawsOf;
            }, "drawsOf")));
            steps.push_back(run.named("drawn", Apply::of<L::ByComponent, L::ObjSet>({"drawsOf", "undrawn"}, [&n](const L::ByComponent& drawsOf, const L::ObjSet& undrawn) {
                L::ObjSet drawn;
                for (const auto& [c, slot] : n.slotOf) {
                    if (undrawn.count(ModObj("", n.sourceOf.at(c))) == 0 && !drawsOf.at(c).empty()) {
                        drawn.insert(ModObj("", c));
                    }
                }
                return drawn;
            }, "drawn")));

            // ---- RabbitFX's routing on a part her own shader draws, per register ps-t0..t3: the tag of the one file the mod
            //      binds the role with wherever the component draws, else of her game texture (DrawPasses, TextureDescs)
            steps.push_back(run.named("rabbitFXFlags", Apply::of<L::Bindings, L::Where, L::ObjSet, L::SourceRegs>({"bindings", "drawnWhere", "callsRabbitFX", "sourceRegs"},
                    [iniFile, &S, FROM](const L::Bindings& bindings, const L::Where& where, const L::ObjSet& calls, const L::SourceRegs& sourceRegs) {
                Flags flags;
                for (const ModObj& obj : calls) {
                    std::array<int, 4> tags{};
                    for (std::size_t i = 0; i < RabbitFX::Registers.size(); ++i) {
                        const std::string& reg = RabbitFX::Registers[i];
                        const auto desc = S.required(&ModType::getTextureDesc, "getTextureDesc",
                            S.required(&ModType::getDrawPass, "getDrawPass", obj.second, "main." + reg, FROM), FROM);
                        tags[i] = std::apply([](const auto&... d) { return RabbitFX::tagOf(d...); }, desc);
                        for (const auto& [r, role] : sourceRegs.at(obj.second)) {
                            if (r != reg) {
                                continue;
                            }
                            const auto bound = bindings.find({obj.second, role});
                            const auto whereOf = where.find(obj);
                            const std::optional<std::string> path = onlyFile(iniFile, bound == bindings.end() ? Rows{} : bound->second,
                                                                             whereOf == where.end() ? std::nullopt : whereOf->second);
                            if (path.has_value()) {
                                tags[i] = RabbitFX::textureTag(*path);
                            }
                            break;
                        }
                    }
                    flags[obj] = RabbitFX::routingFlags(tags);
                }
                return flags;
            }, "rabbitFXFlags")));
        };

        own.fixer = [](L::FixerRun& run) {
            const ModType& S = *run.source;
            const ModType& T = *run.target;
            const L::Table& table = *run.table;
            const L::Names& n = *run.names;
            const std::string TARGET = n.target;
            const std::optional<Version> FROM = run.from, TO = run.to;
            Z3Context* z3 = run.z3;
            IniFile* iniFile = run.iniFile;
            const auto fixName = [TARGET](const std::string& name) { return N::getRemapFixName(name, TARGET); };
            const std::string MESH_FOLDER = run.meshFolder;
            const auto join = [MESH_FOLDER](const std::string& file) { return MESH_FOLDER.empty() ? file : MESH_FOLDER + "/" + file; };
            const auto element = [join, TARGET](const std::string& name, const std::string& ext) { return join(N::getRemapElementName("", name, TARGET) + ext); };
            const auto slotOf = [&n](const std::string& c) { return at(n.slotOf, c); };
            const auto slots = [&table](const std::string& c) { return at(table.slots, c); };
            const L::ObjSet& drawn = run.found<L::ObjSet>("drawn");
            const L::ByComponent& drawsOf = run.found<L::ByComponent>("drawsOf");

            // what her own shaders bind: the stash of a hidden slot's game textures, her shaders' constants, each shader's
            // lines (her ramp downloaded, the skin's matcap, the stash), each own-shader draw's list; RabbitFX kept on a part
            // her shader draws that calls it; the stash in the hidden slot's section where a section reading it draws
            std::map<std::string, std::string> STASH;
            for (const auto& [slot, stashed] : STASHED) {
                for (const std::string& role : stashed.second) {
                    const std::string reg = T.required(&ModType::getTextureRegister, "getTextureRegister", slot, role, TO);
                    STASH[reg] = K::Resource + fixName("Stash" + std::to_string(n.number.at(slot)) + N::getRegTag(reg));
                }
            }
            std::map<std::string, std::map<std::string, std::vector<std::uint32_t>>> CBS;
            std::map<std::string, std::vector<Pair>> SHADER_LINES;
            for (const auto& [c, shader] : OWN_SHADERS) {
                CBS[c] = S.getGameShaderBuffers(shader.game, FROM);
                for (const std::string& read : shader.reads) {
                    const std::string reg = S.required(&ModType::getTextureRegister, "getTextureRegister", shader.component, read, FROM);
                    const std::string& how = SHADER_READS.at(read);
                    if (how == "download") {
                        SHADER_LINES[c].emplace_back(reg, at(n.download, read));
                    } else if (how == "skin") {
                        SHADER_LINES[c].emplace_back(reg, K::Ref + " " + T.required(&ModType::getTextureRegister, "getTextureRegister", slotOf(c), read, TO));
                    } else {
                        const auto stashed = std::find_if(STASHED.begin(), STASHED.end(), [&c](const auto& s) { return has(s.second.first, c); });
                        SHADER_LINES[c].emplace_back(reg, K::Ref + " " + STASH.at(T.required(&ModType::getTextureRegister, "getTextureRegister", stashed->first, read, TO)));
                    }
                }
            }
            std::map<Pair, std::string> DRAW_LIST;
            for (const auto& [c, shader] : OWN_SHADERS) {
                const std::vector<std::string>& values = drawsOf.at(c);
                for (std::size_t i = 0; i < values.size(); ++i) {
                    DRAW_LIST[{c, values[i]}] = fixName(K::CommandList + shader.name + std::to_string(n.number.at(c)) + "Draw" + std::to_string(i));
                }
            }
            const L::ObjSet& calls = run.found<L::ObjSet>("callsRabbitFX");
            for (const std::string& c : RABBITFX) {
                if (calls.count(ModObj("", c))) {
                    run.keepsRabbitFX.insert(c);
                }
            }
            for (const auto& [slot, stashed] : STASHED) {
                if (std::none_of(stashed.first.begin(), stashed.first.end(), [&drawn](const std::string& c) { return drawn.count(ModObj("", c)) > 0; })) {
                    continue;
                }
                for (const std::string& role : stashed.second) {
                    const std::string reg = T.required(&ModType::getTextureRegister, "getTextureRegister", slot, role, TO);
                    run.stashedOf[slot].emplace_back(STASH.at(reg), K::Ref + " " + reg);
                }
            }
            for (const auto& [c, shader] : OWN_SHADERS) {
                run.boundGraphs.emplace_back(0, "shader", c);
            }
            run.fixGraphs.emplace_back(0, "", "stash");
            run.fixGraphs.emplace_back(0, "", "shaderBackups");
            run.fixGraphs.emplace_back(0, "", "texEdit");
            for (const auto& [c, shader] : OWN_SHADERS) {
                run.fixGraphs.emplace_back(0, "shader", c);
            }
            for (const std::string& c : RABBITFX) {
                run.fixGraphs.emplace_back(0, "rabbitFXPin", c);
            }

            const auto named = [&run](const std::string& name, auto step) { return run.named(name, std::move(step)); };
            const auto apply = [&run](auto made) { const std::string into = made->into; return run.named(into, std::move(made)); };   // 'into' first: an argument may be moved from before another is read
            const auto keep = [&run](auto edit) { return run.keep(std::move(edit)); };
            const auto reg = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit)))); };
            const auto anchor = [&run](std::vector<std::string> keys, RegAnchorAdd<>::Adder adder) -> GraphGroupEdit<>::PartEdit* {
                return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::make_unique<RegAnchorAdd<>>(std::move(keys), std::move(adder), RegAnchorAdd<>::Placement::Replace))));
            };
            const auto edit = [](GraphGroupEdit<>::IniEdits edits) { return std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(edits)}); };
            const auto config = TemplateFixer::resEditConfig();
            const ResRegCollect<>::ResPredicate SKIPS = ResRegCollect<>::skipsKeywords();

            L::FixerHooks hooks;

            // ---- her files beside the mod's mesh: the shape keys in the skin's order; her shaders' constants and code
            hooks.files = [=, &run, &S](L::Steps& steps) {
                steps.push_back(apply(Apply::of<>({}, [iniFile, &run, &S, fixName, element, TARGET, FROM, TO]() {
                    Files files;
                    const std::vector<std::string> names = {"ShapeKeyOffset", "ShapeKeyVertexId", "ShapeKeyVertexOffset"};
                    for (const std::string& name : names) {
                        if (run.parser->parseData().firstCollected(IniParseRows::Declared, K::Resource + name + "Buffer", K::Filename) == nullptr) {
                            return files;
                        }
                    }
                    WWMIShapeKeys::Files keys;
                    keys.offsets = iniFile->resourcePath(K::Resource + "ShapeKeyOffsetBuffer").value_or("");
                    keys.vertexIds = iniFile->resourcePath(K::Resource + "ShapeKeyVertexIdBuffer").value_or("");
                    keys.vertexOffsets = iniFile->resourcePath(K::Resource + "ShapeKeyVertexOffsetBuffer").value_or("");
                    const std::vector<std::tuple<std::string, std::string, std::string, std::vector<std::uint8_t> WWMIShapeKeys::Bytes::*>> made = {
                        {"ShapeKeyVertexId", K::FormatR32UInt, "4", &WWMIShapeKeys::Bytes::vertexIds},
                        {"ShapeKeyVertexOffset", "DXGI_FORMAT_R16_FLOAT", "2", &WWMIShapeKeys::Bytes::vertexOffsets},     // no IniKeywords yet
                        {"ShapeKeyOffset", "DXGI_FORMAT_R32G32B32A32_UINT", "16", &WWMIShapeKeys::Bytes::offsets}};      // no IniKeywords yet
                    for (const auto& [name, format, stride, field] : made) {
                        FileAddCreate<>::File file;
                        file.keys = {{K::Type, K::Buffer}, {K::Format, format}, {K::Stride, stride}};
                        file.file = element(name, ".buf");
                        file.makeBytes = [keys, field = field, &S, TARGET, FROM, TO]() {
                            return WWMIShapeKeys::reordered(keys, S.required(&ModType::getShapeKeyRemap, "getShapeKeyRemap", TARGET, FROM, TO)).*field;
                        };
                        files[K::Resource + fixName(name + "Buffer")] = std::move(file);
                    }
                    return files;
                }, "shapeKeyFiles")));
                steps.push_back(apply(Apply::of<L::ObjSet>({"drawn"}, [CBS, fixName, element](const L::ObjSet& drawn) {
                    Files files;
                    for (const auto& [c, shader] : OWN_SHADERS) {
                        if (drawn.count(ModObj("", c)) == 0) {
                            continue;
                        }
                        for (const auto& [reg, words] : CBS.at(c)) {
                            FileAddCreate<>::File file;
                            file.keys = {{K::Type, K::Buffer}, {K::Format, K::FormatR32G32B32A32FloatDxgi}};
                            file.file = element(shader.name + N::getRegTag(reg), ".buf");
                            for (std::uint32_t word : words) {
                                for (int b = 0; b < 4; ++b) {
                                    file.bytes.push_back(static_cast<std::uint8_t>((word >> (8 * b)) & 0xFF));
                                }
                            }
                            files[K::Resource + fixName(shader.name + N::getRegTag(reg))] = std::move(file);
                        }
                    }
                    return files;
                }, "shaderBuffers")));
                steps.push_back(apply(Apply::of<L::ObjSet>({"drawn"}, [&S, element, FROM](const L::ObjSet& drawn) {
                    Sources sources;
                    for (const auto& [c, shader] : OWN_SHADERS) {
                        if (drawn.count(ModObj("", c)) > 0) {
                            const std::string code = S.required(&ModType::getGameShader, "getGameShader", shader.game, FROM);
                            sources[element(shader.name, ".hlsl")] = std::vector<std::uint8_t>(code.begin(), code.end());
                        }
                    }
                    return sources;
                }, "shaderSources")));
                steps.push_back(apply(Apply::of<>({}, [fixName]() {
                    return Backups(std::make_shared<CustomShaderBackups>([fixName](const std::string& reg) { return K::Resource + fixName("ShaderBackup" + N::getRegTag(reg)); }));
                }, "backups")));
            };

            // ---- each own draw through the list of the section that takes it (a reroute's, else its own) where that
            //      section's shader draws it; RabbitFX pinned to her routing after the mod's call, on a part her own shader
            //      draws (rabbitFXFlags)
            hooks.calls = [=, &run, &n, &T](L::Steps& steps) {
                const L::Roots& roots = run.found<L::Roots>("roots");
                GraphGroupEdit<>::IniEdits lists;
                for (const ModObj& obj : n.sourceObjs) {
                    const std::string c = obj.second;
                    auto* add = keep(std::make_unique<RegAnchorAdd<>>(std::vector<std::string>{K::DrawIndexed}, [&n, DRAW_LIST, c](const std::string& key, const std::string& value) {
                        std::vector<std::string> takers = n.reroutesOf.at(c);
                        takers.push_back(c);
                        for (const std::string& d : takers) {
                            const auto list = DRAW_LIST.find({d, trim(value)});
                            if (list != DRAW_LIST.end()) {
                                return std::optional<std::vector<Pair>>({{K::Run, list->second}});
                            }
                        }
                        return std::optional<std::vector<Pair>>({{key, value}});
                    }, RegAnchorAdd<>::Placement::Replace));
                    const std::set<std::string> rootsOf = roots.at(obj);
                    lists.edits[obj].push_back(keep(std::make_unique<RegPartEdit<>>(add, [rootsOf](const std::string& section) { return rootsOf.count(section) > 0; })));
                }
                steps.push_back(named("textureListCalls", edit(std::move(lists))));

                GraphGroupEdit<>::IniEdits pins;
                for (const std::string& c : RABBITFX) {
                    const std::string pin = fixName(K::CommandList + "RabbitFXPin" + std::to_string(n.number.at(c)));
                    pins.edits[ModObj("", c)].push_back(anchor({K::Run}, [pin](const std::string& key, const std::string& value) {
                        return StringTools::toLower(trim(value)) == StringTools::toLower(K::RabbitFXSetTexturesPath)
                            ? std::optional<std::vector<Pair>>({{key, value}, {K::Run, pin}}) : std::nullopt;
                    }));
                }
                auto pin = edit(std::move(pins));
                pin->onlyObjsIn = "callsRabbitFX";
                steps.push_back(named("rabbitFXPin", std::move(pin)));
                for (const std::string& c : RABBITFX) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "rabbitFXPin", c), nullptr);
                    create->z3 = z3;
                    create->onlyWhen = "callsRabbitFX";
                    create->onlyWhenKey = ModObj("", c);
                    create->sectionsOf = owned([&run, &n, &T, z3, fixName, slots, TO, c](std::size_t) {
                        const std::array<int, 4>& flags = run.found<Flags>("rabbitFXFlags").at(ModObj("", c));
                        std::vector<Pair> keys;
                        for (std::size_t i = 0; i < flags.size(); ++i) {
                            keys.emplace_back(RabbitFX::FlagKeys[i], std::to_string(flags[i]));
                        }
                        std::vector<std::unique_ptr<Section>> sections;
                        sections.push_back(SectionText(*z3, fixName(K::CommandList + "RabbitFXPin" + std::to_string(n.number.at(c))))
                            .open(W::passGuard(T, slots(c), "main", TO)).keys(keys).close().build());
                        return sections;
                    });
                    steps.push_back(named("rabbitFXPin", std::move(create)));
                }
            };

            // ---- the stash of a hidden slot a drawn shader of hers reads; each draw her own shader draws: a list running it
            //      on the slot's pass, saving and putting back what it sets, and drawing plainly elsewhere (a reroute kept off
            //      the other pass: not there); one with her own culling only where the draw has a render target (o3)
            hooks.sections = [=, &run, &n, &T](L::Steps& steps) {
                auto stash = std::make_unique<GraphCreate<>>(GraphId(0, "", "stash"), nullptr);
                stash->z3 = z3;
                stash->onlyWith = n.sourceObjs;
                stash->sectionsOf = owned([&run, &T, z3, STASH, TO](std::size_t) {
                    const L::ObjSet& drawn = run.found<L::ObjSet>("drawn");
                    std::vector<std::unique_ptr<Section>> sections;
                    for (const auto& [slot, stashed] : STASHED) {
                        if (std::none_of(stashed.first.begin(), stashed.first.end(), [&drawn](const std::string& c) { return drawn.count(ModObj("", c)) > 0; })) {
                            continue;
                        }
                        std::vector<std::string> regs;
                        for (const std::string& role : stashed.second) {
                            regs.push_back(T.required(&ModType::getTextureRegister, "getTextureRegister", slot, role, TO));
                        }
                        for (const auto& [r, name] : STASH) {
                            if (has(regs, r)) {
                                sections.push_back(SectionText(*z3, name).build());
                            }
                        }
                    }
                    return sections;
                });
                steps.push_back(named("skeleton", std::move(stash)));

                for (const auto& [c, shader] : OWN_SHADERS) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "shader", c), nullptr);
                    create->z3 = z3;
                    create->onlyWith = {ModObj("", n.sourceOf.at(c))};
                    create->sectionsOf = owned([&run, &n, &T, z3, fixName, element, slotOf, CBS, SHADER_LINES, TO, c = c, shader = shader](std::size_t) {
                        std::vector<std::unique_ptr<Section>> sections;
                        const std::vector<std::string>& values = run.found<L::ByComponent>("drawsOf").at(c);
                        const bool offOther = has(OFF_OTHER, c);
                        for (std::size_t i = 0; i < values.size(); ++i) {
                            const std::string& value = values[i];
                            const IniParseData::DrawRange range = *IniParseData::drawRangeOf(value);
                            const std::string offPass = fixName(K::CommandList + "OffPass" + std::to_string(n.number.at(c)) + "Draw" + std::to_string(range.first) + "_" + std::to_string(range.second));
                            WS::ShaderDraw draw;
                            draw.name = [fixName, shader, number = n.number.at(c), i](const std::string& kind, const std::string& suffix) {
                                return fixName(kind + shader.name + std::to_string(number) + "Draw" + std::to_string(i) + suffix);
                            };
                            draw.draw = value;
                            draw.onPlan = W::passGuard(T, slotOf(c), "main", TO);
                            draw.onlyWith = shader.cull.has_value() ? K::WWMIColourTarget : "";
                            draw.fallback = offOther ? Pair(K::Run, offPass) : Pair(K::DrawIndexed, value);
                            WS::KVPs pass = {{K::Ps, element(shader.name, ".hlsl")}};
                            for (const auto& [reg, words] : CBS.at(c)) {
                                pass.emplace_back(reg, K::Resource + fixName(shader.name + N::getRegTag(reg)));
                                draw.assigned.emplace_back(reg, "");
                            }
                            pass.insert(pass.end(), SHADER_LINES.at(c).begin(), SHADER_LINES.at(c).end());
                            draw.assigned.insert(draw.assigned.end(), SHADER_LINES.at(c).begin(), SHADER_LINES.at(c).end());
                            if (shader.cull.has_value()) {
                                pass.insert(pass.end(), {{K::BlendState, "disable"}, {K::RasterizerStateMerge, "true"}, {K::Cull, *shader.cull}});
                            }
                            draw.passes = {pass};
                            for (std::unique_ptr<Section>& section : WS::shaderDrawSections(*z3, draw, *run.found<Backups>("backups"))) {
                                sections.push_back(std::move(section));
                            }
                            if (offOther) {
                                sections.push_back(SectionText(*z3, offPass).open(W::passGuard(T, slotOf(c), "other", TO, true)).key(K::DrawIndexed, value).close().build());
                            }
                        }
                        return sections;
                    });
                    steps.push_back(named("shaderDraws", std::move(create)));
                }

                auto backups = std::make_unique<GraphCreate<>>(GraphId(0, "", "shaderBackups"), nullptr);
                backups->z3 = z3;
                backups->onlyWith = n.sourceObjs;
                backups->sectionsOf = owned([&run](std::size_t) {
                    const Backups& made = run.found<Backups>("backups");
                    std::vector<std::unique_ptr<Section>> sections;
                    for (const std::string& r : made->registers()) {
                        sections.push_back(made->section(r));
                    }
                    return sections;
                });
                steps.push_back(named("shaderBackups", std::move(backups)));
            };

            // ---- her props' code map on the pouch; her shaders' constants and code; the shape keys in the skin's order
            hooks.resources = [=, &run, &n, &S, &T](L::Steps& steps) {
                const L::LineRegs& lines = run.found<L::LineRegs>("lines");
                const long long film = S.required(&ModType::getMaterialCode, "getMaterialCode", PROPS_PLAIN_COMPONENT, PROPS_PLAIN_ROLE + ".flags.film", FROM);
                const long long material = S.required(&ModType::getMaterialCode, "getMaterialCode", PROPS_PLAIN_COMPONENT, PROPS_PLAIN_ROLE + ".material", FROM);
                const long long plain = T.required(&ModType::getMaterialCode, "getMaterialCode", slots(PROPS_PLAIN_COMPONENT), std::string("pouchDetail.material.plain"), TO);
                std::vector<std::uint8_t> codes;
                for (long long code = 0; code < 256; ++code) {
                    codes.push_back(static_cast<std::uint8_t>((code & film) ? code : (code & ~material) | plain));
                }
                ChannelMapFilter filter = ChannelMapFilter::codeMap(std::move(codes));
                auto editor = std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{[filter](TextureFile& tex) mutable { filter.transform(tex); }});
                auto* replace = keep(std::make_unique<TexReplace<>>(GraphId(0, "", "texEdit"), editor, config, "resourceRemapTexEdit", PROPS_PLAIN_NAME));
                auto texEdits = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"texEdit", replace}});
                for (const auto& [c, kind] : n.lists) {
                    if (c != PROPS_PLAIN_COMPONENT) {
                        continue;
                    }
                    const GraphId graph(0, "list" + kind, c);
                    std::vector<std::string>& regs = texEdits->extraSrcRegs[graph];
                    for (const auto& [c2, kind2, r, role] : lines) {
                        if (c2 == c && kind2 == kind && role == PROPS_PLAIN_ROLE) {
                            regs.push_back(r);
                        }
                    }
                    texEdits->resPredicates[graph] = SKIPS;
                }
                steps.push_back(named("texEdits", std::move(texEdits)));

                auto* buffers = keep(std::make_unique<FileAddCreate<>>(GraphId(0, "", "shaderBuffers"), Files{}, config));
                buffers->filesVariable = "shaderBuffers";
                auto shaderBuffers = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"shaderBuffer", buffers}});
                auto* sources = keep(std::make_unique<FileRefAdd<>>(Sources{}, config));
                sources->filesVariable = "shaderSources";
                auto shaderSources = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"shaderSource", sources}});
                for (const auto& [c, shader] : OWN_SHADERS) {
                    const GraphId graph(0, "shader", c);
                    std::vector<std::string>& regs = shaderBuffers->extraSrcRegs[graph];
                    for (const auto& [r, words] : CBS.at(c)) {
                        regs.push_back(r);
                    }
                    shaderBuffers->resPredicates[graph] = SKIPS;
                    shaderSources->srcRegs[graph] = K::Ps;
                    shaderSources->resPredicates[graph] = SKIPS;
                }
                steps.push_back(named("shaderFiles", std::move(shaderBuffers)));
                steps.push_back(named("shaderFiles", std::move(shaderSources)));

                const std::vector<Pair> shapeKeyRegs = {{K::WWMIShapeKeyOffsetReg, "ShapeKeyOffset"}, {K::WWMIShapeKeyVertexIdReg, "ShapeKeyVertexId"},
                                                        {K::WWMIShapeKeyVertexOffsetReg, "ShapeKeyVertexOffset"}};
                std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> vals;
                for (const auto& [r, name] : shapeKeyRegs) {
                    vals.emplace_back(r, RegNewVals<>::NewVal(K::Resource + fixName(name + "Buffer")));
                }
                GraphGroupEdit<>::IniEdits shapeKeys;
                shapeKeys.edits[ModObj("", "shapekeyOffsets")].push_back(reg(std::make_unique<RegNewVals<>>(std::move(vals))));
                steps.push_back(named("shapeKeys", edit(std::move(shapeKeys))));
                auto* keysFiles = keep(std::make_unique<FileAddCreate<>>(GraphId(0, "", "shapeKeyFiles"), Files{}, config));
                keysFiles->filesVariable = "shapeKeyFiles";
                auto keysCollect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"shapeKeys", keysFiles}});
                keysCollect->extraSrcRegs[GraphId(0, "", "shapekeyOffsets")] = {K::WWMIShapeKeyOffsetReg, K::WWMIShapeKeyVertexIdReg, K::WWMIShapeKeyVertexOffsetReg};
                steps.push_back(named("shapeKeys", std::move(keysCollect)));
            };

            // ---- each reroute's section: none where it takes no draw; else its own lists and its slot's merge in place of
            //      its component's (no list where it has none), and only the draws it takes -- which its component's section
            //      drops
            hooks.remapped = [=, &run, &n, &table](L::Steps& steps) {
                for (const auto& [r, reroute] : table.reroutes) {
                    const ModObj target = n.targetObj.at(r);
                    auto filter = std::make_unique<GraphFilter<>>(std::vector<GraphId>{GraphId(0, target.first, target.second)},
                        [&run, r = r](const auto&, const auto&, std::size_t) {
                            const L::ByComponent& splits = run.found<L::ByComponent>("splits");
                            const auto split = splits.find(r);
                            return split != splits.end() && !split->second.empty();
                        });
                    filter->removeEmptied = true;
                    steps.push_back(named("reroutes", std::move(filter)));
                }
                std::vector<std::string> kinds;
                for (const auto& [c, kind] : n.lists) {
                    if (!has(kinds, kind)) {
                        kinds.push_back(kind);
                    }
                }
                for (const auto& [r, reroute] : table.reroutes) {
                    for (const std::string& kind : kinds) {
                        const auto from = n.listName.find({reroute.component, kind});
                        if (from == n.listName.end()) {
                            continue;
                        }
                        for (const bool hasList : {true, false}) {
                            GraphGroupEdit<>::IniEdits edits;
                            edits.edits[n.targetObj.at(r)].push_back(anchor({K::Run}, [&n, r = r, kind, hasList, list = from->second](const std::string& key, const std::string& value) {
                                if (trim(value) != list) {
                                    return std::optional<std::vector<Pair>>();
                                }
                                return hasList ? std::optional<std::vector<Pair>>({{key, n.listName.at({r, kind})}}) : std::optional<std::vector<Pair>>(std::vector<Pair>{});
                            }));
                            auto step = edit(std::move(edits));
                            const std::vector<ModObj> gate{ModObj("list" + kind, r)};
                            if (hasList) {
                                step->onlyWith = gate;
                            } else {
                                step->onlyWithout = gate;
                            }
                            steps.push_back(named("reroutes", std::move(step)));
                        }
                    }
                }
                GraphGroupEdit<>::IniEdits draws;
                for (const auto& [r, reroute] : table.reroutes) {
                    const std::string own = run.mergeList.at(n.number.at(slots(reroute.component))), merge = run.mergeList.at(n.number.at(slotOf(r)));
                    std::set<std::string> drawLists;
                    for (const auto& [key, list] : DRAW_LIST) {
                        if (key.first == reroute.component) {
                            drawLists.insert(list);
                        }
                    }
                    draws.edits[n.targetObj.at(r)].push_back(anchor({K::Run, K::DrawIndexed}, [own, merge, drawLists](const std::string& key, const std::string& value) {
                        if (trim(value) == own) {
                            return std::optional<std::vector<Pair>>({{key, merge}});
                        }
                        if (StringTools::toLower(trim(key)) == K::DrawIndexed || drawLists.count(trim(value))) {
                            return std::optional<std::vector<Pair>>(std::vector<Pair>{});
                        }
                        return std::optional<std::vector<Pair>>();
                    }));
                }
                for (const auto& [c, slot] : table.slots) {
                    const std::vector<std::string>& reroutes = n.reroutesOf.at(c);
                    if (reroutes.empty()) {
                        continue;
                    }
                    std::set<std::string> drawLists;
                    for (const auto& [key, list] : DRAW_LIST) {
                        if (has(reroutes, key.first)) {
                            drawLists.insert(list);
                        }
                    }
                    draws.edits[n.targetObj.at(c)].push_back(anchor({K::Run}, [drawLists](const std::string&, const std::string& value) {
                        return drawLists.count(trim(value)) ? std::optional<std::vector<Pair>>(std::vector<Pair>{}) : std::optional<std::vector<Pair>>();
                    }));
                }
                steps.push_back(named("reroutes", edit(std::move(draws))));
            };

            return hooks;
        };
        return own;
    }


    IniParseBuilder::Factory LynaeList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory LynaeList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
