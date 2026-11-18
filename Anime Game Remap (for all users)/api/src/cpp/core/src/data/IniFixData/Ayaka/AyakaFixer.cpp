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

#include "AGRemapCore/data/IniFixData/Ayaka/AyakaFixer.h"

#include <utility>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/TexCreator.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/TransparencyAdjustFilter.h"
#include "AGRemapCore/constants/Colours.h"
#include "AGRemapCore/model/textures/Colour.h"


namespace AGRemapCore {
    namespace {
        // The flat normal map a 4.0-era row invents, matching that row's
        // TexCreator(1024, 1024, colour = Colours.NormalMapYellow) exactly.
        const int NormalMapSize4_0 = 1024;
    }


    namespace {
        // 1 / 2.2, spelled as the division so it reads as the sRGB exponent it is -- the same
        // metadata DarkDiffuse sets, and for the same reason: save() applies it through
        // GammaFilter immediately before encoding, which is the only point at which the correction
        // is wanted.
        const double Gamma = 1.0 / 2.2;

        const int NormalMapSize = 1024;

        // AyakaSpringbloom's normal map is a muted purple, Colours.NormalMapPurple1 -- NOT the flat
        // (128, 128, 255) blue most characters use. A normal map is a direction field, so the
        // colour IS the data.

        // Nearly transparent rather than fully: 1 and not 0, for the reason XianglingFixer records
        // -- a 0 can be optimised away by the encoder where a 1 survives the BC7 round trip.
        const int NearlyTransparent = 1;

        // The dress keeps most of its opacity. 177 is the pure-Python row's own number and there is
        // no derivation for it -- it is what looked right to the maintainer.
        const int DressAlpha = 177;

        // A lightmap's alpha is a material parameter, not opacity, and Ayaka's reads brighter than
        // her skin's shader expects. An ADJUSTMENT rather than a set, clamped.
        const int LightMapAlphaChange = -78;


        void makeHeadTransparent(TextureFile& texFile) {
            TexEditor::setTransparency(texFile, NearlyTransparent);
            texFile.setGamma(Gamma);
        }


        void makeDressOpaque(TextureFile& texFile) {
            TexEditor::setTransparency(texFile, DressAlpha);
            texFile.setGamma(Gamma);
        }


