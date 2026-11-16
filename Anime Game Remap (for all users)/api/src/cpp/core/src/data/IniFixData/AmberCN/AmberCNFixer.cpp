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

#include "AGRemapCore/data/IniFixData/AmberCN/AmberCNFixer.h"

#include <string>
#include <vector>

#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::amberCN4_0() {
        using S = GIMISteps;
        // THE 4.0 FIX, and its pure-Python row's body is empty -- which means a plain
        // one-to-one remap, not an absent one: hashes swapped, indices forward-looked-up,
        // sections renamed. Everything the 6.1 row adds on top (the NNFix/ORFix re-issue, any
        // register shuffle, moveDrawIndexed) arrived in later versions and is deliberately
        // absent here. Kept for the historical record; the game cannot be rolled back to 4.0
        // to confirm it in play, so the A/B against the old script at --version 4.0 is the
        // whole of its verification.
        const S::Splits objs = S::oneToOne({"head", "body"});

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
                                       {"body", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // AND NO FACE REGISTER SWAP. That swap corrects something GI 6.x did to the shader; at
                // 4.0 the diffuse still belongs on ps-t0, so applying it moves a correct binding to the
                // wrong register. It has no pure-Python equivalent and the old script produces none.
                // (no face swap)
            };
        }, {"face"});
    }
    IniFixBuilder::Factory IniFixBuilderFuncs::amberCN5_7() {
        using S = GIMISteps;
        // THE 5.7 FIX, which is amberCN4_0 plus ONE thing: the draw call moves.
        // Verified only against the old script at --version 5.7 --fromVersion 5.7;
        // the game cannot be rolled back to play it.
        const S::Splits objs = S::oneToOne({"head", "body"});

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
                // Applies to head and body.
                S::moveDrawIndexed(run, objs),
                // NO FIX CALL ON ANY OBJECT. fixCalls re-issues NNFix by default, which is
                // 6.1-era behaviour -- this row predates the whole NNFix/ORFix layer and its
                // pure-Python body carries none of it, so every drawn object gets an empty list. An
                // empty list REPLACES the default rather than adding to it.
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // AND NO FACE REGISTER SWAP. That swap corrects something GI 6.x did to the shader; at
                // 4.0 the diffuse still belongs on ps-t0, so applying it moves a correct binding to the
                // wrong register. It has no pure-Python equivalent and the old script produces none.
                // (no face swap)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory AmberCNFixer::v4_0() {
        return IniFixBuilderFuncs::amberCN4_0();
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::amberCN6_1() {
        using S = GIMISteps;
        // Remapped onto Amber, a genuinely different model -- see GIMISteps for what
        // that shape does. Only what AmberCN does differently lives here.
        const S::Splits objs = S::oneToOne({"head", "body"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeFixCalls(run, objs),
                S::rename(run, S::targetsOf(objs)),
                // AmberCN's fix DOES move the shared draw call onto her drawn objects. Mona's and Rosaria's do
                // not, despite their .ini files having the same shape -- see GIMISteps::moveDrawIndexed.
                S::moveDrawIndexed(run, objs),
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory AmberCNFixer::v6_1() {
        return IniFixBuilderFuncs::amberCN6_1();
    }
}
