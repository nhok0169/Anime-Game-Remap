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

#include "AGRemapCore/data/IniFixData/Miyabi/MiyabiList.h"
#include "AGRemapCore/data/IniFixBuilderData.h"
#include "AGRemapCore/data/IniParseBuilderData.h"


namespace AGRemapCore {
    ZZMIList::Table MiyabiList::table() {
        ZZMIList::Table t;
        t.source = ModTypeId::Miyabi;
        t.target = ModTypeId::MiyabiBlossom;

        // each of her components onto the skin's: her Body is the skin's Dress, her Legs its Body
        t.routes = {{"Body", "Dress"}, {"Legs", "Body"}, {"Hair", "Hair"}, {"HairShadow", "HairShadow"}};

        // a Body mesh the mod draws from the Legs slot goes back to the Body's: the two characters order their slots
        // differently, so a mesh both draw shows the other slot's copy on the skin (MiyabiBlossom's Dress palette sits ~4 cm
        // off its Body's)
        t.cross = {{"Body", "Legs"}};

        // THE BAND EDIT: a light map band picks a tint pair out of the draw's ps-cb3, and the skin's Dress table puts its SKIN
        // tone on band 0, where hers is a cool blue (her navy hakama rendered salmon): each band onto the skin's Dress band of
        // the nearest tints. The Legs keep their own (moving them by the same rule greyed Miyabi8's dress in game)
        t.bandMoves = {{"Body", {{0, 179}, {77, 179}, {128, 0}, {255, 179}}}};

        // the texture roles each component carries, by hash type. The sword's textures differ per outfit and its ibs do not:
        // its recolours are carried, never defaulted
        const std::vector<ZZMIList::Texture> outfit = {{"tex_a_diffuse", "diffuse"}, {"tex_a_lightmap", "lightmap"}, {"tex_a_materialmap", "materialmap"}};
        std::vector<ZZMIList::Texture> body = outfit;
        body.push_back({"tex_weapon_diffuse", "weapondiffuse", false});
        body.push_back({"tex_weapon_lightmap", "weaponlightmap", false});
        body.push_back({"tex_weapon_materialmap", "weaponmaterialmap", false});
        t.textures = {{"Body", body}, {"Legs", outfit}, {"Hair", {}}, {"HairShadow", {}}};

        // ---- game data with NO TABLE YET: each is a proposed row of a versioned table
        // IndexData / IndexCountData: each component's draw slots -- (source first index, target first index, target index count)
        t.slots = {{"Body", {{"a", {"0", "0", 24567}}}}, {"Legs", {{"a", {"0", "0", 56682}}}},
                   {"Hair", {{"a", {"0", "0", 14916}}, {"b", {"15132", "14916", 6702}}}}, {"HairShadow", {{"a", {"0", "0", 6702}}}}};
        t.texcoordStrides = {{"Body", {24, 20}}, {"Legs", {20, 20}}, {"Hair", {20, 20}}, {"HairShadow", {24, 24}}};
        // TextureRegisters: each role's register on the main shader
        t.roleRegs = {{"diffuse", "ps-t3"}, {"lightmap", "ps-t5"}, {"materialmap", "ps-t6"}, {"normalmap", "ps-t4"}};
        // HashData / VertexCountData / IndexCountData: her clasp plate and gold charms, drawn by her base outfit only
        t.extras = {{"Hair", {{"HairAccessory1", "ef64351c", 72, 240}, {"HairAccessory2", "4b465238", 96, 144}}}};
        // her own material tables, per pass: the skin's Body draws have the stocking material switched off in their ps-cb3,
        // and its Dress draws carry the skin's own per-material colours (pink-beige where hers are blue-grey, her gold
        // emblem white); no texture edit switches either back (the maintainer's choice, 2026-10-27). Their layout is the
        // game version's (3.4 added five rows and moved the later ones), so each version has its own copy; a few rows change
        // between sessions and scenes and are pinned at their character-menu values -- an update risk
        t.frozen = {{"Legs", {{"ps-cb3", {{"51840.1", "LegsMainCb3"}, {"51840.2", "LegsOutlineCb3"}}, {"3.2", "3.4"}}}},
                    {"Body", {{"ps-cb3", {{"51840.1", "BodyMainCb3"}, {"51840.2", "BodyOutlineCb3"}}, {"3.2", "3.4"}}}}};
        // her matcap, which every draw of hers reads where the skin's read their own
        t.gameTextures = {{"Body", {{"matcap", "ps-t7"}}}, {"Legs", {{"matcap", "ps-t7"}}}, {"Hair", {{"matcap", "ps-t7"}}}};
        // the extras' version folder, once these files have rows
        t.downloads = {"ZZZ", "Miyabi", "3_2"};

        // ---- the pair's choices over versioned tables
        // the passes the extras and her Legs table are drawn in: the skin's Body draw's main and outline pixel shaders (every
        // component the fix touches draws with the same two), each given a filter_index
        t.passes = {{"MainPS", "BodyA", "main", "51840.1"}, {"OutlinePS", "BodyA", "outline", "51840.2"}};
        return t;
    }


    IniParseBuilder::Factory MiyabiList::parser() {
        return ZZMIList::parser(table());
    }


    IniFixBuilder::Factory MiyabiList::fixer() {
        return ZZMIList::fixer(table());
    }


    IniParseBuilder::Factory IniParseBuilderFuncs::miyabi3_2() {
        return MiyabiList::parser();
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::miyabiBlossomDress3_2() {
        return MiyabiList::fixer();
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::miyabiBlossomBody3_2() {
        return MiyabiList::fixer();
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::miyabiBlossomHair3_2() {
        return MiyabiList::fixer();
    }


    IniFixBuilder::Factory IniFixBuilderFuncs::miyabiBlossomHairShadow3_2() {
        return MiyabiList::fixer();
    }
}
