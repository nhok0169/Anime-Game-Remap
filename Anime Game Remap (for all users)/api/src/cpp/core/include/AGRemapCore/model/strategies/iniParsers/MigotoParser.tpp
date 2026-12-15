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

#ifndef AGRemapCore_MigotoParser_TPP
#define AGRemapCore_MigotoParser_TPP

#include <algorithm>
#include <stdexcept>
#include <type_traits>

#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCreate.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphRemove.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResRegCollect.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseRows.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/TextTools.h"

#include "MigotoParser.h"


namespace AGRemapCore {
    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ParserConfig MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::defaultConfig() {
        ParserConfig result{};
        result.classifier = Classifier::defaultConfig();

        // Only a K/V that a .ini keyword or section name can literally be spelled as gets real
        // defaults -- see GIMISectionClassifier::defaultConfig's own note.
        if constexpr (std::is_constructible_v<K, const std::string&> && std::is_constructible_v<V, const std::string&>) {
            result.runConfig = IfTemplateRunConfig<K, V>{
                K(IniKeywords::Run),
                [](const V& val) { return std::string(val); },
                [](const std::string& name) { return V(name); }
            };
            result.valOfSectionName = [](const std::string& name) { return V(name); };
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::MigotoParser(Context* ctx, std::vector<ModObj> modObjs, std::vector<ObjTargetFunc> objTargetFuncs,
                                                     Downloads downloads, std::vector<GroupEdit*> commandEdits, bool makeGlobalGraph, bool disjointModObjs,
                                                     bool trackKeys, std::optional<std::unordered_set<K, KeyHash, KeyEqual>> keysToTrack,
                                                     ParserConfig config):
        Base(),
        objTargetFuncs(std::move(objTargetFuncs)), downloads(std::move(downloads)), commandEdits(std::move(commandEdits)), makeGlobalGraph(makeGlobalGraph),
        disjointModObjs(disjointModObjs), trackKeys(trackKeys), keysToTrack(std::move(keysToTrack)),
        ctx_(ctx), globalGraph_(nullptr), downloadsAdded_(false), config_(std::move(config)) {
        setModObjs(std::move(modObjs));
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::Context* MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ctx() const {
        return ctx_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::setCtx(Context* ctx) {
        ctx_ = ctx;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    const std::vector<typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ModObj>& MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::modObjs() const {
        return modObjs_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::setModObjs(std::vector<ModObj> newModObjs) {
        modObjs_.clear();
        std::unordered_map<ModObj, bool, ModObjHash> seen;

        for (ModObj& modObj : newModObjs) {
            if (seen.emplace(modObj, true).second) {
                modObjs_.push_back(std::move(modObj));
            }
        }

        refreshComponents();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::refreshComponents() {
        components_.clear();
        std::unordered_set<std::string> seen;

        for (const ModObj& modObj : modObjs_) {
            if (seen.insert(modObj.first).second) {
                components_.push_back(modObj.first);
            }
        }

        // The cached name classifier was built for a different set of mod objects, so it no longer
        // answers the question this parser is going to ask it.
        nameClassifier_.reset();
        nameClassifierModObjs_.clear();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    const std::vector<std::string>& MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::components() const {
        return components_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    std::vector<std::pair<typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ModObj, typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::Graph*>>
    MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::commandGraphs() const {
        std::vector<GraphMapEntry> result;
        if (ctx_ == nullptr) {
            return result;
        }

        typename Context::GraphGroups& groups = ctx_->graphGroups();
        if (groups.size() == 0) {
            return result;
        }

        for (const ModObj& modObj : groups.modObjs(0)) {
            result.emplace_back(modObj, groups.getGraph(0, modObj));
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::Graph* MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::getCommandGraph(const ModObj& modObj) const {
        if (ctx_ == nullptr || ctx_->graphGroups().size() == 0) {
            return nullptr;
        }

        return ctx_->graphGroups().getGraph(0, modObj);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    const typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ResourceGraphs& MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::downloadResourceGraphs() const {
        return downloadResourceGraphs_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    const tsl::ordered_map<typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ModObj, std::vector<std::string>, typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ModObjHash>&
    MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::sectionTargets() const {
        return sectionTargets_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::Graph* MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::globalGraph() const {
        return globalGraph_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::setGlobalGraph(Graph* newGlobalGraph) {
        globalGraph_ = newGlobalGraph;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    std::string MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::resourceNamed(const std::string& value) const {
        const std::string name = IniNamingTools::removeRefPrefix(std::string(StringTools::strip(value)));
        const auto declared = declaredResources_.find(StringTools::toLower(name));
        return declared == declaredResources_.end() ? std::string() : declared->second;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::readDeclaredResources() {
        declaredResources_.clear();
        if (ctx_ == nullptr) {
            return;
        }
        for (const std::string& name : ctx_->sectionNames()) {
            if (StringTools::startsWith(StringTools::toLower(name), "resource")) {
                declaredResources_.emplace(StringTools::toLower(name), name);
            }
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    const typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ParserConfig& MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::config() const {
        return config_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::removeAddedIfTemplates() {
        if (ctx_ != nullptr) {
            for (const std::string& sectionName : addedIfTemplateNames) {
                ctx_->removeSection(sectionName);
            }
        }

        addedIfTemplateNames.clear();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::clear() {
        Base::clear();

        if (ctx_ != nullptr && ctx_->graphGroups().size() > 0) {
            typename Context::GraphGroups& groups = ctx_->graphGroups();
            for (const ModObj& modObj : groups.modObjs(0)) {
                groups.removeGraph(0, modObj);
            }
        }

        downloadResourceGraphs_.clear();
        createdDownloadResources_.clear();
        removeAddedIfTemplates();
        globalGraph_ = nullptr;
        linkedGraphs_.reset();
        defaultClassifier_.reset();
        downloadsAdded_ = false;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::Graph* MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::buildGlobalGraph() {
        return ctx_->graphGroups().createGraph(ctx_->sectionIfTemplates(), ctx_->sectionNames(), false, ctx_->z3Ctx());
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::NameClassifier& MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::nameClassifier(const std::vector<ModObj>& modObjs) {
        if (nameClassifier_ != nullptr && nameClassifierModObjs_ == modObjs) {
            return *nameClassifier_;
        }

        std::unordered_map<std::string, std::optional<ModObj>> data;
        for (const ModObj& modObj : modObjs) {
            data[StringTools::toLower(modObj.first + modObj.second)] = modObj;
        }

        // std::nullopt marks the "this section was written by us" keyword -- see NameClassifier.
        data[StringTools::toLower(IniKeywords::Remap)] = std::nullopt;

        nameClassifier_ = std::make_unique<NameClassifier>(data);
        nameClassifierModObjs_ = modObjs;
        return *nameClassifier_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    std::vector<typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ModObj> MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::classifyByTextureOverrideName(
            MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>& parser, const std::string& sectionName, bool disjoint,
            const std::vector<ModObj>* modObjs, bool fromRoots) {
        std::vector<ModObj> result;

        if (fromRoots && parser.globalGraph() == nullptr) {
            parser.setGlobalGraph(parser.buildGlobalGraph());
        }

        const std::vector<ModObj>& targetModObjs = (modObjs == nullptr) ? parser.modObjs() : *modObjs;
        NameClassifier& classifier = parser.nameClassifier(targetModObjs);

        static const std::string textureOverrideKey = StringTools::toLower(IniKeywords::TextureOverride);
        static const std::string remapKey = StringTools::toLower(IniKeywords::Remap);

        std::string cleanedSectionName = StringTools::toLower(StringTools::strip(sectionName));
        if (cleanedSectionName.rfind(textureOverrideKey, 0) != 0) {
            return result;
        }

        cleanedSectionName = cleanedSectionName.substr(textureOverrideKey.size());
        std::unordered_map<std::string, const std::optional<ModObj>*> found = classifier.getAll(cleanedSectionName);

        if (found.empty() || found.count(remapKey) != 0) {
            return result;
        }

        // Only keywords the name actually *ends* with classify it. The pure-Python original picks
        // between several such keywords by whatever order its Aho-Corasick implementation happened
        // to report them in; this sorts longest-first (then lexicographically) so that "the most
        // specific mod object wins" deterministically instead.
        std::vector<std::string> matched;
        for (const auto& entry : found) {
            if (StringTools::endsWith(cleanedSectionName, entry.first)) {
                matched.push_back(entry.first);
            }
        }

        std::sort(matched.begin(), matched.end(), [](const std::string& left, const std::string& right) {
            if (left.size() != right.size()) {
                return left.size() > right.size();
            }
            return left < right;
        });

        for (const std::string& keyword : matched) {
            const std::optional<ModObj>* modObj = found.at(keyword);
            if (modObj == nullptr || !modObj->has_value()) {
                continue;
            }

            result.push_back(**modObj);

            if (disjoint) {
                break;
            }
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    std::vector<typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::ObjTargetFunc> MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::resolveObjTargetFuncs(bool byKVPs) {
        if (!objTargetFuncs.empty()) {
            return objTargetFuncs;
        }

        if (byKVPs && ctx_ != nullptr && ctx_->hasModType()) {
            // Built fresh here (and kept alive as a member) rather than handed to the caller by
            // value: GIMISectionClassifier is stateful, and the pure-Python original likewise
            // rebuilds it per call.
            defaultClassifier_ = Classifier::buildDefaultClassifierFromIni(*ctx_, config_.classifier);

            Classifier* classifier = defaultClassifier_.get();
            return {[classifier](MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>&, const std::string& sectionName, Section* section,
                                  bool, ContentPart*, const Colouring* colouring) {
                if (colouring == nullptr) {
                    return std::vector<ModObj>();
                }
                return classifier->classify(sectionName, section, *colouring);
            }};
        }

        return {[](MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>& parser, const std::string& sectionName, Section*, bool disjoint,
                    ContentPart*, const Colouring*) {
            return classifyByTextureOverrideName(parser, sectionName, disjoint, &parser.modObjs(), true);
        }};
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::getSectionTargetsBySectionNames(tsl::ordered_map<ModObj, std::vector<std::string>, ModObjHash>& result) {
        std::vector<ObjTargetFunc> funcs = resolveObjTargetFuncs(false);

        for (const std::string& sectionName : ctx_->sectionNames()) {
            Section* section = ctx_->getSection(sectionName);
            std::vector<ModObj> sectionResult;
            std::unordered_map<ModObj, bool, ModObjHash> seen;

            for (const ObjTargetFunc& func : funcs) {
                if (!func) {
                    continue;
                }

                for (ModObj& modObj : func(*this, sectionName, section, disjointModObjs, nullptr, nullptr)) {
                    if (seen.emplace(modObj, true).second) {
                        sectionResult.push_back(std::move(modObj));
                    }
                }

                if (!sectionResult.empty() && disjointModObjs) {
                    sectionResult.resize(1);
                    break;
                }
            }

            for (const ModObj& modObj : sectionResult) {
                // A mod object nothing asked for is dropped rather than added. The pure-Python
                // original raises KeyError here instead (its result dict is pre-seeded from
                // modObjs and never grown), which no caller could usefully catch -- and
                // parseCommands only ever looks up modObjs anyway, so an extra entry would be
                // dead either way.
                auto found = result.find(modObj);
                if (found != result.end()) {
                    result[modObj].push_back(sectionName);
                }
            }
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::getSectionTargetsByKVPs(tsl::ordered_map<ModObj, std::vector<std::string>, ModObjHash>& result) {
        std::vector<ObjTargetFunc> funcs = resolveObjTargetFuncs(true);
        if (globalGraph_ == nullptr) {
            return;
        }

        classifyByKVPs(*globalGraph_, funcs, result);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::classifyByKVPs(Graph& graph, const std::vector<ObjTargetFunc>& funcs,
                                                                          tsl::ordered_map<ModObj, std::vector<std::string>, ModObjHash>& result) {
        tsl::ordered_map<std::string, std::vector<ModObj>> sectionResults;
        tsl::ordered_map<std::string, std::unordered_map<ModObj, bool, ModObjHash>> seen;

        auto walk = graph.iterByContentPart(1, trackKeys, keysToTrack);
        while (walk.next()) {
            typename Graph::IterData& iterData = walk.value();
            const std::string& sectionName = iterData.sectionName;

            if (sectionResults.find(sectionName) == sectionResults.end()) {
                sectionResults[sectionName] = {};
                seen[sectionName] = {};
            }

            for (const ObjTargetFunc& func : funcs) {
                if (!func) {
                    continue;
                }

                for (ModObj& modObj : func(*this, sectionName, iterData.section, disjointModObjs, iterData.part, iterData.colouring)) {
                    if (seen[sectionName].emplace(modObj, true).second) {
                        sectionResults[sectionName].push_back(std::move(modObj));
                    }
                }
            }
        }

        for (const auto& entry : sectionResults) {
            for (const ModObj& modObj : entry.second) {
                // Same "drop what nothing asked for" note as getSectionTargetsBySectionNames.
                auto found = result.find(modObj);
                if (found != result.end()) {
                    result[modObj].push_back(entry.first);
                }
            }
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::GroupEdit::LinkedGraphs
    MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::linkedGraphsOf(const ModObj& modObj) {
        if (!linkedGraphs_.has_value()) {
            linkedGraphs_.emplace();
            if (ctx_ != nullptr) {
                std::vector<ObjTargetFunc> funcs = resolveObjTargetFuncs(true);
                for (const auto& linked : ctx_->linkedInis()) {
                    Graph* global = ctx_->graphGroups().createGraph(linked.sections, linked.names, false, ctx_->z3Ctx());
                    if (global == nullptr) {
                        continue;
                    }

                    tsl::ordered_map<ModObj, std::vector<std::string>, ModObjHash> targets;
                    for (const ModObj& obj : modObjs_) {
                        targets[obj] = {};
                    }
                    classifyByKVPs(*global, funcs, targets);

                    for (const auto& target : targets) {
                        if (target.second.empty()) {
                            continue;
                        }

                        Graph* objGraph = ctx_->graphGroups().createGraph(linked.sections, target.second, false, ctx_->z3Ctx());
                        if (objGraph != nullptr) {
                            (*linkedGraphs_)[target.first].push_back({linked.file, objGraph});
                        }
                    }
                }
            }
        }

        auto found = linkedGraphs_->find(modObj);
        return found == linkedGraphs_->end() ? typename GroupEdit::LinkedGraphs{} : found->second;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::getSectionTargets() {
        if (ctx_ == nullptr) {
            return;
        }

        if (makeGlobalGraph) {
            globalGraph_ = buildGlobalGraph();
        }

        sectionTargets_.clear();

        tsl::ordered_map<ModObj, std::vector<std::string>, ModObjHash> result;
        for (const ModObj& modObj : modObjs_) {
            result[modObj] = {};
        }

        if (!trackKeys || !makeGlobalGraph) {
            getSectionTargetsBySectionNames(result);
        } else {
            getSectionTargetsByKVPs(result);
        }

        sectionTargets_ = std::move(result);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::parseCommands() {
        if (ctx_ == nullptr) {
            return;
        }

        typename Context::GraphGroups& groups = ctx_->graphGroups();
        if (groups.size() == 0) {
            groups.insertGroup(0);
        }

        for (const ModObj& modObj : modObjs_) {
            auto found = sectionTargets_.find(modObj);
            if (found == sectionTargets_.end()) {
                continue;
            }

            Graph* commandGraph = groups.createGraph(ctx_->sectionIfTemplates(), found->second, false, ctx_->z3Ctx());
            groups.addGraph(0, modObj, commandGraph);
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::setDrawKey(std::optional<K> key) {
        config_.drawKey = std::move(key);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::setDownloadAltRegs(const ModObj& modObj, const K& reg, std::vector<K> altRegs) {
        config_.downloadAltRegs[modObj][reg] = std::move(altRegs);
    }


    // Whether 'section' issues its first draw BEFORE it binds 'reg' -- a linear walk of the
    // section's own parts, which is what a mod of this shape writes. Always false without a
    // ParserConfig::drawKey, which is every caller but the component parser.
    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    bool MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::drawsBeforeBound(Section* section, const K& reg) const {
        if (section == nullptr || !config_.drawKey.has_value()) {
            return false;
        }

        for (const auto& part : section->parts()) {
            auto* contentPart = dynamic_cast<ContentPart*>(part.get());
            if (contentPart == nullptr) {
                continue;
            }

            // WITHIN the part too: a section that draws and then binds writes both in one part,
            // there being no conditional between them to split it.
            const auto bindings = contentPart->getValsWithInds(reg);
            const auto draws = contentPart->getValsWithInds(*config_.drawKey);

            if (!draws.empty() && (bindings.empty() || draws.front().first < bindings.front().first)) {
                return true;
            }

            if (!bindings.empty()) {
                return false;
            }
        }

        return false;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::DownloadNeeds MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::getDownloads() {
        DownloadNeeds result;
        std::set<ContentPart*> visitedParts;

        if (ctx_ == nullptr) {
            return result;
        }

        for (const auto& modObjEntry : downloads) {
            const ModObj& modObj = modObjEntry.first;
            Graph* commandGraph = getCommandGraph(modObj);
            if (commandGraph == nullptr) {
                continue;
            }

            for (const auto& regEntry : modObjEntry.second) {
                const K& reg = regEntry.first;
                DownloadData* download = regEntry.second;
                if (download == nullptr) {
                    continue;
                }

                DownloadTargets targets;
                targets.refToSection = download->refToSection();

                // 'needed' is deliberately NOT "targets ended up non-empty".
                //
                // The visitedParts dedup below stops one part being handed the same KVP twice when
                // several registers share a download, so the second register's 'targets.parts' is
                // legitimately empty even though that register is genuinely missing its file --
                // and it still needs its resource graph (testSharedDownload pins this). So the
                // question is "is this register missing ANYWHERE", asked before the dedup.
                bool needed = false;

                if (!targets.refToSection) {
                    for (const auto& sectionEntry : commandGraph->getKeyMissingParts(reg)) {
                        for (ContentPart* part : sectionEntry.second) {
                            needed = true;
                            if (visitedParts.insert(part).second) {
                                targets.parts.insert(part);
                            }
                        }
                    }
                } else if (ctx_->downloadMode() != DownloadMode::Always) {
                    // The registers that satisfy this download as well -- see ParserConfig::downloadAltRegs.
                    std::vector<std::pair<K, std::unordered_map<std::string, bool>>> altCoverage;
                    auto altObj = config_.downloadAltRegs.find(modObj);
                    if (altObj != config_.downloadAltRegs.end()) {
                        auto altRegs = altObj->second.find(reg);
                        if (altRegs != altObj->second.end()) {
                            for (const K& alt : altRegs->second) {
                                altCoverage.emplace_back(alt, commandGraph->rootsAreFullyCovered(alt));
                            }
                        }
                    }

                    for (const auto& coverEntry : commandGraph->rootsAreFullyCovered(reg)) {
                        Section* section = commandGraph->getSection(coverEntry.first);

                        // ORDERED, when the caller says which KVP draws -- see ParserConfig::drawKey.
                        bool covered = coverEntry.second && !drawsBeforeBound(section, reg);
                        for (const auto& [alt, coverage] : altCoverage) {
                            if (covered) {
                                break;
                            }
                            auto altEntry = coverage.find(coverEntry.first);
                            covered = altEntry != coverage.end() && altEntry->second && !drawsBeforeBound(section, alt);
                        }

                        if (!covered) {
                            needed = true;
                            targets.sections.insert(section);
                        }
                    }
                } else {
                    for (Section* section : commandGraph->getRootSections()) {
                        needed = true;
                        targets.sections.insert(section);
                    }
                }

                // A register the mod already has needs nothing, and recording it anyway made
                // addDownloads build a '[Resource<Mod><Name>RemapDL]' section naming a file that is
                // never downloaded -- six of them on an Amber mod that was missing nothing. This
                // method's own contract is "the registers whose file the mod is MISSING".
                if (!needed) {
                    continue;
                }

                result[modObj][reg] = std::move(targets);
            }
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    std::string MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::createDownloadResource(const std::string& modTypeName, const ModObj& modObj, const K& reg,
                                                                            DownloadData& downloadData, const std::string& iniFolder) {
        std::string resourceSectionName = IniNamingTools::getRemapDLResourceName(
            TextTools::capitalize(modTypeName) + TextTools::capitalize(downloadData.name()));

        auto& objGraphs = downloadResourceGraphs_[modObj];
        auto foundGraph = objGraphs.find(reg);
        Graph* resourceGraph = nullptr;

        if (foundGraph == objGraphs.end()) {
            resourceGraph = ctx_->graphGroups().createGraph({}, {}, false, nullptr);
            objGraphs[reg] = resourceGraph;
        } else {
            resourceGraph = foundGraph->second;
        }

        if (resourceGraph->sections().find(resourceSectionName) != resourceGraph->sections().end()) {
            return resourceSectionName;
        }

        Section* downloadSection = nullptr;

        if (createdDownloadResources_.count(resourceSectionName) != 0) {
            // Already built, for some earlier register or mod object -- reuse that one `section`_
            // rather than building (and downloading) a second copy of it. See this method's own
            // note on why the `section`_ name is the identity here.
            downloadSection = ctx_->getSection(resourceSectionName);
        } else {
            downloadSection = ctx_->addSection(resourceSectionName, downloadData.createResSection(resourceSectionName));
            createdDownloadResources_.insert(resourceSectionName);
            if (std::unique_ptr<IniResource> download = downloadData.createFileDownload(iniFolder)) {
                ctx_->addFileDownload(std::move(download));
            }
        }

        if (downloadSection == nullptr) {
            return resourceSectionName;
        }

        std::unordered_map<std::string, Section*> sections = resourceGraph->sections();
        sections[resourceSectionName] = downloadSection;

        std::vector<std::string> targets = resourceGraph->targetSectionNames();
        targets.push_back(resourceSectionName);

        // The pure-Python original assigns into 'resourceGraph.sections'/'targetSectionNames'
        // directly and defers the rebuild to the end of addDownloads. Both of those are read-only
        // views over the C++ graph, so a rebuild here is what actually lands the new section --
        // and it is what makes this work at all (writing through those views is silently discarded
        // in the pure-Python original, which is why its own download resources never appear).
        resourceGraph->build(std::move(sections), std::move(targets));

        return resourceSectionName;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::addDownloads(const DownloadNeeds& partsNeedDownload) {
        if (ctx_ == nullptr) {
            return;
        }

        std::string modTypeName = ctx_->modTypeName();
        std::string iniFolder = ctx_->iniFolder();

        for (const auto& modObjEntry : partsNeedDownload) {
            const ModObj& modObj = modObjEntry.first;

            auto objDownloads = downloads.find(modObj);
            if (objDownloads == downloads.end() || getCommandGraph(modObj) == nullptr) {
                continue;
            }

            for (const auto& regEntry : modObjEntry.second) {
                const K& reg = regEntry.first;
                auto foundDownload = objDownloads->second.find(reg);
                if (foundDownload == objDownloads->second.end() || foundDownload->second == nullptr) {
                    continue;
                }

                // Every entry that reaches here is a register the mod really is missing --
                // getDownloads no longer records one for a register that is present, so the
                // resource section below is only ever built for a file that will be downloaded.
                //
                // An entry with an EMPTY parts set is still normal and still gets its resource: it
                // means another register already claimed those parts (see getDownloads' visitedParts
                // dedup, which stops one part being given the same KVP twice). That register's
                // resource graph must still be registered, which is what testSharedDownload pins.
                DownloadData& downloadData = *foundDownload->second;
                std::string resourceSectionName = createDownloadResource(modTypeName, modObj, reg, downloadData, iniFolder);
                V resourceSectionVal = config_.valOfSectionName(resourceSectionName);

                const DownloadTargets& needDownloadData = regEntry.second;

                if (!downloadData.refToSection()) {
                    for (ContentPart* part : needDownloadData.parts) {
                        downloadData.addToPart(*part, reg, resourceSectionVal);
                    }
                    continue;
                }

                for (Section* section : needDownloadData.sections) {
                    downloadData.addToSection(*section, reg, resourceSectionVal);
                }
            }
        }

        // add in the downloads for mod objects whose command graph turned out to be empty
        std::unordered_map<ModObj, bool, ModObjHash> commandGraphWasEmpty;

        for (const auto& modObjEntry : downloads) {
            const ModObj& modObj = modObjEntry.first;

            for (const auto& regEntry : modObjEntry.second) {
                const K& reg = regEntry.first;
                DownloadData* downloadPtr = regEntry.second;
                Graph* commandGraph = getCommandGraph(modObj);

                if (commandGraph == nullptr || downloadPtr == nullptr) {
                    continue;
                }

                DownloadData& downloadData = *downloadPtr;
                bool graphWasEmpty = false;
                bool graphIsEmpty = false;

                auto wasEmpty = commandGraphWasEmpty.find(modObj);
                if (wasEmpty == commandGraphWasEmpty.end()) {
                    graphWasEmpty = commandGraph->isEmpty();
                    commandGraphWasEmpty[modObj] = graphWasEmpty;
                    graphIsEmpty = graphWasEmpty;
                } else {
                    graphWasEmpty = wasEmpty->second;
                    graphIsEmpty = commandGraph->isEmpty();
                }

                if (!graphWasEmpty) {
                    continue;
                }

                // NOTHING TO MATCH, NOTHING INVENTED (2026-10-08). A parser that can say what
                // identifies an object, and says "nothing" for this one, has no hash to put on the
                // section below: CherryHuTao and seven other skins have no face row in HashData, so
                // every mod of theirs without a face section got
                // `[TextureOverride<Mod>Face<Target>RemapFix] ps-t1 = ...FaceDiffuseRemapDL` and no
                // hash -- "missing hash= or valid match options" in 3DMigoto's log, and a download
                // fetched for a section the game never runs. Left out instead, with its download.
                // Asked before the resource is created, so no resource section is left behind.
                if (graphIsEmpty && objIdentityKVPs && objIdentityKVPs(modObj).empty()) {
                    continue;
                }

                std::string commandSectionName = IniNamingTools::getTextureOverrideRemapFix(modObj.first, modObj.second, modTypeName);
                std::string resourceSectionName = createDownloadResource(modTypeName, modObj, reg, downloadData, iniFolder);
                V resourceSectionVal = config_.valOfSectionName(resourceSectionName);

                if (graphIsEmpty) {
                    // SEEDED WITH THE ASSETS THAT IDENTIFY THIS OBJECT, not created empty.
                    //
                    // This section exists only because the mod does not have the object at all, so
                    // there is nothing to copy a 'hash' from -- and without one the TextureOverride
                    // matches no draw call, leaving the downloaded texture bound to a section the
                    // game never runs. A drawn object needs the 'match_first_index' as well: head,
                    // body and dress all share the one 'ib' hash and are told apart by nothing else.
                    //
                    // The SOURCE mod's values, deliberately. A remapped section normally carries the
                    // source's assets and lets the fixer's RegAssetRemap rewrite them to the target's
                    // -- that edit REPLACES a value rather than adding one, so seeding the source's is
                    // what puts this section on the same path as every real one.
                    Section* commandIfTemplate = ctx_->addSection(commandSectionName,
                        std::make_unique<Section>(std::vector<std::unique_ptr<IfTemplatePart>>{}, config_.runConfig, commandSectionName));

                    commandGraph->build(std::unordered_map<std::string, Section*>{{commandSectionName, commandIfTemplate}},
                                         std::vector<std::string>{commandSectionName});

                    downloadData.addToSection(*commandIfTemplate, reg, resourceSectionVal);

                    // AFTER the first register, and to the FRONT -- which is the only order that puts
                    // these at the top of the section. addToSection prepends (addKVPToFront) while the
                    // later registers of the same object append (addToPart -> addKVP), so seeding
                    // before it would leave the hash buried under the first register, which is what
                    // the first version of this did.
                    if (objIdentityKVPs) {
                        std::vector<std::pair<K, V>> identity = objIdentityKVPs(modObj);
                        if (!identity.empty()) {
                            commandIfTemplate->addKVPsToFront(identity);
                        }
                    }

                    continue;
                }

                Section* commandIfTemplate = ctx_->getSection(commandSectionName);
                if (commandIfTemplate == nullptr) {
                    continue;
                }

                if (!downloadData.refToSection()) {
                    auto* part = dynamic_cast<ContentPart*>(commandIfTemplate->parts().empty() ? nullptr : commandIfTemplate->parts()[0].get());
                    if (part != nullptr) {
                        downloadData.addToPart(*part, reg, resourceSectionVal);
                    }
                } else {
                    downloadData.addToSection(*commandIfTemplate, reg, resourceSectionVal);
                }
            }
        }

        // build the resource graphs
        for (const auto& modObjEntry : downloadResourceGraphs_) {
            for (const auto& regEntry : modObjEntry.second) {
                if (regEntry.second != nullptr) {
                    regEntry.second->build();
                }
            }
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::setupDownloads() {
        if (ctx_ == nullptr) {
            return;
        }

        if (ctx_->downloadMode() == DownloadMode::Disabled && !downloadsAdded_) {
            downloadsAdded_ = true;
            return;
        }

        if (downloadsAdded_) {
            return;
        }

        if (ctx_->downloadMode() == DownloadMode::Always) {
            for (const GraphMapEntry& entry : commandGraphs()) {
                if (entry.second != nullptr) {
                    entry.second->normalize();
                }
            }
        }

        downloadsAdded_ = true;
        addDownloads(getDownloads());
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::editCommands() {
        if (ctx_ == nullptr) {
            return;
        }

        // 'modType' is nullptr rather than the mod type the .ini file was classified as: there is
        // nothing castable to an AGRemapCore::ModType from a still-pure-Python one, the same
        // situation every graphGroupEdits/ caller is in. The pybind11 layer overrides this method
        // and passes the real Python objects instead.
        runCommandEdits();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::fileResult(const BaseIniPartEdit& edit, IniParseData& data) {
        if (const auto* result = dynamic_cast<const IParseResult*>(&edit)) {
            result->fileInto(data);
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    void MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::runCommandEdits() {
        if (ctx_ == nullptr || commandEdits.empty()) {
            return;
        }

        const auto run = [this, edits = commandEdits](IniParseData& data) {
            readDeclaredResources();
            for (GroupEdit* edit : edits) {
                if (edit != nullptr && ctx_ != nullptr) {
                    edit->runVariables = &data.variables();
                    edit->linkedGraphs = [this](const ModObj& modObj) { return linkedGraphsOf(modObj); };
                    if (!edit->whenOpen()) {
                        continue;
                    }
                    edit->editFromIni(ctx_->graphGroups(), this->iniFile_, nullptr, ctx_->modTypeName());
                    fileResult(*edit, data);
                }
            }
        };

        // deferred: run where the graphs stand when the data is first asked for -- the context is this
        // parser's own, and outlives the data it owns
        if (deferCommandEdits) {
            this->parseData().defer(run);
        } else {
            run(this->parseData());
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    std::vector<typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::GraphGroup>
    MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::collectParseResult() const {
        std::vector<GraphGroup> result;
        GraphGroup group;

        for (const GraphMapEntry& entry : commandGraphs()) {
            if (entry.second != nullptr) {
                group.addGraph(entry.first, entry.second->deepcopy());
            }
        }

        for (const auto& modObjEntry : downloadResourceGraphs_) {
            auto objDownloads = downloads.find(modObjEntry.first);
            if (objDownloads == downloads.end()) {
                continue;
            }

            for (const auto& regEntry : modObjEntry.second) {
                auto foundDownload = objDownloads->second.find(regEntry.first);
                if (foundDownload == objDownloads->second.end() || foundDownload->second == nullptr
                        || regEntry.second == nullptr) {
                    continue;
                }

                // Keyed by the download's own name rather than the register's: one download
                // resource can be referenced from several registers, and the group should hold it
                // once. Matches what MigotoFixer builds by hand today.
                ModObj modObj(IniGraphModObjKeywords::Download, foundDownload->second->name());
                if (group.getGraph(modObj) != nullptr) {
                    continue;
                }

                group.addGraph(std::move(modObj), regEntry.second->deepcopy());
            }
        }

        result.push_back(std::move(group));
        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual, typename ParserBase>
    std::vector<typename MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::GraphGroup> MigotoParser<K, V, KeyHash, KeyEqual, ParserBase>::parse() {
        // A parser is built for exactly one mod type (see IniFile::getParser), so naming it here
        // is what tells a reader which of a multi-type .ini file's passes is running.
        const std::string modTypeName = (ctx_ == nullptr) ? "" : ctx_->modTypeName();
        if (ctx_ != nullptr && !modTypeName.empty()) {
            ctx_->log("Parsing the .ini file for " + modTypeName);
        }

        getSectionTargets();
        parseCommands();
        setupDownloads();
        editCommands();

        return collectParseResult();
    }
}

#endif
