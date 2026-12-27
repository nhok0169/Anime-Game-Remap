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
// Standalone regression test for AGRemapCore::VGRemaps
// (model/assets/VGRemaps.h), AGRemapCore::ModDataAssets, and the
// ModType::vgRemaps attribute they back.
//
// The last of the four ModType asset tables, and structurally the odd one out:
//   * it is built on ModAssets, NOT ModDictAssets, because it has TWO version
//     columns (fromVersion at 0 and toVersion at 3) -- the only table here that
//     ModDictAssets cannot express
//   * six index columns total: fromVersion, fromChar, fromComp, toVersion,
//     toChar, toComp -- so get() takes FOUR non-version values and TWO versions
//   * its value is a whole VGRemap object, not a scalar
//   * ModType::vgRemaps falls back to the SHARED ModDataAssets::vgRemaps, unlike
//     hashes/indices/vertexCounts which each get a fresh table. That asymmetry is
//     upstream (the pure-Python ModType defaults to ModDataAssets.VGRemaps.value)
//     and is asserted here so it cannot drift silently
//
// Covers:
//   * A default-constructed VGRemaps is FULLY POPULATED: 58 rows -- this table's
//     own count, six ahead of the live pure-Python vgRemapDataBuilder.build()
//     output. The two have deliberately diverged; see testPrePopulated
//   * Those six extra rows (Yelan <-> YelanTranquil) are also the first to carry
//     a NON-EMPTY component key (Body / Bang / Eye), so "fromComp and toComp are
//     empty on every shipped row" no longer holds
//   * Its shape: 6 columns, version flags at 0 and 3
//   * Real lookups against real shipped remaps, keyed on both versions at once,
//     returning VGRemap objects whose contents match the Python data
//   * A remap that does not exist does not resolve
//   * ModType::vgRemaps defaults to the shared table -- two default ModTypes get
//     the SAME instance, unlike the other three attributes
//   * An explicitly passed VGRemaps is used as-is
//
// Same build story as the other core tests -- link the already-built static lib
// (`cd cbuild && ninja AGRemapCore`):
//
//   cl /std:c++latest /EHsc /nologo /MD ^
//      /I <core>/include /I <extern>/utf8proc /I <extern>/ordered-map/include ^
//      /I <repo>/cext/z3/include ^
//      VGRemaps_test.cpp /Fe:test.exe ^
//      /link /NODEFAULTLIB:libcpmt.lib /NODEFAULTLIB:libcmt.lib /NODEFAULTLIB:libucrt.lib ^
//      <repo>/cbuild/src/cpp/core/AGRemapCore.lib ^
//      <repo>/cbuild/utf8proc/utf8proc.lib ^
//      <repo>/cext/z3/lib/libz3.lib ^
//      <repo>/cbuild/curl/lib/libcurl_imp.lib
//
// See IniParseBuilder_test.cpp's header for why the three /NODEFAULTLIB flags
// are load-bearing. Copy libz3.dll next to test.exe before running.
// -----------------------------------------------------------------------------

#include "AGRemapCore/model/assets/VGRemaps.h"

#include "AGRemapCore/constants/GIBuilder.h"
#include "AGRemapCore/constants/GameTypeId.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/ModDataAssets.h"
#include "AGRemapCore/data/VGRemapData.h"
#include "AGRemapCore/model/Version.h"
#include "AGRemapCore/model/strategies/ModType.h"

#include <cstdio>
#include <memory>
#include <optional>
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

std::optional<Version> ver(const std::string& raw) {
    return Version::parse(raw);
}

std::string nameOf(ModTypeId id) {
    return ModTypeIdTools::getName(id);
}

// The four non-version values, in their relative order: fromChar, fromComp, toChar, toComp.
std::vector<std::optional<std::string>> keys(const std::string& fromChar, const std::string& toChar) {
    return {fromChar, std::string(""), toChar, std::string("")};
}

// ---------------------------------------------------------------------------

