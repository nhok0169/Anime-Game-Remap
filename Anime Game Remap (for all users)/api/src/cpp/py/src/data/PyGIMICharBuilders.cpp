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
#include "AGRemapCore/data/IniParseData/GIMICharParser.h"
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
    std::vector<AGRC::BaseIniGraphGroupEdit<>*> stepsOf(const char* who, py::object result, AGRC::TemplateFixer& fixer) {
        std::vector<AGRC::BaseIniGraphGroupEdit<>*> steps;
        for (auto item : result) {
            const py::detail::type_info* registered = py::detail::get_type_info(Py_TYPE(item.ptr()));
            if (registered == nullptr || registered->type != Py_TYPE(item.ptr())) {
                throw py::type_error(std::string(who) + ": a step of the list is a Python class; a compiled fix runs only "
                                     "edits the library binds (eg. GraphGroupEdit, GraphVarApply)");
            }
            steps.push_back(item.cast<AGRC::BaseIniGraphGroupEdit<>*>());
        }
        fixer.keepAlive(std::shared_ptr<void>(new py::object(std::move(result)), [](void* object) {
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
                return stepsOf("withList", (*held)(given), fixer);
            })};
    }
}


void initCppGIMICharBuilders(pybind11::module_ &m) {
    // ------------------------------------------------------------------- the parser config
    py::class_<AGRC::GIMICharParserConfig>(m, "GIMICharParserConfig", R"doc(
What one character's ``.ini`` file looks like, for the **standard GIMI character shape**

Everything :func:`makeGIMICharParser` needs that is not the same for every character. Deliberately
small: if you find yourself wanting a field for something only one character does, that character
probably wants a parser of its own instead.

Every field is writable, and all but :attr:`drawnObjs` and :attr:`texcoordStride` have a sensible
default, so the usual shape is to construct one and assign what differs.
    )doc")
        .def(py::init<>())

        .def_property("modTypeId",
            [](const AGRC::GIMICharParserConfig &self) { return static_cast<int>(self.modTypeId); },
            [](AGRC::GIMICharParserConfig &self, int modTypeId) {
                self.modTypeId = static_cast<AGRC::ModTypeId>(modTypeId);
            }, py::doc(R"doc(
:class:`int`: Which mod type this parses -- a :attr:`ModType.modTypeId`. Used for the vertex count
lookup the downloaded `blend`_ needs
            )doc"))

        .def_readwrite("downloadCharFolder", &AGRC::GIMICharParserConfig::downloadCharFolder,
            py::doc(":class:`str`: The character's folder under ``Data/Mod Downloads/GI/``, eg. ``\"Amber\"``"))

        .def_readwrite("downloadVersionFolder", &AGRC::GIMICharParserConfig::downloadVersionFolder,
            py::doc(":class:`str`: The version subfolder within it, eg. ``\"4_0\"``"))

        .def_readwrite("downloadPrefix", &AGRC::GIMICharParserConfig::downloadPrefix, py::doc(R"doc(
:class:`str`: The prefix every file in that folder carries, eg. ``"Amber"``

.. note::
    Not always the character's name --- ``Raiden/`` holds ``RaidenShogun``-prefixed files, and one
    character's version subfolders can disagree with each other. Read it off the folder's contents
        )doc"))

        .def_readwrite("drawnObjs", &AGRC::GIMICharParserConfig::drawnObjs, py::doc(R"doc(
List[:class:`str`]: The objects that actually draw, lowercase and **in the order the game draws
them** --- eg. ``["head", "body", "dress"]``

They all share one ``ib`` hash and are told apart by the ``match_first_index`` that follows it
        )doc"))

        .def_readwrite("texcoordStride", &AGRC::GIMICharParserConfig::texcoordStride, py::doc(R"doc(
:class:`int`: The byte size of one texcoord vertex --- **per character**, and worth checking rather
than copying: Amber and Mona are ``12`` where Rosaria is ``20``
        )doc"))

        .def_readwrite("positionStride", &AGRC::GIMICharParserConfig::positionStride,
            py::doc(":class:`int`: The byte size of one position vertex. **Default**: ``40``"))

        .def_readwrite("blendStride", &AGRC::GIMICharParserConfig::blendStride,
            py::doc(":class:`int`: The byte size of one `blend`_ vertex. **Default**: ``32``"))

        // Bound 2026-09-23 with the rest of the fields a new character's parse row sets, so a parse
        // row can be prototyped as a config too (Charlotte's needed objDownloadRegs and faceDownload).
        .def_readwrite("objsWithoutLightMap", &AGRC::GIMICharParserConfig::objsWithoutLightMap, py::doc(R"doc(
List[:class:`str`]: The drawn objects whose download folder has no light map, so none is registered
for them --- a download whose file is not in the folder writes a reference nothing will ever fetch
        )doc"))
        .def_readwrite("objDownloadRegs", &AGRC::GIMICharParserConfig::objDownloadRegs, py::doc(R"doc(
List[:class:`GIMICharParserConfig.ObjDownloadRegs`]: Per object, the registers its downloaded
textures go to, where they differ from ``ps-t0`` diffuse / ``ps-t1`` light map --- a character on the
normal-map layout reads its diffuse from ``ps-t1`` and its light map from ``ps-t2``. Every object not
named keeps the defaults
        )doc"))
        .def_readwrite("faceDownloadVersionFolder", &AGRC::GIMICharParserConfig::faceDownloadVersionFolder,
            py::doc(":class:`str`: The version subfolder the face diffuse download is in, or ``\"\"`` for :attr:`downloadVersionFolder`"))
        .def_readwrite("faceDownloadPrefix", &AGRC::GIMICharParserConfig::faceDownloadPrefix,
            py::doc(":class:`str`: The face diffuse download's file prefix, or ``\"\"`` for :attr:`downloadPrefix`"))
        .def_readwrite("faceDownload", &AGRC::GIMICharParserConfig::faceDownload, py::doc(R"doc(
:class:`bool`: Whether the face diffuse is downloaded for a face `section`_ that does not bind it

``False`` for a character whose face section binds its diffuse at ``ps-t1`` (GI 6.x), which the
``ps-t0`` download would read as missing and fetch a texture the mod already has

**Default**: ``True``
        )doc"));

    py::class_<AGRC::GIMICharParserConfig::ObjDownloadRegs>(m.attr("GIMICharParserConfig"), "ObjDownloadRegs", R"doc(
Where one object's downloaded textures are bound, for :attr:`GIMICharParserConfig.objDownloadRegs`
    )doc")
        .def(py::init([](std::string obj, std::string diffuseReg, std::string lightMapReg, std::string normalMapReg,
                         std::optional<std::vector<std::string>> coverRegs) {
            return AGRC::GIMICharParserConfig::ObjDownloadRegs{std::move(obj), std::move(diffuseReg), std::move(lightMapReg), std::move(normalMapReg),
                                                               coverRegs.value_or(std::vector<std::string>{})};
        }), py::arg("obj"), py::arg("diffuseReg") = "ps-t0", py::arg("lightMapReg") = "ps-t1", py::arg("normalMapReg") = "",
            py::arg("coverRegs") = py::none())
        .def_readwrite("obj", &AGRC::GIMICharParserConfig::ObjDownloadRegs::obj,
            py::doc(":class:`str`: The drawn object, lowercase"))
        .def_readwrite("diffuseReg", &AGRC::GIMICharParserConfig::ObjDownloadRegs::diffuseReg,
            py::doc(":class:`str`: The register its diffuse download is bound to. **Default**: ``\"ps-t0\"``"))
        .def_readwrite("lightMapReg", &AGRC::GIMICharParserConfig::ObjDownloadRegs::lightMapReg,
            py::doc(":class:`str`: The register its light map download is bound to. **Default**: ``\"ps-t1\"``"))
        .def_readwrite("normalMapReg", &AGRC::GIMICharParserConfig::ObjDownloadRegs::normalMapReg,
            py::doc(":class:`str`: The register its normal map download is bound to, or ``\"\"`` for none. **Default**: ``\"\"``"))
        .def_readwrite("coverRegs", &AGRC::GIMICharParserConfig::ObjDownloadRegs::coverRegs, py::doc(R"doc(
List[:class:`str`]: Registers ANY of which, bound in the object's `section`_, mean its textures are the mod's own, so
none of its texture downloads fires -- for a character whose mods write one object in more than one register layout
(Neuvillette's head: plain ``ps-t0``/``ps-t1`` or normal-map ``ps-t1``/``ps-t2``). **Default**: empty, each download's
own one-register test
        )doc"));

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
            py::doc("Optional[:class:`Version`]: The game version the fix is made for: the ``.ini`` file's ``toVersion``"));

    const auto ref = py::return_value_policy::reference;
    steps
        .def_static("fixer", [](py::function makeSteps, std::vector<std::string> hiddenObjs, std::string copyPreamble) {
            auto held = std::shared_ptr<py::object>(new py::object(std::move(makeSteps)), [](py::object* object) {
                py::gil_scoped_acquire gil;
                delete object;
            });
            return PyIniFixFactory{AGRC::GIMISteps::fixer([held](AGRC::GIMISteps::Run& run) {
                py::gil_scoped_acquire gil;
                return stepsOf("GIMISteps.fixer", (*held)(py::cast(&run, py::return_value_policy::reference)), run.fixer);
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

Opaque: there is nothing to read off one. Build it with :func:`makeGIMICharParser`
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

    m.def("makeGIMICharParser", [](const AGRC::GIMICharParserConfig &config) {
        return PyIniParseFactory{AGRC::makeGIMICharParser(config)};
    }, py::arg("config"), py::doc(R"doc(
Builds the parser for a character with the **standard GIMI shape**

That shape is: drawn objects sharing one ``ib`` hash and separated by ``match_first_index``, plus
`blend`_/position/texcoord/ib named outright by their own hashes, plus ``("", "other")`` for the
``VertexLimitRaise`` and ``("", "face")`` for the face diffuse. It also builds every default
download a modder may have left out.

This is the same factory the compiled-in characters use, so a mod type overridden with it is parsed
exactly as one of them would be.

Parameters
----------
config: :class:`GIMICharParserConfig`
    What this character does differently

Returns
-------
:class:`CppIniParseFactory`
    The factory, for :meth:`CppStrategyOverrides.setParser`
    )doc"));
}
