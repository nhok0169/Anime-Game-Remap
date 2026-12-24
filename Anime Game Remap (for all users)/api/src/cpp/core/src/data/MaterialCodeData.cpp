#include "AGRemapCore/data/MaterialCodeData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Kept by hand: a new character's rows are added to this file's literal (read off frame dumps;
// Tools/Misc/Diagnostics/wwmiUpdateRows.py derives most of them), with ModTypeIdTools::getName for the name.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getMaterialCodeDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "component4", "lowerDetail.flags.tights"}, "0x80"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "component5", "jacketDetail.flags.film"}, "0x10"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "component6", "propsDetail.flags.film"}, "0x10"},
        {{"3.6", ModTypeIdTools::getName(ModTypeId::Lynae), "component6", "propsDetail.material"}, "0x0f"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "component5", "pouchDetail.material.plain"}, "15"},
        // the brows, lashes and lip line on her face mask: this green code and above (her skin is 77)
        {{"2.3", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "component2", "faceMask.line"}, "128"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "component3", "upperMask.skin"}, "128"},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "component4", "lowerMask.skin"}, "128"},

        // Mornye and MornyePlush number the materials of their upper body's code map differently: her cloth is the skin's fur,
        // which the skin's shader cuts out by a fur map
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.material.skin"}, "0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.material.cloth"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.material.cloth"}, "2"},
        // ...and their coats' too: 0 is plain cloth on hers and leather, which tints it pale brown, on the skin's
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.material.cloth"}, "0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.material.metal"}, "2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.material.cloth"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.material.plain"}, "15"},
        // what each body shader adds to the metalness its mask holds, by material, in 255ths (a material with no row: nothing;
        // the skin's coat shader adds nothing to any; Mornye's accessories shader and the skin's boots' are not here, the first not read)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.metalness.2"}, "-51"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.metalness.3"}, "77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.metalness.4"}, "26"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.metalness.4"}, "77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.1"}, "13"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.2"}, "179"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.3"}, "-128"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.4"}, "153"},
        // her accessories, and the skin's boots and gloves, where they go
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component7", "propsDetail.material.gold"}, "2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component7", "propsDetail.material.silver"}, "3"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component7", "propsDetail.material.last"}, "4"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component4", "lowerDetail.material.cloth"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component4", "lowerDetail.material.metal"}, "2"},
    };
    return rows;
}

}
}
