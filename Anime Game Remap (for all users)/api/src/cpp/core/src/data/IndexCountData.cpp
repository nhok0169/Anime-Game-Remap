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

#include "AGRemapCore/data/IndexCountData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Generated from WWMI-Assets/PlayerCharacterData/<Name>/Metadata.json by the script that
// registered Sanhua and SanhuaExorcist (2026-09-19). A WWMI character's draw slots are its
// 'components' entries in order; the value is the entry's field named in the header.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getIndexCountDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        // Sanhua (2.5): 7 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component0"}, "8199"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component1"}, "7158"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component2"}, "9684"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component3"}, "11328"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component4"}, "60678"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component5"}, "45822"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "component6"}, "1380"},
        // SanhuaExorcist (2.5): 6 draw slots, from WWMI-Assets' Metadata.json
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component0"}, "9495"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component1"}, "13620"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component2"}, "9684"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component3"}, "98160"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component4"}, "43116"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "component5"}, "1380"},

        // Chisa (2.8): 7 draw slots, from the frame dump's Metadata.json
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component0"}, "13566"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component1"}, "36834"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component2"}, "13494"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component3"}, "108702"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component4"}, "105798"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component5"}, "7602"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "component6"}, "1362"},
        // ChisaParfait (3.5): 8 draw slots, from the frame dump's Metadata.json
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component0"}, "13602"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component1"}, "64224"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component2"}, "13494"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component3"}, "87435"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component4"}, "71643"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component5"}, "28176"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component6"}, "1362"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "component7"}, "540"},

        // Lynae (3.6): 8 draw slots, from the frame dump's Metadata.json (match_index_count)
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component0"}, "17970"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component1"}, "45636"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component2"}, "12324"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component3"}, "97926"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component4"}, "100314"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component5"}, "27300"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component6"}, "7344"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "component7"}, "1608"},
        // LynaePeppermint (3.7): 8 draw slots, from the frame dump's Metadata.json (match_index_count)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component0"}, "17550"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component1"}, "43452"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component2"}, "12324"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component3"}, "97971"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component4"}, "83136"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component5"}, "8511"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component6"}, "36993"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "component7"}, "1608"},

        // Changli (1.1): 8 draw slots (match_index_count): the 1.3 Metadata.json, which the 1.1 mesh shares
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "40269"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "18657"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "11904"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "81513"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "46512"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "84606"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "2028"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "102"},
        // Changli (1.4): from Metadata.json (match_index_count)
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component0"}, "40269"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component1"}, "18657"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component2"}, "11904"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component3"}, "82533"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component4"}, "46512"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component5"}, "84606"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component6"}, "2028"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "component7"}, "102"},
        // ChangliNymph (2.4): from Metadata.json (match_index_count)
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component0"}, "40269"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component1"}, "18657"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component2"}, "11904"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component3"}, "14958"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component4"}, "126183"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component5"}, "29952"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component6"}, "2028"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "component7"}, "34692"},

        // ===== WuWa: Jinhsi and JinhsiBlossom (2026-10-27) =====
        // Jinhsi (1.1 on): from Metadata.json; WWMI-Assets' 1.3, 2.2, 2.3 and current files and the 3.7 frame dump all agree
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component0"}, "5790"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component1"}, "27444"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component2"}, "12090"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component3"}, "88365"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component4"}, "33960"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component5"}, "1548"},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "component6"}, "252"},
        // JinhsiBlossom (2.1, vb0 493ff3b9): known from mods only (JinhsiBlossom5 / 6); component 3 is 6999 indices and 7 bones narrower, which moves slots 4-7
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "7518"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "53454"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "12090"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "48537"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "93666"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "1548"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "228"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "17232"},
        // JinhsiBlossom (2.2 on, vb0 35f167aa then 8a382bf1): from Metadata.json; unchanged since, and the 3.7 frame dump binds exactly this mesh
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component0"}, "7518"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component1"}, "53454"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component2"}, "12090"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component3"}, "55536"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component4"}, "93894"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component5"}, "1548"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component6"}, "228"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "component7"}, "17232"},

        // ===== WuWa: Mornye and MornyePlush (2026-12-23) =====
        // Mornye (3.0 on): from MornyeMetadata.json (a WuWa 4.0 frame dump); mods made from January 2026 on carry the same hashes and windows, so she has had one mesh
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component0"}, "19719"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component1"}, "43842"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component2"}, "13308"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component3"}, "83982"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component4"}, "12642"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component5"}, "77604"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component6"}, "1596"},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "component7"}, "21084"},
        // MornyePlush (4.0): from MornyePlushMetadata.json (a WuWa 4.0 frame dump)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component0"}, "19635"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component1"}, "51216"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component2"}, "13308"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component3"}, "59316"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component4"}, "87258"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component5"}, "56754"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component6"}, "8568"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "component7"}, "1596"},
    };
    return rows;
}

}
}
