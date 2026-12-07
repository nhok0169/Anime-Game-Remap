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

#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/data/IniParseData/GIMIParser.h"

#include <algorithm>

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/GIMISteps.h"
#include "AGRemapCore/data/IniFixData/TexRegLayout.h"
#include "AGRemapCore/model/files/IniFile.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    const std::vector<std::string>& GIMIParser::meshKeys() {
        static const std::vector<std::string> keys = [] {
            std::vector<std::string> found = {IniKeywords::Vb0, IniKeywords::Vb1, IniKeywords::Vb2, IniKeywords::Ib};
            found.insert(found.end(), IniKeywords::DrawCommands.begin(), IniKeywords::DrawCommands.end());
            const std::vector<std::string>& texRegs = TexRegLayout::registers();
            found.insert(found.end(), texRegs.begin(), texRegs.end());
            found.push_back(IniKeywords::TexRegPrefix + std::to_string(texRegs.size()));      // the register past them
            return found;
        }();
        return keys;
    }

    const std::vector<std::pair<std::string, std::string>>& GIMIParser::hashObjects() {
        // hash-data keys, not .ini register names
        static const std::vector<std::pair<std::string, std::string>> objs = {
            {ibHashKey(), GIMISteps::IbObj}, {"blend_vb", GIMISteps::BlendObj}, {"position_vb", GIMISteps::PositionObj},
            {"texcoord_vb", GIMISteps::TexcoordObj}, {"draw_vb", GIMISteps::OtherObj}};
        return objs;
    }

    const std::string& GIMIParser::ibHashKey() {
        static const std::string key = "ib";
        return key;
    }

    const std::string& GIMIParser::faceDiffuseHashKey() {
        static const std::string key = "tex_face_diffuse";
        return key;
    }

    bool GIMIParser::bindsMesh(const std::vector<GraphCollectRow<>>& rows, const std::vector<ModObj>& objs) {
        const std::vector<std::string>& keys = meshKeys();
        return std::any_of(objs.begin(), objs.end(), [&](const ModObj& obj) {
            return std::any_of(keys.begin(), keys.end(), [&](const std::string& key) {
                return !GraphCollect<>::rowsOf(rows, obj, key).empty();
            });
        });
    }
}
