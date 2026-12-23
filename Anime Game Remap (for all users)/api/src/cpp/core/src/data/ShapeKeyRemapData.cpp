#include "AGRemapCore/data/ShapeKeyRemapData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Kept by hand: a new character's rows are added to this file's literal (read off frame dumps;
// Tools/Misc/Diagnostics/wwmiUpdateRows.py derives most of them), with ModTypeIdTools::getName for the name.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getShapeKeyRemapDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "", "3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), ""}, "5,1,3,2,4,0,23,22,12,11,6,8,14,10,7,60,9,13,47,49,48,46,45,24,18,59,15,20,21,19,17,16,25,39,36,31,30,33,40,38,32,34,35,29,28,37,26,53,42,55,56,41,54,58,52,57,44,43,51,50,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,-1,81,82,83,84,85,86,87,88,89,90,27,91,92,93,94,95,96,97,98,99,100,101,102,103,104"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "3.7", ModTypeIdTools::getName(ModTypeId::Lynae), ""}, "5,1,3,2,4,0,10,14,11,16,13,9,8,17,12,26,31,30,24,29,27,28,7,6,23,32,46,90,44,43,36,35,40,37,41,42,34,45,39,33,38,51,48,57,56,22,21,18,20,19,59,58,54,47,52,49,50,55,53,25,15,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,-1,80,81,82,83,84,85,86,87,88,89,91,92,93,94,95,96,97,98,99,100,101,102,103,104"},
        {{"1.4", ModTypeIdTools::getName(ModTypeId::Changli), "", "2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), ""}, "-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71"},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "1.4", ModTypeIdTools::getName(ModTypeId::Changli), ""}, "14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1"},
        // Mornye <-> MornyePlush: her face keys sit 16 slots later than the skin's (56, 65 and 88 placed by their neighbours);
        // the first 16 of hers and the last 14 of the skin's are each outfit's own
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), ""}, "16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95,96,97,98,99,100,101,102,103,104,105,106,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "3.0", ModTypeIdTools::getName(ModTypeId::Mornye), ""}, "-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90"},
    };
    return rows;
}

}
}
