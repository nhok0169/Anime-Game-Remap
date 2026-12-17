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

#include "PyMigotoParser.h"

#include <string>
#include <unordered_set>
#include <utility>

#include <pybind11/functional.h>
#include <pybind11/stl.h>

#include "PyGIMISectionClassifier.h"
#include "../../PyIniGraphGroup.h"
#include "../../PyIniSectionGraph.h"
#include "../../PyVersion.h"
#include "../../../constants/PyConstantEnums.h"
#include "../../assets/PyModMappedAssets.h"
#include "../../iftemplate/PyIfContentPart.h"
#include "../../iftemplate/PyIfContentPartColour.h"
#include "../../iftemplate/PyIfTemplate.h"
#include "AGRemapCore/model/strategies/iniParsers/IParseResult.h"
#include "AGRemapCore/data/IniParseData/GIMIParser.h"
#include "AGRemapCore/data/IniParseData/WWMIParser.h"
#include "AGRemapCore/data/IniParseData/TemplateParser.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/strategies/iniParsers/IniFileParseContext.h"
#include "../iniFixers/graphGroupEdits/resEdits/PyResEdit.h"  // reuses pyCoreModule()
#include "../iniFixers/PyEditScope.h"
#include "PyDownloadData.h"
#include "../PyStrategyFactory.h"  // resolveStrategyModType


namespace {

using ModObj = PyMigotoParser::ModObj;


// Same lenient (componentName, objectName) reading PyIniGraphGroups::modObjFromPy does -- see its
// own comment; a key that can't name a mod object simply never matches one.
ModObj modObjFromPy(const py::handle &value) {
    return PyIniGraphGroups::modObjFromPy(value);
}


py::tuple modObjToPy(const ModObj &modObj) {
    return PyIniGraphGroups::modObjToPy(modObj);
}


py::list makeInitialGroups() {
    py::list result;
    result.append(py::cast(std::make_unique<PyIniGraphGroup>(py::dict())));
    return result;
}


// The .ini-domain customization points every Python-facing parser uses -- the py::object
// equivalents of the plain-string defaults AGRC::MigotoParser::defaultConfig builds.
PyMigotoParserCore::ParserConfig makeParserConfig() {
    PyMigotoParserCore::ParserConfig result{};
    result.classifier = PyGIMISectionClassifier::makeConfig();
    result.runConfig = AGRC::IfTemplateRunConfig<std::string, std::string>{
        AGRC::IniKeywords::Run,
        // Both directions are the identity now that a .ini KVP value *is* a std::string.
        [](const std::string &value) { return value; },
        [](const std::string &name) { return name; }
    };
    result.valOfSectionName = [](const std::string &name) { return name; };
    return result;
}


// Wraps one Python objTargetFuncs entry as a core ObjTargetFunc. 'parser' is captured rather than
// taken from the callback's own first argument because the core hands that over as the base type,
// which pybind11 has no registration for -- only the derived PyMigotoParser does.
PyMigotoParserCore::ObjTargetFunc makeObjTargetFunc(PyMigotoParser *parser, py::object func) {
    return [parser, func](PyMigotoParserCore&, const std::string &sectionName, PyMigotoParserCore::Section *section,
                           bool disjoint, PyMigotoParserCore::ContentPart *part, const PyMigotoParserCore::Colouring *colouring) {
        py::object parserObj = py::cast(parser, py::return_value_policy::reference);
        // py::object(...) on both branches deliberately: a bare `cond ? py::none() : obj`
        // collapses to py::none, whose converting constructor then rejects the real object at
        // runtime with "Object of type 'X' is not an instance of 'none'".
        py::object sectionObj = (section == nullptr)
            ? py::object(py::none())
            : py::object(py::cast(section, py::return_value_policy::reference));
        py::object partObj = (part == nullptr)
            ? py::object(py::none())
            : py::object(py::cast(part, py::return_value_policy::reference));
        py::object colouringObj = (colouring == nullptr)
            ? py::object(py::none())
            : py::object(py::cast(const_cast<PyMigotoParserCore::Colouring*>(colouring), py::return_value_policy::reference));

        py::object result = func(std::move(parserObj), py::str(sectionName), std::move(sectionObj), disjoint,
                                  std::move(partObj), std::move(colouringObj));

        std::vector<ModObj> parsed;
        if (result.is_none()) {
            return parsed;
        }

        for (auto item : result) {
            parsed.push_back(modObjFromPy(item));
        }

        return parsed;
    };
}

}


// ---------------------------------------------------------------------------------------
// PyIniParseContext
// ---------------------------------------------------------------------------------------

PyIniParseContext::PyIniParseContext(py::object ini, std::optional<int> modTypeId):
    ini(std::move(ini)), modTypeId(modTypeId), groups(makeInitialGroups()) {
    // A bound core IniFile answers everything below itself; only a Python .ini needs the attribute
    // lookups. py::isinstance rather than a try/cast so a Python object that merely quacks like one
    // still takes the Python path.
    if (!this->ini.is_none() && py::isinstance<AGRC::IniFile>(this->ini)) {
        coreCtx = std::make_unique<AGRC::IniFileParseContext>(this->ini.cast<AGRC::IniFile*>(),
                                                              modTypeId);
    }
}


void PyIniParseContext::syncCoreCtx() {
    AGRC::IniFile *coreIni = nullptr;
    if (!ini.is_none() && py::isinstance<AGRC::IniFile>(ini)) {
        coreIni = ini.cast<AGRC::IniFile*>();
    }

    if (coreIni == nullptr) {
        coreCtx.reset();
        return;
    }

    std::optional<int> effectiveId = effectiveStrategyModTypeId(ini, modTypeId);
    if (coreCtx == nullptr || coreCtx->getIniFile() != coreIni) {
        coreCtx = std::make_unique<AGRC::IniFileParseContext>(coreIni, effectiveId);
    } else {
        coreCtx->setModTypeId(effectiveId);
    }
}


bool PyIniParseContext::hasIni() const {
    return !ini.is_none();
}


std::string PyIniParseContext::iniFolder() const {
    if (coreCtx != nullptr) {
        return coreCtx->iniFolder();
    }

    if (!hasIni()) {
        return "";
    }

    return py::str(ini.attr("folder")).cast<std::string>();
}


std::optional<AGRC::Version> PyIniParseContext::version() const {
    if (coreCtx != nullptr) {
        return coreCtx->version();
    }

    if (!hasIni()) {
        return std::nullopt;
    }

    return parseVersionArg(ini.attr("version"));
}


AGRC::DownloadMode PyIniParseContext::downloadMode() const {
    if (coreCtx != nullptr) {
        return coreCtx->downloadMode();
    }

    if (!hasIni()) {
        return AGRC::DownloadMode::Normal;
    }

    return toDownloadMode(ini.attr("downloadMode"), false);
}


AGRC::Z3Context* PyIniParseContext::z3Ctx() const {
    if (coreCtx != nullptr) {
        return coreCtx->z3Ctx();
    }

    if (!hasIni()) {
        return nullptr;
    }

    py::object ctx = ini.attr("_z3Ctx");
    if (ctx.is_none()) {
        return nullptr;
    }

    return ctx.cast<AGRC::Z3Context*>();
}


