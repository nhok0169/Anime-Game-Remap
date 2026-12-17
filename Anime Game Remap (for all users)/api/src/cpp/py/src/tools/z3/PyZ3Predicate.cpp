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

#include "PyZ3Predicate.h"

#include "AGRemapCore/tools/z3/Z3Context.h"
#include "AGRemapCore/tools/z3/Z3Predicate.h"
#include "../PyRanges.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppZ3Predicate(pybind11::module_ &m) {
    py::class_<AGRC::Z3Predicate>(m, "Z3Predicate", R"doc(
An opaque, boolean-sorted `Z3`_ predicate -- produced by :meth:`IfPredPart.getLogicQuery`, and the
input :meth:`IfPredPart.getIfPredStr` expects

.. note::
    Supports Python's ``copy`` module: both ``copy.copy(x)`` and ``copy.deepcopy(x)`` return a
    real, independent copy

.. warning::
    ``&``/``|``/``~`` (and :meth:`isSatisfiable`, since it builds a solver over this predicate's
    own context) all require every operand to belong to the same :class:`Z3Context` (see
    :meth:`belongsTo`/:meth:`sameContext`) -- combining predicates from two different contexts is
    a `Z3`_-level precondition violation that is not guaranteed to raise a catchable error. Use
    :meth:`IfPredPart.reparent` to move a predicate into a different context first if it isn't
    already guaranteed to match
    )doc")
        .def("toString", &AGRC::Z3Predicate::toString,
    py::doc(R"doc(
The predicate rendered as a `Z3`_ SMT-LIB2 expression string

Returns
-------
:class:`str`
    The string form of the predicate
        )doc"))

        .def("__str__", &AGRC::Z3Predicate::toString)
        .def("__repr__", [](const AGRC::Z3Predicate &self) { return "Z3Predicate(" + self.toString() + ")"; })

        .def("__copy__", [](const AGRC::Z3Predicate &self) { return self; })
        .def("__deepcopy__", [](const AGRC::Z3Predicate &self, const py::dict &) { return self; })

        .def("__and__", &AGRC::Z3Predicate::operator&, py::arg("other"),
    py::doc(R"doc(
Logical AND with another predicate; supports the ``&`` operator

Parameters
----------
other: :class:`Z3Predicate`
    The predicate to combine with -- must belong to the same :class:`Z3Context` as this predicate
    (see :meth:`belongsTo`)

Returns
-------
:class:`Z3Predicate`
    The combined predicate, in this predicate's own context
        )doc"))

        .def("__or__", &AGRC::Z3Predicate::operator|, py::arg("other"),
    py::doc(R"doc(
Logical OR with another predicate; supports the ``|`` operator

Parameters
----------
other: :class:`Z3Predicate`
    The predicate to combine with -- must belong to the same :class:`Z3Context` as this predicate
    (see :meth:`belongsTo`)

Returns
-------
:class:`Z3Predicate`
    The combined predicate, in this predicate's own context
        )doc"))

        .def("__invert__", &AGRC::Z3Predicate::operator!,
    py::doc(R"doc(
Logical negation of this predicate; supports the ``~`` operator

Returns
-------
:class:`Z3Predicate`
    The negated predicate, in this predicate's own context
        )doc"))

        .def("simplify", &AGRC::Z3Predicate::simplify,
    py::doc(R"doc(
A simplified, logically-equivalent form of this predicate

Returns
-------
:class:`Z3Predicate`
    The simplified predicate
        )doc"))

        .def("solverSimplify", &AGRC::Z3Predicate::solverSimplify,
    py::doc(R"doc(
A simplified, logically-equivalent form of this predicate that also uses what the predicate
itself implies -- eg. the condition of branch *n* of an ``if`` / ``else if`` chain,
``x != 0 AND x != 1 AND ... AND x == n``, comes back as ``x == n``, which :meth:`simplify`
leaves as it found it

Returns
-------
:class:`Z3Predicate`
    The simplified predicate
        )doc"))

        .def("withValue", &AGRC::Z3Predicate::withValue, py::arg("variable"), py::arg("value"),
    py::doc(R"doc(
This predicate with 'variable' set to 'value', simplified

What a condition says in the one state where the variable holds that value: eg. a mod binds a texture under
``if vs == 1718.3``, its own ``filter_index`` on the shader of a pass, and a fix that draws that part on another
character's pass asks what the binding's condition is on that pass -- ``vs`` set to ``1718.3``. A predicate that does not
read the variable comes back as it is (simplified)

Parameters
----------
variable: :class:`str`
    The variable, spelled as a condition spells it (``vs``, ``$swapvar``: `Z3`_ names are case-sensitive)

value: :class:`str`
    The value, as an ``.ini`` writes a number (``1718.3``, ``2``)

Returns
-------
:class:`Z3Predicate`
    The predicate
        )doc"))

        .def("isSatisfiable", &AGRC::Z3Predicate::isSatisfiable,
    py::doc(R"doc(
Whether this predicate is satisfiable -- ie. whether some assignment of its free variables makes
it evaluate to ``True``, checked via a real `Z3`_ solver

Returns
-------
:class:`bool`
    Whether this predicate is satisfiable
        )doc"))

        .def("sameContext", &AGRC::Z3Predicate::sameContext, py::arg("other"),
    py::doc(R"doc(
Whether 'other' belongs to the same :class:`Z3Context` as this predicate (a plain identity check,
not a check of logical equivalence)

Parameters
----------
other: :class:`Z3Predicate`
    The predicate to compare against

Returns
-------
:class:`bool`
    Whether both predicates share the same underlying `Z3`_ context
        )doc"))

        .def("belongsTo", &AGRC::Z3Predicate::belongsTo, py::arg("ctx"),
    py::doc(R"doc(
Whether this predicate belongs to 'ctx' (a plain identity check, not a check of logical equivalence)

Parameters
----------
ctx: :class:`Z3Context`
    The context to compare against

Returns
-------
:class:`bool`
    Whether this predicate belongs to 'ctx'
        )doc"))

        .def_static("trueValue", &AGRC::Z3Predicate::trueValue, py::arg("ctx"),
    py::doc(R"doc(
The literal ``True`` predicate, in the given `Z3`_ context

Parameters
----------
ctx: :class:`Z3Context`
    The context the returned predicate will belong to

Returns
-------
:class:`Z3Predicate`
    The literal ``True`` predicate
        )doc"))

        .def_static("falseValue", &AGRC::Z3Predicate::falseValue, py::arg("ctx"),
    py::doc(R"doc(
The literal ``False`` predicate, in the given `Z3`_ context

Parameters
----------
ctx: :class:`Z3Context`
    The context the returned predicate will belong to

Returns
-------
:class:`Z3Predicate`
    The literal ``False`` predicate
        )doc"))

        // PyRanges, not the core Ranges: only the former is a registered pybind11 type
        .def_static("valuesOf", [](AGRC::Z3Context& ctx, const std::string& variable, const PyRanges<long long>& values) {
            return AGRC::Z3Predicate::valuesOf(ctx, variable, values);
        }, py::arg("ctx"), py::arg("variable"), py::arg("values"),
    py::doc(R"doc(
That 'variable' holds one of 'values', with the fewest comparisons

'values' is read as its runs of consecutive integers. A run of three or more values is a range,
``variable >= a && variable <= b``; a run of one or two is its equalities (``variable == a``, two comparisons either
way); the runs are ORed. A `Z3`_ variable of an ``.ini`` condition is a real number, so a predicate with any range also
says the variable is an integer -- without that, ``0 <= $x <= 11`` would let ``$x`` be ``0.5``, a value none of the
equalities of an ``if`` chain covers. A run unbounded on one side is ``variable >= a`` (or ``<= b``).

``{0, 1, 2, 3}`` is ``0 <= $x <= 3``; ``{0, 1, 2, 5, 6, 7}`` is ``(0 <= $x <= 2) || (5 <= $x <= 7)``; ``{0, 2, 4, 6, 8}``
is five equalities. No values is ``False``; every value is ``True``

Parameters
----------
ctx: :class:`Z3Context`
    The context the returned predicate will belong to

variable: :class:`str`
    The variable, spelled as a condition spells it (``$swapvar``: `Z3`_ names are case-sensitive, so ``$SwapVar`` is
    another variable)

values: :class:`Ranges`
    The values

Returns
-------
:class:`Z3Predicate`
    The predicate
        )doc"));
}
