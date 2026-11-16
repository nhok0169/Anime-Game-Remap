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

#include "AGRemapCore/data/IniParseData/LisaStudent/LisaStudentParser.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniParseBuilderData.h"
#include "AGRemapCore/data/IniParseData/GIMIParseSteps.h"


namespace AGRemapCore {

    namespace {
        GIMIParseSteps::StandardFiles lisaStudentBase() {
            GIMIParseSteps::StandardFiles config{};
            config.modTypeId = ModTypeId::LisaStudent;
            config.folder = "LisaStudent";
            config.prefix = "LisaStudent";
            config.drawnObjs = {"head", "body"};
            config.texcoordStride = 20;

            // HER FACE LIVES SOMEWHERE ELSE. Every other character in this batch keeps its face
            // diffuse beside the rest of its assets, but LisaStudent's is only ever published under
            // 5_4 -- `Data/Mod Downloads/GI/LisaStudent/5_4/LisaStudentFaceDiffuse.dds`, with no copy
            // in 4_0. Without this the 4.0 and 5.7 parsers ask for it in their own folder and get a
            // flat 404, which is what happened the first time this batch was run.
            //
            // Same filing quirk as AyakaSpringbloom and Nilou; see faceVersion.
            config.faceVersion = "5_4";

            return config;
        }

        // Her diffuse and lightmap sit ONE SLOT HIGHER than the modern layout, because ps-t0 is
        // her normal map. The pure-Python table downloads no normal map for her, so normalMapReg
        // is deliberately left empty -- only the two that are fetched move.
        //
        // HashData's LisaStudent ib row carries the maintainer's own note about this: "Which mf
        // classified ps-t0 as diffuse, in actuality, this a normal map".
        //
        // EVERY VERSION, not only the older ones. GI-Model-Importer-Assets' hash.json lists the
        // same three texture hashes in the same three slots at 4.1, 4.3 and 5.4 -- labelled
        // Diffuse / LightMap / Shadow before 5.4 and NormalMap / Diffuse / LightMap from it, a
        // relabel rather than a move -- and both real LisaStudent mods bind a normal map on ps-t0
        // and her lightmap on ps-t2, whatever they name them. lisaStudent6_1ToLisa shifts ps-t1 /
        // ps-t2 down on that basis, so a download on any other slot is shifted into the wrong one.
        const GIMIParseSteps::ObjRegs Shifted(const std::string& obj) {
            return {obj, "ps-t1", "ps-t2"};
        }
    }


    IniParseBuilder::Factory IniParseBuilderFuncs::lisaStudent4_0() {
        // The standard GIMI character shape -- see GIMIParseSteps. Only what LisaStudent does
        // differently lives here.
        GIMIParseSteps::StandardFiles config = lisaStudentBase();
        config.version = "4_0";
        config.objRegs = {Shifted("head"), Shifted("body")};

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


    IniParseBuilder::Factory IniParseBuilderFuncs::lisaStudent5_4() {
        // SAME REGISTERS, DIFFERENT FOLDER. 5.4 re-dumped her assets into their own 5_4 directory
        // while leaving the shifted layout alone -- the same filing quirk AyakaSpringbloom and Nilou
        // have, and a raw GitHub URL is case- and path-sensitive, so pointing at 4_0 here is a 404
        // rather than a near miss.
        GIMIParseSteps::StandardFiles config = lisaStudentBase();
        config.version = "5_4";
        config.objRegs = {Shifted("head"), Shifted("body")};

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


    IniParseBuilder::Factory IniParseBuilderFuncs::lisaStudent5_7() {
        // The pure-Python row points back at the ORIGINAL 4_0 folder (its diffuse and lightmap are
        // byte-identical to 5_4's) and, unlike every other LisaStudent row, put them on the modern
        // ps-t0 / ps-t1. Nothing says she moved at 5.7: no hash of hers changed, and the fixer this
        // row feeds (lisaStudent6_1ToLisa) drops ps-t0 as her normal map and shifts ps-t1 / ps-t2
        // down. Transcribed as written, a mod missing an object had its downloaded diffuse DELETED
        // as the "normal map" and its lightmap shifted into Lisa's diffuse slot. So this row keeps
        // her shifted registers like the 4.0 and 5.4 ones.
        GIMIParseSteps::StandardFiles config = lisaStudentBase();
        config.version = "4_0";
        config.objRegs = {Shifted("head"), Shifted("body")};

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


    IniParseBuilder::Factory LisaStudentParser::v4_0() {
        return IniParseBuilderFuncs::lisaStudent4_0();
    }


    IniParseBuilder::Factory LisaStudentParser::v5_4() {
        return IniParseBuilderFuncs::lisaStudent5_4();
    }


    IniParseBuilder::Factory LisaStudentParser::v5_7() {
        return IniParseBuilderFuncs::lisaStudent5_7();
    }
}
