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
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"
#include "../tools/orderedMultiMap/PyIOrderedMultiMap.h"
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
    // a parser's rewrite: the parser's list handed to the Python function, its result as the list to run
    std::vector<AGRC::BaseIniGraphGroupEdit<>*> rewriteParseList(const std::shared_ptr<py::object>& held, const char* who,
                                                                 std::vector<AGRC::BaseIniGraphGroupEdit<>*> steps,
                                                                 const std::function<void(std::shared_ptr<void>)>& keep) {
        py::gil_scoped_acquire gil;
        py::list given;
        for (AGRC::BaseIniGraphGroupEdit<>* step : steps) {
            given.append(py::cast(step, py::return_value_policy::reference));
        }
        return stepsOf(who, (*held)(given), keep);
    }

    using ClassicFactory = AGRC::IniParseBuilder::Factory (*)(AGRC::GIMIClassicParser::Table, AGRC::GIMIClassicParser::Rewrite);

    PyIniParseFactory classicParserOf(ClassicFactory make, AGRC::GIMIClassicParser::Table table, py::object rewrite) {
        return PyIniParseFactory{make(std::move(table), pyParseRewrite(std::move(rewrite), "GIMIClassicParser.parser"))};
    }

    PyIniParseFactory classicParser(AGRC::GIMIClassicParser::Table table, py::object rewrite) {
        return classicParserOf(&AGRC::GIMIClassicParser::parser, std::move(table), std::move(rewrite));
    }

    PyIniParseFactory classicComponentParser(AGRC::GIMIClassicParser::Table table, py::object rewrite) {
        return classicParserOf(&AGRC::GIMIClassicParser::componentParser, std::move(table), std::move(rewrite));
    }

    PyIniParseFactory classicBindingParser(AGRC::GIMIClassicParser::Table table, py::object rewrite) {
        return classicParserOf(&AGRC::GIMIClassicParser::bindingParser, std::move(table), std::move(rewrite));
    }
}


AGRC::GIMIClassicParser::Rewrite pyParseRewrite(py::object rewrite, const char* who) {
    if (rewrite.is_none()) {
        return nullptr;
    }
    auto held = std::shared_ptr<py::object>(new py::object(std::move(rewrite)), [](py::object* object) {
        py::gil_scoped_acquire gil;
        delete object;
    });
    return std::bind(&rewriteParseList, held, who, std::placeholders::_1, std::placeholders::_2);
}


// File.bindings holds GraphCollect.Row, which is bound after this module's classes: defined once that is, so its signature
// names the Python class (bindings.cpp calls it after initCppGraphCollect)
void initCppGIMIClassicParserRows(pybind11::module_ &m) {
    auto file = py::reinterpret_borrow<py::class_<AGRC::GIMIClassicParser::File>>(py::type::of<AGRC::GIMIClassicParser::File>());
    file.def_readwrite("bindings", &AGRC::GIMIClassicParser::File::bindings, py::doc(
        "List[:class:`GraphCollect.Row`]: What binds it in place of its download (:meth:`GIMIClassicParser.componentParser`'s "
        "``boundByMod``), each a row: the register, the resource and the ``if`` the mod writes it under -- a recolour's "
        "``this =``, or what a donor slot binds the role with. Empty for a file only downloaded"));
    (void)m;
}


