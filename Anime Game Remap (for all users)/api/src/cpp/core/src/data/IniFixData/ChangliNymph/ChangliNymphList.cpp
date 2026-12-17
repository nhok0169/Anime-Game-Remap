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

#include "AGRemapCore/data/IniFixData/ChangliNymph/ChangliNymphList.h"

#include "AGRemapCore/data/IniFixData/Changli/ChangliSteps.h"


namespace AGRemapCore {
    WWMIList::Table ChangliNymphList::table() {
        WWMIList::Table t;
        t.source = ModTypeId::ChangliNymph;
        t.target = ModTypeId::Changli;

        // her shawl on Changli's coat slot, beside her skirt
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component3"},
                   {"component4", "component4"}, {"component5", "component5"}, {"component6", "component6"}, {"component7", "component5"}};
        t.sameFile = {"component7"};

        // her sheer dress and shawl bind the registers of her own see-through shaders; her body's glow map is left to the game
        const std::string S = "ChangliNymph", T = "Changli";
        t.main = {{"component0", {T, "component0", {"bangsMap", "bangsDiffuse", "bangsStrand"}}},
                  {"component1", {T, "component1", {"hairMap", "hairDiffuse", "hairStrand"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse"}}},
                  {"component3", {S, "component3", {"sheerNormal", "sheerDiffuse", "sheerDetail", "sheerNoise", "sheerRamp"}}},
                  {"component4", {T, "component4", {{"bodyNormal", "lowerNormal"}, {"bodyMask", "lowerMask"}, {"bodyDiffuse", "lowerDiffuse"}}}},
                  {"component5", {T, "component5", {{"skirtNormal", "coatNormal"}, {"skirtDiffuse", "coatDiffuse"}}}},
                  {"component6", {T, "component6", {"eyeIris", "eyeMask", "eyeDiffuse"}}},
                  {"component7", {S, "component7", {"shawlNormal", "shawlDiffuse", "sheerDetail", "sheerNoise", "sheerRamp"}}}};
        t.other = {{"component0", {{"other", {{"bangsDiffuse", "bangsOutline"}}}}}, {"component1", {{"other", {{"hairDiffuse", "hairOutline"}}}}},
                   {"component4", {{"other", {{"bodyDiffuse", "lowerDiffuse"}}}}}, {"component5", {{"other", {{"skirtDiffuse", "coatOutline"}}}}},
                   {"component6", {{"other", {"eyeHighlight"}}}}};
        // textures only her own shaders read beside the mod's art: always her game's, never a file of the mod's
        t.gameOnly = {"sheerDetail", "sheerNoise", "sheerRamp"};
        // the same textures on both outfits
        t.gameLeft = {"hairMap", "eyeIris", "eyeMask", "eyeDiffuse"};
        t.extraDownloads = {"blindfold"};
        // the influences a vertex Changli's draws read (the skin writes 8) -- no table yet
        t.influences = 4;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "upper body"},
                          {"component4", "legs and skirt"}, {"component5", "coat and sashes"}, {"component6", "eyes"}, {"component7", "chest flame tattoo"}};
        return t;
    }


    WWMIList::Own ChangliNymphList::own() {
        ChangliSteps::Data data;

        // her parts drawn with her OWN game shaders in place of Changli's draw (her sheer dress and shawl, where the pass writes
        // the G-buffer's colour; elsewhere each draws kept off Changli's outline pass): the draw's name, her game shader, its
        // state
        data.ownShaders = {{"component3", {"ChangliNymphSheer", "ChangliNymphSheer", {}}}, {"component7", {"ChangliNymphShawl", "ChangliNymphShawl", {}}}};
        // her see-through parts kept off Changli's outline pass: it outlines them solid
        data.offOther = {"component3", "component7"};
        // Changli's own meshes beside her slots, each given a texture of the skin's on its pass (the skin's white lace for
        // Changli's black blindfold: a download made for Changli, no game texture); and the meshes of the skin's whose sections
        // the mod writes are carried onto Changli's counterpart
        data.sharedMeshes = {{"blindfoldMesh", {"blindfold"}}};
        data.counterparts = {"blindfoldMesh"};
        return ChangliSteps::own(std::move(data));
    }


    IniParseBuilder::Factory ChangliNymphList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory ChangliNymphList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
