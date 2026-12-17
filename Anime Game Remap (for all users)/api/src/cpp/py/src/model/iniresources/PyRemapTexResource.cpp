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

#include "PyRemapTexResource.h"

#include <functional>
#include <memory>
#include <string>

#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include "AGRemapCore/model/iniresources/RemapTexResource.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/BaseTexFilter.h"
#include "../iniresources/PyIniGroupedResource.h"
#include "AGRemapCore/model/strategies/texEditors/BaseTexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "../../tools/PyRefFunction.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppRemapTexAddResource(pybind11::module_ &m) {
    // No stats-taking methods rebound here -- same reasoning as PyRemapBlendResource.cpp: every
    // RemapIniResourceMixin-declared method is inherited via real Python inheritance from
    // RemapIniResource, dispatching correctly to this class's own overrides through the vtable.
    // py::smart_holder -- its base (RemapIniResource) uses it, and a holder type must stay
    // consistent throughout one inheritance chain.
    py::class_<AGRC::RemapTexAddResource, AGRC::RemapIniResource, py::smart_holder>(m, "RemapTexAddResource", R"doc(
This class inherits from :class:`RemapIniResource`

Class for adding a brand new texture file used by the overall remap process
    )doc")

        // 'fixFunc' through toPyRefFunction: pybind11's own conversion hands the callable a COPY of
        // the resource, so anything it set on the resource was lost.
        .def(py::init([](const std::string &iniFolderPath, const std::string &srcPath, std::shared_ptr<AGRC::BaseTexEditor> texCreator,
                         std::string type, const PyOptionalCallable<bool(AGRC::RemapTexAddResource&)> &fixFunc) {
                 return std::make_unique<AGRC::RemapTexAddResource>(iniFolderPath, srcPath, std::move(texCreator), std::move(type),
                                                                    toPyRefFunction<bool(AGRC::RemapTexAddResource&)>(fixFunc));
             }),
             py::arg("iniFolderPath"), py::arg("srcPath"), py::arg("texCreator"), py::arg("type") = "resourceRemapTexAdd",
             py::arg("fixFunc") = py::none(), py::doc(R"doc(
Constructs a new texture-add resource

Parameters
----------
iniFolderPath: :class:`str`
    The path to the folder of the .ini file

srcPath: :class:`str`
    The file path to the resource

texCreator: :class:`CppBaseTexEditor`
    The texture creator used to create the ``.dds`` file if it's missing -- eg. a :class:`TexCreator`. Held, not
    copied, so a subclass's own :meth:`~CppBaseTexEditor.fix` is the one that runs

type: :class:`str`
    The name for the type of resource

    **Default**: ``"resourceRemapTexAdd"``

fixFunc: Optional[Callable[[:class:`RemapTexAddResource`], :class:`bool`]]
    Custom function for fixing the resource, overriding the default behavior if given

    **Default**: ``None``
        )doc"))

        .def_readwrite("texCreator", &AGRC::RemapTexAddResource::texCreator, py::doc(R"doc(
Optional[:class:`CppBaseTexEditor`]: The texture creator used to create the ``.dds`` file if it's missing --
held, not copied, so a subclass's own :meth:`~CppBaseTexEditor.fix` is the one that runs. ``None`` creates nothing
        )doc"))
        .def_readwrite("compressAllowed", &AGRC::RemapTexAddResource::compressAllowed, py::doc(R"doc(
:class:`bool`: Whether the created texture may be written compressed. ``False`` runs :attr:`texCreator` with its
compression off -- when it is a :class:`CppTexCreator` -- and puts its own setting back afterwards, so a creator
shared with other resources is left as it was

**Default**: ``True``
        )doc"))

        .def_property("fixFunc",
            [](const AGRC::RemapTexAddResource &self) {
                return fromPyRefFunction(self.fixFunc);
            },
            [](AGRC::RemapTexAddResource &self, const PyOptionalCallable<bool(AGRC::RemapTexAddResource&)> &fixFunc) {
                self.fixFunc = toPyRefFunction<bool(AGRC::RemapTexAddResource&)>(fixFunc);
            }, py::doc(R"doc(
Optional[Callable[[:class:`RemapTexAddResource`], :class:`bool`]]: Custom function for fixing the resource, overriding the default behavior if set
        )doc"))

        .def("fix", &AGRC::RemapTexAddResource::fix, py::doc(R"doc(
Fixes the resource -- calls the custom 'fixFunc' if set at construction, otherwise creates the
texture file at ``srcPath`` if it doesn't already exist

Returns
-------
:class:`bool`
    Whether the resource was fixed
        )doc"));
}


void initCppRemapTexEditResource(pybind11::module_ &m) {
    // Same reasoning as initCppRemapTexAddResource above, which this deliberately mirrors.
    py::class_<AGRC::RemapTexEditResource, AGRC::RemapIniFixResource, py::smart_holder>(m, "RemapTexEditResource", R"doc(
This class inherits from :class:`RemapIniFixResource`

Class for editing a texture file used by the overall remap process

The texture counterpart to :class:`RemapBlendResource`, and shaped like it rather than like
:class:`RemapTexAddResource`: an **edit** reads one file and writes another, so it carries the
``srcPath``/``fixedPath`` pair. An *add* has only the one path
    )doc")

        .def(py::init([](const std::string &iniFolderPath, const std::string &srcPath, const std::string &fixedPath,
                         std::shared_ptr<AGRC::BaseTexEditor> texEditor, std::string type, const PyOptionalCallable<bool(AGRC::RemapTexEditResource&)> &fixFunc) {
                 return std::make_unique<AGRC::RemapTexEditResource>(iniFolderPath, srcPath, fixedPath, std::move(texEditor), std::move(type),
                                                                     toPyRefFunction<bool(AGRC::RemapTexEditResource&)>(fixFunc));
             }),
             py::arg("iniFolderPath"), py::arg("srcPath"), py::arg("fixedPath"), py::arg("texEditor"),
             py::arg("type") = "resourceRemapTexEdit",
             py::arg("fixFunc") = py::none(), py::doc(R"doc(
Constructs a new texture-edit resource

Parameters
----------
iniFolderPath: :class:`str`
    The path to the folder of the .ini file

srcPath: :class:`str`
    The file path to the resource

fixedPath: :class:`str`
    The file path to the fixed resource

texEditor: :class:`CppBaseTexEditor`
    The texture editor used to edit the ``.dds`` file -- eg. a :class:`TexEditor`. Held, not copied, so a
    subclass's own :meth:`~CppBaseTexEditor.fix` is the one that runs

type: :class:`str`
    The name for the type of resource

    **Default**: ``"resourceRemapTexEdit"``

fixFunc: Optional[Callable[[:class:`RemapTexEditResource`], :class:`bool`]]
    Custom function for fixing the resource, overriding the default behavior if given

    **Default**: ``None``
        )doc"))

        .def_readwrite("texEditor", &AGRC::RemapTexEditResource::texEditor, py::doc(R"doc(
Optional[:class:`CppBaseTexEditor`]: The texture editor used to edit the ``.dds`` file -- held, not copied, so a
subclass's own :meth:`~CppBaseTexEditor.fix` is the one that runs. ``None`` edits nothing
        )doc"))
        .def_readwrite("compressAllowed", &AGRC::RemapTexEditResource::compressAllowed, py::doc(R"doc(
:class:`bool`: Whether the edited texture may be written compressed. ``False`` runs :attr:`texEditor` with its
compression off -- when it is a :class:`CppTexEditor` -- and puts its own setting back afterwards, so an editor
shared with other resources is left as it was

**Default**: ``True``
        )doc"))

        .def_property("fixFunc",
            [](const AGRC::RemapTexEditResource &self) {
                return fromPyRefFunction(self.fixFunc);
            },
            [](AGRC::RemapTexEditResource &self, const PyOptionalCallable<bool(AGRC::RemapTexEditResource&)> &fixFunc) {
                self.fixFunc = toPyRefFunction<bool(AGRC::RemapTexEditResource&)>(fixFunc);
            }, py::doc(R"doc(
Optional[Callable[[:class:`RemapTexEditResource`], :class:`bool`]]: Custom function for fixing the resource, overriding the default behavior if set
        )doc"))

        .def("fix", &AGRC::RemapTexEditResource::fix, py::doc(R"doc(
Fixes the resource -- calls the custom 'fixFunc' if set at construction, otherwise edits the
texture at ``srcPath`` and writes the result to ``fixedPath``

Returns
-------
:class:`bool`
    Whether the resource was fixed
        )doc"));
}


// The Python-facing TexGuideGroupResource: a PyIniGroupedResource (its members in a Python dict, as every Python-built
// group's are) that fixes as the core one does (TexGuideGroupResource::fixGuided)
class PyTexGuideGroupResource: public PyIniGroupedResource, public AGRC::RemapIniResourceMixin {
    public:
        PyTexGuideGroupResource(std::string name, std::string guideType, py::list filters, bool isBuilt):
            PyIniGroupedResource(std::move(name), py::dict(), nullptr, isBuilt),
            guideType(std::move(guideType)), filters(std::move(filters)) {}

        std::string guideType;
        py::list filters;

        bool fixIsFixed(const AGRC::RemapStats& stats) const override {
            return AGRC::TexGuideGroupResource::editsFixed(memberResources(), stats);
        }

        bool fixExists(const AGRC::RemapStats& stats) const override {
            return AGRC::TexGuideGroupResource::editsExist(memberResources(), stats);
        }

    protected:
        bool _fix() override {
            py::gil_scoped_acquire gil;
            std::vector<AGRC::BaseTexFilter*> raw;
            for (auto filter : filters) {
                if (!py::isinstance<AGRC::BaseTexFilter>(filter)) {
                    throw py::type_error("TexGuideGroupResource.filters: every filter must be a CppBaseTexFilter");
                }
                raw.push_back(filter.cast<AGRC::BaseTexFilter*>());
            }
            return AGRC::TexGuideGroupResource::fixGuided(memberResources(), guideType, raw);
        }
};


void initCppTexGuideGroupResource(pybind11::module_ &m) {
    py::class_<PyTexGuideGroupResource, PyIniGroupedResource, AGRC::RemapIniResourceMixin, py::smart_holder>(m, "TexGuideGroupResource", R"doc(
This class inherits from :class:`IniGroupedResource` and :class:`RemapIniResourceMixin`

A group of textures where one GUIDES the edit of the others: its member of :attr:`guideType` -- eg. a slot's diffuse, read
as an input (:attr:`ResGroupCollect.inputResTypes`) -- is handed to every filter in :attr:`filters` as its guide
(:meth:`CppBaseTexFilter.setGuide`), and then every texture edit among its members (a :class:`RemapTexEditResource`) is
fixed. A light map's bands gated by the diffuse beside it is the case. A member several groups share
(:attr:`ResGroupCollect.perFileResTypes`) is written by the first group to fix it

Parameters
----------
name: :class:`str`
    The name of the group

guideType: :class:`str`
    The :attr:`IniResource.type` of the member that guides

filters: List[:class:`CppBaseTexFilter`]
    The filters the guide is handed to

isBuilt: :class:`bool`
    Whether the group is ready to be fixed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``
    )doc")
        .def(py::init([](std::string name, std::string guideType, py::list filters, bool isBuilt) {
            return std::make_unique<PyTexGuideGroupResource>(std::move(name), std::move(guideType), std::move(filters), isBuilt);
        }), py::arg("name"), py::arg("guideType"), py::arg("filters"), py::arg("isBuilt") = true)
        .def_readwrite("guideType", &PyTexGuideGroupResource::guideType,
            py::doc(":class:`str`: The :attr:`IniResource.type` of the member that guides"))
        .def_readwrite("filters", &PyTexGuideGroupResource::filters,
            py::doc("List[:class:`CppBaseTexFilter`]: The filters the guide is handed to"))
;
}
