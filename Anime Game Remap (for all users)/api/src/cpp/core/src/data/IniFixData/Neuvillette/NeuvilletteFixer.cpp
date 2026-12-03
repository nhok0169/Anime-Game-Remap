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

#include "AGRemapCore/data/IniFixData/Neuvillette/NeuvilletteFixer.h"

#include <string>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/iniresources/VGSplitGroupResource.h"


namespace AGRemapCore {
    namespace {
        // The skin's main-mesh slots -- match_first_index off the frame dump of its outfit preview
        const std::string HeadSlot = "0";
        const std::string BodySlot = "46620";
        const std::string DressSlot = "71025";


        GIMIClassicFixer::Table neuvilletteMelusentTable() {
            // Remapped onto NeuvilletteMelusent ("Melusent Gift", 6.3) -- a skin of FOUR components. ONE fixer for the
            // whole skin: the classic list split onto it (GIMIClassicFixer::Table::splitInto), step for step
            // Tools/Misc/Prototypes/neuvilletteToMelusentList.py. Every value was read off the first prototype
            // (Tools/Misc/Prototypes/neuvilletteMelusentFix.py), confirmed in game on his identity mod and seven real
            // ones, and off the two frame dumps of the outfit shop's previews (Tools/Misc/Diagnostics/giDrawTable.py).
            GIMIClassicFixer::Table table{};
            table.splitObjs = {"head", "body", "dress"};

            // Per object: a section binding ps-t2 is on the normal-map layout (his body); otherwise it is plain (his
            // head, his dress) and shifted up onto the skin's normal-map slots with a flat normal map. (A binding whose
            // resource NAMES can be believed goes where its name says first: one of his mods writes its dress in the
            // GAME's register order -- ps-t0 light map, ps-t1 diffuse, no fix call -- which read positionally drew his
            // hair ribbon's tails flat green, 2026-09-24. The list's ``byName``, for every mod.)
            table.splitDetectLayout = true;

            // Both characters read the face diffuse at ps-t1 (GI 6.x): only a mod still on ps-t0 is swapped (the list's
            // ``faceMoves``).

            // The main mesh. Its component is UNNAMED -- its files are NeuvilletteMelusentHead.ib,
            // NeuvilletteMelusentPosition.buf, and its vertex group rows name the component "" -- so it is "Main" here,
            // after its fix-target id, and its rows are read as "" (SplitComponent::vgComponent).
            //
            // Each of his objects goes through the slot that shades the same KIND of part: his head (hair, face skin)
            // through the Head slot, his body through the Body slot, and his DRESS through the skin's Dress slot (ps
            // 26dbacaa). On his own outfit that object is his white cravat, lace and cuff ruffles, which through the Body
            // slot came out clean and through the Dress slot showed dark blotches (2026-09-24) -- but on Neuvillette2 it is
            // a whole long skirt, and the Body slot's shader lights the INSIDE of cloth as if it faced out: her inner skirt
            // came out flat bright blue where her own outfit shades it navy. The Dress slot shades it right, and the
            // maintainer chose it over the cravat's blotches (2026-09-25).
            //
            // Its texcoord is the skin's 12 bytes (NeuvilletteMelusentTexcoord.buf: 270036 / 22503) where his is 20.
            GIMIClassicFixer::SplitComponent main{"Main", ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentMain),
                                                  "Head", HeadSlot, false, true, true, 12, {"ps-t0", "ps-t1", "ps-t2"},
                                                  {{"body", {"Head", BodySlot}}, {"dress", {"Head", DressSlot}}}};
            main.vgComponent = "";

