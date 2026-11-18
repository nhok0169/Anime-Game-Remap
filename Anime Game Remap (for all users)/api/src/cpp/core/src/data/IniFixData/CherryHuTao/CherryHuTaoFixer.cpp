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

#include "AGRemapCore/data/IniFixData/CherryHuTao/CherryHuTaoFixer.h"

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ColourReplaceFilter.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/InvertAlphaFilter.h"
#include "AGRemapCore/constants/Colours.h"
#include "AGRemapCore/model/textures/Colour.h"
#include "AGRemapCore/model/textures/ColourRange.h"


namespace AGRemapCore {
    namespace {
        // The green a lightmap uses to mark an ordinary, non-emissive surface.

        // No gamma correction on the way out. Every other texture edit here leaves the metadata
        // alone and lets TextureFile decide; this one sets it to 1 explicitly, which is the
        // identity, because a LIGHTMAP is not a picture -- its channels are material parameters and
        // correcting them the way you would correct a colour makes the numbers wrong.
        const double NoGammaCorrection = 1.0;


        std::vector<GIMISteps::RegRef> reflectionKeys(const std::string& obj) {
            return {"ResourceRef" + obj + "Diffuse", "ResourceRef" + obj + "LightMap", "$CharacterIB"};
        }


        /**
         * The bands CherryHuTao's body lightmap uses for the emissive parts of her Lantern Rite
         * outfit -- the lantern glow and the two trim colours around it.
         *
         * HuTao's shader has no emission to drive, so those texels are flattened to the ordinary
         * green and the outfit stops glowing through her default one. The alpha floor of 65 on every
         * range is what keeps the match to the emissive texels: below it the channel means something
         * else entirely.
         */
        ColourOrRangeSet emissiveBands() {
            return ColourOrRangeSet{
                ColourRange(Colour(0, 120, 110, 65), Colour(255, 140, 255, 75)),
                ColourRange(Colour(0, 120, 0, 65), Colour(255, 140, 200, 75)),
                ColourRange(Colour(0, 0, 200, 65), Colour(30, 30, 255, 75))};
        }


        void invertAlpha(TextureFile& texFile) {
            InvertAlphaFilter filter;
            filter.transform(texFile);
        }


        void flattenEmission(TextureFile& texFile) {
            texFile.setGamma(NoGammaCorrection);

            ColourReplaceFilter filter(Colours::LightMapGreen, emissiveBands());
            filter.transform(texFile);
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::cherryHuTao5_3() {
        using S = GIMISteps;
        // All four objects drop the reflection-support keys; head and dress ALSO drop the
        // normal map at ps-t0 and shift up into the gap. Body and extra do not shift.
        std::vector<GIMISteps::RegRef> headRem = reflectionKeys("Head");
        headRem.push_back({"ps-t0"});
        std::vector<GIMISteps::RegRef> dressRem = reflectionKeys("Dress");
        dressRem.push_back({"ps-t0"});
        // THE 5.3 FIX for CherryHuTao -> HuTao, verified only against the old script at
        // --version 5.3 --fromVersion 5.3 -- the game cannot be rolled back to play it.
        // THE MERGE back onto HuTao, who has no extra and no dress of her own: CherryHuTao's
        // head and extra land on HuTao's head, her body and dress on the body. Its map is
        // {"head": ["head", "extra"], "body": ["body", "dress"]} -- TARGET <- sources, because
        // this is a GIMIObjMergeFixer. Nothing is omitted, so nothing is doubled.
        const S::Splits objs = {{"head", {"head"}}, {"extra", {"head"}},
                                 {"body", {"body"}}, {"dress", {"body"}}};

        return S::fixer([=](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                // One edit per SOURCE object, which is what a merge needs -- all three land on the
                // merged body, and srcObj is what tells them apart.
                S::texEdit(run, objs, {"body", "ps-t0", "TransparentBodyDiffuse", &invertAlpha, true, "body"}),
                S::texEdit(run, objs, {"body", "ps-t1", "TransparentyDressDiffuse", &invertAlpha, true, "dress"}),
                S::texEdit(run, objs, {"body", "ps-t1", "OpaqueBodyLightMap", &flattenEmission, true, "body"}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_body_diffuse", IniKeywords::This, "TransparentBodyDiffuse", &invertAlpha, true}),
                // (her dress shares her body's diffuse: one texture, one recolour, so it takes ONE edit -- the body's)
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "OpaqueBodyLightMap", &flattenEmission, true}),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", headRem},
                                   {"body", reflectionKeys("Body")},
                                   {"dress", dressRem},
                                   {"extra", reflectionKeys("Extra")}}),
                S::removeFixCalls(run, objs),
                S::remapRegs(run, {{"head", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true}}},
                                  {"dress", {{"ps-t1", {{"ps-t0"}}, true}, {"ps-t2", {{"ps-t1"}}, true}}}}),
                S::rename(run, {}),                         // the split renamed the drawn objects
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // ---- what this row does with the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::cherryHuTao6_1() {
        using S = GIMISteps;
        // ---- the reflection sections ----
        //
        // UNIONED per target rather than kept per source, which is safe in a way the shift below is
        // not: a key that is not in the part is not removed, so handing the head's copy the extra's
        // keys as well costs nothing and reads more simply than four source-keyed entries.
        std::vector<GIMISteps::RegRef> headRemovals = reflectionKeys("Head");
        for (const GIMISteps::RegRef& key : reflectionKeys("Extra")) {
            headRemovals.push_back(key);
        }
        std::vector<GIMISteps::RegRef> bodyRemovals = reflectionKeys("Body");
        for (const GIMISteps::RegRef& key : reflectionKeys("Dress")) {
            bodyRemovals.push_back(key);
        }
        // ---- the shift, and why it MUST be source-keyed ----
        //
        // The skin's head and its dress carry a normal map on ps-t0 that HuTao does not read, so
        // both lose it and shift down a slot. Its body and its extra do not -- and they land on the
        // SAME two targets, in the other group.
        //
        // Target-keyed, this would shift the body-sourced and extra-sourced copies as well: their
        // diffuse would move to a slot the shader reads as a normal map and their lightmap would
        // vanish. The .ini file would still look entirely reasonable.
        const std::vector<GIMISteps::RegRemapRule> shift = {
            {"ps-t1", {"ps-t0"}}, {"ps-t2", {"ps-t1"}}};
        // Remapped onto HuTao -- the MERGE that undoes hutao6_1's split, and the most involved fix
        // in the repo.
        //
        // Four of the skin's objects come back through HuTao's two: her head takes the skin's head
        // and its glasses ('extra'), her body the skin's body and its skirt ('dress'). Two sources
        // on each target means TWO .ini files, and the game overlaps them.
        // Claim order: the mod's own file gets the head and the body, the generated copy the extra
        // and the dress -- which is the way round the old script's own output has it.
        const S::Splits objs = {{"head", {"head"}}, {"extra", {"head"}},
                                 {"body", {"body"}}, {"dress", {"body"}}};

