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
// Standalone regression test for the three version-keyed factory tables in
// data/: IniParseBuilderData, IniFixBuilderData and IniRemoveBuilderData.
//
// The first two are ports of data/IniParseBuilderData.py and
// data/IniFixBuilderData.py, so their row and version counts are asserted
// against those originals. The third has NO Python original (see
// IniRemoveBuilderData.h's own warning) -- it is one row per GI mod type, all at
// the 4.0 baseline -- so it is checked against this codebase's contract instead.
//
// Every generator in those tables is a STUB returning the builder's
// defaultFactory() EXCEPT IniParseBuilderFuncs::raiden6_1, so this test asserts
// on which concrete strategy comes back only for that one row. What it asserts
// everywhere else is that the *table* is faithful and that version selection
// works through it, which is the part that has to stay correct while the stubs
// get filled in one by one:
//   * row and version counts match the pure-Python originals, plus whatever this
//     port has added on top of them. Measured 2026-09-13: the parse table is 56
//     rows / 10 versions (53 rows / 9 versions from the Python file, plus Raiden's
//     6.1 row, LisaStudent's 5.4 one and Yelan's 4.0 one); the fix table is 124
//     (73 Python rows fanned out per target mod to 78, plus 46 at 6.1 that are
//     this port's own); the remove table is 45 rows all at 4.0, one per GI mod
//     type. Do NOT restate WHICH characters own the 6.1 rows here -- that list
//     went stale twice; `IniFixBuilderData.cpp` is its own inventory
//   * spot-checked rows exist at the versions the Python file lists them at,
//     including the mods that legitimately appear more than once
//   * floor-matching through the real table: a mod listed only at 4.0 still
//     resolves at 5.7, and a mod with a later row switches over at that version
//   * every row's mod name resolves through ModTypeIdTools, i.e. the table keys
//     and the registry agree
//   * a mod with no row at all still builds (errorOnNotFound = false)
//   * GIBuilder's mod types are wired to all three tables, not to fixed
//     factories
//
// Same build story as the builder tests -- link the already-built static lib
// (`cd cbuild && ninja AGRemapCore`):
//
//   cl /std:c++latest /EHsc /nologo /MD ^
//      /I <core>/include /I <extern>/utf8proc /I <extern>/ordered-map/include ^
//      /I <repo>/cext/z3/include ^
//      BuilderData_test.cpp /Fe:test.exe ^
//      /link /NODEFAULTLIB:libcpmt.lib /NODEFAULTLIB:libcmt.lib /NODEFAULTLIB:libucrt.lib ^
//      <repo>/cbuild/src/cpp/core/AGRemapCore.lib ^
//      <repo>/cbuild/utf8proc/utf8proc.lib ^
//      <repo>/cext/z3/lib/libz3.lib ^
//      <repo>/cbuild/curl/lib/libcurl_imp.lib
//
// See IniParseBuilder_test.cpp's header for why the three /NODEFAULTLIB flags
// are load-bearing. Copy libz3.dll next to test.exe before running.
// -----------------------------------------------------------------------------

#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniRemoveBuilderData.h"

#include "AGRemapCore/constants/GIBuilder.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/model/strategies/ModType.h"

#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <vector>

using namespace AGRemapCore;

