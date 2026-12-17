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

#include "AGRemapCore/data/IniFixData/GIMIFixer.h"

#include "AGRemapCore/constants/IniKeywords.h"
#include "AGRemapCore/data/IniFixData/RegValChecks.h"
#include "AGRemapCore/model/IniNamingTools.h"
#include "AGRemapCore/model/strategies/iniFixers/graphGroupEdits/GraphCollect.h"
#include "AGRemapCore/tools/StringTools.h"


namespace AGRemapCore {
    bool GIMIFixer::isFixLibraryCall(const std::string& value) {
        return StringTools::equalsIgnoreCase(StringTools::strip(value), IniKeywords::ORFixPath)
               || StringTools::equalsIgnoreCase(StringTools::strip(value), IniKeywords::NNFixPath);
    }

    std::vector<std::string> GIMIFixer::reflectionKeys() {
        std::vector<std::string> keys = {"$CharacterIB"};
        for (const char* obj : {"Head", "Body", "Dress", "Extra"}) {
            for (const char* role : {"Diffuse", "LightMap", "NormalMap"}) {
                keys.push_back(std::string("ResourceRef") + obj + role);
            }
        }
        return keys;
    }

    std::string GIMIFixer::faceLightMapReg() {
        return "ps-t0";
    }

    std::string GIMIFixer::faceDiffuseReg() {
        return "ps-t1";
    }

    bool GIMIFixer::faceMoves(const std::vector<GraphCollectRow<>>& rows, const std::pair<std::string, std::string>& face,
                                  const std::string& faceReg) {
        const auto onZero = GraphCollect<>::rowsOf(rows, face, faceLightMapReg());
        if (faceReg.empty() || faceReg == faceLightMapReg() || onZero.empty()) {
            return false;
        }
        return RegValChecks::isDiffuse(IniNamingTools::boundResource(std::string(StringTools::strip(onZero.front()->value))))
            || GraphCollect<>::rowsOf(rows, face, faceReg).empty();
    }

    GIMIFixer::KVPs GIMIFixer::texFxGuardKeys(const std::string& hash, const std::string& firstIndex) {
        return {{IniKeywords::Hash, hash}, {IniKeywords::MatchFirstIndex, firstIndex}, {IniKeywords::TexFxUseDefaultShader, "-1"}};
    }

    std::string GIMIFixer::texFxGuardSection(const std::string& name, const std::string& hash, const std::string& firstIndex) {
        return renderSection(name, texFxGuardKeys(hash, firstIndex));
    }
}
