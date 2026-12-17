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

// -----------------------------------------------------------------------------
// Standalone regression test for the iniFixers subsystem's plain-C++
// (<std::string, std::string>) instantiation:
//
//   * AGRemapCore::BaseIniFixer  (the parser/.ini binding, and the fix -> fixImpl hop)
//   * AGRemapCore::MigotoFixer     (build the groups, edit them per mod, render and write)
//
// WHY THIS FILE EXISTS: the same reason MigotoParser_test.cpp does -- MigotoFixer is reachable from
// Python (test_GIMIFixer.py covers it there), but only as MigotoFixer<py::object, ...>. Nothing in
// the Python suite instantiates the std::string one, and the pybind11 layer overrides getFix
// outright, so the core's own group-building and prevFixer handover are covered here or nowhere.
//
// It supplies its own IniFixContext (TestIniFixContext below), the same way the pybind11 layer
// supplies PyIniFixContext -- see IniFixContext.h's own note on why a fixer can't just take an
// AGRemapCore::IniFile*.
//
// NOT wired into any build target (core/tests/*.cpp never is). Compile and run it by hand:
//
//   cl /std:c++latest /EHsc /nologo /MD ^
//      /I <core>/include /I <extern>/utf8proc /I <extern>/ordered-map/include ^
//      /I <repo>/cext/z3/include ^
//      MigotoFixer_test.cpp /Fe:test.exe ^
//      /link /NODEFAULTLIB:libcpmt.lib /NODEFAULTLIB:libcmt.lib /NODEFAULTLIB:libucrt.lib ^
//      <repo>/cbuild/src/cpp/core/AGRemapCore.lib ^
//      <repo>/cbuild/utf8proc/utf8proc.lib ^
//      <repo>/cext/z3/lib/libz3.lib ^
//      <repo>/cbuild/curl/lib/libcurl_imp.lib
//
// (build AGRemapCore.lib first: `cd cbuild && ninja AGRemapCore`, and copy cext/z3/bin/libz3.dll,
//  cbuild/curl/lib/libcurl.dll and cbuild/utf8proc/utf8proc.dll next to test.exe before running it)
// -----------------------------------------------------------------------------

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/model/assets/Row.h"
#include "AGRemapCore/model/strategies/iniFixers/MigotoFixer.h"
#include "AGRemapCore/model/strategies/iniFixers/GIMIObjPartFilter.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/model/strategies/iniFixers/IniFixingContext.h"
#include "AGRemapCore/model/strategies/iniFixers/RemapIniFixContext.h"
#include "AGRemapCore/model/strategies/iniParsers/MigotoParser.h"

#include <cstdio>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

using namespace AGRemapCore;

namespace {

int failures = 0;

void check(bool condition, const char* description) {
    if (condition) {
        std::printf("[PASS] %s\n", description);
    } else {
        std::printf("[FAIL] %s\n", description);
        ++failures;
    }
}


using Section = IfTemplate<std::string, std::string>;
using Graph = IniSectionGraph<std::string, std::string>;
using Group = IniGraphGroup<>;
using ModObj = std::pair<std::string, std::string>;
using KVPs = tsl::ordered_map<std::string, std::vector<std::pair<long long, std::string>>>;
using RawPart = std::pair<int, std::variant<std::string, KVPs>>;


IfTemplateRunConfig<std::string, std::string> runConfig() {
    return IfTemplateRunConfig<std::string, std::string>{
        IniKeywords::Run,
        [](const std::string& val) { return val; },
        [](const std::string& name) { return name; }
    };
}


std::unique_ptr<Section> makeSection(const std::string& name, const std::vector<std::pair<std::string, std::string>>& kvps,
                                      Z3Context* z3Ctx) {
    KVPs src;
    long long index = 0;
    for (const auto& kvp : kvps) {
        src[kvp.first].emplace_back(index, kvp.second);
        ++index;
    }

    std::vector<RawPart> rawParts;
    rawParts.emplace_back(0, src);
    return Section::build(rawParts, runConfig(), name, nullptr, z3Ctx);
}


// A minimal, in-memory ".ini file" -- the plain-C++ counterpart of the binding layer's
// PyIniFixContext.
// Deliberately a RemapIniFixContext rather than a bare IniFixContext: addFixBoilerPlate is the one
// method on the interface a plain C++ caller does *not* have to write for itself, and the fix this
// file checks should be the one this software really ships.
class TestIniFixContext: public RemapIniFixContext<std::string, std::string> {
    public:
        std::optional<std::string> typeName = "Raiden";
        std::string path = "C:/Mods/TestMod/CuteLittleEi.ini";
        bool hasPath = true;
        bool existsOnDisk = false;
        std::string txt = "; the original .ini file\n";
        std::vector<std::string> mods{"Raiden"};

        // What the fix did, recorded rather than done.
        std::unordered_map<std::string, std::string> written;
        std::vector<std::string> logs;
        bool hidOriginalSections = false;
        bool disabledIni = false;
        bool isFixed = false;

        bool hasIni() const override { return true; }
        std::vector<std::string> modsToFix() const override { return mods; }

