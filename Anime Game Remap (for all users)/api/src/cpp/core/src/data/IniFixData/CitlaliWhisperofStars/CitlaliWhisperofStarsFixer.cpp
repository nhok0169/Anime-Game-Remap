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

#include "AGRemapCore/data/IniFixData/CitlaliWhisperofStars/CitlaliWhisperofStarsFixer.h"

#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"


namespace AGRemapCore {

    namespace {
        // ---- the band legend, skin -> Citlali ----
        //
        // A light map's alpha is a material band. Measured off the two identity mods, an alpha
        // histogram per light map with the mean diffuse under each band:
        //
        //   CitlaliWhisperofStars  126-127 and 177-178 both carry SKIN on the body slots
        //   Citlali                255 is her skin band
        //
        // Both of the skin's skin bands move to 255 and the rest already line up. Gated on the
        // diffuse under the pixel: a mod need not follow its character's legend at all, because a
        // PORT keeps its SOURCE character's bands, and an ungated move would repaint a ported mod's
        // cloth as flesh. Applied SIMULTANEOUSLY by the filter -- every decision from the ORIGINAL alpha.
        const std::vector<MaterialBandRemapFilter::Band> Bands = {
            {177, 178, 255, &MaterialBandRemapFilter::skinColoured},
            {126, 127, 255, &MaterialBandRemapFilter::skinColoured},
        };
    }

    IniFixBuilder::Factory IniFixBuilderFuncs::citlaliWhisperofStarsToCitlali6_7() {
        // CitlaliWhisperofStars -> Citlali: Tools/Misc/Prototypes/citlaliWhisperofStarsList.py, whose DATA block this is.
        //
        // WHICH SOURCE SLOT LANDS ON WHICH OBJECT: all six land on `body`, including the Bangs, and Citlali's `head`
        // receives nothing. The slot was placed by SHADER FAMILY first and bones second (the fringe weights 35% to head-only
        // bones, which argued for the head and was wrong in game): the skin draws its Bangs on the body's shader pass, and
        // sending it to the head drew it with the head's registers.
        using F = GIMIClassicFixer;
        F::Table t{};

        // ---- the ground plane: Citlali's sole sits at y = -0.0629 and the skin's at -0.0178, so a mod of the SKIN carried
        // onto Citlali keeps the skin's height and FLOATS 4.5 cm above the ground. Every component takes it, or the merged
        // model shears apart at its seams -- and it FADES OUT BY THE FACE: Citlali's face is the one the GAME draws here, so the
        // mod's head stays level with it while its soles drop to her lower ground (full at the skin's sole, none at or above y
        // 1.400, just over its eyes at 1.380).
        const F::Offset ground{{0.0f, -0.0450f, 0.0f}, {-0.0178f, 1.400f}};
        F::Component body{"Body", ModTypeIdTools::getName(ModTypeId::CitlaliWhisperofStarsBody), 37631,
                          {{"A", "body"}, {"B", "body"}, {"C", "body"}, {"D", "body"}}};
        body.offset = ground;
        F::Component bangs{"Bangs", ModTypeIdTools::getName(ModTypeId::CitlaliWhisperofStarsBangs), 3210, {{.name = "A", .target = "body", .donor = {"Body", "A"}}}};
        bangs.offset = ground;

        // the skin's eyes RAISED 4.2 mm to sit in Citlali's face, with no fade (at eye height the ground fade is ~0.014, which
        // would scale the correction away) -- only where the mod draws the game's face
        F::Component eyes{"Eyes", ModTypeIdTools::getName(ModTypeId::CitlaliWhisperofStarsEyes), 255, {{.name = "A", .target = "body", .donor = {"Body", "A"}}}};
        eyes.offset = F::Offset{{0.0f, 0.00419f, 0.0f}, {0.0f, 0.0f}, true};
        t.components = {std::move(body), std::move(bangs), std::move(eyes)};
        t.bands = Bands;

        // The skin outlines its dress -- Body B and C -- with outline shaders nothing else of hers uses (077848d1 / 57c73a33 in
        // the 6.7 dump, where Body A, D and the Bangs share Citlali's 67fd126e). Through Citlali's own outline shader the hull
        // of the skirt's far panel covered the lining in black and showed as a dark edge by the hair: the identity mod's dump
        // had that draw write 4890 pixels outside the silhouette and turn 7141 inside it near-black, and gating exactly these
        // two cleared both in game.
        t.notOutlined = {{"Body", "B"}, {"Body", "C"}};

        // Citlali's identity mod binds her face diffuse (9fb78572) at ps-t1, the GI 6.x layout: the default faceReg
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return F::fixer(std::move(t));
    }

    IniFixBuilder::Factory CitlaliWhisperofStarsFixer::toCitlali6_7() {
        return IniFixBuilderFuncs::citlaliWhisperofStarsToCitlali6_7();
    }
}
