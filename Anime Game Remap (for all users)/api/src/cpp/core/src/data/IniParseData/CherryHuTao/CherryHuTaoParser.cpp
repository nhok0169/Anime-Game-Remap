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

#include "AGRemapCore/data/IniParseData/CherryHuTao/CherryHuTaoParser.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIParseSteps.h"


namespace AGRemapCore {

    IniParseBuilder::Factory IniParseBuilderFuncs::cherryHutao5_3() {
        // The standard GIMI character shape -- see GIMIParseSteps for what that means and for
        // every mod object this produces. Only what CherryHuTao does differently lives here.
        GIMIParseSteps::StandardFiles config{};
        config.modTypeId = ModTypeId::CherryHuTao;
        config.folder = "CherryHuTao";
        config.version = "5_3";
        config.prefix = "CherryHuTao";
        config.drawnObjs = {"head", "body", "dress", "extra"};

        // Her glasses have a diffuse and no lightmap -- the only object in the whole download tree
        // that does. Declared anyway, the fix names a [Resource...ExtraLightMapRemapDL] file that
        // nothing will ever fetch.
        config.objsWithoutLightMap = {"extra"};

        // 28 -- the largest in the table, and nothing else uses it. Do not copy a 20 here.
        config.texcoordStride = 28;

        // HER HEAD AND DRESS SIT ONE SLOT HIGHER, because ps-t0 is their normal map (efe5e3ed /
        // e66b5b37); her body and glasses are on the modern ps-t0 / ps-t1. That is what the
        // pure-Python download table says at 5.3, what every mod of hers binds, and what both fix
        // rows assume when they drop the head's and dress's ps-t0 and shift ps-t1 / ps-t2 down.
        // Left on the default slots, a downloaded head or dress diffuse was deleted as the "normal
        // map" and its lightmap shifted into HuTao's diffuse slot.
        // Seen in game on CherryHutao6 remapped onto Hu Tao (2026-10-07): head and dress green before, right after.
        config.objRegs = {{"head", "ps-t1", "ps-t2"}, {"dress", "ps-t1", "ps-t2"}};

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


    IniParseBuilder::Factory CherryHuTaoParser::v5_3() {
        return IniParseBuilderFuncs::cherryHutao5_3();
    }
}