        std::optional<std::string> fixedFilePath(std::size_t groupInd) const override {
            if (!hasPath) {
                return std::nullopt;
            }
            if (groupInd == 0) {
                return path;
            }
            return path + ".RemapFix" + std::to_string(groupInd);
        }

        bool fixedFileExists() const override { return existsOnDisk; }
        std::string fileTxt() const override { return txt; }
        void setFileTxt(std::string newTxt) override { txt = std::move(newTxt); }
        std::unordered_set<std::string> hiddenSectionNames;

        // Records, then hands over to RemapIniFixContext's own implementation -- the commenting is
        // core's job now, and this test asserts on what that produced rather than on a stand-in.
        void hideOriginalSections(const std::unordered_set<std::string>& sectionNames) override {
            hidOriginalSections = true;
            hiddenSectionNames = sectionNames;
            RemapIniFixContext<std::string, std::string>::hideOriginalSections(sectionNames);
        }

        void disableIni() override { disabledIni = true; }
        void log(const std::string& message) override { logs.push_back(message); }

        std::optional<std::string> modTypeName() const override { return typeName; }

        void writeFixedFile(const std::string& filePath, const std::string& content) override {
            written[filePath] = content;
        }

        void setIsFixed(bool newIsFixed) override { isFixed = newIsFixed; }

        std::unique_ptr<GraphGroups> makeGraphGroups() override {
            // One storage vector per call, kept alive for this context's lifetime -- an
            // IniGraphGroupsVec is only a *view* over a caller-owned vector.
            groupStorages_.push_back(std::make_unique<std::vector<Group>>());
            return std::make_unique<IniGraphGroupsVec<std::string, std::string>>(*groupStorages_.back(), runConfig());
        }

    private:
        std::deque<std::unique_ptr<std::vector<Group>>> groupStorages_;
};


// Records which mods it was run for, and hands the groups straight back.
class SpyGroupEdit: public BaseIniGraphGroupEdit<> {
    public:
        std::vector<std::string> calls;

        GraphGroups& edit(GraphGroups& graphGroups, const ModType* modType, const std::string& modName) override {
            (void)modType;
            calls.push_back(modName);
            return graphGroups;
        }
};


MigotoFixer<>::FixerConfig fixerConfig() {
    MigotoFixer<>::FixerConfig result{};
    // Just the header line -- what a section really looks like belongs to the pybind11 layer's own
    // IfTemplate.toStr, and none of these assertions care about the body.
    result.sectionToStr = [](Section& section, const std::string& linePrefix, bool) {
        return linePrefix + "[" + section.name + "]";
    };
    return result;
}


// How many graphs makeParsedGroup puts in its group. Named so the assertions that just count them
// don't have to be edited every time a case is added below.
constexpr std::size_t parsedGraphCount = 4;


// One group holding four named, empty-ish graphs -- stands in for what MigotoParser::parse hands back.
Group makeParsedGroup(TestIniFixContext& ctx, Z3Context& z3Ctx,
                       std::vector<std::unique_ptr<Section>>& sectionStorage) {
    (void)ctx;
    Group group;

    // 'blend' is the original mod's own; the Download one and the two carrying the 'remap'
    // keyword are all things this software wrote, and must never be hidden.
    for (const ModObj& modObj : {ModObj("", "blend"), ModObj(IniGraphModObjKeywords::Download, "testPosition"),
                                  ModObj("", "blendRemapBlend"), ModObj("someRemapComp", "texcoord")}) {
        std::string sectionName = "TextureOverride" + modObj.second;
        sectionStorage.push_back(makeSection(sectionName, {{"vb1", "ResourceFoo"}}, &z3Ctx));

        std::unordered_map<std::string, Section*> sections{{sectionName, sectionStorage.back().get()}};
        group.addGraph(modObj, std::make_unique<Graph>(sections, std::vector<std::string>{sectionName},
                                                        runConfig(), true, false, &z3Ctx));
    }

    return group;
}


// ---------------------------------------------------------------------------------------
// BaseIniFixer
// ---------------------------------------------------------------------------------------

void testBaseIniFixer() {
    std::printf("\n--- BaseIniFixer ---\n");

    BaseIniParser<> parser(nullptr);
    BaseIniFixer<> fixer(&parser);

    check(fixer.getParser() == &parser, "a fixer remembers the parser it was constructed with");
    check(fixer.getIniFile() == nullptr, "an unbound parser means an unbound .ini file");

    BaseIniFixer<> unbound;
    check(unbound.getParser() == nullptr, "a fixer can be constructed with no parser at all");

    unbound.setParser(&parser);
    check(unbound.getParser() == &parser, "setParser rebinds a fixer");

    BaseIniFixer<>::ParseData empty;
    check(fixer.fix(empty).empty(), "the base fixer fixes nothing");
}


// ---------------------------------------------------------------------------------------
// MigotoFixer::getFix
// ---------------------------------------------------------------------------------------

void testGetFix() {
    std::printf("\n--- MigotoFixer::getFix ---\n");

    Z3Context z3Ctx;
    TestIniFixContext ctx;
    std::vector<std::unique_ptr<Section>> sections;

    MigotoFixer<>::ParseData parseData;
    parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));

    SpyGroupEdit edit;
    MigotoFixer<> fixer(nullptr, &ctx, {&edit}, std::nullopt, nullptr, fixerConfig());

    check(fixer.graphGroups() == nullptr, "a fresh fixer holds no groups");
    check(fixer.getModsToFix() == std::vector<std::string>{"Raiden"},
          "with no explicit modsToFix, the .ini file's own list is used");

    MigotoFixer<>::FixTargets targets = fixer.getFix(parseData, false);

    check(fixer.graphGroups() != nullptr && fixer.graphGroups()->size() == 1, "getFix builds exactly one group");
    check(fixer.graphGroups()->graphCount(0) == parsedGraphCount, "the group holds every graph the parse data had");
    check(fixer.graphGroups()->getGraph(0, ModObj("", "blend")) != parseData[0].getGraph(ModObj("", "blend")),
          "the fixer's graphs are copies, so editing them leaves the parse data alone");
    check(fixer.graphGroups()->getGraph(0, ModObj(IniGraphModObjKeywords::Download, "testPosition")) != nullptr,
          "a download resource graph keeps its ('download', name) key through the copy");

    check(edit.calls == std::vector<std::string>{"Raiden"}, "each edit runs once per mod being fixed to");
    check(targets.size() == 1 && targets[0].has_value() && *targets[0] == ctx.path,
          "the only group is written back over the .ini file itself");

    // explicit modsToFix wins over the .ini file's own
    edit.calls.clear();
    fixer.modsToFix = std::vector<std::string>{"JeanCN", "JeanSea"};
    fixer.getFix(parseData, false);
    check(edit.calls == (std::vector<std::string>{"JeanCN", "JeanSea"}),
          "an explicit modsToFix replaces the .ini file's own list");

    // onlyEditObjGraphs stops before working out destinations
    edit.calls.clear();
    check(fixer.getFix(parseData, true).empty(), "onlyEditObjGraphs returns no destinations");
    check(fixer.graphGroups() != nullptr && fixer.graphGroups()->size() == 1,
          "onlyEditObjGraphs still leaves the edited groups behind");

    fixer.clear();
    check(fixer.graphGroups() == nullptr, "clear drops the groups");
}


