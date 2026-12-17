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

#include "PyMigotoFixer.h"

#include <string>
#include <utility>

#include <pybind11/stl.h>

#include "AGRemapCore/constants/FileSuffixes.h"
#include "AGRemapCore/data/IniFixData/GIMIFixer.h"
#include "AGRemapCore/data/IniFixData/WWMIFixer.h"
#include "AGRemapCore/model/strategies/ModType.h"
#include "AGRemapCore/data/IniFixData/TemplateFixer.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"

#include "graphGroupEdits/resEdits/PyResEdit.h"  // reuses pyCoreModule()
#include "PyEditScope.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseData.h"
#include "AGRemapCore/model/strategies/iniParsers/IParseResult.h"
#include "../PyStrategyFactory.h"  // resolveStrategyModType
#include "../../PyIniGraphGroup.h"
#include "../../PyIniSectionGraph.h"
#include "../../iftemplate/PyIfTemplate.h"


namespace {

using ModObj = PyMigotoFixer::ModObj;


// The FixRaidenBoss2 package itself, captured lazily off the bound core module's own __name__ (so
// it resolves whether the package was imported as 'FixRaidenBoss2' or as the Unit Tester's
// 'src.py.FixRaidenBoss2'). Never released, for the same interpreter-shutdown reason PyResEdit's
// own cached objects aren't -- see its comment.
py::module_ pyPackageModule() {
    static py::module_ *slot = nullptr;
    if (slot == nullptr) {
        std::string name = py::str(pyCoreModule().attr("__name__")).cast<std::string>();
        const std::string suffix = ".core";
        if (name.size() >= suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0) {
            name = name.substr(0, name.size() - suffix.size());
        }

        slot = new py::module_(py::module_::import(name.c_str()));
    }

    return *slot;
}




std::string iniFileEncoding() {
    static std::string *slot = nullptr;
    if (slot == nullptr) {
        slot = new std::string(py::str(pyPackageModule().attr("FileEncodings").attr("UTF8").attr("value")).cast<std::string>());
    }

    return *slot;
}


// The .ini-domain customization points every Python-facing fixer uses. Rendering a section goes
// back through genuine Python attribute lookup on IfTemplate.toStr -- the same shape
// PyIniSectionGraph's own 'toStr' binding uses, and for the same reason: neither IfTemplate nor
// IfContentPart has a core toStr to call.
PyMigotoFixerCore::FixerConfig makeFixerConfig() {
    PyMigotoFixerCore::FixerConfig result{};
    result.sectionToStr = [](PyIfTemplate &section, const std::string &linePrefix, bool autoindent) {
        py::object sectionObj = py::cast(&section, py::return_value_policy::reference);
        return sectionObj.attr("toStr")(py::arg("linePrefix") = linePrefix,
                                         py::arg("autoindent") = autoindent).cast<std::string>();
    };
    return result;
}

}


// ---------------------------------------------------------------------------------------
// PyIniFixContext
// ---------------------------------------------------------------------------------------

PyIniFixContext::PyIniFixContext(py::object ini, std::optional<int> modTypeId):
    ini(std::move(ini)), modTypeId(modTypeId) {
    syncCoreCtx();
}


void PyIniFixContext::syncCoreCtx() {
    // py::isinstance rather than a try/cast, so a Python object that merely quacks like an IniFile
    // still takes the Python path -- same rule as PyIniParseContext's constructor.
    AGRC::IniFile *coreIni = nullptr;
    if (!ini.is_none() && py::isinstance<AGRC::IniFile>(ini)) {
        coreIni = ini.cast<AGRC::IniFile*>();
    }

    if (coreIni == nullptr) {
        coreCtx.reset();
        return;
    }

    // Replaced only when the .ini file itself changed: IniFileFixContext owns storage behind what
    // it hands out, and refresh() runs at the start of every operation, so rebuilding it
    // unconditionally would throw that away mid-fix.
    // The parser's own fallback, for a fixer whose parser was built without a mod type id -- see
    // effectiveStrategyModTypeId.
    std::optional<int> effectiveId = effectiveStrategyModTypeId(ini, modTypeId);
    if (coreCtx == nullptr || coreCtx->getIniFile() != coreIni) {
        coreCtx = std::make_unique<AGRC::IniFileFixContext>(coreIni, effectiveId);
    } else {
        coreCtx->setModTypeId(effectiveId);
    }
}


bool PyIniFixContext::hasIni() const {
    return !ini.is_none();
}


std::optional<std::string> PyIniFixContext::modTypeName() const {
    if (coreCtx != nullptr) {
        return coreCtx->modTypeName();
    }

    py::object type = modType();

    if (type.is_none()) {
        return std::nullopt;
    }

    // Deliberately not guarded: every ModType has a name, and one that doesn't is a programming
    // error worth surfacing rather than quietly boilerplating the fix as unclassified.
    return py::str(type.attr("name")).cast<std::string>();
}


