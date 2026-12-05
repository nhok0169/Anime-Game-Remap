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

#include <vector>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "AGRemapCore/tools/z3/LogicTools.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppLogicTools(pybind11::module_ &m) {
    py::class_<AGRC::LogicTools>(m, "LogicTools", R"doc(
Predicates over the conditions an .ini's lines hold under: when a set of rows holds (:meth:`conditionOf`), and whether a
condition can hold (:meth:`sometimes`), must hold (:meth:`always`) or cannot hold (:meth:`never`) over every state of the
.ini's variables :raw-html:`<br />` :raw-html:`<br />`

A row a collect filed with conditions (:class:`GraphCollect`'s ``withConditions``) carries the condition its part runs
under. So "does the mod ever bind a diffuse on its body" is
``LogicTools.sometimes(LogicTools.conditionOf(GraphCollect.rowsOf(rows, body, "ps-t0"), z3))``, and "does its body always
skip the game's draw" is ``LogicTools.always(LogicTools.conditionOf(GraphCollect.rowsOf(rows, body, "handling", "skip"), z3))``
    )doc")
        .def_static("conditionOf", py::overload_cast<const std::vector<AGRC::LogicTools::Row>&, AGRC::Z3Context&>(&AGRC::LogicTools::conditionOf),
                    py::arg("rows"), py::arg("z3Ctx"), py::doc(R"doc(
When some row of 'rows' holds: the OR of their conditions, in 'z3Ctx' (a condition of another context is reparented into
it). ``true`` when a row has no condition -- it always holds -- and ``false`` when 'rows' is empty

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The rows, eg. what :meth:`GraphCollect.rowsOf` keeps of a collect's rows

z3Ctx: :class:`Z3Context`
    The context the condition is built in

Raises
------
:class:`ValueError`
    If a condition cannot be reparented into 'z3Ctx'

Returns
-------
:class:`Z3Predicate`
    The condition
        )doc"))
        .def_static("sometimes", &AGRC::LogicTools::sometimes, py::arg("predicate"), py::doc(R"doc(
Whether 'predicate' holds in SOME state of its variables (it is satisfiable)

Parameters
----------
predicate: :class:`Z3Predicate`
    The predicate

Returns
-------
:class:`bool`
    Whether it can hold
        )doc"))
        .def_static("always", &AGRC::LogicTools::always, py::arg("predicate"), py::doc(R"doc(
Whether 'predicate' holds in EVERY state of its variables (its negation is not satisfiable)

Parameters
----------
predicate: :class:`Z3Predicate`
    The predicate

Returns
-------
:class:`bool`
    Whether it must hold
        )doc"))
        .def_static("never", &AGRC::LogicTools::never, py::arg("predicate"), py::doc(R"doc(
Whether 'predicate' holds in NO state of its variables (it is not satisfiable)

Parameters
----------
predicate: :class:`Z3Predicate`
    The predicate

Returns
-------
:class:`bool`
    Whether it cannot hold
        )doc"));
}
