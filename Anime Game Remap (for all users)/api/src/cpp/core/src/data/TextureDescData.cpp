#include "AGRemapCore/data/TextureDescData.h"

#include "AGRemapCore/constants/ModTypeId.h"

// Kept by hand: a new character's rows are added to this file's literal (read off frame dumps;
// Tools/Misc/Diagnostics/wwmiUpdateRows.py derives most of them), with ModTypeIdTools::getName for the name.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getTextureDescDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "0eacd18a"}, "BC7_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "0f5d6c08"}, "BC7_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "179ec8b9"}, "BC7_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "1998df83"}, "BC7_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "265d844d"}, "BC7_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "36c90686"}, "B8G8R8A8_TYPELESS,128,128,8"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "4eaa9816"}, "B8G8R8A8_TYPELESS,256,128,1"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "694d3d7f"}, "B8G8R8A8_TYPELESS,512,512,10"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "6d5f71f9"}, "R8_UNORM,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "739ef6e9"}, "BC7_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "7d044e58"}, "BC7_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "94d7281e"}, "BC3_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "950acc22"}, "R8_UNORM,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "997e0a9a"}, "BC3_TYPELESS,512,512,10"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "bfa33038"}, "BC3_TYPELESS,512,512,10"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "c5784ddf"}, "R8_UNORM,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "d2ef0438"}, "BC3_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "d5dfa096"}, "BC3_TYPELESS,2048,2048,12"},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "f94bbcf4"}, "BC7_TYPELESS,2048,2048,12"},
    };
    return rows;
}

}
}
