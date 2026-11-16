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

#include "AGRemapCore/data/IniFixData/Barbara/BarbaraFixer.h"

#include <string>
#include <vector>

#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::barbara4_0() {
        using S = GIMISteps;
        // THE 4.0 FIX, and its pure-Python row's body is empty -- which means a plain
        // one-to-one remap, not an absent one: hashes swapped, indices forward-looked-up,
        // sections renamed. Everything the 6.1 row adds on top (the NNFix/ORFix re-issue, any
        // register shuffle, moveDrawIndexed) arrived in later versions and is deliberately
        // absent here. Kept for the historical record; the game cannot be rolled back to 4.0
        // to confirm it in play, so the A/B against the old script at --version 4.0 is the
        // whole of its verification.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // AND THE MOD KEEPS ITS OWN ORFix/NNFix CALLS. The default strip exists because the fix
                // re-issues those itself and a survivor would duplicate; this row re-issues nothing, so
                // the strip would just delete the modder's line. The pure-Python 6.1 rows each carry an
                // explicit RegRemove for it and the 4.0 rows carry none -- this flag is that difference.
                // (the mod's own fix calls are kept)
                S::rename(run, S::targetsOf(objs)),
                // NO FIX CALL ON ANY OBJECT. fixCalls re-issues NNFix by default, which is
                // 6.1-era behaviour -- this row predates the whole NNFix/ORFix layer and its
                // pure-Python body carries none of it, so every drawn object gets an empty list. An
                // empty list REPLACES the default rather than adding to it.
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // AND NO FACE REGISTER SWAP. That swap corrects something GI 6.x did to the shader; at
                // 4.0 the diffuse still belongs on ps-t0, so applying it moves a correct binding to the
                // wrong register. It has no pure-Python equivalent and the old script produces none.
                // (no face swap)
            };
        }, {"face"});
    }
    IniFixBuilder::Factory IniFixBuilderFuncs::barbara5_7() {
        using S = GIMISteps;
        // THE 5.7 FIX, which is barbara4_0 plus ONE thing: the draw call moves.
        // Verified only against the old script at --version 5.7 --fromVersion 5.7;
        // the game cannot be rolled back to play it.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // AND THE MOD KEEPS ITS OWN ORFix/NNFix CALLS. The default strip exists because the fix
                // re-issues those itself and a survivor would duplicate; this row re-issues nothing, so
                // the strip would just delete the modder's line. The pure-Python 6.1 rows each carry an
                // explicit RegRemove for it and the 4.0 rows carry none -- this flag is that difference.
                // (the mod's own fix calls are kept)
                S::rename(run, S::targetsOf(objs)),
                // ---- 5.7: THE DRAW CALL MOVES ----
                //
                // The pure-Python row says this as IbRemapData + IbDrawIndexedRename +
                // IbTempToDrawIndexed with a postModel RegRemove of the original 'ib' -- stash the key
                // on a temp register, rename that register's VALUE to 'drawindexed', remap the temp
                // register onto the real key, drop what was there. One flag here.
                //
                // Applies to head, body and dress.
                S::moveDrawIndexed(run, objs),
                // NO FIX CALL ON ANY OBJECT. fixCalls re-issues NNFix by default, which is
                // 6.1-era behaviour -- this row predates the whole NNFix/ORFix layer and its
                // pure-Python body carries none of it, so every drawn object gets an empty list. An
                // empty list REPLACES the default rather than adding to it.
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // AND NO FACE REGISTER SWAP. That swap corrects something GI 6.x did to the shader; at
                // 4.0 the diffuse still belongs on ps-t0, so applying it moves a correct binding to the
                // wrong register. It has no pure-Python equivalent and the old script produces none.
                // (no face swap)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory BarbaraFixer::v4_0() {
        return IniFixBuilderFuncs::barbara4_0();
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::barbara6_1ToBarbaraSummertime() {
        using S = GIMISteps;
        // Remapped onto BarbaraSummertime, a genuinely different model -- see GIMISteps for what
        // that shape does. Only what Barbara does differently lives here.
        //
        // THE SIMPLE SHAPE OF THIS BATCH: both draw head, body and dress, so every object maps
        // to its own counterpart and there is no objSplits at all. Compare the Klee and Lisa
        // pairs, where one side is missing an object entirely.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeFixCalls(run, objs),
                S::rename(run, S::targetsOf(objs)),
                // SHE DOES CARRY THE Ib* ENTRIES, unlike MonaCN and unlike what an earlier draft of this
                // file claimed: barbara6_1 has IbRemapData, IbDrawIndexedRename and IbTempToDrawIndexed on
                // all three objects, which is exactly the combination this flag stands for (compare
                // amber6_1, which has them, against monaCN6_1, which does not).
                //
                // Worth knowing that the A/B did NOT catch this: its section check compares the SET of
                // remapped section NAMES, and where `drawindexed` sits is a line inside a section.
                S::moveDrawIndexed(run, objs),
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory BarbaraFixer::v6_1ToBarbaraSummertime() {
        return IniFixBuilderFuncs::barbara6_1ToBarbaraSummertime();
    }
}
