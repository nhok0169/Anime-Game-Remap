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

#include "AGRemapCore/data/IniFixData/AetherHeaven/AetherHeavenFixer.h"

#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::aetherHeavenToAether6_3() {
        // AetherHeaven -> Aether: Tools/Misc/Prototypes/aetherHeavenList.py, whose DATA block this is -- LumineHeaven -> Lumine
        // with one target object fewer (he has no dress).
        //
        // WHERE EACH SLOT LANDS: the Bang and the Eye onto his head, the main Head and the Body onto his BODY, and the HAIR of
        // the main Head onto his head (LumineHeaven's lesson: his head draw shades everything as hair, his body draw everything
        // as cloth, and the skin's Head slot holds both). The skin's hair in its Head slot is band 0 (3961 of its own 10469
        // head triangles, all but 4 on the braid / head bones); the cloth and legs there sit on 71 and above. 0-40 takes the
        // hair with a margin.
        using F = GIMIClassicFixer;
        F::Table t{};
        F::Slot hair{"Hair", "head"};
        hair.splitFrom = "Head";
        hair.splitRole = TexRegLayout::LightMap;
        hair.splitRanges = {{0, 40}};
        F::Component main{"", ModTypeIdTools::getName(ModTypeId::AetherHeavenMain), 26421, {{"Head", "body"}, {"Body", "body"}, std::move(hair)}};

        // The skin's one-sided LEFT BACK DRAPE (99 -> 104, shoulder to shin, with the circle emblem) is MODELLED splayed out
        // to his left, and the skin's simulated bones swing it to the middle of its back. On his left inner cape chain it hung
        // off to his left; on his torso further still (reverse epochs 1-3, 2026-10-25). So it is pulled in, more the lower it
        // hangs: the whole pull at its hem (y 0.4), none at its root (1.15). 0.13 (reverse epochs 7-10): at 0.07 it hung over
        // his left leg; at 0.13 it sits a little left, its circle over his left coat panel where the skin's shows the gap
        // between the legs, with the pendant where the skin's hangs; at 0.17 it overshot right and took the pendant to his
        // right leg. Between the two is untried.
        VGPushAway drapePull{};
        drapePull.groups = {99, 100, 101, 102, 103, 104};
        drapePull.side = -1;
        drapePull.from = {-3.0f, 0.0f, -0.15f};
        drapePull.distance = 0.13f;
        drapePull.fade = {0.4f, 1.15f};

        // ...and every coat panel (front 58-65, side 66-73, back 74-81, and the drape's lowest links 103 / 104) pulled in
        // towards his body's axis, more the lower it hangs. The skin's coat is MODELLED wider than its own simulated bones let
        // it hang, and on his bones it keeps that width: its hem flared all round (reverse epochs 1-6).
        VGPushAway coatPull{};
        for (long long group = 58; group <= 81; ++group) {
            coatPull.groups.push_back(group);
        }
        coatPull.groups.push_back(103);
        coatPull.groups.push_back(104);
        coatPull.side = 0;
        coatPull.from = {0.0f, 0.0f, 0.0f};
        coatPull.distance = -0.07f;     // negative: towards 'from'
        coatPull.fade = {0.4f, 1.0f};
        main.pushAway = {std::move(drapePull), std::move(coatPull)};

        // ...and each drape link rides BOTH of his inner cape chains, half each -- its row's left link and the mirror on his
        // right -- so it hangs from the middle of his back: on the left chain alone it hung left of his spine and twisted with
        // that chain in his idle (reverse epoch 8)
        const std::vector<std::pair<long long, std::pair<long long, long long>>> drapeChains = {
            {99, {42, 43}}, {100, {46, 52}}, {101, {46, 52}}, {102, {47, 53}}, {103, {49, 55}}, {104, {49, 55}}};
        for (const auto& [group, chains] : drapeChains) {
            main.splitGroups[group] = {{chains.first, 0.5}, {chains.second, 0.5}};
        }

        F::Component bang{"Bang", ModTypeIdTools::getName(ModTypeId::AetherHeavenBang), 3193, {{.name = "A", .target = "head", .donor = {"", "Head"}}}};
        // The Eye with its OWN textures (the skin's iris atlas), onto his head.
        F::Component eye{"Eye", ModTypeIdTools::getName(ModTypeId::AetherHeavenEye), 400, {{"A", "head"}}};
        t.components = {std::move(main), std::move(bang), std::move(eye)};

        // Both Texcoords are 12 bytes a vertex.
        t.texcoordStride = 12;

        // The face is not carried: the two skins draw DIFFERENT face meshes, and a face atlas does not carry across them --
        // see AetherFixer. On Aether his own face is drawn.
        t.faceReg = "";

        // A mod hiding the skin's face meshes by hash hides his too.
        t.sideMeshes = {"ib_face", "ib_headupper"};
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return F::fixer(std::move(t));
    }

    IniFixBuilder::Factory AetherHeavenFixer::toAether6_3() {
        return IniFixBuilderFuncs::aetherHeavenToAether6_3();
    }
}