void testPrePopulated() {
    std::printf("\n== a bare VGRemaps is fully populated ==\n");

    VGRemaps remaps;
    check(remaps.getTotalIndices() == 6, "6 index columns");
    check(remaps.getVersionColumnCount() == 2, "TWO of them are version columns -- the only table like this");
    check(remaps.getNonVersionColumnCount() == 4, "leaving four non-version values to query with");

    // NOT the pure-Python builder's count any more -- the two tables have deliberately diverged.
    // Measured 2026-09-13: this table has 58 rows carrying 5542 index pairs, while a live
    // vgRemapDataBuilder.build() yields 52 rows / 5229 pairs. The extra six are the
    // Yelan <-> YelanTranquil remap -- three components each way (Body, Bang, Eye) -- compiled
    // straight into C++; the Python builder has no Yelan rows at all, and every row it does produce
    // still carries an empty fromComp and toComp. So this number pins THIS table's row count: bump
    // it when a remap is added here, rather than reading it back off the Python builder, which would
    // silently drop Yelan.
    // +2 on 2026-09-19: Sanhua <-> SanhuaExorcist (WuWa), one row each way in the merged skeleton.
    // +6 on 2026-09-21: Citlali <-> CitlaliWhisperofStars, three components each way.
    // +2 on 2026-09-20: Chisa <-> ChisaParfait, the same shape (both proposals, unconfirmed).
    // +6 on 2026-09-23: Charlotte <-> CharlotteHurlock: Body and Eyes forward, four components back.
    // +8 on 2026-09-24: Neuvillette <-> NeuvilletteMelusent: all four components each way.
    // +6 on 2026-09-27: Yaoyao <-> YaoyaoBamboo: all three components each way.
    // +6 on 2026-09-29: Lumine <-> LumineHeaven: all three components each way.
    // +2 on 2026-10-05: Lynae <-> LynaePeppermint, one row each way in the merged skeleton.
    // +1 the same day: Lynae -> LynaePeppermint again for a mod exported at 3.6, before her 3.7
    //    update renumbered her skeleton.
    // +2 on 2026-10-20: Changli <-> ChangliNymph, one row each way in the merged skeleton.
    // +2 the same day: Changli -> ChangliNymph again for a mod exported in her 1.1 or 1.2 numbering.
    // +6 on 2026-10-24: Aether <-> AetherHeaven: all three components each way.
    // +10 on 2026-10-27: Miyabi <-> MiyabiBlossom, one row per source component each way (five each).
    // +5 on 2026-11-08: the skeleton numberings as self-rows (Lynae 3.6 -> 3.7, Changli 1.1 and 1.2 -> 1.4, and each
    //    reference numbering onto itself, so a lookup at the reference version does not fall back to an older row),
    //    generated by genWWMIAssetData.py, so a fix reads a renumbering from the versioned table.
    // +16 the same day: Lynae's components' vertex group maps at 3.6 and 3.7, each component onto her merged
    //    skeleton (""), for WWMIBlend.LegacyLift -- generated by genWWMIAssetData.py.
    // +37 the same day: every other WWMI source's vertex group maps (Chisa 7, SanhuaExorcist 6, Changli 8, ChangliNymph 8,
    //    LynaePeppermint 8), at her oldest model, once the fix configs stopped carrying them (WWMIFixerConfig::withGameData).
    // +2 on 2026-10-27: Jinhsi <-> JinhsiBlossom, one row each way in the merged skeleton.
    // +7 on 2026-12-17: Jinhsi's components onto her merged skeleton (component<N> -> ""), from her Metadata.json vg_maps.
    // +11 the same day: JinhsiBlossom's skeleton numberings (2.2 onto itself, 2.1 -> 2.2), her components onto her
    //    merged skeleton at 2.2 (component<N> -> "", which her 2.1 mods share), and the 2.1 cross row onto Jinhsi.
    // +13 on 2026-12-22: LynaePeppermint's 4.0 skeleton -- both directions with Lynae (her 3.6 and 3.7 ids onto it, it onto
    //    her), its numberings (4.0 onto itself, 3.7 -> 4.0) and its 8 components onto it.
    // +1 on 2026-12-22: Miyabi's Body onto the skin's Body, for the triangles on her head bone.
    // +18 on 2026-12-23: Mornye <-> MornyePlush, one row each way, and each one's eight components onto her merged skeleton.
    check(Data::getVGRemapDataRows().size() == 232,
          "232 rows -- this table's own count, 180 ahead of the Python builder's 52");
}

