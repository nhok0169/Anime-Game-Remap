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

#include "AGRemapCore/data/IniFixData/Yelan/YelanFixer.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/files/TextureFile.h"
#include "AGRemapCore/model/strategies/texEditors/TexEditor.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"


namespace AGRemapCore {
    namespace {
        // ---- the band legend ----
        //
        // A lightmap's alpha is a material band, and the legend differs per skin. Read off the two
        // skins' own textures at their vertices (Yelan's from her identity mod):
        //
        //   Yelan:     0 = hair and dark cloth, 64-89 metal, 115-127 skin, 165-189 ornaments,
        //              255 = white FUR (the shawl, the trims, the jacket lining)
        //   Tranquil:  0 = white fur, 64-89 silver, 115-128 hair, 165-189 silk and the lace cape,
        //              255 = skin
        //
        // So two bands move and the rest already line up: Yelan's fur onto Tranquil's fur (her own
        // shawl would otherwise render as skin, and an author who leaves the alpha opaque has
        // painted every cloth as fur -- grey stockings came out beige), and Yelan's skin onto
        // Tranquil's. But an author need not follow Yelan's legend at all: a Clorinde port keeps
        // Clorinde's bands, hair on 115-127 and skin on 50-99, and lifting that hair onto the skin
        // ramp put speckles all over it. So the skin lift is conditional on the DIFFUSE under the
        // pixel looking like skin; the fur move is not (a mod's 255 is never Tranquil-legend skin).
        // Read as a MaterialBandRemapFilter table: source band (or range) -> target band, with an
        // optional test on the diffuse under the pixel. Order matters only where two ranges would
        // overlap; these do not.
        const std::vector<MaterialBandRemapFilter::Band> Bands = {
            // Yelan's fur onto Tranquil's fur. Unconditional: her 255 is never Tranquil-legend skin.
            {255, 0},

            // Yelan's skin onto Tranquil's, but ONLY where the diffuse agrees the pixel is skin --
            // a Clorinde port keeps Clorinde's legend, with hair on 115-127, and lifting that onto
            // the skin ramp speckled it.
            {115, 127, 255, &MaterialBandRemapFilter::skinColoured},
        };

        // Tranquil's shader darkens by the diffuse alpha; Yelan's ignores it. Alpha 1, not 0: the
        // maintainer's Copy28 recipe, confirmed in game.
        const int HeadDiffuseAlpha = 1;


        void alphaOne(TextureFile& texFile) {
            TexEditor::setTransparency(texFile, HeadDiffuseAlpha);
        }



        GIMIClassicFixer::Table yelanTranquilTable() {
            // Remapped onto YelanTranquil -- the first skin of SEVERAL components. ONE fixer for the
            // whole skin: the classic list split onto it (GIMIClassicFixer::Table::splitInto), step for
            // step Tools/Misc/Prototypes/yelanTranquilList.py. Every value was read off the first
            // prototype (Tools/Misc/Prototypes/yelanTranquilFix.py), which four mods confirmed in game:
            // the china dress, the Fontaine outfit with its cape, a Clorinde port, and Yelan's own
            // identity mod.
            GIMIClassicFixer::Table table{};
            table.splitObjs = {"head", "body", "dress", "extra"};

            // Which of Tranquil's draw slots each component draws the mod through, by the slot's
            // register layout: her Body's slot C and her Bang read the normal-map layout (ps-t0
            // normal map, ps-t1 diffuse, ps-t2 lightmap, under ORFix), her Eye reads ps-t0 diffuse
            // / ps-t1 lightmap under NNFix. The Bang takes the negative index (it keeps the head weight
            // on its own head bone), the Eye the cut. Each draws the objects it keeps a triangle of,
            // which the split decides off the mod's files (on her own model the Bang and the Eye keep
            // the head alone). Only the Body carries the face.
            // Master read every section of this source as the PLAIN layout (GIMIComponentFixerConfig::SourceLayout::Plain):
            // an older export binds a metal map or a shadow ramp at ps-t2 / ps-t3, which says nothing of the layout
            table.splitUnreadSaysNothing = true;
            table.splitInto = {
                {"Body", ModTypeIdTools::getName(ModTypeId::YelanTranquilBody), "C", "67374", false, true, true},
                {"Bang", ModTypeIdTools::getName(ModTypeId::YelanTranquilBang), "A", "0", true, true, false},
                {"Eye", ModTypeIdTools::getName(ModTypeId::YelanTranquilEye), "A", "0", false, false, false},
            };

            // The split texcoord: its vertex colour made neutral and its second UV zeroed.
            table.splitTexcoordLine = [](const ByteVec& line) {
                return VGComponentSplit::fitTexcoordLine(line, 0, true, true);
            };

            // The texture recipe (the maintainer's Copy28, plus the band legend above): the head
            // diffuse at alpha 1, every lightmap through the band table, a flat normal map created
            // per normal-map slot (Table::flatNormalMap) -- pre-corrected to (55, 55, 255), what the
            // reference's 127 under an sRGB header samples as, since a created texture is written
            // untagged -- and every texture with its mip chain.
            table.bands = Bands;
            table.diffuseEdits = {{"head", {&alphaOne}}};

            // Nothing of hers is hidden but what no component draws (the list's ``hide`` step).
            table.hiddenObjs = {};

            // The generated second, third and fourth files explain themselves.
            table.copyPreamble = IniComments::GIMIObjMergerPreamble;
            return table;
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::yelanTranquil6_1() {
        return GIMIClassicFixer::fixer(yelanTranquilTable());
    }


    IniFixBuilder::Factory YelanFixer::yelanTranquil6_1() {
        return IniFixBuilderFuncs::yelanTranquil6_1();
    }
}