        void brightenLightMap(TextureFile& texFile) {
            TransparencyAdjustFilter filter(LightMapAlphaChange);
            filter.transform(texFile);
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::ayaka5_7() {
        using S = GIMISteps;
        // THE 5.7 FIX for Ayaka -> AyakaSpringbloom, verified only against the old script at
        // --version 5.7 --fromVersion 5.7 -- the game cannot be rolled back to play it.
        // head, body AND DRESS: drawnObjs is the PARSE row's object set
        // ([{"head", "body", "dress"}]), not the list of objects the fixer row happens to
        // name in its removals. Reading the fixer row alone drops her dress remap entirely.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::texEdit(run, objs, {"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"body", "ps-t1", "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"dress", "ps-t0", "OpaqueDiffuse", &makeDressOpaque}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_head_diffuse", IniKeywords::This, "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"tex_dress_diffuse", IniKeywords::This, "OpaqueDiffuse", &makeDressOpaque}),
                S::firstIndex(run, objs),
                // NO REGISTER SHIFT, and that is the whole difference from ayaka5_6. By 5.7 the normal
                // map binds straight at ps-t0 with no ps-t0 -> ps-t1 duplication; ayaka6_1 then puts the
                // shift BACK, so interpolating between the neighbours gives the wrong row.
                //
                // NO TexFx EITHER: ayaka5_7 drops the TexFxRemove and the re-issue that ayaka5_6 has.
                S::removeRegs(run, {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}}),
                S::rename(run, S::targetsOf(objs)),
                // IbRemapData + IbDrawIndexedRename + IbTempToDrawIndexed + the postModel
                // drawindexed removal, all four of which this flag is.
                S::moveDrawIndexed(run, objs),
                S::fixCalls(run, objs, {{"head", {IniKeywords::ORFixPath}},
                                       {"body", {IniKeywords::ORFixPath}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                // ---- the 6.1-era defaults, and 5.x's own draw-call move ----
                // (no face swap)
                S::texAdd(run, {"head", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                S::texAdd(run, {"body", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                               S::carryToggles(run)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::ayaka5_6() {
        using S = GIMISteps;
        // THE 5.6 FIX for Ayaka -> AyakaSpringbloom, verified only against the old script at
        // --version 5.6 --fromVersion 5.6 -- the game cannot be rolled back to play it.
        // head, body AND DRESS: drawnObjs is the PARSE row's object set
        // ([{"head", "body", "dress"}]), not the list of objects the fixer row happens to
        // name in its removals. Reading the fixer row alone drops her dress remap entirely.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::texEdit(run, objs, {"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"body", "ps-t1", "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"dress", "ps-t0", "OpaqueDiffuse", &makeDressOpaque}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_head_diffuse", IniKeywords::This, "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"tex_dress_diffuse", IniKeywords::This, "OpaqueDiffuse", &makeDressOpaque}),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}}),
                S::remapRegs(run, {{"head", {{"ps-t1", {{"ps-t2"}}, true},
                                            {"ps-t0", {{"ps-t0"}, {"ps-t1"}}, true}}},
                                  {"body", {{"ps-t2", {{"ps-t3"}}, true},
                                            {"ps-t1", {{"ps-t2"}}, true},
                                            {"ps-t0", {{"ps-t0"}, {"ps-t1"}}, true}}}}),
                S::rename(run, S::targetsOf(objs)),
                S::fixCalls(run, objs, {{"head", {IniKeywords::ORFixPath, IniKeywords::TexFxTransparency1}},
                                       {"body", {IniKeywords::ORFixPath, IniKeywords::TexFxTransparency1}},
                                       {"dress", std::vector<std::string>{}}}),
                S::remapHashes(run, objs),
                // ---- the 6.1-era defaults, and 5.x's own draw-call move ----
                // (no face swap)
                // PURPLE from 5.6 on, where ayaka4_0 invents a yellow one.
                S::texAdd(run, {"head", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                S::texAdd(run, {"body", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                               S::carryToggles(run)
            };
        }, {"face"});
    }
    IniFixBuilder::Factory IniFixBuilderFuncs::ayaka5_4() {
        using S = GIMISteps;
        // THE 5.4 FIX for Ayaka -> AyakaSpringbloom, verified only against the old script at
        // --version 5.4 --fromVersion 5.4 -- the game cannot be rolled back to play it.
        // head, body AND DRESS: drawnObjs is the PARSE row's object set
        // ([{"head", "body", "dress"}]), not the list of objects the fixer row happens to
        // name in its removals. Reading the fixer row alone drops her dress remap entirely.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::texEdit(run, objs, {"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"body", "ps-t1", "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"dress", "ps-t0", "OpaqueDiffuse", &makeDressOpaque}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_head_diffuse", IniKeywords::This, "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"tex_dress_diffuse", IniKeywords::This, "OpaqueDiffuse", &makeDressOpaque}),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}}),
                S::remapRegs(run, {{"head", {{"ps-t1", {{"ps-t2"}}, true},
                                            {"ps-t0", {{"ps-t0"}, {"ps-t1"}}, true}}},
                                  {"body", {{"ps-t2", {{"ps-t3"}}, true},
                                            {"ps-t1", {{"ps-t2"}}, true},
                                            {"ps-t0", {{"ps-t0"}, {"ps-t1"}}, true}}}}),
                S::rename(run, S::targetsOf(objs)),
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                // ---- the 6.1-era defaults, and 5.x's own draw-call move ----
                // (no face swap)
                // PURPLE from 5.6 on, where ayaka4_0 invents a yellow one.
                S::texAdd(run, {"head", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                S::texAdd(run, {"body", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                               S::carryToggles(run)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::ayaka4_0() {
        using S = GIMISteps;
        // THE 4.0 FIX for Ayaka -> AyakaSpringbloom, verified only against the old script at
        // --version 4.0 --fromVersion 4.0 -- the game cannot be rolled back to play it.
        // head, body AND DRESS: drawnObjs is the PARSE row's object set
        // ([{"head", "body", "dress"}]), not the list of objects the fixer row happens to
        // name in its removals. Reading the fixer row alone drops her dress remap entirely.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                // Three edits, all named separately by the pure-Python row's single RegTexEdit.
                // One edit per OBJECT, as ayaka4_0's PARSE row declares them -- head/ps-t0,
                // body/ps-t1, dress/ps-t0. The fix row's RegTexEdit names only the registers; which
                // object owns each edit is the parser's half of the pair, and reading only the fixer
                // row puts all three on the head.
                S::texEdit(run, objs, {"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"body", "ps-t1", "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"dress", "ps-t0", "OpaqueDiffuse", &makeDressOpaque}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_head_diffuse", IniKeywords::This, "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"tex_dress_diffuse", IniKeywords::This, "OpaqueDiffuse", &makeDressOpaque}),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}}),
                //   ^ no ORFix/NNFix entry in its removal set, so the mod's own survive.
                // (the mod's own fix calls are kept)
                S::remapRegs(run, {{"head", {{"ps-t1", {{"ps-t2"}}, true},
                                            {"ps-t0", {{"ps-t0"}, {"ps-t1"}}, true}}},
                                  {"body", {{"ps-t2", {{"ps-t3"}}, true},
                                            {"ps-t1", {{"ps-t2"}}, true},
                                            {"ps-t0", {{"ps-t0"}, {"ps-t1"}}, true}}}}),
                S::rename(run, S::targetsOf(objs)),
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                // ---- what this row does with the 6.1-era defaults ----
                // (no face swap)
                S::texAdd(run, {"head", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize4_0, NormalMapSize4_0, Colours::NormalMapYellow)}),
                S::texAdd(run, {"body", "ps-t0", "NormalMap",
                               TexCreator(NormalMapSize4_0, NormalMapSize4_0, Colours::NormalMapYellow)}),
                               S::carryToggles(run)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::ayaka6_1() {
        // Ayaka onto AyakaSpringbloom, a different model of the same character: the steps below, in this order
        using S = GIMISteps;
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),                         // her blend buffer onto AyakaSpringbloom's vertex groups

                // three texture edits, on the registers they sit at BEFORE the register shift below
                S::texEdit(run, objs, {"head", "ps-t0", "TransparentDiffuse", &makeHeadTransparent}),   // alpha 1
                S::texEdit(run, objs, {"body", "ps-t1", "BrightLightMap", &brightenLightMap}),          // alpha - 78
                S::texEdit(run, objs, {"dress", "ps-t0", "OpaqueDiffuse", &makeDressOpaque}),           // alpha 177
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_head_diffuse", IniKeywords::This, "TransparentDiffuse", &makeHeadTransparent}),
                S::texEdit(run, objs, {"tex_body_lightmap", IniKeywords::This, "BrightLightMap", &brightenLightMap}),
                S::texEdit(run, objs, {"tex_dress_diffuse", IniKeywords::This, "OpaqueDiffuse", &makeDressOpaque}),
                S::firstIndex(run, objs),                  // each object's match_first_index, AyakaSpringbloom's
                S::removeRegs(run, {{"head", {"ps-t2"}}, {"body", {"ps-t3"}}}),   // registers the skin does not read
                S::removeFixCalls(run, objs),              // the mod's own ORFix / NNFix calls go...

                // everything up a slot to meet the skin: its diffuse at ps-t1, its light map at ps-t2. ps-t0 keeps a
                // copy of the diffuse, so the slot is still bound where the normal map below is not made
                S::remapRegs(run, {{"head", {{"ps-t1", {"ps-t2"}}, {"ps-t0", {"ps-t0", "ps-t1"}}}},
                                   {"body", {{"ps-t2", {"ps-t3"}}, {"ps-t1", {"ps-t2"}}, {"ps-t0", {"ps-t0", "ps-t1"}}}}}),
                S::rename(run, S::targetsOf(objs)),
                S::moveDrawIndexed(run, objs),             // the shared drawindexed onto each drawn object
                S::fixCalls(run, objs, {{"head", {IniKeywords::ORFixPath}},    // ...and ORFix (the objects with a
                                        {"body", {IniKeywords::ORFixPath}}}),  // normal map) or NNFix before each draw
                S::remapHashes(run, objs),
                S::faceSwap(run),                           // GI 6.x reads the face's diffuse at ps-t1

                // the flat normal map the skin reads on ps-t0, which Ayaka never had
                S::texAdd(run, {"head", "ps-t0", "NormalMap", TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                S::texAdd(run, {"body", "ps-t0", "NormalMap", TexCreator(NormalMapSize, NormalMapSize, Colours::NormalMapPurple1)}),
                S::carryToggles(run)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory AyakaFixer::v6_1() {
        return IniFixBuilderFuncs::ayaka6_1();
    }
}