std::unordered_map<std::string, PyIniParseContext::Section*> PyIniParseContext::sectionIfTemplates() const {
    std::unordered_map<std::string, Section*> result;
    if (coreCtx != nullptr) {
        return coreCtx->sectionIfTemplates();
    }

    if (!hasIni()) {
        return result;
    }

    for (auto item : ini.attr("sectionIfTemplates").cast<py::dict>()) {
        result[py::str(item.first).cast<std::string>()] = py::reinterpret_borrow<py::object>(item.second).cast<PyIfTemplate*>();
    }

    return result;
}


std::vector<PyIniParseContext::LinkedIni> PyIniParseContext::linkedInis() const {
    if (coreCtx != nullptr) {
        return coreCtx->linkedInis();
    }

    if (!hasIni() || !py::isinstance<AGRC::IniFile>(ini)) {
        return {};
    }

    return AGRC::IniFileParseContext::linkedInisOf(ini.cast<AGRC::IniFile*>());
}


std::vector<std::string> PyIniParseContext::sectionNames() const {
    std::vector<std::string> result;
    if (coreCtx != nullptr) {
        return coreCtx->sectionNames();
    }

    if (!hasIni()) {
        return result;
    }

    // A real Python dict, so this is genuinely declaration-ordered -- which is exactly why this
    // method exists separately from sectionIfTemplates(). See IniParseContext's own note.
    for (auto item : ini.attr("sectionIfTemplates").cast<py::dict>()) {
        result.push_back(py::str(item.first).cast<std::string>());
    }

    return result;
}


PyIniParseContext::Section* PyIniParseContext::getSection(const std::string &name) const {
    if (coreCtx != nullptr) {
        return coreCtx->getSection(name);
    }

    if (!hasIni()) {
        return nullptr;
    }

    py::dict sections = ini.attr("sectionIfTemplates").cast<py::dict>();
    py::str key(name);
    if (!sections.contains(key)) {
        return nullptr;
    }

    return sections[key].cast<PyIfTemplate*>();
}


PyIniParseContext::Section* PyIniParseContext::addSection(const std::string &name, std::unique_ptr<Section> section) {
    if (coreCtx != nullptr) {
        return coreCtx->addSection(name, std::move(section));
    }

    // Handing the unique_ptr to Python transfers ownership into a real IfTemplate wrapper, which
    // then lives in ini.sectionIfTemplates like every other section.
    return addSectionObj(name, py::cast(std::move(section)));
}


PyIniParseContext::Section* PyIniParseContext::addSectionObj(const std::string &name, py::object section) {
    if (!hasIni() || section.is_none()) {
        return nullptr;
    }

    // The third context case, which addSection above already handles and this one did not: the core
    // IniFile has no 'sectionIfTemplates' attribute, so a download creating its resource section
    // through DownloadData.createResSection raised AttributeError and the whole .ini was skipped.
    //
    // MOVED rather than copied, because IfTemplate is deliberately move-only. Safe because the
    // object here is a throwaway built by createResSection for this one call -- the caller wants
    // the STORED section back, which is what this returns.
    if (coreCtx != nullptr) {
        auto *raw = section.cast<Section*>();
        if (raw == nullptr) {
            return nullptr;
        }

        return coreCtx->addSection(name, std::make_unique<Section>(std::move(*raw)));
    }

    ini.attr("sectionIfTemplates")[py::str(name)] = section;
    return section.cast<PyIfTemplate*>();
}


void PyIniParseContext::removeSection(const std::string &name) {
    if (coreCtx != nullptr) {
        coreCtx->removeSection(name);
        return;
    }

    if (!hasIni()) {
        return;
    }

    ini.attr("sectionIfTemplates").attr("pop")(py::str(name), py::none());
}


void PyIniParseContext::addFileDownload(std::unique_ptr<AGRC::IniResource> download) {
    if (coreCtx != nullptr) {
        coreCtx->addFileDownload(std::move(download));
        return;
    }

    addFileDownloadObj(py::cast(std::move(download)));
}


void PyIniParseContext::addFileDownloadObj(py::object download) {
    if (!hasIni() || download.is_none()) {
        return;
    }

    // Same third-case gap addSectionObj had: the core IniFile has getFileDownloads() and no
    // 'fileDownloads' attribute. Ownership genuinely moves here -- RemapService::fixResources walks
    // that list and is what actually fetches the file, so a download Python keeps to itself is never
    // downloaded.
    if (coreCtx != nullptr) {
        coreCtx->addFileDownload(download.cast<std::unique_ptr<AGRC::IniResource>>());
        return;
    }

    ini.attr("fileDownloads").attr("append")(std::move(download));
}


py::object PyIniParseContext::modType() const {
    if (!hasIni()) {
        return py::none();
    }

    // NOT ini.availableType: a .ini file can classify as several mod types, and this parser was
    // built for exactly one of them. See resolveStrategyModType.
    return resolveStrategyModType(ini, modTypeId);
}


bool PyIniParseContext::hasModType() const {
    if (coreCtx != nullptr) {
        return coreCtx->hasModType();
    }

    return !modType().is_none();
}


void PyIniParseContext::log(const std::string &message) {
    if (coreCtx != nullptr) {
        coreCtx->log(message);
        return;
    }

    // Through the .ini file's own 'print', matching PyIniFixContext::log exactly -- a Python IniFile
    // decides for itself where a line goes, and the test harness patches that method.
    if (hasIni()) {
        ini.attr("print")(py::str("log"), py::str(message));
    }
}


std::string PyIniParseContext::modTypeName() const {
    if (coreCtx != nullptr) {
        return coreCtx->modTypeName();
    }

    py::object type = modType();
    if (type.is_none()) {
        return "";
    }

    return py::str(type.attr("name")).cast<std::string>();
}


PyIniParseContext::Assets* PyIniParseContext::modTypeHashes() const {
    if (coreCtx != nullptr) {
        return coreCtx->modTypeHashes();
    }

    py::object type = modType();
    if (type.is_none()) {
        return nullptr;
    }

    py::object hashes = type.attr("hashes");
    if (hashes.is_none()) {
        return nullptr;
    }

    return hashes.cast<CoreModMappedAssets*>();
}


PyIniParseContext::Assets* PyIniParseContext::modTypeIndices() const {
    if (coreCtx != nullptr) {
        return coreCtx->modTypeIndices();
    }

    py::object type = modType();
    if (type.is_none()) {
        return nullptr;
    }

    py::object indices = type.attr("indices");
    if (indices.is_none()) {
        return nullptr;
    }

    return indices.cast<CoreModMappedAssets*>();
}


PyIniParseContext::GraphGroups& PyIniParseContext::graphGroups() {
    return groups;
}


py::list PyIniParseContext::groupsList() const {
    return groups.list();
}


py::object PyIniParseContext::commandGraphs() const {
    py::list list = groups.list();
    if (py::len(list) == 0) {
        return py::dict();
    }

    return list[0].attr("graphs");
}


void PyIniParseContext::setCommandGraphs(py::object graphs) {
    py::list list = groups.list();
    py::object group = py::cast(std::make_unique<PyIniGraphGroup>(graphs.is_none() ? py::dict() : graphs.cast<py::dict>()));

    if (py::len(list) == 0) {
        list.append(std::move(group));
        return;
    }

    list[0] = std::move(group);
}


