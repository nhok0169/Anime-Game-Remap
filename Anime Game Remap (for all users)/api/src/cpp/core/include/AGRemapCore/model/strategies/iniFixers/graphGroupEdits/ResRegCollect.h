#ifndef AGRemapCore_ResRegCollect_H
#define AGRemapCore_ResRegCollect_H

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

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/SectionIterData.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphGroupRemap.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IniFileResEditContext.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/resEdits/ResEdit.h"
#include "AGRemapCore/tools/Ranges.h"


namespace AGRemapCore {

    class IniFile;
    class ModType;

    /**
     * @brief
     @rst
     This class inherits from :cpp:class:`BaseIniGraphGroupEdit`

     Creates the :cpp:class:`IniSectionGraph` for a particular resource :raw-html:`<br />`
     :raw-html:`<br />`

     Runs in three phases. First it **collects** every reference to the resource -- a
     :cpp:class:`GraphCollect` of the registers named in \ref srcRegs, \ref extraSrcRegs and
     \ref srcRegMatches, recording where each register naming the resource appears. Then, optionally, it **remaps** those source graphs (see \ref remaps). Finally, for
     each resource subtype in \ref resEdits, it works out the fixed name of every collected
     reference, rewrites it in place, and hands the collected set to that subtype's
     :cpp:class:`BaseResEdit` to build the resource's own graph and models

     .. warning::
        The references are collected once, from the graphs as they are when this edit runs, and the resource's
        graph and models are built from that set. Nothing updates them afterwards: a later edit that renames,
        copies, moves or removes a section holding one of the references leaves them describing where the
        references used to be. Order it after the edits that reshape the graphs it reads
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class ResRegCollect: public BaseIniGraphGroupEdit<K, V, KeyHash, KeyEqual> {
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
             * @brief The per-part iteration data the predicates are handed
             */
            using IterData = SectionIterData<K, V, KeyHash, KeyEqual>;

            /**
             * @brief The ranges of valid `KVP`_ order indices a \ref PartPredicate returns
             */
            using OrderRanges = Ranges<long long>;

            /**
             * @brief The resource edit each resource subtype is built with
             */
            using ResEdit = BaseResEdit<K, V, KeyHash, KeyEqual>;

            /**
             * @brief The ``.ini`` file the resources are built for
             */
            using Context = typename ResEdit::Context;

            /**
             * @brief The graph remapper this uses when \ref remaps is set
             */
            using Remapper = GraphGroupRemap<K, V, KeyHash, KeyEqual>;

            /**
             * @copydoc GraphGroupRemap::RenameFunc
             */
            using RenameFunc = typename Remapper::RenameFunc;

            /**
             * @brief
             @rst
             Restricts collection to specific order indices of a :cpp:class:`IfContentPart` -- an
             empty ``std::function`` means the whole part
             @endrst
             */
            using PartPredicate = std::function<OrderRanges(const IterData&)>;

            /**
             * @brief
             @rst
             Decides whether one reference to the resource should be collected -- takes the register
             name holding the reference, the name of the resource being referenced, and the part it
             was found in. An empty ``std::function`` accepts everything
             @endrst
             */
            using ResPredicate = std::function<bool(const K&, const V&, const IterData&)>;

            /**
             * @brief A map keyed by which graph something applies to
             */
            template <typename T>
            using ByGraph = tsl::ordered_map<GraphId, T, GraphIdHash>;

            /**
             * @brief
             @rst
             The different registers that reference the particular resource, keyed by which
             :cpp:class:`IniSectionGraph` to search
             @endrst
             */
            ByGraph<K> srcRegs;

            /**
             * @brief
             @rst
             More registers to search a graph for, besides its entry in \ref srcRegs -- a graph
             named here and not there is searched for these alone :raw-html:`<br />` :raw-html:`<br />`

             What it is for: one resource bound at SEVERAL registers of one graph, collected by ONE
             edit. Each \ref resEdits entry builds its resources once per \ref edit, so a second
             collect sharing the same edit would repoint its references at names nothing declares;
             searching every register in one collect builds them all together. A \ref ResPredicate
             is handed the register it is judging, so it can still tell the registers apart
             @endrst
             */
            ByGraph<std::vector<K>> extraSrcRegs;

