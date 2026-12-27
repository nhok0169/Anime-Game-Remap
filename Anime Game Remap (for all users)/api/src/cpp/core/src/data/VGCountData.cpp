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

#include "AGRemapCore/data/VGCountData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Generated from WWMI-Assets/PlayerCharacterData/<Name>/Metadata.json by the script that
// registered Sanhua and SanhuaExorcist (2026-09-19). A WWMI character's draw slots are its
// 'components' entries in order; the value is the entry's field named in the header.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getVGCountDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        // Sanhua (2.5): 7 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component0"}, "19"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component1"}, "4"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component2"}, "1"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component3"}, "27"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component4"}, "72"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component5"}, "85"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component6"}, "1"},
        // SanhuaExorcist (2.5): 6 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component0"}, "19"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component1"}, "2"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component2"}, "1"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component3"}, "105"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component4"}, "63"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component5"}, "1"},

        // Chisa (2.8): 7 draw slots, from the frame dump's Metadata.json
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component0"}, "27"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component1"}, "114"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component2"}, "1"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component3"}, "128"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component4"}, "121"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component5"}, "28"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component6"}, "1"},
        // ChisaParfait (3.5): 8 draw slots, from the frame dump's Metadata.json
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component0"}, "27"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component1"}, "44"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component2"}, "1"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component3"}, "90"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component4"}, "50"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component5"}, "46"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component6"}, "1"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component7"}, "5"},

        // Lynae (3.6): 8 draw slots, from the frame dump's Metadata.json (vg_count)
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component0"}, "45"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component1"}, "72"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component2"}, "1"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component3"}, "111"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component4"}, "93"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component5"}, "48"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component6"}, "30"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component7"}, "1"},
        // LynaePeppermint (3.7): 8 draw slots, from the frame dump's Metadata.json (vg_count)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component0"}, "43"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component1"}, "56"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component2"}, "1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component3"}, "85"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component4"}, "72"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component5"}, "20"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component6"}, "37"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component7"}, "1"},

        // Changli (1.1): vg_count as the 1.1-era mods declare it (component 5: 48)
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "44"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "14"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "1"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "101"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "69"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "48"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "1"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "4"},
        // Changli (1.2): from the 1.3 Metadata.json (vg_count); unchanged at 1.4
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "44"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "14"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "1"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "101"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "69"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "47"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "1"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "4"},
        // ChangliNymph (2.4): from Metadata.json (vg_count)
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component0"}, "44"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component1"}, "14"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component2"}, "1"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component3"}, "54"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component4"}, "106"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component5"}, "36"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component6"}, "1"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component7"}, "8"},

        // ===== WuWa: Jinhsi and JinhsiBlossom (2026-10-27) =====
        // Jinhsi (1.1 on): from Metadata.json; WWMI-Assets' 1.3, 2.2, 2.3 and current files and the 3.7 frame dump all agree
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component0"}, "10"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component1"}, "23"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component2"}, "1"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component3"}, "119"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component4"}, "49"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component5"}, "1"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component6"}, "5"},
        // JinhsiBlossom (2.1, vb0 493ff3b9): known from mods only (JinhsiBlossom5 / 6); component 3 is 6999 indices and 7 bones narrower, which moves slots 4-7
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "11"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "16"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "1"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "87"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "138"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "1"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "5"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "58"},
        // JinhsiBlossom (2.2 on, vb0 35f167aa then 8a382bf1): from Metadata.json; unchanged since, and the 3.7 frame dump binds exactly this mesh
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "11"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "16"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "1"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "94"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "138"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "1"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "5"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "58"},

        // ===== WuWa: Mornye and MornyePlush (2026-12-23) =====
        // Mornye (3.0 on): from MornyeMetadata.json (a WuWa 4.0 frame dump); mods made from January 2026 on carry the same hashes and windows, so she has had one mesh
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component0"}, "63"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component1"}, "93"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component2"}, "1"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component3"}, "127"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component4"}, "25"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component5"}, "114"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component6"}, "1"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component7"}, "77"},
        // MornyePlush (4.0): from MornyePlushMetadata.json (a WuWa 4.0 frame dump)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component0"}, "59"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component1"}, "61"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component2"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component3"}, "75"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component4"}, "113"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component5"}, "104"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component6"}, "17"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component7"}, "1"},
    };
    return rows;
}

}
}
