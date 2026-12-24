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

#include "AGRemapCore/data/IniFixData/WWMIList.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <filesystem>
#include <functional>
#include <iterator>
#include <set>
#include <stdexcept>

#include "AGRemapCore/constants/IniGraphModObjKeywords.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/WWMINames.h"
#include "AGRemapCore/data/IniParseData/WWMIParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/IniSectionGraph.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/buffers/SkeletonNumberingProbe.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/GuidedScaleFilter.h"
#include "AGRemapCore/model/textures/TexThumbprint.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/strategies/iniParsers/WWMISectionClassifier.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/constants/FileExt.h"
#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniFixData/WWMIFixer.h"
#include "AGRemapCore/data/IniFixData/WWMISections.h"
#include "AGRemapCore/data/RabbitFX.h"
#include "AGRemapCore/model/buffers/WWMIBlend.h"
#include "AGRemapCore/model/buffers/WWMIShapeKeys.h"
#include "AGRemapCore/model/files/TexcoordFile.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegSurroundedAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileAddEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileDownloadEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/VGRemapBlendEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/CustomShaderBackups.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAnchorAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAssetRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemove.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include <limits>
#include <type_traits>


namespace AGRemapCore {
    namespace {
        using L = WWMIList;
        using K = IniKeywords;
        using N = IniNamingTools;
        using C = GraphCollect<>;
        using Row = L::Row;
        using Rows = L::Rows;
        using ModObj = L::ModObj;
        using GraphId = L::GraphId;
        using Pair = L::Pair;
        using Section = IfTemplate<std::string, std::string>;
        using Apply = GraphVarApply;

        const std::string Rows_ = IniParseRows::Objs, Declared = IniParseRows::Declared;
        const std::string Overrides = "overrides", All = "all", This = "this", Linked = "linked";
        const std::string LinkedThis = "linkedThis", LinkedSections = "linkedSections", VertexCount = "global $mesh_vertex_count";
        const std::string& Texture = IniGraphModObjKeywords::Texture;

