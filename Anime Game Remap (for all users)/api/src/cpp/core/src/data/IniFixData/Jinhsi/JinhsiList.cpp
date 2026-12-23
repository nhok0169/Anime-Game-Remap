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

#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiList.h"


namespace AGRemapCore {
    WWMIList::Table JinhsiList::table() {
        WWMIList::Table t;
        t.source = ModTypeId::Jinhsi;
        t.target = ModTypeId::JinhsiBlossom;

        // bangs, hair, face, eyes and the glowing mark at her nape are the same parts on both; her body (skin, arms, legs and the
        // dress over her torso) goes onto the skin's body slot (the same mesh and vertex shader), her skirt panels and back drape
        // onto the skin's dress slot (the same vertex shader). The skin's sheer skirt (component7) takes nothing
        t.slots = {{"component0", "component0"}, {"component1", "component1"}, {"component2", "component2"}, {"component3", "component4"},
                   {"component4", "component3"}, {"component5", "component5"}, {"component6", "component6"}};

        // both characters shade through their OWN 512 x 25 colour ramp (the skin's draws bind it at two registers), and the two
        // differ in the hair rows (blue on hers, pale pink on the skin's): through the skin's her twin tails and ribbons draw pale
        // cyan, so every draw that reads one binds HER ramp where the skin's draw binds its own. Her hair's map at t0 has no
        // input on the skin's hair shader
        const std::string T = "JinhsiBlossom";
        const WWMIList::Role SPARE("ramp", "rampSpare");
        t.main = {{"component0", {T, "component0", {"bangsDiffuse", "bangsStrand", "ramp", SPARE}}},
                  {"component1", {T, "component1", {"hairDiffuse", "hairStrand", "ramp", SPARE}}},
                  {"component2", {T, "component2", {"faceMask", "faceDiffuse", "ramp"}}},
                  {"component3", {T, "component4", {"bodyNormal", "bodyMask", "bodyDiffuse", "ramp"}}},
                  {"component4", {T, "component3", {{"skirtNormal", "dressNormal"}, {"skirtDiffuse", "dressDiffuse"}, "ramp", SPARE}}},
                  {"component5", {T, "component5", {"eyeIris", "eyeMask", "eyeDiffuse"}}},
                  {"component6", {T, "component6", {"napeGlow", "ramp", SPARE}}}};
        // the skin's outline pass (other) takes a hair outline / diffuse map, her bangs' eye-highlight pass and her face's
        // shadow pass (other2) their own small maps
        t.other = {{"component0", {{"other", {"hairOutline", "ramp", SPARE}}, {"other2", {"eyeHighlight", "ramp", SPARE}}}},
                   {"component1", {{"other", {"hairOutline", "ramp", SPARE}}}},
                   {"component2", {{"other", {"faceDiffuse", "ramp", SPARE}}, {"other2", {"faceShadow", "ramp", SPARE}}}},
                   {"component3", {{"other", {"bodyDiffuse", "ramp", SPARE}}}},
                   {"component4", {{"other", {{"skirtDiffuse", "dressDiffuse"}, "ramp", SPARE}}}},
                   {"component5", {{"other", {"eyeMask", "eyeHighlight", "ramp", SPARE}}}}};
        // her hair is drawn by her own hair shader (her DrawPasses' `main.gameShader`), which reads her hair's normal map: the
        // skin's hair has no register for it, so it is bound at hers, the mod's file else her game texture
        t.overlayRoles = {{"component1", {"hairMap"}}};
        // the eye mask, the iris and the nape mark's glow are the same textures on both skins
        t.gameLeft = {"eyeMask", "eyeIris", "napeGlow"};
        // the influences a vertex the skin's draws read (both write 4) -- no table yet
        t.influences = 4;
        // the skin's body and dress shaders read the colour stream's blue, which Jinhsi's mods of her body and skirt leave white;
        // her hair, face and eyes keep the mod's colours (an author's streaks on the hair, the irises' tint)
        t.vertexColours = {"component3", "component4"};
        t.targetLabels = {{"component0", "bangs"}, {"component1", "hair"}, {"component2", "face"}, {"component3", "dress"}, {"component4", "body"},
                          {"component5", "eyes"}, {"component6", "nape mark"}, {"component7", "sheer skirt"}};
        return t;
    }


    IniParseBuilder::Factory JinhsiList::parser() {
        return WWMIList::parser(table(), WWMIList::Own{});
    }


    IniFixBuilder::Factory JinhsiList::fixer() {
        return WWMIList::fixer(table(), WWMIList::Own{});
    }
}
