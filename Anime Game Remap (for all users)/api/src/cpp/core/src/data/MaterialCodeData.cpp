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

        // Mornye and MornyePlush number the materials of their upper body's code map differently: her cloth is the skin's fur, which
        // the skin's shader cuts out by a fur map. The skin's plain cloth is 3: its 1 is fur, and its 4 leather, warmed by an overlay
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.material.skin"}, "0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.material.cloth"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.material.cloth"}, "3"},
        // ...and their coats' too: 0 is plain cloth on hers and leather, which tints it pale brown, on the skin's
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.material.cloth"}, "0"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.material.metal"}, "2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.material.cloth"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.material.leather"}, "0"},
        // the row of the shade ramp each shader mixes into a cloth's shade (its own colour: ``<detail>.shade`` in MaterialColours),
        // and how much of it
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.ramp.1"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.ramp.1.percent"}, "10"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.ramp.3"}, "2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.ramp.3.percent"}, "50"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.ramp.0"}, "1"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.ramp.0.percent"}, "20"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.ramp.0"}, "2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.ramp.0.percent"}, "30"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.ramp.1"}, "2"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.ramp.1.percent"}, "50"},
        // what each body shader adds to the metalness its mask holds, by material, in 255ths (a material with no row: nothing;
        // the skin's coat shader adds nothing to any)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.metalness.2"}, "-51"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.metalness.3"}, "77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.metalness.4"}, "26"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.metalness.4"}, "77"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.1"}, "13"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.2"}, "179"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.3"}, "-128"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.metalness.4"}, "153"},
        // ...and to the roughness its normal map's alpha holds (the skin's coat shader adds nothing to any)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.roughness.0"}, "230"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.roughness.1"}, "230"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.roughness.4"}, "26"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.roughness.0"}, "230"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.roughness.4"}, "76"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.roughness.1"}, "51"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.roughness.2"}, "76"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.roughness.3"}, "-26"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component4", "lowerDetail.roughness.2"}, "13"},
        // the alpha of her coat's diffuse from which it glows (``lowerDiffuse.glow`` in MaterialColours), and how strongly at full
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDiffuse.glow.from"}, "230"},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDiffuse.glow.percent"}, "150"},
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
