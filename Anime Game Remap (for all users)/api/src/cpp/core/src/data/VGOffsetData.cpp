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

#include "AGRemapCore/data/VGOffsetData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Generated from WWMI-Assets/PlayerCharacterData/<Name>/Metadata.json by the script that
// registered Sanhua and SanhuaExorcist (2026-09-19). A WWMI character's draw slots are its
// 'components' entries in order; the value is the entry's field named in the header.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getVGOffsetDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        // Sanhua (2.5): 7 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component0"}, "0"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component1"}, "19"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component2"}, "23"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component3"}, "24"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component4"}, "51"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component5"}, "123"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component6"}, "208"},
        // SanhuaExorcist (2.5): 6 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component0"}, "0"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component1"}, "19"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component2"}, "21"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component3"}, "22"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component4"}, "127"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component5"}, "190"},

        // Chisa (2.8): 7 draw slots, from the frame dump's Metadata.json. Her merged skeleton runs
        // to 420 slots, past the 256 an 8-bit blend index can name, so a mod of hers carries WWMI's
        // blend remap (Data/Mod Downloads/WuWa/README.md)
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component0"}, "0"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component1"}, "27"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component2"}, "141"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component3"}, "142"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component4"}, "270"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component5"}, "391"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component6"}, "419"},
        // ChisaParfait (3.5): 8 draw slots, from the frame dump's Metadata.json
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component0"}, "0"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component1"}, "27"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component2"}, "71"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component3"}, "72"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component4"}, "162"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component5"}, "212"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component6"}, "258"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component7"}, "259"},

        // Lynae (3.6): 8 draw slots, from the frame dump's Metadata.json (vg_offset)
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component0"}, "0"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component1"}, "45"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component2"}, "117"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component3"}, "118"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component4"}, "229"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component5"}, "322"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component6"}, "370"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component7"}, "400"},
        // LynaePeppermint (3.7): 8 draw slots, from the frame dump's Metadata.json (vg_offset)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component0"}, "0"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component1"}, "43"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component2"}, "99"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component3"}, "100"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component4"}, "185"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component5"}, "257"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component6"}, "277"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component7"}, "314"},

        // Changli (1.1): vg_offset as the 1.1-era mods declare it (Changli12, and Changli2 / 7 exported then): component 5 one bone wider
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "0"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "44"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "58"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "59"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "160"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "229"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "277"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "278"},
        // Changli (1.2): from the 1.3 Metadata.json (vg_offset); unchanged at 1.4
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "0"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "44"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "58"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "59"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "160"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "229"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "276"},
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "277"},
        // ChangliNymph (2.4): from Metadata.json (vg_offset)
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component0"}, "0"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component1"}, "44"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component2"}, "58"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component3"}, "59"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component4"}, "113"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component5"}, "219"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component6"}, "255"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component7"}, "256"},

        // ===== WuWa: Jinhsi and JinhsiBlossom (2026-10-27) =====
        // Jinhsi (1.1 on): from Metadata.json; WWMI-Assets' 1.3, 2.2, 2.3 and current files and the 3.7 frame dump all agree
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component0"}, "0"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component1"}, "10"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component2"}, "33"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component3"}, "34"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component4"}, "153"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component5"}, "202"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component6"}, "203"},
        // JinhsiBlossom (2.1, vb0 493ff3b9): known from mods only (JinhsiBlossom5 / 6); component 3 is 6999 indices and 7 bones narrower, which moves slots 4-7
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "0"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "11"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "27"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "28"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "115"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "253"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "254"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "259"},
        // JinhsiBlossom (2.2 on, vb0 35f167aa then 8a382bf1): from Metadata.json; unchanged since, and the 3.7 frame dump binds exactly this mesh
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "0"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "11"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "27"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "28"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "122"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "260"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "261"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "266"},

        // ===== WuWa: Mornye and MornyePlush (2026-12-23) =====
        // Mornye (3.0 on): from MornyeMetadata.json (a WuWa 4.0 frame dump); mods made from January 2026 on carry the same hashes and windows, so she has had one mesh
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component0"}, "0"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component1"}, "63"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component2"}, "156"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component3"}, "157"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component4"}, "284"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component5"}, "309"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component6"}, "423"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component7"}, "424"},
        // MornyePlush (4.0): from MornyePlushMetadata.json (a WuWa 4.0 frame dump)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component0"}, "0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component1"}, "59"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component2"}, "120"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component3"}, "121"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component4"}, "196"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component5"}, "309"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component6"}, "413"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component7"}, "430"},
    };
    return rows;
}

}
}
