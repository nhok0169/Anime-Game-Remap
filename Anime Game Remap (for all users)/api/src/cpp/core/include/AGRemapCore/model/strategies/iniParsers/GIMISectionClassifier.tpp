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

#ifndef AGRemapCore_GIMISectionClassifier_TPP
#define AGRemapCore_GIMISectionClassifier_TPP

#include <type_traits>

#include "AGRemapCore/tools/StringTools.h"
#include "GIMISectionClassifier.h"


namespace AGRemapCore {
    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::ClassifierConfig GIMISectionClassifier<K, V, KeyHash, KeyEqual>::defaultConfig() {
        ClassifierConfig result{};

        // Only a K that a .ini keyword can literally be spelled as gets real defaults. Every other
        // instantiation (notably the pybind11 layer's py::object) has to supply its own config --
        // there is nothing sensible to build here without knowing how to make a K out of a string.
        if constexpr (std::is_constructible_v<K, const std::string&>) {
            result.hashKey = K(IniKeywords::Hash);
            result.matchFirstIndexKey = K(IniKeywords::MatchFirstIndex);
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    GIMISectionClassifier<K, V, KeyHash, KeyEqual>::GIMISectionClassifier(
            std::unordered_map<K, ModObj, KeyHash, KeyEqual> hashKeyOnlyToModObj, Assets* hashes,
            std::unordered_map<K, IndexModObjs, KeyHash, KeyEqual> indexKeyToModObj, Assets* indices,
            std::optional<Version> version, ClassifierConfig config,
            std::vector<std::pair<K, std::unordered_map<K, ModObj, KeyHash, KeyEqual>>> modTypeHashKeyToModObj,
            std::unordered_map<ModObj, std::map<V, ModObj>, ModObjHash> literalIndexToModObj):
        hashKeyOnlyToModObj(std::move(hashKeyOnlyToModObj)), indexKeyToModObj(std::move(indexKeyToModObj)),
        modTypeHashKeyToModObj(std::move(modTypeHashKeyToModObj)), literalIndexToModObj(std::move(literalIndexToModObj)),
        version(std::move(version)), hashes_(hashes), indices_(indices), config_(std::move(config)) {}


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::Assets* GIMISectionClassifier<K, V, KeyHash, KeyEqual>::hashes() const {
        return hashes_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GIMISectionClassifier<K, V, KeyHash, KeyEqual>::setHashes(Assets* newHashes) {
        hashes_ = newHashes;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::Assets* GIMISectionClassifier<K, V, KeyHash, KeyEqual>::indices() const {
        return indices_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GIMISectionClassifier<K, V, KeyHash, KeyEqual>::setIndices(Assets* newIndices) {
        indices_ = newIndices;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    const std::vector<std::optional<K>>& GIMISectionClassifier<K, V, KeyHash, KeyEqual>::hashNonVersionVals() const {
        return hashNonVersionVals_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GIMISectionClassifier<K, V, KeyHash, KeyEqual>::setHashNonVersionVals(std::vector<std::optional<K>> newVals) {
        hashNonVersionVals_ = std::move(newVals);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    const std::vector<std::optional<K>>& GIMISectionClassifier<K, V, KeyHash, KeyEqual>::indexNonVersionVals() const {
        return indexNonVersionVals_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GIMISectionClassifier<K, V, KeyHash, KeyEqual>::setIndexNonVersionVals(std::vector<std::optional<K>> newVals) {
        indexNonVersionVals_ = std::move(newVals);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    const typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::ClassifierConfig& GIMISectionClassifier<K, V, KeyHash, KeyEqual>::config() const {
        return config_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    bool GIMISectionClassifier<K, V, KeyHash, KeyEqual>::indFilter(const std::optional<long long>& ind,
                                                                    const std::optional<long long>& startInd,
                                                                    const std::optional<long long>& endInd) {
        if (!ind.has_value()) {
            return false;
        }

        if (startInd.has_value() && *ind < *startInd) {
            return false;
        }

        return !endInd.has_value() || *ind < *endInd;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<std::pair<K, V>> GIMISectionClassifier<K, V, KeyHash, KeyEqual>::identityOf(const ModObj& modObj,
                                                                                               const K& modName) const {
        std::vector<std::pair<K, V>> kvps;

        // An object told apart by a LITERAL index: the hash of the object it refines and that value -- see
        // literalIndexToModObj
        for (const auto& [base, objs] : literalIndexToModObj) {
            for (const auto& [index, obj] : objs) {
                if (obj != modObj) {
                    continue;
                }
                kvps = identityOf(base, modName);
                if (!kvps.empty()) {
                    kvps.emplace_back(config_.matchFirstIndexKey, index);
                }
                return kvps;
            }
        }

        // An object of one mod type's rows: the hash of its type, among that mod type's rows -- see modTypeHashKeyToModObj
        for (const auto& [name, types] : modTypeHashKeyToModObj) {
            for (const auto& [hashKey, obj] : types) {
                if (obj != modObj) {
                    continue;
                }
                if (hashes_ != nullptr) {
                    if (std::optional<V> hash = hashes_->get({name, hashKey}, version, false)) {
                        kvps.emplace_back(config_.hashKey, *hash);
                    }
                }
                return kvps;
            }
        }

        // An object told apart by index first: the hash it shares with the others AND its own index. Asked before the
        // hash-only map, which may hold the same hash type for the section with no index at all
        for (const auto& [hashKey, objs] : indexKeyToModObj) {
            for (const auto& [indexKey, obj] : objs) {
                if (obj != modObj) {
                    continue;
                }
                if (hashes_ != nullptr) {
                    if (std::optional<V> hash = hashes_->get({modName, hashKey}, version, false)) {
                        kvps.emplace_back(config_.hashKey, *hash);
                    }
                }
                if (indices_ != nullptr) {
                    if (std::optional<V> index = indices_->get({modName, indexKey.first, indexKey.second}, version, false)) {
                        kvps.emplace_back(config_.matchFirstIndexKey, *index);
                    }
                }
                return kvps;
            }
        }

        for (const auto& [hashKey, obj] : hashKeyOnlyToModObj) {
            if (obj != modObj || hashes_ == nullptr) {
                continue;
            }
            if (std::optional<V> hash = hashes_->get({modName, hashKey}, version, false)) {
                kvps.emplace_back(config_.hashKey, *hash);
            }
            return kvps;
        }

        return kvps;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::optional<typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::ModObj> GIMISectionClassifier<K, V, KeyHash, KeyEqual>::hashOnlyModObj(
            const V& hash) const {
        if (hashes_ == nullptr) {
            return std::nullopt;
        }
        std::optional<std::vector<K>> row = hashes_->getKey(hash, version, hashNonVersionVals_, false);
        if (row.has_value() && !row->empty()) {
            auto found = hashKeyOnlyToModObj.find(row->back());
            if (found != hashKeyOnlyToModObj.end()) {
                return found->second;
            }
        }
        for (const auto& [name, types] : modTypeHashKeyToModObj) {
            row = hashes_->getKey(hash, version, std::vector<std::optional<K>>{name, std::nullopt}, false);
            auto found = (row.has_value() && !row->empty()) ? types.find(row->back()) : types.end();
            if (found != types.end()) {
                return found->second;
            }
        }
        return std::nullopt;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::ModObj> GIMISectionClassifier<K, V, KeyHash, KeyEqual>::classify(
            const std::string& sectionName, Section* section, const Colouring& partKeys) const {
        // 'section' was unused in the pure-Python original's body; it is read now for a
        // namespace-merged mod's index (see below), and may be null, which skips that.
        // 'sectionName' is read too; see below.

        std::vector<ModObj> result;

        // A section this software wrote is not part of the original mod, and must never be
        // classified as one of its mod objects. MigotoParser::classifyByTextureOverrideName has
        // always refused these; the by-KVP path did not, and that asymmetry is a real bug: a
        // remapped section keeps a perfectly valid 'hash' (the TARGET mod's), so it classifies
        // just as convincingly as the original it was made from.
        //
        // The visible symptom is a fix applied to its own output -- names gain a second remap
        // prefix (…RaidenBossRemapRaidenBossRemapBlend), and the file the second pass then tries
        // to read never existed. Reachable whenever a leftover remapped section survives into a
        // later run.
        if (StringTools::toLower(sectionName).find(StringTools::toLower(IniKeywords::Remap)) != std::string::npos) {
            return result;
        }
        std::unordered_map<ModObj, bool, ModObjHash> seen;

        auto addResult = [&result, &seen](const ModObj& modObj) {
            if (seen.emplace(modObj, true).second) {
                result.push_back(modObj);
            }
        };

        if (hashes_ == nullptr) {
            return result;
        }

        std::vector<std::pair<std::optional<long long>, V>> hashVals = partKeys.getIndVals(config_.hashKey);
        std::size_t hashValsLen = hashVals.size();

        for (std::size_t i = 0; i < hashValsLen; ++i) {
            const std::optional<long long>& hashInd = hashVals[i].first;
            const V& hashVal = hashVals[i].second;

            // Only a hash written in THIS part classifies the section. getIndVals reports a value
            // inherited from an ancestor part with no index (see its doc comment on that
            // deliberate asymmetry with getVals), and acting on an inherited one classifies every
            // section a TextureOverride runs into as though it carried the hash itself.
            //
            // That is not a hypothetical: GanyuTwilight's CommandLists inherit the shared ib hash
            // from their TextureOverrides, and since indFilter drops the equally-inherited
            // match_first_index, each of them resolved to the hash-only ("", "ib") mod object --
            // making CommandListGanyuTwilight{Head,Body,Dress} roots of the ib graph and emitting
            // a spurious [CommandList<Obj>...RemapIB] section per drawn object. The pure-Python
            // original reads a section's hashes off its own parts and emits only one.
            //
            // The section is still reached from its TextureOverride by DFS, so this removes no
            // section from any graph -- it only stops one being rooted in its own right.
            if (!hashInd.has_value()) {
                continue;
            }

            // the type of hash, among the classifier's own rows -- and the object it identifies alone, there or among
            // one mod type's rows of modTypeHashKeyToModObj
            K hashKey{};
            const ModObj* hashOnly = nullptr;
            std::optional<std::vector<K>> hashKeyRow = hashes_->getKey(hashVal, version, hashNonVersionVals_, false);
            if (hashKeyRow.has_value() && !hashKeyRow->empty()) {
                hashKey = hashKeyRow->back();
                auto found = hashKeyOnlyToModObj.find(hashKey);
                hashOnly = (found == hashKeyOnlyToModObj.end()) ? nullptr : &found->second;
            }
            if (hashOnly == nullptr) {
                for (const auto& [name, types] : modTypeHashKeyToModObj) {
                    std::optional<std::vector<K>> row = hashes_->getKey(hashVal, version, std::vector<std::optional<K>>{name, std::nullopt}, false);
                    auto found = (row.has_value() && !row->empty()) ? types.find(row->back()) : types.end();
                    if (found != types.end()) {
                        hashKey = row->back();
                        hashOnly = &found->second;
                        break;
                    }
                }
            }
            if (!hashKeyRow.has_value() && hashOnly == nullptr) {
                continue;
            }

            auto hashIndexToModObj = indexKeyToModObj.find(hashKey);
            auto hashLiteralToModObj = hashOnly == nullptr ? literalIndexToModObj.end() : literalIndexToModObj.find(*hashOnly);
            bool inHashOnly = hashOnly != nullptr;
            bool hashInLiteral = hashLiteralToModObj != literalIndexToModObj.end();
            bool hashInIndex = hashIndexToModObj != indexKeyToModObj.end() || hashInLiteral;

            std::optional<long long> nextHashInd;
            if (i != hashValsLen - 1) {
                nextHashInd = hashVals[i + 1].first;
            }

            if (!hashInIndex && !inHashOnly) {
                continue;
            }

            if (!hashInIndex) {
                addResult(*hashOnly);
                continue;
            }

            typename Colouring::Filter filter = [&hashInd, &nextHashInd](std::optional<long long> ind, const V&) {
                return indFilter(ind, hashInd, nextHashInd);
            };

            std::vector<V> indexVals = partKeys.getVals(config_.matchFirstIndexKey, filter);

            // A NAMESPACE-MERGED MOD WRITES ITS INDEX INSIDE AN `if` (2026-09-24). Its sub-mods
            // read `hash = ...` at the top of each section and everything else -- the
            // match_first_index included -- under `if $\<Char>\Master\swapvar == n`, so the part
            // that writes the hash has no index, and the part that has the index only INHERITS the
            // hash (skipped above, for GanyuTwilight's reason). Every head and body section then
            // classified as the hash-only ("", "ib") object: the index was never remapped (HuTao's
            // body stayed at 16509 on CherryHuTao, where it matches nothing) and no split ran, so
            // the target's dress and extra were never hidden. The old script read these fine.
            //
            // So a hash with no index in its own part takes the index from the SAME section's
            // later parts -- its own, not a command list it runs into, which is the inheritance
            // the skip above exists to refuse.
            if (indexVals.empty() && section != nullptr && hashValsLen == 1) {
                bool afterHashPart = false;
                for (const auto& part : section->parts()) {
                    const auto* content = dynamic_cast<const IfContentPart<K, V, KeyHash, KeyEqual>*>(part.get());
                    if (content == nullptr) {
                        continue;
                    }
                    if (!afterHashPart) {
                        afterHashPart = !content->getVals(config_.hashKey).empty();
                        continue;
                    }
                    if (!content->getVals(config_.hashKey).empty()) {
                        break;
                    }
                    for (const V& val : content->getVals(config_.matchFirstIndexKey)) {
                        indexVals.push_back(val);
                    }
                }
            }

            for (const V& indexVal : indexVals) {
                const ModObj* indexModObj = nullptr;

                // a literal index first -- see literalIndexToModObj
                if (hashInLiteral) {
                    V literal = indexVal;
                    if constexpr (std::is_same_v<V, std::string>) {
                        literal = std::string(StringTools::strip(indexVal));
                    }
                    auto found = hashLiteralToModObj->second.find(literal);
                    if (found != hashLiteralToModObj->second.end()) {
                        indexModObj = &found->second;
                    }
                }

                if (indexModObj == nullptr && indices_ != nullptr && hashIndexToModObj != indexKeyToModObj.end()) {
                    std::optional<std::vector<K>> indexKeyRow = indices_->getKey(indexVal, version, indexNonVersionVals_, false);

                    if (indexKeyRow.has_value() && indexKeyRow->size() >= 2) {
                        IndexKey indexKey((*indexKeyRow)[indexKeyRow->size() - 2], indexKeyRow->back());

                        auto found = hashIndexToModObj->second.find(indexKey);
                        if (found != hashIndexToModObj->second.end()) {
                            indexModObj = &found->second;
                        }
                    }
                }

                if (indexModObj == nullptr && inHashOnly) {
                    addResult(*hashOnly);
                } else if (indexModObj != nullptr) {
                    addResult(*indexModObj);
                }
            }

            if (indexVals.empty() && inHashOnly) {
                addResult(*hashOnly);
            }
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::unordered_map<K, typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::ModObj, KeyHash, KeyEqual>
            GIMISectionClassifier<K, V, KeyHash, KeyEqual>::buildDefaultHashKeyOnlyToModObj(const KeyMaker& makeKey) {
        std::unordered_map<K, ModObj, KeyHash, KeyEqual> result;

        if (!makeKey) {
            return result;
        }

        for (const std::pair<const std::string, Data::ModObjKey>& entry : Data::getHashKeyOnlyToModObj()) {
            result.emplace(makeKey(entry.first), ModObj(entry.second.first, entry.second.second));
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::unordered_map<K, typename GIMISectionClassifier<K, V, KeyHash, KeyEqual>::IndexModObjs, KeyHash, KeyEqual>
            GIMISectionClassifier<K, V, KeyHash, KeyEqual>::buildDefaultIndexKeyToModObj(const KeyMaker& makeKey) {
        std::unordered_map<K, IndexModObjs, KeyHash, KeyEqual> result;

        if (!makeKey) {
            return result;
        }

        for (const std::pair<const std::string, Data::IndexKeyToModObj>& entry : Data::getIndexKeyToModObj()) {
            IndexModObjs inner;

            for (const std::pair<const Data::ModObjKey, Data::ModObjKey>& innerEntry : entry.second) {
                // The index key is whatever the Indices table's own last two columns hold, so it
                // goes through 'makeKey' too -- unlike the mod object it maps to, which is always
                // a plain pair of std::string.
                inner.emplace(IndexKey(makeKey(innerEntry.first.first), makeKey(innerEntry.first.second)),
                              ModObj(innerEntry.second.first, innerEntry.second.second));
            }

            result.emplace(makeKey(entry.first), std::move(inner));
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::unique_ptr<GIMISectionClassifier<K, V, KeyHash, KeyEqual>> GIMISectionClassifier<K, V, KeyHash, KeyEqual>::buildDefaultClassifier(
            Assets* hashes, Assets* indices, std::optional<Version> version, ClassifierConfig config) {
        KeyMaker makeKey;

        // Same constraint as defaultConfig's: a K that no .ini keyword can be spelled as has no
        // way to be made from the hash data table's own std::string keys here -- that
        // instantiation supplies its own mappings, as the pybind11 layer does.
        if constexpr (std::is_constructible_v<K, const std::string&>) {
            makeKey = [](const std::string& key) { return K(key); };
        }

        return std::make_unique<GIMISectionClassifier<K, V, KeyHash, KeyEqual>>(
            buildDefaultHashKeyOnlyToModObj(makeKey), hashes,
            buildDefaultIndexKeyToModObj(makeKey), indices, std::move(version), std::move(config));
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::unique_ptr<GIMISectionClassifier<K, V, KeyHash, KeyEqual>> GIMISectionClassifier<K, V, KeyHash, KeyEqual>::buildDefaultClassifierFromIni(
            IniParseContext<K, V, KeyHash, KeyEqual>& ctx, ClassifierConfig config) {
        return buildDefaultClassifier(ctx.modTypeHashes(), ctx.modTypeIndices(), ctx.version(), std::move(config));
    }
}

#endif
