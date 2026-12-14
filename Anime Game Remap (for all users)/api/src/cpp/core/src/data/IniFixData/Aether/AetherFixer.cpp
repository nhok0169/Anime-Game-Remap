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

#include "AGRemapCore/data/IniFixData/Aether/AetherFixer.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/CoolGlowFilter.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"


namespace AGRemapCore {
    namespace {
        // The skin's main-mesh slots -- match_first_index off the frame dump of its Dressing Room preview
        const std::string HeadSlot = "0";
        const std::string BodySlot = "31407";

        // ---- his HEAD on the skin's head shader (2026-10-24) ----
        //
        // Lumine's situation exactly: the skin's head slot is a normal-map shader that reads the diffuse ALPHA, and his
        // head diffuse is alpha 255 all over where the skin's is ~0 (Lumine's hair glowed orange until it was set to 1).
        // His light map band is left alone, as hers is: his head atlas is all band 254-255 where the skin keeps its hair
        // on band 0, and on his identity mod the hair on the skin matched his own card.
        const int HeadDiffuseAlpha = 1;


        // ---- a GLOW painted in a COOL colour: CoolGlowFilter, at its defaults ----
        //
        // LumineFixer.cpp's edit, the same constants: the skin's body shader multiplies every glow (diffuse alpha 255) by
        // a warm gold of its own, so a cool glow loses its alpha and keeps its brightness baked into its colour. His own
        // glow pixels are near-white (36 of 18484 are cleared), which the gold tint barely moves.


        // ---- a light map band BETWEEN his pale cloth and the skin's gold (2026-10-24) ----
        //
        // His shader shades a band of 150-175 like his pale cloth (126-128); the skin's shades it from a WARM ramp row.
        // Aether8 paints its white trousers on 163, and on the skin their shaded side came out peach where his own card
        // shades them lavender; with 160-170 moved to 126 -- that alone -- they matched his card. Neither bands 0 / 78 /
        // 128 / 255, the light map's R channel, nor the invented normal map was it, each tested alone on that mod. His
        // vanilla atlases hold 0.01% of their texels there, so the move barely touches his own model.
        //
        // ---- and a COOL texel on his pale cloth, between or hair band onto the skin's band 0 (2026-10-25) ----
        //
        // His shader keeps a surface's own hue in shade; the skin's multiplies it by a tinted ramp row -- warm on 126
        // and 255, cool on 0. So a warm surface (his cream cape, blonde hair) shades right where it is, and a cool one
        // went peach: Aether10's blue-grey mane on 255, a lilac cape on 126 (SynthRecolour). On 0 both matched his
        // card, and moving the warm ones too turned Aether7's cream cape lavender and flattened his blonde hair. Cool is
        // NOT warm: a neutral grey or white goes too (forward epoch 8: Aether10's grey-white mane, red - blue 0-3 on band
        // 255, shaded khaki with peach blotches where his card shades it lavender-grey; on 0 it matched, and his blonde
        // hair and cream capes, red - blue 20 and up, did not move). The first band a texel matches wins, so the gated
        // bands lead.
        const int WarmHueMargin = 4;

        bool isCool(int red, int green, int blue) {
            (void)green;
            return red - blue < WarmHueMargin;
        }

        // (the band typed: a bare 0 also converts to the predicate, which picks the other constructor)
        const std::uint8_t CoolBand = 0;

        const std::vector<MaterialBandRemapFilter::Band> BetweenBands = {
            MaterialBandRemapFilter::Band(118, 135, CoolBand, &isCool),
            MaterialBandRemapFilter::Band(150, 175, CoolBand, &isCool),
            MaterialBandRemapFilter::Band(240, 255, CoolBand, &isCool),
            MaterialBandRemapFilter::Band(150, 175, 126),
        };


        void alphaOne(TextureFile& texFile) {
            TexEditor::setTransparency(texFile, HeadDiffuseAlpha);
        }


