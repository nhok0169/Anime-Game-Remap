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

#include "PyGIMICharBuilders.h"

#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include "../model/files/PyBufFile.h"   // parseFilter
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/data/IniParseData/GIMIClassicParser.h"
#include "../model/strategies/texEditors/PyTexEditor.h"   // toTexFilter

// TexEditor::Filter is std::function<void(TextureFile&)>, and pybind11/functional.h needs the
// COMPLETE type to decide how to convert it -- TexEditor.h only forward-declares it.
#include "AGRemapCore/model/files/TextureFile.h"


namespace py = pybind11;
namespace AGRC = AGRemapCore;


namespace {
    // A Python list of steps as the C++ list a fixer runs, its Python objects kept alive by 'fixer'. 'who' names the
    // caller in the error a step that is a Python class raises: a Python subclass's override has no C++ vtable entry, so
    // a compiled fix would run the base's no-op
    std::vector<AGRC::BaseIniGraphGroupEdit<>*> stepsOf(const char* who, py::object result,
                                                        const std::function<void(std::shared_ptr<void>)>& keep) {
        std::vector<AGRC::BaseIniGraphGroupEdit<>*> steps;
        for (auto item : result) {
            const py::detail::type_info* registered = py::detail::get_type_info(Py_TYPE(item.ptr()));
            if (registered == nullptr || registered->type != Py_TYPE(item.ptr())) {
                throw py::type_error(std::string(who) + ": a step of the list is a Python class; a compiled fix runs only "
                                     "edits the library binds (eg. GraphGroupEdit, GraphVarApply)");
            }
            steps.push_back(item.cast<AGRC::BaseIniGraphGroupEdit<>*>());
        }
        keep(std::shared_ptr<void>(new py::object(std::move(result)), [](void* object) {
            py::gil_scoped_acquire gil;
            delete static_cast<py::object*>(object);
        }));
        return steps;
    }


    // CppIniFixFactory.withList: a named function rather than a lambda nested in the binding's lambda, which MSVC 18
    // (Community, the laptop) crashes on with C1001 inside this file's one long init function
    PyIniFixFactory withListOf(const PyIniFixFactory& self, py::function rewrite) {
        auto held = std::shared_ptr<py::object>(new py::object(std::move(rewrite)), [](py::object* object) {
            py::gil_scoped_acquire gil;
            delete object;
        });
        return PyIniFixFactory{AGRC::TemplateFixer::withList(self.factory,
            [held](AGRC::TemplateFixer& fixer, std::vector<AGRC::BaseIniGraphGroupEdit<>*> steps) {
                py::gil_scoped_acquire gil;
                py::list given;
                for (AGRC::BaseIniGraphGroupEdit<>* step : steps) {
                    given.append(py::cast(step, py::return_value_policy::reference));
                }
                return stepsOf("withList", (*held)(given), [&fixer](std::shared_ptr<void> object) { fixer.keepAlive(std::move(object)); });
            })};
    }
}


namespace {
    // keepOnFixer: a named function rather than a lambda nested in the binding's lambda, which MSVC 18 crashes on
    // with C1001 inside this file's one long init function (see withListOf)
    void keepOnFixer(AGRC::TemplateFixer& fixer, std::shared_ptr<void> object) {
        fixer.keepAlive(std::move(object));
    }

    // GIMISteps.Run.keepAlive: a Python object kept as long as the fixer, released with the GIL held
    void keepPyOnRun(AGRC::GIMISteps::Run& run, py::object object) {
        run.keepAlive(std::shared_ptr<void>(new py::object(std::move(object)), [](void* held) {
            py::gil_scoped_acquire gil;
            delete static_cast<py::object*>(held);
        }));
    }

    // GIMIClassicParser.parser's rewrite: the parser's list handed to the Python function, its result as the list to run
    std::vector<AGRC::BaseIniGraphGroupEdit<>*> rewriteParseList(const std::shared_ptr<py::object>& held,
                                                                 std::vector<AGRC::BaseIniGraphGroupEdit<>*> steps,
                                                                 const std::function<void(std::shared_ptr<void>)>& keep) {
        py::gil_scoped_acquire gil;
        py::list given;
        for (AGRC::BaseIniGraphGroupEdit<>* step : steps) {
            given.append(py::cast(step, py::return_value_policy::reference));
        }
        return stepsOf("GIMIClassicParser.parser", (*held)(given), keep);
    }

    using ClassicFactory = AGRC::IniParseBuilder::Factory (*)(AGRC::GIMIClassicParser::Table, AGRC::GIMIClassicParser::Rewrite);

    PyIniParseFactory classicParserOf(ClassicFactory make, AGRC::GIMIClassicParser::Table table, py::object rewrite) {
        if (rewrite.is_none()) {
            return PyIniParseFactory{make(std::move(table), nullptr)};
        }
        auto held = std::shared_ptr<py::object>(new py::object(std::move(rewrite)), [](py::object* object) {
            py::gil_scoped_acquire gil;
            delete object;
        });
        return PyIniParseFactory{make(std::move(table),
            std::bind(&rewriteParseList, held, std::placeholders::_1, std::placeholders::_2))};
    }

    PyIniParseFactory classicParser(AGRC::GIMIClassicParser::Table table, py::object rewrite) {
        return classicParserOf(&AGRC::GIMIClassicParser::parser, std::move(table), std::move(rewrite));
    }