py::object PyIniFixContext::modType() const {
    if (!hasIni()) {
        return py::none();
    }

    // NOT ini.availableType: a .ini file can classify as several mod types, and this fixer was
    // built for exactly one of them. See resolveStrategyModType.
    return resolveStrategyModType(ini, modTypeId);
}


std::vector<std::string> PyIniFixContext::modsToFix() const {
    if (coreCtx != nullptr) {
        return coreCtx->modsToFix();
    }

    std::vector<std::string> result;

    py::object type = modType();
    if (type.is_none()) {
        return result;
    }

    for (auto item : type.attr("getModsToFix")()) {
        result.push_back(py::str(item).cast<std::string>());
    }

    return result;
}


std::optional<std::string> PyIniFixContext::fixedFilePath(std::size_t groupInd) const {
    if (coreCtx != nullptr) {
        return coreCtx->fixedFilePath(groupInd);
    }

    if (!hasIni()) {
        return std::nullopt;
    }

    py::object filePath = ini.attr("filePath");
    if (filePath.is_none()) {
        return std::nullopt;
    }

    if (groupInd == 0) {
        return py::str(filePath.attr("path")).cast<std::string>();
    }

    // A copy, so renaming this group's destination can't disturb the .ini file's own FilePath --
    // the pure-Python original deep-copies once up front and mutates that copy as it walks.
    py::object copied = py::module_::import("copy").attr("deepcopy")(filePath);
    std::string baseName = py::str(filePath.attr("baseName")).cast<std::string>();
    copied.attr("baseName") = py::str(baseName + AGRC::FileSuffixes::RemapFixCopy + std::to_string(groupInd));

    return py::str(copied.attr("path")).cast<std::string>();
}


bool PyIniFixContext::fixedFileExists() const {
    if (coreCtx != nullptr) {
        return coreCtx->fixedFileExists();
    }

    if (!hasIni()) {
        return false;
    }

    py::object filePath = ini.attr("filePath");
    if (filePath.is_none()) {
        return false;
    }

    // Python's own os.path.exists, not std::filesystem -- see this class's own note on the test
    // harness's mocks.
    return py::module_::import("os").attr("path").attr("exists")(filePath.attr("path")).cast<bool>();
}


std::string PyIniFixContext::fileTxt() const {
    if (coreCtx != nullptr) {
        return coreCtx->fileTxt();
    }

    if (!hasIni()) {
        return "";
    }

    return py::str(ini.attr("fileTxt")).cast<std::string>();
}


void PyIniFixContext::setFileTxt(std::string txt) {
    if (coreCtx != nullptr) {
        coreCtx->setFileTxt(std::move(txt));
        return;
    }

    if (!hasIni()) {
        return;
    }

    ini.attr("fileTxt") = py::str(txt);
}


void PyIniFixContext::disableIni() {
    if (coreCtx != nullptr) {
        coreCtx->disableIni();
        return;
    }

    if (hasIni()) {
        ini.attr("disIni")();
    }
}


void PyIniFixContext::log(const std::string &message) {
    if (coreCtx != nullptr) {
        coreCtx->log(message);
        return;
    }

    if (hasIni()) {
        ini.attr("print")(py::str("log"), py::str(message));
    }
}


void PyIniFixContext::writeFixedFile(const std::string &path, const std::string &content) {
    // A core IniFile writes as the core does: binary, in the source .ini's own line ending. Python's
    // text-mode open turns every "\n" into the platform's ending, so on Windows a Python fixer wrote an
    // LF mod back as CRLF where the same fix in C++ kept it LF.
    if (coreCtx != nullptr) {
        coreCtx->writeFixedFile(path, content);
        return;
    }

    // Through builtins.open (resolved at call time) and its context-manager protocol, matching the
    // original's own 'with open(...) as f' -- the test harness patches exactly this.
    py::object file = py::module_::import("builtins").attr("open")(py::str(path), py::str("w"),
                                                                    py::arg("encoding") = iniFileEncoding());
    py::object entered = file.attr("__enter__")();
    entered.attr("write")(py::str(content));
    file.attr("__exit__")(py::none(), py::none(), py::none());
}


void PyIniFixContext::setIsFixed(bool isFixed) {
    if (coreCtx != nullptr) {
        coreCtx->setIsFixed(isFixed);
        return;
    }

    if (hasIni()) {
        ini.attr("_isFixed") = py::bool_(isFixed);
    }
}


std::unique_ptr<PyIniFixContext::GraphGroups> PyIniFixContext::makeGraphGroups() {
    return std::make_unique<PyIniGraphGroups>(py::list());
}


// ---------------------------------------------------------------------------------------
// PyMigotoFixer
// ---------------------------------------------------------------------------------------

