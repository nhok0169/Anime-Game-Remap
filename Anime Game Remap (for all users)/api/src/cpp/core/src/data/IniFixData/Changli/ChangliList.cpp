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

#include "AGRemapCore/data/IniFixData/Changli/ChangliList.h"

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/Changli/ChangliSteps.h"


namespace AGRemapCore {
    WWMIList::Table ChangliList::table() {
        WWMIList::Table t;
        t.source = ModTypeId::Changli;
        t.target = ModTypeId::ChangliNymph;

        // her upper body, legs, coat and tattoo all go through the skin's BODY slot: its skirt slot draws with a G-buffer shader
        // in the overworld that cut her parts away
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component4"},
                   {"component4", "component4"}, {"component5", "component4"}, {"component6", "component6"}, {"component7", "component4"}};
        t.sameFile = {"component4", "component5", "component7"};

        // her coat has no mask the body shader can read: the fix MAKES one (created); the body's glow map is left to the game
        const std::string S = "Changli", T = "ChangliNymph";
        t.main = {{"component0", {T, "component0", {"bangsMap", "bangsDiffuse", "bangsStrand"}}},
                  {"component1", {T, "component1", {"hairMap", "hairDiffuse", "hairStrand"}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse"}}},
                  {"component3", {T, "component4", {{"upperNormal", "bodyNormal"}, {"upperMask", "bodyMask"}, {"upperDiffuse", "bodyDiffuse"}}}},
                  {"component4", {T, "component4", {{"lowerNormal", "bodyNormal"}, {"lowerMask", "bodyMask"}, {"lowerDiffuse", "bodyDiffuse"}}}},
                  {"component5", {T, "component4", {{"coatNormal", "bodyNormal"}, {"flatClothMask", "bodyMask"}, {"coatDiffuse", "bodyDiffuse"}}}},
                  {"component6", {T, "component6", {"eyeIris", "eyeMask", "eyeDiffuse"}}},
                  {"component7", {S, "component7", {"glow", "tattooNoise", "tattooFlow"}}}};
        t.other = {{"component0", {{"other", {"bangsOutline"}}}}, {"component3", {{"other", {{"upperDiffuse", "bodyDiffuse"}}}}},
                   {"component4", {{"other", {{"lowerDiffuse", "bodyDiffuse"}}}}}, {"component5", {{"other", {{"coatOutline", "bodyDiffuse"}}}}},
                   {"component6", {{"other", {"eyeHighlight"}}}}};
        // the list her overlay's shader reads, at the registers her own draw of the part binds them
        t.overlayRoles = {{"component3", {"upperNormal", "upperMask", "upperDiffuse", "upperDetail", "upperRamp", "upperShared", "upperSubsurface"}}};
        t.created = {{"flatClothMask", {16, 16, "component4", "bodyMask.cloth"}}};
        // textures only her own shaders read beside the mod's art: always her game's, never a file of the mod's
        t.gameOnly = {"upperShared", "upperSubsurface", "tattooNoise", "tattooFlow"};
        // the same textures on both skins
        t.gameLeft = {"hairMap", "eyeIris", "eyeMask", "eyeDiffuse"};
        t.extraDownloads = {"blindfold"};
        // the influences a vertex the skin's draws read (she writes 4) -- no table yet
        t.influences = 8;
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "sheer dress"}, {"component4", "body"},
                          {"component5", "skirt and veils"}, {"component6", "eyes"}, {"component7", "shawl"}};
        return t;
    }


    WWMIList::Own ChangliList::own() {
        using K = IniKeywords;
        ChangliSteps::Data data;

        // her parts drawn with her OWN game shaders in place of the skin's draw (her tattoo, by its cut-out pass), and OVER the
        // skin's draw (her upper body's glow: written only to the emissive target, at the same depth, where its diffuse's alpha
        // lights it): the draw's name, her game shader, its state
        data.ownShaders = {{"component7", {"ChangliTattoo", "ChangliTattoo", {}}}};
        std::vector<std::pair<std::string, std::string>> overlay = {{K::DepthStencilStateMerge, "true"}, {K::DepthFunc, "equal"}, {K::DepthWriteMask, "zero"}};
        for (int target = 1; target <= 6; ++target) {
            overlay.emplace_back(K::Mask + "[" + std::to_string(target) + "]", "0");
        }
        data.overlays = {{"component3", {"Overlay", "ChangliUpper", overlay}}};
        // her hair kept off the skin's outline pass: its layered strands' outline shells showed through as a second, darker hair
        data.offOther = {"component1"};
        // the skin's own meshes beside its slots, each given a texture of hers on its pass (her black blindfold for the skin's
        // white lace: a download made for the skin, no game texture); and the meshes of hers whose sections the mod writes are
        // carried onto the skin's counterpart (several mods hide her blindfold)
        data.sharedMeshes = {{"blindfoldMesh", {"blindfold"}}};
        data.counterparts = {"blindfoldMesh"};
        return ChangliSteps::own(std::move(data));
    }


    IniParseBuilder::Factory ChangliList::parser() {
        return WWMIList::parser(table(), own());
    }


    IniFixBuilder::Factory ChangliList::fixer() {
        return WWMIList::fixer(table(), own());
    }
}
