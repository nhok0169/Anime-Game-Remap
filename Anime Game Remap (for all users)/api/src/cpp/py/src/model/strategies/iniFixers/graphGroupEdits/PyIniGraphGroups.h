#ifndef AGRemapPyBind_PyIniGraphGroups_H
#define AGRemapPyBind_PyIniGraphGroups_H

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
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <pybind11/pybind11.h>

#include "../../../PyIniSectionGraph.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/IIniGraphGroups.h"


namespace py = pybind11;
namespace AGRC = AGRemapCore;


/**
 * @brief
 @rst
 The `Python`_-backed :cpp:class:`AGRemapCore::IIniGraphGroups` -- a live view over the actual
 ``List[IniGraphGroup]`` a caller passed in :raw-html:`<br />` :raw-html:`<br />`

 Every ``graphGroupEdits/`` algorithm lives in `AGRemapCore` and is written against
 :cpp:class:`AGRemapCore::IIniGraphGroups`; this is the implementation that lets those algorithms
 run directly against real `Python`_ objects, with **no conversion at the boundary**. That matters:
 ``IniGraphGroup.graphs`` is a genuine `Python`_ ``dict`` whose *reference* semantics real call
 sites depend on (``MigotoParser.py`` reads ``graphGroups[0].graphs`` back out expecting the same
 object), and the graphs inside it are real ``IniSectionGraph`` `Python`_ objects carrying their own
 keep-alive bookkeeping. Copying either into a C++ container and back would silently break both.
 @endrst
 */
class PyIniGraphGroups: public AGRC::IIniGraphGroups<std::string, std::string> {
    public:
        using Base = AGRC::IIniGraphGroups<std::string, std::string>;
        using Graph = Base::Graph;
        using Section = Base::Section;
        using ModObj = Base::ModObj;

        /**
         * @brief Constructs a view over a Python ``List[IniGraphGroup]``
         *
         * @param graphGroups The list to operate on -- **borrowed**, and mutated in place
         */
        explicit PyIniGraphGroups(py::list graphGroups);

        /**
         * @brief
         @rst
         Hands the graphs in this view's keeping to the keeper of the current #KeepScope, if there is one
         @endrst
         */
        ~PyIniGraphGroups() override;

        /**
         * @brief
         @rst
         While one is alive, a view that ends hands the graphs left in its keeping -- the ones #removeGraph,
         #deepcopyGraph, #createGraph and #adopt took over -- to 'keeper' rather than dropping them
         :raw-html:`<br />` :raw-html:`<br />`

         A view lasts one call of one edit, but :cpp:class:`AGRemapCore::IIniGraphGroups` promises that the graphs it
         hands out stay valid as long as the groups do: a later edit, or a graph that borrows their `sections`_, may
         still point into one. A parser or a fixer holds a scope over a keeper of its own while it runs its edits and
         empties it when it is cleared, so those graphs live as long as they do on the C++ path. Scopes nest: the
         innermost keeper is the current one
         @endrst
         */
        class KeepScope {
            public:
                /**
                 * @brief Makes 'keeper' the current keeper, until this scope ends
                 *
                 * @param keeper The list the graphs are handed to. It must outlive this scope
                 */
                explicit KeepScope(py::list& keeper);
                ~KeepScope();

                KeepScope(const KeepScope&) = delete;
                KeepScope& operator=(const KeepScope&) = delete;

            private:
                py::list* previous_;
        };

        /**
         * @brief The list this view operates on -- the same object the caller passed in
         */
        py::list list() const;

        std::size_t size() const override;
        void insertGroup(std::size_t groupInd) override;
        void removeGroup(std::size_t groupInd) override;
        std::vector<ModObj> modObjs(std::size_t groupInd) const override;
        std::size_t graphCount(std::size_t groupInd) const override;
        Graph* getGraph(std::size_t groupInd, const ModObj& modObj) const override;
        void addGraph(std::size_t groupInd, const ModObj& modObj, Graph* graph) override;
        Graph* removeGraph(std::size_t groupInd, const ModObj& modObj) override;
        Graph* deepcopyGraph(const Graph& src, bool minimal = true, bool newPartIds = true) override;
        Graph* createGraph(std::unordered_map<std::string, Section*> sections, std::vector<std::string> targetSectionNames,
                            bool copySections = false, AGRC::Z3Context* z3Ctx = nullptr) override;