    PyIniParseFactory classicBindingParser(AGRC::GIMIClassicParser::Table table, py::object rewrite) {
        return classicParserOf(&AGRC::GIMIClassicParser::bindingParser, std::move(table), std::move(rewrite));
    }
}


void initCppGIMICharBuilders(pybind11::module_ &m) {
    // ------------------------------------------------------------------- the parser: GIMIClassicParser
    py::class_<AGRC::GIMIClassicParser> classic(m, "GIMIClassicParser", R"doc(
The PARSER of a classic-shape GI character (one mesh, its drawn objects told apart by ``ib`` + ``match_first_index``), as
ONE list of the library's edits over the character's data table

Every classic character parses the same way; only its :class:`GIMIClassicParser.Table` differs -- where its game files
are published, which objects it draws, its buffer strides:

.. code-block:: python

    C = GIMIClassicParser
    factory = C.parser(C.Table(ModTypeIds.Amber, "Amber", "4_0", "Amber", ["head", "body"], 12))

The parser sorts the .ini's sections into the character's objects by their hashes, then runs its list, each step named
(:attr:`BaseIniGraphGroupEdit.name`) and each rule a step of its own: ``readRecolours``, ``readAdoptions``, ``adopt``,
``everyFile``, ``notRecoloured``, ``notUndrawn``, ``notSiblingSupplied``, ``notUnneeded``, ``noFiles``, ``noRecolours``,
``noCarried``, ``recolourOnly``, ``invent``, ``fill``, ``toggledBound``, ``bindPlain``, ``bindToggled``, ``declareRefs``,
``skipGameDraw``, ``raiseVertexLimit``. A step that DECIDES is a :class:`GraphVarApply` over the parse data's variables
(:meth:`IniParseData.variables`); a step that EDITS builds the library's edits from them when it runs. To change a rule,
give :meth:`parser` a rewrite of the list, eg. an object the mod leaves undrawn still referencing the game's files:

.. code-block:: python

    factory = C.parser(table, lambda steps: [s for s in steps if s.name != "notUndrawn"])
    )doc");

    py::class_<AGRC::GIMIClassicParser::File>(classic, "File", R"doc(
One of the game's own files a mod may leave out: where the parser references it, and where it is fetched from
(``Data/Mod Downloads/GI/<folder>/<version>/<prefix><file><ext>``)
    )doc")
        .def(py::init<>())
        .def_readwrite("obj", &AGRC::GIMIClassicParser::File::obj, py::doc(":class:`str`: The mod object it is for"))
        .def_readwrite("reg", &AGRC::GIMIClassicParser::File::reg, py::doc(":class:`str`: The register it is referenced at"))
        .def_readwrite("role", &AGRC::GIMIClassicParser::File::role, py::doc(
            ":class:`str`: What it is: ``diffuse``, ``lightmap``, ``normalmap``, ``ib``, ``blend``, ``position`` or ``texcoord``"))
        .def_readwrite("name", &AGRC::GIMIClassicParser::File::name, py::doc(
            ":class:`str`: What the .ini calls it: ``Resource<Mod><name>RemapDL``"))
        .def_readwrite("file", &AGRC::GIMIClassicParser::File::file, py::doc(":class:`str`: The middle of its file name"))
        .def_readwrite("ext", &AGRC::GIMIClassicParser::File::ext, py::doc(":class:`str`: Its extension"))
        .def_readwrite("folder", &AGRC::GIMIClassicParser::File::folder, py::doc(":class:`str`: The character's folder"))
        .def_readwrite("version", &AGRC::GIMIClassicParser::File::version, py::doc(":class:`str`: The version folder"))
        .def_readwrite("prefix", &AGRC::GIMIClassicParser::File::prefix, py::doc(":class:`str`: The prefix of its file name"))
        .def_readwrite("resourceKVPs", &AGRC::GIMIClassicParser::File::resourceKVPs, py::doc(
            "List[Tuple[:class:`str`, :class:`str`]]: The KVPs of its resource section besides ``filename``"))
        .def_readwrite("refKVPs", &AGRC::GIMIClassicParser::File::refKVPs, py::doc(
            "List[Tuple[:class:`str`, :class:`str`]]: The KVPs written after a reference to it (the blend's draw)"))
        .def_readwrite("perSection", &AGRC::GIMIClassicParser::File::perSection, py::doc(
            ":class:`bool`: Whether it is referenced once at the top of each root section that does not bind it on every path"))
        .def_readwrite("covers", &AGRC::GIMIClassicParser::File::covers, py::doc(
            "List[:class:`str`]: Other registers any of which, bound in the object's section, mean the mod brings this file's set itself"))
        .def("urlPath", &AGRC::GIMIClassicParser::File::urlPath, ":class:`str`: Its path under the download folder")
        .def("fixedName", &AGRC::GIMIClassicParser::File::fixedName, ":class:`str`: The name it is saved under in the mod's folder");

    py::class_<AGRC::GIMIClassicParser::ObjRegs>(classic, "ObjRegs", R"doc(
Which registers ONE object's downloaded textures hang off, when they are not the usual ``ps-t0`` / ``ps-t1``
    )doc")
        .def(py::init([](std::string obj, std::string diffuseReg, std::string lightMapReg, std::string normalMapReg,
                         std::vector<std::string> coverRegs) {
            return AGRC::GIMIClassicParser::ObjRegs{std::move(obj), std::move(diffuseReg), std::move(lightMapReg),
                                                    std::move(normalMapReg), std::move(coverRegs)};
        }), py::arg("obj") = "", py::arg("diffuseReg") = "ps-t0", py::arg("lightMapReg") = "ps-t1",
            py::arg("normalMapReg") = "", py::arg("coverRegs") = std::vector<std::string>{})
        .def_readwrite("obj", &AGRC::GIMIClassicParser::ObjRegs::obj, py::doc(":class:`str`: The drawn object"))
        .def_readwrite("diffuseReg", &AGRC::GIMIClassicParser::ObjRegs::diffuseReg, py::doc(":class:`str`: Where its diffuse hangs off"))
        .def_readwrite("lightMapReg", &AGRC::GIMIClassicParser::ObjRegs::lightMapReg, py::doc(":class:`str`: Where its light map hangs off"))
        .def_readwrite("normalMapReg", &AGRC::GIMIClassicParser::ObjRegs::normalMapReg, py::doc(
            ":class:`str`: Where its normal map hangs off, or empty for none"))
        .def_readwrite("coverRegs", &AGRC::GIMIClassicParser::ObjRegs::coverRegs, py::doc(
            "List[:class:`str`]: Registers any of which, bound in the object's section, mean its textures are the mod's own"));

    py::class_<AGRC::GIMIClassicParser::Table>(classic, "Table", R"doc(
A classic character's data table: where its files are published, which objects it draws, and the few ways a
character's files differ from the usual set
    )doc")
        .def(py::init([](int modTypeId, std::string folder, std::string version, std::string prefix,
                         std::vector<std::string> drawnObjs, int texcoordStride) {
            AGRC::GIMIClassicParser::Table table{};
            table.modTypeId = static_cast<AGRC::ModTypeId>(modTypeId);
            table.folder = std::move(folder);
            table.version = std::move(version);
            table.prefix = std::move(prefix);
            table.drawnObjs = std::move(drawnObjs);
            table.texcoordStride = texcoordStride;
            return table;
        }), py::arg("modTypeId") = 0, py::arg("folder") = "", py::arg("version") = "", py::arg("prefix") = "",
            py::arg("drawnObjs") = std::vector<std::string>{}, py::arg("texcoordStride") = 0)
        .def_property("modTypeId",
            [](const AGRC::GIMIClassicParser::Table& self) { return static_cast<int>(self.modTypeId); },
            [](AGRC::GIMIClassicParser::Table& self, int modTypeId) { self.modTypeId = static_cast<AGRC::ModTypeId>(modTypeId); },
            py::doc(":class:`int`: The character, for the vertex count the downloaded blend is drawn with"))
        .def_readwrite("folder", &AGRC::GIMIClassicParser::Table::folder, py::doc(
            ":class:`str`: The character's folder under ``Data/Mod Downloads/GI/``"))
        .def_readwrite("version", &AGRC::GIMIClassicParser::Table::version, py::doc(":class:`str`: The version folder inside it"))
        .def_readwrite("prefix", &AGRC::GIMIClassicParser::Table::prefix, py::doc(
            ":class:`str`: The prefix every file in that folder carries -- not always the folder's name"))
        .def_readwrite("drawnObjs", &AGRC::GIMIClassicParser::Table::drawnObjs, py::doc(
            "List[:class:`str`]: The objects that draw, in the order the game draws them"))
        .def_readwrite("texcoordStride", &AGRC::GIMIClassicParser::Table::texcoordStride, py::doc(
            ":class:`int`: The byte size of one texcoord vertex"))
        .def_readwrite("objRegs", &AGRC::GIMIClassicParser::Table::objRegs, py::doc(
            "List[:class:`GIMIClassicParser.ObjRegs`]: The objects whose textures are not at ``ps-t0`` / ``ps-t1``"))
        .def_readwrite("objsWithoutLightMap", &AGRC::GIMIClassicParser::Table::objsWithoutLightMap, py::doc(
            "List[:class:`str`]: Drawn objects with no light map to download"))
        .def_readwrite("face", &AGRC::GIMIClassicParser::Table::face, py::doc(
            ":class:`bool`: Whether the face diffuse is downloaded at all. **Default**: ``True``"))
        .def_readwrite("faceVersion", &AGRC::GIMIClassicParser::Table::faceVersion, py::doc(
            ":class:`str`: The face diffuse's version folder, when not :attr:`version`"))
        .def_readwrite("facePrefix", &AGRC::GIMIClassicParser::Table::facePrefix, py::doc(
            ":class:`str`: The face diffuse's file prefix, when not :attr:`prefix`"))
        .def_readwrite("positionStride", &AGRC::GIMIClassicParser::Table::positionStride, py::doc(
            ":class:`int`: The byte size of one position vertex. **Default**: ``40``"))
        .def_readwrite("blendStride", &AGRC::GIMIClassicParser::Table::blendStride, py::doc(
            ":class:`int`: The byte size of one blend vertex. **Default**: ``32``"));

    py::class_<AGRC::GIMIClassicParser::Toggled>(classic, "Toggled", R"doc(
A toggled recolour that replaces a download: the recolour, and the download it replaces
    )doc")
        .def_readwrite("recolour", &AGRC::GIMIClassicParser::Toggled::recolour, py::doc(":class:`GIMISteps.Recolour`: The recolour"))
        .def_readwrite("download", &AGRC::GIMIClassicParser::Toggled::download, py::doc(
            ":class:`str`: The ``RemapDL`` resource bound at its register before it"));

    classic
        .def_property_readonly_static("FilesVar", [](py::object) { return AGRC::GIMIClassicParser::FilesVar; },
            ":class:`str`: The parse-data variable the ``everyFile`` .. ``noFiles`` steps file the files the parse references in")
        .def_property_readonly_static("RecolourOnlyVar", [](py::object) { return AGRC::GIMIClassicParser::RecolourOnlyVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) the ``recolourOnly`` step files whether the .ini is a recolour in")
        .def_property_readonly_static("NeedsModelVar", [](py::object) { return AGRC::GIMIClassicParser::NeedsModelVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) ``readRecolours`` files whether one of the file's own "
            "recolours is of a texture only this character draws")
        .def_property_readonly_static("OwnOverridesVar", [](py::object) { return AGRC::GIMIClassicParser::OwnOverridesVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) ``readRecolours`` files whether the file overrides any of "
            "the character's textures itself")
        .def_property_readonly_static("InventedVar", [](py::object) { return AGRC::GIMIClassicParser::InventedVar; },
            ":class:`str`: The parse-data variable the ``invent`` step files the downloads of the sections it invented in")
        .def_property_readonly_static("ToggledBoundVar", [](py::object) { return AGRC::GIMIClassicParser::ToggledBoundVar; },
            ":class:`str`: The parse-data variable the ``toggledBound`` step files the toggled recolours that replace a "
            "download in (List[:class:`GIMIClassicParser.Toggled`])")
        .def_static("files", &AGRC::GIMIClassicParser::files, py::arg("table"), R"doc(
List[:class:`GIMIClassicParser.File`]: The game files of 'table': per drawn object its normal map (where
:class:`GIMIClassicParser.ObjRegs` names one), diffuse, light map and index buffer; then the face diffuse; then the
blend, position and texcoord buffers -- in the order the fix declares them
        )doc")
        .def_static("bindingParser", &classicBindingParser, py::arg("table"), py::arg("rewrite") = py::none(), R"doc(
The parser of the earlier shape, which binds each recolour in place of the download it replaces: for a character whose
fix is a multi-component template, which reads the bound recolours rather than remapping their hashes. Takes the same
arguments as :meth:`parser`

:param table: :class:`GIMIClassicParser.Table`: the character's data table
:param rewrite: Optional[Callable[[List[:class:`BaseIniGraphGroupEdit`]], List[:class:`BaseIniGraphGroupEdit`]]]: given
    a parser's list (each step named), the list to run instead
:returns: :class:`CppIniParseFactory`, for :meth:`CppStrategyOverrides.setParser`
        )doc")
        .def_static("parser", &classicParser, py::arg("table"), py::arg("rewrite") = py::none(), R"doc(
A parser factory for the character of 'table': a plain parser whose classifier is the default one, with this
character's names for its shared objects, and ONE list of the library's edits -- ``adoptions``, ``adoptedRefs``,
``adopt``, ``collect``, ``everyFile``, ``drawsMesh``, ``notRecoloured``, ``notUndrawn``, ``notSiblingSupplied``,
``notUnneeded``, then with downloads on an ``invent`` per object, ``fill`` and ``downloads`` -- or the list 'rewrite'
makes of it. A texture override is an object of its own, named by its hash type, for the fix to remap its hash.
``Tools/Misc/Prototypes/amberList.py`` is this list in Python

:param table: :class:`GIMIClassicParser.Table`: the character's data table
:param rewrite: Optional[Callable[[List[:class:`BaseIniGraphGroupEdit`]], List[:class:`BaseIniGraphGroupEdit`]]]: given
    a parser's list (each step named), the list to run instead. Every step must be an edit the library binds
:returns: :class:`CppIniParseFactory`, for :meth:`CppStrategyOverrides.setParser`
        )doc");

    // ------------------------------------------------------------------- the fixer: GIMISteps
    py::class_<AGRC::GIMISteps> steps(m, "GIMISteps", R"doc(
The steps of a GIMI character's fix, one function per step: each builds ONE step of a fixer's list out of the library's
own edits -- a :class:`GraphGroupEdit`, a :class:`GraphGroupRemap`, or an :class:`IterGraphGroupEdit` making one
:class:`ResRegCollect` per group -- named after the step (:attr:`BaseIniGraphGroupEdit.name`)

A character's fix is the list of these that the function handed to :meth:`fixer` returns, eg. Ayaka onto
AyakaSpringbloom:

.. code-block:: python

    S = GIMISteps
    objs = S.oneToOne(["head", "body", "dress"])

    def steps(run):
        return [S.blendRemap(run),
                S.texEdit(run, objs, S.TexEdit("head", "ps-t0", "TransparentDiffuse", makeTransparent)),
                S.firstIndex(run, objs),
                S.removeRegs(run, [("head", ["ps-t2"]), ("body", ["ps-t3"])]),
                ...]

    CppStrategyOverrides.setFixer("Ayaka", "AyakaSpringBloom", S.fixer(steps, ["face"]))

The steps edit the TARGET's objects. Which source object each one comes from is the row's splits
(``[(source, [targets...]), ...]``), handed to every step that needs it, and :meth:`split` is the step that moves the
graphs there. A list may hold any other edit the library binds as well. Every edit a step builds is owned by the fixer
it runs in
    )doc");

    py::class_<AGRC::GIMISteps::RegRef>(steps, "RegRef", R"doc(
A register, optionally only where its value passes a check: ``RegRef("ps-t2", GIMISteps.RegValChecks.isLightMap)``.
Anywhere a :class:`GIMISteps.RegRef` is expected, a plain :class:`str` (every occurrence) is accepted too

Parameters
----------
reg: :class:`str`
    The register
check: Optional[Callable[[:class:`str`], :class:`bool`]]
    A test of the register's value. **Default**: ``None``, every occurrence
    )doc")
        .def(py::init([](std::string reg, py::object check) {
            if (check.is_none()) {
                return AGRC::GIMISteps::RegRef(std::move(reg));
            }
            return AGRC::GIMISteps::RegRef(std::move(reg), check.cast<AGRC::GIMISteps::RegValCheck>());
        }), py::arg("reg"), py::arg("check") = py::none())
        .def_readwrite("reg", &AGRC::GIMISteps::RegRef::reg, py::doc(":class:`str`: The register"));
    py::implicitly_convertible<py::str, AGRC::GIMISteps::RegRef>();

    py::class_<AGRC::GIMISteps::RegRemapRule>(steps, "RegRemapRule", R"doc(
One register renamed to one or more registers, as :meth:`GIMISteps.remapRegs` takes them. Anywhere a
:class:`GIMISteps.RegRemapRule` is expected, a ``(from, [to, ...])`` or ``(from, [to, ...], keepIfNoneMatch)`` tuple is
accepted too

Parameters
----------
from_: :class:`str`
    The register being renamed
to: List[Union[:class:`str`, :class:`GIMISteps.RegRef`]]
    What it becomes --- one entry per register it ends up on
keepIfNoneMatch: :class:`bool`
    Whether an occurrence no conditional target takes keeps its ORIGINAL register, rather than being dropped. Only
    meaningful when ``to`` carries checks :raw-html:`<br />` :raw-html:`<br />`
    **Default**: ``False``
    )doc")
        .def(py::init<std::string, std::vector<AGRC::GIMISteps::RegRef>, bool>(),
            py::arg("from_"), py::arg("to"), py::arg("keepIfNoneMatch") = false)
        .def(py::init([](py::tuple rule) {
            if (rule.size() != 2 && rule.size() != 3) {
                throw py::value_error("A RegRemapRule tuple is (from, [to, ...]) or (from, [to, ...], keepIfNoneMatch)");
            }
            return AGRC::GIMISteps::RegRemapRule(rule[0].cast<std::string>(),
                                                 rule[1].cast<std::vector<AGRC::GIMISteps::RegRef>>(),
                                                 rule.size() == 3 ? rule[2].cast<bool>() : false);
        }), py::arg("rule"))
        .def_readwrite("from_", &AGRC::GIMISteps::RegRemapRule::from, py::doc(":class:`str`: The register being renamed"))
        .def_readwrite("to", &AGRC::GIMISteps::RegRemapRule::to, py::doc("List[:class:`GIMISteps.RegRef`]: What it becomes"))
        .def_readwrite("keepIfNoneMatch", &AGRC::GIMISteps::RegRemapRule::keepIfNoneMatch,
            py::doc(":class:`bool`: Whether an occurrence no conditional target takes keeps its original register"));
    py::implicitly_convertible<py::tuple, AGRC::GIMISteps::RegRemapRule>();

    py::class_<AGRC::RegValChecks>(steps, "RegValChecks", R"doc(
The ready-made tests a :class:`GIMISteps.RegRef` can be conditional on --- each one takes a register's value (a
resource section name) and says whether it names that kind of texture

What they are for is a mod that has ALREADY been fixed by hand: a rename conditional on :meth:`isDiffuse` leaves a
register alone when the author already moved the diffuse there
    )doc")
        .def_static("isDiffuse", &AGRC::RegValChecks::isDiffuse, py::arg("val"),
            py::doc(":class:`bool`: Whether 'val' names a diffuse texture"))
        .def_static("isLightMap", &AGRC::RegValChecks::isLightMap, py::arg("val"),
            py::doc(":class:`bool`: Whether 'val' names a lightmap"))
        .def_static("isNormalMap", &AGRC::RegValChecks::isNormalMap, py::arg("val"),
            py::doc(":class:`bool`: Whether 'val' names a normal map"))
        .def_static("isMetalMap", &AGRC::RegValChecks::isMetalMap, py::arg("val"),
            py::doc(":class:`bool`: Whether 'val' names a metal map"))
        .def_static("isShadow", &AGRC::RegValChecks::isShadow, py::arg("val"),
            py::doc(":class:`bool`: Whether 'val' names a shadow ramp"));

    py::class_<AGRC::GIMISteps::TexEdit>(steps, "TexEdit", R"doc(
The texture one target object binds at one register, edited -- what :meth:`GIMISteps.texEdit` takes

Parameters
----------
obj: :class:`str`
    The **target** object whose register is read
reg: :class:`str`
    The register, where the texture sits BEFORE any register edit of the list, eg. ``"ps-t1"``
name: :class:`str`
    What the edit is called: the edited copy's file name carries it
filter: Callable[[:class:`CppTextureFile`], ``None``]
    The edit. It is handed the texture itself, so it edits in place --- eg. through
    :meth:`CppTextureFile.getPixels` / :meth:`CppTextureFile.setPixels`, or a filter's ``transform``
compress: :class:`bool`
    Whether the copy is saved block-compressed. **Default**: ``True``
srcObj: :class:`str`
    Only where 'obj' came from this **source** object (a merge lands several on one target), or ``""`` for every
    copy. **Default**: ``""``
toReg: :class:`str`
    The register the copy is bound at, when it sits beside the original rather than replacing it, or ``""`` to rebind
    'reg' itself. **Default**: ``""``
check: Optional[Callable[[:class:`str`], :class:`bool`]]
    Only an occurrence whose value passes it is edited. **Default**: ``None``, every occurrence
    )doc")
        .def(py::init([](std::string obj, std::string reg, std::string name, const PyTexFilter &filter, bool compress,
                          std::string srcObj, std::string toReg, py::object check) {
            AGRC::GIMISteps::TexEdit edit{};
            edit.obj = std::move(obj);
            edit.reg = std::move(reg);
            edit.name = std::move(name);
            edit.filter = toTexFilter(filter);
            edit.compress = compress;
            edit.srcObj = std::move(srcObj);
            edit.toReg = std::move(toReg);
            if (!check.is_none()) {
                edit.check = check.cast<AGRC::GIMISteps::RegValCheck>();
            }
            return edit;
        }), py::arg("obj"), py::arg("reg"), py::arg("name"), py::arg("filter"), py::arg("compress") = true,
            py::arg("srcObj") = "", py::arg("toReg") = "", py::arg("check") = py::none())
        .def_readwrite("obj", &AGRC::GIMISteps::TexEdit::obj, py::doc(":class:`str`: The **target** object whose register is read"))
        .def_readwrite("reg", &AGRC::GIMISteps::TexEdit::reg, py::doc(":class:`str`: The register, before any register edit"))
        .def_readwrite("name", &AGRC::GIMISteps::TexEdit::name, py::doc(":class:`str`: What the edit is called"))
        .def_readwrite("compress", &AGRC::GIMISteps::TexEdit::compress, py::doc(":class:`bool`: Whether the copy is compressed"))
        .def_readwrite("srcObj", &AGRC::GIMISteps::TexEdit::srcObj,
            py::doc(":class:`str`: Only where :attr:`obj` came from this source object, or ``\"\"``"))
        .def_readwrite("toReg", &AGRC::GIMISteps::TexEdit::toReg,
            py::doc(":class:`str`: The register the copy is bound at, or ``\"\"`` for :attr:`reg`"));

    py::class_<AGRC::GIMISteps::TexAdd>(steps, "TexAdd", R"doc(
A texture made from nothing and bound at one target object's register -- what :meth:`GIMISteps.texAdd` takes

Parameters
----------
obj: :class:`str`
    The **target** object
reg: :class:`str`
    The register it is bound at
name: :class:`str`
    What the texture is called
creator: :class:`CppTexCreator`
    What makes it (its size and colour)
    )doc")
        .def(py::init([](std::string obj, std::string reg, std::string name, const AGRC::TexCreator& creator) {
            return AGRC::GIMISteps::TexAdd{std::move(obj), std::move(reg), std::move(name), creator};
        }), py::arg("obj"), py::arg("reg"), py::arg("name"), py::arg("creator"))
        .def_readwrite("obj", &AGRC::GIMISteps::TexAdd::obj, py::doc(":class:`str`: The **target** object"))
        .def_readwrite("reg", &AGRC::GIMISteps::TexAdd::reg, py::doc(":class:`str`: The register it is bound at"))
        .def_readwrite("name", &AGRC::GIMISteps::TexAdd::name, py::doc(":class:`str`: What the texture is called"));

    py::class_<AGRC::GIMISteps::Run>(steps, "Run", R"doc(
What the steps of one fix are built for: the fixer they run in, the ``.ini`` file and source mod type it fixes, and the
mod it fixes to. :meth:`GIMISteps.fixer` hands one to the function that builds the list; it lives as long as its fixer
    )doc")
        .def_property_readonly("toModName", [](const AGRC::GIMISteps::Run& self) { return self.toModName; },
            py::doc(":class:`str`: The mod the fix fixes to"))
        .def("fromModName", &AGRC::GIMISteps::Run::fromModName,
            py::doc(":class:`str`: The name of the mod type being fixed (the source), or ``\"\"`` when it is not known"))
        .def("toVersion", &AGRC::GIMISteps::Run::toVersion,
            py::doc("Optional[:class:`Version`]: The game version the fix is made for: the ``.ini`` file's ``toVersion``"))
        .def("fromVersion", &AGRC::GIMISteps::Run::fromVersion,
            py::doc("Optional[:class:`Version`]: The game version the mod was made for: the ``.ini`` file's ``fromVersion``"))
        .def("modType", &AGRC::GIMISteps::Run::modType, py::return_value_policy::reference,
            py::doc("Optional[:class:`ModType`]: The mod type being fixed (the source)"))
        .def("keepAlive", &keepPyOnRun, py::arg("object"),
            py::doc("Keeps 'object' alive as long as the fixer -- eg. a part filter the list's edits borrow"));

    const auto ref = py::return_value_policy::reference;
    steps
        .def_static("fixer", [](py::function makeSteps, std::vector<std::string> hiddenObjs, std::string copyPreamble) {
            auto held = std::shared_ptr<py::object>(new py::object(std::move(makeSteps)), [](py::object* object) {
                py::gil_scoped_acquire gil;
                delete object;
            });
            return PyIniFixFactory{AGRC::GIMISteps::fixer([held](AGRC::GIMISteps::Run& run) {
                py::gil_scoped_acquire gil;
                return stepsOf("GIMISteps.fixer", (*held)(py::cast(&run, py::return_value_policy::reference)),
                               std::bind(&keepOnFixer, std::ref(run.fixer), std::placeholders::_1));
            }, std::move(hiddenObjs), std::move(copyPreamble))};
        }, py::arg("steps"), py::arg("hiddenObjs") = std::vector<std::string>{}, py::arg("copyPreamble") = "", R"doc(
A fixer factory whose fixer runs the list 'steps' builds for it, and nothing else. Its fixer also writes the sibling
recolour state the parser carried into every file it writes

:param steps: Callable[[:class:`GIMISteps.Run`], List[:class:`BaseIniGraphGroupEdit`]]: builds the list for one run.
    Every step must be an edit the library binds (a Python subclass of an edit does not run in a compiled fix)
:param hiddenObjs: List[:class:`str`]: the objects whose original sections the fix comments out, because its own copy
    replaces them (eg. ``"face"``). **Default**: none
:param copyPreamble: :class:`str`: what a generated copy of the ``.ini`` opens with. **Default**: ``""``
:returns: :class:`CppIniFixFactory`, for :meth:`CppStrategyOverrides.setFixer`
        )doc")
        .def_static("oneToOne", &AGRC::GIMISteps::oneToOne, py::arg("drawnObjs"),
            "List[Tuple[str, List[str]]]: The splits of a fix whose drawn objects each stay themselves")
        .def_static("targetsOf", &AGRC::GIMISteps::targetsOf, py::arg("splits"),
            "List[str]: The target's objects 'splits' lands on, in order of their first claim")
        .def_static("split", &AGRC::GIMISteps::split, py::arg("run"), py::arg("splits"), ref, R"doc(
``split``: each source object's graph moved to its targets (a :class:`GraphGroupRemap`, renaming each section as it copies
it). When a target is claimed more than once, the ``ib`` / ``blend`` / ``position`` / ``texcoord`` / ``other`` / ``face``
graphs go into every group too
        )doc")
        .def_static("blendRemap", &AGRC::GIMISteps::blendRemap, py::arg("run"), ref, R"doc(
``blendRemap``: the mod's blend buffer (``vb1`` of the section carrying a ``blend_vb`` hash), remapped onto the target's
vertex groups by a :class:`VGRemapBlendReplace` -- in each group
        )doc")
        .def_static("declareDownloads", &AGRC::GIMISteps::declareDownloads, py::arg("run"), ref, R"doc(
``declareDownloads``: each game file the parser referenced (the parse-data variable :attr:`DownloadsVar`) declared as its
``[Resource...RemapDL]`` section and fetched -- a :class:`ResRegCollect` and a :class:`FileDownloadCreate` per file --
then each of the mod's files it bound that the .ini does not declare (:attr:`RefsVar`), a :class:`GraphCreate` of its
section. Each is filed under ``(IniGraphModObjKeywords.Download, <its name>)`` in group 0 so every .ini the fix writes
that references it declares it too. First in the list, before anything renames or splits the objects
        )doc")
        .def_readonly_static("DownloadsVar", &AGRC::GIMISteps::DownloadsVar, R"doc(
:class:`str`: The parse-data variable a parser files the game files it references in, in the order their resources are
declared
        )doc")
        .def_readonly_static("RefsVar", &AGRC::GIMISteps::RefsVar, R"doc(
:class:`str`: The parse-data variable a parser files the mod's own files it binds and the .ini does not declare in (a
texture a sibling .ini names), in the order they are declared
        )doc")
        .def_static("positionEdit", [](AGRC::GIMISteps::Run& run, const py::function& filter) {
            return AGRC::GIMISteps::positionEdit(run, parseFilter(filter));
        }, py::arg("run"), py::arg("filter"), ref, R"doc(
``positionEdit``: the mod's position buffer (``vb0`` of ``position``), each line edited by 'filter' (as
:meth:`BufFile.fix` takes one) -- in each group
        )doc")
        .def_static("texEdit", &AGRC::GIMISteps::texEdit, py::arg("run"), py::arg("splits"), py::arg("edit"), ref, R"doc(
``texEdit``: the texture of 'edit' (a :class:`TexReplace`) -- in each group where its object came from its source object
        )doc")
        .def_static("firstIndex", &AGRC::GIMISteps::firstIndex, py::arg("run"), py::arg("splits"), ref, R"doc(
``firstIndex``: each target object's ``match_first_index``, the target's, looked up forward in the source's index table at
:meth:`GIMISteps.Run.toVersion`. Only the KVPs of the window of the source object it came from are edited
(:class:`GIMIObjPartFilter`)
        )doc")
        .def_static("removeRegs", &AGRC::GIMISteps::removeRegs, py::arg("run"), py::arg("objRegs"), ref,
            "``removeRegs``: every line of each register named for each target object goes (a :class:`RegRemove`)")
        .def_static("srcRemoveRegs", &AGRC::GIMISteps::srcRemoveRegs, py::arg("run"), py::arg("splits"), py::arg("srcObjRegs"), ref,
            "``srcRemoveRegs``: as :meth:`removeRegs`, keyed by the SOURCE object a target came from")
        .def_static("removeFixCalls", &AGRC::GIMISteps::removeFixCalls, py::arg("run"), py::arg("splits"),
            py::arg("libraries") = true, py::arg("paths") = std::vector<std::string>{},
            py::arg("folders") = std::vector<std::string>{}, ref, R"doc(
``removeFixCalls``: the mod's own ``run =`` calls each target object makes go, so the fix can issue them again
(:meth:`fixCalls`): of ``ORFix`` and ``NNFix`` when 'libraries', of each of 'paths', and of any path under one of
'folders'
        )doc")
        .def_static("remapRegs", &AGRC::GIMISteps::remapRegs, py::arg("run"), py::arg("objRemaps"), ref,
            "``remapRegs``: each target object's registers renamed together in one pass (a :class:`RegRemap`)")
        .def_static("srcRemapRegs", &AGRC::GIMISteps::srcRemapRegs, py::arg("run"), py::arg("splits"), py::arg("srcObjRemaps"), ref,
            "``srcRemapRegs``: as :meth:`remapRegs`, keyed by the SOURCE object a target came from")
        .def_static("rename", &AGRC::GIMISteps::rename, py::arg("run"), py::arg("drawnObjs"), ref, R"doc(
``rename``: every copied section takes its remap name -- each of 'drawnObjs', ``other`` and ``face`` by
:meth:`IniNamingTools.getRemapFixName`, ``ib`` / ``blend`` / ``position`` / ``texcoord`` by their own naming convention.
A fix with a :meth:`split` names no drawn object: the split renamed them
        )doc")
        .def_static("moveDrawIndexed", &AGRC::GIMISteps::moveDrawIndexed, py::arg("run"), py::arg("splits"), ref, R"doc(
``moveDrawIndexed``: the shared ``drawindexed`` goes from the ``ib`` sections and a ``drawindexed = auto`` is filled into
each target object's (a :class:`RegFillMissing`; a part with ``handling = skip`` is left alone)
        )doc")
        .def_static("fixCalls", &AGRC::GIMISteps::fixCalls, py::arg("run"), py::arg("splits"),
            py::arg("objPaths") = AGRC::GIMISteps::ObjPaths{}, ref, R"doc(
``fixCalls``: each target object's fix library calls -- ``NNFix`` unless 'objPaths' names others for it (an empty list:
none). ``ORFix`` / ``NNFix`` are called once on each path before its draw (a :class:`RegDelimitedAdd`, per path); a
`TexFx`_ call where the mod binds ``ps-t69`` / ``ps-t70`` (a :class:`RegSurroundedAdd`)
        )doc")
        .def_static("remapHashes", &AGRC::GIMISteps::remapHashes, py::arg("run"), py::arg("splits"), ref, R"doc(
``remapHashes``: every ``hash`` the target's (a :class:`RegAssetRemap` over the source's hash table) -- in each target
object and in ``ib`` / ``blend`` / ``position`` / ``texcoord`` / ``other`` a hash with no target becomes
``HashNotFound``; the face keeps a hash with no target
        )doc")
        .def_static("newVals", &AGRC::GIMISteps::newVals, py::arg("run"), py::arg("objVals"), ref, R"doc(
``newVals``: registers forced onto each target object's parts (eg. ``[("dress", [("ib", "null")])]``): an existing value
is replaced, a part without the register gets none (a :class:`RegNewVals`)
        )doc")
        .def_static("faceSwap", &AGRC::GIMISteps::faceSwap, py::arg("run"), py::arg("diffuseReg") = "ps-t0",
            py::arg("lightMapReg") = "ps-t1", ref,
            "``faceSwap``: the face's diffuse and light map registers swapped (GI 6.x reads them the other way round)")
        .def_static("texAdd", &AGRC::GIMISteps::texAdd, py::arg("run"), py::arg("add"), ref,
            "``texAdd``: the texture of 'add' (a :class:`TexCreate`) -- in each group");

    // ------------------------------------------------------------------- the factories
    py::class_<PyIniParseFactory>(m, "CppIniParseFactory", R"doc(
A built parser factory, ready to hand to :meth:`CppStrategyOverrides.setParser`

Opaque: there is nothing to read off one. Build it with :meth:`GIMIClassicParser.parser`
    )doc");

    py::class_<PyIniFixFactory>(m, "CppIniFixFactory", R"doc(
A built fixer factory, ready to hand to :meth:`CppStrategyOverrides.setFixer`

Build it with :meth:`GIMISteps.fixer` or a template's ``make...Fixer`` (:func:`makeWWMIFixer`, ...), or take a shipped one off its
mod type's builder (:meth:`IniFixBuilder.factoryOf`)
    )doc")
        .def("withList", &withListOf, py::arg("rewrite"), R"doc(
A factory that builds what this one builds and runs the list 'rewrite' returns in place of each fixer's own -- how a
shipped fix is changed without rebuilding the library. 'rewrite' is given the fixer's WHOLE list, each step named by its
:attr:`BaseIniGraphGroupEdit.name` (eg. a WWMI fix's ``"slotRemap"``, ``"textureListCalls"``, ``"removedLines"``,
``"slotValues"``, ..., then ``"fixSections"`` -- which puts the sections the fix writes of its own, such as its texture
command lists, into graph ``(0, "", "fixSections")`` -- and the steps that work on those, such as ``"texEdits"``), and
returns the list to run: the same list edited, steps added, removed, replaced or reordered, or a list of your own -- which
is then the whole fix. A :class:`GraphVarApply` given no ``variables`` reads and replaces the fixer's own. Every step must
be an edit the library binds (a Python subclass of an edit does not run in a compiled fix)

:param rewrite: Callable[[List[:class:`BaseIniGraphGroupEdit`]], List[:class:`BaseIniGraphGroupEdit`]]: given a fixer's
    list, the list to run instead
:returns: :class:`CppIniFixFactory`
        )doc");
}