void testRealLookups() {
    std::printf("\n== lookups against real shipped remaps ==\n");

    VGRemaps remaps;

    // Straight out of the Python data's very first entry:
    //   1.0 / Amber / "" -> 4.0 / AmberCN / ""   (78 index pairs, 0 -> 7 and 1 -> 6 first)
    std::optional<VGRemap> amberToCN = remaps.get(keys(nameOf(ModTypeId::Amber), nameOf(ModTypeId::AmberCN)),
                                                   {ver("1.0"), ver("4.0")}, false);
    check(amberToCN.has_value(), "a known from/to pair resolves, keyed on both versions at once");
    check(amberToCN.has_value() && amberToCN->getRemap().size() == 78, "and carries all 78 index pairs");
    check(amberToCN.has_value() && amberToCN->getRemap().at(0) == 7, "with 0 -> 7, straight from the Python data");
    check(amberToCN.has_value() && amberToCN->getRemap().at(1) == 6, "and 1 -> 6");
    check(amberToCN.has_value() && amberToCN->getMaxIndex().has_value() && *amberToCN->getMaxIndex() == 77,
          "getMaxIndex reflects the loaded remap");

    // The reverse direction is a separate row with different contents -- proving both the fromChar
    // and toChar columns really participate in the key.
    std::optional<VGRemap> cnToAmber = remaps.get(keys(nameOf(ModTypeId::AmberCN), nameOf(ModTypeId::Amber)),
                                                   {ver("4.0"), ver("4.0")}, false);
    check(cnToAmber.has_value(), "the reverse direction resolves too");
    check(cnToAmber.has_value() && cnToAmber->getRemap().at(0) == 15, "and is a genuinely different remap (0 -> 15)");

    // A pair that is not in the table at all.
    check(!remaps.get(keys("NotAMod", nameOf(ModTypeId::Amber)), {ver("4.0"), ver("4.0")}, false).has_value(),
          "an unknown mod name does not resolve");
}

void testSharedGlobal() {
    std::printf("\n== ModDataAssets::vgRemaps ==\n");

    check(ModDataAssets::vgRemaps() == ModDataAssets::vgRemaps(),
          "vgRemaps() returns the same shared instance every call");
    check(ModDataAssets::vgRemaps() != nullptr, "and it is never null");
    check(ModDataAssets::vgRemaps()->getTotalIndices() == 6, "the shared table has the same shape");
}

void testModTypeAttribute() {
    std::printf("\n== ModType::vgRemaps ==\n");

    ModType bare(static_cast<int>(GameTypeId::GI), static_cast<int>(ModTypeId::Amber), "Amber");
    check(bare.vgRemaps != nullptr, "a ModType built with no vgRemaps still gets some");
    check(bare.vgRemaps->getTotalIndices() == 6, "and they are the real, populated table");

    std::optional<VGRemap> viaModType = bare.vgRemaps->get(keys(nameOf(ModTypeId::Amber), nameOf(ModTypeId::AmberCN)),
                                                            {ver("1.0"), ver("4.0")}, false);
    check(viaModType.has_value(), "so a real lookup works straight off a default-constructed ModType");

    // THE asymmetry: unlike hashes/indices/vertexCounts, the default here is the SHARED table.
    ModType second(static_cast<int>(GameTypeId::GI), static_cast<int>(ModTypeId::Jean), "Jean");
    check(bare.vgRemaps == ModDataAssets::vgRemaps(), "the default is the shared ModDataAssets table, not a fresh one");
    check(second.vgRemaps == bare.vgRemaps, "so two default ModTypes SHARE one vgRemaps");

    // ...whereas the other three do not. Pinned side by side so the difference is unmissable.
    check(second.hashes != bare.hashes, "while their hashes are still independent");
    check(second.indices != bare.indices, "and their indices");
    check(second.vertexCounts != bare.vertexCounts, "and their vertexCounts");

    // Explicit pass-through still works.
    auto own = std::make_shared<VGRemaps>();
    ModType custom(static_cast<int>(GameTypeId::GI), static_cast<int>(ModTypeId::Amber), "Amber",
                   std::vector<std::string>{}, nullptr, nullptr, nullptr, own);
    check(custom.vgRemaps == own, "an explicitly passed VGRemaps is used as-is");
    check(custom.vgRemaps != ModDataAssets::vgRemaps(), "and is genuinely not the shared one");

    // GIBuilder passes nullptr, so all 49 GI mod types share the one table.
    ModType amber = GIBuilder::amber();
    ModType jean = GIBuilder::jean();
    check(amber.vgRemaps == ModDataAssets::vgRemaps(), "GIBuilder mod types use the shared table");
    check(amber.vgRemaps == jean.vgRemaps, "so every GI mod type shares one vgRemaps");
}

}  // namespace

int main() {
    testPrePopulated();
    testRealLookups();
    testSharedGlobal();
    testModTypeAttribute();

    std::printf("\n%s (%d failure(s))\n", (failures == 0 ? "ALL PASSED" : "FAILURES"), failures);
    return (failures == 0) ? 0 : 1;
}