void testPrevFixer() {
    std::printf("\n--- MigotoFixer::prevFixer ---\n");

    Z3Context z3Ctx;
    TestIniFixContext ctx;
    std::vector<std::unique_ptr<Section>> sections;

    MigotoFixer<>::ParseData parseData;
    parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));

    SpyGroupEdit prevEdit;
    SpyGroupEdit ownEdit;
    MigotoFixer<> prev(nullptr, &ctx, {&prevEdit}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
    MigotoFixer<> fixer(nullptr, &ctx, {&ownEdit}, std::vector<std::string>{"Raiden"}, &prev, fixerConfig());

    fixer.getFix(parseData, false);

    check(prevEdit.calls == std::vector<std::string>{"Raiden"}, "the previous fixer runs its own edit pass first");
    check(ownEdit.calls == std::vector<std::string>{"Raiden"}, "this fixer then runs its own over the same groups");
    check(fixer.graphGroups() != nullptr && fixer.graphGroups()->graphCount(0) == parsedGraphCount,
          "this fixer ends up holding the groups");
    check(prev.graphGroups() == nullptr, "the previous fixer is left empty after handing them over");
}


// ---------------------------------------------------------------------------------------
// MigotoFixer::fix
// ---------------------------------------------------------------------------------------

void testFix() {
    std::printf("\n--- MigotoFixer::fix ---\n");

    Z3Context z3Ctx;
    TestIniFixContext ctx;
    std::vector<std::unique_ptr<Section>> sections;

    MigotoFixer<>::ParseData parseData;
    parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));

    std::string originalTxt = ctx.txt;
    MigotoFixer<> fixer(nullptr, &ctx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());

    MigotoFixer<>::FixResult result = fixer.fix(parseData);

    check(result.size() == 1 && result.count(ctx.path) == 1, "the fix is keyed by the .ini file's own path");
    check(ctx.written.size() == 1 && ctx.written.count(ctx.path) == 1, "and is actually written there");
    check(ctx.written.at(ctx.path) == result.at(ctx.path), "what was written is what was returned");

    const std::string& content = ctx.written.at(ctx.path);
    check(content.rfind(originalTxt, 0) == 0, "the .ini file's own text leads the result");
    check(content.find("; --------------- Raiden Remap ---------------") != std::string::npos,
          "RemapIniFixContext's real boilerplate header is included");
    check(content.find("Albert Gold#2696") != std::string::npos, "and its credit line");
    check(content.find("[TextureOverrideblend]") != std::string::npos, "every graph in the group is rendered into it");
    check(content.find("[TextureOverridetestPosition]") != std::string::npos,
          "including the download resource graphs");

    check(ctx.isFixed, "the .ini file is marked as fixed");
    check(fixer.fixedContents().size() == 1 && fixer.fixedContents()[0] == content,
          "fixedContents mirrors what was written, per group");

    check(fixer.groupToStr(0).find("[TextureOverrideblend]") != std::string::npos,
          "groupToStr renders the group on its own, without boilerplate or source");
}


