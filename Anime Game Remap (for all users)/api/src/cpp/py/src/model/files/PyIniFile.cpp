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

#include "PyIniFile.h"

#include <filesystem>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <pybind11/stl.h>

#include <tsl/ordered_map.h>
#include <tsl/ordered_set.h>

#include "AGRemapCore/constants/DownloadMode.h"
#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/IniSharedState.h"
#include "AGRemapCore/model/iniresources/IniResource.h"
#include "../iniresources/PyIniGroupedResource.h"
#include "../PyIniSectionGraph.h"
#include "../PyVersion.h"
#include "../../constants/PyConstantEnums.h"
#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/model/iftemplate/IfTemplate.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/model/strategies/iniClassifiers/BaseIniClassifier.h"

namespace py = pybind11;
namespace AGRC = AGRemapCore;


namespace {

// getResources()/getFileDownloads() hand out unique_ptrs the .ini file owns. Copying them out is
// impossible and moving them out would gut the file, so the binding hands Python borrowed pointers
// and leans on return_value_policy::reference_internal to keep the owning IniFile alive for as long
// as any of them are reachable.
std::vector<AGRC::IniResource*> borrowAll(std::vector<std::unique_ptr<AGRC::IniResource>> &resources) {
    std::vector<AGRC::IniResource*> result;
    result.reserve(resources.size());

    for (std::unique_ptr<AGRC::IniResource> &resource : resources) {
        result.push_back(resource.get());
    }

    return result;
}

}


