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

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "AGRemapCore/data/IniFixData/ZZMIList.h"
#include "AGRemapCore/data/IniFixData/Miyabi/MiyabiList.h"
#include "PyGIMICharBuilders.h"   // PyIniParseFactory, PyIniFixFactory

namespace py = pybind11;
namespace AGRC = AGRemapCore;


void initCppZZMILists(pybind11::module_ &m) {
    using L = AGRC::ZZMIList;

    py::class_<L> list(m, "ZZMIList", R"doc(
The fix of a Zenless Zone Zero (ZZMI) pair as ONE parser list and, for each target component, ONE fixer list, written out
once in ``ZZMIList.cpp`` over the pair's :class:`ZZMIList.Table`. A ZZZ character is several components, each a mesh of its
own, and so is its skin: each source component lands on one target component, so the fix is one fixer per TARGET component.
``Tools/Misc/Prototypes/miyabiList.py`` is the same list in Python
    )doc");

    list.def_static("hashKinds", &L::hashKinds, "List[Tuple[:class:`str`, :class:`str`]]: the hash types that name a component's graphs, and the object each sorts into")
        .def_readonly_static("ZZMITexture", &L::ZZMITexture, ":class:`str`: ZZMI's own texture slots: ``Resource\\ZZMI\\LightMap = ref ResourceX``")
        .def_readonly_static("SetTextures", &L::SetTextures, ":class:`str`: the command list ZZMI binds a draw's textures with")
        .def_static("roleNames", &L::roleNames, "Dict[:class:`str`, :class:`str`]: each texture role's name in a file or a ``Resource\\ZZMI\\<Role>`` slot")
        .def_static("preSkinOutputs", &L::preSkinOutputs, "List[:class:`str`]: what a pre-skin pass captures its stream-out with: ``ResourceX = copy so0``")
        .def_static("bandLevels", &L::bandLevels, "List[:class:`int`]: the red levels a light map's material bands sit at")
        .def_property_readonly_static("BandTolerance", [](py::object) { return L::BandTolerance; }, ":class:`int`: how far off a band's level a light map texel may be and still be on it")
        .def_property_readonly_static("PositionStride", [](py::object) { return L::PositionStride; }, ":class:`int`: the bytes of a vertex in a ``Position.buf``")
        .def_property_readonly_static("BlendStride", [](py::object) { return L::BlendStride; }, ":class:`int`: the bytes of a vertex in a ``Blend.buf``")
        .def_static("texcoordFill", &L::texcoordFill, "Dict[:class:`str`, :class:`str`]: the element a widened texcoord fills each new element from");

    py::class_<L::Texture>(list, "Texture", "A texture role a component carries: its hash type, its role, and whether a role the mod recolours by no hash gets her game texture")
        .def(py::init([](std::string hashType, std::string role, bool fallback) { return L::Texture{std::move(hashType), std::move(role), fallback}; }),
             py::arg("hashType"), py::arg("role"), py::arg("fallback") = true)
        .def_readwrite("hashType", &L::Texture::hashType, ":class:`str`: its hash type, eg. ``tex_a_diffuse``")
        .def_readwrite("role", &L::Texture::role, ":class:`str`: its role, eg. ``diffuse``")
        .def_readwrite("fallback", &L::Texture::fallback, ":class:`bool`: whether a mod that recolours it by no hash gets her game texture");

    py::class_<L::Slot>(list, "Slot", "A component's draw slot: the first index each side draws it at, and the target's index count")
        .def(py::init([](std::string source, std::string target, std::size_t indexCount) { return L::Slot{std::move(source), std::move(target), indexCount}; }),
             py::arg("source"), py::arg("target"), py::arg("indexCount"))
        .def_readwrite("source", &L::Slot::source, ":class:`str`: the source's first index")
        .def_readwrite("target", &L::Slot::target, ":class:`str`: the target's first index")
        .def_readwrite("indexCount", &L::Slot::indexCount, ":class:`int`: the target's index count");

    py::class_<L::Extra>(list, "Extra", "An object the source's game draws for its own outfit only, which the target never draws")
        .def(py::init([](std::string name, std::string ib, std::size_t vertices, std::size_t indices, std::vector<std::string> buffers) {
                 return L::Extra{std::move(name), std::move(ib), vertices, indices, std::move(buffers)};
             }), py::arg("name"), py::arg("ib"), py::arg("vertices"), py::arg("indices"), py::arg("buffers") = std::vector<std::string>{})
        .def_readwrite("name", &L::Extra::name, ":class:`str`: its name in the download folder, after the source's")
        .def_readwrite("ib", &L::Extra::ib, ":class:`str`: the ib the game draws it with")
        .def_readwrite("vertices", &L::Extra::vertices, ":class:`int`: its vertex count")
        .def_readwrite("indices", &L::Extra::indices, ":class:`int`: its index count")
        .def_readwrite("buffers", &L::Extra::buffers, "List[:class:`str`]: the hashes of its vertex buffers (drawn, position, texcoord, blend): a mod skips it by any of them, or by its ib");

    py::class_<L::Frozen>(list, "Frozen", "A register bound to a frozen copy of the source's, one per pass, taken at each of the given game versions")
        .def(py::init([](std::string reg, std::vector<L::Pair> perPass, std::vector<std::string> versions) {
                 return L::Frozen{std::move(reg), std::move(perPass), std::move(versions)};
             }),
             py::arg("reg"), py::arg("perPass"), py::arg("versions"))
        .def_readwrite("reg", &L::Frozen::reg, ":class:`str`: the register, eg. ``ps-cb3``")
        .def_readwrite("perPass", &L::Frozen::perPass, "List[Tuple[:class:`str`, :class:`str`]]: per pass: its ``filter_index`` and the file's name")
        .def_readwrite("versions", &L::Frozen::versions, "List[:class:`str`]: the game versions a copy was taken at, each in its own download folder: a run takes the newest at or below its target version");

    py::class_<L::Merged>(list, "Merged", R"doc(
A table the game animates in one pass: one of the source's :class:`ZZMIList.Frozen` copies, with the rows the game animates taken from
the table the target's draw has in the register. A compute shader the fix writes beside the ``.ini`` file merges the two; where the copy
is missing, the target's table is used whole

.. note::
    A compute shader because 3DMigoto copies no part of a buffer: a copy between buffers of two sizes is dropped
    )doc")
        .def(py::init([](std::string reg, std::string drawPass, std::string file, std::vector<int> liveRows, int rows) {
                 return L::Merged{std::move(reg), std::move(drawPass), std::move(file), std::move(liveRows), rows};
             }),
             py::arg("reg"), py::arg("drawPass"), py::arg("file"), py::arg("liveRows"), py::arg("rows"))
        .def_readwrite("reg", &L::Merged::reg, ":class:`str`: the register, eg. ``ps-cb3``")
        .def_readwrite("drawPass", &L::Merged::drawPass, ":class:`str`: the pass (a :class:`ZZMIList.Pass`'s ``drawPass``), eg. ``fade``")
        .def_readwrite("file", &L::Merged::file, ":class:`str`: the frozen copy, eg. ``LegsMainCb3``")
        .def_readwrite("liveRows", &L::Merged::liveRows, "List[:class:`int`]: the rows (four floats each) the game animates")
        .def_readwrite("rows", &L::Merged::rows, ":class:`int`: how many rows the table has");

    py::class_<L::World>(list, "World", "The table a draw's vertex shader reads its world matrices from, and the rows of it that turn the normals")
        .def(py::init([](std::string reg, int rows, std::vector<int> normalRows) { return L::World{std::move(reg), rows, std::move(normalRows)}; }),
             py::arg("reg"), py::arg("rows"), py::arg("normalRows"))
        .def_readwrite("reg", &L::World::reg, ":class:`str`: the register, eg. ``vs-cb1``")
        .def_readwrite("rows", &L::World::rows, ":class:`int`: how many rows (four floats each) the table has")
        .def_readwrite("normalRows", &L::World::normalRows, "List[:class:`int`]: the rows that turn the normals");

    py::class_<L::GameTexture>(list, "GameTexture", "A game texture of the source's that every draw of hers reads (her matcap), bound at its register in each drawn copy of a component from her download ``<source><Role>.dds``")
        .def(py::init([](std::string role, std::string reg) { return L::GameTexture{std::move(role), std::move(reg)}; }),
             py::arg("role"), py::arg("reg"))
        .def_readwrite("role", &L::GameTexture::role, ":class:`str`: its role, eg. ``matcap``")
        .def_readwrite("reg", &L::GameTexture::reg, ":class:`str`: the register her shaders read it at, eg. ``ps-t7``");

    py::class_<L::Pass>(list, "Pass", "A pixel shader told apart by a ``filter_index``: its section's label, the target's draw and pass whose pixel shader it is (a ``DrawPasses`` row, read at the run's target version), its index")
        .def(py::init([](std::string label, std::string object, std::string drawPass, std::string filterIndex) {
                 return L::Pass{std::move(label), std::move(object), std::move(drawPass), std::move(filterIndex)};
             }),
             py::arg("label"), py::arg("object"), py::arg("drawPass"), py::arg("filterIndex"))
        .def_readwrite("label", &L::Pass::label, ":class:`str`: its ``ShaderOverride`` section's label")
        .def_readwrite("object", &L::Pass::object, ":class:`str`: the target's draw that runs it, as ZZMI names it, eg. ``BodyA``")
        .def_readwrite("drawPass", &L::Pass::drawPass, ":class:`str`: which of that draw's passes, eg. ``main`` or ``outline``")
        .def_readwrite("filterIndex", &L::Pass::filterIndex, ":class:`str`: the ``filter_index`` the fix gives it");

    py::class_<L::Head>(list, "Head", R"doc(
The vertex groups of a component that its own target's skeleton lacks, and the component whose target's has them: the triangles on
them are skinned with that one's target, and drawn right after each draw of the rest
    )doc")
        .def(py::init([](std::string component, std::set<long long> groups) { return L::Head{std::move(component), std::move(groups)}; }),
             py::arg("component") = "", py::arg("groups") = std::set<long long>{})
        .def_readwrite("component", &L::Head::component, ":class:`str`: the source component whose target draw has the bones")
        .def_readwrite("groups", &L::Head::groups, "Set[:class:`int`]: the vertex groups");

    py::class_<L::Table>(list, "Table", R"doc(
The pair's own data: what it decides. The fields marked NO TABLE YET are game data waiting for a versioned table
    )doc")
        .def(py::init<>())
        .def_readwrite("source", &L::Table::source, ":class:`ModTypeId`: the source character")
        .def_readwrite("target", &L::Table::target, ":class:`ModTypeId`: the target skin")
        .def_readwrite("routes", &L::Table::routes, "List[Tuple[:class:`str`, :class:`str`]]: each source component's target component")
        .def_readwrite("cross", &L::Table::cross, "List[Tuple[:class:`str`, :class:`str`]]: (first, second): a first-component mesh the mod draws from the second's slot goes back to the first's, drawn after its own draws")
        .def_readwrite("heads", &L::Table::heads, "List[Tuple[:class:`str`, :class:`ZZMIList.Head`]]: the vertex groups a component's target lacks, and which component's target has them")
        .def_readwrite("restTransforms", &L::Table::restTransforms, "Dict[:class:`str`, Dict[:class:`int`, :class:`VGTransform`]]: a component's vertex groups whose rest pose is moved to fit the bone their ``VGRemapData`` row names")
        .def_readwrite("bandMoves", &L::Table::bandMoves, "Dict[:class:`str`, Dict[:class:`int`, :class:`int`]]: a component's light map bands onto the target's")
        .def_readwrite("textures", &L::Table::textures, "List[Tuple[:class:`str`, List[:class:`ZZMIList.Texture`]]]: the texture roles each component carries")
        .def_readwrite("slots", &L::Table::slots, "List[Tuple[:class:`str`, List[Tuple[:class:`str`, :class:`ZZMIList.Slot`]]]]: each component's draw slots -- NO TABLE YET")
        .def_readwrite("texcoordStrides", &L::Table::texcoordStrides, "Dict[:class:`str`, Tuple[:class:`int`, :class:`int`]]: each component's (source, target) texcoord stride -- NO TABLE YET")
        .def_readwrite("roleRegs", &L::Table::roleRegs, "Dict[:class:`str`, Dict[:class:`str`, :class:`str`]]: each pass's register of each role it reads (``main`` lists every role) -- NO TABLE YET")
        .def_readwrite("passes", &L::Table::passes, "List[:class:`ZZMIList.Pass`]: the passes extras and frozen registers are drawn in: their shaders are ``DrawPasses`` rows")
        .def_readwrite("projectedPasses", &L::Table::projectedPasses, "List[:class:`str`]: the passes (their ``drawPass``) that tint a surface through ``TEXCOORD2``: a texcoord narrowed to 20 bytes keeps it for them")
        .def_readwrite("insideFront", &L::Table::insideFront, ":class:`str`: the winding (3dmigoto's ``front``) that makes the game's back faces front ones, for drawing the inside of cloth in those passes -- NO TABLE YET")
        .def_readwrite("insideWorld", &L::Table::insideWorld, ":class:`ZZMIList.World`: the table whose normal rows are negated for that draw, as the game turns the normal of a back face round -- NO TABLE YET")
        .def_readwrite("extras", &L::Table::extras, "List[Tuple[:class:`str`, List[:class:`ZZMIList.Extra`]]]: each component's extra objects -- NO TABLE YET")
        .def_readwrite("frozen", &L::Table::frozen, "List[Tuple[:class:`str`, List[:class:`ZZMIList.Frozen`]]]: each component's frozen registers, per game version -- NO TABLE YET")
        .def_readwrite("merged", &L::Table::merged, "List[Tuple[:class:`str`, List[:class:`ZZMIList.Merged`]]]: each component's tables the game animates in one pass -- NO TABLE YET")
        .def_readwrite("gameTextures", &L::Table::gameTextures, "List[Tuple[:class:`str`, List[:class:`ZZMIList.GameTexture`]]]: each component's game textures of hers, by register -- NO TABLE YET")
        .def_readwrite("downloads", &L::Table::downloads, "List[:class:`str`]: the download folders: game, character, version -- NO TABLE YET");

    list.def_static("parser", [](L::Table table) { return PyIniParseFactory{L::parser(std::move(table))}; }, py::arg("table"),
            ":class:`CppIniParseFactory`: the parser list over 'table', for :meth:`CppStrategyOverrides.setParser`")
        .def_static("fixer", [](L::Table table) { return PyIniFixFactory{L::fixer(std::move(table))}; }, py::arg("table"),
            ":class:`CppIniFixFactory`: the fixer list over 'table', for every target component, for :meth:`CppStrategyOverrides.setFixer`");

    py::class_<AGRC::MiyabiList>(m, "MiyabiList", R"doc(
Miyabi -> MiyabiBlossom (ZZZ) as the shared :class:`ZZMIList` over her table (``MiyabiList.cpp``).
``Tools/Misc/Prototypes/miyabiList.py`` is the same list in Python
    )doc")
        .def_static("table", &AGRC::MiyabiList::table, ":class:`ZZMIList.Table`: the pair's table: what the pair decides")
        .def_static("parser", []() { return PyIniParseFactory{AGRC::MiyabiList::parser()}; },
            ":class:`CppIniParseFactory`: the parser, for :meth:`CppStrategyOverrides.setParser`")
        .def_static("fixer", []() { return PyIniFixFactory{AGRC::MiyabiList::fixer()}; },
            ":class:`CppIniFixFactory`: the fixer for every target component, for :meth:`CppStrategyOverrides.setFixer`");
}
