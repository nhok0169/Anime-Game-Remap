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

#include "AGRemapCore/data/IniFixData/Bennett/BennettFixer.h"

#include <string>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"
#include "AGRemapCore/model/strategies/texEditors/texFilters/MaterialBandRemapFilter.h"


namespace AGRemapCore {
    namespace {
        // ---- the band legend ----
        //
        // A lightmap's alpha is a material band, and the legend differs per skin. Read off the two
        // models' own textures at their vertices:
        //
        //   Bennett:           0 = his silver HAIR on the head, and his dark CLOTH on the body
        //                      255 = his brass goggles and his skin
        //   BennettAdventure:  176-178 = her pale / hair ramp,  255 = her SKIN ramp
        //
        // ONE band moves. His hair sits on 0, which her legend reads as something else, so it is
        // lifted onto the middle of her pale ramp. His skin is already at 255 on both sides, and his
        // brass goggles are deliberately left where they are: none of her bands is a brass or metal
        // one, so there is nowhere measured to send them. A wrong lift is not a no-op -- it puts a
        // band value on a pixel that meant something else -- so nothing moves without a measurement.
        //
        // The gate is the same bright-and-close-to-grey test the prototype called `paleNeutral`.
        // whiteFurColoured is that test with slightly looser thresholds, and the two differ by 614
        // pixels out of 888305 on his head lightmap -- 0.07% -- so it is reused rather than
        // near-duplicated. What the gate CANNOT do is separate his two objects, which is why
        // bandObjs exists: see below.
        const std::vector<MaterialBandRemapFilter::Band> Bands = {
            {0, 177, &MaterialBandRemapFilter::whiteFurColoured},
        };


        GIMIClassicFixer::Table bennettAdventureTable() {
            // Remapped onto BennettAdventure -- the second skin of SEVERAL components, after
            // YelanTranquil. ONE fixer for the whole skin: the classic list split onto it
            // (GIMIClassicFixer::Table::splitInto), step for step
            // Tools/Misc/Prototypes/bennettToAdventureList.py. Every value was read off the first
            // prototype (Tools/Misc/Prototypes/bennettAdventureFix.py), which four rounds on real mods
            // confirmed in game.
            GIMIClassicFixer::Table table{};
            table.splitObjs = {"head", "body"};

            // Which of her draw slots each component draws the mod through: both take slot A at
            // index 0, spelled out because a reverse lookup in IndexData resolves through the newest
            // version bucket holding a value, where a 5.x skin's slot at index 0 would shadow every
            // classic character's head. The Body carries the face, on the normal-map layout; the Eye is
            // on the plain one. Each draws the objects it keeps a triangle of (the split decides).
            //
            // Her Body carries a second UV set and vanilla Bennett does not, so his 12-byte texcoord is
            // widened to her 20; her Eye reads 12. Read off BennettAdventureIdentity: her Body slot
            // binds three texture registers, her Eye two.
            //
            // Master read every section of this source as the PLAIN layout (GIMIComponentFixerConfig::SourceLayout::Plain):
            // an older export binds a metal map or a shadow ramp at ps-t2 / ps-t3, which says nothing of the layout
            table.splitUnreadSaysNothing = true;
            // THERE IS NO BANG COMPONENT HERE, AND THAT IS THE DIFFERENCE FROM YELAN. Bennett has no
            // hair bone -- his hair and his face are both on his head bone -- so his forward Bang
            // vertex-group row is EMPTY, and there is no partition that gives her Bang his hair without
            // also giving it his face. His hair arrives through the Body, as part of his head object.
            table.splitInto = {
                {"Body", ModTypeIdTools::getName(ModTypeId::BennettAdventureBody), "A", "0", false, true, true,
                 20, {"ps-t0", "ps-t1", "ps-t2"}, {}},
                {"Eye", ModTypeIdTools::getName(ModTypeId::BennettAdventureEye), "A", "0", false, false, false,
                 12, {"ps-t0", "ps-t1"}, {}},
            };

            // The split texcoord: its vertex colour made neutral and its second UV zeroed.
            table.splitTexcoordLine = [](const ByteVec& line) {
                return VGComponentSplit::fitTexcoordLine(line, 0, true, true);
            };

            // Her Bang receives nothing (see above) -- but it still DRAWS. Left alone, her own front
            // fringe sits on top of the hair the Body draws, which in game reads as parts of the hair
            // having two different shades of white. Its draw is hidden instead.
            table.splitHidden = {ModTypeIdTools::getName(ModTypeId::BennettAdventureBang)};

            // NO diffuse edit. Yelan's recipe puts her head diffuse at alpha 1, because Tranquil's
            // shader darkens by diffuse alpha and Yelan's ignores it. Neither half of that was
            // measured for this pair, and an alpha change is not a no-op: it is the material band
            // selector on a lightmap and an opacity on a diffuse.
            //
            // The hair lift, on the HEAD ONLY: the band legend is per OBJECT here. Band 0 is his
            // silver hair on his head and his dark cloth on his body, and the colour gate does not
            // separate them -- measured on his shipped 4.0 assets, it takes 84.7% of the head
            // lightmap (the whole hair) and still 6.0% of the BODY's, 62462 pixels that mean cloth
            // there.
            table.bands = Bands;
            table.bandObjs = {"head"};

            // Nothing of his is hidden but what no component draws (the list's ``hide`` step).
            table.hiddenObjs = {};

            // The generated second file explains itself.
            table.copyPreamble = IniComments::GIMIObjMergerPreamble;
            return table;
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::bennettAdventure6_1() {
        return GIMIClassicFixer::fixer(bennettAdventureTable());
    }


    IniFixBuilder::Factory BennettFixer::bennettAdventure6_1() {
        return IniFixBuilderFuncs::bennettAdventure6_1();
    }
}

// ============================================================================================
// Why her Bang is HIDDEN rather than remapped onto (2026-09-15)
// ============================================================================================
//
// Bennett has no hair bone -- his hair and his face are both on his head bone -- so his forward
// Bang vertex-group row is empty and there is no partition that gives her Bang his hair without
// also giving it his face. A Bang component would draw nothing whatever it was handed, which is why
// there is no Bang entry in `splitInto`.
//
// But a target component nothing is remapped onto STILL DRAWS the skin's own geometry: her front
// fringe would sit on top of the hair his Body component draws, and in game that reads as parts of
// the hair having two different shades of white. `splitHidden` suppresses that draw with a
// TextureOverride on her Bang's ib hash carrying `handling = skip` and no drawindexed -- the same
// shape the fix leaves on a component it DOES remap, minus the re-issued draw.
//
// See AI Agent Help/CreatingRemaps/CLAUDE.md, "A TARGET COMPONENT NOTHING IS REMAPPED ONTO STILL
// DRAWS THE SKIN'S OWN GEOMETRY", which is the round of in-game work this came from.