// ---------------------------------------------------------------------------------------
// RemapIniFixContext -- the boilerplate a fix is wrapped in
// ---------------------------------------------------------------------------------------

// A RemapIniFixContext with nothing but a mod type name -- every other method on the interface is
// stubbed out, since none of them takes part in building the boilerplate.
class BoilerPlateCtx: public RemapIniFixContext<std::string, std::string> {
    public:
        using RemapIniFixContext<std::string, std::string>::RemapIniFixContext;

        std::optional<std::string> typeName;

        std::optional<std::string> modTypeName() const override { return typeName; }

        bool hasIni() const override { return true; }
        std::vector<std::string> modsToFix() const override { return {}; }
        std::optional<std::string> fixedFilePath(std::size_t) const override { return std::nullopt; }
        bool fixedFileExists() const override { return false; }
        std::string fileTxt() const override { return ""; }
        void setFileTxt(std::string) override {}
        void hideOriginalSections(const std::unordered_set<std::string>&) override {}
        void disableIni() override {}
        void log(const std::string&) override {}
        void writeFixedFile(const std::string&, const std::string&) override {}
        void setIsFixed(bool) override {}
        std::unique_ptr<GraphGroups> makeGraphGroups() override { return nullptr; }
};


void testRemapBoilerPlate() {
    std::printf("\n--- RemapIniFixContext::addFixBoilerPlate ---\n");

    // The three expected strings below are what the real pure-Python IniFile.addFixBoilerPlate
    // produces for the same three mod type names -- captured from it, not written by hand. This is
    // the whole point of the class: a fix a plain C++ caller writes has to be one
    // RemapIniRemover can find again, and that means matching to the byte.
    BoilerPlateCtx named;
    named.typeName = "Raiden";
    check(named.addFixBoilerPlate("FIXBODY") == "; --------------- Raiden Remap ---------------\n; Raiden remapped by Albert Gold#2696 and NK#1321. If you used it to remap your Raiden mods pls give credit for \"Albert Gold#2696\" and \"Nhok0169\"\n; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support\n\nFIXBODY\n\n; --------------------------------------------",
          "a classified .ini file's boilerplate matches the pure-Python original's, to the byte");

    BoilerPlateCtx unclassified;
    check(unclassified.addFixBoilerPlate("FIXBODY") == "; --------------- GI Remap ---------------\n; Mod remapped by Albert Gold#2696 and NK#1321. If you used it to remap your mods pls give credit for \"Albert Gold#2696\" and \"Nhok0169\"\n; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support\n\nFIXBODY\n\n; ----------------------------------------",
          "so does an unclassified one's -- 'GI' in the heading, 'Mod' in the credit");

    BoilerPlateCtx emptyName;
    emptyName.typeName = "";
    // An empty name is a real name, not a missing one: only "never classified" hits the fallbacks,
    // which is what the original's own `is None` checks do.
    check(emptyName.addFixBoilerPlate("FIXBODY") == "; --------------- Remap ---------------\n; remapped by Albert Gold#2696 and NK#1321. If you used it to remap your mods pls give credit for \"Albert Gold#2696\" and \"Nhok0169\"\n; Thank nguen#2011 SilentNightSound#7430 HazrateGolabi#1364 for support\n\nFIXBODY\n\n; -------------------------------------",
          "an empty mod type name is a name, not a missing one");

    check(named.getFixHeader() == "; --------------- Raiden Remap ---------------", "the header is the heading, opened");
    check(named.getFixFooter() == "\n\n; " + std::string(named.getFixHeader().size() - 2, '-'),
          "and the footer closes to exactly the width the header opened to, after a blank line");

    BoilerPlateCtx overridden("; MY HEADER", "\n; MY FOOTER");
    overridden.typeName = "Raiden";
    check(overridden.getFixHeader() == "; MY HEADER" && overridden.getFixFooter() == "\n; MY FOOTER",
          "an explicitly given header/footer is used verbatim");
    check(overridden.addFixBoilerPlate("FIXBODY") == "; MY HEADER" + named.getFixCredit() + "\n\nFIXBODY\n; MY FOOTER",
          "...including in the boilerplate, whose credit is still the shipped one");

    BoilerPlateCtx headerOnly("; MY HEADER");
    check(headerOnly.getFixFooter() == unclassified.getFixFooter(),
          "overriding only the header leaves the default footer alone");

    BoilerPlateCtx dirty;
    dirty.typeName = "Rai\nden\tX";
    check(dirty.getFixHeader().find("RaidenX") != std::string::npos
              && dirty.getFixHeader().find('\n') == std::string::npos
              && dirty.getFixHeader().find('\t') == std::string::npos,
          "newlines and tabs are stripped out of the name -- this all lives inside a ';' comment");
}