// GIMIClassicFixer.Component.pushAway, once VGPushAway is bound (initCppVGSplitGroupResource), so its signature names it
void initCppGIMIClassicFixerPushes(pybind11::module_ &m) {
    auto component = py::reinterpret_borrow<py::class_<AGRC::GIMIClassicFixer::Component>>(py::type::of<AGRC::GIMIClassicFixer::Component>());
    component.def_readwrite("pushAway", &AGRC::GIMIClassicFixer::Component::pushAway, py::doc(
        "List[:class:`VGPushAway`]: ``bufferMerge``: pushes of its vertices by their weight share on the pushes' groups "
        "(:attr:`VGMergeComponentFiles.pushAway`)"));
    (void)m;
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

The parser sorts the .ini's sections into the character's objects by their hashes, then runs ONE list of the library's
edits, each step named (:attr:`BaseIniGraphGroupEdit.name`) and each rule a step of its own: :meth:`parser`'s for a
classic character, :meth:`componentParser`'s for a skin of several components -- each lists its steps. The fix reads
what they leave in the parse data's variables :attr:`FilesVar` and :attr:`AdoptedRefsVar`. (:meth:`bindingParser` is the
earlier list, kept for the multi-component skins whose merge fixer still reads the variables of :class:`GIMISteps`.)
A step that DECIDES is a :class:`GraphVarApply` over the parse data's variables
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
        .def_readwrite("component", &AGRC::GIMIClassicParser::File::component, py::doc(
            ":class:`str`: The component of a skin of several components the object is of (:meth:`GIMIClassicParser.componentParser`); "
            "empty for a classic character"))
        .def_readwrite("covers", &AGRC::GIMIClassicParser::File::covers, py::doc(
            "List[:class:`str`]: Other registers any of which, bound in the object's section, mean the mod brings this file's set itself"))
        .def_readwrite("texture", &AGRC::GIMIClassicParser::File::texture, py::doc(
            "Tuple[:class:`str`, :class:`str`]: The texture object it stands for, ``(component, tex_<slot>_<role>)`` -- a "
            "texture of a skin of several components, whose slot may draw with another slot's textures. Empty otherwise"))
        .def("urlPath", &AGRC::GIMIClassicParser::File::urlPath, ":class:`str`: Its path under the download folder")
        .def("url", &AGRC::GIMIClassicParser::File::url, ":class:`str`: Where it is fetched from: the download folder, then :meth:`urlPath`")
        .def("fixedName", &AGRC::GIMIClassicParser::File::fixedName, ":class:`str`: The name it is saved under in the mod's folder")
        .def("reference", &AGRC::GIMIClassicParser::File::reference, py::arg("source"), R"doc(
The resource the parser references it by, and the fix declares it as: ``Resource<Source><name>RemapDL``

:param source: :class:`str`: the mod's character, eg. ``"Amber"``
:returns: :class:`str`
        )doc");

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

    py::class_<AGRC::GIMIClassicParser::Slot>(classic, "Slot", R"doc(
One slot of a component: one draw of the component's index buffer, told apart by its ``match_first_index``
    )doc")
        .def(py::init([](std::string name, std::string index, bool normalMap, std::pair<std::string, std::string> donor) {
            return AGRC::GIMIClassicParser::Slot{std::move(name), std::move(index), normalMap, std::move(donor)};
        }), py::arg("name") = "", py::arg("index") = "", py::arg("normalMap") = false,
            py::arg("donor") = std::pair<std::string, std::string>{})
        .def_readwrite("name", &AGRC::GIMIClassicParser::Slot::name, py::doc(":class:`str`: The slot, eg. ``A``"))
        .def_readwrite("index", &AGRC::GIMIClassicParser::Slot::index, py::doc(":class:`str`: Its ``match_first_index`` on the source"))
        .def_readwrite("normalMap", &AGRC::GIMIClassicParser::Slot::normalMap, py::doc(
            ":class:`bool`: Whether its shader reads a normal map: the normal-map layout (normal map / diffuse / light map at "
            "``ps-t0`` / ``ps-t1`` / ``ps-t2``), else the plain one (diffuse / light map at ``ps-t0`` / ``ps-t1``). **Default**: ``False``"))
        .def_readwrite("donor", &AGRC::GIMIClassicParser::Slot::donor, py::doc(
            "Tuple[:class:`str`, :class:`str`]: ``(component, slot)`` whose textures it draws with -- every one of them -- when it "
            "has none of its own. **Default**: ``(\"\", \"\")``"));

    py::class_<AGRC::GIMIClassicParser::Component>(classic, "Component", R"doc(
One component of a skin of several components (YelanTranquil's ``Body``, ``Bang``, ``Eye``): a mesh of its own, with
its own hashes and vertex groups, drawn as one or more slots
    )doc")
        .def(py::init([](std::string name, std::string modTypeName, int texcoordStride, long long vertexCount,
                         std::vector<AGRC::GIMIClassicParser::Slot> slots) {
            return AGRC::GIMIClassicParser::Component{std::move(name), std::move(modTypeName), texcoordStride, vertexCount,
                                                      std::move(slots)};
        }), py::arg("name") = "", py::arg("modTypeName") = "", py::arg("texcoordStride") = 0, py::arg("vertexCount") = 0,
            py::arg("slots") = std::vector<AGRC::GIMIClassicParser::Slot>{})
        .def_readwrite("name", &AGRC::GIMIClassicParser::Component::name, py::doc(":class:`str`: The component, eg. ``Body``"))
        .def_readwrite("modTypeName", &AGRC::GIMIClassicParser::Component::modTypeName, py::doc(
            ":class:`str`: The mod type name its hashes are filed under, eg. ``YelanTranquilBody``"))
        .def_readwrite("texcoordStride", &AGRC::GIMIClassicParser::Component::texcoordStride, py::doc(
            ":class:`int`: The byte size of one of its texcoord vertices"))
        .def_readwrite("vertexCount", &AGRC::GIMIClassicParser::Component::vertexCount, py::doc(
            ":class:`int`: The game model's vertex count, for its downloaded blend's draw"))
        .def_readwrite("slots", &AGRC::GIMIClassicParser::Component::slots, py::doc(
            "List[:class:`GIMIClassicParser.Slot`]: Its slots"));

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
            ":class:`int`: The byte size of one blend vertex. **Default**: ``32``"))
        .def_readwrite("components", &AGRC::GIMIClassicParser::Table::components, py::doc(
            "List[:class:`GIMIClassicParser.Component`]: A skin of several components, in merge order: its objects are "
            "``(component, slot)``, each component's buffers ``(component, kind)`` and each slot's textures "
            "``(component, tex_<slot>_<role>)``; its recolour of a texture is bound on the slots that draw it. Empty for a "
            "classic character (:attr:`drawnObjs`)"))
        .def_readwrite("targetNormalMap", &AGRC::GIMIClassicParser::Table::targetNormalMap, py::doc(
            ":class:`bool`: A skin's: its target reads a normal map (normal map / diffuse / light map at ``ps-t0`` / ``ps-t1`` / "
            "``ps-t2`` under ``ORFix``), filed for the fix (:attr:`TargetNormalMapVar`). **Default**: ``False``"))
        .def_readwrite("texRegsByName", &AGRC::GIMIClassicParser::Table::texRegsByName, py::doc(
            ":class:`bool`: A skin's: a slot's bindings go where their NAMES say, where they can be believed (:attr:`ByNameVar`). "
            "**Default**: ``False``"))
        .def_readwrite("sideMeshes", &AGRC::GIMIClassicParser::Table::sideMeshes, py::doc(
            "List[:class:`str`]: A skin's side meshes (unskinned draws of no mod object), by hash type, each an object "
            "``(\"\", <type>)`` classified among the skin's own rows"));

    py::class_<AGRC::GIMIClassicParser::Toggled>(classic, "Toggled", R"doc(
A toggled recolour that replaces a download: the recolour, and the download it replaces
    )doc")
        .def_readwrite("recolour", &AGRC::GIMIClassicParser::Toggled::recolour, py::doc(":class:`GIMISteps.Recolour`: The recolour"))
        .def_readwrite("download", &AGRC::GIMIClassicParser::Toggled::download, py::doc(
            ":class:`str`: The ``RemapDL`` resource bound at its register before it"));

    classic
        .def_property_readonly_static("FilesVar", [](py::object) { return AGRC::GIMIClassicParser::FilesVar; },
            ":class:`str`: The parse-data variable the ``everyFile`` step and the filters after it file the files the parse references in, "
            "in the order the fix declares them")
        .def_property_readonly_static("AdoptedRefsVar", [](py::object) { return AGRC::GIMIClassicParser::AdoptedRefsVar; },
            ":class:`str`: The parse-data variable the ``adoptedRefs`` step files the linked .ini's resources an adopted "
            "section binds in (:meth:`IniFile.adoptions`'s resources), for the fix to declare")
        .def_property_readonly_static("TargetNormalMapVar", [](py::object) { return AGRC::GIMIClassicParser::TargetNormalMapVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) :meth:`componentParser` files :attr:`Table.targetNormalMap` in, for the fix")
        .def_property_readonly_static("NormalLayoutVar", [](py::object) { return AGRC::GIMIClassicParser::NormalLayoutVar; },
            ":class:`str`: The parse-data variable :meth:`componentParser` files the slots bound in the normal-map layout in (a set of ``(component, slot)``)")
        .def_property_readonly_static("ByNameVar", [](py::object) { return AGRC::GIMIClassicParser::ByNameVar; },
            ":class:`str`: The parse-data variable :meth:`componentParser` files the slots whose bound resources' NAMES can be believed in")
        .def_property_readonly_static("FetchedVar", [](py::object) { return AGRC::GIMIClassicParser::FetchedVar; },
            ":class:`str`: The parse-data variable :meth:`componentParser` files the game files it downloads in (a set of :meth:`fileKey`)")
        .def_property_readonly_static("GameDrawVar", [](py::object) { return AGRC::GIMIClassicParser::GameDrawVar; },
            ":class:`str`: The parse-data variable :meth:`componentParser` files the character's own draw sections it invented in")
        .def_property_readonly_static("DownloadsOnVar", [](py::object) { return AGRC::GIMIClassicParser::DownloadsOnVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) :meth:`componentParser` files whether downloads are on in")
        .def_property_readonly_static("LinkedBuffersVar", [](py::object) { return AGRC::GIMIClassicParser::LinkedBuffersVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) :meth:`componentParser` files whether a linked .ini binds the buffers in")
        .def_static("fileKey", &AGRC::GIMIClassicParser::fileKey, py::arg("file"), R"doc(
Tuple[:class:`str`, :class:`str`]: What a file of :meth:`componentParser` is known by in its decisions:
``(<component><obj>@<reg>, <name>)`` -- one row of its table, and the game file it names
        )doc")
        .def_property_readonly_static("RecolourOnlyVar", [](py::object) { return AGRC::GIMIClassicParser::RecolourOnlyVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) the ``recolourOnly`` step (of :meth:`componentParser` and "
            ":meth:`bindingParser`) files whether the .ini is a recolour in")
        .def_property_readonly_static("NeedsModelVar", [](py::object) { return AGRC::GIMIClassicParser::NeedsModelVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) :meth:`bindingParser`'s ``readRecolours`` files whether one of the file's own "
            "recolours is of a texture only this character draws")
        .def_property_readonly_static("OwnOverridesVar", [](py::object) { return AGRC::GIMIClassicParser::OwnOverridesVar; },
            ":class:`str`: The parse-data variable (a :class:`bool`) :meth:`bindingParser`'s ``readRecolours`` files whether the file overrides any of "
            "the character's textures itself")
        .def_property_readonly_static("InventedVar", [](py::object) { return AGRC::GIMIClassicParser::InventedVar; },
            ":class:`str`: The parse-data variable :meth:`bindingParser`'s ``invent`` step files the downloads of the sections it invented in")
        .def_property_readonly_static("ToggledBoundVar", [](py::object) { return AGRC::GIMIClassicParser::ToggledBoundVar; },
            ":class:`str`: The parse-data variable :meth:`bindingParser`'s ``toggledBound`` step files the toggled recolours that replace a "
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
        .def_static("componentParser", &classicComponentParser, py::arg("table"), py::arg("rewrite") = py::none(), R"doc(
The parser of a skin of several components ('table' names its ``components``): ONE list of the library's edits --
``givenAway``, ``giveAway``, ``adoptions``, ``adoptedRefs``, ``adopt``, ``collect``, ``everyFile``, ``recolourOnly``,
``drawsMesh``, ``recoloured``, ``borrowed``, ``notUndrawn``, ``notSiblingSupplied``, ``filledFirst``, then with downloads on
an ``invent`` per object, and ``fill`` (with downloads off too: the recolours and borrowed bindings only) -- or the list
'rewrite' makes of it. ``Tools/Misc/Prototypes/charlotteHurlockList.py`` is this
list in Python

:param table: :class:`GIMIClassicParser.Table`: the skin's data table
:param rewrite: Optional[Callable[[List[:class:`BaseIniGraphGroupEdit`]], List[:class:`BaseIniGraphGroupEdit`]]]: given
    a parser's list (each step named), the list to run instead
:returns: :class:`CppIniParseFactory`, for :meth:`CppStrategyOverrides.setParser`
        )doc")
        .def_static("parser", &classicParser, py::arg("table"), py::arg("rewrite") = py::none(), R"doc(
A parser factory for the character of 'table': a plain parser whose classifier is the default one, with this
character's names for its shared objects, and ONE list of the library's edits -- ``givenAway``, ``giveAway``,
``adoptions``, ``adoptedRefs``, ``adopt``, ``collect``, ``everyFile``, ``drawsMesh``, ``notRecoloured``, ``notUndrawn``,
``notSiblingSupplied``, ``notUnneeded``, ``filledFirst``, then with downloads on an ``invent`` per object and ``fill`` --
or the list 'rewrite' makes of it. The
fix declares the files the parse leaves in :attr:`GIMIClassicParser.FilesVar` and
:attr:`GIMIClassicParser.AdoptedRefsVar`. A table with ``components`` (a skin) gets :meth:`componentParser`. A texture override is an object of its own, named by its hash type, for the fix to remap its hash.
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
        )doc")
        .def_readonly_static("RecoloursVar", &AGRC::GIMISteps::RecoloursVar, R"doc(
:class:`str`: The parse-data variable a parser files the recolours it binds in (List[:class:`GIMISteps.Recolour`])
        )doc")
        .def_readonly_static("AdoptedVar", &AGRC::GIMISteps::AdoptedVar, R"doc(
:class:`str`: The parse-data variable a parser files the objects it adopts from a linked .ini in
(List[:class:`GIMISteps.Adoption`])
        )doc")
        .def_readonly_static("GivenAwayVar", &AGRC::GIMISteps::GivenAwayVar, R"doc(
:class:`str`: The parse-data variable a parser files the objects of the .ini a linked .ini adopts in (List[:class:`str`])
        )doc")
        .def_static("parsedResource", &AGRC::GIMISteps::parsedResource, py::arg("data"), py::arg("resource"), R"doc(
Optional[List[Tuple[:class:`str`, :class:`str`]]]: The `KVPs`_ of the resource `section`_ named 'resource' that the
parser referenced for the fix to declare -- a :class:`GIMISteps.Download` (``filename`` first) or a
:class:`GIMISteps.Ref` -- or ``None`` when it referenced none of that name

:param data: :class:`IniParseData`: the parser's parse data
:param resource: :class:`str`: the resource `section`_'s name
        )doc");

    // A list of these filed as a parse-data variable is the C++ list the fixer reads (GraphEditVariables)
    py::class_<AGRC::GIMISteps::Download>(steps, "Download", R"doc(
One of the game's own files a mod may leave out, which the parser references where it does (``RemapDL``) and the
fixer's ``declareDownloads`` step declares and fetches
    )doc")
        .def(py::init([](std::pair<std::string, std::string> obj, std::string reg, std::string name, std::string resource,
                         std::vector<std::pair<std::string, std::string>> keys, std::string file, std::string url) {
            return AGRC::GIMISteps::Download{std::move(obj), std::move(reg), std::move(name), std::move(resource),
                                             std::move(keys), std::move(file), std::move(url)};
        }), py::arg("obj") = std::pair<std::string, std::string>(), py::arg("reg") = "", py::arg("name") = "",
            py::arg("resource") = "", py::arg("keys") = std::vector<std::pair<std::string, std::string>>(),
            py::arg("file") = "", py::arg("url") = "")
        .def_readwrite("obj", &AGRC::GIMISteps::Download::obj, py::doc(
            "Tuple[:class:`str`, :class:`str`]: The mod object referencing it, eg. ``(\"\", \"head\")``"))
        .def_readwrite("reg", &AGRC::GIMISteps::Download::reg, py::doc(":class:`str`: The register it is bound at"))
        .def_readwrite("name", &AGRC::GIMISteps::Download::name, py::doc(
            ":class:`str`: Its name, eg. ``\"HeadDiffuse\"``: its graph is ``(IniGraphModObjKeywords.Download, name)``"))
        .def_readwrite("resource", &AGRC::GIMISteps::Download::resource, py::doc(
            ":class:`str`: The ``[Resource...RemapDL]`` `section`_ naming it"))
        .def_readwrite("keys", &AGRC::GIMISteps::Download::keys, py::doc(
            "List[Tuple[:class:`str`, :class:`str`]]: That `section`_'s `KVPs`_ besides ``filename``"))
        .def_readwrite("file", &AGRC::GIMISteps::Download::file, py::doc(":class:`str`: Its file, relative to the .ini"))
        .def_readwrite("url", &AGRC::GIMISteps::Download::url, py::doc(":class:`str`: Where it is downloaded from"));

    py::class_<AGRC::GIMISteps::Ref>(steps, "Ref", R"doc(
A `section`_ naming one of the mod's own files that no `section`_ of the .ini declares -- a texture a sibling .ini names,
which the parser binds -- declared by ``declareDownloads`` after the downloads. Its name carries ``RemapRef``, so an undo
keeps the file
    )doc")
        .def(py::init([](std::string name, std::vector<std::pair<std::string, std::string>> keys) {
            return AGRC::GIMISteps::Ref{std::move(name), std::move(keys)};
        }), py::arg("name") = "", py::arg("keys") = std::vector<std::pair<std::string, std::string>>())
        .def_readwrite("name", &AGRC::GIMISteps::Ref::name, py::doc(
            ":class:`str`: The `section`_'s name: its graph is ``(IniGraphModObjKeywords.Download, name)``"))
        .def_readwrite("keys", &AGRC::GIMISteps::Ref::keys, py::doc(
            "List[Tuple[:class:`str`, :class:`str`]]: Its `KVPs`_, ``filename`` included"));

    py::class_<AGRC::GIMISteps::Recolour>(steps, "Recolour", R"doc(
A recolour the parser binds: a ``this =`` override of one of the character's textures, bound on the object that draws
it, at the register its download would be bound at
    )doc")
        .def(py::init([](std::pair<std::string, std::string> obj, std::string reg, std::string resource, std::string condition) {
            return AGRC::GIMISteps::Recolour{std::move(obj), std::move(reg), std::move(resource), std::move(condition)};
        }), py::arg("obj") = std::pair<std::string, std::string>(), py::arg("reg") = "", py::arg("resource") = "",
            py::arg("condition") = "")
        .def_readwrite("obj", &AGRC::GIMISteps::Recolour::obj, py::doc(
            "Tuple[:class:`str`, :class:`str`]: The mod object drawing the texture"))
        .def_readwrite("reg", &AGRC::GIMISteps::Recolour::reg, py::doc(":class:`str`: The register it is bound at"))
        .def_readwrite("resource", &AGRC::GIMISteps::Recolour::resource, py::doc(":class:`str`: The resource bound there"))
        .def_readwrite("condition", &AGRC::GIMISteps::Recolour::condition, py::doc(
            ":class:`str`: The override's own ``if`` blocks, as one condition; empty: always"));

    py::class_<AGRC::GIMISteps::Adoption>(steps, "Adoption", R"doc(
An object a mod draws from a sibling .ini of its folder, which the file binding the character's buffers adopts: the
sibling's `section`_ for it, and every `section`_ that reaches through ``run =``, copied into the object's graph
    )doc")
        .def(py::init([](std::string obj, std::string root, std::string sibling, std::string component) {
            return AGRC::GIMISteps::Adoption{std::move(obj), std::move(root), std::move(sibling), std::move(component)};
        }), py::arg("obj") = "", py::arg("root") = "", py::arg("sibling") = "", py::arg("component") = "")
        .def_readwrite("obj", &AGRC::GIMISteps::Adoption::obj, py::doc(":class:`str`: The object, eg. ``\"dress\"``"))
        .def_readwrite("root", &AGRC::GIMISteps::Adoption::root, py::doc(":class:`str`: The sibling's `section`_ for it"))
        .def_readwrite("sibling", &AGRC::GIMISteps::Adoption::sibling, py::doc(":class:`str`: The sibling .ini's path"))
        .def_readwrite("component", &AGRC::GIMISteps::Adoption::component, py::doc(
            ":class:`str`: The object's component, for a skin of several (:meth:`GIMIClassicParser.componentParser`); empty for a "
            "classic character"));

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

    py::class_<AGRC::RegValChecks> regValChecks(m, "RegValChecks", R"doc(
Tests that take a register's value (a resource section name) and say whether it NAMES a kind of texture -- a diffuse,
a light map, a normal map, a metal map or a shadow ramp. A :class:`GIMIClassicFixer.RegRef` can be conditional on one,
and a list of edits can read which role a mod's binding names with them (``GIMIClassicFixer.RegValChecks`` is the same
class)

A rename conditional on :meth:`isDiffuse` leaves a register alone in a mod that has ALREADY been fixed by hand, where
the author already moved the diffuse there
    )doc");
    regValChecks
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
    classicFixer.attr("RegValChecks") = regValChecks;

    py::class_<AGRC::TexRegLayout> texRegLayout(m, "TexRegLayout", R"doc(
Builds the register edits that put each bound texture on the register its **name** says

``NNFix`` and ``ORFix`` do not re-slot a register, they read a ROLE out of a fixed one (the normal map from ``ps-t0``, the
diffuse from ``ps-t1``, the light map from ``ps-t2``), so a section handed to one has to have its textures there -- and a
mod dumped straight from the game binds them in the game's order instead. Which texture is which comes from the resource
NAME (:class:`RegValChecks`); a binding naming no role is left where it is
    )doc");

    py::class_<AGRC::TexRegLayout::Roles>(texRegLayout, "Roles", R"doc(
A register per role -- empty for a role the layout has no slot for
    )doc")
        .def(py::init([](std::string normalMap, std::string diffuse, std::string lightMap) {
            return AGRC::TexRegLayout::Roles{std::move(normalMap), std::move(diffuse), std::move(lightMap)};
        }), py::arg("normalMap") = "", py::arg("diffuse") = "", py::arg("lightMap") = "")
        .def_readwrite("normalMap", &AGRC::TexRegLayout::Roles::normalMap,
            py::doc(":class:`str`: The register the normal map belongs on, empty when the layout has none"))
        .def_readwrite("diffuse", &AGRC::TexRegLayout::Roles::diffuse, py::doc(":class:`str`: The register the diffuse belongs on"))
        .def_readwrite("lightMap", &AGRC::TexRegLayout::Roles::lightMap, py::doc(":class:`str`: The register the light map belongs on"))
        .def("of", &AGRC::TexRegLayout::Roles::of, py::arg("role"), py::doc(
            ":class:`str`: The register of role 'role' (``normalmap``, ``diffuse`` or ``lightmap``) -- empty for another"));

    py::class_<AGRC::TexRegLayout::Reading>(texRegLayout, "Reading", R"doc(
How one draw's textures are bound, read off what it binds: the layout and whether its NAMES can be believed
(:meth:`TexRegLayout.read`)
    )doc")
        .def_readwrite("normalMap", &AGRC::TexRegLayout::Reading::normalMap, py::doc(
            ":class:`bool`: Bound in the normal-map layout (normal map / diffuse / light map at ``ps-t0`` / ``ps-t1`` / ``ps-t2``), else the plain one"))
        .def_readwrite("named", &AGRC::TexRegLayout::Reading::named, py::doc(
            ":class:`bool`: Every binding NAMES a role (:meth:`TexRegLayout.roleOf`), no two the same -- each can be moved by its name"))
        .def_readwrite("roles", &AGRC::TexRegLayout::Reading::roles, py::doc(
            ":class:`TexRegLayout.Roles`: The register of each role in that layout (:meth:`TexRegLayout.fixLibraryRoles`)"));

    texRegLayout
        .def_static("fixLibraryRoles", &AGRC::TexRegLayout::fixLibraryRoles, py::arg("normalMap"), R"doc(
The ``ps-t`` registers a GI character's shader reads its textures out of, as ``ORFix`` (with a normal map) or ``NNFix``
(without) expects them

:param normalMap: :class:`bool`: Whether the layout carries a normal map -- ``ORFix``'s, rather than ``NNFix``'s
:returns: :class:`TexRegLayout.Roles`
            )doc")
        .def_static("roleOf", &AGRC::TexRegLayout::roleOf, py::arg("resource"), R"doc(
The texture role a resource's NAME says -- ``normalmap``, ``lightmap`` or ``diffuse``, in that precedence (the same tests as
:meth:`byName`) -- or ``None``

:param resource: :class:`str`: The resource's name
:returns: Optional[:class:`str`]
            )doc")
        .def_static("read", &AGRC::TexRegLayout::read, py::arg("bindings"), py::arg("normalMapByDefault"), R"doc(
How a draw's textures are bound, read off its first binding at each register. The normal-map layout where it binds a
register only that layout has (``ps-t2``) or names a role where only that layout puts it (a diffuse at ``ps-t1``); the
plain one where it names a role where only the plain layout puts it; else 'normalMapByDefault'. The names can be believed
where every binding names one role and no two the same

:param bindings: List[Tuple[:class:`str`, :class:`str`]]: Each register the draw binds and the resource its first binding there names
:param normalMapByDefault: :class:`bool`: The layout where the bindings do not say
:returns: :class:`TexRegLayout.Reading`
            )doc")
        .def_static("byName", [](const AGRC::TexRegLayout::Roles& roles, const std::vector<std::string>& fromRegs) {
            py::dict result;
            for (const auto& [key, value] : AGRC::TexRegLayout::byName(roles, fromRegs)) {
                result[py::str(key)] = iniKeyRemapValueToPy(value);
            }
            return result;
        }, py::arg("roles"), py::arg("fromRegs"), R"doc(
The :class:`RegRemap` rules that send every occurrence of 'fromRegs' to the register 'roles' gives its NAME's role,
leaving a value that names none where it is. The checks are mutually exclusive (precedence: normal map, then light map,
then diffuse), so a name composing two roles lands on one register

:param roles: :class:`TexRegLayout.Roles`: Which register each role belongs on -- see :meth:`fixLibraryRoles`
:param fromRegs: List[:class:`str`]: The registers a mod may have bound
:returns: Dict[:class:`str`, :class:`CppKeyRemapData`]: the ``keyRemap`` of a :class:`RegRemap`
            )doc")
        .def_static("removeNormalMap", [](const std::vector<std::string>& fromRegs) {
            py::dict result;
            for (const auto& [key, check] : AGRC::TexRegLayout::removeNormalMap(fromRegs)) {
                result[py::str(key)] = check.has_value() ? py::cast(*check) : py::none();
            }
            return result;
        }, py::arg("fromRegs"), R"doc(
The :class:`RegRemove` keys that drop a NORMAL MAP wherever it is bound, by its name -- for a target layout with no slot
for one

:param fromRegs: List[:class:`str`]: The registers a mod may have bound
:returns: Dict[:class:`str`, Callable]: the keys of a :class:`RegRemove`
            )doc");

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

    py::class_<AGRC::GIMIClassicFixer::Slot>(classicFixer, "Slot", R"doc(
One slot of a component of a skin, and the target object it is drawn through -- a second slot onto one object is drawn
from a copy of the .ini
    )doc")
        .def(py::init([](std::string name, std::string target) {
            return AGRC::GIMIClassicFixer::Slot{std::move(name), std::move(target)};
        }), py::arg("name") = "", py::arg("target") = "")
        .def_readwrite("name", &AGRC::GIMIClassicFixer::Slot::name, py::doc(":class:`str`: The slot, eg. ``A``"))
        .def_readwrite("target", &AGRC::GIMIClassicFixer::Slot::target, py::doc(":class:`str`: The target's object, eg. ``body``"))
        .def_readwrite("splitFrom", &AGRC::GIMIClassicFixer::Slot::splitFrom, py::doc(
            ":class:`str`: ``splits``: the slot of its component it is split off (a copy of its sections, taking the triangles whose "
            "texel of :attr:`splitRole` is in :attr:`splitRanges` -- :class:`IbSplitGroupResource`); empty, an ordinary slot"))
        .def_readwrite("splitRole", &AGRC::GIMIClassicFixer::Slot::splitRole, py::doc(
            ":class:`str`: ``splits``: the role of the texture tested, ``\"diffuse\"`` or ``\"lightmap\"``"))
        .def_readwrite("splitRanges", &AGRC::GIMIClassicFixer::Slot::splitRanges, py::doc(
            "List[Tuple[:class:`int`, :class:`int`]]: ``splits``: the alpha ranges, inclusive, that take a triangle"));

    py::class_<AGRC::GIMIClassicFixer::Offset>(classicFixer, "Offset", R"doc(
Where a component of a skin is moved to the target's height, as its position is merged (:meth:`VGComponentSplit.offsetPositionLine`)
    )doc")
        .def(py::init([](std::array<float, 3> offset, std::array<float, 2> fade, bool onlyWithGameFace) {
            return AGRC::GIMIClassicFixer::Offset{offset, fade, onlyWithGameFace};
        }), py::arg("offset") = std::array<float, 3>{}, py::arg("fade") = std::array<float, 2>{}, py::arg("onlyWithGameFace") = false)
        .def_readwrite("offset", &AGRC::GIMIClassicFixer::Offset::offset, py::doc("Tuple[:class:`float`, :class:`float`, :class:`float`]: How far, ``(x, y, z)``"))
        .def_readwrite("fade", &AGRC::GIMIClassicFixer::Offset::fade, py::doc(
            "Tuple[:class:`float`, :class:`float`]: Whole at or below the first height, nothing at or above the second; ``(0, 0)``, no fade"))
        .def_readwrite("onlyWithGameFace", &AGRC::GIMIClassicFixer::Offset::onlyWithGameFace, py::doc(
            ":class:`bool`: Only where the mod draws the game's face: a mod hiding it brings its own, and its eyes sit where that face has them"));

    py::class_<AGRC::GIMIClassicFixer::Component>(classicFixer, "Component", R"doc(
One component of a skin of several components (see :attr:`GIMIClassicFixer.Table.components`)
    )doc")
        .def(py::init([](std::string name, std::string modTypeName, long long vertexCount,
                         std::vector<AGRC::GIMIClassicFixer::Slot> slots, std::optional<AGRC::GIMIClassicFixer::Offset> offset) {
            return AGRC::GIMIClassicFixer::Component{std::move(name), std::move(modTypeName), vertexCount, std::move(slots), std::move(offset)};
        }), py::arg("name") = "", py::arg("modTypeName") = "", py::arg("vertexCount") = 0,
            py::arg("slots") = std::vector<AGRC::GIMIClassicFixer::Slot>{}, py::arg("offset") = py::none())
        .def_readwrite("name", &AGRC::GIMIClassicFixer::Component::name, py::doc(":class:`str`: The component, eg. ``Body``"))
        .def_readwrite("modTypeName", &AGRC::GIMIClassicFixer::Component::modTypeName, py::doc(
            ":class:`str`: The mod type name its hashes and vertex groups are filed under"))
        .def_readwrite("vertexCount", &AGRC::GIMIClassicFixer::Component::vertexCount, py::doc(
            ":class:`int`: The game model's vertex count, for a component the mod does not carry"))
        .def_readwrite("slots", &AGRC::GIMIClassicFixer::Component::slots, py::doc("List[:class:`GIMIClassicFixer.Slot`]: Its slots"))
        .def_readwrite("offset", &AGRC::GIMIClassicFixer::Component::offset, py::doc(
            "Optional[:class:`GIMIClassicFixer.Offset`]: Where it is moved to the target's height, as its position is merged; ``None``, not moved"))
        .def_readwrite("texcoordStride", &AGRC::GIMIClassicFixer::Component::texcoordStride, py::doc(
            ":class:`int`: ``splits``: the byte size of one vertex of its own Texcoord, for a split slot's UVs"))
        .def_readwrite("splitGroups", &AGRC::GIMIClassicFixer::Component::splitGroups, py::doc(
            "Dict[:class:`int`, List[Tuple[:class:`int`, :class:`float`]]]: ``bufferMerge``: its groups whose weight is shared between "
            "several target bones (:attr:`VGMergeComponentSpec.splitGroups`)"));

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
            py::doc("List[:class:`GIMIClassicFixer.TexAdd`]: ``texAdd``: the textures made, in order"))
        .def_readwrite("components", &Table::components, py::doc(R"doc(
List[:class:`GIMIClassicFixer.Component`]: A SKIN OF SEVERAL COMPONENTS onto the target's one mesh, in merge order, in
place of :attr:`splits`. Its list is ``Tools/Misc/Prototypes/yelanList.py``'s fixer step for step -- it reads the parser's
decisions (:class:`GIMIClassicParser`'s ``targetNormalMap``, ``normalLayout``, ``byName``, ``fetched`` ...), and adds
``lightMaps`` (:attr:`bands`) and ``bufferMerge`` (the components' buffers merged into one set). Empty for a classic
character
        )doc"))
        .def_readwrite("bands", &Table::bands, py::doc(
            "List[:class:`CppMaterialBandRemapFilter.Band`]: ``lightMaps``: the skin's light map bands onto the target's; empty for none"))
        .def_readwrite("diffuseEdits", &Table::diffuseEdits, py::doc(
            "Dict[:class:`str`, List[Callable[[:class:`CppTextureFile`], None]]]: ``diffuseEdits``: a skin's diffuse edited, per "
            "TARGET object it is drawn through, by these filters in order; empty for none"))
        .def_readwrite("faceReg", &Table::faceReg, py::doc(":class:`str`: Where the target reads the face diffuse. **Default**: ``ps-t1``"))
        .def_readwrite("positionStride", &Table::positionStride, py::doc(":class:`int`: The byte size of one position vertex. **Default**: ``40``"))
        .def_readwrite("blendStride", &Table::blendStride, py::doc(":class:`int`: The byte size of one blend vertex. **Default**: ``32``"))
        .def_readwrite("texcoordStride", &Table::texcoordStride, py::doc(
            ":class:`int`: ``bufferMerge``: the TARGET's texcoord stride, the merged texcoord's. **Default**: ``0``, the widest component's"))
        .def_readwrite("texcoordPadFrom", &Table::texcoordPadFrom, py::doc(
            ":class:`int`: ``bufferMerge``: where a widened texcoord line's padding is copied from, a byte offset into it. **Default**: ``-1``, zeros"))
        .def_readwrite("sideMeshes", &Table::sideMeshes, py::doc(
            "List[:class:`str`]: A skin's side meshes (unskinned draws of no mod object), by hash type: a mod's section on one is carried "
            "onto the target's (the parser's table names them too)"))
        .def_readwrite("texFxGuards", &Table::texFxGuards, py::doc(
            "List[:class:`str`]: The target's objects no slot lands on, guarded where the mod calls TexFx: its outline draw would serve "
            "the pending request by drawing its whole ib"))
        .def_readwrite("notOutlined", &Table::notOutlined, py::doc(
            "List[Tuple[:class:`str`, :class:`str`]]: ``outlineGates``: the slots, as (component, slot), drawn only outside the "
            "target's outline pass (``if vs !=`` :attr:`IniKeywords.ORFixOutlineFilter`) -- a skin slot its own outline shaders "
            "draw, which the target's would draw wrong"));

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