        GIMIClassicFixer::Table aetherHeavenTable() {
            // Remapped onto AetherHeaven ("As Heaven and Earth Are Made Anew", 6.3) -- a skin of THREE components, the
            // LumineHeaven shape, and Aether is Lumine with one object fewer (no dress). Every value was read off the
            // prototype (Tools/Misc/Prototypes/aetherHeavenFix.py), checked in game on his identity mod and all ten of
            // his mods (restored copies of the ones whose own outfit renders green on current GIMI), and off the two
            // frame dumps.
            GIMIClassicFixer::Table table{};
            table.splitObjs = {"head", "body"};

            // His sections are plain (he has no normal map on any object); an older GIMI mod's MetalMap / ShadowRamp at
            // ps-t2 / ps-t3 says nothing of the layout (TexRegLayout::read).

            // The main mesh. Its component name is EMPTY -- its files are AetherHeavenHead.ib,
            // AetherHeavenPosition.buf -- and only its fix-target id carries a name. His head (hair, the face skin it
            // holds) through the Head slot; his body (with its cape and scarf) through the Body slot.
            GIMIClassicFixer::SplitComponent main{};
            main.name = "Main";
            main.vgComponent = "";
            main.modTypeName = ModTypeIdTools::getName(ModTypeId::AetherHeavenMain);
            main.slot = "Head";
            main.index = HeadSlot;
            main.objSlots = {{"body", {"Head", BodySlot}}};
            main.negativeIndex = false;
            main.normalMap = true;
            main.texcoordStride = 12;       // AetherHeavenTexcoord.buf: 317052 / 26421
            main.registers = {"ps-t0", "ps-t1", "ps-t2"};

            // His back cape, link for link, SHARED between the skin's back coat chain (50%) and its upper torso (50)
            // (three in-game rounds, 2026-10-25). On the chain alone his cape's two panels closed over the split
            // between them -- its top links meet at the skin's centre seam; on the torso alone they kept the gap they
            // are MODELLED with, far wider than his own card shows once his cape chains have pulled it in.
            // (70 / 30 overlapped the panels below the waist, epoch 5; 60 / 40 left a cloak's slit a hairline, epoch 6;
            // 40 / 60 opened the cape wider than his card)
            const double CapeChainShare = 0.5;
            const std::vector<std::pair<long long, long long>> capeChain = {
                {42, 74}, {44, 74}, {43, 75}, {50, 75}, {45, 76}, {46, 76}, {51, 77}, {52, 77},
                {47, 78}, {48, 78}, {53, 79}, {54, 79}, {49, 80}, {28, 80}, {55, 81}, {27, 81}};
            for (const auto& [group, chainBone] : capeChain) {
                main.splitGroups[group] = {{chainBone, CapeChainShare}, {50, 1.0 - CapeChainShare}};
            }

            // ...and its INNER lower links (46 / 47 / 49 his left, 52 / 53 / 55 his right) pushed apart sideways at the hem,
            // none of it at the waist: on his card the slit between the panels opens into a V towards the hem, on the
            // shared links it stayed a narrow parallel slit (forward epoch 8, the identity mod, Aether7 and Aether8's coat tails)
            for (const auto& [groups, side] : std::vector<std::pair<std::vector<long long>, int>>{{{46, 47, 49}, -1}, {{52, 53, 55}, 1}}) {
                VGPushAway slitOpen{};
                slitOpen.groups = groups;
                slitOpen.side = side;
                slitOpen.from = {-3.0f * side, 0.0f, 0.0f};
                slitOpen.distance = 0.08f;      // 5 cm left Aether7's cape and Aether8's coat tails narrower than his (epoch 9)
                slitOpen.fade = {0.6f, 1.0f};
                main.pushAway.push_back(slitOpen);
            }

            // NO component carries the face. The skin draws its OWN face meshes (013d13f1 / 3d359360; his are
            // 3e0837e2 / 3ff23b6d) with its own face atlas -- Lumine's lesson: a face atlas does not move between two
            // face meshes, and on the skin the skin's own face with his eyes (the Eye component) is drawn.
            main.face = false;

            // His cape and scarf are single-layer cloth INSIDE his body object, so the mirrored inner layer Lumine's
            // DRESS gets would twin his whole body; none is given. In the Dressing Room the inside of his cape matched
            // his own card from behind.
            main.mirrorBackUV = true;

            // ...and his layered clothes lose the outline of their INNER layers (core InnerLayerOutline), as Lumine's
            // do: the skin's outline shell sits further out than his.
            main.innerOutlineObjs = {"body"};

            // The Bang: one slot, on the normal-map layout with the Head's textures. His side locks and ahoge land here.
            GIMIClassicFixer::SplitComponent bang{};
            bang.name = "Bang";
            bang.modTypeName = ModTypeIdTools::getName(ModTypeId::AetherHeavenBang);
            bang.slot = "A";
            bang.index = "0";
            bang.negativeIndex = false;
            bang.normalMap = true;
            bang.face = false;
            bang.texcoordStride = 12;       // AetherHeavenBangTexcoord.buf: 38316 / 3193
            bang.registers = {"ps-t0", "ps-t1", "ps-t2"};

            // ...and where his side locks blend into his head, the scalp is a HARD switch between two components: 28
            // vertices sit at one point in both buffers, on the main mesh's head (4) on one side and the Bang's lock
            // bones (13 / 15 / 8) on the other, which opens as a rip when the locks swing (Citlali's temple,
            // CitlaliFixer.cpp). So the Bang also draws one ring of the main mesh's triangles there, its head weight
            // standing in as the Bang's own head-parented bulk (Bang:0) instead of renormalising onto the locks:
            // measured on his identity mod, 34 of the 50 coincident points then move with the head on both sides.
            bang.overlapRings = 1;
            bang.standIns = {{2, 0}};

            // His eyes (vertex groups 0 / 1) are in his HEAD object, and go to the MAIN mesh's head (VGRemapData): the
            // skin's Eye shader (the PLAIN 95aa6cdb) draws an elemental eye's glowing iris white. The Eye's row is empty,
            // so nothing of his lands on it and the skin's own eye is hidden (the list's `hidden`).
            GIMIClassicFixer::SplitComponent eye{};
            eye.name = "Eye";
            eye.modTypeName = ModTypeIdTools::getName(ModTypeId::AetherHeavenEye);
            eye.slot = "A";
            eye.index = "0";
            eye.negativeIndex = false;
            eye.normalMap = false;
            eye.face = false;
            eye.texcoordStride = 12;        // AetherHeavenEyeTexcoord.buf: 4800 / 400
            eye.registers = {"ps-t0", "ps-t1"};

            // The skin draws its OWN face and head-upper meshes: a mod hiding his by hash (a mask, a custom face)
            // hides the skin's too.
            table.sideMeshes = {"ib_face", "ib_headupper"};

            // saved uncompressed: the alpha an edit writes is read as a code (a glow on her body shader), which BC7 moves
            table.diffuseEditsCompressed = false;

            // A mod toggling variants of one object on an if / else if chain with no else would draw EVERY variant at once
            // under a drawindexed = auto added wherever a path lacks one (Yaoyao2's lesson), and a section drawing through a
            // called CustomShader would draw twice
            table.splitDrawOnlyWhenUndrawn = true;
            table.diffuseEdits = {{"head", {&alphaOne}}, {"body", {CoolGlowFilter{}}}};
            table.bands = BetweenBands;
            table.bandObjs = {"head", "body"};

            // Master read every section of this source as the PLAIN layout (GIMIComponentFixerConfig::SourceLayout::Plain):
            // an older export binds a metal map or a shadow ramp at ps-t2 / ps-t3, which says nothing of the layout
            table.splitUnreadSaysNothing = true;
            table.splitInto = {main, bang, eye};
            table.splitTexcoordLine = [](const ByteVec& line) {
                return VGComponentSplit::fitTexcoordLine(line, 0, true, true);
            };
            table.hiddenObjs = {};
            table.copyPreamble = IniComments::GIMIObjMergerPreamble;
            return table;
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::aetherHeaven6_3() {
        return GIMIClassicFixer::fixer(aetherHeavenTable());
    }


    IniFixBuilder::Factory AetherFixer::aetherHeaven6_3() {
        return IniFixBuilderFuncs::aetherHeaven6_3();
    }
}