        // moveDrawIndexed stays false: the pure-Python row carries none of the Ib* entries.
        return S::fixer([=](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::split(run, objs),
                S::blendRemap(run),
                // ---- the three texture edits ----
                //
                // All three name the register the texture sits on BEFORE the shift, since the collectors run
                // first -- so the dress's diffuse is named at ps-t1 even though it ends up on ps-t0.
                //
                // Each is source-keyed. The dress's diffuse edit and the body's lightmap edit are both
                // "target body, ps-t1", and only the srcObj tells them apart.
                S::texEdit(run, objs, {"body", "ps-t0", "TransparentBodyDiffuse", &invertAlpha, true, "body"}),
                S::texEdit(run, objs, {"body", "ps-t1", "OpaqueBodyLightMap", &flattenEmission, true, "body"}),
                S::texEdit(run, objs, {"body", "ps-t1", "TransparentyDressDiffuse", &invertAlpha, true, "dress"}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_body_diffuse", IniKeywords::This, "TransparentBodyDiffuse", &invertAlpha, true}),
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "OpaqueBodyLightMap", &flattenEmission, true}),
                // (her dress shares her body's diffuse: one texture, one recolour, so it takes ONE edit -- the body's)
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", headRemovals}, {"body", bodyRemovals}}),
                S::srcRemoveRegs(run, objs, {{"head", {"ps-t0"}}, {"dress", {"ps-t0"}}}),
                S::removeFixCalls(run, objs, true, {IniKeywords::TexFxTransparency0}),
                S::srcRemapRegs(run, objs, {{"head", shift}, {"dress", shift}}),
                S::rename(run, {}),                         // the split renamed the drawn objects
                // NNFix on both targets, and TexFx naming ps-t0 as the diffuse's home once the shift has put
                // it there (TN.0, not TN.1). TexFx is opt-in and adds nothing to a mod that never bound
                // ps-t69 or ps-t70.
                S::fixCalls(run, objs, {{"head", {IniKeywords::NNFixPath, IniKeywords::TexFxTransparency0}},
                                       {"body", {IniKeywords::NNFixPath, IniKeywords::TexFxTransparency0}}}),
                S::remapHashes(run, objs),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"}, IniComments::GIMIObjMergerPreamble);
    }


    IniFixBuilder::Factory CherryHuTaoFixer::v6_1() {
        return IniFixBuilderFuncs::cherryHuTao6_1();
    }
}