PyMigotoFixer::PyMigotoFixer(py::object parser, py::object graphGroupEdits, py::object modsToFix, py::object prevFixer):
    Core(nullptr, nullptr, {}, std::nullopt, nullptr, makeFixerConfig()),
    ctxImpl(py::none()),
    graphGroupEditsObj(graphGroupEdits.is_none() ? py::object(py::list()) : std::move(graphGroupEdits)),
    modsToFixObj(std::move(modsToFix)),
    prevFixerObj(std::move(prevFixer)) {

    this->parserObj = std::move(parser);
    if (!this->parserObj.is_none() && py::hasattr(this->parserObj, "_iniFile")) {
        this->iniFileObj = this->parserObj.attr("_iniFile");
    }

    // The context is a member, so it can only be handed to the core base after that base has
    // already been constructed -- hence nullptr above plus this.
    this->setCtx(&ctxImpl);
    refresh();
}


void PyMigotoFixer::refresh() {
    ctxImpl.ini = this->iniFileObj;

    // Off the parser, exactly as 'iniFileObj' already is -- a fixer is built from the parser for
    // the same mod type, so asking that parser is asking the right thing. Re-read on every refresh
    // rather than once in the constructor, since the parser is a live Python object the caller may
    // reassign.
    ctxImpl.modTypeId = std::nullopt;
    if (!this->parserObj.is_none() && py::hasattr(this->parserObj, "modTypeId")) {
        py::object parserModTypeId = this->parserObj.attr("modTypeId");
        if (!parserModTypeId.is_none()) {
            ctxImpl.modTypeId = parserModTypeId.cast<int>();
        }
    }

    // Both of the context's inputs are set by direct member assignment above, so nothing else would
    // ever notice a core IniFile arriving. See PyIniFixContext::syncCoreCtx.
    ctxImpl.syncCoreCtx();

    if (modsToFixObj.is_none()) {
        this->modsToFix = std::nullopt;
    } else {
        std::vector<std::string> parsed;
        for (auto item : modsToFixObj) {
            parsed.push_back(py::str(item).cast<std::string>());
        }
        this->modsToFix = std::move(parsed);
    }

    // The core 'prevFixer' pointer is only ever read back through prevFixerObj (see getFix), but
    // keeping it in sync means a plain C++ reader of the member sees the truth too.
    this->prevFixer = prevFixerObj.is_none() ? nullptr : prevFixerObj.cast<PyMigotoFixer*>();

    // 'graphGroupEdits' stays empty on the core side: applyGraphGroupEdits is overridden here and
    // walks the Python list directly, so a pure-Python edit (which has no C++ base to cast to)
    // works exactly like a C++-backed one.
    this->graphGroupEdits.clear();
}


py::object PyMigotoFixer::graphGroupsToPy() const {
    auto *groups = static_cast<PyIniGraphGroups*>(this->graphGroups());
    if (groups == nullptr) {
        return py::list();
    }

    return groups->list();
}


void PyMigotoFixer::setGraphGroupsFromPy(py::object groups) {
    py::list asList = groups.is_none() ? py::list() : groups.cast<py::list>();
    this->graphGroups_ = std::make_unique<PyIniGraphGroups>(std::move(asList));
}


void PyMigotoFixer::applyGraphGroupEdits(const std::string &modName) {
    if (graphGroupEditsObj.is_none()) {
        return;
    }

    py::object modType = ctxImpl.modType();

    // the .ini's parse data, which the parser's list filed into: an edit of this list that files a result
    // (IParseResult, eg. GraphCollect) files it there too, so one edit means the same in either list
    AGRC::IniParseData *data = nullptr;
    py::object dataObj = py::none();
    if (!this->parserObj.is_none() && py::hasattr(this->parserObj, "parseData")) {
        dataObj = this->parserObj.attr("parseData");
        try {
            data = dataObj.cast<AGRC::IniParseData *>();
        } catch (const py::cast_error &) {
            data = nullptr;
        }
    }
    PyListScope scope(ctxImpl.ini, modType, dataObj);

    for (auto item : graphGroupEditsObj) {
        py::object edit = py::reinterpret_borrow<py::object>(item);
        if (edit.is_none()) {
            continue;
        }

        // the variables of the list, for an edit that reads one (BaseIniPartEdit::runVariables)
        if (py::isinstance<AGRC::BaseIniGraphGroupEdit<std::string, std::string>>(edit)) {
            edit.cast<AGRC::BaseIniGraphGroupEdit<std::string, std::string> *>()->runVariables =
                data == nullptr ? nullptr : &data->variables();
            if (!edit.cast<AGRC::BaseIniGraphGroupEdit<std::string, std::string> *>()->whenOpen()) {
                continue;
            }
        }

        py::object groups = graphGroupsToPy();
        py::object result = edit.attr("editFromIni")(groups, ctxImpl.ini, modType, py::arg("modName") = modName);

        // Every edit in this codebase returns the same list it was handed, but a pure-Python one is
        // free to hand back a different one -- the original reassigns unconditionally, so do that.
        if (!result.is_none() && !result.is(groups)) {
            setGraphGroupsFromPy(std::move(result));
        }

        if (data == nullptr) {
            continue;
        }
        if (py::isinstance<AGRC::IParseResult>(edit)) {
            edit.cast<AGRC::IParseResult *>()->fileInto(*data);
        } else if (py::isinstance<AGRC::BaseIniGraphGroupEdit<std::string, std::string>>(edit)) {
            // an edit built in C++ that files a result reaches Python as its base class
            const auto *filed = dynamic_cast<const AGRC::IParseResult *>(
                edit.cast<AGRC::BaseIniGraphGroupEdit<std::string, std::string> *>());
            if (filed != nullptr) {
                filed->fileInto(*data);
            }
        }
    }
}


