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

#include "PyIniFixBuilder.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include "PyBaseIniFixer.h"
#include "../PyStrategyFactory.h"
#include "../iniParsers/PyBaseIniParser.h"
#include "../../../data/PyGIMICharBuilders.h"
#include "AGRemapCore/model/Version.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


/**
 * Wraps a Python callable as a core Factory.
 *
 * The callable is captured by value: a builder outlives the expression that made it (ModType holds
 * one in a shared_ptr), so borrowing would dangle.
 */
AGRC::IniFixBuilder::Factory fixFactoryFromPy(py::object factory) {
    return [factory = std::move(factory)](AGRC::BaseIniParser<>* parser,
                                              const std::string& toModName,
                                              std::optional<int> modTypeId) -> std::shared_ptr<AGRC::BaseIniFixer<>> {
            // build()/buildAll() are plain C++ calls the core may make from anywhere, so the GIL
            // is not already held.
            py::gil_scoped_acquire gil;

            py::object result = factory(py::cast(parser, py::return_value_policy::reference),
                                        py::cast(toModName),
                                        modTypeId.has_value() ? py::cast(*modTypeId) : py::none());

            // holdPyStrategy, not a plain shared_ptr cast -- see its own note on why that quietly
            // loses a Python subclass's identity.
            return holdPyStrategy<PyBaseIniFixer, AGRC::BaseIniFixer<>>(std::move(result));
        };
}


