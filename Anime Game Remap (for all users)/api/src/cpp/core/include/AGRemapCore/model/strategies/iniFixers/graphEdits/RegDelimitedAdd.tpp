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

#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegDelimitedAdd.h"

#include <algorithm>
#include <limits>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>


namespace AGRemapCore {

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    RegDelimitedAdd<K, V, KeyHash, KeyEqual>::RegDelimitedAdd(Additions additions, RegMap delimiterRegs,
                                                                 bool pathEndOnlyWhenUndelimited,
                                                                 RegDelimitedAddMode mode,
                                                                 RegMap invalidatorRegs, RegMap coveredRegs):
        additions(std::move(additions)), delimiterRegs(std::move(delimiterRegs)),
        invalidatorRegs(std::move(invalidatorRegs)), coveredRegs(std::move(coveredRegs)),
        pathEndOnlyWhenUndelimited(pathEndOnlyWhenUndelimited), mode(mode) {}

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::vector<long long> RegDelimitedAdd<K, V, KeyHash, KeyEqual>::getDelimiterInds(const ContentPart& part) const {
        std::vector<long long> result;

        for (const auto& [reg, pred] : delimiterRegs) {
            for (const auto& indVal : part.getValsWithInds(reg)) {
                if (!pred || pred(indVal.second)) {
                    result.push_back(indVal.first);
                }
            }
        }

        std::sort(result.begin(), result.end());
        result.erase(std::unique(result.begin(), result.end()), result.end());
        return result;
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    bool RegDelimitedAdd<K, V, KeyHash, KeyEqual>::isPathEnd(const CallGraphType& callGraph, ContentPart* part) {
        // A part that makes a 'run =' call continues at its exit node once the call returns; a part
        // that makes none continues at itself -- exitNodeOf picks the right one. Whichever it is,
        // "nothing more executes" is exactly "that node has no outgoing edge": buildCallGraph gives
        // a section's last parts an edge back to every caller's exit, so only the end of a section
        // nobody runs is left without one
        const auto& forwardEdges = callGraph.forwardEdges();
        auto it = forwardEdges.find(callGraph.exitNodeOf(part));
        return it == forwardEdges.end() || it->second.empty();
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    std::unordered_set<typename RegDelimitedAdd<K, V, KeyHash, KeyEqual>::ContentPart*>
    RegDelimitedAdd<K, V, KeyHash, KeyEqual>::delimitedParts(Graph& graph, const CallGraphType& callGraph) const {
        // Which sections delimit, directly or through a section they run: a fixed point, so a call cycle needs no
        // special case
        std::vector<ContentPart*> reachable;
        std::unordered_map<std::string, bool> sectionDelimits;
        std::unordered_map<std::string, std::unordered_set<std::string>> sectionCalls;
        std::unordered_map<ContentPart*, std::vector<std::string>> partCalls;
        std::unordered_set<ContentPart*> seen;

        auto scan = graph.iterByContentPart();
        while (scan.next()) {
            IterData& scanData = scan.value();
            if (!seen.insert(scanData.part).second) {
                continue;
            }
            reachable.push_back(scanData.part);
            bool& delimits = sectionDelimits[scanData.sectionName];
            delimits = delimits || !getDelimiterInds(*scanData.part).empty();
            for (const V& runVal : scanData.part->getVals(graph.runConfig().runKey)) {
                const std::string callee = graph.runConfig().sectionNameOf(runVal);
                sectionCalls[scanData.sectionName].insert(callee);
                partCalls[scanData.part].push_back(callee);
            }
        }
        auto delimits = [&](const std::string& section) {
            auto it = sectionDelimits.find(section);
            return it != sectionDelimits.end() && it->second;
        };
        for (bool changed = true; changed;) {
            changed = false;
            for (const auto& [section, callees] : sectionCalls) {
                if (!delimits(section) && std::any_of(callees.begin(), callees.end(), delimits)) {
                    sectionDelimits[section] = true;
                    changed = true;
                }
            }
        }

        // A part's end has delimited on some path when the part delimits, a list it runs does, or the end of a node
        // before it has: a MAY analysis over both of its nodes' predecessors, growing to a fixed point. It is not
        // context sensitive -- a list called from a path that delimited counts as delimited for every caller
        std::unordered_set<ContentPart*> result;
        for (ContentPart* part : reachable) {
            const auto& callees = partCalls[part];
            if (!getDelimiterInds(*part).empty() || std::any_of(callees.begin(), callees.end(), delimits)) {
                result.insert(part);
            }
        }
        const auto& backwardEdges = callGraph.backwardEdges();
        for (bool grew = true; grew;) {
            grew = false;
            for (ContentPart* part : reachable) {
                if (result.count(part) != 0) {
                    continue;
                }
                for (bool isExit : {false, true}) {
                    auto backIt = backwardEdges.find(Node{part, isExit});
                    if (backIt == backwardEdges.end()) {
                        continue;
                    }
                    for (const Node& pred : backIt->second) {
                        if (result.count(pred.part) != 0) {
                            result.insert(part);
                            grew = true;
                            break;
                        }
                    }
                    if (result.count(part) != 0) {
                        break;
                    }
                }
            }
        }
        return result;
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void RegDelimitedAdd<K, V, KeyHash, KeyEqual>::addAdditionsAt(ContentPart& part, long long index) const {
        // Front to back at index, index+1, ...: each insertion only shifts what comes after it, so
        // the list ends up in its own order and nothing already in the part moves relative to it
        long long ind = index;
        for (const auto& [key, val] : additions) {
            part.addKVPAt(ind, key, val);
            ++ind;
        }
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename RegDelimitedAdd<K, V, KeyHash, KeyEqual>::Graph&
    RegDelimitedAdd<K, V, KeyHash, KeyEqual>::edit(Graph& graph, const ModType* modType,
                                                    const std::string& modName, const PartFilter& partFilter,
                                                    bool trackKeys, const std::optional<KeySet>& keysToTrack) {
        (void)modName;
        (void)trackKeys;
        (void)keysToTrack;

        if (additions.empty()) {
            return graph;
        }

        std::unique_ptr<CallGraphType> callGraph = graph.buildCallGraph();

        if (mode == RegDelimitedAddMode::PerPath) {
            editPerPath(graph, *callGraph, modType, partFilter);
            return graph;
        }

        // Which paths have delimited by a part's end. Only needed for pathEndOnlyWhenUndelimited (PerPath never reads
        // it), and built BEFORE anything is inserted so it describes the graph as it arrived.
        std::unordered_set<ContentPart*> delimited;
        if (pathEndOnlyWhenUndelimited) {
            delimited = delimitedParts(graph, *callGraph);
        }

        if (mode == RegDelimitedAddMode::PerBindingGeneration) {
            editPerGeneration(graph, *callGraph, modType, partFilter, delimited);
            return graph;
        }

        // The walk starts from the roots and follows 'run =' calls, so a part nobody can reach is
        // never touched; a part reachable more than one way is edited once
        std::unordered_set<ContentPart*> visited;

        auto walk = graph.iterByContentPart();
        while (walk.next()) {
            IterData& iterData = walk.value();
            ContentPart* part = iterData.part;
            if (!visited.insert(part).second) {
                continue;
            }

            std::vector<long long> insertInds = getDelimiterInds(*part);
            // A path that has delimited -- here, in a list it ran, or before -- already had its additions placed
            // before those delimiters, and one more at its end would be a surplus call
            if (isPathEnd(*callGraph, part) && !(pathEndOnlyWhenUndelimited && delimited.count(part) != 0)) {
                insertInds.push_back(static_cast<long long>(part->size()));
            }
            if (insertInds.empty()) {
                continue;
            }

            std::optional<OrderRanges> allowed;
            if (partFilter) {
                allowed = partFilter(iterData, modType, nullptr);
            }

            // Back to front, so an insertion never shifts the indices of the ones still to come
            for (auto it = insertInds.rbegin(); it != insertInds.rend(); ++it) {
                if (allowed.has_value() && !allowed->has(*it)) {
                    continue;
                }
                addAdditionsAt(*part, *it);
            }
        }

        return graph;
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void RegDelimitedAdd<K, V, KeyHash, KeyEqual>::editPerPath(Graph& graph, const CallGraphType& callGraph,
                                                                 const ModType* modType, const PartFilter& partFilter) {
        // ONCE PER PATH, at the frontier of the region nothing has delimited yet.
        //
        // The unit is a SEGMENT: a part is split at each of its `run =` lines into a list of this graph that can
        // delimit, so a part with n such calls is n + 1 segments, run in order with each callee in between -- segment k
        // runs into the callee of call k, whose last parts return into segment k + 1. A `run =` to a list outside the
        // graph (TexFx, a fix library), or to one no path through which delimits (a list that only binds), splits
        // nothing: it is a plain line of the part. Reading a calling part as one node, or as two (before and after its
        // first call, with every callee in parallel), placed the addition behind a draw between two calls, and once in
        // EACH of two lists that both draw; following a call into a list that only binds made the list's entry dirty
        // on every path once one call of it came after a draw, and pulled the addition in front of the first call.
        //
        // Three analyses over the segments, each to a fixed point:
        //
        //   clean(s)         -- MUST: on every path reaching s, no accepted delimiter has executed yet (optimistic
        //                       start, only ever cleared, so a `run =` cycle converges to "clean" rather than to nothing)
        //   delimitsAhead(s) -- MAY: on some path from s, an accepted delimiter still executes
        //   covered(s)       -- MAY: on some path reaching s, a segment before it takes the addition
        //
        // The candidates are the clean segments; they form a prefix of every path, so a path leaves them once. A
        // candidate takes the addition only where no path reaching it has one already, so no path takes two -- not on
        // a path joined by a caller the part filter refused, and not on a cycle (a position a path reaches twice before
        // any delimiter takes none: it would run once per pass). Such a candidate hands the addition back to the steps
        // leading into it that no path has served, so the paths through them still take one.
        std::vector<ContentPart*> reachable;
        std::unordered_map<ContentPart*, IterData> iterDataOf;
        auto scan = graph.iterByContentPart();
        while (scan.next()) {
            IterData& scanData = scan.value();
            if (iterDataOf.emplace(scanData.part, scanData).second) {
                reachable.push_back(scanData.part);
            }
        }

        // How control moves through each section of the graph alone
        std::unordered_map<std::string, std::vector<ContentPart*>> entriesOf;
        std::unordered_set<std::string> passThrough;
        std::unordered_map<ContentPart*, std::vector<ContentPart*>> within;
        std::unordered_set<ContentPart*> endParts;
        for (const auto& entry : iterDataOf) {
            const std::string& section = entry.second.sectionName;
            if (entriesOf.count(section) != 0) {
                continue;
            }
            auto* found = graph.getSection(section, false);
            if (found == nullptr) {
                continue;
            }
            typename Graph::SectionFlow flow = Graph::computeSectionFlow(found->parts());
            entriesOf[section] = flow.entries;
            if (flow.passThrough) {
                passThrough.insert(section);
            }
            endParts.insert(flow.ends.begin(), flow.ends.end());
            for (const auto& preds : flow.predecessors) {
                for (ContentPart* pred : preds.second) {
                    within[pred].push_back(preds.first);
                }
            }
        }

        // a part's own delimiters, in order
        std::unordered_map<ContentPart*, std::vector<long long>> delimiterInds;
        for (ContentPart* part : reachable) {
            delimiterInds[part] = getDelimiterInds(*part);
        }

        // Each part's calls into the graph, in order
        const K& runKey = graph.runConfig().runKey;
        std::unordered_map<ContentPart*, std::vector<std::pair<long long, std::string>>> calls;
        for (ContentPart* part : reachable) {
            auto& found = calls[part];
            for (const auto& indVal : part->getValsWithInds(runKey)) {
                const std::string callee = graph.runConfig().sectionNameOf(indVal.second);
                if (entriesOf.count(callee) != 0) {
                    found.emplace_back(indVal.first, callee);
                }
            }
            std::sort(found.begin(), found.end());
        }

        // The lists some path through which delimits: one holding a delimiter, or calling such a list
        std::unordered_set<std::string> delimitingLists;
        for (bool changed = true; changed;) {
            changed = false;
            for (ContentPart* part : reachable) {
                const std::string& section = iterDataOf.at(part).sectionName;
                if (delimitingLists.count(section) != 0) {
                    continue;
                }
                bool delimits = !delimiterInds[part].empty();
                for (const auto& call : calls[part]) {
                    delimits = delimits || delimitingLists.count(call.second) != 0;
                }
                if (delimits) {
                    delimitingLists.insert(section);
                    changed = true;
                }
            }
        }

        // A call into a list that cannot delimit is a plain line: keep only the others, and only the sections the
        // roots reach through them (a list reached only by plain lines is never entered as a list of its own)
        const std::unordered_set<ContentPart*>& roots = callGraph.rootNodes();
        for (ContentPart* part : reachable) {
            auto& found = calls[part];
            found.erase(std::remove_if(found.begin(), found.end(), [&](const std::pair<long long, std::string>& call) {
                return delimitingLists.count(call.second) == 0;
            }), found.end());
        }
        std::unordered_set<std::string> entered;
        for (ContentPart* part : reachable) {
            if (roots.count(part) != 0) {
                entered.insert(iterDataOf.at(part).sectionName);
            }
        }
        for (bool changed = true; changed;) {
            changed = false;
            for (ContentPart* part : reachable) {
                if (entered.count(iterDataOf.at(part).sectionName) == 0) {
                    continue;
                }
                for (const auto& call : calls[part]) {
                    changed = entered.insert(call.second).second || changed;
                }
            }
        }
        reachable.erase(std::remove_if(reachable.begin(), reachable.end(), [&](ContentPart* part) {
            return entered.count(iterDataOf.at(part).sectionName) == 0;
        }), reachable.end());

        // The segments the calls cut a part into: segment k holds the lines after call k - 1 and before call k, so it
        // ends at call k's `run =` (the last one at the part's end)
        std::unordered_map<std::string, std::vector<std::pair<ContentPart*, std::size_t>>> callSites;
        for (ContentPart* part : reachable) {
            const auto& found = calls[part];
            for (std::size_t i = 0; i < found.size(); ++i) {
                callSites[found[i].second].emplace_back(part, i);
            }
        }

        using Seg = std::pair<ContentPart*, std::size_t>;
        struct SegHash {
            std::size_t operator()(const Seg& seg) const {
                return std::hash<const void*>()(seg.first) ^ (seg.second * 0x9e3779b97f4a7c15ULL);
            }
        };
        using SegMap = std::unordered_map<Seg, std::vector<Seg>, SegHash>;

        auto segEnd = [&](const Seg& seg) {
            const auto& found = calls[seg.first];
            return seg.second < found.size() ? found[seg.second].first : static_cast<long long>(seg.first->size());
        };
        auto segStart = [&](const Seg& seg) {
            return seg.second == 0 ? std::numeric_limits<long long>::min() : calls[seg.first][seg.second - 1].first;
        };
        auto firstDelimiter = [&](const Seg& seg) -> std::optional<long long> {
            const long long from = segStart(seg), to = segEnd(seg);
            for (long long ind : delimiterInds[seg.first]) {
                if (ind > from && ind < to) {
                    return ind;
                }
            }
            return std::nullopt;
        };

        // The edges. A segment before a call runs into the callee's entries -- and, where a path can run none of the
        // callee, straight on into the next segment. A part's last segment runs into the parts after it in its
        // section, and, from a part a path can end its section at, back into the segment after every call of it.
        std::vector<Seg> segs;
        SegMap forward, backward;
        std::unordered_map<Seg, Seg, SegHash> skipEdge;    // a call that can return at once
        for (ContentPart* part : reachable) {
            const auto& found = calls[part];
            for (std::size_t k = 0; k <= found.size(); ++k) {
                segs.emplace_back(part, k);
            }
            for (std::size_t k = 0; k < found.size(); ++k) {
                for (ContentPart* entry : entriesOf[found[k].second]) {
                    forward[Seg{part, k}].emplace_back(entry, 0);
                }
                if (passThrough.count(found[k].second) != 0) {
                    forward[Seg{part, k}].emplace_back(part, k + 1);
                    skipEdge.emplace(Seg{part, k}, Seg{part, k + 1});
                }
            }
            const Seg last{part, found.size()};
            for (ContentPart* next : within[part]) {
                forward[last].emplace_back(next, 0);
            }
            if (endParts.count(part) != 0) {
                for (const auto& site : callSites[iterDataOf.at(part).sectionName]) {
                    forward[last].emplace_back(site.first, site.second + 1);
                }
            }
        }
        for (const auto& edges : forward) {
            for (const Seg& to : edges.second) {
                backward[to].push_back(edges.first);
            }
        }
        auto edgesOf = [](const SegMap& edges, const Seg& seg) -> const std::vector<Seg>& {
            static const std::vector<Seg> none;
            auto it = edges.find(seg);
            return it == edges.end() ? none : it->second;
        };

        auto delimits = [&](const Seg& seg) {
            return firstDelimiter(seg).has_value();
        };

        // clean: a root is reached from the start, where nothing has delimited, so only its predecessors in the graph
        // can make it dirty -- the part after a root section's leading `if` follows the `if`'s draws
        std::unordered_map<Seg, bool, SegHash> clean;
        for (const Seg& seg : segs) {
            clean[seg] = true;
        }
        for (bool changed = true; changed;) {
            changed = false;
            for (const Seg& seg : segs) {
                if (!clean[seg]) {
                    continue;
                }
                for (const Seg& pred : edgesOf(backward, seg)) {
                    if (!clean[pred] || delimits(pred)) {
                        clean[seg] = false;
                        changed = true;
                        break;
                    }
                }
            }
        }

        // delimitsAhead: on SOME path from the segment, an accepted delimiter still executes (its own included)
        std::unordered_map<Seg, bool, SegHash> delimitsAhead;
        for (const Seg& seg : segs) {
            delimitsAhead[seg] = delimits(seg);
        }
        for (bool changed = true; changed;) {
            changed = false;
            for (const Seg& seg : segs) {
                if (delimitsAhead[seg]) {
                    continue;
                }
                for (const Seg& next : edgesOf(forward, seg)) {
                    if (delimitsAhead[next]) {
                        delimitsAhead[seg] = true;
                        changed = true;
                        break;
                    }
                }
            }
        }

        // mustInsert: a clean segment that has to take the addition. One holding a delimiter takes it before the first;
        // one holding none takes it at its end, and only where no position further along serves the path leaving it:
        // it ends a path, or a way on is not clean.
        //
        // A way on left dirty only by the OTHER paths joining it asks for the addition here only when the path leaving
        // through it still delimits, or when this segment has no clean way on to carry its path: a segment beside a
        // clean way on that draws (a branch's `if vs != ...` gate, its body taking the addition) need not serve the
        // gate skipped, whose way back to the caller joins the branches that drew; but a segment whose every way on is
        // dirty is the last place its path can take the addition (a merged master's `handling = skip` branch,
        // returning to a caller the drawing branches made dirty).
        //
        // THE EDGE PAST A CALL a path can run none of (an `if` chain with no `else`) is a path through no draw, not a
        // way out of the clean region: read as one, the segment took the addition before its `run =` -- before every
        // branch's binding -- and covered the branches (every merged master's CommandList). Such a path takes nothing.
        auto mustInsert = [&](const Seg& seg) {
            if (!clean[seg]) {
                return false;
            }
            if (delimits(seg)) {
                return true;
            }

            std::vector<Seg> ways = edgesOf(forward, seg);
            auto skipIt = skipEdge.find(seg);
            if (skipIt != skipEdge.end()) {
                ways.erase(std::remove(ways.begin(), ways.end(), skipIt->second), ways.end());
            }
            if (ways.empty()) {
                return true;        // a real path end
            }

            const bool cleanWayOn = std::any_of(ways.begin(), ways.end(), [&](const Seg& way) { return clean[way]; });
            return std::any_of(ways.begin(), ways.end(), [&](const Seg& way) {
                return !clean[way] && (delimitsAhead[way] || !cleanWayOn);
            });
        };

        // Where a segment inserts, and whether the part filter allows it there. A segment the filter refuses takes no
        // addition: a path through it takes one further on only where no other path joining it has one already.
        auto insertAt = [&](const Seg& seg) {
            const std::optional<long long> first = firstDelimiter(seg);
            return first.has_value() ? *first : segEnd(seg);
        };
        auto allowed = [&](const Seg& seg) {
            if (!partFilter) {
                return true;
            }
            const OrderRanges ranges = partFilter(iterDataOf.at(seg.first), modType, nullptr);
            return ranges.has(insertAt(seg));
        };
        std::unordered_map<Seg, bool, SegHash> inserts;
        for (const Seg& seg : segs) {
            inserts[seg] = mustInsert(seg) && allowed(seg);
        }

        // covered: the addition has already landed on some path reaching the segment. A segment that inserts covers
        // everything after it, which is what stops the header of a section whose draws are all in independent `if`
        // blocks from ALSO inserting inside each of them -- and a segment some path reaches with the addition already
        // placed takes none, since on that path it would be a second.
        //
        // A segment that would insert but is covered on only SOME of the paths reaching it hands the addition back to
        // each predecessor no path reaching it has served: that predecessor takes it at its end (before its `run =`),
        // which serves its own path into the segment and no other (a list called from inside one root's skippable `if`,
        // which the root's header serves, and from a second root, which takes it before its call). A predecessor the
        // part filter refuses leaves its path with none.
        std::unordered_map<Seg, bool, SegHash> covered;
        auto computeCovered = [&]() {
            for (const Seg& seg : segs) {
                covered[seg] = false;
            }
            for (bool changed = true; changed;) {
                changed = false;
                for (const Seg& seg : segs) {
                    if (covered[seg]) {
                        continue;
                    }
                    for (const Seg& pred : edgesOf(backward, seg)) {
                        if (covered[pred] || inserts[pred]) {
                            covered[seg] = true;
                            changed = true;
                            break;
                        }
                    }
                }
            }
        };
        for (bool handed = true; handed;) {
            handed = false;
            computeCovered();
            for (const Seg& seg : segs) {
                if (!inserts[seg] || !covered[seg]) {
                    continue;
                }
                for (const Seg& pred : edgesOf(backward, seg)) {
                    if (!covered[pred] && !inserts[pred] && allowed(pred)) {   // clean, holding no delimiter: at its end
                        inserts[pred] = true;
                        handed = true;
                    }
                }
            }
        }

        // Back to front within each part, so an insertion never shifts the indices of the ones still to come
        for (ContentPart* part : reachable) {
            std::vector<long long> at;
            for (std::size_t k = 0; k <= calls[part].size(); ++k) {
                const Seg seg{part, k};
                if (inserts[seg] && !covered[seg]) {
                    at.push_back(insertAt(seg));
                }
            }
            std::sort(at.begin(), at.end());
            for (auto it = at.rbegin(); it != at.rend(); ++it) {
                addAdditionsAt(*part, *it);
            }
        }
    }

    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    void RegDelimitedAdd<K, V, KeyHash, KeyEqual>::editPerGeneration(Graph& graph, const CallGraphType& callGraph,
                                                                       const ModType* modType,
                                                                       const PartFilter& partFilter,
                                                                       const std::unordered_set<ContentPart*>& delimited) {
        // ONCE PER BINDING GENERATION.
        //
        // A generation opens at an invalidator, is served by the addition (or by a coveredRegs
        // occurence the mod wrote itself) and is consumed by a delimiter. Two of them can sit in one
        // part -- bind, draw, bind, draw -- so unlike editPerPath, whose unit is a part's run between two
        // calls, the unit here is a position within a part, and the call graph only carries the state
        // BETWEEN parts.
        //
        // Live state is a single bool: "a generation has opened and nothing has served it yet".
        const auto& forwardEdges = callGraph.forwardEdges();
        const auto& backwardEdges = callGraph.backwardEdges();

        // Every accepted occurence of one RegMap in a part, by insertion order index.
        auto indsOf = [&](const ContentPart& part, const RegMap& regs) {
            std::vector<long long> result;
            for (const auto& regEntry : regs) {
                for (const auto& indVal : part.getValsWithInds(regEntry.first)) {
                    if (!regEntry.second || regEntry.second(indVal.second)) {
                        result.push_back(indVal.first);
                    }
                }
            }

            std::sort(result.begin(), result.end());
            result.erase(std::unique(result.begin(), result.end()), result.end());
            return result;
        };

        // Each part's events, in order: (index, kind)
        constexpr int Opens = 0;      // an invalidator
        constexpr int Serves = 1;     // a coveredRegs occurence
        constexpr int Consumes = 2;   // a delimiter
        std::vector<ContentPart*> reachable;
        std::unordered_map<ContentPart*, IterData> iterDataOf;
        std::unordered_map<ContentPart*, std::vector<std::pair<long long, int>>> events;

        auto scan = graph.iterByContentPart();
        while (scan.next()) {
            IterData& scanData = scan.value();
            if (iterDataOf.find(scanData.part) != iterDataOf.end()) {
                continue;
            }

            iterDataOf.emplace(scanData.part, scanData);
            reachable.push_back(scanData.part);
            auto& partEvents = events[scanData.part];
            for (long long ind : indsOf(*scanData.part, invalidatorRegs)) {
                partEvents.emplace_back(ind, Opens);
            }
            for (long long ind : indsOf(*scanData.part, coveredRegs)) {
                partEvents.emplace_back(ind, Serves);
            }
            for (long long ind : getDelimiterInds(*scanData.part)) {
                partEvents.emplace_back(ind, Consumes);
            }
            std::sort(partEvents.begin(), partEvents.end());
        }

        // WHERE A PART CALLS INTO THIS GRAPH, the call splits it in two: what comes before the `run =` runs
        // on the way INTO the callee, and what comes after it runs once the callee has RETURNED, from the
        // state the callee left. Reading the whole part as one walk, as this pass did until 2026-11-27,
        // made a path ending right after the call blind to everything the callee did: a merged master
        // whose CommandList keeps the mod's own ORFix in each branch got another after the `run =`,
        // which undoes it (NeuvilletteMelusent -> Neuvillette). A `run =` to a list outside the graph
        // (ORFix itself, TexFx) splits nothing -- it is a covered line or nothing at all. A part with SEVERAL
        // such calls is split at each (`calls`); the rules for what crosses a call are on the helpers below.
        std::unordered_set<std::string> sectionsInGraph;
        for (const auto& entry : iterDataOf) {
            sectionsInGraph.insert(entry.second.sectionName);
        }
        const K& runKey = graph.runConfig().runKey;
        // each part's internal `run =` lines, in order, with the section each calls
        std::unordered_map<ContentPart*, std::vector<std::pair<long long, std::string>>> calls;
        for (ContentPart* part : reachable) {
            for (const auto& indVal : part->getValsWithInds(runKey)) {
                const std::string callee = graph.runConfig().sectionNameOf(indVal.second);
                if (sectionsInGraph.count(callee) != 0) {
                    calls[part].emplace_back(indVal.first, callee);
                }
            }
            auto callsIt = calls.find(part);
            if (callsIt != calls.end()) {
                std::sort(callsIt->second.begin(), callsIt->second.end());
            }
        }
        // the lists a path can run none of (only `if` blocks it can skip): a call into one returns at once
        std::unordered_set<std::string> passThrough;
        for (const std::string& section : sectionsInGraph) {
            auto* found = graph.getSection(section, false);
            if (found != nullptr && Graph::computeSectionFlow(found->parts()).passThrough) {
                passThrough.insert(section);
            }
        }
        constexpr long long Before = std::numeric_limits<long long>::min();
        constexpr long long After = std::numeric_limits<long long>::max();

        // Walking the events of a part in [from, to) from an incoming state: where the addition has to
        // go, and what state leaves. Shared by the analysis and the insertion pass so the two cannot
        // disagree.
        //
        // No invalidator anywhere in the graph means the whole path is one generation, which is
        // PerPath -- entering live is then the right start, and the first delimiter takes the
        // addition.
        auto walkPart = [&](ContentPart* part, bool liveIn, long long from, long long to, std::vector<long long>* inserts) {
            bool live = liveIn;
            for (const auto& event : events[part]) {
                if (event.first < from || event.first >= to) {
                    continue;
                }
                if (event.second == Opens) {
                    live = true;
                } else if (event.second == Serves) {
                    live = false;
                } else if (live) {
                    // as late as possible: immediately before the delimiter that consumes it
                    if (inserts != nullptr) {
                        inserts->push_back(event.first);
                    }
                    live = false;
                }
            }
            return live;
        };
        // lastEventBefore: the index of a part's last event before 'to' (-1 for none)
        auto lastEventBefore = [&](ContentPart* part, long long to) {
            long long last = -1;
            for (const auto& event : events[part]) {
                if (event.first >= to) {
                    break;
                }
                last = event.first;
            }
            return last;
        };
        // firstEventIn: the kind of a part's first event in [from, to) (-1 for none)
        auto firstEventIn = [&](ContentPart* part, long long from, long long to) {
            for (const auto& event : events[part]) {
                if (event.first >= to) {
                    break;
                }
                if (event.first >= from) {
                    return event.second;
                }
            }
            return -1;
        };

        // The MUST analysis: live on entry to a node only when every path in says so. Optimistic
        // start (everything live, roots live) with a fixpoint, the same shape editPerPath's two
        // analyses use, so a `run =` cycle converges instead of needing a special case.
        //
        // liveIn is the state entering a part; returnAfter[part][i] the state the rest of a calling part
        // continues from once the callee of its call i returns.
        std::unordered_map<ContentPart*, bool> liveIn;
        std::unordered_map<ContentPart*, std::vector<bool>> returnAfter;
        for (ContentPart* part : reachable) {
            liveIn[part] = true;
            auto callsIt = calls.find(part);
            if (callsIt != calls.end()) {
                returnAfter[part] = std::vector<bool>(callsIt->second.size(), true);
            }
        }
        auto sectionOf = [&](ContentPart* part) -> const std::string* {
            auto it = iterDataOf.find(part);
            return it == iterDataOf.end() ? nullptr : &it->second.sectionName;
        };

        // atCall: the state at a part's `run =` of index 'call' -- up to its first internal call from the state
        // entering the part, after each later one from what the PREVIOUS call's callee returned (a binding
        // between two calls opens a generation the second callee's draw must serve)
        auto atCall = [&](ContentPart* part, std::size_t call, std::vector<long long>* inserts) {
            const auto& found = calls.at(part);
            if (call == 0) {
                return walkPart(part, liveIn[part], Before, found[0].first, inserts);
            }
            return walkPart(part, returnAfter[part][call - 1], found[call - 1].first + 1, found[call].first, inserts);
        };

        // calleeLive: whether the callee of a part's call 'call' is entered live (its entry parts, the part's entry
        // node leads to)
        auto calleeLive = [&](ContentPart* part, std::size_t call) {
            const std::string& callee = calls.at(part)[call].second;
            auto it = forwardEdges.find(Node{part, false});
            bool live = true;
            if (it != forwardEdges.end()) {
                for (const Node& next : it->second) {
                    const std::string* section = sectionOf(next.part);
                    if (!next.isExit && section != nullptr && *section == callee && liveIn.find(next.part) != liveIn.end()) {
                        live = live && liveIn[next.part];
                    }
                }
            }
            return live;
        };

        // leaves: what leaves a node towards 'into' -- an entry node, the state at EVERY `run =` of the part that
        // calls 'into', live only when each is (a callee called twice is served before the first call, never
        // inside itself, where the second call would run the addition again); the whole part when it calls
        // nothing in the graph; an exit node, the rest of the part from what its last call's callee returned
        auto leaves = [&](const Node& node, ContentPart* into) {
            auto callsIt = calls.find(node.part);
            if (callsIt == calls.end()) {
                return walkPart(node.part, liveIn[node.part], Before, After, nullptr);
            }
            if (node.isExit) {
                return walkPart(node.part, returnAfter[node.part].back(), callsIt->second.back().first + 1, After, nullptr);
            }
            const std::string* intoSection = into == nullptr ? nullptr : sectionOf(into);
            bool live = true, matched = false;
            for (std::size_t i = 0; intoSection != nullptr && i < callsIt->second.size(); ++i) {
                if (callsIt->second[i].second == *intoSection) {
                    matched = true;
                    live = live && atCall(node.part, i, nullptr);
                }
            }
            return matched ? live : atCall(node.part, 0, nullptr);
        };

        // enteredLive: a part's call 'call' enters its callee live -- the part is live at the `run =` and so is
        // every other way into the callee
        auto enteredLive = [&](ContentPart* part, std::size_t call) {
            return atCall(part, call, nullptr) && calleeLive(part, call);
        };

        // A ROOT ENTERS LIVE, deliberately: with no invalidatorRegs that is what makes the whole
        // path one generation, which is the documented "this mode is PerPath then". It also keeps
        // the two modes agreeing on a path that DRAWS before it binds anything -- PerPath puts its
        // one call before that first draw, and so does this.
        const std::unordered_set<ContentPart*>& roots = callGraph.rootNodes();
        auto anyPredLeavesServed = [&](const Node& node) {
            auto backIt = backwardEdges.find(node);
            if (backIt == backwardEdges.end()) {
                return false;
            }
            for (const Node& pred : backIt->second) {
                if (liveIn.find(pred.part) == liveIn.end()) {
                    continue;   // a part outside the graph's reachable parts (an external command list)
                }
                if (!leaves(pred, node.part)) {
                    return true;
                }
            }
            return false;
        };
        bool changed = true;
        while (changed) {
            changed = false;
            for (ContentPart* part : reachable) {
                if (liveIn[part] && roots.count(part) == 0 && anyPredLeavesServed(Node{part, false})) {
                    liveIn[part] = false;
                    changed = true;
                }
                // What each call's callee returns: the must over the ends of that callee the part's exit node is
                // reached from -- and a callee that never returns keeps the state the call entered it with
                auto callsIt = calls.find(part);
                if (callsIt == calls.end()) {
                    continue;
                }
                auto backIt = backwardEdges.find(Node{part, true});
                for (std::size_t i = 0; i < callsIt->second.size(); ++i) {
                    if (!returnAfter[part][i]) {
                        continue;
                    }
                    bool returnsSeen = false, served = false;
                    // a path through a list that runs none of it returns the state at the `run =`
                    if (passThrough.count(callsIt->second[i].second) != 0) {
                        returnsSeen = true;
                        served = !atCall(part, i, nullptr);
                    }
                    if (backIt != backwardEdges.end()) {
                        for (const Node& pred : backIt->second) {
                            const std::string* section = sectionOf(pred.part);
                            if (section == nullptr || *section != callsIt->second[i].second) {
                                continue;
                            }
                            returnsSeen = true;
                            served = served || !leaves(pred, part);
                        }
                    }
                    if (!returnsSeen) {
                        served = !enteredLive(part, i);
                    }
                    if (served) {
                        returnAfter[part][i] = false;
                        changed = true;
                    }
                }
            }
        }

        // passes: what becomes of a generation live at a point. DRAWN where it reaches a delimiter, a `run =` into
        // the graph (the call is the safe side) or the end of its section (it is handed back to a caller) before
        // anything opens a generation of its own or serves one; ENDED where it reaches the end of a path with nothing;
        // NOT otherwise. A MAY analysis from below, growing to a fixed point (Not < Ended < Drawn): a point with no
        // event of its own passes the way its best successor does. The limit it leaves: a list with an `if` / `else`
        // around its first draw, where one branch rebinds, passes -- so a caller live at its `run =` takes a call
        // there while another caller has served it, and the rebinding branch then draws that call's bindings under its
        // own (no single position serves both branches).
        constexpr int Not = 0;
        constexpr int Ended = 1;
        constexpr int Drawn = 2;
        std::unordered_map<ContentPart*, int> passes;   // a generation live entering the part
        for (ContentPart* part : reachable) {
            passes[part] = Not;
        }
        // a generation live at index 'from' of 'part'
        auto passesFrom = [&](ContentPart* part, long long from) {
            long long to = After;
            auto callsIt = calls.find(part);
            if (callsIt != calls.end()) {
                for (const auto& call : callsIt->second) {
                    if (call.first >= from) {
                        to = call.first;
                        break;
                    }
                }
            }
            const int kind = firstEventIn(part, from, to);
            if (kind == Consumes || (kind == -1 && to != After)) {
                return Drawn;
            }
            if (kind != -1) {
                return Not;
            }
            auto it = forwardEdges.find(callGraph.exitNodeOf(part));
            if (it == forwardEdges.end() || it->second.empty()) {
                return Ended;
            }
            int best = Not;
            for (const Node& next : it->second) {
                auto passesIt = passes.find(next.part);
                best = std::max(best, next.isExit || passesIt == passes.end() ? Drawn : passesIt->second);
            }
            return best;
        };
        for (bool grew = true; grew;) {
            grew = false;
            for (ContentPart* part : reachable) {
                const int p = passesFrom(part, Before);
                if (p > passes[part]) {
                    passes[part] = p;
                    grew = true;
                }
            }
        }
        auto calleePasses = [&](ContentPart* part, std::size_t call) {
            const std::string& callee = calls.at(part)[call].second;
            auto it = forwardEdges.find(Node{part, false});
            bool found = false;
            if (it != forwardEdges.end()) {
                for (const Node& next : it->second) {
                    const std::string* section = sectionOf(next.part);
                    if (!next.isExit && section != nullptr && *section == callee) {
                        found = true;
                        if (passes[next.part] != Not) {
                            return true;
                        }
                    }
                }
            }
            return !found;
        };

        // needsCallBefore: the addition goes just before a part's call 'call' where the part is live at the `run =`,
        // the callee is entered served (another way in served it) and draws -- or hands back -- what the part bound
        auto needsCallBefore = [&](ContentPart* part, std::size_t call, std::vector<long long>* inserts) {
            return atCall(part, call, inserts) && !calleeLive(part, call) && calleePasses(part, call);
        };

        // joinsServed: a generation live at a part's end where EVERY way on is entered served (another path served
        // it) and still draws it -- or ends it, where the path-end rule would add for it: the addition goes at the
        // part's end, which is where the paths still differ (a branch that rebinds after the mod's own call, joining
        // the path that skips it). A way on entered live, one that rebinds first, or a list outside the graph leaves
        // it alone: a position there would serve some path twice.
        auto joinsServed = [&](ContentPart* part) {
            auto it = forwardEdges.find(callGraph.exitNodeOf(part));
            if (it == forwardEdges.end() || it->second.empty()) {
                return false;
            }
            for (const Node& next : it->second) {
                int p = Drawn;
                if (!next.isExit) {
                    auto liveIt = liveIn.find(next.part);
                    if (liveIt == liveIn.end() || liveIt->second) {
                        return false;
                    }
                    p = passes[next.part];
                } else {
                    // back in a caller: the rest after each of its calls of this part's section
                    auto callsIt = calls.find(next.part);
                    const std::string* section = sectionOf(part);
                    bool matched = false;
                    for (std::size_t i = 0; callsIt != calls.end() && section != nullptr && i < callsIt->second.size(); ++i) {
                        if (callsIt->second[i].second != *section) {
                            continue;
                        }
                        if (returnAfter[next.part][i]) {
                            return false;
                        }
                        matched = true;
                        p = std::min(p, passesFrom(next.part, callsIt->second[i].first + 1));
                    }
                    if (!matched) {
                        return false;
                    }
                }
                if (p == Not || (p == Ended && pathEndOnlyWhenUndelimited && delimited.count(part) != 0)) {
                    return false;
                }
            }
            return true;
        };

        for (ContentPart* part : reachable) {
            std::optional<OrderRanges> allowed;
            if (partFilter) {
                auto iterIt = iterDataOf.find(part);
                if (iterIt != iterDataOf.end()) {
                    allowed = partFilter(iterIt->second, modType, nullptr);
                }
            }

            std::vector<long long> inserts;
            bool liveOut;
            auto callsIt = calls.find(part);
            if (callsIt == calls.end()) {
                liveOut = walkPart(part, liveIn[part], Before, After, &inserts);
            } else {
                // up to the first call, between each two, and after the last -- and before a call `needsCallBefore`
                // picks, the addition: at the `run =`, else the latest position the part filter allows after the
                // segment's last event (where it allows none, the addition is not made). With no invalidator a
                // binding is no event, so the call is never moved back: it could land before the binding it serves
                const auto& found = callsIt->second;
                for (std::size_t i = 0; i < found.size(); ++i) {
                    if (!needsCallBefore(part, i, &inserts)) {
                        continue;
                    }
                    long long at = found[i].first;
                    const long long lowest = std::max(i == 0 ? 0LL : found[i - 1].first + 1, lastEventBefore(part, at) + 1);
                    while (!invalidatorRegs.empty() && allowed.has_value() && !allowed->has(at) && at > lowest) {
                        --at;
                    }
                    inserts.push_back(at);
                }
                liveOut = walkPart(part, returnAfter[part].back(), found.back().first + 1, After, &inserts);
            }

            // A generation still live where a path ENDS was never consumed by a delimiter. It still needs its
            // addition -- the draw may be in a section outside this graph -- unless the caller asked for the
            // addition only on an undelimited path and this one has delimited. One still live where it joins
            // paths that were served takes it at the part's end (joinsServed)
            if (liveOut && (isPathEnd(callGraph, part) ? !(pathEndOnlyWhenUndelimited && delimited.count(part) != 0)
                                                       : joinsServed(part))) {
                inserts.push_back(static_cast<long long>(part->size()));
            }

            if (inserts.empty()) {
                continue;
            }

            // Back to front, so an insertion never shifts the indices of the ones still to come
            for (auto it = inserts.rbegin(); it != inserts.rend(); ++it) {
                if (allowed.has_value() && !allowed->has(*it)) {
                    continue;
                }
                addAdditionsAt(*part, *it);
            }
        }
    }
}
