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

#include "AGRemapCore/data/IniParseData/NilouBreeze/NilouBreezeParser.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIParseSteps.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::nilouBreeze4_8() {
        // The standard GIMI character shape -- see GIMIParseSteps for what that means and for
        // every mod object this produces. Only what NilouBreeze does differently lives here.
        GIMIParseSteps::StandardFiles config{};
        config.modTypeId = ModTypeId::NilouBreeze;
        config.folder = "NilouBreeze";
        config.version = "4_8";
        config.prefix = "NilouBreeze";
        config.drawnObjs = {"head", "body", "dress"};
        config.texcoordStride = 20;

        // No objRegs: the skin shipped after GI moved the diffuse and lightmap down, so
        // ps-t0/ps-t1 -- GIMIParseSteps::parser's default -- is already right. Her BASE, Nilou, is the
        // one that needs the 4.0-era layout spelled out.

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


    IniParseBuilder::Factory NilouBreezeParser::v4_8() {
        return IniParseBuilderFuncs::nilouBreeze4_8();
    }
}
