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

#include "AGRemapCore/data/IniFixData/Shenhe/ShenheFixer.h"

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::shenhe4_0() {
        using S = GIMISteps;
        // THE 4.0 FIX for Shenhe -> ShenheFrostFlower. Kept for the historical record: the game cannot be
        // rolled back, so an A/B against the old script at --version 4.0 --fromVersion 4.0 is
        // the whole of its verification.
        // THE SPLIT: her dress becomes ShenheFrostFlower's dress AND its extra.
        const S::Splits objs = {{"head", {"head"}}, {"body", {"body"}}, {"dress", {"dress", "extra"}}};

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // The dress drops ps-t2 and pulls ps-t3 down into its place.
                S::removeRegs(run, {{"dress", {"ps-t2"}}}),
                // Nothing in this row's pure-Python body removes the mod's own ORFix/NNFix calls, and
                // nothing re-issues them, so both halves of that machinery stay off. Leaving the removal
                // on would delete the modder's call with nothing putting it back.
                // (the mod's own fix calls are kept)
                S::remapRegs(run, {{"dress", {{"ps-t3", {{"ps-t2"}}, true}}}}),
                S::rename(run, {}),                         // the split renamed the drawn objects
                // ...and the default NNFix re-issue. An objFixCalls entry REPLACES the default
                // for its target, including with an empty list, and it is keyed by TARGET -- a
                // split's second copy is its own target and needs its own entry.
                S::fixCalls(run, objs, {{"head", std::vector<std::string>{}},
                                       {"body", std::vector<std::string>{}},
                                       {"dress", std::vector<std::string>{}},
                                       {"extra", std::vector<std::string>{}}}),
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

    IniFixBuilder::Factory IniFixBuilderFuncs::shenhe6_1() {
        using S = GIMISteps;
        // Remapped onto ShenheFrostFlower -- a SPLIT, and a smaller one than KeqingOpulent's: only
        // the dress divides.
        //
        // Shenhe draws head, body and dress. ShenheFrostFlower draws those three plus an 'extra',
        // the Lantern Rite skin's separate skirt panel. Nothing in a Shenhe mod carries geometry
        // for it, so the dress graph is emitted twice -- once at the skin's dress index (66588) and
        // once at its extra index (70068), both under the skin's own ib hash.
        // 'head' and 'body' map to themselves and are listed anyway: objSplits is all-or-nothing,
        // and an object left out of it is dropped from the remap entirely.
        const S::Splits objs = {{"head", {"head"}}, {"body", {"body"}}, {"dress", {"dress", "extra"}}};

        // moveDrawIndexed stays false: the pure-Python row carries none of the Ib* entries that
        // switch it on.
        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                // ---- the dress's register shift ----
                //
                // Shenhe's dress binds four textures; the skin's dress shader reads three, and its third
                // slot holds what Shenhe keeps in her fourth. So ps-t2 goes and ps-t3 slides down into the
                // hole it leaves.
                //
                // BOTH TARGETS NEED IT, and that is the half worth pausing on. These fields name the
                // TARGET's objects, applied after the split -- so one entry for 'dress' would leave the
                // 'extra' copy, which came off exactly the same source graph, still binding a ps-t2 the
                // shader was not expecting. The pure-Python row does not have to say this twice because its
                // filters run BEFORE the split, on the single source object.
                //
                // A mod whose dress binds neither register is untouched by both, which is the common case:
                // most Shenhe mods carry only a diffuse and a lightmap.
                S::removeRegs(run, {{"dress", {"ps-t2"}}, {"extra", {"ps-t2"}}}),
                S::removeFixCalls(run, objs),
                S::remapRegs(run, {{"dress", {{"ps-t3", {"ps-t2"}}}},
                                  {"extra", {{"ps-t3", {"ps-t2"}}}}}),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory ShenheFixer::v6_1() {
        return IniFixBuilderFuncs::shenhe6_1();
    }
}
