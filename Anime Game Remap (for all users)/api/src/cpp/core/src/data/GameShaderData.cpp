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
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomHairShader38.h"
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomBangsShader38.h"
#include "AGRemapCore/data/IniFixData/JinhsiBlossom/JinhsiBlossomBangs2Shader38.h"
#include "AGRemapCore/data/IniFixData/Mornye/MornyeLowerShader40.h"
#include "AGRemapCore/data/IniFixData/Mornye/MornyeUpperShader40.h"
#include "AGRemapCore/data/IniFixData/MornyePlush/MornyePlushCoatShader40.h"
#include "AGRemapCore/data/IniFixData/MornyePlush/MornyePlushLowerShader40.h"
#include "AGRemapCore/data/IniFixData/MornyePlush/MornyePlushOutlineShader40.h"
#include "AGRemapCore/data/IniFixData/MornyePlush/MornyePlushUpperShader40.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintLowerShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintSheerCoatShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintSheerShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintSolidShader.h"
#include "AGRemapCore/data/IniFixData/LynaePeppermint/LynaePeppermintUpperShader.h"
#include "AGRemapCore/data/IniFixData/Changli/ChangliTattooShader.h"
#include "AGRemapCore/data/IniFixData/Changli/ChangliUpperShader.h"
#include "AGRemapCore/data/IniFixData/ChangliNymph/ChangliNymphShawlShader.h"
#include "AGRemapCore/data/IniFixData/ChangliNymph/ChangliNymphSheerShader.h"
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <regex>
#include <stdexcept>
#include <utility>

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

    // What a game version moved under a captured shader: in each buffer the GAME supplies, the rows from `first` on sit
    // `by` rows later, and a texture register reads what another one now holds. (The material constants, `ps-cb4` /
    // `ps-cb5`, are the capture's own and never move.)
    struct Moves {
        struct Rows {
            int first;
            int by;
        };
        std::map<std::string, Rows> rows;       // the buffer's name in the code, eg. "cb3"
        std::map<int, int> textures;            // register in the code -> register of the version
    };

    // A captured shader's code with those moves applied, all at once: `cb3[42]` -> `cb3[43]` (the buffer's declared size
    // too, being one past its last row), `t3` -> `t5`
    std::string moved(const std::string& code, const Moves& moves) {
        const auto isWord = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; };
        const auto numberAt = [&code](std::size_t& at) {
            const std::size_t start = at;
            while (at < code.size() && std::isdigit(static_cast<unsigned char>(code[at])) != 0) {
                ++at;
            }
            return at == start ? std::optional<int>() : std::optional<int>(std::stoi(code.substr(start, at - start)));
        };
        std::string out;
        out.reserve(code.size());
        for (std::size_t i = 0; i < code.size();) {
            if (!isWord(code[i])) {
                out += code[i++];
                continue;
            }
            std::size_t end = i;
            while (end < code.size() && isWord(code[end])) {
                ++end;
            }
            std::string word = code.substr(i, end - i);
            if (const auto buffer = moves.rows.find(word); buffer != moves.rows.end() && end < code.size() && code[end] == '[') {
                std::size_t at = end + 1;
                if (const std::optional<int> row = numberAt(at); row.has_value() && at < code.size() && code[at] == ']') {
                    word += "[" + std::to_string(*row >= buffer->second.first ? *row + buffer->second.by : *row);
                    end = at;
                }
            } else if (word[0] == 't') {
                std::size_t at = i + 1;
                const std::optional<int> reg = numberAt(at);
                if (const auto texture = reg.has_value() && at == end ? moves.textures.find(*reg) : moves.textures.end(); texture != moves.textures.end()) {
                    word = "t" + std::to_string(texture->second);
                }
            }
            out += word;
            i = end;
        }
        return out;
    }

    // Wuthering Waves 4.0 added a row to the per-character lighting buffer (cb3) at 20, and 3.8 one to the scene buffer
    // (cb0) after 276
    const Moves From38 = {{{"cb3", {20, 1}}}, {}};
    const Moves From37 = {{{"cb3", {20, 1}}, {"cb0", {277, 1}}}, {}};

    // 3.7's code, on a pass whose texture registers have moved since as well
    Moves from37(std::map<int, int> textures) {
        Moves moves = From37;
        moves.textures = std::move(textures);
        return moves;
    }

    // The code of a one-sided pass whose material a later version made two-sided: on a back face the game's shader turns
    // round the normal its main light reads, and only that one (the reflections, the rim and the surface's own normal
    // output keep theirs), or the face is lit as if from behind
    std::string twoSided(const std::string& code) {
        static const std::regex FaceInput(R"(uint (v\d+) : SV_IsFrontFace)");
        static const std::regex LightNormal(R"(  r0\.xyz = -r0\.xyz \* r1\.(?:www|zzz) \+ v1\.xyz;\n  r0\.xyz = (cb4\[\d+\]\.www) \* r0\.xyz \+ (r\d+\.xyz);)");
        std::smatch face, normal;
        if (!std::regex_search(code, face, FaceInput) || !std::regex_search(code, normal, LightNormal)) {
            throw std::logic_error("GameShaderData: no light normal found to make two-sided");
        }
        const std::string turned = "(" + face[1].str() + ".x ? " + normal[2].str() + " : -" + normal[2].str() + ")";
        return normal.prefix().str() + "  r0.xyz = lerp(" + turned + ", v1.xyz, " + normal[1].str() + ");" + normal.suffix().str();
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
        // JinhsiBlossom's game shaders: her sheer skirt (a dithered see-through pass), her dress, her body, her hair and her bangs'
        // two passes
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomSheer"}, jinhsiBlossomSheerShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomSheer.ps-cb4"}, constantsOf(jinhsiBlossomSheerShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomDress"}, jinhsiBlossomDressShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomDress.ps-cb4"}, constantsOf(jinhsiBlossomDressShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBody"}, jinhsiBlossomBodyShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBody.ps-cb4"}, constantsOf(jinhsiBlossomBodyShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomHair"}, jinhsiBlossomHairShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomHair.ps-cb4"}, constantsOf(jinhsiBlossomHairShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBangs"}, jinhsiBlossomBangsShader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBangs.ps-cb4"}, constantsOf(jinhsiBlossomBangsShader38(), "ps-cb4")},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBangs2"}, jinhsiBlossomBangs2Shader38().ps},
        {{"3.8", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBangs2.ps-cb4"}, constantsOf(jinhsiBlossomBangs2Shader38(), "ps-cb4")},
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
        // Mornye's and MornyePlush's game shaders at 4.0 (decompiled pixel shader, and the constants its draw read)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "MornyeUpper"}, mornyeUpperShader40().ps},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "MornyeUpper.ps-cb4"}, constantsOf(mornyeUpperShader40(), "ps-cb4")},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "MornyeLower"}, mornyeLowerShader40().ps},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Mornye), "", "MornyeLower.ps-cb4"}, constantsOf(mornyeLowerShader40(), "ps-cb4")},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "MornyePlushUpper"}, mornyePlushUpperShader40().ps},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "MornyePlushUpper.ps-cb4"}, constantsOf(mornyePlushUpperShader40(), "ps-cb4")},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "MornyePlushLower"}, mornyePlushLowerShader40().ps},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "MornyePlushLower.ps-cb4"}, constantsOf(mornyePlushLowerShader40(), "ps-cb4")},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "MornyePlushCoat"}, mornyePlushCoatShader40().ps},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "MornyePlushCoat.ps-cb4"}, constantsOf(mornyePlushCoatShader40(), "ps-cb4")},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::MornyePlush), "", "MornyePlushOutline"}, mornyePlushOutlineShader40().ps},
        // 4.0: the same shaders where 4.0 keeps what they read (their constants are the rows above, which serve 4.0 too).
        // Each reads its textures at the registers TextureRegisters gives its pass at 4.0
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeBangs"}, moved(lynaeBangsShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeFilm"}, moved(lynaeFilmShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeHair"}, moved(lynaeHairShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeLower"}, moved(lynaeLowerShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Lynae), "", "LynaeUpper"}, moved(lynaeUpperShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintLower"}, moved(lynaePeppermintLowerShader().ps, From37)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSheerCoat"}, moved(lynaePeppermintSheerCoatShader().ps, From37)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSheer"}, moved(lynaePeppermintSheerShader().ps, From37)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintSolid"}, moved(lynaePeppermintSolidShader().ps, From37)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::LynaePeppermint), "", "LynaePeppermintUpper"}, moved(lynaePeppermintUpperShader().ps, From37)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBody"}, moved(jinhsiBodyShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiSkirt"}, moved(jinhsiSkirtShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiHair"}, moved(jinhsiHairShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBangs"}, moved(jinhsiBangsShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Jinhsi), "", "JinhsiBangs2"}, moved(jinhsiBangs2Shader38().ps, From38)},
        // (her sheer skirt, dress and body are drawn two-sided since 4.0: `main.cull` in DrawPassData.cpp)
        {{"4.0", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomSheer"}, twoSided(moved(jinhsiBlossomSheerShader38().ps, From38))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomDress"}, twoSided(moved(jinhsiBlossomDressShader38().ps, From38))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBody"}, twoSided(moved(jinhsiBlossomBodyShader38().ps, From38))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomHair"}, moved(jinhsiBlossomHairShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBangs"}, moved(jinhsiBlossomBangsShader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::JinhsiBlossom), "", "JinhsiBlossomBangs2"}, moved(jinhsiBlossomBangs2Shader38().ps, From38)},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Changli), "", "ChangliTattoo"}, moved(changliTattooShader().ps, From37)},
        // upperDetail, upperRamp, upperShared, upperSubsurface
        {{"4.0", ModTypeIdTools::getName(ModTypeId::Changli), "", "ChangliUpper"}, moved(changliUpperShader().ps, from37({{3, 5}, {4, 6}, {5, 4}, {6, 7}}))},
        // sheerDetail, sheerNoise, sheerRamp
        {{"4.0", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "ChangliNymphShawl"}, moved(changliNymphShawlShader().ps, from37({{2, 3}, {3, 4}, {4, 5}}))},
        {{"4.0", ModTypeIdTools::getName(ModTypeId::ChangliNymph), "", "ChangliNymphSheer"}, moved(changliNymphSheerShader().ps, from37({{2, 3}, {3, 4}, {4, 5}}))},
    };
    return rows;
}

}
}