        /**
         * @brief
         @rst
         The `Python`_ object for a graph this view has handed out, or ``None`` if it has never
         seen that graph :raw-html:`<br />` :raw-html:`<br />`

         Needed by any binding that has to hand a core-produced graph back to `Python`_ code (eg.
         a user-supplied ``createToGraph`` callback)
         @endrst
         *
         * @param graph The graph to look up
         */
        py::object graphToPy(const Graph* graph) const;

        /**
         * @brief
         @rst
         Registers an already-constructed `Python`_ ``IniSectionGraph`` with this view, so it can
         later be passed to #addGraph like any graph this view produced itself
         @endrst
         *
         * @param graph The Python graph object to adopt
         *
         * @return The registered graph, or ``nullptr`` if 'graph' is ``None``
         */
        Graph* adopt(py::object graph);

        /**
         * @brief
         @rst
         Drops this view's own references to every graph that is no longer in any group -- the
         graphs #removeGraph, #deepcopyGraph, #createGraph and #adopt left in its keeping
         :raw-html:`<br />` :raw-html:`<br />`

         Breaks :cpp:class:`AGRemapCore::IIniGraphGroups`'s "every pointer stays valid" promise for
         exactly those graphs, so call it only once nothing holds a ``Graph*`` from this view any
         more (``PyMigotoParser::clear`` is the one caller). A graph `Python`_ still references
         elsewhere lives on through that reference

         .. warning::
            Not optional housekeeping. Without it a parser REUSED across ``IniFile.clear()`` kept
            every graph it had ever built, and with them their keep-alive wrappers for `sections`_
            and parts the ``.ini`` file had already freed. `pybind11`_ keeps such a wrapper
            registered at the freed address, so a new object allocated there was cast back to the
            STALE wrapper -- an ``IniSectionGraph`` built over an inline ``IfTemplate`` pinned that
            wrapper instead of the live one, the ``IfTemplate`` died under the graph, and an
            unrelated test much later crashed with an access violation (2026-09-17)
         @endrst
         */
        void releaseDetached();

        /**
         * @brief Converts a #ModObj into the ``(component, object)`` tuple Python keys the graph dicts use
         *
         * @param modObj The mod object to convert
         */
        static py::tuple modObjToPy(const ModObj& modObj);

        /**
         * @brief The inverse of #modObjToPy
         *
         * @param key The Python key to convert
         */
        static ModObj modObjFromPy(const py::handle& key);

        /**
         * @brief Several mod objects from Python: ``None`` (none), one ``(component, object)`` tuple, or a list of them
         * @param objs The Python value
         */
        static std::vector<ModObj> modObjsFromPy(const py::handle& objs);

        /**
         * @brief The inverse of #modObjsFromPy: ``None`` for none, else a list of tuples
         * @param objs The mod objects
         */
        static py::object modObjsToPy(const std::vector<ModObj>& objs);

    private:
        py::list graphGroups_;

        // Every graph this view has ever handed out, keyed by the raw pointer core algorithms
        // identify it by. This is what makes 'addGraph(..., Graph*)' expressible against Python
        // objects at all: pybind11 can't cast a bare AGRC::IniSectionGraph<py::object, ...>*
        // back to Python (only the derived PyIniSectionGraph is a registered type), so the
        // pointer -> object direction has to be remembered rather than recomputed.
        mutable std::unordered_map<const Graph*, py::object> handles_;

        // Strong references to graphs that are (currently) in no group at all -- a fresh
        // deepcopyGraph/createGraph result, or one taken back out by removeGraph. Keeps
        // IIniGraphGroups's "every pointer stays valid for this object's lifetime" promise.
        py::list ownedGraphs_;

        // The keeper of the innermost KeepScope alive, or nullptr
        static inline thread_local py::list* keeper_ = nullptr;

        py::object group(std::size_t groupInd) const;
        py::dict groupGraphs(std::size_t groupInd) const;
        Graph* track(py::object graph) const;
};

#endif
