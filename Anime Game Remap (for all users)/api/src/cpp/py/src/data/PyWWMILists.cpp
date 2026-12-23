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
#include "AGRemapCore/data/IniFixData/Sanhua/SanhuaList.h"
#include "AGRemapCore/data/IniFixData/SanhuaExorcist/SanhuaExorcistList.h"
#include "PyGIMICharBuilders.h"   // PyIniParseFactory, PyIniFixFactory

namespace py = pybind11;
namespace AGRC = AGRemapCore;


namespace {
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
        .def_readwrite("vertexColours", &L::Table::vertexColours, ":class:`list` [:class:`str`]: the source components whose vertex colours are set where both characters' game meshes agree (:class:`VertexColourFile`)")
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
    bindList<AGRC::SanhuaList>(m, "SanhuaList", R"doc(
Sanhua -> SanhuaExorcist as the shared WWMI list over her table, with her own steps (``SanhuaList.cpp``).
``Tools/Misc/Prototypes/sanhuaListTarget.py`` is the same list in Python
    )doc");
    bindList<AGRC::SanhuaExorcistList>(m, "SanhuaExorcistList", R"doc(
SanhuaExorcist -> Sanhua as the shared WWMI list over her table, with her own steps (``SanhuaExorcistList.cpp``).
``Tools/Misc/Prototypes/sanhuaExorcistListTarget.py`` is the same list in Python
    )doc");
}
