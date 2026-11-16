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

#include "AGRemapCore/data/IniFixData/XingqiuBamboo/XingqiuBambooFixer.h"

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::xingqiuBamboo4_4() {
        using S = GIMISteps;
        // THE 4.4 FIX for XingqiuBamboo -> Xingqiu, verified only against the old script at
        // --version 4.4 --fromVersion 4.4 -- the game cannot be rolled back to play it.
        // THE MERGE: Xingqiu has no dress, so XingqiuBamboo's head and dress both land on his
        // head. Its map is {"head": ["head", "dress"]}; the BODY is omitted, so it is the one
        // written twice.
        const S::Splits objs = {{"head", {"head"}}, {"dress", {"head"}}, {"body", {"body", "body"}}};

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", {"ps-t2"}}}),
                S::remapRegs(run, {{"head", {{"ps-t3", {{"ps-t2"}}, true}}}}),
                S::rename(run, {}),                         // the split renamed the drawn objects
                // The external libraries this row re-issues, keyed by TARGET. An empty list means
                // none, and REPLACES the template's default NNFix.
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // ---- what this row does with the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::xingqiuBamboo6_1() {
        using S = GIMISteps;
        // Remapped onto Xingqiu -- the MERGE that undoes xingqiu6_1's split.
        //
        // The skin's head and its outer robe ('dress') both come back through Xingqiu's head, which
        // is two .ini files. His body takes the skin's body, and has to appear in BOTH files or the
        // second one draws a head with no body under it.
        // 'body' listed twice against the same target is not a typo: the first lands in group 0 and
        // the second collides and lands in group 1, which is the same mechanism that creates the
        // extra group in the first place and the only way to ask for a graph in every file.
        const S::Splits objs = {{"head", {"head"}}, {"dress", {"head"}}, {"body", {"body", "body"}}};

        // objFixCalls left alone: NNFix on every object, which is the 6.1 default and what the
        // pure-Python row spells out by hand.
        //
        // moveDrawIndexed stays false: the pure-Python row carries none of the Ib* entries.
        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // ---- the head's register shift ----
                //
                // SOURCE-keyed, and this is the smallest example of why that field exists. The skin's HEAD
                // binds a ps-t2 Xingqiu does not read, with what he wants on ps-t3; its DRESS does not, and
                // both land on his head in different groups. Keyed by target, the dress copy would lose a
                // ps-t2 it needs and gain a ps-t3 it does not have.
                S::srcRemoveRegs(run, objs, {{"head", {"ps-t2"}}}),
                S::removeFixCalls(run, objs),
                S::srcRemapRegs(run, objs, {{"head", {{"ps-t3", {"ps-t2"}}}}}),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }


    IniFixBuilder::Factory XingqiuBambooFixer::v6_1() {
        return IniFixBuilderFuncs::xingqiuBamboo6_1();
    }
}
