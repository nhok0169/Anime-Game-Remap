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

#include "AGRemapCore/data/IniFixData/YelanTranquil/YelanTranquilFixer.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"


namespace AGRemapCore {
    namespace {
        // ---- the band legend, the other way round ----
        //
        // A lightmap's alpha is a material band, and the legend differs per skin. Both were
        // re-measured off the two identity mods -- an alpha histogram of each lightmap with the mean
        // diffuse colour under each band -- rather than taken from the forward direction's comment:
        //
        //   YelanTranquil Body A   0 white fur (diffuse 187,204,221) | 64-89 silver | 115-128 hair
        //                          (55,65,105) | 165-189 silk and lace | 255 SKIN (243,216,197)
        //   YelanTranquil Body B/C 0 white trim | 64-89 silver | 115-128 dark navy CLOTH (45,64,88)
        //                          | 165-189 teal silk | no 255 band at all
        //   Yelan Head/Extra       0 hair (57,65,95) | 115-128 skin | 255 FUR (190,201,215), 65% of it
        //   Yelan Body/Dress       0 hair and dark cloth | 64-89 metal | 115-128 SKIN (244,224,206)
        //                          | 165-189 ornaments | 255 fur
        //
        // Three bands move and the rest already line up (silver/metal at 64-89, the dark 165-189).
        // They are applied SIMULTANEOUSLY -- every decision is made from the ORIGINAL alpha -- because
        // they are a permutation: 0 -> 255 -> 121 -> ... would otherwise chase itself.
        //
        // Each move is conditioned on the DIFFUSE under the pixel, for the reason the forward
        // direction found the hard way: a mod need not follow its character's legend at all, because
        // a PORT keeps its SOURCE character's bands.
        //
        // One asymmetry with the forward direction worth knowing: there the fur move is
        // unconditional, because Yelan's 255 is never Tranquil-legend skin. Here it cannot be, since
        // the band in question is 0 -- the DEFAULT a lazy or ported mod leaves everything on -- and
        // Yelan's own band 0 is her hair-and-all-cloth band, i.e. the safe no-op. So band 0 moves to
        // her fur only where the diffuse actually looks like white fur.
        // Read as a MaterialBandRemapFilter table: source band (or range) -> target band, gated on
        // the diffuse under the pixel. The filter applies them SIMULTANEOUSLY -- every decision
        // from the ORIGINAL alpha -- which is what these three need, since they are a permutation
        // and in sequence a permutation chases itself.
        const std::vector<MaterialBandRemapFilter::Band> Bands = {
            // Tranquil's skin onto the middle of Yelan's 115-127.
            {255, 121, &MaterialBandRemapFilter::skinColoured},

            // Tranquil's white fur onto Yelan's. Gated, unlike the forward direction's fur move,
            // because the source band here is 0 -- the DEFAULT a lazy or ported mod leaves
            // everything on -- and Yelan's own band 0 is her hair-and-dark-cloth band, the safe
            // no-op. So it moves only where the diffuse really does look like white fur.
            {0, 255, &MaterialBandRemapFilter::whiteFurColoured},

            // Tranquil's hair onto Yelan's hair band, wherever the diffuse is NOT skin.
            {115, 128, 0, &MaterialBandRemapFilter::skinColoured, true},
        };



    }


    IniFixBuilder::Factory IniFixBuilderFuncs::yelanTranquilToYelan6_1() {
        // A skin of several components onto Yelan's one mesh: the classic list for a merge -- each slot onto its target
        // object, a second slot on one object drawn from a copy of the .ini -- with what a skin adds (GIMIClassicFixer::Table::
        // components). Tools/Misc/Prototypes/yelanList.py is this list in Python
        GIMIClassicFixer::Table t{};
        t.components = {{"Body", ModTypeIdTools::getName(ModTypeId::YelanTranquilBody), 25954, {{"A", "body"}, {"B", "extra"}, {"C", "dress"}}}, 
                        {"Bang", ModTypeIdTools::getName(ModTypeId::YelanTranquilBang), 2256, {{.name = "A", .target = "head", .donor = {"Body", "A"}}}}, 
                        {"Eye", ModTypeIdTools::getName(ModTypeId::YelanTranquilEye), 120, {{.name = "A", .target = "head", .donor = {"Body", "A"}}}}};
        t.bands = Bands;
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return GIMIClassicFixer::fixer(std::move(t));
    }


    IniFixBuilder::Factory YelanTranquilFixer::toYelan6_1() {
        return IniFixBuilderFuncs::yelanTranquilToYelan6_1();
    }
}
