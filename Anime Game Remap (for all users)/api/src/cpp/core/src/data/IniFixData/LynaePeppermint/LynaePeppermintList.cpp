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

#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintList.h"

#include <tuple>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/WWMINames.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniFixData/WWMIFixer.h"
#include "AGRemapCore/data/IniFixData/WWMISections.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/buffers/WWMIShapeKeys.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniFixers/CustomShaderBackups.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileAddEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAnchorAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
        using L = WWMIList;
        using K = IniKeywords;
        using N = IniNamingTools;
        using W = WWMIFixer;
        using WS = WWMISections;
        using Apply = GraphVarApply;
        using ModObj = L::ModObj;
        using GraphId = L::GraphId;
        using Pair = L::Pair;
        using KVPs = WS::KVPs;
        using Section = IfTemplate<std::string, std::string>;
        using Files = std::unordered_map<std::string, FileAddCreate<>::File>;
        using Sources = std::unordered_map<std::string, std::vector<std::uint8_t>>;
        using Backups = std::shared_ptr<CustomShaderBackups>;

        // ---- her own data, besides the table

        // her parts drawn with her OWN game shaders: the draw's name, its pass shaders (her game shader of each pass), the state
        // of every pass, each pass's own state, and the game textures it reads besides its list (her ramp, downloaded)
        struct OwnShader {
            std::string name;
            std::vector<std::string> games;
            KVPs state;
            std::vector<KVPs> passes;
            std::vector<std::string> reads;
        };
        const KVPs BODY_STENCIL = {{K::DepthStencilStateMerge, "true"}, {K::StencilEnable, "true"}, {K::StencilRef, "14"}, {K::StencilWriteMask, "0x8e"},
                                   {K::StencilFront, "always replace keep keep"}, {K::StencilBack, "always replace keep keep"}};
        const KVPs TWO_SIDED = {{K::RasterizerStateMerge, "true"}, {K::Cull, "none"}};
        // the see-through pass writes some of the G-buffer and blends its base colour over the body where the body marked
        // stencil bit 1; where it did not, the solid pass draws it opaque. 14 + the body mark, written through 0x8a
        const KVPs SHEER = {{K::DepthStencilStateMerge, "true"}, {K::StencilEnable, "true"}, {K::StencilRef, "15"}, {K::StencilReadMask, "1"},
                            {K::StencilWriteMask, "0x8a"}, {K::RasterizerStateMerge, "true"}, {K::Cull, "none"}};
        const std::vector<KVPs> SHEER_PASSES = {
            {{K::Mask + "[0]", "0"}, {K::Mask + "[1]", "0x7"}, {K::Mask + "[2]", "0x7"}, {K::Mask + "[6]", "0"},
             {K::BlendState + "[3]", "ADD SRC_ALPHA INV_SRC_ALPHA"}, {K::Alpha + "[3]", "ADD ONE ZERO"},
             {K::StencilFront, "equal replace keep keep"}, {K::StencilBack, "equal replace keep keep"}},
            {{K::Mask + "[0]", "0xf"}, {K::Mask + "[1]", "0xf"}, {K::Mask + "[2]", "0xf"}, {K::Mask + "[6]", "0xf"},
             {K::StencilFront, "not_equal replace keep keep"}, {K::StencilBack, "not_equal replace keep keep"}}};
        KVPs plus(KVPs a, const KVPs& b) {
            a.insert(a.end(), b.begin(), b.end());
            return a;
        }
        const L::Ordered<OwnShader> OWN_SHADERS = {
            {"component3", {"LynaePeppermintUpper", {"LynaePeppermintUpper"}, BODY_STENCIL, {{}}, {"ramp"}}},
            {"component4", {"LynaePeppermintLower", {"LynaePeppermintLower"}, plus(BODY_STENCIL, TWO_SIDED), {{}}, {"ramp"}}},
            {"component5", {"LynaePeppermintSheerCoat", {"LynaePeppermintSheerCoat", "LynaePeppermintSheerCoat"}, SHEER, SHEER_PASSES, {"ramp"}}},
            // her solid jacket shader draws the opaque pass, as her own draw does first
            {"component6", {"LynaePeppermintSheer", {"LynaePeppermintSheer", "LynaePeppermintSolid"}, SHEER, SHEER_PASSES, {"ramp"}}}};
        // a shader draw held back until a component's draws of the pass are made: her shirt and coat after Lynae's upper body,
        // which makes two G-buffer draws a pass (the second fills what the first leaves where the coat's stencil is)
        const L::Ordered<std::pair<std::string, int>> AFTER = {{"component5", {"component3", 2}}, {"component6", {"component3", 2}}};
        // the body the see-through passes show marks itself (bit 1) where it is the visible surface: a draw after its own
        const KVPs MARK = {{K::DepthStencilStateMerge, "true"}, {K::DepthFunc, "equal"}, {K::DepthWriteMask, "zero"}, {K::StencilEnable, "true"},
                           {K::StencilRef, "1"}, {K::StencilWriteMask, "1"}, {K::StencilReadMask, "0xff"},
                           {K::StencilFront, "always replace keep keep"}, {K::StencilBack, "always replace keep keep"}};
        const L::Ordered<KVPs> MARKS = {{"component3", MARK}, {"component4", plus(MARK, TWO_SIDED)}};
        // Lynae's meshes the mod replaces: her black top under the shirt, drawn in the overworld only
        const std::vector<std::string> HIDDEN_MESHES = {"blackShirt"};

        template <typename V>
        const V* lookup(const L::Ordered<V>& table, const std::string& key) {
            for (const auto& [k, v] : table) {
                if (k == key) {
                    return &v;
                }
            }
            return nullptr;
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
    }


    // ============================================================================================================ the table

    WWMIList::Table LynaePeppermintList::table() {
        L::Table t;
        t.source = ModTypeId::LynaePeppermint;
        t.target = ModTypeId::Lynae;

        // her coat and shirt go through Lynae's LOWER body, in the mod's own file (a copy .ini never fills the shape-keyed
        // positions a mod with custom shape keys draws from): they have to draw after the body they show, and Lynae draws her
        // jacket slot before her upper body
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component4"}, {"component5", "component4"}, {"component6", "component4"}, {"component7", "component7"}};
        t.sameFile = {"component5", "component6"};
        const std::string S = "LynaePeppermint", T = "Lynae";
        t.main = {{"component0", {T, "component0", {"bangsMask", "bangsDiffuse", "hairShadeRamp", "bangsStrand"}}},
                  {"component1", {T, "component1", {"hairMask", "hairDiffuse", "hairRamp", "hairShadeRamp", "hairStrand"}}},
                  {"component2", {T, "component2", {"faceDiffuse"}}},
                  {"component3", {S, "component3", {"upperNormal", "upperMask", "upperDetail", "upperDiffuse", "jacketNoise", "upperFoil"}}},
                  {"component4", {S, "component4", {"lowerNormal", "lowerMask", "lowerDetail", "lowerDiffuse", "jacketNoise", "jacketFoil"}}},
                  {"component5", {S, "component5", {"pouchNormal", "pouchMask", "pouchDetail", "pouchDiffuse", "jacketNoise", "pouchFoil"}}},
                  {"component6", {S, "component6", {"jacketNormal", "jacketMask", "jacketDiffuse", "jacketDetail", "jacketNoise", "jacketFoil"}}},
                  {"component7", {T, "component7", {"eyeIris", "eyeMask", "eyeDiffuse"}}}};
        // Lynae's lower body's outline reads a mask and the diffuse: the mod's DIFFUSE goes at both (her own mask is a flat
        // white, and with it the outline shell of a layered thigh drew as black bands)
        t.other = {{"component0", {{"other", {"bangsDiffuse"}}}}, {"component1", {{"other", {"hairDiffuse"}}}}, {"component3", {{"other", {"upperDiffuse"}}}}};
        for (const auto& [c, diffuse] : std::vector<Pair>{{"component4", "lowerDiffuse"}, {"component5", "pouchDiffuse"}, {"component6", "jacketDiffuse"}}) {
            t.other.push_back({c, {{"other", {{diffuse, "outlineMask"}, {diffuse, "lowerDiffuse"}}}}});
        }
        t.other.push_back({"component7", {{"other", {"eyeMask"}}}});
        // her eyes', the same textures on both skins
        t.gameLeft = {"eyeIris", "eyeMask", "eyeDiffuse"};
        t.extraDownloads = {"ramp"};
        t.influences = 8;
        // Lynae's early passes read the current pose from vs-cb3 alone
        t.currentPoseInCb3Only = true;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "upper body"},
                          {"component4", "lower body"}, {"component5", "jacket"}, {"component6", "props (headphones, pin, ID card)"}, {"component7", "eyes"}};
        return t;
    }


    // ======================================================================================================== her own steps

    WWMIList::Own LynaePeppermintList::own() {
        L::Own own;

        own.derive = [](L::Names& n) {
            n.fileGraphs.emplace_back(0, "", "shaderBuffers");
            n.fileGraphs.emplace_back(0, "", "shapeKeyFiles");
            for (const auto& [c, shader] : OWN_SHADERS) {
                n.ownShaderOf[c] = shader.games[0];
            }
        };

        own.fixer = [](L::FixerRun& run) {
            const ModType& S = *run.source;
            const ModType& T = *run.target;
            const L::Table& table = *run.table;
            const L::Names& n = *run.names;
            const std::string SOURCE = n.source, TARGET = n.target;
            const std::optional<Version> FROM = run.from, TO = run.to;
            Z3Context* z3 = run.z3;
            IniFile* iniFile = run.iniFile;
            const auto fixName = [TARGET](const std::string& name) { return N::getRemapFixName(name, TARGET); };
            const std::string MESH_FOLDER = run.meshFolder;
            const auto element = [MESH_FOLDER, TARGET](const std::string& name, const std::string& ext) {
                const std::string file = N::getRemapElementName("", name, TARGET) + ext;
                return MESH_FOLDER.empty() ? file : MESH_FOLDER + "/" + file;
            };
            const auto slots = [&table](const std::string& c) { return *lookup(table.slots, c); };
            const L::Draws& draws = run.found<L::Draws>("draws");
            const L::ObjSet& drawn = run.found<L::ObjSet>("drawn");
            const auto drawsOf = [&draws](const std::string& c) -> const std::vector<std::string>& { return draws.at(ModObj("", c)); };

            // what her own shaders bind: her shaders' constants, the game textures each reads (at that shader's version), each
            // pass's shader file, each shader draw's and stencil mark's list; a held-back draw waits for its component's draws
            // only where the mod draws that component
            std::map<std::string, std::map<std::string, std::vector<std::uint32_t>>> CBS;
            std::map<std::string, KVPs> READS;
            std::map<std::pair<std::string, std::size_t>, std::string> SHADER_FILE;
            std::map<Pair, std::string> DRAW_LIST, MARK_LIST;
            std::map<std::string, int> WAITS;
            for (const auto& [c, shader] : OWN_SHADERS) {
                CBS[c] = S.getGameShaderBuffers(shader.games[0], FROM);
                const std::optional<Version> at = S.gameShaders->versionOf(S.required(&ModType::getGameShader, "getGameShader", shader.games[0], FROM), {SOURCE, "", shader.games[0]});
                for (const std::string& read : shader.reads) {
                    READS[c].emplace_back(S.required(&ModType::getTextureRegister, "getTextureRegister", c, read, at), *lookup(n.download, read));
                }
                for (std::size_t p = 0; p < shader.games.size(); ++p) {
                    SHADER_FILE[{c, p}] = element(shader.name + (shader.games[p] != shader.games[0] ? WWMINames::Pass + std::to_string(p) : ""), ".hlsl");
                }
                for (std::size_t i = 0; i < drawsOf(c).size(); ++i) {
                    DRAW_LIST[{c, drawsOf(c)[i]}] = fixName(K::CommandList + shader.name + std::to_string(n.number.at(c)) + WWMINames::Draw + std::to_string(i));
                }
            }
            for (const auto& [c, mark] : MARKS) {
                for (std::size_t i = 0; i < drawsOf(c).size(); ++i) {
                    MARK_LIST[{c, drawsOf(c)[i]}] = fixName(K::CommandList + WWMINames::Mark + std::to_string(n.number.at(c)) + WWMINames::Draw + std::to_string(i));
                }
            }
            for (const auto& [c, after] : AFTER) {
                WAITS[c] = drawn.count(ModObj("", after.first)) ? after.second : 0;
            }
            // the list an awaited component runs before its cleanup list, and its latch
            std::map<std::string, std::string> AFTER_LIST, AFTER_LATCH;
            for (const auto& [c, after] : AFTER) {
                const std::string number = std::to_string(n.number.at(after.first));
                AFTER_LIST[after.first] = fixName(K::CommandList + WWMINames::DrawAfter + number);
                AFTER_LATCH[after.first] = "$" + fixName(WWMINames::DrawAfter + number + WWMINames::Latch);
            }
            for (const auto& [c, shader] : OWN_SHADERS) {
                run.boundGraphs.emplace_back(0, "shader", c);
            }
            run.fixGraphs.emplace_back(0, "", "hiddenMeshes");
            run.fixGraphs.emplace_back(0, "", "shaderBackups");
            for (const auto& [c, shader] : OWN_SHADERS) {
                run.fixGraphs.emplace_back(0, "shader", c);
            }
            for (const auto& [first, list] : AFTER_LIST) {
                run.fixGraphs.emplace_back(0, "after", first);
            }
            for (const auto& [c, mark] : MARKS) {
                run.fixGraphs.emplace_back(0, "mark", c);
            }

            const auto named = [&run](const std::string& name, auto step) { return run.named(name, std::move(step)); };
            const auto apply = [&run](auto made) { const std::string into = made->into; return run.named(into, std::move(made)); };   // 'into' first: an argument may be moved from before another is read
            const auto keep = [&run](auto edit) { return run.keep(std::move(edit)); };
            const auto reg = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit)))); };
            const auto edit = [](GraphGroupEdit<>::IniEdits edits) { return std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(edits)}); };
            const auto config = TemplateFixer::resEditConfig();
            const ResRegCollect<>::ResPredicate SKIPS = ResRegCollect<>::skipsKeywords();

            L::FixerHooks hooks;

            // ---- her files beside the mod's mesh: the shape keys in Lynae's order; her shaders' constants and code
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
                steps.push_back(apply(Apply::of<L::ObjSet>({"drawn"}, [&S, SHADER_FILE, FROM](const L::ObjSet& drawn) {
                    Sources sources;
                    for (const auto& [c, shader] : OWN_SHADERS) {
                        if (drawn.count(ModObj("", c)) == 0) {
                            continue;
                        }
                        for (std::size_t p = 0; p < shader.games.size(); ++p) {
                            const std::string code = S.required(&ModType::getGameShader, "getGameShader", shader.games[p], FROM);
                            sources[SHADER_FILE.at({c, p})] = std::vector<std::uint8_t>(code.begin(), code.end());
                        }
                    }
                    return sources;
                }, "shaderSources")));
                steps.push_back(apply(Apply::of<>({}, [fixName]() {
                    return Backups(std::make_shared<CustomShaderBackups>([fixName](const std::string& reg) { return K::Resource + fixName(WWMINames::ShaderBackup + N::getRegTag(reg)); }));
                }, "backups")));
            };

            // ---- each draw her own shader draws through its list, and the body's stencil mark after it
            hooks.calls = [=, &run, &n](L::Steps& steps) {
                const L::Roots& roots = run.found<L::Roots>("roots");
                GraphGroupEdit<>::IniEdits lists;
                for (const ModObj& obj : n.sourceObjs) {
                    const std::string c = obj.second;
                    auto* add = keep(std::make_unique<RegAnchorAdd<>>(std::vector<std::string>{K::DrawIndexed}, [DRAW_LIST, MARK_LIST, c](const std::string& key, const std::string& value) {
                        const Pair at(c, trim(value));
                        const auto list = DRAW_LIST.find(at);
                        const auto mark = MARK_LIST.find(at);
                        std::vector<Pair> lines = {list != DRAW_LIST.end() ? Pair(K::Run, list->second) : Pair(key, value)};
                        if (mark != MARK_LIST.end()) {
                            lines.emplace_back(K::Run, mark->second);
                        }
                        return std::optional<std::vector<Pair>>(std::move(lines));
                    }, RegAnchorAdd<>::Placement::Replace));
                    const std::set<std::string> rootsOf = roots.at(obj);
                    lists.edits[obj].push_back(keep(std::make_unique<RegPartEdit<>>(add, [rootsOf](const std::string& section) { return rootsOf.count(section) > 0; })));
                }
                steps.push_back(named("textureListCalls", edit(std::move(lists))));
            };

            // ---- Lynae's meshes the mod replaces, skipped; each draw her own shader draws: a list running it on the slot's pass
            //      (where the pass binds the G-buffer's base colour), saving and putting back what it sets, and drawing plainly
            //      elsewhere; a held-back one waits for its component's draws of the pass, with the registers of its own list
            //      carried to then; the list each awaited component's section runs before its cleanup list, once a game draw,
            //      running the draws held back for it; and the body's stencil mark: a draw with no pixel shader after the mod's
            //      own, on the slot's passes
            hooks.sections = [=, &run, &n, &T](L::Steps& steps) {
                auto hidden = std::make_unique<GraphCreate<>>(GraphId(0, "", "hiddenMeshes"), nullptr);
                hidden->z3 = z3;
                hidden->onlyWith = n.sourceObjs;
                hidden->sectionsOf = owned([&T, z3, fixName, TARGET, TO](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    for (std::size_t i = 0; i < HIDDEN_MESHES.size(); ++i) {
                        sections.push_back(SectionText(*z3, fixName(K::TextureOverride + TARGET + "HiddenMesh" + std::to_string(i)))
                            .prefix("; a mesh of " + TARGET + "'s own outfit the mod replaces: skipped").key(K::Hash, T.hashes->get({TARGET, HIDDEN_MESHES[i]}, TO, false).value_or(""))
                            .open(K::WWMIModEnabled).key(K::Handling, K::Skip).close().build());
                    }
                    return sections;
                });
                steps.push_back(named("hiddenMeshes", std::move(hidden)));

                for (const auto& [c, shader] : OWN_SHADERS) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "shader", c), nullptr);
                    create->z3 = z3;
                    create->onlyWith = {ModObj("", c)};
                    create->sectionsOf = owned([&run, &n, &T, z3, fixName, slots, CBS, READS, SHADER_FILE, WAITS, TO, c = c, shader = shader](std::size_t) {
                        std::vector<std::unique_ptr<Section>> sections;
                        const std::vector<std::string>& values = run.found<L::Draws>("draws").at(ModObj("", c));
                        const auto wait = WAITS.find(c);
                        const int waits = wait == WAITS.end() ? 0 : wait->second;
                        std::vector<std::string> carried;
                        if (waits) {
                            for (const auto& [c2, kind, r, role] : run.found<L::LineRegs>("lines")) {
                                if (c2 == c && kind.empty() && std::find(carried.begin(), carried.end(), r) == carried.end()) {
                                    carried.push_back(r);
                                }
                            }
                        }
                        for (std::size_t i = 0; i < values.size(); ++i) {
                            const std::string& value = values[i];
                            WS::ShaderDraw draw;
                            draw.name = [fixName, name = shader.name, number = n.number.at(c), i](const std::string& kind, const std::string& suffix) {
                                return fixName(kind + name + std::to_string(number) + WWMINames::Draw + std::to_string(i) + suffix);
                            };
                            draw.draw = value;
                            draw.onPlan = W::passGuard(T, slots(c), "main", TO);
                            draw.onlyWith = K::WWMIColourTarget;
                            draw.fallback = {K::DrawIndexed, value};
                            for (std::size_t p = 0; p < shader.games.size(); ++p) {
                                KVPs pass = {{K::Ps, SHADER_FILE.at({c, p})}};
                                for (const auto& [r, words] : CBS.at(c)) {
                                    pass.emplace_back(r, K::Resource + fixName(shader.name + N::getRegTag(r)));
                                }
                                pass.insert(pass.end(), READS.at(c).begin(), READS.at(c).end());
                                pass.insert(pass.end(), shader.state.begin(), shader.state.end());
                                pass.insert(pass.end(), shader.passes[p].begin(), shader.passes[p].end());
                                draw.passes.push_back(std::move(pass));
                            }
                            for (const auto& [r, words] : CBS.at(c)) {
                                draw.assigned.emplace_back(r, "");
                            }
                            draw.assigned.insert(draw.assigned.end(), READS.at(c).begin(), READS.at(c).end());
                            draw.assigned.insert(draw.assigned.end(), shader.state.begin(), shader.state.end());
                            draw.afterTarget = waits ? K::WWMIColourTarget : "";
                            draw.afterDraws = waits;
                            draw.afterCarried = carried;
                            for (std::unique_ptr<Section>& section : WS::shaderDrawSections(*z3, draw, *run.found<Backups>("backups"))) {
                                sections.push_back(std::move(section));
                            }
                            if (waits) {
                                sections.push_back(SectionText(*z3, K::Constants).keys(WS::shaderDrawConstants(draw)).build());
                            }
                        }
                        return sections;
                    });
                    steps.push_back(named("shaderDraws", std::move(create)));
                }

                for (const auto& [first, list] : AFTER_LIST) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "after", first), nullptr);
                    create->z3 = z3;
                    create->onlyWith = {ModObj("", first)};
                    create->sectionsOf = owned([&run, &n, z3, fixName, WAITS, AFTER_LATCH, first = first, list = list](std::size_t) {
                        std::vector<std::unique_ptr<Section>> sections;
                        const L::Draws& draws = run.found<L::Draws>("draws");
                        KVPs runs;
                        for (const auto& [c, after] : AFTER) {
                            if (after.first != first || !WAITS.at(c)) {
                                continue;
                            }
                            const std::size_t count = draws.at(ModObj("", c)).size();
                            for (std::size_t i = 0; i < count; ++i) {
                                runs.emplace_back(K::Run, fixName(K::CommandList + lookup(OWN_SHADERS, c)->name + std::to_string(n.number.at(c)) + WWMINames::Draw + std::to_string(i) + "After"));
                            }
                        }
                        if (runs.empty()) {
                            return sections;
                        }
                        const std::string& latch = AFTER_LATCH.at(first);
                        sections.push_back(SectionText(*z3, list).open(latch + " == 0").key(latch, "1").keys(runs).close().build());
                        sections.push_back(SectionText(*z3, K::Constants).key(K::Global + " " + latch, "0").build());
                        return sections;
                    });
                    steps.push_back(named("shaderDraws", std::move(create)));
                }

                for (const auto& [c, mark] : MARKS) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "mark", c), nullptr);
                    create->z3 = z3;
                    create->onlyWith = {ModObj("", c)};
                    create->sectionsOf = owned([&run, &n, &T, z3, fixName, slots, TO, c = c, mark = mark](std::size_t) {
                        std::vector<std::unique_ptr<Section>> sections;
                        const std::vector<std::string>& values = run.found<L::Draws>("draws").at(ModObj("", c));
                        for (std::size_t i = 0; i < values.size(); ++i) {
                            WS::ShaderDraw draw;
                            draw.name = [fixName, number = n.number.at(c), i](const std::string& kind, const std::string& suffix) {
                                return fixName(kind + WWMINames::Mark + std::to_string(number) + WWMINames::Draw + std::to_string(i) + suffix);
                            };
                            draw.draw = values[i];
                            draw.onPlan = W::passGuard(T, slots(c), "main", TO);
                            draw.onlyWith = "";
                            draw.fallback = {"", ""};
                            KVPs pass = {{K::Ps, "null"}};
                            pass.insert(pass.end(), mark.begin(), mark.end());
                            draw.passes = {pass};
                            draw.assigned = mark;
                            for (std::unique_ptr<Section>& section : WS::shaderDrawSections(*z3, draw, *run.found<Backups>("backups"))) {
                                sections.push_back(std::move(section));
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

            // ---- an awaited component runs its held-back draws' list before its cleanup list, clearing the latch after the draw
            hooks.bindings = [=](L::Steps& steps) {
                for (const auto& [first, list] : AFTER_LIST) {
                    GraphGroupEdit<>::IniEdits runs;
                    runs.edits[ModObj("", first)].push_back(reg(std::make_unique<RegAnchorAdd<>>(std::vector<std::string>{K::Run},
                        [list = list, latch = AFTER_LATCH.at(first)](const std::string&, const std::string& value) {
                            return StringTools::toLower(trim(value)) == StringTools::toLower(WWMINames::CleanupSharedResourcesList)
                                ? std::optional<std::vector<Pair>>({{K::Run, list}, {K::Post + " " + latch, "0"}}) : std::nullopt;
                        }, RegAnchorAdd<>::Placement::Before)));
                    auto step = edit(std::move(runs));
                    step->onlyWith = {ModObj("after", first)};
                    steps.push_back(named("afterShaders", std::move(step)));
                }
            };

            // ---- her shaders' constants and code; the shape keys in Lynae's order
            hooks.resources = [=](L::Steps& steps) {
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

            return hooks;
        };
        return own;
    }


    IniParseBuilder::Factory LynaePeppermintList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory LynaePeppermintList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
