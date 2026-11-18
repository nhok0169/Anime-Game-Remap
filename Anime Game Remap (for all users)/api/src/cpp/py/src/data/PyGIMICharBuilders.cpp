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
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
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
``recolourOnly``, ``invent``, ``fill``, ``toggledBound``, ``bindPlain``, ``bindToggled``, ``declareRefs``,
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

    // ------------------------------------------------------------------- the parser -> fixer contract: GIMISteps
    py::class_<AGRC::GIMISteps> steps(m, "GIMISteps", R"doc(
What a GI parser files for its fixer to read: the parse-data variables (:meth:`IniParseData.variables`) the records are
filed in. :class:`GIMIClassicParser` files them, and :class:`GIMIClassicFixer` and the component fixer read them
    )doc");
    steps
        .def_readonly_static("DownloadsVar", &AGRC::GIMISteps::DownloadsVar, R"doc(
:class:`str`: The parse-data variable a parser files the game files it references in, in the order their resources are
declared
        )doc")
        .def_readonly_static("RefsVar", &AGRC::GIMISteps::RefsVar, R"doc(
:class:`str`: The parse-data variable a parser files the mod's own files it binds and the .ini does not declare in (a
texture a sibling .ini names), in the order they are declared
        )doc");

    // ------------------------------------------------------------------- the fixer: GIMIClassicFixer
    py::class_<AGRC::GIMIClassicFixer> classicFixer(m, "GIMIClassicFixer", R"doc(
The FIXER of a classic-shape GI character (one mesh, its drawn objects told apart by ``ib`` + ``match_first_index``), as
ONE list of the library's edits over the fix's data table

Every classic fix runs the same list; only its :class:`GIMIClassicFixer.Table` differs -- which target objects the
source's drawn objects become, which registers go or move, which textures are edited or made:

.. code-block:: python

    F = GIMIClassicFixer
    t = F.Table()
    t.splits = F.oneToOne(["head", "body", "dress"])
    t.texEdits = [F.TexEdit("head", "ps-t0", "TransparentDiffuse", makeTransparent)]
    t.removeRegs = [("head", ["ps-t2"]), ("body", ["ps-t3"])]
    CppStrategyOverrides.setFixer("Ayaka", "AyakaSpringBloom", F.fixer(t))

The list, each step named (:attr:`BaseIniGraphGroupEdit.name`) and each a library edit: ``declareDownloads``, ``split``,
``blendRemap``, ``positionEdit``, ``texEdit`` (one per entry), ``firstIndex``, ``removeRegs``, ``srcRemoveRegs``,
``removeFixCalls``, ``remapRegs``, ``srcRemapRegs``, ``rename``, ``moveDrawIndexed``, ``fixCalls``, ``remapHashes``,
``newVals``, ``faceSwap``, ``texAdd`` (one per entry). Each field of the table is what one step reads, and an empty field
makes its step change nothing. A fix that leaves a step out, or changes the list any other way, goes through
:meth:`CppIniFixFactory.withList`: ``F.fixer(t).withList(lambda steps: [s for s in steps if s.name != "faceSwap"])``
    )doc");

    py::class_<AGRC::GIMIClassicFixer::RegRef>(classicFixer, "RegRef", R"doc(
A register, optionally only where its value passes a check: ``RegRef("ps-t2", GIMIClassicFixer.RegValChecks.isLightMap)``.
Anywhere a :class:`GIMIClassicFixer.RegRef` is expected, a plain :class:`str` (every occurrence) is accepted too

Parameters
----------
reg: :class:`str`
    The register
check: Optional[Callable[[:class:`str`], :class:`bool`]]
    A test of the register's value. **Default**: ``None``, every occurrence
    )doc")
        .def(py::init([](std::string reg, py::object check) {
            if (check.is_none()) {
                return AGRC::GIMIClassicFixer::RegRef(std::move(reg));
            }
            return AGRC::GIMIClassicFixer::RegRef(std::move(reg), check.cast<AGRC::GIMIClassicFixer::RegValCheck>());
        }), py::arg("reg"), py::arg("check") = py::none())
        .def_readwrite("reg", &AGRC::GIMIClassicFixer::RegRef::reg, py::doc(":class:`str`: The register"));
    py::implicitly_convertible<py::str, AGRC::GIMIClassicFixer::RegRef>();

    py::class_<AGRC::GIMIClassicFixer::RegRemapRule>(classicFixer, "RegRemapRule", R"doc(
One register renamed to one or more registers, as :attr:`GIMIClassicFixer.Table.remapRegs` lists them. Anywhere a
:class:`GIMIClassicFixer.RegRemapRule` is expected, a ``(from, [to, ...])`` or ``(from, [to, ...], keepIfNoneMatch)``
tuple is accepted too

Parameters
----------
from_: :class:`str`
    The register being renamed
to: List[Union[:class:`str`, :class:`GIMIClassicFixer.RegRef`]]
    What it becomes --- one entry per register it ends up on
keepIfNoneMatch: :class:`bool`
    Whether an occurrence no conditional target takes keeps its ORIGINAL register, rather than being dropped. Only
    meaningful when ``to`` carries checks :raw-html:`<br />` :raw-html:`<br />`
    **Default**: ``False``
    )doc")
        .def(py::init<std::string, std::vector<AGRC::GIMIClassicFixer::RegRef>, bool>(),
            py::arg("from_"), py::arg("to"), py::arg("keepIfNoneMatch") = false)
        .def(py::init([](py::tuple rule) {
            if (rule.size() != 2 && rule.size() != 3) {
                throw py::value_error("A RegRemapRule tuple is (from, [to, ...]) or (from, [to, ...], keepIfNoneMatch)");
            }
            return AGRC::GIMIClassicFixer::RegRemapRule(rule[0].cast<std::string>(),
                                                 rule[1].cast<std::vector<AGRC::GIMIClassicFixer::RegRef>>(),
                                                 rule.size() == 3 ? rule[2].cast<bool>() : false);
        }), py::arg("rule"))
        .def_readwrite("from_", &AGRC::GIMIClassicFixer::RegRemapRule::from, py::doc(":class:`str`: The register being renamed"))
        .def_readwrite("to", &AGRC::GIMIClassicFixer::RegRemapRule::to, py::doc("List[:class:`GIMIClassicFixer.RegRef`]: What it becomes"))
        .def_readwrite("keepIfNoneMatch", &AGRC::GIMIClassicFixer::RegRemapRule::keepIfNoneMatch,
            py::doc(":class:`bool`: Whether an occurrence no conditional target takes keeps its original register"));
    py::implicitly_convertible<py::tuple, AGRC::GIMIClassicFixer::RegRemapRule>();

    py::class_<AGRC::RegValChecks>(classicFixer, "RegValChecks", R"doc(
The ready-made tests a :class:`GIMIClassicFixer.RegRef` can be conditional on --- each one takes a register's value (a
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

    py::class_<AGRC::GIMIClassicFixer::TexEdit>(classicFixer, "TexEdit", R"doc(
The texture one target object binds at one register, edited -- an entry of :attr:`GIMIClassicFixer.Table.texEdits`

Parameters
----------
obj: :class:`str`
    The **target** object whose register is read -- or a texture override's own object (``tex_<obj>_<role>``, or
    ``face``) with ``reg`` ``"this"``, to edit a recolour of the texture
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
            AGRC::GIMIClassicFixer::TexEdit edit{};
            edit.obj = std::move(obj);
            edit.reg = std::move(reg);
            edit.name = std::move(name);
            edit.filter = toTexFilter(filter);
            edit.compress = compress;
            edit.srcObj = std::move(srcObj);
            edit.toReg = std::move(toReg);
            if (!check.is_none()) {
                edit.check = check.cast<AGRC::GIMIClassicFixer::RegValCheck>();
            }
            return edit;
        }), py::arg("obj"), py::arg("reg"), py::arg("name"), py::arg("filter"), py::arg("compress") = true,
            py::arg("srcObj") = "", py::arg("toReg") = "", py::arg("check") = py::none())
        .def_readwrite("obj", &AGRC::GIMIClassicFixer::TexEdit::obj, py::doc(":class:`str`: The **target** object whose register is read"))
        .def_readwrite("reg", &AGRC::GIMIClassicFixer::TexEdit::reg, py::doc(":class:`str`: The register, before any register edit"))
        .def_readwrite("name", &AGRC::GIMIClassicFixer::TexEdit::name, py::doc(":class:`str`: What the edit is called"))
        .def_readwrite("compress", &AGRC::GIMIClassicFixer::TexEdit::compress, py::doc(":class:`bool`: Whether the copy is compressed"))
        .def_readwrite("srcObj", &AGRC::GIMIClassicFixer::TexEdit::srcObj,
            py::doc(":class:`str`: Only where :attr:`obj` came from this source object, or ``\"\"``"))
        .def_readwrite("toReg", &AGRC::GIMIClassicFixer::TexEdit::toReg,
            py::doc(":class:`str`: The register the copy is bound at, or ``\"\"`` for :attr:`reg`"));

    py::class_<AGRC::GIMIClassicFixer::TexAdd>(classicFixer, "TexAdd", R"doc(
A texture made from nothing and bound at one target object's register -- an entry of
:attr:`GIMIClassicFixer.Table.texAdds`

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
            return AGRC::GIMIClassicFixer::TexAdd{std::move(obj), std::move(reg), std::move(name), creator};
        }), py::arg("obj"), py::arg("reg"), py::arg("name"), py::arg("creator"))
        .def_readwrite("obj", &AGRC::GIMIClassicFixer::TexAdd::obj, py::doc(":class:`str`: The **target** object"))
        .def_readwrite("reg", &AGRC::GIMIClassicFixer::TexAdd::reg, py::doc(":class:`str`: The register it is bound at"))
        .def_readwrite("name", &AGRC::GIMIClassicFixer::TexAdd::name, py::doc(":class:`str`: What the texture is called"));

    using Table = AGRC::GIMIClassicFixer::Table;
    py::class_<Table>(classicFixer, "Table", R"doc(
A classic fix's data table: where the source's drawn objects go, and the registers and textures that change on the way.
Each field is what one step of :meth:`GIMIClassicFixer.fixer`'s list reads; an empty field makes its step change nothing.
A list field hands back a copy: assign a whole new list to change it
    )doc")
        .def(py::init<>())
        .def_readwrite("splits", &Table::splits, py::doc(R"doc(
List[Tuple[:class:`str`, List[:class:`str`]]]: Which of the target's objects each of the source's drawn objects becomes,
in order (:meth:`GIMIClassicFixer.oneToOne` when each stays itself). An object claimed by several sources is written once
per claim, each further claim in a copy of the .ini file
        )doc"))
        .def_readwrite("hiddenObjs", &Table::hiddenObjs,
            py::doc("List[:class:`str`]: The objects whose own sections the fix comments out, its copy replacing them. **Default**: ``[\"face\"]``"))
        .def_readwrite("copyPreamble", &Table::copyPreamble,
            py::doc(":class:`str`: What a generated copy of the .ini opens with. **Default**: ``\"\"``"))
        .def_property("positionEdit", [](const Table& self) { return self.positionEdit; },
            [](Table& self, const py::object& filter) {
                self.positionEdit = filter.is_none() ? AGRC::BufFile::Filter{} : parseFilter(filter.cast<py::function>());
            }, py::doc("Optional[Callable]: ``positionEdit``: each line of the position buffer edited (as :meth:`BufFile.fix` takes one), or ``None``"))
        .def_readwrite("texEdits", &Table::texEdits,
            py::doc("List[:class:`GIMIClassicFixer.TexEdit`]: ``texEdit``: the textures edited, in order"))
        .def_readwrite("removeRegs", &Table::removeRegs,
            py::doc("List[Tuple[:class:`str`, List[:class:`GIMIClassicFixer.RegRef`]]]: ``removeRegs``: the registers each TARGET object loses"))
        .def_readwrite("srcRemoveRegs", &Table::srcRemoveRegs,
            py::doc("List[Tuple[:class:`str`, List[:class:`GIMIClassicFixer.RegRef`]]]: ``srcRemoveRegs``: the registers each target loses, by the SOURCE object it came from"))
        .def_readwrite("removeFixCallPaths", &Table::removeFixCallPaths,
            py::doc("List[:class:`str`]: ``removeFixCalls``: the ``run =`` paths removed besides ``ORFix`` / ``NNFix``"))
        .def_readwrite("remapRegs", &Table::remapRegs,
            py::doc("List[Tuple[:class:`str`, List[:class:`GIMIClassicFixer.RegRemapRule`]]]: ``remapRegs``: each TARGET object's registers renamed"))
        .def_readwrite("srcRemapRegs", &Table::srcRemapRegs,
            py::doc("List[Tuple[:class:`str`, List[:class:`GIMIClassicFixer.RegRemapRule`]]]: ``srcRemapRegs``: each target's registers renamed, by the SOURCE object it came from"))
        .def_readwrite("fixCalls", &Table::fixCalls,
            py::doc("List[Tuple[:class:`str`, List[:class:`str`]]]: ``fixCalls``: a drawn object's library calls; one it does not name calls ``NNFix``, an empty list none"))
        .def_readwrite("newVals", &Table::newVals,
            py::doc("List[Tuple[:class:`str`, List[Tuple[:class:`str`, :class:`str`]]]]: ``newVals``: registers forced onto each target object's parts"))
        .def_readwrite("texAdds", &Table::texAdds,
            py::doc("List[:class:`GIMIClassicFixer.TexAdd`]: ``texAdd``: the textures made, in order"));

    classicFixer
        .def_static("fixer", [](Table table) { return PyIniFixFactory{AGRC::GIMIClassicFixer::fixer(std::move(table))}; },
            py::arg("table"), R"doc(
The fixer factory of 'table': a fixer running the classic list over it. To leave a step out or change the list in any
other way, rewrite it with :meth:`CppIniFixFactory.withList`

:param table: :class:`GIMIClassicFixer.Table`: the fix's data table
:returns: :class:`CppIniFixFactory`, for :meth:`CppStrategyOverrides.setFixer`
        )doc")
        .def_static("oneToOne", &AGRC::GIMIClassicFixer::oneToOne, py::arg("drawnObjs"),
            "List[Tuple[str, List[str]]]: The splits of a fix whose drawn objects each stay themselves")
        .def_static("targetsOf", &AGRC::GIMIClassicFixer::targetsOf, py::arg("splits"),
            "List[str]: The target's objects 'splits' lands on, in order of their first claim");

    // ------------------------------------------------------------------- the factories
    py::class_<PyIniParseFactory>(m, "CppIniParseFactory", R"doc(
A built parser factory, ready to hand to :meth:`CppStrategyOverrides.setParser`

Opaque: there is nothing to read off one. Build it with :meth:`GIMIClassicParser.parser`
    )doc");

    py::class_<PyIniFixFactory>(m, "CppIniFixFactory", R"doc(
A built fixer factory, ready to hand to :meth:`CppStrategyOverrides.setFixer`

Build it with :meth:`GIMIClassicFixer.fixer` or a template's ``make...Fixer`` (:func:`makeWWMIFixer`, ...), or take a shipped one off its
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
