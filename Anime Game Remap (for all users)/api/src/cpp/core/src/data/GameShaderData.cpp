#include "AGRemapCore/data/GameShaderData.h"

#include "AGRemapCore/constants/ModTypeId.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeBangsShader.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeFilmShader.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeHairShader.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeLowerShader.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeUpperShader.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeBangsShader38.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeFilmShader38.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeHairShader38.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeLowerShader38.h"
#include "AGRemapCore/data/IniFixData/Lynae/LynaeUpperShader38.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiBangs2Shader38.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiBangsShader38.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiBodyShader38.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiHairShader38.h"
#include "AGRemapCore/data/IniFixData/Jinhsi/JinhsiSkirtShader38.h"
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomSheerShader38.h"
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomDressShader38.h"
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomBodyShader38.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintLowerShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintSheerCoatShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintSheerShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintSolidShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintUpperShader.h"
#include "AGRemapCore/data/IniFixData/Changli/ChangliTattooShader.h"
#include "AGRemapCore/data/IniFixData/Changli/ChangliUpperShader.h"
#include "AGRemapCore/data/IniFixData/ChangliNymph/ChangliNymphShawlShader.h"
#include "AGRemapCore/data/IniFixData/ChangliNymph/ChangliNymphSheerShader.h"
#include <cstdint>
#include <cstdio>

namespace {
    // A constant buffer as the table holds it: its 32-bit words in hex, comma-separated
    std::string constantsOf(const AGRemapCore::GameShaderCode& shader, const std::string& name) {
        std::string out;
        for (std::uint32_t word : shader.constantBuffers.at(name)) {
            char text[12];
            std::snprintf(text, sizeof(text), "%08x", static_cast<unsigned>(word));
            out += (out.empty() ? "" : ",") + std::string(text);
        }
        return out;
    }
}
// Kept by hand: a game shader is captured by Tools/Misc/Diagnostics/wwmiShaderData.py into a GameShaderCode function
// (data/IniFixData/<Name>/<Name><Part>Shader.cpp), and its two rows added here with ModTypeIdTools::getName for the name.


namespace AGRemapCore {
namespace Data {

const std::vector<std::pair<std::vector<std::string>, std::string>>& getGameShaderDataRows() {
    static const std::vector<std::pair<std::vector<std::string>, std::string>> rows = {
        // Lynae's game shaders (decompiled pixel shader, and the constants its draw read)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeBangs"}, lynaeBangsShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeBangs.ps-cb4"}, constantsOf(lynaeBangsShader(), "ps-cb4")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeFilm"}, lynaeFilmShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeFilm.ps-cb4"}, constantsOf(lynaeFilmShader(), "ps-cb4")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeHair"}, lynaeHairShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeHair.ps-cb4"}, constantsOf(lynaeHairShader(), "ps-cb4")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeLower"}, lynaeLowerShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeLower.ps-cb4"}, constantsOf(lynaeLowerShader(), "ps-cb4")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeUpper"}, lynaeUpperShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeUpper.ps-cb4"}, constantsOf(lynaeUpperShader(), "ps-cb4")},
        // ...and at 3.8, which rehashed them and added a texture (99527ecc) before her later registers
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeBangs"}, lynaeBangsShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeBangs.ps-cb4"}, constantsOf(lynaeBangsShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeFilm"}, lynaeFilmShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeFilm.ps-cb4"}, constantsOf(lynaeFilmShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeHair"}, lynaeHairShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeHair.ps-cb4"}, constantsOf(lynaeHairShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeLower"}, lynaeLowerShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeLower.ps-cb4"}, constantsOf(lynaeLowerShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeUpper"}, lynaeUpperShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeUpper.ps-cb4"}, constantsOf(lynaeUpperShader38(), "ps-cb4")},
        // LynaePeppermint's game shaders (decompiled pixel shader, and the constants its draw read)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintLower"}, lynaePeppermintLowerShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintLower.ps-cb4"}, constantsOf(lynaePeppermintLowerShader(), "ps-cb4")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSheerCoat"}, lynaePeppermintSheerCoatShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSheerCoat.ps-cb4"}, constantsOf(lynaePeppermintSheerCoatShader(), "ps-cb4")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSheer"}, lynaePeppermintSheerShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSheer.ps-cb4"}, constantsOf(lynaePeppermintSheerShader(), "ps-cb4")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSolid"}, lynaePeppermintSolidShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintUpper"}, lynaePeppermintUpperShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintUpper.ps-cb4"}, constantsOf(lynaePeppermintUpperShader(), "ps-cb4")},
        // Jinhsi's game shaders (decompiled pixel shader, and the constants its draw read): her body, skirt, hair and
        // bangs (both main passes), drawn by her own shader on another character where her DrawPasses row names one
        // (`<pass>.gameShader`)
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBody"}, jinhsiBodyShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBody.ps-cb4"}, constantsOf(jinhsiBodyShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiSkirt"}, jinhsiSkirtShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiSkirt.ps-cb4"}, constantsOf(jinhsiSkirtShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiHair"}, jinhsiHairShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiHair.ps-cb4"}, constantsOf(jinhsiHairShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBangs"}, jinhsiBangsShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBangs.ps-cb4"}, constantsOf(jinhsiBangsShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBangs2"}, jinhsiBangs2Shader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBangs2.ps-cb4"}, constantsOf(jinhsiBangs2Shader38(), "ps-cb4")},
        // JinhsiBlossom's game shaders: her sheer skirt, a dithered see-through pass (`main.gameShader`)
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomSheer"}, jinhsiBlossomSheerShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomSheer.ps-cb4"}, constantsOf(jinhsiBlossomSheerShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomDress"}, jinhsiBlossomDressShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomDress.ps-cb4"}, constantsOf(jinhsiBlossomDressShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBody"}, jinhsiBlossomBodyShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBody.ps-cb4"}, constantsOf(jinhsiBlossomBodyShader38(), "ps-cb4")},
        // Changli's game shaders (decompiled pixel shader, and the constants its draw read)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "", "ChangliTattoo"}, changliTattooShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "", "ChangliTattoo.ps-cb1"}, constantsOf(changliTattooShader(), "ps-cb1")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "", "ChangliUpper"}, changliUpperShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::Changli), "", "ChangliUpper.ps-cb4"}, constantsOf(changliUpperShader(), "ps-cb4")},
        // ChangliNymph's game shaders (decompiled pixel shader, and the constants its draw read)
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "ChangliNymphShawl"}, changliNymphShawlShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "ChangliNymphShawl.ps-cb5"}, constantsOf(changliNymphShawlShader(), "ps-cb5")},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "ChangliNymphSheer"}, changliNymphSheerShader().ps},
        {{"3.7", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "ChangliNymphSheer.ps-cb5"}, constantsOf(changliNymphSheerShader(), "ps-cb5")},
    };
    return rows;
}

}
}