            /**
             * @brief A test of a register's name -- see \ref srcRegMatches
             */
            using RegMatch = std::function<bool(const K&)>;

            /**
             * @brief
             @rst
             Registers to search a graph for by a test of their NAME rather than the names themselves:
             every key of the graph's `KVPs`_ the test accepts is searched as if \ref extraSrcRegs
             named it, in the order the keys first appear :raw-html:`<br />` :raw-html:`<br />`

             What it is for: a resource bound at whichever register of a family its role lands on --
             eg. every texture register (``ps-t0``, ``ps-t1``, ...) of a list -- without listing every
             register the family could use. A key \ref srcRegs or \ref extraSrcRegs already names for
             the graph is searched once
             @endrst
             */
            ByGraph<RegMatch> srcRegMatches;

            /**
             * @brief
             @rst
             The key to bind the collected resource's fixed name to, instead of overwriting the one
             it was READ from -- empty for the usual behaviour :raw-html:`<br />` :raw-html:`<br />`

             What it is for: an edited copy that has to sit ALONGSIDE the original rather than
             replace it. Without this a texture edit is a move -- the register it collected from
             ends up pointing at the edited file and the original is referenced by nothing
             :raw-html:`<br />` :raw-html:`<br />`

             The new key is APPENDED to the part, so it reads after the one it was collected from
             @endrst
             */
            std::optional<K> bindToReg;

            /**
             * @brief
             @rst
             Describes how a resource should be built, keyed by the name of the resource's subtype
             :raw-html:`<br />` :raw-html:`<br />`

             The edits are **borrowed**, not owned -- they routinely outlive one edit run and are
             shared with whatever constructed them
             @endrst
             */
            tsl::ordered_map<std::string, ResEdit*> resEdits;

            /**
             * @brief
             @rst
             Resources handed to every edit in \ref resEdits as if a register had named them, besides the ones
             the registers do :raw-html:`<br />` :raw-html:`<br />`

             What it is for: a file the fix needs that no line binds -- eg. a game texture a texture edit
             compares against. A collect builds only what it finds, so such a file would never be made. Each
             name is built under its fixed name (:cpp:func:`BaseResEdit::getFixResourceName`), and no line
             is rewritten for it. **Default**: empty
             @endrst
             */
            std::vector<V> extraResources;

            /**
             * @brief Which order indices to collect from, keyed by which graph the predicate applies to
             */
            ByGraph<PartPredicate> partPredicates;

            /**
             * @brief Which references to collect, keyed by which graph the predicate applies to
             */
            ByGraph<ResPredicate> resPredicates;

            /**
             * @brief
             @rst
             A \ref ResPredicate that collects a reference only when its value is a resource NAME,
             not a 3dmigoto statement opening with one of 'keywords' (see
             :cpp:func:`IniNamingTools::hasKeywordPrefix`) -- ``ref ResourceX`` binds a resource already
             declared, so collecting it as a file would look for a section called ``ref ResourceX``
             @endrst
             *
             * @param keywords The statements to skip. **Default**: ``ref``
             */
            static ResPredicate skipsKeywords(std::vector<std::string> keywords = {IniKeywords::Ref});

            /**
             * @brief
             @rst
             Whether to remap the graphs searched from \ref srcRegs, keyed first by the source graph
             and then by the resource subtype :raw-html:`<br />` :raw-html:`<br />`

             Empty means "no remapping at all", which is a genuinely different case from "remap
             nothing" -- see \ref edit
             @endrst
             */
            ByGraph<tsl::ordered_map<std::string, typename Remapper::RemapTarget>> remaps;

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
             Which `KVP`_ keys to track while searching each graph. A missing entry (or
             ``std::nullopt``) tracks every key encountered
             @endrst
             */
            ByGraph<std::optional<std::unordered_set<K, KeyHash, KeyEqual>>> keysToTrack;