void testFixNoPath() {
    std::printf("\n--- MigotoFixer::fix (no file path) ---\n");

    // Where a fix is WRITTEN and what it is KEYED BY are two separate decisions, and only
    // the first can be unanswerable. An .ini file built from raw text has nowhere to write,
    // but its fix still exists -- fixKey falls back to the group index. This used to come
    // back empty, with the fix produced and then dropped for want of a key.

    Z3Context z3Ctx;
    TestIniFixContext ctx;
    ctx.hasPath = false;
    std::vector<std::unique_ptr<Section>> sections;

    MigotoFixer<>::ParseData parseData;
    parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));

    MigotoFixer<> fixer(nullptr, &ctx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
    MigotoFixer<>::FixResult result = fixer.fix(parseData);

    check(result.size() == 1, "a pathless .ini file still contributes its fix to the result");
    check(result.count("0") == 1, "...keyed by the group index, there being no path to key it by");
    check(!result.at("0").empty(), "...and that entry has real content");
    check(ctx.written.empty(), "but nothing is written -- that is the half with no answer");
    check(fixer.fixedContents().size() == 1, "its content is still reachable through fixedContents");
}


void testFixHideOrigAndBackup() {
    std::printf("\n--- MigotoFixer::fix (hideOrig / keepBackup) ---\n");

    Z3Context z3Ctx;
    TestIniFixContext ctx;
    ctx.existsOnDisk = true;
    std::vector<std::unique_ptr<Section>> sections;

    MigotoFixer<>::ParseData parseData;
    parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));

    // The two sections makeParsedGroup builds graphs for, as the .ini file would really hold
    // them: one a mod object's command chain, one a download resource.
    ctx.txt = "[TextureOverrideblend]\nvb1 = ResourceFoo\n\n[TextureOverridetestPosition]\nvb0 = ResourceBar\n";
    std::string originalTxt = ctx.txt;

    MigotoFixer<> fixer(nullptr, &ctx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());

    fixer.fix(parseData, true, true, true);

    check(ctx.hidOriginalSections, "hideOrig comments out the original sections");
    check(ctx.hiddenSectionNames == std::unordered_set<std::string>{"TextureOverrideblend"},
          "and hides exactly the sections the fix touched -- the command graphs' own");
    check(ctx.hiddenSectionNames.count("TextureOverridetestPosition") == 0,
          "a download resource graph's sections are not hidden -- the fix still points at them");
    check(ctx.hiddenSectionNames.count("TextureOverrideblendRemapBlend") == 0,
          "nor are a mod object's whose object name carries the 'remap' keyword");
    check(ctx.hiddenSectionNames.count("TextureOverridetexcoord") == 0,
          "nor one whose *component* name carries it -- either half counts");

    const std::string& hidden = fixer.fixedContents().empty() ? ctx.txt : ctx.written.at(ctx.path);
    check(hidden.find(IniKeywords::HideOriginalComment + "[TextureOverrideblend]") != std::string::npos,
          "the original mod's own section really is commented out in what was written");
    check(hidden.find("\n[TextureOverridetestPosition]") != std::string::npos,
          "and the resource section it points at is left alone");

    check(ctx.txt == originalTxt, "the .ini file's own text is put back afterwards");
    check(ctx.disabledIni, "keepBackup + fixOnly over an existing file disables the old one first");
    check(!ctx.logs.empty(), "and says so in the log");

    // Several fixers chain over one .ini file, and only the last mod type's may rewrite it -- see
    // IniFixingContext::isLastModType.
    TestIniFixContext notLastCtx;
    notLastCtx.txt = ctx.txt;
    std::vector<std::unique_ptr<Section>> notLastSections;

    MigotoFixer<>::ParseData notLastParseData;
    notLastParseData.push_back(makeParsedGroup(notLastCtx, z3Ctx, notLastSections));

    MigotoFixer<> notLastFixer(nullptr, &notLastCtx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
    notLastCtx.existsOnDisk = true;
    notLastFixer.fix(notLastParseData, true, true, true, IniFixingContext(false, false));

    check(!notLastCtx.hidOriginalSections, "a fixer told it isn't the last mod type doesn't hide at all");
    check(notLastCtx.written.at(notLastCtx.path).find(IniKeywords::HideOriginalComment) == std::string::npos,
          "so nothing it wrote is commented out");
    check(notLastCtx.written.at(notLastCtx.path).find("[TextureOverrideblend]") != std::string::npos,
          "and it still writes its own fix");

    // The mirror image: the backup belongs to whichever mod type goes first, so a later one must
    // not move the .ini file aside a second time -- see IniFixingContext::isFirstModType.
    check(!notLastCtx.disabledIni, "and a fixer told it isn't the first mod type takes no backup");

    TestIniFixContext firstCtx;
    firstCtx.existsOnDisk = true;
    std::vector<std::unique_ptr<Section>> firstSections;

    MigotoFixer<>::ParseData firstParseData;
    firstParseData.push_back(makeParsedGroup(firstCtx, z3Ctx, firstSections));

    MigotoFixer<> firstFixer(nullptr, &firstCtx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
    firstFixer.fix(firstParseData, true, true, true, IniFixingContext(true, false));

    check(firstCtx.disabledIni, "the first mod type's fixer does take it...");
    check(!firstCtx.hidOriginalSections, "...and still doesn't hide, not being the last");

    // A PLAIN fix run backs up too, as of 2026-09-06. This used to require 'fixOnly' as well, which
    // meant a normal run silently produced no RemapBKUP at all -- while --deleteBackup happily
    // deleted them and the CLI's own tips told users to look for them. 'fixOnly' now only selects
    // the "OLD STINKY ini" wording, since that mode is the one with an existing fixed file to
    // talk about.
    TestIniFixContext noFixOnlyCtx;
    noFixOnlyCtx.existsOnDisk = true;
    std::vector<std::unique_ptr<Section>> noFixOnlySections;

    MigotoFixer<>::ParseData noFixOnlyParseData;
    noFixOnlyParseData.push_back(makeParsedGroup(noFixOnlyCtx, z3Ctx, noFixOnlySections));

    MigotoFixer<> noFixOnlyFixer(nullptr, &noFixOnlyCtx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
    noFixOnlyFixer.fix(noFixOnlyParseData, true, false, false, IniFixingContext(true, true));

    check(noFixOnlyCtx.disabledIni, "a plain fix run backs the .ini file up too -- fixOnly is not required");

    // What DOES still gate it: keepBackup, being the first mod type, and the file existing at all.
    TestIniFixContext noBackupCtx;
    noBackupCtx.existsOnDisk = true;
    std::vector<std::unique_ptr<Section>> noBackupSections;

    MigotoFixer<>::ParseData noBackupParseData;
    noBackupParseData.push_back(makeParsedGroup(noBackupCtx, z3Ctx, noBackupSections));

    MigotoFixer<> noBackupFixer(nullptr, &noBackupCtx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
    noBackupFixer.fix(noBackupParseData, false, false, false, IniFixingContext(true, true));

    check(!noBackupCtx.disabledIni, "but keepBackup = false still means no backup");

    TestIniFixContext noFileCtx;
    noFileCtx.existsOnDisk = false;
    std::vector<std::unique_ptr<Section>> noFileSections;

    MigotoFixer<>::ParseData noFileParseData;
    noFileParseData.push_back(makeParsedGroup(noFileCtx, z3Ctx, noFileSections));

    MigotoFixer<> noFileFixer(nullptr, &noFileCtx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
    noFileFixer.fix(noFileParseData, true, false, false, IniFixingContext(true, true));

    check(!noFileCtx.disabledIni, "and a file that is not on disk has nothing to back up");
}

}


// ---------------------------------------------------------------------------------------
// MigotoFixer::hiddenModObjs
// ---------------------------------------------------------------------------------------

void testHiddenModObjs() {
    std::printf("\n--- MigotoFixer::hiddenModObjs ---\n");

    const std::string iniTxt =
        "[TextureOverrideblend]\nvb1 = ResourceFoo\n\n[TextureOverridetestPosition]\nvb0 = ResourceBar\n";

    // ---- hiddenModObjs hides its objects with hideOrig OFF ----
    // The whole point of the attribute: this is the fixer's own decision, not the user's.
    {
        Z3Context z3Ctx;
        TestIniFixContext ctx;
        std::vector<std::unique_ptr<Section>> sections;

        MigotoFixer<>::ParseData parseData;
        parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));
        ctx.txt = iniTxt;

        MigotoFixer<> fixer(nullptr, &ctx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
        fixer.hiddenModObjs = {ModObj("", "blend")};

        fixer.fix(parseData, false, false, /*hideOrig*/ false);

        check(ctx.hidOriginalSections, "hiddenModObjs hides even though hideOrig is off");
        check(ctx.hiddenSectionNames == std::unordered_set<std::string>{"TextureOverrideblend"},
              "and hides exactly the named mod object's own sections");

        const std::string& written = ctx.written.at(ctx.path);
        check(written.find(IniKeywords::HideOriginalComment + "[TextureOverrideblend]") != std::string::npos,
              "the named object really is commented out of the appended source");
        check(written.find("\n[TextureOverridetestPosition]") != std::string::npos,
              "and an object nobody named is left alone");
        check(ctx.txt == iniTxt, "the .ini file's own text is put back afterwards");
    }

    // ---- an empty hiddenModObjs with hideOrig off hides nothing at all ----
    {
        Z3Context z3Ctx;
        TestIniFixContext ctx;
        std::vector<std::unique_ptr<Section>> sections;

        MigotoFixer<>::ParseData parseData;
        parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));
        ctx.txt = iniTxt;

        MigotoFixer<> fixer(nullptr, &ctx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
        fixer.fix(parseData, false, false, /*hideOrig*/ false);

        check(!ctx.hidOriginalSections, "with neither hideOrig nor hiddenModObjs, nothing is hidden");
    }

    // ---- hiddenModObjs is taken at its word, unlike touchedSectionNames ----
    // A Download object and a 'remap'-keyword one are both filtered OUT of touchedSectionNames.
    // Named explicitly here, they are hidden -- see hiddenModObjs' own note.
    {
        Z3Context z3Ctx;
        TestIniFixContext ctx;
        std::vector<std::unique_ptr<Section>> sections;

        MigotoFixer<>::ParseData parseData;
        parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));
        ctx.txt = iniTxt;

        MigotoFixer<> fixer(nullptr, &ctx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
        fixer.hiddenModObjs = {ModObj(IniGraphModObjKeywords::Download, "testPosition"),
                                ModObj("", "blendRemapBlend"),
                                ModObj("", "notAThingThisIniHas")};

        fixer.fix(parseData, false, false, /*hideOrig*/ false);

        check(ctx.hiddenSectionNames.count("TextureOverridetestPosition") == 1,
              "a Download mod object is hidden when named explicitly");
        check(ctx.hiddenSectionNames.count("TextureOverrideblendRemapBlend") == 1,
              "so is one carrying the 'remap' keyword");
        check(ctx.hiddenSectionNames.size() == 2,
              "and a named mod object this .ini file does not have contributes nothing, without raising");
    }

    // ---- hideOrig and hiddenModObjs union rather than override ----
    {
        Z3Context z3Ctx;
        TestIniFixContext ctx;
        std::vector<std::unique_ptr<Section>> sections;

        MigotoFixer<>::ParseData parseData;
        parseData.push_back(makeParsedGroup(ctx, z3Ctx, sections));
        ctx.txt = iniTxt;

        MigotoFixer<> fixer(nullptr, &ctx, {}, std::vector<std::string>{"Raiden"}, nullptr, fixerConfig());
        fixer.hiddenModObjs = {ModObj(IniGraphModObjKeywords::Download, "testPosition")};

        fixer.fix(parseData, false, false, /*hideOrig*/ true);

        check(ctx.hiddenSectionNames == std::unordered_set<std::string>{"TextureOverrideblend",
                                                                        "TextureOverridetestPosition"},
              "hideOrig's touched sections and hiddenModObjs' sections are hidden together");
    }
}