// ---------------------------------------------------------------------------------------
// PyMigotoParser
// ---------------------------------------------------------------------------------------

PyMigotoParser::PyMigotoParser(py::object iniFile, py::object modObjs, py::object objTargetFuncs, py::object downloads,
                             py::object commandEdits, bool makeGlobalGraph, bool disjointModObjs, bool trackKeys,
                             py::object keysToTrack, std::optional<int> modTypeId, bool deferCommandEdits):
    Core(nullptr, {}, {}, {}, {}, makeGlobalGraph, disjointModObjs, trackKeys, std::nullopt, makeParserConfig()),
    ctxImpl(iniFile, modTypeId),
    modObjsObj(modObjs.is_none() ? py::object(py::set()) : std::move(modObjs)),
    objTargetFuncsObj(objTargetFuncs.is_none() ? py::object(py::list()) : std::move(objTargetFuncs)),
    downloadsObj(downloads.is_none() ? py::object(py::dict()) : std::move(downloads)),
    commandEditsObj(commandEdits.is_none() ? py::object(py::list()) : std::move(commandEdits)),
    keysToTrackObj(std::move(keysToTrack)) {
    this->deferCommandEdits = deferCommandEdits;

    // The context is a member, so it can only be handed to the core base after that base has
    // already been constructed -- hence nullptr above plus this.
    this->setCtx(&ctxImpl);
    this->iniFileObj = std::move(iniFile);

    refresh();
}


void PyMigotoParser::refresh() {
    // '_iniFile' is assignable from Python, and the constructor sets it directly, so re-derive the
    // core pointer here too -- see PyBaseIniParser::syncCoreIniFile.
    this->syncCoreIniFile();

    // ...and the context's mod type, which the 'modTypeId' property assigns without it noticing.
    ctxImpl.syncCoreCtx();

    std::vector<ModObj> parsedModObjs;
    if (!modObjsObj.is_none()) {
        for (auto item : modObjsObj) {
            parsedModObjs.push_back(modObjFromPy(item));
        }
    }
    this->setModObjs(std::move(parsedModObjs));

    if (keysToTrackObj.is_none()) {
        this->keysToTrack = std::nullopt;
    } else {
        std::unordered_set<std::string> parsedKeys;
        for (auto item : keysToTrackObj) {
            parsedKeys.insert(py::str(item).cast<std::string>());
        }
        this->keysToTrack = std::move(parsedKeys);
    }

    py::object currentModType = ctxImpl.modType();

    this->objTargetFuncs.clear();
    if (!objTargetFuncsObj.is_none()) {
        for (auto item : objTargetFuncsObj) {
            py::object func = py::reinterpret_borrow<py::object>(item);

            // The pure-Python original re-points every GIMISectionClassifier at the mod type's
            // current assets before running it (and blows up with an AttributeError when the .ini
            // file was never classified -- guarded against here rather than reproduced).
            if (py::isinstance<PyGIMISectionClassifier>(func) && !currentModType.is_none()) {
                func.attr("hashes") = currentModType.attr("hashes");
                func.attr("indices") = currentModType.attr("indices");
            }

            this->objTargetFuncs.push_back(makeObjTargetFunc(this, std::move(func)));
        }
    }

    // Borrowed: 'downloadsObj' keeps every download alive for as long as the derived map points at it
    this->downloads.clear();
    if (!downloadsObj.is_none()) {
        for (auto item : downloadsObj.cast<py::dict>()) {
            ModObj modObj = modObjFromPy(item.first);
            auto &inner = this->downloads[modObj];

            for (auto regItem : py::reinterpret_borrow<py::object>(item.second).cast<py::dict>()) {
                inner[py::str(regItem.first)] = py::reinterpret_borrow<py::object>(regItem.second).cast<PyIniParseDownloadDataCore*>();
            }
        }
    }
}


void PyMigotoParser::editCommands() {
    // The core's runCommandEdits, with every edit going back through Python
    if (!this->deferCommandEdits) {
        PyIniGraphGroups::KeepScope keep(graphKeeper);
        this->readDeclaredResources();
        runStepsFromPy(commandEditsObj, this->parseData());
        return;
    }

    // Kept alive until the data is first asked for, by this parser, which owns the data
    deferredStepsObj = commandEditsObj.is_none() ? py::list() : py::list(commandEditsObj);
    if (py::len(deferredStepsObj) > 0) {
        this->parseData().defer([this](AGRC::IniParseData& data) {
            py::gil_scoped_acquire gil;
            PyIniGraphGroups::KeepScope keep(graphKeeper);
            this->readDeclaredResources();
            runStepsFromPy(deferredStepsObj, data);
        });
    }
}


void PyMigotoParser::runStepsFromPy(const py::object& steps, AGRC::IniParseData& data) {
    if (steps.is_none()) {
        return;
    }

    // every callable of the list reads the .ini and the data it files into (EditScope)
    PyListScope scope(ctxImpl.ini, ctxImpl.modType(), py::cast(&data, py::return_value_policy::reference));

    for (auto item : steps) {
        py::object step = py::reinterpret_borrow<py::object>(item);
        if (step.is_none()) {
            continue;
        }

        // the variables of the list, for an edit that reads one (BaseIniPartEdit::runVariables), and the graphs of the
        // linked .ini files, for one that reads those (BaseIniGraphGroupEdit::linkedGraphs) -- as the C++ list runs them
        if (py::isinstance<AGRC::BaseIniGraphGroupEdit<std::string, std::string>>(step)) {
            auto* edit = step.cast<AGRC::BaseIniGraphGroupEdit<std::string, std::string>*>();
            edit->runVariables = &data.variables();
            edit->linkedGraphs = [this](const ModObj& modObj) { return linkedGraphsOf(modObj); };
            if (!edit->whenOpen()) {
                continue;
            }
        }

        editGroupsFromPy(step);
        if (py::isinstance<AGRC::IParseResult>(step)) {
            step.cast<AGRC::IParseResult*>()->fileInto(data);
        } else if (py::isinstance<AGRC::BaseIniGraphGroupEdit<std::string, std::string>>(step)) {
            // an edit built in C++ that files a result reaches Python as its base class
            const auto* result = dynamic_cast<const AGRC::IParseResult*>(
                step.cast<AGRC::BaseIniGraphGroupEdit<std::string, std::string>*>());
            if (result != nullptr) {
                result->fileInto(data);
            }
        }
    }
}


void PyMigotoParser::editGroupsFromPy(const py::object& edit) {
    py::object modType = ctxImpl.modType();
    std::string modTypeName = ctxImpl.modTypeName();

    // The exact shape of the pure-Python original: a one-element list holding a fresh
    // IniGraphGroup that *aliases* the same commandGraphs dict, edited in place, then read back
    // out. Routed through Python attribute lookup rather than the core's own editFromIni so that a
    // GraphGroupEdit holding pure-Python sub-edits gets the real IniFile/ModType objects.
    py::list graphGroups;
    graphGroups.append(py::cast(std::make_unique<PyIniGraphGroup>(ctxImpl.commandGraphs().cast<py::dict>())));

    py::object result = edit.attr("editFromIni")(graphGroups, ctxImpl.ini, modType, py::arg("modName") = modTypeName);

    if (result.is_none() || py::len(result) == 0) {
        return;
    }

    ctxImpl.setCommandGraphs(result.cast<py::sequence>()[0].attr("graphs"));
}