void PyMigotoFixer::clear() {
    Core::clear();
    graphKeeper = py::list();
}


PyMigotoFixer::FixTargets PyMigotoFixer::getFix(ParseData &parseData, bool onlyEditObjGraphs) {
    (void)parseData;  // sourced from the parser instead -- see this class's own note
    refresh();
    PyIniGraphGroups::KeepScope keep(graphKeeper);

    if (!prevFixerObj.is_none()) {
        auto *prev = prevFixerObj.cast<PyMigotoFixer*>();
        ParseData empty;
        prev->getFix(empty, true);
        this->graphGroups_ = std::move(prev->graphGroups_);

        // with its groups, the graphs they may still point into
        for (auto graph : prev->graphKeeper) {
            graphKeeper.append(graph);
        }
        prev->clear();
    } else {
        this->graphGroups_ = ctxImpl.makeGraphGroups();
        this->graphGroups_->insertGroup(0);

        if (!this->parserObj.is_none() && py::hasattr(this->parserObj, "collectParseResult")) {
            for (auto groupItem : this->parserObj.attr("collectParseResult")()) {
                py::object group = py::reinterpret_borrow<py::object>(groupItem);

                for (auto graphItem : group.attr("graphs").cast<py::dict>()) {
                    py::object graphObj = py::reinterpret_borrow<py::object>(graphItem.second);
                    if (graphObj.is_none()) {
                        continue;
                    }

                    // Deep-copied, so editing them leaves the parser's own graphs alone -- see
                    // AGRemapCore::MigotoFixer's own note.
                    auto *srcGraph = graphObj.cast<PyIniSectionGraph*>();
                    this->graphGroups_->addGraph(0, PyIniGraphGroups::modObjFromPy(graphItem.first),
                                                  this->graphGroups_->deepcopyGraph(*srcGraph));
                }
            }
        }
    }

    // Before any edit runs, exactly as the core getFix does -- hideOrig hides by these names, and
    // without the snapshot it hid nothing for every fixer built from Python.
    this->snapshotPreEditSectionNames();

    for (const std::string &modName : this->getModsToFix()) {
        applyGraphGroupEdits(modName);
    }

    if (onlyEditObjGraphs) {
        return {};
    }

    FixTargets result;
    std::size_t groupCount = (this->graphGroups_ == nullptr) ? 0 : this->graphGroups_->size();
    for (std::size_t i = 0; i < groupCount; ++i) {
        result.push_back(ctxImpl.fixedFilePath(i));
    }

    return result;
}


py::object PyMigotoFixer::getFixToPy(bool onlyEditObjGraphs) {
    ParseData empty;
    FixTargets targets = getFix(empty, onlyEditObjGraphs);

    if (onlyEditObjGraphs) {
        return py::none();
    }

    py::list groups = graphGroupsToPy().cast<py::list>();
    py::dict result;

    for (std::size_t i = 0; i < targets.size(); ++i) {
        // Keyed by the file path when there is one, and by the group's own index otherwise --
        // exactly the pure-Python original's Dict[Union[str, int], IniGraphGroup].
        py::object key = targets[i].has_value() ? py::object(py::str(*targets[i]))
                                                 : py::object(py::int_(static_cast<int>(i)));
        result[key] = groups[i];
    }

    return result;
}


py::object PyMigotoFixer::fixToPy(bool keepBackup, bool fixOnly, bool hideOrig, AGRC::IniFixingContext fixingCtx) {
    refresh();

    ParseData empty;
    this->fix(empty, keepBackup, fixOnly, hideOrig, fixingCtx);

    py::dict result;
    const FixTargets &targets = this->fixTargets();
    const std::vector<std::string> &contents = this->fixedContents();

    for (std::size_t i = 0; i < contents.size(); ++i) {
        py::object key = (i < targets.size() && targets[i].has_value())
            ? py::object(py::str(*targets[i]))
            : py::object(py::int_(static_cast<int>(i)));
        result[key] = py::str(contents[i]);
    }

    return result;
}


