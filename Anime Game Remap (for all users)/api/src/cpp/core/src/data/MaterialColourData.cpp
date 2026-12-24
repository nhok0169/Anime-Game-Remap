#include "AGRemapCore/data/MaterialColourData.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/model/assets/MaterialColours.h"
#include "AGRemapCore/model/textures/Colour.h"
// Kept by hand: a new character's rows are added to this file's literal (read off frame dumps;
// Tools/Misc/Diagnostics/wwmiUpdateRows.py derives most of them), with ModTypeIdTools::getName for the name.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getMaterialColourDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        {{"2.5", ModTypeIdTools::getName(ModTypeId::SanhuaExorcist), "component3", "torsoMask.skin"}, MaterialColours::valueOf(Colour(255, 77, 0, 255))},
        {{"2.4", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "component4", "bodyMask.cloth"}, MaterialColours::valueOf(Colour(0, 128, 0, 255))},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "component3", "upperMask.cloth"}, MaterialColours::valueOf(Colour(0, 128, 0, 255))},
        {{"1.1", ModTypeIdTools::getName(ModTypeId::Changli), "component3", "upperDetail.flat"}, MaterialColours::valueOf(Colour(70, 70, 70, 0))},
        {{"2.5", ModTypeIdTools::getName(ModTypeId::Sanhua), "component5", "skirtMask.cloth"}, MaterialColours::valueOf(Colour(0, 0, 0, 255))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component3", "upperDetail.zero"}, MaterialColours::valueOf(Colour(0, 0, 0, 255))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component3", "upperGlint.off"}, MaterialColours::valueOf(Colour(0, 0, 0, 0))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component5", "panelDetail.flat"}, MaterialColours::valueOf(Colour(5, 0, 0, 255))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component5", "panelMask.flat"}, MaterialColours::valueOf(Colour(222, 90, 126, 0))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component3", "upperMask.skin"}, MaterialColours::valueOf(Colour(255, 0, 126, 0))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component3", "upperMask.cloth"}, MaterialColours::valueOf(Colour(0, 0, 126, 0))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component4", "lowerMask.skin"}, MaterialColours::valueOf(Colour(255, 0, 126, 0))},
        {{"3.5", ModTypeIdTools::getName(ModTypeId::ChisaParfait), "component4", "lowerMask.cloth"}, MaterialColours::valueOf(Colour(0, 0, 126, 0))},
        // Chisa's body masks, off her lower mask (3f0e6f21: skin R 255 G 26, cloth R 0 G 102, B 0 and A 255 over every texel);
        // her upper mask is in no download folder, and takes the same packing
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "component3", "upperMask.skin"}, MaterialColours::valueOf(Colour(255, 26, 0, 255))},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "component3", "upperMask.cloth"}, MaterialColours::valueOf(Colour(0, 102, 0, 255))},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "component4", "lowerMask.skin"}, MaterialColours::valueOf(Colour(255, 26, 0, 255))},
        {{"2.8", ModTypeIdTools::getName(ModTypeId::Chisa), "component4", "lowerMask.cloth"}, MaterialColours::valueOf(Colour(0, 102, 0, 255))},
        // MornyePlush's snow map where nothing sparkles, and the two face masks' packings: her face marks skin by alpha, Mornye's by red
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component6", "stockingSnow.none"}, MaterialColours::valueOf(Colour(18, 18, 18, 255))},
        // ...her coat's glow map where nothing glows
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatGlow.none"}, MaterialColours::valueOf(Colour(0, 0, 0, 255))},
        // the colour Mornye's coat glows in, and the average of the one the skin's coat overlays on its leather
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDiffuse.glow"}, MaterialColours::valueOf(Colour(110, 106, 255, 255))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDiffuse.leather"}, MaterialColours::valueOf(Colour(143, 137, 130, 255))},
        // the colour each body and coat shader gives cloth in shade (linear, before the shade ramp's row is mixed in)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component3", "upperDetail.shade"}, MaterialColours::valueOf(Colour(229, 222, 230, 255))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component3", "upperDetail.shade"}, MaterialColours::valueOf(Colour(74, 38, 24, 255))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component5", "lowerDetail.shade"}, MaterialColours::valueOf(Colour(111, 108, 112, 255))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component5", "coatDetail.shade"}, MaterialColours::valueOf(Colour(74, 38, 24, 255))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component2", "faceMask.skin"}, MaterialColours::valueOf(Colour(255, 0, 129, 255))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "component2", "faceMask.cloth"}, MaterialColours::valueOf(Colour(255, 0, 129, 0))},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component2", "faceMask.skin"}, MaterialColours::valueOf(Colour(255, 26, 0, 255))},
        {{"3.0", ModTypeIdTools::getName(ModTypeId::Mornye), "component2", "faceMask.cloth"}, MaterialColours::valueOf(Colour(0, 77, 0, 255))},
    };
    return rows;
}

}
}
