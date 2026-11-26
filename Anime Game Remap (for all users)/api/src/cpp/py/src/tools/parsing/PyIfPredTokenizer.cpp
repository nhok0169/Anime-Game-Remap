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

#include "PyIfPredTokenizer.h"

#include <pybind11/stl.h>

#include "AGRemapCore/tools/parsing/IfPredTokenizer.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppIfPredTokenizer(pybind11::module_ &m) {
    // Real Python subclass of FilteredTokenizer (base already registered by
    // initCppFilteredTokenizer, called before this in bindings.cpp) -- inherits every
    // FilteredTokenizer/BaseTokenizer method (simplifiedMaximalMunch, addKeyword, tokens, ...)
    // for free through normal Python MRO, nothing to rebind here.
    //
    // Registered under the bare 'IfPredTokenizer' name (no 'Cpp' prefix) -- the pure-Python class it
    // replaced is deleted, so nothing shadows this registration.
    py::class_<AGRC::IfPredTokenizer, AGRC::FilteredTokenizer>(m, "IfPredTokenizer", R"doc(
This class inherits from :class:`FilteredTokenizer`

The tokenizer used for conditional predicates within a .ini file

eg.

.. code-block:: ini
    :linenos:
    :emphasize-lines: 1,3

    if pred1
        ...
    else if pred2
        ...
    endif

Parameters
----------
setup: :class:`bool`
    Whether to initialize all the setup for the tokenizer automatically by calling :meth:`setup` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``
    )doc")

        .def(py::init<bool>(), py::arg("setup") = true)

        .def_static("shaderOperands", &AGRC::IfPredTokenizer::shaderOperands, R"doc(
3DMigoto's shader operands, the names a predicate reads with no ``$``: ``vs``, ``ps``, ``cs``, ``ds``, ``gs`` and ``hs``,
each the ``filter_index`` of the shader of that type bound for the current draw (eg. ``if vs != 037730.0``, false in the
outline passes ORFix tags). Each is read as a variable of its own name, as a ``$`` variable is

Returns
-------
List[:class:`str`]
    The operands
    )doc");
}