// ---------------------------------------------------------------------------------------
// IniFixBuilderFuncs::raiden6_1 -- the first non-stub row in the fix table
// ---------------------------------------------------------------------------------------

void testRaiden6_1Fixer() {
    std::printf("\n--- IniFixBuilderFuncs::raiden6_1 ---\n");

    // nullptr parser: the fixer is inspected, not run. That is all this can assert without a real
    // .ini file to fix -- what the two group edits actually DO to a mod is not covered here, and
    // needs a real run over a real mod.
    IniFixBuilder::Factory factory = IniFixBuilderFuncs::raiden6_1();
    std::shared_ptr<BaseIniFixer<>> built = factory(nullptr, "RaidenBoss", static_cast<int>(ModTypeId::Raiden));

    auto* fixer = dynamic_cast<MigotoFixer<>*>(built.get());
    check(fixer != nullptr, "raiden6_1 builds a MigotoFixer, not a bare BaseIniFixer");
    if (fixer == nullptr) {
        return;
    }

    check(fixer->graphGroupEdits.size() == 2,
          "and carries two group edits -- the blend collector and "
          "the head/body/dress edits");
    for (const auto* edit : fixer->graphGroupEdits) {
        check(edit != nullptr, "neither group edit is null");
    }

    // Everything whose remap keeps the SOURCE's hash, and so would fire on the same draw as the
    // original -- and NOT blend, whose section is what the remapped Blend.buf is pointed at from.
    //
    // 'face' qualifies for exactly the same reason head/body/dress do: RaidenBoss has no
    // tex_face_diffuse row because it does not need one, so the remapped face section carries
    // Raiden's own hash. Left visible, the original would bind the diffuse to ps-t0 while the
    // remapped one binds it to ps-t1, leaving a diffuse in both slots -- worse than the white
    // cheek spots the swap exists to remove.
    const std::unordered_set<ModObj, MigotoFixer<>::ModObjHash> expectedHidden = {
        ModObj("", "head"), ModObj("", "body"), ModObj("", "dress"), ModObj("", "face")};

    check(fixer->hiddenModObjs == expectedHidden, "and hides head/body/dress/face");
    check(fixer->hiddenModObjs.count(ModObj("", "blend")) == 0,
          "but NOT blend -- its section is what the remapped Blend.buf is referenced from");

    // buildAll fans out one fixer per target, so the target it was built for is the one it fixes to.
    check(fixer->getModsToFix() == std::vector<std::string>{"RaidenBoss"},
          "and fixes to the one target it was built for");

    // The same row, reached through the real table rather than by calling the generator directly.
    auto rows = IniFixBuilderData::repo()->getAll(
        {ModTypeIdTools::getName(ModTypeId::Raiden), std::nullopt},
        {Version::parse("1.0"), Version::parse("6.1")});

    bool foundBoss = false;
    for (const auto& row : rows) {
        if (row.first[1] == ModTypeIdTools::getName(ModTypeId::RaidenBoss)) {
            foundBoss = true;

            std::shared_ptr<BaseIniFixer<>> tableBuilt =
                row.second(nullptr, "RaidenBoss", static_cast<int>(ModTypeId::Raiden));

            auto* tableFixer = dynamic_cast<MigotoFixer<>*>(tableBuilt.get());
            check(tableFixer != nullptr && tableFixer->hiddenModObjs == expectedHidden,
                  "and the table's own factory builds the same fixer");
        }
    }

    check(foundBoss, "the 6.1 Raiden -> RaidenBoss row resolves through the real fix table");
}