void initCppMigotoFixer(pybind11::module_ &m) {
    // py::smart_holder: see PyBaseIniFixer.cpp -- the holder has to match across the hierarchy.
    auto cls = py::class_<PyMigotoFixer, PyBaseIniFixer, py::smart_holder>(m, "MigotoFixer", R"doc(
This class inherits from :class:`BaseIniFixer`

Fixes a .ini file used by a ``GIMI``-style importer

Parameters
----------
parser: :class:`MigotoParser`
    The associated parser to retrieve data for the fix

graphGroupEdits: Optional[List[:class:`BaseIniGraphGroupEdit`]]
    The edits to apply to the parsed caller/callee graphs, run in order, once for each mod being
    fixed to :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

modsToFix: Optional[List[:class:`str`]]
    The names of the mods to fix to :raw-html:`<br />` :raw-html:`<br />`

    If this argument is ``None``, will ask the .ini file's own :class:`ModType` instead -- see
    :meth:`getModsToFix` :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

prevFixer: Optional[:class:`MigotoFixer`]
    A fixer whose already-edited graph groups this one continues from instead of starting fresh
    from the parser :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

copyPreamble: :class:`str`
    A comment written at the top of every generated copy (see :attr:`copyPreamble`) :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

hiddenModObjs: Optional[Set[Tuple[:class:`str`, :class:`str`]]]
    The mod objects whose original `sections`_ are commented out (see :attr:`hiddenModObjs`) :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``None``
    )doc");

    cls.def(py::init([](py::object parser, py::object graphGroupEdits, py::object modsToFix, py::object prevFixer,
                         std::string copyPreamble, py::object hiddenModObjs) {
        auto fixer = std::make_unique<PyMigotoFixer>(std::move(parser), std::move(graphGroupEdits), std::move(modsToFix),
                                              std::move(prevFixer));
        fixer->copyPreamble = std::move(copyPreamble);
        if (!hiddenModObjs.is_none()) {
            fixer->hiddenModObjs = hiddenModObjs.cast<decltype(fixer->hiddenModObjs)>();
        }
        return fixer;
    }), py::arg("parser"), py::arg("graphGroupEdits") = py::none(), py::arg("modsToFix") = py::none(),
        py::arg("prevFixer") = py::none(), py::arg("copyPreamble") = "", py::arg("hiddenModObjs") = py::none());

    bindBaseIniFixerCommonMethods<PyMigotoFixer>(cls, R"doc(
Fixes the .ini file

Parameters
----------
keepBackup: :class:`bool`
    Whether to keep backups for the .ini file. Ignored when ``context.isFirstModType`` is ``False``,
    since several fixers chain over one .ini file and only the first of them should move it aside :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

fixOnly: :class:`bool`
    Whether to only fix the .ini file without undoing any fixes :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

hideOrig: :class:`bool`
    Whether to hide the mod for the original character. Ignored when ``context.isLastModType`` is ``False``, since
    several fixers chain over one .ini file and only the last of them should rewrite it :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

context: Optional[:class:`IniFixingContext`]
    The per-call options for this fix. If ``None``, a default one is built, which says this
    fixer is the .ini file's last :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
Dict[Union[:class:`str`, :class:`int`], :class:`str`]
    The new content of the fixed .ini file(s) :raw-html:`<br />` :raw-html:`<br />`

    * The keys are the file paths each fixed .ini file was written to. A .ini file with no path at
      all is keyed by its group's index instead, and nothing is written for it
    * The values are that file's new content, including the original content and the boilerplate
    )doc");

    cls.def_readwrite("graphGroupEdits", &PyMigotoFixer::graphGroupEditsObj,
            py::doc(R"doc(List[:class:`BaseIniGraphGroupEdit`]: The edits to apply to the parsed caller/callee graphs)doc"))

       .def_readwrite("modsToFix", &PyMigotoFixer::modsToFixObj,
            py::doc(R"doc(Optional[List[:class:`str`]]: The names of the mods to fix to, or ``None`` to ask the .ini file)doc"))

       .def_readwrite("prevFixer", &PyMigotoFixer::prevFixerObj,
            py::doc(R"doc(Optional[:class:`MigotoFixer`]: A fixer whose already-edited graph groups this one continues from)doc"))

       .def_property("graphGroups", [](const PyMigotoFixer &self) {
            return self.graphGroupsToPy();
        }, [](PyMigotoFixer &self, py::object groups) {
            self.setGraphGroupsFromPy(std::move(groups));
        }, py::doc(R"doc(
List[:class:`IniGraphGroup`]: The graph groups this fixer edited, one per .ini file the fix
produces -- empty until :meth:`getFix` or :meth:`fix` has run
        )doc"))

       .def_readwrite("appendedSections", &PyMigotoFixer::appendedSections, py::doc(R"doc(
:class:`str`: Text of whole `sections`_ the fix writes that belong to no copied object -- a section
that hides a draw nothing was remapped onto, a ``[ShaderOverride]`` tag, a resource the fix
invents. Rendered once, after the first group's sections, inside the fix block (so an undo removes
it). Empty by default; a fixer built from Python sets it in its factory
        )doc"))

       .def_readwrite("appendedSectionsInCopies", &PyMigotoFixer::appendedSectionsInCopies, py::doc(R"doc(
:class:`bool`: Whether :attr:`appendedSections` goes into every generated COPY as well as the mod's
own ``.ini`` file. A copy's sections reference the fix's own command lists and resources by name, and
a WWMI copy needs them in the same file (the compiled WuWa fix drew every body part with the first
claimant's textures until its copies carried them). **Default**: ``False``
        )doc"))

       .def_readwrite("copyHiddenSectionNames", &PyMigotoFixer::copyHiddenSectionNames, py::doc(R"doc(
Set[:class:`str`]: The mod's own sections commented out in every generated COPY and left alone in
the mod's own file, on top of what :attr:`hiddenModObjs` hides everywhere. The WWMI fixer names every
``TextureOverride`` of the mod's own text here. **Default**: empty
        )doc"))

       .def_readwrite("copyPreamble", &PyMigotoFixer::copyPreamble, py::doc(R"doc(
:class:`str`: A comment written at the top of every generated COPY -- the extra ``.ini`` file a fix
that merges several mod objects onto one writes per extra object -- saying what the file is. The
mod's own ``.ini`` file never gets it. **Default**: ``""``, no preamble
        )doc"))

       .def_readwrite("hiddenModObjs", &PyMigotoFixer::hiddenModObjs, py::doc(R"doc(
Set[Tuple[:class:`str`, :class:`str`]]: The mod objects, as ``(component, object)``, whose ORIGINAL
`sections`_ are commented out of the source text the fix appends -- for a fix that REPLACES what an
object drew rather than adding beside it, so the game does not draw both (Raiden's fix rewrites her
``head``, ``body`` and ``dress`` in place). Independent of the ``hideOrig`` argument of :meth:`fix`,
which is the user's request to hide the whole mod; when both apply, the two are hidden together.
**Default**: empty
        )doc"))

       .def("getModsToFix", [](PyMigotoFixer &self) {
            self.refresh();
            return self.getModsToFix();
        }, py::doc(R"doc(
Retrieves the mods to fix to

Returns
-------
List[:class:`str`]
    :attr:`modsToFix` when it was set explicitly, otherwise whatever the .ini file's own
    :class:`ModType` says -- empty when the .ini file was never classified
        )doc"))

       .def("getFix", [](PyMigotoFixer &self, bool onlyEditObjGraphs) {
            return self.getFixToPy(onlyEditObjGraphs);
        }, py::arg("onlyEditObjGraphs") = false, py::doc(R"doc(
Retrieves only the content of the fix, without writing anything

Parameters
----------
onlyEditObjGraphs: :class:`bool`
    Whether to only run :attr:`graphGroupEdits` :raw-html:`<br />` :raw-html:`<br />`

    If this value is ``True``, returns nothing and the results are left on :attr:`graphGroups`
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

Returns
-------
Optional[Dict[Union[:class:`str`, :class:`int`], :class:`IniGraphGroup`]]
    The content of the fix :raw-html:`<br />` :raw-html:`<br />`

    * The keys are the file paths each group should be written to. A .ini file with no path at all
      is keyed by its group's index instead
    * The values are the edited graph groups themselves
        )doc"))

       .def("keepAlive", [](PyMigotoFixer &self, py::object object) {
            self.keepAlive(std::shared_ptr<void>(new py::object(std::move(object)), [](void* held) {
                py::gil_scoped_acquire gil;
                delete static_cast<py::object*>(held);
            }));
        }, py::arg("object"), py::doc(R"doc(
Keeps 'object' alive as long as the fixer -- eg. what the edits of the fixer's list borrow (a Z3 context, a variables
holder, a resource edit), when the list was built outside it

Parameters
----------
object: Any
    The object
        )doc"))

       .def("groupToStr", [](PyMigotoFixer &self, std::size_t groupInd) {
            return self.groupToStr(groupInd);
        }, py::arg("groupInd"), py::doc(R"doc(
Renders one of :attr:`graphGroups` to .ini text -- every graph in it, joined by blank lines

Parameters
----------
groupInd: :class:`int`
    Which group to render

Returns
-------
:class:`str`
    The rendered .ini text
        )doc"));

    // The GI fixer: a MigotoFixer with the GI statics (AGRemapCore::GIMIFixer's)
    auto gi = py::class_<PyGIMIFixer, PyMigotoFixer, py::smart_holder>(m, "GIMIFixer", R"doc(
This class inherits from :class:`MigotoFixer`

The fixer of a GI (GIMI) mod: a :class:`MigotoFixer` with what only GI's shaders and fix libraries ask of a fix --
whether a ``run =`` calls ``ORFix`` / ``NNFix`` (:meth:`isFixLibraryCall`), GIMI's old reflection keys
(:meth:`reflectionKeys`), the face shader's two registers and whether a mod's face is in the older order
(:meth:`faceLightMapReg`, :meth:`faceDiffuseReg`, :meth:`faceMoves`), and the `TexFx`_ guard of a draw the fix leaves to
the game (:meth:`texFxGuardKeys`)

Parameters
----------
parser: :class:`MigotoParser`
    The associated parser to retrieve data for the fix

graphGroupEdits: Optional[List[:class:`BaseIniGraphGroupEdit`]]
    The edits to apply to the parsed caller/callee graphs, run in order, once for each mod being fixed to
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

modsToFix: Optional[List[:class:`str`]]
    The names of the mods to fix to, or ``None`` for the .ini file's own :class:`ModType`'s :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``None``

prevFixer: Optional[:class:`MigotoFixer`]
    A fixer whose already-edited graph groups this one continues from :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

copyPreamble: :class:`str`
    A comment written at the top of every generated copy (see :attr:`copyPreamble`) :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``""``

hiddenModObjs: Optional[Set[Tuple[:class:`str`, :class:`str`]]]
    The mod objects whose original `sections`_ are commented out (see :attr:`hiddenModObjs`) :raw-html:`<br />`
    :raw-html:`<br />`

    **Default**: ``None``
    )doc");
    gi.def(py::init([](py::object parser, py::object graphGroupEdits, py::object modsToFix, py::object prevFixer,
                         std::string copyPreamble, py::object hiddenModObjs) {
        auto fixer = std::make_unique<PyGIMIFixer>(std::move(parser), std::move(graphGroupEdits), std::move(modsToFix),
                                              std::move(prevFixer));
        fixer->copyPreamble = std::move(copyPreamble);
        if (!hiddenModObjs.is_none()) {
            fixer->hiddenModObjs = hiddenModObjs.cast<decltype(fixer->hiddenModObjs)>();
        }
        return fixer;
    }), py::arg("parser"), py::arg("graphGroupEdits") = py::none(), py::arg("modsToFix") = py::none(),
        py::arg("prevFixer") = py::none(), py::arg("copyPreamble") = "", py::arg("hiddenModObjs") = py::none());
    gi
       .def_static("isFixLibraryCall", &AGRC::GIMIFixer::isFixLibraryCall, py::arg("value"), py::doc(R"doc(
Whether a ``run =`` value calls one of the fix libraries every remapped draw re-issues --
:attr:`IniKeywords.ORFixPath` or :attr:`IniKeywords.NNFixPath` -- matched without regard to case, as 3DMigoto matches a
command list's path

Parameters
----------
value: :class:`str`
    The ``run =`` value

Returns
-------
:class:`bool`
    Whether it calls ORFix or NNFix
        )doc"))
       .def_static("texFxGuardKeys", &AGRC::GIMIFixer::texFxGuardKeys, py::arg("hash"), py::arg("firstIndex"), py::doc(R"doc(
The lines of a `section`_ that withdraws a `TexFx`_ request for one draw the fix leaves to the game: ``hash``,
``match_first_index`` and ``$\TexFx\use_default_shader = -1``

Parameters
----------
hash: :class:`str`
    The draw's ``hash``

firstIndex: :class:`str`
    The draw's ``match_first_index``

Returns
-------
List[Tuple[:class:`str`, :class:`str`]]
    The section's lines, as (key, value) pairs
        )doc"))
       .def_static("reflectionKeys", &AGRC::GIMIFixer::reflectionKeys, py::doc(R"doc(
The keys of GIMI's old reflection support: ``$CharacterIB`` and ``ResourceRef<Obj><Role>``, for each of the ``Head`` /
``Body`` / ``Dress`` / ``Extra`` objects and the ``Diffuse`` / ``LightMap`` / ``NormalMap`` roles. A pre-ORFix mod writes
them beside an object's bindings for a global shader regex of its own, and they name the SOURCE's objects, so a remapped
section carried with them aims that shader at the wrong draws: every remap removes them

Returns
-------
List[:class:`str`]
    The keys
        )doc"))
       .def_static("faceDiffuseReg", &AGRC::GIMIFixer::faceDiffuseReg, py::doc(R"doc(
Where GI 6.x's face shader reads a face's diffuse, ``ps-t1`` -- the register :meth:`faceMoves` swaps with
:meth:`faceLightMapReg` for a face in the older order. A register of the face shader, as :meth:`faceLightMapReg` is

Returns
-------
:class:`str`
    The register
        )doc"))
       .def_static("faceLightMapReg", &AGRC::GIMIFixer::faceLightMapReg, py::doc(R"doc(
Where GI 6.x's face shader reads a face's light map, ``ps-t0`` -- and where a face in the older order binds its diffuse
(:meth:`faceMoves`). A register of the face shader, not of the fix libraries' layout (a face draw calls no fix library)

Returns
-------
:class:`str`
    The register
        )doc"))
       .def_static("faceMoves", &AGRC::GIMIFixer::faceMoves, py::arg("rows"), py::arg("face"), py::arg("faceReg"), py::doc(R"doc(
Whether a mod's face is in GI's older order, its diffuse at ``ps-t0`` where GI 6.x reads the face's light map, so the fix
swaps ``ps-t0`` with 'faceReg' -- the face binds a diffuse at ``ps-t0`` (by its resource's name), or binds nothing at
'faceReg' (an older face of one texture). A face already in the 6.x order (its light map at ``ps-t0``, its diffuse at
'faceReg') stays, and so does a face with nothing at ``ps-t0`` or a 'faceReg' that is empty or ``ps-t0``

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    What a collect filed for the mod's objects

face: Tuple[:class:`str`, :class:`str`]
    The face's mod object

faceReg: :class:`str`
    Where the target reads the face's diffuse

Returns
-------
:class:`bool`
    Whether the face's ``ps-t0`` and 'faceReg' are swapped
        )doc"));

    // The WuWa fixer: a MigotoFixer with the WWMI statics (AGRemapCore::WWMIFixer's)
    auto wwmi = py::class_<PyWWMIFixer, PyMigotoFixer, py::smart_holder>(m, "WWMIFixer", R"doc(
This class inherits from :class:`MigotoFixer`

The fixer of a Wuthering Waves (WWMI) mod: a :class:`MigotoFixer` with what only WWMI asks of a fix -- the ``if`` test that a
draw is one of a slot's passes (:meth:`passGuard`), the hash and tag of every pass shader (:meth:`passOverrides`) and the
lines a remapped section drops (:meth:`removedLines`). It holds WWMI's facts, read from the versioned asset tables, as
:class:`GIMIFixer` holds GI's; every rule is a step of its list. It takes the same arguments as :class:`GIMIFixer`
    )doc");
    wwmi.def(py::init([](py::object parser, py::object graphGroupEdits, py::object modsToFix, py::object prevFixer,
                         std::string copyPreamble, py::object hiddenModObjs) {
        auto fixer = std::make_unique<PyWWMIFixer>(std::move(parser), std::move(graphGroupEdits), std::move(modsToFix),
                                                   std::move(prevFixer));
        fixer->copyPreamble = std::move(copyPreamble);
        if (!hiddenModObjs.is_none()) {
            fixer->hiddenModObjs = hiddenModObjs.cast<decltype(fixer->hiddenModObjs)>();
        }
        return fixer;
    }), py::arg("parser"), py::arg("graphGroupEdits") = py::none(), py::arg("modsToFix") = py::none(),
        py::arg("prevFixer") = py::none(), py::arg("copyPreamble") = "", py::arg("hiddenModObjs") = py::none());
    wwmi
       .def_static("passGuard", &AGRC::WWMIFixer::passGuard, py::arg("modType"), py::arg("slot"), py::arg("kind"),
                   py::arg("version") = py::none(), py::arg("off") = false, py::doc(R"doc(
The ``if`` test that a draw is one of a slot's passes: ``vs == <tag> || ...`` over the ``filter_index`` tags of the slot's
passes of one kind (:meth:`ModType.getDrawPassNames`, :meth:`ModType.getDrawPassTags`), each tag once -- or, 'off', that it
is none of them: ``vs != <tag> && ...``

Parameters
----------
modType: :class:`ModType`
    The character

slot: :class:`str`
    The slot, eg. ``component0``

kind: :class:`str`
    The kind of pass, ``main`` or ``other``

version: Optional[:class:`Version`]
    The game version of the tables, or ``None`` for the newest :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

off: :class:`bool`
    Whether the test is that the draw is NONE of the passes :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``False``

Returns
-------
:class:`str`
    The test, or empty when the slot has no pass of that kind
        )doc"))
       .def_static("passOverrides", &AGRC::WWMIFixer::passOverrides, py::arg("modType"), py::arg("version") = py::none(), py::doc(R"doc(
Every pass shader of a character and its ``filter_index`` tag: the ``main`` passes, then the ``other``, of each slot
(:attr:`WWMINames.SlotPrefix` ``0`` .. :meth:`ModType.getComponentCount`), one entry per shader -- the shader's first place,
its last tag

Parameters
----------
modType: :class:`ModType`
    The character

version: Optional[:class:`Version`]
    The game version of the tables, or ``None`` for the newest :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

Returns
-------
List[Tuple[:class:`str`, :class:`str`]]
    The vertex shader hashes and their tags
        )doc"))
       .def_static("removedLines", []() {
            py::object startsWith = pyCoreModule().attr("RegRemove").attr("valueStartsWith");
            py::list result;
            for (const auto& line : AGRC::WWMIFixer::removedLines()) {
                result.append(py::make_tuple(line.reg, line.valuePrefix.empty() ? py::object(py::none()) : startsWith(line.valuePrefix)));
            }
            return result;
        }, py::doc(R"doc(
The lines a remapped section drops: the three ``Resource{BlendBuffer,MergedSkeleton,ExtraMergedSkeleton}Override = ref ...``
of a source past 256 bones, and the mod's own merge list and merged-skeleton bindings -- in the form :class:`RegRemove`
takes them

Returns
-------
List[Tuple[:class:`str`, Optional[Callable[[:class:`int`, :class:`str`], :class:`bool`]]]]
    Each line's key, and the check of its value (:meth:`RegRemove.valueStartsWith`), or ``None`` for every value
        )doc"))
       .def_static("mergedSkeletonSlotsFor", &AGRC::WWMIFixer::mergedSkeletonSlotsFor, py::arg("bones"), py::doc(R"doc(
The size of a merged skeleton for 'bones' bones, in float4 slots: three a bone, rounded up to WWMI Tools' steps
(:attr:`WWMINames.MergedSkeletonStep`)

Parameters
----------
bones: :class:`int`
    The bones, eg. the target's :meth:`ModType.getMergedBoneCount`

Returns
-------
:class:`int`
    The slots
        )doc"));
}
