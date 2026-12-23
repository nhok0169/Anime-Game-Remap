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

#include "AGRemapCore/data/IniFixData/Changli/ChangliSteps.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <sstream>
#include <tuple>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/WWMINames.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniFixData/WWMIFixer.h"
#include "AGRemapCore/data/IniFixData/WWMISections.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/data/RabbitFX.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/buffers/WWMIBlend.h"
#include "AGRemapCore/model/buffers/WWMIShapeKeys.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/model/strategies/iniFixers/CustomShaderBackups.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/GraphRename.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/GraphVarRename.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegSurroundedAdd.h"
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
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"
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
        using CRow = L::Row;
        using Rows = L::Rows;
        using Pair = L::Pair;
        using Section = IfTemplate<std::string, std::string>;
        using Files = std::unordered_map<std::string, FileAddCreate<>::File>;
        using Sources = std::unordered_map<std::string, std::vector<std::uint8_t>>;
        using Backups = std::shared_ptr<CustomShaderBackups>;

        // a component drawn from mesh files of its own: the list binding them, its blend resource, the blend's file, the
        // position's file and the section's vg_offset
        struct OwnMesh {
            std::string list, blend, blendFile, positionFile;
            long long offset = 0;
        };
        using OwnMeshes = std::map<ModObj, OwnMesh>;

        // a line a linked .ini sets on a drawn component's draws: its key or "", its role or "", its condition (none where it
        // always holds), its file, the linked file
        struct Carried {
            std::string key, role;
            std::optional<Z3Predicate> condition;
            std::string path;
            IniFile* linked = nullptr;
        };
        using CarriedLines = std::map<ModObj, std::vector<Carried>>;
        using Resources = std::map<std::string, std::string>;     // a file (normalised) -> its resource

        template <typename T>
        bool has(const std::vector<T>& items, const T& item) {
            return std::find(items.begin(), items.end(), item) != items.end();
        }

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

        std::string upperFirst(const std::string& s) {
            return s.empty() ? s : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])))) + s.substr(1);
        }

        // a path as the file system names it (Python's os.path.normpath)
        std::string norm(const std::string& path) {
            return FileService::pathToStr(FileService::strToPath(path).lexically_normal());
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


    WWMIList::Own ChangliSteps::own(Data data) {
        auto d = std::make_shared<const Data>(std::move(data));
        // every draw of a shader of hers: in place of the target's draw, then over it
        auto drawnBy = std::make_shared<L::Ordered<Drawn>>(d->ownShaders);
        drawnBy->insert(drawnBy->end(), d->overlays.begin(), d->overlays.end());
        L::Own own;

        own.derive = [drawnBy](L::Names& n) {
            n.fileGraphs.emplace_back(0, "", "shaderBuffers");
            n.fileGraphs.emplace_back(0, "", "shapeKeyFiles");
            n.fileGraphs.emplace_back(0, "", "ownMeshFiles");
            for (const auto& [c, drawn] : *drawnBy) {
                n.ownShaderOf[c] = drawn.game;
            }
        };

        //   usesRabbitFX: the components whose sections run a RabbitFX list
        //   ownMeshes: the components drawn from mesh files of their own -- a `run =` of a `<shared list>.<name>` list binding
        //   an index, position and blend buffer of its own
        own.parserFacts = [](L::ParserRun& run, L::Steps& steps) {
            IniFile* iniFile = run.iniFile;
            const std::vector<ModObj> SOURCE_OBJS = run.names->sourceObjs;
            steps.push_back(run.named("usesRabbitFX", Apply::of<Rows>({IniParseRows::Objs}, [SOURCE_OBJS](const Rows& rows) {
                L::ObjSet uses;
                for (const ModObj& obj : SOURCE_OBJS) {
                    for (const CRow* r : C::rowsOf(rows, obj, K::Run)) {
                        if (RabbitFX::names(r->value)) {
                            uses.insert(obj);
                            break;
                        }
                    }
                }
                return uses;
            }, "usesRabbitFX")));
            steps.push_back(run.named("ownMeshes", Apply::of<Rows>({IniParseRows::Objs}, [SOURCE_OBJS, iniFile](const Rows& rows) {
                OwnMeshes meshes;
                const std::string shared = StringTools::toLower(WWMINames::OverrideSharedResourcesList) + ".";
                for (const ModObj& obj : SOURCE_OBJS) {
                    for (const CRow* r : C::rowsOf(rows, obj, K::Run)) {
                        const std::string list = trim(r->value);
                        if (!StringTools::startsWith(StringTools::toLower(list), shared)) {
                            continue;
                        }
                        std::vector<std::string> bound;
                        for (const std::string& reg : {K::Ib, K::WWMIBlendReg, K::Vb0}) {
                            std::string value;
                            for (const CRow* b : C::rowsOf(rows, obj, reg)) {
                                if (StringTools::toLower(b->section) == StringTools::toLower(list)) {
                                    value = trim(N::removeRefPrefix(b->value));
                                    break;
                                }
                            }
                            bound.push_back(value);
                        }
                        const std::string &ib = bound[0], &blend = bound[1], &position = bound[2];
                        const std::optional<std::string> blendFile = blend.empty() ? std::nullopt : iniFile->resourcePath(blend);
                        const std::optional<std::string> positionFile = position.empty() ? std::nullopt : iniFile->resourcePath(position);
                        if (ib.empty() || StringTools::toLower(ib) == StringTools::toLower(K::WWMIIndexBuffer) || !blendFile.has_value() || !positionFile.has_value()) {
                            continue;
                        }
                        long long offset = 0;
                        for (const CRow* v : C::rowsOf(rows, obj, K::WWMIVgOffset)) {
                            if (v->section != v->rootSection) {
                                continue;
                            }
                            std::string first;
                            std::istringstream(v->value) >> first;
                            offset = !first.empty() && std::all_of(first.begin(), first.end(), [](unsigned char ch) { return std::isdigit(ch); }) ? std::stoll(first) : 0;
                            break;
                        }
                        meshes[obj] = {list, blend, *blendFile, *positionFile, offset};
                    }
                }
                return meshes;
            }, "ownMeshes")));
        };

        //   overlaid: the components her overlay draws over -- not a part the mod hands to RabbitFX
        //   carried: what a linked .ini sets on a drawn component's draws that no binding carries -- RabbitFX's glow map, and a
        //   role's register under a condition
        //   ownResources: the resource of the mod's own that declares each file (not one a previous fix wrote)
        own.parserEnd = [d](L::ParserRun& run, L::Steps& steps) {
            IniFile* iniFile = run.iniFile;
            const std::vector<ModObj> SOURCE_OBJS = run.names->sourceObjs;
            const std::string SOURCE = run.names->source, TARGET = run.names->target;
            steps.push_back(run.named("overlaid", Apply::of<L::ObjSet, L::ObjSet>({"drawn", "usesRabbitFX"}, [d](const L::ObjSet& drawn, const L::ObjSet& rabbitFX) {
                L::ObjSet overlaid;
                for (const auto& [c, overlay] : d->overlays) {
                    if (drawn.count(ModObj("", c)) && !rabbitFX.count(ModObj("", c))) {
                        overlaid.insert(ModObj("", c));
                    }
                }
                return overlaid;
            }, "overlaid")));
            steps.push_back(run.named("carried", Apply::of<Rows, L::ObjSet, L::SourceRegs>({"linked", "drawn", "sourceRegs"},
                    [SOURCE_OBJS](const Rows& rows, const L::ObjSet& drawn, const L::SourceRegs& sourceRegs) {
                CarriedLines carried;
                for (const ModObj& obj : SOURCE_OBJS) {
                    if (!drawn.count(obj)) {
                        continue;
                    }
                    std::vector<Carried>& lines = carried[obj];
                    for (const CRow* r : C::rowsOf(rows, obj)) {
                        const std::string key = N::sameKey(r->key, RabbitFX::GlowMapKey) ? trim(r->key) : "";
                        std::string role;
                        if (key.empty()) {
                            for (const auto& [reg, ro] : sourceRegs.at(obj.second)) {
                                if (N::sameKey(reg, r->key)) {
                                    role = ro;
                                    break;
                                }
                            }
                        }
                        if (key.empty() && role.empty()) {
                            continue;
                        }
                        const std::optional<Z3Predicate> condition = r->condition.has_value() && (!*r->condition).isSatisfiable() ? r->condition : std::nullopt;
                        if (key.empty() && !condition.has_value()) {
                            continue;
                        }
                        const std::optional<std::string> path = r->iniFile == nullptr ? std::nullopt : r->iniFile->resourcePath(r->value);
                        if (path.has_value() && std::filesystem::is_regular_file(FileService::strToPath(*path))) {
                            lines.push_back({key, role, condition, *path, r->iniFile});
                        }
                    }
                }
                return carried;
            }, "carried")));
            steps.push_back(run.named("ownResources", Apply::of<Rows>({IniParseRows::Declared}, [iniFile, SOURCE, TARGET](const Rows& rows) {
                Resources resources;
                for (const CRow* r : C::rowsOf(rows, ModObj("global", ""), K::Filename)) {
                    if (N::looksRemapped(r->section, {SOURCE, TARGET})) {
                        continue;
                    }
                    const std::optional<std::string> path = iniFile->resourcePath(r->section);
                    if (path.has_value()) {
                        resources.emplace(norm(*path), r->section);     // the first resource declaring a file
                    }
                }
                return resources;
            }, "ownResources")));
        };

        own.fixer = [d, drawnBy](L::FixerRun& run) {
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
            const auto join = [](const std::string& folder, const std::string& file) { return folder.empty() ? file : folder + "/" + file; };
            const auto element = [join, MESH_FOLDER, TARGET](const std::string& name, const std::string& ext) { return join(MESH_FOLDER, N::getRemapElementName("", name, TARGET) + ext); };
            const auto slots = [&table](const std::string& c) { return *lookup(table.slots, c); };
            const auto isOverlay = [d](const std::string& c) { return lookup(d->overlays, c) != nullptr; };
            const L::Draws& draws = run.found<L::Draws>("draws");
            const L::LineRegs& lines = run.found<L::LineRegs>("lines");

            // her game textures, all from the folder of her newest texture rows (her textures did not change between the versions
            // Hashes files them at, and only the newest has a folder -- no table says which folder holds a texture), and the
            // textures made for the shared meshes; her shaders' constants; the overlay's registers
            std::optional<Version> newest;
            for (const auto& [r, h] : run.hash) {
                const Version v = *S.hashes->versionOf(h, {SOURCE, r});
                if (!newest.has_value() || *newest < v) {
                    newest = v;
                }
            }
            std::vector<std::string> sharedRoles;
            for (const auto& [mesh, roles] : d->sharedMeshes) {
                sharedRoles.insert(sharedRoles.end(), roles.begin(), roles.end());
            }
            run.folderOf.clear();
            if (newest.has_value()) {
                for (const auto& [role, h] : run.hash) {
                    run.folderOf[role] = DownloadTools::versionFolder(*newest);
                }
                for (const std::string& role : sharedRoles) {
                    run.folderOf[role] = DownloadTools::versionFolder(*newest);
                }
            }
            std::string targetOnly = TARGET;
            if (const std::size_t at = targetOnly.find(SOURCE); at != std::string::npos) {
                targetOnly.erase(at, SOURCE.size());
            }
            for (const std::string& role : sharedRoles) {
                run.fileOf[role] = "Texture" + upperFirst(role) + "On" + targetOnly;
            }
            std::map<std::string, std::map<std::string, std::vector<std::uint32_t>>> CBS;
            for (const auto& [c, drawn] : *drawnBy) {
                CBS[c] = S.getGameShaderBuffers(drawn.game, FROM);
            }
            std::map<std::string, std::vector<std::string>> OVERLAY_REGS;
            for (const auto& [c, overlay] : d->overlays) {
                for (const auto& [c2, kind, reg, role] : lines) {
                    if (c2 == c && kind == "Overlay") {
                        OVERLAY_REGS[c].push_back(reg);
                    }
                }
            }

            // a component drawn from its own mesh: its own blend, remapped (the main blend's remap cannot: its vertex count is
            // not the mesh's), bound in place of the blend remap; its list and its blend left alone by the main blend's
            const OwnMeshes& OWN = run.found<OwnMeshes>("ownMeshes");
            std::set<std::string> ownMeshNames;
            for (const auto& [obj, own] : OWN) {
                run.ownMeshes[obj] = K::Resource + fixName(WWMINames::OwnMeshSkin + obj.second.substr(WWMINames::SlotPrefix.size()));
                ownMeshNames.insert(run.ownMeshes[obj]);
                run.ownBlends.insert(StringTools::toLower(own.blend));
                run.ownBlends.insert(StringTools::toLower(run.ownMeshes[obj]));
                run.ownLists.insert(StringTools::toLower(fixName(own.list)));
            }

            // what linked files set that the fix carries (the parser's `carried`): the state each keeps for the variables those
            // lines' conditions read (IniFile::varState), its variables renamed <var><target>RemapRef (then 2, 3, ... per further
            // file); each carried file's resource -- the mod's own, else the fix's for a role's linked file, else one the fix
            // declares, Resource<Glow|Carried><file><target>RemapRef (then 2, 3, ...); each component's glow lines: its carried
            // keys, then each role's register where its list binds the role
            const CarriedLines& CARRIED = run.found<CarriedLines>("carried");
            std::vector<std::pair<std::optional<std::string>, IniFile*>> linkedInis;
            for (const auto& [obj, carried] : CARRIED) {
                for (const Carried& line : carried) {
                    if (std::none_of(linkedInis.begin(), linkedInis.end(), [&line](const auto& l) { return l.first == line.linked->getFile(); })) {
                        linkedInis.emplace_back(line.linked->getFile(), line.linked);
                    }
                }
            }
            auto STATES = std::make_shared<std::vector<IniFile::VarState>>();
            std::map<std::string, std::string> RENAMES;
            for (const auto& [file, linked] : linkedInis) {
                std::set<std::string> names;
                for (const auto& [obj, carried] : CARRIED) {
                    for (const Carried& line : carried) {
                        if (line.linked->getFile() == file && line.condition.has_value()) {
                            for (const std::string& var : N::varsIn(IfPredPart::getIfPredStr(*line.condition).value_or(""))) {
                                names.insert(var);
                            }
                        }
                    }
                }
                if (names.empty()) {
                    continue;
                }
                STATES->push_back(linked->varState(names));
                const std::size_t i = STATES->size() - 1;
                for (const std::string& var : STATES->back().vars) {
                    RENAMES[var] = var + TARGET + K::RemapRef + (i ? std::to_string(i + 1) : "");
                }
            }
            Resources linkedRefs;
            for (const auto& [key, rel] : run.found<L::LinkedFiles>("linkedFiles")) {
                linkedRefs[norm(FileService::pathToStr(FileService::strToPath(iniFile->getFolder()) / FileService::strToPath(rel)))] = n.refName.at(key.second);
            }
            const Resources& ownResources = run.found<Resources>("ownResources");
            std::vector<std::string> newPaths;
            for (const auto& [obj, carried] : CARRIED) {
                for (const Carried& line : carried) {
                    const std::string path = norm(line.path);
                    if (!ownResources.count(path) && !linkedRefs.count(path) && !has(newPaths, path)) {
                        newPaths.push_back(path);
                    }
                }
            }
            std::vector<std::pair<std::string, std::string>> NEW_FILES;      // (path, resource), in order
            std::vector<std::string> bases;
            for (const std::string& path : newPaths) {
                std::string kind;
                for (const auto& [obj, carried] : CARRIED) {
                    for (const Carried& line : carried) {
                        if (kind.empty() && norm(line.path) == path) {
                            kind = line.key.empty() ? "Carried" : "Glow";
                        }
                    }
                }
                std::string stem = upperFirst(FileService::pathToStr(FileService::strToPath(path).stem())), alnum;
                for (char ch : stem) {
                    if (static_cast<unsigned char>(ch) >= 0x80 || std::isalnum(static_cast<unsigned char>(ch))) {
                        alnum += ch;
                    }
                }
                const std::string base = K::Resource + kind + alnum;
                const long long before = std::count(bases.begin(), bases.end(), base);
                bases.push_back(base);
                NEW_FILES.emplace_back(path, base + (before ? std::to_string(before + 1) : "") + TARGET + K::RemapRef);
            }
            Resources carriedResource;
            for (const auto& [path, resource] : NEW_FILES) {
                carriedResource[path] = resource;
            }
            for (const auto& [path, resource] : linkedRefs) {
                carriedResource[path] = resource;
            }
            for (const auto& [path, resource] : ownResources) {
                carriedResource[path] = resource;
            }
            std::map<std::string, std::pair<Rows, Rows>> GLOW_ROWS;
            for (const auto& [obj, carried] : CARRIED) {
                if (carried.empty()) {
                    continue;
                }
                const std::string& c = obj.second;
                auto& [keys, regs] = GLOW_ROWS[c];
                for (const Carried& line : carried) {
                    if (!line.key.empty()) {
                        keys.push_back(CRow::conditioned(K::Ref + " " + carriedResource.at(norm(line.path)), line.condition, line.key));
                    }
                }
                for (const Carried& line : carried) {
                    if (!line.key.empty()) {
                        continue;
                    }
                    for (const auto& [c2, kind, reg, role] : lines) {
                        if (c2 == c && kind.empty() && role == line.role) {
                            regs.push_back(CRow::conditioned(K::Ref + " " + carriedResource.at(norm(line.path)), line.condition, reg));
                            break;
                        }
                    }
                }
            }
            const auto glowName = [SOURCE, fixName](const std::string& c, const std::string& suffix) {
                return fixName(K::CommandList + SOURCE + upperFirst(c) + WWMINames::Glow + suffix);
            };

            // each shader's file, each shader draw's list and each kept-off draw's
            std::map<Pair, std::string> DRAW_LIST, OFF_LIST;
            for (const auto& [c, drawn] : *drawnBy) {
                const std::vector<std::string>& values = draws.at(ModObj("", c));
                for (std::size_t i = 0; i < values.size(); ++i) {
                    DRAW_LIST[{c, values[i]}] = fixName(K::CommandList + drawn.name + std::to_string(n.number.at(c)) + WWMINames::Draw + std::to_string(i));
                }
            }
            for (const std::string& c : d->offOther) {
                for (const std::string& value : draws.at(ModObj("", c))) {
                    const IniParseData::DrawRange range = *IniParseData::drawRangeOf(value);
                    OFF_LIST[{c, value}] = fixName(K::CommandList + WWMINames::OffPass + std::to_string(n.number.at(c)) + WWMINames::Draw
                                                   + std::to_string(range.first) + "_" + std::to_string(range.second));
                }
            }

            // the overlay's list runs from its draw, unguarded; the shared meshes take downloads; the mod's sections on a mesh of
            // hers go onto the target's counterpart, whose hash is remapped
            for (const auto& [c, overlay] : d->overlays) {
                run.guardOf[{c, WWMINames::Overlay}] = std::nullopt;
            }
            run.boundGraphs.emplace_back(0, "", "sharedMeshes");
            for (const std::string& mesh : d->counterparts) {
                run.moreRemaps.push_back({GraphId(0, "", mesh), {GraphId(0, TARGET, mesh)}});
                run.hashedObjs.emplace_back(TARGET, mesh);
            }
            run.fixGraphs.emplace_back(0, "", "sharedMeshes");
            run.fixGraphs.emplace_back(0, "", "shaderBackups");
            for (const auto& [c, drawn] : *drawnBy) {
                run.fixGraphs.emplace_back(0, "shader", c);
            }
            for (const std::string& c : d->offOther) {
                run.fixGraphs.emplace_back(0, "offPass", c);
            }
            for (const auto& [c, rows] : GLOW_ROWS) {
                run.fixGraphs.emplace_back(0, "glow", c);
            }
            run.fixGraphs.emplace_back(0, "", "linkedState");
            run.fixGraphs.emplace_back(0, "", "carried");
            for (const std::string& role : sharedRoles) {
                run.fixGraphs.emplace_back(0, "download", role);
            }

            const auto named = [&run](const std::string& name, auto step) { return run.named(name, std::move(step)); };
            const auto apply = [&run](auto made) { const std::string into = made->into; return run.named(into, std::move(made)); };   // 'into' first: an argument may be moved from before another is read
            const auto keep = [&run](auto edit) { return run.keep(std::move(edit)); };
            const auto reg = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit)))); };
            const auto graphEdit = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::move(edit)))); };
            const auto edit = [](GraphGroupEdit<>::IniEdits edits) { return std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(edits)}); };
            const auto config = TemplateFixer::resEditConfig();
            const ResRegCollect<>::ResPredicate SKIPS = ResRegCollect<>::skipsKeywords();
            const std::string AFTER_SHARED = run.afterShared;
            const auto drawnFor = [&run, isOverlay](const std::string& c) {
                return (isOverlay(c) ? run.found<L::ObjSet>("overlaid") : run.found<L::ObjSet>("drawn")).count(ModObj("", c)) > 0;
            };

            L::FixerHooks hooks;

            // ---- her files beside the mod's mesh: the shape keys in the target's order; her shaders' constants and code; each own
            //      mesh's blend, beside the mod's: each id out of the component's window, through her merged skeleton (VGRemaps
            //      component -> "", at her oldest numbering), then her row onto the target's -- in the target's local ids, at its
            //      width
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
                steps.push_back(apply(Apply::of<L::ObjSet, L::ObjSet>({"drawn", "overlaid"}, [drawnBy, isOverlay, CBS, fixName, element](const L::ObjSet& drawn, const L::ObjSet& overlaid) {
                    Files files;
                    for (const auto& [c, shader] : *drawnBy) {
                        if ((isOverlay(c) ? overlaid : drawn).count(ModObj("", c)) == 0) {
                            continue;
                        }
                        for (const auto& [reg, words] : CBS.at(c)) {
                            FileAddCreate<>::File file;
                            file.keys = {{K::Type, K::Buffer}, {K::Format, K::FormatR32G32B32A32FloatDxgi}};
                            file.file = element(shader.game + N::getRegTag(reg), ".buf");
                            for (std::uint32_t word : words) {
                                for (int b = 0; b < 4; ++b) {
                                    file.bytes.push_back(static_cast<std::uint8_t>((word >> (8 * b)) & 0xFF));
                                }
                            }
                            files[K::Resource + fixName(shader.game + N::getRegTag(reg))] = std::move(file);
                        }
                    }
                    return files;
                }, "shaderBuffers")));
                steps.push_back(apply(Apply::of<L::ObjSet, L::ObjSet>({"drawn", "overlaid"}, [drawnBy, isOverlay, &S, element, FROM](const L::ObjSet& drawn, const L::ObjSet& overlaid) {
                    Sources sources;
                    for (const auto& [c, shader] : *drawnBy) {
                        if ((isOverlay(c) ? overlaid : drawn).count(ModObj("", c)) > 0) {
                            const std::string code = S.required(&ModType::getGameShader, "getGameShader", shader.game, FROM);
                            sources[element(shader.game, ".hlsl")] = std::vector<std::uint8_t>(code.begin(), code.end());
                        }
                    }
                    return sources;
                }, "shaderSources")));
                steps.push_back(apply(Apply::of<std::optional<Version>>({"boneNumbering"}, [&run, &S, iniFile, join, OWN, SOURCE, TARGET, FROM, TO, influences = table.influences](
                        const std::optional<Version>& numbering) {
                    Files files;
                    for (const auto& [obj, own] : OWN) {
                        if (!WWMIBlend::layoutOf(own.blendFile, own.positionFile).has_value()) {
                            continue;
                        }
                        const std::optional<Version> oldest = Version::parse(S.getSkeletonNumberings(FROM).at(0).version);
                        std::vector<int> vgMap;
                        for (const auto& [from, to] : S.required(&ModType::getVGRemap, "getVGRemap", SOURCE, oldest, oldest, std::optional<std::string>(obj.second), std::optional<std::string>("")).getRemap()) {
                            vgMap.resize(std::max(vgMap.size(), static_cast<std::size_t>(from) + 1));      // the row has no order of its own
                            vgMap[static_cast<std::size_t>(from)] = static_cast<int>(to);
                        }
                        const VGRemap row = S.required(&ModType::getVGRemap, "getVGRemap", TARGET, numbering, TO, std::optional<std::string>(), std::optional<std::string>());
                        std::string rel = FileService::pathToStr(std::filesystem::relative(FileService::strToPath(own.blendFile), FileService::strToPath(iniFile->getFolder())));
                        std::replace(rel.begin(), rel.end(), '\\', '/');
                        const std::string folder = rel.find('/') == std::string::npos ? "" : rel.substr(0, rel.rfind('/'));
                        FileAddCreate<>::File file;
                        file.keys = {{K::Type, K::Buffer}, {K::Format, K::FormatR8UInt}, {K::Stride, std::to_string(influences * 2)}};
                        file.file = join(folder, TARGET + K::Remap + WWMINames::OwnMeshBlend + obj.second.substr(WWMINames::SlotPrefix.size()) + ".buf");
                        file.makeBytes = [own = own, vgMap, row, influences]() {
                            return WWMIBlend::componentBlend(own.blendFile, own.positionFile, own.offset, vgMap, row, static_cast<std::size_t>(influences));
                        };
                        files[run.ownMeshes.at(obj)] = std::move(file);
                    }
                    return files;
                }, "ownMeshFiles")));
                steps.push_back(apply(Apply::of<>({}, [fixName]() {
                    return Backups(std::make_shared<CustomShaderBackups>([fixName](const std::string& reg) { return K::Resource + fixName(WWMINames::ShaderBackup + N::getRegTag(reg)); }));
                }, "backups")));
            };

            // ---- a component drawn from its own mesh: its slot's merge and its own mesh's blend after the shared list or its own
            //      list; each draw through her own shader, or followed by her overlay, or kept off the slot's other pass
            hooks.calls = [=, &run, &n](L::Steps& steps) {
                const L::Roots& roots = run.found<L::Roots>("roots");
                GraphGroupEdit<>::IniEdits calls;
                for (const ModObj& obj : n.sourceObjs) {
                    const std::string c = obj.second;
                    const auto own = OWN.find(obj);
                    if (own != OWN.end()) {
                        const std::set<std::string> after = {StringTools::toLower(WWMINames::OverrideSharedResourcesList), StringTools::toLower(own->second.list)};
                        calls.edits[obj].push_back(graphEdit(std::make_unique<RegSurroundedAdd<>>(
                            RegSurroundedAdd<>::Additions{{K::Run, run.mergeList.at(n.number.at(slots(c)))}, {K::WWMIBlendReg, run.ownMeshes.at(obj)}},
                            RegSurroundedAdd<>::RegMap{{K::Run, [after](const std::string& value) { return after.count(StringTools::toLower(trim(value))) > 0; }}},
                            RegSurroundedAdd<>::RegMap{}, false)));
                    }
                    const bool ownShader = lookup(d->ownShaders, c) != nullptr;
                    auto* add = keep(std::make_unique<RegAnchorAdd<>>(std::vector<std::string>{K::DrawIndexed}, [&run, DRAW_LIST, OFF_LIST, ownShader, c](const std::string& key, const std::string& value) {
                        const Pair at(c, trim(value));
                        const auto list = DRAW_LIST.find(at);
                        const auto off = OFF_LIST.find(at);
                        if (ownShader && list != DRAW_LIST.end()) {
                            return std::optional<std::vector<Pair>>({{K::Run, list->second}});
                        }
                        if (off != OFF_LIST.end()) {
                            return std::optional<std::vector<Pair>>({{K::Run, off->second}});
                        }
                        if (run.found<L::ObjSet>("overlaid").count(ModObj("", c)) && list != DRAW_LIST.end()) {
                            return std::optional<std::vector<Pair>>({{key, value}, {K::Run, list->second}});
                        }
                        return std::optional<std::vector<Pair>>({{key, value}});
                    }, RegAnchorAdd<>::Placement::Replace));
                    const std::set<std::string> rootsOf = roots.at(obj);
                    calls.edits[obj].push_back(keep(std::make_unique<RegPartEdit<>>(add, [rootsOf](const std::string& section) { return rootsOf.count(section) > 0; })));
                }
                steps.push_back(named("textureListCalls", edit(std::move(calls))));
            };

            //   her overlay's list only where her overlay draws
            hooks.lines = [=](L::Steps& steps) {
                steps.push_back(apply(Apply::of<L::ListLines, L::ObjSet>({"listLines", "overlaid"}, [](const L::ListLines& listLines, const L::ObjSet& overlaid) {
                    L::ListLines out;
                    for (const auto& [key, rows] : listLines) {
                        out[key] = key.second != WWMINames::Overlay || overlaid.count(ModObj("", key.first)) ? rows : Rows{};
                    }
                    return out;
                }, "listLines")));
            };

            // ---- the target's own meshes beside its slots, each given a texture of hers; each draw her own shader draws: a list
            //      running it on the slot's pass (where the pass binds the G-buffer's base colour), saving and putting back what
            //      it sets, and drawing plainly elsewhere (a part kept off the other pass: by its kept-off list); her overlay the
            //      same way, after the target's own draw and nowhere else, its textures bound by its list; what linked files set
            //      on a component's draws: its glow list runs its carried keys, then its role registers on the slot's main pass,
            //      each line under its condition. The linked files' state, and the files the fix declares for them; the copies'
            //      variables and sections renamed
            hooks.sections = [=, &run, &n, &T](L::Steps& steps) {
                auto shared = std::make_unique<GraphCreate<>>(GraphId(0, "", "sharedMeshes"), nullptr);
                shared->z3 = z3;
                shared->onlyWith = n.sourceObjs;
                shared->sectionsOf = owned([d, &n, &T, z3, fixName, SOURCE, TARGET, TO](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    for (std::size_t i = 0; i < d->sharedMeshes.size(); ++i) {
                        const auto& [mesh, roles] = d->sharedMeshes[i];
                        std::vector<Pair> keys;
                        for (const std::string& role : roles) {
                            keys.emplace_back(T.required(&ModType::getTextureRegister, "getTextureRegister", mesh, role, TO), *lookup(n.download, role));
                        }
                        sections.push_back(SectionText(*z3, fixName(K::TextureOverride + SOURCE + "SharedMesh" + std::to_string(i)))
                            .key(K::Hash, T.hashes->get({TARGET, mesh}, TO, false).value_or(""))
                            .open(W::passGuard(T, mesh, "main", TO)).keys(keys).close().build());
                    }
                    return sections;
                });
                steps.push_back(named("sharedMeshes", std::move(shared)));

                for (const auto& [c, shader] : *drawnBy) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "shader", c), nullptr);
                    create->z3 = z3;
                    create->onlyWith = {ModObj("", c)};
                    create->sectionsOf = owned([&run, &n, &T, z3, fixName, element, slots, isOverlay, drawnFor, CBS, OVERLAY_REGS, OFF_LIST, TO, c = c, shader = shader](std::size_t) {
                        std::vector<std::unique_ptr<Section>> sections;
                        if (!drawnFor(c)) {
                            return sections;
                        }
                        const std::vector<std::string>& values = run.found<L::Draws>("draws").at(ModObj("", c));
                        for (std::size_t i = 0; i < values.size(); ++i) {
                            const std::string& value = values[i];
                            WS::ShaderDraw draw;
                            draw.name = [fixName, shader, number = n.number.at(c), i](const std::string& kind, const std::string& suffix) {
                                return fixName(kind + shader.name + std::to_string(number) + WWMINames::Draw + std::to_string(i) + suffix);
                            };
                            draw.draw = value;
                            draw.onPlan = W::passGuard(T, slots(c), "main", TO);
                            draw.onlyWith = K::WWMIColourTarget;
                            const auto off = OFF_LIST.find({c, value});
                            draw.fallback = isOverlay(c) ? Pair("", "") : off != OFF_LIST.end() ? Pair(K::Run, off->second) : Pair(K::DrawIndexed, value);
                            WS::KVPs pass = {{K::Ps, element(shader.game, ".hlsl")}};
                            for (const auto& [reg, words] : CBS.at(c)) {
                                pass.emplace_back(reg, K::Resource + fixName(shader.game + N::getRegTag(reg)));
                                draw.assigned.emplace_back(reg, "");
                            }
                            pass.insert(pass.end(), shader.state.begin(), shader.state.end());
                            draw.passes = {pass};
                            if (isOverlay(c)) {
                                draw.before = {{K::Run, n.listName.at({c, WWMINames::Overlay})}};
                                for (const std::string& reg : OVERLAY_REGS.at(c)) {
                                    draw.assigned.emplace_back(reg, "");
                                }
                            }
                            draw.assigned.insert(draw.assigned.end(), shader.state.begin(), shader.state.end());
                            for (std::unique_ptr<Section>& section : WS::shaderDrawSections(*z3, draw, *run.found<Backups>("backups"))) {
                                sections.push_back(std::move(section));
                            }
                        }
                        return sections;
                    });
                    steps.push_back(named("shaderDraws", std::move(create)));
                }
                for (const std::string& c : d->offOther) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "offPass", c), nullptr);
                    create->z3 = z3;
                    create->onlyWith = {ModObj("", c)};
                    create->sectionsOf = owned([&run, &T, z3, slots, OFF_LIST, TO, c](std::size_t) {
                        std::vector<std::unique_ptr<Section>> sections;
                        for (const std::string& value : run.found<L::Draws>("draws").at(ModObj("", c))) {
                            sections.push_back(SectionText(*z3, OFF_LIST.at({c, value})).open(W::passGuard(T, slots(c), "other", TO, true)).key(K::DrawIndexed, value).close().build());
                        }
                        return sections;
                    });
                    steps.push_back(named("offPasses", std::move(create)));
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

                for (const auto& [c, rows] : GLOW_ROWS) {
                    auto create = std::make_unique<GraphCreate<>>(GraphId(0, "glow", c), nullptr);
                    create->z3 = z3;
                    create->onlyWith = {ModObj("", c)};
                    create->sectionsOf = owned([&T, z3, slots, glowName, TO, c = c, rows = rows](std::size_t) {
                        const auto& [keys, regs] = rows;
                        std::vector<std::unique_ptr<Section>> sections;
                        SectionText glow(*z3, glowName(c, ""));
                        if (!regs.empty()) {
                            if (!keys.empty()) {
                                glow.key(K::Run, glowName(c, "Keys"));
                            }
                            glow.open(W::passGuard(T, slots(c), "main", TO)).key(K::Run, glowName(c, "Registers")).close();
                        } else {
                            glow.key(K::Run, glowName(c, "Keys"));
                        }
                        sections.push_back(glow.build());
                        if (!keys.empty()) {
                            sections.push_back(C::templateOf(keys, *z3, glowName(c, "Keys")));
                        }
                        if (!regs.empty()) {
                            sections.push_back(C::templateOf(regs, *z3, glowName(c, "Registers")));
                        }
                        return sections;
                    });
                    steps.push_back(named("linkedLines", std::move(create)));
                }
                auto state = std::make_unique<GraphCreate<>>(GraphId(0, "", "linkedState"), nullptr);
                state->z3 = z3;
                state->sectionsOf = owned([STATES, z3](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    for (IniFile::VarState& s : *STATES) {
                        for (std::unique_ptr<Section>& section : s.sections) {
                            sections.push_back(std::move(section));
                        }
                        s.sections.clear();
                        if (!s.undeclared.empty()) {
                            std::vector<Pair> globals;
                            for (const std::string& var : s.undeclared) {
                                globals.emplace_back(K::Global + " $" + var, "0");
                            }
                            sections.push_back(SectionText(*z3, K::Constants).keys(globals).build());
                        }
                    }
                    return sections;
                });
                steps.push_back(named("linkedLines", std::move(state)));
                auto carried = std::make_unique<GraphCreate<>>(GraphId(0, "", "carried"), nullptr);
                carried->z3 = z3;
                carried->sectionsOf = owned([iniFile, z3, NEW_FILES](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    for (const auto& [path, resource] : NEW_FILES) {
                        sections.push_back(SectionText(*z3, resource).key(K::Filename,
                            FileService::pathToIniStr(std::filesystem::relative(FileService::strToPath(path), FileService::strToPath(iniFile->getFolder())))).build());
                    }
                    return sections;
                });
                steps.push_back(named("linkedLines", std::move(carried)));
                GraphGroupEdit<>::IniEdits renames;
                for (const auto& [c, rows] : GLOW_ROWS) {
                    renames.edits[ModObj("glow", c)].push_back(graphEdit(std::make_unique<GraphVarRename<>>(RENAMES, z3)));
                }
                renames.edits[ModObj("", "linkedState")].push_back(graphEdit(std::make_unique<GraphVarRename<>>(RENAMES, z3)));
                renames.edits[ModObj("", "linkedState")].push_back(graphEdit(std::make_unique<GraphRename<>>([fixName](const std::string& name) {
                    const std::string lower = StringTools::toLower(name);
                    return lower == StringTools::toLower(K::Constants) || lower == StringTools::toLower(K::Present) ? name : fixName(name);
                })));
                steps.push_back(named("linkedLines", edit(std::move(renames))));
            };

            // ---- each component's glow list, run after the section's own lists (after its own mesh's blend, for a component
            //      drawn from one)
            hooks.bindings = [=, &run](L::Steps& steps) {
                for (const auto& [c, rows] : GLOW_ROWS) {
                    const RegSurroundedAdd<>::RegMap after = OWN.count(ModObj("", c))
                        ? RegSurroundedAdd<>::RegMap{{K::WWMIBlendReg, [ownMeshNames](const std::string& value) { return ownMeshNames.count(trim(value)) > 0; }}}
                        : RegSurroundedAdd<>::RegMap{{K::Run, [AFTER_SHARED](const std::string& value) { return StringTools::toLower(trim(value)) == StringTools::toLower(AFTER_SHARED); }}};
                    GraphGroupEdit<>::IniEdits glow;
                    glow.edits[ModObj("", c)].push_back(graphEdit(std::make_unique<RegSurroundedAdd<>>(RegSurroundedAdd<>::Additions{{K::Run, glowName(c, "")}},
                                                                                                       after, RegSurroundedAdd<>::RegMap{}, false)));
                    auto step = edit(std::move(glow));
                    step->onlyWith = {ModObj("glow", c)};
                    steps.push_back(named("linkedLines", std::move(step)));
                }
            };

            // ---- each own mesh's blend; her shaders' constants and code; the shape keys in the target's order
            hooks.resources = [=, &run, &n](L::Steps& steps) {
                auto* ownFiles = keep(std::make_unique<FileAddCreate<>>(GraphId(0, "", "ownMeshFiles"), Files{}, config));
                ownFiles->filesVariable = "ownMeshFiles";
                auto ownCollect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"ownMesh", ownFiles}});
                for (const ModObj& obj : n.sourceObjs) {
                    const GraphId graph(0, obj.first, obj.second);
                    ownCollect->srcRegs[graph] = K::WWMIBlendReg;
                    ownCollect->resPredicates[graph] = [ownMeshNames](const std::string&, const std::string& value, const auto&) { return ownMeshNames.count(trim(value)) > 0; };
                }
                steps.push_back(named("fixFiles", std::move(ownCollect)));

                auto* buffers = keep(std::make_unique<FileAddCreate<>>(GraphId(0, "", "shaderBuffers"), Files{}, config));
                buffers->filesVariable = "shaderBuffers";
                auto shaderBuffers = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"shaderBuffer", buffers}});
                auto* sources = keep(std::make_unique<FileRefAdd<>>(Sources{}, config));
                sources->filesVariable = "shaderSources";
                auto shaderSources = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"shaderSource", sources}});
                for (const auto& [c, shader] : *drawnBy) {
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
}
