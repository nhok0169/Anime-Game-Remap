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

#include "AGRemapCore/tools/files/FileService.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/model/files/IniSharedState.h"

#include <algorithm>
#include <array>
#include <exception>
#include <fstream>
#include <filesystem>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <regex>
#include <stdexcept>
#include <utility>
#include <variant>

#include "AGRemapCore/constants/FileExt.h"
#include "AGRemapCore/constants/FilePrefixes.h"
#include "AGRemapCore/constants/GameTypeId.h"
#include "AGRemapCore/constants/GlobalIniClassifiers.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/model/files/GIMIApiNormalizer.h"
#include "AGRemapCore/model/iftemplate/ListValue.h"
#include "AGRemapCore/model/strategies/iniFixers/regEdits/RegNewVals.h"
#include "AGRemapCore/model/strategies/iniClassifiers/IniClassifyStats.h"
#include "AGRemapCore/model/strategies/iniFixers/BaseIniFixer.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFixBuilder.h"
#include "AGRemapCore/model/strategies/iniParsers/BaseIniParser.h"
#include "AGRemapCore/model/strategies/iniParsers/IniParseBuilder.h"
#include "AGRemapCore/constants/GlobalIniRemoveBuilders.h"
#include "AGRemapCore/model/strategies/iniRemovers/BaseIniRemover.h"
#include "AGRemapCore/model/strategies/iniRemovers/RemapIniRemover.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFixingContext.h"
#include "AGRemapCore/model/strategies/iniRemovers/IniRemovalContext.h"
#include "AGRemapCore/model/strategies/iniRemovers/IniRemoveBuilder.h"
#include "AGRemapCore/tools/parsing/ParseContext.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    IniFile::IniFile(std::optional<std::string> file, std::string txt, std::optional<std::unordered_set<int>> gameTypeIds,
                      std::optional<std::unordered_set<int>> filteredFromModTypeIds,
                      std::optional<std::unordered_set<int>> forcedFromModTypeIds,
                      std::optional<std::unordered_map<int, ModType>> overrideModTypes,
                      BaseIniClassifier* iniClassifier,
                      std::optional<ParseData> parseData,
                      DownloadMode downloadMode,
                      std::optional<Version> fromVersion,
                      std::optional<Version> toVersion,
                      std::optional<std::unordered_set<int>> filteredToModTypeIds):
        downloadMode(downloadMode),
        fromVersion(std::move(fromVersion)),
        toVersion(std::move(toVersion)),
        filteredToModTypeIds(std::move(filteredToModTypeIds)),
        file_(std::move(file)),
        gameTypeIds_(std::move(gameTypeIds)),
        filteredFromModTypeIds_(std::move(filteredFromModTypeIds)),
        forcedFromModTypeIds_(std::move(forcedFromModTypeIds)),
        overrideModTypes_(overrideModTypes.has_value() ? std::move(*overrideModTypes) : std::unordered_map<int, ModType>()),
        iniClassifier_(iniClassifier != nullptr ? iniClassifier : &GlobalIniClassifiers::classifier()),
        parseData_(std::move(parseData)) {
        // Matches the pure-Python original's own "_setupFileLines" -- a file-backed IniFile isn't
        // read from disk until something actually asks for it (see #readFileLines); a file-less one
        // has no other source of data, so the constructor's 'txt' is used immediately.
        if (!file_.has_value()) {
            setFileTxt(std::move(txt));
        }
    }

    const std::string& IniFile::lineEnding() const {
        return lineEnding_;
    }


    const std::optional<std::string>& IniFile::getFile() const {
        return file_;
    }

    const std::string& IniFile::getFileTxt() const {
        return fileTxt_;
    }

    const std::vector<std::string>& IniFile::getFileLines() const {
        return fileLines_;
    }

    bool IniFile::fileLinesRead() const {
        return fileLinesRead_;
    }

    bool IniFile::isClassified() const {
        return isClassified_;
    }

    const tsl::ordered_map<int, ModType>& IniFile::getModTypes() const {
        return modTypes;
    }

    std::unique_ptr<IniFile> IniFile::sibling(const std::string& file,
                                              std::optional<std::unordered_set<int>> forcedFromModTypeIds) const {
        std::unordered_map<int, ModType> choices(modTypes.begin(), modTypes.end());
        auto other = std::make_unique<IniFile>(file, "", std::nullopt, std::nullopt, std::move(forcedFromModTypeIds),
                                               std::move(choices), nullptr, std::nullopt, downloadMode, fromVersion, toVersion);
        other->classify();
        return other;
    }

    std::unique_ptr<IniFile> IniFile::sibling(const IniFile& other,
                                              std::optional<std::unordered_set<int>> forcedFromModTypeIds) const {
        std::unordered_map<int, ModType> choices(modTypes.begin(), modTypes.end());
        auto result = std::make_unique<IniFile>(other.getFile(), "", std::nullopt, std::nullopt, std::move(forcedFromModTypeIds),
                                                std::move(choices), nullptr, std::nullopt, downloadMode, fromVersion, toVersion);
        result->setFileTxt(other.getFileTxt());
        result->classify();
        return result;
    }

    std::vector<IniFile*> IniFile::linkedInis() const {
        std::vector<IniFile*> result;
        if (sharedState == nullptr || !file_.has_value()) {
            return result;
        }
        for (const std::string& path : sharedState->linked(*file_)) {
            if (IniFile* other = sharedState->file(path)) {
                result.push_back(other);
            }
        }
        return result;
    }

    namespace {
        using VarSection = IfTemplate<std::string, std::string>;

        // The variables a key ASSIGNS -- `$x`, `post $x`, `global persist $x` -- lowercased
        std::vector<std::string> assignedVars(const std::string& key) {
            const std::string text(StringTools::strip(key));
            const std::size_t space = text.rfind(' ');
            const std::string last = space == std::string::npos ? text : text.substr(space + 1);
            return !last.empty() && last[0] == '$' ? IniNamingTools::varsIn(last) : std::vector<std::string>{};
        }

        // Each line of a section with the conditions it sits under (every branch of every enclosing `if` so far)
        template <typename Visit>
        void forEachLine(const VarSection& section, Visit&& visit) {
            std::vector<std::vector<std::string>> open;
            for (const auto& part : section.parts()) {
                if (const auto* pred = dynamic_cast<const IfPredPart*>(part.get())) {
                    if (pred->type == IfPredPartType::If) {
                        open.push_back({pred->src});
                    } else if (pred->type == IfPredPartType::EndIf) {
                        if (!open.empty()) {
                            open.pop_back();
                        }
                    } else if (!open.empty()) {
                        open.back().push_back(pred->src);
                    }
                    continue;
                }
                const auto* content = dynamic_cast<const VarSection::ContentPart*>(part.get());
                if (content == nullptr) {
                    continue;
                }
                std::string conditions;
                for (const auto& level : open) {
                    for (const std::string& src : level) {
                        conditions += src + "\n";
                    }
                }
                for (const auto& [key, value] : content->entries()) {
                    visit(key, value, conditions);
                }
            }
        }
    }

    const std::optional<Z3Predicate>& IniFile::variableBounds() {
        if (variableBounds_.has_value()) {
            return *variableBounds_;
        }

        const auto& templates = getIfTemplates();
        const std::string constants = StringTools::toLower(IniKeywords::Constants);

        // every value written to each variable of this file (lowercased names), and those written something else
        std::map<std::string, std::set<long long>> values;
        std::set<std::string> declared;
        std::set<std::string> unconstrained;
        const auto literal = [](std::string text, long long& out) {
            text = std::string(StringTools::strip(text));
            if (text.empty()) {
                return false;
            }
            std::size_t used = 0;
            try {
                out = std::stoll(text, &used);
            } catch (const std::exception&) {
                return false;
            }
            return used == text.size();
        };

        // every spelling of each variable, as a condition writes it: `$name`, but not `$\ns\name`
        static const std::regex varPattern(R"(\$([A-Za-z_][A-Za-z0-9_]*))");
        std::map<std::string, std::set<std::string>> spellings;
        const auto spell = [&spellings](const std::string& text) {
            for (auto it = std::sregex_iterator(text.begin(), text.end(), varPattern); it != std::sregex_iterator(); ++it) {
                spellings[StringTools::toLower((*it)[1].str())].insert("$" + (*it)[1].str());
            }
        };

        for (const auto& [name, section] : templates) {
            if (section == nullptr) {
                continue;
            }
            const bool isConstants = StringTools::toLower(name) == constants;
            for (const auto& part : section->parts()) {
                if (const auto* pred = dynamic_cast<const IfPredPart*>(part.get())) {
                    spell(pred->src);
                }
            }
            forEachLine(*section, [&](const std::string& key, const std::string& value, const std::string&) {
                spell(key);
                spell(value);
                const std::vector<std::string> vars = assignedVars(key);
                if (vars.empty()) {
                    return;
                }
                const std::string& var = vars.front();
                if (isConstants) {
                    declared.insert(var);
                    if (StringTools::strip(value).empty()) {
                        values[var].insert(0);
                        return;
                    }
                }

                // an empty entry writes nothing: a cycle's blank step (`0,1,`) leaves the variable as it is, and a line with no
                // value (`$x` alone, or `$x =`) is one 3DMigoto ignores
                std::set<long long>& written = values[var];
                std::size_t start = 0;
                while (true) {
                    const std::size_t comma = value.find(',', start);
                    const std::string entry = value.substr(start, comma == std::string::npos ? std::string::npos : comma - start);
                    long long v = 0;
                    if (StringTools::strip(entry).empty()) {
                        // nothing written at this step
                    } else if (!literal(entry, v)) {
                        unconstrained.insert(var);
                        return;
                    } else {
                        written.insert(v);
                    }
                    if (comma == std::string::npos) {
                        break;
                    }
                    start = comma + 1;
                }
            });
        }

        std::optional<Z3Predicate> result;
        for (auto& [var, written] : values) {
            if (unconstrained.count(var) > 0) {
                continue;
            }
            if (declared.count(var) == 0) {
                written.insert(0);
            }
            const Ranges<long long> runs(written);
            for (const std::string& spelling : spellings[var]) {
                Z3Predicate bound = Z3Predicate::valuesOf(z3Ctx_, spelling, runs);
                result = result.has_value() ? (*result & bound) : std::move(bound);
            }
        }

        variableBounds_ = std::move(result);
        return *variableBounds_;
    }

    IniParseData* IniFile::parseDataOf(const ModType& modType) {
        const auto found = builtParsers_.find(modType.modTypeId);
        return found == builtParsers_.end() || found->second == nullptr ? nullptr : &found->second->parseData();
    }

    IniFile::VarState IniFile::varState(const std::set<std::string>& vars) {
        VarState result;
        result.vars = vars;
        const auto& templates = getIfTemplates();

        enum class Kind { Skip, Constants, Present, Key, Trigger };
        const auto kind = [](const std::string& name, const VarSection& section) {
            const std::string lower = StringTools::toLower(name);
            if (lower == StringTools::toLower(IniKeywords::Constants)) {
                return Kind::Constants;
            }
            if (lower == StringTools::toLower(IniKeywords::Present)) {
                return Kind::Present;
            }
            const bool draws = section.firstValMatching([](const std::string& key) {
                return IniNamingTools::sameKey(key, IniKeywords::MatchFirstIndex);
            }).has_value();
            if (draws || StringTools::startsWith(lower, StringTools::toLower(IniKeywords::Resource))) {
                return Kind::Skip;
            }
            return StringTools::startsWith(lower, "key") ? Kind::Key : Kind::Trigger;
        };
        const auto assigns = [&result](const std::string& key) {
            for (const std::string& var : assignedVars(key)) {
                if (result.vars.count(var) > 0) {
                    return true;
                }
            }
            return false;
        };

        // the closure: every variable a line assigning one of 'vars' reads, in its value or an `if` around it
        for (bool grew = true; grew;) {
            grew = false;
            for (const auto& [name, section] : templates) {
                if (section == nullptr) {
                    continue;
                }
                const Kind sectionKind = kind(name, *section);
                if (sectionKind == Kind::Skip || sectionKind == Kind::Constants) {
                    continue;
                }
                forEachLine(*section, [&](const std::string& key, const std::string& value, const std::string& conditions) {
                    if (!assigns(key)) {
                        return;
                    }
                    for (const std::string& var : IniNamingTools::varsIn(value + "\n" + conditions)) {
                        grew |= result.vars.insert(var).second;
                    }
                });
            }
        }

        // a line a section keeps: a declaration of one of 'vars' in [Constants], an assignment of one elsewhere, and
        // what decides when a key or a trigger runs
        std::set<std::string> declared;
        const auto declares = [&result](const std::string& key) {
            const std::vector<std::string> names = IniNamingTools::varsIn(key);
            return names.empty() || result.vars.count(names.back()) == 0 ? std::string() : names.back();
        };
        const auto keeps = [&](Kind sectionKind, const std::string& key) {
            switch (sectionKind) {
                case Kind::Constants:
                    return !declares(key).empty();
                case Kind::Present:
                    return assigns(key);
                case Kind::Key:
                    return assigns(key) || assignedVars(key).empty();
                default: {
                    const std::string lower = StringTools::toLower(std::string(StringTools::strip(key)));
                    return assigns(key) || StringTools::startsWith(lower, IniKeywords::Hash)
                        || StringTools::startsWith(lower, "match_") || StringTools::startsWith(lower, "condition");
                }
            }
        };

        for (const auto& [name, section] : templates) {
            if (section == nullptr) {
                continue;
            }
            const Kind sectionKind = kind(name, *section);
            if (sectionKind == Kind::Skip) {
                continue;
            }

            // read first: only a section that declares or assigns one of 'vars' is copied
            bool holds = false;
            forEachLine(*section, [&](const std::string& key, const std::string&, const std::string&) {
                if (sectionKind == Kind::Constants) {
                    const std::string var = declares(key);
                    if (!var.empty()) {
                        declared.insert(var);
                        holds = true;
                    }
                } else {
                    holds |= assigns(key);
                }
            });
            if (!holds) {
                continue;
            }

            std::unique_ptr<VarSection> copy = section->deepcopy();
            for (auto& part : copy->parts()) {
                auto* content = dynamic_cast<VarSection::ContentPart*>(part.get());
                if (content == nullptr) {
                    continue;
                }
                const std::vector<std::pair<std::string, std::string>> entries = content->entries();
                for (std::size_t i = entries.size(); i-- > 0;) {
                    if (!keeps(sectionKind, entries[i].first)) {
                        content->removeKVPAt(i);
                    }
                }
            }
            copy->removeEmptyBlocks();
            result.sections.push_back(std::move(copy));
        }

        for (const std::string& var : result.vars) {
            if (declared.count(var) == 0) {
                result.undeclared.insert(var);
            }
        }
        return result;
    }

    std::optional<std::string> IniFile::getNamespace() {
        for (const std::string& raw : readFileLines()) {
            const std::string line(StringTools::strip(raw));
            if (line.empty() || line.front() == ';') {
                continue;
            }
            if (line.front() == '[') {
                break;
            }
            const std::size_t eq = line.find('=');
            if (eq != std::string::npos && StringTools::equalsIgnoreCase(std::string(StringTools::strip(line.substr(0, eq))), "namespace")) {
                const std::string value(StringTools::strip(line.substr(eq + 1)));
                if (!value.empty()) {
                    return value;
                }
            }
        }
        return std::nullopt;
    }

    std::vector<std::string> IniFile::loadedInis(const std::filesystem::path& folder, const std::filesystem::path& exclude) {
        std::vector<std::string> result;
        std::error_code error;
        for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
            if (!entry.is_regular_file(error) || (!exclude.empty() && std::filesystem::equivalent(entry.path(), exclude, error))) {
                continue;
            }

            const std::string name = FileService::pathToStr(entry.path().filename());
            if (!StringTools::endsWithIgnoreCase(name, FileExt::Ini) || IniNamingTools::isDisabled(name)
                    || IniNamingTools::isRemapCopyFile(name)) {
                continue;
            }

            result.push_back(FileService::pathToStr(entry.path()));
        }
        std::sort(result.begin(), result.end());
        return result;
    }

    const std::optional<IniFile::ParseData>& IniFile::getParseData() const {
        return parseData_;
    }

    std::optional<IniFile::ParseData>& IniFile::getParseData() {
        return parseData_;
    }

    void IniFile::clearRead(bool eraseSourceTxt) {
        // Matches the pure-Python original's own 'clearRead': for a file-less .ini file, fileTxt_ is
        // the only source of data there is, so it's kept unless the caller explicitly asks for it to
        // go too.
        if (!file_.has_value() && !eraseSourceTxt) {
            return;
        }

        fileLines_.clear();
        fileTxt_.clear();
        fileLinesRead_ = false;
        isFixed = false;

        // WHAT WAS PARSED FROM THAT TEXT GOES WITH IT (2026-10-31). A removal writes the file back and
        // calls this, and a fix in the same run then parsed the sections cached from BEFORE the removal
        // -- the fix it had just removed still in them. A section the new fix declares under a name the
        // old one used then resolved to the OLD declaration (the first one wins), so moving where the
        // fix writes its downloads left every edit of one reading a file the removal had deleted.
        clearParse();
    }

    void IniFile::clearParse() {
        ifTemplatesRead_ = false;
        variableBounds_.reset();

        // Matches the pure-Python original's own "self._iniParser = None" / "self._iniFixer = None"
        // in clear(). Both are bound to this file's now-discarded state, so neither can be reused --
        // the next parse()/fix() builds fresh ones.
        //
        // Order matters, twice over:
        // - a built fixer holds a non-owning pointer into its built parser
        //   (BaseIniFixer::getParser), so the fixers have to go first;
        // - and all of this has to happen BEFORE the sections below are freed. A parser's graphs
        //   borrow those sections, and releasing a strategy does not end it when Python still holds
        //   it (a test or a user reusing one parser across files). clear() is what drops the
        //   graphs, so it runs here, while every section they point at is still alive. Done the
        //   other way round, a Python-built parser kept keep-alive wrappers for freed sections
        //   registered with pybind11 -- see PyIniGraphGroups::releaseDetached.
        builtFixers_.clear();
        for (auto& entry : builtParsers_) {
            if (entry.second != nullptr) {
                entry.second->clear();
            }
        }
        builtParsers_.clear();

        // The last parse's graphs are built from the sections below
        parseData_.reset();
        sectionIfTemplates_.clear();
    }

    void IniFile::clear(bool eraseSourceTxt) {
        clearRead(eraseSourceTxt);

        // again, for a file-less .ini whose text clearRead keeps
        clearParse();

        isMod = false;
        isFixed = false;
        modTypes.clear();
        isClassified_ = false;

        // The pure-Python original's clear() ends with clearModels(), which empties ini.resources
        // and ini.fileDownloads among others. Same thing here -- and see getResources' own danger
        // note on what that does to a resource edit still holding pointers into them.
        clearModels();

        // A fresh context rather than an in-place clear, exactly as the pure-Python original does
        // ("self._z3Ctx = Z3Context()"). Z3Context is move-assignable but not copyable.
        // The IfTemplates hold predicates built against z3Ctx_, and clearParse has dropped them first
        z3Ctx_ = Z3Context();
    }

    BaseIniParser<>* IniFile::getParser(int modTypeId, ModType& modType) {
        // Keyed by the id 'modTypes' filed this ModType under, NOT by ModType::modTypeId -- the
        // constructor's 'overrideModTypes' argument is free to file a ModType under an id its own
        // modTypeId doesn't match (the classify tests rely on exactly that), and the parse data
        // this parser feeds is keyed the same way.
        auto it = builtParsers_.find(modTypeId);
        if (it != builtParsers_.end()) {
            return it->second.get();
        }

        // The equivalent of the pure-Python original's "_getParser" returning None -- a mod type
        // with no builder at all simply contributes nothing.
        if (modType.iniParseBuilder == nullptr) {
            return nullptr;
        }

        // The whole point of holding a builder rather than a parser: 'fromVersion' is this file's
        // own, so two .ini files of the same mod type but different game versions get the parser
        // each one actually needs. Mirrors the original's
        // "iniParseBuilder.build(self, modName = ..., version = self.version)".
        // 'modTypeId' rather than modType.modTypeId: the id this ModType was FILED under, which
        // overrideModTypes is free to make differ -- see this method's own note above.
        std::shared_ptr<BaseIniParser<>> parser =
            modType.iniParseBuilder->build(this, modType.name, fromVersion, modTypeId);
        if (parser == nullptr) {
            return nullptr;
        }

        return builtParsers_.emplace(modTypeId, std::move(parser)).first->second.get();
    }

    const std::vector<std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>>& IniFile::getFixers(int modTypeId, ModType& modType) {
        auto it = builtFixers_.find(modTypeId);
        if (it != builtFixers_.end()) {
            return it->second;
        }

        // Cached even when the answer is "none", so a repeat fix() doesn't re-run the lookup. The
        // empty vector is a legitimate result, not a "not computed yet" marker.
        std::vector<std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>> fixers;

        if (modType.iniFixBuilder != nullptr) {
            // A fixer is built *from the parser*, not from the file -- so a mod type whose parser
            // could not be built gets no fixers either. That mirrors the pure-Python original's
            // '_getFixer', which is guarded on "self._iniParser is not None" for exactly this
            // reason.
            BaseIniParser<>* parser = getParser(modTypeId, modType);
            if (parser != nullptr) {
                // One fixer per target mod: the (fromVersion, fromModName, toVersion) triple is
                // held fixed and the target mod is the axis fanned out over. filteredToModTypeIds
                // narrows which targets are built; std::nullopt means all of them.
                //
                // The filter is held as ids but IniFixBuilder's table is keyed by mod NAME, so it
                // is resolved here rather than there -- id -> name is an exact switch
                // (ModTypeIdTools::getName), whereas name -> id would have to go through the
                // fuzzy, maximal-match findByName. An id no ModTypeId recognizes simply
                // contributes no name, which is what makes it match nothing.
                std::optional<std::unordered_set<std::string>> filteredToModNames;
                if (filteredToModTypeIds.has_value()) {
                    filteredToModNames.emplace();
                    for (int toModTypeId : *filteredToModTypeIds) {
                        std::optional<ModTypeId> resolved = ModTypeIdTools::getEnum(toModTypeId);
                        if (resolved.has_value()) {
                            filteredToModNames->insert(ModTypeIdTools::getName(*resolved));
                        }
                    }
                }

                // 'modTypeId' rather than modType.modTypeId: the id this ModType was FILED under,
                // matching what getParser passes -- see that method's own note on overrideModTypes.
                fixers = modType.iniFixBuilder->buildAll(parser, modType.name, fromVersion, toVersion,
                                                          filteredToModNames, modTypeId);
            }
        }

        return builtFixers_.emplace(modTypeId, std::move(fixers)).first->second;
    }

    std::vector<IniGraphGroup<>> IniFile::parseModType(int modTypeId, ModType& modType) {
        BaseIniParser<>* parser = getParser(modTypeId, modType);
        if (parser == nullptr) {
            return {};
        }

        // No setIniFile here, unlike the earlier shared-parser design: the builder hands back a
        // parser already bound to this file.
        parser->clear();
        return parser->parse();
    }

    IniFile::ParseData& IniFile::parse(bool flushIfTemplates) {
        // Re-read when the cache is cold, exactly as classify()/removeFix()/readIfTemplates()
        // already do -- the pure-Python original got this from its '_readLines' decorator, which
        // sat on every one of these entry points and not just some of them.
        //
        // NOT redundant with the classify() below: a removal writes the file back and then
        // deliberately clears the read state (RemapIniRemover -> IniRemoveContext::clearRead), and
        // that leaves 'isClassified_' TRUE. Without this, an already-classified file that has just
        // been undone gets fixed against EMPTY text, and the fix writes that emptiness over the
        // user's mod -- which is exactly what a real remove-then-fix run did.
        if (!fileLinesRead_) {
            readFileLines();
        }

        if (!isClassified_) {
            classify();
        }

        // Parsing has now happened, even if it finds nothing -- so the result is always a present
        // (if possibly empty) optional afterwards. That present-but-empty state is what stops fix()
        // from re-parsing.
        ParseData& result = parseData_.emplace();

        // The equivalent of the pure-Python original's "if (self.availableType is None): return"
        // -- nothing recognized this .ini file as belonging to any mod, so there's nothing to parse.
        if (modTypes.empty()) {
            return result;
        }

        getIfTemplates(flushIfTemplates);

        // The pure-Python original has exactly one 'availableType' and so parses exactly once; a
        // C++ IniFile can be classified as several ModTypes at once, so each one's own parser runs
        // and its results are keyed by that mod type's id.
        for (auto& entry : modTypes) {
            if (entry.second.iniParseBuilder == nullptr) {
                // That mod type simply contributes no entry, rather than aborting the whole parse.
                continue;
            }

            // tsl::ordered_map hands out const values through its iterators -- it keeps them in a
            // contiguous vector and will not let one be mutated behind the hash index. at() is the
            // mutable accessor, and the strategies below take a ModType&.
            result.emplace(entry.first, parseModType(entry.first, modTypes.at(entry.first)));
        }

        return result;
    }

    std::unordered_map<std::string, std::string> IniFile::fix(bool keepBackup, bool fixOnly, bool hideOrig) {
        // Re-read when the cache is cold, exactly as classify()/removeFix()/readIfTemplates()
        // already do -- the pure-Python original got this from its '_readLines' decorator, which
        // sat on every one of these entry points and not just some of them.
        //
        // NOT redundant with the classify() below: a removal writes the file back and then
        // deliberately clears the read state (RemapIniRemover -> IniRemoveContext::clearRead), and
        // that leaves 'isClassified_' TRUE. Without this, an already-classified file that has just
        // been undone gets fixed against EMPTY text, and the fix writes that emptiness over the
        // user's mod -- which is exactly what a real remove-then-fix run did.
        if (!fileLinesRead_) {
            readFileLines();
        }

        if (!isClassified_) {
            classify();
        }

        std::unordered_map<std::string, std::string> result;
        if (modTypes.empty()) {
            return result;
        }

        // RESTORE THE FILE IF ANYTHING BELOW THROWS.
        //
        // A fix moves the .ini file aside before it writes one (MigotoFixer -> disableIni, which
        // renames it to RemapBKUP<name>.txt and does NOT copy it back), so from that rename until
        // the write there is no .ini file on disk. Any exception in that window -- and the fixers
        // below can throw for a dozen reasons, an unmapped asset among them -- used to leave the
        // user's mod with no .ini at all. That is the same shape as the bug that once emptied every
        // .ini file it touched, and it is not acceptable for a tool people point at their own mods.
        //
        // Restored from memory rather than from the backup: a run with keepBackups off deletes the
        // backup afterwards, and the rename may have overwritten an older one. fileTxt_ is what the
        // fix is working from anyway.
        //
        // The guard fires ONLY while unwinding -- std::uncaught_exceptions() rising between
        // construction and destruction is what distinguishes "thrown past" from "returned
        // normally", so none of the ordinary returns below need to disarm it.
        struct RestoreOnThrow {
            IniFile* ini;
            std::string originalTxt;
            int depth = std::uncaught_exceptions();

            ~RestoreOnThrow() {
                if (std::uncaught_exceptions() > depth) {
                    ini->restoreAfterFailedFix(originalTxt);
                }
            }
        } restoreGuard{this, fileTxt_};

        if (!parseData_.has_value()) {
            parseData_.emplace();
        }

        // Split in two on purpose. A fixer has to be told whether its mod type is the file's first
        // and/or its last (see IniFixingContext) -- the first takes the backup, the last hides the
        // original mod -- and "which mod types actually contribute a fixer" is not knowable without
        // asking every one of them first. So this pass parses and builds, and the pass below fixes.
        //
        // Safe to separate because nothing in the first pass depends on the second: parsing works
        // off the section templates read once up front, not off the file on disk, so a fix moving
        // that file aside or writing next to it cannot change what a later mod type parses.
        //
        // The pointers below are into two unordered_maps that keep growing here, which is fine --
        // std::unordered_map only invalidates *iterators* on rehash, never references to elements.
        using Fixers = std::vector<std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>>;
        std::vector<std::pair<std::vector<IniGraphGroup<>>*, const Fixers*>> pending;

        for (auto& entry : modTypes) {
            int modTypeId = entry.first;
            // See parseData()'s note: at() is tsl::ordered_map's mutable accessor.
            ModType& modType = modTypes.at(entry.first);

            // Reuse this mod type's existing parse data when there is some, otherwise parse it now
            // and cache it, so a later parse()/fix() doesn't redo the work. Done before getFixer()
            // so the parser it binds to is the same one that produced this data.
            auto parsedIt = parseData_->find(modTypeId);
            if (parsedIt == parseData_->end()) {
                getIfTemplates();
                parsedIt = parseData_->emplace(modTypeId, parseModType(modTypeId, modType)).first;
            }

            // One fixer per target mod this source mod fixes to -- Jean, for instance, fixes to both
            // JeanCN and JeanSea, so both run against the same parse data. An empty list is the
            // equivalent of the original's "_getFixer" returning None (no fix builder, no parser to
            // build against, or every target filtered out by filteredToModTypeIds): that mod type
            // simply contributes nothing rather than aborting the whole fix.
            const Fixers& fixers = getFixers(modTypeId, modType);

            bool contributes = false;
            for (const std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>& fixerEntry : fixers) {
                if (fixerEntry.second != nullptr) {
                    contributes = true;
                    break;
                }
            }

            // Left out of 'pending' entirely rather than carried and skipped: a mod type that runs
            // nothing must not be able to claim the file's first or last word.
            if (contributes) {
                pending.emplace_back(&parsedIt->second, &fixers);
            }
        }

        // "First" and "last" are iteration order over an unordered_map, which is arbitrary but
        // stable for a given container, and that is all this needs: the fixers chain over the same
        // file, so which mod type takes the backup and which one hides matters only in that exactly
        // one of them does each.
        //
        // Both flags are per *mod type*, so a mod type fixing to several target mods gives all of
        // its fixers the same answer -- they write to the same path anyway, and the last of them
        // wins there.
        std::size_t pendingCount = pending.size();

        // Shared by every fixer of this .ini file, and the reason two of them no longer erase each
        // other. Each appends its own block and re-renders the lot, so the last one to run produces
        // the complete file and the overwrite below becomes harmless rather than lossy.
        // See IniFixingContext::priorFixBlocks.
        std::unordered_map<std::string, std::string> fixBlocks;

        for (std::size_t i = 0; i < pendingCount; ++i) {
            IniFixingContext fixingCtx(i == 0, i + 1 == pendingCount);
            fixingCtx.priorFixBlocks = &fixBlocks;

            // Label the blocks only when this mod type really does have several targets to tell
            // apart. One target needs no heading -- the credit line above it already names the
            // only mod in the file -- and adding one would change the output of every character
            // that came before Jean.
            fixingCtx.labelTargets = (pending[i].second->size() > 1);

            for (const std::pair<std::string, std::shared_ptr<BaseIniFixer<>>>& fixerEntry : *pending[i].second) {
                if (fixerEntry.second == nullptr) {
                    continue;
                }

                BaseIniFixer<>::FixResult modTypeFix =
                    fixerEntry.second->fix(*pending[i].first, keepBackup, fixOnly, hideOrig, fixingCtx);

                // Combine into the running result. A plain overwrite -- see this method's doc
                // comment on what happens when two fixers target the same file path.
                for (auto& fixEntry : modTypeFix) {
                    result[fixEntry.first] = std::move(fixEntry.second);
                }
            }
        }

        return result;
    }

    std::string IniFile::resourceNamed(const std::string& value) {
        const std::string name = StringTools::toLower(IniNamingTools::removeRefPrefix(std::string(StringTools::strip(value))));
        if (!StringTools::startsWith(name, "resource")) {
            return "";
        }
        for (const auto& entry : getIfTemplates()) {
            if (StringTools::toLower(entry.first) == name) {
                return entry.first;
            }
        }
        return "";
    }


    std::vector<std::string> IniFile::getSectionNames() {
        std::vector<std::string> result;

        // getIfTemplates rather than sectionIfTemplates_ directly: this has to read the file first
        // if it has not been read, exactly as that method does.
        const auto& sections = getIfTemplates();
        result.reserve(sections.size());

        // A tsl::ordered_map, so this really is declaration order -- see getSectionNames' own note.
        for (const auto& entry : sections) {
            result.push_back(entry.first);
        }

        return result;
    }


    IfTemplate<std::string, std::string>* IniFile::getSection(const std::string& name) {
        const auto& sections = getIfTemplates();
        auto it = sections.find(name);

        if (it == sections.end()) {
            return nullptr;
        }

        return it->second.get();
    }


    IfTemplate<std::string, std::string>* IniFile::addSection(const std::string& name,
                                                              std::unique_ptr<IfTemplate<std::string, std::string>> section) {
        // Read first, so adding to an unread file doesn't get overwritten by a later read.
        getIfTemplates();

        IfTemplate<std::string, std::string>* result = section.get();

        auto it = sectionIfTemplates_.find(name);
        if (it != sectionIfTemplates_.end()) {
            // Assigned rather than erased-and-reinserted: tsl::ordered_map keeps an existing key
            // where it already was, which is what "replacing" should mean here.
            it.value() = std::move(section);
            return result;
        }

        sectionIfTemplates_.emplace(name, std::move(section));
        return result;
    }


    void IniFile::removeSection(const std::string& name) {
        getIfTemplates();

        // tsl::ordered_map::erase keeps the surviving keys in order (unlike unordered_erase, which
        // swaps the last one into the hole) -- and that order is load-bearing here.
        sectionIfTemplates_.erase(name);
    }


    const std::vector<std::unique_ptr<IniResource>>& IniFile::getFileDownloads() const {
        return fileDownloads_;
    }


    std::vector<std::unique_ptr<IniResource>>& IniFile::getFileDownloads() {
        return fileDownloads_;
    }


    std::optional<std::string> IniFile::disableIni(bool makeCopy) {
        if (!file_.has_value()) {
            return std::nullopt;
        }

        std::filesystem::path path = FileService::strToPath(*file_);
        std::error_code err;

        if (!std::filesystem::exists(path, err) || err) {
            return std::nullopt;
        }

        // Prefix on the name and a .txt extension, matching FileService.disableFile exactly -- the
        // extension change is what stops a mod loader from reading it as a .ini file at all.
        //
        // strToPath around the assembled name: `parent_path() / <narrow string>` reads it as the
        // ACTIVE CODE PAGE on Windows, so a mod whose .ini has a non-Latin name was backed up under
        // a mojibake one (`RemapBKUPmod-è‡ªåŠ¨ç”Ÿæˆ.txt` for `mod-自动生成.ini`). It worked only
        // because IniFileRemoveContext::removeBackup mangled it identically -- see its own note.
        std::filesystem::path backup = path.parent_path() / FileService::strToPath(
            FilePrefixes::BackupFilePrefix + FileService::pathToStr(path.stem()) + FileExt::Txt);

        std::filesystem::rename(path, backup, err);
        if (err) {
            return std::nullopt;
        }

        if (makeCopy) {
            std::filesystem::copy_file(backup, path, std::filesystem::copy_options::overwrite_existing, err);
        }

        return FileService::pathToStr(backup);
    }


    void IniFile::restoreAfterFailedFix(const std::string& originalTxt) noexcept {
        if (!file_.has_value()) {
            return;
        }

        try {
            // write() re-applies the file's own line ending, so this puts the bytes back the way
            // they were rather than the way readFromDisk normalized them.
            write(originalTxt);
        } catch (...) {
            // Called during unwinding; there is nothing better to do than let the original
            // exception carry on to RemapService, which reports the file as skipped.
        }
    }


    const std::vector<std::unique_ptr<IniResource>>& IniFile::getResources() const {
        return resources_;
    }


    std::vector<std::unique_ptr<IniResource>>& IniFile::getResources() {
        return resources_;
    }


    const std::vector<std::shared_ptr<IniGroupedResource>>& IniFile::getGroupedResources() const {
        return groupedResources_;
    }


    std::vector<std::shared_ptr<IniGroupedResource>>& IniFile::getGroupedResources() {
        return groupedResources_;
    }


    void IniFile::clearModels() {
        resources_.clear();
        fileDownloads_.clear();
        groupedResources_.clear();
    }


    std::vector<std::string> IniFile::getReferencedFolders() const {
        // Insertion-ordered rather than an unordered_set: the pure-Python original uses an
        // OrderedSet here, and the result feeds a user-facing listing of the folders a mod
        // touches -- a shuffled one would read as nondeterministic output.
        std::vector<std::string> result;
        std::unordered_set<std::string> seen;

        auto addFolder = [&result, &seen](const std::string& filePath) {
            // Every path here is already absolute -- IniResource's constructor resolves both
            // 'srcPath' and 'fixedPath' against the .ini file's own folder -- so no second
            // resolution is needed.
            std::string folder = FileService::parentOf(filePath);
            if (seen.insert(folder).second) {
                result.push_back(std::move(folder));
            }
        };

        auto addResource = [&addFolder](const IniResource& resource) {
            addFolder(resource.srcPath);

            // Unlike the pure-Python original, a resource that has a *fixed* side reports that
            // folder too -- the fix writes files there, so the remap's folder walk has to be
            // able to reach it even when nothing else points at it.
            const IniFixResource* fixResource = dynamic_cast<const IniFixResource*>(&resource);
            if (fixResource != nullptr) {
                addFolder(fixResource->fixedPath);
            }
        };

        auto addFrom = [&addResource](const std::vector<std::unique_ptr<IniResource>>& resources) {
            for (const std::unique_ptr<IniResource>& resource : resources) {
                if (resource != nullptr) {
                    addResource(*resource);
                }
            }
        };

        addFrom(resources_);
        addFrom(fileDownloads_);

        // A group's members are real resources with real paths, so they count the same way --
        // through memberResources(), which is the only way to see the members of a group built
        // from Python.
        for (const std::shared_ptr<IniGroupedResource>& group : groupedResources_) {
            if (group == nullptr) {
                continue;
            }

            for (const IniResource* member : group->memberResources()) {
                addResource(*member);
            }
        }

        return result;
    }


    Z3Context* IniFile::getZ3Ctx() {
        return &z3Ctx_;
    }


    namespace {
        // the section of 'ini' carrying every key of 'identity' -- see IniFile::adoptions
        std::string sectionCarrying(IniFile& ini, const IniFile::Identity& identity) {
            if (identity.empty()) {
                return std::string();
            }
            for (const auto& [name, section] : ini.getIfTemplates()) {
                if (section == nullptr) {
                    continue;
                }
                const bool carries = std::all_of(identity.begin(), identity.end(), [&section](const auto& kvp) {
                    const std::optional<std::string> val = section->firstVal(kvp.first);
                    return val.has_value() && StringTools::equalsIgnoreCase(StringTools::strip(*val), StringTools::strip(kvp.second));
                });
                if (carries) {
                    return name;
                }
            }
            return std::string();
        }

        std::set<std::string> reachedFrom(IniFile& ini, const std::string& root) {
            std::set<std::string> names;
            auto graph = ini.sectionGraph(root);
            for (const auto& entry : graph.sections()) {
                names.insert(entry.first);
            }
            return names;
        }

        // whether no section reached from 'root' is named in 'other' too
        bool movableTo(IniFile& ini, const std::string& root, IniFile& other) {
            const auto& theirs = other.getIfTemplates();
            for (const std::string& name : reachedFrom(ini, root)) {
                if (theirs.find(name) != theirs.end()) {
                    return false;
                }
            }
            return true;
        }

        // IniFile::adoptions of 'adopter' among the files 'linked' to it
        std::vector<IniFile::Adoption> adoptionsAmong(IniFile& adopter, const std::vector<IniFile*>& linked,
                                                      const std::vector<IniFile::Identity>& identities,
                                                      const IniFile::BindsBuffers& bindsBuffers) {
            std::vector<IniFile::Adoption> found;
            if (!bindsBuffers || !bindsBuffers(adopter)) {
                return found;
            }
            std::set<std::string> taken;
            for (std::size_t i = 0; i < identities.size(); ++i) {
                if (identities[i].empty() || !sectionCarrying(adopter, identities[i]).empty()) {
                    continue;
                }
                for (IniFile* sibling : linked) {
                    const std::string root = sectionCarrying(*sibling, identities[i]);
                    if (root.empty() || !sibling->getFile().has_value() || bindsBuffers(*sibling) || !movableTo(*sibling, root, adopter)) {
                        continue;                           // a file drawing the buffers itself keeps its objects
                    }
                    const std::set<std::string> names = reachedFrom(*sibling, root);
                    if (std::any_of(names.begin(), names.end(), [&taken](const std::string& n) { return taken.count(n) != 0; })) {
                        continue;
                    }
                    taken.insert(names.begin(), names.end());
                    auto copy = std::make_shared<IniFile::GraphCopy>(sibling->copyGraph(root));
                    // a copied resource's file is named from THIS file's folder -- a linked .ini may sit anywhere
                    if (FileService::pathKey(sibling->getFolder()) != FileService::pathKey(adopter.getFolder())) {
                        for (auto& resource : copy->resources) {
                            for (auto& [key, value] : resource.second) {
                                if (StringTools::equalsIgnoreCase(key, IniKeywords::Filename) && !value.empty()) {
                                    const std::string file = FileService::absPathOfRelPath(FileService::iniPathToRel(value), sibling->getFolder());
                                    value = FileService::pathToIniStr(FileService::strToPath(FileService::getRelPath(file, adopter.getFolder())));
                                }
                            }
                        }
                    }
                    found.push_back(IniFile::Adoption{i, std::move(copy), sibling});
                    break;
                }
            }
            return found;
        }
    }


    std::optional<std::vector<std::pair<std::string, std::string>>> IniFile::resourceKVPs(const std::string& binding,
                                                                                           const Resources& elsewhere) {
        const std::string declared = resourceNamed(binding);
        if (!declared.empty()) {
            std::vector<std::pair<std::string, std::string>> kvps;
            for (const auto& part : getIfTemplates().at(declared)->parts()) {
                if (const auto* content = dynamic_cast<const IfContentPart<std::string, std::string>*>(part.get()); content != nullptr) {
                    for (const auto& kvp : content->entries()) {
                        kvps.emplace_back(kvp.first, std::string(StringTools::strip(kvp.second)));
                    }
                }
            }
            return kvps;
        }
        const std::string name = IniNamingTools::boundResource(binding);
        for (const auto& [other, kvps] : elsewhere) {
            if (!name.empty() && StringTools::equalsIgnoreCase(other, name)) {
                return kvps;
            }
        }
        return std::nullopt;
    }


    std::optional<std::string> IniFile::resourcePath(const std::string& binding, const Resources& elsewhere) {
        const std::string value(StringTools::strip(binding));
        if (value.empty() || StringTools::equalsIgnoreCase(value, IniKeywords::Null)) {
            return std::nullopt;
        }
        const auto kvps = resourceKVPs(value, elsewhere);
        if (!kvps.has_value()) {
            return std::nullopt;
        }
        for (const auto& [key, val] : *kvps) {
            if (StringTools::equalsIgnoreCase(key, IniKeywords::Filename)) {
                const std::string file(StringTools::strip(val));
                return file.empty() ? std::nullopt : std::optional<std::string>(FileService::absPathOfRelPath(file, getFolder()));
            }
        }
        return std::nullopt;
    }


    std::vector<IniFile::Adoption> IniFile::adoptions(const std::vector<Identity>& identities, const BindsBuffers& bindsBuffers) {
        return adoptionsAmong(*this, linkedInis(), identities, bindsBuffers);
    }


    std::vector<std::size_t> IniFile::givenAway(const std::vector<Identity>& identities, const BindsBuffers& bindsBuffers) {
        std::vector<std::size_t> given;
        if (!bindsBuffers || bindsBuffers(*this)) {
            return given;
        }
        // exactly what a linked file's adoptions take from this one (this file by its path: a linked file may hold
        // another IniFile of it)
        const std::optional<std::string> file = getFile();
        if (!file.has_value()) {
            return given;
        }
        const auto key = FileService::pathKey(*file);
        // a linked file is the run's copy, which holds no state of its own: its links are asked of this file's state
        for (IniFile* sibling : linkedInis()) {
            std::vector<IniFile*> theirs;
            for (const std::string& path : sharedState->linked(*sibling->getFile())) {
                if (IniFile* other = sharedState->file(path)) {
                    theirs.push_back(other);
                }
            }
            for (const Adoption& adoption : adoptionsAmong(*sibling, theirs, identities, bindsBuffers)) {
                const std::optional<std::string> from = adoption.source == nullptr ? std::nullopt : adoption.source->getFile();
                if (from.has_value() && FileService::pathKey(*from) == key) {
                    given.push_back(adoption.identity);
                }
            }
        }
        std::sort(given.begin(), given.end());
        given.erase(std::unique(given.begin(), given.end()), given.end());
        return given;
    }


    IniFile::GraphCopy IniFile::copyGraph(const std::string& root, const std::string& resourceSuffix) {
        using Section = IfTemplate<std::string, std::string>;
        GraphCopy result;
        const auto& templates = getIfTemplates();
        auto graph = sectionGraph(root);
        const auto& reached = graph.sections();

        // A value naming a resource of this file: `ref X`, `X`, or a field of `X, Y`
        auto resourceOf = [&templates](const std::string& field) -> std::string {
            const std::string name = IniNamingTools::removeRefPrefix(field);
            auto found = templates.find(name);
            return (found != templates.end() && found->second != nullptr
                    && found->second->firstVal(IniKeywords::Filename).has_value()) ? name : std::string();
        };

        std::map<std::string, std::string> renames;
        std::map<std::string, std::vector<std::pair<std::string, std::string>>> resources;
        for (const auto& entry : templates) {
            if (entry.second == nullptr || reached.find(entry.first) == reached.end()) {
                continue;
            }

            std::unique_ptr<Section> copy = entry.second->deepcopy();
            for (auto& part : copy->parts()) {
                auto* content = dynamic_cast<Section::ContentPart*>(part.get());
                if (content == nullptr) {
                    continue;
                }

                std::vector<std::pair<std::string, RegNewVals<>::NewValSpec>> vals;
                std::set<std::string> renamedKeys;
                for (const auto& [key, value] : content->entries()) {
                    for (const std::string& field : ListValue(value).fields()) {
                        const std::string resource = resourceOf(field);
                        if (resource.empty()) {
                            continue;
                        }
                        if (renames.emplace(resource, resource + resourceSuffix).second) {
                            std::vector<std::pair<std::string, std::string>> kvps;
                            for (const auto& resPart : templates.at(resource)->parts()) {
                                if (const auto* resContent = dynamic_cast<const Section::ContentPart*>(resPart.get())) {
                                    for (const auto& kvp : resContent->entries()) {
                                        kvps.emplace_back(kvp.first, std::string(StringTools::strip(kvp.second)));
                                    }
                                }
                            }
                            resources[resource + resourceSuffix] = std::move(kvps);
                        }
                        if (renamedKeys.insert(key).second) {
                            vals.emplace_back(key, RegNewVals<>::NewVal(RegNewVals<>::OldValProducer(
                                [&renames, &resourceOf](const std::string& old, const ModType*) {
                                    ListValue renamed(old);
                                    for (std::size_t i = 0; i < renamed.size(); ++i) {
                                        const std::string field = *renamed.at(static_cast<long long>(i));
                                        const std::string resource = resourceOf(field);
                                        if (!resource.empty()) {
                                            renamed.set(static_cast<long long>(i),
                                                        field.substr(0, field.size() - resource.size()) + renames.at(resource));
                                        }
                                    }
                                    return renamed.str();
                                })));
                        }
                    }
                }
                if (!vals.empty()) {
                    RegNewVals<>(std::move(vals)).edit(*content, entry.first);
                }
            }
            result.sections.emplace_back(entry.first, std::move(copy));
        }

        result.resources.assign(std::make_move_iterator(resources.begin()), std::make_move_iterator(resources.end()));
        return result;
    }


    IniSectionGraph<std::string, std::string> IniFile::sectionGraph(const std::string& root) {
        std::unordered_map<std::string, IfTemplate<std::string, std::string>*> sections;
        const auto& templates = getIfTemplates();
        sections.reserve(templates.size());
        for (const auto& entry : templates) {
            if (entry.second != nullptr) {
                sections.emplace(entry.first, entry.second.get());
            }
        }

        std::vector<std::string> roots;
        if (sections.count(root) > 0) {
            roots.push_back(root);
        }

        IfTemplateRunConfig<std::string, std::string> runConfig{
            IniKeywords::Run,
            [](const std::string& value) { return value; },
            [](const std::string& name) { return name; }
        };
        return IniSectionGraph<std::string, std::string>(std::move(sections), std::move(roots), std::move(runConfig), true,
                                                         false, &z3Ctx_);
    }


    std::string IniFile::getFolder() const {
        if (!file_.has_value()) {
            return "";
        }

        // The same derivation every core-side context already does for its own iniFolder() -- see
        // IniFileRemoveContext::iniFolder.
        return FileService::parentOf(*file_);
    }


    bool IniFile::getIsMod() const {
        return isMod;
    }


    bool IniFile::getIsFixed() const {
        return isFixed;
    }


    void IniFile::setIsFixed(bool newIsFixed) {
        isFixed = newIsFixed;
    }


    namespace {
        // Merges one remover's removed resources into the caller's collector, keyed by kind.
        // Moved rather than copied: an IniResource is held by unique_ptr, and the remover it came
        // from is about to be dropped.
        void collectRemovedResources(std::unordered_map<std::string, std::vector<std::unique_ptr<IniResource>>>* into,
                                     BaseIniRemover<>* remover) {
            if (into == nullptr || remover == nullptr) {
                return;
            }

            // getRemovedResources is RemapIniRemover's, not BaseIniRemover's -- a remover that is
            // not one simply contributes nothing rather than this being an error.
            RemapIniRemover<>* remapRemover = dynamic_cast<RemapIniRemover<>*>(remover);
            if (remapRemover == nullptr) {
                return;
            }

            for (auto& entry : const_cast<std::unordered_map<std::string, std::vector<std::unique_ptr<IniResource>>>&>(
                     remapRemover->getRemovedResources())) {
                std::vector<std::unique_ptr<IniResource>>& bucket = (*into)[entry.first];
                for (std::unique_ptr<IniResource>& resource : entry.second) {
                    bucket.push_back(std::move(resource));
                }
            }
        }
    }

    std::string IniFile::removeFix(bool parse, bool writeBack, bool readAllIni, bool keepBackups,
                                   std::unordered_map<std::string, std::vector<std::unique_ptr<IniResource>>>* removedResources) {
        // The pure-Python original leans on its own "_readLines" decorator for this, per remover;
        // doing it once up front here is the same guarantee without the decorator machinery.
        if (!fileLinesRead_) {
            readFileLines();
        }

        if (!isClassified_) {
            classify();
        }

        // Nothing ran, so the file's content is whatever it already was.
        std::string result = fileTxt_;

        // Which mod type gets the last word, resolved before the loop rather than inside it. Every
        // pass but that one asks RemapIniRemover's strict question ("is this section mine?"); the last
        // one is handed IniRemovalContext::ignoreModType and sweeps up whatever is still standing --
        // see that member for why the strict rule alone would leave debris behind forever.
        //
        // "Last" is iteration order over an unordered_map, which is arbitrary but stable for a given
        // container, and that is all this needs: the passes chain over the same file, so which one
        // draws the sweep matters only in that exactly one does and it goes last.
        ModType* sweeper = nullptr;
        for (auto& entry : modTypes) {
            if (entry.second.iniRemoveBuilder != nullptr) {
                // See parseData()'s note: at() is tsl::ordered_map's mutable accessor.
                sweeper = &modTypes.at(entry.first);
            }
        }

        // An unclassified file has no mod type to ask, so it falls back to the global builder for
        // one sweeping pass -- the pure-Python original's own "availableType is None" branch in
        // _getRemover. Being the only pass makes it the last one, hence the sweep.
        //
        // Deliberately keyed on "no mod types at all" rather than on "no mod type offered a
        // remover": a ModType whose iniRemoveBuilder was explicitly nulled is saying it has nothing
        // to contribute here, and overriding that with the global remover would be ignoring it.
        if (modTypes.empty()) {
            // Which global builder does that pass. A file the classifier recognized as a mod's but
            // could not attribute to any mod type is precisely what GlobalRemapIniRemover exists for --
            // there is nobody to ask whose a leftover section is, so a remover that never asks is
            // the honest one. Gated on readAllIni as well, per the flag's own doc: without it, the
            // caller is only meant to be touching files it recognized, and this fallback keeps the
            // remover it always had.
            //
            // Both paths sweep either way (the ordinary one is handed IniRemovalContext(true)
            // below), so this picks the class rather than the outcome -- see removeFix's own note.
            const bool useGlobalRemover = isMod && readAllIni;
            const std::shared_ptr<IniRemoveBuilder>& fallback = useGlobalRemover
                ? GlobalIniRemoveBuilders::globalRemoveBuilder()
                : GlobalIniRemoveBuilders::removeBuilder();

            if (fallback == nullptr) {
                return result;
            }

            std::shared_ptr<BaseIniRemover<>> remover = fallback->build(this, "", fromVersion);
            if (remover == nullptr) {
                return result;
            }

            std::string removed = remover->remove(parse, writeBack, IniRemovalContext(true, keepBackups));
            collectRemovedResources(removedResources, remover.get());
            return removed;
        }

        for (auto& entry : modTypes) {
            // That mod type simply contributes nothing, rather than aborting the whole removal.
            if (entry.second.iniRemoveBuilder == nullptr) {
                continue;
            }

            // Built fresh per call rather than cached into a builtRemovers_ map the way parsers
            // and fixers are -- see removeFix's own doc comment. Nothing here reads the remover
            // back afterwards, so there is nothing to keep.
            std::shared_ptr<BaseIniRemover<>> remover =
                entry.second.iniRemoveBuilder->build(this, entry.second.name, fromVersion);
            if (remover == nullptr) {
                continue;
            }

            // The removers chain: each one strips its own mod type's fix out of the same file, so
            // the last one's return value is the file's final content.
            // Only the sweeper deletes the backup, for the same reason only it sweeps: every pass
            // rewrites the SAME file, so letting each one delete the backup would have the first
            // pass throw away the original while later passes were still working from it.
            result = remover->remove(parse, writeBack,
                                     IniRemovalContext(&entry.second == sweeper,
                                                       keepBackups || &entry.second != sweeper));

            // Per pass, not just the last one: each remover only ever reports what IT took, and the
            // passes chain over the same file.
            collectRemovedResources(removedResources, remover.get());
        }

        return result;
    }

    void IniFile::setFileTxt(std::string txt) {
        fileTxt_ = std::move(txt);
        fileLines_.clear();

        // Split fileTxt_ into lines the same way Python's str.splitlines(keepends = True) does --
        // walk the text once, cutting a new line every time a '\n' is found and keeping it attached
        // to the line it ends. A trailing '\n' terminates the last line rather than starting a new,
        // empty one (eg. "abc\n" -> ["abc\n"], not ["abc\n", ""]) -- the loop below naturally does
        // this since it only ever starts a new line when there's still text left to put in it.
        size_t lineStart = 0;
        while (lineStart < fileTxt_.size()) {
            size_t newlinePos = fileTxt_.find('\n', lineStart);
            if (newlinePos == std::string::npos) {
                fileLines_.emplace_back(fileTxt_.substr(lineStart));
                break;
            }

            fileLines_.emplace_back(fileTxt_.substr(lineStart, newlinePos - lineStart + 1));
            lineStart = newlinePos + 1;
        }

        fileLinesRead_ = true;
    }

    std::string IniFile::write(std::optional<std::string> txt) {
        // A file-less .ini file has nowhere to write to, so 'txt' is simply adopted as the new
        // content instead -- the pure-Python original's own first branch.
        if (!file_.has_value()) {
            if (txt.has_value()) {
                setFileTxt(std::move(*txt));
            }

            return fileTxt_;
        }

        // Deliberately NOT routed through setFileTxt: the original only updates its in-memory text
        // on the file-less branch above, so a caller writing an explicit 'txt' to a real path
        // leaves getFileTxt() alone. See this method's own note in the header.
        const std::string& content = txt.has_value() ? *txt : fileTxt_;

        // Binary mode, matching readFromDisk's own -- the newline handling is this class's own
        // business rather than the OS's, so it behaves identically on every platform. What IS put
        // back here is the file's ORIGINAL line ending (see lineEnding_): readFromDisk normalized
        // it away, and writing that normalized text verbatim rewrote every line of a CRLF .ini
        // file as LF.
        std::ofstream out(FileService::strToPath(*file_), std::ios::binary | std::ios::trunc);
        if (!out) {
            throw std::runtime_error("Unable to open file for writing: " + *file_);
        }

        if (lineEnding_ == "\n") {
            out.write(content.data(), static_cast<std::streamsize>(content.size()));
        } else {
            std::string outTxt;
            outTxt.reserve(content.size() + content.size() / 8);

            for (char c : content) {
                if (c == '\n') {
                    outTxt += lineEnding_;
                } else {
                    outTxt.push_back(c);
                }
            }

            out.write(outTxt.data(), static_cast<std::streamsize>(outTxt.size()));
        }
        out.close();

        return content;
    }


    void IniFile::readFromDisk(const std::string& path) {
        std::ifstream file(FileService::strToPath(path), std::ios::binary);
        if (!file) {
            throw std::runtime_error("Unable to open file: " + path);
        }

        std::ostringstream buf;
        buf << file.rdbuf();
        std::string txt = buf.str();

        // Remembered before it is normalized away, so write() can put it back -- see lineEnding_.
        // The FIRST ending in the file decides: a file with mixed endings has no single right
        // answer, and the first is what a reader would call "the file's".
        lineEnding_ = "\n";
        for (size_t i = 0; i < txt.size(); ++i) {
            if (txt[i] == '\n') {
                break;
            }

            if (txt[i] == '\r') {
                lineEnding_ = (i + 1 < txt.size() && txt[i + 1] == '\n') ? "\r\n" : "\r";
                break;
            }
        }

        // Normalize "\r\n"/lone "\r" line endings down to "\n", matching the universal-newline
        // translation Python's text-mode "open(path, 'r')" performs on read -- done manually (rather
        // than relying on the ifstream/OS text-mode behavior above) so this is portable and behaves
        // the same on every platform, not just Windows.
        std::string normalized;
        normalized.reserve(txt.size());
        for (size_t i = 0; i < txt.size(); ++i) {
            char c = txt[i];
            if (c == '\r') {
                normalized.push_back('\n');
                if (i + 1 < txt.size() && txt[i + 1] == '\n') {
                    ++i;
                }
            } else {
                normalized.push_back(c);
            }
        }

        setFileTxt(std::move(normalized));
    }

    const std::vector<std::string>& IniFile::readFileLines() {
        if (file_.has_value()) {
            readFromDisk(*file_);
        }
        return fileLines_;
    }

    std::optional<ModType> IniFile::getModType(int modTypeId) const {
        auto overrideIt = overrideModTypes_.find(modTypeId);
        if (overrideIt != overrideModTypes_.end()) {
            return overrideIt->second;
        }

        // ModTypeIdTools::getModType now takes the raw int directly (no more ModTypeId-enum-only
        // restriction), so a genuinely custom 'modTypeId' (one ModTypeIdTools::getEnum wouldn't
        // recognize) can be resolved via the global registry too now, not just overrideModTypes_
        // above -- as long as it was actually registered there via registerModType.
        return ModTypeIdTools::getModType(modTypeId);
    }

    void IniFile::classify() {
        if (!fileLinesRead_) {
            readFileLines();
        }

        // gameTypeIds_ is kept as plain ints (see the constructor's own doc comment on why) -- the
        // classifier's API only understands real GameTypeIds, so an unrecognized custom id simply
        // can't be expressed there and is dropped here.
        //
        // Dropping every id leaves the filter UNSET rather than empty: an empty set means "no game
        // matches" to the classifier, which would silently classify nothing at all. A caller naming
        // only ids that no GameTypeId recognizes is in exactly the position of a caller naming none
        // -- nothing expressible to narrow by -- and that used to be, and stays, "unfiltered".
        GameTypeIdFilter gameTypeIdEnums = std::nullopt;

        if (gameTypeIds_.has_value()) {
            std::unordered_set<GameTypeId> recognized;

            for (int gameTypeId : *gameTypeIds_) {
                std::optional<GameTypeId> gameTypeIdEnum = GameTypeIdTools::getEnum(gameTypeId);
                if (gameTypeIdEnum.has_value()) {
                    recognized.insert(*gameTypeIdEnum);
                }
            }

            if (!recognized.empty()) {
                gameTypeIdEnums = std::move(recognized);
            }
        }

        modTypes.clear();

        if (forcedFromModTypeIds_.has_value()) {
            bool isFixedResult = false;
            bool isModResult = false;
            iniClassifier_->checkIsFixedMod(fileLines_, &isFixedResult, &isModResult, gameTypeIdEnums);
            isFixed = isFixedResult;
            isMod = isModResult;

            for (int modTypeId : *forcedFromModTypeIds_) {
                std::optional<ModType> modType = getModType(modTypeId);
                if (modType.has_value()) {
                    modTypes.emplace(modTypeId, *modType);
                }
            }

            // Set at each exit rather than up front, so a classifier that throws part-way leaves
            // this false -- an aborted classify hasn't classified anything.
            isClassified_ = true;
            return;
        }

        IniClassifyStats stats = iniClassifier_->classify(fileLines_, gameTypeIdEnums);
        isMod = stats.isMod;
        isFixed = stats.isFixed;

        for (const auto& entry : stats.modType) {
            int modTypeId = entry.first;
            if (filteredFromModTypeIds_.has_value() && !filteredFromModTypeIds_->contains(modTypeId)) {
                continue;
            }

            std::optional<ModType> modType = getModType(modTypeId);
            if (modType.has_value()) {
                modTypes.emplace(modTypeId, *modType);
            }
        }

        // Keyed off the CLASSIFIER's own answer, not off 'modTypes': a .ini file the classifier
        // did recognize, as a mod type 'filteredFromModTypeIds' then rejected, was classified --
        // handing it the fallback would quietly undo the filter the caller asked for. Only a file
        // the classifier recognized as nothing at all falls back. (The forced path returns above
        // and so never reaches here, which is the other half of the same rule.)
        if (stats.modType.empty()) {
            for (int modTypeId : defaultModTypeIds) {
                std::optional<ModType> modType = getModType(modTypeId);
                if (modType.has_value()) {
                    modTypes.emplace(modTypeId, *modType);
                }
            }
        }

        // Mirrors the pure-Python original's own '_isModIni' expression: a filter was supplied and
        // nothing survived it, so this is not a mod of any type the caller cares about -- unless a
        // fallback type stands in, in which case the classifier's own answer is kept.
        if (defaultModTypeIds.empty() && modTypes.empty()
                && filteredFromModTypeIds_.has_value() && !filteredFromModTypeIds_->empty()) {
            isMod = false;
        }

        isClassified_ = true;
    }

    namespace {
        // Trims whitespace from both ends of 'str' -- not a member, just a small local helper;
        // matches the .strip() ConfigParser itself performs on keys and values. Goes through
        // StringTools so that, like Python's str.strip(), Unicode whitespace counts too and no
        // multi-byte character is ever cut in half.
        std::string trim(const std::string& str) {
            return std::string(StringTools::strip(str));
        }

        // NOTE: no key-lowercasing helper here -- IniFile.py sets
        // "self._parser.optionxform=str" to disable ConfigParser's default lowercasing, so keys
        // keep their original case (see parseSectionKVPs below).

        // The parsed KVPs of one content chunk, keyed by KVP key -- every value a duplicated key
        // takes is kept, in encounter order, as (orderInd, value) pairs.
        using SectionKVPs = tsl::ordered_map<std::string, std::vector<std::pair<long long, std::string>>>;

        // One entry in the argument IfTemplate::build expects: either a raw conditional line
        // ("if ...", "else", "endif") or a parsed block of KVPs, tagged with its 1-based line number.
        using RawPart = std::pair<int, std::variant<std::string, SectionKVPs>>;

        /*
         * Parses one section's raw KVP text into the shape IfTemplate::build expects for a content
         * part -- a purpose-built single-pass parser, not a port of Python's ConfigParser.
         *
         * Preserved: blank-line and full-line-comment (';'/'#' prefix) skipping; splitting each line
         * on the first '=' or ':'; trimming whitespace around both key and value; original key CASE
         * (the pure-Python original disables ConfigParser's default key-lowercasing 'optionxform'
         * via "self._parser.optionxform=str", so keys are NOT lowercased here either -- confirmed
         * against the real Python original, not just assumed from ConfigParser's documented
         * default); preserving EVERY value for a duplicate key, in encounter order, as
         * (orderInd, value) pairs sharing one section-wide incrementing counter (the direct C++
         * equivalent of what the pure-Python original's KeepAllDict + "{index}_{value}"-string-
         * encoding trick works around -- this builds the same (index, value) shape natively, with no
         * encode/decode round trip).
         *
         * Not preserved (by explicit user direction -- "you don't have to follow exactly what
         * ConfigParser does... I value speed"): '%'-style interpolation (values are taken literally,
         * so a bare '%' never raises); multi-line continuation lines (moot in practice -- the
         * pure-Python original already strips all leading whitespace from every line before parsing
         * a section, which incidentally neuters ConfigParser's own indentation-based continuation
         * feature anyway); ConfigParser's stricter parse-error behavior (a line with no '='/':'
         * is kept as a key with an empty value here -- see the loop -- rather than aborting the
         * whole section).
         */
        SectionKVPs parseSectionKVPs(const std::string& srcTxt) {
            SectionKVPs result;
            long long orderInd = 0;

            size_t lineStart = 0;
            size_t srcLen = srcTxt.size();

            while (lineStart <= srcLen) {
                size_t newlinePos = srcTxt.find('\n', lineStart);
                std::string rawLine = (newlinePos == std::string::npos) ? srcTxt.substr(lineStart) : srcTxt.substr(lineStart, newlinePos - lineStart);

                std::string line = trim(rawLine);
                if (!line.empty() && line[0] != ';' && line[0] != '#') {
                    size_t delimPos = line.find_first_of("=:");
                    if (delimPos != std::string::npos) {
                        // NOTE: real ConfigParser normally lowercases option (key) names via its
                        // 'optionxform' hook, but IniFile.py explicitly overrides that to the identity
                        // function ("self._parser.optionxform=str") -- so keys keep their original
                        // case here too. Confirmed against the real Python original: 'Filename' stays
                        // 'Filename', it is NOT lowered to 'filename'.
                        std::string key = trim(line.substr(0, delimPos));
                        std::string value = trim(line.substr(delimPos + 1));

                        result[key].emplace_back(orderInd, std::move(value));
                        ++orderInd;
                    } else {
                        // A line with no '=' or ':' delimiter (and not blank/a comment) used to be
                        // silently skipped here, which DROPPED it from every fix: 3dmigoto's
                        // `local $var` declaration is exactly such a line, and every section of a
                        // WWMI mod opens its state guard with one (`local $state_id_0`), so a fix
                        // that lost it left `$state_id_0` undeclared and the skeleton never merged
                        // (2026-09-19). Kept as a KVP whose key is the whole line and whose value is
                        // empty; renderIfContentPart writes an empty-valued KVP back as its key
                        // alone, so the line round-trips byte for byte.
                        result[line].emplace_back(orderInd, std::string());
                        ++orderInd;
                    }
                }

                if (newlinePos == std::string::npos) {
                    break;
                }
                lineStart = newlinePos + 1;
            }

            return result;
        }

        // The in-progress state for the one section readIfTemplates is currently walking. Grouped
        // into a struct purely so finalizeSection below can take it as a single parameter instead of
        // the 6 separate by-reference arguments it would otherwise need.
        struct SectionAccum {
            // The section's name, from its own "[SectionName]" header line.
            std::string name;

            // The index into fileLines_ of that header line itself.
            size_t startInd = 0;

            // The parts completed so far -- conditional lines, and KVP blocks already flushed.
            std::vector<RawPart> rawParts;

            // Content lines seen since the last flush, not yet parsed into a RawPart.
            std::string pendingKvpText;

            // The 1-based line number 'pendingKvpText' starts at.
            size_t pendingStartLineNo = 0;

            // Whether 'pendingKvpText' has had anything appended since the last flush. Distinct from
            // "pendingKvpText is non-empty" -- a run of blank lines appends only "\n"s, which is
            // still a pending chunk that a following conditional line must flush.
            bool hasPending = false;
        };

        // The first declaration of a section name, for a repeat of it -- see IniFile::mergesRepeatedSection.
        // 'rawParts' is kept only for a name whose repeats merge.
        struct FirstDeclaration {
            std::string name;
            size_t startInd = 0;
            std::vector<RawPart> rawParts;
        };

        /*
         * Finishes building the IfTemplate for the section 'accum' has been accumulating, and stores
         * it into 'sectionIfTemplates'. A repeat of a name already read (without regard to case) is
         * read as 3DMigoto reads it: appended to the first declaration when the name merges
         * (IniFile::mergesRepeatedSection), and dropped when it does not.
         * Any still-pending KVP text is flushed first, and -- unlike the mid-scan flush inside
         * readIfTemplates' loop -- only appended if it actually parses to something non-empty
         * (matching the pure-Python original's own "if (currentPart):" check). Resets 'accum's
         * part state afterwards so the next section starts clean.
         *
         * Called once per section boundary as those boundaries are discovered during readIfTemplates'
         * single pass. This replaces what used to be a wholly separate second pass (the old
         * IniFile::buildIfTemplate, which re-walked fileLines_[startInd, endInd) for every section
         * after readIfTemplates had already walked the whole file once just to find those boundaries).
         */
        void finalizeSection(SectionAccum& accum,
                             tsl::ordered_map<std::string, std::unique_ptr<IfTemplate<std::string, std::string>>>& sectionIfTemplates,
                             std::unordered_map<std::string, FirstDeclaration>& firstDeclarations,
                             const std::optional<std::string>& file,
                             Z3Context& z3Ctx) {
            if (!accum.pendingKvpText.empty()) {
                SectionKVPs parsed = parseSectionKVPs(accum.pendingKvpText);
                if (!parsed.empty()) {
                    accum.rawParts.emplace_back(static_cast<int>(accum.pendingStartLineNo), std::move(parsed));
                }
            }

            const auto build = [&file, &z3Ctx](const std::string& name, size_t startInd, const std::vector<RawPart>& rawParts) {
                ParseContext ctx("", file, startInd + 1);
                IfTemplateRunConfig<std::string, std::string> runConfig{
                    IniKeywords::Run,
                    [](const std::string& v) { return v; },
                    [](const std::string& s) { return s; }
                };
                return IfTemplate<std::string, std::string>::build(rawParts, runConfig, name, &ctx, &z3Ctx);
            };

            const bool merges = IniFile::mergesRepeatedSection(accum.name);
            auto [first, isFirst] = firstDeclarations.try_emplace(StringTools::toLower(accum.name));
            if (isFirst) {
                first->second.name = accum.name;
                first->second.startInd = accum.startInd;
                if (merges) {
                    first->second.rawParts = accum.rawParts;
                }
                sectionIfTemplates.emplace(accum.name, build(accum.name, accum.startInd, accum.rawParts));
            } else if (merges) {
                std::vector<RawPart>& merged = first->second.rawParts;
                merged.insert(merged.end(), std::make_move_iterator(accum.rawParts.begin()), std::make_move_iterator(accum.rawParts.end()));
                sectionIfTemplates[first->second.name] = build(first->second.name, first->second.startInd, merged);
            }

            accum.rawParts.clear();
            accum.pendingKvpText.clear();
            accum.hasPending = false;
        }
    }

    bool IniFile::isSectionHeaderLine(const std::string& line) {
        // 3DMigoto's rule (IniHandler.cpp, ParseIniStream): any line starting with '[' is a header,
        // closed or not. Requiring a ']' read a mod's malformed header ("[Textrun = ...ORFix" with
        // the "ureOverride...]" half on the next line) as two KEYS of the section before it, which
        // then took the next section's hash, skip and draw (Lumine11's Nod Krai outfit, 2026-10-20).
        std::string_view rest = StringTools::lstrip(line);
        return rest.starts_with('[');
    }

    bool IniFile::mergesRepeatedSection(const std::string& name) {
        // 3DMigoto's section prefixes (IniHandler.cpp: CommandListSections and RegularSections, the
        // entries flagged as prefixes), compared as it compares them -- by prefix, without regard to case
        static const std::array<std::string, 11> prefixes = {
            "shaderoverride", "shaderregex", "textureoverride", "customshader", "commandlist",
            "builtincustomshader", "builtincommandlist", "resource", "key", "preset", "include"};

        const std::string lower = StringTools::toLower(name);
        return std::none_of(prefixes.begin(), prefixes.end(), [&lower](const std::string& prefix) {
            return StringTools::startsWith(lower, prefix);
        });
    }

    std::string IniFile::getSectionNameFromLine(const std::string& line) {
        // As 3DMigoto: up to the FIRST ']' after the '[', or the rest of the line without one.
        size_t leftPos = line.find('[');
        if (leftPos == std::string::npos) {
            return trim(line);
        }

        size_t rightPos = line.find(']', leftPos + 1);
        if (rightPos == std::string::npos) {
            return trim(line.substr(leftPos + 1));
        }

        return trim(line.substr(leftPos + 1, rightPos - leftPos - 1));
    }

    bool IniFile::isConditionalLine(const std::string& line) {
        std::string_view rest = StringTools::lstrip(line);

        // Checked in the same order as the pure-Python original's own compiled pattern
        // ("endif|else|if|elif") -- order doesn't actually matter for correctness here (none of
        // these 4 keywords is a prefix of another), kept only for easy comparison against that
        // source pattern.
        //
        // IGNORING CASE, as 3DMigoto does (2026-09-22). This compared as written, so a mod writing
        // `ELSE if` / `ENDIF` -- a real CitlaliWhisperofStars one does, throughout -- had those lines
        // parsed as KEYS (`ELSE if $AD1` = `= 2`), every toggle block left open, and every toggled
        // part drawn at once. IfPredPartTypeTools::getType, which types the line once it is found,
        // already lowercased.
        static const std::string keywords[] = {"endif", "else", "if", "elif"};
        const std::string lowered = StringTools::toLower(rest);
        for (const std::string& keyword : keywords) {
            if (StringTools::startsWith(lowered, keyword)) {
                return true;
            }
        }

        return false;
    }

    void IniFile::stripHideOriginalComment(std::string& line) {
        StringTools::eraseAll(line, IniKeywords::HideOriginalComment);
    }

    const tsl::ordered_map<std::string, std::unique_ptr<IfTemplate<std::string, std::string>>>& IniFile::readIfTemplates() {
        if (!fileLinesRead_) {
            readFileLines();
        }

        sectionIfTemplates_.clear();

        bool inSection = false;
        SectionAccum accum;
        std::unordered_map<std::string, FirstDeclaration> firstDeclarations;

        size_t fileLinesLen = fileLines_.size();

        for (size_t i = 0; i < fileLinesLen; ++i) {
            std::string line = fileLines_[i];
            stripHideOriginalComment(line);

            bool isHeader = isSectionHeaderLine(line);

            if (isHeader) {
                if (inSection) {
                    finalizeSection(accum, sectionIfTemplates_, firstDeclarations, file_, z3Ctx_);
                }

                accum.name = getSectionNameFromLine(line);
                accum.startInd = i;
                inSection = true;
                continue;
            }

            if (!inSection) {
                continue;
            }

            bool isConditional = isConditionalLine(line);

            // Mirrors the pure-Python original's own '_processIfTemplate': flushing here is
            // unconditional (even an empty parse result gets appended) -- only the tail flush inside
            // finalizeSection is gated on a non-empty result.
            if (isConditional && accum.hasPending) {
                accum.rawParts.emplace_back(static_cast<int>(accum.pendingStartLineNo), parseSectionKVPs(accum.pendingKvpText));
                accum.pendingKvpText.clear();
                accum.hasPending = false;
            }

            if (isConditional) {
                accum.rawParts.emplace_back(static_cast<int>(i + 1), line);
                continue;
            }

            accum.pendingKvpText += line;
            if (!accum.hasPending) {
                accum.pendingStartLineNo = i + 1;
            }
            accum.hasPending = true;
        }

        if (inSection) {
            finalizeSection(accum, sectionIfTemplates_, firstDeclarations, file_, z3Ctx_);
        }

        // GIMI's newer texture API into the traditional one, so every reader and every fix sees
        // one spelling -- see GIMIApiNormalizer. The PARSED sections only: the file's own text is
        // written back untouched, so an undo restores what the author wrote.
        GIMIApiNormalizer::normalize(sectionIfTemplates_);

        ifTemplatesRead_ = true;
        return sectionIfTemplates_;
    }

    const tsl::ordered_map<std::string, std::unique_ptr<IfTemplate<std::string, std::string>>>& IniFile::getIfTemplates(bool flush) {
        if (!ifTemplatesRead_ || flush) {
            readIfTemplates();
        }
        return sectionIfTemplates_;
    }
}
