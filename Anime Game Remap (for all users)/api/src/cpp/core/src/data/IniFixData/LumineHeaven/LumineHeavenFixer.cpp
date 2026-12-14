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

#include "AGRemapCore/data/IniFixData/LumineHeaven/LumineHeavenFixer.h"

#include <utility>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::lumineHeavenToLumine6_3() {
        // LumineHeaven -> Lumine: Tools/Misc/Prototypes/lumineHeavenList.py, whose DATA block this is.
        //
        // WHERE EACH SLOT LANDS: the Bang and the Eye onto her head, the main Head and the Body onto her BODY; her dress
        // receives nothing, and the whole-ib skip keeps her own dress hidden. The main Head is NOT on her head although its
        // textures are the Head set's: that slot carries the skin's sleeves, neck scarf and bow (band 0 of its light map)
        // beside the back hair, and her head draw shades everything as HAIR -- in the overworld's shade the white cloth took
        // her hair's warm shadow, yellow beside the cool white of the dress (LumineHeaven2, 2026-09-30).
        //
        // ...and the HAIR of that slot onto her HEAD (2026-09-30). On her body draw the back hair shaded as cloth: grey in shade
        // beside the blonde bangs on her head (LumineHeaven1, in the overworld). So the Head slot is split by the band under
        // each triangle: 126-128 is the skin's hair (4478 of the skin's own 19047 head triangles), taken with a margin.
        using F = GIMIClassicFixer;
        F::Table t{};
        F::Slot hair{"Hair", "head"};
        hair.splitFrom = "Head";
        hair.splitRole = TexRegLayout::LightMap;
        hair.splitRanges = {{100, 150}};
        F::Component main{"", ModTypeIdTools::getName(ModTypeId::LumineHeavenMain), 31179, {{"Head", "body"}, {"Body", "body"}, std::move(hair)}};
        F::Component bang{"Bang", ModTypeIdTools::getName(ModTypeId::LumineHeavenBang), 2740, {{.name = "A", .target = "head", .donor = {"", "Head"}}}};
        // The Eye with its OWN textures (the skin's iris atlas), onto her head.
        F::Component eye{"Eye", ModTypeIdTools::getName(ModTypeId::LumineHeavenEye), 246, {{"A", "head"}}};
        t.components = {std::move(main), std::move(bang), std::move(eye)};

        // Lumine's Texcoord is 20 bytes a vertex (a second UV set); every one of the skin's components carries 12. And her
        // dress shader is two-sided, texturing every BACK face through that second UV set: zero, it sampled the atlas corner
        // and the inside of every skirt came out dark red-brown (Lumine12's cream and white dresses, 2026-10-20); a copy of
        // TEXCOORD0 (from byte 4) shows the inside the skin shows.
        t.texcoordStride = 20;
        t.texcoordPadFrom = 4;

        // The face is not carried: the two skins draw DIFFERENT face meshes, and a face atlas does not carry across them --
        // see LumineFixer. On Lumine her own face is drawn.
        t.faceReg = "";

        // A mod hiding the skin's face meshes by hash hides hers too.
        t.sideMeshes = {"ib_face", "ib_headupper"};

        // Her dress is never reached, and may still hold a TexFx request.
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return F::fixer(std::move(t));
    }

    IniFixBuilder::Factory LumineHeavenFixer::toLumine6_3() {
        return IniFixBuilderFuncs::lumineHeavenToLumine6_3();
    }
}
