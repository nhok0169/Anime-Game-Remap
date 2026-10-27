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

#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiFixer.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiSkeleton.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiTextures.h"
#include "AGRemapCore/data/IniFixData/WWMIFixer.h"

#include <vector>


namespace AGRemapCore {

    // Transcribed from Tools/Misc/Prototypes/jinhsiBlossomFix.py, which stays the oracle this is A/B'd
    // against. Pairing (per-component overlap of the two identity mods, and shader family, off
    // character-menu dumps at 3.7): bangs, face, eyes and the glowing mark at her nape are the same mesh
    // on both; her hair goes onto the skin's hair; her body (skin, arms, legs and the dress over her torso)
    // onto the skin's body slot 4, the same mesh and vertex shader; her skirt panels and back drape onto the
    // skin's dress slot 3, the same vertex shader. The skin's sheer skirt (7) takes nothing and is skipped.
    IniFixBuilder::Factory IniFixBuilderFuncs::jinhsiBlossom2_3() {
        WWMIFixerConfig config{};
        config.targetId = ModTypeId::JinhsiBlossom;
        config.version = "2.3";
        config.sourceVersion = "1.1";
        // a mod from before WWMI's merged skeleton (Jinhsi1 / 2 / 6 declare no vg_offset) holds each
        // component's LOCAL ids
        config.sourceVgMaps = jinhsiVgMaps();

        // ---- the passes the TARGET draws each slot on (her Peach Blossom dump) ----
        config.slotPasses = {
            {"f1b4aae01f5367e7", "1ee363cacb104f33"},   // bangs
            {"f1b4aae01f5367e7"},                       // hair
            {"ed1c0f8b2ba08ac4"},                       // face
            {"7f639abb370f996d"},                       // dress
            {"348ac69e57e38686"},                       // body
            {"fa9e4d98ed0a570e"},                       // eyes
            {"bb1c5ba6e1be6395"},                       // the glowing mark at her nape
            {"a65dad37ae1a9aa1"},                       // sheer skirt (nothing of hers lands there)
        };

        // ---- every pass gated through its VERTEX shader, so RabbitFX's pixel-shader tags survive; the
        // shared passes list the second (overworld) vertex shader other pairs measured ----
        config.passVertexShaders = {
            {"f1b4aae01f5367e7", {"a695e6d5f9d489cf"}},
            {"1ee363cacb104f33", {"a695e6d5f9d489cf"}},
            {"72870d1a5d90ebf4", {"5773acbe4d2a8c46"}},
            {"ed1c0f8b2ba08ac4", {"7c0b4db32cee62d3", "4ce754b5b9574b1a"}},
            // the menu draws it through 98b6b0d2, the overworld through e00b361d (a log dump with the skin worn)
            {"021a95efb2428e47", {"98b6b0d294299cd6", "e00b361d9571c5e7"}},
            {"7f639abb370f996d", {"a434a95920c66e51"}},
            {"348ac69e57e38686", {"b3c7ad652f7a1c40"}},
            {"fa9e4d98ed0a570e", {"ceff9a81afb1de70", "c32a69851757154a"}},
            {"e04f4df80ee6b0ab", {"5fd6e5bb6ff81c53", "a54621ce48ed541b"}},
            {"bb1c5ba6e1be6395", {"488d2eb256ff8c71"}},
            {"a65dad37ae1a9aa1", {"a434a95920c66e51"}},
            {"f8c96a270bf847dd", {"6a6650a9db8983ce", "e4a3da6d1d1068b9"}},
        };

        // ---- ...and every tag NAMED. A shader holds ONE filter_index across every loaded .ini, so the
        // shaders other pairs already tag keep their values; the three new ones take 3381.81 / .82 / .85,
        // which no other pair uses ----
        config.filterIndices = {
            {"a695e6d5f9d489cf", "3381.91"},
            {"7c0b4db32cee62d3", "3381.76"},
            {"4ce754b5b9574b1a", "3381.769"},
            {"6a6650a9db8983ce", "3381.73"},
            {"e4a3da6d1d1068b9", "3381.731"},
            {"ceff9a81afb1de70", "3381.625"},
            {"c32a69851757154a", "3381.615"},
            {"5fd6e5bb6ff81c53", "3381.718"},
            {"a54621ce48ed541b", "3381.616"},
            {"a434a95920c66e51", "3381.511"},
            {"b3c7ad652f7a1c40", "3381.761"},
            {"488d2eb256ff8c71", "3381.524"},
            {"5773acbe4d2a8c46", "3381.81"},
            {"98b6b0d294299cd6", "3381.82"},
            {"e00b361d9571c5e7", "3381.85"},
        };

        // ---- source component -> target slot and the registers it binds there, in the TARGET pass's
        // layout. Both characters' shaders shade through their OWN 512 x 25 colour ramp at t3 / t4, and the
        // two ramps differ only in rows 5-14, the hair rows (blue on hers, pale pink on the skin's): through
        // the skin's ramp her twin tails and ribbons drew pale cyan, so every draw binds HER ramp where the
        // target's draw binds its own ----
        const std::vector<WWMIFixerConfig::Binding> ramp34 = {{"ps-t3", "ramp"}, {"ps-t4", "ramp"}};
        auto with = [](std::vector<WWMIFixerConfig::Binding> a, const std::vector<WWMIFixerConfig::Binding>& b) {
            a.insert(a.end(), b.begin(), b.end());
            return a;
        };
        config.plan = {
            {0, {0, with({{"ps-t0", "bangsDiffuse"}, {"ps-t1", "bangsStrand"}}, ramp34)}},
            // the skin's hair shader reads diffuse / strand at t0 / t1; her own also reads a map at t0 that the
            // skin's has no input for
            {1, {1, with({{"ps-t0", "hairDiffuse"}, {"ps-t1", "hairStrand"}}, ramp34)}},
            {2, {2, {{"ps-t0", "faceMask"}, {"ps-t1", "faceDiffuse"}, {"ps-t4", "ramp"}}}},
            // both body shaders read normal / mask / diffuse at t0 / t1 / t2
            {3, {4, {{"ps-t0", "bodyNormal"}, {"ps-t1", "bodyMask"}, {"ps-t2", "bodyDiffuse"}, {"ps-t4", "ramp"}}}},
            {4, {3, with({{"ps-t0", "skirtNormal"}, {"ps-t1", "skirtDiffuse"}}, ramp34)}},
            {5, {5, {{"ps-t0", "eyeIris"}, {"ps-t1", "eyeMask"}, {"ps-t2", "eyeDiffuse"}}}},
            {6, {6, with({{"ps-t0", "napeGlow"}}, ramp34)}},
        };

        // ---- a slot's OTHER passes: the outlines take a hair outline / diffuse map at ps-t0, the
        // eye-highlight and face-shadow passes their own small maps at ps-t1 ----
        config.extraPassRegs = {
            {0, {{"f8c96a270bf847dd", with({{"ps-t0", "hairOutline"}}, ramp34)},
                 {"72870d1a5d90ebf4", with({{"ps-t1", "eyeHighlight"}}, ramp34)}}},
            {1, {{"f8c96a270bf847dd", with({{"ps-t0", "hairOutline"}}, ramp34)}}},
            {2, {{"f8c96a270bf847dd", with({{"ps-t0", "faceDiffuse"}}, ramp34)},
                 {"021a95efb2428e47", with({{"ps-t1", "faceShadow"}}, ramp34)}}},
            {3, {{"f8c96a270bf847dd", with({{"ps-t0", "skirtDiffuse"}}, ramp34)}}},
            {4, {{"f8c96a270bf847dd", with({{"ps-t0", "bodyDiffuse"}}, ramp34)}}},
            {5, {{"e04f4df80ee6b0ab", with({{"ps-t1", "eyeHighlight"}}, ramp34)}}},
        };

        config.sourceTextures = jinhsiTextureFacts();
        config.flatFallsBackToSource = {"bodyMask", "faceMask"};

        // ---- the three lines that undo the remap on a source past 256 bones (none of hers do; kept for a
        // mod that carries them anyway), and RabbitFX's ----
        config.removedRegs = {
            {"ResourceBlendBufferOverride", "ref"},
            {"ResourceMergedSkeletonOverride", "ref"},
            {"ResourceExtraMergedSkeletonOverride", "ref"},
            {"Resource\\RabbitFX\\Diffuse", ""},
            {"Resource\\RabbitFX\\Lightmap", ""},
            {"Resource\\RabbitFX\\Normalmap", ""},
            {"Resource\\RabbitFX\\Materialmap", ""},
            {"Resource\\RabbitFX\\Cutoutmap", ""},
            {"Resource\\RabbitFX\\Specialmap", ""},
            {"run", "commandlist\\rabbitfx\\settextures"},
        };

        // ---- the shape keys are RETARGETED, kept by index (both characters have 86, and wwmiShapeKeyOrder.py
        // keeps all 86 of hers at the same slot). A batched export's dispatch height is the TARGET's (her
        // Metadata.json's dispatch_y), or WWMI loads too few of the mod's offsets on her draws (Jinhsi10 carries
        // Jinhsi's 1274) ----
        config.hiddenObjs = {};
        config.zeroShapeKeyStream = false;
        config.shapeKeyDispatchSize = "1112";
        config.cleanTexcoords = true;
        config.carryByRegisterRole = true;
        config.readInisBelow = true;
        // the skin's slots reach bone 307 (308 x 3 float4 = 924), past the 768 default
        config.mergedSkeletonSlots = 1536;
        config.copiesShareSkeleton = true;

        config.sourceLabels = {
            {0, "bangs"}, {1, "hair"}, {2, "face"}, {3, "body"}, {4, "skirt and drape"}, {5, "eyes"},
            {6, "nape mark"},
        };
        config.targetLabels = {
            {0, "bangs"}, {1, "hair"}, {2, "face"}, {3, "dress"}, {4, "body"}, {5, "eyes"},
            {6, "nape mark"}, {7, "sheer skirt"},
        };
        return makeWWMIFixer(std::move(config));
    }


    IniFixBuilder::Factory JinhsiFixer::blossom2_3() {
        return IniFixBuilderFuncs::jinhsiBlossom2_3();
    }
}