// ---------------------------------------------------------------------------------------
// GIMIObjPartFilter
// ---------------------------------------------------------------------------------------

namespace {

using Colouring = GIMIObjPartFilter<>::Colouring;

Colouring makeColouring(const std::vector<std::pair<std::string, std::vector<std::pair<long long, std::string>>>>& src) {
    Colouring result;
    for (const auto& entry : src) {
        result.set(entry.first, entry.second);
    }
    return result;
}

ModMappedAssets<std::string, std::string> makeFilterAssets(std::size_t totalIndices,
                                                            std::vector<Row<std::string, std::string>> rows) {
    ModDictAssets<std::string, std::string> repo(totalIndices, 0,
                                                  [](const std::string& raw) { return Version::parse(raw); },
                                                  std::move(rows));
    return ModMappedAssets<std::string, std::string>(std::move(repo));
}

}

void testObjPartFilter() {
    std::printf("\n--- GIMIObjPartFilter ---\n");

    // Hashes' index columns: version, name, type. Two objects sharing one 'ib', plus a blend_vb
    // that is NOT an index-qualified type.
    auto hashes = makeFilterAssets(3, {{{"1.0", "testrika", "ib"}, "test-ib"},
                                        {{"1.0", "testrika", "blend_vb"}, "test-blend"}});
    // Indices' index columns: version, name, component, object.
    auto indices = makeFilterAssets(4, {{{"1.0", "testrika", "", "head"}, "0"},
                                         {{"1.0", "testrika", "", "body"}, "500"}});

    GIMIObjPartFilter<> filter(&hashes, &indices, GIMIObjPartFilter<>::KeySet{"ib"});

    check(filter.keysToTrack() == GIMIObjPartFilter<>::KeySet{"hash", "match_first_index"},
          "keysToTrack is exactly the two keys the filter reads");

    // One part holding BOTH objects, the way a disjointModObjs=false section really does:
    //   0: hash = ib      1: match_first_index = 0     (head)
    //   2: hash = ib      3: match_first_index = 500   (body)
    Colouring shared = makeColouring({{"hash", {{0, "test-ib"}, {2, "test-ib"}}},
                                       {"match_first_index", {{1, "0"}, {3, "500"}}}});

    auto headRanges = filter.window(ModObj("", "head"), shared);
    check(headRanges.has(0) && headRanges.has(1), "head's window covers its own hash and index");
    check(!headRanges.has(2) && !headRanges.has(3), "and stops at the next hash -- body's half is excluded");

    auto bodyRanges = filter.window(ModObj("", "body"), shared);
    check(!bodyRanges.has(0) && !bodyRanges.has(1), "body's window excludes head's half");
    check(bodyRanges.has(2) && bodyRanges.has(3), "and covers its own");

    // The last hash's window runs to the end of the part, so anything after it is still governed.
    check(bodyRanges.has(99), "the last hash's window is open-ended");

    auto dressRanges = filter.window(ModObj("", "dress"), shared);
    check(dressRanges.isEmpty(), "a mod object this part does not hold gets an empty window");

    // A hash type that is not index-qualified opens no window at all -- see indexHashKeys' doc.
    Colouring blendOnly = makeColouring({{"hash", {{0, "test-blend"}}},
                                          {"match_first_index", {{1, "0"}}}});
    check(filter.window(ModObj("", "head"), blendOnly).isEmpty(),
          "a non-index-qualified hash opens no window, even with a matching index after it");

    // An index BEFORE its hash belongs to an earlier hash, not this one.
    Colouring outOfWindow = makeColouring({{"hash", {{5, "test-ib"}}},
                                            {"match_first_index", {{1, "0"}}}});
    check(filter.window(ModObj("", "head"), outOfWindow).isEmpty(),
          "a match_first_index before its hash is outside that hash's window");

    // Null asset tables match nothing rather than crashing.
    GIMIObjPartFilter<> noAssets(nullptr, nullptr, GIMIObjPartFilter<>::KeySet{"ib"});
    check(noAssets.window(ModObj("", "head"), shared).isEmpty(), "a filter with no asset tables matches nothing");

    // The PartFilter wrapper: no colouring means no answer, which is empty rather than "all of it".
    GIMIObjPartFilter<>::IterData noColouring("SomeSection", nullptr, nullptr, 0, nullptr);
    check(filter.filter(ModObj("", "head"))(noColouring, nullptr, nullptr).isEmpty(),
          "a part with no colouring yields empty ranges, not the whole part");
}


int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);

    testBaseIniFixer();
    testGetFix();
    testPrevFixer();
    testFix();
    testRemapBoilerPlate();
    testFixNoPath();
    testFixHideOrigAndBackup();
    testHiddenModObjs();
    testObjPartFilter();
    testRaiden6_1Fixer();

    if (failures == 0) {
        std::printf("\nALL PASSED\n");
        return 0;
    }

    std::printf("\n%d CHECK(S) FAILED\n", failures);
    return 1;
}