        std::string upperFirst(const std::string& name) {
            return name.empty() ? name : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])))) + name.substr(1);
        }

        std::string stripped(const std::string& value) {
            return std::string(StringTools::strip(value));
        }

        template <typename T>
        bool contains(const std::vector<T>& items, const T& item) {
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

        // the role the source's draws read at a register, in any letter case
        const std::string* roleAt(const std::vector<Pair>& regs, const std::string& key) {
            const std::string name = StringTools::toLower(stripped(key));
            for (const auto& [reg, role] : regs) {
                if (StringTools::toLower(reg) == name) {
                    return &role;
                }
            }
            return nullptr;
        }

        // whether component 'c' checks its textures' hashes (CheckTextureOverride = ps-tN): an override of a texture hash fires on
        // a draw only there -- WWMI skips the game's draw, so a component that checks none draws only what it binds itself
        bool checksTextures(const Rows& objRows, const std::string& c) {
            const std::vector<const Row*> checks = C::rowsOf(objRows, {ModObj("", c)}, std::vector<std::string>{K::CheckTextureOverride});
            return std::any_of(checks.begin(), checks.end(), [](const Row* r) {
                return StringTools::startsWith(StringTools::toLower(stripped(r->value)), K::TexRegPrefix);
            });
        }

        // a buffer of WWMI's shape keys: its name, how it is declared, the register its section binds it at, and its place in
        // WWMIShapeKeys' files and bytes
        struct ShapeKeyBuffer {
            std::string name, format, stride, reg;
            std::string WWMIShapeKeys::Files::* path;
            std::vector<std::uint8_t> WWMIShapeKeys::Bytes::* bytes;
        };

        std::vector<ShapeKeyBuffer> shapeKeyBuffers() {
            return {{"ShapeKeyVertexId", K::FormatR32UInt, "4", K::WWMIShapeKeyVertexIdReg, &WWMIShapeKeys::Files::vertexIds, &WWMIShapeKeys::Bytes::vertexIds},
                    {"ShapeKeyVertexOffset", "DXGI_FORMAT_R16_FLOAT", "2", K::WWMIShapeKeyVertexOffsetReg, &WWMIShapeKeys::Files::vertexOffsets, &WWMIShapeKeys::Bytes::vertexOffsets},
                    {"ShapeKeyOffset", "DXGI_FORMAT_R32G32B32A32_UINT", "16", K::WWMIShapeKeyOffsetReg, &WWMIShapeKeys::Files::offsets, &WWMIShapeKeys::Bytes::offsets}};
        }

        std::optional<std::string> existing(IniFile* ini, const std::string& resource) {
            return L::existing(ini, resource);
        }

        // the .ini is one 3DMigoto does not load, by its own name or a folder's
        bool disabled(IniFile* ini) {
            const std::filesystem::path path = FileService::strToPath(ini->getFile().value_or(""));
            return std::any_of(path.begin(), path.end(), [](const std::filesystem::path& part) { return N::isDisabled(FileService::pathToStr(part)); });
        }
    }


    std::optional<std::string> WWMIList::existing(IniFile* ini, const std::string& resource) {
        if (ini == nullptr || resource.empty()) {
            return std::nullopt;
        }
        const std::optional<std::string> path = ini->resourcePath(resource);
        return path.has_value() && std::filesystem::is_regular_file(FileService::strToPath(*path)) ? path : std::nullopt;
    }


    // ============================================================================================ the names the rules talk about

    WWMIList::Names::Names(const Table& table) {
        source = ModTypeIdTools::getName(table.source);     // not the registry: it is filled after the factories are made
        target = ModTypeIdTools::getName(table.target);

        for (const auto& [c, slot] : table.slots) {
            sourceObjs.emplace_back("", c);
            slotOf.emplace_back(c, slot);
            sourceOf[c] = c;
        }
        for (const auto& [r, reroute] : table.reroutes) {
            slotOf.emplace_back(r, reroute.slot);
            sourceOf[r] = reroute.component;
        }
        for (const auto& [c, slot] : table.slots) {
            reroutesOf[c];
        }
        for (const auto& [r, reroute] : table.reroutes) {
            reroutesOf[reroute.component].push_back(r);
        }
        for (const auto& [c, slot] : slotOf) {
            for (const std::string& name : {c, slot}) {
                number[name] = WWMIParser::slotWithPrefix(ModObj("", name), WWMINames::SlotPrefix).value_or(-1);
            }
        }
        for (const auto& [c, slot] : slotOf) {
            const bool second = contains(table.sameFile, c) || lookup(table.reroutes, c) != nullptr;
            targetObj[c] = ModObj(target, second ? slot + "_" + std::to_string(number[c]) : slot);
            if (!contains(targetObjs, targetObj[c])) {
                targetObjs.push_back(targetObj[c]);
            }
        }
        hashOnly = {ModObj("", "boneData"), ModObj("", "shapekeyOffsets"), ModObj("", "shapekeyScale")};

        // each list line: kind "" the main pass, "game" the main pass's game textures (bound where the mod binds only
        // after a draw), a pass name its other pass, "Overlay" a draw of her own shader over the section's own
        for (const auto& [c, main] : table.main) {
            for (const std::string kind : {"", "game"}) {
                for (const Role& role : main.roles) {
                    lines.push_back({c, kind, main.who, main.component, role.onDraw, role.role});
                }
            }
        }
        for (const auto& [c, passes] : table.other) {
            for (const auto& [pass, roles] : passes) {
                for (const Role& role : roles) {
                    lines.push_back({c, pass, target, *lookup(slotOf, c), role.onDraw + "@" + pass, role.role});
                }
            }
        }
        for (const auto& [c, overlay] : table.overlayRoles) {
            for (const std::string& role : overlay) {
                lines.push_back({c, "Overlay", source, c, role, role});
            }
        }
        for (const Line& line : lines) {
            const Pair role(sourceOf[line.section], line.role);
            if (lookup(table.created, line.role) == nullptr && !contains(roles, role)) {
                roles.push_back(role);
            }
            const Pair list(line.section, line.kind);
            if (!contains(lists, list)) {
                lists.push_back(list);
            }
        }
        for (const auto& [c, kind] : lists) {
            suffix[kind] = StringTools::startsWith(kind, "other") ? "Pass" + std::to_string(std::stoi(kind.size() > 5 ? kind.substr(5) : "1") - 1)
                : kind == "" ? "" : kind == "game" ? "Game" : kind;
            listName[{c, kind}] = N::getRemapFixName(K::CommandList + source + upperFirst(c) + "Textures" + suffix[kind], target);
            linesName[{c, kind}] = N::getRemapFixName(K::CommandList + source + upperFirst(c) + "TextureLines" + suffix[kind], target);
        }
        for (const auto& [c, role] : roles) {
            refName[role] = K::Resource + N::getModSuffixedName(upperFirst(role), K::RemapRef, target);
        }
        std::vector<std::string> downloaded;
        for (const Line& line : lines) {
            downloaded.push_back(line.role);
        }
        downloaded.insert(downloaded.end(), table.extraDownloads.begin(), table.extraDownloads.end());
        for (const std::string& role : downloaded) {
            if (lookup(table.created, role) == nullptr && lookup(download, role) == nullptr) {
                download.emplace_back(role, N::getRemapDLResourceName(source + upperFirst(role)));
            }
        }
        for (const auto& [role, created] : table.created) {
            made[role] = K::Resource + N::getRemapFixName(role, target);
        }
        texcoord = K::Resource + N::getRemapFixName("TexcoordNoNaN", target);
        fileGraphs = {GraphId(0, "", "texcoordFile")};
    }


    WWMIList::Step* WWMIList::ParserRun::named(const std::string& name, std::unique_ptr<Step> step) {
        Step* raw = step.get();
        raw->name = name;
        parser->keepAlive(std::shared_ptr<Step>(std::move(step)));
        return raw;
    }


    WWMIList::Step* WWMIList::FixerRun::named(const std::string& name, std::unique_ptr<Step> step) {
        Step* raw = step.get();
        raw->name = name;
        fixer->keepAlive(std::shared_ptr<Step>(std::move(step)));
        return raw;
    }


    const std::string& WWMIList::FixerRun::afterSharedList(const std::string& c) const {
        const auto own = afterSharedOf.find(c);
        return own == afterSharedOf.end() ? afterShared : own->second;
    }


    std::function<std::string(const std::string&)> WWMIList::FixerRun::besides(const std::string& component, const std::string& role, const std::string& other) const {
        const auto& bindings = found<Bindings>("bindings");
        const auto& linked = found<LinkedFiles>("linkedFiles");
        const auto pathOf = [this, &linked, &component](const std::string& ro, const std::string& value) -> std::optional<std::string> {
            const auto ref = names->refName.find(ro);
            const auto rel = linked.find({component, ro});
            if (ref != names->refName.end() && ref->second == value && rel != linked.end()) {
                return FileService::absPathOfRelPath(rel->second, iniFile->getFolder());
            }
            return iniFile->resourcePath(value);
        };
        const auto rowsOf = [&bindings, &component](const std::string& ro) {
            const auto rows = bindings.find({component, ro});
            return rows == bindings.end() ? Rows{} : rows->second;
        };
        const auto gameFile = [this](const std::string& ro) {
            return hash.count(ro) == 0 ? std::string() : FileService::absPathOfRelPath(DownloadTools::fixedFileName(names->source, upperFirst(ro), FileExt::DDS), iniFile->getFolder());
        };

        const Rows others = rowsOf(other);
        const auto beside = [&](const std::optional<Z3Predicate>& condition) {
            Rows held;
            for (const Row& row : others) {
                if (GraphCollect<>::anyUnder({row}, condition, z3)) {
                    held.push_back(row);
                }
            }
            return held.empty() ? gameFile(other) : pathOf(other, GraphCollect<>::valueUnder(held, "", condition, z3)).value_or("");
        };
        std::map<std::string, std::string> files;
        for (const Row& row : rowsOf(role)) {
            if (const std::optional<std::string> file = pathOf(role, row.value)) {
                files.emplace(FileService::pathKey(*file), beside(row.condition));
            }
        }
        if (const std::string game = gameFile(role); !game.empty()) {
            files.emplace(FileService::pathKey(game), beside(std::nullopt));
        }
        return [files](const std::string& file) {
            const auto it = files.find(FileService::pathKey(file));
            return it == files.end() ? std::string() : it->second;
        };
    }


    namespace {
        // the target's component and role the main pass's list of 'component' binds its code map 'codes' as
        const WWMIList::Names::Line& codeMapLine(const WWMIList::FixerRun& run, const std::string& component, const std::string& codes) {
            const auto& lines = run.names->lines;
            const auto line = std::find_if(lines.begin(), lines.end(), [&](const WWMIList::Names::Line& l) { return l.section == component && l.kind.empty() && l.role == codes; });
            if (line == lines.end()) {
                throw std::invalid_argument("no code map '" + codes + "' on the main pass of " + component);
            }
            return *line;
        }

        // what the source's shader adds to 'channel' for each material of the code map 'codes' (its ``<codes><what><material>``
        // rows), less what the target's adds for the material's new number
        GuidedScaleFilter carried(const WWMIList::FixerRun& run, const std::string& component, const std::string& codes, const std::string& what, std::size_t channel,
                                  const std::vector<std::uint8_t>& numbers) {
            const WWMIList::Names::Line& line = codeMapLine(run, component, codes);
            const auto added = [&what](const ModType* mod, const std::string& slot, const std::string& map, std::size_t material, const std::optional<Version>& version) {
                return static_cast<double>(mod->getMaterialCode(slot, map + what + std::to_string(material), version).value_or(0));
            };
            std::vector<std::array<double, 4>> amounts(numbers.size(), std::array<double, 4>{});
            for (std::size_t material = 0; material < numbers.size(); ++material) {
                amounts[material][channel] = added(run.source, component, codes, material, run.from) - added(run.target, line.component, line.onDraw, numbers[material], run.to);
            }
            return GuidedScaleFilter::byMaterial(amounts);
        }
    }


    std::function<void(TextureFile&)> WWMIList::FixerRun::carryMetalness(const std::string& component, const std::string& mask, const std::string& codes,
                                                                         const std::vector<std::uint8_t>& numbers) const {
        return [filter = carried(*this, component, codes, ".metalness.", 1, numbers), codesOf = besides(component, mask, codes)](TextureFile& tex) mutable {
            filter.guide = codesOf(tex.getSrc());
            filter.transform(tex);
        };
    }


    std::function<void(TextureFile&)> WWMIList::FixerRun::carryRoughness(const std::string& component, const std::string& normal, const std::string& mask,
                                                                         const std::string& codes, const std::vector<std::uint8_t>& numbers) const {
        return [filter = carried(*this, component, codes, ".roughness.", 3, numbers), codesOf = besides(component, normal, codes),
                maskOf = besides(component, normal, mask)](TextureFile& tex) mutable {
            filter.guide = codesOf(tex.getSrc());
            filter.opacity = maskOf(tex.getSrc());
            filter.transform(tex);
        };
    }


    std::function<void(TextureFile&)> WWMIList::FixerRun::carryShade(const std::string& component, const std::string& codes, long long material, long long number) const {
        struct Shade {
            std::array<double, 3> tint;     // the shader's own colour, linear
            long long row;                  // the ramp's row mixed into it
            double share;                   // how much of that row
        };
        const auto shadeOf = [](const ModType* mod, const std::string& slot, const std::string& map, long long number, const std::optional<Version>& version) {
            const auto [r, g, b, a] = mod->required(&ModType::getMaterialColour, "getMaterialColour", slot, map + ".shade", version).getTuple();
            const std::string ramp = map + ".ramp." + std::to_string(number);
            const auto code = [&](const std::string& name) { return mod->required(&ModType::getMaterialCode, "getMaterialCode", slot, name, version); };
            return Shade{{r / 255.0, g / 255.0, b / 255.0}, code(ramp), code(ramp + ".percent") / 100.0};
        };
        const Names::Line& line = codeMapLine(*this, component, codes);
        const Shade hers = shadeOf(source, component, codes, material, from), its = shadeOf(target, line.component, line.onDraw, number, to);

        return [hers, its](TextureFile& tex) {
            constexpr int Rows = 5;
            const int w = tex.getWidth(), h = tex.getHeight();
            const double power = tex.getGamma().has_value() ? 2.2 : 1.0;       // stored sRGB: the shader mixes decoded colours
            std::vector<std::uint8_t> px = tex.getPixels();
            const std::vector<std::uint8_t> read = px;
            for (int y = static_cast<int>(its.row) * h / Rows; y < (static_cast<int>(its.row) + 1) * h / Rows; ++y) {
                const int from = (2 * static_cast<int>(hers.row) + 1) * h / (2 * Rows);      // the middle of the row
                for (int x = 0; x < w; ++x) {
                    for (int k = 0; k < 3; ++k) {
                        const double ramp = std::pow(read[(static_cast<std::size_t>(from) * w + x) * 4 + k] / 255.0, power);
                        const double shade = (1 - hers.share) * hers.tint[k] + hers.share * ramp;
                        const double needed = std::min(1.0, std::max(0.0, (shade - (1 - its.share) * its.tint[k]) / its.share));
                        px[(static_cast<std::size_t>(y) * w + x) * 4 + k] = static_cast<std::uint8_t>(std::floor(std::pow(needed, 1 / power) * 255 + 0.5));
                    }
                }
            }
            tex.setPixels(std::move(px), w, h);
        };
    }


    // ======================================================================================================== the parser

    IniParseBuilder::Factory WWMIList::parser(Table table, Own own) {
        auto names = std::make_shared<Names>(table);
        if (own.derive) {
            own.derive(*names);
        }
        auto shared = std::make_shared<const Table>(std::move(table));

        return [shared, names, own](IniFile* iniFile, std::optional<int> modTypeId) -> std::shared_ptr<BaseIniParser<>> {
            const Table& table = *shared;
            const Names& n = *names;
            auto sourceType = std::make_shared<ModType>(*ModTypeIdTools::getModType(static_cast<int>(table.source)));
            auto targetType = std::make_shared<ModType>(*ModTypeIdTools::getModType(static_cast<int>(table.target)));
            ModType& S = *sourceType;
            const ModType& T = *targetType;
            const std::string& SOURCE = n.source;
            Z3Context* z3 = iniFile->getZ3Ctx();
            const std::optional<Version> FROM = iniFile->fromVersion, TO = iniFile->toVersion;   // the run's; none: each table's newest

            // the tables at the run's versions: each list line's register (a part her own shader draws: at that shader's
            // version, her copied game shaders being older than the game); which of her roles are masks; her skeleton's
            // numberings; her game textures' thumbprints and the API's thresholds
            std::map<std::string, std::optional<Version>> shaderAt;
            for (const auto& [c, game] : n.ownShaderOf) {
                shaderAt[c] = S.gameShaders->versionOf(S.required(&ModType::getGameShader, "getGameShader", game, FROM), {SOURCE, "", game});
            }
            L::LineRegs at;
            for (const Names::Line& line : n.lines) {
                if (line.kind == WWMINames::Overlay && !shaderAt.count(line.component) && !S.getTextureRegister(line.component, line.onDraw, FROM).has_value()) {
                    continue;       // a version at which her draws do not read it, so nothing is drawn with that shader of hers
                }
                const std::string reg = line.who == SOURCE
                    ? S.required(&ModType::getTextureRegister, "getTextureRegister", line.component, line.onDraw, shaderAt.count(line.component) ? shaderAt[line.component] : FROM)
                    : T.required(&ModType::getTextureRegister, "getTextureRegister", line.component, line.onDraw, TO);
                at.emplace_back(line.section, line.kind, reg, line.role);
            }
            std::set<std::string> masks;
            std::vector<std::string> roleNames;
            for (const auto& [c, role] : n.roles) {
                if (S.getTextureKind(c, role, FROM) == std::optional<std::string>("Mask")) {
                    masks.insert(role);
                }
                if (!contains(roleNames, role)) {
                    roleNames.push_back(role);
                }
            }
            const std::vector<SkeletonNumberingProbe::Numbering> numberings = S.getSkeletonNumberings(FROM);
            const auto thumbs = S.getTextureThumbprints(FROM);

            std::unique_ptr<WWMISectionClassifier> made = WWMISectionClassifier::buildDefaultClassifier(S, FROM, roleNames);
            auto parser = std::make_shared<WWMIParser>(iniFile, modTypeId, made->objects);
            WWMIParser* p = parser.get();
            p->keepAlive(sourceType);
            p->keepAlive(targetType);
            auto* classifier = static_cast<WWMISectionClassifier*>(&p->ownClassifier(std::move(made)));
            p->objTargetFuncs = {[classifier](MigotoParser<>&, const std::string& name, Section* section, bool, auto* part, const auto* kvps) {
                return classifier->classifyPart(name, section, part, kvps); }};
            p->disjointModObjs = false;
            p->keysToTrack = std::unordered_set<std::string>{K::Hash, K::MatchFirstIndex, K::MatchIndexCount};

            ParserRun run{iniFile, p, z3, FROM, TO, sourceType.get(), targetType.get(), &table, &n};
            const auto rows = [p](const std::string& name) -> const Rows& { return p->parseData().collected(name); };
            const auto apply = [&run](auto made) { const std::string into = made->into; return run.named(into, std::move(made)); };   // 'into' first: an argument may be moved from before another is read
            const auto collect = [&run](const std::string& name, std::unique_ptr<C> step) {
                return run.named(name, std::move(step));
            };
            const auto everyKey = [](const std::string&) { return true; };
            const std::vector<ModObj>& SOURCE_OBJS = n.sourceObjs;
            L::Steps steps;

            // ---- what the mod writes: each resource's declaration (its vertex count, and [Present]'s reset); every
            //      override's hash, `this` and tag; every line of the file; each component's keys with their `if`, here
            //      and in each linked .ini; the mod's overrides of her textures' hashes; every line of each linked .ini
            {
                auto global = std::make_unique<GraphCreate<>>(GraphId(0, "global", ""), nullptr);
                global->z3 = z3;
                global->sectionsOf = [iniFile](std::size_t group) {
                    std::vector<Section*> sections;
                    if (group == 0) {
                        for (auto& [name, section] : iniFile->getIfTemplates()) {
                            sections.push_back(section.get());
                        }
                    }
                    return sections;
                };
                steps.push_back(run.named("global", std::move(global)));

                auto declared = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{{GraphId(0, "global", ""),
                    {K::Filename, K::Type, K::Format, K::Stride, VertexCount, "post " + K::WWMIObjectDetected}}}, C::ByGraph<std::vector<std::string>>{}, Declared);
                steps.push_back(collect("collect", std::move(declared)));
                auto overrides = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{{GraphId(0, "global", ""), {K::Hash, K::This, K::FilterIndex}}},
                                                     C::ByGraph<std::vector<std::string>>{}, Overrides);
                overrides->withConditions = true;
                steps.push_back(collect("collect", std::move(overrides)));
                auto all = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{}, C::ByGraph<std::vector<std::string>>{}, All);
                all->keyMatches[GraphId(0, "global", "")] = everyKey;
                steps.push_back(collect("collect", std::move(all)));
                steps.push_back(run.named("global", std::make_unique<GraphRemove<>>(std::vector<GraphId>{GraphId(0, "global", "")})));

                auto objRows = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{}, C::ByGraph<std::vector<std::string>>{}, Rows_);
                auto linkedRows = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{}, C::ByGraph<std::vector<std::string>>{}, Linked);
                for (const ModObj& obj : SOURCE_OBJS) {
                    objRows->keyMatches[GraphId(0, obj.first, obj.second)] = everyKey;
                    linkedRows->keyMatches[GraphId(0, obj.first, obj.second)] = everyKey;
                }
                objRows->withConditions = linkedRows->withConditions = true;
                linkedRows->linked = true;
                steps.push_back(collect("collect", std::move(objRows)));
                steps.push_back(collect("collect", std::move(linkedRows)));
                auto textures = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{}, C::ByGraph<std::vector<std::string>>{}, This);
                for (const auto& [c, role] : n.roles) {
                    textures->keys[GraphId(0, Texture, role)] = {K::Hash, K::MatchPriority, K::This};
                }
                textures->withConditions = true;
                steps.push_back(collect("collect", std::move(textures)));
                auto linkedTextures = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{}, C::ByGraph<std::vector<std::string>>{}, LinkedThis);
                for (const auto& [c, role] : n.roles) {
                    linkedTextures->keys[GraphId(0, Texture, role)] = {K::Hash, K::This};
                }
                linkedTextures->withConditions = linkedTextures->linked = true;
                steps.push_back(collect("collect", std::move(linkedTextures)));

                const std::vector<IniFile*> linkedInis = iniFile->linkedInis();
                for (std::size_t i = 0; i < linkedInis.size(); ++i) {
                    const GraphId graph(0, "linkedGlobal", std::to_string(i));
                    auto create = std::make_unique<GraphCreate<>>(graph, nullptr);
                    create->z3 = z3;
                    create->sectionsOf = [linkedIni = linkedInis[i]](std::size_t group) {
                        std::vector<Section*> sections;
                        if (group == 0) {
                            for (auto& [name, section] : linkedIni->getIfTemplates()) {
                                sections.push_back(section.get());
                            }
                        }
                        return sections;
                    };
                    steps.push_back(run.named("linkedSections", std::move(create)));
                    auto lines = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{}, C::ByGraph<std::vector<std::string>>{}, LinkedSections + std::to_string(i));
                    lines->keyMatches[graph] = everyKey;
                    steps.push_back(collect("linkedSections", std::move(lines)));
                    steps.push_back(run.named("linkedSections", std::make_unique<GraphRemove<>>(std::vector<GraphId>{graph})));
                }
            }

            // ---- the mod's own tags on her passes: a `filter_index` the mod gives one of her pass shaders (any version's
            //      DrawPasses row), per component: (the stage it tests, `vs` or `ps`; the tag). A binding the mod writes
            //      under `if vs == <tag>` means that pass of hers, which the fix draws as the target's: its condition is read
            //      with the stage set to the tag
            steps.push_back(apply(Apply::of<Rows>({Overrides}, [&S, SOURCE, table](const Rows& overrides) {
                L::PassTags tags;
                for (const auto& [c, slot] : table.slots) {
                    auto& found = tags[c];
                    for (const Row* r : C::rowsOf(overrides, ModObj("global", ""), K::FilterIndex)) {
                        for (const Row* h : C::rowsOf(overrides, ModObj("global", ""), K::Hash)) {
                            if (h->section != r->section) {
                                continue;
                            }
                            for (const auto& key : S.drawPasses->getKeys(StringTools::toLower(stripped(h->value)), std::nullopt, {})) {
                                if (key.size() > 2 && key[0] == SOURCE && key[1] == c) {
                                    found.emplace_back(StringTools::endsWith(key[2], ".ps") ? "ps" : "vs", stripped(r->value));
                                }
                            }
                        }
                    }
                }
                return tags;
            }, "passTags")));

            // ---- where her own draws bind each role, in the layout of the game the mod was made for (its vb0's version,
            //      else the run's): the registers its own lines bind
            steps.push_back(apply(Apply::of<Rows>({Rows_}, [&S, SOURCE, SOURCE_OBJS, FROM](const Rows& objRows) -> std::optional<std::optional<Version>> {   // the version itself, none included
                for (const Row* r : C::rowsOf(objRows, SOURCE_OBJS, std::vector<std::string>{K::Hash})) {
                    if (std::optional<Version> v = S.hashes->versionOf(StringTools::toLower(stripped(r->value)), {SOURCE, K::Vb0}); v.has_value()) {
                        return v;
                    }
                }
                return FROM;
            }, "modVersion")));
            steps.push_back(apply(Apply::of<std::optional<Version>>({"modVersion"}, [&S, &n, table](const std::optional<Version>& version) {
                L::SourceRegs regs;
                for (const auto& [c, slot] : table.slots) {
                    auto& found = regs[c];
                    std::vector<std::string> roles;
                    for (const Names::Line& line : n.lines) {
                        if (!StringTools::startsWith(line.kind, "other") && n.sourceOf.at(line.section) == c && lookup(table.created, line.role) == nullptr
                                && !contains(roles, line.role)) {
                            roles.push_back(line.role);
                        }
                    }
                    for (const std::string& role : roles) {
                        for (const std::optional<std::string>& reg : {S.getTextureRegister(c, role + "@rabbitfx", version), S.getTextureRegister(c, role, version)}) {
                            if (reg.has_value() && std::none_of(found.begin(), found.end(), [&reg](const Pair& e) { return e.first == *reg; })) {
                                found.emplace_back(*reg, role);
                            }
                        }
                    }
                }
                return regs;
            }, "sourceRegs")));

            // ---- facts off the .ini
            //   merged: written for WWMI's merged skeleton (a vg_offset), so its bone ids are her merged skeleton's
            //   drawing: a component draws when a line of it draws, or runs a list this file does not hold (a library's)
            //   undrawn: one that draws nothing and skips the game's draw -- unless every component looks so
            //   draws: each component's own draws (not a called list's); roots: its sections; drawn: the components with
            //   a draw that are not undrawn
            //   texKeys: the texture registers each component's sections write, here and in the lists they run
            //   late: the texture registers each component's own sections bind only after one of them has drawn (those
            //   draws render with what the game bound) -- none where the mod replaces a texture by hash
            //   bypassed: the buffers the mod's shared list rebinds; resets: its [Present] resets $object_detected
            //   noMesh: the file has sections of her components but declares no mesh: no fix of its own
            steps.push_back(apply(Apply::of<Rows>({Rows_}, [SOURCE_OBJS](const Rows& objRows) {
                return !C::rowsOf(objRows, SOURCE_OBJS, std::vector<std::string>{K::WWMIVgOffset}).empty();
            }, "merged")));
            const auto callsElsewhere = [iniFile](const Row& r) {
                return r.key == K::Run && iniFile->getSection(stripped(r.value)) == nullptr && !WWMIParser::isWWMICall(r.value);
            };
            steps.push_back(apply(Apply::of<Rows>({Rows_}, [SOURCE_OBJS, callsElsewhere](const Rows& objRows) {
                L::ObjSet drawing;
                for (const ModObj& obj : SOURCE_OBJS) {
                    const auto runs = C::rowsOf(objRows, obj, K::Run);
                    if (!C::rowsOf(objRows, obj, K::DrawIndexed).empty()
                            || std::any_of(runs.begin(), runs.end(), [&](const Row* r) { return callsElsewhere(*r); })) {
                        drawing.insert(obj);
                    }
                }
                return drawing;
            }, "drawing")));
            steps.push_back(apply(Apply::of<Rows, L::ObjSet>({Rows_, "drawing"}, [SOURCE_OBJS](const Rows& objRows, const L::ObjSet& drawing) {
                L::ObjSet undrawn;
                for (const ModObj& obj : SOURCE_OBJS) {
                    if (!drawing.empty() && drawing.count(obj) == 0 && !C::rowsOf(objRows, obj, K::Handling, K::Skip).empty()) {
                        undrawn.insert(obj);
                    }
                }
                return undrawn;
            }, "undrawn")));
            steps.push_back(apply(Apply::of<Rows>({Rows_}, [SOURCE_OBJS](const Rows& objRows) {
                L::Draws draws;
                for (const ModObj& obj : SOURCE_OBJS) {
                    std::set<std::string> found;
                    for (const Row* r : C::rowsOf(objRows, obj, K::DrawIndexed)) {
                        if (r->section == r->rootSection) {
                            found.insert(stripped(r->value));
                        }
                    }
                    std::vector<std::string> sorted(found.begin(), found.end());
                    std::stable_sort(sorted.begin(), sorted.end(), [](const std::string& a, const std::string& b) {
                        return IniParseData::drawRangeOf(a).value_or(IniParseData::DrawRange{}) < IniParseData::drawRangeOf(b).value_or(IniParseData::DrawRange{});
                    });
                    draws[obj] = std::move(sorted);
                }
                return draws;
            }, "draws")));
            steps.push_back(apply(Apply::of<Rows>({Rows_}, [SOURCE_OBJS](const Rows& objRows) {
                L::Roots roots;
                for (const ModObj& obj : SOURCE_OBJS) {
                    for (const Row* r : C::rowsOf(objRows, obj)) {
                        roots[obj].insert(r->rootSection);
                    }
                    roots[obj];
                }
                return roots;
            }, "roots")));
            steps.push_back(apply(Apply::of<L::Draws, L::ObjSet>({"draws", "undrawn"}, [SOURCE_OBJS](const L::Draws& draws, const L::ObjSet& undrawn) {
                L::ObjSet drawn;
                for (const ModObj& obj : SOURCE_OBJS) {
                    if (undrawn.count(obj) == 0 && draws.count(obj) && !draws.at(obj).empty()) {
                        drawn.insert(obj);
                    }
                }
                return drawn;
            }, "drawn")));
            steps.push_back(apply(Apply::of<Rows>({Rows_}, [table](const Rows& objRows) {
                L::ByComponent keys;
                for (const auto& [c, slot] : table.slots) {
                    std::set<std::string> found;
                    for (const Row* r : C::rowsOf(objRows, ModObj("", c))) {
                        if (StringTools::startsWith(StringTools::toLower(stripped(r->key)), K::TexRegPrefix)) {
                            found.insert(stripped(r->key));
                        }
                    }
                    keys[c] = std::vector<std::string>(found.begin(), found.end());
                }
                return keys;
            }, "texKeys")));
            steps.push_back(apply(Apply::of<Rows, Rows>({Rows_, Overrides}, [table, callsElsewhere](const Rows& objRows, const Rows& overrides) {
                L::ByComponent late;
                if (!C::rowsOf(overrides, ModObj("global", ""), K::This).empty()) {
                    return late;
                }
                for (const auto& [c, slot] : table.slots) {
                    std::vector<const Row*> root;
                    for (const Row* r : C::rowsOf(objRows, ModObj("", c))) {
                        if (r->section == r->rootSection) {
                            root.push_back(r);
                        }
                    }
                    auto& found = late[c];
                    for (const Row* r : root) {
                        const std::string key = StringTools::toLower(stripped(r->key));
                        if (!StringTools::startsWith(key, K::TexRegPrefix) || contains(found, key)) {
                            continue;
                        }
                        if (std::any_of(root.begin(), root.end(), [&](const Row* d) {
                                return d->section == r->section && std::make_pair(d->position, d->line) < std::make_pair(r->position, r->line)
                                    && (d->key == K::DrawIndexed || callsElsewhere(*d)); })) {
                            found.push_back(key);
                        }
                    }
                }
                return late;
            }, "late")));
            steps.push_back(apply(Apply::of<Rows>({Rows_}, [SOURCE_OBJS](const Rows& objRows) {
                std::vector<std::string> bypassed;
                for (const std::string& reg : WWMIParser::bypassableBuffers()) {
                    const auto found = C::rowsOf(objRows, SOURCE_OBJS, std::vector<std::string>{reg});
                    if (std::any_of(found.begin(), found.end(), [](const Row* r) {
                            return StringTools::toLower(r->section) == StringTools::toLower(WWMINames::OverrideSharedResourcesList); })) {
                        bypassed.push_back(reg);
                    }
                }
                return bypassed;
            }, "bypassed")));
            steps.push_back(apply(Apply::of<Rows>({Declared}, [](const Rows& declared) {
                const auto found = C::rowsOf(declared, ModObj("global", ""), "post " + K::WWMIObjectDetected, std::string("0"));
                return std::any_of(found.begin(), found.end(), [](const Row* r) { return r->section == "Present"; });
            }, "resets")));
            steps.push_back(apply(Apply::of<Rows, Rows>({Declared, Rows_}, [](const Rows& declared, const Rows& objRows) {
                const auto files = C::rowsOf(declared, ModObj("global", ""), K::Filename);
                return !objRows.empty() && std::none_of(files.begin(), files.end(), [](const Row* r) {
                    return StringTools::toLower(r->section) == StringTools::toLower(K::WWMIPositionBuffer); });
            }, "noMesh")));
            if (own.parserFacts) {
                own.parserFacts(run, steps);
            }

            // ---- an undrawn component is none of this fix's (its target slot is hidden), and a component this file has no
            //      section of is no graph (an empty one still counts for `onlyWith`); a section that only WATCHES her vb0 is
            //      the fix's only in a file that draws none of her components
            for (const ModObj& obj : SOURCE_OBJS) {
                auto remap = std::make_unique<GraphGroupRemap<>>(GraphGroupRemap<>::RemapList{{GraphId(0, obj.first, obj.second), {}}});
                remap->onlyWhen = "undrawn";
                remap->onlyWhenKey = obj;
                steps.push_back(run.named("undrawn", std::move(remap)));
            }
            if (own.parserFilters) {
                own.parserFilters(run, steps);
            }
            {
                std::vector<GraphId> graphs;
                for (const ModObj& obj : SOURCE_OBJS) {
                    graphs.emplace_back(0, obj.first, obj.second);
                }
                auto filter = std::make_unique<GraphFilter<>>(std::move(graphs), [](const auto&, const auto&, std::size_t) { return true; });
                filter->removeEmptied = true;
                steps.push_back(run.named("undrawn", std::move(filter)));
                auto watch = std::make_unique<GraphFilter<>>(std::vector<GraphId>{GraphId(0, "", WWMIParseObjs::Watch)},
                    [p](const auto&, const auto&, std::size_t) { return p->parseData().collected(IniParseRows::Objs).empty(); });
                watch->removeEmptied = true;
                steps.push_back(run.named("watch", std::move(watch)));
            }

            // ---- which numbering of her skeleton the mod's bone ids are in: off its geometry (a merged mod), else its vb0's
            //      version -- for a mod from before the merged skeleton (its components' own ids), the newest from her oldest on
            //      at which her component maps still say the same --, else her oldest (the run's, for a character with none filed)
            steps.push_back(apply(Apply::of<bool, Rows>({"merged", Rows_}, [&S, SOURCE, SOURCE_OBJS, numberings, iniFile, FROM, table](bool merged, const Rows& objRows) -> std::optional<std::optional<Version>> {   // the version itself, none included
                const std::optional<std::string> position = iniFile->resourcePath(K::WWMIPositionBuffer), blend = iniFile->resourcePath(K::WWMIBlendBuffer);
                if (merged && numberings.size() > 1 && position.has_value() && blend.has_value()) {
                    const auto found = SkeletonNumberingProbe::probe(*position, *blend, iniFile->resourcePath(K::Resource + "BlendRemapVertexVGBuffer"),
                        numberings, [&]() { const auto c = S.getBoneCentroids(Version::parse(numberings.back().version));
                                            return std::unordered_map<long long, std::array<double, 3>>(c.begin(), c.end()); }());
                    if (found.has_value()) {
                        return Version::parse(numberings[found->best].version);
                    }
                }
                // a mod from before the merged skeleton: its components' own ids, lifted through her component maps -- read
                // from her oldest numbering (its vb0 says nothing of its ids: a restored mod carries a newer one), in the
                // newest at which those maps still say the same
                if (!merged && numberings.size() > 1) {
                    const auto mapsAt = [&](const std::optional<Version>& at) {
                        std::vector<std::unordered_map<long long, long long>> maps;
                        for (const auto& [c, slot] : table.slots) {
                            const std::optional<VGRemap> map = S.getVGRemap(SOURCE, at, at, c, std::string(""));
                            maps.push_back(map.has_value() ? map->getRemap() : std::unordered_map<long long, long long>{});
                        }
                        return maps;
                    };
                    std::optional<Version> at = Version::parse(numberings.front().version);
                    const auto oldest = mapsAt(at);
                    for (std::size_t i = 1; i < numberings.size() && mapsAt(Version::parse(numberings[i].version)) == oldest; ++i) {
                        at = Version::parse(numberings[i].version);
                    }
                    return at;
                }
                for (const Row* r : C::rowsOf(objRows, SOURCE_OBJS, std::vector<std::string>{K::Hash})) {
                    if (std::optional<Version> v = S.hashes->versionOf(StringTools::toLower(stripped(r->value)), {SOURCE, K::Vb0}); v.has_value()) {
                        return v;
                    }
                }
                return numberings.empty() ? FROM : Version::parse(numberings.front().version);
            }, "boneNumbering")));
            steps.back()->name = "boneNumbering";

            // ---- what binds each of her roles in the mod, in the order 3DMigoto runs it, each under its own `if`: what the
            //      component binds at the role's register, then -- where the component checks its textures
            //      (CheckTextureOverride = ps-tN) -- the mod's overrides of the role's hashes, oldest hash first
            //      (only the game's current one fires, so the newest a mod overrides has the last word) and one hash's
            //      sections as 3DMigoto runs them all, by match_priority then section name -- the last `this` has the last
            //      word where it fires -- a resource the mod could use only (its file in the folder and, for a mask, not
            //      flat); else a file that IS one of her game textures by its pixels (a mask not flat either); where this
            //      file binds none, what a LINKED .ini binds on the component's draw at that file's starting values, its
            //      file declared by the fix. A role left to the game is bound by nothing
            //   drawnWhere: the states each component draws in, which the bindings are asked to cover -- WWMI runs a mod's
            //   sections only once it has detected the object (`$object_detected == 1`), and a variable takes only the
            //   values the mod gives it (a condition is read at $object_detected = 1 too: the mod's overrides fire from its
            //   component's TriggerResourceOverrides after the section sets it, while the fix's lists run before)
            steps.push_back(apply(Apply::of<>({}, [p, z3, iniFile, SOURCE_OBJS]() {
                L::Where where;
                for (const ModObj& obj : SOURCE_OBJS) {
                    where[obj] = std::nullopt;
                    for (const auto& [graphObj, graph] : p->commandGraphs()) {
                        if (graphObj == obj && graph != nullptr && !graph->isEmpty()) {
                            const std::optional<Z3Predicate>& bounds = iniFile->variableBounds();
                            where[obj] = graph->usedWhere(std::remove_pointer_t<decltype(graph)>::drawUse, true) & Z3Predicate::valuesOf(*z3, K::WWMIObjectDetected, Ranges<long long>(std::vector<long long>{1}))
                                & (bounds.has_value() ? *bounds : Z3Predicate::trueValue(*z3));
                        }
                    }
                }
                return where;
            }, "drawnWhere")));
            steps.push_back(apply(Apply::of<>({}, [p, z3, iniFile]() {
                L::Starts starts;
                const std::vector<IniFile*> linkedInis = iniFile->linkedInis();
                for (std::size_t i = 0; i < linkedInis.size(); ++i) {
                    starts[linkedInis[i]->getFile().value_or("")] = p->parseData().startingValues(LinkedSections + std::to_string(i), *z3);
                }
                return starts;
            }, "linkedStart")));
            //   linkedFiles: per (component, role), the file a linked .ini binds at a register of the role on the component's
            //   draw, else the one its override of the role's hash binds where this file draws the component and checks its
            //   textures, showing at that file's starting values -- none of a disabled file's, which the game does not load, unless this one is disabled too
            steps.push_back(apply(Apply::of<Rows, L::ObjSet, Rows, Rows, L::Starts, L::SourceRegs>({Rows_, "drawing", Linked, LinkedThis, "linkedStart", "sourceRegs"},
                    [&n, table, iniFile, z3, masks](const Rows& objRows, const L::ObjSet& drawing, const Rows& linked, const Rows& linkedThis, const L::Starts& start,
                                                    const L::SourceRegs& sourceRegs) {
                L::LinkedFiles files;
                const auto take = [&](const Row* row, const std::string& c, const std::string& role) {
                    if (row->iniFile == nullptr || files.count({c, role}) || (disabled(row->iniFile) && !disabled(iniFile))) {
                        return;
                    }
                    const std::optional<std::string> path = existing(row->iniFile, row->value);
                    const auto found = start.find(row->iniFile->getFile().value_or(""));
                    if (path.has_value() && !(masks.count(role) && TexThumbprint::channelIsConstant(*path, 0))
                            && C::anyUnder({*row}, found == start.end() ? std::nullopt : found->second, z3)) {
                        files[{c, role}] = FileService::pathToIniStr(std::filesystem::relative(FileService::strToPath(*path), FileService::strToPath(iniFile->getFolder())));
                    }
                };
                for (const auto& [c, regs] : sourceRegs) {
                    for (const auto& [reg, role] : regs) {
                        if (!contains(n.roles, Pair(c, role)) || contains(table.gameOnly, role)) {
                            continue;
                        }
                        for (const Row* row : C::rowsOf(linked, ModObj("", c), reg)) {
                            take(row, c, role);
                        }
                    }
                }
                for (const auto& [c, role] : n.roles) {
                    if (contains(table.gameOnly, role) || !drawing.count(ModObj("", c)) || !checksTextures(objRows, c)) {
                        continue;
                    }
                    for (const Row* row : C::rowsOf(linkedThis, ModObj(Texture, role), K::This)) {
                        take(row, c, role);
                    }
                }
                return files;
            }, "linkedFiles")));
            //   identified: a file that IS one of her game textures by its pixels (TextureThumbprints, at the API's
            //   thresholds) -- of a texture override of a hash none of her roles is (an older generation, a mod's own), or a
            //   .dds the mod declares and no line names: (that texture's role, the resource, its condition)
            steps.push_back(apply(Apply::of<Rows, Rows, Rows>({Overrides, This, All}, [&S, &n, SOURCE, iniFile, thumbs](const Rows& overrides, const Rows& textures, const Rows& everything) {
                std::set<std::string> ofRoles;
                for (const auto& [c, role] : n.roles) {
                    for (const Row* t : C::rowsOf(textures, ModObj(Texture, role), K::This)) {
                        ofRoles.insert(t->section);
                    }
                }
                std::vector<std::pair<std::string, std::optional<Z3Predicate>>> candidates;
                for (const Row* r : C::rowsOf(overrides, ModObj("global", ""), K::This)) {
                    if (ofRoles.count(r->section) == 0) {
                        candidates.emplace_back(iniFile->resourceNamed(r->value), r->condition);
                    }
                }
                const auto values = C::rowsOf(everything, ModObj("global", ""));
                for (const Row* r : C::rowsOf(everything, ModObj("global", ""), K::Filename)) {
                    if (StringTools::endsWith(StringTools::toLower(stripped(r->value)), StringTools::toLower(FileExt::DDS))
                            && std::none_of(values.begin(), values.end(), [&](const Row* v) {
                                return StringTools::toLower(stripped(N::removeRefPrefix(v->value))) == StringTools::toLower(r->section); })) {
                        candidates.emplace_back(r->section, std::nullopt);
                    }
                }
                L::Identified identified;
                for (const auto& [resource, condition] : candidates) {
                    const std::optional<std::string> path = existing(iniFile, resource);
                    if (!path.has_value()) {
                        continue;
                    }
                    const std::optional<std::string> found = TexThumbprint::identifyFile(*path, thumbs, WWMIParser::ThumbprintSize, WWMIParser::IdentityMin, WWMIParser::IdentityGap);
                    if (!found.has_value()) {
                        continue;
                    }
                    const auto key = S.hashes->getKey(*found, std::nullopt, {SOURCE, std::nullopt}, false);
                    if (key.has_value() && key->size() > 1) {
                        identified.emplace_back((*key)[1], resource, condition);
                    }
                }
                return identified;
            }, "identified")));
            steps.push_back(apply(Apply::of<Rows, Rows, L::LinkedFiles, L::Identified, L::PassTags, L::SourceRegs>(
                    {Rows_, This, "linkedFiles", "identified", "passTags", "sourceRegs"},
                    [&S, &n, table, SOURCE, iniFile, masks](const Rows& objRows, const Rows& textures, const L::LinkedFiles& linked, const L::Identified& identified,
                                                            const L::PassTags& passTags, const L::SourceRegs& sourceRegs) {
                const auto usable = [&](const std::string& role, const std::string& resource) {
                    const std::optional<std::string> path = existing(iniFile, resource);
                    return path.has_value() && !(masks.count(role) && TexThumbprint::channelIsConstant(*path, 0));
                };
                L::Bindings bindings;
                for (const auto& [c, role] : n.roles) {
                    Rows& found = bindings[{c, role}];
                    if (contains(table.gameOnly, role)) {
                        continue;
                    }
                    std::vector<std::string> regs;
                    for (const auto& [reg, ro] : sourceRegs.at(c)) {
                        regs.push_back(reg);
                    }
                    std::vector<const Row*> ordered = C::rowsOf(objRows, {ModObj("", c)}, regs);
                    ordered.erase(std::remove_if(ordered.begin(), ordered.end(), [&, c = c, role = role](const Row* r) { return *roleAt(sourceRegs.at(c), r->key) != role; }), ordered.end());
                    std::vector<const Row*> overriding = checksTextures(objRows, c) ? C::rowsOf(textures, ModObj(Texture, role), K::This) : std::vector<const Row*>{};
                    const auto hashOf = [&](const Row* r) {
                        for (const Row* h : C::rowsOf(textures, ModObj(Texture, role), K::Hash)) {
                            if (h->section == r->section) {
                                return stripped(h->value);
                            }
                        }
                        return std::string();
                    };
                    const auto priorityOf = [&](const Row* r) {
                        for (const Row* pr : C::rowsOf(textures, ModObj(Texture, role), K::MatchPriority)) {
                            if (pr->section == r->section) {
                                return std::stoll(pr->value);
                            }
                        }
                        return 0LL;
                    };
                    std::stable_sort(overriding.begin(), overriding.end(), [&](const Row* a, const Row* b) {
                        return std::make_tuple(-S.hashes->age(SOURCE, hashOf(a)), priorityOf(a), a->section)
                            < std::make_tuple(-S.hashes->age(SOURCE, hashOf(b)), priorityOf(b), b->section);
                    });
                    // the section's own lines have the last word, as 3DMigoto runs them: one after the check overwrites what
                    // an override bound, and one before it leaves a texture of the mod's bound, which no override's hash matches
                    // RabbitFX reads its Cutoutmap in place of a role wherever its Diffuse is set, none there being no texture at all
                    const std::string* cutOutRole = roleAt(sourceRegs.at(c), RabbitFX::CutoutKey);
                    std::vector<const Row*> cutOut = cutOutRole != nullptr && *cutOutRole == role ? C::rowsOf(objRows, ModObj("", c), RabbitFX::DiffuseKey) : std::vector<const Row*>{};
                    ordered.insert(ordered.begin(), cutOut.begin(), cutOut.end());
                    ordered.insert(ordered.begin(), overriding.begin(), overriding.end());
                    const std::vector<Pair>& tags = passTags.at(c);
                    for (const Row* r : ordered) {
                        const bool none = contains(cutOut, r);
                        const std::string resource = none ? "null" : iniFile->resourceNamed(r->value);
                        if (!none && !usable(role, resource)) {
                            continue;
                        }
                        std::optional<Z3Predicate> condition;
                        if (r->condition.has_value()) {
                            const std::vector<Pair> stages = tags.empty() ? std::vector<Pair>{{K::WWMIObjectDetected, "1"}} : tags;
                            for (const auto& [stage, tag] : stages) {
                                Z3Predicate read = r->condition->withValue(K::WWMIObjectDetected, "1").withValue(stage, tag);
                                condition = condition.has_value() ? *condition | read : read;
                            }
                        }
                        found.push_back(Row::conditioned(resource, condition));
                    }
                    if (found.empty()) {
                        for (const auto& [idRole, resource, condition] : identified) {
                            if (idRole == role && usable(role, resource)) {
                                found.push_back(Row::conditioned(resource, condition));
                            }
                        }
                    }
                    if (found.empty() && linked.count({c, role})) {
                        found.push_back(Row::conditioned(n.refName.at(role), std::nullopt));
                    }
                }
                return bindings;
            }, "bindings")));
            //   strayLines: per (component, register), the files its own lines bind there that the fix's list does not: a flat mask
            steps.push_back(apply(Apply::of<Rows, L::SourceRegs>({Rows_, "sourceRegs"}, [iniFile, masks](const Rows& objRows, const L::SourceRegs& sourceRegs) {
                L::StrayLines stray;
                for (const auto& [c, regs] : sourceRegs) {
                    for (const auto& [reg, role] : regs) {
                        if (!masks.count(role) || !StringTools::startsWith(StringTools::toLower(reg), K::TexRegPrefix)) {
                            continue;
                        }
                        for (const Row* r : C::rowsOf(objRows, ModObj("", c), reg)) {
                            const std::optional<std::string> path = existing(iniFile, iniFile->resourceNamed(r->value));
                            if (path.has_value() && TexThumbprint::channelIsConstant(*path, 0)) {
                                stray[{c, reg}].insert(stripped(r->value));
                            }
                        }
                    }
                }
                return stray;
            }, "strayLines")));
            //   flatLeft: the flatLeft roles the mod binds a flat file for, which the game draws in place of a stand-in
            steps.push_back(apply(Apply::of<Rows, Rows, L::SourceRegs>({Rows_, This, "sourceRegs"}, [&n, table, iniFile](const Rows& objRows, const Rows& textures, const L::SourceRegs& sourceRegs) {
                L::PairSet flatLeft;
                for (const auto& [c, role] : n.roles) {
                    if (!contains(table.flatLeft, role)) {
                        continue;
                    }
                    std::vector<std::string> regs;
                    for (const auto& [reg, ro] : sourceRegs.at(c)) {
                        if (ro == role) {
                            regs.push_back(reg);
                        }
                    }
                    std::vector<const Row*> found = C::rowsOf(objRows, {ModObj("", c)}, regs);
                    for (const Row* r : C::rowsOf(textures, ModObj(Texture, role), K::This)) {
                        found.push_back(r);
                    }
                    for (const Row* r : found) {
                        const std::optional<std::string> path = existing(iniFile, iniFile->resourceNamed(r->value));
                        if (path.has_value() && TexThumbprint::channelIsConstant(*path, 0)) {
                            flatLeft.insert({c, role});
                        }
                    }
                }
                return flatLeft;
            }, "flatLeft")));
            for (const std::string& role : roleNames) {
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, "ref", role), nullptr);
                create->z3 = z3;
                create->sectionsOf = owned([p, z3, role, &n](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    const auto* linked = p->parseData().variables().find<L::LinkedFiles>("linkedFiles");
                    const auto* bindings = p->parseData().variables().find<L::Bindings>("bindings");
                    if (linked == nullptr || bindings == nullptr) {
                        return sections;
                    }
                    for (const auto& [key, rel] : *linked) {
                        if (key.second != role || bindings->count(key) == 0) {
                            continue;
                        }
                        const Rows& rows = bindings->at(key);
                        if (std::any_of(rows.begin(), rows.end(), [&](const Row& r) { return r.value == n.refName.at(role); })) {
                            sections.push_back(SectionText(*z3, n.refName.at(role)).key(K::Filename, rel).build());
                            break;
                        }
                    }
                    return sections;
                });
                steps.push_back(run.named("linkedFiles", std::move(create)));
            }
            if (own.parserEnd) {
                own.parserEnd(run, steps);
            }
            steps.push_back(run.named("lines", Apply::of<>({}, [at]() { return at; }, "lines")));     // each list line's register, for the fixer

            p->commandEdits.assign(steps.begin(), steps.end());
            return parser;
        };
    }
    // ========================================================================================================= the fixer

    IniFixBuilder::Factory WWMIList::fixer(Table table, Own own) {
        auto names = std::make_shared<Names>(table);
        if (own.derive) {
            own.derive(*names);
        }
        auto shared = std::make_shared<const Table>(std::move(table));

        return [shared, names, own](BaseIniParser<>* baseParser, const std::string& toModName, std::optional<int> modTypeId) -> std::shared_ptr<BaseIniFixer<>> {
            const Table& table = *shared;
            const Names& n = *names;
            const auto* parser = dynamic_cast<const TemplateParser*>(baseParser);
            IniFile* iniFile = baseParser->getIniFile();
            auto fixer = std::make_shared<WWMIFixer>(baseParser, toModName, modTypeId);
            fixer->copyPreamble = IniComments::GIMIObjMergerPreamble;
            auto sourceType = std::make_shared<ModType>(*ModTypeIdTools::getModType(static_cast<int>(table.source)));
            auto targetType = std::make_shared<ModType>(*ModTypeIdTools::getModType(static_cast<int>(table.target)));
            fixer->keepAlive(sourceType);
            fixer->keepAlive(targetType);
            const ModType& S = *sourceType;
            const ModType& T = *targetType;
            const std::string& SOURCE = n.source;
            const std::string& TARGET = n.target;
            Z3Context* z3 = iniFile->getZ3Ctx();
            const std::optional<Version> FROM = iniFile->fromVersion, TO = iniFile->toVersion;   // the run's; none: each table's newest

            auto runPtr = std::make_shared<FixerRun>();
            fixer->keepAlive(runPtr);
            FixerRun& run = *runPtr;
            run.iniFile = iniFile;
            run.fixer = fixer.get();
            run.parser = parser;
            run.z3 = z3;
            run.from = FROM;
            run.to = TO;
            run.source = &S;
            run.target = &T;
            run.table = &table;
            run.names = &n;
            run.toModName = toModName;
            const FixerRun& found = run;
            const auto fixName = [TARGET](const std::string& name) { return N::getRemapFixName(name, TARGET); };
            const auto join = [](const std::string& folder, const std::string& file) { return folder.empty() ? file : folder + "/" + file; };
            const auto runIs = [](const std::string& list) {
                return RegSurroundedAdd<>::RegMap{{K::Run, [list](const std::string& value) { return StringTools::toLower(stripped(value)) == StringTools::toLower(list); }}};
            };
            const std::vector<ModObj>& SOURCE_OBJS = n.sourceObjs;

            // the tables at the run's versions: the target's slots; her vertex group row onto the target's at the mod's
            // numbering (the blend remap's) and at her newest (the blend's); whether the target is past 256 bones -- a row
            // sends a bone past what an 8-bit blend id names, and one blend remap holds the row: her merged skeleton is then
            // remapped into the target's numbering and the blend goes through a blend remap
            const std::size_t slotCount = T.getComponentCount(WWMINames::SlotPrefix, TO);
            for (std::size_t i = 0; i < slotCount; ++i) {
                run.targetSlots.push_back(WWMINames::SlotPrefix + std::to_string(i));
            }
            const std::vector<SkeletonNumberingProbe::Numbering> numberings = S.getSkeletonNumberings(FROM);
            const std::optional<Version> NUMBERING = found.found<std::optional<Version>>("boneNumbering");
            const VGRemap ROW = S.required(&ModType::getVGRemap, "getVGRemap", TARGET, NUMBERING, TO, std::optional<std::string>(), std::optional<std::string>());
            const VGRemap NEWEST_ROW = S.required(&ModType::getVGRemap, "getVGRemap", TARGET, numberings.empty() ? FROM : Version::parse(numberings.back().version), TO, std::optional<std::string>(), std::optional<std::string>());
            {
                long long most = -1;
                std::set<long long> distinct;
                for (const auto& [from, to] : ROW.getRemap()) {
                    most = std::max(most, to);
                    distinct.insert(to);
                }
                run.past256 = most > WWMIBlend::MaxByteBone && distinct.size() <= WWMIBlend::RemapSize;
            }
            const bool PAST_256 = run.past256;
            const std::size_t remapBones = [&ROW]() { std::set<long long> d; for (const auto& e : ROW.getRemap()) { d.insert(e.second); } return d.size(); }();

            // her game textures: each role's hash at the run's version, fetched from its hash row's version folder; a role's
            // stand-in where the mod does not cover it -- her game texture, or the one the fix makes
            for (const auto& [role, resource] : n.download) {
                if (contains(table.gameLeft, role)) {
                    continue;
                }
                const std::optional<std::string> h = S.hashes->get({SOURCE, role}, FROM, false);
                if (h.has_value()) {
                    run.hash[role] = *h;
                    run.folderOf[role] = DownloadTools::versionFolder(*S.hashes->versionOf(*h, {SOURCE, role}));
                    run.fileOf[role] = "Texture" + *h;
                    run.standIn[role] = resource;
                }
            }
            for (const auto& [role, resource] : n.made) {
                run.standIn[role] = resource;
            }
            const std::optional<std::string> POSITION = iniFile->resourcePath(K::WWMIPositionBuffer), VERTEX_VG = iniFile->resourcePath(K::Resource + "BlendRemapVertexVGBuffer");
            const ResRegCollect<>::ResPredicate SKIPS = ResRegCollect<>::skipsKeywords();
            {
                const auto* row = parser->parseData().firstCollected(Declared, K::WWMIBlendBuffer, K::Filename);
                run.blendFile = row == nullptr ? "" : stripped(row->value);
                std::string slashed = run.blendFile;
                std::replace(slashed.begin(), slashed.end(), '\\', '/');
                run.meshFolder = slashed.find('/') == std::string::npos ? "" : slashed.substr(0, slashed.rfind('/'));
            }
            const std::string& MESH_FOLDER = run.meshFolder;

            // the WWMI runtime's values: her merged skeleton (remapped into the target's numbering past 256 bones, once a
            // frame on a latch where the mod resets detection); the lists a drawing section runs to merge its bones (the
            // merge window, each slot's list); the blend remap; the list after which a section's own lists run (the blend
            // remap's past 256 bones, else the shared list)
            // (past 256 bones) the blend remap's tables: one byte of a vertex names a bone, so where her row reaches more of
            // the target's than that, each component's draws get a table, and a skeleton gathered for it, of their own
            std::map<int, std::vector<std::pair<long long, long long>>> DRAWS;
            for (const auto& [c, slot] : table.slots) {
                auto& ranges = DRAWS[n.number.at(c)];
                for (const Row* r : C::rowsOf(parser->parseData().collected(Rows_), ModObj("", c), K::DrawIndexed)) {      // in a list it calls too: whose vertices these are
                    if (const std::optional<IniParseData::DrawRange> range = IniParseData::drawRangeOf(stripped(r->value))) {
                        ranges.push_back(*range);
                    } else if (StringTools::toLower(stripped(r->value)) == "auto") {      // the whole index buffer
                        ranges.emplace_back(std::numeric_limits<std::uint32_t>::max(), 0);
                    }
                }
            }
            const std::optional<std::string> INDEX = iniFile->resourcePath(K::WWMIIndexBuffer), BLEND = iniFile->resourcePath(K::WWMIBlendBuffer);
            std::optional<WWMIBlend::LegacyLift> LEGACY;
            if (!found.found<bool>("merged") && INDEX.has_value() && BLEND.has_value() && POSITION.has_value()) {
                LEGACY.emplace();
                LEGACY->indexPath = *INDEX;
                LEGACY->drawRanges = DRAWS;
                for (const auto& [c, slot] : table.slots) {
                    auto& map = LEGACY->vgMaps[n.number.at(c)];
                    for (const auto& [from, to] : S.required(&ModType::getVGRemap, "getVGRemap", SOURCE, NUMBERING, NUMBERING, std::optional<std::string>(c), std::optional<std::string>("")).getRemap()) {
                        map.resize(std::max(map.size(), static_cast<std::size_t>(from) + 1));      // the row has no order of its own
                        map[static_cast<std::size_t>(from)] = static_cast<int>(to);
                    }
                }
            }
            WWMIBlend::RemapTables TABLES;
            if (PAST_256 && BLEND.has_value() && POSITION.has_value() && INDEX.has_value()) {
                std::map<int, std::vector<std::pair<long long, long long>>> drawn;
                for (const auto& [number, ranges] : DRAWS) {
                    if (!ranges.empty()) {
                        drawn[number] = ranges;
                    }
                }
                TABLES = WWMIBlend::remapTables(*BLEND, VERTEX_VG.value_or(""), *POSITION, ROW, *INDEX, drawn, LEGACY);
            }
            const auto tableOf = [&TABLES, &n](const std::string& c) -> std::size_t {
                const auto at = TABLES.find(n.number.at(c));
                return at == TABLES.end() ? 0 : static_cast<std::size_t>(std::distance(TABLES.begin(), at));
            };
            WWMISections::Skeleton SKELETON;
            SKELETON.name = fixName;
            SKELETON.cb4Hash = T.hashes->get({TARGET, "cb4"}, TO, false).value_or("");
            SKELETON.mergedSkeletonSlots = WWMIFixer::mergedSkeletonSlotsFor(T.getMergedBoneCount(WWMINames::SlotPrefix, TO));
            SKELETON.remapped = PAST_256;
            SKELETON.latched = PAST_256 && found.found<bool>("resets");
            SKELETON.currentPoseInCb3Only = table.currentPoseInCb3Only;
            SKELETON.extraPoseWhereMarked = table.extraPoseWhereMarked;
            for (const auto& [number, bones] : TABLES) {
                SKELETON.blendRemapTables.push_back(bones.size());
            }
            SKELETON.blendRemapBones = PAST_256 ? remapBones : 0;
            SKELETON.blendRemapForward = PAST_256 ? fixName(K::WWMIBlendRemapForwardBuffer) : "";
            for (const std::string& slot : run.targetSlots) {
                SKELETON.slotWindows.emplace_back(T.vgOffsets->get({TARGET, "", slot}, TO, false).value_or(""), T.vgCounts->get({TARGET, "", slot}, TO, false).value_or(""));
            }
            std::set<std::string> MERGE_LISTS{fixName(WWMINames::MergeWindowList)};
            for (std::size_t i = 0; i < run.targetSlots.size(); ++i) {
                run.mergeList[static_cast<int>(i)] = WWMISections::mergeListName(SKELETON, static_cast<int>(i));
                MERGE_LISTS.insert(run.mergeList[static_cast<int>(i)]);
            }
            WWMISections::BlendRemap BLEND_REMAP;
            BLEND_REMAP.name = fixName;
            BLEND_REMAP.blendFile = N::getFixedBlendFile(run.blendFile, TARGET);
            BLEND_REMAP.remapFile = [join, MESH_FOLDER, TARGET](const std::string& which) { return join(MESH_FOLDER, N::getRemapElementName("", "BlendRemap" + which, TARGET) + ".buf"); };
            BLEND_REMAP.blendStride = 2 * static_cast<std::size_t>(table.influences);
            BLEND_REMAP.influences = static_cast<std::size_t>(table.influences);
            BLEND_REMAP.blendReg = K::WWMIBlendReg;
            BLEND_REMAP.tables = std::max<std::size_t>(TABLES.size(), 1);
            run.afterShared = PAST_256 ? WWMISections::blendRemapInitList(BLEND_REMAP) : WWMINames::OverrideSharedResourcesList;
            if (PAST_256) {
                for (const auto& [c, slot] : table.slots) {
                    run.afterSharedOf[c] = WWMISections::blendRemapInitList(BLEND_REMAP, tableOf(c));
                }
            }

            // each register the mod's own lines bind, onto the target's register of its role on the slot's main pass (a
            // register of no role there: dropped)
            const auto& lines = found.found<L::LineRegs>("lines");
            const auto& sourceRegs = found.found<L::SourceRegs>("sourceRegs");
            for (const auto& [c, slot] : table.slots) {
                auto& move = run.move[c];
                for (const auto& [reg, role] : sourceRegs.at(c)) {
                    if (!StringTools::startsWith(StringTools::toLower(reg), K::TexRegPrefix)) {
                        continue;
                    }
                    for (const auto& [c2, kind, to, ro] : lines) {
                        if (c2 == c && kind == "" && ro == role) {
                            move[reg] = to;
                            break;
                        }
                    }
                }
            }

            // what a pair's own steps add: graphs the remap writes into every file, graphs a game texture or a made one may
            // be bound in, target objects whose hashes are remapped, sections a step leaves alone (RabbitFX kept, own lists
            // and blends not rebound), a list's guard, what a hidden slot stashes, components drawn from a mesh of their own
            // (-> its blend), further remap entries
            run.fixGraphs = {GraphId(0, "", "fixSections"), GraphId(0, "", "skeleton"), GraphId(0, "", "blendRemap")};
            run.fixGraphs.insert(run.fixGraphs.end(), n.fileGraphs.begin(), n.fileGraphs.end());
            for (const auto& [c, kind] : n.lists) {
                run.fixGraphs.emplace_back(0, "list" + kind, c);
                run.boundGraphs.emplace_back(0, "list" + kind, c);
            }
            for (const auto& [role, resource] : n.download) {      // in the download order, as every step after reads them
                if (run.hash.count(role)) {
                    run.fixGraphs.emplace_back(0, "download", role);
                }
            }
            for (const auto& [role, created] : table.created) {
                run.fixGraphs.emplace_back(0, "created", role);
            }
            for (const auto& [c, role] : n.roles) {
                if (!contains(run.fixGraphs, GraphId(0, "ref", role))) {
                    run.fixGraphs.emplace_back(0, "ref", role);
                }
            }
            if (!table.hiddenMeshes.empty()) {
                run.fixGraphs.emplace_back(0, "", "hiddenMeshes");
            }
            for (const auto& [c, slot] : table.slots) {
                run.boundGraphs.emplace_back(0, "", c);
            }
            run.hashedObjs = n.targetObjs;
            run.hashedObjs.emplace_back(TARGET, WWMIParseObjs::Watch);
            const FixerHooks hooks = own.fixer ? own.fixer(run) : FixerHooks{};

            L::Steps steps;
            const auto named = [&run](const std::string& name, auto step) { return run.named(name, std::move(step)); };
            const auto apply = [&run](auto made) { const std::string into = made->into; return run.named(into, std::move(made)); };   // 'into' first: an argument may be moved from before another is read
            const auto objEdit = [&run](std::vector<std::pair<ModObj, std::vector<GraphGroupEdit<>::PartEdit*>>> edits) {
                GraphGroupEdit<>::IniEdits perObj;
                for (auto& [obj, partEdits] : edits) {
                    auto& into = perObj.edits[obj];
                    into.insert(into.end(), partEdits.begin(), partEdits.end());
                }
                return std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)});
            };
            const auto keep = [&run](auto edit) { return run.keep(std::move(edit)); };
            const auto reg = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<RegPartEdit<>>(run.keep(std::move(edit)))); };
            const auto graphEdit = [&run](auto edit) -> GraphGroupEdit<>::PartEdit* { return run.keep(std::make_unique<GraphPartEdit<>>(run.keep(std::move(edit)))); };

            // ---- a file that declares no mesh (a recolour, another mod's linked file) has no fix of its own: its graphs go
            //      first, so no later step declares, writes or fetches a file for it
            {
                auto giveUp = std::make_unique<GraphGroupRemove<>>();
                giveUp->onlyWhen = "noMesh";
                steps.push_back(named("giveUp", std::move(giveUp)));
            }

            // ---- the fix's files, each beside the mod's mesh: the texcoords cleaned for the target's passes (a NaN second
            //      UV zeroed, a U past 1 folded where its triangle does not straddle a tile), only where that changes
            //      something; what the blend remap reads besides the blend (the vertex group row of the mod's numbering, and
            //      -- a mod from before the merged skeleton -- its components lifted into her merged skeleton: VGRemaps
            //      component -> "", at the mod's numbering)
            steps.push_back(apply(Apply::of<>({}, [iniFile, parser, &n, join, MESH_FOLDER, TARGET]() {
                std::unordered_map<std::string, FileAddCreate<>::File> files;
                const std::optional<std::string> texcoord = iniFile->resourcePath(K::WWMITexcoordBuffer), index = iniFile->resourcePath(K::WWMIIndexBuffer);
                if (!texcoord.has_value() || !index.has_value()) {
                    return files;
                }
                const auto* format = parser->parseData().firstCollected(Declared, K::WWMITexcoordBuffer, K::Format);
                const auto* stride = parser->parseData().firstCollected(Declared, K::WWMITexcoordBuffer, K::Stride);
                const std::string fmt = format == nullptr ? K::FormatR16G16Float : stripped(format->value);
                const std::string strideStr = stride == nullptr ? "16" : stripped(stride->value);
                std::optional<std::vector<std::uint8_t>> cleaned = TexcoordFile::cleanedBytes(*texcoord, std::stoul(strideStr), *index);
                if (cleaned.has_value()) {
                    FileAddCreate<>::File file;
                    file.keys = {{K::Type, K::Buffer}, {K::Format, fmt}, {K::Stride, strideStr}};
                    file.file = join(MESH_FOLDER, TARGET + K::Remap + "Texcoord.buf");
                    file.bytes = std::move(*cleaned);
                    files[n.texcoord] = std::move(file);
                }
                return files;
            }, "texcoordFile")));

            steps.push_back(apply(Apply::of<>({}, [BLEND, POSITION, VERTEX_VG, INDEX, ROW, PAST_256, BLEND_REMAP, LEGACY, TABLES, DRAWS]() -> std::optional<WWMIBlend::RemapInputs> {
                if (!BLEND.has_value() || !POSITION.has_value()) {
                    return std::nullopt;
                }
                WWMIBlend::RemapInputs inputs;
                inputs.positionPath = *POSITION;
                inputs.vertexVGPath = VERTEX_VG.value_or("");
                inputs.row = ROW;
                if (PAST_256) {
                    inputs.files = {BLEND_REMAP.remapFile("VertexVG"), BLEND_REMAP.remapFile("Forward"), BLEND_REMAP.remapFile("Reverse")};
                }
                inputs.legacy = LEGACY;
                inputs.tables = TABLES;
                inputs.indexPath = INDEX.value_or("");
                inputs.drawRanges = DRAWS;
                return inputs;
            }, "blendInputs")));
            if (table.shapeKeysReordered) {
                steps.push_back(apply(Apply::of<>({}, [iniFile, parser, &S, fixName, join, MESH_FOLDER, TARGET, FROM, TO]() {
                    std::unordered_map<std::string, FileAddCreate<>::File> files;
                    WWMIShapeKeys::Files keys;
                    for (const ShapeKeyBuffer& buffer : shapeKeyBuffers()) {
                        if (parser->parseData().firstCollected(Declared, K::Resource + buffer.name + "Buffer", K::Filename) == nullptr) {
                            return files;
                        }
                        keys.*buffer.path = iniFile->resourcePath(K::Resource + buffer.name + "Buffer").value_or("");
                    }
                    if (!WWMIShapeKeys::checkReorder(keys, S.required(&ModType::getShapeKeyRemap, "getShapeKeyRemap", TARGET, FROM, TO)).empty()) {
                        return files;       // not buffers the order applies to: the mod's own stay
                    }
                    for (const ShapeKeyBuffer& buffer : shapeKeyBuffers()) {
                        FileAddCreate<>::File file;
                        file.keys = {{K::Type, K::Buffer}, {K::Format, buffer.format}, {K::Stride, buffer.stride}};
                        file.file = join(MESH_FOLDER, N::getRemapElementName("", buffer.name, TARGET) + ".buf");
                        file.makeBytes = [keys, bytes = buffer.bytes, &S, TARGET, FROM, TO]() {
                            return WWMIShapeKeys::reordered(keys, S.required(&ModType::getShapeKeyRemap, "getShapeKeyRemap", TARGET, FROM, TO)).*bytes;
                        };
                        files[K::Resource + fixName(buffer.name + "Buffer")] = std::move(file);
                    }
                    return files;
                }, "shapeKeyFiles")));
                steps.push_back(apply(Apply::of<std::unordered_map<std::string, FileAddCreate<>::File>>({"shapeKeyFiles"},
                    [](const std::unordered_map<std::string, FileAddCreate<>::File>& files) { return !files.empty(); }, "shapeKeysReordered")));
            }
            if (hooks.files) {
                hooks.files(steps);
            }
            steps.push_back(apply(Apply::of<std::unordered_map<std::string, FileAddCreate<>::File>>({"texcoordFile"},
                [](const std::unordered_map<std::string, FileAddCreate<>::File>& files) { return !files.empty(); }, "texcoordCleaned")));

            // ---- per source component, after the shared list: the skeleton of its table (where the blend remap has several),
            //      its slot's merge and (past 256 bones) the blend remap --
            //      where the target is past 256 bones or the mod is from before the merged skeleton, whose merge the mod's
            //      own lists do not do (a component drawn from its own mesh: a pair's own step)
            steps.push_back(apply(Apply::of<bool>({"merged"}, [PAST_256](bool merged) { return PAST_256 || !merged; }, "merging")));
            {
                std::vector<std::pair<ModObj, std::vector<GraphGroupEdit<>::PartEdit*>>> edits;
                for (const ModObj& obj : SOURCE_OBJS) {
                    if (run.ownMeshes.count(obj)) {
                        continue;
                    }
                    RegSurroundedAdd<>::Additions added;
                    for (const auto& [key, value] : WWMISections::skeletonTable(SKELETON, tableOf(obj.second))) {
                        added.emplace_back(key, value);
                    }
                    added.emplace_back(K::Run, WWMISections::mergeListName(SKELETON, n.number.at(*lookup(table.slots, obj.second))));
                    if (PAST_256) {
                        added.emplace_back(K::Run, run.afterSharedList(obj.second));
                    }
                    edits.push_back({obj, {graphEdit(std::make_unique<RegSurroundedAdd<>>(added, runIs(WWMINames::OverrideSharedResourcesList), RegSurroundedAdd<>::RegMap{}, false))}});
                }
                auto calls = objEdit(std::move(edits));
                calls->onlyWhen = "merging";
                steps.push_back(named("textureListCalls", std::move(calls)));
            }
            if (hooks.calls) {
                hooks.calls(steps);
            }

            // ---- the shared list parks each buffer it rebinds before rebinding it, and the cleanup list puts them back
            //      -- and, where a second section draws on one slot in this file, the game's bone data too: that section merges
            //      its slot's bones from the same draw, and from the merged skeleton the first one left bound it would copy the
            //      wrong bones over them. Past 256 bones the merge takes only the game's own bone data, so nothing is parked --
            //      but where the blend remap has several tables, whose second section must bind its own skeleton in turn
            const auto& bypassed = found.found<std::vector<std::string>>("bypassed");
            const std::vector<std::string> BONE_DATA = (!PAST_256 || TABLES.size() > 1) && !(table.sameFile.empty() && table.reroutes.empty())
                ? std::vector<std::string>{K::WWMIBoneDataCb, K::WWMIExtraBoneDataCb} : std::vector<std::string>{};
            // each buffer the shared list rebinds -> (register, where it is parked) of what is parked before it
            std::vector<std::pair<std::string, WWMISections::Bypasses>> parked;
            for (const std::string& reg : bypassed) {
                std::vector<std::string> before{reg};
                if (reg == K::Ib) {
                    before.insert(before.end(), BONE_DATA.begin(), BONE_DATA.end());
                }
                WWMISections::Bypasses& parks = parked.emplace_back(reg, WWMISections::Bypasses{}).second;
                for (const std::string& r : before) {
                    parks.emplace_back(r, K::Resource + fixName("Bypass" + upperFirst(IniNamingTools::getRegTag(r))));
                }
            }
            steps.push_back(apply(Apply::of<std::vector<std::string>>({"bypassed"}, [](const std::vector<std::string>& b) { return !b.empty(); }, "bypassing")));
            {
                std::vector<std::pair<ModObj, std::vector<GraphGroupEdit<>::PartEdit*>>> edits;
                for (const ModObj& obj : SOURCE_OBJS) {
                    std::vector<GraphGroupEdit<>::PartEdit*> partEdits;
                    for (const auto& [reg, before] : parked) {
                        std::vector<Pair> parks;
                        for (const auto& [r, resource] : before) {
                            parks.emplace_back(resource, K::Ref + " " + r);
                        }
                        auto* anchor = keep(std::make_unique<RegAnchorAdd<>>(std::vector<std::string>{reg},
                            [parks](const std::string&, const std::string&) { return std::optional<std::vector<Pair>>(parks); },
                            RegAnchorAdd<>::Placement::Before, nullptr, true, true));
                        partEdits.push_back(keep(std::make_unique<RegPartEdit<>>(anchor, [](const std::string& section) {
                            return StringTools::toLower(section) == StringTools::toLower(WWMINames::OverrideSharedResourcesList); })));
                    }
                    auto* restore = keep(std::make_unique<RegAdd<>>(std::vector<Pair>{{K::Run, WWMISections::restoreListName(TARGET)}}, true, true));
                    partEdits.push_back(keep(std::make_unique<RegPartEdit<>>(restore, [](const std::string& section) {
                        return StringTools::toLower(section) == StringTools::toLower(WWMINames::CleanupSharedResourcesList); })));
                    edits.push_back({obj, std::move(partEdits)});
                }
                auto bypass = objEdit(std::move(edits));
                bypass->onlyWhen = "bypassing";
                steps.push_back(named("bypass", std::move(bypass)));
            }

            // ---- the fix's own sections, when the mod draws any of her components: the pass shaders' tags, the parked
            //      buffers' resources and their restore list; her merged skeleton (past 256 bones, or for a mod from before
            //      it) and the blend remap (past 256 bones)
            {
                auto fixSections = std::make_unique<GraphCreate<>>(GraphId(0, "", "fixSections"), nullptr);
                fixSections->z3 = z3;
                fixSections->onlyWith = SOURCE_OBJS;
                fixSections->sectionsOf = owned([z3, &T, TO, fixName, parked, TARGET](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    const auto passes = WWMIFixer::passOverrides(T, TO);
                    for (std::size_t i = 0; i < passes.size(); ++i) {
                        sections.push_back(SectionText(*z3, fixName("ShaderOverridePass" + std::to_string(i))).keys({{K::Hash, passes[i].first}, {K::FilterIndex, passes[i].second}}).build());
                    }
                    // a pass's pixel shader's tag (`<pass>.psTag`), where two passes of one vertex shader need telling apart
                    std::vector<Pair> psTags;
                    const std::size_t slots = T.getComponentCount(WWMINames::SlotPrefix, TO);
                    for (std::size_t s = 0; s < slots; ++s) {
                        const std::string slot = WWMINames::SlotPrefix + std::to_string(s);
                        for (const std::string kind : {"main", "other"}) {
                            for (const std::string& pass : T.getDrawPassNames(slot, kind, TO)) {
                                const std::optional<std::string> ps = T.getDrawPass(slot, pass + ".ps", TO), tag = T.getDrawPass(slot, pass + ".psTag", TO);
                                if (ps.has_value() && tag.has_value() && std::none_of(psTags.begin(), psTags.end(), [&ps](const Pair& p) { return p.first == *ps; })) {
                                    psTags.emplace_back(*ps, *tag);
                                }
                            }
                        }
                    }
                    for (std::size_t i = 0; i < psTags.size(); ++i) {
                        sections.push_back(SectionText(*z3, fixName("ShaderOverridePassPs" + std::to_string(i))).keys({{K::Hash, psTags[i].first}, {K::FilterIndex, psTags[i].second}}).build());
                    }
                    WWMISections::Bypasses bypasses;
                    for (const auto& [reg, before] : parked) {
                        bypasses.insert(bypasses.end(), before.begin(), before.end());
                    }
                    for (auto& section : WWMISections::bypassSections(*z3, bypasses, WWMISections::restoreListName(TARGET))) {
                        sections.push_back(std::move(section));
                    }
                    return sections;
                });
                steps.push_back(named("fixSections", std::move(fixSections)));

                auto skeleton = std::make_unique<GraphCreate<>>(GraphId(0, "", "skeleton"), nullptr);
                skeleton->z3 = z3;
                skeleton->onlyWith = SOURCE_OBJS;
                skeleton->sectionsOf = owned([z3, SKELETON, PAST_256, &found](std::size_t) {
                    const bool legacy = !found.found<bool>("merged");
                    return PAST_256 || legacy ? WWMISections::skeletonSections(*z3, SKELETON, legacy) : std::vector<std::unique_ptr<Section>>{};
                });
                steps.push_back(named("skeleton", std::move(skeleton)));

                auto blendRemap = std::make_unique<GraphCreate<>>(GraphId(0, "", "blendRemap"), nullptr);
                blendRemap->z3 = z3;
                blendRemap->onlyWith = SOURCE_OBJS;
                blendRemap->sectionsOf = owned([z3, BLEND_REMAP, PAST_256](std::size_t) {
                    return PAST_256 ? WWMISections::blendRemapSections(*z3, BLEND_REMAP) : std::vector<std::unique_ptr<Section>>{};
                });
                steps.push_back(named("blendRemap", std::move(blendRemap)));
            }

            // ---- each target section's texture lists: its lines, in register order, each the mod's binding of the role
            //      with the last word where its component draws -- its stand-in first where those do not cover every state
            //      (and in the game list, which runs where the mod binds only after a draw, the stand-in alone), but nothing
            //      for a role whose flat file the mod leaves to the game -- and a list running them on the passes of the slot
            //      it goes to; a list with no line is none. A pass the target's table says a remap does not draw on
            //      (`<pass>.draw = none`), or the source's table says the component is not drawn on (`<pass>.remapDraw = none`),
            //      is told so
            steps.push_back(apply(Apply::of<L::LineRegs, L::Bindings, L::Where, L::PairSet, L::ByComponent>({"lines", "bindings", "drawnWhere", "flatLeft", "late"},
                    [&n, &run, &S, &T, FROM, TO](const L::LineRegs& lines, const L::Bindings& bindings, const L::Where& drawnWhere, const L::PairSet& flatLeft, const L::ByComponent& late) {
                L::ListLines listLines;
                for (const auto& [c, kind] : n.lists) {
                    Rows& out = listLines[{c, kind}];
                    const std::string& src = n.sourceOf.at(c);
                    const auto lateOf = late.find(src);
                    if (kind == "game" && (lateOf == late.end() || lateOf->second.empty())) {
                        continue;
                    }
                    const auto whereOf = drawnWhere.find(ModObj("", src));
                    const std::optional<Z3Predicate>* where = whereOf == drawnWhere.end() || !whereOf->second.has_value() ? nullptr : &whereOf->second;
                    if (where != nullptr) {
                        for (const auto& [c2, kind2, reg, role] : lines) {
                            if (c2 != c || kind2 != kind) {
                                continue;
                            }
                            const auto bound = bindings.find({src, role});
                            const Rows mod = bound == bindings.end() ? Rows{} : bound->second;
                            if (run.standIn.count(role) && flatLeft.count({src, role}) == 0 && (kind == "game" || !C::covers(mod, *where))) {
                                out.push_back(Row::conditioned(run.standIn.at(role), std::nullopt, reg));
                            }
                            if (kind != "game") {
                                for (Row& row : C::lastWord(mod, *where, reg)) {
                                    out.push_back(std::move(row));
                                }
                            }
                        }
                    }
                    const std::optional<std::string> NONE("none");
                    if (kind != "" && kind != "game" && where != nullptr
                        && (T.getDrawPass(*lookup(n.slotOf, c), kind + ".draw", TO) == NONE || S.getDrawPass(src, kind + ".remapDraw", FROM) == NONE)) {
                        out.push_back(Row::conditioned("null", std::nullopt, K::Ib));
                    }
                }
                return listLines;
            }, "listLines")));
            if (hooks.lines) {
                hooks.lines(steps);
            }
            for (const auto& [c, kind] : n.lists) {
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, "list" + kind, c), nullptr);
                create->z3 = z3;
                create->onlyWith = {ModObj("", n.sourceOf.at(c))};
                create->sectionsOf = owned([z3, &T, TO, &n, &run, &found, table, c = c, kind = kind](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    const Rows& listLines = found.found<L::ListLines>("listLines").at({c, kind});
                    const L::ObjSet& drawn = found.found<L::ObjSet>("drawn");
                    if (listLines.empty() || (drawn.count(ModObj("", c)) == 0 && lookup(table.slots, c) == nullptr)) {
                        return sections;
                    }
                    SectionText list(*z3, n.listName.at({c, kind}));
                    const auto guard = run.guardOf.find({c, kind});
                    if (guard != run.guardOf.end() && !guard->second.has_value()) {
                        list.key(K::Run, n.linesName.at({c, kind}));
                    } else {
                        const std::string given = guard == run.guardOf.end() ? "" : *guard->second;
                        list.open(!given.empty() ? given : WWMIFixer::passGuard(T, *lookup(n.slotOf, c), kind == "" || kind == "game" ? "main" : kind, TO))
                            .key(K::Run, n.linesName.at({c, kind})).close();
                    }
                    sections.push_back(list.build());
                    sections.push_back(C::templateOf(listLines, *z3, n.linesName.at({c, kind})));
                    return sections;
                });
                steps.push_back(named("textureLists", std::move(create)));
            }
            // ---- the target's own meshes the mod's outfit replaces (one drawn in the overworld only, say): skipped
            if (!table.hiddenMeshes.empty()) {
                auto hidden = std::make_unique<GraphCreate<>>(GraphId(0, "", "hiddenMeshes"), nullptr);
                hidden->z3 = z3;
                hidden->onlyWith = n.sourceObjs;
                hidden->sectionsOf = owned([&T, &table, z3, fixName, TARGET, TO](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    for (std::size_t i = 0; i < table.hiddenMeshes.size(); ++i) {
                        sections.push_back(SectionText(*z3, fixName(K::TextureOverride + TARGET + "HiddenMesh" + std::to_string(i)))
                            .prefix("; a mesh of " + TARGET + "'s own outfit the mod replaces: skipped").key(K::Hash, *T.hashes->get({TARGET, table.hiddenMeshes[i]}, TO, true))
                            .open(K::WWMIModEnabled).key(K::Handling, K::Skip).close().build());
                    }
                    return sections;
                });
                steps.push_back(named("hiddenMeshes", std::move(hidden)));
            }
            if (hooks.sections) {
                hooks.sections(steps);
            }

            // ---- each list runs from its component: the main list first thing, the others after the section's own lists
            //      (after its own mesh's blend, for a component drawn from one)
            for (const auto& [c, main] : table.main) {
                if (lookup(table.slots, c) == nullptr) {
                    continue;
                }
                auto calls = objEdit({{ModObj("", c), {graphEdit(std::make_unique<RegSurroundedAdd<>>(RegSurroundedAdd<>::Additions{{K::Run, n.listName.at({c, ""})}},
                    RegSurroundedAdd<>::RegMap{{K::MatchFirstIndex, [](const std::string&) { return true; }}}))}}});
                calls->onlyWith = {ModObj("list", c)};
                steps.push_back(named("textureListCalls", std::move(calls)));
            }
            for (const auto& [c, kind] : n.lists) {
                if (kind.empty() || kind == "Overlay" || lookup(table.slots, c) == nullptr) {
                    continue;
                }
                const auto ownMesh = run.ownMeshes.find(ModObj("", c));
                std::set<std::string> ownBlends;
                for (const auto& [obj, blend] : run.ownMeshes) {
                    ownBlends.insert(blend);
                }
                RegSurroundedAdd<>::RegMap after = ownMesh != run.ownMeshes.end()
                    ? RegSurroundedAdd<>::RegMap{{K::WWMIBlendReg, [ownBlends](const std::string& value) { return ownBlends.count(stripped(value)) != 0; }}}
                    : runIs(run.afterSharedList(c));
                auto calls = objEdit({{ModObj("", c), {graphEdit(std::make_unique<RegSurroundedAdd<>>(RegSurroundedAdd<>::Additions{{K::Run, n.listName.at({c, kind})}},
                    after, RegSurroundedAdd<>::RegMap{}, false))}}});
                calls->onlyWith = {ModObj("list" + kind, c)};
                steps.push_back(named("textureListCalls", std::move(calls)));
            }
            if (hooks.bindings) {
                hooks.bindings(steps);
            }

            // ---- the cleaned texcoords, where the clean changed anything: bound after the section's own lists, in every
            //      remapped section
            {
                std::vector<std::pair<ModObj, std::vector<GraphGroupEdit<>::PartEdit*>>> edits;
                for (const ModObj& obj : SOURCE_OBJS) {
                    edits.push_back({obj, {graphEdit(std::make_unique<RegSurroundedAdd<>>(RegSurroundedAdd<>::Additions{{K::WWMITexcoordReg, n.texcoord}},
                        runIs(run.afterSharedList(obj.second)), RegSurroundedAdd<>::RegMap{}, false))}});
                }
                auto clean = objEdit(std::move(edits));
                clean->onlyWhen = "texcoordCleaned";
                steps.push_back(named("cleanTexcoords", std::move(clean)));
            }

            // ---- a pass of hers drawn with her own game shader on the target (`<pass>.gameShader`, a GameShaders row). Each
            //      draw of such a component runs a list that, on the target slot's pass of the same name (its vertex shaders'
            //      tags, and its pixel shader's `<pass>.psTag` where it has one), draws it through a CustomShader with her
            //      shader -- its code and constant buffers files beside the mod's mesh, the textures the lists bound at the
            //      target's registers moved to hers (`ref`), a role of hers the target has no register for bound by her overlay
            //      list (`overlayRoles`) -- and as it was on the slot's other passes. The faces it culls are the target slot's, or her
            //      own where the two characters' passes differ (`<pass>.cull`).
            //      Every register a CustomShader assigns is saved before it runs and put back after (a later draw reads it)
            {
                const auto drawId = [](const std::string& value) {      // a draw's value, spelled as a section name can be
                    std::string id;
                    bool gap = false;
                    for (unsigned char ch : stripped(value)) {
                        ch = ch == '-' ? 'm' : ch;
                        if (ch >= 128 || (!std::isalnum(ch) && ch != '_')) {
                            gap = true;
                            continue;
                        }
                        if (gap && !id.empty()) {
                            id += '_';
                        }
                        id += static_cast<char>(ch);
                        gap = false;
                    }
                    return id;
                };
                const auto listName = [fixName, drawId](const std::string& c, const std::string& value) {
                    return K::CommandList + fixName("OwnShader" + upperFirst(c) + "_" + drawId(value));
                };
                const auto shaderName = [fixName, drawId](const std::string& c, const std::string& pass, const std::string& value) {
                    return K::CustomShader + fixName("OwnShader" + upperFirst(c) + upperFirst(pass) + "_" + drawId(value));
                };
                const auto gameShader = [&S, FROM](const std::string& c, const std::string& pass) {
                    return S.getDrawPass(c, pass + ".gameShader", FROM);
                };
                // her passes drawn her own way, by component
                std::map<std::string, std::vector<std::string>> ownPasses;
                for (const auto& [c, slot] : table.slots) {
                    for (const std::string kind : {"main", "other"}) {
                        for (const std::string& pass : S.getDrawPassNames(c, kind, FROM)) {
                            if (gameShader(c, pass).has_value()) {
                                ownPasses[c].push_back(pass);
                            }
                        }
                    }
                }
                const auto shaderFile = [join, MESH_FOLDER, TARGET](const std::string& game) {
                    return join(MESH_FOLDER, N::getRemapElementName("", game, TARGET) + ".hlsl");
                };
                const auto bufferName = [fixName](const std::string& game, const std::string& reg) { return K::Resource + fixName(game + N::getRegTag(reg)); };
                const auto backupName = [fixName](const std::string& reg) { return K::Resource + fixName("Own" + WWMINames::ShaderBackup + N::getRegTag(reg)); };
                const std::string MOVE = K::Resource + fixName("OwnShaderMove");

                // the guard of a target slot's pass: its vertex shaders' tags, and its pixel shader's tag where it has one (a
                // pass the slot does not have: all its main passes)
                const auto guardOf = [&T, TO](const std::string& slot, const std::string& pass) {
                    const std::vector<std::string> names = T.getDrawPassNames(slot, StringTools::startsWith(pass, "main") ? "main" : "other", TO);
                    if (!contains(names, pass)) {
                        return WWMIFixer::passGuard(T, slot, "main", TO);
                    }
                    std::string vs;
                    const std::vector<std::string> tags = T.getDrawPassTags(slot, pass, TO);
                    for (const std::string& tag : tags) {
                        vs += (vs.empty() ? "vs == " : " || vs == ") + tag;
                    }
                    const std::optional<std::string> psTag = T.getDrawPass(slot, pass + ".psTag", TO);
                    if (!psTag.has_value()) {
                        return vs;
                    }
                    return (tags.size() > 1 ? "(" + vs + ")" : vs) + " && ps == " + *psTag;
                };

                // the moves into her layout: each register of her pass reading a role the target's lists bound at another
                // register takes it from there (the pair's role map, else the role of her name on the target slot), in an
                // order that reads every register before it is written (a cycle through the move resource)
                const auto movesOf = [&S, &T, FROM, TO, SOURCE, &table, MOVE](const std::string& c, const std::string& slot, const std::string& game) {
                    std::vector<Pair> pending;      // (her register, the target's)
                    const MainList* main = lookup(table.main, c);
                    const std::optional<Version> AT = S.gameShaders->versionOf(S.required(&ModType::getGameShader, "getGameShader", game, FROM), {SOURCE, "", game});
                    for (int i = 0; i < 128; ++i) {
                        const std::string reg = "ps-t" + std::to_string(i);
                        const std::optional<std::string> role = S.getTextureRole(c, reg, AT);
                        if (!role.has_value()) {
                            continue;
                        }
                        std::optional<std::string> onTarget;
                        if (main != nullptr) {
                            for (const Role& r : main->roles) {
                                if (r.role == *role) {
                                    onTarget = T.getTextureRegister(slot, r.onDraw, TO);
                                    break;
                                }
                            }
                        }
                        if (!onTarget.has_value()) {
                            onTarget = T.getTextureRegister(slot, *role, TO);
                        }
                        if (onTarget.has_value() && *onTarget != reg) {
                            pending.emplace_back(reg, *onTarget);
                        }
                    }
                    std::vector<Pair> moves;
                    while (!pending.empty()) {
                        auto free = std::find_if(pending.begin(), pending.end(), [&pending](const Pair& m) {
                            return std::none_of(pending.begin(), pending.end(), [&m](const Pair& other) { return other.second == m.first; });
                        });
                        if (free == pending.end()) {
                            const std::string saved = pending.front().first;
                            moves.emplace_back(MOVE, K::Ref + " " + saved);
                            for (Pair& m : pending) {
                                if (m.second == saved) {
                                    m.second = MOVE;
                                }
                            }
                            continue;
                        }
                        moves.emplace_back(free->first, K::Ref + " " + free->second);
                        pending.erase(free);
                    }
                    return moves;
                };

                std::map<std::string, std::map<std::string, std::vector<std::uint32_t>>> buffersOf;      // her game shader -> register -> words
                for (const auto& [c, passes] : ownPasses) {
                    for (const std::string& pass : passes) {
                        const std::string game = *gameShader(c, pass);
                        buffersOf[game] = S.getGameShaderBuffers(game, FROM);
                    }
                    if (lookup(table.overlayRoles, c) != nullptr) {
                        run.guardOf[{c, WWMINames::Overlay}] = std::nullopt;
                    }
                }
                // the draws replaced, by component, wherever they are written: a list the component's section calls has them too
                const auto ownDrawn = std::make_shared<std::map<std::string, std::vector<std::string>>>();
                std::vector<std::pair<ModObj, std::vector<GraphGroupEdit<>::PartEdit*>>> edits;
                for (const auto& [c, passes] : ownPasses) {
                    edits.push_back({ModObj("", c), {reg(std::make_unique<RegAnchorAdd<>>(std::vector<std::string>{K::DrawIndexed},
                        [c = c, listName, ownDrawn](const std::string&, const std::string& v) -> std::optional<std::vector<Pair>> {
                            const std::string value = stripped(v);
                            if (StringTools::toLower(value) == "auto") {
                                return std::nullopt;
                            }
                            std::vector<std::string>& drawn = (*ownDrawn)[c];
                            if (std::none_of(drawn.begin(), drawn.end(), [&](const std::string& v) { return listName(c, v) == listName(c, value); })) {
                                drawn.push_back(value);
                            }
                            return std::vector<Pair>{{K::Run, listName(c, value)}};
                        }, RegAnchorAdd<>::Placement::Replace))}});
                }
                auto ownDraws = objEdit(std::move(edits));
                steps.push_back(named("ownShader", std::move(ownDraws)));

                auto ownSections = std::make_unique<GraphCreate<>>(GraphId(0, "", "ownShader"), nullptr);
                ownSections->z3 = z3;
                ownSections->onlyWith = SOURCE_OBJS;
                ownSections->sectionsOf = owned([z3, &S, FROM, &n, &table, ownDrawn, ownPasses, listName, shaderName, gameShader, shaderFile, bufferName,
                                                 backupName, buffersOf, guardOf, movesOf, MOVE](std::size_t) {
                    std::vector<std::unique_ptr<Section>> sections;
                    bool moved = false;
                    CustomShaderBackups backups(backupName);
                    for (const auto& [c, passes] : ownPasses) {
                        const std::string& slot = *lookup(table.slots, c);
                        for (const std::string& value : (*ownDrawn)[c]) {
                            SectionText text(*z3, listName(c, value));
                            std::vector<std::unique_ptr<Section>> shaders;
                            bool first = true;
                            for (const std::string& pass : passes) {
                                const std::string shader = shaderName(c, pass, value);
                                const std::string game = *gameShader(c, pass);
                                std::vector<Pair> runs = {{K::Run, shader}};
                                std::vector<Pair> lines = {{K::Ps, shaderFile(game)}};
                                std::vector<Pair> assigned;
                                for (const auto& [reg, words] : buffersOf.at(game)) {
                                    lines.emplace_back(reg, bufferName(game, reg));
                                    assigned.emplace_back(reg, "");
                                }
                                // (an other pass's shader reads what its own list bound there)
                                const bool main = StringTools::startsWith(pass, "main");
                                for (const Pair& move : main ? movesOf(c, slot, game) : std::vector<Pair>{}) {
                                    lines.push_back(move);
                                    if (move.first == MOVE) {
                                        moved = true;
                                    } else {
                                        assigned.emplace_back(move.first, "");
                                    }
                                }
                                if (const auto* overlay = main ? lookup(table.overlayRoles, c) : nullptr) {      // each bound at her register for the role
                                    lines.emplace_back(K::Run, n.listName.at({c, WWMINames::Overlay}));
                                    for (const std::string& role : *overlay) {
                                        assigned.emplace_back(S.required(&ModType::getTextureRegister, "getTextureRegister", c, role, FROM), "");
                                    }
                                }
                                if (!assigned.empty()) {
                                    runs = backups.wrap(runs, assigned);
                                }
                                if (const std::optional<std::string> cull = S.getDrawPass(c, pass + ".cull", FROM)) {
                                    lines.insert(lines.end(), {{K::RasterizerStateMerge, "true"}, {K::Cull, *cull}});
                                }
                                lines.emplace_back(K::DrawIndexed, value);
                                if (first) {
                                    text.open(guardOf(slot, pass));
                                } else {
                                    text.orElseIf(guardOf(slot, pass));
                                }
                                text.keys(runs);
                                first = false;
                                shaders.push_back(SectionText(*z3, shader).keys(lines).build());
                            }
                            sections.push_back(text.orElse().key(K::DrawIndexed, value).close().build());
                            for (auto& shader : shaders) {
                                sections.push_back(std::move(shader));
                            }
                        }
                    }
                    if (moved) {
                        sections.push_back(SectionText(*z3, MOVE).build());
                    }
                    for (const std::string& reg : backups.registers()) {
                        sections.push_back(backups.section(reg));
                    }
                    return sections;
                });
                steps.push_back(named("ownShader", std::move(ownSections)));

                // her game shaders' code and constant buffers, wherever a CustomShader names them
                if (!buffersOf.empty()) {
                    const GraphId OWN(0, "", "ownShader"), BUFFERS(0, "", "ownShaderBuffers");
                    std::unordered_map<std::string, FileAddCreate<>::File> files;
                    std::unordered_map<std::string, std::vector<std::uint8_t>> sources;
                    std::vector<std::string> regs;
                    for (const auto& [game, buffers] : buffersOf) {
                        const std::string code = S.required(&ModType::getGameShader, "getGameShader", game, FROM);
                        sources[shaderFile(game)] = std::vector<std::uint8_t>(code.begin(), code.end());
                        for (const auto& [reg, words] : buffers) {
                            FileAddCreate<>::File file;
                            file.keys = {{K::Type, K::Buffer}, {K::Format, K::FormatR32G32B32A32FloatDxgi}};
                            file.file = join(MESH_FOLDER, N::getRemapElementName("", game + N::getRegTag(reg), TARGET) + ".buf");
                            for (std::uint32_t word : words) {
                                for (int b = 0; b < 4; ++b) {
                                    file.bytes.push_back(static_cast<std::uint8_t>((word >> (8 * b)) & 0xFF));
                                }
                            }
                            files[bufferName(game, reg)] = std::move(file);
                            if (!contains(regs, reg)) {
                                regs.push_back(reg);
                            }
                        }
                    }
                    run.fixGraphs.push_back(OWN);
                    run.fixGraphs.push_back(BUFFERS);
                    auto* buffers = keep(std::make_unique<FileAddCreate<>>(BUFFERS, std::move(files), TemplateFixer::resEditConfig()));
                    auto bufferCollect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"ownShaderBuffer", buffers}});
                    bufferCollect->extraSrcRegs[OWN] = regs;
                    bufferCollect->resPredicates[OWN] = ResRegCollect<>::skipsKeywords();
                    steps.push_back(named("ownShader", std::move(bufferCollect)));
                    auto* code = keep(std::make_unique<FileRefAdd<>>(std::move(sources), TemplateFixer::resEditConfig()));
                    auto sourceCollect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"ownShaderSource", code}});
                    sourceCollect->srcRegs[OWN] = K::Ps;
                    sourceCollect->resPredicates[OWN] = ResRegCollect<>::skipsKeywords();
                    steps.push_back(named("ownShader", std::move(sourceCollect)));
                }
            }

            // ---- the files: the cleaned texcoords; her game textures and the textures the fix makes, wherever a list or a
            //      mod's own line binds one
            {
                auto* add = keep(std::make_unique<FileAddCreate<>>(n.fileGraphs[0], std::unordered_map<std::string, FileAddCreate<>::File>{}, TemplateFixer::resEditConfig()));
                add->filesVariable = "texcoordFile";
                auto collect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"texcoord", add}});
                for (const ModObj& obj : SOURCE_OBJS) {
                    const GraphId graph(0, obj.first, obj.second);
                    collect->srcRegs[graph] = K::WWMITexcoordReg;
                    collect->resPredicates[graph] = [texcoord = n.texcoord](const std::string&, const std::string& value, const auto&) { return stripped(value) == texcoord; };
                }
                steps.push_back(named("fixFiles", std::move(collect)));
            }
            for (const auto& [role, resource] : n.download) {
                if (run.fileOf.count(role) == 0) {
                    continue;
                }
                const std::string& file = run.fileOf.at(role);
                FileDownloadCreate<>::File download;
                download.file = DownloadTools::fixedFileName(SOURCE, upperFirst(role), FileExt::DDS);
                download.url = DownloadTools::url("WuWa", SOURCE, run.folderOf.at(role), SOURCE, file, FileExt::DDS);
                auto* create = keep(std::make_unique<FileDownloadCreate<>>(GraphId(0, "download", role),
                    std::unordered_map<std::string, FileDownloadCreate<>::File>{{resource, std::move(download)}}, TemplateFixer::resEditConfig()));
                auto collect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"download", create}});
                for (const GraphId& graph : run.boundGraphs) {
                    collect->srcRegMatches[graph] = [](const std::string&) { return true; };
                    collect->resPredicates[graph] = [resource](const std::string&, const std::string& value, const auto&) { return stripped(value) == resource; };
                }
                steps.push_back(named("declareDownloads", std::move(collect)));
            }
            for (const auto& [role, created] : table.created) {
                auto texCreator = std::make_shared<TexCreator>(created.width, created.height,
                                                               T.required(&ModType::getMaterialColour, "getMaterialColour", created.slot, created.colour, TO));
                auto* create = keep(std::make_unique<TexCreate<>>(GraphId(0, "created", role), "", texCreator, TemplateFixer::resEditConfig()));
                create->files = {{n.made.at(role), N::getModSuffixedName(role, K::RemapTex, TARGET) + FileExt::DDS}};
                auto collect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"created", create}});
                for (const GraphId& graph : run.boundGraphs) {
                    collect->srcRegMatches[graph] = [](const std::string&) { return true; };
                    collect->resPredicates[graph] = [made = n.made.at(role)](const std::string&, const std::string& value, const auto&) { return stripped(value) == made; };
                }
                steps.push_back(named("createdTextures", std::move(collect)));
            }
            // ---- a file the fix's list does not take (`strayLines`) is dropped from the mod's own lines, before an edit renames it
            {
                GraphGroupEdit<>::IniEdits perObj;
                for (const auto& [at, values] : found.found<L::StrayLines>("strayLines")) {
                    perObj.edits[ModObj("", at.first)].push_back(reg(std::make_unique<RegRemove<>>(
                        std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>>{{at.second, RegRemove<>::RemoveKeyCheck(
                            [values = values](const auto&, const std::string& value) { return values.count(stripped(value)) != 0; })}})));
                }
                steps.push_back(named("strayLines", std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)})));
            }
            // ---- her texture edits, on the lists' lines and on the mod's own that bind a file there -- by `ref` or not: a line
            //      that puts back what it saved names none
            if (!table.texEdits.empty()) {
                const auto namesFile = [iniFile](const std::string& value) { return iniFile->resourcePath(iniFile->resourceNamed(value)).has_value(); };
                GraphGroupEdit<>::IniEdits ownEdited;
                for (const auto& [c, slot] : table.slots) {
                    std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> vals;
                    for (const auto& [reg, role] : sourceRegs.at(c)) {
                        if (run.move.at(c).count(reg) && lookup(table.texEdits, role) != nullptr) {
                            vals.emplace_back(reg, RegNewVals<>::NewVal(RegNewVals<>::OldValProducer(
                                [namesFile, iniFile](const std::string& old, const ModType*) { return namesFile(old) ? iniFile->resourceNamed(old) : old; })));
                        }
                    }
                    if (!vals.empty()) {
                        ownEdited.edits[ModObj("", c)].push_back(reg(std::make_unique<RegNewVals<>>(std::move(vals))));
                    }
                }
                steps.push_back(named("ownEditedLines", std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(ownEdited)})));
                for (const auto& [edited, edit] : table.texEdits) {
                    const GraphId made(0, "", "texEdit" + edited + edit.component);
                    const auto takes = [&](const std::string& c, const std::string& role) { return role == edited && (edit.component.empty() || edit.component == c); };
                    run.fixGraphs.push_back(made);
                    auto* replace = keep(std::make_unique<TexReplace<>>(made, std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{edit.filter(run)}),
                                                                        TemplateFixer::resEditConfig(), "resourceRemapTexEdit", edit.name));
                    replace->modObj = edit.name;
                    auto collect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"texEdit", replace}});
                    for (const auto& [c, kind, reg, role] : lines) {
                        if (takes(c, role)) {
                            const GraphId list(0, "list" + kind, c);
                            collect->extraSrcRegs[list].push_back(reg);
                            collect->resPredicates[list] = SKIPS;
                        }
                    }
                    for (const auto& [c, slot] : table.slots) {
                        for (const auto& [reg, role] : sourceRegs.at(c)) {
                            if (takes(c, role) && run.move.at(c).count(reg)) {
                                const GraphId own(0, "", c);
                                collect->extraSrcRegs[own].push_back(reg);
                                collect->resPredicates[own] = [namesFile](const std::string&, const std::string& value, const auto&) { return namesFile(value); };
                            }
                        }
                    }
                    steps.push_back(named("texEdits", std::move(collect)));
                }
            }

            // ---- her shape keys in the target's order: the game drives them by slot, and the two characters number them
            //      differently
            if (table.shapeKeysReordered) {
                const GraphId made(0, "", "shapeKeyFiles");
                run.fixGraphs.push_back(made);
                std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> vals;
                std::vector<std::string> regs;
                for (const ShapeKeyBuffer& buffer : shapeKeyBuffers()) {
                    vals.emplace_back(buffer.reg, RegNewVals<>::NewVal(K::Resource + fixName(buffer.name + "Buffer")));
                    regs.push_back(buffer.reg);
                }
                auto rebind = objEdit({{ModObj("", "shapekeyOffsets"), {reg(std::make_unique<RegNewVals<>>(std::move(vals)))}}});
                rebind->onlyWhen = "shapeKeysReordered";
                steps.push_back(named("shapeKeys", std::move(rebind)));
                auto* add = keep(std::make_unique<FileAddCreate<>>(made, std::unordered_map<std::string, FileAddCreate<>::File>{}, TemplateFixer::resEditConfig()));
                add->filesVariable = "shapeKeyFiles";
                auto collect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"shapeKeys", add}});
                collect->extraSrcRegs[GraphId(0, "", "shapekeyOffsets")] = regs;
                steps.push_back(named("shapeKeys", std::move(collect)));
            }
            if (hooks.resources) {
                hooks.resources(steps);
            }

            // 1. THE REMAP: each component onto its target slot (two onto one slot: another file, but sameFile in the mod's
            //    own; a reroute as a second section in the mod's own); the hash-only objects onto themselves (the shape keys
            //    in the mod's own file only); the fix's own graphs into every file
            {
                using Target = GraphGroupRemap<>::RemapTarget;
                const auto target = [](GraphId id, std::function<std::string(const std::string&)> rename, bool everyGroup = false) {
                    Target t(std::move(id), std::move(rename));
                    t.everyGroup = everyGroup;
                    return t;
                };
                GraphGroupRemap<>::RemapList remap;
                for (const auto& [c, slot] : table.slots) {
                    std::vector<Target> targets{target(GraphId(0, n.targetObj.at(c).first, n.targetObj.at(c).second), fixName)};
                    for (const std::string& r : n.reroutesOf.at(c)) {
                        targets.push_back(target(GraphId(0, n.targetObj.at(r).first, n.targetObj.at(r).second),
                            [TARGET, number = n.number.at(r)](const std::string& name) { return N::getRemapFixName(name + "Reroute" + std::to_string(number), TARGET); }));
                    }
                    remap.emplace_back(GraphId(0, "", c), std::move(targets));
                }
                remap.emplace_back(GraphId(0, "", "boneData"), std::vector<Target>{target(GraphId(0, "", "boneData"), fixName, true)});
                remap.emplace_back(GraphId(0, "", "shapekeyOffsets"), std::vector<Target>{target(GraphId(0, "", "shapekeyOffsets"), fixName, false)});
                remap.emplace_back(GraphId(0, "", "shapekeyScale"), std::vector<Target>{target(GraphId(0, "", "shapekeyScale"), fixName, false)});
                remap.emplace_back(GraphId(0, "", WWMIParseObjs::Watch), std::vector<Target>{target(GraphId(0, TARGET, WWMIParseObjs::Watch), fixName)});
                for (const auto& [from, targets] : run.moreRemaps) {
                    std::vector<Target> made;
                    for (const GraphId& to : targets) {
                        made.push_back(target(to, fixName));
                    }
                    remap.emplace_back(from, std::move(made));
                }
                std::vector<GraphId> fixGraphs;
                for (const GraphId& graph : run.fixGraphs) {
                    if (!contains(fixGraphs, graph)) {
                        fixGraphs.push_back(graph);
                        remap.emplace_back(graph, std::vector<Target>{target(graph, [](const std::string& name) { return name; }, true)});
                    }
                }
                steps.push_back(named("slotRemap", std::make_unique<GraphGroupRemap<>>(std::move(remap))));
            }
            if (hooks.remapped) {
                hooks.remapped(steps);
            }

            // ---- each remapped section drops the lines that would undo the remap (past 256 bones, the mod's own skeleton
            //      merge too: the fix merges it; under 256 the mod's merge stays) and RabbitFX's routing (kept where a pair
            //      keeps it); its own texture lines move onto the target's registers of their roles, and a line the fix's
            //      would collide with -- a source role with no place on the target, or a register the fix binds there -- is
            //      dropped; its numbers are its slot's
            {
                std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> undo;
                if (PAST_256) {
                    for (const WWMIFixer::RegRemoval& line : WWMIFixer::removedLines()) {
                        undo.emplace_back(line.reg, line.valuePrefix.empty() ? std::nullopt : std::optional<RegRemove<>::RemoveKeyCheck>(RegRemove<>::valueStartsWith(line.valuePrefix)));
                    }
                } else {
                    for (const std::string& key : {K::WWMIBlendBufferOverride, K::WWMIMergedSkeletonOverride, K::WWMIExtraMergedSkeletonOverride}) {
                        undo.emplace_back(key, RegRemove<>::valueStartsWith(K::Ref));
                    }
                }
                std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> rabbitFX;
                for (const std::string& reg : RabbitFX::TextureKeys) {
                    rabbitFX.emplace_back(reg, std::nullopt);
                }
                rabbitFX.emplace_back(K::Run, RegRemove<>::valueStartsWith(StringTools::toLower(K::RabbitFXSetTexturesPath)));
                const auto& texKeys = found.found<L::ByComponent>("texKeys");
                const std::optional<Version> MOD_VERSION = found.found<std::optional<Version>>("modVersion");

                GraphGroupEdit<>::IniEdits perObj;
                for (const auto& [c, slot] : n.slotOf) {
                    const std::string& src = n.sourceOf.at(c);
                    const std::map<std::string, std::string>& move = run.move.at(src);
                    std::vector<std::pair<std::string, std::optional<RegRemove<>::RemoveKeyCheck>>> colliding;
                    for (const std::string& reg : texKeys.at(src)) {
                        const auto& regs = sourceRegs.at(src);
                        const bool sourceRole = std::any_of(regs.begin(), regs.end(), [&](const Pair& e) { return e.first == reg; })
                            || S.getTextureRole(src, StringTools::toLower(reg), MOD_VERSION).has_value();
                        const bool fixBinds = std::any_of(lines.begin(), lines.end(), [&](const auto& line) { return std::get<0>(line) == src && std::get<2>(line) == reg; });
                        if (move.count(reg) == 0 && (sourceRole || fixBinds)) {
                            colliding.emplace_back(reg, std::nullopt);
                        }
                    }
                    std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>> moves;
                    for (const auto& [reg, to] : move) {
                        moves.push_back(RegRemap<>::renameRule(reg, {to}));
                    }
                    auto& edits = perObj.edits[n.targetObj.at(c)];
                    edits.push_back(reg(std::make_unique<RegRemove<>>(undo)));
                    edits.push_back(keep(std::make_unique<RegPartEdit<>>(keep(std::make_unique<RegRemove<>>(rabbitFX)),
                        [keeps = run.keepsRabbitFX.count(c) != 0](const std::string&) { return !keeps; })));
                    edits.push_back(reg(std::make_unique<RegRemove<>>(std::move(colliding))));
                    edits.push_back(reg(std::make_unique<RegRemap<>>(std::move(moves))));
                }
                auto removed = std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)});
                removed->everyGroup = true;
                steps.push_back(named("removedLines", std::move(removed)));

                GraphGroupEdit<>::IniEdits values;
                for (const auto& [c, slot] : n.slotOf) {
                    std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> vals;
                    for (const auto& [key, value] : std::vector<std::pair<std::string, std::optional<std::string>>>{
                            {K::MatchFirstIndex, T.indices->get({TARGET, "", slot}, TO, false)}, {K::MatchIndexCount, T.indexCounts->get({TARGET, "", slot}, TO, false)},
                            {K::WWMIVgOffset, T.vgOffsets->get({TARGET, "", slot}, TO, false)}, {K::WWMIVgCount, T.vgCounts->get({TARGET, "", slot}, TO, false)}}) {
                        vals.emplace_back(key, RegNewVals<>::NewVal(value.value_or("None")));
                    }
                    values.edits[n.targetObj.at(c)].push_back(reg(std::make_unique<RegNewVals<>>(std::move(vals))));
                }
                auto slotValues = std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(values)});
                slotValues->everyGroup = true;
                steps.push_back(named("slotValues", std::move(slotValues)));
            }

            // ---- the hashes onto the target's, and the shape keys' dispatch size
            {
                GraphGroupEdit<>::IniEdits perObj;
                for (const ModObj& obj : run.hashedObjs) {
                    perObj.edits[obj].push_back(reg(std::make_unique<RegAssetRemap<>>(std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{
                        {K::Hash, RegAssetRemap<>::AssetSpec(S.hashes.get(), K::HashNotFound)}}, TARGET, SOURCE, FROM, TO)));
                }
                const std::string dispatch = T.required(&ModType::getShapeKeyDispatchSize, "getShapeKeyDispatchSize", TO);
                for (const std::string obj : {"boneData", "shapekeyOffsets", "shapekeyScale"}) {
                    std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>> assets{{K::Hash, RegAssetRemap<>::AssetSpec(S.hashes.get(), K::HashNotFound)}};
                    for (const std::string suffix : {"", "_batch0", "_batch1"}) {
                        assets.emplace_back(K::WWMIShapeKeyChecksum + suffix, RegAssetRemap<>::AssetSpec(S.shapeKeyChecksums.get(), WWMINames::ChecksumNotFound));
                    }
                    auto& edits = perObj.edits[ModObj("", obj)];
                    edits.push_back(reg(std::make_unique<RegAssetRemap<>>(std::move(assets), TARGET, SOURCE, FROM, TO)));
                    edits.push_back(reg(std::make_unique<RegNewVals<>>(std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{
                        {K::WWMIShapeKeyDispatchSizeYOriginalBatch + "0", RegNewVals<>::NewVal(dispatch)}, {K::WWMIShapeKeyDispatchSizeYOriginalBatch + "1", RegNewVals<>::NewVal(dispatch)}})));
                }
                auto hashes = std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)});
                hashes->everyGroup = true;
                steps.push_back(named("remapHashes", std::move(hashes)));
            }

            // ---- each target slot nothing of the mod lands on: the target's own geometry skipped and its bones merged (by
            //      the slot's merge list too for a mod from before the merged skeleton, and through the merge window past 256
            //      bones), and what a pair's own steps stash off it
            for (std::size_t i = 0; i < run.targetSlots.size(); ++i) {
                const std::string slot = run.targetSlots[i];
                auto create = std::make_unique<GraphCreate<>>(GraphId(0, TARGET, "hide" + slot), nullptr);
                create->z3 = z3;
                create->onlyWith = n.targetObjs;
                for (const auto& [c, s] : n.slotOf) {
                    if (s == slot) {
                        create->onlyWithout.push_back(n.targetObj.at(c));
                    }
                }
                create->sectionsOf = owned([z3, &T, &run, &found, &table, TARGET, TO, SKELETON, PAST_256, fixName, slot, i](std::size_t) {
                    WWMISections::Hide hide;
                    hide.name = K::TextureOverride + TARGET + upperFirst(slot) + K::Remap + "Hide";
                    hide.comment = "; nothing of the mod is drawn through " + TARGET + "'s " + table.targetLabels.at(slot)
                        + " slot: the skin's own geometry is skipped and its bones still merged";
                    hide.vb0Hash = T.hashes->get({TARGET, K::Vb0}, TO, false).value_or("");
                    hide.indexOffset = T.indices->get({TARGET, "", slot}, TO, false).value_or("None");
                    hide.indexCount = T.indexCounts->get({TARGET, "", slot}, TO, false).value_or("None");
                    hide.vgOffset = T.vgOffsets->get({TARGET, "", slot}, TO, false).value_or("None");
                    hide.vgCount = T.vgCounts->get({TARGET, "", slot}, TO, false).value_or("None");
                    hide.slot = std::to_string(i);
                    hide.legacyMergeList = found.found<bool>("merged") ? "" : WWMISections::mergeListName(SKELETON, static_cast<int>(i));
                    hide.gameBones = WWMISections::gameBones(SKELETON);
                    hide.mergeWindowList = PAST_256 ? fixName(WWMINames::MergeWindowList) : "";
                    hide.mergeSkeletonList = fixName(WWMINames::MergeSkeletonList);
                    const auto stashed = run.stashedOf.find(slot);
                    hide.stashed = stashed == run.stashedOf.end() ? std::vector<Pair>{} : stashed->second;
                    std::vector<std::unique_ptr<Section>> sections;
                    sections.push_back(WWMISections::hideSection(*z3, hide));
                    return sections;
                });
                steps.push_back(named("hideSections", std::move(create)));
            }

            // ---- past 256 bones, the frame's skeleton remap, latched on $object_detected where the mod's [Present] resets
            //      it: before each drawing section's `$object_detected = 1`, and in a section that runs a merge list without
            //      setting it, set there before the first `if`
            steps.push_back(apply(Apply::of<bool>({"resets"}, [PAST_256](bool resets) { return PAST_256 && resets; }, "latching")));
            {
                const std::string remapList = fixName(K::CommandList + "RemapMergedSkeleton");
                auto* atDetect = keep(SectionText(*z3, "").open(K::WWMIObjectDetected + " == 0").key(K::Run, remapList).close().build());
                auto* atFirstIf = keep(SectionText(*z3, "").open(K::WWMIObjectDetected + " == 0").key(K::Run, remapList).close().key(K::WWMIObjectDetected, "1").build());
                const auto runsMerge = [MERGE_LISTS](const Section& section) {
                    for (const auto& [part, calls] : section.calledSubCommands()) {
                        for (const auto& call : calls) {
                            if (MERGE_LISTS.count(call)) {
                                return true;
                            }
                        }
                    }
                    return false;
                };
                GraphGroupEdit<>::IniEdits perObj;
                std::vector<ModObj> latched = n.targetObjs;
                for (const std::string& slot : run.targetSlots) {
                    latched.emplace_back(TARGET, "hide" + slot);
                }
                for (const ModObj& obj : latched) {
                    auto* before = keep(std::make_unique<RegIfTemplateAdd<>>(atDetect, RegIfTemplateAdd<>::Position::BeforeTopKey, K::WWMIObjectDetected, true));
                    before->value = "1";
                    before->sectionFilter = [runsMerge](const std::string&, const Section& section) { return runsMerge(section); };
                    auto* first = keep(std::make_unique<RegIfTemplateAdd<>>(atFirstIf, RegIfTemplateAdd<>::Position::BeforeFirstIf, "", true));
                    first->sectionFilter = [runsMerge](const std::string&, const Section& section) {
                        return !section.firstVal(K::WWMIObjectDetected).has_value() && runsMerge(section); };
                    perObj.edits[obj] = {keep(std::make_unique<GraphPartEdit<>>(before)), keep(std::make_unique<GraphPartEdit<>>(first))};
                }
                auto latch = std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)});
                latch->everyGroup = true;
                latch->onlyWhen = "latching";
                steps.push_back(named("latch", std::move(latch)));
            }

            // ---- the blend, through her vertex group row onto the target's (past 256 bones her newest numbering, the mod's
            //      own being the blend remap's; else the mod's own), at the target's width, in every file -- past 256 bones in the remap's local ids, the blend
            //      remap's three buffers written beside it from `blendInputs`. A line of the mod's that names a file is first
            //      written with the resource as it is declared: no `ref`, and in its own letter case; a line that names none is left as it is
            {
                GraphGroupEdit<>::IniEdits declared;
                for (const ModObj& obj : n.targetObjs) {
                    declared.edits[obj].push_back(keep(std::make_unique<RegPartEdit<>>(keep(std::make_unique<RegNewVals<>>(
                        std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{{K::WWMIBlendReg, RegNewVals<>::NewVal(RegNewVals<>::OldValProducer(
                            [iniFile](const std::string& old, const ModType*) {
                                const std::string name = iniFile->resourceNamed(old);
                                return iniFile->resourcePath(name).has_value() ? name : old; }))}})))));
                }
                auto ownLines = std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(declared)});
                ownLines->everyGroup = true;
                steps.push_back(named("blend", std::move(ownLines)));

                auto* replace = keep(std::make_unique<VGRemapBlendReplace<>>(GraphId(0, "", "blend"), TemplateFixer::resEditConfig(), &S, FROM, TO));
                replace->row = PAST_256 ? NEWEST_ROW : ROW;
                replace->influences = static_cast<std::size_t>(table.influences);
                replace->remapInputs = "blendInputs";
                replace->anchorChains = table.anchorChains;
                replace->elements = [iniFile, POSITION](const std::string& srcPath) {
                    return WWMIBlend::blendElements(WWMIBlend::influencesOf(FileService::pathToStr(FileService::strToPath(iniFile->getFolder()) / FileService::strToPath(srcPath)), 0, POSITION.value_or("")));
                };
                if (PAST_256) {
                    replace->pairedIds = [iniFile, BLEND_REMAP](const std::string&) {
                        return std::vector<VGRemapBlendReplace<>::PairedIds>{{FileService::pathToStr((FileService::strToPath(iniFile->getFolder()) / FileService::strToPath(BLEND_REMAP.remapFile("VertexVG"))).lexically_normal()), 2}};
                    };
                }
                auto collect = std::make_unique<ResRegCollect<>>(ResRegCollect<>::ByGraph<std::string>{}, tsl::ordered_map<std::string, ResRegCollect<>::ResEdit*>{{"blend", replace}});
                for (const ModObj& obj : n.targetObjs) {
                    const GraphId graph(0, obj.first, obj.second);
                    collect->srcRegs[graph] = K::WWMIBlendReg;
                    collect->resPredicates[graph] = [SKIPS, iniFile, &run](const std::string& reg, const std::string& value, const auto& data) {
                        return SKIPS(reg, value, data) && iniFile->resourcePath(iniFile->resourceNamed(value)).has_value() && run.ownBlends.count(StringTools::toLower(stripped(value))) == 0; };
                }
                collect->everyGroup = true;
                steps.push_back(named("blend", std::move(collect)));
                using Target = GraphGroupRemap<>::RemapTarget;
                Target target(GraphId(0, "", "blend"), [](const std::string& name) { return name; });
                target.everyGroup = true;
                steps.push_back(named("blend", std::make_unique<GraphGroupRemap<>>(GraphGroupRemap<>::RemapList{{GraphId(0, "", "blend"), {target}}})));

                // WWMI's own line of the shared list that takes the source's blend remap (`ref ResourceBlendBufferOverride`)
                // binds the remapped blend; every other line keeps what the collect gave it
                GraphGroupEdit<>::IniEdits perObj;
                for (const ModObj& obj : n.targetObjs) {
                    auto* rebind = keep(std::make_unique<RegNewVals<>>(std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>>{
                        {K::WWMIBlendReg, RegNewVals<>::NewVal(RegNewVals<>::OldValProducer(
                            [iniFile, blend = N::getRemapBlendResourceName("", TARGET) + "Buffer"](const std::string& old, const ModType*) {
                                return StringTools::toLower(iniFile->resourceNamed(old)) == StringTools::toLower(K::WWMIBlendBufferOverride) ? blend : old; }))}}));
                    perObj.edits[obj].push_back(keep(std::make_unique<RegPartEdit<>>(rebind, [&run](const std::string& section) {
                        return StringTools::startsWith(StringTools::toLower(section), StringTools::toLower(WWMINames::OverrideSharedResourcesList))
                            && run.ownLists.count(StringTools::toLower(section)) == 0; })));
                }
                auto rebind = std::make_unique<GraphGroupEdit<>>(std::vector<GraphGroupEdit<>::IniEdits>{std::move(perObj)});
                rebind->everyGroup = true;
                steps.push_back(named("rebind", std::move(rebind)));
            }
            if (hooks.end) {
                hooks.end(steps);
            }

            // ---- the parser's texture graphs are not written; and nothing of hers found means nothing is written
            {
                std::vector<GraphId> textures;
                for (const auto& [c, role] : n.roles) {
                    textures.emplace_back(0, Texture, role);
                }
                textures.emplace_back(0, Texture, "");
                steps.push_back(named("giveUp", std::make_unique<GraphRemove<>>(std::move(textures))));
                auto giveUp = std::make_unique<GraphGroupRemove<>>();
                giveUp->onlyWithout = n.targetObjs;
                giveUp->onlyWithout.emplace_back(TARGET, WWMIParseObjs::Watch);
                steps.push_back(named("giveUp", std::move(giveUp)));
            }

            fixer->setList(std::vector<TemplateFixer::GroupEdit*>(steps.begin(), steps.end()));
            for (const auto& [name, section] : iniFile->getIfTemplates()) {
                if (StringTools::startsWith(name, K::TextureOverride)) {
                    fixer->copyHiddenSectionNames.insert(name);
                }
            }
            return fixer;
        };
    }
}
