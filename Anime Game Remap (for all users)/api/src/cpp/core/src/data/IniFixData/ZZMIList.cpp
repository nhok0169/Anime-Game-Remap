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

#include "AGRemapCore/data/IniFixData/ZZMIList.h"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/IniSectionText.h"
#include "AGRemapCore/model/buffers/BufFloat.h"
#include "AGRemapCore/model/buffers/BufUnorm.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/model/iftemplate/ListValue.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniFixers/GraphEditVariables.h"
#include "AGRemapCore/model/strategies/iniFixers/ShaderFilterTags.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/GraphRename.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegBottomAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegIfTemplateAdd.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCopy.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphFilter.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupPartEdits.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphInherit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphVarApply.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/BufRestrideEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileAddEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/FileDownloadEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/TexEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/VGRemapBlendEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegAssetRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegRemap.h"
#include "AGRemapCore/model/strategies/iniParsers/GIMISectionClassifier.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"
#include "AGRemapCore/tools/DownloadTools.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace {
        using L = ZZMIList;
        using K = IniKeywords;
        using N = IniNamingTools;
        using C = GraphCollect<>;
        using Row = L::Row;
        using Rows = L::Rows;
        using ModObj = L::ModObj;
        using GraphId = L::GraphId;
        using Pair = L::Pair;
        using Position = L::Position;
        using Section = IfTemplate<std::string, std::string>;
        using ContentPart = IfContentPart<std::string, std::string>;
        using Apply = GraphVarApply;
        using Edit = GraphGroupEdit<>;
        using Collect = ResRegCollect<>;
        using Classifier = MigotoParser<>::Classifier;

        const std::string SECTIONS = IniParseRows::Sections;

        std::string stripped(const std::string& value) {
            return std::string(StringTools::strip(value));
        }

        std::string lower(const std::string& value) {
            return StringTools::toLower(value);
        }

        template <typename T>
        bool contains(const std::vector<T>& items, const T& item) {
            return std::find(items.begin(), items.end(), item) != items.end();
        }

        template <typename V>
        const V& at(const L::Ordered<V>& table, const std::string& key) {
            for (const auto& [k, v] : table) {
                if (k == key) {
                    return v;
                }
            }
            static const V none{};
            return none;
        }

        template <typename V>
        bool has(const L::Ordered<V>& table, const std::string& key) {
            for (const auto& [k, v] : table) {
                if (k == key) {
                    return true;
                }
            }
            return false;
        }

        // the (section, key)'s first value, or empty
        std::string firstOf(const L::Values& first, const std::string& section, const std::string& key) {
            const auto found = first.find({section, key});
            return found == first.end() ? "" : found->second;
        }

        // whether a value is the hash: the hash present and equal
        bool isHash(const std::string& value, const std::optional<std::string>& hash) {
            return hash.has_value() && lower(value) == *hash;
        }

        // the part's position among its section's parts
        std::size_t positionOf(const Section& section, const ContentPart& part) {
            const auto& parts = section.parts();
            for (std::size_t i = 0; i < parts.size(); ++i) {
                if (parts[i].get() == &part) {
                    return i;
                }
            }
            return parts.size();
        }

        // a step, owned by 'keeper', named 'name'
        template <typename Keeper>
        L::Step* named(Keeper* keeper, const std::string& name, std::unique_ptr<L::Step> step) {
            L::Step* raw = step.get();
            raw->name = name;
            keeper->keepAlive(std::shared_ptr<L::Step>(std::move(step)));
            return raw;
        }

        // an object, owned by 'keeper'
        template <typename Keeper, typename T>
        T* keep(Keeper* keeper, std::unique_ptr<T> object) {
            T* raw = object.get();
            keeper->keepAlive(std::shared_ptr<T>(std::move(object)));
            return raw;
        }
    }


    // ============================================================================================================ ZZMI's facts

    const std::vector<Pair>& ZZMIList::hashKinds() {
        static const std::vector<Pair> kinds = {{"ib", "ib"}, {"blend_vb", "blend"}, {"texcoord_vb", "texcoord"}, {"draw_vb", "vertexlimit"},
                                                {"position_vb", "position"}};
        return kinds;
    }

    const std::string ZZMIList::ZZMITexture = "Resource\\ZZMI\\";
    const std::string ZZMIList::SetTextures = "CommandList\\ZZMI\\SetTextures";

    const std::map<std::string, std::string>& ZZMIList::roleNames() {
        static const std::map<std::string, std::string> names = {{"diffuse", "Diffuse"}, {"lightmap", "LightMap"}, {"materialmap", "MaterialMap"},
                                                                 {"normalmap", "NormalMap"}, {"matcap", "Matcap"}};
        return names;
    }

    const std::vector<std::string>& ZZMIList::preSkinOutputs() {
        static const std::vector<std::string> outputs = {"so0", "copy so0"};
        return outputs;
    }

    const std::vector<int>& ZZMIList::bandLevels() {
        static const std::vector<int> levels = {0, 77, 128, 179, 255};
        return levels;
    }

    std::vector<std::unique_ptr<BufElementType>> ZZMIList::texcoordLayout(int stride) {
        const auto half = []() -> std::unique_ptr<BufDataType> { return std::make_unique<BufFloat16>(); };
        std::vector<std::unique_ptr<BufElementType>> layout;
        layout.push_back(BufElementType::repeated("COLOR", 4, []() -> std::unique_ptr<BufDataType> { return std::make_unique<BufUnorm>("UNORM", 1); }, "R8G8B8A8_UNORM"));
        layout.push_back(BufElementType::repeated("TEXCOORD", 2, half, "R16G16_FLOAT"));
        layout.push_back(BufElementType::repeated("TEXCOORD1", 2, []() -> std::unique_ptr<BufDataType> { return std::make_unique<BufFloat>(); }, "R32G32_FLOAT"));
        layout.push_back(BufElementType::repeated("TEXCOORD2", 2, half, "R16G16_FLOAT"));
        if (stride >= 24) {
            layout.push_back(BufElementType::repeated("TEXCOORD3", 2, half, "R16G16_FLOAT"));
        }
        return layout;
    }

    const std::unordered_map<std::string, std::string>& ZZMIList::texcoordFill() {
        static const std::unordered_map<std::string, std::string> fill = {{"TEXCOORD3", "TEXCOORD"}};
        return fill;
    }


    // ============================================================================================================ the parser

    IniParseBuilder::Factory ZZMIList::parser(Table table) {
        auto shared = std::make_shared<const Table>(std::move(table));

        return [shared](IniFile* iniFile, std::optional<int> modTypeId) -> std::shared_ptr<BaseIniParser<>> {
            const Table& T = *shared;
            const std::string SOURCE = ModTypeIdTools::getName(T.source);
            auto sourceType = std::make_shared<ModType>(*ModTypeIdTools::getModType(static_cast<int>(T.source)));
            const ModType& S = *sourceType;
            Z3Context* z3 = iniFile->getZ3Ctx();
            const std::optional<Version> FROM = iniFile->fromVersion;

            // each component's objects: its slots, the objects its hash types sort into, and its texture roles
            std::vector<ModObj> objs;
            for (const auto& [c, t] : T.routes) {
                std::vector<std::string> names;
                for (const auto& [slot, s] : at(T.slots, c)) {
                    names.push_back(slot);
                }
                for (const auto& [kind, obj] : hashKinds()) {
                    names.push_back(obj);
                }
                for (const Texture& tex : at(T.textures, c)) {
                    names.push_back("tex_" + tex.role);
                }
                for (const std::string& name : names) {
                    if (!contains(objs, ModObj("", c + "_" + name))) {
                        objs.emplace_back("", c + "_" + name);
                    }
                }
            }

            auto parser = std::make_shared<TemplateParser>(iniFile, modTypeId, objs);
            TemplateParser* p = parser.get();
            p->keepAlive(sourceType);
            p->keepAlive(std::const_pointer_cast<Table>(shared));
            p->disjointModObjs = false;
            p->trackKeys = true;
            p->keysToTrack = std::unordered_set<std::string>{K::Hash, K::MatchFirstIndex};

            // one classifier per component, filtered to that component's own hash rows (every component carries the same hash
            // TYPES); a drawn object is its ib plus the literal first index of one of its slots
            std::vector<Classifier*> classifiers;
            for (const auto& [c, t] : T.routes) {
                std::unordered_map<std::string, ModObj> hashOnly;
                for (const auto& [kind, obj] : hashKinds()) {
                    hashOnly[kind] = ModObj("", c + "_" + obj);
                }
                for (const Texture& tex : at(T.textures, c)) {
                    hashOnly[tex.hashType] = ModObj("", c + "_tex_" + tex.role);
                }
                decltype(Classifier::literalIndexToModObj) literal;
                for (const auto& [slot, s] : at(T.slots, c)) {
                    literal[ModObj("", c + "_ib")][s.source] = ModObj("", c + "_" + slot);
                }
                auto classifier = std::make_unique<Classifier>(std::move(hashOnly), S.hashes.get(), std::unordered_map<std::string, Classifier::IndexModObjs>{},
                                                               S.indices.get(), FROM, Classifier::defaultConfig(),
                                                               std::vector<std::pair<std::string, std::unordered_map<std::string, ModObj>>>{}, std::move(literal));
                classifier->setHashNonVersionVals({SOURCE + c, std::nullopt});
                classifiers.push_back(&p->ownClassifier(std::move(classifier)));
            }
            p->objTargetFuncs = {[classifiers](MigotoParser<>&, const std::string& name, Section* section, bool, ContentPart*, const MigotoParser<>::Colouring* kvps) {
                std::vector<ModObj> found;
                if (kvps == nullptr) {
                    return found;
                }
                for (Classifier* classifier : classifiers) {
                    for (const ModObj& obj : classifier->classify(name, section, *kvps)) {
                        found.push_back(obj);
                    }
                }
                return found;
            }};

            const auto apply = [p](auto made) { const std::string into = made->into; return named(p, into, std::move(made)); };
            const auto rows = [p](const std::string& name) -> const Rows& { return p->parseData().collected(name); };
            const auto fixes = [&T, SOURCE]() {
                std::vector<std::string> names{ModTypeIdTools::getName(T.target)};
                for (const auto& [c, t] : T.routes) {
                    names.push_back(ModTypeIdTools::getName(T.target) + t);
                }
                return names;
            }();
            const GraphId GLOBAL(0, "global", "");
            Steps steps;

            // ---- what the mod writes: every line of every section, and each draw of a component's sections with the ib and vb0
            //      bound when it runs
            {
                auto global = std::make_unique<GraphCreate<>>(GLOBAL, nullptr);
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
                steps.push_back(named(p, "lines", std::move(global)));
                auto all = std::make_unique<C>(C::ByGraph<std::vector<std::string>>{}, C::ByGraph<std::vector<std::string>>{}, SECTIONS);
                all->keyMatches[GLOBAL] = [](const std::string&) { return true; };
                steps.push_back(named(p, "lines", std::move(all)));
                steps.push_back(named(p, "lines", std::make_unique<GraphRemove<>>(std::vector<GraphId>{GLOBAL})));

                C::ByGraph<std::vector<std::string>> keys, context;
                for (const auto& [c, t] : T.routes) {
                    std::vector<std::string> graphs{"ib"};
                    for (const auto& [slot, s] : at(T.slots, c)) {
                        graphs.push_back(slot);
                    }
                    for (const std::string& obj : graphs) {
                        keys[GraphId(0, "", c + "_" + obj)] = {K::DrawIndexed};
                        context[GraphId(0, "", c + "_" + obj)] = {K::Ib, K::Vb0};
                    }
                }
                steps.push_back(named(p, "lines", std::make_unique<C>(std::move(keys), std::move(context), "drawRows")));
            }

            // ---- the source's hashes, by component and hash type
            steps.push_back(apply(Apply::of<>({}, [&T, &S, SOURCE, FROM]() {
                L::Hashes hashes;
                for (const auto& [c, t] : T.routes) {
                    std::vector<std::string> kinds;
                    for (const auto& [kind, obj] : hashKinds()) {
                        kinds.push_back(kind);
                    }
                    for (const Texture& tex : at(T.textures, c)) {
                        kinds.push_back(tex.hashType);
                    }
                    for (const auto& [role, reg] : T.roleRegs) {
                        kinds.push_back("tex_a_" + role);
                    }
                    for (const std::string& kind : kinds) {
                        const std::string h = lower(S.hashes->get({SOURCE + c, kind}, FROM, false).value_or(""));
                        hashes[{c, kind}] = h.empty() ? std::nullopt : std::optional<std::string>(h);
                    }
                }
                return hashes;
            }, "sourceHashes")));

            // ---- the mod's own sections (none a previous fix wrote), and the first value of each of their keys
            steps.push_back(apply(Apply::of<Rows>({SECTIONS}, [fixes](const Rows& all) {
                L::Names own;
                for (const Row& r : all) {
                    if (!contains(own, r.section) && !N::looksRemapped(r.section, fixes)) {
                        own.push_back(r.section);
                    }
                }
                return own;
            }, "own")));
            steps.push_back(apply(Apply::of<L::Names>({"own"}, [p](const L::Names& own) {
                L::Values first;
                for (const std::string& n : own) {
                    for (const Row* r : p->parseData().sectionRows(SECTIONS, n)) {
                        first.emplace(Pair(n, lower(stripped(r->key))), stripped(r->value));
                    }
                }
                return first;
            }, "firstValue")));

            // ---- which components the mod draws: its sections on each component's ib; those of them with a first index, in
            //      name order
            steps.push_back(apply(Apply::of<L::Names, L::Values, L::Hashes>({"own", "firstValue", "sourceHashes"}, [&T](const L::Names& own, const L::Values& first, const L::Hashes& hashes) {
                L::ByComponent onIb;
                for (const auto& [c, t] : T.routes) {
                    auto& names = onIb[c];
                    for (const std::string& n : own) {
                        if (isHash(firstOf(first, n, K::Hash), hashes.at({c, "ib"}))) {
                            names.push_back(n);
                        }
                    }
                }
                return onIb;
            }, "onIb")));
            steps.push_back(apply(Apply::of<L::ByComponent, L::Values>({"onIb", "firstValue"}, [](const L::ByComponent& onIb, const L::Values& first) {
                L::ByComponent drawn;
                for (const auto& [c, names] : onIb) {
                    auto& sorted = drawn[c];
                    for (const std::string& n : names) {
                        if (first.count({n, K::MatchFirstIndex})) {
                            sorted.push_back(n);
                        }
                    }
                    std::stable_sort(sorted.begin(), sorted.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); });
                }
                return drawn;
            }, "drawn")));

            // ---- each draw where it is written -- (section, part position, line) -- with the ib and vb0 bound when it runs and
            //      the index range it draws: none for whatever is bound (`auto`, or one field), (0, 0) for values that are not
            //      numbers
            steps.push_back(apply(Apply::of<Rows>({"drawRows"}, [](const Rows& draws) {
                L::DrawStates state;
                for (const Row& r : draws) {
                    const auto bound = [&r](const std::string& key) -> std::optional<std::string> {
                        const Row::KeyState* states = nullptr;
                        for (const auto& [k, s] : r.context) {
                            if (k == key) {
                                states = &s;
                            }
                        }
                        if (states != nullptr) {
                            for (auto it = states->rbegin(); it != states->rend(); ++it) {
                                if (!it->first.has_value() || *it->first < r.line) {
                                    return N::removeRefPrefix(it->second);
                                }
                            }
                        }
                        return std::nullopt;
                    };
                    const std::optional<IniParseData::DrawRange> drawn = IniParseData::drawRangeOf(r.value);
                    const ListValue fields(r.value);
                    L::Range range;
                    if (drawn.has_value()) {
                        range = std::pair<long long, long long>(drawn->second, drawn->second + drawn->first);
                    } else if (!(fields.size() < 2 || lower(fields.at(0).value_or("")) == "auto")) {
                        range = std::pair<long long, long long>(0, 0);
                    }
                    state[{r.section, r.position, r.line}] = {bound(K::Ib), bound(K::Vb0), range};
                }
                return state;
            }, "drawState")));

            // ---- each resource's declared stride: a texcoord a section borrows from another component is told by it
            steps.push_back(apply(Apply::of<L::Names, L::Values>({"own", "firstValue"}, [](const L::Names& own, const L::Values& first) {
                L::Strides strides;
                for (const std::string& n : own) {
                    if (StringTools::startsWith(n, K::Resource) && first.count({n, K::Stride}) && first.count({n, K::Filename})) {
                        try {
                            strides[n] = std::stoi(first.at({n, K::Stride}));
                        } catch (const std::exception&) {
                        }
                    }
                }
                return strides;
            }, "strides")));

            // ---- a mesh two components' sections both draw: the index ranges each component's sections draw, by ib resource -- a
            //      section binding no ib draws the one its hash's other sections bind, when they bind exactly one
            steps.push_back(apply(Apply::of<Rows, L::ByComponent>({SECTIONS, "onIb"}, [&T](const Rows& all, const L::ByComponent& onIb) {
                L::BoundIbs bound;
                for (const auto& [c, t] : T.routes) {
                    auto& ibs = bound[c];
                    for (const Row& r : all) {
                        if (contains(onIb.at(c), r.section) && lower(stripped(r.key)) == K::Ib && lower(N::removeRefPrefix(r.value)) != K::Null) {
                            ibs.insert(N::removeRefPrefix(r.value));
                        }
                    }
                }
                return bound;
            }, "boundIbs")));
            steps.push_back(apply(Apply::of<L::DrawStates, L::ByComponent, L::BoundIbs>({"drawState", "onIb", "boundIbs"}, [&T](
                    const L::DrawStates& state, const L::ByComponent& onIb, const L::BoundIbs& bound) {
                L::Ranges ranges;
                for (const auto& [c, t] : T.routes) {
                    const std::optional<std::string> inherited = bound.at(c).size() == 1 ? std::optional<std::string>(*bound.at(c).begin()) : std::nullopt;
                    const auto ibOf = [&inherited](const L::DrawState& s) { return s.ib.has_value() && !s.ib->empty() ? s.ib : inherited; };
                    auto& byIb = ranges[c];
                    for (const auto& [position, s] : state) {
                        const std::optional<std::string> ib = ibOf(s);
                        if (contains(onIb.at(c), std::get<0>(position)) && ib.has_value() && lower(*ib) != K::Null) {
                            byIb[*ib].push_back(s.range);
                        }
                    }
                }
                return ranges;
            }, "ranges")));
            // ---- ... and the draws of the first component's sections that overlap one the second's sections make from the same ib
            steps.push_back(apply(Apply::of<L::DrawStates, L::ByComponent, L::Ranges>({"drawState", "onIb", "ranges"}, [&T](
                    const L::DrawStates& state, const L::ByComponent& onIb, const L::Ranges& ranges) {
                L::Positions doubled;
                for (const auto& [first, second] : T.cross) {
                    auto& positions = doubled[{first, second}];
                    for (const auto& [position, s] : state) {
                        if (!contains(onIb.at(first), std::get<0>(position))) {
                            continue;
                        }
                        bool overlaps = false;
                        for (const auto& [ib, mine] : ranges.at(first)) {
                            const auto others = ranges.at(second).find(ib);
                            for (const L::Range& b : others == ranges.at(second).end() ? std::vector<L::Range>{} : others->second) {
                                const L::Range& a = s.range;
                                overlaps = overlaps || !a.has_value() || !b.has_value() || (a->first < b->second && b->first < a->second);
                            }
                        }
                        if (overlaps) {
                            positions.insert(position);
                        }
                    }
                }
                return doubled;
            }, "doubled")));

            // ---- the Body draws the mod makes from the Legs slot: the buffers the Body pre-skins into, the Legs sections that draw
            //      it (made while vb0 is such a buffer), the ib each such draw binds, and the lines of those sections that move with
            //      them -- an ib, a vb0 / vb3 naming a pre-skin buffer, a texture line, the SetTextures call and the cross draw itself
            steps.push_back(apply(Apply::of<Rows, L::Names, L::Values, L::Hashes>({SECTIONS, "own", "firstValue", "sourceHashes"}, [&T](
                    const Rows& all, const L::Names& own, const L::Values& first, const L::Hashes& hashes) {
                L::Sets preSkinned;
                for (const auto& [one, two] : T.cross) {
                    std::set<std::string> oneHashes;
                    for (const auto& [kind, obj] : hashKinds()) {
                        if (hashes.at({one, kind}).has_value()) {
                            oneHashes.insert(*hashes.at({one, kind}));
                        }
                    }
                    auto& buffers = preSkinned[{one, two}];
                    for (const Row& r : all) {
                        const std::string hash = lower(firstOf(first, r.section, K::Hash));
                        const std::string value = lower(stripped(r.value));
                        if (contains(own, r.section) && oneHashes.count(hash)
                                && (contains(preSkinOutputs(), value) || (isHash(hash, hashes.at({one, "ib"})) && value == "copy vb0"))) {
                            buffers.insert(stripped(r.key));
                        }
                    }
                }
                return preSkinned;
            }, "preSkinned")));
            steps.push_back(apply(Apply::of<L::Sets, L::ByComponent>({"preSkinned", "drawn"}, [&T](const L::Sets& preSkinned, const L::ByComponent& drawn) {
                L::Lists sections;
                for (const auto& [first, second] : T.cross) {
                    sections[{first, second}] = !preSkinned.at({first, second}).empty() && !drawn.at(first).empty() ? drawn.at(second) : std::vector<std::string>{};
                }
                return sections;
            }, "crossSections")));
            steps.push_back(apply(Apply::of<L::DrawStates, L::Sets, L::Lists>({"drawState", "preSkinned", "crossSections"}, [&T](
                    const L::DrawStates& state, const L::Sets& preSkinned, const L::Lists& sections) {
                L::Positions draws;
                for (const Pair& pair : T.cross) {
                    auto& positions = draws[pair];
                    for (const auto& [position, s] : state) {
                        if (contains(sections.at(pair), std::get<0>(position)) && s.vb0.has_value() && preSkinned.at(pair).count(*s.vb0) && s.ib.has_value()) {
                            positions.insert(position);
                        }
                    }
                }
                return draws;
            }, "crossDraws")));
            steps.push_back(apply(Apply::of<L::DrawStates, L::Positions>({"drawState", "crossDraws"}, [](const L::DrawStates& state, const L::Positions& crossDraws) {
                L::Sets ibs;
                for (const auto& [pair, positions] : crossDraws) {
                    auto& found = ibs[pair];
                    for (const Position& position : positions) {
                        found.insert(*state.at(position).ib);
                    }
                }
                return ibs;
            }, "crossIbs")));
            // ---- the mod's own command lists that bind a texture (a ps-tN or ZZMI texture line, or the SetTextures call)
            steps.push_back(apply(Apply::of<Rows, L::Names>({SECTIONS, "own"}, [](const Rows& all, const L::Names& own) {
                L::Names lists;
                for (const Row& r : all) {
                    const std::string key = lower(stripped(r.key));
                    if (contains(own, r.section) && !contains(lists, r.section) && StringTools::startsWith(lower(r.section), lower(K::CommandList)) && (
                            (StringTools::startsWith(key, lower(ZZMITexture)) && stripped(r.key).size() > ZZMITexture.size())
                            || (StringTools::startsWith(key, "ps-t") && stripped(r.key).size() > 4)
                            || (key == K::Run && lower(stripped(r.value)) == lower(SetTextures)))) {
                        lists.push_back(r.section);
                    }
                }
                return lists;
            }, "texLists")));
            steps.push_back(apply(Apply::of<Rows, L::Sets, L::Lists, L::Positions, L::Sets, L::Names>({SECTIONS, "preSkinned", "crossSections", "crossDraws", "crossIbs", "texLists"}, [&T](
                    const Rows& all, const L::Sets& preSkinned, const L::Lists& sections, const L::Positions& crossDraws, const L::Sets& crossIbs, const L::Names& texLists) {
                L::Positions lines;
                for (const Pair& pair : T.cross) {
                    auto& positions = lines[pair];
                    if (crossIbs.at(pair).empty()) {
                        continue;
                    }
                    positions = crossDraws.at(pair);
                    for (const Row& r : all) {
                        const std::string key = lower(stripped(r.key));
                        const bool called = contains(texLists, r.section) && std::any_of(all.begin(), all.end(), [&](const Row& q) {
                            return contains(sections.at(pair), q.section) && lower(stripped(q.key)) == K::Run && stripped(q.value) == r.section;
                        });
                        if ((contains(sections.at(pair), r.section) && (
                                key == K::Ib
                                || ((key == K::Vb0 || key == "vb3") && preSkinned.at(pair).count(N::removeRefPrefix(r.value)))
                                || (StringTools::startsWith(key, lower(ZZMITexture)) && stripped(r.key).size() > ZZMITexture.size())
                                || (StringTools::startsWith(key, "ps-t") && stripped(r.key).size() > 4)
                                || (key == K::Run && lower(stripped(r.value)) == lower(SetTextures))
                                || (key == K::Run && contains(texLists, stripped(r.value)))))
                                || called) {
                            positions.insert({r.section, r.position, r.line});
                        }
                    }
                }
                return lines;
            }, "crossLines")));
            // ---- the mod's recolours of the Legs textures those draws read
            steps.push_back(apply(Apply::of<L::Names, L::Values, L::Hashes>({"own", "firstValue", "sourceHashes"}, [&T](const L::Names& own, const L::Values& first, const L::Hashes& hashes) {
                L::Lists recolours;
                for (const auto& [one, second] : T.cross) {
                    for (const auto& [role, reg] : T.roleRegs) {
                        auto& names = recolours[{second, role}];
                        for (const std::string& n : own) {
                            if (isHash(firstOf(first, n, K::Hash), hashes.at({second, "tex_a_" + role})) && first.count({n, K::This})) {
                                names.push_back(n);
                            }
                        }
                    }
                }
                return recolours;
            }, "crossRecolours")));

            // ---- the hashes the mod recolours (`this =`), here and in every .ini linked to it
            steps.push_back(apply(Apply::of<>({}, [iniFile]() {
                std::set<std::string> recoloured;
                std::vector<IniFile*> inis{iniFile};
                for (IniFile* linked : iniFile->linkedInis()) {
                    inis.push_back(linked);
                }
                for (IniFile* ini : inis) {
                    for (const auto& [name, tpl] : ini->getIfTemplates()) {
                        const std::optional<std::string> hash = tpl->firstVal(K::Hash);
                        if (name.find(K::Remap) == std::string::npos && hash.has_value() && tpl->firstVal(K::This).has_value()) {
                            recoloured.insert(lower(*hash));
                        }
                    }
                }
                return recoloured;
            }, "recoloured")));

            // ---- the extra objects: the mod's vertex count (they are pre-skinned after it), the sections drawing its first slot
            //      (they are drawn first in the first of them), and when the mod skips each -- under the conditions of its `handling =
            //      skip` lines on the object's ib (read off each such section's own graph); never when it skips it with no condition,
            //      or draws geometry of its own there
            //      The mod's pre-skin draws (`draw = <count>, 0` on its blend or position buffer): one per mesh variant it toggles
            steps.push_back(apply(Apply::of<L::Names, L::Values, L::Hashes>({"own", "firstValue", "sourceHashes"}, [&T, iniFile](const L::Names& own, const L::Values& first, const L::Hashes& hashes) {
                L::ByComponent draws;
                for (const auto& [c, extras] : T.extras) {
                    auto& values = draws[c];
                    for (const std::string& n : own) {
                        if (!isHash(firstOf(first, n, K::Hash), hashes.at({c, "blend_vb"})) && !isHash(firstOf(first, n, K::Hash), hashes.at({c, "position_vb"}))) {
                            continue;
                        }
                        auto graph = iniFile->sectionGraph(n);
                        for (const Row& r : C::rowsOf(graph, K::Draw)) {
                            if (r.section == n && !contains(values, stripped(r.value))) {
                                values.push_back(stripped(r.value));
                            }
                        }
                    }
                }
                return draws;
            }, "drawCounts")));
            //      The mod's vertex count: its raised vertex limit, else its largest pre-skin draw
            steps.push_back(apply(Apply::of<L::Names, L::Values, L::Hashes, L::ByComponent>({"own", "firstValue", "sourceHashes", "drawCounts"}, [&T](
                    const L::Names& own, const L::Values& first, const L::Hashes& hashes, const L::ByComponent& draws) {
                L::Counts counts;
                for (const auto& [c, extras] : T.extras) {
                    auto& count = counts[c];
                    for (const std::string& n : own) {
                        if (!count.has_value() && isHash(firstOf(first, n, K::Hash), hashes.at({c, "draw_vb"})) && first.count({n, "override_vertex_count"})) {
                            count = std::stoll(first.at({n, "override_vertex_count"}));
                        }
                    }
                    if (!count.has_value()) {
                        for (const std::string& value : draws.at(c)) {
                            try {
                                const long long drawn = std::stoll(value.substr(0, value.find(',')));
                                count = count.has_value() ? std::max(*count, drawn) : drawn;
                            } catch (const std::exception&) {}
                        }
                    }
                }
                return counts;
            }, "vertexCount")));
            steps.push_back(apply(Apply::of<L::ByComponent, L::Values>({"onIb", "firstValue"}, [&T](const L::ByComponent& onIb, const L::Values& first) {
                L::ByComponent drawn;
                for (const auto& [c, extras] : T.extras) {
                    auto& sections = drawn[c];
                    for (const std::string& n : onIb.at(c)) {
                        if (firstOf(first, n, K::MatchFirstIndex) == at(T.slots, c).front().second.source) {
                            sections.push_back(n);
                        }
                    }
                    std::stable_sort(sections.begin(), sections.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); });
                }
                return drawn;
            }, "firstSlotDrawn")));
            steps.push_back(apply(Apply::of<L::Names, L::Values>({"own", "firstValue"}, [&T, iniFile](const L::Names& own, const L::Values& first) {
                L::Skips skips;
                for (const auto& [c, extras] : T.extras) {
                    for (const Extra& extra : extras) {
                        auto& found = skips[{c, extra.name}];
                        for (const std::string& n : own) {
                            if (lower(firstOf(first, n, K::Hash)) != extra.ib) {
                                continue;
                            }
                            auto graph = iniFile->sectionGraph(n);
                            for (const Row& r : C::rowsOf(graph, K::Handling)) {
                                if (r.section == n && lower(stripped(r.value)) == K::Skip) {
                                    found.push_back(r);
                                }
                            }
                        }
                    }
                }
                return skips;
            }, "skips")));
            steps.push_back(apply(Apply::of<L::Names, L::Values, L::Skips>({"own", "firstValue", "skips"}, [&T](const L::Names& own, const L::Values& first, const L::Skips& skips) {
                L::Gates gates;
                for (const auto& [c, extras] : T.extras) {
                    for (const Extra& extra : extras) {
                        auto& gate = gates[{c, extra.name}];
                        bool drawsOwn = false;
                        for (const std::string& n : own) {
                            drawsOwn = drawsOwn || (lower(firstOf(first, n, K::Hash)) == extra.ib && (first.count({n, K::Ib}) || first.count({n, K::DrawIndexed})));
                        }
                        std::vector<std::string> conditions;
                        bool everywhere = drawsOwn;
                        for (const Row& r : skips.at({c, extra.name})) {
                            const std::optional<std::string> condition = r.guards.empty() || !r.condition.has_value() ? std::nullopt : IfPredPart::getIfPredStr(*r.condition);
                            everywhere = everywhere || !condition.has_value();
                            conditions.push_back(condition.value_or(""));
                        }
                        gate = everywhere ? std::nullopt : std::optional<std::vector<std::string>>(conditions);
                    }
                }
                return gates;
            }, "gates")));

            p->commandEdits.assign(steps.begin(), steps.end());
            return parser;
        };
    }


    // ============================================================================================================ the fixer

    IniFixBuilder::Factory ZZMIList::fixer(Table table) {
        auto shared = std::make_shared<const Table>(std::move(table));

        return [shared](BaseIniParser<>* parser, const std::string& toModName, std::optional<int> modTypeId) -> std::shared_ptr<BaseIniFixer<>> {
            const Table& T = *shared;
            const std::string SOURCE = ModTypeIdTools::getName(T.source), TARGET = ModTypeIdTools::getName(T.target);
            IniFile* iniFile = parser->getIniFile();
            auto fixer = std::make_shared<TemplateFixer>(parser, toModName, modTypeId);
            TemplateFixer* f = fixer.get();
            fixer->copyPreamble = IniComments::GIMIObjMergerPreamble;
            auto sourceType = std::make_shared<ModType>(*ModTypeIdTools::getModType(static_cast<int>(T.source)));
            fixer->keepAlive(sourceType);
            fixer->keepAlive(std::const_pointer_cast<Table>(shared));
            const ModType& S = *sourceType;
            auto targetType = std::make_shared<ModType>(*ModTypeIdTools::getModType(static_cast<int>(T.target)));
            fixer->keepAlive(targetType);
            const ModType& TT = *targetType;
            Z3Context* z3 = iniFile->getZ3Ctx();
            const std::optional<Version> FROM = iniFile->fromVersion, TO = iniFile->toVersion;
            const std::string INI = iniFile->getFile().value_or("");

            // the source component that lands on this target component
            std::string c, t;
            for (const auto& [from, to] : T.routes) {
                if (TARGET + to == toModName) {
                    c = from;
                    t = to;
                }
            }
            const auto& onIb = found<ByComponent>(parser, "onIb");
            const auto& drawnSections = found<ByComponent>(parser, "drawn");
            const auto& crossLinesOf = found<Positions>(parser, "crossLines");
            const auto& crossIbsOf = found<Sets>(parser, "crossIbs");
            const auto& crossRecolours = found<Lists>(parser, "crossRecolours");
            const auto& strides = found<Strides>(parser, "strides");
            const int fromStride = T.texcoordStrides.at(c).first, toStride = T.texcoordStrides.at(c).second;
            const int borrowedStride = toStride == 20 ? 24 : 20;
            std::vector<GraphId> slots;
            for (const auto& [slot, s] : at(T.slots, c)) {
                slots.emplace_back(0, "", c + "_" + slot);
            }
            const bool draws = !onIb.at(c).empty();
            const auto obj = [&c](const std::string& name) { return ModObj("", c + "_" + name); };
            const auto graph = [&c](const std::string& name) { return GraphId(0, "", c + "_" + name); };
            const auto dl = [&toModName, &INI](const std::string& thing) { return DownloadTools::perIniName(toModName, thing, INI); };
            const auto url = [&T](const std::string& name, const std::string& kind, const std::string& ext) {
                return DownloadTools::url(T.downloads.at(0), T.downloads.at(1), T.downloads.at(2), name, kind, ext);
            };
            const auto reg = [f](auto edit) -> Edit::PartEdit* { return keep(f, std::make_unique<RegPartEdit<>>(keep(f, std::move(edit)))); };
            const auto graphEdit = [f](auto edit) -> Edit::PartEdit* { return keep(f, std::make_unique<GraphPartEdit<>>(keep(f, std::move(edit)))); };
            const auto newVals = [](std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> vals) { return std::make_unique<RegNewVals<>>(std::move(vals)); };
            const auto fromOld = [](std::function<std::string(const std::string&)> fn) {
                return RegNewVals<>::NewVal(RegNewVals<>::OldValProducer([fn](const std::string& old, const ModType*) { return fn(old); }));
            };
            const auto objEdit = [](std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits, std::vector<std::pair<ModObj, Edit::PartFilter>> filters = {}) {
                Edit::IniEdits perObj;
                for (auto& [o, partEdits] : edits) {
                    auto& into = perObj.edits[o];
                    into.insert(into.end(), partEdits.begin(), partEdits.end());
                }
                for (auto& [o, filter] : filters) {
                    perObj.keyFilters[o].push_back(std::move(filter));
                }
                return std::make_unique<Edit>(std::vector<Edit::IniEdits>{std::move(perObj)});
            };
            const auto section = [f](std::unique_ptr<Section> built) { return keep(f, std::move(built)); };
            const auto onlySection = [](const std::string& name) -> Edit::PartFilter {
                return [name](const Edit::IterData& data, const ModType*, IniFile*) {
                    return data.sectionName == name ? Edit::OrderRanges::createFull() : Edit::OrderRanges::createEmpty();
                };
            };
            const auto named_ = [f](const std::string& name, std::unique_ptr<Step> step) { return named(f, name, std::move(step)); };
            const auto collect = [](std::vector<std::pair<GraphId, std::string>> srcRegs, std::string kind, BaseResEdit<>* edit, Collect::ResPredicate predicate = nullptr) {
                auto made = std::make_unique<Collect>();
                for (const auto& [g, r] : srcRegs) {
                    made->srcRegs[g] = r;
                    if (predicate) {
                        made->resPredicates[g] = predicate;
                    }
                }
                made->resEdits = {{std::move(kind), edit}};
                return made;
            };

            // ---- the blend, through the vertex group row of the skin (the rows are keyed by the skin and its component)
            auto* blend = keep(f, std::make_unique<VGRemapBlendReplace<>>(graph("RemapBlend"), TemplateFixer::resEditConfig(), &S, FROM, TO, "blend", std::nullopt, c, t));
            blend->rowModName = TARGET;

            // ---- the band edit: each source band onto its target band, every decision from the ORIGINAL red (moves may permute)
            std::vector<MaterialBandRemapFilter::Band> bands;
            for (int level : bandLevels()) {
                const auto moves = T.bandMoves.find(c);
                const int to = moves == T.bandMoves.end() || !moves->second.count(level) ? level : moves->second.at(level);
                if (to != level) {
                    bands.emplace_back(static_cast<std::uint8_t>(std::max(0, level - BandTolerance)), static_cast<std::uint8_t>(std::min(255, level + BandTolerance)),
                                       static_cast<std::uint8_t>(to));
                }
            }
            const auto bandEditor = [bands]() {
                return std::make_shared<TexEditor>(std::vector<TexEditor::Filter>{[bands](TextureFile& texFile) { MaterialBandRemapFilter(bands, "", 0).transform(texFile); }}, false, true);
            };
            std::vector<std::tuple<GraphId, std::string, std::string>> lightMaps = {{graph("tex_lightmap"), K::This, "RemapTexLightMap"}};
            for (const auto& [slot, s] : at(T.slots, c)) {
                lightMaps.emplace_back(graph(slot), ZZMITexture + "LightMap", slot + "RemapTexLightMap");
                lightMaps.emplace_back(graph(slot), T.roleRegs.at("lightmap"), slot + "RemapTexLightMapT");
            }

            // ---- names (the tag after "TextureOverride", to keep 3DMigoto's run order) and hashes
            const auto rename = [&toModName, graphEdit](std::string (*fn)(const std::string&, const std::string&)) {
                return graphEdit(std::make_unique<GraphRename<>>([fn, toModName](const std::string& name) { return N::getRunOrderName(name, fn(name, toModName)); }));
            };
            Edit::PartEdit* renameFix = rename(&N::getRemapFixName);
            Edit::PartEdit* renameIb = rename(&N::getRemapIbName);
            Edit::PartEdit* renameBlend = rename(&N::getRemapBlendName);
            RegAssetRemap<>::AssetSpec hashSpec;
            hashSpec.assets = S.hashes.get();
            hashSpec.notFoundVal = "HashNotFound";
            Edit::PartEdit* hashRemap = reg(std::make_unique<RegAssetRemap<>>(std::vector<std::pair<std::string, RegAssetRemap<>::AssetSpec>>{{K::Hash, hashSpec}},
                                                                                toModName, SOURCE + c, FROM, TO));
            std::set<Position> doubled;
            for (const auto& [first, second] : T.cross) {
                if (first == c) {
                    const auto& positions = found<Positions>(parser, "doubled").at({first, second});
                    doubled.insert(positions.begin(), positions.end());
                }
            }

            // ---- her game texture for each role the mod recolours by no hash: an override of the fix's own on the target's hash --
            //      or, where the mod recolours it (maybe only under a toggle), bound FIRST in each copy that recolours it
            struct Fallback { std::string role, Role, src, dst; };
            std::vector<Fallback> fallbacks;
            for (const Texture& tex : at(T.textures, c)) {
                const std::optional<std::string> src = S.hashes->get({SOURCE + c, tex.hashType}, FROM, false);
                const std::optional<std::string> dst = S.hashes->get({TARGET + t, tex.hashType}, FROM, false);
                if (tex.fallback && draws && src.has_value() && dst.has_value()) {
                    fallbacks.push_back({tex.role, roleNames().at(tex.role), *src, *dst});
                }
            }
            const auto& recolouredHashes = found<std::set<std::string>>(parser, "recoloured");
            std::vector<Pair> recoloured;
            GraphCreate<>::PlainSections overrides, raws;
            std::unordered_map<std::string, FileDownloadCreate<>::File> downloads;
            for (const Fallback& fb : fallbacks) {
                if (recolouredHashes.count(lower(fb.src))) {
                    recoloured.emplace_back(fb.role, fb.Role);
                } else {
                    overrides.push_back({K::TextureOverride + dl(fb.Role), {{K::Hash, fb.dst}, {K::This, K::Resource + dl(fb.Role)}}});
                }
                FileDownloadCreate<>::File file;
                file.file = dl(fb.Role) + ".dds";
                file.url = url(SOURCE + c, "A" + fb.Role, ".dds");
                if (fb.role == "lightmap" && !bands.empty()) {
                    raws.push_back({K::Resource + dl(fb.Role) + "Raw", {{K::Filename, dl(fb.Role) + "Raw.dds"}}});
                    file.texEdit = bandEditor();
                    file.rawFile = dl(fb.Role) + "Raw.dds";
                }
                downloads[K::Resource + dl(fb.Role)] = std::move(file);
            }
            std::vector<GraphId> downloadSources;
            for (const auto& [role, Role] : recoloured) {
                downloadSources.push_back(graph("tex_" + role));
            }
            if (!overrides.empty()) {
                downloadSources.push_back(graph("fallback"));
            }

            // ---- the Body draws made from the Legs slot: the Legs copies null the ib a cross draw binds, and the Body's first own
            //      section runs the moved lines (and the mod's recolours of the Legs textures, by register) at its END
            std::vector<Pair> moved;
            for (const auto& [first, second] : T.cross) {
                if (first == c && !crossLinesOf.at({first, second}).empty() && !drawnSections.at(first).empty()) {
                    moved.emplace_back(first, second);
                }
            }
            const std::string into = moved.empty() ? "" : N::getRunOrderName(drawnSections.at(c).front(), N::getRemapFixName(drawnSections.at(c).front(), toModName));
            std::vector<Pair> crossTex;
            std::vector<std::tuple<std::string, std::string, std::string>> crossCopies;
            for (const auto& [first, second] : moved) {
                for (const auto& [role, r] : T.roleRegs) {
                    if (!crossRecolours.at({second, role}).empty()) {
                        crossTex.emplace_back(second, role);
                    }
                }
                for (const auto& [slot, s] : at(T.slots, second)) {
                    crossCopies.emplace_back(first, second, slot);
                }
            }
            std::vector<GraphId> listGraphs;
            for (const auto& [second, role] : crossTex) {
                listGraphs.push_back(graph("crossTex_" + role));
            }
            for (const auto& [first, second, slot] : crossCopies) {
                listGraphs.push_back(graph("cross_" + slot));
            }

            // ---- each pass's pixel shader: the target draw's DrawPasses row at the run's target version
            std::vector<std::string> passShaders;
            for (const Pass& pass : T.passes) {
                const std::optional<std::string> shader = TT.getDrawPass(pass.object, pass.drawPass + ".ps", TO);
                if (!shader.has_value()) {
                    throw std::runtime_error("no DrawPasses row " + TARGET + " " + pass.object + " " + pass.drawPass + ".ps at this version");
                }
                passShaders.push_back(*shader);
            }

            // ---- her own Legs material table, per pass:  if ps == <main> / ps-cb3 = <its copy> / else if ps == <outline> / ... / endif
            //      -- the copy taken at the newest version at or below the run's target version (the newest when none is given)
            std::vector<Frozen> frozen;
            std::vector<std::string> frozenFolders;
            for (const Frozen& fr : draws && has(T.frozen, c) ? at(T.frozen, c) : std::vector<Frozen>{}) {
                std::optional<Version> taken;
                for (const std::string& v : fr.versions) {
                    const std::optional<Version> version = Version::parse(v);
                    if (version.has_value() && (!TO.has_value() || *version <= *TO) && (!taken.has_value() || *taken < *version)) {
                        taken = version;
                    }
                }
                if (taken.has_value()) {
                    frozen.push_back(fr);
                    frozenFolders.push_back(DownloadTools::versionFolder(*taken));
                }
            }
            // ---- her game textures every draw of hers reads (her matcap):  <reg> = <her download>
            const std::vector<GameTexture> gameTextures = draws && has(T.gameTextures, c) ? at(T.gameTextures, c) : std::vector<GameTexture>{};
            std::vector<const Section*> gameTextureText;
            for (const GameTexture& g : gameTextures) {
                gameTextureText.push_back(section(SectionText(*z3, "").key(g.reg, K::Resource + dl(roleNames().at(g.role))).build()));
            }
            std::vector<const Section*> frozenText;
            for (const Frozen& fr : frozen) {
                SectionText text(*z3, "");
                for (std::size_t i = 0; i < fr.perPass.size(); ++i) {
                    (i == 0 ? text.open("ps == " + fr.perPass[i].first) : text.orElseIf("ps == " + fr.perPass[i].first)).key(fr.reg, K::Resource + dl(fr.perPass[i].second));
                }
                frozenText.push_back(section(text.close().build()));
            }

            // ---- her hair accessories: pre-skinned after the mod's mesh (stream-out APPENDS, so they land at vertex N, the mod's
            //      vertex count, every mesh variant padded up to it), the vertex limit raised by their count, and drawn FIRST in the first object copy -- before the mod's
            //      own bindings, so they read the game's textures -- in the passes the game draws them in, with base vertex N and a
            //      texcoord padded with N empty entries. A mod's `handling = skip` on one (under its condition) skips it
            ShaderFilterTags tags;
            for (std::size_t i = 0; i < T.passes.size(); ++i) {
                tags.add(passShaders[i], T.passes[i].filterIndex);
            }
            const std::optional<long long> count = has(T.extras, c) ? found<Counts>(parser, "vertexCount").at(c) : std::nullopt;
            const std::vector<std::string> drawnFirst = has(T.extras, c) ? found<ByComponent>(parser, "firstSlotDrawn").at(c) : std::vector<std::string>{};
            const auto& gatesOf = found<Gates>(parser, "gates");
            struct Placed { Extra extra; std::vector<std::string> gates; };
            std::vector<Placed> extras;
            for (const Extra& extra : at(T.extras, c)) {
                const auto& gate = gatesOf.at({c, extra.name});
                if (draws && count.has_value() && !drawnFirst.empty() && gate.has_value()) {
                    extras.push_back({extra, *gate});
                }
            }
            const std::string bak = K::Resource + toModName + K::Remap + "Vb1Bak", pad = K::Resource + dl("AccessoryTexcoord");
            std::vector<std::pair<std::string, std::string>> preSkinKeys;
            for (const Placed& e : extras) {
                preSkinKeys.insert(preSkinKeys.end(), {{K::Vb0, K::Resource + dl(e.extra.name + "Position")}, {K::Vb1, K::Resource + dl(e.extra.name + "Texcoord")},
                                                       {"vb2", K::Resource + dl(e.extra.name + "Blend")}, {K::Draw, std::to_string(e.extra.vertices) + ", 0"}});
            }
            //      After each of the mod's pre-skin draws: the stream-out padded up to its vertex count first, so a mesh variant
            //      with fewer vertices leaves them at the same base vertex
            std::vector<Edit::PartEdit*> preSkins;
            for (const std::string& value : has(T.extras, c) ? found<ByComponent>(parser, "drawCounts").at(c) : std::vector<std::string>{}) {
                long long drawn = -1;
                try {
                    drawn = std::stoll(value.substr(0, value.find(',')));
                } catch (const std::exception&) {}
                if (drawn < 0 || preSkinKeys.empty()) {
                    continue;
                }
                std::vector<std::pair<std::string, std::string>> keys;
                if (drawn < *count) {
                    keys.push_back({K::Draw, std::to_string(*count - drawn) + ", " + std::to_string(drawn)});
                }
                keys.insert(keys.end(), preSkinKeys.begin(), preSkinKeys.end());
                auto edit = std::make_unique<RegIfTemplateAdd<>>(section(SectionText(*z3, "").keys(keys).build()), RegIfTemplateAdd<>::Position::AfterKey, K::Draw);
                edit->value = value;
                preSkins.push_back(graphEdit(std::move(edit)));
            }
            std::vector<std::string> shaders;
            for (const ShaderFilterTags::Tag& tag : tags.tags()) {
                shaders.push_back(tag.shaderHash);
            }
            std::vector<std::pair<std::string, std::string>> locals;
            for (const Placed& e : extras) {
                locals.emplace_back("local $remap" + lower(e.extra.name), "");
            }
            SectionText drawText(*z3, "");
            drawText.keys(locals).open(tags.condition("ps", shaders)).keys({{bak, "ref vb1"}, {K::Vb1, pad}});
            long long base = count.value_or(0);
            for (const Placed& e : extras) {
                const std::string var = "$remap" + lower(e.extra.name);
                drawText.key(var, "1");
                for (const std::string& gate : e.gates) {
                    drawText.open(gate).key(var, "0").close();
                }
                drawText.open(var + " == 1").keys({{K::Ib, K::Resource + dl(e.extra.name + "IB")},
                                                   {K::DrawIndexed, std::to_string(e.extra.indices) + ", 0, " + std::to_string(base)}}).close();
                base += static_cast<long long>(e.extra.vertices);
            }
            const Section* drawSection = section(drawText.key(K::Vb1, bak).close().build());
            struct ExtraFile { std::string kind, reg; std::vector<GraphId> graphs; std::string ext; std::vector<std::pair<std::string, std::string>> keys; };
            const std::vector<ExtraFile> extraFiles = {
                {"Position", K::Vb0, {graph("blend"), graph("position")}, ".buf", {{K::Type, "Buffer"}, {K::Stride, std::to_string(PositionStride)}}},
                {"Texcoord", K::Vb1, {graph("blend"), graph("position")}, ".buf", {{K::Type, "Buffer"}, {K::Stride, "20"}}},
                {"Blend", "vb2", {graph("blend"), graph("position")}, ".buf", {{K::Type, "Buffer"}, {K::Stride, std::to_string(BlendStride)}}},
                {"IB", K::Ib, {slots.front()}, ".ib", {{K::Type, "Buffer"}, {K::Format, "DXGI_FORMAT_R32_UINT"}}}};

            // ---- the pass filters both of those use, once per .ini: by the first component that needs them and that the mod draws
            std::string owner;
            for (const auto& [d, to] : T.routes) {
                if (owner.empty() && (has(T.extras, d) || has(T.frozen, d)) && !onIb.at(d).empty()) {
                    owner = d;
                }
            }
            std::vector<Section*> passFilters;
            for (std::size_t i = 0; i < tags.tags().size(); ++i) {
                for (std::size_t p = 0; p < T.passes.size(); ++p) {
                    if (passShaders[p] == tags.tags()[i].shaderHash) {
                        passFilters.push_back(section(tags.section(i, "ShaderOverride" + TARGET + K::Remap + T.passes[p].label)));
                    }
                }
            }

            Steps steps;

            // ---- 1. the lines a Body mesh drawn from the Legs slot carries, copied before the remap drops the Legs graphs
            for (const auto& [first, second, slot] : crossCopies) {
                const std::set<Position> lines = crossLinesOf.at({first, second});
                steps.push_back(named_("crossCopy", std::make_unique<GraphCopy<>>(GraphId(0, "", second + "_" + slot), graph("cross_" + slot),
                    [lines](const Section& sec, const ContentPart& part, std::size_t i) {
                        return lines.count({sec.name, positionOf(sec, part), static_cast<long long>(i)}) > 0;
                    })));
            }

            // ---- 2. this component's graphs only: every other component's are another fixer's
            {
                GraphGroupRemap<>::RemapList remap;
                const auto same = [](const std::string& name) { return name; };
                for (const auto& [d, to] : T.routes) {
                    std::vector<std::string> names;
                    for (const auto& [slot, s] : at(T.slots, d)) {
                        names.push_back(slot);
                    }
                    for (const auto& [kind, o] : hashKinds()) {
                        names.push_back(o);
                    }
                    for (const Texture& tex : at(T.textures, d)) {
                        names.push_back("tex_" + tex.role);
                    }
                    std::vector<std::string> unique;
                    for (const std::string& name : names) {
                        if (!contains(unique, name)) {
                            unique.push_back(name);
                        }
                    }
                    for (const std::string& name : unique) {
                        const GraphId g(0, "", d + "_" + name);
                        std::vector<GraphGroupRemap<>::RemapTarget> targets;
                        if (d == c) {
                            targets.emplace_back(g, same);
                        }
                        remap.emplace_back(g, std::move(targets));
                    }
                }
                for (const auto& [first, second, slot] : crossCopies) {
                    remap.emplace_back(graph("cross_" + slot), std::vector<GraphGroupRemap<>::RemapTarget>{GraphGroupRemap<>::RemapTarget(graph("cross_" + slot), same)});
                }
                steps.push_back(named_("remap", std::make_unique<GraphGroupRemap<>>(std::move(remap))));
            }

            // ---- 3. the blend, wherever the component's sections bind it (a mod may pre-skin from the Blend or the Position
            //         section); the texcoord where the two strides differ, and one a section borrows from another component
            steps.push_back(named_("blend", collect({{graph("blend"), "vb2"}, {graph("position"), "vb2"}}, K::Blend, blend)));
            const std::vector<GraphId> holders = [&slots, &graph]() { auto all = slots; all.push_back(graph("blend")); all.push_back(graph("position")); return all; }();
            if (fromStride != toStride) {
                auto* restride = keep(f, std::make_unique<BufRestrideReplace<>>(graph("RemapTexcoord"), TemplateFixer::resEditConfig(), "texcoord",
                                                                                texcoordLayout(fromStride), texcoordLayout(toStride), texcoordFill()));
                steps.push_back(named_("texcoord", collect({{graph("texcoord"), K::Vb1}}, "texcoord", restride,
                    [&strides, fromStride](const std::string&, const std::string& value, const Collect::IterData&) {
                        const auto declared = strides.find(N::removeRefPrefix(value));
                        return (declared == strides.end() ? fromStride : declared->second) == fromStride;
                    })));
            }
            {
                auto* restride = keep(f, std::make_unique<BufRestrideReplace<>>(graph("RemapBorrowedTexcoord"), TemplateFixer::resEditConfig(), "texcoord",
                                                                                texcoordLayout(borrowedStride), texcoordLayout(toStride), texcoordFill()));
                std::vector<std::pair<GraphId, std::string>> regs;
                for (const GraphId& g : holders) {
                    regs.emplace_back(g, K::Vb1);
                }
                steps.push_back(named_("texcoord", collect(regs, "texcoord", restride,
                    [&strides, borrowedStride](const std::string&, const std::string& value, const Collect::IterData&) {
                        const auto declared = strides.find(N::removeRefPrefix(value));
                        return declared != strides.end() && declared->second == borrowedStride;
                    })));
            }
            if (fromStride != toStride) {
                steps.push_back(named_("texcoord", objEdit({{obj("RemapTexcoord"), {reg(newVals({{K::Stride, RegNewVals<>::NewVal(std::to_string(toStride))}}))}}})));
            }
            steps.push_back(named_("texcoord", objEdit({{obj("RemapBorrowedTexcoord"), {reg(newVals({{K::Stride, RegNewVals<>::NewVal(std::to_string(toStride))}}))}}})));

            // ---- 4. THE BAND EDIT on every light map the component binds: the `ref` comes off for the collect (which looks the
            //         value up as a section name) and goes back on (without it 3DMigoto COPIES the resource); a `ref <variable>`
            //         names no file and is left alone
            if (!bands.empty()) {
                Edit::PartEdit* strip = reg(newVals({{ZZMITexture + "LightMap", fromOld([](const std::string& old) { return N::removeRefPrefix(old); })}}));
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> strips;
                for (const GraphId& s : slots) {
                    strips.push_back({s.modObj, {strip}});
                }
                steps.push_back(named_("bands", objEdit(strips)));
                for (const auto& [g, r, resName] : lightMaps) {
                    auto* replace = keep(f, std::make_unique<TexReplace<>>(graph(resName), bandEditor(), TemplateFixer::resEditConfig(), "resourceRemapTexEdit", t + "LightMap"));
                    steps.push_back(named_("bands", collect({{g, r}}, "lightMap", replace, [](const std::string&, const std::string& value, const Collect::IterData&) {
                        return !StringTools::startsWith(lower(stripped(value)), "ref ");
                    })));
                }
                Edit::PartEdit* addRef = reg(newVals({{ZZMITexture + "LightMap", fromOld([](const std::string& old) {
                    return lower(N::removeRefPrefix(old)) == K::Null ? old : "ref " + N::removeRefPrefix(old);
                })}}));
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> adds;
                for (const GraphId& s : slots) {
                    adds.push_back({s.modObj, {addRef}});
                }
                steps.push_back(named_("bands", objEdit(adds)));
            }

            // ---- 5. a draw the other component's sections also make from the same ib draws nothing; then names, hashes, each
            //         slot's first index and count, and the draw stride (Position + Texcoord + Blend: the target's)
            if (!doubled.empty()) {
                Edit::PartEdit* drop = reg(newVals({{K::DrawIndexed, RegNewVals<>::NewVal("0, 0, 0")}}));
                const Edit::PartFilter onDoubled = [doubled](const Edit::IterData& data, const ModType*, IniFile*) {
                    std::set<long long> lines;
                    const std::size_t part = data.section == nullptr || data.part == nullptr ? 0 : positionOf(*data.section, *data.part);
                    for (const auto& [sec, at, line] : doubled) {
                        if (sec == data.sectionName && at == part) {
                            lines.insert(line);
                        }
                    }
                    return Edit::OrderRanges::createFromSet(lines);
                };
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits{{obj("ib"), {drop}}};
                std::vector<std::pair<ModObj, Edit::PartFilter>> filters{{obj("ib"), onDoubled}};
                for (const GraphId& s : slots) {
                    edits.push_back({s.modObj, {drop}});
                    filters.push_back({s.modObj, onDoubled});
                }
                steps.push_back(named_("noDouble", objEdit(edits, filters)));
            }
            {
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits = {
                    {obj("ib"), {renameIb, hashRemap}},
                    {obj("blend"), {renameBlend, hashRemap}},
                    {obj("texcoord"), {renameFix, hashRemap}},
                    {obj("vertexlimit"), {renameFix, hashRemap, reg(newVals({{"override_byte_stride", RegNewVals<>::NewVal(std::to_string(PositionStride + toStride + BlendStride))}}))}},
                    {obj("position"), {renameFix, hashRemap}}};
                for (const auto& [slot, s] : at(T.slots, c)) {
                    edits.push_back({obj(slot), {renameFix, hashRemap, reg(newVals({{K::MatchFirstIndex, RegNewVals<>::NewVal(s.target)},
                                                                                    {"match_index_count", RegNewVals<>::NewVal(std::to_string(s.indexCount))}}))}});
                }
                for (const Texture& tex : at(T.textures, c)) {
                    edits.push_back({obj("tex_" + tex.role), {renameFix, hashRemap}});
                }
                steps.push_back(named_("objects", objEdit(edits)));
            }

            // ---- 6. her game textures: the overrides, the raw light map downloads (an undo deletes what the fix's sections name),
            //         the binding first in each recolouring copy, and the downloads behind every `this` naming one
            if (!overrides.empty()) {
                auto create = std::make_unique<GraphCreate<>>(graph("fallback"), nullptr);
                create->plainSections = [overrides]() { return overrides; };
                steps.push_back(named_("fallbacks", std::move(create)));
            }
            if (!raws.empty()) {
                auto create = std::make_unique<GraphCreate<>>(graph("fallbackRaw"), nullptr);
                create->plainSections = [raws]() { return raws; };
                steps.push_back(named_("fallbacks", std::move(create)));
            }
            if (!recoloured.empty()) {
                const Edit::PartFilter recolours = [](const Edit::IterData& data, const ModType*, IniFile*) {
                    return data.section != nullptr && data.section->firstVal(K::This).has_value() ? Edit::OrderRanges::createFull() : Edit::OrderRanges::createEmpty();
                };
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits;
                std::vector<std::pair<ModObj, Edit::PartFilter>> filters;
                for (const auto& [role, Role] : recoloured) {
                    edits.push_back({obj("tex_" + role), {graphEdit(std::make_unique<RegIfTemplateAdd<>>(section(SectionText(*z3, "").key(K::This, K::Resource + dl(Role)).build()),
                                                                                                         RegIfTemplateAdd<>::Position::AfterKey, K::Hash))}});
                    filters.push_back({obj("tex_" + role), recolours});
                }
                steps.push_back(named_("fallbacks", objEdit(edits, filters)));
            }
            if (!downloads.empty()) {
                auto* download = keep(f, std::make_unique<FileDownloadCreate<>>(graph("fallbackDL"), downloads, TemplateFixer::resEditConfig()));
                std::vector<std::pair<GraphId, std::string>> regs;
                for (const GraphId& g : downloadSources) {
                    regs.emplace_back(g, K::This);
                }
                std::set<std::string> names;
                for (const auto& [name, file] : downloads) {
                    names.insert(name);
                }
                steps.push_back(named_("fallbacks", collect(regs, "download", download, [names](const std::string&, const std::string& value, const Collect::IterData&) {
                    return names.count(N::removeRefPrefix(value)) > 0;
                })));
            }

            // ---- 7. the Body draws made from the Legs slot
            for (const auto& [first, second] : T.cross) {
                if (second != c || crossLinesOf.at({first, second}).empty()) {
                    continue;
                }
                const std::set<std::string> ibs = crossIbsOf.at({first, second});
                Edit::PartEdit* nullIb = reg(newVals({{K::Ib, fromOld([ibs](const std::string& old) { return ibs.count(N::removeRefPrefix(old)) ? K::Null : old; })}}));
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits;
                for (const auto& [slot, s] : at(T.slots, second)) {
                    edits.push_back({ModObj("", second + "_" + slot), {nullIb}});
                }
                steps.push_back(named_("cross", objEdit(edits)));
            }
            for (const auto& [second, role] : crossTex) {
                const GraphId texGraph = graph("crossTex_" + role);
                std::unordered_map<std::string, Section*> recolours;
                const std::vector<std::string>& names = crossRecolours.at({second, role});
                for (const std::string& n : names) {
                    recolours[n] = iniFile->getIfTemplates().at(n).get();
                }
                auto* built = keep(f, std::make_unique<GraphCreate<>::Graph>(recolours, names, TemplateFixer::sectionRunConfig(), true, true));
                steps.push_back(named_("cross", std::make_unique<GraphCreate<>>(texGraph, built)));
                steps.push_back(named_("cross", std::make_unique<GraphFilter<>>(std::vector<GraphId>{texGraph}, [](const Section&, const ContentPart& part, std::size_t i) {
                    return lower(stripped(part.getByInd(static_cast<long long>(i)).first)) == K::This;
                })));
                steps.push_back(named_("cross", objEdit({{texGraph.modObj, {reg(std::make_unique<RegRemap<>>(std::vector<std::pair<std::string, RegRemap<>::KeyRemapValue>>{
                    {K::This, RegRemap<>::KeyRemapValue(RemapList<std::string, std::string>{T.roleRegs.at(role)})}}))}}})));
            }
            if (!listGraphs.empty()) {
                const std::string listPrefix = "CommandList" + toModName + K::Remap + "Cross";
                Edit::PartEdit* toList = graphEdit(std::make_unique<GraphRename<>>([listPrefix](const std::string& name) {
                    return listPrefix + (StringTools::startsWith(name, K::TextureOverride) ? name.substr(K::TextureOverride.size())
                                         : StringTools::startsWith(name, K::CommandList) ? name.substr(K::CommandList.size()) : name);
                }));
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits;
                for (const GraphId& g : listGraphs) {
                    edits.push_back({g.modObj, {toList}});
                }
                steps.push_back(named_("cross", objEdit(edits)));
                const GraphInherit<>::Adder atBottom = [](GraphCopy<>::Graph&, const GraphInherit<>::KVPs& kvps, IniFile*, const ModType*, const std::string&) -> GraphInherit<>::AddEdit {
                    return std::shared_ptr<GraphInherit<>::GraphEdit>(std::make_shared<RegBottomAdd<>>(kvps));
                };
                for (const GraphId& g : listGraphs) {
                    steps.push_back(named_("cross", std::make_unique<GraphInherit<>>(slots.front(), g, K::Run, true, onlySection(into), atBottom)));
                }
            }

            // ---- 8a. her own Legs material table, per pass, after each drawn copy's first index
            if (!frozen.empty()) {
                std::vector<Edit::PartEdit*> adds;
                for (const Section* text : frozenText) {
                    adds.push_back(graphEdit(std::make_unique<RegIfTemplateAdd<>>(text, RegIfTemplateAdd<>::Position::AfterKey, K::MatchFirstIndex)));
                }
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits;
                for (const GraphId& s : slots) {
                    edits.push_back({s.modObj, adds});
                }
                steps.push_back(named_("frozen", objEdit(edits)));
                for (std::size_t n = 0; n < frozen.size(); ++n) {
                    std::unordered_map<std::string, FileDownloadCreate<>::File> files;
                    std::set<std::string> names;
                    for (const auto& [index, file] : frozen[n].perPass) {
                        FileDownloadCreate<>::File download;
                        download.keys = {{K::Type, "Buffer"}};
                        download.file = dl(file) + ".buf";
                        download.url = DownloadTools::url(T.downloads.at(0), T.downloads.at(1), frozenFolders[n], SOURCE, file, ".buf");
                        files[K::Resource + dl(file)] = std::move(download);
                        names.insert(K::Resource + dl(file));
                    }
                    auto* create = keep(f, std::make_unique<FileDownloadCreate<>>(graph("frozenDL" + std::to_string(n)), files, TemplateFixer::resEditConfig()));
                    std::vector<std::pair<GraphId, std::string>> regs;
                    for (const GraphId& s : slots) {
                        regs.emplace_back(s, frozen[n].reg);
                    }
                    steps.push_back(named_("frozen", collect(regs, "extra", create, [names](const std::string&, const std::string& value, const Collect::IterData&) {
                        return names.count(N::removeRefPrefix(value)) > 0;
                    })));
                }
            }

            // ---- 8b. her hair accessories
            if (!extras.empty()) {
                const std::string was = std::to_string(*count), raised = std::to_string(base);
                const std::string intoFirst = N::getRunOrderName(drawnFirst.front(), N::getRemapFixName(drawnFirst.front(), toModName));
                steps.push_back(named_("extras", objEdit({
                    {obj("blend"), preSkins},
                    {obj("position"), preSkins},
                    {obj("vertexlimit"), {reg(newVals({{"override_vertex_count", fromOld([was, raised](const std::string& old) { return stripped(old) == was ? raised : old; })}}))}},
                    {slots.front().modObj, {graphEdit(std::make_unique<RegIfTemplateAdd<>>(drawSection, RegIfTemplateAdd<>::Position::AfterKey, K::MatchFirstIndex))}}},
                    {{slots.front().modObj, onlySection(intoFirst)}})));
                for (const ExtraFile& file : extraFiles) {
                    std::unordered_map<std::string, FileDownloadCreate<>::File> files;
                    std::set<std::string> names;
                    for (const Placed& e : extras) {
                        FileDownloadCreate<>::File download;
                        download.keys = file.keys;
                        download.file = dl(e.extra.name + file.kind) + file.ext;
                        download.url = url(SOURCE, e.extra.name + (file.kind == "IB" ? "A" : file.kind), file.ext);
                        files[K::Resource + dl(e.extra.name + file.kind)] = std::move(download);
                        names.insert(K::Resource + dl(e.extra.name + file.kind));
                    }
                    auto* create = keep(f, std::make_unique<FileDownloadCreate<>>(graph("extraDL" + file.kind), files, TemplateFixer::resEditConfig()));
                    std::vector<std::pair<GraphId, std::string>> regs;
                    for (const GraphId& g : file.graphs) {
                        regs.emplace_back(g, file.reg);
                    }
                    steps.push_back(named_("extras", collect(regs, "extra", create, [names](const std::string&, const std::string& value, const Collect::IterData&) {
                        return names.count(N::removeRefPrefix(value)) > 0;
                    })));
                }
                FileAddCreate<>::File padFile;
                padFile.keys = {{K::Type, "Buffer"}, {K::Stride, "20"}};
                padFile.file = dl("AccessoryTexcoord") + ".buf";
                padFile.bytes = std::vector<std::uint8_t>(static_cast<std::size_t>(*count) * 20, 0);
                for (const Placed& e : extras) {
                    padFile.appendFiles.push_back(dl(e.extra.name + "Texcoord") + ".buf");
                }
                auto* add = keep(f, std::make_unique<FileAddCreate<>>(graph("extraPad"), std::unordered_map<std::string, FileAddCreate<>::File>{{pad, std::move(padFile)}},
                                                                      TemplateFixer::resEditConfig()));
                steps.push_back(named_("extras", collect({{slots.front(), K::Vb1}}, "extra", add, [pad](const std::string&, const std::string& value, const Collect::IterData&) {
                    return N::removeRefPrefix(value) == pad;
                })));
                auto bakCreate = std::make_unique<GraphCreate<>>(graph("extraBak"), nullptr);
                bakCreate->plainSections = [bak]() { return GraphCreate<>::PlainSections{{bak, {}}}; };
                steps.push_back(named_("extras", std::move(bakCreate)));
            }

            // ---- 8c. her game textures, after each drawn copy's first index (so before her hair accessories too)
            if (!gameTextures.empty()) {
                std::vector<Edit::PartEdit*> adds;
                for (const Section* text : gameTextureText) {
                    adds.push_back(graphEdit(std::make_unique<RegIfTemplateAdd<>>(text, RegIfTemplateAdd<>::Position::AfterKey, K::MatchFirstIndex)));
                }
                std::vector<std::pair<ModObj, std::vector<Edit::PartEdit*>>> edits;
                for (const GraphId& s : slots) {
                    edits.push_back({s.modObj, adds});
                }
                steps.push_back(named_("gameTextures", objEdit(edits)));
                std::unordered_map<std::string, FileDownloadCreate<>::File> files;
                std::set<std::string> names;
                std::vector<std::pair<GraphId, std::string>> regs;
                for (const GameTexture& g : gameTextures) {
                    const std::string Role = roleNames().at(g.role);
                    FileDownloadCreate<>::File download;
                    download.file = dl(Role) + ".dds";
                    download.url = url(SOURCE, Role, ".dds");
                    files[K::Resource + dl(Role)] = std::move(download);
                    names.insert(K::Resource + dl(Role));
                    for (const GraphId& s : slots) {
                        regs.emplace_back(s, g.reg);
                    }
                }
                auto* create = keep(f, std::make_unique<FileDownloadCreate<>>(graph("gameTexturesDL"), files, TemplateFixer::resEditConfig()));
                steps.push_back(named_("gameTextures", collect(regs, "extra", create, [names](const std::string&, const std::string& value, const Collect::IterData&) {
                    return names.count(N::removeRefPrefix(value)) > 0;
                })));
            }

            // ---- 8d. the pass filters
            if (owner == c && (!frozen.empty() || !extras.empty())) {
                auto create = std::make_unique<GraphCreate<>>(graph("passFilters"), nullptr);
                create->z3 = z3;
                create->sectionsOf = [passFilters](std::size_t group) { return group == 0 ? passFilters : std::vector<Section*>{}; };
                steps.push_back(named_("passFilters", std::move(create)));
            }

            fixer->setList(std::vector<TemplateFixer::GroupEdit*>(steps.begin(), steps.end()));
            return fixer;
        };
    }
}
