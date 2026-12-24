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

#include "AGRemapCore/data/ShapeKeyChecksumData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Generated from WWMI-Assets/PlayerCharacterData/<Name>/Metadata.json by the script that
// registered Sanhua and SanhuaExorcist (2026-09-19). A WWMI character's draw slots are its
// 'components' entries in order; the value is the entry's field named in the header.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getShapeKeyChecksumDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        // Sanhua (2.5): the sum of the first four shape-key offsets, Metadata.json's 'checksum'
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "shapekeys"}, "3175"},
        // SanhuaExorcist (2.5): the sum of the first four shape-key offsets, Metadata.json's 'checksum'
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "shapekeys"}, "2376"},
        // Chisa (2.8) and ChisaParfait (3.5): the same sum, from the frame dumps' Metadata.json --
        // the two skins share their face's first four shape keys, so the checksum does not move
        // between them (Sanhua's and her skin's do)
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "shapekeys"}, "2610"},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "shapekeys"}, "2610"},
        // Lynae (3.6) and LynaePeppermint (3.7): the sum of the first four shape-key offsets,
        // from the frame dumps' Metadata.json
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "shapekeys"}, "2020"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "shapekeys"}, "4892"},
        // Changli (1.2 on: the same sum in the 1.3 and current Metadata.json) and ChangliNymph (2.4)
        {{"1.2", ModTypeIdTools::getName(ModTypeId::Changli), "", "shapekeys"}, "2156"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "shapekeys"}, "1863"},
        // Jinhsi (1.1 on: the same sum in every WWMI-Assets Metadata.json since 1.3) and JinhsiBlossom
        // (2.1 at 493ff3b9, read off JinhsiBlossom5's ShapeKeyOffset.buf; 2.2 at 35f167aa, 2.3 on at 8a382bf1)
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "shapekeys"}, "2305"},
        {{"2.1", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "shapekeys"}, "2008"},
        {{"2.2", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "shapekeys"}, "1360"},
        {{"2.3", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "shapekeys"}, "2010"},
        // Mornye: her Metadata.json's checksum
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "shapekeys"}, "3389"},
        // MornyePlush: her Metadata.json's checksum
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "shapekeys"}, "2161"},
    };
    return rows;
}

}
}