            /**
             * @brief
             @rst
             Whether every setting keyed by a graph applies in EVERY group that holds that graph,
             rather than only in the group its ``iniIndex`` names :raw-html:`<br />` :raw-html:`<br />`

             When ``true``, each \ref edit first copies every entry of \ref srcRegs, \ref extraSrcRegs,
             \ref srcRegMatches, \ref partPredicates, \ref resPredicates, \ref remaps, \ref trackKeys and
             \ref keysToTrack once for each group holding the entry's graph (its component and mod
             object), with that group's index, and runs on the copies. The configured index is
             ignored, and the settings themselves are left as they were :raw-html:`<br />`
             :raw-html:`<br />`

             A target in \ref remaps is placed RELATIVE to its source: it lands as many groups after
             the source's group as it was configured to, so a remap configured within one group is a
             remap within each group. A target that would land before the first group is dropped
             :raw-html:`<br />` :raw-html:`<br />`

             What it is for: a collect configured before the number of groups is known -- eg. in a
             fixer whose edits make copies of the ``.ini`` -- that still builds each resource once
             for all the groups together (see \ref resourcesPerGroup for one per group). **Default**: ``false``
             @endrst
             */
            bool everyGroup = false;

            /**
             * @brief
             @rst
             With \ref everyGroup, whether each group builds the resources ITS OWN sections name, into
             itself, rather than one build of every group's resources together :raw-html:`<br />`
             :raw-html:`<br />`

             The edit then runs once per group, on the settings \ref everyGroup copies into that group alone,
             and each resource edit's target graph (its ``resModObj``) keeps its distance from the configured
             group -- the lowest group \ref srcRegs, \ref extraSrcRegs and \ref srcRegMatches name -- as a
             target in \ref remaps does. A target that would land before the first group is not built
             :raw-html:`<br />` :raw-html:`<br />`

             What it is for: copies of an ``.ini`` file that must each declare the resources they bind
             (3DMigoto reads a resource only from the file that declares it), without declaring the other
             copies' too. Without \ref everyGroup it does nothing. **Default**: ``false``
             @endrst
             */
            bool resourcesPerGroup = false;

            /**
             * @brief One collected reference to the resource
             */
            struct ResCall {
                /**
                 * @brief The order index the reference was found at within its part
                 */
                long long orderInd = 0;

                /**
                 * @brief The name of the resource `section`_ being referenced
                 */
                V val;
            };

            /**
             * @brief
             @rst
             The calls to the resource, keyed by source graph, then `section`_ name, then the id of
             the part within that `section`_ :raw-html:`<br />` :raw-html:`<br />`

             Rebuilt from scratch by every \ref edit, and cleared again afterwards by
             \ref editFromIni -- it is scratch state, not configuration
             @endrst
             */
            ByGraph<tsl::ordered_map<std::string, tsl::ordered_map<std::size_t, std::vector<ResCall>>>> resCalls;

            /**
             * @brief Constructs a new resource-collecting edit
             *
             * @param srcRegs The registers that reference the resource, keyed by which graph to search
             * @param resEdits How each resource subtype is built. Borrowed, not owned
             */
            ResRegCollect(ByGraph<K> srcRegs = {}, tsl::ordered_map<std::string, ResEdit*> resEdits = {});

            /**
             * @brief Clears \ref resCalls and every resource edit's own saved state
             */
            void clear() override;

            /**
             * @brief
             @rst
             \ref edit, against a real ``.ini`` file -- **the only form that actually builds
             anything** :raw-html:`<br />` :raw-html:`<br />`

             This class does two things: it *collects* the references to a resource, and it *builds*
             that resource. Only the first happens without a :cpp:class:`IniResEditContext` to build
             into -- and :cpp:func:`BaseIniGraphGroupEdit::editFromIni` deliberately drops its
             ``ini``, so inheriting it left a plain C++ caller with no way to reach the second half
             at all. The resources were silently never built, the references silently never
             repointed, and the run reported zero of them :raw-html:`<br />` :raw-html:`<br />`

             The `pybind11`_ layer has always overridden this to supply its own context; this is the
             C++ counterpart, over :cpp:class:`IniFileResEditContext`

             :raw-html:`<br />`

             .. note::
                Only an instantiation whose ``K``/``V`` are both ``std::string`` gets a context --
                :cpp:class:`IniFileResEditContext` is that instantiation specifically, the same
                constraint :cpp:func:`GIMISectionClassifier::defaultConfig` works under. Any other
                falls back to the collect-only behaviour, exactly as before
             @endrst
             *
             * @param graphGroups The group of graphs to edit for each .ini file, modified in place
             * @param ini The .ini file the resources are built for -- **nullptr collects without building**
             * @param modType The type of mod to fix. Unused directly -- reaches the resource edits only
             * @param modName The name of the mod to fix to. **Default**: ``""``
             */
            GraphGroups& editFromIni(GraphGroups& graphGroups, IniFile* ini, const ModType* modType,
                                      const std::string& modName = "") override;

