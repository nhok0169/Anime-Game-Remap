#ifndef AGRemapCore_IniSectionGraph_H
#define AGRemapCore_IniSectionGraph_H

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

#include <cstddef>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#include "AGRemapCore/constants/LineUse.h"
#include "AGRemapCore/model/CallGraph.h"
#include "AGRemapCore/tools/ObjectLifetime.h"
#include "AGRemapCore/model/SectionIterData.h"
#include "AGRemapCore/model/iftemplate/IfContentPart.h"
#include "AGRemapCore/model/iftemplate/IfContentPartColour.h"
#include "AGRemapCore/model/iftemplate/IfTemplate.h"
#include "AGRemapCore/tools/Generator.h"
#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"


namespace AGRemapCore {

    /**
     * @brief
     @rst
     Class for constructing a directed subgraph for how the `sections`_ in the .ini file are ran
     :raw-html:`<br />` :raw-html:`<br />`

     .. note::
        The nodes are the `sections`_ of the .ini file; the directed edges are the command calls
        from the `sections`_ (a ``run =`` `KVP`_), source -> callee.

     .. note::
        Unlike this class's `IfTemplate`/`IfTemplateNode`/`IfTemplateTree` dependencies (which
        always own everything reachable from them), this class's #sections are, by default,
        **borrowed, non-owning references** -- shared with the caller (eg. an ``IniFile``'s own
        ``sectionIfTemplates``). Only when constructed with
        ``copySections = true`` does this graph deep-copy and genuinely own its own sections (see
        #ownedSections_).
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``, same meaning as :cpp:class:`IfContentPart`'s own ``KeyHash``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``, same meaning as :cpp:class:`IfContentPart`'s own ``KeyEqual``. Defaults to ``std::equal_to<K>``
     */
    template <typename K, typename V, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class IniSectionGraph {
        public:
            using ContentPart = IfContentPart<K, V, KeyHash, KeyEqual>;
            using Section = IfTemplate<K, V, KeyHash, KeyEqual>;
            using NodeType = typename Section::NodeType;
            using Colouring = IfContentPartColouring<K, V, KeyHash, KeyEqual, KeyHash, KeyEqual>;
            // What one updateColouring() call returns/restore() consumes -- every key that
            // changed, mapped to its previous state. Not a single Colouring::Change (that's one
            // key's own change record, the *value* type inside this map).
            using ColourChangeSet = std::unordered_map<K, typename Colouring::Change, KeyHash, KeyEqual>;
            using IterData = SectionIterData<K, V, KeyHash, KeyEqual>;
            using IterQueryData = SectionIterQueryData<K, V, KeyHash, KeyEqual>;
            using CallGraphType = CallGraph<K, V, KeyHash, KeyEqual>;

            /**
             * @brief Constructs a new graph
             *
             * @param sections All the `sections`_ of the .ini file, borrowed (not owned) unless ``copySections`` is ``true``
             * @param targetSectionNames Names of the desired `sections`_ we want our subgraph to have
             * @param runConfig The domain customization points this instance uses (see :cpp:class:`IfTemplateRunConfig`)
             * @param build Whether to build the graph. **Default**: ``true``
             * @param copySections Whether to deep-copy the referenced `sections`_. **Default**: ``false``
             * @param z3Ctx The `Z3`_ context every :cpp:class:`Z3Predicate` produced by this graph belongs to. **Default**: ``nullptr``
             */
            explicit IniSectionGraph(std::unordered_map<std::string, Section*> sections, std::vector<std::string> targetSectionNames,
                                      IfTemplateRunConfig<K, V> runConfig, bool build = true, bool copySections = false, Z3Context* z3Ctx = nullptr);

            IniSectionGraph(const IniSectionGraph&) = delete;
            IniSectionGraph& operator=(const IniSectionGraph&) = delete;
            IniSectionGraph(IniSectionGraph&&) = default;
            IniSectionGraph& operator=(IniSectionGraph&&) = default;

            // Read through plain pointers by graph groups and by the Python binding -- see ObjectLifetime
            ~IniSectionGraph() {
                ObjectLifetime::released(this);
            }

            /**
             * @brief All the `sections`_ of the constructed subgraph
             */
            const std::unordered_map<std::string, Section*>& sections() const;

            /**
             * @brief
             @rst
             'sections' in the order of their parts' ids: each `section`_'s smallest part id, then its name
             :raw-html:`<br />` :raw-html:`<br />`

             Part ids are handed out in file order as a file is parsed, so this is the order the `sections`_ appear in
             the file. Walk #sections() in this order wherever the order matters: the map's own order is a standard
             library's hash order, which differs between platforms
             @endrst
             *
             * @param sections The `sections`_, by name
             *
             * @return The `sections`_ with their names, ordered
             */
            static std::vector<std::pair<std::string, Section*>> inPartIdOrder(const std::unordered_map<std::string, Section*>& sections);

            /**
             * @brief The out-neighbours of the subgraph (the adjacency list)
             */
            const std::unordered_map<std::string, std::vector<std::string>>& neighbours() const;

            /**
             * @brief The root nodes of the subgraph
             */
            const std::vector<std::string>& roots() const;

            /**
             * @brief Names of the desired `sections`_ we want our subgraph to have
             */
            const std::vector<std::string>& targetSectionNames() const;

            /**
             * @copydoc targetSectionNames() const
             */
            void setTargetSectionNames(std::vector<std::string> newTargetSections);

            /**
             * @brief The domain customization points this instance uses
             */
            const IfTemplateRunConfig<K, V>& runConfig() const;

            /**
             * @brief The `Z3`_ context this graph's queries belong to, if any
             */
            Z3Context* z3Ctx() const;

            /**
             * @brief Combines this graph with other graphs
             */
            void combine(const std::vector<IniSectionGraph<K, V, KeyHash, KeyEqual>*>& newGraphs);

            /**
             * @brief
             @rst
             Constructs the subgraph for the `sections`_ using `DFS`_
             @endrst
             *
             * @param sections If provided, replaces #sections() first. **Default**: ``std::nullopt``
             * @param targetSectionNames If provided, replaces #targetSectionNames() first. **Default**: ``std::nullopt``
             * @param copySections Whether to deep-copy the `sections`_ traversed. **Default**: ``false``
             */
            void build(std::optional<std::unordered_map<std::string, Section*>> sections = std::nullopt,
                       std::optional<std::vector<std::string>> targetSectionNames = std::nullopt, bool copySections = false);

            /**
             * @brief Retrieves the :cpp:class:`IfTemplate` for a certain `section`_
             *
             * @param sectionName The name of the `section`_
             * @param raiseException Whether to throw when not found. **Default**: ``true``
             * @throw std::out_of_range If not found and 'raiseException' is ``true``
             * @return The corresponding section, or ``nullptr`` if not found and 'raiseException' is ``false``
             */
            Section* getSection(const std::string& sectionName, bool raiseException = true) const;

            /**
             * @brief Retrieves the `sections`_ corresponding to the roots of the graph
             */
            std::vector<Section*> getRootSections() const;

            /**
             * @brief Determines whether the graph is empty
             */
            bool isEmpty() const;

            /**
             * @brief Retrieves the names of the out-neighbour `sections`_
             */
            std::vector<std::string> getNeighbourNames(const std::string& sectionName) const;

            /**
             * @brief
             @rst
             Retrieves the out-neighbours of some `section`_
             @endrst
             */
            std::unordered_map<std::string, Section*> getNeighbours(const std::string& sectionName) const;

            /**
             * @brief Retrieves the children `sections`_ of the given `sections`_, read in a `DFS`_ manner
             *
             * @param targetSections The names of the `sections`_ to retrieve the children of
             * @param getNeighbourChildren Whether to also retrieve the children for the neighbours. **Default**: ``true``
             * @return The names of the children `sections`_, per given `section`_ -- preserves first-seen order
             */
            std::unordered_map<std::string, std::vector<std::string>> getChildren(const std::vector<std::string>& targetSections, bool getNeighbourChildren = true) const;

            /**
             * @brief Renames the `sections`_ and reconstructs the graph
             *
             * @param renameFunc Function to rename a `section`_, given its old name
             */
            void rename(const std::function<std::string(const std::string&)>& renameFunc);

            /**
             * @brief Regenerates the ids of the parts
             *
             * @param minimal Only refresh `sections`_ that are part of the graph. **Default**: ``true``
             */
            void refreshPartIds(bool minimal = true);

            /**
             * @brief
             @rst
             Performs a deep copy on the object. Deliberately does **not** deep-copy #z3Ctx_ -- the
             copy keeps a reference to the exact same :cpp:class:`Z3Context`, because every
             predicate reachable from a deep copy still needs to be combinable with the
             original's.
             @endrst
             *
             * @param minimal Only copy `sections`_ that are part of the graph. **Default**: ``true``
             * @param newPartIds Whether to refresh the ids for the parts. **Default**: ``true``
             */
            std::unique_ptr<IniSectionGraph<K, V, KeyHash, KeyEqual>> deepcopy(bool minimal = true, bool newPartIds = true) const;

            /**
             * @brief
             @rst
             Determines whether a key fully covers all the conditional branches of a `section`_, for
             every `section`_ in #roots() -- with 'countMissingElse', every PATH through it, so an
             ``if`` / ``else if`` chain with no ``else`` also has the path where none of its conditions
             holds (see :cpp:func:`IfTemplate::isKeyFullyCover`)
             @endrst
             *
             * @param key The key
             * @param countMissingElse Whether a chain's missing ``else`` is a path that lacks 'key'. **Default**: ``false``
             */
            std::unordered_map<std::string, bool> isKeyFullyCover(const K& key, bool countMissingElse = false) const;

            /**
             * @brief Convenience over #isKeyFullyCover, filtered to just #roots()
             *
             * @param key The key
             * @param countMissingElse See #isKeyFullyCover. **Default**: ``false``
             */
            std::unordered_map<std::string, bool> rootsAreFullyCovered(const K& key, bool countMissingElse = false) const;

            /**
             * @brief
             @rst
             The states in which a line that reads the keys (a USE: 'useOf') runs without a covering BINDING before it --
             the condition- and order-aware counterpart of #isKeyFullyCover :raw-html:`<br />` :raw-html:`<br />`

             The graph is walked as 3DMigoto runs it: each of #roots() in turn, every line of a `section`_ in its order,
             and a ``run =`` call followed at its line (a `section`_ called from two places is walked at each; a call
             cycle is cut). Each line runs under the condition of the ``if`` / ``else if`` / ``else`` branches around it,
             the callers' included. For each state, the LAST binding before a use that holds in that state decides it:
             covered when 'bindingOf' said it covers, not when it said it does not, nor when no binding holds there
             :raw-html:`<br />` :raw-html:`<br />`

             Conditions are compared as `Z3`_ predicates, so two ``if`` blocks testing the same variable go together
             (a variable is an unbounded integer: a chain over every value a key cycles through still has the state
             where none holds). A branch whose condition belongs to another :cpp:class:`Z3Context` than the graph's
             (a `section`_ copied from another file) cannot be compared: its bindings count for nothing and its uses
             are uncovered in every state its callers run in
             @endrst
             *
             * @param useOf What each line ``(key, value)`` reads (:cpp:enum:`LineUse`)
             * @param bindingOf What each line ``(key, value)`` binds: ``std::nullopt`` nothing asked about, ``true`` a
             *     binding that covers, ``false`` one that replaces an earlier binding without covering
             * @param endIfUnused Whether, when no line is a use, the end of the walk is one in every state (eg. a
             *     ``TextureOverride`` with no draw of its own still draws the game's) -- but the states a
             *     :cpp:enumerator:`LineUse::Skip` line runs in. **Default**: ``false``
             *
             * @return The states, as a predicate of the graph's #z3Ctx -- unsatisfiable when every use is covered
             */
            Z3Predicate uncoveredWhere(const std::function<LineUse(const K&, const V&)>& useOf,
                                       const std::function<std::optional<bool>(const K&, const V&)>& bindingOf,
                                       bool endIfUnused = false) const;

            /**
             * @brief
             @rst
             The states in which a line that reads the keys runs: #uncoveredWhere with no line a binding
             @endrst
             *
             * @param useOf What each line ``(key, value)`` reads (:cpp:enum:`LineUse`)
             * @param endIfUnused See #uncoveredWhere. **Default**: ``false``
             *
             * @return The states, as a predicate of the graph's #z3Ctx
             */
            Z3Predicate usedWhere(const std::function<LineUse(const K&, const V&)>& useOf, bool endIfUnused = false) const;

            /**
             * @brief
             @rst
             What a line reads when the graph's `sections`_ DRAW, as 3DMigoto runs them -- a ``useOf`` for #usedWhere and
             #uncoveredWhere: a draw (:cpp:member:`IniKeywords::DrawCommands`) reads the bindings at its line (:cpp:enumerator:`LineUse::Here`),
             an ``ib =`` reads them once the `section`_ has run, when the game draws with it (:cpp:enumerator:`LineUse::AtEnd`),
             a ``handling = skip`` stops that draw where it runs (:cpp:enumerator:`LineUse::Skip`), and every other line,
             ``ib = null`` included (it hides the draw), reads nothing
             @endrst
             *
             * @param key The line's key
             * @param value The line's value
             *
             * @return What the line reads
             */
            static LineUse drawUse(const K& key, const V& value);

            /**
             * @brief Retrieves the parts in the `sections`_ that are not covered by 'key'
             */
            std::unordered_map<std::string, std::set<ContentPart*>> getKeyMissingParts(const K& key) const;

            /**
             * @brief
             @rst
             #getKeyMissingParts narrowed to the target `sections`_ :raw-html:`<br />`
             :raw-html:`<br />`

             #getKeyMissingParts reports a verdict for **every** `section`_ its recursion visits,
             including ones whose verdict the parent supersedes by bubbling the fill up to itself.
             A caller that wants one placement per graph -- rather than one per section -- wants
             this instead, or it will act on both the bubbled-up answer and the superseded one.
             @endrst
             *
             * @param key The key to search for
             *
             * @return The parts missing 'key', keyed by target `section`_ name
             */
            std::unordered_map<std::string, std::set<ContentPart*>> targetsGetKeyMissingParts(const K& key) const;

            /**
             * @brief
             @rst
             Computes, for every #ContentPart in 'parts' (a `section`_'s flat, textually-ordered
             list), the pointer of every #ContentPart that must run immediately before it on some
             path through this `section`_ alone (ie. ignoring any ``run =`` call)
             @endrst
             */
            static std::unordered_map<ContentPart*, std::vector<ContentPart*>> computeSectionPredecessors(const std::vector<std::unique_ptr<IfTemplatePart>>& parts);

            /**
             * @brief How control moves through one `section`_ alone: \ref computeSectionPredecessors plus where it starts
             * and ends
             */
            struct SectionFlow {
                /** @brief Each #ContentPart's predecessors in the `section`_ (\ref computeSectionPredecessors) */
                std::unordered_map<ContentPart*, std::vector<ContentPart*>> predecessors;

                /**
                 * @brief
                 @rst
                 The parts a path can run FIRST: those with no predecessor, and those reached from the start by
                 skipping an ``if`` with no ``else`` (the part after a leading ``if``)
                 @endrst
                 */
                std::vector<ContentPart*> entries;

                /**
                 * @brief
                 @rst
                 The parts a path can run LAST: the last part, or, where the `section`_ ends with an ``if``, the last
                 part of each of its branches -- and, where that ``if`` has no ``else``, the parts it can be skipped
                 from
                 @endrst
                 */
                std::vector<ContentPart*> ends;

                /** @brief Whether a path can run no #ContentPart at all (the `section`_ is only ``if`` blocks that can all be skipped) */
                bool passThrough = false;
            };

            /**
             * @brief Computes the \ref SectionFlow of 'parts' (a `section`_'s flat, textually-ordered list)
             */
            static SectionFlow computeSectionFlow(const std::vector<std::unique_ptr<IfTemplatePart>>& parts);

            /**
             * @brief
             @rst
             Builds a graph-wide version of #computeSectionPredecessors, additionally linking a
             ``run =`` call's own part as a predecessor of whatever `section`_ it calls into
             @endrst
             */
            std::unordered_map<ContentPart*, std::vector<ContentPart*>> buildPartPredecessorGraph() const;

            /**
             * @brief
             @rst
             Builds a `call graph`_ over the #ContentPart\\s of this graph, modeling ``run =`` as a
             `call-with-return`_
             @endrst
             */
            std::unique_ptr<CallGraphType> buildCallGraph() const;

            /**
             * @brief Normalizes the branching structure of all `sections`_ in #sections()
             */
            void normalize();

            // getCommonMods (the common mods to fix to, based off every IfTemplate in the graph) is
            // intentionally omitted: it has no working definition to implement.
            // std::unordered_set<std::string> getCommonMods(...) const;

            /**
             * @brief An iterator that iterates through all #ContentPart of the given `sections`_ using `DFS`_
             */
            static Generator<IterData> iterSectsByContentPart(const std::unordered_map<std::string, Section*>& sections, const std::vector<std::string>& roots,
                                                                const IfTemplateRunConfig<K, V>& runConfig, int states = 1, bool colour = false,
                                                                std::optional<std::unordered_set<K, KeyHash, KeyEqual>> colourKeys = std::nullopt);

            /**
             * @brief An iterator that iterates through all #ContentPart of the `sections`_ of this graph using `DFS`_
             */
            Generator<IterData> iterByContentPart(int states = 1, bool colour = false,
                                                   std::optional<std::unordered_set<K, KeyHash, KeyEqual>> colourKeys = std::nullopt) const;

            /**
             * @brief
             @rst
             Iterates through all the `sections`_ of the graph using `DFS`_, yielding ``(sectionName, section)`` pairs
             @endrst
             */
            Generator<std::pair<std::string, Section*>> iterSections() const;

            /**
             * @brief
             @rst
             An iterator that iterates through all the #ContentPart\\s of the graph and also
             retrieves the conditional logical predicate that each #ContentPart resides in
             @endrst
             */
            Generator<IterQueryData> iterByQuery(std::vector<Z3Predicate> queryPath = {}, bool simplify = false, int states = 1,
                                                  bool colour = false, std::optional<std::unordered_set<K, KeyHash, KeyEqual>> colourKeys = std::nullopt) const;

            /**
             * @brief
             @rst
             Converts all `sections`_ to a string, using a caller-supplied per-part renderer (see
             :cpp:class:`IfTemplate`'s own note on why this needs one) :raw-html:`<br />`
             :raw-html:`<br />`

             ``emitted`` lets a CALLER rendering several graphs into one file avoid writing the same
             section twice. Pass the same map to each graph in turn and a section whose name has
             already been written with IDENTICAL text is skipped; the default ``nullptr`` renders
             every section, which is what a lone graph wants :raw-html:`<br />` :raw-html:`<br />`

             .. note::
                A repeat whose text DIFFERS is still written. Two same-named sections that disagree
                are a real conflict rather than a duplicate, and silently dropping one would pick a
                winner, where writing both leaves the evidence in the file
             @endrst
             */
            std::string toStr(const std::function<std::string(Section&, const std::string&, bool)>& sectionToStr, bool autoindent = true,
                               std::unordered_map<std::string, std::string>* emitted = nullptr) const;

        private:
            std::unordered_map<std::string, Section*> sections_;
            std::vector<std::unique_ptr<Section>> ownedSections_;  // populated only when copySections is used
            std::unordered_map<std::string, std::vector<std::string>> neighbours_;
            std::vector<std::string> roots_;
            std::vector<std::string> targetSectionNames_;
            IfTemplateRunConfig<K, V> runConfig_;
            Z3Context* z3Ctx_;
            mutable std::optional<Z3Predicate> trueQueryCache_;

            void setTargetSectionNamesImpl(std::vector<std::string> newTargetSections);
            // 'newPartIds' is threaded through to each section's own deepcopy. It defaults to
            // true so build(copySections = true) keeps behaving exactly as it did; only
            // deepcopy() passes false, and only when its own caller asked for stable part ids.
            static std::unordered_map<std::string, Section*> deepCopySections(const std::unordered_map<std::string, Section*>& src,
                                                                              std::vector<std::unique_ptr<Section>>& storage,
                                                                              bool newPartIds = true);


            Z3Predicate trueQuery() const;
            Z3Predicate getQuery(const std::vector<Z3Predicate>& queryPath, bool simplify) const;
    };

}

#include "IniSectionGraph.tpp"

namespace AGRemapCore {
    // note: every translation unit that uses IniSectionGraph<std::string, std::string> would otherwise
    //   instantiate all of its member bodies itself; they are compiled once, in
    //   src/model/IniSectionGraphInstantiation.cpp, instead. Another instantiation still happens implicitly as before.
    extern template class IniSectionGraph<std::string, std::string>;
}

#endif