std::vector<PyMigotoParser::Core::GraphGroup> PyMigotoParser::parse() {
    // A Python subclass overriding 'parse' is dispatched here -- the core calls this method, and
    // without the lookup the override would simply never run. Looked up by the PYTHON name, since
    // the move-only return type rules out a plain PYBIND11_OVERRIDE on this signature.
    if (!inPythonParse) {
        py::gil_scoped_acquire gil;

        py::function override = py::get_override(this, "parse");
        if (override) {
            inPythonParse = true;

            // Cleared however the call leaves -- an exception out of Python must not leave the
            // parser permanently unable to dispatch.
            struct Guard {
                bool* flag;
                ~Guard() { *flag = false; }
            } guard{&inPythonParse};

            return groupsFromPy(override());
        }
    }

    refresh();
    return Core::parse();
}


std::vector<PyMigotoParser::Core::GraphGroup> PyMigotoParser::groupsFromPy(py::object result) const {
    std::vector<Core::GraphGroup> groups;
    if (result.is_none()) {
        return groups;
    }

    for (py::handle item : result.cast<py::sequence>()) {
        auto* pyGroup = py::reinterpret_borrow<py::object>(item).cast<PyIniGraphGroup*>();
        if (pyGroup == nullptr) {
            continue;
        }

        Core::GraphGroup group;
        for (auto entry : pyGroup->graphs) {
            py::object graphObj = py::reinterpret_borrow<py::object>(entry.second);
            if (graphObj.is_none()) {
                continue;
            }

            // PyIniSectionGraph, not Core::Graph -- see collectParseResult's own note.
            auto* graph = graphObj.cast<PyIniSectionGraph*>();
            if (graph == nullptr) {
                continue;
            }

            group.addGraph(PyIniGraphGroups::modObjFromPy(entry.first), graph->deepcopy());
        }

        groups.push_back(std::move(group));
    }

    return groups;
}


std::vector<PyMigotoParser::Core::GraphGroup> PyMigotoParser::collectParseResult() const {
    // The C++ half of collectToPy. IniFile::parse() returns parser->parse(), which ends here, so a
    // parser built from Python fed the core pipeline an EMPTY vector until this was implemented --
    // it did all its work and handed back nothing. Nothing constructed a parser from Python while
    // the pure-Python IniFile existed, which is why it went unnoticed.
    //
    // deepcopy per graph, exactly as AGRemapCore::MigotoParser::collectParseResult does: the group is
    // the caller's to edit, and IniGraphGroup is move-only, so copying is what keeps this parser's
    // own graphs usable afterwards.
    std::vector<Core::GraphGroup> result;
    Core::GraphGroup group;

    for (auto item : ctxImpl.commandGraphs().cast<py::dict>()) {
        py::object graphObj = py::reinterpret_borrow<py::object>(item.second);
        if (graphObj.is_none()) {
            continue;
        }

        // PyIniSectionGraph, not Core::Graph: what pybind registered is the SUBCLASS, so
        // casting to the base throws "Unable to cast ... to C++ type '?'". Every other
        // binding here already does it this way.
        auto* graph = graphObj.cast<PyIniSectionGraph*>();
        if (graph == nullptr) {
            continue;
        }

        group.addGraph(PyIniGraphGroups::modObjFromPy(item.first), graph->deepcopy());
    }

    for (const auto& modObjEntry : downloadResourceGraphs()) {
        auto objDownloads = downloads.find(modObjEntry.first);
        if (objDownloads == downloads.end()) {
            continue;
        }

        for (const auto& regEntry : modObjEntry.second) {
            auto foundDownload = objDownloads->second.find(regEntry.first);
            if (foundDownload == objDownloads->second.end() || foundDownload->second == nullptr
                    || regEntry.second == nullptr) {
                continue;
            }

            // Keyed by the download's own name, not the register's -- one resource can be reached
            // from several registers and belongs in the group once. Same rule as collectToPy.
            Core::GraphGroup::ModObj modObj{std::string(AGRC::IniGraphModObjKeywords::Download),
                                             foundDownload->second->name()};
            if (group.getGraph(modObj) != nullptr) {
                continue;
            }

            group.addGraph(modObj, regEntry.second->deepcopy());
        }
    }

    result.push_back(std::move(group));
    return result;
}


py::object PyMigotoParser::parseToPy() {
    parse();
    return collectToPy();
}


py::object PyMigotoParser::collectToPy() const {
    // A fresh dict rather than commandGraphs() itself: the returned group is the caller's to edit,
    // and adding the download graphs to it must not also add them to the parser's own
    // commandGraphs. The *graphs* inside are still the live objects.
    py::dict graphs;
    for (auto item : ctxImpl.commandGraphs().cast<py::dict>()) {
        graphs[item.first] = item.second;
    }

    for (const auto &modObjEntry : downloadResourceGraphs()) {
        auto objDownloads = downloads.find(modObjEntry.first);
        if (objDownloads == downloads.end()) {
            continue;
        }

        for (const auto &regEntry : modObjEntry.second) {
            auto foundDownload = objDownloads->second.find(regEntry.first);
            if (foundDownload == objDownloads->second.end() || foundDownload->second == nullptr) {
                continue;
            }

            // Keyed by the download's own name, not the register's -- see
            // AGRemapCore::MigotoParser::collectParseResult's own comment.
            py::tuple modObj = py::make_tuple(py::str(AGRC::IniGraphModObjKeywords::Download),
                                               py::str(foundDownload->second->name()));
            if (graphs.contains(modObj)) {
                continue;
            }

            py::object graph = ctxImpl.groups.graphToPy(regEntry.second);
            if (graph.is_none()) {
                continue;
            }

            graphs[modObj] = std::move(graph);
        }
    }

    py::list result;
    result.append(py::cast(std::make_unique<PyIniGraphGroup>(std::move(graphs))));
    return result;
}


void PyMigotoParser::clear() {
    Core::clear();

    // Core::clear() only moves the command graphs out of their group and forgets its own pointers;
    // the view still holds every graph this parser ever built. Those borrow the .ini file's sections,
    // so they must not outlive a clear() -- see PyIniGraphGroups::releaseDetached's own warning.
    ctxImpl.groups.releaseDetached();
    graphKeeper = py::list();

    tempKwargs.clear();
}


