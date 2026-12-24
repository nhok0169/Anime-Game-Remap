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

#include "AGRemapCore/data/IniFixData/Changli/ChangliList.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiList.h"
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomList.h"
#include "AGRemapCore/data/IniFixData/ChangliNymph/ChangliNymphList.h"
#include "AGRemapCore/data/IniFixData/Chisa/ChisaList.h"
#include "AGRemapCore/data/IniFixData/ChisaParfait/ChisaParfaitList.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeList.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintList.h"
#include "AGRemapCore/data/IniFixData/Mornye/MornyeList.h"
#include "AGRemapCore/data/IniFixData/MornyePlush/MornyePlushList.h"
#include "AGRemapCore/data/IniFixData/Sanhua/SanhuaList.h"
#include "AGRemapCore/data/IniFixData/SanhuaExorcist/SanhuaExorcistList.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "../model/strategies/texEditors/PyTexEditor.h"   // toTexFilter
#include "PyGIMICharBuilders.h"   // PyIniParseFactory, PyIniFixFactory

namespace py = pybind11;
namespace AGRC = AGRemapCore;


namespace {
    // the filter a Python callable builds for a run
    std::function<AGRC::TexEditor::Filter(const AGRC::WWMIList::FixerRun&)> filterBuilder(const py::object& fn) {
        if (!PyCallable_Check(fn.ptr())) {
            throw py::type_error("A texture edit's filter must be callable, taking the run and returning the filter");
        }
        const std::shared_ptr<py::object> kept(new py::object(fn), [](py::object* object) {
            py::gil_scoped_acquire gil;
            delete object;
        });
        return [kept](const AGRC::WWMIList::FixerRun& run) {
            py::gil_scoped_acquire gil;
            return toTexFilter((*kept)(py::cast(&run, py::return_value_policy::reference)));
        };
    }

    // one WWMI pair's list: its table, its parser and its fixer
    template <typename List>
    void bindList(py::module_& m, const char* name, const char* doc) {
        py::class_<List>(m, name, doc)
            .def_static("table", &List::table, ":class:`WWMIList.Table`: the pair's table: what the pair decides")
            .def_static("parser", []() { return PyIniParseFactory{List::parser()}; },
                ":class:`CppIniParseFactory`: the parser, for :meth:`CppStrategyOverrides.setParser`")
            .def_static("fixer", []() { return PyIniFixFactory{List::fixer()}; },
                ":class:`CppIniFixFactory`: the fixer, for :meth:`CppStrategyOverrides.setFixer`");
    }
}


