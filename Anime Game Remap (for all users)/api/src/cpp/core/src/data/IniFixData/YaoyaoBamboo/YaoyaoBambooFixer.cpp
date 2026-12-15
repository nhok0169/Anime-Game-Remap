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

#include "AGRemapCore/data/IniFixData/YaoyaoBamboo/YaoyaoBambooFixer.h"

#include <utility>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"


namespace AGRemapCore {

    IniFixBuilder::Factory IniFixBuilderFuncs::yaoyaoBambooToYaoyao6_3() {
        // A skin of several components onto Yaoyao's one mesh, each slot on the object whose TEXTURES it draws with: the Head
        // set (main Head, Bang, Eye) onto her head, the Body onto her body. That Yaoyao reads no normal map and that a slot's
        // bindings go where their NAMES say are the parser's table (YaoyaoBambooParser.cpp), which the fix reads. Her face
        // is the skin's own (one face mesh and texture, c70ae897, on both), so the mod's face section already fires on her
        // and is copied only where its diffuse has to move. Tools/Misc/Prototypes/yaoyaoBambooList.py is this list in Python
        GIMIClassicFixer::Table t{};
        t.components = {{"", ModTypeIdTools::getName(ModTypeId::YaoyaoBambooMain), 27836, {{"Head", "head"}, {"Body", "body"}}},
                        {"Bang", ModTypeIdTools::getName(ModTypeId::YaoyaoBambooBang), 2829, {{.name = "A", .target = "head", .donor = {"", "Head"}}}},
                        {"Eye", ModTypeIdTools::getName(ModTypeId::YaoyaoBambooEye), 238, {{.name = "A", .target = "head", .donor = {"", "Head"}}}}};
        // Her BODY shader reads the diffuse alpha as a glow: hers ~0, the skin's 255 all over, which lit the skin's body up
        // white from the collar down on her (2026-09-27). Her head's alpha changed nothing measurable, so it is left; and no
        // band move: the skin's hair on 126-128 renders as hair on her head shader
        t.diffuseEdits = {{"body", {[](TextureFile& texture) { TexEditor::setTransparency(texture, 0); }}}};
        t.hiddenObjs = {};
        t.copyPreamble = IniComments::GIMIObjMergerPreamble;
        return GIMIClassicFixer::fixer(std::move(t));
    }


    IniFixBuilder::Factory YaoyaoBambooFixer::toYaoyao6_3() {
        return IniFixBuilderFuncs::yaoyaoBambooToYaoyao6_3();
    }
}