// Before RemapService's binding, whose getSharedState returns one (bindings.cpp)
void initCppIniSharedState(pybind11::module_ &m) {
    py::class_<AGRC::IniSharedState, std::shared_ptr<AGRC::IniSharedState>>(m, "IniSharedState", R"doc(
What the .ini files of one run share: each file as it reads with no fix in it, and the links its own text states
to the others

Two files are **linked** when either one's text names the other: one references a namespace the other declares
(``namespace = X`` in the other; ``$\X\var``, ``CommandList\X\...`` or ``Resource\X\...`` in this one), or both
name one resource file (``filename =``, resolved against each file's own folder). Nothing else links them -- not
the folders they sit in, and not the game hashes they share. :class:`RemapService` fills one with every .ini file a
run reaches, ``DISABLED`` ones included, before it fixes any of them, and hands it to each file it fixes
(:attr:`IniFile.sharedState`)
    )doc")
        .def(py::init<>())
        .def("add", &AGRC::IniSharedState::add, py::arg("path"), py::doc(R"doc(
Reads the .ini file at 'path' as it is now, and files it with its links. A path already added is read again

Parameters
----------
path: :class:`str`
    The .ini file
        )doc"))
        .def("clear", &AGRC::IniSharedState::clear, py::doc("Forgets every file"))
        .def("files", &AGRC::IniSharedState::files, py::doc(R"doc(
Returns
-------
List[:class:`str`]
    The files, in the order they were added
        )doc"))
        .def("file", &AGRC::IniSharedState::file, py::arg("path"), py::return_value_policy::reference_internal, py::doc(R"doc(
The file at 'path' as it read when it was added -- its own :class:`IniFile`, never the one a fix changes

Parameters
----------
path: :class:`str`
    The .ini file

Returns
-------
Optional[:class:`IniFile`]
    The file, or ``None`` for a path not added
        )doc"))
        .def("namespaceOf", &AGRC::IniSharedState::namespaceOf, py::arg("path"), py::doc(R"doc(
Parameters
----------
path: :class:`str`
    The .ini file

Returns
-------
Optional[:class:`str`]
    The namespace 'path' declares (``namespace = X``, before its first section), or ``None``
        )doc"))
        .def("resourceFiles", &AGRC::IniSharedState::resourceFiles, py::arg("path"), py::doc(R"doc(
Parameters
----------
path: :class:`str`
    The .ini file

Returns
-------
List[:class:`str`]
    The resource files 'path' names, each resolved against its folder, in the order named, each once
        )doc"))
        .def("linked", &AGRC::IniSharedState::linked, py::arg("path"), py::doc(R"doc(
Parameters
----------
path: :class:`str`
    The .ini file

Returns
-------
List[:class:`str`]
    The other files linked to 'path' -- see this class's own description -- in the order they were added
        )doc"));
}


void initCppIniFile(pybind11::module_ &m) {
    // py::smart_holder, as IfTemplate is: a wrapper of a file the library has freed is then invalidated so it raises
    // when used (see PyObjectLifetime.h). Under the default holder pybind11 also hands a freed file's wrapper back for
    // a new file at the same address (sibling, siblingOf) and deletes the new file
    py::class_<AGRC::IniFile, py::smart_holder> iniFile(m, "IniFile", R"doc(
Class for handling .ini files
:raw-html:`<br />` :raw-html:`<br />`

.. note::
    Mod types cross this boundary as **ids**, not as :class:`ModType` objects: this
    class resolves a mod type's parse/fix/remove builders through the global registry keyed by
    ``modTypeId``, or through whatever ``overrideModTypes`` files under that id. See
    :class:`ModType`

Parameters
----------
file: Optional[:class:`str`]
    The file path to the .ini file. If ``None``, this object is backed only by 'txt' and never
    touches the disk :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

txt: :class:`str`
    The text content of the .ini file, used when 'file' is ``None`` :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``""``

gameTypeIds: Optional[Set[:class:`int`]]
    The ids of the games the .ini file's mod may belong to, or ``None`` for every game :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

filteredFromModTypeIds: Optional[Set[:class:`int`]]
    The ids of the only mod types this .ini file is allowed to be classified as :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``None``, meaning no filter

forcedFromModTypeIds: Optional[Set[:class:`int`]]
    The ids of the mod types this .ini file is classified as regardless of what its content says
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

overrideModTypes: Optional[Dict[:class:`int`, :class:`ModType`]]
    Mod types to resolve by id ahead of the global registry :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

iniClassifier: Optional[:class:`BaseIniClassifier`]
    The strategy used to classify the .ini file :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``, meaning the global default classifier

downloadMode: Optional[:class:`DownloadMode`]
    How file downloads referenced by the .ini file are handled :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``None``, meaning :attr:`DownloadMode.Normal`

fromVersion: Optional[:class:`Version`]
    The version of the mod being fixed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

toVersion: Optional[:class:`Version`]
    The version of the mod being fixed to :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

filteredToModTypeIds: Optional[Set[:class:`int`]]
    The ids of the only mod types this .ini file is allowed to be remapped onto :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``None``, meaning no filter
    )doc");

    // before IniFile's methods, so varState's signature can name it
    py::class_<AGRC::IniFile::VarState>(iniFile, "VarState", R"doc(
The state an .ini file keeps for some of its variables, as another file reading them needs it -- see
:meth:`IniFile.varState`
    )doc")
        .def_readonly("vars", &AGRC::IniFile::VarState::vars, R"doc(
Set[:class:`str`]: The variables asked for, and every variable a line assigning one of them reads -- in its value or in
an ``if`` it sits under -- to the closure. Lowercased, as :meth:`IniNamingTools.varsIn` gives them
        )doc")
        .def_readonly("undeclared", &AGRC::IniFile::VarState::undeclared, R"doc(
Set[:class:`str`]: The :attr:`vars` no ``[Constants]`` of the file declares -- 3DMigoto starts such a variable at 0
        )doc")
        .def("takeSections", [](AGRC::IniFile::VarState &self) {
            py::list result;
            for (auto &section : self.sections) {
                result.append(py::cast(std::move(section)));
            }
            self.sections.clear();
            return result;
        }, py::doc(R"doc(
Hands over the copies of the sections that hold the state, in the file's order and under their own names, each cut to
the lines that make it: a ``[Constants]`` keeps its declarations of :attr:`vars`; every other section keeps the lines
assigning one of :attr:`vars`, plus what decides when it runs -- in a ``[Key...]`` every line that assigns no other
variable (``key``, ``type``, ``back``, ``condition``, ...), elsewhere its ``hash``, ``match_...`` and ``condition``
lines. An ``if`` block left empty goes. A second call returns an empty list

Returns
-------
List[:class:`IfTemplate`]
    The copies, now the caller's
        )doc"));

    iniFile
        .def(py::init([](std::optional<std::string> file, std::string txt, std::optional<std::unordered_set<int>> gameTypeIds,
                         std::optional<std::unordered_set<int>> filteredFromModTypeIds,
                         std::optional<std::unordered_set<int>> forcedFromModTypeIds,
                         std::optional<std::unordered_map<int, AGRC::ModType>> overrideModTypes,
                         AGRC::BaseIniClassifier *iniClassifier, const py::object &downloadMode,
                         std::optional<AGRC::Version> fromVersion, std::optional<AGRC::Version> toVersion,
                         std::optional<std::unordered_set<int>> filteredToModTypeIds) {
            // 'parseData' is deliberately not a parameter: it is a
            // Dict[int, List[IniGraphGroup<std::string, std::string>]], and the IniGraphGroup bound
            // to Python is a separate pybind-layer class holding a py::dict -- not that
            // instantiation -- so there is no value a Python caller could pass here. Parse data
            // stays on the C++ side, produced by parse() and consumed by fix().
            return std::make_unique<AGRC::IniFile>(std::move(file), std::move(txt), std::move(gameTypeIds),
                                                   std::move(filteredFromModTypeIds), std::move(forcedFromModTypeIds),
                                                   std::move(overrideModTypes), iniClassifier, std::nullopt,
                                                   toDownloadMode(downloadMode), std::move(fromVersion),
                                                   std::move(toVersion), std::move(filteredToModTypeIds));
        }), py::arg("file") = py::none(), py::arg("txt") = "", py::arg("gameTypeIds") = py::none(),
            py::arg("filteredFromModTypeIds") = py::none(), py::arg("forcedFromModTypeIds") = py::none(),
            py::arg("overrideModTypes") = py::none(), py::arg("iniClassifier") = nullptr,
            py::arg("downloadMode") = py::none(), py::arg("fromVersion") = py::none(),
            py::arg("toVersion") = py::none(), py::arg("filteredToModTypeIds") = py::none(),
            // The classifier is borrowed, not owned -- keep whatever Python object was passed alive
            // for at least as long as this .ini file.
            py::keep_alive<1, 8>())

        // ================================================
        // ================== file identity ===============

        .def_property_readonly("file", &AGRC::IniFile::getFile, py::doc(R"doc(
Optional[:class:`str`]: The file path to the .ini file, or ``None`` if this object is backed only
by its text
        )doc"))

        .def_property_readonly("folder", &AGRC::IniFile::getFolder, py::doc(R"doc(
:class:`str`: The folder the .ini file resides in, or ``""`` when it has no path

.. note::
    This does not fall back to the folder the script is run from. Derived from
    :attr:`IniFile.file` rather than stored
        )doc"))

        .def_property("fileTxt", &AGRC::IniFile::getFileTxt, &AGRC::IniFile::setFileTxt, py::doc(R"doc(
:class:`str`: The text content of the .ini file :raw-html:`<br />` :raw-html:`<br />`

Setting this re-reads the text lines from the new value and marks the file as not fixed
        )doc"))

        .def_property_readonly("fileLines", &AGRC::IniFile::getFileLines, py::doc(R"doc(
List[:class:`str`]: The text lines of the .ini file, each keeping its own line ending
        )doc"))

        .def_property_readonly("fileLinesRead", &AGRC::IniFile::fileLinesRead, py::doc(R"doc(
:class:`bool`: Whether the .ini file has been read
        )doc"))

        .def_property_readonly("isModIni", &AGRC::IniFile::getIsMod, py::doc(R"doc(
:class:`bool`: Whether the .ini file belongs to a mod -- the result of :meth:`classify`
        )doc"))

        .def_property("isFixed", &AGRC::IniFile::getIsFixed, &AGRC::IniFile::setIsFixed, py::doc(R"doc(
:class:`bool`: Whether the .ini file has already been fixed
        )doc"))

        .def_property_readonly("isClassified", &AGRC::IniFile::isClassified, py::doc(R"doc(
:class:`bool`: Whether the type of mod has already been identified for the .ini file
        )doc"))

        // A Python-only convenience with no C++ counterpart any more: AGRemapCore::IniFile's
        // own getAvailableType() is gone, because an IniFile can classify as several mod types and
        // "the first one" is a guess rather than an answer. It survives here because the singular
        // shape is still what the Python-side callers want -- Mod.py, and the four Py*Context
        // implementations whose seam (IniParseContext/IniFixContext::modType) takes exactly one
        // mod type by design.
        .def_property_readonly("availableType", [](AGRC::IniFile &self) -> const AGRC::ModType* {
            const tsl::ordered_map<int, AGRC::ModType> &modTypes = self.getModTypes();
            if (modTypes.empty()) {
                return nullptr;
            }

            return &modTypes.begin()->second;
        }, py::return_value_policy::reference_internal, py::doc(R"doc(
Optional[:class:`ModType`]: The type of mod the .ini file was classified as, or ``None`` if it
was not classified as any

.. warning::
    A .ini file can classify as **more than one** mod type, and this answers with whichever comes
    first in :meth:`getModTypes`' insertion order. Use :meth:`getModTypes` whenever "all of them" is
    the right question -- which it usually is. This exists for the callers that genuinely want a
    single mod type
        )doc"))

        // ================================================
        // ==================== reading ===================

        .def("readFileLines", &AGRC::IniFile::readFileLines, py::doc(R"doc(
Reads the text lines of the .ini file off disk

Returns
-------
List[:class:`str`]
    The text lines read, each keeping its own line ending
        )doc"))

        .def("write", &AGRC::IniFile::write, py::arg("txt") = py::none(), py::doc(R"doc(
Writes text back out to the .ini file

Parameters
----------
txt: Optional[:class:`str`]
    The text to write. If ``None``, writes this object's current
    :attr:`IniFile.fileTxt` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`str`
    The text that was written
        )doc"))

        .def("disableIni", &AGRC::IniFile::disableIni, py::arg("makeCopy") = false, py::doc(R"doc(
Disables the .ini file by renaming it so the mod loader stops reading it

Parameters
----------
makeCopy: :class:`bool`
    Whether to keep a copy of the file at its original path :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``False``

Returns
-------
Optional[:class:`str`]
    The path the file was moved to, or ``None`` if there was no file to disable
        )doc"))

        // ================================================
        // ================ the fix pipeline ==============

        .def("classify", &AGRC::IniFile::classify, py::doc(R"doc(
Classifies the .ini file -- whether it belongs to a mod, which types of mod, and whether it has
already been fixed :raw-html:`<br />` :raw-html:`<br />`

The results are read back off :attr:`IniFile.isModIni`, :attr:`IniFile.availableType` and
:attr:`IniFile.isFixed`
        )doc"))

        .def("parse", [](AGRC::IniFile &self, bool flushIfTemplates) {
            // Returns None rather than the ParseData it produces: see the constructor's note on
            // why that type cannot cross into Python. The parsed resources are readable through
            // getResources()/getFileDownloads() instead, which is what the parse is run for.
            self.parse(flushIfTemplates);
        }, py::arg("flushIfTemplates") = true, py::doc(R"doc(
Parses the .ini file, building up the resources it references

.. note::
    The parsed graph groups themselves stay on the C++ side. Read the results off
    :meth:`getResources` / :meth:`getFileDownloads`

Parameters
----------
flushIfTemplates: :class:`bool`
    Whether to re-read the `sections`_ of the .ini file :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``
        )doc"))

        .def("fix", &AGRC::IniFile::fix, py::arg("keepBackup") = true, py::arg("fixOnly") = false,
             py::arg("hideOrig") = false, py::doc(R"doc(
Fixes the .ini file, running one fixer per mod type the file was classified as

Parameters
----------
keepBackup: :class:`bool`
    Whether to keep a backup copy of the original .ini file :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

fixOnly: :class:`bool`
    Whether to only fix the .ini file without removing any previous fix :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``False``

hideOrig: :class:`bool`
    Whether to comment out the `sections`_ the fix touched, so only the remapped mod displays
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

Returns
-------
Dict[:class:`str`, :class:`str`]
    The fix produced for each .ini file written, keyed by file path
        )doc"))

        // The core's 4th parameter ('removedResources', an out-collector of unique_ptr-owned
        // resources) is deliberately not exposed: it hands out ownership of C++-side objects, which
        // is what RemapService consumes it for. A Python caller gets the file's new content, as
        // before.
        .def("removeFix", [](AGRC::IniFile &self, bool parse, bool writeBack, bool readAllIni,
                             bool keepBackups) {
            return self.removeFix(parse, writeBack, readAllIni, keepBackups);
        }, py::arg("parse") = false, py::arg("writeBack") = true,
             py::arg("readAllIni") = false, py::arg("keepBackups") = true, py::doc(R"doc(
Removes a previous fix from the .ini file

Parameters
----------
parse: :class:`bool`
    Whether to parse the .ini file first :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

writeBack: :class:`bool`
    Whether to write the result back out to disk :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

readAllIni: :class:`bool`
    Whether the caller is removing the fix from every .ini file it encountered rather than only the
    ones it could recognize -- :attr:`RemapService.readAllInis` / the script's ``--all`` flag
    :raw-html:`<br />` :raw-html:`<br />`

    A .ini file that belongs to a mod but was not attributed to any type of mod is swept by a
    :class:`GlobalRemapIniRemover` when this is set, and by the ordinary remover when it is not. It does
    not decide *whether* the fix is removed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

Returns
-------
:class:`str`
    The text of the .ini file with the fix removed
        )doc"))

        // ================================================
        // ==================== sections ==================

        .def("resourceNamed", &AGRC::IniFile::resourceNamed, py::arg("value"), py::doc(R"doc(
The resource `section`_ a binding's value names (``Resource...`` or ``ref Resource...``), under the name the file declares
it by -- found without regard to case, as 3DMigoto reads a section name -- or empty when the file declares no such
`section`_

Parameters
----------
value: :class:`str`
    The value of the binding

Returns
-------
:class:`str`
    The `section`_'s name, as declared
        )doc"))
        .def("getSectionNames", &AGRC::IniFile::getSectionNames, py::doc(R"doc(
Retrieves the names of all the `sections`_ in the .ini file, in the order they are declared

Returns
-------
List[:class:`str`]
    The names of the `sections`_
        )doc"))

        .def("copyGraph", [](AGRC::IniFile& self, const std::string& root, const std::string& resourceSuffix) {
            AGRC::IniFile::GraphCopy copy = self.copyGraph(root, resourceSuffix);
            py::list sections;
            for (auto& [name, section] : copy.sections) {
                sections.append(py::make_tuple(name, py::cast(std::move(section))));
            }
            return py::make_tuple(sections, py::cast(copy.resources));
        }, py::arg("root"), py::arg("resourceSuffix") = "RemapRef", py::doc(R"doc(
A copy of the call graph from the `section`_ 'root' (:meth:`sectionGraph`), to paste into another .ini file

The copies are deep: editing them never touches this file. Each value naming one of this file's resources
(``ResourceX``, ``ref ResourceX``, or a field of a list of them) is renamed to the resource's name followed by
'resourceSuffix', and each such resource comes back under that name with every `KVP`_ it has here -- another file
cannot name this one's resources, so it declares them again as its own. With ``RemapRef`` (the default) as the suffix,
an undo leaves the files they name alone. A 'root' the file does not have gives an empty copy

Parameters
----------
root: :class:`str`
    The `section`_ to start from

resourceSuffix: :class:`str`
    What each copied resource's name is followed by :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``"RemapRef"``

Returns
-------
Tuple[List[Tuple[:class:`str`, :class:`IfTemplate`]], List[Tuple[:class:`str`, List[Tuple[:class:`str`, :class:`str`]]]]]
    Every `section`_ of the graph, deep-copied, with its name, in this file's order; and each resource of this file the
    copies name, under its new name and with all its `KVPs`_, by name
        )doc"))

        .def("resourceKVPs", &AGRC::IniFile::resourceKVPs, py::arg("binding"), py::arg("elsewhere") = AGRC::IniFile::Resources{},
            py::doc(R"doc(
The `KVPs`_ of the resource a binding names (``ResourceX``, ``ref ResourceX``) -- every key of its `section`_ here, found
as 3DMigoto finds it, without regard to case (:meth:`resourceNamed`); else of the resource of that name in 'elsewhere',
eg. the game files a parser referenced for the fix to declare, or the resources an adoption copied in. ``None`` when
neither has it

Parameters
----------
binding: :class:`str`
    The value of the binding

elsewhere: List[Tuple[:class:`str`, List[Tuple[:class:`str`, :class:`str`]]]]
    Resources declared somewhere other than this file's text :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``[]``

Returns
-------
Optional[List[Tuple[:class:`str`, :class:`str`]]]
    The resource's `KVPs`_, eg. its ``filename`` and ``format``
        )doc"))

        .def("resourcePath", &AGRC::IniFile::resourcePath, py::arg("binding"), py::arg("elsewhere") = AGRC::IniFile::Resources{},
            py::doc(R"doc(
The file the resource a binding names reads (its ``filename``), as an absolute path from this file's folder -- the
resource found as :meth:`resourceKVPs` finds it. ``None`` for no binding, ``null``, a resource neither here nor in
'elsewhere', or one with no ``filename``. Whether the file is on disk is not asked

Parameters
----------
binding: :class:`str`
    The value of the binding, eg. ``ResourceBodyIB`` or ``ref ResourceBodyIB``

elsewhere: List[Tuple[:class:`str`, List[Tuple[:class:`str`, :class:`str`]]]]
    Resources declared somewhere other than this file's text :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``[]``

Returns
-------
Optional[:class:`str`]
    The file's absolute path
        )doc"))

        .def("adoptions", [](AGRC::IniFile& self, const std::vector<AGRC::IniFile::Identity>& identities, py::function bindsBuffers) {
            AGRC::IniFile::BindsBuffers binds = [bindsBuffers](AGRC::IniFile& ini) {
                return py::cast<bool>(bindsBuffers(py::cast(&ini, py::return_value_policy::reference)));
            };
            py::list result;
            for (AGRC::IniFile::Adoption& adoption : self.adoptions(identities, binds)) {
                py::list sections;
                for (auto& [name, section] : adoption.copy->sections) {
                    sections.append(py::make_tuple(name, py::cast(std::move(section))));
                }
                const std::optional<std::string> source = adoption.source == nullptr ? std::nullopt : adoption.source->getFile();
                result.append(py::make_tuple(adoption.identity, py::make_tuple(sections, py::cast(adoption.copy->resources)),
                                             source.has_value() ? py::object(py::str(*source)) : py::object(py::none())));
            }
            return result;
        }, py::arg("identities"), py::arg("bindsBuffers"), py::doc(R"doc(
The objects this file ADOPTS from its linked files (:meth:`linkedInis`) -- for a mod whose objects are split across .ini
files

When 'bindsBuffers' says this file draws the buffers itself, each identity that no `section`_ here carries and a linked
file that does NOT draw the buffers carries is adopted: that `section`_ with every one it reaches, copied (:meth:`copyGraph`). A `section`_ is
matched when each of the identity's keys has the given value (first value, stripped, compared without regard to case). A
graph is not adopted when one of its `sections`_ is named here too, nor when another adoption already took one of them.
An empty identity matches nothing

Parameters
----------
identities: List[List[Tuple[:class:`str`, :class:`str`]]]
    What a `section`_ of each object carries, eg. ``[("hash", "5d42c20a"), ("match_first_index", "53529")]``

bindsBuffers: Callable[[:class:`IniFile`], :class:`bool`]
    Whether a file draws the buffers itself

Returns
-------
List[Tuple[:class:`int`, Tuple[List[Tuple[:class:`str`, :class:`IfTemplate`]], List[Tuple[:class:`str`, List[Tuple[:class:`str`, :class:`str`]]]]], Optional[:class:`str`]]]
    Each adopted object: the index of its identity, its copied graph in :meth:`copyGraph`'s shape, and the path of the
    linked file it is adopted from
        )doc"))

        .def("givenAway", [](AGRC::IniFile& self, const std::vector<AGRC::IniFile::Identity>& identities, py::function bindsBuffers) {
            AGRC::IniFile::BindsBuffers binds = [bindsBuffers](AGRC::IniFile& ini) {
                return py::cast<bool>(bindsBuffers(py::cast(&ini, py::return_value_policy::reference)));
            };
            return self.givenAway(identities, binds);
        }, py::arg("identities"), py::arg("bindsBuffers"), py::doc(R"doc(
The reverse of :meth:`adoptions`: which of 'identities' a linked file's :meth:`adoptions` takes from this file -- the
objects this file then leaves alone

Parameters
----------
identities: List[List[Tuple[:class:`str`, :class:`str`]]]
    What a `section`_ of each object carries

bindsBuffers: Callable[[:class:`IniFile`], :class:`bool`]
    Whether a file draws the buffers itself

Returns
-------
List[:class:`int`]
    The indices into 'identities' of the objects given away
        )doc"))

        .def("addSection", [](AGRC::IniFile& self, const std::string& name, AGRC::IfTemplate<std::string, std::string>& section) {
            return self.addSection(name, std::make_unique<AGRC::IfTemplate<std::string, std::string>>(std::move(section)));
        }, py::arg("name"), py::arg("section"), py::return_value_policy::reference_internal, py::doc(R"doc(
Adds a `section`_, replacing any already stored under 'name'. A new name is appended to the declaration order

.. caution::
    The `section`_ given is moved into this file and left empty: use the returned one

Parameters
----------
name: :class:`str`
    The name to store it under

section: :class:`IfTemplate`
    The `section`_ to add

Returns
-------
:class:`IfTemplate`
    The added `section`_
        )doc"))

        .def("sectionGraph", [](AGRC::IniFile& self, const std::string& root) {
            return std::make_unique<PyIniSectionGraph>(self.sectionGraph(root));
        }, py::arg("root"), py::keep_alive<0, 1>(), py::doc(R"doc(
The call graph from the `section`_ 'root': it and every `section`_ it reaches through ``run =``, over this file's
own `sections`_ (not copied, so the graph keeps this file alive) and in this file's :class:`Z3Context`, so every
condition the graph reports combines with this file's others. A 'root' the file does not have gives an empty graph

What a value of a `section`_ is under each branch of a merged mod is a walk of this graph: :meth:`GraphCollect.rowsOf`

Parameters
----------
root: :class:`str`
    The `section`_ to start from

Returns
-------
:class:`IniSectionGraph`
    The graph
        )doc"))
        .def("getSection", &AGRC::IniFile::getSection, py::arg("name"),
             py::return_value_policy::reference_internal, py::doc(R"doc(
Retrieves a `section`_ of the .ini file by name

Parameters
----------
name: :class:`str`
    The name of the `section`_

Returns
-------
Optional[:class:`IfTemplate`]
    The `section`_, or ``None`` if no `section`_ goes by that name
        )doc"))

        .def("removeSection", &AGRC::IniFile::removeSection, py::arg("name"), py::doc(R"doc(
Removes a `section`_ from the .ini file, keeping the declaration order of the rest

Parameters
----------
name: :class:`str`
    The name of the `section`_ to remove
        )doc"))

        // ================================================
        // ==================== resources =================

        // --- the surface a drop-in for the pure-Python IniFile needs -------------------------
        // The pure-Python original calls this one 'version'; core splits it in two, since a fix
        // reads from one game version and writes to another.
        // Properties rather than def_readwrite so these accept the same
        // Union[str, int, float, Version] every other version argument in this API does --
        // Version itself exposes no constructor, so a plain readwrite would be unsettable
        // from Python.
        .def_property("fromVersion",
                      [](const AGRC::IniFile &self) { return self.fromVersion; },
                      [](AGRC::IniFile &self, const py::object &v) { self.fromVersion = parseVersionArg(v); },
    py::doc(R"doc(Optional[:class:`Version`]: The game version the .ini file originates from

Accepts a :class:`str`, :class:`int`, :class:`float` or :class:`Version` when set)doc"))

        .def_property("toVersion",
                      [](const AGRC::IniFile &self) { return self.toVersion; },
                      [](AGRC::IniFile &self, const py::object &v) { self.toVersion = parseVersionArg(v); },
    py::doc(R"doc(Optional[:class:`Version`]: The game version to fix the .ini file to

Accepts a :class:`str`, :class:`int`, :class:`float` or :class:`Version` when set)doc"))

        .def_readwrite("sharedState", &AGRC::IniFile::sharedState,
    py::doc(R"doc(Optional[:class:`IniSharedState`]: The .ini files this one is fixed among, as they read with no fix in them

:class:`RemapService` sets it to the state of its run before it fixes this file; the parsers and fixers read another
file only through it (:meth:`linkedInis`). ``None`` (the default) means none)doc"))

        .def_readwrite("logger", &AGRC::IniFile::logger,
    py::doc(R"doc(Optional[:class:`BaseLogger`]: Where this .ini file reports progress and problems

``None`` (the default) means nowhere -- messages are dropped rather than buffered. Set rather than
passed: a .ini file is routinely built before the caller has decided where its output should go)doc"))

        .def_property_readonly("z3Ctx", &AGRC::IniFile::getZ3Ctx, py::return_value_policy::reference_internal,
    py::doc(R"doc(:class:`Z3Context`: The one `Z3`_ context this .ini file owns, which every condition its `sections`_ give
(:attr:`GraphCollect.Row.condition` ...) is built in -- so :meth:`Z3Predicate.trueValue` / :meth:`Z3Predicate.falseValue`
of it combine with them. The same object for the file's lifetime: :meth:`clear` replaces its contents, which every
predicate built before then does not survive)doc"))

        .def_property("downloadMode",
                      [](const AGRC::IniFile &self) { return enumMember(self.downloadMode); },
                      [](AGRC::IniFile &self, const py::object &mode) { self.downloadMode = toDownloadMode(mode); },
    py::doc(R"doc(:class:`DownloadMode`: How the .ini file's referenced downloads are handled

Accepts a :class:`DownloadMode`, or its name (``"normal"``, ``"disabled"``, ``"always"``), when set)doc"))

        // tsl::ordered_set has no built-in pybind11 type_caster (same story as tsl::ordered_map --
        // see PyIniClassifyStats.cpp) so it crosses by hand. A Python list rather than a set on the
        // way out: this container is ORDERED, and handing back a Python set would throw that order
        // away at the boundary. Any Python iterable is accepted on the way in.
        .def_property("defaultModTypeIds",
            [](const AGRC::IniFile &self) {
                py::list result;
                for (int modTypeId : self.defaultModTypeIds) {
                    result.append(py::int_(modTypeId));
                }
                return result;
            },
            [](AGRC::IniFile &self, const py::object &value) {
                tsl::ordered_set<int> result;
                for (const py::handle &item : value) {
                    result.insert(item.cast<int>());
                }
                self.defaultModTypeIds = std::move(result);
            },
    py::doc(R"doc(List[:class:`int`]: The :class:`ModTypeId` values to fall back on when the classifier recognises nothing

In play in exactly one situation: :meth:`classify` ran the classifier and it recognised **no** mod
type at all, in which case :meth:`getModTypes` is built from these ids instead. Deliberately not in
play when ``forcedFromModTypeIds`` was given (the classifier is never consulted for mod types there),
nor when the classifier *did* recognise a mod type that ``filteredFromModTypeIds`` then rejected
(that would quietly undo the caller's own filter)

Also stops :meth:`classify` forcing :attr:`isModIni` false when a mod-type filter was given and
nothing survived it

Reads back as a **list**, not a set, because the order is meaningful -- it is the order the fallback
mod types land in :meth:`getModTypes`, which :meth:`fix` walks. Accepts any iterable when set)doc"))

        .def_readwrite("filteredToModTypeIds", &AGRC::IniFile::filteredToModTypeIds,
    py::doc(R"doc(Optional[Set[:class:`int`]]: Only fix to these mod types, by :class:`ModTypeId` value

``None`` means no filter -- an **empty set** is deliberately different, and selects nothing)doc"))

        .def("setFileTxt", &AGRC::IniFile::setFileTxt, py::arg("txt"), py::doc(R"doc(
Replaces the .ini file's text content, without touching the file on disk

Parameters
----------
txt: :class:`str`
    The new text content
        )doc"))

        .def("sibling", [](const AGRC::IniFile &self, const std::string &file, std::optional<std::unordered_set<int>> forcedFromModTypeIds) {
            return self.sibling(file, std::move(forcedFromModTypeIds));
        }, py::arg("file"), py::arg("forcedFromModTypeIds") = py::none(), py::doc(R"doc(
Another .ini file of the same mod, read the way this one is, and classified

The new file takes this one's :meth:`getModTypes` as its mod types to choose from, and its :attr:`downloadMode`,
:attr:`fromVersion` and :attr:`toVersion`. A mod's files are one mod: a file beside the one being fixed that binds
textures on the same draws, or a recolour in its own .ini, is read as the same character's

Parameters
----------
file: :class:`str`
    The path to the other .ini file

forcedFromModTypeIds: Optional[Set[:class:`int`]]
    The ids of the mod types the new file is forced to be classified as, or ``None`` to classify it among this
    file's mod types :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`IniFile`
    The new file
        )doc"))
        .def("siblingOf", [](const AGRC::IniFile &self, const AGRC::IniFile &other, std::optional<std::unordered_set<int>> forcedFromModTypeIds) {
            return self.sibling(other, std::move(forcedFromModTypeIds));
        }, py::arg("other"), py::arg("forcedFromModTypeIds") = py::none(), py::doc(R"doc(
Another .ini file of the same mod, read the way this one is, and classified, from its text in 'other' rather than
from the disk -- see :meth:`sibling`. For a file of :attr:`sharedState`: the disk may hold that file with a fix
written into it by now

Parameters
----------
other: :class:`IniFile`
    The other .ini file, read

forcedFromModTypeIds: Optional[Set[:class:`int`]]
    The ids of the mod types the new file is forced to be classified as, or ``None`` to classify it among this
    file's mod types :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
:class:`IniFile`
    The new file
        )doc"))
        .def("linkedInis", &AGRC::IniFile::linkedInis, py::return_value_policy::reference_internal, py::doc(R"doc(
The files of :attr:`sharedState` linked to this one by what their text names -- see :meth:`IniSharedState.linked`
-- each as it reads with no fix in it. Empty with no :attr:`sharedState` or no path

Returns
-------
List[:class:`IniFile`]
    The files
        )doc"))
        .def("variableBounds", [](AGRC::IniFile& self) { return self.variableBounds(); }, py::doc(R"doc(
The values this file's variables can take, as one condition in :attr:`z3Ctx` -- what tells a check that an ``if`` chain
covering every value a key cycles through leaves no state for an ``else``. Built from the file's own lines on the first
ask; :meth:`clear` drops it

Every value written to a variable of this file counts, whatever ``if`` it sits under (a superset of the values it takes,
which is still sound):

* a ``[Constants]`` declaration, ``global [persist] $x = v`` (a declaration with no value, and a variable no
  ``[Constants]`` declares, start at ``0``, 3DMigoto's default);
* a ``[Key...]`` cycle, ``$x = a, b, c``;
* any other assignment of a literal integer.

An empty entry writes nothing: a cycle's blank step (``$x = 0, 1,``) leaves the variable as it is, and a line with no
value (``$x`` alone, or ``$x =``) is one 3DMigoto ignores.

Each variable is :meth:`Z3Predicate.valuesOf` its values (runs of three or more as a range, the rest as equalities), for
every spelling the file writes it in (`Z3`_ names are case-sensitive, 3DMigoto's are not), and the result is the AND
over them. A variable gets NO constraint when any line assigns it something other than a literal integer
(``$x = $x + 1``, ``$x = $y``, ``1.5``); a variable of another namespace (``$\\ns\\x``) is never one of this file's.
Not a background assumption of :attr:`z3Ctx`: a check that wants it ANDs it in

Returns
-------
Optional[:class:`Z3Predicate`]
    The condition, or ``None`` when no variable is constrained
        )doc"))

        .def("varState", &AGRC::IniFile::varState, py::arg("vars"), py::doc(R"doc(
The state this file keeps for 'vars': where they are declared and every section that assigns them -- ``[Present]``,
a key, a trigger on a hash -- with the variables those lines read in turn. A file with no ``namespace =`` names its
variables after its path, so another file reads them only through a copy of this state, renamed
(:class:`GraphVarRename`).

Never a section that draws (one with ``match_first_index``) nor a ``[Resource...]``. Only the sections that keep a
line are copied

Parameters
----------
vars: Set[:class:`str`]
    The variables, as :meth:`IniNamingTools.varsIn` gives them

Returns
-------
:class:`IniFile.VarState`
    The state
        )doc"))
        .def("getNamespace", &AGRC::IniFile::getNamespace, py::doc(R"doc(
Returns
-------
Optional[:class:`str`]
    The namespace this file declares -- a ``namespace = X`` line before its first section, as 3DMigoto reads it
    -- or ``None``
        )doc"))
        .def_static("loadedInis", [](const std::string &folder, const std::string &exclude) {
            return AGRC::IniFile::loadedInis(AGRC::FileService::strToPath(folder),
                                             exclude.empty() ? std::filesystem::path() : AGRC::FileService::strToPath(exclude));
        }, py::arg("folder"), py::arg("exclude") = "", py::doc(R"doc(
The .ini files directly in 'folder' that the game loads: not one a modder turned off
(:meth:`IniNamingTools.isDisabled`), and not a copy a fix generated (:meth:`IniNamingTools.isRemapCopyFile`)

Parameters
----------
folder: :class:`str`
    The folder

exclude: :class:`str`
    A file to leave out, eg. the .ini file being read :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``, none

Returns
-------
List[:class:`str`]
    Their full paths, sorted
        )doc"))
        .def("getModTypes", [](AGRC::IniFile &self) {
            py::dict result;
            for (const auto &entry : self.getModTypes()) {
                result[py::cast(entry.first)] = py::cast(self.getModTypes().at(entry.first));
            }
            return result;
        }, py::doc(R"doc(
Retrieves the mod types the .ini file was classified as, keyed by :class:`ModTypeId` value

Returns
-------
Dict[:class:`int`, :class:`ModType`]
    The mod types, in the order they were classified
        )doc"))

        .def("getIfTemplates", [](py::object selfObj, bool flush) {
            auto &self = selfObj.cast<AGRC::IniFile &>();
            py::dict result;
            for (const auto &entry : self.getIfTemplates(flush)) {
                // The sections are owned by this IniFile (unique_ptrs in its own map), so every
                // wrapper handed out has to keep the *Python* IniFile alive for as long as it
                // lives -- reference_internal with 'selfObj' as the parent does exactly that. A
                // plain 'reference' cast here (the previous code) left a dangling section the
                // moment the IniFile was collected while a section, or an IniSectionGraph built
                // over these sections, was still around. Note the return_value_policy on the
                // .def itself can't do this job: it is ignored for a py::dict return value.
                result[py::cast(entry.first)] = py::cast(entry.second.get(),
                                                         py::return_value_policy::reference_internal,
                                                         selfObj);
            }
            return result;
        }, py::arg("flush") = false, py::doc(R"doc(
Retrieves every parsed `section`_ of the .ini file, keyed by section name

.. danger::
    The returned sections are owned by this .ini file. :meth:`clear` destroys them

Parameters
----------
flush: :class:`bool`
    Whether to re-read the sections rather than reuse what was already parsed :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

Returns
-------
Dict[:class:`str`, :class:`IfTemplate`]
    The sections, in the order they appear in the file
        )doc"))

        .def("getResources", [](AGRC::IniFile &self) {
            return borrowAll(self.getResources());
        }, py::return_value_policy::reference_internal, py::doc(R"doc(
Retrieves every resource the .ini file references

.. danger::
    The returned resources are owned by this .ini file. :meth:`clear` and :meth:`clearModels`
    destroy them

Returns
-------
List[:class:`IniResource`]
    The resources
        )doc"))

        .def("getGroupedResources", [](AGRC::IniFile &self) {
            // Element by element rather than through borrowAll, and dynamic_cast rather than a
            // plain pointer: AGRC::IniGroupedResource is NOT a registered pybind11 type (the
            // name 'IniGroupedResource' belongs to PyIniGroupedResource), so handing one over
            // as itself would fail at runtime with an unregistered-type error.
            //
            // A group that is not a PyIniGroupedResource is therefore skipped. Nothing builds
            // one today -- the only GroupedResBuilder there is is the pybind11 one -- but if a
            // C++ caller ever does, this listing will be short rather than wrong.
            py::list result;
            for (const std::shared_ptr<AGRC::IniGroupedResource> &group : self.getGroupedResources()) {
                auto *pyGroup = dynamic_cast<PyIniGroupedResource*>(group.get());
                if (pyGroup != nullptr) {
                    result.append(py::cast(pyGroup, py::return_value_policy::reference));
                }
            }

            return result;
        }, py::return_value_policy::reference_internal, py::doc(R"doc(
Retrieves every grouped resource the .ini file references

.. note::
    A group built by a plain C++ caller is **not** listed -- only the Python-facing
    :class:`IniGroupedResource` can cross this boundary. Nothing builds one today

.. danger::
    Same ownership caveat as :meth:`getResources`

Returns
-------
List[:class:`IniGroupedResource`]
    The grouped resources
        )doc"))

        .def("getFileDownloads", [](AGRC::IniFile &self) {
            return borrowAll(self.getFileDownloads());
        }, py::return_value_policy::reference_internal, py::doc(R"doc(
Retrieves every file download the .ini file references

.. danger::
    Same ownership caveat as :meth:`getResources`

Returns
-------
List[:class:`IniResource`]
    The file downloads
        )doc"))

        .def("getReferencedFolders", &AGRC::IniFile::getReferencedFolders, py::doc(R"doc(
Retrieves all the folders referenced by the .ini file, in the order first seen

The parent folder of each resource's source path, across both :meth:`getResources` and
:meth:`getFileDownloads`, plus the parent folder of the fixed path of every one of those that is
an :class:`IniFixResource`

.. note::
    The fixed paths are included, not only each resource's *source* side, because the fix **writes**
    files to a fixed path, so a folder walk built on this method has to be able to reach that
    folder even when no source path points into it

Returns
-------
List[:class:`str`]
    The absolute paths to all the folders
        )doc"))

        // ================================================
        // ==================== clearing ==================

        .def("clearModels", &AGRC::IniFile::clearModels, py::doc(R"doc(
Clears every resource model built for the .ini file, without clearing the text read in from it

.. note::
    To clear the read text instead, see :meth:`clearRead`
        )doc"))

        .def("clearRead", &AGRC::IniFile::clearRead, py::arg("eraseSourceTxt") = false, py::doc(R"doc(
Clears the text data read in from the .ini file, and everything parsed from it: the parsed `sections`_, the
parsers and fixers built over them, and the last parse's data

The next :meth:`getIfTemplates`, :meth:`parse` or :meth:`fix` reads the file again. A removal calls this after it
writes the file back, so a fix in the same run works from the file without the fix it removed

Parameters
----------
eraseSourceTxt: :class:`bool`
    Whether to also erase the text this object was constructed with, when
    :attr:`IniFile.file` is ``None`` and that text is its only data source :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``False``
        )doc"))

        .def("clear", &AGRC::IniFile::clear, py::arg("eraseSourceTxt") = false, py::doc(R"doc(
Clears all the saved data for the .ini file -- everything :meth:`clearRead` and
:meth:`clearModels` clear, plus the classification results and parsed `sections`_

Parameters
----------
eraseSourceTxt: :class:`bool`
    See :meth:`clearRead` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``
        )doc"))

        // ================================================
        // ================ line predicates ===============

        .def_static("isSectionHeaderLine", &AGRC::IniFile::isSectionHeaderLine, py::arg("line"), py::doc(R"doc(
Determines whether a line of text declares a `section`_

Parameters
----------
line: :class:`str`
    The line to check

Returns
-------
:class:`bool`
    Whether the line declares a `section`_
        )doc"))

        .def_static("getSectionNameFromLine", &AGRC::IniFile::getSectionNameFromLine, py::arg("line"), py::doc(R"doc(
Retrieves the name of the `section`_ a line declares

Parameters
----------
line: :class:`str`
    The line to read the name out of

Returns
-------
:class:`str`
    The name of the `section`_
        )doc"))

        .def_static("mergesRepeatedSection", &AGRC::IniFile::mergesRepeatedSection, py::arg("name"), py::doc(R"doc(
Whether a `section`_ named 'name' declared again in the same .ini file is MERGED into its first declaration,
rather than ignored

This is 3DMigoto's rule for a file it includes (every mod's .ini, each under a namespace of its own): a
`section`_ whose name starts with one of 3DMigoto's section prefixes (``ShaderOverride``, ``ShaderRegex``,
``TextureOverride``, ``CustomShader``, ``CommandList``, ``BuiltInCustomShader``, ``BuiltInCommandList``,
``Resource``, ``Key``, ``Preset``, ``Include``) is namespaced, and a repeat of it is rejected -- the first
declaration is the one that runs. Any other name (``[Constants]``, ``[Present]``, ...) cannot be
namespaced, and a repeat's lines are appended to the first's. Names are compared without regard to case

Parameters
----------
name: :class:`str`
    The `section`_'s name

Returns
-------
:class:`bool`
    Whether its repeats are merged
        )doc"));
}
