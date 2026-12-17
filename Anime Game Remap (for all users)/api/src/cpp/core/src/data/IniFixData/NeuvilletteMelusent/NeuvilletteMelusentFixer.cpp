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

#include "AGRemapCore/data/IniFixData/NeuvilletteMelusent/NeuvilletteMelusentFixer.h"

#include <utility>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::neuvilletteMelusentToNeuvillette6_3() {
        // A skin of several components onto Neuvillette's one mesh, each slot on the object whose TEXTURES it draws with: the
        // Head set (main Head, main Dress, Bang, Eye) onto his head, the Body set (main Body, Coat) onto his body. His dress
        // (his cravat and ruffles) receives nothing, and the skipped ib keeps his own hidden. That he reads a normal map and
        // that a slot's bindings go where their NAMES say are the parser's table (NeuvilletteMelusentParser.cpp), which the
        // fix reads. Tools/Misc/Prototypes/neuvilletteMelusentList.py is this list in Python
        using F = GIMIClassicFixer;
        F::Table t{};
        F::Component main{"", ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentMain), 22503,
                          {{"Head", "head"}, {"Body", "body"}, {.name = "Dress", .target = "head", .donor = {"", "Head"}}}};
        F::Component coat{"Coat", ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentCoat), 8670, {{.name = "A", .target = "body", .donor = {"", "Body"}}}};
        F::Component bang{"Bang", ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentBang), 2644, {{.name = "A", .target = "head", .donor = {"", "Head"}}}};
        F::Component eye{"Eye", ModTypeIdTools::getName(ModTypeId::NeuvilletteMelusentEye), 168, {{.name = "A", .target = "head", .donor = {"", "Head"}}}};

        // The skin's eyes are HIS 168 eye vertices 1.24 cm lower (the forward rows move his eyes down by
        // (0, -0.01237, -0.00021)), so merged as they are they sat low in his face and looked down -- NeuvilletteMelusent1,
        // in game 2026-09-26. Moved back up, unless the mod hides the game's face and brings its own, whose eyes sit where
        // its own face has them (the forward rule, Neuvillette2)
        eye.offset = F::Offset{{0.0f, 0.01237f, 0.00021f}, {0.0f, 0.0f}, true};
        t.components = {std::move(main), std::move(coat), std::move(bang), std::move(eye)};

        // His Texcoord is 20 bytes a vertex (a second UV set); every one of the skin's components carries 12, so the merged
        // one is widened to his, its padding zeros
        t.texcoordStride = 20;

        // A mod hiding the skin's face or head-upper by hash (a mask over the face) hides his too: they are other hashes on
        // him (the forward direction's Neuvillette9). The eyebrows are shared
        t.sideMeshes = {"ib_face", "ib_headupper"};

        // His dress receives nothing, and its outline draw would serve a TexFx request the mod's last draw left pending by
        // drawing his whole ib over the merged buffers

        // Neuvillette binds his face diffuse at ps-t1, the GI 6.x layout: the default faceReg
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return F::fixer(std::move(t));
    }


    IniFixBuilder::Factory NeuvilletteMelusentFixer::toNeuvillette6_3() {
        return IniFixBuilderFuncs::neuvilletteMelusentToNeuvillette6_3();
    }
}
