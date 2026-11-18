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

#include "AGRemapCore/data/IniFixData/Kirara/KiraraFixer.h"

#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/Colours.h"
#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/ColourReplaceFilter.h"
#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"


namespace AGRemapCore {
    namespace {
        // KiraraBoots' dress lightmap, with the green band whitened. Declared in kirara4_0's
        // PARSE row as ColourReplaceFilter(White, coloursToReplace = {LightMapGreen},
        // replaceAlpha = False) and merely pointed at ps-t2 by the fix row, so the filter
        // itself has to live here. replaceAlpha=false matters: the alpha band is the shader's
        // material legend and recolouring it would change what the surface IS.
        void whitenLightMap(TextureFile& texFile) {
            ColourReplaceFilter filter(
                Colours::White,
                ColourOrRangeSet{ColourRanges::LightMapGreen},
                false);
            filter.transform(texFile);
        }
    }


    namespace {
        // 1, not 0 -- see XianglingFixer's note on why a 1 survives the BC7 round trip where a 0
        // can be optimised away.
        const int NearlyTransparent = 1;


        // The copy of the face diffuse that ends up on ps-t0, with its alpha taken down. The
        // ORIGINAL is untouched and keeps ps-t1 -- see the texEdits entry below for how one edit
        // produces both.
        void makeFaceOpaque(TextureFile& texFile) {
            TexEditor::setTransparency(texFile, NearlyTransparent);
        }


