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

#include <array>
#include <map>
#include <memory>
#include <string>
#include <utility>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "AGRemapCore/model/iniresources/VGTransformGroupResource.h"
#include "../iniresources/PyIniGroupedResource.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


// The Python-facing VGTransformGroupResource: a PyIniGroupedResource (its members in a Python dict, as every Python-built group's
// are) that fixes as the core one does (VGTransformGroupResource::transform)
class PyVGTransformGroupResource: public PyIniGroupedResource, public AGRC::RemapIniResourceMixin {
    public:
        PyVGTransformGroupResource(std::string name, AGRC::VGTransformConfig config, bool isBuilt):
            PyIniGroupedResource(std::move(name), py::dict(), nullptr, isBuilt), config(std::move(config)) {}

        AGRC::VGTransformConfig config;

    protected:
        bool _fix() override {
            return AGRC::VGTransformGroupResource::transform(memberResources(), config).has_value();
        }
};


void initCppVGTransform(pybind11::module_ &m) {
    using Rotation = std::array<std::array<double, 3>, 3>;
    using Translation = std::array<double, 3>;
    using Pose = std::array<std::array<double, 4>, 3>;

    py::class_<AGRC::VGTransform>(m, "VGTransform", R"doc(
A rigid transform of a mesh's rest pose: a turn, then a move

Parameters
----------
rotation: List[List[:class:`float`]]
    The turn, a 3 x 3 rotation matrix by rows :raw-html:`<br />` :raw-html:`<br />`

    **Default**: no turn

translation: List[:class:`float`]
    The move after the turn, in the units of the position buffer :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``[0, 0, 0]``

pose: List[List[:class:`float`]]
    The pose of the bone the group goes to, at one moment: a 3 x 4 matrix by rows, all groups' in one space. Only the poses of the
    groups a vertex shares matter, and only against each other: with every pose the same, a shared vertex takes the weighted mean
    of its transforms :raw-html:`<br />` :raw-html:`<br />`

    **Default**: the identity
    )doc")
        .def(py::init([](Rotation rotation, Translation translation, Pose pose) {
            return AGRC::VGTransform{rotation, translation, pose};
        }), py::arg("rotation") = AGRC::VGTransform().rotation, py::arg("translation") = AGRC::VGTransform().translation,
            py::arg("pose") = AGRC::VGTransform().pose)
        .def_readwrite("rotation", &AGRC::VGTransform::rotation,
            py::doc("List[List[:class:`float`]]: The turn, a 3 x 3 rotation matrix by rows"))
        .def_readwrite("translation", &AGRC::VGTransform::translation,
            py::doc("List[:class:`float`]: The move after the turn, in the units of the position buffer"))
        .def_readwrite("pose", &AGRC::VGTransform::pose,
            py::doc("List[List[:class:`float`]]: The pose of the bone the group goes to, at one moment: a 3 x 4 matrix by rows, all groups' in one space"));

}


void initCppVGTransformGroupResource(pybind11::module_ &m) {
    py::class_<AGRC::VGTransformConfig>(m, "VGTransformConfig", R"doc(
How a :class:`VGTransformGroupResource` moves the vertices of a mesh

Parameters
----------
transforms: Dict[:class:`int`, :class:`VGTransform`]
    Each vertex group's transform, by the group's index in the `blend`_ member :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``{}``

positionType: :class:`str`
    The :attr:`IniResource.type` of the member that is written: the mesh's position buffer :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``"position"``

blendType: :class:`str`
    The :attr:`IniResource.type` of the member the vertex groups are read from: the mesh's `blend`_ :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``"blend"``
    )doc")
        .def(py::init([](std::map<long long, AGRC::VGTransform> transforms, std::string positionType, std::string blendType) {
            return AGRC::VGTransformConfig{std::move(transforms), std::move(positionType), std::move(blendType)};
        }), py::arg("transforms") = std::map<long long, AGRC::VGTransform>{}, py::arg("positionType") = "position", py::arg("blendType") = "blend")
        .def_readwrite("transforms", &AGRC::VGTransformConfig::transforms,
            py::doc("Dict[:class:`int`, :class:`VGTransform`]: Each vertex group's transform, by the group's index in the `blend`_ member"))
        .def_readwrite("positionType", &AGRC::VGTransformConfig::positionType,
            py::doc(":class:`str`: The :attr:`IniResource.type` of the member that is written: the mesh's position buffer"))
        .def_readwrite("blendType", &AGRC::VGTransformConfig::blendType,
            py::doc(":class:`str`: The :attr:`IniResource.type` of the member the vertex groups are read from: the mesh's `blend`_"));

    py::class_<PyVGTransformGroupResource, PyIniGroupedResource, AGRC::RemapIniResourceMixin, py::smart_holder>(m, "VGTransformGroupResource", R"doc(
This class inherits from :class:`IniGroupedResource` and :class:`RemapIniResourceMixin`

A group that moves the vertices of chosen vertex groups in a mesh's REST pose. It is for a part whose bone has no counterpart in
the target's skeleton that holds it in place: on a bone that turns with the part, but rests turned from it, the part is right
once its rest pose is turned by the same amount. Miyabi's elbow guard is the case: the bone of MiyabiBlossom at the same spot is
scaled to under half on one axis, and the forearm's rests turned 42 degrees from the guard :raw-html:`<br />` :raw-html:`<br />`

Each vertex moves by its :attr:`VGTransformConfig.transforms`, each in proportion to the vertex's weight on that group, and its
normal and tangent turn with it, keeping their lengths. Every other vertex is written as it was :raw-html:`<br />` :raw-html:`<br />`

A vertex several groups share is skinned by the mean of their bones' poses, so the mean of their transforms alone leaves it off
its place, by more the further those transforms differ. With the bones' :attr:`VGTransform.pose`, the vertex is put where, at that
moment, it lands on the mean of where each group on its own would carry it :raw-html:`<br />` :raw-html:`<br />`

The position member (:attr:`VGTransformConfig.positionType`) is the one the fix writes, with an
:attr:`IniFixResource.fixedPath`. The `blend`_ member (:attr:`VGTransformConfig.blendType`) is an input
(:attr:`ResGroupCollect.inputResTypes`), collected in the same state of the mod: the `blend`_ BEFORE any vertex group remap. With
a `blend`_ that cannot be read, the positions are written as they were

Parameters
----------
name: :class:`str`
    The name of the group

config: :class:`VGTransformConfig`
    How it moves the vertices

isBuilt: :class:`bool`
    Whether the group is ready to be fixed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``
    )doc")
        .def(py::init([](std::string name, AGRC::VGTransformConfig config, bool isBuilt) {
            return std::make_unique<PyVGTransformGroupResource>(std::move(name), std::move(config), isBuilt);
        }), py::arg("name"), py::arg("config"), py::arg("isBuilt") = true)
        .def_readwrite("config", &PyVGTransformGroupResource::config, py::doc(":class:`VGTransformConfig`: How it moves the vertices"))
        .def_static("transform", [](const std::vector<AGRC::IniResource*>& members, const AGRC::VGTransformConfig& config) {
            return AGRC::VGTransformGroupResource::transform(members, config);
        }, py::arg("members"), py::arg("config"), R"doc(
Writes the position member of 'members' moved by 'config' -- see :class:`VGTransformGroupResource`

Parameters
----------
members: List[:class:`IniResource`]
    The group's members

config: :class:`VGTransformConfig`
    How it moves the vertices

Returns
-------
Optional[:class:`int`]
    How many vertices moved. ``None`` when the position buffer cannot be read, and nothing is written
        )doc");
}
