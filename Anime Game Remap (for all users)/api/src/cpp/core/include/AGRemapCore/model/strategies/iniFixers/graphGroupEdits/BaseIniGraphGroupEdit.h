#ifndef AGRemapCore_BaseIniGraphGroupEdit_H
#define AGRemapCore_BaseIniGraphGroupEdit_H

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
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/model/strategies/iniFixers/BaseIniPartEdit.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IIniGraphGroups.h"


namespace AGRemapCore {

    class IniFile;
    class ModType;

    /**
     * @brief
     @rst
     Base class for a filter that edits a group of caller/callee graphs across many ``.ini`` files
     :raw-html:`<br />` :raw-html:`<br />`

     Note that this derives from :cpp:class:`BaseIniPartEdit` **directly**, not from
     :cpp:class:`BaseIniGraphPartEdit`, since this edits whole
     *groups* of graphs rather than one part within a single graph :raw-html:`<br />`
     :raw-html:`<br />`

     .. note::
        Every method here works through :cpp:class:`IIniGraphGroups` rather than a concrete
        container, so one implementation serves both a plain C++ caller and the `pybind11`_ layer
        -- see that interface's own top-level note for why that seam is necessary here and nowhere
        else in this codebase
     @endrst
     *
     * @tparam K The type of the keys stored in a referenced :cpp:class:`IfContentPart`
     * @tparam V The type of the values stored in a referenced :cpp:class:`IfContentPart`
     * @tparam KeyHash A hasher for ``K``. Defaults to ``std::hash<K>``
     * @tparam KeyEqual An equality comparator for ``K``. Defaults to ``std::equal_to<K>``
     */
    template <typename K = std::string, typename V = std::string, typename KeyHash = std::hash<K>, typename KeyEqual = std::equal_to<K>>
    class BaseIniGraphGroupEdit: public BaseIniPartEdit {
        public:

            /**
             * @brief The group of graphs for each ``.ini`` file
             */
            using GraphGroups = IIniGraphGroups<K, V, KeyHash, KeyEqual>;

            /**
             * @brief The type of graph held in a group
             */
            using Graph = typename GraphGroups::Graph;

            /**
             * @copydoc IniGraphGroup::ModObj
             */
            using ModObj = typename GraphGroups::ModObj;

            /**
             * @brief
             @rst
             Identifies one graph within a #GraphGroups :raw-html:`<br />` :raw-html:`<br />`

             A named holder rather than a positional tuple, reusing :cpp:type:`IniGraphGroup::ModObj` for the two name
             fields rather than restating them
             @endrst
             */
            struct GraphId {
                /**
                 * @brief The index of the .ini file -- an index into the #GraphGroups sequence
                 */
                std::size_t iniIndex = 0;

                /**
                 * @brief The name of the component and the name of the mod object
                 */
                ModObj modObj;

                GraphId() = default;

                /**
                 * @brief Constructs a graph id
                 *
                 * @param iniIndex The index of the .ini file
                 * @param comp The name of the component
                 * @param obj The name of the mod object
                 */
                GraphId(std::size_t iniIndex, std::string comp, std::string obj):
                    iniIndex(iniIndex), modObj(std::move(comp), std::move(obj)) {}

                bool operator==(const GraphId& other) const {
                    return iniIndex == other.iniIndex && modObj == other.modObj;
                }

                bool operator!=(const GraphId& other) const {
                    return !(*this == other);
                }
            };

            /**
             * @brief Hashes a #GraphId, so it can key an unordered container
             */
            struct GraphIdHash {
                std::size_t operator()(const GraphId& id) const {
                    std::size_t indHash = std::hash<std::size_t>{}(id.iniIndex);
                    std::size_t modObjHash = typename IniGraphGroup<K, V, KeyHash, KeyEqual>::ModObjHash{}(id.modObj);
                    return indHash ^ (modObjHash + 0x9e3779b9 + (indHash << 6) + (indHash >> 2));
                }
            };

            /**
             * @brief
             @rst
             Edits a group of caller/callee graphs with state info from 'ini' :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                The base implementation forwards straight to #edit and **ignores 'ini' entirely**
                -- see :cpp:func:`BaseIniGraphEdit::editFromIni`'s own note
             @endrst
             *
             * @param graphGroups The group of graphs to edit for each .ini file, modified in place
             * @param ini The associated original .ini file. **Nullable**
             * @param modType The type of mod to fix. **Nullable**
             * @param modName The name of the mod to fix to. **Default**: ``""``
             *
             * @return The same groups that were passed in, after editing
             */
            virtual GraphGroups& editFromIni(GraphGroups& graphGroups, IniFile* ini, const ModType* modType,
                                              const std::string& modName = "");