        // The three keys a GIMI reflection block leaves behind -- two resource references and the
        // '$CharacterIB' variable, neither of which means anything once the sections have been
        // renamed for a different character.
        std::vector<GIMISteps::RegRef> reflectionKeys(const std::string& obj) {
            return {"ResourceRef" + obj + "Diffuse", "ResourceRef" + obj + "LightMap", "$CharacterIB"};
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::kirara5_7() {
        using S = GIMISteps;
        // The dress's ps-t0 goes only where it still LOOKS like a normal map -- the pure-Python
        // guards that one removal with _removeIsNormalMap and leaves the other two unguarded.
        std::vector<GIMISteps::RegRef> dressRem = reflectionKeys("Dress");
        dressRem.push_back({"ps-t0", &RegValChecks::isNormalMap});
        // THE 5.7 FIX for Kirara -> KiraraBoots, verified only against the old script at
        // --version 5.7 --fromVersion 5.7 -- the game cannot be rolled back to play it.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([=](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", reflectionKeys("Head")},
                                   {"body", reflectionKeys("Body")},
                                   {"dress", dressRem}}),
                S::removeFixCalls(run, objs),
                S::remapRegs(run, {{"body", {{"ps-t2", {{"ps-t2", &RegValChecks::isLightMap}}, true}}},
                                  {"dress", {{"ps-t1", {{"ps-t0", &RegValChecks::isDiffuse}}, true},
                                             {"ps-t2", {{"ps-t1", &RegValChecks::isLightMap}}, true}}}}),
                S::rename(run, S::targetsOf(objs)),
                S::fixCalls(run, objs),
                S::remapHashes(run, objs),
                S::carryToggles(run)
                // ---- the 6.1-era defaults ----
                // (no face swap)
            };
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::kirara4_0() {
        using S = GIMISteps;
        // THE 4.0 FIX for Kirara -> KiraraBoots, verified only against the old script at
        // --version 4.0 --fromVersion 4.0 -- the game cannot be rolled back to play it.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                S::texEdit(run, objs, {"dress", "ps-t2", "WhitenLightMap", &whitenLightMap}),
                // ... and the same edits on a recolour of those textures (`hash = <her texture>` / `this = ...`)
                S::texEdit(run, objs, {"tex_dress_lightmap", IniKeywords::This, "WhitenLightMap", &whitenLightMap}),
                S::firstIndex(run, objs),
                // Her dress drops ps-t0, and its ps-t1 becomes BOTH ps-t0 and ps-t1 -- a duplicate
                // rather than a move, which is what a one-to-many entry means here.
                S::removeRegs(run, {{"dress", {"ps-t0"}}}),
                S::remapRegs(run, {{"dress", {{"ps-t1", {{"ps-t0"}, {"ps-t1"}}, true}}}}),
                S::rename(run, S::targetsOf(objs)),
                //   ^ no ORFix/NNFix entry in its removal set, so the mod's own survive.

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
        }, {"face"});
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::kirara6_1() {
        using S = GIMISteps;
        // Remapped onto KiraraBoots, a genuinely different model -- see GIMISteps for what
        // that shape does. Only what Kirara does differently lives here.
        const S::Splits objs = S::oneToOne({"head", "body", "dress"});

        return S::fixer([objs](S::Run& run) {
            return S::Steps{
                S::declareDownloads(run),
                S::blendRemap(run),
                // ---- the face keeps its diffuse AND gets an alpha-1 copy beside it ----
                //
                // toReg is what makes this a COPY rather than a move: without it the edit would repoint the
                // register it read from, and the untouched original would be referenced by nothing.
                //
                // READ FROM ps-t0, WRITTEN TO ps-t1, AND THAT IS NOT BACKWARDS. Both are PRE-swap
                // registers: texture edits run before the register edits, and the face's chain ends in the
                // diffuse <-> lightmap swap. So the copy written to ps-t1 here is the one that comes out on
                // ps-t0, and the original read from ps-t0 is the one that comes out on ps-t1 -- which is
                // exactly the arrangement asked for.
                S::texEdit(run, objs, {"face", "ps-t0", "OpaqueFaceDiffuse", &makeFaceOpaque, true, "", "ps-t1"}),
                // ... and the same edit on a recolour of her face (`hash = <her face diffuse>` / `this = ...`), which is
                // the face's own section. Its own name: a second edit named like the first makes the same graph,
                // and takes over the first one's file
                S::texEdit(run, objs, {"face", IniKeywords::This, "OpaqueFaceRecolour", &makeFaceOpaque, true}),
                S::firstIndex(run, objs),
                S::removeRegs(run, {{"head", reflectionKeys("Head")},
                                   {"body", reflectionKeys("Body")},
                                   {"dress", reflectionKeys("Dress")}}),
                S::removeFixCalls(run, objs, true, {IniKeywords::TexFxTransparency0}),
                // ---- the dress shifts down a slot, CONDITIONALLY ----
                //
                // KiraraBoots' dress reads its diffuse from ps-t0 and its lightmap from ps-t1; Kirara's
                // sits a slot higher on each (see KiraraParser's objDownloadRegs for the same fact from
                // the download side). So the shift is ps-t1 -> ps-t0 and ps-t2 -> ps-t1.
                //
                // BOTH RULES ASK WHAT IS ACTUALLY BOUND THERE, and keep the register where it is when the
                // answer is no. That is not defensive coding -- it is the case where the mod's author
                // already hand-swapped these registers instead of re-issuing NNFix/ORFix, which leaves the
                // diffuse ALREADY on ps-t0. Shifting again would move it to a slot nothing reads. See
                // RegValChecks for why the resource's NAME is the signal.
                //
                // One entry holding both renames, so the pass cannot re-read its own output: remapKeys
                // consults the rules once per ORIGINAL key, which is what stops ps-t1 -> ps-t0 and
                // ps-t2 -> ps-t1 colliding.
                S::remapRegs(run, {{"dress", {{"ps-t1", {{"ps-t0", &RegValChecks::isDiffuse}}, true},
                                  {"ps-t2", {{"ps-t1", &RegValChecks::isLightMap}}, true}}}}),
                S::rename(run, S::targetsOf(objs)),
                // ---- which external library each object re-issues ----
                //
                // ORFix for the head and body, which carry a normal map; NNFix for the dress, which does
                // not. TexFx on all three, naming ps-t0 as the diffuse's home (TN.0) -- it is opt-in, so
                // the sub-command is added only where the mod bound ps-t69 or ps-t70.
                S::fixCalls(run, objs, {{"head", {IniKeywords::ORFixPath, IniKeywords::TexFxTransparency0}},
                                       {"body", {IniKeywords::ORFixPath, IniKeywords::TexFxTransparency0}},
                                       {"dress", {IniKeywords::NNFixPath, IniKeywords::TexFxTransparency0}}}),
                S::remapHashes(run, objs),
                S::faceSwap(run),
                S::carryToggles(run)
            };
        }, {"face"});
    }


    IniFixBuilder::Factory KiraraFixer::v6_1() {
        return IniFixBuilderFuncs::kirara6_1();
    }
}
