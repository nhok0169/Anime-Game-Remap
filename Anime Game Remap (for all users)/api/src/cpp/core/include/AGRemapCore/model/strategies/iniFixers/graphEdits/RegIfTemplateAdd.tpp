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

#ifndef AGRemapCore_RegIfTemplateAdd_TPP
#define AGRemapCore_RegIfTemplateAdd_TPP

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <vector>

#include "AGRemapCore/model/iftemplate/IfPredPart.h"
#include "AGRemapCore/model/strategies/iniFixers/GraphEditVariables.h"
#include "AGRemapCore/model/strategies/iniFixers/graphEdits/RegFillMissing.h"
#include "AGRemapCore/tools/StringTools.h"
#include "AGRemapCore/tools/z3/Z3Context.h"


namespace AGRemapCore {
    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    RegIfTemplateAdd<K, V, KeyHash, KeyEqual>::RegIfTemplateAdd(const Section* ifTemplate, Position position, K key, bool everySection):
        ifTemplate(ifTemplate), position(position), key(std::move(key)), everySection(everySection) {}


    template <typename K, typename V, typename KeyHash, typename KeyEqual>
    typename RegIfTemplateAdd<K, V, KeyHash, KeyEqual>::Graph&
    RegIfTemplateAdd<K, V, KeyHash, KeyEqual>::edit(Graph& graph, const ModType* modType, const std::string& modName,
                                                      const PartFilter& partFilter, bool trackKeys,
                                                      const std::optional<KeySet>& keysToTrack) {
        (void)modName;
        (void)keysToTrack;

        // templateVariable: this run's template, in place of the given one
        const Section* added = ifTemplate;
        if (!templateVariable.empty()) {
            added = this->runVariables == nullptr ? nullptr : this->runVariables->template find<Section>(templateVariable);
        }
        if (added == nullptr || added->parts().empty()) {
            return graph;
        }

        // the template's `if` lines are re-parsed under the GRAPH's context: predicates of two
        // contexts must never meet in one section (Z3Predicate_MemberOrder_test)
        std::optional<Z3Context> fallbackZ3Ctx;
        Z3Context* z3Ctx = graph.z3Ctx();
        if (z3Ctx == nullptr) {
            fallbackZ3Ctx.emplace();
            z3Ctx = &(*fallbackZ3Ctx);
        }

        std::vector<std::string> names;
        if (everySection) {
            for (const auto& entry : graph.sections()) {
                names.push_back(entry.first);
            }
            std::sort(names.begin(), names.end());
        } else {
            names = graph.roots();
        }

        // the template's parts, shifted to 'depth' -- and, around 'wrapped', that KVP first in the body of its first `if`
        // (after them all, with no `if`)
        const auto templateParts = [added, z3Ctx](int depth, const std::pair<K, V>* wrapped) {
            std::vector<std::unique_ptr<IfTemplatePart>> block;
            int open = 0;
            bool pending = false, placed = wrapped == nullptr;
            for (const auto& part : added->parts()) {
                if (const auto* content = dynamic_cast<const ContentPart*>(part.get())) {
                    if (pending) {
                        // the first `if`'s body: the KVP goes first in it
                        std::vector<std::pair<K, V>> entries{*wrapped};
                        const std::vector<std::pair<K, V>> own = content->entries();
                        entries.insert(entries.end(), own.begin(), own.end());
                        block.push_back(std::make_unique<ContentPart>(entries, content->depth() + depth));
                        pending = false;
                        continue;
                    }
                    std::unique_ptr<ContentPart> copy = content->clone(true);
                    copy->setDepth(content->depth() + depth);
                    block.push_back(std::move(copy));
                } else if (const auto* pred = dynamic_cast<const IfPredPart*>(part.get())) {
                    if (pending) {
                        block.push_back(std::make_unique<ContentPart>(std::vector<std::pair<K, V>>{*wrapped}, depth + open));
                        pending = false;
                    }
                    block.push_back(std::make_unique<IfPredPart>(pred->src, pred->type, *z3Ctx));
                    if (pred->type == IfPredPartType::If) {
                        ++open;
                        if (!placed) {
                            pending = placed = true;
                        }
                    } else if (pred->type == IfPredPartType::EndIf && open > 0) {
                        --open;
                    }
                }
            }
            if (pending || !placed) {
                block.push_back(std::make_unique<ContentPart>(std::vector<std::pair<K, V>>{*wrapped}, pending ? depth + open : depth));
            }
            return block;
        };

        for (const std::string& rootName : names) {
            Section* section = graph.getSection(rootName, false);
            if (section == nullptr) {
                continue;
            }
            auto& parts = section->parts();

            if (partFilter) {
                ContentPart* firstPart = nullptr;
                for (const auto& part : parts) {
                    firstPart = dynamic_cast<ContentPart*>(part.get());
                    if (firstPart != nullptr) {
                        break;
                    }
                }
                if (firstPart != nullptr) {
                    typename Graph::Colouring colouring;
                    typename Base::IterData iterData(rootName, section, firstPart, 1, trackKeys ? &colouring : nullptr);
                    if (partFilter(iterData, modType, nullptr).isEmpty()) {
                        continue;
                    }
                }
            }

            // where the parts go, and the depth they are shifted to
            std::size_t at = 0;
            int depth = 0;
            // a key as 3DMigoto reads it: stripped, and without regard to case
            const auto keyMatches = [this](const std::pair<K, V>& kvp) {
                bool sameKey;
                if constexpr (std::is_same_v<K, std::string>) {
                    sameKey = StringTools::equalsIgnoreCase(std::string(StringTools::strip(kvp.first)), std::string(StringTools::strip(key)));
                } else {
                    sameKey = KeyEqual()(kvp.first, key);
                }
                if (!sameKey || !value.has_value()) {
                    return sameKey;
                }
                if constexpr (std::is_same_v<V, std::string>) {
                    return StringTools::equalsIgnoreCase(std::string(StringTools::strip(kvp.second)), std::string(StringTools::strip(*value)));
                } else {
                    return kvp.second == *value;
                }
            };

            if (position == Position::BeforeTopKey || position == Position::BeforeFirstIf) {
                std::optional<std::size_t> partInd, kvpInd;
                int level = 0;
                for (std::size_t i = 0; i < parts.size() && !partInd.has_value(); ++i) {
                    if (const auto* pred = dynamic_cast<const IfPredPart*>(parts[i].get())) {
                        if (pred->type == IfPredPartType::If) {
                            if (level == 0 && position == Position::BeforeFirstIf) {
                                partInd = i;
                                break;
                            }
                            ++level;
                        } else if (pred->type == IfPredPartType::EndIf && level > 0) {
                            --level;
                        }
                        continue;
                    }

                    auto* part = dynamic_cast<ContentPart*>(parts[i].get());
                    if (part == nullptr || position != Position::BeforeTopKey || level != 0) {
                        continue;
                    }
                    const std::size_t len = part->size();
                    for (std::size_t k = 0; k < len; ++k) {
                        if (keyMatches(part->getByInd(static_cast<long long>(k)))) {
                            partInd = i;
                            kvpInd = k;
                            break;
                        }
                    }
                }
                if (!partInd.has_value() || (sectionFilter && !sectionFilter(rootName, *section))) {
                    continue;
                }

                at = *partInd;
                if (kvpInd.has_value() && *kvpInd > 0) {
                    // the part is cut before the key: its head stays, the template's parts follow it
                    auto* part = dynamic_cast<ContentPart*>(parts[*partInd].get());
                    const int partDepth = part->depth();
                    const std::vector<std::pair<K, V>> entries = part->entries();
                    std::vector<std::pair<K, V>> head(entries.begin(), entries.begin() + static_cast<std::ptrdiff_t>(*kvpInd));
                    std::vector<std::pair<K, V>> tail(entries.begin() + static_cast<std::ptrdiff_t>(*kvpInd), entries.end());
                    parts[*partInd] = std::make_unique<ContentPart>(head, partDepth);
                    parts.insert(parts.begin() + static_cast<std::ptrdiff_t>(*partInd + 1), std::make_unique<ContentPart>(tail, partDepth));
                    at = *partInd + 1;
                }
            } else if (sectionFilter && !sectionFilter(rootName, *section)) {
                continue;
            } else if (position == Position::Bottom) {
                const std::optional<std::size_t> guardEnd = RegFillMissing<K, V, KeyHash, KeyEqual>::guardEndIndex(*section);
                at = guardEnd.has_value() ? *guardEnd : parts.size();
                depth = guardEnd.has_value() ? 1 : 0;
            } else if (position == Position::AfterKey) {
                std::optional<std::size_t> partInd, kvpInd;
                for (std::size_t i = 0; i < parts.size() && !partInd.has_value(); ++i) {
                    auto* part = dynamic_cast<ContentPart*>(parts[i].get());
                    if (part == nullptr) {
                        continue;
                    }
                    const std::size_t len = part->size();
                    for (std::size_t k = 0; k < len; ++k) {
                        if (keyMatches(part->getByInd(static_cast<long long>(k)))) {
                            partInd = i;
                            kvpInd = k;
                            break;
                        }
                    }
                }
                if (!partInd.has_value()) {
                    continue;
                }

                // the part is cut after the key: its head stays, its tail follows the template's parts
                auto* part = dynamic_cast<ContentPart*>(parts[*partInd].get());
                depth = part->depth();
                const std::vector<std::pair<K, V>> entries = part->entries();
                std::vector<std::pair<K, V>> head(entries.begin(), entries.begin() + static_cast<std::ptrdiff_t>(*kvpInd + 1));
                std::vector<std::pair<K, V>> tail(entries.begin() + static_cast<std::ptrdiff_t>(*kvpInd + 1), entries.end());
                parts[*partInd] = std::make_unique<ContentPart>(head, depth);
                at = *partInd + 1;
                if (!tail.empty()) {
                    parts.insert(parts.begin() + static_cast<std::ptrdiff_t>(at), std::make_unique<ContentPart>(tail, depth));
                }
            } else if (position == Position::AroundKey) {
                // every matching KVP, at any depth, wrapped by the template where it stands
                std::vector<std::unique_ptr<IfTemplatePart>> rebuilt;
                bool changed = false;
                for (auto& partPtr : parts) {
                    auto* part = dynamic_cast<ContentPart*>(partPtr.get());
                    const std::vector<std::pair<K, V>> entries = part == nullptr ? std::vector<std::pair<K, V>>{} : part->entries();
                    if (part == nullptr || std::none_of(entries.begin(), entries.end(), keyMatches)) {
                        rebuilt.push_back(std::move(partPtr));
                        continue;
                    }
                    changed = true;
                    const int partDepth = part->depth();
                    std::vector<std::pair<K, V>> run;
                    for (const auto& kvp : entries) {
                        if (!keyMatches(kvp)) {
                            run.push_back(kvp);
                            continue;
                        }
                        if (!run.empty()) {
                            rebuilt.push_back(std::make_unique<ContentPart>(run, partDepth));
                            run.clear();
                        }
                        for (auto& wrappedPart : templateParts(partDepth, &kvp)) {
                            rebuilt.push_back(std::move(wrappedPart));
                        }
                    }
                    if (!run.empty()) {
                        rebuilt.push_back(std::make_unique<ContentPart>(run, partDepth));
                    }
                }
                parts = std::move(rebuilt);         // every part was moved into it, matched or not
                if (changed) {
                    section->rebuild();
                }
                continue;
            }

            std::vector<std::unique_ptr<IfTemplatePart>> block = templateParts(depth, nullptr);
            parts.insert(parts.begin() + static_cast<std::ptrdiff_t>(at),
                         std::make_move_iterator(block.begin()), std::make_move_iterator(block.end()));
            section->rebuild();
        }

        return graph;
    }
}

#endif
