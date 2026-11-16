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

#include "AGRemapCore/data/IniFixData/ShenheFrostFlower/ShenheFrostFlowerFixer.h"

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::shenheFrostFlower5_7() {
        using S = GIMISteps;
        // THE 5.7 FIX for ShenheFrostFlower -> Shenhe, verified only against the old script at
        // --version 5.7 --fromVersion 5.7 -- the game cannot be rolled back to play it.
        // Its map is {"head": ["head", "head", "head"], "body": ["head", "body", "extra"]} --
        // TARGET <- sources. Shenhe's head is fed by ShenheFrostFlower's head three times AND
        // her body by that same head once, so the head has FOUR targets once inverted. That is
        // the three-file merge this character is known for.
        const S::Splits objs = {{"head", {"head", "head", "head", "body"}},
                                 {"body", {"body"}}, {"extra", {"body"}},
                                 {"dress", {"dress", "dress", "dress"}}};

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                // The head copies draw no geometry of their own.
                S::newVals(run, {{"head", {{"ib", "null"}}}}),
                S::carryToggles(run)
                // ---- the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::shenheFrostFlower4_4() {
        using S = GIMISteps;
        // THE 4.4 FIX for ShenheFrostFlower -> Shenhe, verified only against the old script at
        // --version 4.4 --fromVersion 4.4 -- the game cannot be rolled back to play it.
        // THE MERGE: Shenhe has no extra, so ShenheFrostFlower's body and extra both land on
        // her body. Its map is {"body": ["body", "extra"]} -- head and dress are OMITTED, so
        // each goes into every generated file and is written out twice here.
        const S::Splits objs = {{"head", {"head", "head"}}, {"body", {"body"}},
                                 {"extra", {"body"}}, {"dress", {"dress", "dress"}}};

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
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

    IniFixBuilder::Factory IniFixBuilderFuncs::shenheFrostFlower6_1() {
        using S = GIMISteps;
        // Remapped onto Shenhe -- the widest MERGE here, and the mirror of shenhe6_1's split.
        //
        // The skin draws head, body, dress and extra. Shenhe draws head, body and dress. What makes
        // this wider than Keqing's merge is that THREE of the skin's objects have to come through
        // Shenhe's single body draw call -- her head included, because the skin's head mesh carries
        // outfit geometry Shenhe's head index range is too small to show.
        //
        // Three sources on one target means THREE .ini files: the mod's own, plus RemapFix1 and
        // RemapFix2. The game loads all three and overlaps them.
        // ---- how to read this ----
        //
        // Each entry is one source object and the targets it becomes, and a target's claims are
        // handed out in the order they appear ACROSS the whole list: first claim keeps the mod's
        // own file, second goes to RemapFix1, third to RemapFix2. Reading the claims out in order:
        //
        //     mod's own file    head <- head    body <- head     dress <- dress
        //     RemapFix1         head <- head    body <- body     dress <- dress
        //     RemapFix2         head <- head    body <- extra    dress <- dress
        //
        // which is exactly the pure-Python row's three columns
        // ({"head": ["head", "head", "head"], "body": ["head", "body", "extra"],
        //   "dress": ["dress", "dress", "dress"]}), written the other way round.
        //
        // Listing the same source/target pair repeatedly is how a graph is asked for in EVERY file
        // rather than just the first -- the same mechanism GIMISteps::split uses to put
        // the blend, position, texcoord and face in all three. Without the repeats, RemapFix1 and
        // RemapFix2 would carry a body and nothing to wear it on.
        const S::Splits objs = {{"head", {"head", "body", "head", "head"}},
                                 {"body", {"body"}},
                                 {"extra", {"body"}},
                                 {"dress", {"dress", "dress", "dress"}}};

        // moveDrawIndexed stays false: the pure-Python row carries none of the Ib* entries that
        // switch it on.
        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeFixCalls(run, objs),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                // SHENHE'S HEAD IS NEVER DRAWN, in any of the three files. It is here to bind the head's
                // textures, not its geometry: the skin's head mesh is already coming through the body draw
                // call above, and letting the head index range draw it as well puts a second copy of the
                // same triangles in the same place.
                //
                // Existing values are replaced and a part with no 'ib' does not grow one, so this is a
                // no-op on a mod that never bound one.
                S::newVals(run, {{"head", {{IniKeywords::Ib, "null"}}}}),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }


    IniFixBuilder::Factory ShenheFrostFlowerFixer::v6_1() {
        return IniFixBuilderFuncs::shenheFrostFlower6_1();
    }
}
