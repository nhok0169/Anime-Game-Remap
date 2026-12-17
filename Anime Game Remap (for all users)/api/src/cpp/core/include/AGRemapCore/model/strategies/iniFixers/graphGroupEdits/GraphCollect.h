#ifndef AGRemapCore_GraphCollect_H
#define AGRemapCore_GraphCollect_H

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
#include <functional>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <tsl/ordered_map.h>

#include "AGRemapCore/model/SectionIterData.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollectRow.h"
#include "AGRemapCore/model/strategies/iniParsers/IParseResult.h"
#include "AGRemapCore/tools/Ranges.h"


namespace AGRemapCore {

    class IniFile;
    class ModType;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseIniGraphGroupEdit`

     Collects the `KVPs`_ of some keys from :cpp:class:`IniSectionGraph`\ s, editing nothing :raw-html:`<br />`
     :raw-html:`<br />`

     For each graph named in \ref keys or \ref keyMatches, every :cpp:class:`IfContentPart` the graph reaches
     (through ``run =``, depth first) is searched for each key, and every occurrence is recorded as a \ref Row:
     where it is, its value, and optionally

     * \ref contextKeys: what other keys hold at that point, as the part's
       :cpp:class:`IfContentPartColouring` tracks them along the walk -- a key's occurrences in the part with
       their lines, or else the value it carries in from earlier on the same path (a caller before its
       ``run =``, or an earlier part). A key the part sets replaces the value carried in, and a value set on a
       sibling ``if`` branch is never carried
     * \ref withConditions: the condition of the ``if`` blocks the part sits in

     :raw-html:`<br />`

     The rows stay until the next \ref edit or \ref clear. Run in a parser's or a fixer's list, a collect with an \ref into files its rows in the ``.ini`` file's
     :cpp:class:`IniParseData` (:cpp:func:`IniParseData::collected`) -- see :cpp:class:`IParseResult`

     .. warning::
        The rows are a snapshot of the graphs as they were when the collect ran, and nothing keeps them up to
        date. An edit run afterwards that renames, copies, moves or removes a section, or changes a value, leaves
        every row it touched describing what is no longer there -- and such a row still reads like a good one.
        Read the rows before any edit that changes the graphs they came from, or run the collect again
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class GraphCollect: public BaseIniGraphGroupEdit<K, V, KeyHash, KeyEqual>, public IParseResult {
        public:
            /**
             * @brief The base class this edit derives from
             */
            using Base = BaseIniGraphGroupEdit<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc BaseIniGraphGroupEdit::GraphGroups
             */
            using GraphGroups = typename Base::GraphGroups;

            /**
             * @copydoc BaseIniGraphGroupEdit::Graph
             */
            using Graph = typename Base::Graph;

            /**
             * @copydoc BaseIniGraphGroupEdit::GraphId
             */
            using GraphId = typename Base::GraphId;

            /**
             * @copydoc BaseIniGraphGroupEdit::GraphIdHash
             */
            using GraphIdHash = typename Base::GraphIdHash;

            /**
             * @copydoc BaseIniGraphGroupEdit::ModObj
             */
            using ModObj = typename Base::ModObj;

            /**
             * @brief The per-part iteration data the predicates are handed
             */
            using IterData = SectionIterData<K, V, KeyHash, KeyEqual>;

            /**
             * @brief The ranges of valid `KVP`_ order indices a \ref PartPredicate returns
             */
            using OrderRanges = Ranges<long long>;

            /**
             * @brief A set of keys
             */
            using KeySet = std::unordered_set<K, KeyHash, KeyEqual>;

            /**
             * @brief
             @rst
             Restricts collection to specific order indices of a :cpp:class:`IfContentPart` -- an empty
             ``std::function`` means the whole part
             @endrst
             */
            using PartPredicate = std::function<OrderRanges(const IterData&)>;

            /**
             * @brief
             @rst
             Decides whether one occurrence is collected -- takes its key, its value and the part it was found
             in. An empty ``std::function`` accepts everything
             @endrst
             */
            using ValPredicate = std::function<bool(const K&, const V&, const IterData&)>;

            /**
             * @brief A test of a key's name -- see \ref keyMatches
             */
            using KeyMatch = std::function<bool(const K&)>;

            /**
             * @brief A map keyed by which graph something applies to
             */
            template <typename T>
            using ByGraph = tsl::ordered_map<GraphId, T, GraphIdHash>;

            /**
             * @brief One collected occurrence of a key
             */
            using Row = GraphCollectRow<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc GraphCollectRow::KeyState
             */
            using KeyState = typename Row::KeyState;

            /**
             * @brief The keys to collect, keyed by which graph to search -- searched in the order given
             */
            ByGraph<std::vector<K>> keys;

            /**
             * @brief
             @rst
             Keys to collect by a test of their NAME: every key of the graph's `KVPs`_ the test accepts is
             collected as if \ref keys named it, in the order the keys first appear in the graph's `sections`_.
             A key \ref keys already names for the graph is searched once. The graphs of \ref keys are searched
             first, then the graphs of this
             @endrst
             */
            ByGraph<KeyMatch> keyMatches;

            /**
             * @brief The keys whose state is recorded with each row, keyed by which graph -- see \ref GraphCollectRow::context
             */
            ByGraph<std::vector<K>> contextKeys;

            /**
             * @brief Which order indices to collect from, keyed by which graph the predicate applies to
             */
            ByGraph<PartPredicate> partPredicates;

            /**
             * @brief Which occurrences to collect, keyed by which graph the predicate applies to
             */
            ByGraph<ValPredicate> valPredicates;

            /**
             * @brief Whether \ref trackKeysGlobal applies to every graph, instead of the per-graph \ref trackKeys entries
             */
            bool trackKeysIsGlobal = true;

            /**
             * @brief The key-tracking flag used for every graph when \ref trackKeysIsGlobal is ``true``
             */
            bool trackKeysGlobal = false;

            /**
             * @brief Whether to track `KVPs`_ while searching each graph, keyed by which graph
             */
            ByGraph<bool> trackKeys;

            /**
             * @brief
             @rst
             Which `KVP`_ keys to track while searching each graph. A missing entry (or ``std::nullopt``) tracks
             every key encountered :raw-html:`<br />` :raw-html:`<br />`

             A graph with \ref contextKeys is always tracked, its context keys included
             @endrst
             */
            ByGraph<std::optional<KeySet>> keysToTrack;

            /**
             * @brief
             @rst
             Whether each row records the condition its part sits in (\ref GraphCollectRow::condition) -- the walk then asks
             :cpp:func:`IniSectionGraph::iterByQuery`, which solves a predicate per part. **Default**: ``false``
             @endrst
             */
            bool withConditions = false;

            /**
             * @brief
             @rst
             Whether the collect reads the LINKED ``.ini`` files rather than the edited one: for each graph named in
             #keys, the `sections`_ its mod object is classified as in each linked file
             (:cpp:member:`BaseIniGraphGroupEdit::linkedGraphs`), each row naming its file (\ref GraphCollectRow::iniFile).
             Reads nothing when the edit runs outside a parser's list. **Default**: ``false``
             @endrst
             */
            bool linked = false;

            /**
             * @brief
             @rst
             Whether every setting keyed by a graph applies in EVERY group that holds that graph, rather than
             only in the group its ``iniIndex`` names -- as :cpp:member:`ResRegCollect::everyGroup`.
             **Default**: ``false``
             @endrst
             */
            bool everyGroup = false;

            /**
             * @brief
             @rst
             The variable the rows are filed under in :cpp:class:`IniParseData` when this runs in a parser's or a fixer's
             list -- empty files nothing. The constructor names the step after it; setting it later leaves the step's
             :cpp:member:`BaseIniGraphGroupEdit::name` as it was. **Default**: empty
             @endrst
             */
            std::string into;

            /**
             * @brief Constructs a new collect
             *
             * @param keys The keys to collect, keyed by which graph to search. **Default**: none
             * @param contextKeys The keys whose state is recorded with each row, keyed by graph. **Default**: none
             * @param into The variable the rows are filed under -- see \ref into; also the step's name, until it is named otherwise
             *     (:cpp:member:`BaseIniGraphGroupEdit::name`), as a :cpp:class:`GraphVarApply` is named after its variable.
             *     **Default**: empty
             */
            GraphCollect(ByGraph<std::vector<K>> keys = {}, ByGraph<std::vector<K>> contextKeys = {}, std::string into = "");

            /**
             * @brief The rows the last \ref edit collected, in the order they were found
             */
            const std::vector<Row>& rows() const;

            /**
             * @brief
             @rst
             Every value of 'key' in 'graph', each as a row with the \ref Row::condition it is taken under -- what a
             collect with \ref withConditions files, read off one graph without a group :raw-html:`<br />`
             :raw-html:`<br />`

             The graph's root `sections`_ first, then every `section`_ it reaches in the graph's own order: a reader
             that takes one value takes the FIRST, and the root's own binding should win over a called list's. A
             ``std::string`` value comes back stripped. A merged master is several mods behind one ``.ini``, so a buffer
             or register it binds is one of these rows per ``$swapvar`` branch
             @endrst
             *
             * @param graph The graph to read -- :cpp:func:`IniFile::sectionGraph` gives a file's
             * @param key The key to read
             *
             * @return The rows
             */
            static std::vector<Row> rowsOf(Graph& graph, const K& key);

            /**
             * @brief
             @rst
             Of 'rows' (what a collect filed), the ones of the mod object 'modObj' -- and of those, the ones of 'key', if
             given, and of 'value', if given: eg. the ``handling = skip`` lines of an object. A key and a value are compared
             stripped and without regard to case, as 3DMigoto reads them
             @endrst
             *
             * @param rows The rows, eg. a collect's \ref rows
             * @param modObj The mod object whose rows to keep (a row's ``graphId.modObj``)
             * @param key The key whose rows to keep, or ``std::nullopt`` for every key. **Default**: ``std::nullopt``
             * @param value The value whose rows to keep, or ``std::nullopt`` for every value. **Default**: ``std::nullopt``
             *
             * @return The rows kept, in their order in 'rows'
             */
            static std::vector<const Row*> rowsOf(const std::vector<Row>& rows, const ModObj& modObj,
                                                  const std::optional<K>& key = std::nullopt, const std::optional<V>& value = std::nullopt);

            /**
             * @brief
             @rst
             Of 'rows', the ones of ANY of the mod objects 'modObjs' -- and of those, the ones of any of 'keys', if given,
             and of 'value', if given: eg. every texture binding of an object's main and outline sections. Compared as
             #rowsOf of one object compares
             @endrst
             *
             * @param rows The rows, eg. a collect's \ref rows
             * @param modObjs The mod objects whose rows to keep
             * @param keys The keys whose rows to keep, or ``std::nullopt`` for every key
             * @param value The value whose rows to keep, or ``std::nullopt`` for every value. **Default**: ``std::nullopt``
             *
             * @return The rows kept, in their order in 'rows'
             */
            static std::vector<const Row*> rowsOf(const std::vector<Row>& rows, const std::vector<ModObj>& modObjs,
                                                  const std::optional<std::vector<K>>& keys, const std::optional<V>& value = std::nullopt);

            /**
             * @brief
             @rst
             The value of 'rows' that holds under 'query': the LAST whose condition can hold together with it -- 'rows'
             in the order 3DMigoto runs them, a later line overriding an earlier one (a binding the parser filled at the
             top of a section, then the mod's own under a condition). The first row when there is only one row or no
             query, and when none is compatible; 'fallback' when 'rows' is empty
             @endrst
             *
             * @param rows The values, each with its condition
             * @param fallback What an empty 'rows' gives
             * @param query The condition asked about, or ``std::nullopt`` for none
             * @param z3Ctx The context the conditions are combined in -- see :cpp:func:`ResGroupCollect::combineQueries`
             *
             * @return The value
             */
            static V valueUnder(const std::vector<Row>& rows, const V& fallback, const std::optional<Z3Predicate>& query,
                                Z3Context* z3Ctx);

            /**
             * @brief
             @rst
             The index of the ONE row of 'rows' whose condition can hold together with 'query' -- which branch a
             query belongs to. A single row is index 0; ``-1`` when 'rows' is empty, when there are several rows and
             no query, or when no row or more than one is compatible
             @endrst
             *
             * @param rows The values, each with its condition
             * @param query The condition asked about, or ``std::nullopt`` for none
             * @param z3Ctx The context the conditions are combined in
             *
             * @return The index, or ``-1``
             */
            static long long onlyUnder(const std::vector<Row>& rows, const std::optional<Z3Predicate>& query, Z3Context* z3Ctx);

            /**
             * @brief
             @rst
             Whether any row of 'rows' can hold under 'query' -- a row with no condition always can, and so can every
             row when there is no query
             @endrst
             *
             * @param rows The values, each with its condition
             * @param query The condition asked about, or ``std::nullopt`` for none
             * @param z3Ctx The context the conditions are combined in
             *
             * @return Whether one can
             */
            static bool anyUnder(const std::vector<Row>& rows, const std::optional<Z3Predicate>& query, Z3Context* z3Ctx);

            /**
             * @brief
             @rst
             Whether in every state of 'where' some row of 'rows' holds -- eg. whether lines written at the top of a
             `section`_, each under its own ``if``, bind something in every state the `section`_ draws in
             (:cpp:func:`IniSectionGraph::usedWhere`). A row with no condition holds in every state. A row whose
             condition belongs to another :cpp:class:`Z3Context` than 'where' (than the first row with a condition,
             with no 'where') cannot be compared, and holds in none
             @endrst
             *
             * @param rows The values, each with its condition
             * @param where The states asked about, or ``std::nullopt`` for every state
             *
             * @return Whether they cover them
             */
            static bool covers(const std::vector<Row>& rows, const std::optional<Z3Predicate>& where = std::nullopt);

            /**
             * @brief
             @rst
             The lines that bind what 'rows' bind, in order, each under its own condition, the later ones keeping the last word
             -- as 3DMigoto runs them :raw-html:`<br />` :raw-html:`<br />`

             Where they hold together in every state of 'where' (:cpp:func:`covers`), the first is written with no
             condition (it binds whatever the later ones do not), and one value in all of them is one line; where they do
             not, they are written as they are, and the states they miss bind nothing of theirs
             @endrst
             *
             * @param rows The values bound, each with its condition, in the order they run
             * @param where The states asked about, or ``std::nullopt`` for every state
             * @param key The key each line binds, eg. ``ps-t0``
             *
             * @return The lines, for :cpp:func:`templateOf`
             */
            static std::vector<Row> lastWord(const std::vector<Row>& rows, const std::optional<Z3Predicate>& where, const K& key);

            /**
             * @brief
             @rst
             The line ``key = value`` written where some row of 'rows' holds and no row of 'unless' does -- eg. a draw a
             `section`_ needs in the states where another `section`_ drew and it draws nothing itself :raw-html:`<br />`
             :raw-html:`<br />`

             Each condition is moved into 'z3Ctx' first, and the line's condition is simplified, so an ``else if``
             branch's negations of the branches before it are evaluated away. A row with no condition holds in every
             state: one in 'rows' leaves the line no condition but what 'unless' takes away, one in 'unless' leaves no
             state at all
             @endrst
             *
             * @param rows The values, each with its condition
             * @param unless The values whose states are taken away, each with its condition
             * @param value The value of the line
             * @param key The key of the line, eg. ``drawindexed``
             * @param z3Ctx The context the conditions are combined in -- it must outlive the result
             *
             * @return The line, for :cpp:func:`templateOf` -- or no line when 'rows' is empty or no state is left
             */
            static std::vector<Row> whereUnless(const std::vector<Row>& rows, const std::vector<Row>& unless, const V& value,
                                                const K& key, Z3Context& z3Ctx);

            /**
             * @brief
             @rst
             The distinct states several branched values can be in together: starting from one state with no
             condition, each list of more than one row splits every state by the rows whose conditions can hold with
             it (the two conditions combined and simplified), and a state no row of a list splits is kept as it is.
             States are told apart by their rendered condition :raw-html:`<br />` :raw-html:`<br />`

             A merged master binds a blend and each object's index buffer per branch, and two lists' branches go
             together when their conditions can hold at once; an animated master may bind one blend for its whole
             range and a different index buffer per frame, so every list counts
             @endrst
             *
             * @param lists The branched values
             * @param z3Ctx The context the conditions are combined in
             *
             * @return The states, each a condition -- or a single ``std::nullopt`` when nothing branches
             */
            static std::vector<std::optional<Z3Predicate>> states(const std::vector<const std::vector<Row>*>& lists, Z3Context* z3Ctx);

            /**
             * @brief
             @rst
             The lines of 'rows' written back as a `section`_: each row's ``key = value``, in order, under an ``if`` of its
             condition (:cpp:func:`IfPredPart::getIfPredStr`), consecutive rows of one condition in one ``if`` block. A row
             with no condition, or one that holds in every state, is written with no ``if`` :raw-html:`<br />`
             :raw-html:`<br />`

             The inverse of a collect with \ref withConditions: what a mod writes under its ``if`` blocks, carried
             somewhere else under the same states -- eg. lines put at the top of another `section`_ with
             :cpp:class:`RegIfTemplateAdd`. A row can be made rather than collected (:cpp:func:`GraphCollectRow::conditioned`)
             @endrst
             *
             * @param rows The lines, each with its condition
             * @param z3Ctx The context the written ``if`` lines are parsed in -- it must outlive the result
             * @param name The name of the `section`_. **Default**: ``""``
             *
             * @throws std::invalid_argument A condition with no ``.ini`` predicate equivalent
             *
             * @return The `section`_
             */
            static std::unique_ptr<IfTemplate<K, V, KeyHash, KeyEqual>> templateOf(const std::vector<Row>& rows, Z3Context& z3Ctx,
                                                                                  std::string name = "");

            /**
             * @brief
             @rst
             The rows of 'rows' that are not lines of 'excluding', each line once (the first) -- a line being its key
             (stripped, without regard to case, as 3DMigoto reads it), its value (stripped) and its condition: eg. the
             variables later sections set, carried into a section that sets some of them already
             @endrst
             *
             * @param rows The rows, in order
             * @param excluding Rows whose lines are left out. **Default**: none
             *
             * @return The rows kept, in order
             */
            static std::vector<Row> distinctRows(const std::vector<Row>& rows, const std::vector<Row>& excluding = {});

            /**
             * @brief Empties \ref rows
             */
            void clear() override;

            /**
             * @brief
             @rst
             Files \ref rows under \ref into with :cpp:func:`IniParseData::setCollected` -- nothing when \ref into is
             empty, or for an instantiation whose ``K``/``V`` are not ``std::string``
             @endrst
             *
             * @param data The parser's data
             */
            void fileInto(IniParseData& data) const override;

            /**
             * @brief Collects the rows, replacing those of a previous run -- the groups are not changed
             *
             * @param graphGroups The group of graphs to search for each .ini file
             * @param modType The type of mod. Unused
             * @param modName The name of the mod to fix to. Unused. **Default**: ``""``
             *
             * @return The same groups that were passed in
             */
            GraphGroups& edit(GraphGroups& graphGroups, const ModType* modType, const std::string& modName = "") override;

            /**
             * @brief
             @rst
             One search: appends to \ref rows every occurrence of 'key' in the graph 'graphId', with the graph's
             settings. \ref edit is these searches in order; a caller that orders its searches differently
             runs them itself
             @endrst
             *
             * @param graphGroups The group of graphs to search
             * @param graphId The graph
             * @param key The key
             */
            void collectKey(GraphGroups& graphGroups, const GraphId& graphId, const K& key);

            /**
             * @brief Collects one key from one graph -- what #collectKey does for each graph it reads
             *
             * @param graph The graph, or ``nullptr`` for none
             * @param graphId The id the rows record
             * @param key The key
             */
            void collectGraph(Graph* graph, const GraphId& graphId, const K& key);

            /**
             * @brief
             @rst
             The keys of the graph's `KVPs`_ 'match' accepts, in the order they first appear in its `sections`_,
             leaving out the keys in 'searched' -- what \ref keyMatches searches
             @endrst
             *
             * @param graphGroups The group of graphs
             * @param graphId The graph
             * @param match The test of a key's name
             * @param searched The keys to leave out. **Default**: none
             */
            std::vector<K> matchedKeys(GraphGroups& graphGroups, const GraphId& graphId, const KeyMatch& match,
                                       KeySet searched = {}) const;

            /**
             * @brief The keys of 'graph' that 'match' accepts, in the order they first appear, leaving out the keys in 'searched'
             *
             * @param graph The graph searched, or ``nullptr`` for none
             * @param match The test of a key's name
             * @param searched The keys to leave out
             */
            static std::vector<K> matchedKeysOf(Graph* graph, const KeyMatch& match, KeySet searched);

        private:
            // The settings everyGroup copies per group
            struct GraphSettings {
                ByGraph<std::vector<K>> keys;
                ByGraph<KeyMatch> keyMatches;
                ByGraph<std::vector<K>> contextKeys;
                ByGraph<PartPredicate> partPredicates;
                ByGraph<ValPredicate> valPredicates;
                ByGraph<bool> trackKeys;
                ByGraph<std::optional<KeySet>> keysToTrack;
            };

            GraphSettings takeGraphSettings();
            void putGraphSettings(GraphSettings settings);
            GraphSettings inEveryGroup(const GraphSettings& configured, const GraphGroups& graphGroups) const;

            void collectAll(GraphGroups& graphGroups);
            void addRows(const GraphId& graphId, const K& key, const IterData& iterData, const std::string& rootSection,
                         const std::optional<Z3Predicate>& condition);

            std::vector<Row> rows_;
    };
}

#include "GraphCollect.tpp"

namespace AGRemapCore {
    // note: every translation unit that uses these with <std::string, std::string> would otherwise
    //   instantiate all of their member bodies itself; they are compiled once, in
    //   src/model/strategies/iniFixers/graphGroupEdits/GraphCollectInstantiation.cpp, instead. Any other instantiation still happens implicitly.
    extern template class GraphCollect<std::string, std::string>;
}

#endif
