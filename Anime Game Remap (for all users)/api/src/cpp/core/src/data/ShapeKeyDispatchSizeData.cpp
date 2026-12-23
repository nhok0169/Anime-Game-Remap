#include "AGRemapCore/data/ShapeKeyDispatchSizeData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Kept by hand: a new character's rows are added to this file's literal (read off frame dumps;
// Tools/Misc/Diagnostics/wwmiUpdateRows.py derives most of them), with ModTypeIdTools::getName for the name.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getShapeKeyDispatchSizeDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "", "dispatchY"}, "853"},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "", "dispatchY"}, "963"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "", "dispatchY"}, "1301"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "", "dispatchY"}, "1441"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "dispatchY"}, "1854"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "dispatchY"}, "1631"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "dispatchY"}, "1072"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "dispatchY"}, "1097"},
        // JinhsiBlossom (2.3): her Metadata.json's dispatch_y (a batched export of Jinhsi's carries 1274)
        {{"2.3", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "dispatchY"}, "1112"},
        // Jinhsi (1.1): her Metadata.json's dispatch_y
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "dispatchY"}, "1274"},
        // Mornye: her Metadata.json's dispatch_y
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "dispatchY"}, "1692"},
        // MornyePlush: her Metadata.json's dispatch_y
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "dispatchY"}, "1475"},
    };
    return rows;
}

}
}