            /**
             * @brief
             @rst
             Edits a group of caller/callee graphs. No-op by default (returns 'graphGroups'
             untouched)
             @endrst
             *
             * @param graphGroups The group of graphs to edit for each .ini file, modified in place
             * @param modType The type of mod to fix. **Nullable**
             * @param modName The name of the mod to fix to. **Default**: ``""``
             *
             * @return The same groups that were passed in, after editing
             */
            virtual GraphGroups& edit(GraphGroups& graphGroups, const ModType* modType, const std::string& modName = "");

            /**
             * @brief
             @rst
             Retrieves the corresponding graph from a group of graphs :raw-html:`<br />`
             :raw-html:`<br />`

             .. note::
                ``nullptr`` is the "not found" answer, following
                :cpp:func:`IniSectionGraph::getSection`'s found-or-``nullptr``-or-throw
                convention
             @endrst
             *
             * @param graphGroups The group of graphs for each .ini file
             * @param id Which graph to retrieve
             * @param errorOnNotFound Whether to throw when no graph is found. **Default**: ``true``
             *
             * @throw std::out_of_range If no graph is found and 'errorOnNotFound' is ``true``
             *
             * @return
             @rst
             The found graph, or ``nullptr`` if there is none and 'errorOnNotFound' is ``false``.
             Non-owning -- the graph stays owned by 'graphGroups'
             @endrst
             */
            static Graph* getGraph(const GraphGroups& graphGroups, const GraphId& id, bool errorOnNotFound = true);

            /**
             * @brief Whether a graph of any of 'objs' is in any group of 'graphGroups'
             * @param graphGroups The groups of graphs
             * @param objs The objects
             */
            static bool heldAnywhere(const GraphGroups& graphGroups, const std::vector<ModObj>& objs);

            /**
             * @brief
             @rst
             An edit's gates on what the groups hold: whether 'onlyWith' is empty or a graph of one of its objects is in a
             group, and no graph of an object of 'onlyWithout' is -- see :cpp:member:`GraphCreate::onlyWith`
             @endrst
             *
             * @param graphGroups The groups of graphs
             * @param onlyWith Objects one of which must have a graph somewhere; empty for no such gate
             * @param onlyWithout Objects none of which may have a graph anywhere; empty for no such gate
             */
            /**
             * @brief
             @rst
             The graphs of one mod object in the ``.ini`` files linked to the one being edited: each linked file
             with the graph of that object's `sections`_ there
             @endrst
             */
            using LinkedGraphs = std::vector<std::pair<IniFile*, Graph*>>;

            /**
             * @brief
             @rst
             The graphs of a mod object in the linked ``.ini`` files, classified as the edited file's own -- set by the
             parser whose list runs this edit (:cpp:func:`MigotoParser::linkedGraphsOf`), empty otherwise. Read by
             :cpp:member:`GraphCollect::linked`
             @endrst
             */
            std::function<LinkedGraphs(const ModObj&)> linkedGraphs;

            static bool gatesPass(const GraphGroups& graphGroups, const std::vector<ModObj>& onlyWith,
                                  const std::vector<ModObj>& onlyWithout);

            /**
             * @brief Adds a graph to the group of graphs
             *
             * @param graphGroups The group of graphs for each .ini file
             * @param id Where to add the graph
             * @param graph
             @rst
             The graph to add -- one 'graphGroups' already owns, per
             :cpp:class:`IIniGraphGroups`'s ownership contract
             @endrst
             *
             * @return
             @rst
             Whether the graph was added -- ``false`` if ``id.iniIndex`` is out of range for
             'graphGroups'
             @endrst
             */
            static bool addGraph(GraphGroups& graphGroups, const GraphId& id, Graph* graph);

            /**
             * @brief
             @rst
             The edit's name as a step of a fixer's list -- what a step of a user's own is put after
             (:cpp:func:`TemplateFixer::insertStep`). Empty (the default) for an unnamed step; a
             :cpp:class:`GraphVarApply` is named after the variable it makes
             @endrst
             */
            std::string name;

            /**
             * @brief Names 'edit' 'name' (#name), as a step of a list
             *
             * @param name The step's name
             * @param edit The edit to name
             *
             * @return 'edit'
             */
            template <typename Edit>
            static Edit* named(const std::string& name, Edit* edit) {
                edit->name = name;
                return edit;
            }
    };
}

#include "BaseIniGraphGroupEdit.tpp"

namespace AGRemapCore {
    // note: every translation unit that uses BaseIniGraphGroupEdit<std::string, std::string> would otherwise
    //   instantiate all of its member bodies itself; they are compiled once, in
    //   src/model/strategies/iniFixers/graphGroupEdits/BaseIniGraphGroupEditInstantiation.cpp, instead. Another instantiation still happens implicitly as before.
    extern template class BaseIniGraphGroupEdit<std::string, std::string>;
}

#endif