            // The Coat and the Bang: one slot each, on the normal-map layout like the main mesh.
            GIMIClassicFixer::SplitComponent coat{"Coat", ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentCoat),
                                                  "A", "0", false, true, false, 12, {"ps-t0", "ps-t1", "ps-t2"}, {}};
            GIMIClassicFixer::SplitComponent bang = coat;
            bang.name = "Bang";
            bang.modTypeName = ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentBang);

            // His eyes (vertex groups 13 / 14) are in his HEAD object. The skin draws its Eye on the PLAIN shader with a
            // diffuse / light map at ps-t0 / ps-t1 under NNFix.
            GIMIClassicFixer::SplitComponent eye = coat;
            eye.name = "Eye";
            eye.modTypeName = ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentEye);
            eye.normalMap = false;
            eye.registers = {"ps-t0", "ps-t1"};
            // His eye mesh IS the skin's, vertex for vertex, 1.24 cm higher: the eyes sit in the GAME's face mesh, and at
            // his height the irises were behind the skin's upper lids (white eyes, no pupils). Measured as the skin's
            // EyePosition.buf minus this fix's Eye for his identity mod, over all 168 vertices (residual under 0.3 mm).
            // ...but only into the GAME's face. Neuvillette2 hides it (`handling = skip` on 81e80510) and draws its own
            // inside his head mesh, which reaches the skin unshifted: shifted, its eyes sat below that face and looked
            // down (the decision ``skipsGameFace``).
            eye.offset = GIMIClassicFixer::Offset{{0.0f, -0.01237f, -0.00021f}, {0.0f, 0.0f}, true};

            // The Coat draws nothing: his whole outfit is on the main mesh (VGRemapData.cpp says why -- a cut between the
            // two tears), and the list hides a component whose output draws nothing (``hidden``).
            //
            // TexFx does not serve the skin's main-mesh shaders: Neuvillette8's sheer shirt (ps-t69 +
            // CommandList\TexFx\T.0) vanished outright while it was skinned and drawn every frame, and came back opaque
            // with the TexFx lines gone (2026-09-25). Opaque is a texture fault; missing is a geometry one.
            main.dropTexFx = true;
            // ...and its see-through draws blended instead, at the opacity that matched the TexFx original in game
            // (Neuvillette8's sheer shirt, 2026-09-26). The mod's own TexFx mask says which.
            main.seeThrough = 0.9f;
            // His dress object gets a mirrored inner layer: single-layer cloth, whose back faces the skin's Dress shader
            // lights like rim light (Neuvillette2's inner skirt came out flat light blue, 2026-09-26; a cull test showed
            // it was the inside).
            main.mirroredObjs = {"dress"};
            // His front coat panels (48-51 one side, 52-55 the other; 48 / 52 the top links) SHARE the skin's pelvis and
            // its thigh (23 / 43), graded down the chain: 75/25, 50/50, 25/75. On the pelvis alone the panel is rigid and
            // the leg went through it as it stepped (Neuvillette3's front flap, 2026-09-26); on the thigh alone it swung its
            // face round with the leg and showed the lining; on the skin's skirt root (70 / 71) it folded back as it did on
            // the skirt chain. Graded, it moves part of the way with the leg -- neither fault in a timed series in game.
            // His side coat flaps ride his tail chains (40-42 on +x, 32-34 on -x), which the pelvis carries here, and
            // the stepping thigh went through them (Neuvillette3, 2026-09-26; the maintainer took clipping over
            // folding). Pushed 4 cm away from the skin's thigh on each side they hang clear -- in game, a timed series.
            main.pushAway = {VGPushAway{{40, 41, 42}, {0.061f, 0.596f, -0.010f}, 0.04f, 1},
                             VGPushAway{{32, 33, 34}, {-0.061f, 0.596f, -0.010f}, 0.04f, -1}};
            main.splitGroups = {{49, {{0, 0.75}, {23, 0.25}}}, {50, {{0, 0.5}, {23, 0.5}}}, {51, {{0, 0.25}, {23, 0.75}}},
                                {53, {{0, 0.75}, {43, 0.25}}}, {54, {{0, 0.5}, {43, 0.5}}}, {55, {{0, 0.25}, {43, 0.75}}}};

            table.splitInto = {main, coat, bang, eye};

            // The split texcoord: its vertex colour made neutral and its second UV zeroed.
            table.splitTexcoordLine = [](const ByteVec& line) {
                return VGComponentSplit::fitTexcoordLine(line, 0, true, true);
            };

            // The flat normal map invented for a plain-layout object has BLUE = 0: every GI 6.x normal map in play here
            // is R, G ~128, B ~0, and this skin's shaders read B as a GLITTER mask -- the default (B = 255) covered his
            // boots and trousers in white sparkles (2026-09-24).
            table.flatNormalMap = Colour(55, 55, 0, 255);

            // A mod that hides his face or head-upper by hash (Neuvillette9's mask) hides the skin's own too: they are
            // other hashes on the skin, and its face showed through the mask in pieces (in game, 2026-09-26). His
            // eyebrows are the skin's too and need nothing.
            table.sideMeshes = {"ib_face", "ib_headupper"};

            // No band move: his white mods render right on the skin's legend as they are, and moving his silver-cloth
            // band (126-128, the skin's cyan) onto its white cloth gave harder, darker shadows on the cravat. The faint
            // cyan cast that leaves is the maintainer's call.

            // Nothing of his is hidden but what no component draws (the list's ``hide`` step).
            table.hiddenObjs = {};

            table.copyPreamble = IniComments::GIMIObjMergerPreamble;
            return table;
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::neuvilletteMelusent6_3() {
        return GIMIClassicFixer::fixer(neuvilletteMelusentTable());
    }


    IniFixBuilder::Factory NeuvilletteFixer::neuvilletteMelusent6_3() {
        return IniFixBuilderFuncs::neuvilletteMelusent6_3();
    }
}
