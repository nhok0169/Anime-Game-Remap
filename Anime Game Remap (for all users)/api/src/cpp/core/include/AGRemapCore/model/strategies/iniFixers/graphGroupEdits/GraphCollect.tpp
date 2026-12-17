#ifndef AGRemapCore_GraphCollect_TPP
#define AGRemapCore_GraphCollect_TPP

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

#include <algorithm>
#include <memory>
#include <set>
#include <stdexcept>
#include <tuple>
#include <tsl/ordered_map.h>
#include <type_traits>
#include <utility>

#include "AGRemapCore/constants/IfPredPartType.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/iftemplate/IfContentPart.h"
#include "AGRemapCore/model/iftemplate/IfTemplate.h"
#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/ResGroupCollect.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    namespace GraphCollectDetail {
        // The branches 'part' sits in within 'section', outermost first: each one's test, stripped, and the
        // position of the line that opens it
        struct Branches {
            std::vector<std::string> guards;
            std::vector<std::size_t> blocks;
            std::size_t position = 0;
        };

        template <typename SectionT, typename PartT>
        Branches branchesOf(const SectionT* section, const PartT* part) {
            Branches open;
            if (section == nullptr || part == nullptr) {
                return open;
            }

            std::size_t position = 0;
            for (const auto& each : section->parts()) {
                if (static_cast<const void*>(each.get()) == static_cast<const void*>(part)) {
                    open.position = position;
                    return open;
                }

                const auto* pred = dynamic_cast<const IfPredPart*>(each.get());
                const std::size_t at = position++;
                if (pred == nullptr) {
                    continue;
                }

                switch (pred->type) {
                    case IfPredPartType::If:
                        open.guards.push_back(std::string(StringTools::strip(pred->getTestStr())));
                        open.blocks.push_back(at);
                        break;
                    case IfPredPartType::Elif:
                        if (!open.guards.empty()) {
                            open.guards.back() = std::string(StringTools::strip(pred->getTestStr()));
                            open.blocks.back() = at;
                        }
                        break;
                    case IfPredPartType::Else:
                        if (!open.guards.empty()) {
                            open.guards.back() = "else";
                            open.blocks.back() = at;
                        }
                        break;
                    case IfPredPartType::EndIf:
                        if (!open.guards.empty()) {
                            open.guards.pop_back();
                            open.blocks.pop_back();
                        }
                        break;
                }
            }

            return {};
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    GraphCollect<K, V, KeyHash, KeyEqual>::GraphCollect(ByGraph<std::vector<K>> keys, ByGraph<std::vector<K>> contextKeys, std::string into):
        keys(std::move(keys)), contextKeys(std::move(contextKeys)), into(std::move(into)) {
        this->name = this->into;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    const std::vector<typename GraphCollect<K, V, KeyHash, KeyEqual>::Row>& GraphCollect<K, V, KeyHash, KeyEqual>::rows() const {
        return rows_;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GraphCollect<K, V, KeyHash, KeyEqual>::clear() {
        rows_.clear();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<typename GraphCollect<K, V, KeyHash, KeyEqual>::Row> GraphCollect<K, V, KeyHash, KeyEqual>::rowsOf(Graph& graph,
                                                                                                       const K& key) {
        // by section, in the order the walk meets them; read out root first below
        tsl::ordered_map<std::string, std::vector<Row>> bySection;
        auto parts = graph.iterByQuery();
        while (parts.next()) {
            auto& queryData = parts.value();
            auto* part = queryData.part;
            if (part == nullptr) {
                continue;
            }

            std::optional<GraphCollectDetail::Branches> branches;
            for (const auto& [line, value] : part->getValsWithInds(key)) {
                Row row;
                row.section = queryData.sectionName;
                row.rootSection = queryData.rootSectionName;
                row.partId = part->id();
                row.line = line;
                row.key = key;
                if constexpr (std::is_same_v<V, std::string>) {
                    row.value = std::string(StringTools::strip(value));
                } else {
                    row.value = value;
                }
                row.condition = queryData.query;
                if (!branches.has_value()) {
                    branches = GraphCollectDetail::branchesOf(queryData.section, part);
                }
                row.guards = branches->guards;
                row.blocks = branches->blocks;
                row.position = branches->position;
                bySection[queryData.sectionName].push_back(std::move(row));
            }
        }

        std::vector<Row> out;
        const auto append = [&out, &bySection](const std::string& name) {
            auto found = bySection.find(name);
            if (found != bySection.end()) {
                // copied: tsl::ordered_map hands out const values through its iterators
                out.insert(out.end(), found->second.begin(), found->second.end());
            }
        };

        for (const std::string& root : graph.roots()) {
            append(root);
        }
        for (const auto& entry : graph.sections()) {
            if (entry.second != nullptr && std::find(graph.roots().begin(), graph.roots().end(), entry.first) == graph.roots().end()) {
                append(entry.first);
            }
        }
        return out;
    }


    namespace GraphCollectDetail {
        // Whether two conditions can hold at the same time, combined in 'z3Ctx'
        template <typename K, typename V, typename KeyHash, typename KeyEqual>
        bool compatible(const Z3Predicate& a, const Z3Predicate& b, Z3Context* z3Ctx) {
            return ResGroupCollect<K, V, KeyHash, KeyEqual>::combineQueries(a, b, z3Ctx).isSatisfiable();
        }

        // Whether a row is of 'key' (if given) and of 'value' (if given), compared stripped and without regard to case
        template <typename K, typename V, typename KeyHash, typename KeyEqual>
        bool rowMatches(const GraphCollectRow<K, V, KeyHash, KeyEqual>& row, const std::optional<K>& key, const std::optional<V>& value) {
            if (key.has_value()) {
                if constexpr (std::is_same_v<K, std::string>) {
                    if (!StringTools::equalsIgnoreCase(std::string(StringTools::strip(row.key)), std::string(StringTools::strip(*key)))) {
                        return false;
                    }
                } else if (!KeyEqual()(row.key, *key)) {
                    return false;
                }
            }
            if (value.has_value()) {
                if constexpr (std::is_same_v<V, std::string>) {
                    return StringTools::equalsIgnoreCase(std::string(StringTools::strip(row.value)), std::string(StringTools::strip(*value)));
                } else {
                    return row.value == *value;
                }
            }
            return true;
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<const typename GraphCollect<K, V, KeyHash, KeyEqual>::Row*> GraphCollect<K, V, KeyHash, KeyEqual>::rowsOf(
            const std::vector<Row>& rows, const ModObj& modObj, const std::optional<K>& key, const std::optional<V>& value) {
        std::vector<const Row*> found;
        for (const Row& row : rows) {
            if (row.graphId.modObj == modObj && GraphCollectDetail::rowMatches<K, V, KeyHash, KeyEqual>(row, key, value)) {
                found.push_back(&row);
            }
        }
        return found;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<const typename GraphCollect<K, V, KeyHash, KeyEqual>::Row*> GraphCollect<K, V, KeyHash, KeyEqual>::rowsOf(
            const std::vector<Row>& rows, const std::vector<ModObj>& modObjs, const std::optional<std::vector<K>>& keys,
            const std::optional<V>& value) {
        // each row once and in its own order, however many of the objects and keys it matches
        std::vector<const Row*> found;
        for (const Row& row : rows) {
            if (std::find(modObjs.begin(), modObjs.end(), row.graphId.modObj) == modObjs.end()) {
                continue;
            }
            const bool kept = !keys.has_value()
                ? GraphCollectDetail::rowMatches<K, V, KeyHash, KeyEqual>(row, std::nullopt, value)
                : std::any_of(keys->begin(), keys->end(), [&row, &value](const K& key) {
                      return GraphCollectDetail::rowMatches<K, V, KeyHash, KeyEqual>(row, key, value); });
            if (kept) {
                found.push_back(&row);
            }
        }
        return found;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    V GraphCollect<K, V, KeyHash, KeyEqual>::valueUnder(const std::vector<Row>& rows, const V& fallback,
                                                       const std::optional<Z3Predicate>& query, Z3Context* z3Ctx) {
        if (rows.empty()) {
            return fallback;
        }

        if (rows.size() == 1 || !query.has_value()) {
            return rows.front().value;
        }

        for (auto row = rows.rbegin(); row != rows.rend(); ++row) {
            if (row->condition.has_value() && GraphCollectDetail::compatible<K, V, KeyHash, KeyEqual>(*query, *row->condition, z3Ctx)) {
                return row->value;
            }
        }

        return rows.front().value;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    long long GraphCollect<K, V, KeyHash, KeyEqual>::onlyUnder(const std::vector<Row>& rows, const std::optional<Z3Predicate>& query,
                                                              Z3Context* z3Ctx) {
        if (rows.size() <= 1) {
            return rows.empty() ? -1 : 0;
        }

        if (!query.has_value()) {
            return -1;
        }

        long long found = -1;
        for (std::size_t i = 0; i < rows.size(); ++i) {
            if (!rows[i].condition.has_value()) {
                continue;
            }

            if (GraphCollectDetail::compatible<K, V, KeyHash, KeyEqual>(*query, *rows[i].condition, z3Ctx)) {
                if (found >= 0) {
                    return -1;
                }
                found = static_cast<long long>(i);
            }
        }

        return found;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    bool GraphCollect<K, V, KeyHash, KeyEqual>::anyUnder(const std::vector<Row>& rows, const std::optional<Z3Predicate>& query,
                                                        Z3Context* z3Ctx) {
        for (const Row& row : rows) {
            if (!row.condition.has_value() || !query.has_value()
                    || GraphCollectDetail::compatible<K, V, KeyHash, KeyEqual>(*query, *row.condition, z3Ctx)) {
                return true;
            }
        }

        return false;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    bool GraphCollect<K, V, KeyHash, KeyEqual>::covers(const std::vector<Row>& rows, const std::optional<Z3Predicate>& where) {
        std::optional<Z3Predicate> anchor = where;                      // the context the conditions are compared in
        std::optional<Z3Predicate> held;                                // the states some row holds in
        for (const Row& row : rows) {
            if (!row.condition.has_value()) {
                return true;
            }
            if (!anchor.has_value()) {
                anchor = *row.condition;
            }
            if (!row.condition->sameContext(*anchor)) {
                continue;
            }
            held = held.has_value() ? (*held | *row.condition) : *row.condition;
        }

        if (!held.has_value()) {
            return where.has_value() && !where->isSatisfiable();
        }
        return !(where.has_value() ? (*where & !*held) : !*held).isSatisfiable();
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<typename GraphCollect<K, V, KeyHash, KeyEqual>::Row> GraphCollect<K, V, KeyHash, KeyEqual>::lastWord(
            const std::vector<Row>& rows, const std::optional<Z3Predicate>& where, const K& key) {
        std::vector<Row> lines;
        for (const Row& row : rows) {
            lines.push_back(Row::conditioned(row.value, row.condition, key));
        }
        if (lines.empty() || !covers(rows, where)) {
            return lines;
        }

        std::vector<Row> covering{Row::conditioned(lines.front().value, std::nullopt, key)};
        const bool oneValue = std::all_of(lines.begin(), lines.end(), [&](const Row& row) { return row.value == lines.front().value; });
        if (!oneValue) {
            covering.insert(covering.end(), lines.begin() + 1, lines.end());
        }
        return covering;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<typename GraphCollect<K, V, KeyHash, KeyEqual>::Row> GraphCollect<K, V, KeyHash, KeyEqual>::whereUnless(
            const std::vector<Row>& rows, const std::vector<Row>& unless, const V& value, const K& key, Z3Context& z3Ctx) {
        const auto whenOf = [&z3Ctx](const Row& row) -> std::optional<Z3Predicate> {
            if (!row.condition.has_value()) {
                return std::nullopt;
            }
            std::optional<Z3Predicate> moved = IfPredPart::reparent(*row.condition, z3Ctx);
            return moved.has_value() ? moved : row.condition;
        };
        const auto always = [](const Row& row) { return !row.condition.has_value(); };
        if (rows.empty() || std::any_of(unless.begin(), unless.end(), always)) {
            return {};
        }

        std::optional<Z3Predicate> when;                // the states the line holds in; none for every state
        if (std::none_of(rows.begin(), rows.end(), always)) {
            for (const Row& row : rows) {
                when = when.has_value() ? (*when | *whenOf(row)) : *whenOf(row);
            }
        }
        for (const Row& row : unless) {
            const Z3Predicate taken = !whenOf(row)->solverSimplify();
            when = when.has_value() ? (*when & taken) : taken;
        }
        if (when.has_value() && !when->isSatisfiable()) {
            return {};
        }
        if (when.has_value()) {
            when = when->solverSimplify();
        }
        return {Row::conditioned(value, when, key)};
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<typename GraphCollect<K, V, KeyHash, KeyEqual>::Row> GraphCollect<K, V, KeyHash, KeyEqual>::distinctRows(
            const std::vector<Row>& rows, const std::vector<Row>& excluding) {
        // a line: its key (stripped, lowered: 3DMigoto reads a key without regard to case) and value (stripped), and its
        // condition as text
        const auto line = [](const Row& r) {
            return std::make_tuple(StringTools::toLower(std::string(StringTools::strip(r.key))), std::string(StringTools::strip(r.value)),
                                   r.condition.has_value() ? r.condition->toString() : std::string());
        };
        std::set<std::tuple<std::string, std::string, std::string>> seen;
        for (const Row& r : excluding) {
            seen.insert(line(r));
        }
        std::vector<Row> kept;
        for (const Row& r : rows) {
            if (seen.insert(line(r)).second) {
                kept.push_back(r);
            }
        }
        return kept;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::unique_ptr<IfTemplate<K, V, KeyHash, KeyEqual>> GraphCollect<K, V, KeyHash, KeyEqual>::templateOf(
            const std::vector<Row>& rows, Z3Context& z3Ctx, std::string name) {
        std::vector<std::unique_ptr<IfTemplatePart>> parts;
        std::optional<std::string> open;                 // the condition of the `if` block open, as written
        std::vector<std::pair<K, V>> lines;              // the run of lines not yet made a part

        const auto flush = [&]() {
            if (!lines.empty()) {
                parts.push_back(std::make_unique<IfContentPart<K, V, KeyHash, KeyEqual>>(lines, open.has_value() ? 1 : 0));
                lines.clear();
            }
        };
        const auto close = [&]() {
            flush();
            if (open.has_value()) {
                parts.push_back(std::make_unique<IfPredPart>("endif", IfPredPartType::EndIf, z3Ctx));
                open.reset();
            }
        };

        for (const Row& row : rows) {
            std::optional<std::string> when;
            if (row.condition.has_value() && (!*row.condition).isSatisfiable()) {
                when = IfPredPart::getIfPredStr(*row.condition);
                if (!when.has_value()) {
                    throw std::invalid_argument("GraphCollect::templateOf: a condition with no .ini predicate: " +
                                                row.condition->toString());
                }
            }
            if (when != open) {
                close();
                if (when.has_value()) {
                    parts.push_back(std::make_unique<IfPredPart>("if " + *when, IfPredPartType::If, z3Ctx));
                    open = when;
                }
            }
            lines.emplace_back(row.key, row.value);
        }
        close();

        IfTemplateRunConfig<K, V> runConfig{IniKeywords::Run, [](const V& val) { return val; },
                                            [](const std::string& section) { return section; }};
        return std::make_unique<IfTemplate<K, V, KeyHash, KeyEqual>>(std::move(parts), std::move(runConfig), std::move(name));
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<std::optional<Z3Predicate>> GraphCollect<K, V, KeyHash, KeyEqual>::states(const std::vector<const std::vector<Row>*>& lists,
                                                                                         Z3Context* z3Ctx) {
        std::vector<std::optional<Z3Predicate>> result{std::nullopt};

        for (const std::vector<Row>* list : lists) {
            if (list == nullptr || list->size() <= 1) {
                continue;
            }

            std::vector<std::optional<Z3Predicate>> refined;
            std::vector<std::string> seen;
            const auto add = [&refined, &seen](std::optional<Z3Predicate> state) {
                std::string key = state.has_value() ? state->toString() : std::string();
                if (std::find(seen.begin(), seen.end(), key) == seen.end()) {
                    seen.push_back(std::move(key));
                    refined.push_back(std::move(state));
                }
            };

            for (const std::optional<Z3Predicate>& state : result) {
                bool split = false;
                for (const Row& row : *list) {
                    if (!row.condition.has_value()) {
                        continue;
                    }

                    if (!state.has_value()) {
                        add(row.condition);
                        split = true;
                    } else if (state->toString() == row.condition->toString()) {
                        add(state);
                        split = true;
                    } else if (GraphCollectDetail::compatible<K, V, KeyHash, KeyEqual>(*state, *row.condition, z3Ctx)) {
                        add(ResGroupCollect<K, V, KeyHash, KeyEqual>::combineQueries(*state, *row.condition, z3Ctx).simplify());
                        split = true;
                    }
                }

                if (!split) {
                    add(state);
                }
            }

            result = std::move(refined);
        }

        return result;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GraphCollect<K, V, KeyHash, KeyEqual>::fileInto(IniParseData& data) const {
        // IniParseData holds std::string rows
        if constexpr (std::is_same_v<K, std::string> && std::is_same_v<V, std::string>) {
            if (!into.empty()) {
                data.setCollected(into, rows_);
            }
        } else {
            (void)data;
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GraphCollect<K, V, KeyHash, KeyEqual>::addRows(const GraphId& graphId, const K& key, const IterData& iterData,
                                                         const std::string& rootSection, const std::optional<Z3Predicate>& condition) {
        auto* part = iterData.part;
        if (part == nullptr) {
            return;
        }

        auto partPredicate = partPredicates.find(graphId);
        auto valPredicate = valPredicates.find(graphId);
        auto context = contextKeys.find(graphId);

        // No predicate means no restriction at all -- std::nullopt, not an empty range list (which would
        // restrict everything away).
        std::optional<typename Graph::ContentPart::RangeSpec> partRanges;
        if (partPredicate != partPredicates.end() && partPredicate->second) {
            partRanges = partPredicate->second(iterData).ranges;
        }

        std::optional<GraphCollectDetail::Branches> branches;
        for (const auto& [line, value] : part->getValsWithInds(key, true, partRanges)) {
            if (valPredicate != valPredicates.end() && valPredicate->second && !valPredicate->second(key, value, iterData)) {
                continue;
            }

            Row row;
            row.graphId = graphId;
            row.section = iterData.sectionName;
            row.rootSection = rootSection;
            row.partId = part->id();
            row.line = line;
            row.key = key;
            row.value = value;
            row.condition = condition;
            if (!branches.has_value()) {
                branches = GraphCollectDetail::branchesOf(iterData.section, part);
            }
            row.guards = branches->guards;
            row.blocks = branches->blocks;
            row.position = branches->position;
            if (context != contextKeys.end()) {
                for (const K& contextKey : context->second) {
                    row.context.emplace_back(contextKey, iterData.colouring != nullptr ? iterData.colouring->getIndVals(contextKey)
                                                                                       : KeyState());
                }
            }

            rows_.push_back(std::move(row));
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GraphCollect<K, V, KeyHash, KeyEqual>::collectKey(GraphGroups& graphGroups, const GraphId& graphId, const K& key) {
        if (linked) {
            if (!this->linkedGraphs) {
                return;
            }

            for (const auto& entry : this->linkedGraphs(graphId.modObj)) {
                const std::size_t first = rows_.size();
                collectGraph(entry.second, graphId, key);
                for (std::size_t i = first; i < rows_.size(); ++i) {
                    rows_[i].iniFile = entry.first;
                }
            }
            return;
        }

        collectGraph(Base::getGraph(graphGroups, graphId, false), graphId, key);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GraphCollect<K, V, KeyHash, KeyEqual>::collectGraph(Graph* graph, const GraphId& graphId, const K& key) {
        if (graph == nullptr) {
            return;
        }

        std::optional<KeySet> colourKeys;
        if (auto tracked = keysToTrack.find(graphId); tracked != keysToTrack.end()) {
            colourKeys = tracked->second;
        }

        bool colour = trackKeysGlobal;
        if (!trackKeysIsGlobal) {
            auto tracked = trackKeys.find(graphId);
            colour = tracked != trackKeys.end() && tracked->second;
        }

        // the context keys are always tracked: they are what a row records
        auto context = contextKeys.find(graphId);
        if (context != contextKeys.end() && !context->second.empty()) {
            if (colourKeys.has_value()) {
                colourKeys->insert(context->second.begin(), context->second.end());
            } else if (!colour) {
                colourKeys = KeySet(context->second.begin(), context->second.end());
            }
            colour = true;
        }

        if (withConditions) {
            auto parts = graph->iterByQuery({}, false, 1, colour, colourKeys);
            while (parts.next()) {
                auto& queryData = parts.value();
                const IterData iterData(queryData.sectionName, queryData.section, queryData.part, queryData.state, queryData.colouring);
                addRows(graphId, key, iterData, queryData.rootSectionName, queryData.query);
            }
            return;
        }

        auto parts = graph->iterByContentPart(1, colour, colourKeys);
        while (parts.next()) {
            addRows(graphId, key, parts.value(), "", std::nullopt);
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GraphCollect<K, V, KeyHash, KeyEqual>::collectAll(GraphGroups& graphGroups) {
        for (const auto& [graphId, named] : keys) {
            for (const K& key : named) {
                collectKey(graphGroups, graphId, key);
            }
        }

        for (const auto& [graphId, match] : keyMatches) {
            // the keys named outright are searched already
            KeySet searched;
            if (auto named = keys.find(graphId); named != keys.end()) {
                searched.insert(named->second.begin(), named->second.end());
            }

            // a linked collect matches the keys each LINKED file writes, which the edited file need not have
            if (linked) {
                if (!this->linkedGraphs || !match) {
                    continue;
                }
                for (const auto& entry : this->linkedGraphs(graphId.modObj)) {
                    for (const K& key : matchedKeysOf(entry.second, match, searched)) {
                        const std::size_t first = rows_.size();
                        collectGraph(entry.second, graphId, key);
                        for (std::size_t i = first; i < rows_.size(); ++i) {
                            rows_[i].iniFile = entry.first;
                        }
                    }
                }
                continue;
            }

            for (const K& key : matchedKeys(graphGroups, graphId, match, std::move(searched))) {
                collectKey(graphGroups, graphId, key);
            }
        }
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<K> GraphCollect<K, V, KeyHash, KeyEqual>::matchedKeys(GraphGroups& graphGroups, const GraphId& graphId,
                                                                      const KeyMatch& match, KeySet searched) const {
        return matchedKeysOf(match ? Base::getGraph(graphGroups, graphId, false) : nullptr, match, std::move(searched));
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<K> GraphCollect<K, V, KeyHash, KeyEqual>::matchedKeysOf(Graph* graph, const KeyMatch& match, KeySet searched) {
        std::vector<K> matched;
        if (graph == nullptr || !match) {
            return matched;
        }

        for (const auto& section : Graph::inPartIdOrder(graph->sections())) {
            if (section.second == nullptr) {
                continue;
            }

            for (const auto& part : section.second->parts()) {
                const auto* content = dynamic_cast<const typename Graph::ContentPart*>(part.get());
                if (content == nullptr) {
                    continue;
                }

                for (const auto& item : content->items()) {
                    if (match(item.key) && searched.insert(item.key).second) {
                        matched.push_back(item.key);
                    }
                }
            }
        }

        return matched;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename GraphCollect<K, V, KeyHash, KeyEqual>::GraphSettings GraphCollect<K, V, KeyHash, KeyEqual>::takeGraphSettings() {
        GraphSettings settings;
        settings.keys = std::move(keys);
        settings.keyMatches = std::move(keyMatches);
        settings.contextKeys = std::move(contextKeys);
        settings.partPredicates = std::move(partPredicates);
        settings.valPredicates = std::move(valPredicates);
        settings.trackKeys = std::move(trackKeys);
        settings.keysToTrack = std::move(keysToTrack);
        return settings;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void GraphCollect<K, V, KeyHash, KeyEqual>::putGraphSettings(GraphSettings settings) {
        keys = std::move(settings.keys);
        keyMatches = std::move(settings.keyMatches);
        contextKeys = std::move(settings.contextKeys);
        partPredicates = std::move(settings.partPredicates);
        valPredicates = std::move(settings.valPredicates);
        trackKeys = std::move(settings.trackKeys);
        keysToTrack = std::move(settings.keysToTrack);
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename GraphCollect<K, V, KeyHash, KeyEqual>::GraphSettings GraphCollect<K, V, KeyHash, KeyEqual>::inEveryGroup(
            const GraphSettings& configured, const GraphGroups& graphGroups) const {
        // group by group, each group's entries in their configured order
        const auto perGroup = [&graphGroups](const auto& map) {
            std::remove_cv_t<std::remove_reference_t<decltype(map)>> result;
            for (std::size_t g = 0; g < graphGroups.size(); ++g) {
                for (const auto& [id, value] : map) {
                    GraphId inGroup(g, id.modObj.first, id.modObj.second);
                    if (Base::getGraph(graphGroups, inGroup, false) != nullptr) {
                        result.emplace(std::move(inGroup), value);
                    }
                }
            }
            return result;
        };

        GraphSettings settings;
        settings.keys = perGroup(configured.keys);
        settings.keyMatches = perGroup(configured.keyMatches);
        settings.contextKeys = perGroup(configured.contextKeys);
        settings.partPredicates = perGroup(configured.partPredicates);
        settings.valPredicates = perGroup(configured.valPredicates);
        settings.trackKeys = perGroup(configured.trackKeys);
        settings.keysToTrack = perGroup(configured.keysToTrack);
        return settings;
    }


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename GraphCollect<K, V, KeyHash, KeyEqual>::GraphGroups& GraphCollect<K, V, KeyHash, KeyEqual>::edit(GraphGroups& graphGroups,
                                                                                                             const ModType* modType,
                                                                                                             const std::string& modName) {
        (void)modType;
        (void)modName;
        clear();
        if (!everyGroup) {
            collectAll(graphGroups);
            return graphGroups;
        }

        // run on the per-group copies, and put the configured settings back however the run ends
        GraphSettings configured = takeGraphSettings();
        putGraphSettings(inEveryGroup(configured, graphGroups));
        try {
            collectAll(graphGroups);
        } catch (...) {
            putGraphSettings(std::move(configured));
            throw;
        }

        putGraphSettings(std::move(configured));
        return graphGroups;
    }
}

#endif