void initCppWWMILists(pybind11::module_ &m) {
    using L = AGRC::WWMIList;
    py::class_<L> list(m, "WWMIList", R"doc(
The fix of a Wuthering Waves (WWMI) pair as ONE parser list and ONE fixer list, written out once in ``WWMIList.cpp``,
over the pair's :class:`WWMIList.Table`. Every pair runs the same shared steps; a rule only one pair has is a step of
that pair's own, inserted at one of the list's named places (the ``<Pair>List`` classes, eg. :class:`LynaeList`). Every
hash, register, pass, shader and vertex group is read from the versioned asset tables at the run's versions
    )doc");

    py::class_<L::Role>(list, "Role", ":class:`WWMIList.Role`: a role the mod binds on a draw: the mod's role, and that draw's name for it")
        .def(py::init<std::string>(), py::arg("role"))
        .def(py::init<std::string, std::string>(), py::arg("role"), py::arg("onDraw"))
        .def_readwrite("role", &L::Role::role, ":class:`str`: the mod's role")
        .def_readwrite("onDraw", &L::Role::onDraw, ":class:`str`: the draw's name for it");
    py::implicitly_convertible<std::string, L::Role>();

    py::class_<L::MainList>(list, "MainList", "A target section's texture list on its slot's main pass")
        .def(py::init([](std::string who, std::string component, std::vector<L::Role> roles) { return L::MainList{std::move(who), std::move(component), std::move(roles)}; }),
             py::arg("who"), py::arg("component"), py::arg("roles"))
        .def_readwrite("who", &L::MainList::who, ":class:`str`: whose draw's registers it binds: the source's or the target's")
        .def_readwrite("component", &L::MainList::component, ":class:`str`: that draw's component")
        .def_readwrite("roles", &L::MainList::roles, "List[:class:`WWMIList.Role`]: the mod's roles on it");

    py::class_<L::Created>(list, "Created", "A texture the fix makes: its size, the target's slot and its MaterialColours colour there")
        .def(py::init([](int width, int height, std::string slot, std::string colour) { return L::Created{width, height, std::move(slot), std::move(colour)}; }),
             py::arg("width") = 16, py::arg("height") = 16, py::arg("slot") = "", py::arg("colour") = "")
        .def_readwrite("width", &L::Created::width, ":class:`int`: its width")
        .def_readwrite("height", &L::Created::height, ":class:`int`: its height")
        .def_readwrite("slot", &L::Created::slot, ":class:`str`: the target's slot")
        .def_readwrite("colour", &L::Created::colour, ":class:`str`: its ``MaterialColours`` colour there");

    py::class_<L::Reroute>(list, "Reroute", R"doc(
A source component's draws taken by a second section on another slot: those with more than ``share`` of their vertices
on texels of ``codeRole``'s code map carrying ``flag`` (``MaterialCodes``)
    )doc")
        .def(py::init([](std::string component, std::string slot, std::string codeRole, std::string flag, double share, bool gameMap) {
                 return L::Reroute{std::move(component), std::move(slot), std::move(codeRole), std::move(flag), share, gameMap}; }),
             py::arg("component") = "", py::arg("slot") = "", py::arg("codeRole") = "", py::arg("flag") = "", py::arg("share") = 0.0, py::arg("gameMap") = false)
        .def_readwrite("component", &L::Reroute::component, ":class:`str`: the source component")
        .def_readwrite("slot", &L::Reroute::slot, ":class:`str`: the target slot")
        .def_readwrite("codeRole", &L::Reroute::codeRole, ":class:`str`: the code map's role")
        .def_readwrite("flag", &L::Reroute::flag, ":class:`str`: the flag (``<codeRole>.flags.<flag>``)")
        .def_readwrite("share", &L::Reroute::share, ":class:`float`: the share of a draw's vertices on flagged texels that takes it")
        .def_readwrite("gameMap", &L::Reroute::gameMap, ":class:`bool`: whether her game code map stands in for a mod without one");

    py::class_<L::FixerRun>(list, "FixerRun", "What a step of the fixer list is built from: the run and its two characters")
        .def_property_readonly("iniFile", [](const L::FixerRun& run) { return run.iniFile; }, py::return_value_policy::reference, ":class:`IniFile`: the .ini being fixed")
        .def_property_readonly("source", [](const L::FixerRun& run) { return const_cast<AGRC::ModType*>(run.source); }, py::return_value_policy::reference, ":class:`CppModType`: the source character")
        .def_property_readonly("target", [](const L::FixerRun& run) { return const_cast<AGRC::ModType*>(run.target); }, py::return_value_policy::reference, ":class:`CppModType`: the target character")
        .def_property_readonly("fromVersion", [](const L::FixerRun& run) { return run.from; }, "Optional[:class:`Version`]: the game version the mod is read at")
        .def_property_readonly("toVersion", [](const L::FixerRun& run) { return run.to; }, "Optional[:class:`Version`]: the game version the fix is made for")
        .def("besides", [](const L::FixerRun& run, const std::string& component, const std::string& role, const std::string& other) {
                return py::cpp_function(run.besides(component, role, other), py::arg("file"));
            }, py::arg("component"), py::arg("role"), py::arg("other"), R"doc(
For an edit of role 'role' of component 'component' that reads another of its textures: what gives, for the file being edited,
the file of role 'other' drawn beside it -- the mod's (its own or a linked .ini's) under the same condition, else her game texture
the fix fetches; empty where neither is there. A file drawn beside several takes the first

Returns
-------
Callable[[:class:`str`], :class:`str`]
    The file beside a file
        )doc")
        .def("carryMetalness", [](const L::FixerRun& run, const std::string& component, const std::string& mask, const std::string& codes, const std::vector<std::uint8_t>& numbers) {
                return py::cpp_function([filter = run.carryMetalness(component, mask, codes, numbers)](AGRC::TextureFile& texture) { filter(texture); }, py::arg("texture"));
            }, py::arg("component"), py::arg("mask"), py::arg("codes"), py::arg("numbers"), R"doc(
For an edit of a mask whose green is metalness: what gives each texel the metalness the source's shader adds to it for its material
(``<codes>.metalness.<material>`` in ``MaterialCodes``; no row: nothing), less what the target's shader adds for the material's new number

Parameters
----------
component: :class:`str`
    The source's component

mask: :class:`str`
    The mask's role

codes: :class:`str`
    The role of the code map drawn beside it

numbers: List[:class:`int`]
    The target's number of each of the 16 materials

Raises
------
:class:`ValueError`
    If the main pass's list of 'component' binds no 'codes'

Returns
-------
Callable[[:class:`CppTextureFile`], None]
    The filter
        )doc")
        .def("carryRoughness", [](const L::FixerRun& run, const std::string& component, const std::string& normal, const std::string& mask, const std::string& codes,
                                  const std::vector<std::uint8_t>& numbers) {
                return py::cpp_function([filter = run.carryRoughness(component, normal, mask, codes, numbers)](AGRC::TextureFile& texture) { filter(texture); }, py::arg("texture"));
            }, py::arg("component"), py::arg("normal"), py::arg("mask"), py::arg("codes"), py::arg("numbers"), R"doc(
For an edit of a normal map whose alpha is roughness: what gives each texel the roughness the source's shader adds to it for its material
(``<codes>.roughness.<material>`` in ``MaterialCodes``; no row: nothing), less what the target's shader adds for the material's new number

Parameters
----------
component: :class:`str`
    The source's component

normal: :class:`str`
    The normal map's role

mask: :class:`str`
    The role of the mask drawn beside it, whose alpha says which of the code map's two materials a texel is

codes: :class:`str`
    The role of the code map drawn beside it

numbers: List[:class:`int`]
    The target's number of each of the 16 materials

Raises
------
:class:`ValueError`
    If the main pass's list of 'component' binds no 'codes'

Returns
-------
Callable[[:class:`CppTextureFile`], None]
    The filter
        )doc")
        .def("carryShade", [](const L::FixerRun& run, const std::string& component, const std::string& codes, long long material, long long number) {
                return py::cpp_function([filter = run.carryShade(component, codes, material, number)](AGRC::TextureFile& texture) { filter(texture); }, py::arg("texture"));
            }, py::arg("component"), py::arg("codes"), py::arg("material"), py::arg("number"), R"doc(
For an edit of the shade ramp drawn beside a code map: what makes the target's shader shade a material as the source's does

A body shader shades cloth by a colour of its own (``<codes>.shade`` in ``MaterialColours``) mixed with one of the ramp's five rows:
``<codes>.ramp.<material>`` in ``MaterialCodes`` is the row, ``<codes>.ramp.<material>.percent`` how much of it. The row the target's
shader reads for 'number' becomes the one that mixes to the source's shade, as near as a colour can: 0 to 255

Parameters
----------
component: :class:`str`
    The source's component

codes: :class:`str`
    The role of the code map drawn beside the ramp

material: :class:`int`
    The source's material

number: :class:`int`
    The target's number of it

Raises
------
:class:`ValueError`
    If the main pass's list of 'component' binds no 'codes'

Returns
-------
Callable[[:class:`CppTextureFile`], None]
    The filter
        )doc");

    py::class_<L::TexEdit>(list, "TexEdit", R"doc(
An edit of one of her textures, wherever a list or a line of the mod's binds it

Parameters
----------
name: :class:`str`
    The edit's name, in its resource and its file: a file two edits share is edited once for each

filter: Callable[[:class:`WWMIList.FixerRun`], Callable[[:class:`CppTextureFile`], None]]
    Builds the edit's filter from the run's tables

component: :class:`str`
    The one component whose binding of the role it edits; empty: every one

    **Default**: ``""``
    )doc")
        .def(py::init([](std::string name, const py::object& filter, std::string component) { return L::TexEdit{std::move(name), filterBuilder(filter), std::move(component)}; }),
             py::arg("name"), py::arg("filter"), py::arg("component") = "")
        .def_readwrite("name", &L::TexEdit::name, ":class:`str`: the edit's name")
        .def_readwrite("component", &L::TexEdit::component, ":class:`str`: the one component whose binding of the role it edits; empty: every one")
        .def_property("filter", [](const L::TexEdit& edit) {
                return py::cpp_function([build = edit.filter](const L::FixerRun& run) {
                    return py::cpp_function([filter = build(run)](AGRC::TextureFile& texture) { filter(texture); });
                });
            }, [](L::TexEdit& edit, const py::object& filter) { edit.filter = filterBuilder(filter); },
            "Callable[[:class:`WWMIList.FixerRun`], Callable[[:class:`CppTextureFile`], None]]: builds the edit's filter from the run's tables");

    py::class_<L::Table>(list, "Table", R"doc(
The pair's own data: what it decides, never game data (that is read from the tables). A table keyed in its written order
is a list of ``(key, value)`` pairs
    )doc")
        .def(py::init<>())
        .def_readwrite("source", &L::Table::source, ":class:`ModTypeId`: the source character")
        .def_readwrite("target", &L::Table::target, ":class:`ModTypeId`: the target character")
        .def_readwrite("slots", &L::Table::slots, "List[Tuple[:class:`str`, :class:`str`]]: each source component's target slot")
        .def_readwrite("sameFile", &L::Table::sameFile, "List[:class:`str`]: a second section on its slot, in the mod's own file")
        .def_readwrite("main", &L::Table::main, "List[Tuple[:class:`str`, :class:`WWMIList.MainList`]]: each target section's list on its slot's main pass")
        .def_readwrite("other", &L::Table::other, "List[Tuple[:class:`str`, List[Tuple[:class:`str`, List[:class:`WWMIList.Role`]]]]]: its lists on the slot's other passes, by pass")
        .def_readwrite("overlayRoles", &L::Table::overlayRoles, "List[Tuple[:class:`str`, List[:class:`str`]]]: a component's roles bound at her own registers for a draw with her own shader (an overlay over its own draw, or a pass drawn with her game shader) where the target slot has no register for them")
        .def_readwrite("created", &L::Table::created, "List[Tuple[:class:`str`, :class:`WWMIList.Created`]]: the roles the fix makes")
        .def_readwrite("gameOnly", &L::Table::gameOnly, "List[:class:`str`]: roles left to the game whatever the mod binds")
        .def_readwrite("gameLeft", &L::Table::gameLeft, "List[:class:`str`]: roles with no stand-in (the target draws its own)")
        .def_readwrite("flatLeft", &L::Table::flatLeft, "List[:class:`str`]: roles a flat file of the mod's leaves to the game")
        .def_readwrite("extraDownloads", &L::Table::extraDownloads, "List[:class:`str`]: her game textures a step reads besides the lists'")
        .def_readwrite("reroutes", &L::Table::reroutes, "List[Tuple[:class:`str`, :class:`WWMIList.Reroute`]]: the draw reroutes")
        .def_readwrite("influences", &L::Table::influences, ":class:`int`: the target's blend width (0: the mod's own) -- no table yet")
        .def_readwrite("anchorChains", &L::Table::anchorChains, "Dict[:class:`int`, List[:class:`int`]]: source bones whose chain is pinned to its root")
        .def_readwrite("currentPoseInCb3Only", &L::Table::currentPoseInCb3Only, ":class:`bool`: the target's draws read the current pose only from cb3 -- no table yet")
        .def_readwrite("extraPoseWhereMarked", &L::Table::extraPoseWhereMarked, ":class:`bool`: the target has a see-through pass whose ``vs-cb3`` is its camera: a pose is bound there only over one -- no table yet")
        .def_readwrite("texEdits", &L::Table::texEdits, "List[Tuple[:class:`str`, :class:`WWMIList.TexEdit`]]: her texture edits, by role")
        .def_readwrite("shapeKeysReordered", &L::Table::shapeKeysReordered, ":class:`bool`: her shape keys are written in the target's order (``ShapeKeyRemaps``): the game drives them by slot")
        .def_readwrite("hiddenMeshes", &L::Table::hiddenMeshes, ":class:`list` [:class:`str`]: the target's own meshes (``HashData`` types) the mod's outfit replaces, skipped while the mod is enabled")
        .def_readwrite("targetLabels", &L::Table::targetLabels, "Dict[:class:`str`, :class:`str`]: each target slot's name in a hide section's comment");

    list.def_static("parser", [](L::Table table) { return PyIniParseFactory{L::parser(std::move(table))}; }, py::arg("table"),
            ":class:`CppIniParseFactory`: the shared parser list over 'table', with no steps of the pair's own")
        .def_static("fixer", [](L::Table table) { return PyIniFixFactory{L::fixer(std::move(table))}; }, py::arg("table"),
            ":class:`CppIniFixFactory`: the shared fixer list over 'table', with no steps of the pair's own");

    bindList<AGRC::LynaeList>(m, "LynaeList", R"doc(
Lynae -> LynaePeppermint as the shared WWMI list over her table, with her own steps (``WWMIList.cpp`` and
``LynaeList.cpp``). ``Tools/Misc/Prototypes/lynaeListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::LynaePeppermintList>(m, "LynaePeppermintList", R"doc(
LynaePeppermint -> Lynae as the shared WWMI list over her table, with her own steps (``LynaePeppermintList.cpp``).
``Tools/Misc/Prototypes/lynaePeppermintListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::ChangliList>(m, "ChangliList", R"doc(
Changli -> ChangliNymph as the shared WWMI list over her table, with the Changli pair's own steps over her data
(``ChangliList.cpp``, ``ChangliSteps.cpp``). ``Tools/Misc/Prototypes/changliListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::ChangliNymphList>(m, "ChangliNymphList", R"doc(
ChangliNymph -> Changli as the shared WWMI list over her table, with the Changli pair's own steps over her data
(``ChangliNymphList.cpp``, ``ChangliSteps.cpp``). ``Tools/Misc/Prototypes/changliNymphListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::JinhsiList>(m, "JinhsiList", R"doc(
Jinhsi -> JinhsiBlossom as the shared WWMI list over her table (``JinhsiList.cpp``).
``Tools/Misc/Prototypes/jinhsiListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::JinhsiBlossomList>(m, "JinhsiBlossomList", R"doc(
JinhsiBlossom -> Jinhsi as the shared WWMI list over her table (``JinhsiBlossomList.cpp``).
``Tools/Misc/Prototypes/jinhsiBlossomListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::ChisaList>(m, "ChisaList", R"doc(
Chisa -> ChisaParfait as the shared WWMI list over her table, with her own steps (``ChisaList.cpp``).
``Tools/Misc/Prototypes/chisaListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::ChisaParfaitList>(m, "ChisaParfaitList", R"doc(
ChisaParfait -> Chisa as the shared WWMI list over her table, with her own steps (``ChisaParfaitList.cpp``).
``Tools/Misc/Prototypes/chisaParfaitListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::MornyeList>(m, "MornyeList", R"doc(
Mornye -> MornyePlush as the shared WWMI list over her table (``MornyeList.cpp``).
``Tools/Misc/Prototypes/mornyeListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::MornyePlushList>(m, "MornyePlushList", R"doc(
MornyePlush -> Mornye as the shared WWMI list over her table, with her own step (``MornyePlushList.cpp``).
``Tools/Misc/Prototypes/mornyePlushListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::SanhuaList>(m, "SanhuaList", R"doc(
Sanhua -> SanhuaExorcist as the shared WWMI list over her table, with her own steps (``SanhuaList.cpp``).
``Tools/Misc/Prototypes/sanhuaListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::SanhuaExorcistList>(m, "SanhuaExorcistList", R"doc(
SanhuaExorcist -> Sanhua as the shared WWMI list over her table, with her own steps (``SanhuaExorcistList.cpp``).
``Tools/Misc/Prototypes/sanhuaExorcistListTarget.py`` is the same list in Python
    )doc");
}