            /**
             * @brief Collects, remaps and builds -- see this class's own description
             *
             * @param graphGroups The group of graphs to edit for each .ini file, modified in place
             * @param ctx The .ini file the resources are built for
             * @param modType The type of mod to fix. Unused directly -- reaches the resource edits only
             * @param modName The name of the mod to fix to. **Default**: ``""``
             *
             * @return The same groups that were passed in, after editing
             */
            GraphGroups& editWithContext(GraphGroups& graphGroups, Context& ctx, const ModType* modType,
                                          const std::string& modName = "");

            /**
             * @brief
             @rst
             Collects and remaps, but builds nothing -- there is no ``.ini`` file to build resources
             for
             @endrst
             *
             * @param graphGroups The group of graphs to edit for each .ini file, modified in place
             * @param modType The type of mod to fix
             * @param modName The name of the mod to fix to. **Default**: ``""``
             *
             * @return The same groups that were passed in, after editing
             */
            GraphGroups& edit(GraphGroups& graphGroups, const ModType* modType, const std::string& modName = "") override;

        private:
            // What a remapped source graph turned into, keyed by source graph then resource subtype.
            struct RemappedGraph {
                Graph* graph = nullptr;
                RenameFunc renameFunc;
                bool partIdRefreshRequired = false;
            };

            using RemappedGraphs = ByGraph<tsl::ordered_map<std::string, RemappedGraph>>;

            // The settings everyGroup copies per group
            struct GraphSettings {
                ByGraph<K> srcRegs;
                ByGraph<std::vector<K>> extraSrcRegs;
                ByGraph<RegMatch> srcRegMatches;
                ByGraph<PartPredicate> partPredicates;
                ByGraph<ResPredicate> resPredicates;
                ByGraph<tsl::ordered_map<std::string, typename Remapper::RemapTarget>> remaps;
                ByGraph<bool> trackKeys;
                ByGraph<std::optional<std::unordered_set<K, KeyHash, KeyEqual>>> keysToTrack;
            };

            GraphSettings takeGraphSettings();
            void putGraphSettings(GraphSettings settings);
            GraphSettings inEveryGroup(const GraphSettings& configured, const GraphGroups& graphGroups) const;
            static GraphSettings inGroup(GraphSettings settings, std::size_t group);
            static std::optional<std::size_t> configuredGroup(const GraphSettings& configured);

            GraphGroups& remapGraphs(GraphGroups& graphGroups, RemappedGraphs* remappedGraphs);
            void collectResourceNames(const std::string& resSubType, ResEdit& resEdit,
                                       typename ResEdit::CollectedSections& collectedSections, GraphGroups& graphGroups,
                                       RemappedGraphs* remappedGraphs, bool editGraph, const std::string& modName);
            GraphGroups& editImpl(GraphGroups& graphGroups, Context* ctx, const ModType* modType, const std::string& modName);
            GraphGroups& collectAndBuild(GraphGroups& graphGroups, Context* ctx, const std::string& modName);
    };
}

#include "ResRegCollect.tpp"

namespace AGRemapCore {
    // note: every translation unit that uses these with <std::string, std::string> would otherwise
    //   instantiate all of their member bodies itself; they are compiled once, in
    //   src/model/strategies/iniFixers/graphGroupEdits/ResRegCollectInstantiation.cpp, instead. Any other instantiation still happens implicitly.
    extern template class ResRegCollect<std::string, std::string>;
}

#endif