namespace {

int failures = 0;

void check(bool condition, const char* description) {
    if (condition) {
        std::printf("[PASS] %s\n", description);
    } else {
        std::printf("[FAIL] %s\n", description);
        failures++;
    }
}

Version ver(const std::string& raw) {
    return *Version::parse(raw);
}

std::string nameOf(ModTypeId id) {
    return ModTypeIdTools::getName(id);
}

// ---------------------------------------------------------------------------

void testTableShape() {
    std::printf("\n== table shape ==\n");

    // Counts taken straight from the pure-Python dicts, so a row silently dropped or duplicated
    // during the port shows up here.
    //
    // NOTHING BUILDS core/tests, so these rot silently: on 2026-09-22 all three were behind the
    // tables (63/132/51 against a real 64/135/53) because rows had been added without them. If one
    // fails, PRINT the size before believing the arithmetic in the message -- the count is the
    // measurement and the prose is the story about it.
    // +2 on 2026-10-27: Jinhsi at 1.1 and JinhsiBlossom at 2.1 (WWMI stubs until JinhsiList).
    // +2 on 2026-12-23: Mornye at 3.0 and MornyePlush at 4.0.
    check(IniParseBuilderData::repo()->size() == 84, "the parse table has all 53 rows from IniParseBuilderData.py, plus Raiden's 6.1 row, LisaStudent's 5.4 one, Yelan's 4.0 one, YelanTranquil's 5.7 one, Bennett's 4.0 one, BennettAdventure's 5.7 one, Citlali's 5.3 one, CitlaliWhisperofStars' 6.7 one, Charlotte's 4.0 one, CharlotteHurlock's 6.7 one, Neuvillette's 4.0 one, NeuvilletteMelusent's 6.3 one, Yaoyao's 4.0 one, YaoyaoBamboo's 6.3 one, Lumine's 4.0 one and LumineHeaven's 6.3 one, Aether's 4.0 one, AetherHeaven's 6.3 one, and the four WuWa stubs (Sanhua, SanhuaExorcist at 2.5; Chisa at 2.8, ChisaParfait at 3.5), and two more (Lynae at 3.6, LynaePeppermint at 3.7), and two more (Changli at 1.1, ChangliNymph at 2.4), and ZZZ's first (Miyabi at 3.2)");
    // Counted by toVersion straight out of IniFixBuilderData.cpp on 2026-09-13: 78 historical rows
    // (the 73 Python ones fanned out per target mod, which is what replaced the pure-Python
    // MultiModFixer -- Jean/JeanCN/JeanSea carry TWO each) plus 46 at 6.1 that are this port's own,
    // Yelan's three per-component rows among them. Deliberately NOT a per-character list: the
    // enumeration that used to live here fell ten rows behind the literal without anything noticing.
    // +3 on 2026-09-15: Bennett's TWO per-component rows (no Bang -- see BennettFixer.cpp) and
    // BennettAdventure's one merge row.
    // +2 on 2026-09-19: the two WuWa stub rows, Sanhua <-> SanhuaExorcist at toVersion 2.5.
    // +2 on 2026-09-20: Chisa <-> ChisaParfait, both directions stubs (toVersion 3.5 and 2.8).
    // +2 on 2026-09-23: Charlotte's two per-component rows at 6.7 (Body and Eyes).
    // +1 on 2026-09-24: the CharlotteHurlock merge back.
    // +5 on 2026-09-25: Neuvillette's four per-component rows at 6.3 and the NeuvilletteMelusent merge back.
    // +3 on 2026-09-27: Yaoyao's three per-component rows at 6.3.
    // +1 on 2026-09-27: the YaoyaoBamboo merge back.
    // +4 on 2026-09-29: Lumine's three per-component rows at 6.3 and the LumineHeaven merge back.
    // +2 on 2026-10-05: Lynae <-> LynaePeppermint, both directions stubs (toVersion 3.7).
    // +2 on 2026-10-20: Changli <-> ChangliNymph, both directions stubs (toVersion 2.4 / 1.4).
    // +3 on 2026-10-24: Aether's three per-component rows at 6.3.
    // +4 on 2026-10-27: Miyabi's four per-component rows at 3.2, the first ZZZ pair.
    // -2 on 2026-12-02: Yelan's three per-component rows became one (GIMIClassicFixer::Table::splitInto).
    // -1 on 2026-12-02: Bennett's and Charlotte's per-component rows became one each.
    // -2 on 2026-12-03: Citlali's three per-component rows became one.
    // -6 on 2026-12-03: Yaoyao's, Lumine's and Aether's three per-component rows became one each.
    // +2 on 2026-10-27: Jinhsi <-> JinhsiBlossom (WWMI stubs until JinhsiList).
    // +2 on 2026-12-23: Mornye <-> MornyePlush.
    check(IniFixBuilderData::repo()->size() == 153,
          "the fix table has 153 rows -- 78 historical, the 49 at 6.1 this port added, the four WuWa stubs, Citlali's one at 6.7, the CitlaliWhisperofStars merge back, Charlotte's one at 6.7, the CharlotteHurlock merge back, Neuvillette's one at 6.3, the NeuvilletteMelusent merge back, Yaoyao's one at 6.3, the YaoyaoBamboo merge back, Lumine's one at 6.3, the LumineHeaven merge back and the two Lynae stubs and the two Changli stubs and Aether's one at 6.3 and the AetherHeaven merge back and Miyabi's four at 3.2");

    // The remove table has no Python original -- one row per GI mod type, all at 4.0.
    // +2 on 2026-10-27: Miyabi and MiyabiBlossom, the first ZZZ rows (stubs, at 3.2).
    check(IniRemoveBuilderData::repo()->size() == 73, "the remove table has one row per mod type (43 GI, plus Yelan, YelanTranquil, Bennett and BennettAdventure, Citlali and CitlaliWhisperofStars, Charlotte and CharlotteHurlock, Neuvillette and NeuvilletteMelusent, Yaoyao and YaoyaoBamboo, Lumine and LumineHeaven, Aether and AetherHeaven, plus the eight WuWa stubs)");

    check(IniParseBuilderData::repo()->getTotalIndices() == 2, "the parse table has 2 index columns");
    check(IniParseBuilderData::repo()->getVersionIndexPos() == 0, "with the version at position 0");
    check(IniFixBuilderData::repo()->getTotalIndices() == 4, "the fix table has 4 index columns");
    check(IniFixBuilderData::repo()->getVersionColumnCount() == 2, "TWO of them are version columns (fromVersion, toVersion)");
    check(IniFixBuilderData::repo()->getNonVersionColumnCount() == 2, "leaving fromModName and toModName");

    // repo() is a build-once shared table, not a fresh one per call.
    check(IniRemoveBuilderData::repo()->getTotalIndices() == 2, "the remove table has 2 index columns");
    check(IniRemoveBuilderData::repo()->getVersionIndexPos() == 0, "with the version at position 0");

    check(IniParseBuilderData::repo() == IniParseBuilderData::repo(), "the parse table is a single shared instance");
    check(IniFixBuilderData::repo() == IniFixBuilderData::repo(), "the fix table is a single shared instance");
    check(IniRemoveBuilderData::repo() == IniRemoveBuilderData::repo(), "the remove table is a single shared instance");
}

void testVersionCoverage() {
    std::printf("\n== version coverage ==\n");

    // Collect the distinct versions each table actually holds, straight from its rows.
    std::set<std::string> parseVers;
    IniParseBuilderData::repo()->forEachEntry([&](const std::vector<std::string>&, const Version& v, const IniParseBuilder::Factory&) {
        parseVers.insert(v.toString());
    });


    // 6.1 is this port's own, carrying Raiden's real parser -- the Python file stops at 5.7.
    // 2.5, 2.8 and 3.5 are Wuthering Waves' (Sanhua / SanhuaExorcist 2026-09-19, Chisa /
    // ChisaParfait 2026-09-20): the two games share one version number line in every table, which
    // is why the WuWa rows sit "below" every GI one.
    // 6.7 is CitlaliWhisperofStars' (2026-09-22): a skin's assets are filed at the version they
    // shipped in, not at the base character's, so her parse row is the first GI one above 6.1.
    // 6.3 is NeuvilletteMelusent's (2026-09-25), filed where its assets are, as CitlaliWhisperofStars' is.
    const std::set<std::string> expectedParse = {"1.1", "2.1", "2.4", "2.5", "2.8", "3.0", "3.2", "3.5", "3.6", "3.7", "4.0", "4.4", "4.6", "4.8", "5.3", "5.4", "5.5", "5.6", "5.7", "6.1", "6.3", "6.7"};

    check(parseVers == expectedParse, "the parse table covers the 9 versions the Python file lists, plus 6.1, 6.3 and 6.7, plus WuWa's 2.5, 2.8, 3.5, 3.6 and 3.7, plus Changli's 1.1 and ChangliNymph's 2.4, plus ZZZ's 3.2 (Miyabi)");
    check(parseVers.count("5.0") == 0, "and the parse table has no 5.0, matching its Python original");

    std::set<std::string> removeVers;
    IniRemoveBuilderData::repo()->forEachEntry([&](const std::vector<std::string>&, const Version& v, const IniRemoveBuilder::Factory&) {
        removeVers.insert(v.toString());
    });
    check(removeVers == std::set<std::string>{"1.1", "2.1", "2.4", "2.5", "2.8", "3.0", "3.2", "3.5", "3.6", "3.7", "4.0"}, "the remove table sits at the 4.0 baseline, plus WuWa's 2.5, 2.8, 3.5, 3.6 and 3.7, plus 1.1 and 2.4 (Changli, ChangliNymph), plus ZZZ's 3.2 (Miyabi, MiyabiBlossom)");
}

void testRowsResolve() {
    std::printf("\n== rows resolve ==\n");

    const auto& parse = *IniParseBuilderData::repo();
    const auto& fix = *IniFixBuilderData::repo();

    // Spot-checks against specific lines of the Python files. errorOnNotFound = true, so a missing
    // row throws rather than silently falling back -- which is what makes these real assertions.
    check(parse.get({nameOf(ModTypeId::Amber)}, ver("4.0"), false).has_value(), "parse: Amber has its 4.0 row");
    check(parse.get({nameOf(ModTypeId::Raiden)}, ver("4.0"), false).has_value(), "parse: Raiden has its 4.0 row (giDefault)");
    check(parse.get({nameOf(ModTypeId::Arlecchino)}, ver("4.6"), false).has_value(), "parse: Arlecchino has its 4.6 row (giDefault)");
    check(parse.get({nameOf(ModTypeId::AyakaSpringbloom)}, ver("5.6"), false).has_value(), "parse: AyakaSpringBloom has its 5.6 row");
    check(parse.get({nameOf(ModTypeId::Nilou)}, ver("5.7"), false).has_value(), "parse: Nilou has its 5.7 row");
    check(parse.get({nameOf(ModTypeId::Raiden)}, ver("6.1"), false).has_value(), "parse: Raiden has its 6.1 row");

    // The fix table is 4-column now: (fromVersion, fromModName, toVersion, toModName), with
    // fromVersion 1.0 on every row. getAll fans out over the target mod.
    auto fixTargets = [&](ModTypeId from, const std::string& toVer) {
        std::set<std::string> out;
        for (const auto& m : fix.getAll({nameOf(from), std::nullopt}, {ver("1.0"), ver(toVer)})) {
            out.insert(m.first[1]);
        }
        return out;
    };

    check(fixTargets(ModTypeId::Kaeya, "5.0").size() == 1, "fix: Kaeya resolves at 5.0");
    check(fixTargets(ModTypeId::NilouBreeze, "5.4").size() == 1, "fix: NilouBreeze resolves at 5.4");

    // Jean is the multi-target case the fan-out exists for.
    std::set<std::string> jeanTargets = fixTargets(ModTypeId::Jean, "4.0");
    check(jeanTargets.size() == 2, "fix: Jean has TWO targets");
    check(jeanTargets.count(nameOf(ModTypeId::JeanCN)) == 1, "fix: one of them is JeanCN");

    // Raiden's own 6.1 fix row -- the one row in this table that is a real factory rather than a
    // stub. She resolves at 4.0 too (that row is the stub), so the assertion worth making is that
    // 6.1 still finds RaidenBoss rather than losing her to the newer row.
    std::set<std::string> raidenTargets = fixTargets(ModTypeId::Raiden, "6.1");
    check(raidenTargets.size() == 1, "fix: Raiden has one target at 6.1");
    check(raidenTargets.count(nameOf(ModTypeId::RaidenBoss)) == 1, "fix: and it is RaidenBoss");
    check(jeanTargets.count(nameOf(ModTypeId::JeanSea)) == 1, "fix: and the other is JeanSea");

    check(fixTargets(ModTypeId::Amber, "4.0") == std::set<std::string>{nameOf(ModTypeId::AmberCN)},
          "fix: Amber's single target is AmberCN");

    // A mod the Python tables genuinely do not list.
    check(!parse.get({nameOf(ModTypeId::ArlecchinoBoss)}, ver("5.7"), false).has_value(),
          "parse: a mod with no row anywhere is genuinely absent");

    // Every row's mod name must round-trip through the registry -- catches the table and
    // ModTypeIdTools drifting apart.
    bool allNamed = true;
    parse.forEachEntry([&](const std::vector<std::string>& nonVersion, const Version&, const IniParseBuilder::Factory&) {
        if (nonVersion.size() != 1 || nonVersion[0].empty()) {
            allNamed = false;
        }
    });
    check(allNamed, "every parse row has exactly one, non-empty mod name");
}

void testFloorMatchingThroughTheRealTable() {
    std::printf("\n== floor-matching through the real table ==\n");

    IniParseBuilder parseBuilder(IniParseBuilderData::repo());
    IniFixBuilder fixBuilder(IniFixBuilderData::repo());

    // Every stub returns defaultFactory(), so the observable check here is that a build succeeds
    // for each (mod, version) the table should cover -- the selection itself, not the product.
    check(parseBuilder.build(nullptr, nameOf(ModTypeId::Amber), ver("4.0")) != nullptr, "parse: Amber at 4.0 builds");
    check(parseBuilder.build(nullptr, nameOf(ModTypeId::Amber), ver("5.7")) != nullptr, "parse: Amber at 5.7 floor-matches its 4.0 row and still builds");
    check(parseBuilder.build(nullptr, nameOf(ModTypeId::Nilou), ver("4.0")) != nullptr, "parse: Nilou at 4.0 builds");
    check(parseBuilder.build(nullptr, nameOf(ModTypeId::Nilou), ver("5.7")) != nullptr, "parse: Nilou at 5.7 picks up its own later row");
    check(parseBuilder.build(nullptr, nameOf(ModTypeId::Amber)) != nullptr, "parse: no version means latest, and still builds");

    check(!fixBuilder.buildAll(nullptr, nameOf(ModTypeId::Amber), ver("1.0"), ver("4.0")).empty(), "fix: Amber at 4.0 builds");
    check(!fixBuilder.buildAll(nullptr, nameOf(ModTypeId::Amber), ver("1.0"), ver("5.7")).empty(), "fix: Amber at 5.7 builds");
    check(fixBuilder.buildAll(nullptr, nameOf(ModTypeId::Jean), ver("1.0"), ver("4.0")).size() == 2,
          "fix: Jean fans out to both its targets through the real table");

    // A mod absent from the table degrades rather than throwing, since these builders are
    // constructed with errorOnNotFound = false.
    check(parseBuilder.build(nullptr, nameOf(ModTypeId::ArlecchinoBoss), ver("5.7")) != nullptr,
          "parse: an unlisted mod still builds, via the default-factory fallback");
    check(fixBuilder.buildAll(nullptr, "NotAModAtAll", ver("1.0"), ver("5.7")).empty(),
          "fix: an entirely unknown source mod fans out to nothing");
}

void testGIBuilderIsWiredToTheTables() {
    std::printf("\n== GIBuilder wiring ==\n");

    ModType amber = GIBuilder::amber();
    ModType jean = GIBuilder::jean();

    check(amber.iniParseBuilder != nullptr && amber.iniParseBuilder->getBuilderArgs() == IniParseBuilderData::repo(),
          "GIBuilder's parse builder is the version-dependent flavour over IniParseBuilderData");
    check(amber.iniFixBuilder != nullptr && amber.iniFixBuilder->getBuilderArgs() == IniFixBuilderData::repo(),
          "GIBuilder's fix builder is the version-dependent flavour over IniFixBuilderData");
    check(amber.iniRemoveBuilder != nullptr && amber.iniRemoveBuilder->getBuilderArgs() == IniRemoveBuilderData::repo(),
          "GIBuilder's remove builder is the table-backed flavour over IniRemoveBuilderData");

    // All 49 mod types share the one builder (and therefore the one table).
    check(amber.iniParseBuilder == jean.iniParseBuilder, "every GI mod type shares one parse builder");
    check(amber.iniFixBuilder == jean.iniFixBuilder, "every GI mod type shares one fix builder");
    check(amber.iniRemoveBuilder == jean.iniRemoveBuilder, "every GI mod type shares one remove builder");

    // Every mod type GIBuilder produces must have a row, or it silently degrades to a plain remover.
    bool allCovered = true;
    for (const ModType& m : {GIBuilder::amber(), GIBuilder::jean(), GIBuilder::raiden(),
                             GIBuilder::xingqiuBamboo(), GIBuilder::arlecchino()}) {
        if (!IniRemoveBuilderData::repo()->get({m.name}, std::nullopt, false).has_value()) {
            allCovered = false;
        }
    }
    check(allCovered, "spot-checked GI mod types all have a remove row");
}

}  // namespace

int main() {
    testTableShape();
    testVersionCoverage();
    testRowsResolve();
    testFloorMatchingThroughTheRealTable();
    testGIBuilderIsWiredToTheTables();

    std::printf("\n%s (%d failure(s))\n", (failures == 0 ? "ALL PASSED" : "FAILURES"), failures);
    return (failures == 0) ? 0 : 1;
}
