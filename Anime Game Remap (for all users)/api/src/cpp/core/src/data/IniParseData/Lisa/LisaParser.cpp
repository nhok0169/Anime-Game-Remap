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

#include "AGRemapCore/data/IniParseData/Lisa/LisaParser.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIParseSteps.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::lisa4_0() {
        // The standard GIMI character shape -- see GIMIParseSteps for what that means and for
        // every mod object this produces. Only what Lisa does differently lives here.

        // Lisa has the dress and LisaStudent does not -- the mirror of the Klee pair. Remapping
        // off Lisa MERGES her dress into LisaStudent's body; remapping onto her SPLITS
        // LisaStudent's body in two.

        GIMIParseSteps::StandardFiles config{};
        config.modTypeId = ModTypeId::Lisa;
        config.folder = "Lisa";
        config.version = "4_0";
        config.prefix = "Lisa";
        config.drawnObjs = {"head", "body", "dress"};
        config.texcoordStride = 20;

        using P = GIMIParseSteps;
        const P::Files files = P::standardDownloads(config);
        return P::parser(config.modTypeId, config.drawnObjs, [files](P::Run& run) {
            return P::Steps{
                P::readRecolours(run, files),
                P::readAdoptions(run),
                P::adopt(run),
                P::chooseDownloads(run, files),
                P::fillDownloads(run),
                P::bindRecolours(run),
                P::declareRefs(run),
                P::recolourDraw(run),
            };
        });
    }


    IniParseBuilder::Factory LisaParser::v4_0() {
        return IniParseBuilderFuncs::lisa4_0();
    }
}
