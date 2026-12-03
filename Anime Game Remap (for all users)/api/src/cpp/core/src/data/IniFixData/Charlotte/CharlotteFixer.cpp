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

#include "AGRemapCore/data/IniFixData/Charlotte/CharlotteFixer.h"

#include <string>
#include <vector>

#include "AGRemapCore/constants/IniComments.h"
#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniFixData/GIMIClassicFixer.h"
#include "AGRemapCore/model/buffers/VGComponentSplit.h"


namespace AGRemapCore {
    namespace {
        GIMIClassicFixer::Table charlotteHurlockTable() {
            // Remapped onto CharlotteHurlock ("Hurlock Variations") -- the fourth skin of SEVERAL
            // components. ONE fixer for the whole skin: the classic list split onto it
            // (GIMIClassicFixer::Table::splitInto), step for step
            // Tools/Misc/Prototypes/charlotteToHurlockList.py. Every value was read off the first
            // prototype (Tools/Misc/Prototypes/charlotteHurlockFix.py), confirmed in game on her
            // identity mod and eight real mods, and off the two 6.7 frame dumps
            // (Tools/Misc/Diagnostics/giDrawTable.py).
            GIMIClassicFixer::Table table{};
            table.splitObjs = {"head", "body"};

            // Her own sections are the normal-map layout (her head and body draw on shader
            // 2c157719180b096c / 6546504e7a226d3a, bound LND): such a section passes through, and
            // keeps its own ORFix, on a slot reading a normal map; a mod still on the plain layout (no
            // file at ps-t2) gets the shift up. Per object, read off the mod's own section. Both
            // characters read the face diffuse at ps-t1 (GI 6.x): only a mod still on ps-t0 is
            // swapped (the list's ``faceMoves``).
            table.splitDetectLayout = true;

            // Her HEAD draws through Body slot A and her BODY through slot B, spelled out rather than
            // read from IndexData. The slot decides the PIXEL SHADER: the skin draws slot A (hair,
            // skin) on 92544cbc, a hair shader, and slot B (the outfit) on 6546504e -- Charlotte's own.
            // Her body through slot A put black shards over Charlotte8's dark cardigan, and they went
            // the moment it was drawn through slot B (in game, 2026-09-24). The band legends line up
            // either way: her head's hair (126-128) on slot A's hair band (128); her body's skin (255)
            // and cloth (126-128) on slot B's skin (255) and cloth (128) bands. No band table.
            //
            // Her eyes (vertex groups 13 / 14) are in her HEAD object -- or, in a mod that models them
            // into her body, in that object: each component draws the objects it keeps a triangle of,
            // which the split decides. The skin draws its Eyes on the
            // PLAIN shader 95aa6cdb84eb7b99 with a diffuse / light map at ps-t0 / ps-t1 under NNFix, so
            // her normal-map sections are shifted DOWN there, their normal map dropped.
            table.splitInto = {
                {"Body", ModTypeIdTools::getName(ModTypeId::CharlotteHurlockBody), "A", "0", false, true, true,
                 20, {"ps-t0", "ps-t1", "ps-t2"}, {{"body", {"B", "53529"}}}},
                {"Eyes", ModTypeIdTools::getName(ModTypeId::CharlotteHurlockEyes), "A", "0", false, false, false,
                 12, {"ps-t0", "ps-t1"}, {}},
            };

            // The split texcoord: its vertex colour made neutral and its second UV zeroed.
            table.splitTexcoordLine = [](const ByteVec& line) {
                return VGComponentSplit::fitTexcoordLine(line, 0, true, true);
            };

            // No forward vertex-group row reaches the skin's Bangs (her fringe is on her head bone),
            // and the skin's Camera is an ACCESSORY rather than part of the character -- the
            // maintainer's call, 2026-09-23: base Charlotte's camera is a separate mesh her hash.json
            // does not list, drawn by the game in both previews, so neither is remapped. Both are
            // hidden, or the skin's own would draw over her.
            table.splitHidden = {ModTypeIdTools::getName(ModTypeId::CharlotteHurlockBangs),
                                 ModTypeIdTools::getName(ModTypeId::CharlotteHurlockCamera)};

            // Body slots C, D and E -- every Body draw but slot A's (her head) and slot B's (her
            // body), so a TexFx request made on either is not served on one of them (Citlali's shiny
            // web, 2026-09-22).
            table.splitGuards = {{ModTypeIdTools::getName(ModTypeId::CharlotteHurlockBody), {"99756", "103914", "104172"}}};

            // Nothing of hers is hidden but what no component draws (the list's ``hide`` step).
            table.hiddenObjs = {};

            // The generated second file explains itself.
            table.copyPreamble = IniComments::GIMIObjMergerPreamble;
            return table;
        }
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::charlotteHurlock6_7() {
        return GIMIClassicFixer::fixer(charlotteHurlockTable());
    }


    IniFixBuilder::Factory CharlotteFixer::charlotteHurlock6_7() {
        return IniFixBuilderFuncs::charlotteHurlock6_7();
    }
}
