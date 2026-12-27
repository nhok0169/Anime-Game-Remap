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

#include <memory>
#include <string>
#include <utility>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "AGRemapCore/model/iniresources/IbSplitGroupResource.h"
#include "../iniresources/PyIniGroupedResource.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


// The Python-facing IbSplitGroupResource: a PyIniGroupedResource (its members in a Python dict, as every Python-built group's
// are) that fixes as the core one does (IbSplitGroupResource::split)
class PyIbSplitGroupResource: public PyIniGroupedResource, public AGRC::RemapIniResourceMixin {
    public:
        PyIbSplitGroupResource(std::string name, AGRC::IbSplitConfig config, bool isBuilt):
            PyIniGroupedResource(std::move(name), py::dict(), nullptr, isBuilt), config(std::move(config)) {}

        AGRC::IbSplitConfig config;

    protected:
        bool _fix() override {
            return AGRC::IbSplitGroupResource::split(memberResources(), config).has_value();
        }
};


void initCppIbSplitGroupResource(pybind11::module_ &m) {
    py::class_<AGRC::IbSplitConfig>(m, "IbSplitConfig", R"doc(
How an :class:`IbSplitGroupResource` splits an index buffer

Parameters
----------
ranges: List[Tuple[:class:`int`, :class:`int`]]
    The channel's values, each an inclusive range, that TAKE a triangle :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``[]``

texcoordLayout: List[Tuple[:class:`str`, :class:`str`]]
    The texcoord buffer's elements in order, each ``(semantic name, DXGI format name)``
    (:meth:`VbFile.parseFormatName`), eg. GIMI's ``[("COLOR", "R8G8B8A8_UNORM"), ("TEXCOORD", "R32G32_FLOAT")]`` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``[]``

taken: :class:`bool`
    Whether the group writes the triangles the test TAKES (``True``) or the ones it leaves :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

channel: :class:`int`
    The texture channel tested: ``0`` red, ``1`` green, ``2`` blue, ``3`` alpha :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``3``

texcoordType: :class:`str`
    The :attr:`IniResource.type` of the member the UVs are read from :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``"texcoord"``

textureType: :class:`str`
    The :attr:`IniResource.type` of the member whose texels are tested :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``"texture"``

uvElement: :class:`str`
    The element of :attr:`texcoordLayout` holding the UVs, U first :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``"TEXCOORD"``

groups: Set[:class:`int`]
    The vertex groups that TAKE a triangle, when given (no texture is read then) :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``set()``

blendType: :class:`str`
    The :attr:`IniResource.type` of the member :attr:`groups` are looked up in: the mesh's `blend`_ :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``"blend"``

minWeight: :class:`float`
    The weight a corner's :attr:`groups` have to exceed together :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``0.001``
    )doc")
        .def(py::init([](std::vector<std::pair<std::uint8_t, std::uint8_t>> ranges, std::vector<std::pair<std::string, std::string>> texcoordLayout,
                         bool taken, int channel, std::string texcoordType, std::string textureType, std::string uvElement,
                         std::set<long long> groups, std::string blendType, double minWeight) {
            AGRC::IbSplitConfig config;
            config.ranges = std::move(ranges);
            config.texcoordLayout = std::move(texcoordLayout);
            config.taken = taken;
            config.channel = channel;
            config.texcoordType = std::move(texcoordType);
            config.textureType = std::move(textureType);
            config.uvElement = std::move(uvElement);
            config.groups = std::move(groups);
            config.blendType = std::move(blendType);
            config.minWeight = minWeight;
            return config;
        }), py::arg("ranges") = std::vector<std::pair<std::uint8_t, std::uint8_t>>{},
            py::arg("texcoordLayout") = std::vector<std::pair<std::string, std::string>>{}, py::arg("taken") = true, py::arg("channel") = 3,
            py::arg("texcoordType") = "texcoord", py::arg("textureType") = "texture",
            py::arg("uvElement") = "TEXCOORD", py::arg("groups") = std::set<long long>{}, py::arg("blendType") = "blend",
            py::arg("minWeight") = 0.001)
        .def_readwrite("ranges", &AGRC::IbSplitConfig::ranges,
            py::doc("List[Tuple[:class:`int`, :class:`int`]]: The channel's values, each an inclusive range, that TAKE a triangle"))
        .def_readwrite("texcoordLayout", &AGRC::IbSplitConfig::texcoordLayout,
            py::doc("List[Tuple[:class:`str`, :class:`str`]]: The texcoord buffer's elements in order, each ``(semantic name, DXGI format name)``"))
        .def_readwrite("channel", &AGRC::IbSplitConfig::channel,
            py::doc(":class:`int`: The texture channel tested: ``0`` red, ``1`` green, ``2`` blue, ``3`` alpha"))
        .def_readwrite("taken", &AGRC::IbSplitConfig::taken,
            py::doc(":class:`bool`: Whether the group writes the triangles the test TAKES (``True``) or the ones it leaves"))
        .def_readwrite("texcoordType", &AGRC::IbSplitConfig::texcoordType,
            py::doc(":class:`str`: The :attr:`IniResource.type` of the member the UVs are read from"))
        .def_readwrite("textureType", &AGRC::IbSplitConfig::textureType,
            py::doc(":class:`str`: The :attr:`IniResource.type` of the member whose texels are tested"))
        .def_readwrite("uvElement", &AGRC::IbSplitConfig::uvElement,
            py::doc(":class:`str`: The element of :attr:`texcoordLayout` holding the UVs, U first"))
        .def_readwrite("groups", &AGRC::IbSplitConfig::groups,
            py::doc("Set[:class:`int`]: The vertex groups that TAKE a triangle, when given: one with any corner weighted to any of them, by more than :attr:`minWeight`, in the member of :attr:`blendType`. No texture is read then"))
        .def_readwrite("blendType", &AGRC::IbSplitConfig::blendType,
            py::doc(":class:`str`: The :attr:`IniResource.type` of the member :attr:`groups` are looked up in: the mesh's `blend`_"))
        .def_readwrite("minWeight", &AGRC::IbSplitConfig::minWeight,
            py::doc(":class:`float`: The weight a corner's :attr:`groups` have to exceed together"));

    py::class_<PyIbSplitGroupResource, PyIniGroupedResource, AGRC::RemapIniResourceMixin, py::smart_holder>(m, "IbSplitGroupResource", R"doc(
This class inherits from :class:`IniGroupedResource` and :class:`RemapIniResourceMixin`

A group that SPLITS an index buffer, by a texture or by vertex groups. By vertex groups (:attr:`IbSplitConfig.groups`), a
triangle is TAKEN when any of its corners is weighted to one of them -- so a corner both halves share carries none of their
weight, and stays where it is in both. A part of a mesh on a bone its target's skeleton lacks is the case: Miyabi's hats and
masks ride her head, a bone only another draw of MiyabiBlossom has :raw-html:`<br />` :raw-html:`<br />`

By a texture, a triangle is TAKEN when its centroid's UV lands on a texel whose
:attr:`IbSplitConfig.channel` is in one of :attr:`IbSplitConfig.ranges`, and the group writes its index buffer member
with only the taken triangles (:attr:`IbSplitConfig.taken`), or only the others, drawn -- the member the fix writes (one with an
:attr:`IniFixResource.fixedPath`), read from its :attr:`IniResource.srcPath` and written at 32 bits an index whatever the
source's width (its ``format``). A split is two groups over one index buffer, one writing each half: one slot of a skin
drawn as two surfaces the target shades in different draws is the case -- LumineHeaven's ``Head`` holds her back hair and her
sleeves, told apart by the light map band under them :raw-html:`<br />` :raw-html:`<br />`

Every triangle keeps its place: one the group does not write is written DEGENERATE (its first index three times, which draws
nothing), so each half holds as many indices as the source and a draw range written over the source --
``drawindexed = <count>, <first>, 0``, a mod's toggled part -- draws that half's triangles of the same range
:raw-html:`<br />` :raw-html:`<br />`

The UVs are the first of :attr:`IbSplitConfig.uvElement` in the member of :attr:`IbSplitConfig.texcoordType`, and the texels
those of the member of :attr:`IbSplitConfig.textureType` -- both inputs (:attr:`ResGroupCollect.inputResTypes`), collected in
the same state of the mod as the index buffer. A group whose texture or texcoord (or `blend`_) cannot be read, or whose triangle reaches
past its vertices, leaves that triangle (or every triangle) to the rest

Parameters
----------
name: :class:`str`
    The name of the group

config: :class:`IbSplitConfig`
    How it splits

isBuilt: :class:`bool`
    Whether the group is ready to be fixed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``
    )doc")
        .def(py::init([](std::string name, AGRC::IbSplitConfig config, bool isBuilt) {
            return std::make_unique<PyIbSplitGroupResource>(std::move(name), std::move(config), isBuilt);
        }), py::arg("name"), py::arg("config"), py::arg("isBuilt") = true)
        .def_readwrite("config", &PyIbSplitGroupResource::config, py::doc(":class:`IbSplitConfig`: How it splits"))
        .def_static("split", [](const std::vector<AGRC::IniResource*>& members, const AGRC::IbSplitConfig& config) {
            return AGRC::IbSplitGroupResource::split(members, config);
        }, py::arg("members"), py::arg("config"), R"doc(
Splits the source index buffer of 'members' by 'config' -- see :class:`IbSplitGroupResource`

Parameters
----------
members: List[:class:`IniResource`]
    The group's members

config: :class:`IbSplitConfig`
    How it splits

Returns
-------
Optional[Tuple[:class:`int`, :class:`int`]]
    ``(taken, rest)``: how many triangles the test took and left -- ``(0, 0)`` for an index buffer with no triangles,
    which is written empty. ``None`` when the index buffer cannot be read, and nothing is written
        )doc");
}
