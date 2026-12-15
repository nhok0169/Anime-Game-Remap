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

#include "PyGIMIFixTools.h"

#include <string>
#include <utility>
#include <vector>

#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include "PyGIMICharBuilders.h"         // PyIniParseFactory / PyIniFixFactory, the same wrappers
                                        // CppStrategyOverrides recognises
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixData/SideMeshes.h"
#include "AGRemapCore/data/IniFixData/TexFxLayout.h"

// TexEditor::Filter is std::function<void(TextureFile&)>, and pybind11/functional.h needs the
// COMPLETE type to decide how to convert it -- see PyGIMICharBuilders.cpp's identical note.
#include "AGRemapCore/model/files/TextureFile.h"
#include "../tools/PyRefFunction.h"
#include "../model/strategies/texEditors/PyTexEditor.h"   // PyTexFilter


namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppGIMIFixTools(pybind11::module_ &m) {
    // ------------------------------------------------------------------- TexFx's per-layout calls
    py::class_<AGRC::TexFxLayout>(m, "TexFxLayout", R"doc(
Which of `TexFx`_'s per-layout sub-commands a remapped part calls

TexFx has one entry point per shader layout: ``.0`` for a part with no normal map, ``.1`` for one whose normal map sits at
``ps-t0`` (``T.0`` / ``T.1``, ``Transparency.0`` / ``.1``, ``TN.0`` / ``.1``, ``C.0`` / ``.1`` and the rest). A mod's call
names its OWN character's layout, so a remap that moves a part between layouts moves the call too. The unsuffixed names
are TexFx's own aliases: ``T``, ``Transparency``, ``C`` and ``Component`` mean ``.0``, the Natlan families ``TN``,
``TNat``, ``TransparencyNatlan``, ``CN``, ``CNat`` and ``ComponentNatlan`` mean ``.1``

Examples
--------
Every TexFx call of a part moved onto the layout with no normal map, one :class:`RegNewVals` per family:

.. code-block:: python
    :linenos:

    import FixRaidenBoss2 as FRB

    switches = [FRB.RegNewVals({"run": FRB.ReplaceIf(call, lambda value, modType, call = call:
                                                     FRB.TexFxLayout.retarget(value, False) == call)})
                for call in FRB.TexFxLayout.calls(False)]
    )doc")
        .def_static("retarget", &AGRC::TexFxLayout::retarget, py::arg("value"), py::arg("normalMap"), py::doc(R"doc(
The same family's call for the given layout, or ``None`` when ``value`` is not one of TexFx's per-layout sub-commands or
already names that layout. Case-insensitive, as 3DMigoto matches a path

Parameters
----------
value: :class:`str`
    A ``run =`` value

normalMap: :class:`bool`
    Whether the layout is the one with a normal map at ``ps-t0``

Returns
-------
Optional[:class:`str`]
    The call for that layout
        )doc"))
        .def_static("isCall", &AGRC::TexFxLayout::isCall, py::arg("value"), py::doc(R"doc(
Whether a ``run =`` value calls one of TexFx's command lists: the value, stripped, is :attr:`IniKeywords.TexFxFolder`, a
``\`` and a command list's name, matched without regard to case, as 3DMigoto matches a command list's path

Parameters
----------
value: :class:`str`
    The ``run =`` value

Returns
-------
:class:`bool`
    Whether it calls TexFx
        )doc"))
        .def_static("calls", &AGRC::TexFxLayout::calls, py::arg("normalMap"), py::doc(R"doc(
Every family's call for the given layout, in TexFx's order

Parameters
----------
normalMap: :class:`bool`
    Whether the layout is the one with a normal map at ``ps-t0``

Returns
-------
List[:class:`str`]
    ``T.0``, ``Transparency.0``, ... or ``T.1``, ``Transparency.1``, ..., each under TexFx's command list folder
        )doc"))
        .def_static("switches", [](bool normalMap) {
            py::list result;
            for (auto& edit : AGRC::TexFxLayout::switches(normalMap)) {
                result.append(py::cast(std::move(edit)));
            }
            return result;
        }, py::arg("normalMap"), py::doc(R"doc(
The register edits that move every TexFx call in a part onto the given layout's variant -- one :class:`RegNewVals` per
family, each rewriting only the calls :meth:`retarget` would

Parameters
----------
normalMap: :class:`bool`
    Whether the layout is the one with a normal map at ``ps-t0``

Returns
-------
List[:class:`RegNewVals`]
    The edits, in TexFx's order
        )doc"));

    // ------------------------------------------------------------------- side meshes, both templates
    py::class_<AGRC::SideMeshes>(m, "SideMeshes", R"doc(
A mod's sections on the SOURCE character's side meshes (its own draws that are no mod object -- the face, the
head-upper), written again on the TARGET's: see :attr:`GIMIClassicFixer.Table.sideMeshes`
    )doc")
        .def_static("build", &AGRC::SideMeshes::build, py::arg("fileTxt"), py::arg("hashes"), py::arg("srcName"),
                    py::arg("fromVersion"), py::arg("types"), py::arg("targetName"), py::arg("toVersion"), py::doc(R"doc(
The re-issued sections: each section of ``fileTxt`` whose ``hash`` is one of the SOURCE's side meshes of a type in
``types``, its body copied and its ``hash`` replaced by the TARGET's of the same type, renamed with the target's
name and the Remap keyword. A mesh both characters share is left to the mod's own section

Parameters
----------
fileTxt: :class:`str`
    The mod's ``.ini`` text

hashes: :class:`Hashes`
    The hash table both characters' side meshes are filed in

srcName: :class:`str`
    The source's mod type name

fromVersion: Optional[:class:`Version`]
    The version the mod is written for, ``None`` for the latest

types: List[:class:`str`]
    The side-mesh hash types, eg. ``["ib_face", "ib_headupper"]``

targetName: :class:`str`
    The name the target's side-mesh rows are filed under

toVersion: Optional[:class:`Version`]
    The version the fix is for, ``None`` for the latest

Returns
-------
:class:`str`
    The sections with a leading comment, or an empty string
        )doc"));

}

// The defs whose signatures name a type bound after initCppGIMIFixTools, added after initCppIniFile (bindings.cpp):
// pybind11 bakes a def()'s signature when it is registered. TexFxLayout.calledIn takes a IniFile
void initCppGIMIFixToolsLate(pybind11::module_ &m) {
    auto cls = py::reinterpret_borrow<py::class_<AGRC::TexFxLayout>>(py::type::of<AGRC::TexFxLayout>());
    cls
        .def_static("calledIn", &AGRC::TexFxLayout::calledIn, py::arg("ini"), py::doc(R"doc(
Whether the .ini file 'ini' calls `TexFx`_ anywhere: any ``run =`` line of the file's text that :meth:`isCall`. The
whole file, not only what its objects reach: a pending TexFx request is left by any draw

Parameters
----------
ini: :class:`IniFile`
    The .ini file

Returns
-------
:class:`bool`
    Whether it calls TexFx
        )doc"));
}