void initCppIniFixBuilder(py::module_ &m) {
    // Opaque on purpose: the rows are C++ factories, and the only table that exists is
    // IniFixBuilderData's. Registering it is what lets 'builderArgs' hand back the real thing
    // rather than a bool.
    py::class_<AGRC::IniFixBuilder::ArgsRepo, py::smart_holder>(m, "CppIniFixBuilderArgs", R"doc(
The version-dependent lookup table a :class:`IniFixBuilder` resolves its factory from

Opaque: there is no way to build one from Python yet. It is exposed so a builder that *has* one --
every mod type from :meth:`GIBuilder.all` does -- can say so
    )doc");


    py::class_<AGRC::IniFixBuilder, py::smart_holder>(m, "IniFixBuilder", R"doc(
A factory that builds the :class:`CppBaseIniFixer` that fixes one mod onto another

What :attr:`ModType.iniFixBuilder` holds. It comes in two flavours:

* **Fixed** -- one factory used for every .ini file, whatever its version
* **Version-dependent** -- a lookup table consulted on every :meth:`build`

Unlike the parse and remove builders, one source mod may be fixed onto **several** targets, which
is what :meth:`buildAll` exists for -- normally you want that rather than :meth:`build`

Parameters
----------
factory: Optional[Callable[[:class:`CppBaseIniParser`, :class:`str`], Optional[:class:`BaseIniFixer`]]]
    Called to build each fixer, with the parser that read the .ini file and the name of the mod
    being fixed **to** :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``, which uses :meth:`defaultFactory`

.. note::
    Only the fixed flavour is constructible from Python -- see :class:`CppIniFixBuilderArgs`
    )doc")

        .def(py::init<>())

        .def(py::init([](py::object factory) {
                 if (factory.is_none()) {
                     return std::make_unique<AGRC::IniFixBuilder>();
                 }

                 return std::make_unique<AGRC::IniFixBuilder>(fixFactoryFromPy(std::move(factory)));
             }),
             py::arg("factory") = py::none())

        .def_static("defaultFactory", []() {
                        AGRC::IniFixBuilder::Factory factory = AGRC::IniFixBuilder::defaultFactory();

                        return py::cpp_function(
                            [factory](AGRC::BaseIniParser<>* parser, const std::string& toModName,
                                      std::optional<int> modTypeId) {
                                return factory(parser, toModName, modTypeId);
                            },
                            py::arg("parser"), py::arg("toModName"), py::arg("modTypeId") = py::none());
                    },
                    R"doc(
The factory used when none is supplied -- builds a :class:`MigotoFixer` owning its own fix context

Returns
-------
Callable[[:class:`CppBaseIniParser`, :class:`str`, Optional[:class:`int`]], :class:`CppBaseIniFixer`]
    The default factory -- the third argument is the :class:`ModTypeId` of the mod type being fixed
    **from**, which is what lets the built fixer's context resolve its own mod type
        )doc")

        .def_property_readonly("builderArgs",
                               [](const AGRC::IniFixBuilder& self) { return self.getBuilderArgs().get(); },
                               py::return_value_policy::reference_internal,
                               py::doc(R"doc(
The lookup table this builder resolves factories from, or ``None`` if it is a fixed-factory builder

:class:`CppIniFixBuilderArgs`
        )doc"))

        .def_property_readonly("errorOnNotFound", &AGRC::IniFixBuilder::getErrorOnNotFound,
                               py::doc(R"doc(
Whether :meth:`build` raises rather than falling back when the key has no row

:class:`bool`
        )doc"))

        .def("factoryOf", [](const AGRC::IniFixBuilder& self, const std::string& fromModName, const std::string& toModName,
                             const std::optional<AGRC::Version>& fromVersion, const std::optional<AGRC::Version>& toVersion) {
                 return PyIniFixFactory{self.factoryOf(fromModName, toModName, fromVersion, toVersion)};
             },
             py::arg("fromModName"), py::arg("toModName"), py::arg("fromVersion") = py::none(), py::arg("toVersion") = py::none(),
             py::doc(R"doc(
The factory :meth:`build` builds with for these keys, without building anything: a runtime override
(:class:`CppStrategyOverrides`) first, then the fixed factory or the :attr:`builderArgs` row, else :meth:`defaultFactory`.
A shipped fix's config is read off it -- eg. :meth:`WWMIFixerConfig.ofFactory`

Parameters
----------
fromModName: :class:`str`
    The name of the mod being fixed **from**

toModName: :class:`str`
    The name of the mod being fixed **to**

fromVersion: Optional[:class:`Version`]
    The game version the .ini file originates from; ``None`` means the latest listed

toVersion: Optional[:class:`Version`]
    The game version being fixed to; ``None`` means the latest listed

Returns
-------
:class:`CppIniFixFactory`
    The factory
        )doc"))

        .def("build", &AGRC::IniFixBuilder::build,
             py::arg("parser"), py::arg("fromModName"), py::arg("toModName"),
             py::arg("fromVersion") = py::none(), py::arg("toVersion") = py::none(),
             py::arg("modTypeId") = py::none(),
             py::doc(R"doc(
Builds the fixer for **one** target mod

Use :meth:`buildAll` when the target is not known up front, which is the normal case

Parameters
----------
parser: :class:`CppBaseIniParser`
    The parser that read the .ini file being fixed

fromModName: :class:`str`
    The name of the mod being fixed **from**

toModName: :class:`str`
    The name of the mod being fixed **to**

fromVersion: Optional[:class:`Version`]
    The game version the .ini file originates from :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

toVersion: Optional[:class:`Version`]
    The game version to fix to :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`CppBaseIniFixer`
    The built fixer -- the very same object a Python factory returned, when one was given
        )doc"))

        .def("buildAll", &AGRC::IniFixBuilder::buildAll,
             py::arg("parser"), py::arg("fromModName"), py::arg("fromVersion") = py::none(),
             py::arg("toVersion") = py::none(), py::arg("filteredToModNames") = py::none(),
             py::arg("modTypeId") = py::none(),
             py::doc(R"doc(
Builds one fixer per mod 'fromModName' can be fixed onto

Parameters
----------
parser: :class:`CppBaseIniParser`
    The parser that read the .ini file being fixed

fromModName: :class:`str`
    The name of the mod being fixed **from**

fromVersion: Optional[:class:`Version`]
    The game version the .ini file originates from :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

toVersion: Optional[:class:`Version`]
    The game version to fix to :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

filteredToModNames: Optional[Set[:class:`str`]]
    Only build fixers for these target mods :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``, meaning every target

Returns
-------
List[Tuple[:class:`str`, :class:`CppBaseIniFixer`]]
    One ``(toModName, fixer)`` pair per target mod, in no particular order
        )doc"));
}
