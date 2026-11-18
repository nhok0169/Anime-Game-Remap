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

#include "AGRemapCore/data/IniFixData/JeanCN/JeanCNFixer.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniFixData/JeanShading.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::jeanCN5_5ToJeanSea() {
        using S = GIMISteps;
        // THE 5.5 FIX for JeanCN -> JeanSea, verified only against the old script at
        // --version 5.5 --fromVersion 5.5 -- the game cannot be rolled back to play it.
        // jeanCN5_5 names the head explicitly where jean5_5 omits it, but for a SPLIT that is
        // the same thing -- one generated file, so an omitted object passes through once.
        const S::Splits objs = {{"head", {"head"}}, {"body", {"body", "dress"}}};

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::texEdit(run, objs, {"body", "ps-t1", "ShadeLightMap", &JeanShading::liftLowAlpha}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "ShadeLightMap", &JeanShading::liftLowAlpha}),
                S::firstIndex(run, objs),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::newVals(run, {{"dress", {{"ib", "null"}}}}),
                S::carryToggles(run)
                // ---- what this row does with the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::jeanCN5_5ToJean() {
        using S = GIMISteps;
        // THE 5.5 FIX for JeanCN -> Jean, verified only against the old script at
        // --version 5.5 --fromVersion 5.5 -- the game cannot be rolled back to play it.
        const S::Splits objs = S::oneToOne({"head", "body"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::rename(run, S::targetsOf(objs)),
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // The mirror of jean5_5ToJeanCN: a plain one-to-one remap.

                // ---- what this row does with the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::jeanCN4_0ToJean() {
        using S = GIMISteps;
        // THE 4.0 FIX for JeanCN -> Jean. Kept for the historical record: the game cannot be
        // rolled back, so an A/B against the old script at --version 4.0 --fromVersion 4.0 is
        // the whole of its verification.
        const S::Splits objs = S::oneToOne({"head", "body"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // Nothing in this row's pure-Python body removes the mod's own ORFix/NNFix calls, and
                // nothing re-issues them, so both halves of that machinery stay off. Leaving the removal
                // on would delete the modder's call with nothing putting it back.
                // (the mod's own fix calls are kept)
                S::rename(run, S::targetsOf(objs)),
                // ...and the default NNFix re-issue. An objFixCalls entry REPLACES the default
                // for its target, including with an empty list, and it is keyed by TARGET -- a
                // split's second copy is its own target and needs its own entry.
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // The mirror of jean4_0ToJeanCN: a plain one-to-one remap.

                // ---- the three 6.1-era defaults this row predates ----
                //
                // The face register swap corrects something GI 6.x did to the shader; at 4.0 the diffuse
                // still belongs on faceDiffuseReg.
                // (no face swap)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::jeanCN4_0ToJeanSea() {
        using S = GIMISteps;
        // THE 4.0 FIX for JeanCN -> JeanSea. Kept for the historical record: the game cannot be
        // rolled back, so an A/B against the old script at --version 4.0 --fromVersion 4.0 is
        // the whole of its verification.
        // The mirror of jean4_0ToJeanSea.
        const S::Splits objs = {{"head", {"head"}}, {"body", {"body", "dress"}}};

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // Nothing in this row's pure-Python body removes the mod's own ORFix/NNFix calls, and
                // nothing re-issues them, so both halves of that machinery stay off. Leaving the removal
                // on would delete the modder's call with nothing putting it back.
                // (the mod's own fix calls are kept)
                S::rename(run, {}),                         // the split renamed the drawn objects
                // ...and the default NNFix re-issue. An objFixCalls entry REPLACES the default
                // for its target, including with an empty list, and it is keyed by TARGET -- a
                // split's second copy is its own target and needs its own entry.
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // ---- the three 6.1-era defaults this row predates ----
                //
                // The face register swap corrects something GI 6.x did to the shader; at 4.0 the diffuse
                // still belongs on faceDiffuseReg.
                // (no face swap)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::jeanCN6_1ToJean() {
        using S = GIMISteps;
        // The ordinary CN-skin remap -- a genuinely different model, so see GIMISteps for
        // what that shape does. Nothing here is JeanCN-specific beyond her drawn objects.
        const S::Splits objs = S::oneToOne({"head", "body"});

        // moveDrawIndexed stays false: the pure-Python row for JeanCN carries none of the Ib*
        // entries Amber's does.
        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeFixCalls(run, objs),
                S::rename(run, S::targetsOf(objs)),
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::jeanCN6_1ToJeanSea() {
        using S = GIMISteps;
        // THE SPLIT. JeanSea's cape is a 'dress' object JeanCN has no geometry for at all, so JeanCN's
        // body graph is emitted twice -- once carrying JeanSea's body index (7662) and once her
        // dress index (52542), both under JeanSea's own ib hash.
        //
        // 'head' is listed even though it maps to itself: objSplits is all-or-nothing, and an
        // object left out of it is dropped from the remap entirely.
        const S::Splits objs = {{"head", {"head"}}, {"body", {"body", "dress"}}};

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                // The body's lightmap, shaded so JeanSea's cape does not read as a hard edge against the
                // body underneath it. Deliberately NOT applied to the dress copy: the pure-Python original
                // declares this edit against the mod's own 'body' and its RegTexEdit fires per NEW object,
                // so the dress -- which is not an object JeanCN has an edit for -- keeps the untouched
                // lightmap. The integration golden pins that asymmetry
                // (Testing/Integration Tester/.../expected_fullFix_someFix/multiFix/select/Jean/), where
                // the body section points at ...ShadeLightMapJeanSeaRemapTex0 and the dress section at the
                // original ...BodyLightMap.
                S::texEdit(run, objs, {"body", "ps-t1", "ShadeLightMap", &JeanShading::liftLowAlpha}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "ShadeLightMap", &JeanShading::liftLowAlpha}),
                S::firstIndex(run, objs),
                S::removeFixCalls(run, objs),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                // The dress copy inherited JeanCN's body 'ib', which is not its own. The pure-Python row
                // writes "null" over it and so does this.
                S::newVals(run, {{"dress", {{IniKeywords::Ib, "null"}}}}),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory JeanCNFixer::v6_1ToJean() {
        return IniFixBuilderFuncs::jeanCN6_1ToJean();
    }


    IniFixBuilder::Factory JeanCNFixer::v6_1ToJeanSea() {
        return IniFixBuilderFuncs::jeanCN6_1ToJeanSea();
    }
}