void initCppMigotoParser(pybind11::module_ &m) {
    auto cls = py::class_<PyMigotoParser, PyBaseIniParser, py::smart_holder>(m, "MigotoParser", R"doc(
This class inherits from :class:`BaseIniParser`

Parses a .ini file used by a ``GIMI``-style importer

Parameters
----------
iniFile: :class:`IniFile`
    The .ini file to parse

modObjs: Optional[Set[Tuple[:class:`str`, :class:`str`]]]
    The mod objects to parse :raw-html:`<br />` :raw-html:`<br />`

    Each tuple contains:

    #. The name of the component
    #. The name of the object within the component

    .. tip::
        You can also interpret mod objects as the suffix part ending of some ``TextureOverride``
        `section`_ :raw-html:`<br />` :raw-html:`<br />`

        eg.

        ``[TextureOverrideHuTaoBody]`` --> ``("", "Body")``
        ``[TextureOverrideYelanBangB]`` --> ``("Bang", "B")``
        ``[TextureOverrideTexture16]`` --> ``("", "Texture16")``

    .. note::
        Iteration order matters -- it decides the order the command graphs are built in -- so an
        ``OrderedSet`` (or a plain ``list``) is preferred over a bare ``set`` here

    **Default**: ``None``

objTargetFuncs: Optional[List[Callable[[:class:`MigotoParser`, :class:`str`, :class:`IfTemplate`, :class:`bool`, Optional[:class:`IfContentPart`], Optional[:class:`IfContentPartColouring`]], List[Tuple[:class:`str`, :class:`str`]]]]]
    A list of custom functions to define how to retrieve the root `sections`_ of the mod objects
    :raw-html:`<br />` :raw-html:`<br />`

    Each function takes in:

    #. This parser
    #. The name of the `section`_ to parse
    #. The content of the `section`_ to parse
    #. Whether to only return 1 result
    #. The :class:`IfContentPart` that is being parsed. Only available if :attr:`trackKeys` is ``True``
    #. The `KVPs`_ to track. Only available if :attr:`trackKeys` is ``True``

    and returns the corresponding mod objects the `section`_ belongs to, or ``None`` if it belongs
    to none. :raw-html:`<br />` :raw-html:`<br />`

    If this argument is ``None``, will use :meth:`classifyByTextureOverrideName` (or a default
    :class:`GIMISectionClassifier`, when the .ini file was classified and :attr:`trackKeys` is on)
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

downloads: Optional[Dict[Tuple[:class:`str`, :class:`str`], Dict[:class:`str`, :class:`DownloadData`]]]
    The files to download if the mod is missing some required files :raw-html:`<br />` :raw-html:`<br />`

    * The outer keys are tuples that contain the name of the component and the mod object
    * The inner keys are the names of the registers

    .. note::
        The :attr:`DownloadData.name` for each :class:`DownloadData` should be unique

    **Default**: ``None``

commandEdits: Optional[List[:class:`BaseIniGraphGroupEdit`]]
    The parser's edits, run on the parsed command graphs in order -- see :attr:`commandEdits`. ``None`` for none
    :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

makeGlobalGraph: :class:`bool`
    Whether to make the graph for the entire .ini file :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

disjointModObjs: :class:`bool`
    Whether the sets of `sections`_ for each mod object should be disjoint or not :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

trackKeys: :class:`bool`
    Whether to track the `KVPs`_ in the .ini file :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

keysToTrack: Optional[Set[:class:`str`]]
    Specific keys to track in the .ini file. If ``None``, keeps track of every key encountered
    :raw-html:`<br />` :raw-html:`<br />`

    .. note::
        Only takes effect if 'trackKeys' and 'makeGlobalGraph' are both ``True``

    **Default**: ``None``
    )doc");

    cls.def(py::init([](py::object iniFile, py::object modObjs, py::object objTargetFuncs, py::object downloads,
                         py::object commandEdits, bool makeGlobalGraph, bool disjointModObjs, bool trackKeys,
                         py::object keysToTrack, std::optional<int> modTypeId, bool deferCommandEdits) {
        return std::make_unique<PyMigotoParser>(std::move(iniFile), std::move(modObjs), std::move(objTargetFuncs),
                                                std::move(downloads), std::move(commandEdits), makeGlobalGraph,
                                                disjointModObjs, trackKeys, std::move(keysToTrack), modTypeId,
                                                deferCommandEdits);
    }), py::arg("iniFile"), py::arg("modObjs") = py::none(), py::arg("objTargetFuncs") = py::none(),
        py::arg("downloads") = py::none(), py::arg("commandEdits") = py::none(), py::arg("makeGlobalGraph") = true,
        py::arg("disjointModObjs") = true, py::arg("trackKeys") = true, py::arg("keysToTrack") = py::none(),
        py::arg("modTypeId") = py::none(), py::arg("deferCommandEdits") = false)

       // Trailing and defaulted, so no existing call site had to change. Readable because
       // PyMigotoFixer picks it up off its parser, exactly as it already picks up '_iniFile'.
       .def_property("modTypeId",
            [](PyMigotoParser &self) -> std::optional<int> { return self.ctxImpl.modTypeId; },
            [](PyMigotoParser &self, std::optional<int> value) { self.ctxImpl.modTypeId = value; },
    py::doc(R"doc(Optional[:class:`int`]: The :class:`ModTypeId` value this parser was built for

A .ini file can classify as several mod types; this is the one this parser reads assets for. When
``None``, the parser falls back to the .ini file's :attr:`IniFile.availableType` -- the old
behaviour, and the only thing available for a parser built by hand rather than through a builder)doc"));

    bindBaseIniParserCommonMethods<PyMigotoParser>(cls, R"doc(
Parses the .ini file

Returns
-------
List[:class:`IniGraphGroup`]
    A one-element list holding every graph this parse produced :raw-html:`<br />` :raw-html:`<br />`

    The group's ``graphs`` dict holds, in this order:

    #. every graph in :attr:`commandGraphs`, under its own ``(component, mod object)`` key
    #. every graph in :attr:`downloadResourceGraphs`, under
       ``("download", <the download's name>)``. A download whose name is already in the group is
       skipped, so one resource shared by several registers appears once

    :raw-html:`<br />`

    .. note::
        The graphs are the parser's own live objects, not copies, and the ``dict`` is a fresh one
        -- so adding to the returned group does not touch :attr:`commandGraphs`, but editing a
        graph in it does edit the parser's. Call :meth:`IniSectionGraph.deepcopy` on whichever
        graphs you need to keep independent, exactly as :class:`MigotoFixer` does
    )doc");

    cls.def_property("modObjs", [](PyMigotoParser &self) {
            return self.modObjsObj;
        }, [](PyMigotoParser &self, py::object newModObjs) {
            self.modObjsObj = newModObjs.is_none() ? py::object(py::set()) : std::move(newModObjs);
            self.refresh();
        }, py::doc(R"doc(Set[Tuple[:class:`str`, :class:`str`]]: The different mod objects to parse)doc"))

       .def_property_readonly("components", [](PyMigotoParser &self) {
            self.refresh();
            py::set result;
            for (const std::string &component : self.components()) {
                result.add(py::str(component));
            }
            return result;
        }, py::doc(R"doc(Set[:class:`str`]: The different components to parse)doc"))

       .def_readwrite("objTargetFuncs", &PyMigotoParser::objTargetFuncsObj,
            py::doc(R"doc(List[Callable]: The custom functions defining how to retrieve the root `sections`_ of the mod objects)doc"))

       .def_readwrite("downloads", &PyMigotoParser::downloadsObj,
            py::doc(R"doc(Dict[Tuple[:class:`str`, :class:`str`], Dict[:class:`str`, :class:`DownloadData`]]: The files to download if the mod is missing some required files)doc"))

       .def_property("commandEdits", [](PyMigotoParser &self) {
            return self.commandEditsObj;
        }, [](PyMigotoParser &self, py::object edits) {
            self.commandEditsObj = edits.is_none() ? py::object(py::list()) : std::move(edits);
        }, py::doc(R"doc(List[:class:`BaseIniGraphGroupEdit`]: The parser's edits, run on the parsed command graphs in this order (``None`` sets an empty list) :raw-html:`<br />` :raw-html:`<br />`

The one list of what a parser does after building its graphs: an edit may change the graphs, or only read them and
keep what it found (:class:`GraphCollect` is the primitive). An edit that is an :class:`IParseResult` files its
result in :attr:`parseData` right after it runs. When they run is :attr:`deferCommandEdits`)doc"))

       .def_readwrite("deferCommandEdits", &PyMigotoParser::deferCommandEdits,
            py::doc(R"doc(:class:`bool`: Whether :attr:`commandEdits` run on the first ask of :attr:`parseData` rather than during :meth:`parse` :raw-html:`<br />` :raw-html:`<br />`

For edits that only READ and may open many files, when most parsed .ini files are never asked about. Deferred edits
run after :meth:`parse` has returned its graphs, so an edit that changes them has no effect on that result.
**Default**: ``False``)doc"))


       .def("resourceNamed", &PyMigotoParser::resourceNamed, py::arg("value"),
            py::doc(R"doc(The resource `section`_ 'value' names, as a binding names one, under the name it is declared by -- or empty :raw-html:`<br />` :raw-html:`<br />`

Without regard to case, as 3DMigoto reads a section name: a mod may declare ``[ResourceTexCoordBuffer]`` and bind
``vb2 = ResourceTexcoordBuffer``. Known once :attr:`commandEdits` start running

Parameters
----------
value: :class:`str`
    The value

Returns
-------
:class:`str`
    The resource section's name as declared, or empty)doc"))

       .def_readwrite("tempKwargs", &PyMigotoParser::tempKwargs,
            py::doc(R"doc(Dict[:class:`str`, Any]: Temporary user-defined keyword variables for the user to use. Only cleared by :meth:`clear`)doc"))

       .def_readwrite("makeGlobalGraph", &PyMigotoParser::makeGlobalGraph,
            py::doc(R"doc(:class:`bool`: Whether to make the graph for the entire .ini file)doc"))

       .def_readwrite("disjointModObjs", &PyMigotoParser::disjointModObjs,
            py::doc(R"doc(:class:`bool`: Whether the sets of `sections`_ for each mod object should be disjoint or not)doc"))

       .def_readwrite("trackKeys", &PyMigotoParser::trackKeys,
            py::doc(R"doc(:class:`bool`: Whether to track the `KVPs`_ in the .ini file)doc"))

       .def_property("keysToTrack", [](PyMigotoParser &self) {
            return self.keysToTrackObj;
        }, [](PyMigotoParser &self, py::object newKeys) {
            self.keysToTrackObj = std::move(newKeys);
            self.refresh();
        }, py::doc(R"doc(Optional[Set[:class:`str`]]: Specific keys to track in the .ini file)doc"))

       .def_property("commandGraphs", [](PyMigotoParser &self) {
            return self.ctxImpl.commandGraphs();
        }, [](PyMigotoParser &self, py::object graphs) {
            self.ctxImpl.setCommandGraphs(std::move(graphs));
        }, py::doc(R"doc(
Dict[Tuple[:class:`str`, :class:`str`], :class:`IniSectionGraph`]: The caller/callee graphs for
``TextureOverride`` related command `sections`_ :raw-html:`<br />` :raw-html:`<br />`

.. note::
    This is the *same* dict object every time -- it is group ``0`` of the parser's own
    ``List[IniGraphGroup]``, which is what makes :meth:`editCommands`' in-place editing work
        )doc"))

       .def_property_readonly("downloadResourceGraphs", [](PyMigotoParser &self) {
            py::dict result;
            for (const auto &modObjEntry : self.downloadResourceGraphs()) {
                py::dict inner;
                for (const auto &regEntry : modObjEntry.second) {
                    inner[py::str(regEntry.first)] = self.ctxImpl.groups.graphToPy(regEntry.second);
                }
                result[modObjToPy(modObjEntry.first)] = inner;
            }
            return result;
        }, py::doc(R"doc(
Dict[Tuple[:class:`str`, :class:`str`], Dict[:class:`str`, :class:`IniSectionGraph`]]: The
caller/callee graphs for `sections`_ related to download resources :raw-html:`<br />` :raw-html:`<br />`

.. note::
    A fresh dict is built on each access (the graphs inside are the same objects every time)
        )doc"))

       .def_property_readonly("globalGraph", [](PyMigotoParser &self) {
            return self.ctxImpl.groups.graphToPy(self.globalGraph());
        }, py::doc(R"doc(Optional[:class:`IniSectionGraph`]: The graph for the entire .ini file)doc"))

       .def_property_readonly("sectionTargets", [](PyMigotoParser &self) {
            py::dict result;
            for (const auto &entry : self.sectionTargets()) {
                py::list names;
                for (const std::string &name : entry.second) {
                    names.append(py::str(name));
                }
                result[modObjToPy(entry.first)] = names;
            }
            return result;
        }, py::doc(R"doc(
Dict[Tuple[:class:`str`, :class:`str`], List[:class:`str`]]: The names of the `sections`_ used as
the "entry point" to a particular group of `sections`_ in the ``TextureOverride`` `section`_
caller/callee `graph`_

.. warning::
    These `sections`_ are not necessarily the roots of the graph (they may instead be a child to
    some other `section`_)
        )doc"))

       .def("removeAddedIfTemplates", [](PyMigotoParser &self) {
            self.removeAddedIfTemplates();
        }, py::doc(R"doc(
Removes the newly added :class:`IfTemplate`\s generated by this parser or its associated
:class:`BaseIniFixer`\s from :attr:`IniFile.sectionIfTemplates`
        )doc"))

       .def("buildGlobalGraph", [](PyMigotoParser &self) {
            self.refresh();
            return self.ctxImpl.groups.graphToPy(self.buildGlobalGraph());
        }, py::doc(R"doc(
Builds the graph for the entire .ini file

Returns
-------
:class:`IniSectionGraph`
    The built graph
        )doc"))

       .def("collectParseResult", [](PyMigotoParser &self) {
            self.refresh();
            return self.collectToPy();
        }, py::doc(R"doc(
Collects whatever the *last* :meth:`parse` produced into the same ``[IniGraphGroup]`` that method
returns, without parsing again

.. note::
    :class:`MigotoFixer` needs exactly this: by the time a fixer runs, :meth:`IniFile.parse` has
    already driven the parser, so re-parsing would synthesize every download resource a second time

Returns
-------
List[:class:`IniGraphGroup`]
    A one-element list -- see :meth:`parse` for the group's exact shape
        )doc"))

       .def("parseCommands", [](PyMigotoParser &self) {
            self.refresh();
            self.parseCommands();
        }, py::doc(R"doc(Parses particular command `sections`_ within the mod, specified from :attr:`modObjs`)doc"))

       .def("getDownloads", [](PyMigotoParser &self) {
            self.refresh();

            py::dict result;
            for (const auto &modObjEntry : self.getDownloads()) {
                py::dict inner;

                for (const auto &regEntry : modObjEntry.second) {
                    py::set targets;

                    for (auto *section : regEntry.second.sections) {
                        targets.add(py::cast(section, py::return_value_policy::reference));
                    }
                    for (auto *part : regEntry.second.parts) {
                        targets.add(py::cast(part, py::return_value_policy::reference));
                    }

                    inner[py::str(regEntry.first)] = targets;
                }

                result[modObjToPy(modObjEntry.first)] = inner;
            }

            return result;
        }, py::doc(R"doc(
Retrieves the particular parts of `sections`_ that require a file download

Returns
-------
Dict[Tuple[:class:`str`, :class:`str`], Dict[:class:`str`, Union[Set[:class:`IfContentPart`], Set[:class:`IfTemplate`]]]]
    The parts or `sections`_ needing each register's download
        )doc"))

       .def("addDownloads", [](PyMigotoParser &self, const py::dict &partsNeedDownload) {
            self.refresh();

            PyMigotoParser::Core::DownloadNeeds needs;
            for (auto modObjItem : partsNeedDownload) {
                ModObj modObj = modObjFromPy(modObjItem.first);

                for (auto regItem : py::reinterpret_borrow<py::object>(modObjItem.second).cast<py::dict>()) {
                    PyMigotoParser::Core::DownloadTargets targets;

                    for (auto target : py::reinterpret_borrow<py::object>(regItem.second)) {
                        py::object targetObj = py::reinterpret_borrow<py::object>(target);

                        if (py::isinstance<PyIfTemplate>(targetObj)) {
                            targets.sections.insert(targetObj.cast<PyIfTemplate*>());
                            targets.refToSection = true;
                        } else {
                            targets.parts.insert(targetObj.cast<PyIfContentPart*>());
                        }
                    }

                    needs[modObj][py::str(regItem.first).cast<std::string>()] = std::move(targets);
                }
            }

            self.addDownloads(needs);
        }, py::arg("partsNeedDownload"), py::doc(R"doc(
Adds the required download resources to the corresponding `sections`_ and their parts

Parameters
----------
partsNeedDownload: Dict[Tuple[:class:`str`, :class:`str`], Dict[:class:`str`, Union[Set[:class:`IfContentPart`], Set[:class:`IfTemplate`]]]]
    What :meth:`getDownloads` returned
        )doc"))

       .def("setupDownloads", [](PyMigotoParser &self) {
            self.refresh();
            self.setupDownloads();
        }, py::doc(R"doc(Setup the required downloads resources, if not already setup)doc"))

       .def("editCommands", [](PyMigotoParser &self) {
            self.refresh();
            self.editCommands();
        }, py::doc(R"doc(Edits the caller/callee graphs for ``TextureOverride`` related command `sections`_)doc"))

       .def_static("classifyByTextureOverrideName", [](PyMigotoParser &parser, const std::string &sectionName, bool disjoint,
                                                        const py::object &modObjs, bool fromRoots) {
            parser.refresh();

            std::vector<ModObj> parsedModObjs;
            const std::vector<ModObj> *modObjsArg = nullptr;

            if (!modObjs.is_none()) {
                for (auto item : modObjs) {
                    parsedModObjs.push_back(modObjFromPy(item));
                }
                modObjsArg = &parsedModObjs;
            }

            py::list result;
            for (const ModObj &modObj : PyMigotoParser::Core::classifyByTextureOverrideName(parser, sectionName, disjoint, modObjsArg, fromRoots)) {
                result.append(modObjToPy(modObj));
            }

            return result;
        }, py::arg("parser"), py::arg("sectionName"), py::arg("disjoint") = true, py::arg("modObjs") = py::none(),
            py::arg("fromRoots") = true, py::doc(R"doc(
Classify the ``TextureOverride`` `sections`_ to the specified mod objects

Parameters
----------
parser: :class:`MigotoParser`
    The parser used for the classification

sectionName: :class:`str`
    The name of the `section`_ to classify

disjoint: :class:`bool`
    Whether to classify the `section`_ to only 1 mod object or allow classification to multiple mod
    objects :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

modObjs: Optional[Set[Tuple[:class:`str`, :class:`str`]]]
    The mod objects for classification. If ``None``, uses the mod objects at :attr:`modObjs` for
    the argument, 'parser' :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``None``

fromRoots: :class:`bool`
    Whether to make sure 'parser''s :attr:`globalGraph` has been built first :raw-html:`<br />` :raw-html:`<br />`

    **Default**: ``True``

Returns
-------
List[Tuple[:class:`str`, :class:`str`]]
    The mod objects the `section`_ has been classified to
        )doc"))

       .def("_getSectionTargets", [](PyMigotoParser &self) {
            self.refresh();
            self.getSectionTargets();
        }, py::doc(R"doc(
Retrieves the "entry points" names of the ``TextureOverride`` `sections`_ for each mod object
specified at :attr:`modObjs`
        )doc"));

    // The GI parser: a MigotoParser with the GI statics (AGRemapCore::GIMIParser's), bound in initCppMigotoParserLate
    auto gi = py::class_<PyGIMIParser, PyMigotoParser, py::smart_holder>(m, "GIMIParser", R"doc(
This class inherits from :class:`MigotoParser`

The parser of a GI (GIMI) mod: a :class:`MigotoParser` -- its objects, classifier and list of edits -- with what only a GI
mod has to answer: whether a .ini binds some of a character's mesh (:meth:`meshKeys`, :meth:`bindsMesh`). It takes the same arguments as :class:`MigotoParser`
    )doc");
    gi.def(py::init([](py::object iniFile, py::object modObjs, py::object objTargetFuncs, py::object downloads,
                         py::object commandEdits, bool makeGlobalGraph, bool disjointModObjs, bool trackKeys,
                         py::object keysToTrack, std::optional<int> modTypeId, bool deferCommandEdits) {
        return std::make_unique<PyGIMIParser>(std::move(iniFile), std::move(modObjs), std::move(objTargetFuncs),
                                                std::move(downloads), std::move(commandEdits), makeGlobalGraph,
                                                disjointModObjs, trackKeys, std::move(keysToTrack), modTypeId,
                                                deferCommandEdits);
    }), py::arg("iniFile"), py::arg("modObjs") = py::none(), py::arg("objTargetFuncs") = py::none(),
        py::arg("downloads") = py::none(), py::arg("commandEdits") = py::none(), py::arg("makeGlobalGraph") = true,
        py::arg("disjointModObjs") = true, py::arg("trackKeys") = true, py::arg("keysToTrack") = py::none(),
        py::arg("modTypeId") = py::none(), py::arg("deferCommandEdits") = false);

    // The WuWa parser: a MigotoParser with the WWMI statics (AGRemapCore::WWMIParser's)
    auto wwmi = py::class_<PyWWMIParser, PyMigotoParser, py::smart_holder>(m, "WWMIParser", R"doc(
This class inherits from :class:`MigotoParser`

The parser of a Wuthering Waves (WWMI) mod: a :class:`MigotoParser` -- its objects, classifier and list of edits -- with what
only a WWMI mod has to answer: whether a ``run =`` calls into WWMI itself (:meth:`isWWMICall`) and which of a component's
buffers WWMI's shared resources hand it (:meth:`bypassableBuffers`). It holds WWMI's facts, as :class:`GIMIParser` holds
GI's; every rule is a step of its list. It takes the same arguments as :class:`MigotoParser`
    )doc");
    wwmi.def(py::init([](py::object iniFile, py::object modObjs, py::object objTargetFuncs, py::object downloads,
                         py::object commandEdits, bool makeGlobalGraph, bool disjointModObjs, bool trackKeys,
                         py::object keysToTrack, std::optional<int> modTypeId, bool deferCommandEdits) {
        return std::make_unique<PyWWMIParser>(std::move(iniFile), std::move(modObjs), std::move(objTargetFuncs),
                                                std::move(downloads), std::move(commandEdits), makeGlobalGraph,
                                                disjointModObjs, trackKeys, std::move(keysToTrack), modTypeId,
                                                deferCommandEdits);
    }), py::arg("iniFile"), py::arg("modObjs") = py::none(), py::arg("objTargetFuncs") = py::none(),
        py::arg("downloads") = py::none(), py::arg("commandEdits") = py::none(), py::arg("makeGlobalGraph") = true,
        py::arg("disjointModObjs") = true, py::arg("trackKeys") = true, py::arg("keysToTrack") = py::none(),
        py::arg("modTypeId") = py::none(), py::arg("deferCommandEdits") = false);
    wwmi
        .def_static("isWWMICall", &AGRC::WWMIParser::isWWMICall, py::arg("value"), R"doc(
Whether a ``run =`` value calls a command list of WWMI's own namespace (:attr:`IniKeywords.WWMINamespace`,
``CommandList\WWMIv1\...``), matched without regard to case, as 3DMigoto matches a command list's path

Parameters
----------
value: :class:`str`
    The ``run =`` value

Returns
-------
:class:`bool`
    Whether it calls WWMI
        )doc")
        .def_static("bypassableBuffers", &AGRC::WWMIParser::bypassableBuffers, R"doc(
The buffers a component's draw reads that WWMI's ``CommandListOverrideSharedResources`` may set for it: the ``ib`` and
``vb1`` .. ``vb9`` (``vb0`` a mod parks itself)

Returns
-------
List[:class:`str`]
    The registers, in that order
        )doc")
        .def_static("slotWithPrefix", &AGRC::WWMIParser::slotWithPrefix, py::arg("obj"), py::arg("prefix"), R"doc(
The number a slot's mod object names under 'prefix': ``("", <prefix><n>)`` is ``n``, for digits only -- with
:attr:`WWMINames.SlotPrefix`, the slot a ``componentN`` object is

Parameters
----------
obj: Tuple[:class:`str`, :class:`str`]
    The mod object

prefix: :class:`str`
    The slot prefix, eg. ``component``

Returns
-------
Optional[:class:`int`]
    The number, or ``None`` for any other mod object
        )doc")
        .def_property_readonly_static("ThumbprintSize", [](py::object) { return AGRC::WWMIParser::ThumbprintSize; },
            py::doc(":class:`int`: The side, in pixels, of the thumbprint a mod's texture is compared to the game's at (:meth:`TexThumbprint.identifyFile`)"))
        .def_property_readonly_static("IdentityMin", [](py::object) { return AGRC::WWMIParser::IdentityMin; },
            py::doc(":class:`float`: The least score a mod's texture needs against a game texture's thumbprint to BE that texture"))
        .def_property_readonly_static("IdentityGap", [](py::object) { return AGRC::WWMIParser::IdentityGap; },
            py::doc(":class:`float`: The highest score the runner-up may have for the best match to stand"));
}


// Bound after initCppIniFile and initCppGraphCollect (bindings.cpp): textureOverrides takes an IniFile and bindsMesh rows, and pybind11 bakes a def()'s signature when it is registered
void initCppMigotoParserLate(pybind11::module_ &m) {
    auto cls = py::reinterpret_borrow<py::class_<PyMigotoParser>>(py::type::of<PyMigotoParser>());
    cls
       .def_static("textureOverrides", [](AGRC::IniFile &ini) { return AGRC::TemplateParser::textureOverrides(ini); },
            py::arg("ini"), py::doc(R"doc(The texture overrides of 'ini' (``hash = <a game texture>`` / ``this = Resource...``): per `section`_
with a ``hash``, its first ``this =`` in the `section`_ itself :raw-html:`<br />` :raw-html:`<br />`

Each comes as its hash, lowercased, and the row of its ``this =``: the resource is :attr:`GraphCollect.Row.value`,
and the `section`_'s own ``if`` blocks around it are :attr:`GraphCollect.Row.guards` and
:attr:`GraphCollect.Row.condition`

Parameters
----------
ini: :class:`IniFile`
    The ``.ini`` file

Returns
-------
list[tuple[:class:`str`, :class:`GraphCollect.Row`]]
    The overrides, in the order of the `sections`_)doc"));

    auto gi = py::reinterpret_borrow<py::class_<PyGIMIParser>>(py::type::of<PyGIMIParser>());
    gi
        .def_static("meshKeys", &AGRC::GIMIParser::meshKeys, R"doc(
List[:class:`str`]: The keys whose lines bind a GI mesh (:meth:`bindsMesh`): its vertex
buffers (``vb0``, ``vb1``, ``vb2`` -- a skin's ``vb2`` is its texcoord or blend), its ``ib``, a draw
(:attr:`IniKeywords.DrawCommands`) and the textures of a slot (:meth:`TexRegLayout.registers`, and the register past them, ``ps-t<len(registers())>``, which a mod may write)
        )doc")
       .def_static("bindsMesh", &AGRC::GIMIParser::bindsMesh, py::arg("rows"), py::arg("objs"), R"doc(
Whether any of the mod objects 'objs' has a row of 'rows' at one of the :meth:`meshKeys`: the mod binds some of the
character's mesh -- a buffer, an ``ib``, a draw or a texture of a slot

Parameters
----------
rows: List[:class:`GraphCollect.Row`]
    The rows a collect filed, eg. :meth:`IniParseData.collected` of :attr:`IniParseRows.Objs`

objs: List[Tuple[:class:`str`, :class:`str`]]
    The mod objects of the mesh: the drawn objects and the buffers

Returns
-------
:class:`bool`
    Whether any of them binds a :meth:`meshKeys` key
        )doc")
       .def_static("hashObjects", &AGRC::GIMIParser::hashObjects, R"doc(
The hash type that names each of a GI mesh's shared objects on its own, in order: ``ib`` the shared draw call
(:attr:`GIMISteps.IbObj`), ``blend_vb``, ``position_vb`` and ``texcoord_vb`` its buffers, and ``draw_vb`` its
``VertexLimitRaise`` section (:attr:`GIMISteps.OtherObj`) -- the keys of the hash data table and the object kind each
one is filed as

Returns
-------
List[Tuple[:class:`str`, :class:`str`]]
    ``(hash type, object kind)`` pairs, eg. ``("position_vb", "position")``
        )doc")
       .def_static("ibHashKey", &AGRC::GIMIParser::ibHashKey, R"doc(
:class:`str`: The hash type of a GI mesh's index buffer, ``ib``: the key of its row in the hash data table, and the first
of :meth:`hashObjects`
        )doc")
       .def_static("faceDiffuseHashKey", &AGRC::GIMIParser::faceDiffuseHashKey, R"doc(
:class:`str`: The hash type of a GI character's face diffuse, ``tex_face_diffuse``: the key of its row in the hash data
table. A fix swaps the face's registers by it
        )doc");
    (void)m;
}
